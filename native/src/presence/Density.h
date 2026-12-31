#pragma once
#include "PresenceTables.h"
#include "SettingLimits.h"
#include "WorldRecords.h"

#include <cstddef>
#include <cstdint>

// How many sites a landing area gets, branch by branch (Docs/PLAN-ALPHA.md 3). The numbers are in PresenceTables.h; `Want` is
// their one reader. No OS call and no engine call: HostTest runs all of it.
namespace ls::presence
{
	// ------------------------------------------------------------------ what a body is like, from its keywords
	struct Nature
	{
		std::uint8_t traits = 0;  // planet traits, of the 27 that have a branch
		Habitability habit = kHabit_Low;
	};

	// The game's own classes, the first that matches of high, medium, low. Its forms: PCM_CND_BlockCreation_Habitability03_High
	// 0x2EDF21, 02_Medium 0x2EDF22, 01_Low 0x276640.
	constexpr Habitability ClassOf(std::uint32_t habitat)
	{
		const auto is = [habitat](std::uint32_t flags) { return (habitat & flags) != 0; };
		const int  extremes = is(kIs_PressureExtreme) + is(kIs_GravityExtreme) + is(kIs_TemperatureExtreme);
		if (is(kIs_Toxic | kIs_NoMagnetosphere) || extremes > 1) {
			return kHabit_Low;
		}
		if (extremes == 0 && !is(kIs_WeakMagnetosphere) && is(kIs_Oxygen) && is(kIs_Water)) {
			return kHabit_High;
		}
		return is(kIs_NoAtmosphere | kIs_NoWater) ? kHabit_Low : kHabit_Medium;
	}

	template <class Keywords>  // form ids
	Nature NatureOf(const Keywords& keywords)
	{
		Nature        n;
		std::uint32_t habitat = 0;
		for (const std::uint32_t keyword : keywords) {
			for (const HabitatKeyword& h : kHabitat) {
				habitat |= h.form == keyword ? static_cast<std::uint32_t>(h.flag) : 0;
			}
			for (const Branch& b : kBranches) {
				n.traits += b.kind == kKind_Trait && b.trait == keyword;
			}
		}
		n.habit = ClassOf(habitat);
		return n;
	}

	// ------------------------------------------------------------------ the patterns
	struct Place
	{
		std::uint8_t level = 0;  // spine::Level; 0 = no world state yet: nothing is ours to say
		std::uint8_t step = 0;   // StepOf
		Nature       nature;
		bool         open = false;  // to people: not closed, or its mission is done
	};

	// The step of a level from the two sliders, each in its own range.
	constexpr std::uint8_t StepOf(std::uint8_t level, std::uint8_t sparse, std::uint8_t settled)
	{
		switch (level) {
		case spine::kLevel_Sparse: return sparse;
		case spine::kLevel_Settled: return settled;
		case spine::kLevel_Contested: return kContestedStep;
		case spine::kLevel_Military: return kMilitaryStep;
		default: return 0;
		}
	}
	inline std::uint8_t StepFrom(limits::OptionIndex option, float value) { return static_cast<std::uint8_t>(limits::Snap(limits::kOptions[option], value).value); }

	constexpr const Pattern& PatternOf(const Place& p)
	{
		if (p.level == spine::kLevel_Sparse) {
			return kSparse;
		}
		return p.open ? kSettled[p.nature.habit] : kSettledClosed;
	}
	constexpr std::size_t ColumnOf(const Place& p) { return p.level == spine::kLevel_Sparse ? p.step - 1 : p.step - 4; }

	// Settler places of a landing area; 0 = none, their gate stays shut.
	constexpr std::uint32_t SettlersOf(const Place& p)
	{
		return p.level == 0 || !p.open ? 0 : (p.level == spine::kLevel_Sparse ? kSettlers_Sparse : kSettlers_Settled)[p.nature.habit];
	}

	// Each trait branch gets the pattern's number; from three traits on they share two traits' worth.
	constexpr std::uint32_t PerTrait(const Place& p)
	{
		const std::uint32_t q = PatternOf(p).perTrait[ColumnOf(p)], t = p.nature.traits;
		return t <= 2 ? q : (2 * q / t > 1 ? 2 * q / t : 1);
	}

	// The firm part without the traits, dealt out one at a time.
	constexpr std::uint32_t Scenery(const Place& p, Kind kind)
	{
		constexpr char        letters[] = { 0, 'C', 'N', 'A', 'B' };  // kKind_Trait, kKind_Caves, ...
		constexpr std::size_t first = sizeof(kDealFirst) - 1, then = sizeof(kDealThen) - 1;
		const Pattern&        pattern = PatternOf(p);
		const std::uint32_t   traits = pattern.traitsOnTop ? 0 : p.nature.traits * PerTrait(p), firm = pattern.firm[ColumnOf(p)];
		std::uint32_t         n = 0;
		for (std::size_t i = 0; i + traits < firm; ++i) {
			n += (i < first ? kDealFirst[i] : kDealThen[(i - first) % then]) == letters[kind];
		}
		return n;
	}

	// The table's number for a branch of this kind. Never 0: to the engine a quota of 0 is "no limit".
	constexpr std::uint32_t Number(Kind kind, const Place& p)
	{
		const Pattern&    pattern = PatternOf(p);
		const std::size_t i = ColumnOf(p);
		switch (kind) {
		case kKind_Trait: return PerTrait(p);
		case kKind_Biomes: return pattern.biomes[i];
		case kKind_Dungeons: return pattern.dungeons[i];
		case kKind_Human: return pattern.human[i];
		case kKind_Sites: return pattern.sites[i];
		case kKind_Settlers: return SettlersOf(p) ? SettlersOf(p) : 1;
		default: return Scenery(p, kind);
		}
	}

	// ------------------------------------------------------------------ the quota of a branch
	inline constexpr std::uint32_t kMostQuota = 63;  // OwnValues (State.h) has 64 bits

	constexpr bool Firm(Kind kind) { return kind <= kKind_OverlayB; }
	constexpr bool OfGame(Kind kind) { return kind < kKind_Sites; }

	// `loaded`: the quota as the plugin files have it. Another mod's number is taken as a factor; the firm part never goes below the
	// table's. The answer is `loaded` or 0 where nothing is to be written.
	constexpr std::uint32_t Want(const Branch& branch, const Place& p, std::uint32_t loaded)
	{
		if (loaded == 0 || p.level == 0) {
			return loaded;
		}
		std::uint32_t want = Number(branch.kind, p);
		if (OfGame(branch.kind) && loaded != branch.vanilla) {
			const std::uint64_t scaled = (std::uint64_t{ 2 } * want * loaded + branch.vanilla) / (2 * branch.vanilla);  // a half rounds up
			const std::uint32_t least = Firm(branch.kind) ? want : 1;
			want = scaled > kMostQuota ? kMostQuota : (scaled > least ? static_cast<std::uint32_t>(scaled) : least);
		}
		return want < kMostQuota ? want : kMostQuota;
	}

	// ------------------------------------------------------------------ the gates of our two branches
	constexpr bool SiteGate(const Place& p, bool passed) { return p.level != 0 && passed; }
	constexpr bool SettlerGate(const Place& p, bool passed) { return passed && SettlersOf(p) != 0; }
}
