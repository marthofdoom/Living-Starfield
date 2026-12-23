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
	// What the six seats leave for the frame job. Written on whatever thread the engine calls them on.
	class Seen
	{
	public:
		void Reset();

		enum Kind : std::uint32_t
		{
			kNone = 0,
			kFlight,  // TT1: the engine has charged a flight inside a system
			kMap,     // TT3 to TT6: the star map has asked for a trip that is not flown
			kJump,    // TT2: the player's ship jumps
		};
		void Mark(Kind kind, std::uint32_t thread);
		// The newest mark: its kind in the low two bits, above them how many there were. One number, so their order is never lost.
		std::uint32_t Newest() const { return newest_.load(std::memory_order_acquire); }
		static Kind   KindOf(std::uint32_t mark) { return static_cast<Kind>(mark & 3); }

		// The player's jump: the route, if one was copied, then the mark. No lock and no wait: when two threads come at once, one
		// route is kept.
		void Jump(const Route& route, std::uint32_t thread);
		// The last route kept and its stamp (0 = none yet). False: one is being written, ask again at the next poll.
		bool Last(Route& route, std::uint32_t& stamp) const;

		std::uint32_t Thread() const { return thread_.load(std::memory_order_relaxed); }  // of the newest mark

	private:
		std::atomic<std::uint32_t> newest_{ 0 }, thread_{ 0 };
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
		bool          saving = false;  // the game is about to save: an autosave waits a few frames after the arrival (16.3)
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
		void Start(const Engine* engine, const Seen* seen, bool seats, Charged charged = kCharged);
		void OnReset() { have_ = false, candidate_ = 0; }  // a game reset has ended
		// Twice a second; every frame while a save is about to be made.
		bool Due(std::uint64_t ms, bool saving) const { return works_ && (saving || Scheduled(ms)); }
		// The frame job, no load open, no lock of ours held, after the clock step.
		void Frame(const Now& now);

		static constexpr std::uint64_t kPollMs = 500;
		// Polls at the old body, no request waiting, after which a trip that was seen to start leads nowhere. Polls, not
		// milliseconds: a loading screen does not use them up.
		static constexpr std::uint32_t kIdlePolls = 60;
		static constexpr std::uint32_t kTablePolls = 20;  // without the galaxy's tables, then one line

	private:
		bool Scheduled(std::uint64_t ms) const { return !polled_ || ms - polledMs_ >= kPollMs; }
		void Take(std::uint32_t body);
		void Forget();
		void Notice(bool log);
		Trip Cost(std::uint32_t from, std::uint32_t to) const;
		void Arrive(std::uint32_t body, void* calendar);

		Engine        engine_;
		const Seen*   seen_ = nullptr;
		bool          works_ = false, seats_ = false;
		Charged       charged_ = kCharged;
		bool          polled_ = false;
		std::uint64_t polledMs_ = 0;

		bool          have_ = false;  // there is a last known body
		std::uint32_t body_ = 0;
		World         world_;         // of the last poll
		const void*   galaxy_ = nullptr;    // compared only, as Spine does: another one, or another calendar, is a reset this job did
		const void*   calendar_ = nullptr;  // not see (an inline one, as New Game Plus does; there the new campaign already protects the start)
		std::uint32_t candidate_ = 0;  // another body (or the first one), seen at the poll or frame before; 0 = none

		// Since the last body change, and until kIdlePolls have gone by at the old body.
		bool          started_ = false;  // the player has started a trip that the engine does not charge
		bool          flown_ = false;    // the newest mark is a flight: the engine has charged it
		std::uint32_t idle_ = 0;
		Route         route_;
		bool          haveRoute_ = false;
		std::uint32_t mark_ = 0;   // the last mark looked at
		std::uint32_t stamp_ = 0;  // the last route looked at, used or not

		std::uint32_t noTables_ = 0;  // polls in a row
	};
}
