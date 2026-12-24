#pragma once
#include "FormRef.h"

#include <cstdint>
#include <vector>

// The site ledger as it lies in memory and, field by field, in the sections SITE, SITS, PEND, UNDR and TOMB of the per-save
// file (Docs/PLAN-STARTER.md 6.1 to 6.5). Every hour is a universal hour; 0 = never or not known.
namespace ls::sites
{
	using save::FormRef;

	enum Kind : std::uint8_t
	{
		kKind_Generated = 1,
		kKind_Fixed = 2,  // a marker outside any placed site: needs no protection, does not count against the limit
		kKind_Quest = 4,  // a quest asked for it
	};
	enum Flag : std::uint16_t
	{
		kSite_Discovered = 1,
		kSite_Examined = 2,
		kSite_Visited = 4,
		kSite_Gone = 8,          // the engine's copy is gone; the record is the seed to build it again from
		kSite_Protected = 16,    // the guards keep the engine's copy
		kSite_Weak = 32,         // planet, layout or position is not known: the identity is made up
		kSite_NoPosition = 64,
		kSite_Unverified = 128,  // its instance did not resolve and too many others did not either
		kSite_Pinned = 256,      // must not leave the ledger (as of the last time the limit was reached)
		kSite_Travel = 512,      // discovered or examined: a target for our travel call
	};
	// Why a site left: `removed_by` of SITE and `reason` of TOMB.
	enum Removal : std::uint8_t
	{
		kRemoval_None = 0,
		kRemoval_Count = 1,         // P1, route R1: above the count limit
		kRemoval_Unload = 2,        // P2, R2: planet unload
		kRemoval_Quest = 3,         // P7, R3: the quest that asked for it is done with it
		kRemoval_NeverVisited = 4,  // P3, R4
		kRemoval_Old = 5,           // P4, R4
		kRemoval_Missing = 16,      // its instance did not resolve
		kRemoval_Limit = 17,        // the oldest beyond the ledger's limit
	};
	enum Touch : std::uint8_t
	{
		kTouch_Discovered = 1,
		kTouch_Examined = 2,
		kTouch_Visited = 3,
	};

	struct Site  // SITE, 96 bytes on disk
	{
		std::uint64_t identity = 0;  // Identity.h
		FormRef       planet, layout, location, marker, instance;
		double        longitude = 0, latitude = 0;  // radians, the bytes of the engine's record
		std::uint8_t  kind = 0;
		std::uint8_t  removedBy = 0;
		std::uint16_t flags = 0;
		std::uint32_t discoveredHour = 0, examinedHour = 0, firstVisitHour = 0;
		std::uint32_t lastTouchHour = 0;
		std::uint32_t lastSeenHour = 0;
		std::uint64_t discoveredUtc = 0;  // ms
		std::uint16_t markerType = 0, revivals = 0, markerCategory = 0;
	};
	struct Status  // SITS, 32 bytes: what is not known yet is 0
	{
		std::uint16_t holder = 0, builder = 0, prevHolder = 0, holderChanges = 0;
		std::uint32_t holderSince = 0, cleanupDue = 0;
		std::uint8_t  condition = 0, force = 0, boss = 0, weight = 0;
		std::uint32_t visitedLast = 0;
	};
	struct Entry
	{
		Site   site;
		Status status;
	};
	enum Route : std::uint8_t  // how a site came into PEND
	{
		kRoute_Left = 0,        // it left the ledger at its limit
		kRoute_Block = 'B',     // T2, block creation
		kRoute_Scan = 'S',      // T3, planet scan
		kRoute_Arrival = 'L',   // T4, the player's arrival
	};
	struct Pending  // PEND, 40 bytes: created and not touched yet, or left the ledger and not touched since
	{
		FormRef       instance, planet, layout;  // of a weak site that left: no layout
		double        longitude = 0, latitude = 0;
		std::uint32_t hour = 0;
		std::uint8_t  route = kRoute_Left;  // Route
	};
	struct Queued  // UNDR, 12 bytes: a marker event the frame job had not seen when the save was made
	{
		FormRef       reference;
		std::uint8_t  touch = 0;
		std::uint32_t hour = 0;
	};
	struct Tomb  // TOMB, 16 bytes: left the ledger
	{
		std::uint64_t identity = 0;
		std::uint32_t hour = 0;
		std::uint8_t  reason = 0;
		std::uint16_t flags = 0;  // of its SITE record
	};

	// These numbers stand in the files of format 1, which is frozen: a new meaning gets a new number (Docs/PLAN-STARTER.md 3.4).
	// build.sh proves that an exchange of two does not build.
	static_assert(kKind_Generated == 1 && kKind_Fixed == 2 && kKind_Quest == 4);
	static_assert(kSite_Discovered == 1 && kSite_Examined == 2 && kSite_Visited == 4 && kSite_Gone == 8 && kSite_Protected == 16 && kSite_Weak == 32 && kSite_NoPosition == 64 &&
	              kSite_Unverified == 128 && kSite_Pinned == 256 && kSite_Travel == 512);
	static_assert(kRemoval_None == 0 && kRemoval_Count == 1 && kRemoval_Unload == 2 && kRemoval_Quest == 3 && kRemoval_NeverVisited == 4 && kRemoval_Old == 5 && kRemoval_Missing == 16 &&
	              kRemoval_Limit == 17);
	static_assert(kTouch_Discovered == 1 && kTouch_Examined == 2 && kTouch_Visited == 3);
	static_assert(kRoute_Left == 0 && kRoute_Block == 0x42 && kRoute_Scan == 0x53 && kRoute_Arrival == 0x4C);

	struct SiteData
	{
		std::vector<Entry>   entries;
		std::vector<Pending> pending;
		std::vector<Queued>  undrained;
		std::vector<Tomb>    tombs;  // oldest first
	};
}
