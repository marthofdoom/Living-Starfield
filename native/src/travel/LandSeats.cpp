#include "LandSeats.h"

#include "GroupRows.h"
#include "LoadWatch.h"
#include "Log.h"
#include "SaveSeats.h"
#include "TravelSeats.h"

namespace ls::travel
{
	namespace
	{
		sites::Traveler      g_trips;
		const std::uint32_t* g_mainThread = nullptr;
		void* const*         g_saveManager = nullptr;
		game::ResetRunningFn g_resetRunning = nullptr;
	}

	LandEngine LandEngineAt(std::uintptr_t base)
	{
		const auto at = [&](LandRow row) { return base + kLandRows[row].At(); };
		LandEngine e;
		e.land = reinterpret_cast<LandFn>(at(kFn_Land));
		e.planetOf = reinterpret_cast<game::PlanetFormFn>(at(kFn_PlanetOfBody));
		e.lookupForm = reinterpret_cast<game::LookupFormFn>(base + kChecks[kFn_LookupFormByID].At());
		e.planetState = reinterpret_cast<void* const*>(at(kData_LandPlanetState));
		e.player = reinterpret_cast<void* const*>(at(kData_LandPlayer));
		e.nullCell = reinterpret_cast<const std::uint32_t*>(at(kData_NullCellHandle));
		e.shipOf = reinterpret_cast<game::ShipOfFn>(at(kFn_ShipOf));
		e.inSpace = reinterpret_cast<game::InSpaceFn>(at(kFn_InSpace));
		e.jumps = reinterpret_cast<game::OfShipFn>(at(kFn_ShipJumps));
		e.docked = reinterpret_cast<game::OfShipFn>(at(kFn_ShipDocked));
		return e;
	}

	sites::Traveler* SiteTrips()
	{
		g_trips.Start();
		return &g_trips;
	}

	void OpenLanding(std::uintptr_t base, void* dataHandler, bool works)
	{
		if (!works) {
			log::Line("LS !!!! no direct trips to known sites in this session");
			return;
		}
		g_mainThread = reinterpret_cast<const std::uint32_t*>(base + kChecks[kData_EngineMainThread].At());
		g_saveManager = reinterpret_cast<void* const*>(base + kChecks[kData_SaveLoadManager].At());
		g_resetRunning = reinterpret_cast<game::ResetRunningFn>(base + kChecks[kFn_ResetRunning].At());
		save::FormEngine forms;
		forms.lookupFile = reinterpret_cast<game::LookupFileFn>(base + kChecks[kFn_LookupFileByName].At());
		forms.lookupForm = reinterpret_cast<game::LookupFormFn>(base + kChecks[kFn_LookupFormByID].At());
		forms.fileOfId = reinterpret_cast<game::FileOfIdFn>(base + kSaveRows[kFn_FileOfId].At());
		forms.localToRuntime = reinterpret_cast<game::LocalToRuntimeFn>(base + kSaveRows[kFn_LocalToRuntime].At());
		forms.dataHandler = dataHandler;
		g_trips.Open(forms, LandEngineAt(base), &OnMapTrip);
	}

	bool            TravelToSite(std::uint64_t identity) { return g_trips.Ask(identity, save::LoadsStarted()); }
	sites::TripSays LastTrip() { return g_trips.Says(); }

	// Fails closed: whatever is not as it should be leaves the trip waiting, and the frame job gives it up after a while.
	void OnDrain(std::uint32_t thread)
	{
		if (!g_trips.Posted() || thread != *g_mainThread || save::LoadOpen() || g_resetRunning()) {
			return;
		}
		// A save or a load that is asked for runs later in this pass or in one of the next. Land changes the planet at once and the
		// player only later: what is saved in between would name two places.
		const void* const manager = *g_saveManager;
		if (!manager || (game::Load32(static_cast<const std::uint8_t*>(manager) + swl::kSaveLoad_Requests) & (swl::kLoadRequestBits | game::kSaveLoad_SaveBits)) != 0) {
			return;
		}
		g_trips.OnDrain(save::LoadsStarted(), thread);
	}
}
