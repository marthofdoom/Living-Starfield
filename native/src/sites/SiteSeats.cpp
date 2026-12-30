#include "SiteSeats.h"

#include "Checks.h"
#include "DataEpoch.h"
#include "Log.h"
#include "SaveSeats.h"
#include "SettingLimits.h"
#include "Thunks.h"

#include <cstring>

namespace ls::sites
{
	namespace
	{
		using SourceFn = void* (*)();
		using AddSinkFn = void (*)(void* source, void* sink);

		Ledger         g_ledger;
		MapSource      g_map;
		bool           g_works = false;
		std::uintptr_t g_base = 0;
		std::uint8_t*  g_settings[kCountRowCount] = {};  // null: not verified
#ifdef LS_DEV_DENSITYTEST
		Engine g_devEngine;
		bool   g_devSinks = false;
#endif

		template <class T>
		T At(SiteRow row)
		{
			return reinterpret_cast<T>(g_base + kSiteRows[row].At());
		}

		// An event sink of the engine: the first function is the destructor, the second takes (sink, event, source) and returns
		// 0 so that the sinks after it are called too (0x22C92CC). The sender holds engine locks. Both events begin with a
		// counted pointer to the reference, alive for the whole call.
		template <Touch Kind>
		class MarkerSink
		{
		public:
			virtual void*         Destroy(std::uint32_t) { return this; }  // never freed: the DLL is pinned
			virtual std::uint32_t Process(const void* event, void*)
			{
				const void* const reference = event ? game::At<const void*>(event, 0) : nullptr;
				if (reference && (Kind != kTouch_Examined || game::At<std::uint8_t>(event, game::kScanned_Kind) == game::kScannedKind_Marker)) {
					g_ledger.OnMarker(game::At<std::uint32_t>(reference, game::kForm_Id), Kind, save::LoadsStarted());
				}
				return 0;
			}
		};
		MarkerSink<kTouch_Discovered> g_discovered;
		MarkerSink<kTouch_Examined>   g_examined;

		void OnCreate(const seats::SiteCreated& site)
		{
			if (site.resultKind != 2 || !site.haveRaw) {
				return;
			}
			Ledger::Creation c;
			c.body = site.planet;
			c.layout = site.src;
			c.instance = site.result;
			std::memcpy(&c.longitude, site.raw, 8);
			std::memcpy(&c.latitude, site.raw + 8, 8);
			c.stamp = save::LoadsStarted();
			c.route = site.route;
			g_ledger.OnCreated(c);
		}

		Ledger::Now Now() { return { save::Amnesty(), save::LoadsStarted() }; }

		// The game has loaded its data again without our file, and the frame job has ended: these saves do not use the plugin, so
		// nothing of ours is to be kept. With amnesty until the restart their sites would only pile up.
		bool WithoutUs() { return g_dataEpoch.EsmIndex() == DataEpoch::kNotActive; }
	}

	Ledger* Start(std::uintptr_t base, void* dataHandler, bool works, bool count, bool markers)
	{
		g_base = base;
		g_works = works && dataHandler;
		for (std::uint32_t i = 0; i < kCountRowCount; ++i) {
			g_settings[i] = count ? reinterpret_cast<std::uint8_t*>(base + kCountRows[i].At()) : nullptr;
		}
		if (!g_works) {
			g_ledger.Start(nullptr);
			g_map.Start(nullptr);
			return &g_ledger;
		}
		Engine e;
		e.forms.lookupFile = reinterpret_cast<game::LookupFileFn>(base + kChecks[kFn_LookupFileByName].At());
		e.forms.lookupForm = reinterpret_cast<game::LookupFormFn>(base + kChecks[kFn_LookupFormByID].At());
		e.forms.fileOfId = reinterpret_cast<game::FileOfIdFn>(base + kSaveRows[kFn_FileOfId].At());
		e.forms.localToRuntime = reinterpret_cast<game::LocalToRuntimeFn>(base + kSaveRows[kFn_LocalToRuntime].At());
		e.forms.dataHandler = dataHandler;
		e.overlayAt = At<game::OverlayAtFn>(kFn_OverlayAt);
		e.worldOfRef = At<game::WorldOfRefFn>(kFn_WorldOfRef);
		e.planetForm = At<game::PlanetFormFn>(kFn_PlanetForm);
		e.markerData = At<game::MarkerDataFn>(kFn_MarkerData);
		e.walkLocation = At<game::WalkLocationFn>(kFn_WalkLocation);
		e.scanState = At<game::ScanStateFn>(kFn_ScanState);
		e.lock = At<game::ManagerLockFn>(kFn_ManagerLock);
		e.unlock = At<game::ManagerLockFn>(kFn_ManagerUnlock);
		e.canRemove = At<game::CanRemoveFn>(kFn_CanRemove);
		if (markers) {
			const auto native = [&](MarkerRow row) { return base + kMarkerRows[row].At(); };
			e.showMarker = reinterpret_cast<game::MarkerFlagFn>(native(kFn_ShowMarker));
			e.allowTravel = reinterpret_cast<game::MarkerFlagFn>(native(kFn_AllowTravel));
			e.discoverMarker = reinterpret_cast<game::DiscoverFn>(native(kFn_DiscoverMarker));
		}
		e.manager = At<void* const*>(kData_SiteManager);
		e.planetState = At<void* const*>(kData_PlanetState);
		e.player = At<void* const*>(kData_SitePlayer);
		e.markerType = At<void* const*>(kData_MarkerType);
		e.maxSavedOverlays = g_settings[kData_MaxSavedOverlays];
#ifdef LS_DEV_DENSITYTEST
		g_devEngine = e;
#endif
		g_ledger.Start(&e);
		g_map.Start(&e.forms);
		return &g_ledger;
	}

	MapSource& Map() { return g_map; }

	void Open(bool guarded, bool saving)
	{
		if (!guarded) {
			g_ledger.LeaveCount();
			for (std::uint32_t i = 0; i < kCountRowCount; ++i) {
				if (g_settings[i]) {
					void* const         value = g_settings[i] + game::kSetting_Value;
					const std::uint32_t before = game::Load32(value);
					game::Store32(value, limits::kKeepEveryOverlay);
					log::Line("LS !!!! no site guard: %s %u -> %u, so nothing goes by number; what is old still goes", kCountRows[i].name, before, limits::kKeepEveryOverlay);
				}
			}
		}
		if (!g_works || !saving) {
			log::Line("LS !!!! no site ledger in this session: %s", g_works ? "group S-save is not installed" : "its rows do not fit");
			return;
		}
		seats::SubscribeCreate(seats::kConsumer_Ledger, &OnCreate);
		const auto add = At<AddSinkFn>(kFn_AddSink);
		add(At<SourceFn>(kFn_DiscoveredSource)(), &g_discovered);
		add(At<SourceFn>(kFn_ScannedSource)(), &g_examined);
#ifdef LS_DEV_DENSITYTEST
		g_devSinks = true;
#endif
		log::Line("LS site ledger ready: guards %s, creation events and two marker events", guarded ? "installed" : "missing");
	}

	Ledger::Word OnRemove(Ledger::OriginalFn original, Ledger::Word record, Removal route) { return WithoutUs() ? original(record) : g_ledger.GuardRemove(original, record, route, Now()); }
	Ledger::Word OnTest(Ledger::OriginalFn original, Ledger::Word instance) { return WithoutUs() ? original(instance) : g_ledger.GuardTest(original, instance, Now()); }
	Ledger::Word OnQuestRemove(Ledger::OriginalFn original, Ledger::Word record) { return g_ledger.WatchRemove(original, record, kRemoval_Quest, Now()); }

#ifdef LS_DEV_DENSITYTEST
	Ledger&       DevLedger() { return g_ledger; }
	const Engine* DevEngine() { return g_works ? &g_devEngine : nullptr; }
	bool          DevAddSinks(void* discovered, void* scanned)
	{
		if (!g_works || !g_devSinks) {
			return false;
		}
		const auto add = At<AddSinkFn>(kFn_AddSink);
		add(At<SourceFn>(kFn_DiscoveredSource)(), discovered);
		add(At<SourceFn>(kFn_ScannedSource)(), scanned);
		return true;
	}
#endif
}
