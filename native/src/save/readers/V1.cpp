#include "CoSave.h"
#include "FormDisk.h"

#include <algorithm>
#include <iterator>

// The sections of format 1. FROZEN since stage W6 (23 December 2026): this file is not edited any more, because saves of
// real playthroughs are read by it. A new format gets a reader of its own beside this one; a new section of format 1 is not
// added to the table below, it arrives in State::carried and is read from there. The rules: Docs/PLAN-STARTER.md 3.4. The
// files it must read for good: tests/golden/v1-*.lsv, and those of stages W3 to W5 beside them.
namespace ls::save
{
	namespace
	{
		bool Plug(const SectionView& s, Loaded& loaded, const char*& why)
		{
			std::vector<std::string> names;
			std::size_t              at = 0;
			for (std::uint32_t i = 0; i < s.count; ++i) {
				if (s.length - at < 2 || s.length - at - 2 < GetLe<std::uint16_t>(s.payload + at)) {
					why = "PLUG: a name does not fit";
					return false;
				}
				const std::size_t length = GetLe<std::uint16_t>(s.payload + at);
				names.emplace_back(reinterpret_cast<const char*>(s.payload + at + 2), length);
				at += 2 + length;
			}
			if (names.size() > 0xFFFE) {
				why = "PLUG: too many names";
				return false;
			}
			loaded.state.plugins.Set(std::move(names));
			return true;
		}

		bool Wrld(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (s.count != 1 || s.recordSize < 24) {
				why = "WRLD: not one record";
				return false;
			}
			const auto r = s.Record<kWorldSize>(0);
			World&     w = loaded.state.world;
			w.tickHour = GetLe<std::uint32_t>(r.data() + 0);
			w.startHour = GetLe<std::uint32_t>(r.data() + 4);
			w.simVersion = GetLe<std::uint16_t>(r.data() + 8);
			w.runInDone = r[10];
			w.seed = GetLe<std::uint64_t>(r.data() + 16);
			w.random[0] = GetLe<std::uint64_t>(r.data() + 24);
			w.random[1] = GetLe<std::uint64_t>(r.data() + 32);
			for (std::size_t i = 0; i < 3; ++i) {
				w.pace[i] = GetLe<float>(r.data() + 40 + i * 4);
			}
			return true;
		}

		// Offsets: 6.1 to 6.5 and CoSaveWrite.cpp. A record shorter than the last field used here is no record of format 1.
		bool Long(const SectionView& s, std::size_t size, const char*& why)
		{
			if (s.count != 0 && s.recordSize < size) {
				why = "a section's records are too short";
				return false;
			}
			return true;
		}
		bool Sites(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 92, why)) {
				return false;
			}
			loaded.noLedger = false;
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto   r = s.Record<kSiteSize>(i);
				sites::Entry e;
				sites::Site& o = e.site;
				o.identity = GetLe<std::uint64_t>(r.data());
				o.planet = GetRef(r.data() + 8);
				o.layout = GetRef(r.data() + 14);
				o.location = GetRef(r.data() + 20);
				o.marker = GetRef(r.data() + 26);
				o.instance = GetRef(r.data() + 32);
				o.longitude = GetLe<double>(r.data() + 38);
				o.latitude = GetLe<double>(r.data() + 46);
				o.kind = r[54];
				o.removedBy = r[55];
				o.flags = GetLe<std::uint16_t>(r.data() + 56);
				o.discoveredHour = GetLe<std::uint32_t>(r.data() + 58);
				o.examinedHour = GetLe<std::uint32_t>(r.data() + 62);
				o.firstVisitHour = GetLe<std::uint32_t>(r.data() + 66);
				o.lastTouchHour = GetLe<std::uint32_t>(r.data() + 70);
				o.lastSeenHour = GetLe<std::uint32_t>(r.data() + 74);
				o.discoveredUtc = GetLe<std::uint64_t>(r.data() + 78);
				o.markerType = GetLe<std::uint16_t>(r.data() + 86);
				o.revivals = GetLe<std::uint16_t>(r.data() + 88);
				o.markerCategory = GetLe<std::uint16_t>(r.data() + 90);
				loaded.state.sites.entries.push_back(e);
			}
			return true;
		}
		bool Statuses(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 32, why)) {
				return false;
			}
			std::vector<sites::Entry>& entries = loaded.state.sites.entries;
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto          r = s.Record<kStatusSize>(i);
				const std::uint64_t identity = GetLe<std::uint64_t>(r.data());
				// Written in the order of SITE: the same place first, then a search.
				std::size_t at = i < entries.size() && entries[i].site.identity == identity ? i : 0;
				while (at < entries.size() && entries[at].site.identity != identity) {
					++at;
				}
				if (at == entries.size()) {
					continue;
				}
				sites::Status& o = entries[at].status;
				o.holder = GetLe<std::uint16_t>(r.data() + 8);
				o.builder = GetLe<std::uint16_t>(r.data() + 10);
				o.prevHolder = GetLe<std::uint16_t>(r.data() + 12);
				o.holderChanges = GetLe<std::uint16_t>(r.data() + 14);
				o.holderSince = GetLe<std::uint32_t>(r.data() + 16);
				o.cleanupDue = GetLe<std::uint32_t>(r.data() + 20);
				o.condition = r[24];
				o.force = r[25];
				o.boss = r[26];
				o.weight = r[27];
				o.visitedLast = GetLe<std::uint32_t>(r.data() + 28);
			}
			return true;
		}
		bool Created(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 39, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kPendingSize>(i);
				loaded.state.sites.pending.push_back({ GetRef(r.data()), GetRef(r.data() + 6), GetRef(r.data() + 12), GetLe<double>(r.data() + 18), GetLe<double>(r.data() + 26),
					GetLe<std::uint32_t>(r.data() + 34), r[38] });
			}
			return true;
		}
		bool Undrained(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 12, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kQueuedSize>(i);
				loaded.state.sites.undrained.push_back({ GetRef(r.data()), r[6], GetLe<std::uint32_t>(r.data() + 8) });
			}
			return true;
		}
		bool Tombs(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 16, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kTombSize>(i);
				loaded.state.sites.tombs.push_back({ GetLe<std::uint64_t>(r.data()), GetLe<std::uint32_t>(r.data() + 8), r[12], GetLe<std::uint16_t>(r.data() + 14) });
			}
			return true;
		}

		// Offsets: CoSaveWrite.cpp. A file from before stage W5 has none of these: everything has its start values then.
		bool Bodies(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 50, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto        r = s.Record<kBodySize>(i);
				spine::BodyRecord b;
				b.body = GetRef(r.data());
				b.flags = GetLe<std::uint16_t>(r.data() + 6);
				b.level = r[8] ? r[8] : std::uint8_t{ spine::kLevel_Sparse };  // never 0
				b.control = r[9];
				b.levelSince = GetLe<std::uint32_t>(r.data() + 10);
				b.holder = GetLe<std::uint16_t>(r.data() + 14);
				b.holderChanges = GetLe<std::uint16_t>(r.data() + 16);
				b.holderSince = GetLe<std::uint32_t>(r.data() + 18);
				b.contesting = GetLe<std::uint64_t>(r.data() + 22);
				b.resources = r[30];
				b.mining = r[31];
				b.settlers = r[32];
				b.spacers = r[33];
				b.lastEngagement = GetLe<std::uint32_t>(r.data() + 34);
				b.firstLanding = GetLe<std::uint32_t>(r.data() + 38);
				b.lastVisit = GetLe<std::uint32_t>(r.data() + 42);
				b.visits = GetLe<std::uint16_t>(r.data() + 46);
				b.knownSites = GetLe<std::uint16_t>(r.data() + 48);
				loaded.state.spine.bodies.push_back(b);
			}
			return true;
		}
		bool Presences(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 20, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kPresenceSize>(i);
				loaded.state.spine.presences.push_back({ GetRef(r.data()), GetLe<std::uint16_t>(r.data() + 6), GetLe<float>(r.data() + 8), GetLe<float>(r.data() + 12), r[16], r[17],
					GetLe<std::uint16_t>(r.data() + 18) });
			}
			return true;
		}
		bool Systems(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 14, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kSystemSize>(i);
				loaded.state.spine.systems.push_back({ GetRef(r.data()), GetLe<std::uint16_t>(r.data() + 6), GetLe<std::uint32_t>(r.data() + 8), GetLe<std::uint16_t>(r.data() + 12) });
			}
			return true;
		}
		bool Factions(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 23, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kFactionSize>(i);
				loaded.state.spine.factions.push_back({ GetLe<std::uint16_t>(r.data()), GetLe<std::uint16_t>(r.data() + 2), GetLe<float>(r.data() + 4), GetLe<float>(r.data() + 8),
					GetLe<std::uint32_t>(r.data() + 12), GetRef(r.data() + 16), r[22] });
			}
			return true;
		}
		bool Events(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (!Long(s, 32, why)) {
				return false;
			}
			for (std::uint32_t i = 0; i < s.count; ++i) {
				const auto r = s.Record<kEventSize>(i);
				loaded.state.spine.Log({ GetLe<std::uint32_t>(r.data()), GetLe<std::uint16_t>(r.data() + 4), { GetLe<std::uint16_t>(r.data() + 6), GetLe<std::uint16_t>(r.data() + 8) },
					GetRef(r.data() + 10), GetLe<std::uint64_t>(r.data() + 16), GetLe<std::uint64_t>(r.data() + 24) });
			}
			return true;
		}

		bool Opts(const SectionView& s, Loaded& loaded, const char*&)
		{
			loaded.options.assign(reinterpret_cast<const char*>(s.payload), s.length);
			return true;
		}

		// BODY version 1 (stage W5) had flag 1 for "closed" on the five bodies its table knew; version 2 has it for "opened". A
		// body whose flag was off is an opened one only if it is one of the five.
		void ToOpened(State& state)
		{
			constexpr std::uint32_t kFive[] = { 0x03F59E, 0x05DEB5, 0x05E0A0, 0x05E235, 0x05E2DD };
			const std::uint16_t     starfield = state.plugins.Find("Starfield.esm");
			for (spine::BodyRecord& b : state.spine.bodies) {
				bool opened = !(b.flags & spine::kBody_Opened) && starfield != PlugTable::kFull && b.body.plugin == starfield;
				opened = opened && std::find(std::begin(kFive), std::end(kFive), b.body.local) != std::end(kFive);
				b.flags = static_cast<std::uint16_t>((b.flags & ~spine::kBody_Opened) | (opened ? spine::kBody_Opened : 0));
			}
		}

		struct Section
		{
			char          tag[5];
			std::uint16_t version;
			bool          needed;  // a file without it is not a good one
			bool (*read)(const SectionView&, Loaded&, const char*& why);
		};
		constexpr Section kSections[] = {
			{ "PLUG", 1, true, Plug },
			{ "WRLD", 1, true, Wrld },
			{ "SITE", 1, false, Sites },
			{ "SITS", 1, false, Statuses },
			{ "PEND", 1, false, Created },
			{ "UNDR", 1, false, Undrained },
			{ "TOMB", 1, false, Tombs },
			{ "BODY", 1, false, Bodies },  // and ToOpened
			{ "BODY", 2, false, Bodies },
			{ "BDFC", 1, false, Presences },
			{ "SYST", 1, false, Systems },
			{ "FACT", 1, false, Factions },
			{ "EVNT", 1, false, Events },
			{ "OPTS", 1, false, Opts },
		};
	}

	bool ReadSectionsV1(const std::vector<SectionView>& sections, Loaded& loaded, const char*& why)
	{
		bool seen[std::size(kSections)] = {};
		bool oldBodies = false;
		loaded.noLedger = true;
		for (const SectionView& s : sections) {
			std::size_t known = 0;
			while (known < std::size(kSections) && (std::memcmp(kSections[known].tag, s.tag, 4) != 0 || kSections[known].version != s.version)) {
				++known;
			}
			if (known < std::size(kSections)) {
				bool twice = false;  // also in another version
				for (std::size_t i = 0; i < std::size(kSections); ++i) {
					twice |= seen[i] && std::memcmp(kSections[i].tag, s.tag, 4) == 0;
				}
				if (twice) {
					why = "a section is there twice";
					return false;
				}
				seen[known] = true;
				oldBodies |= s.version == 1 && std::memcmp(s.tag, "BODY", 4) == 0;
				if (!kSections[known].read(s, loaded, why)) {
					return false;
				}
			} else if (s.flags & kSection_Carry) {
				Carried c;
				std::memcpy(c.header.data(), s.header, c.header.size());
				c.payload.assign(s.payload, s.payload + s.length);
				loaded.state.carried.push_back(std::move(c));
			} else {
				++loaded.dropped;
			}
		}
		for (std::size_t i = 0; i < std::size(kSections); ++i) {
			if (kSections[i].needed && !seen[i]) {
				why = "a section every file has is missing";
				return false;
			}
		}
		if (oldBodies) {
			ToOpened(loaded.state);  // after all sections: it needs PLUG
		}
		// Written before the ledger was: which sites were touched is not known, so an empty ledger must not be trusted.
		loaded.state.backfillOwed = loaded.state.backfillOwed || loaded.noLedger;
		return true;
	}
}
