#include "Apply.h"

#include "Game.h"
#include "Log.h"
#include "Options.h"
#include "PairWrite.h"
#include "PresenceSeats.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace ls::apply
{
	namespace
	{
		using namespace limits;

		enum Single : std::uint32_t
		{
			kT_Points = 0,
			kT_PerScan,
			kT_Standard,
			kT_POI,
			kT_Chance0,
			kSingleCount = kT_Chance0 + 9,
		};
		constexpr std::uint32_t kT_Pair = kSingleCount;  // skip/fight bookkeeping index of the Min/Max pair
		constexpr std::uint32_t kTargetCount = kSingleCount + 1;

		const char* SingleName(std::uint32_t t)
		{
			switch (t) {
			case kT_Points: return "uPlanetContentMaxWorldspaceRequestsPoints";
			case kT_PerScan: return "fPlanetContentMaxNewWorldspacesPerScan";
			case kT_Standard: return "PCM_BlockCreationMinDensity_Standard";
			case kT_POI: return "PCM_BlockCreationMinDensity_POI";
			case kT_Pair: return "uPlanetContent{Min,Max}RequestsPerBlock";
			default: return kChanceNames[t - kT_Chance0];
			}
		}

		PairWriter    g_pair(kPairWaitFrames, kPairWaitMs);
		FightCounter  g_fight[kTargetCount];
		bool          g_skipLogged[kTargetCount] = {};
		float         g_lastOption[kOptionCount];
		bool          g_haveLast[kOptionCount] = {};
		float         g_lastClamped[kOptionCount];
		bool          g_haveClamped[kOptionCount] = {};
		bool          g_optionBadLogged[kOptionCount] = {};
		bool          g_minPointsLogged = false;
		std::uint32_t g_found = 0;

		void Skip(std::uint32_t t, const char* why)
		{
			if (!g_skipLogged[t]) {
				g_skipLogged[t] = true;
				log::Line("LS skip target=%s why=%s", SingleName(t), why);
			}
		}

		void Fight(std::uint32_t t, std::uint64_t ms)
		{
			if (g_fight[t].Wrote(ms)) {
				log::Line("LS fight target=%s rewrites=%u in 60 s", SingleName(t), g_fight[t].Count());
			}
		}

		const char* ReasonText(Reason r)
		{
			return r == Reason::DataLoad ? "dataload" : (r == Reason::Load ? "load" : "poll");
		}

		void Chances(char* out, std::size_t size, const float (&c)[9], const bool (&have)[9])
		{
			int n = 0;
			for (int i = 0; i < 9 && n >= 0 && static_cast<std::size_t>(n) < size; ++i) {
				n += have[i] ? std::snprintf(out + n, size - n, "%s%g", i ? "," : "", c[i]) : std::snprintf(out + n, size - n, "%s-", i ? "," : "");
			}
		}
	}

	std::uint32_t OptionsFound() { return g_found; }

	std::string OptionsText()
	{
		std::string out;
		for (std::uint32_t i = 0; i < kOptionCount; ++i) {
			char line[80];
			if (g_haveLast[i]) {
				std::snprintf(line, sizeof(line), "%s=%g\n", kOptions[i].edid, static_cast<double>(g_lastOption[i]));
				out += line;
			}
		}
		return out;
	}

	void OnLoaded(std::uint64_t frame, std::uint64_t ms) { g_pair.OnLoad(frame, ms); }

	bool Poll(Reason reason, std::uint64_t frame, std::uint64_t ms, bool armed, const DensityOverride* ov, bool logFound)
	{
		// 1. Options: snapped to a valid step, changes and clamps logged once per value.
		float values[kOptionCount];
		bool  have[kOptionCount];
		g_found = 0;
		for (std::uint32_t i = 0; i < kOptionCount; ++i) {
			float      raw = 0;
			const auto r = options::ReadOption(i, raw);
			have[i] = r == options::Read::Ok;
			if (!have[i]) {
				if (r == options::Read::WrongType && !g_optionBadLogged[i]) {
					g_optionBadLogged[i] = true;
					log::Line("LS skip target=%s why=not a numeric gameplay option (type 0xD8, kind 1)", kOptions[i].edid);
				}
				continue;
			}
			++g_found;
			const Snapped s = Snap(kOptions[i], raw);
			if (!s.exact && (!g_haveClamped[i] || std::memcmp(&g_lastClamped[i], &raw, sizeof(raw)) != 0)) {
				g_haveClamped[i] = true;
				g_lastClamped[i] = raw;
				log::Line("LS clamp option=%s value=%g used=%g", kOptions[i].edid, raw, s.value);
			}
			if (g_haveLast[i] && g_lastOption[i] != s.value) {
				log::Line("LS option %s %g -> %g", kOptions[i].edid, g_lastOption[i], s.value);
			}
			g_haveLast[i] = true;
			g_lastOption[i] = s.value;
			values[i] = s.value;
		}
		for (std::uint32_t i = 0; i < kOptionCount; ++i) {
			if (!have[i]) {
				values[i] = kOptions[i].def;  // only to fill the array: a target whose option is missing is not written
			}
		}

		presence::World().SetStep(kOpt_DensitySparse, values[kOpt_DensitySparse]);  // for the next landing area
		presence::World().SetStep(kOpt_DensitySettled, values[kOpt_DensitySettled]);

		// 2. Targets.
		const Targets t = Compute(values);
		Pair          targetPair{ t.minRequests, t.maxRequests };
		std::uint32_t wantPoints = t.maxPoints;
		float         want[kSingleCount] = {};
		bool          use[kSingleCount] = {};
		want[kT_PerScan] = t.perScan;
		want[kT_Standard] = t.spacingStandard;
		want[kT_POI] = t.spacingPOI;
		bool usePair = g_found != 0;  // the requests are fixed, but without our file nothing is written
		use[kT_Points] = use[kT_PerScan] = g_found != 0;
		use[kT_Standard] = have[kOpt_SpacingStandard];
		use[kT_POI] = have[kOpt_SpacingPOI];
		for (int i = 0; i < 9; ++i) {
			want[kT_Chance0 + i] = t.chance[i];
			use[kT_Chance0 + i] = have[kOpt_Chance0 + i];
		}
		if (ov) {
			targetPair = { ov->minRequests, ov->maxRequests };
			wantPoints = ov->maxPoints;
			want[kT_PerScan] = ov->perScan;
			want[kT_Standard] = ov->spacingStandard;
			want[kT_POI] = ov->spacingPOI;
			usePair = use[kT_Points] = use[kT_PerScan] = use[kT_Standard] = use[kT_POI] = true;
		}
		// Never a stored chance of 99 or more or below 0, never Min >= Max (both are guaranteed by Limits.h; checked again).
		for (int i = 0; i < 9; ++i) {
			if (want[kT_Chance0 + i] < 0 || want[kT_Chance0 + i] > 98) {
				use[kT_Chance0 + i] = false;
				Skip(kT_Chance0 + i, "stored chance outside 0 to 98");
			}
		}
		if (targetPair.min >= targetPair.max) {
			usePair = false;
			Skip(kT_Pair, "target Min >= Max");
		}

		// 3. Live values.
		const char* why = nullptr;
		void* const maxCell = options::SettingValue(0, why);
		if (!maxCell) Skip(kT_Pair, why);
		void* const minCell = options::SettingValue(1, why);
		if (!minCell) Skip(kT_Pair, why);
		void* const ptsCell = options::SettingValue(2, why);
		if (!ptsCell) Skip(kT_Points, why);
		void* const minPtsCell = options::SettingValue(3, why);
		if (!minPtsCell) Skip(kT_Points, why);
		void* const scanCell = options::SettingValue(4, why);
		if (!scanCell) Skip(kT_PerScan, why);
		float* cells[kSingleCount] = {};
		cells[kT_Standard] = options::GlobalValue(kGlobalSpacingStandard, why);
		if (!cells[kT_Standard]) Skip(kT_Standard, why);
		cells[kT_POI] = options::GlobalValue(kGlobalSpacingPOI, why);
		if (!cells[kT_POI]) Skip(kT_POI, why);
		for (int i = 0; i < 9; ++i) {
			cells[kT_Chance0 + i] = options::GlobalValue(kChanceGlobals[i], why);
			if (!cells[kT_Chance0 + i]) Skip(kT_Chance0 + i, why);
		}

		const Pair          live{ minCell ? game::Load32(minCell) : 0, maxCell ? game::Load32(maxCell) : 0 };
		const std::uint32_t livePts = ptsCell ? game::Load32(ptsCell) : 0;
		const std::uint32_t liveMinPts = minPtsCell ? game::Load32(minPtsCell) : 0;
		float               liveF[kSingleCount] = {};
		liveF[kT_PerScan] = scanCell ? game::LoadF(scanCell) : 0;
		for (std::uint32_t s = kT_Standard; s < kSingleCount; ++s) {
			liveF[s] = cells[s] ? game::LoadF(cells[s]) : 0;
		}
		float liveChance[9];
		bool  haveChance[9], useChance[9];
		float wantChance[9];
		for (int i = 0; i < 9; ++i) {
			liveChance[i] = liveF[kT_Chance0 + i];
			haveChance[i] = cells[kT_Chance0 + i] != nullptr;
			useChance[i] = use[kT_Chance0 + i];
			wantChance[i] = want[kT_Chance0 + i];
		}
		if (logFound) {
			log::Line("LS found max=%u min=%u pts=%u minpts=%u scan=%g", live.max, live.min, livePts, liveMinPts, liveF[kT_PerScan]);
		}
		if (minPtsCell && liveMinPts != 0 && !g_minPointsLogged) {
			g_minPointsLogged = true;
			log::Line("LS skip target=uPlanetContentMinWorldspaceRequestsPoints why=it is %u, expected 0 (Starfield.esm sets 0)", liveMinPts);
		}

		// 4. Writes.
		bool wrote = false, onTarget = true;
		if (usePair && maxCell && minCell) {
			const PairWriter::Step s = g_pair.Decide(live, targetPair, armed, frame, ms);
			switch (s.action) {
			case PairWriter::Action::None:
				break;
			case PairWriter::Action::Hold:
				log::Line("LS pair hold why=%s live max=%u min=%u", s.why == PairWriter::Why::Load ? "load" : "foreign", live.max, live.min);
				break;
			case PairWriter::Action::StoreMax:
				game::Store32(maxCell, s.value);
				log::Line("LS pair store=max value=%u live max=%u min=%u target max=%u min=%u", s.value, live.max, live.min, targetPair.max, targetPair.min);
				Fight(kT_Pair, ms);
				wrote = true;
				break;
			case PairWriter::Action::StoreMin:
				game::Store32(minCell, s.value);
				log::Line("LS pair store=min value=%u live max=%u min=%u target max=%u min=%u", s.value, live.max, live.min, targetPair.max, targetPair.min);
				Fight(kT_Pair, ms);
				wrote = true;
				break;
			case PairWriter::Action::Repair:
				if (s.maxFirst) {
					game::Store32(maxCell, targetPair.max);
					game::Store32(minCell, targetPair.min);
				} else {
					game::Store32(minCell, targetPair.min);
					game::Store32(maxCell, targetPair.max);
				}
				log::Line("LS pair repair live max=%u min=%u -> max=%u min=%u", live.max, live.min, targetPair.max, targetPair.min);
				wrote = true;
				break;
			}
			onTarget &= game::Load32(maxCell) == targetPair.max && game::Load32(minCell) == targetPair.min;
		}
		if (use[kT_Points] && ptsCell && minPtsCell) {
			if (liveMinPts >= wantPoints) {
				Skip(kT_Points, "uPlanetContentMinWorldspaceRequestsPoints is not below the target");
			} else if (livePts != wantPoints) {
				game::Store32(ptsCell, wantPoints);
				Fight(kT_Points, ms);
				wrote = true;
			}
			onTarget &= game::Load32(ptsCell) == wantPoints || liveMinPts >= wantPoints;
		}
		for (std::uint32_t s = kT_PerScan; s < kSingleCount; ++s) {
			void* const cell = s == kT_PerScan ? scanCell : cells[s];
			if (!use[s] || !cell) {
				continue;
			}
			if (liveF[s] != want[s]) {
				game::StoreF(cell, want[s]);
				Fight(s, ms);
				wrote = true;
			}
			onTarget &= game::LoadF(cell) == want[s];
		}

		if (wrote) {
			char wantC[160] = {}, liveC[160] = {};
			Chances(wantC, sizeof(wantC), wantChance, useChance);
			Chances(liveC, sizeof(liveC), liveChance, haveChance);
			log::Line("LS apply reason=%s N=%u max=%u min=%u pts=%u scan=%g std=%g poi=%g chances=%s found max=%u min=%u pts=%u minpts=%u scan=%g std=%g "
			          "poi=%g chances=%s",
				ReasonText(reason), targetPair.max, targetPair.max, targetPair.min, wantPoints, want[kT_PerScan], want[kT_Standard], want[kT_POI], wantC,
				live.max, live.min, livePts, liveMinPts, liveF[kT_PerScan], liveF[kT_Standard], liveF[kT_POI], liveC);
		}
		return onTarget && !armed;
	}
}
