#pragma once
// Dev build only (LS_DEV_DENSITYTEST), and HostTest: the observer seats, the console route, the landing call and the site check, as table rows.
#include "Checks.h"

namespace ls::dev
{
	enum : std::uint32_t
	{
		kSeat_T1 = 0,  // block creation call in the ContentPlacement module
		kSeat_T2,      // CreateSite call in 0x18AD2B0 (INFERRED: block creation)
		kSeat_T3,      // CreateSite call in 0x18AECC0 (INFERRED: planet scan)
		kSeat_T4,      // CreateSite call in 0x18BA850 (the player's arrival, with or without a ship)
		kSeat_T4b,     // the request count's one call, inside block creation
		kSeat_T5,      // the pass's one call of the console queue drain: the landing call runs right after it
		kSeatCount,
		kFn_ExecuteConsoleLine = kSeatCount,
		kData_ConsoleObject,
		kData_ConsoleQueued,
		kData_ConsoleDone,
		kFn_Land,
		kFn_PlanetOfBody,
		kData_PlanetState,
		kData_Player,
		kData_NullCellHandle,
		kData_PlanetContent,
		kData_MyGamesFolder,
		kData_LocalSavePath,
		kFn_PlaceOnPlanet,
		kFn_ForEachCell,
		kFn_ForEachRef,
		kFn_OverlayAt,
		kFn_Is3DLoaded,
		kData_TES,
		kRowCount
	};
	inline constexpr std::uint32_t kDevRangeCount = 40;

	extern const Seat  kRows[kRowCount];
	extern const Range kDevRanges[kDevRangeCount];
}
