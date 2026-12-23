#include "Watcher.h"

#include "Log.h"

#include <cstdio>

namespace ls::travel
{
	// ---------------------------------------------------------------- the seats' side

	void Seen::Reset()
	{
		newest_ = thread_ = 0;
		stamp_ = count_ = 0;
	}

	void Seen::Mark(Kind kind, std::uint32_t thread)
	{
		thread_.store(thread, std::memory_order_relaxed);
		std::uint32_t mark = newest_.load(std::memory_order_relaxed);
		while (!newest_.compare_exchange_weak(mark, (mark | 3) + 1 + kind, std::memory_order_acq_rel, std::memory_order_relaxed)) {
		}
	}

	void Seen::Jump(const Route& route, std::uint32_t thread)
	{
		std::uint32_t stamp = stamp_.load(std::memory_order_relaxed);
		if (route.count != 0 && route.count <= kMostLegs && (stamp & 1) == 0 &&
			stamp_.compare_exchange_strong(stamp, stamp + 1, std::memory_order_acq_rel, std::memory_order_relaxed)) {
			std::atomic_thread_fence(std::memory_order_release);
			for (std::uint32_t i = 0; i < route.count; ++i) {
				entries_[i].store(route.entries[i].star | std::uint64_t{ route.entries[i].body } << 32, std::memory_order_relaxed);
			}
			count_.store(route.count, std::memory_order_relaxed);
			stamp_.store(stamp + 2, std::memory_order_release);
		}
		Mark(kJump, thread);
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

	void Watcher::Start(const Engine* engine, const Seen* seen, bool seats, Charged charged)
	{
		*this = Watcher{};
		if (engine) {
			engine_ = *engine;
			seen_ = seen;
			seats_ = seats;
			charged_ = charged;
			works_ = true;
		}
	}

	void Watcher::Forget()
	{
		started_ = flown_ = haveRoute_ = false;
		idle_ = 0;
	}

	// The last known body is `body`; the candidate and everything seen of a trip are cleared.
	void Watcher::Take(std::uint32_t body)
	{
		have_ = true;
		body_ = body;
		candidate_ = 0;
		Forget();
	}

	// What the seats have seen since the last poll. The newest mark counts: a flight that led to no other body (to a station in
	// orbit) does not make the next trip a flown one.
	void Watcher::Notice(bool log)
	{
		const std::uint32_t mark = seen_->Newest();
		if (mark == mark_) {
			return;
		}
		mark_ = mark;
		idle_ = 0;
		flown_ = Seen::KindOf(mark) == Seen::kFlight;
		started_ |= !flown_;
		Route         route;
		std::uint32_t stamp = 0;
		if (seen_->Last(route, stamp) && stamp != stamp_) {
			stamp_ = stamp;
			route_ = route;
			haveRoute_ = true;
			if (log) {
				char text[kMostLegs * 18 + 1] = "";
				int  at = 0;
				for (std::uint32_t i = 0; i < route.count; ++i) {
					at += std::snprintf(text + at, sizeof(text) - static_cast<std::size_t>(at), " %08X/%08X", route.entries[i].star, route.entries[i].body);
				}
				log::Line("LS travel route tid=%u n=%u star/body%s", seen_->Thread(), route.count, text);
			}
		}
	}

	void Watcher::Frame(const Now& now)
	{
		if (!Due(now.ms, now.saving)) {
			return;
		}
		const bool scheduled = Scheduled(now.ms);
		if (scheduled) {
			polled_ = true;
			polledMs_ = now.ms;
		}
		void* const player = *engine_.player;
		void* const calendar = *engine_.calendar;
		if (!player || !calendar || !*engine_.galaxy) {
			candidate_ = 0;
			return;
		}
		if (!now.tables) {
			candidate_ = 0;
			noTables_ += scheduled && noTables_ <= kTablePolls;
			if (noTables_ == kTablePolls) {
				++noTables_;
				log::Line("LS !!!! no travel time: the tables of the galaxy are empty");
			}
			return;
		}
		std::uint32_t body = 0;
		engine_.body(&body);
		Notice(now.on);  // after the body: a flight is marked before it arrives
		if (now.world != world_ || *engine_.galaxy != galaxy_ || calendar != calendar_) {
			world_ = now.world;
			galaxy_ = *engine_.galaxy;
			calendar_ = calendar;
			have_ = false;
			candidate_ = 0;
		}
		if (!have_) {
			Forget();
		}
		// An arrival asks for the autosave after the player has been moved, and the save waits a few frames: the trip is charged
		// before it, on two frames in a row. Not on one: the request can stay set for long (a scene that blocks saving).
		const bool before = now.saving && have_ && (started_ || charged_ == Charged::EveryMove);
		if (!scheduled && !before) {
			return;
		}
		if (body == 0 || game::At<std::uint8_t>(player, game::kPlayer_TravelPending) != 0) {
			candidate_ = 0;
			return;
		}
		if (have_ && body == body_) {
			candidate_ = 0;
			idle_ += scheduled;
			if (idle_ >= kIdlePolls) {
				Forget();
			}
			return;
		}
		if (body != candidate_) {
			candidate_ = body;
			return;
		}
		if (have_ && now.on) {
			Arrive(body, calendar);
		}
		Take(body);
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
		if (oldStar == newStar && flown_) {
			trip.kind = "flown";  // the engine has charged it
			return trip;
		}
		if (!started_ && charged_ == Charged::StarMapOnly) {
			trip.kind = "moved";
			trip.why = seats_ ? "the player has not started it" : "without the seats it is not known who started it";
			return trip;
		}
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
