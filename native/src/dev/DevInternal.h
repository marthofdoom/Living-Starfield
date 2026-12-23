#pragma once
// Dev build only: shared between DevSeats.cpp, DensityTest.cpp, AutoRun.cpp, Landing.cpp, SiteCheck.cpp and W6Run.cpp.
#include "Ring.h"

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace ls::dev
{
	// One observation from a thunk. Plain numbers only: thunks run on generation threads and never log, allocate or call
	// the engine.
	struct DevEvent
	{
		std::uint8_t  kind = 0;        // 1 block (T1), 2 site (T2 to T4)
		char          route = 0;       // site: 'B' T2, 'S' T3, 'L' T4
		std::uint8_t  resultKind = 0;  // site: 0 null (no site), 1 the source itself (no instance), 2 an instance
		std::uint8_t  drew = 0;        // block: the request count 0x18AD7A0 ran inside the call on this thread (T4b)
		std::uint8_t  main = 0;        // the engine main thread
		std::uint8_t  haveRaw = 0;
		std::uint32_t tid = 0;
		std::uint32_t planet = 0;  // block: the planet key of the first site made inside it, 0 = none
		std::uint32_t src = 0;     // site: form id of the source worldspace (the layout), 0 = none
		std::uint32_t result = 0;  // site: form id of the result when it is an instance
		std::uint32_t sites = 0;   // block: CreateSite calls with a non-null result inside the call, on this thread
		std::uint64_t block = 0;   // serial of the T1 call (block) or of the T1 call the site ran in (0 = none)
		std::uint64_t qpc0 = 0, qpc1 = 0;
		std::uint8_t  raw[16] = {};  // site: the 16 bytes at r9: longitude, latitude (radians, doubles)
	};

	using DevRing = Ring<DevEvent, 4096>;
	extern DevRing                    g_ring;
	extern std::atomic<std::uint64_t> g_blockCalls;  // T1 calls so far (the step guard counts them)

	// The console line route (AutoRun.cpp), resolved from verified rows by DevSeats.cpp.
	using ExecuteConsoleLineFn = void (*)(void* console, const char* format, ...);
	struct ConsoleRoute
	{
		ExecuteConsoleLineFn          execute = nullptr;
		void* const*                  console = nullptr;
		const volatile std::uint64_t* queued = nullptr;  // 0x591DC20
		const volatile std::uint64_t* done = nullptr;    // 0x591DC40
	};
	extern ConsoleRoute g_console;
	extern const std::uint32_t* g_mainThreadId;

	// The landing call (Landing.cpp, Docs/PLAN-LANDING.md 4.4), resolved from verified rows by DevSeats.cpp.
	struct LandOut  // what the game's Land fills: 40 bytes (range "Land returns 40 bytes")
	{
		std::uint32_t cell = 0;  // cell handle; the null handle = no landing
		std::uint32_t pad = 0;
		void*         marker = nullptr;  // null on the no-ship path
		float         pos[3]{};
		float         rot[3]{};
	};
	static_assert(sizeof(LandOut) == 40);
	using LandFn = LandOut* (*)(LandOut* out, std::uint32_t body, const double* coords, std::uint32_t markerHandle, bool shipLanding, std::int32_t mode);
	using PlanetOfBodyFn = void* (*)(std::uint32_t body);
	struct LandRoute
	{
		LandFn               land = nullptr;
		PlanetOfBodyFn       planetOf = nullptr;
		void* (*lookupForm)(std::uint32_t id) = nullptr;
		void* const*         planetState = nullptr;
		void* const*         player = nullptr;
		const std::uint32_t* nullCell = nullptr;
		void* const*         planetContent = nullptr;
		const char*          myGames = nullptr;        // char[0x104], UTF-8, ends with a backslash
		const char* const*   localSavePath = nullptr;  // sLocalSavePath's value
	};
	extern LandRoute g_land;  // filled in Plan(), emptied in Disarm()

	struct LandOrigin  // planet state +0xC8: the key of the world origin (snapped to half a tile)
	{
		std::uint8_t  hemisphere = 0;
		std::uint32_t tileU = 0, tileV = 0, blockU = 0, blockV = 0;
		bool          operator==(const LandOrigin&) const = default;
	};
	struct LandView
	{
		bool          have = false;  // the route and the three singletons are there
		bool          inWorld = false, exterior = false, travelPending = false;
		std::uint32_t body = 0, lockOwner = 0, lockWord = 0, pcmQueued = 0, pcmWaiting = 0;
		float         pos[3]{};
		LandOrigin    origin;
	};
	struct LandResult
	{
		bool          ok = false;
		const char*   reason = "";
		LandOut       out;
		std::uint32_t body = 0, bodyBefore = 0;
		std::uint32_t tries = 0;    // drain runs that found the game busy
		std::uint32_t offMain = 0;  // drain runs on another thread
		LandOrigin    originBefore, originAfter;
		bool          travelAfter = false;
		double        ms = 0;
		std::uint64_t endedMs = 0;  // GetTickCount64 when the call returned (the frame job's clock)
	};
	inline constexpr std::uint32_t kLockWriterBits = 0xFFC00000;  // of LandView::lockWord (0x78BB02)

	bool     LandReady();  // the route is there (Plan ran, no Disarm)
	LandView LandRead();   // reads only
	// Frame job: hands one landing to seat T5. False: no route, or one is still posted.
	bool LandPost(const char* spot, std::uint32_t planetForm, double lonDeg, double latDeg);
	// Frame job: true once when the call has run. While it has not, only tries and offMain are filled.
	bool LandTake(LandResult& result);
	void LandCancel();   // frame job (timeout) and Disarm
	bool LandRunning();  // the call is on the stack
	void LandOnDrain();  // seat T5 only

	// The created sites and their objects (SiteCheck.cpp), resolved from verified rows by DevSeats.cpp.
	struct SiteRoute
	{
		float* (*place)(void* planetState, float* out, const double* lonLat) = nullptr;  // out: x, y, z
		std::int32_t (*forEachCell)(void* tes, void* walk, void* only) = nullptr;         // every attached cell
		std::int32_t (*forEachRef)(void* cell, void* walk, bool active) = nullptr;
		void* (*overlayAt)(void* worldspace, const void* cellXY) = nullptr;  // the placed worldspace there, or null
		bool (*is3DLoaded)(void* vm, std::uint32_t stack, void** ref) = nullptr;
		void* const* tes = nullptr;
	};
	// Stores the scan of a reference: (ref, scanned, reason, with an event). Null: its row was not verified.
	inline void (*g_setScanned)(void* reference, bool scanned, std::uint8_t reason, bool event) = nullptr;

	extern SiteRoute g_siteRoute;  // filled in Plan(), emptied in Disarm()

	struct Site
	{
		std::uint32_t id = 0, src = 0, planet = 0;  // the instance worldspace, its layout, the planet
		double        lon = 0, lat = 0;             // radians
		bool          placed = false, groundKnown = false;
		float         x = 0, y = 0, ground = 0;     // the world position of the site's point, and the terrain height there
	};
	struct SiteCount  // what is loaded of one site
	{
		static constexpr float kNear = 150;
		std::uint32_t id = 0;
		std::uint32_t cells = 0;      // attached cells, all
		std::uint32_t siteCells = 0;  // of them, cells of this site
		std::uint32_t ownWorld = 0;   // of those, cells whose own worldspace is the instance (else the planet's)
		std::uint32_t refs = 0;       // refs in the site's cells, without the player
		std::uint32_t loaded = 0;     // of them, with their 3D loaded
		std::uint32_t near_ = 0;      // of those, within kNear of the player (x, y)
		float         zMin = 0, zMax = 0;  // heights of the refs with 3D
		bool          playerInSite = false;
		float         player[3]{};
		Site          site;  // placed anew: the terrain height from here
	};
	bool                     SiteReady();
	void                     SiteAdd(const Site& site, std::uint64_t ms);
	void                     SiteForget();  // a new landing or a load: the list starts empty
	bool                     SitesPending();
	const std::vector<Site>& Sites();
	void                     SiteTick(std::uint64_t ms, bool allowed);  // frame job: one DT sitepos line per site
	bool                     SiteCountPost(const Site& site, std::uint64_t ms);  // false: another request is posted
	bool                     SiteCountTake(SiteCount& count);
	void                     SiteCancel();   // frame job and Disarm
	void                     SiteOnDrain();  // seat T5 only

	// The log of travel time (TravelCheck.cpp), resolved from verified rows by DevSeats.cpp.
	struct TravelRoute
	{
		const std::uint32_t* nullTarget = nullptr;  // the reference handle of a request without a target
		const double*        metres = nullptr;      // the engine's distance of the last flight inside a system
	};
	extern TravelRoute g_travelRoute;  // filled in Plan(), emptied in Disarm()
	void               TravelTick(std::uint64_t ms);  // frame job

	// The file a console `save <name>` writes (UTF-8), empty when the game's save folder is not known.
	std::string SaveFilePath(const std::string& name);
	struct SaveFile
	{
		bool          have = false;  // there and not empty
		std::uint64_t written = 0, size = 0;
		bool          operator==(const SaveFile&) const = default;
	};
	SaveFile ReadSaveFile(const std::string& path);
	// "<hemisphere>/<tile u>/<tile v>/<block u>/<block v>"
	struct OriginText
	{
		explicit OriginText(const LandOrigin& o);
		char text[64];
	};

	// AutoRun.cpp
	void AutoReadIni(const char* text, std::size_t size);
	void AutoTick(std::uint64_t ms, bool stepReady, std::uint32_t step, std::uint32_t steps);
	void AutoOnLoaded(std::uint64_t ms);
	bool AutoEnabled();
	bool AutoAwaitingLoad();  // the next Loaded is one we asked for
	bool AutoStanding();      // the player has arrived at the current spot and has not left
	// The same route for W6Run.cpp: queues a console line (false: no route); lines queued and not run yet; idle enough for a landing.
	bool          ConsoleLine(const char* line, bool quiet = false);
	std::uint64_t ConsolePending();
	bool          LandCanStart(const LandView& v);

	// W6Run.cpp: the game session of stage W6, all in the frame job
	void W6ReadIni(const char* text, std::size_t size);  // after AutoReadIni
	bool W6Enabled();
	void W6BeforeFrame();  // before the session's own frame
	void W6Tick(std::uint64_t ms, std::uint32_t mainTid);
}
