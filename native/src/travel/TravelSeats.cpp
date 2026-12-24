#include "TravelSeats.h"

#include "GroupRows.h"
#include "LandSeats.h"
#include "Log.h"
#include "Options.h"

#include <atomic>
#include <cstring>

namespace ls::travel
{
	namespace
	{
		std::uintptr_t g_base = 0;
		Seen           g_seen;
		Watcher        g_watcher;
		Engine         g_engine;
		bool           g_works = false, g_optionSaid = false;

		// Off when the record is not there: a LivingStarfield.esm from before the option.
		bool On()
		{
			bool       yes = false;
			const auto read = options::ReadYesNo(limits::kTravelTimeOption, yes);
			if (read != options::Read::Ok && !g_optionSaid) {
				g_optionSaid = true;
				log::Line("LS !!!! no travel time: the option %s is %s", limits::kTravelTimeName, read == options::Read::Missing ? "not there" : "not a yes/no option");
			}
			return read == options::Read::Ok && yes;
		}
	}

	void OnFlightCharged(std::uint32_t thread) { g_seen.Mark(Seen::kFlight, thread); }
	void OnMapTrip(std::uint32_t thread) { g_seen.Mark(Seen::kMap, thread); }

	namespace
	{
		const void*   RouteAt() { return *reinterpret_cast<const void* const volatile*>(g_base + kRouteRows[kData_RouteEntries].At()); }
		std::uint32_t RouteCount() { return game::Load32(reinterpret_cast<const void*>(g_base + kRouteRows[kData_RouteCount].At())); }
	}

	Plotted BeforeJump()
	{
		Plotted             p;
		const std::uint32_t count = RouteCount();
		p.entries = count ? RouteAt() : nullptr;
		const void* const player = *reinterpret_cast<const void* const volatile*>(g_base + kRouteRows[kData_RoutePlayer].At());
		// The engine's own test for "the player flies a ship" (0x21159C4). Another ship's jump may run beside the engine's change
		// of the route; so it is not touched for one while the player walks, and a route that has changed meanwhile is not kept.
		if (p.entries && count <= kMostLegs && player && (game::Load32(static_cast<const std::uint8_t*>(player) + game::kPlayer_Flags) & game::kPlayer_Pilots) != 0) {
			std::memcpy(p.route.entries, p.entries, count * sizeof(Entry));
			std::atomic_thread_fence(std::memory_order_acquire);
			p.route.count = RouteAt() == p.entries && RouteCount() == count ? count : 0;
		}
		return p;
	}

	void AfterJump(const Plotted& before, std::uint32_t thread)
	{
		if (before.entries && RouteAt() == nullptr) {
			g_seen.Jump(before.route, thread);
		}
	}

	void Reset(std::uintptr_t base)
	{
		g_base = base;
		g_seen.Reset();
		g_watcher.Start(nullptr, nullptr, false);
		g_works = g_optionSaid = false;
	}

	void Start(std::uintptr_t base, bool works, bool seats)
	{
		g_works = works;
		if (!works) {
			g_watcher.Start(nullptr, nullptr, false);
			return;
		}
		const auto at = [&](TravelRow row) { return base + kTravelRows[row].At(); };
		const auto spine = [&](SpineRow row) { return base + kSpineRows[row].At(); };
		Engine&    e = g_engine;
		e.body = reinterpret_cast<game::CurrentBodyFn>(at(kFn_CurrentBody));
		e.star = reinterpret_cast<game::BodyOfBodyFn>(spine(kFn_StarOfBody));
		e.distance = reinterpret_cast<game::DistanceFn>(spine(kFn_Distance));
		e.advance = reinterpret_cast<game::AdvanceClockFn>(at(kFn_AdvanceClock));
		e.player = reinterpret_cast<void* const*>(at(kData_TravelPlayer));
		e.calendar = reinterpret_cast<void* const*>(spine(kData_SpineCalendar));
		e.galaxy = reinterpret_cast<void* const*>(spine(kData_Galaxy));
		e.metresPerSecond = reinterpret_cast<const void*>(at(kData_FlightTimeScale));
		e.spaceScale = reinterpret_cast<const void*>(at(kData_SpaceTimeScale));
		g_watcher.Start(&e, &g_seen, seats);
		if (!seats) {
			log::Line(kCharged == Charged::StarMapOnly ? "LS !!!! no travel time in this session: the seat group S-travel is not installed" :
			                                             "LS !!!! travel time only between systems in this session: the seat group S-travel is not installed");
		}
	}

	void OnReset()
	{
		g_watcher.OnReset();
		OtherWorld();
	}

	void Frame(std::uint64_t ms, bool tables, std::uint32_t loads, std::uint32_t states, bool saving)
	{
		WatchTrips({ loads, states }, ms);  // before a save that this arrival asks for
		if (g_watcher.Due(ms, saving)) {
			g_watcher.Frame({ { loads, states }, ms, On(), tables, saving });
		}
	}

	const Seen&   Trips() { return g_seen; }
	const Engine* Reads() { return g_works ? &g_engine : nullptr; }
}
