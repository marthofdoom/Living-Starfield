#pragma once
#include "Store.h"

#include <cstddef>
#include <cstdint>

// The tick of the world: one per universal hour, however the hour went by (Docs/PLAN-STARTER.md 7.4). No OS call, no engine
// call: what a rule needs of the engine is asked before and handed in. The random generator lives in the save (WRLD), so
// missed hours caught up in one go, over frames or over saves and loads give the same world.
namespace ls::spine
{
	struct Asked  // of the engine, in the frame of the ticks
	{
		std::uint32_t missionsDone = 0;  // one bit per row of Tables::missions
	};
	struct TickContext
	{
		Store&        store;
		save::World&  world;
		std::uint32_t hour;  // the universal hour this tick stands for
		const Asked&  asked;
	};
	struct Rule
	{
		const char*   name;
		std::uint32_t everyHours;  // runs in the hours that this divides
		void (*run)(TickContext& tick);
	};
	struct Rules
	{
		const Rule* first = nullptr;
		std::size_t count = 0;
	};
	// Of this stage: the mission bodies. The simulation (sim_version 1) adds its own here, not to the driver.
	extern const Rules kRules;

	// xoroshiro128+ (public domain), state in WRLD.
	std::uint64_t NextRandom(save::World& world);

	inline constexpr std::uint64_t kTickBudgetUs = 1000;  // a frame
	// Runs the hours after world.tickHour up to `until`, as many as fit into the budget, at least one. Returns how many ran.
	std::uint32_t RunTicks(Store& store, const Rules& rules, std::uint32_t until, const Asked& asked, std::uint64_t (*micros)(), std::uint64_t budgetUs = kTickBudgetUs);
}
