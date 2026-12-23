#pragma once
#include "Charge.h"
#include "Game.h"

#include <atomic>
#include <cstdint>

// Travel time (Docs/PLAN-STARTER.md 16.3): sees that the player is at another planet or moon and moves the clock by what the
// trip costs, unless the engine has charged it. No OS call; the engine is reached through the pointers of Engine only, so
// HostTest runs it on stand-ins. TravelSeats.cpp puts it into the DLL.
namespace ls::travel
{
	// What the two seats leave for the frame job. Written on whatever thread the engine calls them on.
	class Seen
	{
	public:
		void Reset();

		// TT1: the engine has charged a flight inside a system.
		void          Flight(std::uint32_t thread);
		std::uint32_t Flights() const { return flights_.load(std::memory_order_acquire); }

		// TT2: a ship jumps; the route is the player's. No lock and no wait: when two threads come at once, one copy is made.
		void Jump(std::uint32_t count, const void* entries, std::uint32_t thread);
		// The last route copied and its stamp (0 = none yet). False: one is being written, ask again at the next poll.
		bool Last(Route& route, std::uint32_t& stamp) const;

		std::uint32_t FlightThread() const { return flightThread_.load(std::memory_order_relaxed); }
		std::uint32_t JumpThread() const { return jumpThread_.load(std::memory_order_relaxed); }

	private:
		std::atomic<std::uint32_t> flights_{ 0 };
		std::atomic<std::uint32_t> flightThread_{ 0 }, jumpThread_{ 0 };
		std::atomic<std::uint32_t> stamp_{ 0 };  // odd while a route is written
		std::atomic<std::uint32_t> count_{ 0 };
		std::atomic<std::uint64_t> entries_[kMostLegs]{};
	};

	struct Engine
	{
		game::CurrentBodyFn  body = nullptr;
		game::BodyOfBodyFn   star = nullptr;
		game::DistanceFn     distance = nullptr;
		game::AdvanceClockFn advance = nullptr;
		// Null or pointing to null while the game resets: read again at every poll. The engine's function for the current body
		// reads the player without a test for null (0x17E262C).
		void* const* player = nullptr;
		void* const* calendar = nullptr;
		void* const* galaxy = nullptr;
		const void*  metresPerSecond = nullptr;  // f32, fSpaceshipFarTravelTimePassedScale
		const void*  spaceScale = nullptr;       // f32, fCalendarTimeScaleSpace
	};

	struct World  // changes with every load begun and every campaign or state made: no trip leads from one to another
	{
		std::uint32_t loads = 0, states = 0;
		bool          operator==(const World&) const = default;
	};
	struct Now
	{
		World         world;
		std::uint64_t ms = 0;
		bool          on = false;      // the option
		bool          tables = false;  // the galaxy's tables are there (7.2)
	};

	struct Trip
	{
		const char*   kind = "none";  // route, straight: between stars; system, flown: inside one
		const char*   why = nullptr;  // why nothing is charged for it, null = the hours are right
		double        lightYears = 0, metres = 0, hours = 0;
		std::uint32_t legs = 0;
	};

	class Watcher
	{
	public:
		// `engine` null: no travel time in this session. `seats`: the group S-travel is installed; without it a flight cannot be
		// told from a fast travel, and nothing inside a system is charged.
		void Start(const Engine* engine, const Seen* seen, bool seats);
		void OnReset() { have_ = false; }  // a game reset has ended
		bool Due(std::uint64_t ms) const { return works_ && (!polled_ || ms - polledMs_ >= kPollMs); }  // twice a second
		// The frame job, no load open, no lock of ours held, after the clock step.
		void Frame(const Now& now);

		static constexpr std::uint64_t kPollMs = 500;

	private:
		void Take(std::uint32_t body, const World& world);
		void WatchRoute(std::uint64_t ms, bool log);
		Trip Cost(std::uint32_t from, std::uint32_t to) const;
		void Arrive(std::uint32_t body, void* calendar);

		Engine        engine_;
		const Seen*   seen_ = nullptr;
		bool          works_ = false, seats_ = false;
		bool          polled_ = false;
		std::uint64_t polledMs_ = 0;

		bool          have_ = false;  // there is a last known body
		std::uint32_t body_ = 0;
		World         world_;         // of body_
		std::uint32_t candidate_ = 0;  // another body, seen at the poll before; 0 = none

		std::uint32_t flights_ = 0;      // Seen::Flights at the last body change
		std::uint32_t flightsNow_ = 0;   // at this poll
		Route         route_;            // since the last body change
		bool          haveRoute_ = false;
		std::uint32_t stamp_ = 0;        // the last route looked at, used or not
		std::uint64_t routeMs_ = 0;      // when it was first seen here
	};
}
