#pragma once
#include "Game.h"

#include <cstdint>

// The landing call (Docs/PLAN-LANDING.md): what the game's Land takes and fills, the reads that say whether it may be called
// now, and what its result means. No OS call and no log line; the engine is reached through the pointers of LandEngine only,
// so HostTest runs it on stand-ins. LandSeats.cpp puts it into the DLL, for a trip to a site (sites/Travel.h); the dev build's
// landings (dev/Landing.cpp) use the same.
//
// Land is called with the arguments of the console command `cow` (range "cow calls Land"): (&out, body id, &{longitude, latitude}
// in radians, no marker, false, 0). It takes the planet state's write lock and loads the planet, so it may run only on the engine
// main thread and never in the frame job, which is inside the renderer's submit and under SFSE's task mutex: seat T5, right after
// the pass's console queue drain, is where a typed `cow` runs it.
namespace ls::travel
{
	struct LandOut  // what the game's Land fills: 40 bytes (range "Land returns 40 bytes")
	{
		std::uint32_t cell = 0;  // cell handle; the null handle = no landing
		std::uint32_t pad = 0;
		void*         marker = nullptr;  // null on the no-ship path
		float         pos[3]{};
		float         rot[3]{};
	};
	static_assert(sizeof(LandOut) == 40);
	using LandFn = LandOut* (*)(LandOut* out, std::uint32_t body, const double* coords, std::uint32_t markerHandle, bool shipLanding, std::int32_t mode);

	struct LandEngine
	{
		LandFn               land = nullptr;
		game::PlanetFormFn   planetOf = nullptr;
		game::LookupFormFn   lookupForm = nullptr;
		// Null or pointing to null while the game resets: read again at every use.
		void* const*         planetState = nullptr;
		void* const*         player = nullptr;
		const std::uint32_t* nullCell = nullptr;
		bool                 canHoldSaves = false;  // kSaveHoldSet is as this plugin knows it
	};

	struct LandState  // plain reads of the player and the planet state
	{
		bool          have = false;     // both are there
		bool          inWorld = false;  // the player is in a cell
		bool          travelPending = false;
		std::uint32_t body = 0, lockOwner = 0, lockWord = 0;
		double        place[2] = {};    // on that body
	};
	inline constexpr std::uint32_t kLockWriterBits = 0xFFC00000;  // of LandState::lockWord (0x78BB02)

	LandState ReadLandState(const LandEngine& engine);
	// Land would wait for the lock, or meet a trip that is under way already.
	inline bool LandBusy(const LandState& s) { return !s.have || s.travelPending || s.lockOwner != 0 || (s.lockWord & kLockWriterBits) != 0; }

	// The body id of a planet's form. It is a run-time id of the galaxy database: asked at every call, never kept. Null, or why not.
	const char* BodyOf(const LandEngine& engine, std::uint32_t planetForm, std::uint32_t& body);

	// Longitude and latitude in radians. The engine main thread, seat T5 only.
	void CallLand(const LandEngine& engine, LandOut& out, std::uint32_t body, double longitude, double latitude);

	// Null: the game has asked for the travel. Else why not: a cell handle alone does not prove it (PLAN-LANDING 1.1).
	const char* LandRefused(const LandEngine& engine, const LandOut& out, std::uint32_t body, const LandState& after);
	// After a refusal: Land has set the planet state to the new place and left it there, without the player. It does that in three
	// of its ways out: no cell, a cell that does not resolve, and on foot, with a home ship, no landing marker near the place. The
	// engine finds or makes that marker inside the call, after it has set the planet, so none of them can be asked for before.
	inline bool LandLeftHalfway(const LandState& before, const LandState& after)
	{
		return before.body != after.body || before.place[0] != after.place[0] || before.place[1] != after.place[1];
	}
	struct World  // changes with every load begun and every campaign or state made: no trip leads from one to another
	{
		std::uint32_t loads = 0, states = 0;
		bool          operator==(const World&) const = default;
	};

	// From such a refusal until it is put right. A save written then would name two places, so the game's own switch holds every
	// save back, an autosave too: bit 0 of the player's byte +0xF64, which Game.SetInChargen sets for scripts. A block that nobody
	// hears of costs the player hours, so it never stays longer than its cause, and the caller tells of it again and again.
	//
	// Put right: a later trip has ended, and the planet state names the body the player is at. A load and a new game put it right as
	// well: no save holds our bit (0x1A491F0 reads the byte from the save), and a reset clears it (0x1A4C151).
	//
	// The bit is taken back only when it is ours: it was clear when we set it, and it has not changed since. A script that calls
	// SetInChargen stores all three switches of the byte. Bit 0 gone: it wants saves. Another switch changed and bit 0 still there: it
	// wants none either, and the bit is its own from then on. What cannot be seen: a script that asks for just what is there already.
	//
	// The engine main thread only: Begin and Landed behind a landing, the rest in the frame job.
	class Halfway
	{
	public:
		enum class Saves : std::uint8_t
		{
			GoOn,        // the switch is not there, or nobody would be told
			Held,        // by us
			HeldBefore,  // by a script: its bit, not ours
		};
		enum class News : std::uint8_t
		{
			None,
			Again,    // kAgainMs have gone by: tell the player again
			Lifted,   // the bit is gone, ours or a script's, and it was not us: the game saves again
			Taken,    // a script holds the saves now as well
			Righted,  // it is over, and the bit is gone if it was ours
			Loaded,   // it is over: another world
		};
		static constexpr std::uint64_t kAgainMs = 180000;  // TUNING: little play is lost when the first message was missed

		void  Reset() { *this = Halfway{}; }
		// `after`: the state behind the refusal; `at`: the body the player is at. `tells`: there is a way to tell the player.
		Saves Begin(const LandEngine& engine, const LandState& after, std::uint32_t at, bool tells);
		void  Landed() { landed_ = true; }  // a later landing of ours has asked for the travel
		// Every frame. `world`: another one was loaded or made; `now`: any clock.
		News  Step(const LandEngine& engine, game::CurrentBodyFn body, const World& world, std::uint64_t nowMs);
		void  OtherWorld() { look_ = open_; }  // a reset has ended
		// Nobody will step any more: our bit is taken back at once. False: there was none.
		bool  GiveUp(const LandEngine& engine);

		bool Open() const { return open_; }
		bool Ours() const { return ours_; }

	private:
		struct Spot
		{
			std::uint32_t body = 0;
			double        place[2] = {};
			bool          Is(const LandState& s) const { return s.body == body && s.place[0] == place[0] && s.place[1] == place[1]; }
		};

		bool          open_ = false, ours_ = false;
		std::uint8_t  others_ = 0;      // the two other switches when we set ours
		bool          theirs_ = false;  // a script held the saves at the last look, and not we
		Spot          bad_;             // what the refusal left in the planet state
		bool          apart_ = false;   // the player was at another body then
		bool          landed_ = false;  // since: a landing of ours
		bool          trip_ = false;    // since: any request for a travel
		bool          look_ = false;    // the world may be another one
		World         world_;           // of the last step, and what the planet state and the player said then
		Spot          last_;
		std::uint32_t lastAt_ = 0;
		bool          timed_ = false;
		std::uint64_t toldMs_ = 0;
	};
}
