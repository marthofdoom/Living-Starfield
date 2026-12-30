#pragma once
#include "Checks.h"
#include "GroupRows.h"

// The code seats of the release DLL (Docs/PLAN-STARTER.md 4.1, 4.3, 5.2, 6.3, 6.6, 10.1 and 16.3), as table rows. No OS calls: the
// plugin verifies them on the mapped game, HostTest on the file on disk. Every seat is a 5-byte E8 rel32 whose rel32 is
// redirected to a thunk (Thunks.cpp).
namespace ls::seats
{
	enum SeatIndex : std::uint32_t
	{
		kR1 = 0,   // a full reset: releases every form of the game
		kR2,       // the same reset: loads all plugins again
		kSV1,      // a save: before the engine cleans sites and before anything is serialized
		kLD2,      // a load: reads the save, returns success
		kLD1,      // a load: the work after a successful read
		kP1,       // RemoveOne: every save, above the count limit (route R1)
		kP2,       // RemoveOne: planet unload (R2)
		kP3,       // RemoveOne: never visited, inside R1's walk (R4)
		kP4,       // RemoveOne: too old, inside R1's walk (R4)
		kP5,       // CanRemove: landing sites at the planet unload, first loop (R5)
		kP6,       // CanRemove: landing sites at the planet unload, second loop (R5)
		kP7,       // RemoveOne: a quest's requested sites (R3)
		kT2,       // CreateSite: block creation
		kT3,       // CreateSite: planet scan
		kT4,       // CreateSite: the player's arrival
		kTT1,      // the calendar: the end of a flight inside a system
		kTT2,      // the jump: a grav drive is ready
		kTT3,      // the star map's trip to a body: the request, the player aboard a ship
		kTT4,      // the same, not aboard
		kTT5,      // the star map's direct landing
		kTT6,      // a trip to a place: the request, of the player's or of a script
		kT5,       // the pass's one call of the console queue drain: the landing call runs right after it
		kT1,       // block creation: a landing area is made, by its branches' quotas
		kSeatCount
	};

	enum GroupIndex : std::uint32_t
	{
		kGroup_Reset = 0,
		kGroup_Save,        // only with S-reset: it keeps form pointers
		kGroup_Sites,
		kGroup_SitesQuest,  // P7, optional: only with S-sites
		kGroup_Create,
		kGroup_Travel,
		kGroup_Land,
		kGroup_Presence,    // only with S-save: the levels come from the world state, and it keeps form pointers
		kGroupCount
	};

	// A group is installed whole or not at all.
	struct Group
	{
		const char*   name;
		std::uint32_t first;
		std::uint32_t count;
		GroupIndex    needs;  // the group that must be installed first; itself = none
		const RowSet* rows;   // what the group's thunks rely on beside the seats; null = nothing
	};

	inline constexpr Seat kSeats[kSeatCount] = {
		{ "R1 release the forms call", Kind::CallSite, 99468, 0x1896280, 0x12B5, { 0xE8, 0x46, 0xC1, 0xCF, 0xFE }, 5, 46352, 0x593680 },
		{ "R2 load the plugins call", Kind::CallSite, 99468, 0x1896280, 0x1899, { 0xE8, 0x82, 0x19, 0xD0, 0xFE }, 5, 46376, 0x5994A0 },
		{ "SV1 SaveGame part 1 call", Kind::CallSite, 98623, 0x183C830, 0x157, { 0xE8, 0x44, 0x5C, 0x00, 0x00 }, 5, 98647, 0x18425D0 },
		{ "LD2 read the save call", Kind::CallSite, 98642, 0x1841610, 0x16A, { 0xE8, 0xA1, 0x3E, 0xFD, 0xFF }, 5, 98380, 0x1815620 },
		{ "LD1 after-load work call", Kind::CallSite, 98642, 0x1841610, 0x1DF, { 0xE8, 0x3C, 0x33, 0x00, 0x00 }, 5, 98652, 0x1844B30 },
		{ "P1 RemoveOne call (R1)", Kind::CallSite, 99833, 0x18B30D0, 0xEA, { 0xE8, 0xF1, 0x0E, 0x00, 0x00 }, 5, 99840, 0x18B40B0 },
		{ "P2 RemoveOne call (R2)", Kind::CallSite, 99827, 0x18B1C60, 0x16B, { 0xE8, 0xE0, 0x22, 0x00, 0x00 }, 5, 99840, 0x18B40B0 },
		{ "P3 RemoveOne call (R4, never visited)", Kind::CallSite, 99899, 0x18B9EE0, 0x115, { 0xE8, 0xB6, 0xA0, 0xFF, 0xFF }, 5, 99840, 0x18B40B0 },
		{ "P4 RemoveOne call (R4, old)", Kind::CallSite, 99899, 0x18B9EE0, 0x14B, { 0xE8, 0x80, 0xA0, 0xFF, 0xFF }, 5, 99840, 0x18B40B0 },
		{ "P5 CanRemove call (R5, first loop)", Kind::CallSite, 51597, 0x77D960, 0xDA, { 0xE8, 0x51, 0xB2, 0xBA, 0x00 }, 5, 83309, 0x1328C90 },
		{ "P6 CanRemove call (R5, second loop)", Kind::CallSite, 51597, 0x77D960, 0x105, { 0xE8, 0x26, 0xB2, 0xBA, 0x00 }, 5, 83309, 0x1328C90 },
		{ "P7 RemoveOne call (R3)", Kind::CallSite, 99898, 0x18B9CD0, 0x1B8, { 0xE8, 0x23, 0xA2, 0xFF, 0xFF }, 5, 99840, 0x18B40B0 },
		{ "T2 CreateSite call (block)", Kind::CallSite, 99804, 0x18AD2B0, 0x3CF, { 0xE8, 0x4C, 0xE2, 0xFF, 0xFF }, 5, 99802, 0x18AB8D0 },
		{ "T3 CreateSite call (scan)", Kind::CallSite, 99811, 0x18AECC0, 0xEA, { 0xE8, 0x21, 0xCB, 0xFF, 0xFF }, 5, 99802, 0x18AB8D0 },
		{ "T4 CreateSite call (landing)", Kind::CallSite, 99908, 0x18BA850, 0xF7, { 0xE8, 0x84, 0x0F, 0xFF, 0xFF }, 5, 99802, 0x18AB8D0 },
		{ "TT1 calendar call (flight end)", Kind::CallSite, 97619, 0x17BCED0, 0x216, { 0xE8, 0xF5, 0xA7, 0x0B, 0x00 }, 5, 99158, 0x18778E0 },
		{ "TT2 jump call (ship update)", Kind::CallSite, 119862, 0x2112320, 0x2D5, { 0xE8, 0xB6, 0xB1, 0xFF, 0xFF }, 5, 119839, 0x210D7B0 },
		{ "TT3 travel request call (body trip, first)", Kind::CallSite, 94930, 0x16D48B0, 0x3CA, { 0xE8, 0xB1, 0x2B, 0x39, 0x00 }, 5, 102937, 0x1A67830 },
		{ "TT4 travel request call (body trip, second)", Kind::CallSite, 94930, 0x16D48B0, 0x6AF, { 0xE8, 0xCC, 0x28, 0x39, 0x00 }, 5, 102937, 0x1A67830 },
		{ "TT5 Land call (star map course)", Kind::CallSite, 94697, 0x16BBDE0, 0x7C6, { 0xE8, 0xC5, 0x26, 0x12, 0x00 }, 5, 97897, 0x17DEC70 },
		{ "TT6 travel request call (place trip)", Kind::CallSite, 102646, 0x1A28CD0, 0x179, { 0xE8, 0xE2, 0xE9, 0x03, 0x00 }, 5, 102937, 0x1A67830 },
		{ "T5 console queue drain call (pass)", Kind::CallSite, 99398, 0x1885CB0, 0x677, { 0xE8, 0x04, 0xCE, 0x61, 0x00 }, 5, 113579, 0x1EA3130 },
		{ "T1 block creation call", Kind::CallSite, 51387, 0x76DF30, 0x25A, { 0xE8, 0xD1, 0xDB, 0x13, 0x01 }, 5, 99803, 0x18ABD60 },
	};

	inline constexpr Group kGroups[kGroupCount] = {
		{ "S-reset", kR1, 2, kGroup_Reset, &kResetSet },
		{ "S-save", kSV1, 3, kGroup_Reset, &kSaveSet },
		{ "S-sites", kP1, 6, kGroup_Sites, &kSitesSet },
		{ "S-sites P7", kP7, 1, kGroup_Sites, nullptr },
		{ "S-create", kT2, 3, kGroup_Create, nullptr },
		{ "S-travel", kTT1, 6, kGroup_Travel, &kRouteSet },
		{ "S-land", kT5, 1, kGroup_Land, &kLandSet },
		{ "S-presence", kT1, 1, kGroup_Save, &kPresenceSet },
	};

	constexpr GroupIndex GroupOf(SeatIndex seat)
	{
		std::uint32_t g = 0;
		while (seat < kGroups[g].first || seat >= kGroups[g].first + kGroups[g].count) {
			++g;
		}
		return static_cast<GroupIndex>(g);
	}
}
