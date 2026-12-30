#include "LandSeats.h"

#include "GroupRows.h"
#include "LoadWatch.h"
#include "Log.h"
#include "Patch.h"
#include "Rules.h"
#include "SaveSeats.h"
#include "Seats.h"
#include "TravelSeats.h"

namespace ls::travel
{
	namespace
	{
		sites::Traveler      g_trips;
		const std::uint32_t* g_mainThread = nullptr;
		void* const*         g_saveManager = nullptr;
		game::ResetRunningFn g_resetRunning = nullptr;
		const std::uint8_t* const volatile* g_mainObject = nullptr;
		ImageView            g_image;

		void  LogLine(const char* line) { log::Line("LS %s", line); }
		Steps Follow()
		{
			CodeLook look;
			look.isCode = [](std::uintptr_t address) { return patch::IsCode(reinterpret_cast<const void*>(address)); };
			look.moduleOf = [](std::uintptr_t address, char* name, std::size_t size) { return patch::ModuleOf(reinterpret_cast<const void*>(address), name, size); };
			look.ours = [](std::uintptr_t address) { return patch::IsOurs(reinterpret_cast<const void*>(address)); };
			return FollowRules(g_image, look, &LogLine);
		}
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
		return e;
	}

	sites::Traveler* SiteTrips()
	{
		g_trips.Start();
		return &g_trips;
	}

	void OpenLanding(const AddressLibrary& library, const ImageView& image, void* dataHandler, bool works)
	{
		if (!works || !RulesInPlace(library, image, &LogLine)) {
			log::Line("LS !!!! no direct trips to known sites in this session");
			return;
		}
		// Here for the log only: they are read again before each trip, and another plugin may come and go in between.
		g_image = image;
		if (const Steps steps = Follow(); steps.ok) {
			log::Line("LS trips to sites follow the game's travel rules: %u places changed by another mod", steps.changed);
		}
		const auto base = reinterpret_cast<std::uintptr_t>(image.base);
		g_mainThread = reinterpret_cast<const std::uint32_t*>(base + kChecks[kData_EngineMainThread].At());
		g_saveManager = reinterpret_cast<void* const*>(base + kChecks[kData_SaveLoadManager].At());
		g_resetRunning = reinterpret_cast<game::ResetRunningFn>(base + kChecks[kFn_ResetRunning].At());
		g_mainObject = reinterpret_cast<const std::uint8_t* const volatile*>(base + kChecks[kData_MainObject].At());
		save::FormEngine forms;
		forms.lookupFile = reinterpret_cast<game::LookupFileFn>(base + kChecks[kFn_LookupFileByName].At());
		forms.lookupForm = reinterpret_cast<game::LookupFormFn>(base + kChecks[kFn_LookupFormByID].At());
		forms.fileOfId = reinterpret_cast<game::FileOfIdFn>(base + kSaveRows[kFn_FileOfId].At());
		forms.localToRuntime = reinterpret_cast<game::LocalToRuntimeFn>(base + kSaveRows[kFn_LocalToRuntime].At());
		forms.dataHandler = dataHandler;
		RuleEngine rules = RuleEngineAt(base);
		rules.follow = &Follow;
		LandEngine land = LandEngineAt(base);
		land.canHoldSaves = VerifySet(kSaveHoldSet, library, image, [](bool ok, const char* line) {
			if (!ok) {
				log::Line("LS saves go on after a landing that fails halfway: %s", seats::WithoutRefused(line));
			}
		});
		g_trips.Open(forms, land, rules, &OnMapTrip);
	}

	bool            TravelToSite(std::uint64_t identity) { return g_trips.Ask(identity, save::LoadsStarted()); }
	sites::TripSays LastTrip() { return g_trips.Says(); }
	std::string     LastTripWhy() { return g_trips.Why(); }

	// Fails closed: whatever is not as it should be leaves the trip waiting, and the frame job gives it up after a while.
	void OnDrain(std::uint32_t thread)
	{
		if (!g_trips.Posted() || thread != *g_mainThread || save::LoadOpen() || g_resetRunning()) {
			return;
		}
		// A reset that is only asked for, too: `savequit` does that in the very drain this runs behind.
		if (game::ResetRequest(g_mainObject) != 0) {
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

	void WatchTrips(const World& world, std::uint64_t ms) { g_trips.Watch(world, ms); }
	void OtherWorld() { g_trips.OtherWorld(); }
	void GiveUp() { g_trips.GiveUp(); }
}
