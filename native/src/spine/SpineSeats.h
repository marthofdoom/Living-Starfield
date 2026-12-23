#pragma once
#include "Spine.h"

#include <cstdint>

// The world state in the DLL: the engine's addresses. The rules are in Spine.h; the session of save/SaveSeats.cpp runs it.
namespace ls::spine
{
	// Data load. `works`: every row of kSpineSet, kSaveSet and the main table is good. `fileIndex`: LivingStarfield.esm.
	Spine* Start(std::uintptr_t base, void* dataHandler, std::uint8_t fileIndex, bool works);
	void   OnReset();  // the frame job: a game reset has ended
	bool   HasTables();  // the frame job: the galaxy's tables are there
}
