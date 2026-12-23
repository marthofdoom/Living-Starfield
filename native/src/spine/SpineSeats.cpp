#include "SpineSeats.h"

#include "Checks.h"
#include "GroupRows.h"

namespace ls::spine
{
	namespace
	{
		constexpr std::uint32_t kBandLocal = 0x000805;  // LS_PresenceBand (esm/ids.toml)

		Spine g_spine;
	}

	Spine* Start(std::uintptr_t base, void* dataHandler, std::uint8_t fileIndex, bool works)
	{
		if (!works || !dataHandler) {
			g_spine.Start(nullptr);
			return &g_spine;
		}
		const auto at = [&](SpineRow row) { return base + kSpineRows[row].At(); };
		Engine     e;
		e.forms.lookupFile = reinterpret_cast<game::LookupFileFn>(base + kChecks[kFn_LookupFileByName].At());
		e.forms.lookupForm = reinterpret_cast<game::LookupFormFn>(base + kChecks[kFn_LookupFormByID].At());
		e.forms.fileOfId = reinterpret_cast<game::FileOfIdFn>(base + kSaveRows[kFn_FileOfId].At());
		e.forms.localToRuntime = reinterpret_cast<game::LocalToRuntimeFn>(base + kSaveRows[kFn_LocalToRuntime].At());
		e.forms.dataHandler = dataHandler;
		e.walkForms = reinterpret_cast<game::WalkFormsFn>(at(kFn_WalkForms));
		e.star = reinterpret_cast<game::BodyOfBodyFn>(at(kFn_StarOfBody));
		e.parent = reinterpret_cast<game::BodyOfBodyFn>(at(kFn_ParentOfBody));
		e.surface = reinterpret_cast<game::SurfaceOfBodyFn>(at(kFn_SurfaceOfBody));
		e.keywords = reinterpret_cast<game::BodyKeywordsFn>(at(kFn_BodyKeywords));
		e.release = reinterpret_cast<game::ReleaseComponentFn>(at(kFn_ReleaseComponent));
		e.store = reinterpret_cast<game::ComponentStoreFn>(at(kFn_ComponentStore));
		e.dayLength = reinterpret_cast<game::DayLengthFn>(at(kFn_DayLength));
		e.distance = reinterpret_cast<game::DistanceFn>(at(kFn_Distance));
		e.planetForm = reinterpret_cast<game::PlanetFormFn>(at(kFn_SpinePlanetForm));
		e.galaxy = reinterpret_cast<void* const*>(at(kData_Galaxy));
		e.planetState = reinterpret_cast<void* const*>(at(kData_SpinePlanetState));
		e.calendar = reinterpret_cast<void* const*>(at(kData_SpineCalendar));
		e.band = std::uint32_t{ fileIndex } << 24 | kBandLocal;
		g_spine.Start(&e);
		return &g_spine;
	}

	void OnReset() { g_spine.OnReset(); }
	bool HasTables() { return !g_spine.World().systems.empty(); }
}
