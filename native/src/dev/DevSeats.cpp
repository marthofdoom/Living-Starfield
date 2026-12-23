// Dev build only (LS_DEV_DENSITYTEST): the observer call sites of Docs/PLAN-DENSITY-CHANCES.md 6.1, the console route of
// the automated run (6.3), and T5, the console queue drain call that carries the landing call (Docs/PLAN-LANDING.md).
// Each seat is a 5-byte E8 rel32 redirected, through an absolute jump in SFSE's branch pool, to a thunk that calls the
// original callee with every argument and returns its result unchanged. All six seats or none.
#include "Dev.h"
#include "DevInternal.h"
#include "Log.h"
#include "Patch.h"
#include "DevTable.h"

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
		using SiteFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t,
			std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t);
		using CountFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t);

		using DrainFn = std::uintptr_t (*)(std::uintptr_t);

		BlockFn g_block = nullptr;
		SiteFn  g_site = nullptr;
		CountFn g_count = nullptr;
		DrainFn g_drain = nullptr;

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

		// T2 to T4: CreateSite, 11 pointer-sized arguments (it reads its 5th to 11th from the stack and no float register
		// at entry: 0x18AB8D0 to 0x18AB8FC). ecx planet key, r8 source worldspace, r9 16 bytes.
		template <char Route>
		std::uintptr_t SiteThunk(std::uintptr_t a1, std::uintptr_t a2, std::uintptr_t a3, std::uintptr_t a4, std::uintptr_t a5, std::uintptr_t a6,
			std::uintptr_t a7, std::uintptr_t a8, std::uintptr_t a9, std::uintptr_t a10, std::uintptr_t a11)
		{
			DevEvent e;
			e.kind = 2;
			e.route = Route;
			e.planet = static_cast<std::uint32_t>(a1);
			if (a3) {
				std::memcpy(&e.src, reinterpret_cast<const void*>(a3 + 0x28), 4);
			}
			if (a4) {
				std::memcpy(e.raw, reinterpret_cast<const void*>(a4), 16);
				e.haveRaw = 1;
			}
			e.block = tl_block;
			e.qpc0 = Qpc();
			const std::uintptr_t result = g_site(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
			e.qpc1 = Qpc();
			if (!result) {
				e.resultKind = 0;
			} else if (result == a3) {
				e.resultKind = 1;
			} else {
				e.resultKind = 2;
				std::memcpy(&e.result, reinterpret_cast<const void*>(result + 0x28), 4);
			}
			if (result) {
				++tl_sites;
				if (tl_planet == 0) {
					tl_planet = e.planet;
				}
			}
			e.tid = GetCurrentThreadId();
			e.main = OnMain(e.tid);
			g_ring.Push(e);
			return result;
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
			LandOnDrain();
			SiteOnDrain();
			return result;
		}

		struct Planned
		{
			std::uint8_t* at = nullptr;
			std::uint8_t  original[patch::kPatchSize]{};
			std::uint8_t  replacement[patch::kPatchSize]{};
		};
		Planned g_planned[kSeatCount];
		bool    g_ready = false;

		void* ThunkOf(std::uint32_t i)
		{
			switch (i) {
			case kSeat_T1: return reinterpret_cast<void*>(&BlockThunk);
			case kSeat_T2: return reinterpret_cast<void*>(&SiteThunk<'B'>);
			case kSeat_T3: return reinterpret_cast<void*>(&SiteThunk<'S'>);
			case kSeat_T4: return reinterpret_cast<void*>(&SiteThunk<'L'>);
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
		return bad == 0;
	}

	bool Plan(const SFSETrampolineInterface* trampoline, PluginHandle handle, std::uintptr_t base)
	{
		constexpr std::size_t kJump = 16;
		void* const           pool = trampoline ? trampoline->AllocateFromBranchPool(handle, kJump * kSeatCount + 15) : nullptr;
		if (!pool || !patch::IsWritableCode(pool, kJump * kSeatCount + 15)) {
			log::Line("LS dev REFUSED SFSE's branch pool is full or not writable: no observer seat");
			return false;
		}
		auto* const near_ = reinterpret_cast<std::uint8_t*>((reinterpret_cast<std::uintptr_t>(pool) + 15) & ~std::uintptr_t{ 15 });
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			const Seat& s = kRows[i];
			if (patch::TouchesForbiddenSlot(s.At(), patch::kPatchSize)) {
				return false;
			}
			void* const thunk = ThunkOf(i);
			if (!thunk) {
				log::Line("LS dev REFUSED seat %s has no thunk", s.name);
				return false;
			}
			Planned& p = g_planned[i];
			p.at = reinterpret_cast<std::uint8_t*>(base + s.At());
			std::memcpy(p.original, s.bytes, patch::kPatchSize);
			std::uint8_t* const jump = near_ + i * kJump;
			patch::WriteAbsoluteJump(jump, reinterpret_cast<std::uint64_t>(thunk));
			if (!patch::BuildRelative(p.replacement, 0xE8, reinterpret_cast<std::uint64_t>(p.at), reinterpret_cast<std::uint64_t>(jump))) {
				log::Line("LS dev REFUSED SFSE's branch pool is too far from the game code");
				return false;
			}
		}
		g_block = reinterpret_cast<BlockFn>(base + kRows[kSeat_T1].targetRva);
		g_site = reinterpret_cast<SiteFn>(base + kRows[kSeat_T2].targetRva);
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
		g_land.myGames = reinterpret_cast<const char*>(base + kRows[kData_MyGamesFolder].At());
		g_land.localSavePath = reinterpret_cast<const char* const*>(base + kRows[kData_LocalSavePath].At());
		g_siteRoute.place = reinterpret_cast<decltype(g_siteRoute.place)>(base + kRows[kFn_PlaceOnPlanet].At());
		g_siteRoute.forEachCell = reinterpret_cast<decltype(g_siteRoute.forEachCell)>(base + kRows[kFn_ForEachCell].At());
		g_siteRoute.forEachRef = reinterpret_cast<decltype(g_siteRoute.forEachRef)>(base + kRows[kFn_ForEachRef].At());
		g_siteRoute.overlayAt = reinterpret_cast<decltype(g_siteRoute.overlayAt)>(base + kRows[kFn_OverlayAt].At());
		g_siteRoute.is3DLoaded = reinterpret_cast<decltype(g_siteRoute.is3DLoaded)>(base + kRows[kFn_Is3DLoaded].At());
		g_siteRoute.tes = reinterpret_cast<void* const*>(base + kRows[kData_TES].At());
		g_ring.Reset();
		g_ready = true;
		return true;
	}

	void Disarm(const char* why)
	{
		g_ready = false;
		g_console = {};
		LandCancel();
		g_land = {};
		SiteCancel();
		g_siteRoute = {};
		log::Line("LS dev REFUSED %s: no observer seat, no console route, no landing call", why);
	}

	std::uint32_t Install()
	{
		if (!g_ready) {
			return 0;
		}
		const auto image = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			const Planned& w = g_planned[i];
			if (patch::ReplaceBytes(w.at, w.original, w.replacement, patch::kPatchSize, image)) {
				continue;
			}
			log::Line("LS dev could not write seat %s, undoing the earlier ones", kRows[i].name);
			for (std::uint32_t j = i; j-- > 0;) {
				const Planned& u = g_planned[j];
				if (!patch::ReplaceBytes(u.at, u.replacement, u.original, patch::kPatchSize, image)) {
					log::Line("LS dev !!!! could not undo seat %s: quit and restart the game", kRows[j].name);
				}
			}
			// No seat: the automated run must not drive the game either.
			Disarm("an observer seat could not be written (see the line above)");
			return 0;
		}
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			log::Line("LS dev installed %s at 0x%X", kRows[i].name, kRows[i].At());
		}
		return kSeatCount;
	}
}
