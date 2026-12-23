#pragma once
#include "Watcher.h"

#include <cstdint>

// Travel time in the DLL: the engine's addresses, the option, and what the thunks of group S-travel (core/Thunks.cpp) and the
// frame job (Main.cpp) call. The rules are in Watcher.h and Charge.h.
namespace ls::travel
{
	// --- the thunks, any thread: atomics only, no lock, no log line, no call into the engine ---
	void OnFlightCharged(std::uint32_t thread);  // seat TT1, before the original
	void OnJump(std::uint32_t thread);           // seat TT2, before the original: the route is still there

	// Load, before the seats are planned: nothing seen, no travel time.
	void Reset(std::uintptr_t base);
	// Data load, after the seats. `works`: every row of kTravelSet and what the world state needs is good; `seats`: the group
	// S-travel is installed.
	void Start(std::uintptr_t base, bool works, bool seats);

	// --- the frame job ---
	void OnReset();  // a game reset has ended
	void Frame(std::uint64_t ms, bool tables, std::uint32_t loads, std::uint32_t states);

	// --- the dev build's log ---
	const Seen&   Trips();
	const Engine* Reads();  // null: no travel time in this session
}
