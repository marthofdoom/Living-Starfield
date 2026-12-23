#include "Watcher.h"

#include "Log.h"

#include <cstdio>
#include <cstring>

namespace ls::travel
{
	namespace
	{
		constexpr std::uint64_t kRouteMs = 10 * 60 * 1000;
	}

	// ---------------------------------------------------------------- the seats' side

	void Seen::Reset()
	{
		flights_ = flightThread_ = jumpThread_ = 0;
		stamp_ = count_ = 0;
	}

	void Seen::Flight(std::uint32_t thread)
	{
		flightThread_.store(thread, std::memory_order_relaxed);
		flights_.fetch_add(1, std::memory_order_acq_rel);
	}

	void Seen::Jump(std::uint32_t count, const void* entries, std::uint32_t thread)
	{
		if (!entries || count == 0 || count > kMostLegs) {
			return;
		}
		std::uint32_t stamp = stamp_.load(std::memory_order_relaxed);
		if ((stamp & 1) != 0 || !stamp_.compare_exchange_strong(stamp, stamp + 1, std::memory_order_acq_rel, std::memory_order_relaxed)) {
			return;  // another thread copies the same route now
		}
		std::atomic_thread_fence(std::memory_order_release);
		for (std::uint32_t i = 0; i < count; ++i) {
			std::uint64_t entry;
			std::memcpy(&entry, static_cast<const std::uint8_t*>(entries) + i * sizeof(entry), sizeof(entry));
			entries_[i].store(entry, std::memory_order_relaxed);
		}
		count_.store(count, std::memory_order_relaxed);
		jumpThread_.store(thread, std::memory_order_relaxed);
		stamp_.store(stamp + 2, std::memory_order_release);
	}

	bool Seen::Last(Route& route, std::uint32_t& stamp) const
	{
		const std::uint32_t before = stamp_.load(std::memory_order_acquire);
		if (before & 1) {
			return false;
		}
		Route r;
		r.count = count_.load(std::memory_order_relaxed);
		for (std::uint32_t i = 0; i < r.count && i < kMostLegs; ++i) {
			const std::uint64_t entry = entries_[i].load(std::memory_order_relaxed);
			r.entries[i] = { static_cast<std::uint32_t>(entry), static_cast<std::uint32_t>(entry >> 32) };  // star +0, body +4
		}
		std::atomic_thread_fence(std::memory_order_acquire);
		if (stamp_.load(std::memory_order_relaxed) != before) {
			return false;
		}
		route = r;
		stamp = before;
		return true;
	}

	// ---------------------------------------------------------------- the frame job's side

	void Watcher::Start(const Engine* engine, const Seen* seen, bool seats)
	{
		*this = Watcher{};
		if (engine) {
			engine_ = *engine;
			seen_ = seen;
			seats_ = seats;
			works_ = true;
		}
	}

	// The last known body is `body`; the candidate, the route and the "vanilla charged" flag are cleared.
	void Watcher::Take(std::uint32_t body, const World& world)
	{
		have_ = true;
		body_ = body;
		world_ = world;
		candidate_ = 0;
		haveRoute_ = false;
		flights_ = flightsNow_;
	}

	void Watcher::WatchRoute(std::uint64_t ms, bool log)
	{
		Route         route;
		std::uint32_t stamp = 0;
		if (seen_->Last(route, stamp) && stamp != stamp_) {
			stamp_ = stamp;
			route_ = route;
			routeMs_ = ms;
			haveRoute_ = true;
			if (log) {
				char text[kMostLegs * 18 + 1] = "";
				int  at = 0;
				for (std::uint32_t i = 0; i < route.count; ++i) {
					at += std::snprintf(text + at, sizeof(text) - static_cast<std::size_t>(at), " %08X/%08X", route.entries[i].star, route.entries[i].body);
				}
				log::Line("LS travel route tid=%u n=%u star/body%s", seen_->JumpThread(), route.count, text);
			}
		} else if (haveRoute_ && ms - routeMs_ > kRouteMs) {
			haveRoute_ = false;
		}
	}

	void Watcher::Frame(const Now& now)
	{
		if (!Due(now.ms)) {
			return;
		}
		polled_ = true;
		polledMs_ = now.ms;
		void* const player = *engine_.player;
		void* const calendar = *engine_.calendar;
		if (!now.tables || !player || !calendar || !*engine_.galaxy) {
			candidate_ = 0;
			return;
		}
		std::uint32_t body = 0;
		engine_.body(&body);
		flightsNow_ = seen_->Flights();  // after the body: a flight is counted before it arrives
		WatchRoute(now.ms, now.on);
		if (body == 0) {
			candidate_ = 0;
			return;
		}
		if (!have_ || now.world != world_) {
			Take(body, now.world);
			return;
		}
		if (body == body_ || game::At<std::uint8_t>(player, game::kPlayer_TravelPending) != 0) {
			candidate_ = 0;
			return;
		}
		if (body != candidate_) {
			candidate_ = body;
			return;
		}
		if (now.on) {
			Arrive(body, calendar);
		}
		Take(body, now.world);
	}

	Trip Watcher::Cost(std::uint32_t from, std::uint32_t to) const
	{
		Trip          trip;
		std::uint32_t oldStar = 0, newStar = 0;
		engine_.star(&oldStar, from);
		engine_.star(&newStar, to);
		if (oldStar == 0 || newStar == 0) {
			trip.why = "a body has no star";
			return trip;
		}
		trip.legs = 1;
		if (oldStar != newStar) {
			if (haveRoute_ && Usable(route_, newStar) && SumOfLegs(route_, oldStar, engine_.distance, trip.lightYears)) {
				trip.kind = "route";
				trip.legs = route_.count;
			} else {
				trip.kind = "straight";
				const double raw = engine_.distance(from, to, kLightYears);
				if (!Known(raw)) {
					trip.why = "the distance is not known";
					return trip;
				}
				trip.lightYears = raw;
			}
			trip.hours = JumpHours(trip.lightYears);
			return trip;
		}
		if (flightsNow_ != flights_) {
			trip.kind = "flown";  // the engine has charged it
			return trip;
		}
		trip.kind = "system";
		if (!seats_) {
			trip.why = "a flight cannot be told from a fast travel without the seats";
			return trip;
		}
		const double raw = engine_.distance(from, to, kThousandKm);
		if (!Known(raw)) {
			trip.why = "the distance is not known";
			return trip;
		}
		trip.metres = raw * kMetresPerUnit;
		trip.hours = FlightHours(trip.metres, game::LoadF(engine_.metresPerSecond), game::LoadF(engine_.spaceScale));
		return trip;
	}

	void Watcher::Arrive(std::uint32_t body, void* calendar)
	{
		Trip              trip = Cost(body_, body);
		const void* const timeScale = game::At<const void*>(calendar, game::kCalendar_TimeScale);
		const float       scale = timeScale ? game::LoadF(static_cast<const std::uint8_t*>(timeScale) + game::kGlobal_Value) : 0.0f;
		const float       seconds = RealSeconds(trip.hours, scale);
		if (!trip.why && trip.hours > 0 && !(seconds > 0)) {
			trip.why = Chargeable(trip.hours) ? "TimeScale is not above 0" : "more hours than a trip may cost";
		}
		log::Line("LS travel from=%08X to=%08X kind=%s ly=%.3f metres=%.0f legs=%u hours=%.4f timescale=%g%s%s", body_, body, trip.kind, trip.lightYears, trip.metres, trip.legs,
			trip.hours, static_cast<double>(scale), trip.why ? " not charged: " : "", trip.why ? trip.why : "");
		if (!trip.why && seconds > 0) {
			engine_.advance(calendar, seconds);
		}
	}
}
