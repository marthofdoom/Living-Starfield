#pragma once
#include "AddressLibrary.h"
#include "Checks.h"
#include "Landing.h"
#include "Travel.h"

#include <cstdint>
#include <string>

// The landing call in the DLL: its addresses, seat T5 (core/Thunks.cpp), and the trip to a site that the map screen asks for. The
// rules are in Landing.h and sites/Travel.h.
namespace ls::travel
{
	LandEngine LandEngineAt(std::uintptr_t base);  // from kLandRows; the caller has verified kLandSet

	// Data load, before the session starts: for save::Start. No trip can be asked for yet.
	sites::Traveler* SiteTrips();
	// Data load, after the seats. `works`: group S-land is installed, and so are S-save and the ledger.
	void OpenLanding(const AddressLibrary& library, const ImageView& image, void* dataHandler, bool works);

	// Any thread: asks for a trip to a site of the ledger (MapView names them). False: another one is under way, or there is no
	// landing call in this session. LastTrip tells how it goes.
	bool            TravelToSite(std::uint64_t identity);
	sites::TripSays LastTrip();
	std::string     LastTripWhy();  // for the player: the game's own words where it gives some

	void OnDrain(std::uint32_t thread);  // seat T5, after the original

	// The frame job: what a landing refused halfway has left behind.
	void WatchTrips(const World& world, std::uint64_t ms);  // every frame
	void OtherWorld();                                      // a game reset has ended
	void GiveUp();                                          // the frame job has failed and will not run again
}
