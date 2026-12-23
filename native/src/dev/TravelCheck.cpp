// Dev build only (LS_DEV_DENSITYTEST): the log of check K12 (Docs/PLAN-STARTER.md 16.6). It only reads: where the player is,
// the clock, the travel request in the player's slot, and what the seats TT1 to TT6 saw. One line whenever one of them has
// changed, in observe mode too (then travel time itself does nothing).
#include "DevInternal.h"
#include "Log.h"
#include "TravelSeats.h"

#include <cstdio>
#include <cstring>

namespace ls::dev
{
	namespace
	{
		constexpr std::size_t kRequest = 0xA08;           // of the player, 0x98 bytes (0x1A20443)
		constexpr std::size_t kRequest_Target = 0x74;     // a reference handle, the null one = none (0x1A2043A)
		constexpr std::size_t kRequest_Distance = 0x7C;   // f32 (0x1A67966)

		struct State
		{
			std::uint32_t body = 0, target = 0, distance = 0, scale = 0, mark = 0, route = 0;
			std::uint8_t  pending = 0;
			bool          operator==(const State&) const = default;
		};
		constexpr const char* kMark[4] = { "none", "flight", "map", "jump" };
		bool          g_have = false;
		State         g_last;
		std::uint64_t g_lastMs = 0;

		std::uint32_t Bits(const void* base, std::size_t offset) { return game::At<std::uint32_t>(base, offset); }
		float         Number(std::uint32_t bits)
		{
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		}
	}

	TravelRoute g_travelRoute;

	void TravelTick(std::uint64_t ms)
	{
		const travel::Engine* const e = travel::Reads();
		if (!e || !g_travelRoute.nullTarget || ms - g_lastMs < travel::Watcher::kPollMs) {
			return;
		}
		g_lastMs = ms;
		const void* const player = *e->player;
		const void* const calendar = *e->calendar;
		const void* const scale = calendar ? game::At<const void*>(calendar, game::kCalendar_TimeScale) : nullptr;
		const void* const days = calendar ? game::At<const void*>(calendar, game::kCalendar_DaysPassed) : nullptr;
		if (!player || !scale || !days || !*e->galaxy) {
			return;
		}
		const travel::Seen& seen = travel::Trips();
		State               now;
		travel::Route       route;
		e->body(&now.body);
		now.target = Bits(player, kRequest + kRequest_Target);
		now.distance = Bits(player, kRequest + kRequest_Distance);
		now.pending = game::At<std::uint8_t>(player, game::kPlayer_TravelPending);
		now.scale = Bits(scale, game::kGlobal_Value);
		now.mark = seen.Newest();
		if (!seen.Last(route, now.route)) {
			now.route = g_last.route;
		}
		if (g_have && now == g_last) {
			return;
		}
		std::uint32_t star = 0;
		if (now.body) {
			e->star(&star, now.body);
		}
		log::Line("DT travel body=%08X was=%08X star=%08X days=%.5f timescale=%g pending=%u target=%s%08X distance=%08X marks=%u last=%s tid=%u routes=%u vanilla.metres=%.0f", now.body, g_last.body, star,
			static_cast<double>(Number(Bits(days, game::kGlobal_Value))), static_cast<double>(Number(now.scale)), now.pending, now.target == *g_travelRoute.nullTarget ? "none " : "", now.target,
			now.distance, now.mark >> 2, kMark[now.mark & 3], seen.Thread(), now.route / 2, *g_travelRoute.metres);
		if (now.route != g_last.route) {
			for (std::uint32_t i = 0; i < route.count; ++i) {
				log::Line("DT travel route %u of %u star=%08X body=%08X", i + 1, route.count, route.entries[i].star, route.entries[i].body);
			}
		}
		g_have = true;
		g_last = now;
	}
}
