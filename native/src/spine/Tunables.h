#pragma once
#include <cstdint>

// Every rate of the war and presence simulation (Docs/PRESENCE-TIMESCALE.md 5 and 8), with its limits, and the rate
// of travel time (Docs/PLAN-STARTER.md 16.2). The clean-up time (Clock.h) and travel time (travel/Charge.h) read the table so
// far; the rules that come with the simulation read the rest. Times are universal hours unless the name says days.
namespace ls::spine
{
	struct Tunable
	{
		const char* name;
		float       min, max, def;
	};
	enum TunableIndex : std::uint32_t
	{
		// In-game settings of the simulation.
		kTune_WarPace = 0,
		kTune_PlayerImpact,
		kTune_PresencePace,
		kTune_MostWarHours,  // that one sleep or wait may pass; 0 = no limit, else 72 to 2,400
		// Clean-up after a change of holder.
		kTune_CleanupDays,  // local days of the body
		kTune_CleanupCap,
		// The war.
		kTune_StaffHours,
		kTune_Engagement,  // chance an hour
		kTune_LoserLosses,
		kTune_WinnerLosses,
		kTune_HoldShare,  // of a place's weight, to change hands
		kTune_WeightOutpost,
		kTune_WeightFacility,
		kTune_WeightComplex,
		kTune_WeightMega,
		kTune_SupplyReach,  // parsecs at which supply has fallen to 37%
		kTune_Upkeep,       // a day
		kTune_IncomeUnitedColonies,  // a day
		kTune_IncomeFreestar,
		kTune_IncomeCrimsonFleet,
		kTune_IncomeEcliptic,
		kTune_AttackOdds,
		kTune_Operations,        // new ones a day and faction
		kTune_ReinforcementCap,  // a day
		kTune_TroopHours,        // to arrive within reach
		kTune_TroopHoursFar,     // more for each fall of the reach to 37%
		kTune_MoraleHours,
		// Presence: time constants.
		kTune_MiningHours,
		kTune_SettlersArrive,
		kTune_SettlersLeave,
		kTune_SpacersGrow,
		// Travel time: the one thing of ours that moves the game's clock.
		kTune_JumpHoursPerLightYear,
		kTuneCount
	};

	// Where the document gives a default and no range, the range is a quarter to four times the default.
	inline constexpr Tunable kTunables[kTuneCount] = {
		{ "war pace", 0.25f, 3, 1 },
		{ "player impact", 0.5f, 2, 1 },
		{ "presence pace", 0.25f, 3, 1 },
		{ "most war hours of one rest", 0, 2400, 0 },
		{ "clean-up, local days", 0.5f, 3, 1 },
		{ "longest clean-up", 24, 2400, 72 },
		{ "staff decision", 6, 96, 24 },
		{ "engagement chance", 0.025f, 0.10f, 0.048f },
		{ "loser's losses", 0.05f, 0.20f, 0.10f },
		{ "winner's losses", 0.01f, 0.20f, 0.045f },
		{ "share to change hands", 0.51f, 0.80f, 0.60f },
		{ "weight of an outpost", 0.25f, 4, 1 },
		{ "weight of a facility", 0.75f, 12, 3 },
		{ "weight of a complex", 2, 32, 8 },
		{ "weight of a mega site", 5, 80, 20 },
		{ "supply reach", 5, 15, 9 },
		{ "upkeep", 0.01f, 0.03f, 0.018f },
		{ "income of the United Colonies", 2, 32, 8 },
		{ "income of the Freestar Collective", 1.5f, 24, 6 },
		{ "income of the Crimson Fleet", 1.5f, 24, 6 },
		{ "income of Ecliptic", 1.375f, 22, 5.5f },
		{ "odds wanted before an attack", 1.1f, 2.5f, 1.5f },
		{ "operations", 1, 5, 3 },
		{ "reinforcement cap", 0.5f, 3, 1.1f },
		{ "troops arrive", 1.5f, 24, 6 },
		{ "troops arrive, far", 2.5f, 40, 10 },
		{ "morale recovers", 62.5f, 1000, 250 },
		{ "mining grows", 75, 1200, 300 },
		{ "settlers arrive", 90, 1440, 360 },
		{ "settlers leave", 17.5f, 280, 70 },
		{ "spacers grow", 27.5f, 440, 110 },
		{ "jump hours per light-year", 0, 24, 1 },
	};
	constexpr bool InRange(const Tunable& t) { return t.min < t.max && t.min <= t.def && t.def <= t.max; }
	constexpr bool AllInRange()
	{
		for (const Tunable& t : kTunables) {
			if (!InRange(t)) {
				return false;
			}
		}
		return true;
	}
	static_assert(AllInRange());

	inline constexpr std::uint32_t kTickHours = 1;  // a rule cannot run more often: not tunable
}
