#pragma once
// Dev build only (LS_DEV_DENSITYTEST), and HostTest: the dev build's own seats (T2 to T4 are release seats, core/SeatTable.h), the console route, the landing call and the site check, as table rows.
#include "Checks.h"

namespace ls::dev
{
	enum : std::uint32_t
	{
		kSeat_T1 = 0,  // block creation call in the ContentPlacement module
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
		kFn_PlaceOnPlanet,
		kFn_ForEachCell,
		kFn_ForEachRef,
		kFn_OverlayAt,
		kFn_Is3DLoaded,
		kData_TES,
		kData_NullTarget,
		kData_FlightMetres,
		kFn_SetScanned,
		kRowCount
	};
	inline constexpr std::uint32_t kDevRangeCount = 39;

	extern const Seat  kRows[kRowCount];
	extern const Range kDevRanges[kDevRangeCount];
}
