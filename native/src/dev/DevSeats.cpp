// Dev build only (LS_DEV_DENSITYTEST): the dev build's own call site of Docs/PLAN-DENSITY-CHANCES.md 6.1 (T4b), the
// console route of the automated run (6.3). They are planned and written by core/Seats.cpp, as the release seats are. T1 to
// T4 and T5 are release seats: the density test subscribes to the events of the first, and runs its landings and site requests
// behind the last (Docs/PLAN-LANDING.md). The seat and all subscriptions, or none.
#include "Dev.h"
#include "DevInternal.h"
#include "Log.h"
#include "DevTable.h"
#include "GroupRows.h"
#include "LandSeats.h"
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
		using CountFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t);

		CountFn g_count = nullptr;

		std::atomic<bool> g_live{ false };  // the seat is written: until then its thunk only calls its original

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

		// Around a T1 call, with what the release thunk does in it. One on this thread inside another leaves the outer one's counts alone.
		struct Outer
		{
			std::uint64_t block = 0, qpc0 = 0;
			std::uint32_t sites = 0, planet = 0;
			std::uint8_t  drew = 0;
		};
		constexpr std::uint32_t   kMostNested = 4;
		thread_local Outer         tl_outer[kMostNested];
		thread_local std::uint32_t tl_depth = 0;

		void* BeforeBlock()
		{
			if (tl_depth == kMostNested) {
				return nullptr;
			}
			Outer& outer = tl_outer[tl_depth++];
			outer = { tl_block, Qpc(), tl_sites, tl_planet, tl_drew };
			tl_block = g_serial.fetch_add(1, std::memory_order_relaxed) + 1;
			tl_sites = 0;
			tl_planet = 0;
			tl_drew = 0;
			return &outer;
		}
		void AfterBlock(void* kept)
		{
			if (!kept) {
				return;
			}
			const Outer& outer = *static_cast<const Outer*>(kept);
			DevEvent     e;
			e.kind = 1;
			e.block = tl_block;
			e.qpc0 = outer.qpc0;
			e.qpc1 = Qpc();
			e.tid = GetCurrentThreadId();
			e.main = OnMain(e.tid);
			e.sites = tl_sites;
			e.planet = tl_planet;
			e.drew = tl_drew;
			g_blockCalls.fetch_add(1, std::memory_order_relaxed);
			g_ring.Push(e);
			tl_block = outer.block;
			tl_sites = outer.sites;
			tl_planet = outer.planet;
			tl_drew = outer.drew;
			--tl_depth;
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

		// Behind seat T5, after the drain and a trip of the release's: a posted landing or site request.
		void AfterDrain()
		{
			LandOnDrain();
			SiteOnDrain();
			OrdersAfterDrain();
		}

		seats::Planned g_planned[kSeatCount];
		bool           g_ready = false;

		void* ThunkOf(std::uint32_t i)
		{
			switch (i) {
			case kSeat_T4b: return reinterpret_cast<void*>(&CountThunk);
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
		// Where the bootstrap save goes, and the landing call: rows of the release groups S-save and S-land (their own lines tell
		// what is wrong).
		const auto quietly = [](bool, const char*) {};
		return VerifySet(kSaveSet, library, image, quietly) && VerifySet(kLandSet, library, image, quietly) && bad == 0;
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
		g_count = reinterpret_cast<CountFn>(base + kRows[kSeat_T4b].targetRva);
		g_console.execute = reinterpret_cast<ExecuteConsoleLineFn>(base + kRows[kFn_ExecuteConsoleLine].At());
		g_console.console = reinterpret_cast<void* const*>(base + kLandRows[kData_ConsoleObject].At());
		g_console.queued = reinterpret_cast<const volatile std::uint64_t*>(base + kRows[kData_ConsoleQueued].At());
		g_console.done = reinterpret_cast<const volatile std::uint64_t*>(base + kRows[kData_ConsoleDone].At());
		g_consoleQueue = reinterpret_cast<const void*>(base + kRows[kData_ConsoleQueue].At());
		g_mainThreadId = reinterpret_cast<const std::uint32_t*>(base + kChecks[kData_EngineMainThread].At());
		static_cast<travel::LandEngine&>(g_land) = travel::LandEngineAt(base);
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
		seats::SubscribeDrain(nullptr, nullptr);
		seats::SubscribeBlock(nullptr, nullptr);
		g_console = {};
		OrdersForget();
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
		const struct
		{
			seats::GroupIndex group;
			const char*       missing;
		} needs[] = {
			{ seats::kGroup_Create, "the CreateSite seats T2 to T4 are not installed (see the lines above)" },
			{ seats::kGroup_Land, "the seat T5 of the console drain is not installed (see the lines above)" },
			{ seats::kGroup_Presence, "the seat T1 of block creation is not installed (see the lines above)" },
		};
		for (const auto& need : needs) {
			if (!seats::Installed(need.group)) {
				Disarm(need.missing);
				return 0;
			}
		}
		seats::SubscribeCreate(seats::kConsumer_Dev, &OnCreate);
		if (!seats::WriteSeats("LS dev", "LS dev", kRows, g_planned, kSeatCount, reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)))) {
			// No seat: the automated run must not drive the game either.
			Disarm("an observer seat could not be written (see the line above)");
			return 0;
		}
		seats::SubscribeDrain(&OrdersBeforeDrain, &AfterDrain);
		seats::SubscribeBlock(&BeforeBlock, &AfterBlock);
		g_live.store(true, std::memory_order_release);
		return kSeatCount;
	}
}
