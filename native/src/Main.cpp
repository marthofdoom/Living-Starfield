// Living Starfield: the settings for site density and site chances (Docs/PLAN-DENSITY-CHANCES.md, stages D and R), and the
// per-save file of the campaign (Docs/PLAN-STARTER.md, stage W3) with the site ledger and protection (stage W4), the state
// of the world, hour by hour (stage W5), and travel time (stage W8).
//
// SFSEPlugin_Load checks every function, global and engine range this plugin uses against the game (Checks.cpp) and
// verifies and prepares the code seats (Docs/PLAN-STARTER.md 10.1, core/Seats.cpp: 23 call sites in groups, each group
// whole or not at all). At PostDataLoad it finds LivingStarfield.esm, checks again, installs the seats and registers one
// permanent SFSE task. The seats of group S-save write a file at every save and count the loads (save/SaveSeats.h); those
// of S-sites keep the engine from deleting a site the player has touched; those of S-create and two event sinks tell the
// ledger what there is and what was touched (sites/); those of S-travel see the engine's own flights and jumps, and the one of S-land
// carries the landing call of a trip to a known site (travel/). That of S-presence sets how many sites of each kind a landing area
// gets, and at each data load the conditions that keep people out of whole systems are changed (presence/, Docs/PLAN-ALPHA.md).
//
// The task runs several times a frame on several threads; the frame job runs only on the engine main thread, once per
// engine frame (FrameGate), and does nothing at all while a load is open or the game is being reset (JobGate). It
// watches the save/load manager for loads (LoadWatch: SFSE 0.2.21 sends no load messages; the seats of S-save are the
// cross-check), brings the campaign's state in step with the save, runs the world's hourly ticks (spine/), moves the clock
// for a trip to another world (travel/), sends player messages (Notice), and every 15th run, or at once after a load, polls the options and writes what differs (Apply.cpp).
//
// Why an SFSE task and not a seat of our own: marth Loot Fix owns the main-loop call site 0x1888504.
// Lock order (plans 4.2 and 8): SFSE's task mutex, then the state lock of save/Session.h, then the file gate; the job
// holds nothing across frames.
#include "AddressLibrary.h"
#include "Apply.h"
#include "Checks.h"
#include "DataEpoch.h"
#include "FrameGate.h"
#include "Game.h"
#include "JobGate.h"
#include "LandSeats.h"
#include "LoadWatch.h"
#include "Log.h"
#include "Notice.h"
#include "Options.h"
#include "PresenceSeats.h"
#include "SaveSeats.h"
#include "Seats.h"
#include "SiteSeats.h"
#include "SpineSeats.h"
#include "Thunks.h"
#include "TravelSeats.h"
#include "Version.h"
#ifdef LS_DEV_DENSITYTEST
#include "Dev.h"
#endif

#include <Windows.h>

#include "PluginAPI.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	using namespace ls;

	struct State
	{
		ImageView                library_image;
		AddressLibrary           library;
		std::uint8_t*            libraryData = nullptr;
		const SFSETaskInterface* tasks = nullptr;
		bool                     planned = false;  // Load passed; PostDataLoad registers the task
		std::uint32_t            checks = 0;
		std::uint32_t            patches = 0;
	};
	State g_state;

	std::uintptr_t Base() { return reinterpret_cast<std::uintptr_t>(g_state.library_image.base); }

	void LogLine(const char* line) { log::Line("LS %s", line); }

	void FreeLibrary_()
	{
		if (g_state.libraryData) {
			VirtualFree(g_state.libraryData, 0, MEM_RELEASE);
			g_state.libraryData = nullptr;
		}
	}

	bool Refuse(const char* reason)
	{
		log::Line("LS REFUSED %s: nothing is applied; the game runs as with LivingStarfield.esm alone", reason);
		FreeLibrary_();
		log::Close();
		return false;
	}

	ImageView GameImage()
	{
		const auto* base = reinterpret_cast<const std::uint8_t*>(GetModuleHandleW(nullptr));
		const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
		return { base, nt->OptionalHeader.SizeOfImage };
	}

	std::wstring GameFolder()
	{
		wchar_t     exe[MAX_PATH * 4];
		const DWORD length = GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe)));
		if (length == 0 || length == std::size(exe)) {
			return {};
		}
		std::wstring path(exe, length);
		path.resize(path.find_last_of(L"\\/") + 1);
		return path;
	}

	std::uint8_t* ReadAddressLibrary(std::size_t& size)
	{
		const std::wstring path = GameFolder() + L"Data\\SFSE\\Plugins\\" + kAddressLibraryFile;
		const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			return nullptr;
		}
		LARGE_INTEGER bytes{};
		std::uint8_t* data = nullptr;
		if (GetFileSizeEx(file, &bytes) && bytes.QuadPart > 0 && bytes.QuadPart < 64 * 1024 * 1024) {
			data = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, static_cast<SIZE_T>(bytes.QuadPart), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
			DWORD done = 0;
			if (data && (!ReadFile(file, data, static_cast<DWORD>(bytes.QuadPart), &done, nullptr) || done != bytes.QuadPart)) {
				VirtualFree(data, 0, MEM_RELEASE);
				data = nullptr;
			}
			size = static_cast<std::size_t>(bytes.QuadPart);
		}
		CloseHandle(file);
		return data;
	}

	template <class T>
	T* Global(CheckIndex i)
	{
		return reinterpret_cast<T*>(Base() + kChecks[i].At());
	}

	// Where the game has our file now: data load, and behind the plugin loader in every full reset (core/DataEpoch.h).
	std::uint8_t FindEsmIndex()
	{
		static_assert(DataEpoch::kNotActive == game::kNotLoaded);
		void* const dataHandler = *Global<void*>(kData_DataHandler);
		const auto  lookupFile = reinterpret_cast<game::LookupFileFn>(Base() + kChecks[kFn_LookupFileByName].At());
		void* const file = dataHandler ? lookupFile(dataHandler, kEsmName) : nullptr;
		return file ? game::At<std::uint8_t>(file, game::kFile_CompileIndex) : game::kNotLoaded;
	}

	// ---------------------------------------------------------------- the frame job (main thread, gated)
	swl::FrameGate g_gate;
	swl::LoadWatch g_watch;
	std::uint64_t  g_runs = 0;
	std::uint64_t  g_lastRunMs = 0;
	bool           g_stopped = false;
	JobGate        g_jobGate;
	std::uint32_t  g_watchLoads = 0;      // loads LoadWatch has seen: a player message is said again after each
	std::uint32_t  g_seatLoads = 0;       // loads the seat LD2 has counted, up to the last run
	std::int32_t   g_loadBalance = 0;     // runs in which only LoadWatch saw a load (above 0) or only LD2 (below 0)
	std::uint64_t  g_unevenSince = 0;     // the run in which that began

	// Two detectors see every load: LoadWatch without a patch, and the seat LD2. They may see it a few runs apart, and two
	// loads between two runs are one to LoadWatch.
	void CompareLoads(bool watchSaw)
	{
		constexpr std::uint64_t kRuns = 300;
		const std::uint32_t     loads = save::LoadsStarted();
		const std::int32_t      before = g_loadBalance;
		g_loadBalance += (watchSaw ? 1 : 0) - (loads != g_seatLoads ? 1 : 0);
		g_seatLoads = loads;
		if (g_loadBalance == 0 || before == 0) {
			g_unevenSince = g_runs;
		} else if (g_runs - g_unevenSince > kRuns) {
			log::Line("LS !!!! load seen by one detector only: %s", g_loadBalance > 0 ? "the load watch, not the seat LD2" : "the seat LD2, not the load watch");
			g_loadBalance = 0;
		}
	}

	// The frame job does not run again: the guards would go on with a list of kept sites that no longer grows, and nobody would tell
	// the player any more that the game's saves are held back.
	void StopJob()
	{
		g_stopped = true;
		save::GiveUp();
		travel::GiveUp();
	}

	void Job()
	{
		// While a load is open the state belongs to the load worker. While a reset runs, the calendar, the galaxy and the site tables are
		// taken apart, and in a full one every form; the engine asks the same function before its own frame work (0x1885D77).
		// Before anything else, the options poll included (Docs/PLAN-STARTER.md 4.3 step 1).
		if (save::LoadOpen()) {
			return;
		}
		bool       behindReset = false;
		const bool running = reinterpret_cast<game::ResetRunningFn>(Base() + kChecks[kFn_ResetRunning].At())();
		switch (g_jobGate.Next(running, game::ResetRequest(Global<const std::uint8_t* const volatile>(kData_MainObject)), g_dataEpoch.Epoch(), g_dataEpoch.EsmIndex())) {
		case JobGate::Step::Wait: return;
		case JobGate::Step::GiveUp:
			StopJob();
			presence::Log();
			log::Line("LS !!!! %s is not active after the game loaded its data again: nothing more is applied until the game restarts", kEsmName);
			return;
		case JobGate::Step::RunAfterReset:
			g_lastRunMs = GetTickCount64();  // the pause was the reset's: no gap for the load watch
			behindReset = true;
			if (g_jobGate.Reloaded()) {
				log::Line("LS data loaded again index=%02X", g_dataEpoch.EsmIndex());
			}
			spine::OnReset();
			travel::OnReset();
			if (!g_jobGate.Reloaded()) {
				presence::AfterReset();
			}
			log::Line("LS a game reset has ended");
#ifdef LS_DEV_DENSITYTEST
			dev::LogForm();
#endif
			break;
		case JobGate::Step::Run: break;
		}
		++g_runs;
		const std::uint64_t now = GetTickCount64();
		const std::uint64_t gap = g_lastRunMs ? now - g_lastRunMs : 0;
		g_lastRunMs = now;

		const std::uint32_t mainThread = *Global<std::uint32_t>(kData_EngineMainThread);
		seats::LogObserved(mainThread);
		save::LogEvents(mainThread);
		presence::GiveBack();
		presence::Rewrite();
		presence::Log();
#ifdef LS_DEV_DENSITYTEST
		if (g_runs == 1) {
			dev::LogForm();
		}
#endif
		const bool  saving = seats::Installed(seats::kGroup_Save) && !seats::Observing();
		bool        forced = false;
		auto* const manager = *Global<std::uint8_t*>(kData_SaveLoadManager);
		if (manager) {
			const std::uint32_t requests = game::Load32(manager + swl::kSaveLoad_Requests);
			const std::uint64_t stamp = *reinterpret_cast<const volatile std::uint64_t*>(manager + swl::kSaveLoad_OpStart);
			swl::LoadSeen       seen = swl::WatchLoad(g_watch, requests, stamp, gap);
			// A load right behind the reset (0x84): no run saw its request and there is no gap. Only the seat LD2 knows of it.
			if (behindReset && saving && save::LoadsStarted() != g_seatLoads) {
				seen = swl::LoadSeen::Loaded;
			}
			if (seen == swl::LoadSeen::Requested) {
				log::Line("LS load armed bits=%04X", requests);
			} else if (swl::ClearsPending(seen)) {
				log::Line("LS load seen=%s gap.ms=%llu stamp=%llu", seen == swl::LoadSeen::Loaded ? "Loaded" : "GapLoad", static_cast<unsigned long long>(gap),
					static_cast<unsigned long long>(stamp));
				forced = true;
				++g_watchLoads;
				apply::OnLoaded(g_runs, now);  // the forced poll below logs `LS pair hold why=load live max= min=` once
				save::LogCampaign();
			}
			if (saving) {
				CompareLoads(swl::ClearsPending(seen));
			}
#ifdef LS_DEV_DENSITYTEST
			dev::OnLoadSeen(seen, now);
#endif
		}
		if (saving) {
			save::Frame();
			const bool soon = manager && (game::Load32(manager + swl::kSaveLoad_Requests) & game::kSaveLoad_SaveBits) != 0;
			travel::Frame(now, spine::HasTables(), save::LoadsStarted(), save::States(), soon);
		}
		notice::Frame(g_watchLoads);
		const apply::DensityOverride* override_ = nullptr;
		bool                          logFound = false;
#ifdef LS_DEV_DENSITYTEST
		dev::OnFrame(g_runs, now, *Global<std::uint32_t>(kData_EngineMainThread));
		override_ = dev::Override();
		logFound = dev::LogFound(now);
#endif
		if (g_runs == 1 || forced || g_runs % 15 == 0) {
			const apply::Reason reason = g_runs == 1 ? apply::Reason::DataLoad : (forced ? apply::Reason::Load : apply::Reason::Poll);
			if (!seats::Installed(seats::kGroup_Reset)) {
				g_dataEpoch.SetEsmIndex(FindEsmIndex());  // nobody else would see that the game has loaded its data again
			}
			const bool onTarget = apply::Poll(reason, g_runs, now, g_watch.armed, override_, logFound);
			(void)onTarget;
			save::SetOptions(apply::OptionsText());
#ifdef LS_DEV_DENSITYTEST
			dev::AfterPoll(onTarget, now);
#endif
		}
	}

	struct FrameTask final : SFSETaskInterface::ITaskDelegate
	{
		// SFSE runs permanent tasks under its task mutex, on any thread that runs a command queue: the gate's state is
		// only touched with that mutex held.
		void Run() override
		{
			const std::uint32_t mainId = *Global<std::uint32_t>(kData_EngineMainThread);
			const std::uint32_t frame = *Global<std::uint32_t>(kData_EngineFrame);
			const std::uint32_t thread = GetCurrentThreadId();
			if (g_gate.Step(mainId, thread, frame) != swl::FrameGate::Result::Run || g_stopped) {
				return;
			}
			try {
				Job();
			} catch (...) {
				StopJob();
				log::Line("LS !!!! the frame job failed (C++ exception): no more settings are applied until the game restarts, and every site is kept; mode=amnesty backfill=1");
			}
		}
		void Destroy() override {}
	};
	FrameTask g_task;

	// The player message's five addresses are a group of their own: without them there is no message, nothing else changes.
	void SetNoticeRoute()
	{
		const bool good = VerifySet(kNoticeSet, g_state.library, g_state.library_image, [](bool ok, const char* line) {
			if (!ok) {
				log::Line("LS !!!! no player message can be shown: %s", seats::WithoutRefused(line));
			}
		});
		if (!good) {
			return;
		}
		const auto     at = [](NoticeRow row) { return Base() + kNoticeRows[row].At(); };
		notice::Route route;
		route.makeString = reinterpret_cast<decltype(route.makeString)>(at(kFn_MakeString));
		route.source = reinterpret_cast<decltype(route.source)>(at(kFn_NoticeSource));
		route.send = reinterpret_cast<decltype(route.send)>(at(kFn_SendEvent));
		route.release = reinterpret_cast<decltype(route.release)>(at(kFn_ReleaseString));
		route.vtable = reinterpret_cast<const void*>(at(kData_NoticeVtable));
		route.player = reinterpret_cast<void* const*>(at(kData_PlayerPointer));
		notice::SetRoute(route);
	}

	void OnDataLoaded()
	{
		if (!g_state.planned) {
			return;
		}
		g_state.planned = false;
		void* const dataHandler = *Global<void*>(kData_DataHandler);
		g_dataEpoch.Start(&FindEsmIndex);  // before the seats: R1 and R2 drive it from here on
		const std::uint8_t index = g_dataEpoch.EsmIndex();
		if (index == game::kNotLoaded) {
			log::Line("LS REFUSED esm not loaded: %s is not active; nothing is applied", kEsmName);
			FreeLibrary_();
			return;
		}
		// Another plugin may have changed the code we rely on during its own load.
		const std::uint32_t bad = VerifyAll(g_state.library, g_state.library_image, LogLine, true);
#ifdef LS_DEV_DENSITYTEST
		const bool devOk = dev::Verify(g_state.library, g_state.library_image, true);
#endif
		if (bad != 0) {
			log::Line("LS REFUSED a check changed after this plugin loaded (see the line above): nothing is applied");
			FreeLibrary_();
			return;
		}
		const char* why = "";
		// The seat groups print their own rows; here only whether the ledger can be used when its guards are not installed.
		const bool ledger = VerifySet(kSitesSet, g_state.library, g_state.library_image, [](bool, const char*) {}) &&
		                    VerifySet(kSaveSet, g_state.library, g_state.library_image, [](bool, const char*) {});
		const bool count = VerifySet(kCountSet, g_state.library, g_state.library_image, [](bool ok, const char* line) {
			if (!ok) {
				log::Line("LS !!!! the engine's count limits stay as they are: %s", seats::WithoutRefused(line));
			}
		});
		const bool markers = VerifySet(kMarkerSet, g_state.library, g_state.library_image, [](bool ok, const char* line) {
			if (!ok) {
				log::Line("LS !!!! the marker of a site that is built again stays unknown: %s", seats::WithoutRefused(line));
			}
		});
		const bool world = VerifySet(kSpineSet, g_state.library, g_state.library_image, [](bool ok, const char* line) {
			if (!ok) {
				log::Line("LS !!!! no world state in this session, its hours wait: %s", seats::WithoutRefused(line));
			}
		}) && VerifySet(kSaveSet, g_state.library, g_state.library_image, [](bool, const char*) {});
		const bool trips = VerifySet(kTravelSet, g_state.library, g_state.library_image, [](bool ok, const char* line) {
			if (!ok) {
				log::Line("LS !!!! no travel time in this session: %s", seats::WithoutRefused(line));
			}
		});
		spine::Spine* const spine = spine::Start(Base(), dataHandler, world);
		sites::Ledger* const sites = sites::Start(Base(), dataHandler, ledger, count, markers);
		if (!save::Start(Base(), options::g_engine.lookupForm, sites, spine, travel::SiteTrips(), &sites::Map(), why)) {
			seats::Refuse(seats::kGroup_Save, (std::string("the global ") + why + " of " + kEsmName + " is not there").c_str());
		}
		g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Save, &save::DropForms, &save::RenewForms);
		g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Spine, &spine::DropForms, nullptr);
		g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Presence, &presence::Drop, &presence::Load);
		if (const char* const other = presence::SlotsAt(Base())) {
			seats::Refuse(seats::kGroup_Presence, other);
		}
		g_state.patches = seats::Install(g_state.library, g_state.library_image);  // before the task: its first run finds them
		if (seats::Installed(seats::kGroup_Save)) {
			save::Open();
		}
		if (seats::Installed(seats::kGroup_Presence)) {
			presence::Open(
				Base(), options::g_engine.lookupForm, index, world, [] { return std::uint64_t{ GetTickCount64() }; },
				[] { return GetCurrentThreadId() == *Global<std::uint32_t>(kData_EngineMainThread); });
			spine->SetPresence(&presence::World());
		}
		sites::Open(seats::Installed(seats::kGroup_Sites), seats::Installed(seats::kGroup_Save));
		if (trips && !(world && seats::Installed(seats::kGroup_Save))) {
			log::Line("LS !!!! no travel time in this session: %s", world ? "the seat group S-save is not installed, a load could not be told from a trip" : "it needs the world state");
		}
		travel::Start(Base(), trips && world && seats::Installed(seats::kGroup_Save), seats::Installed(seats::kGroup_Travel));
		travel::OpenLanding(g_state.library, g_state.library_image, dataHandler, ledger && seats::Installed(seats::kGroup_Save) && seats::Installed(seats::kGroup_Land));
		SetNoticeRoute();
		FreeLibrary_();
#ifdef LS_DEV_DENSITYTEST
		if (devOk) {
			g_state.patches += dev::Install();
		} else {
			dev::Disarm("a dev check failed at data load (see the line above)");  // no seat, and no console line from the automated run
		}
#endif
		std::uint32_t options = 0;
		for (std::uint32_t i = 0; i < limits::kOptionCount; ++i) {
			float v = 0;
			options += options::ReadOption(i, v) == options::Read::Ok;
		}
		bool yes = false;
		options += options::ReadYesNo(limits::kTravelTimeOption, yes) == options::Read::Ok;
		save::LogCampaign();
		g_jobGate.Start(g_dataEpoch.Epoch());
		g_state.tasks->AddTaskPermanent(&g_task);
		log::Line("LS READY version=%s game=%u.%u.%u.%u checks=%u/%u patches=%u esm=%s index=%02X options=%u main.tid=%u", LS_VERSION_TEXT, kGameVersion[0],
			kGameVersion[1], kGameVersion[2], kGameVersion[3], g_state.checks, g_state.checks, g_state.patches, kEsmName, index, options,
			*Global<std::uint32_t>(kData_EngineMainThread));
	}

	void OnMessage(SFSEMessagingInterface::Message* message)
	{
		if (message && message->type == SFSEMessagingInterface::kMessage_PostDataLoad) {
			OnDataLoaded();
		}
	}
}

extern "C" __declspec(dllexport) SFSEPluginVersionData SFSEPlugin_Version = {
	SFSEPluginVersionData::kVersion,
	ls::kPluginVersion,
	LS_PLUGIN_NAME,
	LS_PLUGIN_AUTHOR,
	0,  // not address independent: exactly the version listed below, although the address library is used
	0,  // not structure independent
	{ ls::kGameVersionPacked, 0 },
	0,
	0,
	0,
};

// Returns false only while nothing of ours is reachable from the game.
extern "C" __declspec(dllexport) bool SFSEPlugin_Load(const SFSEInterface* sfse)
{
	FreeLibrary_();
	g_state = State{};
	if (!log::Open(L"LivingStarfield")) {
		OutputDebugStringA("Living Starfield: cannot open its log file, not loading\n");
		return false;
	}
	const std::uint32_t game = sfse->runtimeVersion;
	log::Line("LS %s %s, SFSE %08X, game %u.%u.%u.%u (%08X)", LS_PLUGIN_NAME, LS_VERSION_TEXT, sfse->sfseVersion, game >> 24, (game >> 16) & 0xFF,
		(game >> 4) & 0xFFF, game & 0xF, game);
#ifdef LS_DEV_DENSITYTEST
	log::Line("LS !!!! DEV BUILD (density test) - never ship: observer seats on block creation and CreateSite");
#endif
	if (game != kGameVersionPacked) {
		return Refuse("wrong game version: built for 1.16.244.0 only");
	}
	std::size_t librarySize = 0;
	g_state.libraryData = ReadAddressLibrary(librarySize);
	if (!g_state.libraryData) {
		return Refuse("address library: versionlib-1-16-244-0.bin is missing or unreadable");
	}
	if (const char* error = g_state.library.Load(g_state.libraryData, librarySize, kGameVersion)) {
		char why[160];
		std::snprintf(why, sizeof(why), "address library: %s", error);
		return Refuse(why);
	}
	g_state.library_image = GameImage();
	g_state.checks = static_cast<std::uint32_t>(kCheckCount) + static_cast<std::uint32_t>(kRangeCount);
	const std::uint32_t bad = VerifyAll(g_state.library, g_state.library_image, LogLine, false);
	if (bad != 0) {
		return Refuse("a check failed (see the REFUSED line above)");
	}
	options::g_engine.base = Base();
	options::g_engine.lookupForm = reinterpret_cast<game::LookupFormFn>(Base() + kChecks[kFn_LookupFormByID].At());

	const PluginHandle handle = sfse->GetPluginHandle();
	const auto*        messaging = static_cast<const SFSEMessagingInterface*>(sfse->QueryInterface(kInterface_Messaging));
	g_state.tasks = static_cast<const SFSETaskInterface*>(sfse->QueryInterface(kInterface_Task));
	if (!messaging || !g_state.tasks) {
		return Refuse("SFSE gave no messaging or task interface");
	}
	notice::Reset();
	travel::Reset(Base());
	const auto* trampoline = static_cast<const SFSETrampolineInterface*>(sfse->QueryInterface(kInterface_Trampoline));
	seats::Plan(g_state.library, g_state.library_image, trampoline, handle);
#ifdef LS_DEV_DENSITYTEST
	if (dev::Verify(g_state.library, g_state.library_image, false)) {
		dev::Plan(trampoline, handle, Base());
	} else {
		log::Line("LS dev REFUSED a dev seat check failed: no observer seat; the settings still apply");
	}
	dev::ReadIni(GameFolder(), Base());
#endif
	// From here on the DLL must stay loaded: the task and the branch pool point into it.
	HMODULE self = nullptr;
	if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&SFSEPlugin_Load), &self)) {
		return Refuse("the plugin could not pin itself in memory");
	}
	if (!messaging->RegisterListener(handle, "SFSE", OnMessage)) {
		return Refuse("SFSE did not take the message listener");
	}
	g_state.planned = true;
	log::Line("LS all %u checks passed; the task starts once the game data has loaded", g_state.checks);
	return true;
}
