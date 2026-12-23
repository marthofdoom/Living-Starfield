// Dev build only (LS_DEV_DENSITYTEST): the dev build's own call sites of Docs/PLAN-DENSITY-CHANCES.md 6.1 (T1, T4b), the
// console route of the automated run (6.3), and T5, the console queue drain call that carries the landing call
// (Docs/PLAN-LANDING.md). They are planned and written by core/Seats.cpp, as the release seats are. T2 to T4 are release
// seats: the density test subscribes to their events. All three seats and the subscription, or none.
#include "Dev.h"
#include "DevInternal.h"
#include "Log.h"
#include "DevTable.h"
#include "GroupRows.h"
#include "Seats.h"
#include "Thunks.h"

#include <Windows.h>

#include <cstring>

namespace ls::dev
{
	DevRing                    g_ring;
	std::atomic<std::uint64_t> g_blockCalls{ 0 };
	ConsoleRoute               g_console;
	const std::uint32_t*       g_mainThreadId = nullptr;
	LandRoute                  g_land;
	SiteRoute                  g_siteRoute;

	namespace
	{
		using BlockFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t);
		using CountFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t);

		using DrainFn = std::uintptr_t (*)(std::uintptr_t);

		BlockFn g_block = nullptr;
		CountFn g_count = nullptr;
		DrainFn g_drain = nullptr;

		std::atomic<bool> g_live{ false };  // all three seats are written: until then the thunks only call their originals

		std::atomic<std::uint64_t> g_serial{ 0 };
		thread_local std::uint64_t tl_block = 0;
		thread_local std::uint32_t tl_sites = 0;
		thread_local std::uint32_t tl_planet = 0;
		thread_local std::uint8_t  tl_drew = 0;

		std::uint64_t Qpc()
		{
			LARGE_INTEGER v;
			QueryPerformanceCounter(&v);
			return static_cast<std::uint64_t>(v.QuadPart);
		}

		std::uint8_t OnMain(std::uint32_t tid) { return g_mainThreadId && *g_mainThreadId == tid ? 1 : 0; }

		// T1: (manager, request). The result is passed back (the caller does not read it: 0x76E18F).
		std::uintptr_t BlockThunk(std::uintptr_t manager, std::uintptr_t request)
		{
			if (!g_live.load(std::memory_order_acquire)) {
				return g_block(manager, request);
			}
			const std::uint64_t outer = tl_block;
			const std::uint32_t outerSites = tl_sites, outerPlanet = tl_planet;
			const std::uint8_t  outerDrew = tl_drew;
			const std::uint64_t serial = g_serial.fetch_add(1, std::memory_order_relaxed) + 1;
			tl_block = serial;
			tl_sites = 0;
			tl_planet = 0;
			tl_drew = 0;
			DevEvent e;
			e.kind = 1;
			e.block = serial;
			e.qpc0 = Qpc();
			const std::uintptr_t result = g_block(manager, request);
			e.qpc1 = Qpc();
			e.tid = GetCurrentThreadId();
			e.main = OnMain(e.tid);
			e.sites = tl_sites;
			e.planet = tl_planet;
			e.drew = tl_drew;
			g_blockCalls.fetch_add(1, std::memory_order_relaxed);
			g_ring.Push(e);
			tl_block = outer;
			tl_sites = outerSites;
			tl_planet = outerPlanet;
			tl_drew = outerDrew;
			return result;
		}

		// A finished CreateSite call (T2 to T4), on the thread that made it, still inside the T1 call it ran in.
		void OnCreate(const seats::SiteCreated& c)
		{
			DevEvent e;
			e.kind = 2;
			e.route = c.route;
			e.planet = c.planet;
			e.src = c.src;
			e.haveRaw = c.haveRaw;
			std::memcpy(e.raw, c.raw, sizeof(e.raw));
			e.block = tl_block;
			e.qpc0 = c.qpc0;
			e.qpc1 = c.qpc1;
			e.resultKind = c.resultKind;
			e.result = c.result;
			if (c.resultKind != 0) {
				++tl_sites;
				if (tl_planet == 0) {
					tl_planet = c.planet;
				}
			}
			e.tid = GetCurrentThreadId();
			e.main = OnMain(e.tid);
			g_ring.Push(e);
		}

		// T4b: (request list, request); the int result decides whether the loop goes on (0x18ACC1F).
		std::uintptr_t CountThunk(std::uintptr_t a, std::uintptr_t b)
		{
			tl_drew = 1;
			return g_count(a, b);
		}

		// T5: (console object). The pass's call of the console queue drain, where a typed `cow` runs the same engine call.
		// The drain runs first; then a posted landing or site request. The caller does not read the result (0x188632C); it is passed back.
		std::uintptr_t DrainThunk(std::uintptr_t console)
		{
			const std::uintptr_t result = g_drain(console);
			if (g_live.load(std::memory_order_acquire)) {
				LandOnDrain();
				SiteOnDrain();
			}
			return result;
		}

		seats::Planned g_planned[kSeatCount];
		bool           g_ready = false;

		void* ThunkOf(std::uint32_t i)
		{
			switch (i) {
			case kSeat_T1: return reinterpret_cast<void*>(&BlockThunk);
			case kSeat_T4b: return reinterpret_cast<void*>(&CountThunk);
			case kSeat_T5: return reinterpret_cast<void*>(&DrainThunk);
			}
			return nullptr;  // a seat without a thunk of its own: Plan refuses
		}
	}

	bool Verify(const AddressLibrary& library, const ImageView& image, bool quiet)
	{
		std::uint32_t bad = 0;
		char          line[400];
		for (const Seat& s : kRows) {
			const bool ok = VerifySeat(s, library, image, line, sizeof(line));
			bad += !ok;
			if (!ok || !quiet) {
				log::Line("LS dev %s", line);
			}
		}
		for (const Range& r : kDevRanges) {
			const bool ok = VerifyRange(r, library, image, line, sizeof(line));
			bad += !ok;
			if (!ok || !quiet) {
				log::Line("LS dev %s", line);
			}
		}
		// Where the bootstrap save goes: rows of the release group S-save (its own lines tell what is wrong).
		return VerifySet(kSaveSet, library, image, [](bool, const char*) {}) && bad == 0;
	}

	bool Plan(const SFSETrampolineInterface* trampoline, PluginHandle handle, std::uintptr_t base)
	{
		g_live.store(false, std::memory_order_release);
		std::uint8_t* const jumps = seats::AllocateJumps(trampoline, handle, kSeatCount);
		if (!jumps) {
			log::Line("LS dev REFUSED SFSE's branch pool is full or not writable: no observer seat");
			return false;
		}
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			if (const char* why = seats::PlanSeat(kRows[i], ThunkOf(i), jumps + i * seats::kJumpSize, base, g_planned[i])) {
				log::Line("LS dev REFUSED seat %s: %s", kRows[i].name, why);
				return false;
			}
		}
		g_block = reinterpret_cast<BlockFn>(base + kRows[kSeat_T1].targetRva);
		g_count = reinterpret_cast<CountFn>(base + kRows[kSeat_T4b].targetRva);
		g_drain = reinterpret_cast<DrainFn>(base + kRows[kSeat_T5].targetRva);
		g_console.execute = reinterpret_cast<ExecuteConsoleLineFn>(base + kRows[kFn_ExecuteConsoleLine].At());
		g_console.console = reinterpret_cast<void* const*>(base + kRows[kData_ConsoleObject].At());
		g_console.queued = reinterpret_cast<const volatile std::uint64_t*>(base + kRows[kData_ConsoleQueued].At());
		g_console.done = reinterpret_cast<const volatile std::uint64_t*>(base + kRows[kData_ConsoleDone].At());
		g_mainThreadId = reinterpret_cast<const std::uint32_t*>(base + kChecks[kData_EngineMainThread].At());
		g_land.land = reinterpret_cast<LandFn>(base + kRows[kFn_Land].At());
		g_land.planetOf = reinterpret_cast<PlanetOfBodyFn>(base + kRows[kFn_PlanetOfBody].At());
		g_land.lookupForm = reinterpret_cast<void* (*)(std::uint32_t)>(base + kChecks[kFn_LookupFormByID].At());
		g_land.planetState = reinterpret_cast<void* const*>(base + kRows[kData_PlanetState].At());
		g_land.player = reinterpret_cast<void* const*>(base + kRows[kData_Player].At());
		g_land.nullCell = reinterpret_cast<const std::uint32_t*>(base + kRows[kData_NullCellHandle].At());
		g_land.planetContent = reinterpret_cast<void* const*>(base + kRows[kData_PlanetContent].At());
		g_land.myGames = reinterpret_cast<const char*>(base + kSaveRows[kData_MyGamesFolder].At());
		g_land.localSavePath = reinterpret_cast<const char* const*>(base + kSaveRows[kData_LocalSavePath].At());
		g_siteRoute.place = reinterpret_cast<decltype(g_siteRoute.place)>(base + kRows[kFn_PlaceOnPlanet].At());
		g_siteRoute.forEachCell = reinterpret_cast<decltype(g_siteRoute.forEachCell)>(base + kRows[kFn_ForEachCell].At());
		g_siteRoute.forEachRef = reinterpret_cast<decltype(g_siteRoute.forEachRef)>(base + kRows[kFn_ForEachRef].At());
		g_siteRoute.overlayAt = reinterpret_cast<decltype(g_siteRoute.overlayAt)>(base + kRows[kFn_OverlayAt].At());
		g_siteRoute.is3DLoaded = reinterpret_cast<decltype(g_siteRoute.is3DLoaded)>(base + kRows[kFn_Is3DLoaded].At());
		g_siteRoute.tes = reinterpret_cast<void* const*>(base + kRows[kData_TES].At());
		g_setScanned = reinterpret_cast<decltype(g_setScanned)>(base + kRows[kFn_SetScanned].At());
		g_travelRoute.nullTarget = reinterpret_cast<const std::uint32_t*>(base + kRows[kData_NullTarget].At());
		g_travelRoute.metres = reinterpret_cast<const double*>(base + kRows[kData_FlightMetres].At());
		g_ring.Reset();
		g_ready = true;
		return true;
	}

	void Disarm(const char* why)
	{
		g_ready = false;
		g_live.store(false, std::memory_order_release);
		seats::SubscribeCreate(seats::kConsumer_Dev, nullptr);
		g_console = {};
		LandCancel();
		g_land = {};
		SiteCancel();
		g_siteRoute = {};
		g_setScanned = nullptr;
		g_travelRoute = {};
		log::Line("LS dev REFUSED %s: no observer seat, no console route, no landing call", why);
	}

	std::uint32_t Install()
	{
		if (!g_ready) {
			return 0;
		}
		if (!seats::Installed(seats::kGroup_Create)) {
			Disarm("the CreateSite seats T2 to T4 are not installed (see the lines above)");
			return 0;
		}
		seats::SubscribeCreate(seats::kConsumer_Dev, &OnCreate);
		if (!seats::WriteSeats("LS dev", "LS dev", kRows, g_planned, kSeatCount, reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)))) {
			// No seat: the automated run must not drive the game either.
			Disarm("an observer seat could not be written (see the line above)");
			return 0;
		}
		g_live.store(true, std::memory_order_release);
		return kSeatCount;
	}
}
