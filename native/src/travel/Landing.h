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
		// The ship. As the star map asks them before its own landing; null in the dev build's stand-ins, which do not ask.
		game::ShipOfFn       shipOf = nullptr;
		game::InSpaceFn      inSpace = nullptr;
		game::OfShipFn       jumps = nullptr, docked = nullptr;
	};

	struct LandState  // plain reads of the player and the planet state
	{
		bool          have = false;     // both are there
		bool          inWorld = false;  // the player is in a cell
		bool          travelPending = false;
		std::uint32_t body = 0, lockOwner = 0, lockWord = 0;
	};
	inline constexpr std::uint32_t kLockWriterBits = 0xFFC00000;  // of LandState::lockWord (0x78BB02)

	LandState ReadLandState(const LandEngine& engine);
	// Land would wait for the lock, or meet a trip that is under way already.
	inline bool LandBusy(const LandState& s) { return !s.have || s.travelPending || s.lockOwner != 0 || (s.lockWord & kLockWriterBits) != 0; }

	// Why no landing may start from the ship the player is in, or None. In space the star map refuses a ship in a grav jump
	// (0x17E2810) and undocks a docked one before it lands (0x16BC1C3); we undock nothing. A station counts as a docked ship.
	enum class ShipSays : std::uint8_t
	{
		Nothing,
		Jumps,
		Docked,
	};
	ShipSays AskShip(const LandEngine& engine);  // the engine main thread, seat T5

	// The body id of a planet's form. It is a run-time id of the galaxy database: asked at every call, never kept. Null, or why not.
	const char* BodyOf(const LandEngine& engine, std::uint32_t planetForm, std::uint32_t& body);

	// Longitude and latitude in radians. The engine main thread, seat T5 only.
	void CallLand(const LandEngine& engine, LandOut& out, std::uint32_t body, double longitude, double latitude);

	// Null: the game has asked for the travel. Else why not: a cell handle alone does not prove it (PLAN-LANDING 1.1).
	const char* LandRefused(const LandEngine& engine, const LandOut& out, std::uint32_t body, const LandState& after);
}
