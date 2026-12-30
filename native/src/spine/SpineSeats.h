#pragma once
#include "Spine.h"

#include <cstdint>

// The world state in the DLL: the engine's addresses. The rules are in Spine.h; the session of save/SaveSeats.cpp runs it.
namespace ls::spine
{
	// Data load. `works`: every row of kSpineSet, kSaveSet and the main table is good.
	Spine* Start(std::uintptr_t base, void* dataHandler, bool works);
	void   OnReset();  // the frame job: a game reset has ended
	void   DropForms();  // DataEpoch::DropFn: the band global
	bool   HasTables();  // the frame job: the galaxy's tables are there
}
