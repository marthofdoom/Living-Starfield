// Loads the finished DLL the way SFSE does, but inside this test program instead of the game (Docs/PLAN-DENSITY-CHANCES.md
// 8.1 item 6). Starfield.exe is copied to its preferred address as plain data, so every check runs against the real
// bytes. The data the plugin reads after data load (our file, the options, the globals, the settings) is faked: the two
// lookup functions are redirected past the bytes the plugin checks, the setting objects are written into the copy.
// The test drives the SFSE task as the engine main thread and checks what the plugin writes and logs. The game never runs.
//
// The 23 release seats (Docs/PLAN-STARTER.md 10.1, Docs/PLAN-ALPHA.md 2.1): each group refused alone (a changed byte at load, a changed byte
// before data load, a write that fails, no branch pool), then every seat driven through a stand-in for its callee.
//
// The same program tests the dev DLL (LS_DEV_DENSITYTEST): then it also calls through its own seat and checks the DT
// lines, starts the automated run far enough to see its first console lines, and runs the landing scenarios (Docs/PLAN-
// LANDING.md 4.8): a small model of the game (console queue, saves and loads, the player, the planet state, Land) behind
// the real DLL, on a faked GetTickCount64, so a run of many minutes takes seconds.
//
// The per-save file through the seats SV1, LD2 and LD1, for both DLLs: LoadTestSave.h. The game session of stage W6 against a
// model of the game, dev DLL only: LoadTestW6.h. Stage W7 (markers of rebuilt sites, trips from the dev console): LoadTestMap.h.
// Site quotas and human presence, for both DLLs: LoadTestPresence.h.
//
// The DLL keeps its state for the life of a process, so the program starts itself once per scenario:
//   LoadTest <dll> <exe>             all: "main", the save scenarios, then for a dev DLL every landing scenario
//   LoadTest <dll> <exe> <scenario>  one, in this process
#include <Windows.h>
#include <ShlObj.h>

#include "PluginAPI.h"
#include "PresenceForms.h"
#ifdef LS_DEV_DENSITYTEST
#include "DevInternal.h"
#include "Log.h"
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#ifdef LS_DEV_DENSITYTEST
// What AutoRun.cpp, Landing.cpp and SiteCheck.cpp, linked into this program for the scenario "posted", need from the rest of the DLL.
static std::string g_unitLog;
namespace ls
{
	void log::Line(const char* format, ...)
	{
		char    text[2048];
		va_list args;
		va_start(args, format);
		std::vsnprintf(text, sizeof(text), format, args);
		va_end(args);
		g_unitLog += std::string(text) + "\n";
	}
	namespace dev
	{
		ConsoleRoute         g_console;
		const std::uint32_t* g_mainThreadId = nullptr;
		LandRoute            g_land;
		SiteRoute            g_siteRoute;
		std::atomic<std::uint64_t> g_blockCalls{ 0 };
	}
}
#endif

namespace
{
	constexpr std::uint64_t kBase = 0x140000000;
	constexpr std::uint64_t kOwnBase = 0x7F0000000;  // where CMakeLists.txt links this program
	constexpr std::uint32_t kLookupForm = 0x5DE3B0;   // checked: 8 bytes; the stub starts at +9, after sub rsp, 0x20
	constexpr std::uint32_t kLookupFile = 0x598430;   // checked: 8 bytes; the stub starts at +10, after sub rsp, 0x20
	constexpr std::uint32_t kExecuteLine = 0x1EA1E10;  // dev: checked 8 bytes; the stub starts at +10, before any push
	constexpr std::uint32_t kDataHandler = 0x5FD9B28;
	constexpr std::uint32_t kMainThreadId = 0x5E71700;
	constexpr std::uint32_t kFrameCounter = 0x58D5870;
	constexpr std::uint32_t kSaveLoadManager = 0x5E6D6E8;
	constexpr std::uint32_t kConsoleObject = 0x61E26B0;
	constexpr std::uint32_t kVtable = 0x4AFA820;
	constexpr std::uint8_t  kIndex = 0x42;
	struct SettingObject
	{
		std::uint32_t rva, nameRva;
	};
	// Max requests, Min requests, Max points, Min points, per scan.
	constexpr SettingObject kSettings[5] = { { 0x5E8F0A8, 0x4B3CE70 }, { 0x5E8F088, 0x4B3CE40 }, { 0x5E8F1A8, 0x4B3CB40 }, { 0x5E8F188, 0x4B3CB08 },
		{ 0x5E8F1C8, 0x4B3CA98 } };
	constexpr std::uint32_t kSeatCalls[6] = { 0x76E18A, 0x18AD67F, 0x18AEDAA, 0x18BA947, 0x18ACC1A, 0x1886327 };  // T1 T2 T3 T4 T4b T5
	constexpr std::uint32_t kDevOwn[1] = { 0x18ACC1A };  // T4b: only the dev DLL writes it
	struct ReleaseSeat
	{
		std::uint32_t at;
		const char*   name;
		int           group;
	};
	// What the site ledger calls. Checked: 10 bytes (13 of the two sources); the stubs start behind them.
	constexpr std::uint32_t kSiteLock = 0x22C8D10, kSiteUnlock = 0x2B6720, kMarkerData = 0x50A840, kAddSink = 0x22C8E80, kDiscoveredSource = 0xB9C020, kScannedSource = 0xB9BF40;
	constexpr std::uint32_t kMarkerType = 0x5EFD258, kMaxSavedOverlays = 0x5E8F248, kLandingBuffer = 0x5E8F818;
	constexpr std::uint32_t kReleaseCount = 23;
	constexpr ReleaseSeat kRelease[kReleaseCount] = { { 0x183C987, "SV1", 0 }, { 0x184177A, "LD2", 0 }, { 0x18417EF, "LD1", 0 }, { 0x18B31BA, "P1", 1 }, { 0x18B1DCB, "P2", 1 },
		{ 0x18B9FF5, "P3", 1 }, { 0x18BA02B, "P4", 1 }, { 0x77DA3A, "P5", 1 }, { 0x77DA65, "P6", 1 }, { 0x18B9E88, "P7", 2 }, { 0x18AD67F, "T2", 3 }, { 0x18AEDAA, "T3", 3 },
		{ 0x18BA947, "T4", 3 }, { 0x17BD0E6, "TT1", 4 }, { 0x21125F5, "TT2", 4 },
		{ 0x16D4C7A, "TT3", 4 }, { 0x16D4F5F, "TT4", 4 }, { 0x16BC5A6, "TT5", 4 }, { 0x1A28E49, "TT6", 4 }, { 0x1886327, "T5", 5 }, { 0x1897535, "R1", 6 }, { 0x1897B19, "R2", 6 }, { 0x76E18A, "T1", 7 } };
	constexpr const char*   kGroupName[8] = { "S-save", "S-sites", "S-sites P7", "S-create", "S-travel", "S-land", "S-reset", "S-presence" };
	constexpr std::uint32_t kGroupLast[8] = { 0x18417EF, 0x77DA65, 0x18B9E88, 0x18BA947, 0x1A28E49, 0x1886327, 0x1897B19, 0x76E18A };  // the last seat written: a failure there undoes the others
	constexpr std::uint32_t kGroupSeats[8] = { 0x0007, 0x01F8, 0x0200, 0x1C00, 0x7E000, 0x80000, 0x300000, 0x400000 };          // bits of kRelease
	constexpr std::uint32_t kAllRelease = 0x7FFFFF, kAllDevOwn = 0x800000;                      // bits of ChangedSeats
	constexpr std::uint32_t kReleaseForms = 0x593680, kLoadPlugins = 0x5994A0, kMainObject = 0x5E71710, kSaveGame1 = 0x18425D0, kReadSave = 0x1815620, kAfterLoad = 0x1844B30, kRemoveOne = 0x18B40B0, kCanRemove = 0x1328C90, kScanState = 0x1306E80, kSetScanned = 0x13070C0;
	constexpr std::uint32_t kBlockCreation = 0x18ABD60, kCreateSite = 0x18AB8D0, kRequestCount = 0x18AD7A0, kDrain = 0x1EA3130;
	constexpr std::uint32_t kLand = 0x17DEC70, kPlanetOf = 0x7791D0;  // checked 8 bytes, and 16 of Land; the stubs start behind them, Land's behind five pushes
	constexpr std::uint32_t kPlanetState = 0x5FD9C30, kPlayer = 0x5F43230, kNullCell = 0x61FAEB0, kPlanetContent = 0x61E1D80;
	constexpr std::uint32_t kMyGames = 0x5FD4260, kLocalSavePath = 0x5904168;
	constexpr std::uint32_t kConsoleQueued = 0x591DC20, kConsoleDone = 0x591DC40, kConsoleBlock = 0x591DC10, kConsoleNext = 0x591DC38, kConsoleBlockEnd = 0x591DC48;
	constexpr std::uint32_t kPlanetForm = 0x0005DEDA;
	// dev: the site check. Checked 8 bytes; each stub starts at the next instruction that no checked range covers.
	constexpr std::uint32_t kPlace = 0x78D370, kForEachCell = 0x585CB0, kForEachRef = 0xB1E190, kOverlayAt = 0xAD3520, kIs3D = 0x2075F00, kTes = 0x5E716F8;
	int                     g_failures = 0;

	void Check(bool ok, const char* what)
	{
		std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
		g_failures += !ok;
	}

	template <class T>
	void Put(void* object, std::size_t offset, T value)
	{
		std::memcpy(static_cast<std::uint8_t*>(object) + offset, &value, sizeof(value));
	}
	template <class T>
	T Get(const void* object, std::size_t offset)
	{
		T v;
		std::memcpy(&v, static_cast<const std::uint8_t*>(object) + offset, sizeof(v));
		return v;
	}

	// --- stand-in for SFSE ---
	std::uint8_t*                         g_pool = nullptr;
	SFSEMessagingInterface::EventCallback g_listener = nullptr;
	SFSETaskInterface::ITaskDelegate*     g_task = nullptr;
	int                                   g_pools = 0;

	constexpr std::size_t                 kPoolSize = 0x40000;
	std::size_t                           g_poolUsed = 0;
	bool                                  g_poolFull = false;

	void* Pool(PluginHandle, std::size_t size)
	{
		++g_pools;
		if (g_poolFull || g_poolUsed + size + 24 > kPoolSize) {
			return nullptr;
		}
		std::uint8_t* const at = g_pool + g_poolUsed + 8;  // odd alignment on purpose
		g_poolUsed += (size + 8 + 15) & ~std::size_t{ 15 };
		return at;
	}
	bool  Listen(PluginHandle, const char*, SFSEMessagingInterface::EventCallback callback) { g_listener = callback; return true; }
	void  Once(SFSETaskInterface::ITaskDelegate*) {}
	void  Permanent(SFSETaskInterface::ITaskDelegate* task) { g_task = task; }

	SFSETrampolineInterface g_trampoline{ 1, Pool, Pool };
	SFSEMessagingInterface  g_messaging{ 1, Listen, nullptr };
	SFSETaskInterface       g_tasks{ 1, Once, Permanent };

	void* Query(std::uint32_t id)
	{
		switch (id) {
		case kInterface_Trampoline: return &g_trampoline;
		case kInterface_Messaging: return &g_messaging;
		case kInterface_Task: return &g_tasks;
		default: return nullptr;
		}
	}
	PluginHandle Handle() { return 7; }

	// --- fake game data ---
	alignas(16) std::uint8_t g_file[0x300];
	alignas(16) std::uint8_t g_dataHandler[0x2000];
	alignas(16) std::uint8_t g_manager[0x1000];
	constexpr int            kOptionForms = 14;  // the numeric options, in the order of SettingLimits.h
	constexpr std::uint32_t  OptionId(int i) { return i < 12 ? 0x901 + i : 0x920 + i - 12; }
	constexpr int            OptionAt(std::uint32_t local) { return local >= 0x901 && local <= 0x90C ? static_cast<int>(local - 0x901) : (local == 0x920 || local == 0x921 ? static_cast<int>(local - 0x920) + 12 : -1); }
	alignas(16) std::uint8_t g_options[kOptionForms][0x100], g_yesNo[0x100];  // LS_TravelTime
	alignas(16) std::uint8_t g_globals[16][0x80];  // 11 targets, 5 campaign
	alignas(16) std::uint8_t g_console[0x100];
	bool                     g_fileLoaded = true;
	constexpr std::uint32_t  kTargetGlobals[11] = { 0x25ECD0, 0x25ECD1, 0x00119C, 0x0011AA, 0x0011B4, 0x0011A2, 0x0011A7, 0x0011AD, 0x276752, 0x276751, 0x2EDF20 };
	constexpr float          kEsmGlobals[11] = { 300, 400, 24, 34, 69, 34, 59, 84, 49, 74, 89 };
	constexpr float          kDefaults[kOptionForms] = { 10, 300, 400, 25, 35, 70, 35, 60, 85, 50, 75, 90, 2, 4 };

	std::vector<std::pair<std::uint32_t, void*>> g_forms;  // more forms, of the site scenario
	bool                     g_masterLoaded = false;
	alignas(16) std::uint8_t g_masterFile[0x300];
	void* g_planetForm = nullptr;  // what LookupFormByID gives for the land spots' PNDT form

	bool (*g_ownForms)(std::uint32_t id, void*& form) = nullptr;  // LoadTestReset.h: our file's forms behind a full reset. False: as before

	void* FakeLookupForm(std::uint32_t id)
	{
		if (void* form = nullptr; g_ownForms && g_ownForms(id, form)) {
			return form;
		}
		if (id == kPlanetForm) {
			return g_planetForm;
		}
		for (const auto& [known, form] : g_forms) {
			if (id == known) {
				return form;
			}
		}
		if ((id >> 24) == kIndex && OptionAt(id & 0xFFFFFF) >= 0) {
			return g_options[OptionAt(id & 0xFFFFFF)];
		}
		if (id == (std::uint32_t{ kIndex } << 24 | 0x914)) {
			return g_yesNo;
		}
		if ((id >> 24) == kIndex && (id & 0xFFFFFF) >= 0x800 && (id & 0xFFFFFF) <= 0x804) {
			return g_globals[11 + (id & 0xFFFFFF) - 0x800];
		}
		for (int i = 0; i < 11; ++i) {
			if (id == kTargetGlobals[i]) {
				return g_globals[i];
			}
		}
		return PresenceForms::now ? PresenceForms::now->Form(id) : nullptr;  // LoadTestPresence.h
	}

	void* FakeLookupFile(void* dataHandler, const char* name)
	{
		if (dataHandler == g_dataHandler && g_masterLoaded && _stricmp(name, "Starfield.esm") == 0) {
			return g_masterFile;
		}
		if (dataHandler != g_dataHandler || _stricmp(name, "LivingStarfield.esm") != 0 || !g_fileLoaded) {
			return nullptr;
		}
		return g_file;
	}

	std::vector<std::string> g_consoleLines;
	bool                     g_queueLines = false;  // the landing model: a line stays pending until the drain runs it
	void                     FakeExecuteLine(void* console, const char* format, ...)
	{
		va_list args;
		va_start(args, format);
		const char* line = va_arg(args, const char*);
		va_end(args);
		g_consoleLines.push_back(console == g_console && std::strcmp(format, "%s") == 0 ? line : std::string("BAD CALL"));
		if (g_queueLines) {
			auto* const queued = reinterpret_cast<std::uint64_t*>(kBase + kConsoleQueued);
			++*queued;
		}
	}

	std::uint8_t* g_campaign[5] = { g_globals[11], g_globals[12], g_globals[13], g_globals[14], g_globals[15] };  // the campaign globals of now
	float& Option(int i) { return *reinterpret_cast<float*>(g_options[i] + 0x74); }
	float  Global(int i) { return Get<float>(g_globals[i], 0x48); }

	void MakeFakeData(std::uint8_t* image)
	{
		Put<std::uint8_t>(g_file, 0x218, kIndex);
		for (int i = 0; i < kOptionForms; ++i) {
			Put<std::uint32_t>(g_options[i], 0x28, (std::uint32_t{ kIndex } << 24) | OptionId(i));
			Put<std::uint8_t>(g_options[i], 0x2E, 0xD8);
			Put<std::int8_t>(g_options[i], 0x7C, 1);
			Option(i) = kDefaults[i];
		}
		Put<std::uint32_t>(g_yesNo, 0x28, std::uint32_t{ kIndex } << 24 | 0x914);
		Put<std::uint8_t>(g_yesNo, 0x2E, 0xD8);
		Put<std::uint16_t>(g_yesNo, 0x68, 0x0101);  // value and default: yes
		for (int i = 0; i < 16; ++i) {
			const bool target = i < 11;
			Put<std::uint32_t>(g_globals[i], 0x28, target ? kTargetGlobals[i] : (std::uint32_t{ kIndex } << 24) | (0x800 + i - 11));
			Put<std::uint8_t>(g_globals[i], 0x2E, 0x0A);
			Put<std::uint32_t>(g_globals[i], 0x20, target ? 0x40u : 0u);
			Put<float>(g_globals[i], 0x48, target ? kEsmGlobals[i] : 0.0f);
		}
		// The ESM's GMST values, as the game holds them after data load.
		const std::uint32_t esm[4] = { 10, 8, 30, 0 };
		for (int i = 0; i < 5; ++i) {
			Put<std::uint64_t>(image, kSettings[i].rva, kBase + kVtable);
			Put<std::uint64_t>(image, kSettings[i].rva + 0x18, kBase + kSettings[i].nameRva);
			if (i < 4) {
				Put<std::uint32_t>(image, kSettings[i].rva + 8, esm[i]);
			} else {
				Put<float>(image, kSettings[i].rva + 8, 8.0f);
			}
		}
		Put<std::uint32_t>(image, kMaxSavedOverlays + 8, 100);
		Put<std::uint32_t>(image, kLandingBuffer + 8, 3);
		Put<void*>(image, kDataHandler, g_dataHandler);
		Put<void*>(image, kSaveLoadManager, g_manager);
		Put<std::uint32_t>(image, kMainThreadId, GetCurrentThreadId());
		Put<void*>(image, kConsoleObject, g_console);
	}

	std::uint32_t Setting(int i) { return Get<std::uint32_t>(reinterpret_cast<void*>(kBase), kSettings[i].rva + 8); }
	float         SettingF(int i) { return Get<float>(reinterpret_cast<void*>(kBase), kSettings[i].rva + 8); }
	void          SetSetting(int i, std::uint32_t v) { Put<std::uint32_t>(reinterpret_cast<void*>(kBase), kSettings[i].rva + 8, v); }

	// A jump (mov rax, imm64; jmp rax) placed after the bytes the plugin checks, behind code that undoes the prologue
	// run so far, so the fake is entered with the caller's stack and arguments.
	struct Redirect
	{
		std::uint32_t      at;
		std::vector<std::uint8_t> undo;
		const void*        to;
		std::uint8_t       saved[24];
		std::size_t        size;
	};
	std::vector<Redirect> g_redirects;
	std::vector<Redirect> g_lateRedirects;  // over bytes the plugin checks at data load: out while it does
	bool                  g_redirected = false;

	void Redirects(std::uint8_t* image, bool on, std::vector<Redirect>& list)
	{
		for (std::size_t i = 0; i < list.size(); ++i) {
			Redirect& r = list[on ? i : list.size() - 1 - i];  // backwards: two may lie over the same bytes
			r.size = r.undo.size() + 12;
			if (on) {
				std::memcpy(r.saved, image + r.at, r.size);
				std::memcpy(image + r.at, r.undo.data(), r.undo.size());
				std::uint8_t* j = image + r.at + r.undo.size();
				j[0] = 0x48;
				j[1] = 0xB8;
				Put<const void*>(j, 2, r.to);
				j[10] = 0xFF;
				j[11] = 0xE0;
			} else {
				std::memcpy(image + r.at, r.saved, r.size);
			}
		}
		FlushInstructionCache(GetCurrentProcess(), image, 0x6000000);
	}
	void Redirects(std::uint8_t* image, bool on)
	{
		g_redirected = on;
		Redirects(image, on, g_redirects);
		Redirects(image, on, g_lateRedirects);
	}

	// --- the engine's side of the site ledger ---
	std::vector<std::pair<void*, void*>> g_sinks;  // source, sink
	int                                  g_locks = 0, g_unlocks = 0;
	void                                 FakeSiteLock(void*) { ++g_locks; }
	void                                 FakeSiteUnlock(void*) { ++g_unlocks; }
	void*                                FakeMarkerData(void* extra) { return extra; }
	void                                 FakeAddSink(void* source, void* sink) { g_sinks.emplace_back(source, sink); }
	int                                  g_discoveredSource = 0, g_scannedSource = 0;
	void*                                FakeDiscoveredSource() { return &g_discoveredSource; }
	void*                                FakeScannedSource() { return &g_scannedSource; }
	void                                 MarkerRedirects();  // LoadTestMap.h
	void                                 SiteRedirects()
	{
		MarkerRedirects();
		g_redirects.push_back({ kSiteLock + 10, {}, reinterpret_cast<const void*>(&FakeSiteLock), {}, 0 });
		g_redirects.push_back({ kSiteUnlock + 10, { 0x48, 0x83, 0xE9, 0x04 }, reinterpret_cast<const void*>(&FakeSiteUnlock), {}, 0 });  // sub rcx, 4
		g_redirects.push_back({ kMarkerData + 10, {}, reinterpret_cast<const void*>(&FakeMarkerData), {}, 0 });
		g_redirects.push_back({ kAddSink + 10, {}, reinterpret_cast<const void*>(&FakeAddSink), {}, 0 });
		g_redirects.push_back({ kDiscoveredSource + 13, { 0x48, 0x83, 0xC4, 0x28 }, reinterpret_cast<const void*>(&FakeDiscoveredSource), {}, 0 });  // add rsp, 0x28
		g_redirects.push_back({ kScannedSource + 13, { 0x48, 0x83, 0xC4, 0x28 }, reinterpret_cast<const void*>(&FakeScannedSource), {}, 0 });
	}

	std::vector<std::uint8_t> MapGame(const wchar_t* path)
	{
		std::ifstream             in(path, std::ios::binary | std::ios::ate);
		std::vector<std::uint8_t> file(in ? static_cast<std::size_t>(in.tellg()) : 0);
		in.seekg(0);
		in.read(reinterpret_cast<char*>(file.data()), static_cast<std::streamsize>(file.size()));
		if (file.size() < 0x1000) {
			return {};
		}
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(file.data() + reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data())->e_lfanew);
		auto*       image = static_cast<std::uint8_t*>(
            VirtualAlloc(reinterpret_cast<void*>(kBase), nt->OptionalHeader.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
		if (!image) {
			return {};
		}
		std::memcpy(image, file.data(), nt->OptionalHeader.SizeOfHeaders);
		// The game's TLS callbacks must not run here. Once this program has thread-local data of its own (a function's static object is
		// enough), the loader calls them for each new thread, and they write 0x2B20 bytes behind our small block: a fault it swallows,
		// or, where memory is mapped, a broken heap.
		const std::size_t tls = reinterpret_cast<const std::uint8_t*>(&nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS]) - file.data();
		std::memset(image + tls, 0, sizeof(IMAGE_DATA_DIRECTORY));
		const auto* section = IMAGE_FIRST_SECTION(nt);
		for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
			std::memcpy(image + section[i].VirtualAddress, file.data() + section[i].PointerToRawData,
				(std::min)(section[i].SizeOfRawData, section[i].Misc.VirtualSize));
		}
		g_pool = static_cast<std::uint8_t*>(
			VirtualAlloc(image + nt->OptionalHeader.SizeOfImage + 0x100000, kPoolSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
		return { image, image + nt->OptionalHeader.SizeOfImage };
	}

	// Makes GetModuleHandle(nullptr) treat the copied image as the main program. `base` = this program's own base puts it
	// back: an exception finds this program's unwind data only then.
	void PretendToBeGame(std::uint64_t base = kBase)
	{
		auto* peb = reinterpret_cast<std::uint8_t*>(__readgsqword(0x60));
		auto* ldr = *reinterpret_cast<std::uint8_t**>(peb + 0x18);
		auto* first = *reinterpret_cast<std::uint8_t**>(ldr + 0x10);
		*reinterpret_cast<std::uint64_t*>(first + 0x30) = base;
		*reinterpret_cast<std::uint64_t*>(peb + 0x10) = base;
	}

	std::wstring KnownFolder(REFKNOWNFOLDERID id)
	{
		PWSTR path = nullptr;
		if (FAILED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, nullptr, &path))) {
			return {};
		}
		std::wstring out = path;
		CoTaskMemFree(path);
		return out;
	}

	std::string ReadLog()
	{
		const std::wstring path = KnownFolder(FOLDERID_Documents) + L"\\My Games\\Starfield\\SFSE\\Logs\\LivingStarfield.log";
		const HANDLE       file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
		std::string        text(1 << 22, 0);
		DWORD              done = 0;
		if (file != INVALID_HANDLE_VALUE) {
			ReadFile(file, text.data(), static_cast<DWORD>(text.size()), &done, nullptr);
			CloseHandle(file);
		}
		text.resize(done);
		return text;
	}
	bool Logged(const char* text) { return ReadLog().find(text) != std::string::npos; }
	std::size_t Count(const char* text)
	{
		const std::string log = ReadLog();
		std::size_t       n = 0;
		for (std::size_t at = log.find(text); at != std::string::npos; at = log.find(text, at + 1)) {
			++n;
		}
		return n;
	}

	std::wstring TestFolder()
	{
		wchar_t exe[MAX_PATH];
		GetModuleFileNameW(nullptr, exe, MAX_PATH);
		std::wstring path = exe;
		path.resize(path.find_last_of(L"\\/") + 1);
		return path;
	}

	std::vector<std::uint8_t> ReadAll(const std::wstring& path)
	{
		std::ifstream in(path, std::ios::binary);
		return { std::istreambuf_iterator<char>(in), {} };
	}
	void WriteAll(const std::wstring& path, const void* data, std::size_t size)
	{
		DeleteFileW(path.c_str());
		std::ofstream out(path, std::ios::binary | std::ios::trunc);
		out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
	}

	void DataLoaded()
	{
		SFSEMessagingInterface::Message message{ "SFSE", SFSEMessagingInterface::kMessage_PostDataLoad, 0, nullptr };
		if (g_redirected) {
			Redirects(reinterpret_cast<std::uint8_t*>(kBase), false, g_lateRedirects);
		}
		g_listener(&message);
		if (g_redirected) {
			Redirects(reinterpret_cast<std::uint8_t*>(kBase), true, g_lateRedirects);
		}
	}

	// One engine frame: SFSE runs the task on another thread first (ignored by the gate), then on the main thread.
	std::uint32_t g_frame = 1;
	bool          g_pairValid = true;
	void Frame(std::uint8_t* image)
	{
		Put<std::uint32_t>(image, kFrameCounter, ++g_frame);
		g_task->Run();
		g_task->Run();  // the same frame again: the gate drops it
		g_pairValid &= Setting(1) < Setting(0);
	}
	bool FramesUntil(std::uint8_t* image, int maxFrames, auto&& done)
	{
		for (int i = 0; i < maxFrames; ++i) {
			Frame(image);
			if (done()) {
				return true;
			}
			Sleep(4);
		}
		return false;
	}

	// --- a failed seat write. The DLL's import of VirtualProtect is pointed at a fake that refuses one range.
	using VirtualProtectFn = BOOL(WINAPI*)(LPVOID, SIZE_T, DWORD, PDWORD);
	VirtualProtectFn g_realProtect = nullptr;
	std::uintptr_t   g_refuseAt = 0;  // VirtualProtect fails for any range touching [g_refuseAt, g_refuseAt + 5)
	std::uint32_t    g_refused = 0;
	bool             g_refuseGroupAfter = false;  // after the first refusal also for the seats of S-save: no undo works
	BOOL WINAPI      FakeVirtualProtect(LPVOID address, SIZE_T size, DWORD protect, PDWORD old)
	{
		const auto at = reinterpret_cast<std::uintptr_t>(address);
		bool       refuse = g_refuseAt && at < g_refuseAt + 5 && g_refuseAt < at + size;
		for (int i = 0; i < 3 && g_refuseAt && g_refuseGroupAfter && g_refused; ++i) {
			refuse |= at < kBase + kRelease[i].at + 5 && kBase + kRelease[i].at < at + size;
		}
		if (refuse) {
			++g_refused;
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
		return g_realProtect(address, size, protect, old);
	}
	// Sets the DLL's import address entry for `name` to `to`; returns the old pointer, null when the DLL does not import it.
	void* HookImport(HMODULE dll, const char* name, void* to)
	{
		auto* const base = reinterpret_cast<std::uint8_t*>(dll);
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
		const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
		for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); dir.VirtualAddress && d->Name; ++d) {
			const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
			auto*       slots = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
			for (; names->u1.AddressOfData; ++names, ++slots) {
				if (IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal) ||
					std::strcmp(reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name, name) != 0) {
					continue;
				}
				DWORD old = 0;
				VirtualProtect(&slots->u1.Function, sizeof(slots->u1.Function), PAGE_READWRITE, &old);
				void* const was = reinterpret_cast<void*>(slots->u1.Function);
				slots->u1.Function = reinterpret_cast<ULONGLONG>(to);
				VirtualProtect(&slots->u1.Function, sizeof(slots->u1.Function), old, &old);
				return was;
			}
		}
		return nullptr;
	}

	// --- the seats ---
	// The seats whose rel32 differs from the game file: bit i = kRelease[i], bit 23 + i = kDevOwn[i]. ~0 when any other
	// byte of the image differs.
	std::uint32_t ChangedSeats(const std::uint8_t* image, const std::vector<std::uint8_t>& pristine)
	{
		std::uint32_t seats = 0;
		for (std::size_t block = 0; block < pristine.size(); block += 4096) {
			const std::size_t size = (std::min)(std::size_t{ 4096 }, pristine.size() - block);
			if (std::memcmp(image + block, pristine.data() + block, size) == 0) {
				continue;
			}
			for (std::size_t i = block; i < block + size; ++i) {
				if (image[i] == pristine[i]) {
					continue;
				}
				std::uint32_t bit = 0;
				for (std::uint32_t k = 0; k < kReleaseCount + std::size(kDevOwn); ++k) {
					const std::uint32_t at = k < kReleaseCount ? kRelease[k].at : kDevOwn[k - kReleaseCount];
					bit |= i > at && i < at + 5 ? 1u << k : 0u;  // the E8 stays, the rel32 changes
				}
				if (!bit) {
					return ~0u;
				}
				seats |= bit;
			}
		}
		return seats;
	}
	void RestoreSeats(std::uint8_t* image, const std::vector<std::uint8_t>& pristine)
	{
		for (std::uint32_t k = 0; k < kReleaseCount + std::size(kDevOwn); ++k) {
			const std::uint32_t at = k < kReleaseCount ? kRelease[k].at : kDevOwn[k - kReleaseCount];
			std::memcpy(image + at, pristine.data() + at, 5);
		}
	}
	// What must be installed when `group` is refused: the others, without P7 when S-sites is missing, without S-save when S-reset is, without S-presence when
	// either is; the dev DLL's own seat needs S-create, S-land and S-presence. -1: nothing refused.
	std::uint32_t Expected(int group, bool dev)
	{
		std::uint32_t seats = kAllRelease;
		if (group >= 0) {
			seats &= ~kGroupSeats[group];
			seats &= group == 1 ? ~kGroupSeats[2] : (group == 6 ? ~(kGroupSeats[0] | kGroupSeats[7]) : (group == 0 ? ~kGroupSeats[7] : ~0u));
		}
		return dev && (seats & kGroupSeats[3]) && (seats & kGroupSeats[5]) && (seats & kGroupSeats[7]) ? seats | kAllDevOwn : seats;
	}
	// One load and one data load with something wrong; the image is put back afterwards. Returns ChangedSeats, ~0 when the
	// plugin did not go on (no listener, no task).
	struct Wrong
	{
		std::uint32_t atLoad = 0, atDataLoad = 0;  // a byte changed before the load, or between load and data load
		std::uint32_t refuseWrite = 0;             // VirtualProtect fails for this seat
	};
	std::uint32_t SeatCycle(HMODULE dll, bool (*load)(const SFSEInterface*), const SFSEInterface& sfse, std::uint8_t* image, const std::vector<std::uint8_t>& pristine, const Wrong& wrong)
	{
		g_listener = nullptr;
		g_task = nullptr;
		if (wrong.atLoad) {
			image[wrong.atLoad] ^= 0x10;
		}
		bool ok = load(&sfse) && g_listener;
		if (wrong.atDataLoad) {
			image[wrong.atDataLoad] ^= 0x10;
		}
		void* real = nullptr;
		if (wrong.refuseWrite) {
			real = HookImport(dll, "VirtualProtect", reinterpret_cast<void*>(&FakeVirtualProtect));
			ok &= real != nullptr;
			g_realProtect = reinterpret_cast<VirtualProtectFn>(real);
			g_refuseAt = kBase + wrong.refuseWrite;
			g_refused = 0;
		}
		if (ok) {
			Redirects(image, true);
			DataLoaded();
			Redirects(image, false);
		}
		if (real) {
			g_refuseAt = 0;
			HookImport(dll, "VirtualProtect", real);
			ok &= g_refused > 0;
		}
		for (const std::uint32_t at : { wrong.atLoad, wrong.atDataLoad }) {
			if (at) {
				image[at] ^= 0x10;
			}
		}
		ok &= g_task != nullptr;
		g_task = nullptr;
		// Without its guards the ledger raises the two settings by which the game deletes by number.
		std::uint32_t raised = 0;
		for (const std::uint32_t at : { kMaxSavedOverlays + 8, kLandingBuffer + 8 }) {
			raised += Get<std::uint32_t>(image, at) == 1000000;
			std::memcpy(image + at, pristine.data() + at, 4);
		}
		const std::uint32_t seats = ChangedSeats(image, pristine);
		ok &= raised == (seats != ~0u && (seats & kGroupSeats[1]) ? 0u : 2u);
		RestoreSeats(image, pristine);
		return ok ? seats : ~0u;
	}
	bool PatchesLine(std::uint32_t seats)
	{
		int n = 0;
		for (std::uint32_t s = seats; s; s &= s - 1) {
			++n;
		}
		char text[40];
		std::snprintf(text, sizeof(text), "patches=%d esm=", n);
		return Logged(text);
	}

	// Stand-ins for the callees of SV1, LD2, LD1 and P1 to P7: what they were called with, and a result that fills the register.
	struct Call
	{
		std::uint32_t  callee;
		std::uintptr_t a, b, c, d;
		bool           operator==(const Call&) const = default;
	};
	std::vector<Call>        g_calls;
	std::uintptr_t           g_answer = 0;
	bool                     g_throw = false;
	template <std::uint32_t Callee>
	std::uintptr_t FakeOne(std::uintptr_t a)
	{
		g_calls.push_back({ Callee, a, 0, 0, 0 });
		return g_answer;
	}
	template <std::uint32_t Callee>
	std::uintptr_t FakeTwo(std::uintptr_t a, std::uintptr_t b)
	{
		g_calls.push_back({ Callee, a, b, 0, 0 });
		return g_answer;
	}
	std::uintptr_t FakeReadSave(std::uintptr_t a, std::uintptr_t b, std::uintptr_t c, std::uintptr_t d)
	{
		g_calls.push_back({ kReadSave, a, b, c, d });
		if (g_throw) {
			throw 1234;
		}
		return g_answer;
	}
	std::uintptr_t Through(std::uint32_t site)
	{
		const auto rel = Get<std::int32_t>(reinterpret_cast<void*>(kBase), site + 1);
		return static_cast<std::uintptr_t>(static_cast<std::int64_t>(kBase + site + 5) + rel);
	}
	// The calendar's advance and the grav jump, behind TT1 and TT2.
	constexpr std::uint32_t kAdvance = 0x18778E0, kGravJump = 0x210D7B0;
	struct Advanced
	{
		std::uintptr_t calendar;
		float          seconds;
	};
	std::vector<Advanced> g_advanced;
	void                  FakeAdvance(std::uintptr_t calendar, float seconds) { g_advanced.push_back({ calendar, seconds }); }
	using AdvanceFn = void (*)(std::uintptr_t, float);
	// The star map's requests, behind TT3, TT4 and TT6; and its landing, behind TT5.
	constexpr std::uint32_t     kRequest = 0x1A67830;
	std::vector<std::uintptr_t> g_mapArguments;
	template <class... A>
	std::uintptr_t FakeMap(A... a)
	{
		g_mapArguments = { a... };
		return g_answer;
	}
	template <std::size_t... I>
	std::uintptr_t MapCall(std::uint32_t site, const std::uintptr_t* a, std::index_sequence<I...>)
	{
		return reinterpret_cast<std::uintptr_t (*)(decltype(static_cast<std::uintptr_t>(I))...)>(Through(site))(a[I]...);
	}

	std::uintptr_t g_siteArgs[11];
	alignas(16) std::uint8_t g_source[0x40], g_result[0x40], g_raw[16];
	int g_counts = 0, g_sites = 0;

	using SiteFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t,
		std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t);
	using TwoFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t);

	std::uintptr_t FakeCreateSite(std::uintptr_t a1, std::uintptr_t a2, std::uintptr_t a3, std::uintptr_t a4, std::uintptr_t a5, std::uintptr_t a6,
		std::uintptr_t a7, std::uintptr_t a8, std::uintptr_t a9, std::uintptr_t a10, std::uintptr_t a11)
	{
		const std::uintptr_t got[11] = { a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11 };
		++g_sites;
		return std::equal(std::begin(got), std::end(got), std::begin(g_siteArgs)) ? reinterpret_cast<std::uintptr_t>(g_result) : 0;
	}
	std::uintptr_t FakeRequestCount(std::uintptr_t a, std::uintptr_t b)
	{
		++g_counts;
		return a == 0x1111 && b == 0x2222 ? 7 : 0;
	}
	std::uintptr_t FakeBlockCreation(std::uintptr_t manager, std::uintptr_t request)
	{
		// The block creation draws its count (T4b) and makes one site (T2), as the game's does.
		const std::uintptr_t n = reinterpret_cast<TwoFn>(Through(kSeatCalls[4]))(0x1111, 0x2222);
		const auto           s = reinterpret_cast<SiteFn>(Through(kSeatCalls[1]));
		const std::uintptr_t r = s(g_siteArgs[0], g_siteArgs[1], g_siteArgs[2], g_siteArgs[3], g_siteArgs[4], g_siteArgs[5], g_siteArgs[6], g_siteArgs[7],
			g_siteArgs[8], g_siteArgs[9], g_siteArgs[10]);
		return manager == 0x3333 && request == 0x4444 && n == 7 && r == reinterpret_cast<std::uintptr_t>(g_result) ? 0x5555 : 0;
	}
}

// ---------------------------------------------------------------- dev build: the landing scenarios (Docs/PLAN-LANDING.md 4.8)
namespace
{
	// The model of the game. Every stand-in runs on the main thread, as the real functions do.
	alignas(16) std::uint8_t g_player[0x1000], g_inside[0x200], g_outside[0x200], g_planet[0x200], g_content[0x400], g_pndt[0x80], g_otherForm[0x80];
	alignas(16) std::uint8_t g_worldspace[0x40];
	constexpr std::uint32_t  kBodyId = 4711, kNullHandle = 0x00100000, kCellHandle = 0x00A0B0C0;

	struct Origin
	{
		std::uint8_t  hemisphere;
		std::uint32_t u, v, bu, bv;
	};
	struct Place3
	{
		double lon, lat;
		Origin origin;
		float  pos[3];
	};
	// Spots A, B, C of the test ini with the origins and arrival positions the plan predicts (3).
	constexpr Place3 kPlaces[3] = { { 33.6, 7.05, { 0, 232, 204, 0, 8 }, { -400, -200, 50 } }, { 153.5, 7.25, { 0, 20, 190, 8, 8 }, { -500, 600, 60 } },
		{ 43.5, 43.85, { 0, 168, 166, 8, 8 }, { -400, 200, 70 } } };

	struct LandCall
	{
		std::uint32_t body, marker, cellBefore;
		double        lon, lat;
		bool          ship, main, inTask, drained;
		std::int32_t  mode;
	};
	std::vector<LandCall> g_lands;
	std::uint64_t         g_clock = 1000000;  // GetTickCount64 of the DLL
	int                   g_drains = 0, g_badDrains = 0;
	bool                  g_inTask = false, g_drainRan = false;  // the drain ran in this pass
	std::size_t           g_linesRun = 0;
	// what the model does
	bool          g_nullCell = false, g_noTravel = false, g_keepOrigin = false, g_keepBody = false, g_marker = false;
	bool          g_autoArrive = true, g_followX = true, g_followY = true, g_loadGap = true, g_nestedFrame = false;
	float         g_landAt[3]{}, g_offset[2]{}, g_sink = 0;
	bool          g_haveLandAt = false;
	std::uint64_t g_callMs = 3000;
	void*         g_planetOf = nullptr;
	void (*g_afterDrain)() = nullptr;  // runs at the end of the drain stand-in: another thread's work between our two reads
	// The save file: what a `save` line does with it, and when (simulated ms after the line).
	enum class SaveMode
	{
		AtOnce,
		Never,
		Gone,  // an older file is deleted, no new one comes
		Empty,
		Slow,  // written from 30 s on, a piece every 2 s, complete at 50 s
	} g_saveMode = SaveMode::AtOnce;
	std::uint64_t g_saveAt = 0;
	int           g_savePieces = 0;
	std::string   g_saveName;
	const char*   g_localSavePath = "__MO_Saves\\";
	bool          g_fastArrive = false;  // the player update of the very next pass takes the travel request
	int  g_loadStage = 0;
	bool g_saveNow = false, g_gapLoadNow = false, g_travelSeen = false;

	// The created sites: what CreateSite makes at a landing, and what stands there.
	struct ModelSite
	{
		double lon, lat;  // the world position is {1000 x lon, 1000 x lat} (the middle of the cell: + 50)
		float  ground;    // what the game's terrain says, 0 = unknown
		float  floor;     // where a falling player stops
		int    refs, loaded;
		float  refZ;      // their height
		bool   cells;     // the site's cells get attached
		std::uint32_t planet;
	};
	std::vector<ModelSite> g_model;
	alignas(16) std::uint8_t g_instances[8][0x40], g_cells[9][0x200], g_cellXY[9][0x10], g_refs[9][8][0x100], g_layout[0x40], g_tes[0x10];
	void* g_refPointers[9][8];
	int   g_placeCalls = 0, g_badSiteCalls = 0;
	bool  g_fallModel = false;
	void  SiteCall()  // every one of them: on the main thread, outside the frame job, after the console queue drain
	{
		g_badSiteCalls += GetCurrentThreadId() != Get<std::uint32_t>(reinterpret_cast<void*>(kBase), kMainThreadId) || g_inTask || !g_drainRan;
	}
	std::uintptr_t FakeMakeSite(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t raw, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t,
		std::uintptr_t, std::uintptr_t, std::uintptr_t)
	{
		for (std::size_t i = 0; i < g_model.size(); ++i) {
			if (std::memcmp(&g_model[i].lon, reinterpret_cast<const void*>(raw), 16) == 0) {
				return reinterpret_cast<std::uintptr_t>(g_instances[i]);
			}
		}
		return 0;
	}
	void MakeSites()
	{
		for (std::size_t i = 0; i < g_model.size(); ++i) {
			const ModelSite& m = g_model[i];
			Put<std::uint32_t>(g_instances[i], 0x28, 0xFF000100 + static_cast<std::uint32_t>(i));
			Put<std::uint32_t>(g_layout, 0x28, 0x000ABCDE);
			Put<void*>(g_cells[i], 0x58, g_cellXY[i]);
			Put<std::int32_t>(g_cellXY[i], 0, static_cast<std::int32_t>(i));
			Put<void*>(g_cells[i], 0x110, i % 2 ? static_cast<void*>(g_instances[i]) : g_worldspace);  // both ways a cell can carry it
			for (int r = 0; r < m.refs; ++r) {
				g_refPointers[i][r] = g_refs[i][r];
				Put<float>(g_refs[i][r], 0x8C, static_cast<float>(1000 * m.lon));
				Put<float>(g_refs[i][r], 0x90, static_cast<float>(1000 * m.lat));
				Put<float>(g_refs[i][r], 0x94, m.refZ);
			}
			using Site11 = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t,
				std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t);
			reinterpret_cast<Site11>(Through(kSeatCalls[2]))(m.planet, 0, reinterpret_cast<std::uintptr_t>(g_layout), reinterpret_cast<std::uintptr_t>(&m.lon), 0, 0, 0, 0, 0, 0,
				0);
		}
	}
	float* FakePlace(void* state, float* out, const double* coords)
	{
		SiteCall();
		++g_placeCalls;
		g_badSiteCalls += state != g_planet;
		out[0] = static_cast<float>(1000 * coords[0]);
		out[1] = static_cast<float>(1000 * coords[1]);
		out[2] = 0;
		for (const ModelSite& m : g_model) {
			out[2] = m.lon == coords[0] ? m.ground : out[2];
		}
		return out;
	}
	bool Beside(const ModelSite& m) { return std::fabs(Get<float>(g_player, 0x8C) - 1000 * m.lon - 50) < 1 && std::fabs(Get<float>(g_player, 0x90) - 1000 * m.lat - 50) < 1; }
	// The walks call their object through its table, as the game does: the second function with a cell, the third with a ref's address.
	std::int32_t FakeForEachCell(void* tes, void*** walk, void* only)
	{
		SiteCall();
		g_badSiteCalls += tes != g_tes || only != nullptr;
		const auto call = [&](void* cell) { g_badSiteCalls += reinterpret_cast<std::int32_t (*)(void*, void*)>((*walk)[1])(walk, cell) != 1; };
		call(g_inside);
		call(g_outside);
		for (std::size_t i = 0; i < g_model.size(); ++i) {
			if (g_model[i].cells && Beside(g_model[i])) {
				call(g_cells[i]);
			}
		}
		return 1;
	}
	std::int32_t FakeForEachRef(void* cell, void*** walk, bool active)
	{
		SiteCall();
		g_badSiteCalls += active;
		for (std::size_t i = 0; i < g_model.size(); ++i) {
			for (int r = 0; cell == g_cells[i] && r < g_model[i].refs; ++r) {
				g_badSiteCalls += reinterpret_cast<std::int32_t (*)(void*, void**)>((*walk)[2])(walk, &g_refPointers[i][r]) != 1;
			}
		}
		return 1;
	}
	void* FakeOverlayAt(void* worldspace, const std::int32_t* xy)
	{
		SiteCall();
		for (std::size_t i = 0; i < g_model.size(); ++i) {
			if (reinterpret_cast<const std::uint8_t*>(xy) == g_cellXY[i]) {
				g_badSiteCalls += worldspace != g_worldspace && worldspace != g_instances[i];
				return g_instances[i];
			}
		}
		return nullptr;
	}
	bool FakeIs3D(void*, std::uint32_t, void** ref)
	{
		SiteCall();
		for (std::size_t i = 0; i < g_model.size(); ++i) {
			for (int r = 0; r < g_model[i].loaded; ++r) {
				if (*ref == g_refs[i][r]) {
					return true;
				}
			}
		}
		return false;
	}

	std::uint8_t* Image() { return reinterpret_cast<std::uint8_t*>(kBase); }

	ULONGLONG WINAPI FakeTickCount() { return g_clock; }

	void SetOrigin(const Origin& o)
	{
		Put<std::uint8_t>(g_planet, 0xC8, o.hemisphere);
		Put<std::uint32_t>(g_planet, 0xC8 + 0x4, o.u);
		Put<std::uint32_t>(g_planet, 0xC8 + 0x8, o.v);
		Put<std::uint32_t>(g_planet, 0xC8 + 0x14, o.bu);
		Put<std::uint32_t>(g_planet, 0xC8 + 0x18, o.bv);
	}
	void SetPosition(float x, float y, float z)
	{
		Put<float>(g_player, 0x8C, x);
		Put<float>(g_player, 0x90, y);
		Put<float>(g_player, 0x94, z);
	}
	void SetCell(void* cell) { Put<void*>(g_player, 0xB0, cell); }
	void SetTravel(bool on) { Put<std::uint8_t>(g_player, 0xA9D, on ? 1 : 0); }

	std::wstring SaveFileOf(const std::string& name) { return TestFolder() + L"__MO_Saves\\" + std::wstring(name.begin(), name.end()) + L".sfs"; }

	std::uintptr_t FakeDrain(std::uintptr_t console)
	{
		++g_drains;
		g_drainRan = true;
		g_badDrains += console != reinterpret_cast<std::uintptr_t>(g_console) || g_inTask;
		if (!g_queueLines) {
			Put<std::uint64_t>(reinterpret_cast<void*>(kBase), kConsoleNext, Get<std::uint64_t>(reinterpret_cast<void*>(kBase), kConsoleQueued));
			return 0x7777;
		}
		for (; g_linesRun < g_consoleLines.size(); ++g_linesRun) {
			const std::string& l = g_consoleLines[g_linesRun];
			float              v = 0;
			if (l.rfind("save ", 0) == 0) {
				g_saveNow = true;
				g_saveName = l.substr(5);
				g_saveAt = g_clock;
				g_savePieces = 0;
				if (g_saveMode == SaveMode::Gone) {
					DeleteFileW(SaveFileOf(g_saveName).c_str());
				}
				if (g_saveMode == SaveMode::AtOnce || g_saveMode == SaveMode::Empty) {
					WriteAll(SaveFileOf(g_saveName), "SFS", g_saveMode == SaveMode::Empty ? 0 : 3);
				}
			} else if (l.rfind("load ", 0) == 0) {
				g_loadStage = 1;
			} else if (sscanf_s(l.c_str(), "player.setpos x %f", &v) == 1) {
				if (g_followX) {
					Put<float>(g_player, 0x8C, v);
				}
				Put<float>(g_player, 0x94, Get<float>(g_player, 0x94) - g_sink);
			} else if (sscanf_s(l.c_str(), "player.setpos y %f", &v) == 1 && g_followY) {
				Put<float>(g_player, 0x90, v);
			} else if (sscanf_s(l.c_str(), "player.setpos z %f", &v) == 1) {
				Put<float>(g_player, 0x94, v);
			}
		}
		Put<std::uint64_t>(Image(), kConsoleDone, Get<std::uint64_t>(Image(), kConsoleQueued));
		Put<std::uint64_t>(Image(), kConsoleNext, Get<std::uint64_t>(Image(), kConsoleQueued));
		if (g_afterDrain) {
			g_afterDrain();
		}
		return 0x7777;
	}

	void* FakePlanetOf(std::uint32_t body) { return body == Get<std::uint32_t>(g_pndt, 0x54) ? g_planetOf : nullptr; }

	struct Out40
	{
		std::uint32_t cell, pad;
		void*         marker;
		float         pos[3], rot[3];
	};
	Out40* FakeLand(Out40* out, std::uint32_t body, const double* coords, std::uint32_t marker, bool ship, std::int32_t mode)
	{
		g_lands.push_back({ body, marker, out->cell, coords[0], coords[1], ship, GetCurrentThreadId() == Get<std::uint32_t>(Image(), kMainThreadId), g_inTask,
			g_drainRan, mode });
		g_clock += g_callMs;
		if (g_nestedFrame) {
			g_inTask = true;
			Frame(Image());
			g_inTask = false;
		}
		*out = {};
		if (g_nullCell) {
			out->cell = kNullHandle;
			return out;
		}
		const Place3* place = &kPlaces[0];
		for (const Place3& p : kPlaces) {
			if (std::fabs(coords[0] * 180 / 3.14159265358979323846 - p.lon) < 1e-6) {
				place = &p;
			}
		}
		out->cell = kCellHandle;
		out->marker = g_marker ? g_otherForm : nullptr;
		std::memcpy(out->pos, g_haveLandAt ? g_landAt : place->pos, sizeof(out->pos));
		std::memcpy(g_landAt, out->pos, sizeof(g_landAt));
		if (!g_keepBody) {
			Put<std::uint32_t>(g_planet, 0x80, body);
		}
		if (!g_keepOrigin) {
			SetOrigin(place->origin);
		}
		if (!g_noTravel) {
			SetTravel(true);
			g_travelSeen = false;
		}
		MakeSites();
		return out;
	}

	// Another writer's console line that the drain never finishes.
	void KeepLinePending() { Put<std::uint64_t>(Image(), kConsoleQueued, Get<std::uint64_t>(Image(), kConsoleDone) + 1); }
	void SetLinePending(bool on)
	{
		g_afterDrain = on ? KeepLinePending : nullptr;
		Put<std::uint64_t>(Image(), kConsoleQueued, Get<std::uint64_t>(Image(), kConsoleDone) + (on ? 1 : 0));
	}

	void DrainPass() { reinterpret_cast<std::uintptr_t (*)(std::uintptr_t)>(Through(kSeatCalls[5]))(reinterpret_cast<std::uintptr_t>(g_console)); }

	// One pass of the main loop: 100 ms, the frame job, then the console queue drain through the call site 0x1886327.
	void Pass()
	{
		std::uint8_t* const image = Image();
		g_clock += 100;
		Put<std::uint32_t>(g_manager, 0x50, 0);
		const auto stamp = [] { Put<std::uint64_t>(g_manager, 0x950, Get<std::uint64_t>(g_manager, 0x950) + 1000); };
		if (g_saveNow) {
			g_saveNow = false;
			stamp();
		}
		if (g_saveMode == SaveMode::Slow && g_saveAt && g_savePieces <= 10 && g_clock >= g_saveAt + 30000 + 2000u * static_cast<unsigned>(g_savePieces)) {
			const std::string bytes(static_cast<std::size_t>(++g_savePieces), 'S');
			WriteAll(SaveFileOf(g_saveName), bytes.data(), bytes.size());
		}
		if (g_gapLoadNow) {  // a slow save: the main loop stopped and no request was seen
			g_gapLoadNow = false;
			stamp();
			g_clock += 3000;
		}
		if (g_loadStage == 1) {
			g_loadStage = 2;
			Put<std::uint32_t>(g_manager, 0x50, 0x4000);
		} else if (g_loadStage == 2) {  // the load: the planet is unloaded, the player stands in QASmoke
			g_loadStage = 0;
			stamp();
			g_clock += 3000;
			Put<std::uint32_t>(g_planet, 0x80, 0);
			SetOrigin({});
			SetTravel(false);
			SetCell(g_inside);
			SetPosition(0, 0, 0);
		}
		if (g_autoArrive && Get<std::uint8_t>(g_player, 0xA9D)) {  // the player update takes the request in the next pass
			if (g_travelSeen || g_fastArrive) {
				SetTravel(false);
				SetCell(g_outside);
				SetPosition(g_landAt[0] + g_offset[0], g_landAt[1] + g_offset[1], g_landAt[2]);
				g_clock += g_loadGap ? 4000 : 0;
			}
			g_travelSeen = !g_travelSeen;
		}
		if (g_fallModel) {  // 10 m a pass, down to the floor of the site he is above; elsewhere the ground is where he is
			for (const ModelSite& m : g_model) {
				const float z = Get<float>(g_player, 0x94);
				if (Beside(m) && m.cells) {
					SetCell(g_cells[&m - g_model.data()]);
				}
				if (Beside(m) && z > m.floor) {
					Put<float>(g_player, 0x94, (std::max)(m.floor, z - 10));
				}
			}
		}
		g_drainRan = false;
		g_inTask = true;
		Frame(image);
		g_inTask = false;
		DrainPass();
	}

	void Passes(std::uint64_t ms)
	{
		for (const std::uint64_t end = g_clock + ms; g_clock < end;) {
			Pass();
		}
	}
	// Passes until the log holds `text` (looked for once every simulated second), at most maxMs.
	bool PassesUntil(const char* text, std::uint64_t maxMs)
	{
		for (const std::uint64_t end = g_clock + maxMs; g_clock < end;) {
			Passes(1000);
			if (Logged(text)) {
				return true;
			}
		}
		return false;
	}
	std::size_t SetPosLines()
	{
		return static_cast<std::size_t>(std::count_if(g_consoleLines.begin(), g_consoleLines.end(), [](const std::string& l) { return l.rfind("player.setpos", 0) == 0; }));
	}

	const char* const kSteps = "step=5 4 15 4.0 400 600\r\n";
	// The [Auto] section of the installed test ini (plan 4.7).
	const char* const kAuto = "[Auto]\r\nbEnabled=1\r\nbBootstrap=1\r\nsSave=LSDT_base\r\nsOnce=tgm\r\nsSpot=A|land 0005DEDA 33.6 7.05|0 0\r\n"
	                          "sSpot=B|land 0005DEDA 153.5 7.25|0 0\r\nsSpot=C|land 0005DEDA 43.5 43.85|0 0\r\nfLine=3 0\r\n"
	                          "bWalk=1\r\nbVisit=1\r\niSettleSeconds=60\r\n";
	std::string ShortRun(const char* spots, const char* more = "")
	{
		return std::string(kSteps) + "[Auto]\r\nbEnabled=1\r\nbBootstrap=1\r\nsSave=LSDT_base\r\nsOnce=tgm\r\nbWalk=1\r\nbVisit=1\r\nfLine=3 0\r\niSettleSeconds=2\r\niWalkSeconds=20\r\n" + spots +
		       more;
	}
	const char* const kSpotA = "sSpot=A|land 0005DEDA 33.6 7.05|0 0\r\n";
	const char* const kSpotB = "sSpot=B|land 0005DEDA 153.5 7.25|0 0\r\n";

	SFSEInterface g_sfse{ 0x00020150, 0x01100F40, 1, Query, Handle, nullptr };
	HMODULE       g_dll = nullptr;
	bool (*g_loadPlugin)(const SFSEInterface*) = nullptr;
	std::vector<std::uint8_t> g_pristine;

	void WriteIni(const std::string& ini) { WriteAll(TestFolder() + L"Data\\SFSE\\Plugins\\LivingStarfield-test.ini", ini.data(), ini.size()); }

	// The game in memory with the model behind it, the DLL loaded but SFSEPlugin_Load not called yet.
	bool Begin(const wchar_t* dllPath, const wchar_t* exePath)
	{
		g_dll = LoadLibraryW(dllPath);
		g_loadPlugin = g_dll ? reinterpret_cast<bool (*)(const SFSEInterface*)>(GetProcAddress(g_dll, "SFSEPlugin_Load")) : nullptr;
		g_pristine = MapGame(exePath);
		if (!g_loadPlugin || g_pristine.empty() || !g_pool || !HookImport(g_dll, "GetTickCount64", reinterpret_cast<void*>(&FakeTickCount))) {
			return false;
		}
		PretendToBeGame();
		std::uint8_t* const image = Image();
		MakeFakeData(image);
		Put<void*>(image, kPlayer, g_player);
		Put<void*>(image, kPlanetState, g_planet);
		Put<void*>(image, kPlanetContent, g_content);
		Put<void*>(image, kTes, g_tes);
		Put<std::uint32_t>(image, kNullCell, kNullHandle);
		{
			const std::wstring folder = TestFolder();  // ASCII: build.sh's own folder
			std::string        text;
			for (const wchar_t c : folder) {
				text += static_cast<char>(c);
			}
			std::memcpy(image + kMyGames, text.c_str(), text.size() + 1);
			Put<const char*>(image, kLocalSavePath, g_localSavePath);
			CreateDirectoryW((folder + L"__MO_Saves").c_str(), nullptr);
			DeleteFileW(SaveFileOf("LSDT_base").c_str());
		}
		Put<std::uint8_t>(g_inside, 0x48, 1);
		Put<void*>(g_outside, 0x110, g_worldspace);
		Put<std::uint8_t>(g_pndt, 0x2E, 0xBA);
		Put<std::uint32_t>(g_pndt, 0x54, kBodyId);
		Put<std::uint8_t>(g_otherForm, 0x2E, 0x0B);
		Put<std::uint32_t>(g_otherForm, 0x54, kBodyId);
		g_planetForm = g_pndt;
		g_planetOf = g_pndt;
		SetCell(g_inside);
		std::memcpy(g_pristine.data(), image, g_pristine.size());
		g_queueLines = true;
		g_redirects.push_back({ kLookupForm + 9, { 0x48, 0x83, 0xC4, 0x20, 0x5B }, reinterpret_cast<const void*>(&FakeLookupForm), {}, 0 });
		g_redirects.push_back({ kLookupFile + 10, { 0x48, 0x83, 0xC4, 0x20, 0x5F }, reinterpret_cast<const void*>(&FakeLookupFile), {}, 0 });
		g_redirects.push_back({ kExecuteLine + 10, {}, reinterpret_cast<const void*>(&FakeExecuteLine), {}, 0 });
		g_redirects.push_back({ kDrain, {}, reinterpret_cast<const void*>(&FakeDrain), {}, 0 });
		SiteRedirects();
		g_redirects.push_back({ kLand + 17, { 0x41, 0x5D, 0x41, 0x5C, 0x5F, 0x5E, 0x5D }, reinterpret_cast<const void*>(&FakeLand), {}, 0 });  // pop r13, r12, rdi, rsi, rbp
		g_redirects.push_back({ kPlanetOf + 10, {}, reinterpret_cast<const void*>(&FakePlanetOf), {}, 0 });
		g_redirects.push_back({ kCreateSite, {}, reinterpret_cast<const void*>(&FakeMakeSite), {}, 0 });
		g_redirects.push_back({ kPlace + 10, {}, reinterpret_cast<const void*>(&FakePlace), {}, 0 });
		g_redirects.push_back({ kForEachCell + 11, {}, reinterpret_cast<const void*>(&FakeForEachCell), {}, 0 });
		g_redirects.push_back({ kForEachRef + 8, { 0x5F, 0x5E, 0x5D }, reinterpret_cast<const void*>(&FakeForEachRef), {}, 0 });  // pop rdi, rsi, rbp
		g_redirects.push_back({ kOverlayAt + 10, {}, reinterpret_cast<const void*>(&FakeOverlayAt), {}, 0 });
		g_redirects.push_back({ kIs3D + 9, { 0x48, 0x83, 0xC4, 0x20, 0x5B }, reinterpret_cast<const void*>(&FakeIs3D), {}, 0 });
		return true;
	}
	bool LoadPlugin()
	{
		g_listener = nullptr;
		g_task = nullptr;
		return g_loadPlugin(&g_sfse) && g_listener;
	}
	bool Start(const std::string& ini)
	{
		WriteIni(ini);
		if (!LoadPlugin()) {
			return false;
		}
		Redirects(Image(), true);  // stays on: the job looks up forms every poll
		DataLoaded();
		return g_task && Logged("patches=24 ");
	}

	// ---------------- scenarios: each runs in a process of its own

	// The installed ini, two steps, to `DT auto done`.
	void ScenarioLand()
	{
		const std::string ini = std::string(kSteps) + "step=8 6 24 6.4 300 400\r\n" + kAuto;
		SetCell(nullptr);
		Check(Start(ini) && Logged("DT auto on: save=LSDT_base spots=3 bootstrap=1 line=3.0,0.0"), "land: the installed ini is accepted, bootstrap on");
		Check(Logged("LS installed T5 console queue drain call (pass) at 0x1886327"), "land: T5 is installed at 0x1886327");
		Passes(30000);
		Check(g_consoleLines.empty() && Logged("DT auto boot in.world=0 pending=0"), "land: main menu (no parent cell): the boot waits, no console line");
		SetCell(g_inside);
		SetLinePending(true);
		Passes(15000);
		Check(g_consoleLines.empty(), "land: in the world with a console line pending: the boot waits");
		SetLinePending(false);
		Passes(5000);
		g_gapLoadNow = true;
		Passes(3000 + 9000);
		Check(g_consoleLines.empty() && Logged("LS load seen=GapLoad"), "land: a GapLoad while booting starts nothing; the gap restarts the 10 s");
		Passes(2000);
		Check(g_consoleLines == std::vector<std::string>{ "save LSDT_base" }, "land: 10 s in the world: save LSDT_base");
		Passes(5000);
		g_gapLoadNow = true;
		Passes(3000 + 10000);
		Check(g_consoleLines.size() == 1 && Count("LS load seen=GapLoad") == 2, "land: a GapLoad after the bootstrap save changes nothing");
		SetLinePending(true);
		Passes(5000);
		Check(g_consoleLines.size() == 1, "land: 20 s after the save, a console line pending: no load yet");
		SetLinePending(false);
		Pass();
		Check(g_consoleLines.size() == 2 && g_consoleLines[1] == "load LSDT_base", "land: 20 s after the save and nothing pending: load LSDT_base");
		Check(Logged("DT auto boot saved size=3 after ") && Logged("__MO_Saves\\LSDT_base.sfs"), "land: the save's file is named in the log");
		Check(PassesUntil("DT step ready k=1", 60000) && Logged("LS load armed") && Logged("LS load seen=Loaded"), "land: that load starts step 1");
		Check(PassesUntil("DT auto land wait spot=A planet=0005DEDA lon=33.6 lat=7.05 have=1 body=0 in.world=1 exterior=0 travel=0 lock=0/00000000 pcm=0/0", 5000),
			"land: the land wait line of spot A, no planet loaded (body=0)");
		Check(PassesUntil("DT auto land done", 60000) && g_lands.size() == 1 && Logged("DT auto land post spot=A") &&
		          Logged("DT auto land call spot=A planet=0005DEDA body=4711 body.before=0 origin.before=0/0/0/0/0 lon.rad=0.586431 lat.rad=0.123046 tries=0 tid=") &&
		          Logged("DT auto land done ok=1 reason=- cell=00A0B0C0 null=00100000 marker=0 travel=1 origin=0/232/204/0/8 pos=-400.0 -200.0 50.0"),
			"land: post, call and done lines of spot A");
		g_loadGap = true;
		Check(PassesUntil("DT auto arrived spot=A land=1 body=4711 exterior=1 origin=0/232/204/0/8 pos=-400.0 -200.0 50.0 from.out=0.0 0.0 loading.screen=1", 60000) &&
		          SetPosLines() == 0,
			"land: spot A reached through a loading screen; offset 0 0: no setpos at the start");
		g_loadGap = false;
		Check(PassesUntil("DT auto walked spot=A steps=360 to x=680.0 y=-200.0 real=680.0 -200.0 50.0 z.start=50.0", 300000) &&
		          Logged("DT auto walk pos spot=A step=20 want=-340.0 -200.0 real=-340.0 -200.0 50.0") && Count("DT auto walk pos spot=A") == 18,
			"land: the walk of spot A: 360 steps of 3, the real position logged every 20 and at the end");
		Check(PassesUntil("DT auto arrived spot=B", 120000) &&
		          Logged("DT auto land call spot=B planet=0005DEDA body=4711 body.before=4711 origin.before=0/232/204/0/8") && Logged("loading.screen=0 after 20"),
			"land: spot B from the surface of the same body; the gap of the call alone is no loading screen");
		Check(PassesUntil("DT auto done: 2 steps", 2500000) && !Logged("DT auto FAILED"), "land: both steps run to DT auto done");
		Check(Count("DT auto land wait spot=A planet=0005DEDA lon=33.6 lat=7.05 have=1 body=0 ") == 2, "land: spot A starts from body 0 at step 1 and step 2");
		bool good = g_lands.size() == 6;
		for (std::size_t i = 0; i < g_lands.size(); ++i) {
			const LandCall& c = g_lands[i];
			const Place3&   p = kPlaces[i % 3];
			good &= c.body == kBodyId && c.cellBefore == kNullHandle && std::fabs(c.lon - p.lon * 3.14159265358979323846 / 180) < 1e-12 &&
			        std::fabs(c.lat - p.lat * 3.14159265358979323846 / 180) < 1e-12 && c.marker == 0 && !c.ship && c.mode == 0;
		}
		Check(good, "land: six calls of Land(out with the null cell, body, {lon, lat} in radians, 0, false, 0), A B C twice");
		Check(std::all_of(g_lands.begin(), g_lands.end(), [](const LandCall& c) { return c.main && !c.inTask && c.drained; }) && g_badDrains == 0,
			"land: every call on the main thread, outside the frame job, after the console queue drain");
		std::vector<std::string> other;
		std::copy_if(g_consoleLines.begin(), g_consoleLines.end(), std::back_inserter(other), [](const std::string& l) { return l.rfind("player.setpos", 0) != 0; });
		Check(other == std::vector<std::string>{ "save LSDT_base", "load LSDT_base", "tgm", "save LSDT_step1", "load LSDT_base", "save LSDT_step2" },
			"land: no console line but save, load, tgm and setpos");
	}

	// Runs to the landing call of spot A and expects the run to fail with `failed`.
	void ExpectFail(const std::string& ini, const char* failed, std::size_t lands, const char* what)
	{
		const bool started = Start(ini);
		const bool seen = PassesUntil("DT auto FAILED", 600000);
		Passes(5000);
		const bool ok = started && seen && Logged(failed) && Count("DT auto FAILED") == 1 && g_lands.size() == lands;
		if (!ok) {
			std::printf("     started=%d failed=%d lands=%zu\n", started, seen, g_lands.size());
		}
		Check(ok, what);
	}
	void ExpectNoWalk(const char* what) { Check(SetPosLines() == 0 && !Logged("DT auto arrived"), what); }

	void ScenarioNullCell()
	{
		g_nullCell = true;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land no cell spot=A", 1, "nullcell: Land returns the null cell handle: FAILED no cell");
		ExpectNoWalk("nullcell: no arrival, no walk");
	}
	void ScenarioBadForm()
	{
		g_planetForm = g_otherForm;
		g_planetOf = g_otherForm;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land bad form spot=A", 0, "badform: a form of another type: FAILED, Land not called");
	}
	void ScenarioNoForm()
	{
		g_planetForm = nullptr;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land bad form spot=A", 0, "noform: no such form: FAILED, Land not called");
	}
	void ScenarioNoBody()
	{
		Put<std::uint32_t>(g_pndt, 0x54, 0);
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land no body spot=A", 0, "nobody: body id 0: FAILED, Land not called");
	}
	void ScenarioMismatch()
	{
		g_planetOf = g_otherForm;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land body mismatch spot=A", 0, "mismatch: the body id belongs to another form: FAILED, Land not called");
	}
	void ScenarioNoTravel()
	{
		g_noTravel = true;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land no travel request spot=A", 1, "notravel: a cell but no travel request: FAILED");
		ExpectNoWalk("notravel: no arrival, no walk");
	}
	void ScenarioBodyNotSet()
	{
		g_keepBody = true;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land body not set spot=A", 1, "bodynotset: the planet state still holds another body: FAILED");
	}
	void ScenarioSameOrigin()
	{
		Check(Start(ShortRun((std::string(kSpotA) + kSpotB).c_str())) && PassesUntil("DT auto walked spot=A", 300000), "sameorigin: spot A is walked");
		g_keepOrigin = true;
		Check(PassesUntil("DT auto FAILED: land origin unchanged spot=B", 120000) && g_lands.size() == 2 && !Logged("DT auto arrived spot=B"),
			"sameorigin: spot B on the same body, the origin key unchanged: FAILED, no arrival");
	}

	// The game becomes busy between the frame job's look and the drain: the call waits, tries= grows.
	enum class Busy
	{
		Owner,
		Word,
		Travel,
		NoContent,
	} g_busy;
	bool g_hold = false;
	void SetBusy(bool on)
	{
		switch (g_busy) {
		case Busy::Owner: Put<std::uint32_t>(g_planet, 0x24, on ? 77u : 0u); break;
		case Busy::Word: Put<std::uint32_t>(g_planet, 0x28, on ? 0x00400000u : 0u); break;
		case Busy::Travel: SetTravel(on); break;
		case Busy::NoContent: Put<void*>(Image(), kPlanetContent, on ? nullptr : g_content); break;
		}
	}
	void RunBusy(Busy what, const char* name)
	{
		g_busy = what;
		g_autoArrive = false;
		g_hold = true;
		g_afterDrain = [] {
			if (g_hold) {
				SetBusy(true);
			}
		};
		bool ok = Start(ShortRun(kSpotA));
		// The frame job always sees the game idle; every drain finds it busy.
		for (int i = 0; i < 4000 && !Logged("DT auto land post"); ++i) {
			SetBusy(false);
			Pass();
		}
		for (int i = 0; i < 50; ++i) {
			SetBusy(false);
			Pass();
		}
		char line[160];
		std::snprintf(line, sizeof(line), "%s: posted; the drain finds it busy 50 times: Land is not called", name);
		Check(ok && Logged("DT auto land post spot=A") && g_lands.empty() && !Logged("DT auto land call"), line);
		g_hold = false;
		SetBusy(false);
		Pass();
		const std::string log = ReadLog();
		const auto        at = log.find(" tries=", log.find("DT auto land call"));
		std::snprintf(line, sizeof(line), "%s: idle again: called at the next drain, tries=50 or 51", name);
		Check(g_lands.size() == 1 && at != std::string::npos && (log.compare(at, 9, " tries=50") == 0 || log.compare(at, 9, " tries=51") == 0), line);
	}
	void ScenarioBusyOwner() { RunBusy(Busy::Owner, "busyowner (the planet state's write lock has an owner)"); }
	void ScenarioBusyWord() { RunBusy(Busy::Word, "busyword (the lock word has a writer)"); }
	void ScenarioBusyTravel() { RunBusy(Busy::Travel, "busytravel (a travel request is pending)"); }
	void ScenarioBusyNoContent() { RunBusy(Busy::NoContent, "busynocontent (no planet content manager)"); }
	void ScenarioReader()
	{
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=land wait", 200000), "reader: at the land wait");
		Put<std::uint32_t>(g_planet, 0x28, 0x00000001u);
		Check(PassesUntil("DT auto land done ok=1", 30000), "reader: a reader in the lock word does not hold the landing back");
	}

	// A planet load of 70 s with a frame job run inside it: the automated run must not act inside the call.
	void ScenarioNested()
	{
		g_nestedFrame = true;
		g_callMs = 70000;
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto arrived spot=A", 400000) && !Logged("DT auto FAILED") && g_lands.size() == 1,
			"nested: a call of 70 s with a frame job inside it: no timeout, arrived");
	}

	// LandWait: each condition alone keeps the landing from being posted.
	void ScenarioWait()
	{
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=wait step ready", 200000), "wait: loaded, before the step is ready");
		struct Hold
		{
			const char* name;
			void (*set)(bool);
		};
		const Hold holds[] = {
			{ "planet content queued", [](bool on) { Put<std::uint32_t>(g_content, 0x348, on ? 3u : 0u); } },
			{ "planet content waiting", [](bool on) { Put<std::uint32_t>(g_content, 0x34C, on ? 1u : 0u); } },
			{ "planet state owner", [](bool on) { Put<std::uint32_t>(g_planet, 0x24, on ? 77u : 0u); } },
			{ "planet state writer", [](bool on) { Put<std::uint32_t>(g_planet, 0x28, on ? 0x00400000u : 0u); } },
			{ "travel pending", [](bool on) { SetTravel(on); } },
			{ "no parent cell", [](bool on) { SetCell(on ? nullptr : g_inside); } },
			{ "no planet content manager", [](bool on) { Put<void*>(Image(), kPlanetContent, on ? nullptr : g_content); } },
			{ "console lines pending", SetLinePending },
		};
		g_autoArrive = false;
		holds[0].set(true);
		Check(PassesUntil("DT auto state=land wait", 60000), "wait: at the land wait");
		for (std::size_t i = 0; i < std::size(holds); ++i) {
			Passes(8000);
			char line[120];
			std::snprintf(line, sizeof(line), "wait: %s: no landing is posted in 8 s", holds[i].name);
			Check(!Logged("DT auto land post") && g_lands.empty(), line);
			holds[i].set(false);
			if (i + 1 < std::size(holds)) {
				holds[i + 1].set(true);  // before the next pass: never idle in between
			}
		}
		SetLinePending(false);
		g_clock += 2000;  // a frame gap: 5 s of frames without one, then 5 s idle
		Passes(9500);
		Check(!Logged("DT auto land post"), "wait: idle, but a frame gap over 1 s was less than 5 + 5 s ago: not posted");
		Passes(2000);
		Check(Logged("DT auto land post spot=A") && g_lands.size() == 1, "wait: idle for 5 s after 5 s without a gap: posted and called");
	}
	void ScenarioWaitLimit()
	{
		Put<std::uint32_t>(g_content, 0x34C, 2);
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land spot A not posted in 120 s, the game was never idle for 5 s: have=1 body=0 in.world=1 exterior=0 travel=0 lock=0/00000000 pcm=0/2",
			0, "waitlimit: planet content work never ends: FAILED after 120 s with the view");
	}

	// The drain never runs on the main thread again after the post.
	void ScenarioOffMain()
	{
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=land wait", 200000), "offmain: at the land wait");
		const std::uint32_t mainId = Get<std::uint32_t>(Image(), kMainThreadId);
		const int           drains = g_drains;
		int                 passes = 0;
		for (; passes < 1000 && !Logged("DT auto FAILED"); ++passes) {
			g_clock += 100;
			g_inTask = true;
			Frame(Image());
			g_inTask = false;
			if (passes % 2) {
				std::thread(DrainPass).join();
			} else {
				Put<std::uint32_t>(Image(), kMainThreadId, 0);  // the id not known: fail closed
				DrainPass();
				Put<std::uint32_t>(Image(), kMainThreadId, mainId);
			}
		}
		Check(g_drains - drains == passes && g_lands.empty(), "offmain: the drain still runs on another thread, Land does not");
		const std::string log = ReadLog();
		const auto        at = log.find("DT auto FAILED: land spot A: the console drain seat did not run the call in 60 s: tries=0 off.main=60");
		Check(at != std::string::npos, "offmain: FAILED after 60 s with the count of the refused runs");
		Passes(5000);
		Check(g_lands.empty(), "offmain: the request was cancelled: a later drain on the main thread calls nothing");
	}

	void ScenarioFarX()
	{
		g_offset[0] = 1000;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land spot A: no arrival in 300 s: out.pos=-400.0 -200.0 50.0 from.out=1000.0 0.0", 1,
			"farx: the player stays 1,000 units from out.pos on x: FAILED after 300 s");
		ExpectNoWalk("farx: no arrival, no walk");
	}
	void ScenarioFarY()
	{
		g_offset[1] = -301;
		ExpectFail(ShortRun(kSpotA), "from.out=0.0 -301.0", 1, "fary: 301 units away on y: FAILED after 300 s");
		ExpectNoWalk("fary: no arrival, no walk");
	}
	void ScenarioNear()
	{
		g_offset[0] = 299;
		g_offset[1] = -299;
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto arrived spot=A", 300000) && Logged("from.out=299.0 -299.0"), "near: 299 units away on both axes: arrived");
	}
	void ScenarioMarker()
	{
		g_marker = true;
		g_offset[0] = 1000;
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto arrived spot=A", 300000) && Logged("marker=1 travel=1") && Logged("from.out=1000.0 0.0"),
			"marker: with a landing marker the game chooses the place: arrived, the distance is only logged");
	}

	// Arrival: each condition alone keeps the spot from counting as reached.
	void ScenarioArrive()
	{
		g_autoArrive = false;
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=land travel", 200000), "arrive: the travel request is taken");
		struct Hold
		{
			const char* name;
			void (*set)(bool);
		};
		const Hold holds[] = {
			{ "the travel request still pending", [](bool on) { SetTravel(on); } },
			{ "no parent cell", [](bool on) { SetCell(on ? nullptr : g_outside); } },
			{ "an interior cell", [](bool on) { SetCell(on ? g_inside : g_outside); } },
			{ "a cell without a worldspace", [](bool on) { Put<void*>(g_outside, 0x110, on ? nullptr : g_worldspace); } },
			{ "another body", [](bool on) { Put<std::uint32_t>(g_planet, 0x80, on ? 12u : kBodyId); } },
			{ "another origin", [](bool on) { SetOrigin(on ? kPlaces[1].origin : kPlaces[0].origin); } },
			{ "console lines pending", SetLinePending },
			{ "the old position", [](bool on) { on ? SetPosition(680, -200, 50) : SetPosition(-400, -200, 50); } },
		};
		SetPosition(-400, -200, 50);
		SetCell(g_outside);
		for (std::size_t i = 0; i < std::size(holds); ++i) {
			Passes(i == 0 ? 25000 : 15000);
			char line[120];
			std::snprintf(line, sizeof(line), "arrive: %s: not arrived", holds[i].name);
			Check(!Logged("DT auto arrived") && !Logged("DT auto FAILED"), line);
			holds[i].set(false);
			if (i + 1 < std::size(holds)) {
				holds[i + 1].set(true);  // before the next pass: never idle in between
			}
		}
		SetLinePending(false);
		g_clock += 4000;  // the loading screen
		Passes(9000);
		Check(!Logged("DT auto arrived"), "arrive: everything holds, but the loading screen was less than 10 s ago");
		Passes(3000);
		Check(Logged("DT auto arrived spot=A land=1") && Logged("loading.screen=1"), "arrive: 10 s of frames after the loading screen: arrived");
	}

	// The player update of the pass after the call takes the request: the loading screen lies in the same frame gap as the
	// call itself.
	void ScenarioFastArrive()
	{
		g_fastArrive = true;
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto arrived spot=A", 300000) && Logged("loading.screen=1 after 10"),
			"fastarrive: a loading screen in the frame gap of the call is seen: loading.screen=1, arrived 10 s after it");
	}

	// The bootstrap save: the load waits for the file.
	std::size_t LoadLines()
	{
		return static_cast<std::size_t>(std::count_if(g_consoleLines.begin(), g_consoleLines.end(), [](const std::string& l) { return l.rfind("load ", 0) == 0; }));
	}
	void ScenarioSaveSlow()
	{
		g_saveMode = SaveMode::Slow;
		bool ok = Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=boot save", 60000);
		Passes(29000);
		Check(ok && LoadLines() == 0, "saveslow: no file 29 s after the save line: no load");
		while (g_savePieces <= 10 && g_clock < g_saveAt + 100000) {
			Pass();
		}
		Passes(4000);
		Check(g_savePieces == 11 && LoadLines() == 0 && !Logged("DT auto FAILED"), "saveslow: the file grew every 2 s up to 4 s ago: no load");
		Passes(3000);
		Check(LoadLines() == 1 && Logged("DT auto boot saved size=11 after "), "saveslow: 5 s without a change: loaded");
	}
	void RunNoSave(const char* expect, const char* what)
	{
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: the bootstrap save was not written in 120 s", 0, what);
		Check(LoadLines() == 0 && Logged(expect), expect);
	}
	void ScenarioSaveNever()
	{
		g_saveMode = SaveMode::Never;
		RunNoSave("have=0 new=0 size=0 size.before=0 pending=0 path=", "savenever: no file in 120 s: FAILED, no load");
	}
	void ScenarioSaveOld()
	{
		WriteAll(SaveFileOf("LSDT_base"), "OLD SAVE", 8);
		g_saveMode = SaveMode::Never;
		RunNoSave("have=1 new=0 size=8 size.before=8 pending=0 path=", "saveold: only the file of an earlier run: FAILED, not loaded");
	}
	void ScenarioSaveGone()
	{
		WriteAll(SaveFileOf("LSDT_base"), "OLD SAVE", 8);
		g_saveMode = SaveMode::Gone;
		RunNoSave("have=0 new=1 size=0 size.before=8 pending=0 path=", "savegone: the file of an earlier run is gone, no new one: FAILED, no load");
	}
	void ScenarioSaveEmpty()
	{
		g_saveMode = SaveMode::Empty;
		RunNoSave("have=0 new=0 size=0 size.before=0 pending=0 path=", "saveempty: an empty file: FAILED, no load");
	}
	void ScenarioSaveNoFolder()
	{
		Put<void*>(Image(), kLocalSavePath, nullptr);
		RunNoSave("pending=0 path=(unknown)", "savenofolder: the save folder is not known: FAILED, no load");
	}
	void ScenarioSaveAgain()
	{
		WriteAll(SaveFileOf("LSDT_base"), "OLD", 3);
		Sleep(50);  // the file system's clock is the real one
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto boot saved size=3 ", 60000) && LoadLines() == 1, "saveagain: an earlier file of the same size, written anew: loaded");
	}

#ifdef LS_DEV_DENSITYTEST
	// A request that is still posted when the next landing is due. The DLL never gets there (every way out of the landing
	// call takes the result or cancels), so this drives the copies of AutoRun.cpp and Landing.cpp in this program.
	void ScenarioPosted()
	{
		namespace dev = ls::dev;
		std::uint8_t* const image = Image();
		dev::g_console = { reinterpret_cast<dev::ExecuteConsoleLineFn>(&FakeExecuteLine), reinterpret_cast<void* const*>(image + kConsoleObject),
			reinterpret_cast<const std::uint64_t*>(image + kConsoleQueued), reinterpret_cast<const std::uint64_t*>(image + kConsoleDone) };
		dev::g_mainThreadId = reinterpret_cast<const std::uint32_t*>(image + kMainThreadId);
		dev::g_land.land = reinterpret_cast<dev::LandFn>(&FakeLand);
		dev::g_land.planetOf = &FakePlanetOf;
		dev::g_land.lookupForm = reinterpret_cast<decltype(dev::g_land.lookupForm)>(&FakeLookupForm);
		dev::g_land.planetState = reinterpret_cast<void* const*>(image + kPlanetState);
		dev::g_land.player = reinterpret_cast<void* const*>(image + kPlayer);
		dev::g_land.nullCell = reinterpret_cast<const std::uint32_t*>(image + kNullCell);
		dev::g_land.planetContent = reinterpret_cast<void* const*>(image + kPlanetContent);
		const std::string ini = "[Auto]\nbEnabled=1\nsSave=LSDT_base\nsSpot=A|land 0005DEDA 33.6 7.05|0 0\n";
		dev::AutoReadIni(ini.data(), ini.size());
		std::uint64_t ms = 1000000;
		const auto    ticks = [&](int n) {
			for (; n > 0; --n) {
				Put<std::uint64_t>(image, kConsoleDone, Get<std::uint64_t>(image, kConsoleQueued));
				dev::AutoTick(ms += 100, true, 1, 1);
			}
		};
		ticks(1);
		dev::AutoOnLoaded(ms);  // the first load
		ticks(1);
		dev::AutoOnLoaded(ms);  // ours
		Check(dev::LandPost("left", kPlanetForm, 1, 2) && !dev::LandPost("second", kPlanetForm, 3, 4), "posted: a second request is refused while one is posted");
		ticks(200);
		Check(g_unitLog.find("DT auto state=land wait") != std::string::npos &&
		          g_unitLog.find("DT auto FAILED: land spot A could not be posted (no landing route, or one is still posted) have=1 ") != std::string::npos &&
		          g_unitLog.find("DT auto land post spot=") == std::string::npos,
			"posted: the landing of spot A is due while a request is still posted: FAILED, not posted");
		dev::LandCancel();
		Check(dev::LandPost("third", kPlanetForm, 1, 2) && g_lands.empty(), "posted: free again once the old request is cancelled");
	}
#endif

	// The walk bound: one of the four values over 3,900 each time.
	void RunBorder(float x, float y, const char* line, const char* offset, const char* expect, const char* what, const char* more = "")
	{
		g_haveLandAt = true;
		g_landAt[0] = x;
		g_landAt[1] = y;
		const std::string ini = std::string(kSteps) + "[Auto]\r\nbEnabled=1\r\nbBootstrap=1\r\nsSave=LSDT_base\r\nbWalk=1\r\nfLine=" + line + "\r\nsSpot=A|land 0005DEDA 33.6 7.05|" + offset + "\r\n" + more;
		Start(ini);
		const bool ok = PassesUntil("DT auto FAILED", 400000) && Logged("DT auto FAILED: land spot A: the walk would leave the playable area") && Logged(expect) &&
		                SetPosLines() == 0;
		Check(ok, what);
	}
	void ScenarioBorderEndX() { RunBorder(3000, 0, "3 0", "0 0", "start 3000.0 0.0, end 4080.0 0.0, limit 3900", "borderendx: arrival at x = 3,000, the default walk: FAILED, no setpos"); }
	void ScenarioBorderEndY() { RunBorder(0, -3000, "0 -3", "0 0", "start 0.0 -3000.0, end 0.0 -4080.0", "borderendy: the walk ends at y = -4,080: FAILED, no setpos"); }
	void ScenarioBorderStartX() { RunBorder(-3500, 0, "3 0", "-500 0", "start -4000.0 0.0, end -2920.0 0.0", "borderstartx: the offset starts the walk at x = -4,000: FAILED, no setpos"); }
	void ScenarioBorderStartY() { RunBorder(0, 3500, "0 -3", "0 500", "start 0.0 4000.0, end 0.0 2920.0", "borderstarty: the offset starts the walk at y = 4,000: FAILED, no setpos"); }

	// 5 s of walk at 1,700 ms a step: three steps (at 0, 1.7 and 3.4 s), not 5000 / 1700 = 2.
	void ScenarioBorderSteps()
	{
		RunBorder(3400, 0, "250 0", "0 0", "start 3400.0 0.0, end 4150.0 0.0, limit 3900", "bordersteps: the step at the start of the walk counts too: FAILED, no setpos",
			"iWalkSeconds=5\r\niWalkStepMs=1700\r\n");
	}
	void ScenarioBorderFits()
	{
		g_haveLandAt = true;
		g_landAt[0] = 3120;
		Check(Start(ShortRun(kSpotA, "fLine=250 0\r\niWalkSeconds=5\r\niWalkStepMs=1700\r\n")) && PassesUntil("DT auto walked spot=A steps=3 to x=3870.0", 300000),
			"borderfits: the same walk ending at x = 3,870 is walked, in the three steps the bound counts");
	}
	void ScenarioBorderExact()
	{
		g_haveLandAt = true;
		g_landAt[0] = 2640;
		Check(Start(ShortRun(kSpotA, "fLine=250 0\r\niWalkSeconds=5\r\niWalkStepMs=1000\r\n")) && PassesUntil("DT auto walked spot=A steps=5 to x=3890.0", 300000),
			"borderexact: 5 s at 1,000 ms a step is five steps, not six: the walk to x = 3,890 is walked");
	}

	void ScenarioOffset()
	{
		Check(Start(ShortRun("sSpot=A|land 0005DEDA 33.6 7.05|100 -50\r\n")) && PassesUntil("DT auto walked spot=A", 300000), "offset: walked");
		Check(SetPosLines() > 2 && g_consoleLines[3] == "player.setpos x -300.0" && g_consoleLines[4] == "player.setpos y -250.0" &&
		          Logged("steps=40 to x=-180.0 y=-250.0 real=-180.0 -250.0 50.0"),
			"offset: x y of a land spot count from the arrival position");
	}
	void ScenarioNoFollowX()
	{
		g_followX = false;
		ExpectFail(ShortRun(kSpotA, "fLine=5 0\r\n"), "DT auto FAILED: land spot A: the player did not follow the walk: steps=40 want=-200.0 -200.0 real=-400.0 -200.0 50.0", 1,
			"nofollowx: setpos x has no effect: FAILED at the end of the walk");
		Check(!Logged("DT auto walked"), "nofollowx: no walked line");
	}
	void ScenarioNoFollowY()
	{
		g_followY = false;
		ExpectFail(ShortRun(kSpotA, "fLine=0 5\r\n"), "DT auto FAILED: land spot A: the player did not follow the walk: steps=40 want=-400.0 0.0 real=-400.0 -200.0 50.0", 1,
			"nofollowy: setpos y has no effect: FAILED at the end of the walk");
	}
	void ScenarioFall()
	{
		g_sink = 51;
		ExpectFail(ShortRun(kSpotA), "DT auto FAILED: land spot A: the player fell out of the world: z=-1990.0 z.start=50.0", 1,
			"fall: 2,040 units lower at the end: FAILED at the end of the walk");
	}
	void ScenarioDrop()
	{
		g_sink = 49;
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto walked spot=A", 300000) && Logged("real=-280.0 -200.0 -1910.0 z.start=50.0"),
			"drop: 1,960 units lower at the end: walked, both heights logged");
	}
	void ScenarioLost()
	{
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=walk", 300000), "lost: walking");
		SetCell(nullptr);
		Check(PassesUntil("DT auto FAILED: land spot A: the player is not in the world at the end of the walk", 60000), "lost: no parent cell at the end of the walk: FAILED");
	}

	// The created sites. Spot A: the player arrives at -400 -200 50.
	std::size_t SetZLines()
	{
		return static_cast<std::size_t>(std::count_if(g_consoleLines.begin(), g_consoleLines.end(), [](const std::string& l) { return l.rfind("player.setpos z", 0) == 0; }));
	}
	void ScenarioVisit()
	{
		g_fallModel = true;
		g_model = { { 1.0, 0.5, 70, 70, 4, 3, 75, true, kBodyId }, { -0.45, 0.15, 20, 26, 2, 2, 25, true, kBodyId }, { 4.0, 0.0, 10, 10, 1, 1, 10, true, kBodyId },
			{ -0.4, -0.2, 10, 10, 1, 1, 10, true, 12 }, { 0.6, -0.25, 90, 90, 1, 1, 90, true, kBodyId } };
		Check(Start(ShortRun(kSpotA, "iVisitSites=2\r\n")) && PassesUntil("DT auto state=walk", 300000) &&
		          Logged("DT site route=S planet=00001267 src=000ABCDE result=FF000100 raw="),
			"visit: the sites made at the landing are logged");
		Passes(12000);
		Check(Logged("DT sitepos id=FF000100 src=000ABCDE x=1050 y=550 ground.z=70.0 dist.m=") && Logged("DT sitepos id=FF000101 src=000ABCDE x=-400 y=200 ground.z=20.0 dist.m=") &&
		          Logged("DT sitepos id=FF000103 src=000ABCDE planet=0000000C not on the current body 00001267") && Count("DT sitepos id=") == 5,
			"visit: one position line per site, from the game's own function; a site of another planet is named as such");
		Check(PassesUntil("DT visit list spot=A sites=5 inside=3 visits=2 nearest.m=400", 60000), "visit: the two nearest of the three sites inside the playable area");
		Check(PassesUntil("DT visit site=FF000101 dist.m=400 z=26.0 loaded=2 verdict=seen | src=000ABCDE spot=A ground.z=20.0 fall=settled refs=2 near=2 refs.z=25.0..25.0 cells=3 "
		                  "site.cells=1 own.world=1 player.in.site=1 pos=-400.0 200.0 want=-400 200", 120000),
			"visit: the nearest first: held, let go, standing on its floor, its refs counted: seen");
		Check(Logged("DT visit start 1/2 site=FF000101 src=000ABCDE x=-400 y=200 hold.z=120.0 ground.known=1") && Logged("DT visit let go site=FF000101 after 5") &&
		          Logged("from z=50.0 cells=3 site.cells=1 loaded=2 pcm=0/0"),
			"visit: held 100 above the terrain until his cells are there, then let go 30 above it");
		Check(PassesUntil("DT visit site=FF000104 dist.m=1050 z=90.0 loaded=1 verdict=seen", 120000) && PassesUntil("DT auto done: 1 steps", 120000),
			"visit: then the second, then the run goes on to its end");
		Check(Count("DT visit site=") == 2 && !Logged("DT auto FAILED") && g_placeCalls > 4 && g_badSiteCalls == 0,
			"visit: every engine call on the main thread, outside the frame job, after the drain, with the right arguments");
	}
	void ScenarioVerdict()
	{
		g_fallModel = true;
		g_model = { { 0.1, 0, 70, 70, 4, 0, 75, true, kBodyId }, { 0.2, 0, 70, 70, 4, 4, 75, false, kBodyId }, { 0.3, 0, 70, 70, 4, 4, 40, true, kBodyId },
			{ 0.4, 0, 70, -5000, 4, 4, 75, true, kBodyId }, { 0.5, 0, 0, 33, 4, 4, 40, true, kBodyId }, { 0.6, 0, 70, 50, 4, 4, 75, true, kBodyId } };
		Check(Start(ShortRun(kSpotA, "iVisitSites=9\r\niVisitWaitSeconds=10\r\niVisitSeconds=2\r\n")) && PassesUntil("DT auto done: 1 steps", 1500000), "verdict: six sites visited, the run ends");
		Check(Logged("site=FF000100 dist.m=604 z=70.0 loaded=0 verdict=not loaded |"), "verdict: refs without 3D: not loaded");
		Check(Logged("site=FF000101 dist.m=696 z=70.0 loaded=0 verdict=no cells |"), "verdict: no cell of the site attached: no cells");
		Check(Logged("loaded=4 verdict=underground |") && Logged("refs.z=40.0..40.0"), "verdict: every ref with 3D below the terrain: underground");
		Check(Logged("verdict=no footing |") && Logged("fall=fell"), "verdict: he falls through the ground: no footing, and the next visit follows");
		Check(Logged("site=FF000104 src=000ABCDE x=550 y=50 hold.z=") && Logged("z=33.0 loaded=4 verdict=seen |") && Logged("ground.z=- fall=settled"),
			"verdict: terrain height unknown: held 300 up, he falls to the ground: seen");
		Check(Logged("z=50.0 loaded=4 verdict=player underground |"), "verdict: he stands 20 below the terrain: player underground");
		Check(g_badSiteCalls == 0 && Count("DT visit site=") == 6, "verdict: one line per visit");
	}
	void ScenarioVisitLost()
	{
		g_fallModel = true;
		g_model = { { 0.1, 0, 70, 70, 4, 4, 75, true, kBodyId } };
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto state=visit hold", 300000), "visitlost: visiting");
		g_followX = false;
		Put<float>(g_player, 0x8C, -900);
		Check(PassesUntil("verdict=player not there |", 120000) && PassesUntil("DT auto done: 1 steps", 120000), "visitlost: setpos x has no effect: player not there, the run goes on");
	}
	void ScenarioVisitBusy()
	{
		g_model = { { 0.1, 0, 70, 70, 4, 4, 75, true, kBodyId } };
		Check(Start(ShortRun(kSpotA)) && PassesUntil("DT auto arrived spot=A", 300000), "visitbusy: arrived");
		g_placeCalls = 0;
		Put<std::uint32_t>(g_planet, 0x24, 99);  // another thread changes the planet
		Check(PassesUntil("DT visit list spot=A sites=1 inside=0 visits=0", 120000) && g_placeCalls == 0 && SetZLines() == 0 && !Logged("DT visit site="),
			"visitbusy: the planet state's write lock is held: no engine call, no visit, the run goes on");
		Put<std::uint32_t>(g_planet, 0x24, 0);
		Check(PassesUntil("DT auto done: 1 steps", 120000), "visitbusy: to its end");
	}
	void ScenarioVisitOff()
	{
		g_model = { { 0.1, 0, 70, 70, 4, 4, 75, true, kBodyId } };
		Check(Start(ShortRun(kSpotA, "iVisitSites=0\r\n")) && PassesUntil("DT auto done: 1 steps", 600000) && SetZLines() == 0 && !Logged("DT visit") && Count("DT sitepos id=") == 1,
			"visitoff: iVisitSites=0: positions only");
	}

	// bWalk=0: measured at the landing, a second landing 20 km away, measured again. The fake game gives the longitude's
	// origin at both, so the key is moved in between (kept, where the test is that Land's refusal fails the run).
	void ScenarioJump()
	{
		g_model = { { -0.45, 0.15, 20, 26, 2, 2, 25, true, kBodyId } };
		const bool first = Start(ShortRun(kSpotA, "bWalk=0\r\nbVisit=0\r\n")) && PassesUntil("DT auto jump spot=A lon=33.6 lat=", 600000);
		SetOrigin({ 0, 1, 2, 0, 8 });
		Check(first && PassesUntil("DT auto done: 1 steps", 600000) && g_lands.size() == 2 && Logged(" km=20.") &&
		          Logged("DT measure spot=A where=landing secondary=1 ") && Logged("DT measure spot=A where=final secondary=0 "),
			"jump: a landing measurement, a second landing 20 km away, a final measurement");
		Check(Count("DT sitepos id=") == 2 && Count("DT auto jump spot=") == 1 && !Logged("DT auto walked") && !Logged("DT visit"),
			"jump: the sites of both landings are placed; no walk, no visit");
	}
	void ScenarioJumpOrigin()
	{
		const bool first = Start(ShortRun(kSpotA, "bWalk=0\r\n")) && PassesUntil("DT auto jump spot=A", 600000);
		g_keepOrigin = true;
		Check(first && PassesUntil("DT auto FAILED: land origin unchanged spot=A", 120000) && g_lands.size() == 2,
			"jumporigin: the origin key unchanged at the second landing: FAILED");
	}

	// The ini: a land spot that cannot be right turns the whole run off.
	void ScenarioIni()
	{
		const auto on = [](const char* spots) {
			WriteIni(ShortRun((std::string(spots) + "\r\n").c_str()));
			return LoadPlugin() && Logged("DT auto on:") && !Logged("DT auto off");
		};
		const auto off = [](const char* spots) {
			WriteIni(ShortRun((std::string(kSpotA) + spots + "\r\n").c_str()));
			return LoadPlugin() && !Logged("DT auto on:") && Logged("DT auto off: a land spot was refused");
		};
		Check(on("sSpot=A|land 0005DEDA 33.6 7.05|0 0") && on("sSpot=A|land 0x5DEDA -360 -89|0 0") && on("sSpot=A|land 5deda 360 1|-10 20.5"),
			"ini: longitude -360 to 360, latitude 1 to 89 either way: accepted");
		Check(on("sSpot=A| land 0005DEDA 33.6 7.05|0 0") && on("sSpot=A|\tland 0005DEDA 33.6 7.05 |0 0"), "ini: blanks around the landing: still a land spot");
		const char* const bad[] = { "sSpot=B| land 0005DEDA 33 0.5|0 0", "sSpot=B|\tland 0005DEDA 33 0.5|0 0", "sSpot=B| land 0005DEDA 33 7", "sSpot=B|land 0 33 7|0 0", "sSpot=B|land 0005DEDA 33 0.9|0 0", "sSpot=B|land 0005DEDA 33 -0.9|0 0", "sSpot=B|land 0005DEDA 33 89.5|0 0",
			"sSpot=B|land 0005DEDA 33 -89.5|0 0", "sSpot=B|land 0005DEDA 360.5 7|0 0", "sSpot=B|land 0005DEDA -360.5 7|0 0", "sSpot=B|land 0005DEDA nan 7|0 0",
			"sSpot=B|land 0005DEDA 33 nan|0 0", "sSpot=B|land 0005DEDA inf 7|0 0", "sSpot=B|land 0005DEDA 33 7|nan 0", "sSpot=B|land 0005DEDA 33 7|0 inf",
			"sSpot=B|land 0005DEDA 33|0 0", "sSpot=B|land 0005DEDA|0 0", "sSpot=B|land|0 0", "sSpot=B|land 0005DEDA 33 7 rad|0 0", "sSpot=B|land Enlil 33 7|0 0",
			"sSpot=B|land 0005DEDA 33 7", "sSpot=B|land 0005DEDA 33 7|0" };
		for (const char* b : bad) {
			char line[160];
			std::snprintf(line, sizeof(line), "ini: refused, the run is off: %s", b);
			Check(off(b), line);
		}
		WriteIni(ShortRun("sSpot=A|cow TestWorld 0 0|100 200\r\n", "bBootstrap=0\r\n"));
		Check(LoadPlugin() && Logged("DT auto on: save=LSDT_base spots=1 bootstrap=0"), "ini: a console-line spot and no bootstrap: as before");
	}

	// Every new row and range is checked at load; a failure at data load or at a seat write drops the landing route too.
	void ScenarioRows()
	{
		std::uint8_t* const image = Image();
		WriteIni(std::string(kSteps) + kAuto);
		const std::uint32_t at[] = { 0x1886320, 0x1EA2489, 0x1EA3272, 0x1EA8BA6, 0x1EA8C4A, 0x7791D0, 0xC68FBF, 0x17DEE48, 0x17DEF2D, 0x17DEFBC, 0x17DF155, 0x17DF199, 0x78B077, 0x22CC3E0, 0x18B1B52,
			0x1F18950, 0x77927F, 0x96ECFF, 0x77FCA4, 0x1A20411, 0x17C68BD, 0x17DEEB0, 0x17DEF75, 0x78B52D, 0x96EFD5, 0x78D417, 0x3A5A2F, 0x1A33D3B, 0xC8A665,
			0x78D371, 0x585CB1, 0xB1E191, 0xAD3521, 0x2075F01, 0xAD55C3, 0x18ABA74, 0xAD0693, 0x141CE3F, 0x78D448, 0x1EA3384, 0x585D2F, 0x5857DA, 0xB1E329, 0xAD3441, 0xAD3582,
			0x2075F1D };
		int                 refused = 0;
		for (const std::uint32_t a : at) {
			image[a] ^= 1;
			const bool ok = LoadPlugin() && Logged("LS dev REFUSED a dev seat check failed") && !Logged("LS dev installed");
			image[a] ^= 1;
			refused += ok;
			if (!ok) {
				std::printf("     0x%X changed: not refused\n", a);
			}
		}
		Check(refused == static_cast<int>(std::size(at)), "rows: one changed byte in any row or range of the landing call or the console queue: refused at load");
	}
	void RunDisarm(std::uint32_t change, const char* seat, const char* why, const char* what)
	{
		WriteIni(std::string(kSteps) + kAuto);
		bool ok = LoadPlugin();
		if (change) {
			Image()[change] ^= 1;  // another plugin, between load and data load
		}
		void* real = nullptr;
		if (seat) {
			real = HookImport(g_dll, "VirtualProtect", reinterpret_cast<void*>(&FakeVirtualProtect));
			g_realProtect = reinterpret_cast<VirtualProtectFn>(real);
			g_refuseAt = kBase + kDevOwn[0];
		}
		Redirects(Image(), true);
		DataLoaded();
		if (real) {
			g_refuseAt = 0;
			HookImport(g_dll, "VirtualProtect", real);
		}
		if (change) {
			Image()[change] ^= 1;
		}
		ok &= g_task && Logged(why) && Logged("no observer seat, no console route, no landing call") && Logged("patches=23 ") && (!seat || Logged(seat));
		Redirects(Image(), false);
		const bool seats = ChangedSeats(Image(), g_pristine) == kAllRelease;  // the release seats stay, the dev DLL's own is not there
		Redirects(Image(), true);
		Passes(100000);
		Check(ok && seats && Logged("DT auto FAILED: no console route") && Logged("landing route=0") && g_consoleLines.empty() && g_lands.empty(), what);
	}
	void ScenarioDisarm() { RunDisarm(0x17DEF2D, nullptr, "LS dev REFUSED a dev check failed at data load", "disarm: a dev range changed before data load: no dev seat, no console route, no landing route, the run fails"); }
	void ScenarioNoSeat()
	{
		RunDisarm(0, "LS dev could not write seat T4b", "LS dev REFUSED an observer seat could not be written",
			"noseat: T4b cannot be written: no console route, no landing route, the run fails");
	}

	struct Scenario
	{
		const wchar_t* name;
		void (*run)();
	};
	constexpr Scenario kScenarios[] = {
		{ L"land", ScenarioLand },
		{ L"nullcell", ScenarioNullCell },
		{ L"badform", ScenarioBadForm },
		{ L"noform", ScenarioNoForm },
		{ L"nobody", ScenarioNoBody },
		{ L"mismatch", ScenarioMismatch },
		{ L"notravel", ScenarioNoTravel },
		{ L"bodynotset", ScenarioBodyNotSet },
		{ L"sameorigin", ScenarioSameOrigin },
		{ L"busyowner", ScenarioBusyOwner },
		{ L"busyword", ScenarioBusyWord },
		{ L"busytravel", ScenarioBusyTravel },
		{ L"busynocontent", ScenarioBusyNoContent },
		{ L"reader", ScenarioReader },
		{ L"nested", ScenarioNested },
		{ L"wait", ScenarioWait },
		{ L"waitlimit", ScenarioWaitLimit },
		{ L"offmain", ScenarioOffMain },
		{ L"farx", ScenarioFarX },
		{ L"fary", ScenarioFarY },
		{ L"near", ScenarioNear },
		{ L"marker", ScenarioMarker },
		{ L"arrive", ScenarioArrive },
		{ L"fastarrive", ScenarioFastArrive },
		{ L"saveslow", ScenarioSaveSlow },
		{ L"savenever", ScenarioSaveNever },
		{ L"saveold", ScenarioSaveOld },
		{ L"savegone", ScenarioSaveGone },
		{ L"saveempty", ScenarioSaveEmpty },
		{ L"savenofolder", ScenarioSaveNoFolder },
		{ L"saveagain", ScenarioSaveAgain },
#ifdef LS_DEV_DENSITYTEST
		{ L"posted", ScenarioPosted },
#endif
		{ L"borderendx", ScenarioBorderEndX },
		{ L"borderendy", ScenarioBorderEndY },
		{ L"borderstartx", ScenarioBorderStartX },
		{ L"borderstarty", ScenarioBorderStartY },
		{ L"bordersteps", ScenarioBorderSteps },
		{ L"borderfits", ScenarioBorderFits },
		{ L"borderexact", ScenarioBorderExact },
		{ L"offset", ScenarioOffset },
		{ L"nofollowx", ScenarioNoFollowX },
		{ L"nofollowy", ScenarioNoFollowY },
		{ L"fall", ScenarioFall },
		{ L"drop", ScenarioDrop },
		{ L"lost", ScenarioLost },
		{ L"visit", ScenarioVisit },
		{ L"verdict", ScenarioVerdict },
		{ L"visitlost", ScenarioVisitLost },
		{ L"visitbusy", ScenarioVisitBusy },
		{ L"visitoff", ScenarioVisitOff },
		{ L"jump", ScenarioJump },
		{ L"jumporigin", ScenarioJumpOrigin },
		{ L"ini", ScenarioIni },
		{ L"rows", ScenarioRows },
		{ L"disarm", ScenarioDisarm },
		{ L"noseat", ScenarioNoSeat },
	};
}

#include "LoadTestSave.h"

static int RunMain(const wchar_t* dllPath, const wchar_t* exePath)
{
	const std::wstring plugins = TestFolder() + L"Data\\SFSE\\Plugins\\";
	const std::wstring libPath = plugins + L"versionlib-1-16-244-0.bin";
	const std::wstring iniPath = plugins + L"LivingStarfield-test.ini";
	DeleteFileW(iniPath.c_str());

	const HMODULE dll = LoadLibraryW(dllPath);
	if (!dll) {
		std::printf("FAIL LoadLibrary: %lu\n", GetLastError());
		return ++g_failures;
	}
	const auto  load = reinterpret_cast<bool (*)(const SFSEInterface*)>(GetProcAddress(dll, "SFSEPlugin_Load"));
	const auto* version = reinterpret_cast<const SFSEPluginVersionData*>(GetProcAddress(dll, "SFSEPlugin_Version"));
	Check(load && version && version->dataVersion == 1 && version->compatibleVersions[0] == 0x01100F40 && version->compatibleVersions[1] == 0 &&
	          version->addressIndependence == 0 && version->structureIndependence == 0 && std::strcmp(version->name, "Living Starfield") == 0 &&
	          version->pluginVersion == 0x00010000,
		"version data: \"Living Starfield\" 0.1.0, game 1.16.244 only");

	SFSEInterface sfse{ 0x00020150, 0x01100F20, 1, Query, Handle, nullptr };
	Check(!load(&sfse) && !g_listener && g_pools == 0 && Logged("LS REFUSED wrong game version"), "game 1.16.242 is refused, with the reason in the log");
	sfse.runtimeVersion = 0x01100F40;
	Check(!load(&sfse) && !g_listener && g_pools == 0 && Logged("LS REFUSED a check failed"), "a program that is not Starfield is refused");

	auto pristine = MapGame(exePath);
	Check(!pristine.empty() && g_pool, "game file copied to its preferred address");
	if (pristine.empty() || !g_pool) {
		return ++g_failures;
	}
	PretendToBeGame();
	auto* image = reinterpret_cast<std::uint8_t*>(kBase);
	MakeFakeData(image);
	std::memcpy(pristine.data(), image, pristine.size());

	// A wrong address library: one id moved by one byte. Refused at load, nothing registered.
	{
		const auto lib = ReadAll(libPath);
		auto       bad = lib;
		std::uint32_t rva = 0;
		std::memcpy(&rva, bad.data() + 96 + 47401 * 4, 4);
		++rva;
		std::memcpy(bad.data() + 96 + 47401 * 4, &rva, 4);
		WriteAll(libPath, bad.data(), bad.size());
		g_listener = nullptr;
		Check(lib.size() > 96 && !load(&sfse) && !g_listener && !g_task && Logged("LS REFUSED") && Logged("LookupFormByID"),
			"an address library with a wrong id: LS REFUSED, no listener, no task");
		WriteAll(libPath, lib.data(), lib.size());
	}
	// One changed byte in a checked range: refused at load.
	image[0x18AD81A + 2] ^= 1;
	g_listener = nullptr;
	Check(!load(&sfse) && !g_listener && Logged("REFUSED  range request count reads Max"), "a changed byte in the request count's read: refused at load");
	image[0x18AD81A + 2] ^= 1;

	g_redirects.push_back({ kLookupForm + 9, { 0x48, 0x83, 0xC4, 0x20, 0x5B }, reinterpret_cast<const void*>(&FakeLookupForm), {}, 0 });  // add rsp, 0x20; pop rbx
	g_redirects.push_back({ kLookupFile + 10, { 0x48, 0x83, 0xC4, 0x20, 0x5F }, reinterpret_cast<const void*>(&FakeLookupFile), {}, 0 });  // add rsp, 0x20; pop rdi

	// Our file not loaded: refused at data load, no task.
	g_listener = nullptr;
	Check(load(&sfse) && g_listener, "the correct game is accepted at load");
	const bool dev = Logged("DEV BUILD");
	std::printf("     %s DLL\n", dev ? "dev (density test)" : "release");
	g_redirects.push_back({ kCreateSite, {}, reinterpret_cast<const void*>(&FakeCreateSite), {}, 0 });
	g_redirects.push_back({ kSaveGame1, {}, reinterpret_cast<const void*>(&FakeOne<kSaveGame1>), {}, 0 });
	g_redirects.push_back({ kReadSave, {}, reinterpret_cast<const void*>(&FakeReadSave), {}, 0 });
	g_redirects.push_back({ kAfterLoad, {}, reinterpret_cast<const void*>(&FakeTwo<kAfterLoad>), {}, 0 });
	g_lateRedirects.push_back({ kReleaseForms, {}, reinterpret_cast<const void*>(&FakeTwo<kReleaseForms>), {}, 0 });
	g_lateRedirects.push_back({ kLoadPlugins, {}, reinterpret_cast<const void*>(&FakeTwo<kLoadPlugins>), {}, 0 });
	g_lateRedirects.push_back({ kRemoveOne, {}, reinterpret_cast<const void*>(&FakeOne<kRemoveOne>), {}, 0 });
	g_lateRedirects.push_back({ kCanRemove, {}, reinterpret_cast<const void*>(&FakeOne<kCanRemove>), {}, 0 });
	g_redirects.push_back({ kPlanetOf + 10, {}, reinterpret_cast<const void*>(&FakePlanetOf), {}, 0 });
	g_lateRedirects.push_back({ kAdvance, {}, reinterpret_cast<const void*>(&FakeAdvance), {}, 0 });
	g_lateRedirects.push_back({ kGravJump, {}, reinterpret_cast<const void*>(&FakeOne<kGravJump>), {}, 0 });
	g_lateRedirects.push_back({ kRequest, {}, reinterpret_cast<const void*>(&FakeMap<std::uintptr_t, std::uintptr_t>), {}, 0 });
	SiteRedirects();
	if (dev) {
		g_redirects.push_back({ kExecuteLine + 10, {}, reinterpret_cast<const void*>(&FakeExecuteLine), {}, 0 });
		g_redirects.push_back({ kBlockCreation, {}, reinterpret_cast<const void*>(&FakeBlockCreation), {}, 0 });
		g_redirects.push_back({ kRequestCount, {}, reinterpret_cast<const void*>(&FakeRequestCount), {}, 0 });
	}
	g_redirects.push_back({ kDrain, {}, reinterpret_cast<const void*>(&FakeDrain), {}, 0 });
	Redirects(image, true);
	g_fileLoaded = false;
	DataLoaded();
	Check(!g_task && Logged("LS REFUSED esm not loaded"), "LivingStarfield.esm not loaded: LS REFUSED at data load, no task");
	g_fileLoaded = true;
	Redirects(image, false);
	// The seat groups, one refused at a time: nothing of that group is written, the others are, the settings task still runs.
	{
		const auto run = [&](const Wrong& wrong) { return SeatCycle(dll, load, sfse, image, pristine, wrong); };
		const auto loud = [](int group, const char* why) { return Logged((std::string("LS !!!! seat group ") + kGroupName[group] + ": not installed: " + why).c_str()); };
		int        atLoad = 0, atDataLoad = 0;
		for (const ReleaseSeat& seat : kRelease) {
			const std::string   refused = std::string(seat.name) + " ";
			const std::uint32_t want = Expected(seat.group, dev);
			for (std::uint32_t b = 0; b < 5; ++b) {
				const bool ok = run({ seat.at + b, 0, 0 }) == want && PatchesLine(want) && loud(seat.group, refused.c_str()) && Logged("], expected [E8 ") && !Logged("LS REFUSED") &&
				                Logged("LS !!!! no travel time in this session: the seat group S-") == (seat.group == 0 || seat.group == 6) &&
				                Logged("LS !!!! travel time only between systems in this session: the seat group S-travel") == (seat.group == 4) &&
				                Logged("LS !!!! no direct trips to known sites in this session") == (seat.group == 0 || seat.group == 5 || seat.group == 6);
				atLoad += ok;
				if (!ok) {
					std::printf("     %s byte %u changed before load: not as expected\n", seat.name, b);
				}
			}
			const bool ok = run({ 0, seat.at + 1 + seat.at % 4, 0 }) == want && PatchesLine(want) && loud(seat.group, refused.c_str());
			atDataLoad += ok;
			if (!ok) {
				std::printf("     %s changed before data load: not as expected\n", seat.name);
			}
		}
		Check(atLoad == 115, "seats: any changed byte of any of the 23 seats before load: that group alone is refused (P7 falls with S-sites, S-save with S-reset, S-presence with S-save), one loud line with both byte strings; without S-save two more, no travel time and no direct trips, without S-travel one, only between systems; without S-land one, no direct trips");
		Check(atDataLoad == 23, "seats: a byte of any seat changed between load and data load: the same");
		for (int g = 0; g < 8; ++g) {
			const std::uint32_t want = Expected(g, dev);
			char                what[160];
			std::snprintf(what, sizeof(what), "seats: %s: its last seat cannot be written: its earlier seats are undone, the other groups stay", kGroupName[g]);
			Check(run({ 0, 0, kGroupLast[g] }) == want && PatchesLine(want) && loud(g, "a seat could not be written") && Logged((std::string("LS !!!! seat group ") + kGroupName[g] + ": could not write seat ").c_str()) &&
			          !Logged("could not undo seat"),
				what);
		}
		Check(run({ 0, 0, kGroupLast[1] }) != ~0u && loud(2, "it needs S-sites"), "seats: P7 is not installed without S-sites, and the log says so");
		Check(run({ 0, 0, kGroupLast[6] }) != ~0u && loud(0, "it needs S-reset"), "seats: S-save is not installed without S-reset, and the log says so");
		Check(run({ 0, 0, kGroupLast[0] }) != ~0u && loud(7, "it needs S-save"), "seats: S-presence is not installed without S-save, and the log says so");
		g_poolFull = true;
		Check(run({}) == 0 && PatchesLine(0) && Logged("LS !!!! no seat group is installed: SFSE's branch pool is full or not writable"),
			"seats: no room in SFSE's branch pool: no seat at all, the settings task still registered");
		g_poolFull = false;
		if (dev) {
			// A dev range changed between load and data load (another plugin at its own load): the settings and the release seats
			// still apply, but no dev seat is written and the console route is dropped (Disarm), so the automated run cannot call
			// into the game.
			Check(run({ 0, 0x20034E0 + 0x1E + 5, 0 }) == kAllRelease && Logged("LS dev REFUSED a dev check failed at data load") && PatchesLine(kAllRelease),
				"dev: a dev range changed before data load: no dev seat, no console route, the release seats and the settings task still there");
			Check(run({ 0, 0, kGroupLast[3] }) == Expected(3, true) && Logged("LS !!!! seat group S-create: could not write seat T4 CreateSite call (landing), undoing the earlier ones") &&
			          Logged("LS dev REFUSED the CreateSite seats T2 to T4 are not installed"),
				"dev: without T2 to T4 none of its own seats is installed either, Disarm (no console route)");
			Check(run({ 0, 0, kGroupLast[5] }) == Expected(5, true) && Logged("LS dev REFUSED the seat T5 of the console drain is not installed"), "dev: without T5 none of its own seats is installed either, Disarm");
			Check(run({ 0, 0, kGroupLast[7] }) == Expected(7, true) && Logged("LS dev REFUSED the seat T1 of block creation is not installed"), "dev: without T1 the same");
			Check(run({ 0, 0, kDevOwn[0] }) == kAllRelease && Logged("LS dev could not write seat T4b") && Logged("LS dev REFUSED an observer seat could not be written") &&
			          PatchesLine(kAllRelease),
				"dev: T4b cannot be written: Disarm, the release seats stay");
		}
		Check(run({}) == Expected(-1, dev) && PatchesLine(Expected(-1, dev)) && !Logged("LS !!!! seat"), "seats: nothing wrong: every group is installed");
	}
	Check(std::memcmp(image, pristine.data(), pristine.size()) == 0, "after the refusals not one byte of the image has changed");

	if (dev) {
		const std::string ini = "bObserve=1\r\nstep=5 4 15 4.0 400 600\r\nstep=8 6 24 6.4 300 400\r\nstep=6 6 18 4.8 300 400\r\n[Auto]\r\nbEnabled=1\r\n"
		                        "sSave=LSDT_base\r\nsOnce=tgm\r\nsSpot=A|cow TestWorld 0 0|100 200\r\n";
		WriteAll(iniPath, ini.data(), ini.size());
	}
	// --- accepted: READY with every seat ---
	g_listener = nullptr;
	Check(load(&sfse) && g_listener && Logged("LS all 32 checks passed"), "load: all 32 checks passed (14 functions and globals, 18 ranges)");
	Redirects(image, true);
	DataLoaded();
	Redirects(image, false);
	char ready[200];
	std::snprintf(ready, sizeof(ready), "LS READY version=0.1.0 game=1.16.244.0 checks=32/32 patches=%u esm=LivingStarfield.esm index=42 options=14",
		dev ? 24u : 23u);
	Check(g_task && Logged(ready), ready);
	Check(Logged("LS campaign A=0 B=0 C=0 seq=0 key=0"), "the campaign globals are read and logged");
	{
		std::size_t changed = 0, places = 0;
		for (std::size_t i = 0; i < pristine.size(); ++i) {
			if (image[i] != pristine[i]) {
				++changed;
				places += i == 0 || image[i - 1] == pristine[i - 1];
			}
		}
		std::printf("     %zu bytes changed in %zu places\n", changed, places);
		Check(ChangedSeats(image, pristine) == Expected(-1, dev) && places <= (dev ? 24u * 2 : 23u * 2),
			dev ? "dev: only the rel32 of the 23 release seats and of T4b changed" : "release: only the rel32 of the 23 seats changed");
		Check(image[0x4CB9BE8] == pristine[0x4CB9BE8] && std::memcmp(image + 0x1888504, pristine.data() + 0x1888504, 5) == 0,
			"the Engine Fixes slot 0x4CB9BE8 and marth Loot Fix's 0x1888504 are untouched");
	}

	Redirects(image, true);  // from here the job looks up forms every poll
	// The first run polls at once: the defaults equal the ESM, nothing is written.
	Frame(image);
	Check(Logged("LS pair hold why=load live max=10 min=8") && !Logged("LS apply"), "first poll: defaults equal the ESM, nothing written");
	Check(Setting(0) == 10 && Setting(1) == 8 && Setting(2) == 30 && SettingF(4) == 8.0f && Global(0) == 300 && Global(10) == 89, "ESM values kept");

	// The requests are fixed: the retired option asks for nothing, the others are applied.
	Option(0) = 6;
	Option(1) = 450;
	Option(3) = 90;
	Check(FramesUntil(image, 100, [] { return Global(0) == 450; }) && Global(2) == 89, "standard spacing 300 -> 450, low uncivilized chance 90 stored as 89");
	for (int i = 0; i < 200; ++i) {
		Frame(image);
	}
	Check(Setting(0) == 10 && Setting(1) == 8 && Setting(2) == 30 && SettingF(4) == 8.0f && !Logged("LS_Density_SitesPerBlock") && !Logged("LS pair store"),
		"the retired option of sites per block changes nothing: 10, 8, 30, 8.0 as before");
	// The steps of the two density options: read, snapped and logged like the others.
	Option(12) = 3;
	Option(13) = 9;
	Check(FramesUntil(image, 100, [] { return Logged("LS option LS_Density_Sparse 2 -> 3"); }) && Logged("LS clamp option=LS_Density_Settled value=9 used=6") && Logged("LS option LS_Density_Settled 4 -> 6"),
		"the two density options are read: 2 -> 3, and 9 is used as 6");

	// Another writer sets the unchanged game's values: points and per scan at once, after the wait Max 10 first (Min 8 would be
	// above Max 5), then Min 8.
	SetSetting(0, 5);
	SetSetting(1, 4);
	SetSetting(2, 15);
	Put<float>(image, kSettings[4].rva + 8, 4.0f);
	Check(FramesUntil(image, 100, [] { return Setting(2) == 30; }) && SettingF(4) == 8.0f && Setting(0) == 5, "points 15 -> 30, per scan 4 -> 8.0 at once, the pair waits");
	Check(FramesUntil(image, 3000, [] { return Setting(0) == 10 && Setting(1) == 8; }) && g_pairValid, "the pair reaches Max 10, Min 8, Min below Max all along");
	Check(Count("LS pair store=max value=10") == 1 && Count("LS pair store=min value=8") == 1 &&
	          ReadLog().find("LS pair store=max value=10") < ReadLog().find("LS pair store=min value=8"),
		"the pair: Max 10 stored first, then Min 8");
	Check(Logged("LS apply reason=poll N=10 max=10 min=8 pts=30"), "an LS apply line with the targets and the values found");
	// And downward: Min first (Max 10 would be below Min 12).
	const std::size_t up = ReadLog().size();
	SetSetting(0, 14);
	SetSetting(1, 12);
	Check(FramesUntil(image, 3000, [] { return Setting(0) == 10 && Setting(1) == 8; }) && g_pairValid && Count("LS pair store=min value=8") == 2 &&
	          ReadLog().find("LS pair store=min value=8", up) < ReadLog().find("LS pair store=max value=10", up),
		"the pair from 14/12: Min 8 stored first, then Max 10");

	// Off step and out of range: clamped, logged once.
	Option(4) = 42;
	Check(FramesUntil(image, 100, [] { return Global(3) == 39; }) && Logged("LS clamp option=LS_Chance_Medium_Uncivilized value=42 used=40"),
		"an off-step value 42 is used as 40 (stored 39) and logged");

	// A reset by another writer to the code defaults: repaired (Min >= Max is not possible here: 3/2), held for the wait.
	SetSetting(0, 3);
	SetSetting(1, 2);
	Check(FramesUntil(image, 3000, [] { return Setting(0) == 10 && Setting(1) == 8; }) && g_pairValid && Logged("LS pair hold why=foreign live max=3 min=2"),
		"a foreign reset to 3/2: held for the wait, then back to 10/8");
	// An invalid pair: repaired at once.
	SetSetting(0, 2);
	SetSetting(1, 8);
	g_pairValid = true;
	Frame(image);
	FramesUntil(image, 20, [] { return Setting(0) == 10 && Setting(1) == 8; });
	Check(Setting(0) == 10 && Setting(1) == 8 && Logged("LS pair repair live max=2 min=8 -> max=10 min=8"), "an invalid pair 2/8 is repaired within one poll");
	g_pairValid = true;

	// A load request: armed, no pair store; the load runs: forced poll, the wait starts.
	Put<std::uint32_t>(g_manager, 0x50, 0x4000);
	Frame(image);
	Check(Logged("LS load armed bits=4000"), "a console load request is seen");
	SetSetting(0, 9);
	SetSetting(1, 7);
	SetSetting(2, 27);
	const std::size_t storesBefore = Count("LS pair store");
	for (int i = 0; i < 200; ++i) {
		Frame(image);
	}
	Check(Count("LS pair store") == storesBefore && Setting(0) == 9 && Setting(2) == 30, "while the load is armed no pair store (the points are still written)");
	Put<std::uint32_t>(g_manager, 0x50, 0);
	Put<std::uint64_t>(g_manager, 0x950, 12345);
	Frame(image);
	Check(Logged("LS load seen=Loaded"), "the load is seen when its start time moves");
	if (dev) {
		Check(!g_consoleLines.empty() && g_consoleLines[0] == "load LSDT_base", "dev: after the first load the automated run loads its save (console line)");
	}
	Check(FramesUntil(image, 3000, [] { return Setting(0) == 10 && Setting(1) == 8; }) && g_pairValid, "after the load the pair reaches 10/8");

	// A global that is not constant: skipped, logged once.
	Put<std::uint32_t>(g_globals[1], 0x20, 0);
	Option(2) = 500;
	for (int i = 0; i < 40; ++i) {
		Frame(image);
	}
	Check(Global(1) == 400 && Count("LS skip target=PCM_BlockCreationMinDensity_POI") == 1, "a global that is not constant is never written; logged once");
	Put<std::uint32_t>(g_globals[1], 0x20, 0x40);

	if (dev) {
		// Through T1 and the observer seat: T1 calls the block creation, which draws (T4b) and makes one site (T2).
		for (int i = 0; i < 11; ++i) {
			g_siteArgs[i] = 0x1000 + i;
		}
		g_siteArgs[0] = 0xABCD1234;
		g_siteArgs[2] = reinterpret_cast<std::uintptr_t>(g_source);
		g_siteArgs[3] = reinterpret_cast<std::uintptr_t>(g_raw);
		Put<std::uint32_t>(g_source, 0x28, 0x0001F00D);
		Put<std::uint32_t>(g_result, 0x28, 0x0002BEEF);
		for (int i = 0; i < 16; ++i) g_raw[i] = static_cast<std::uint8_t>(i);
		const auto r = reinterpret_cast<TwoFn>(Through(kSeatCalls[0]))(0x3333, 0x4444);
		const auto s = reinterpret_cast<SiteFn>(Through(kSeatCalls[2]))(g_siteArgs[0], g_siteArgs[1], g_siteArgs[2], g_siteArgs[3], g_siteArgs[4],
			g_siteArgs[5], g_siteArgs[6], g_siteArgs[7], g_siteArgs[8], g_siteArgs[9], g_siteArgs[10]);
		Check(r == 0x5555 && s == reinterpret_cast<std::uintptr_t>(g_result) && g_counts == 1 && g_sites == 2,
			"dev: T1, T2, T3, T4b forward every argument and return the result unchanged");
		Frame(image);
		Check(Logged("DT block ms=") && Logged("main=1 drew=1 sites=1 planet=ABCD1234 serial=1"), "dev: a DT block line: drew, one site, the planet");
		Check(Logged("DT site route=B planet=ABCD1234 src=0001F00D result=0002BEEF raw=000102030405060708090A0B0C0D0E0F block=1") &&
		          Logged("DT site route=S planet=ABCD1234 src=0001F00D result=0002BEEF raw=000102030405060708090A0B0C0D0E0F block=0"),
			"dev: DT site lines for route B (inside the block) and route S");
		Check(Logged("DT ini") && Logged(": 2 steps") && Logged("DT auto on: save=LSDT_base spots=1"), "dev: the test ini read: 2 steps (the third refused), the automated run on");

		// The automated run: the load it asked for starts step 1; the step is ready once its pair is in.
		Put<std::uint32_t>(g_manager, 0x50, 0x4000);  // the console's load request (the run's `load` line)
		Frame(image);
		Put<std::uint32_t>(g_manager, 0x50, 0);
		Put<std::uint64_t>(g_manager, 0x950, 22222);
		Frame(image);
		Check(Logged("DT step k=1 N=5 max=5 min=4 pts=15 scan=4 std=400 poi=600"), "dev: our load starts step 1 (vanilla values)");
		Check(FramesUntil(image, 4000, [] { return Logged("DT step ready k=1 live max=5 min=4"); }) && Setting(0) == 5 && Setting(1) == 4 && Setting(2) == 15 &&
		          SettingF(4) == 4.0f && Global(0) == 400 && Global(1) == 600 && g_pairValid,
			"dev: DT step ready with the step's values in memory");
		FramesUntil(image, 50, [] { return g_consoleLines.size() >= 3; });
		Check(g_consoleLines.size() >= 3 && g_consoleLines[1] == "tgm" && g_consoleLines[2] == "cow TestWorld 0 0", "dev: then its one-time line and the travel to spot A");
		Check(Logged("ini step refused") && Logged("6 6 18"), "dev: a step with Min equal to Max is refused");
		DeleteFileW(iniPath.c_str());
	}

	// Through the release seats: every original gets its arguments, every caller the whole result, an exception passes.
	{
		using One = std::uintptr_t (*)(std::uintptr_t);
		using Four = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t);
		alignas(16) std::uint8_t siteForm[0x40]{}, site[0x40]{};  // a record of the site manager, for the observed P seats
		Put<std::uint32_t>(siteForm, 0x28, 0xFF000123);
		Put<double>(site, 0, 0.5);
		Put<double>(site, 8, -0.25);
		Put<void*>(site, 0x10, siteForm);
		Frame(image);  // the observed calls so far are logged
		g_calls.clear();
		bool ok = true;
		int  n = 0;
		for (const std::uintptr_t answer : { std::uintptr_t{ 0xABCDEF0123456701 }, std::uintptr_t{ 0xABCDEF0123456700 } }) {  // al = 1, al = 0
			g_answer = answer;
			ok &= reinterpret_cast<One>(Through(kRelease[0].at))(0x1111222233334444) == answer && g_calls.back() == Call{ kSaveGame1, 0x1111222233334444, 0, 0, 0 };
			ok &= reinterpret_cast<Four>(Through(kRelease[1].at))(0x5111222233334444, 0x5222222233334444, 0x5333222233334401, 0x5444222233334400) == answer &&
			      g_calls.back() == Call{ kReadSave, 0x5111222233334444, 0x5222222233334444, 0x5333222233334401, 0x5444222233334400 };
			ok &= reinterpret_cast<TwoFn>(Through(kRelease[2].at))(0x6111222233334444, 0x6222222233334401) == answer &&
			      g_calls.back() == Call{ kAfterLoad, 0x6111222233334444, 0x6222222233334401, 0, 0 };
			for (int i = 3; i < 10; ++i) {  // P1 to P7; P5 and P6 may get a null form
				const std::uint32_t callee = kRelease[i].name[1] == '5' || kRelease[i].name[1] == '6' ? kCanRemove : kRemoveOne;
				for (const std::uintptr_t argument : { reinterpret_cast<std::uintptr_t>(callee == kCanRemove ? siteForm : site), std::uintptr_t{ 0 } }) {
					// After the load above and before the next frame it is amnesty: the guards P1 to P6 say no without asking. Not
					// in the dev DLL, whose observe mode is on.
					const bool        no = !dev && i < 9 && !(callee == kCanRemove && argument == 0);
					const std::size_t before = g_calls.size();
					ok &= reinterpret_cast<One>(Through(kRelease[i].at))(argument) == (no ? 0 : answer) && g_calls.size() == before + !no &&
					      (no || g_calls.back() == Call{ callee, argument, 0, 0, 0 });
					++n;
				}
			}
		}
		Check(ok && n == 28 && g_calls.size() == 2u * (dev ? 3 + 14 : 3 + 4),
			dev ? "seats: SV1, LD2, LD1 and P1 to P7 call their original once with every argument and return its whole result (observe mode)" :
			      "seats: SV1, LD2, LD1, P7 and a null instance at P5, P6 reach their original once and return its whole result; P1 to P6 answer false in amnesty");
		for (int i = 0; i < 11; ++i) {
			g_siteArgs[i] = 0x9000000000000000 + i;
		}
		g_siteArgs[2] = reinterpret_cast<std::uintptr_t>(g_source);
		g_siteArgs[3] = reinterpret_cast<std::uintptr_t>(g_raw);
		g_sites = 0;
		ok = true;
		for (int i = 10; i < 13; ++i) {
			const auto& a = g_siteArgs;
			ok &= reinterpret_cast<SiteFn>(Through(kRelease[i].at))(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10]) == reinterpret_cast<std::uintptr_t>(g_result);
		}
		Check(ok && g_sites == 3, "seats: T2 to T4 call CreateSite once with all eleven arguments and return its result");
		reinterpret_cast<AdvanceFn>(Through(kRelease[13].at))(0x7111222233334444, 499.125f);
		g_calls.clear();
		const bool jump = reinterpret_cast<One>(Through(kRelease[14].at))(0x7222222233334444) == g_answer && g_calls.size() == 1 && g_calls[0] == Call{ kGravJump, 0x7222222233334444, 0, 0, 0 };
		Check(jump && g_advanced.size() == 1 && g_advanced[0].calendar == 0x7111222233334444 && g_advanced[0].seconds == 499.125f,
			"seats: TT1 hands the calendar and the seconds (a float) on once, TT2 the ship");
		// TT5's callee is the landing call, whose first bytes are checked: the stand-in is there for this call only.
		bool map = true;
		const std::uintptr_t a[6] = { 0x8111222233334444, 0x8222222233334444, 0x8333222233334444, 0x8444222233334444, 0x8555222233334444, 0x8666222233334444 };
		const auto           sent = [&](std::size_t count) { return g_mapArguments == std::vector<std::uintptr_t>(a, a + count); };
		map &= MapCall(kRelease[15].at, a, std::make_index_sequence<2>{}) == g_answer && sent(2);
		g_mapArguments.clear();
		map &= MapCall(kRelease[16].at, a, std::make_index_sequence<2>{}) == g_answer && sent(2);
		std::uint8_t         request[0x98] = {};
		const std::uintptr_t place[2] = { a[0], reinterpret_cast<std::uintptr_t>(request) };
		map &= MapCall(kRelease[18].at, place, std::make_index_sequence<2>{}) == g_answer && g_mapArguments == std::vector<std::uintptr_t>(place, place + 2);
		std::vector<Redirect> land{ { kLand, {}, reinterpret_cast<const void*>(&FakeMap<std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t>), {}, 0 } };
		Redirects(image, true, land);
		map &= MapCall(kRelease[17].at, a, std::make_index_sequence<6>{}) == g_answer && sent(6);
		Redirects(image, false, land);
		g_drains = 0;
		const bool drain = reinterpret_cast<One>(Through(kRelease[19].at))(reinterpret_cast<std::uintptr_t>(g_console)) == 0x7777 && g_drains == 1 && g_badDrains == 0;
		{
			// The full reset, from another thread: each original once, its argument, its result; the engine's own request byte.
			alignas(16) std::uint8_t mainObject[0x40]{};
			mainObject[0x2E] = 0x82;
			Put<void*>(image, kMainObject, mainObject);
			g_calls.clear();
			std::uintptr_t results[2] = {};
			std::thread([&] {
				results[0] = reinterpret_cast<TwoFn>(Through(kRelease[20].at))(0x9111222233334444, 0x9222222233334444);
				results[1] = reinterpret_cast<TwoFn>(Through(kRelease[21].at))(0x9333222233334444, 0x9444222233334444);
			}).join();
			Put<void*>(image, kMainObject, nullptr);
			Check(results[0] == g_answer && results[1] == g_answer &&
			          g_calls == std::vector<Call>{ { kReleaseForms, 0x9111222233334444, 0x9222222233334444, 0, 0 }, { kLoadPlugins, 0x9333222233334444, 0x9444222233334444, 0, 0 } },
				"seats: R1 and R2 call their original once with its arguments and return its whole result");
		}
		Check(drain, "seats: T5 runs the console queue drain once with its argument and returns its result");
		Check(map, "seats: TT3, TT4 and TT6 hand on two arguments, TT5 six, and return the whole result");
		g_throw = true;
		PretendToBeGame(kOwnBase);
		int caught = 0;
		try {
			reinterpret_cast<Four>(Through(kRelease[1].at))(1, 2, 3, 4);
		} catch (int e) {
			caught = e;
		}
		PretendToBeGame();
		g_throw = false;
		Check(caught == 1234, "seats: an exception of the save reader unwinds through LD2's thunk to its caller");
		Frame(image);
		char seen[120];
		std::snprintf(seen, sizeof(seen), "LS seat SV1 SaveGame part 1 call tid=%lu main=1 arg=1111222233334444 result=ABCDEF0123456701", GetCurrentThreadId());
		// 2 x (3 + 14) calls, 3 sites; the thrown one has no result to log.
		const bool observed = Logged(seen) && Count("LS seat P7 RemoveOne call (R3) tid=") == 4 &&
		                      Count(" site=FF000123 lon=0.500000 lat=-0.250000") == 10 && Count(" site=FF000123") == 14 && Count(" site=00000000") == 14 && !Logged("LS save s") &&
		                      !Logged("LS campaign new") && Count("LS seat T4 CreateSite call (landing) tid=") == 1 && !Logged("events dropped") &&
		                      Logged("LS seat R1 release the forms call tid=") && Logged(" main=0 arg=9111222233334444 result=ABCDEF0123456700 request=82 epoch=1") &&
		                      Logged("LS seat R2 load the plugins call tid=") && Logged(" main=0 arg=9333222233334444 result=ABCDEF0123456700 request=82 epoch=2") &&
		                      Logged("arg=7111222233334444 result=0 seconds=499.125") && Count("LS seat TT2 jump call (ship update) tid=") == 1;
		Check(dev ? observed && Logged("DT ini observe=1") : !Logged("LS seat "), dev ? "dev: observe mode logs each call through a seat with its thread, argument, result and site; no save work" : "release: observe mode is off, no LS seat line");
	}
	Redirects(image, false);

	return g_failures;
}

// Runs one scenario in a process of its own; returns its failures (a crash or a hang counts as one).
static int RunChild(wchar_t** argv, const wchar_t* name)
{
	wchar_t exe[MAX_PATH];
	GetModuleFileNameW(nullptr, exe, MAX_PATH);
	std::wstring        command = L"\"" + std::wstring(exe) + L"\" \"" + argv[1] + L"\" \"" + argv[2] + L"\" " + name;
	STARTUPINFOW        start{ sizeof(start) };
	PROCESS_INFORMATION process{};
	if (!CreateProcessW(exe, command.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &start, &process)) {
		std::printf("FAIL cannot start scenario %ls: %lu\n", name, GetLastError());
		return 1;
	}
	DWORD code = 1;
	if (WaitForSingleObject(process.hProcess, 120000) == WAIT_OBJECT_0) {
		GetExitCodeProcess(process.hProcess, &code);
	} else {
		std::printf("FAIL scenario %ls did not end in 120 s\n", name);
		TerminateProcess(process.hProcess, 1);
	}
	CloseHandle(process.hThread);
	CloseHandle(process.hProcess);
	if (code > 1000) {
		std::printf("FAIL scenario %ls crashed: 0x%08lX\n", name, code);
		code = 1;
	}
	return static_cast<int>(code);
}

int wmain(int argc, wchar_t** argv)
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	if (argc != 3 && argc != 4) {
		std::puts("usage: LoadTest <LivingStarfield.dll> <Starfield.exe> [scenario]");
		return 2;
	}
	if (argc == 4) {
		const std::wstring name = argv[3];
		if (name == L"main") {
			RunMain(argv[1], argv[2]);
		} else {
			void (*run)() = nullptr;
			for (const Scenario& x : kScenarios) {
				run = name == x.name ? x.run : run;
			}
			for (const SaveScenario& x : kSaveScenarios) {
				run = name == x.name ? x.run : run;
			}
			if (!run || !Begin(argv[1], argv[2])) {
				Check(false, "scenario: unknown, or the DLL or the game file could not be set up");
			} else {
				run();
				Check(g_pairValid, "Min stayed below Max all along");
			}
			DeleteFileW((TestFolder() + L"Data\\SFSE\\Plugins\\LivingStarfield-test.ini").c_str());
		}
		std::printf("     scenario %ls: %d failure(s)\n", name.c_str(), g_failures);
		TerminateProcess(GetCurrentProcess(), g_failures);  // the task and listener point into the pinned DLL: no unload
		return g_failures;
	}
	const std::wstring logs = KnownFolder(FOLDERID_Documents) + L"\\My Games\\Starfield\\SFSE\\Logs\\";
	const std::wstring log = logs + L"LivingStarfield.log", mainLog = TestFolder() + L"main.txt";
	int                failures = RunChild(argv, L"main");
	CopyFileW(log.c_str(), mainLog.c_str(), FALSE);
	const bool dev = Logged("DEV BUILD");
	const auto child = [&](const wchar_t* name) {
		failures += RunChild(argv, name);
		CopyFileW(log.c_str(), (TestFolder() + name + L".txt").c_str(), FALSE);
	};
	for (const SaveScenario& s : kSaveScenarios) {
		child(s.name);
	}
	for (const Scenario& s : kScenarios) {
		if (dev) {
			child(s.name);
		}
	}
	CopyFileW(mainLog.c_str(), log.c_str(), FALSE);  // build.sh judges the main scenario's log
	std::printf("LoadTest: %d failure(s)\n", failures);
	return failures != 0;
}
