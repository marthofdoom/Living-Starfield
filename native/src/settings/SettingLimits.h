#pragma once
#include <cmath>
#include <cstdint>

// (Named SettingLimits.h, not the plan's Limits.h: on Windows that name hides the C library's <limits.h>.)
// The options, their limits and what each one asks for (Docs/PLAN-DENSITY-CHANCES.md 2.2, 4.3; PLAN-STARTER.md 6.3).
// No OS calls: HostTest runs all of it, and fails when a min, max, step or default here differs from esm/ids.toml.
namespace ls::limits
{
	struct Option
	{
		const char*   edid;
		std::uint32_t local;  // local form id in LivingStarfield.esm
		float         min, max, step, def;
		bool          retired = false;  // its record is still in our file, the page does not show it: not read
	};

	enum OptionIndex : std::uint32_t
	{
		kOpt_SitesPerBlock = 0,
		kOpt_SpacingStandard,
		kOpt_SpacingPOI,
		kOpt_Chance0,  // nine chances, in the order of density/README.md
		kOpt_DensitySparse = kOpt_Chance0 + 9,  // steps of the presence bands (presence/Density.h)
		kOpt_DensitySettled,
		kOptionCount,
	};

	inline constexpr Option kOptions[kOptionCount] = {
		{ "LS_Density_SitesPerBlock", 0x000901, 4, 10, 1, 10, true },
		{ "LS_Spacing_Standard", 0x000902, 300, 600, 50, 300 },
		{ "LS_Spacing_POI", 0x000903, 300, 800, 50, 400 },
		{ "LS_Chance_Low_Uncivilized", 0x000904, 5, 90, 5, 25 },
		{ "LS_Chance_Medium_Uncivilized", 0x000905, 5, 90, 5, 35 },
		{ "LS_Chance_High_Uncivilized", 0x000906, 5, 90, 5, 70 },
		{ "LS_Chance_Low_Civilized", 0x000907, 5, 90, 5, 35 },
		{ "LS_Chance_Medium_Civilized", 0x000908, 5, 90, 5, 60 },
		{ "LS_Chance_High_Civilized", 0x000909, 5, 90, 5, 85 },
		{ "LS_Chance_Low_Settled", 0x00090A, 5, 90, 5, 50 },
		{ "LS_Chance_Medium_Settled", 0x00090B, 5, 90, 5, 75 },
		{ "LS_Chance_High_Settled", 0x00090C, 5, 90, 5, 90 },
		{ "LS_Density_Sparse", 0x000920, 1, 3, 1, 2 },
		{ "LS_Density_Settled", 0x000921, 4, 6, 1, 4 },
	};

	// Sites asked for per block (PLAN-ALPHA.md 3.5): fills 40 per landing area on Mars, not proven for 46 in a
	// thin biome. How many places come is the quotas' business.
	inline constexpr std::uint32_t kRequestsFull = 10;

	// The yes/no option of travel time (PLAN-STARTER.md 16.4), default yes.
	inline constexpr std::uint32_t kTravelTimeOption = 0x000914;
	inline constexpr const char*   kTravelTimeName = "LS_TravelTime";

	// Starfield.esm globals the options drive (type 0x0A, constant). Chances in kOptions order.
	inline constexpr std::uint32_t kGlobalSpacingStandard = 0x25ECD0;  // PCM_BlockCreationMinDensity_Standard
	inline constexpr std::uint32_t kGlobalSpacingPOI = 0x25ECD1;       // PCM_BlockCreationMinDensity_POI
	inline constexpr std::uint32_t kChanceGlobals[9] = { 0x00119C, 0x0011AA, 0x0011B4, 0x0011A2, 0x0011A7, 0x0011AD, 0x276752, 0x276751, 0x2EDF20 };
	inline constexpr const char*   kChanceNames[9] = {
		"PCM_BlockCreation_HabitabilityChance01_Low_Uncivilized", "PCM_BlockCreation_HabitabilityChance02_Medium_Uncivilized",
		"PCM_BlockCreation_HabitabilityChance03_High_Uncivilized", "PCM_BlockCreation_HabitabilityChance01_Low_Civilized",
		"PCM_BlockCreation_HabitabilityChance02_Medium_Civilized", "PCM_BlockCreation_HabitabilityChance03_High_Civilized",
		"PCM_BlockCreation_HabitabilityChance01_Low_Settled", "PCM_BlockCreation_HabitabilityChance02_Medium_Settled",
		"PCM_BlockCreation_HabitabilityChance03_High_Settled",
	};

	// The settled boost of PLAN-STARTER.md 6.3: 1.0 until a settled level exists, at most 1.1 later.
	inline constexpr double kBoost = 1.0;

	// The pair wait of PLAN-DENSITY-CHANCES.md 4.4 rule 7 and 8. Set both to 0 only when check C4 shows block creation on
	// the engine main thread.
	inline constexpr std::uint64_t kPairWaitFrames = 120;
	inline constexpr std::uint64_t kPairWaitMs = 2000;

	// Retention of the per-save files (PLAN-STARTER.md 3.6), per campaign: the newest files and every file younger than the
	// days stay; the rest goes to trash\, and from there only what is beyond the newest and older than the days is deleted.
	inline constexpr std::uint32_t kKeepFiles = 400, kKeepDays = 30;
	inline constexpr std::uint32_t kTrashKeepFiles = 400, kTrashKeepDays = 365;
	// A loaded save whose clock is ahead of its file by more than this was made without the DLL. Below it is what the clock
	// moves between the load and the first frame, and what a float of days can hold.
	inline constexpr double kDllAbsentDays = 15.0 / (24 * 60);

	// The site ledger (PLAN-STARTER.md 6.4, 6.5): the generated and quest sites touched most recently; never below 1,000.
	inline constexpr std::uint32_t kKeepSites = 2000;
	static_assert(kKeepSites >= 1000);
	inline constexpr std::uint32_t kKeepTombs = 4096;  // the newest that left at the limit
	// Kept sites that do not resolve after a load of a good file: up to the larger of the two, each is marked gone; more, and
	// nothing is marked and every site is kept.
	inline constexpr std::uint32_t kMissingSites = 3, kMissingPercent = 2;
	inline constexpr std::uint32_t kVanillaSavedOverlays = 100;  // uPlanetContentMaxSavedOverlays (0x4EA54)
	inline constexpr std::uint32_t kKeepEveryOverlay = 1000000;  // that setting and uLandingKeepBufferSize without the guards (5.6)

	// A store that has to be made again this often within kFightWindowMs means another writer: logged once per target.
	inline constexpr std::uint32_t kFightRewrites = 5;
	inline constexpr std::uint64_t kFightWindowMs = 60000;

	// The nearest valid step: clamped to [min, max], rounded to the step grid. A value that is not a number gives the
	// default. `exact` is false when the value had to be moved (logged once per value).
	struct Snapped
	{
		float value;
		bool  exact;
	};
	inline Snapped Snap(const Option& o, float v)
	{
		if (!std::isfinite(v)) {
			return { o.def, false };
		}
		const float c = v < o.min ? o.min : (v > o.max ? o.max : v);
		const float k = std::round((c - o.min) / o.step);
		float       s = o.min + k * o.step;
		if (s > o.max) {
			s = o.max;
		}
		return { s, s == v };
	}

	// Chance option (percent) -> stored global value: min(99, round(percent x boost)) - 1, never below 0 or above 98
	// (the roll is 0-99 tested with <=, so a stored N gives N + 1 percent).
	// Rounding rule: a half rounds up (85 x 1.1 = 93.5 -> 94, stored 93). The product is taken in double and 1e-9 is
	// added before the floor, so a product whose decimal value ends in exactly .5 but lands just below it in binary still
	// rounds up, however the boost was computed (HostTest compares every step with the integer (p x 11 + 5) / 10).
	inline float StoredChance(float percent, double boost)
	{
		const double product = static_cast<double>(percent) * boost;
		long         effective = std::isfinite(product) && product > -1000.0 && product < 1000.0 ? static_cast<long>(std::floor(product + 0.5 + 1e-9))
		                                                                                    : (product > 0 ? 99 : 1);
		if (effective > 99) {
			effective = 99;
		}
		if (effective < 1) {
			effective = 1;
		}
		return static_cast<float>(effective - 1);
	}

	struct Targets
	{
		std::uint32_t maxRequests, minRequests, maxPoints;
		float         perScan, spacingStandard, spacingPOI;
		float         chance[9];
	};

	// From snapped option values (kOptions order). N requests -> (N, N - 2, 3N, 0.8N); the gap of 2 keeps Min below Max
	// (Min equal to Max is the unbounded count of finding 3).
	inline Targets Compute(const float (&v)[kOptionCount], double boost = kBoost)
	{
		Targets             t{};
		const std::uint32_t n = kRequestsFull;
		t.maxRequests = n;
		t.minRequests = n - 2;
		t.maxPoints = 3 * n;
		t.perScan = static_cast<float>(4 * n) / 5.0f;  // the float nearest 0.8 x N
		t.spacingStandard = v[kOpt_SpacingStandard];
		t.spacingPOI = v[kOpt_SpacingPOI];
		for (int i = 0; i < 9; ++i) {
			t.chance[i] = StoredChance(v[kOpt_Chance0 + i], boost);
		}
		return t;
	}

	inline Targets Defaults()
	{
		float v[kOptionCount];
		for (std::uint32_t i = 0; i < kOptionCount; ++i) {
			v[i] = kOptions[i].def;
		}
		return Compute(v);
	}
}
