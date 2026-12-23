#pragma once
#include "Landing.h"
#include "Travel.h"

#include <cstdint>

// The landing call in the DLL: its addresses, seat T5 (core/Thunks.cpp), and the trip to a site that the map screen asks for. The
// rules are in Landing.h and sites/Travel.h.
namespace ls::travel
{
	LandEngine LandEngineAt(std::uintptr_t base);  // from kLandRows; the caller has verified kLandSet

	// Data load, before the session starts: for save::Start. No trip can be asked for yet.
	sites::Traveler* SiteTrips();
	// Data load, after the seats. `works`: group S-land is installed, and so are S-save and the ledger.
	void OpenLanding(std::uintptr_t base, void* dataHandler, bool works);

	// Any thread: asks for a trip to a site of the ledger (MapView names them). False: another one is under way, or there is no
	// landing call in this session. LastTrip tells how it goes.
	bool            TravelToSite(std::uint64_t identity);
	sites::TripSays LastTrip();

	void OnDrain(std::uint32_t thread);  // seat T5, after the original
}
