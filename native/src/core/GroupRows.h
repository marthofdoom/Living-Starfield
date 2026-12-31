#pragma once
#include "Checks.h"

// The rows that one check group needs beside its seats (Docs/PLAN-STARTER.md 10.1): engine functions, globals and code
// that only this group relies on. A miss leaves out the group; the rows of Checks.h stand the whole plugin down.
namespace ls
{
	struct RowSet
	{
		const Seat*   rows;
		std::uint32_t rowCount;
		const Range*  ranges;
		std::uint32_t rangeCount;
	};

	// Checks every row and hands each one's line to `each(ok, line)`. True when all are good.
	template <class Each>
	bool VerifySet(const RowSet& set, const AddressLibrary& library, const ImageView& image, Each&& each)
	{
		bool good = true;
		char line[400];
		for (std::uint32_t i = 0; i < set.rowCount; ++i) {
			const bool ok = VerifySeat(set.rows[i], library, image, line, sizeof(line));
			each(ok, static_cast<const char*>(line));
			good &= ok;
		}
		for (std::uint32_t i = 0; i < set.rangeCount; ++i) {
			const bool ok = VerifyRange(set.ranges[i], library, image, line, sizeof(line));
			each(ok, static_cast<const char*>(line));
			good &= ok;
		}
		return good;
	}

	// Group S-reset (ResetRows.cpp): the two calls of a full reset, which releases every form and loads all plugins again.
	enum ResetRow : std::uint32_t
	{
		kFn_ReleaseForms = 0,
		kFn_LoadPlugins,
		kResetRowCount
	};
	inline constexpr std::uint32_t kResetRangeCount = 3;
	extern const Seat              kResetRows[kResetRowCount];
	extern const Range             kResetRanges[kResetRangeCount];
	extern const RowSet            kResetSet;

	// Group S-save: the per-save file.
	enum SaveRow : std::uint32_t
	{
		kFn_FileOfId = 0,
		kFn_LocalToRuntime,
		kData_Calendar,
		kData_MyGamesFolder,  // char[0x104], UTF-8, ends with a backslash
		kData_LocalSavePath,  // const char*
		kSaveRowCount
	};
	inline constexpr std::uint32_t kSaveRangeCount = 9;
	extern const Seat              kSaveRows[kSaveRowCount];
	extern const Range             kSaveRanges[kSaveRangeCount];
	extern const RowSet            kSaveSet;

	// Group "notice": the player message. No seat.
	enum NoticeRow : std::uint32_t
	{
		kFn_MakeString = 0,
		kFn_NoticeSource,
		kFn_SendEvent,
		kFn_ReleaseString,
		kData_NoticeVtable,
		kData_PlayerPointer,
		kNoticeRowCount
	};
	inline constexpr std::uint32_t kNoticeRangeCount = 1;
	extern const Seat              kNoticeRows[kNoticeRowCount];
	extern const Range             kNoticeRanges[kNoticeRangeCount];
	extern const RowSet            kNoticeSet;

	// Group S-sites and the site ledger (SiteRows.cpp): the engine's site manager, its records, its map markers.
	enum SiteRow : std::uint32_t
	{
		kFn_RemoveOne = 0,
		kFn_CanRemove,
		kFn_ManagerLock,
		kFn_ManagerUnlock,
		kFn_OverlayAt,
		kFn_WorldOfRef,
		kFn_PlanetForm,
		kFn_MarkerData,
		kFn_WalkLocation,
		kFn_ScanState,
		kFn_DiscoveredSource,
		kFn_ScannedSource,
		kFn_AddSink,
		kData_SiteManager,
		kData_PlanetState,
		kData_SitePlayer,
		kData_MarkerType,
		kSiteRowCount
	};
	inline constexpr std::uint32_t kSiteRangeCount = 23;
	extern const Seat              kSiteRows[kSiteRowCount];
	extern const Range             kSiteRanges[kSiteRangeCount];
	extern const RowSet            kSitesSet;

	// The two settings of 5.4 and 5.6. A miss leaves both alone and nothing else changes.
	enum CountRow : std::uint32_t
	{
		kData_MaxSavedOverlays = 0,
		kData_LandingKeepBuffer,
		kCountRowCount
	};
	inline constexpr std::uint32_t kCountRangeCount = 4;
	extern const Seat              kCountRows[kCountRowCount];
	extern const Range             kCountRanges[kCountRangeCount];
	extern const RowSet            kCountSet;

	// The marker of a site that is built again (SiteRows.cpp): three functions behind Papyrus natives. A miss leaves such markers
	// unknown and nothing else changes.
	enum MarkerRow : std::uint32_t
	{
		kFn_ShowMarker = 0,
		kFn_AllowTravel,
		kFn_DiscoverMarker,
		kMarkerRowCount
	};
	inline constexpr std::uint32_t kMarkerRangeCount = 5;
	extern const Seat              kMarkerRows[kMarkerRowCount];
	extern const Range             kMarkerRanges[kMarkerRangeCount];
	extern const RowSet            kMarkerSet;

	// The world state (SpineRows.cpp): the bodies and systems, the day length, the quests of the mission bodies. No seat.
	enum SpineRow : std::uint32_t
	{
		kFn_WalkForms = 0,
		kFn_StarOfBody,
		kFn_ParentOfBody,
		kFn_SurfaceOfBody,
		kFn_BodyKeywords,
		kFn_ReleaseComponent,
		kFn_DayLength,
		kFn_ComponentStore,
		kFn_Distance,
		kFn_SpinePlanetForm,
		kData_Galaxy,
		kData_SpinePlanetState,
		kData_SpineCalendar,
		kSpineRowCount
	};
	inline constexpr std::uint32_t kSpineRangeCount = 20;
	extern const Seat              kSpineRows[kSpineRowCount];
	extern const Range             kSpineRanges[kSpineRangeCount];
	extern const RowSet            kSpineSet;

	// Group S-travel (TravelRows.cpp): what the thunks of TT2 and TT6 read, and why they may; what TT1's rests on.
	enum RouteRow : std::uint32_t
	{
		kData_RouteCount = 0,
		kData_RouteEntries,
		kData_RoutePlayer,
		kRouteRowCount
	};
	inline constexpr std::uint32_t kRouteRangeCount = 8;
	extern const Seat              kRouteRows[kRouteRowCount];
	extern const Range             kRouteRanges[kRouteRangeCount];
	extern const RowSet            kRouteSet;

	// Travel time in the frame job: where the player is, the clock, the settings of the flight's rule, a yes/no option. No
	// seat; the distances and the stars are rows of the world state. A miss: no travel time, nothing else changes.
	enum TravelRow : std::uint32_t
	{
		kFn_CurrentBody = 0,
		kFn_AdvanceClock,
		kData_TravelPlayer,
		kData_FlightTimeScale,  // f32, the value of fSpaceshipFarTravelTimePassedScale
		kData_SpaceTimeScale,   // f32, the value of fCalendarTimeScaleSpace
		kTravelRowCount
	};
	inline constexpr std::uint32_t kTravelRangeCount = 14;
	extern const Seat              kTravelRows[kTravelRowCount];
	extern const Range             kTravelRanges[kTravelRangeCount];
	extern const RowSet            kTravelSet;

	// Group S-land (LandRows.cpp): the landing call, the state it needs, and the pass's console drain it runs behind (seat T5).
	enum LandRow : std::uint32_t
	{
		kFn_Land = 0,
		kFn_PlanetOfBody,
		kData_LandPlanetState,
		kData_LandPlayer,
		kData_NullCellHandle,
		kData_ConsoleObject,
		kLandRowCount
	};
	inline constexpr std::uint32_t kLandRangeCount = 14;
	extern const Seat              kLandRows[kLandRowCount];
	extern const Range             kLandRanges[kLandRangeCount];
	extern const RowSet            kLandSet;

	// Group S-presence (PresenceRows.cpp): the quotas and children of the nodes that sites are placed by, and conditions in memory.
	enum PresenceRow : std::uint32_t
	{
		kFn_ReadQuota = 0,
		kFn_ReleaseQuota,
		kFn_TakeChild,
		kFn_AddChild,
		kFn_OwnLimits,
		kData_NodeVtable,
		kData_ConditionVtable,
		kData_BlockPlanetState,
		kPresenceRowCount
	};
	inline constexpr std::uint32_t kPresenceRangeCount = 42;
	extern const Seat              kPresenceRows[kPresenceRowCount];
	extern const Range             kPresenceRanges[kPresenceRangeCount];
	extern const RowSet            kPresenceSet;

	// The game's own fast-travel rules, for a trip to a site (RuleRows.cpp, travel/Rules.h). Policy "log and follow": these rows are
	// Kind::Followed, so VerifySet looks at the addresses only, and travel::FollowRules says what changed bytes mean.
	enum RuleRow : std::uint32_t
	{
		// Functions, by their first bytes.
		kRule_Allowed = 0,
		kRule_DestinationOpen,
		kRule_OrbitControl,
		kRule_TravelControl,
		kRule_CourseMake,
		kRule_CourseEnd,
		kRule_CourseAdd,
		kRule_CourseCost,
		kRule_CourseCopy,
		kRule_Undock,
		kRule_Pay,
		kRule_FuelShip,
		kRule_CurrentBody,
		kRule_RefOfHandle,
		kRule_RefRelease,
		kRule_FreeText,
		kRule_Incursion,
		kRule_ShipPart,
		kRule_PartPower,
		kRule_ShipOf,
		kRule_InSpace,
		kRule_ShipJumps,
		kRule_ShipDocked,
		kRule_Land,
		kRule_HomeShip,
		kRule_FormOfBody,
		kRule_GravJumpEvent,
		kRule_FarTravelSource,
		kRule_SendEvent,
		// The ones above are called by this plugin; these run inside them and carry a rule of the trip.
		kRule_CountShip,
		kRule_CountJumps,
		kRule_OnTheWay,
		kRule_JumpRange,
		kRule_FuelRate,
		kRule_FuelRange,
		kRule_LightYears,
		kRule_Explored,
		kRule_CourseStart,
		kRule_CoursePath,
		kRule_LegsWithin,
		kRule_ClosedList,
		kRule_LocksNear,
		kRule_LocksPlayer,
		kRule_LocksOther,
		kRule_TakeFuel,
		kRule_MayBeHome,
		kRule_MakeHome,
		kRuleEntryCount,
		// The star map's calls of four of them, and its branch on the first one's answer.
		kRule_SiteAllowed = kRuleEntryCount,
		kRule_SiteBranch,
		kRule_SiteAdd,
		kRule_SiteCost,
		kRule_SitePay,
		// The game's calls of the first one for a landing from the orbit: three of the surface map, one of the HUD.
		kRule_OrbitFree,
		kRule_OrbitPlace,
		kRule_OrbitMarker,
		kRule_OrbitHud,
		// Data.
		kRule_Controls,
		kRule_LastShip,
		kRule_Cruise,
		kRule_GravPart,
		kRule_TextClosed,
		kRule_TextIncursion,
		kRule_TextGravJump,
		kRule_TextFarTravel,
		kRule_TextPower,
		kRule_FarTravelVtable,
		kRuleRowCount
	};
	inline constexpr std::uint32_t kRuleRangeCount = 31;  // the four rows from kRule_OrbitFree on lie in four of them
	extern const Seat              kRuleRows[kRuleRowCount];
	extern const Range             kRuleRanges[kRuleRangeCount];
	extern const RowSet            kRuleSet;

	// The five functions that run the player's own trip, whole: a change anywhere in them may switch a limit off. Their bytes as one
	// number (FNV-1a, 64 bit), with zeros in the places that are looked at by themselves: the rows kRule_SiteAllowed to kRule_SitePay
	// and our own seat TT5.
	struct WholeCode
	{
		const char*   name;
		std::uint32_t id;
		std::uint32_t rva;
		std::uint32_t size;  // to the end of its last part (.pdata)
		std::uint64_t hash;
	};
	inline constexpr std::uint32_t kRuleWholeCount = 5;
	extern const WholeCode         kRuleWholes[kRuleWholeCount];
	// The count of the fuel and the range runs inside the ones we call: what a mod changes in the middle of it holds for our trips by
	// itself. So this one is for the log only. Zeros in its first bytes, which the row kRule_CountJumps looks at.
	extern const WholeCode kRuleInside;

	// The game's own switch that stops saves (RuleRows.cpp): set when a landing was refused halfway. Optional: without it that alone.
	inline constexpr std::uint32_t kSaveHoldRangeCount = 8;
	extern const Range             kSaveHoldRanges[kSaveHoldRangeCount];
	extern const RowSet            kSaveHoldSet;
}
