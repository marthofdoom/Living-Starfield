#include "TravelSeats.h"

#include "GroupRows.h"
#include "Log.h"
#include "Options.h"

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

	void OnFlightCharged(std::uint32_t thread) { g_seen.Flight(thread); }

	void OnJump(std::uint32_t thread)
	{
		const auto* const count = reinterpret_cast<const void*>(g_base + kRouteRows[kData_RouteCount].At());
		const auto* const entries = reinterpret_cast<const void*>(g_base + kRouteRows[kData_RouteEntries].At());
		g_seen.Jump(game::Load32(count), *static_cast<const void* const volatile*>(entries), thread);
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
	}

	void OnReset() { g_watcher.OnReset(); }

	void Frame(std::uint64_t ms, bool tables, std::uint32_t loads, std::uint32_t states)
	{
		if (g_watcher.Due(ms)) {
			g_watcher.Frame({ { loads, states }, ms, On(), tables });
		}
	}

	const Seen&   Trips() { return g_seen; }
	const Engine* Reads() { return g_works ? &g_engine : nullptr; }
}
