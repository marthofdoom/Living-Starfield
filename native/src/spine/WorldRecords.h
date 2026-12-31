#pragma once
#include "FormRef.h"

#include <algorithm>
#include <cstdint>
#include <vector>

// The world state as it lies in memory and, field by field, in the sections BODY, BDFC, SYST, FACT and EVNT of the per-save
// file (Docs/PLAN-STARTER.md 7.3). A record is made when something is written to it for the first time; until then its thing
// has the start values that Store.h derives. Every hour is a universal hour; 0 = never. Factions are ids of Factions.h.
namespace ls::spine
{
	using save::FormRef;

	enum Level : std::uint8_t  // of human presence; never 0
	{
		kLevel_Sparse = 1,
		kLevel_Settled = 2,
		kLevel_Contested = 3,
		kLevel_Military = 4,
	};
	enum BodyFlag : std::uint16_t
	{
		kBody_Opened = 1,   // its mission is done: human sites may come (7.7). Which bodies are closed before is not in the save
		kBody_Visited = 2,
		kBody_Landed = 4,
	};

	struct BodyRecord  // BODY, 56 bytes on disk: a planet or moon
	{
		FormRef       body;
		std::uint16_t flags = 0;
		std::uint8_t  level = kLevel_Sparse, control = 0;
		std::uint32_t levelSince = 0;  // the hour it last moved, at least 1. 0 = never: then `level` is only what the start level was when
		                               // the record was made, and Store takes today's. Whoever moves a level stamps it, or it does not hold
		std::uint16_t holder = 0, holderChanges = 0;
		std::uint32_t holderSince = 0;
		std::uint64_t contesting = 0;  // one bit per faction id
		std::uint8_t  resources = 0, mining = 0, settlers = 0, spacers = 0;  // 255 = 1.0
		std::uint32_t lastEngagement = 0, firstLanding = 0, lastVisit = 0;
		std::uint16_t visits = 0, knownSites = 0;
		bool          operator==(const BodyRecord&) const = default;
	};
	struct PresenceRecord  // BDFC, 20 bytes: a faction on a body
	{
		FormRef       body;
		std::uint16_t faction = 0;
		float         strength = 0, arriving = 0;
		std::uint8_t  morale = 0, supply = 0;
		std::uint16_t flags = 0;
	};
	struct SystemRecord  // SYST, 24 bytes: visits only; what the war needs of a system is computed from its bodies
	{
		FormRef       system;  // its location form
		std::uint16_t flags = 0;
		std::uint32_t lastVisit = 0;
		std::uint16_t visits = 0;
	};
	struct FactionRecord  // FACT, 24 bytes
	{
		std::uint16_t id = 0, flags = 0;
		float         reserve = 0, income = 0;
		std::uint32_t batteredUntil = 0;
		FormRef       home;  // a body
		std::uint8_t  morale = 0;
	};

	enum EventKind : std::uint16_t
	{
		kEvent_BodyOpened = 1,    // its mission is done: human sites may come
		kEvent_SiteIdentity = 2,  // `site` was a made-up identity; `value` is the real one (6.1)
		kEvent_SiteLeft = 3,      // `site` left the ledger at its limit; `value`: its last touch (6.5)
	};
	struct Event  // EVNT, 32 bytes. Texts and news are made from this log, in its order.
	{
		std::uint32_t hour = 0;
		std::uint16_t kind = 0;
		std::uint16_t factions[2] = {};
		FormRef       body;
		std::uint64_t site = 0;  // identity
		std::uint64_t value = 0;
	};
	inline constexpr std::size_t kKeepEvents = 1024;  // the newest

	struct WorldData
	{
		std::vector<BodyRecord>     bodies;
		std::vector<PresenceRecord> presences;
		std::vector<SystemRecord>   systems;
		std::vector<FactionRecord>  factions;
		std::vector<Event>          events;  // by hour, oldest first

		// At its hour, after the others of that hour: while missed hours are caught up over several frames, the ledger logs
		// at the clock's hour before the ticks have reached it.
		void Log(const Event& event)
		{
			const auto later = [](std::uint32_t hour, const Event& e) { return hour < e.hour; };
			events.insert(std::upper_bound(events.begin(), events.end(), event.hour, later), event);
			if (events.size() > kKeepEvents) {
				events.erase(events.begin(), events.end() - kKeepEvents);
			}
		}
	};
}
