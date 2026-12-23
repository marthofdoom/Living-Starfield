#include "Tick.h"

#include "Log.h"
#include "SpineTables.h"

namespace ls::spine
{
	namespace
	{
		// 7.7: a body without human sites opens when its mission is done, and stays open.
		void OpenMissionBodies(TickContext& tick)
		{
			const std::vector<Mission>& missions = tick.store.World().missions;
			for (std::size_t i = 0; i < missions.size(); ++i) {
				if (!(tick.asked.missionsDone >> i & 1) || !(tick.store.Body(missions[i].body).flags & kBody_Closed)) {
					continue;
				}
				if (BodyRecord* const body = tick.store.WriteBody(missions[i].body)) {
					body->flags &= static_cast<std::uint16_t>(~kBody_Closed);
					Event e;
					e.hour = tick.hour;
					e.kind = kEvent_BodyOpened;
					e.body = body->body;
					tick.store.State().spine.Log(e);
					log::Line("LS spine: the mission of %s is done at hour %u: human sites may come there", kMissions[missions[i].row].name, tick.hour);
				}
			}
		}
		constexpr Rule kList[] = { { "mission bodies", 1, OpenMissionBodies } };
		static_assert(std::size(kMissions) <= 32);  // Asked::missionsDone
	}
	const Rules kRules{ kList, std::size(kList) };

	std::uint64_t NextRandom(save::World& world)
	{
		const auto          turn = [](std::uint64_t x, int k) { return (x << k) | (x >> (64 - k)); };
		const std::uint64_t a = world.random[0];
		std::uint64_t       b = world.random[1];
		const std::uint64_t result = a + b;
		b ^= a;
		world.random[0] = turn(a, 24) ^ b ^ (b << 16);
		world.random[1] = turn(b, 37);
		return result;
	}

	std::uint32_t RunTicks(Store& store, const Rules& rules, std::uint32_t until, const Asked& asked, std::uint64_t (*micros)(), std::uint64_t budgetUs)
	{
		save::World&        world = store.State().world;
		const std::uint64_t begun = micros();
		std::uint32_t       ran = 0;
		while (world.tickHour < until) {
			TickContext tick{ store, world, world.tickHour + 1, asked };
			for (std::size_t i = 0; i < rules.count; ++i) {
				if (tick.hour % rules.first[i].everyHours == 0) {
					rules.first[i].run(tick);
				}
			}
			world.tickHour = tick.hour;
			++ran;
			if (micros() - begun >= budgetUs) {
				break;
			}
		}
		return ran;
	}
}
