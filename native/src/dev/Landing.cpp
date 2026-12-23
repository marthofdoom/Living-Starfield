// Dev build only (LS_DEV_DENSITYTEST): the landing call of the automated density test (Docs/PLAN-LANDING.md). All
// engine-facing code of that plan is in this file.
//
// The game's Land 0x17DEC70 (id 97897) is called with the arguments of the console command `cow` (range "cow calls Land"):
// (&out, body id, &{longitude, latitude} in radians, no marker, false, 0). It takes the planet state write lock and
// loads the planet, so it must never run in the frame job (inside the renderer's submit, under SFSE's task mutex): the
// frame job only posts a request, and seat T5 (DevSeats.cpp) runs it on the engine main thread right after the pass's
// console queue drain, where a typed `cow` would have run it.
//
// Logging here is allowed, unlike in the other thunks: LandOnDrain logs on the engine main thread only, as the frame
// job does, and never inside it (log::Line has one writer thread).
#include "DevInternal.h"
#include "Log.h"

#include <Windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <iterator>

namespace ls::dev
{
	namespace
	{
		// Offsets, each proven by a range of DevTable.cpp.
		constexpr std::size_t  kForm_Type = 0x2E;           // u8 (PlanetData form of a body id: type 0xBA or null)
		constexpr std::uint8_t kType_PlanetData = 0xBA;
		constexpr std::size_t  kPlanetData_Body = 0x54;     // u32
		constexpr std::size_t  kRef_Position = 0x8C;        // 3 x f32
		constexpr std::size_t  kRef_Cell = 0xB0;
		constexpr std::size_t  kPlayer_TravelFlag = 0xA9D;  // u8: the travel request at +0xA08 is valid
		constexpr std::size_t  kCell_Flags = 0x48;          // bit 0: interior
		constexpr std::size_t  kCell_Worldspace = 0x110;
		constexpr std::size_t  kPlanet_LockOwner = 0x24;    // u32 thread id
		constexpr std::size_t  kPlanet_LockWord = 0x28;     // u32
		constexpr std::size_t  kPlanet_Body = 0x80;         // u32
		constexpr std::size_t  kPlanet_Origin = 0xC8;       // key: u8 +0, u32 +4, +8, +0x14, +0x18
		constexpr std::size_t  kContent_Queued = 0x348;     // u32
		constexpr std::size_t  kContent_Waiting = 0x34C;    // u32

		constexpr double kRadians = 3.14159265358979323846 / 180.0;

		template <class T>
		T Read(const void* base, std::size_t offset)
		{
			return *reinterpret_cast<const volatile T*>(static_cast<const std::uint8_t*>(base) + offset);
		}

		enum class Slot : std::uint32_t
		{
			Idle,
			Posted,
			Running,
			Done,
		};
		// One request. Everything but the slot state and the off-main count is touched on the engine main thread only.
		std::atomic<Slot>          g_slot{ Slot::Idle };
		std::atomic<std::uint32_t> g_offMain{ 0 };
		std::uint32_t              g_tries = 0;
		char                       g_spotName[32]{};
		std::uint32_t              g_planetForm = 0;
		double                     g_lon = 0, g_lat = 0;
		LandResult                 g_result;

		void Finish(const char* reason)
		{
			LandResult& r = g_result;
			r.ok = reason == nullptr;
			r.reason = reason ? reason : "-";
			r.tries = g_tries;
			r.offMain = g_offMain.load(std::memory_order_relaxed);
			log::Line("DT auto land done ok=%d reason=%s cell=%08X null=%08X marker=%d travel=%d origin=%s pos=%.1f %.1f %.1f rot=%.3f %.3f %.3f ms=%.1f",
				r.ok ? 1 : 0, r.reason, r.out.cell, *g_land.nullCell, r.out.marker ? 1 : 0, r.travelAfter ? 1 : 0, OriginText(r.originAfter).text, r.out.pos[0],
				r.out.pos[1], r.out.pos[2], r.out.rot[0], r.out.rot[1], r.out.rot[2], r.ms);
			g_slot.store(Slot::Done, std::memory_order_release);
		}
	}

	OriginText::OriginText(const LandOrigin& o)
	{
		std::snprintf(text, sizeof(text), "%u/%u/%u/%u/%u", o.hemisphere, o.tileU, o.tileV, o.blockU, o.blockV);
	}

	std::string SaveFilePath(const std::string& name)
	{
		constexpr std::size_t kMax = 0x104;  // both buffers of 0x183A740
		const char* const     sub = g_land.localSavePath ? *g_land.localSavePath : nullptr;
		if (!g_land.myGames || !sub) {
			return {};
		}
		const std::size_t a = strnlen(g_land.myGames, kMax), b = strnlen(sub, kMax);
		if (a == 0 || a + b >= kMax) {
			return {};
		}
		return std::string(g_land.myGames, a) + std::string(sub, b) + name + ".sfs";
	}

	SaveFile ReadSaveFile(const std::string& path)
	{
		SaveFile  out;
		wchar_t   wide[MAX_PATH * 2];
		const int length = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide, static_cast<int>(std::size(wide)));
		if (path.empty() || length <= 0) {
			return out;
		}
		// The attributes only: an open handle of ours could make the game's own open or rename of the file fail.
		WIN32_FILE_ATTRIBUTE_DATA data{};
		if (GetFileAttributesExW(wide, GetFileExInfoStandard, &data) && (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
			(data.nFileSizeHigh | data.nFileSizeLow) != 0) {
			out.have = true;
			out.written = (std::uint64_t{ data.ftLastWriteTime.dwHighDateTime } << 32) | data.ftLastWriteTime.dwLowDateTime;
			out.size = (std::uint64_t{ data.nFileSizeHigh } << 32) | data.nFileSizeLow;
		}
		return out;
	}

	bool LandReady()
	{
		return g_land.land && g_land.planetOf && g_land.lookupForm && g_land.planetState && g_land.player && g_land.nullCell && g_land.planetContent;
	}

	LandView LandRead()
	{
		LandView v;
		if (!LandReady()) {
			return v;
		}
		const void* const player = Read<void*>(g_land.player, 0);
		const void* const state = Read<void*>(g_land.planetState, 0);
		const void* const content = Read<void*>(g_land.planetContent, 0);
		if (!player || !state || !content) {
			return v;
		}
		v.have = true;
		if (const void* const cell = Read<void*>(player, kRef_Cell)) {
			v.inWorld = true;
			v.exterior = (Read<std::uint8_t>(cell, kCell_Flags) & 1) == 0 && Read<void*>(cell, kCell_Worldspace) != nullptr;
		}
		v.travelPending = Read<std::uint8_t>(player, kPlayer_TravelFlag) != 0;
		for (std::size_t i = 0; i < 3; ++i) {
			v.pos[i] = Read<float>(player, kRef_Position + i * 4);
		}
		v.body = Read<std::uint32_t>(state, kPlanet_Body);
		v.lockOwner = Read<std::uint32_t>(state, kPlanet_LockOwner);
		v.lockWord = Read<std::uint32_t>(state, kPlanet_LockWord);
		v.pcmQueued = Read<std::uint32_t>(content, kContent_Queued);
		v.pcmWaiting = Read<std::uint32_t>(content, kContent_Waiting);
		v.origin.hemisphere = Read<std::uint8_t>(state, kPlanet_Origin);
		v.origin.tileU = Read<std::uint32_t>(state, kPlanet_Origin + 0x4);
		v.origin.tileV = Read<std::uint32_t>(state, kPlanet_Origin + 0x8);
		v.origin.blockU = Read<std::uint32_t>(state, kPlanet_Origin + 0x14);
		v.origin.blockV = Read<std::uint32_t>(state, kPlanet_Origin + 0x18);
		return v;
	}

	bool LandPost(const char* spot, std::uint32_t planetForm, double lonDeg, double latDeg)
	{
		if (!LandReady() || g_slot.load(std::memory_order_acquire) != Slot::Idle) {
			return false;
		}
		std::snprintf(g_spotName, sizeof(g_spotName), "%s", spot);
		g_planetForm = planetForm;
		g_lon = lonDeg;
		g_lat = latDeg;
		g_tries = 0;
		g_offMain.store(0, std::memory_order_relaxed);
		g_result = {};
		g_slot.store(Slot::Posted, std::memory_order_release);
		return true;
	}

	bool LandTake(LandResult& result)
	{
		if (g_slot.load(std::memory_order_acquire) != Slot::Done) {
			result.tries = g_tries;
			result.offMain = g_offMain.load(std::memory_order_relaxed);
			return false;
		}
		result = g_result;
		g_slot.store(Slot::Idle, std::memory_order_release);
		return true;
	}

	void LandCancel()
	{
		Slot posted = Slot::Posted;  // a call on the stack is never cancelled
		g_slot.compare_exchange_strong(posted, Slot::Idle, std::memory_order_acq_rel);
	}

	bool LandRunning() { return g_slot.load(std::memory_order_acquire) == Slot::Running; }

	void LandOnDrain()
	{
		if (g_slot.load(std::memory_order_acquire) != Slot::Posted) {
			return;
		}
		const std::uint32_t mainId = g_mainThreadId ? *g_mainThreadId : 0;
		const std::uint32_t tid = GetCurrentThreadId();
		if (mainId == 0 || tid != mainId) {
			g_offMain.fetch_add(1, std::memory_order_relaxed);
			return;  // fail closed: the request stays posted for the main thread
		}
		const LandView before = LandRead();
		if (!before.have || before.travelPending || before.lockOwner != 0 || (before.lockWord & kLockWriterBits) != 0) {
			++g_tries;
			return;
		}
		// The body id is a run-time id of the galaxy database: resolved from the form at every call, never kept.
		LandResult& r = g_result;
		r.bodyBefore = before.body;
		r.originBefore = r.originAfter = before.origin;
		r.out.cell = *g_land.nullCell;  // a path that leaves it untouched reads as failure
		void* const form = g_land.lookupForm(g_planetForm);
		if (!form || Read<std::uint8_t>(form, kForm_Type) != kType_PlanetData) {
			return Finish("bad form");
		}
		r.body = Read<std::uint32_t>(form, kPlanetData_Body);
		if (r.body == 0) {
			return Finish("no body");
		}
		if (g_land.planetOf(r.body) != form) {
			return Finish("body mismatch");
		}
		const double coords[2] = { g_lon * kRadians, g_lat * kRadians };
		// Written before the call: after a hang or a crash inside it this line is the last one.
		log::Line("DT auto land call spot=%s planet=%08X body=%u body.before=%u origin.before=%s lon.rad=%.6f lat.rad=%.6f tries=%u tid=%u", g_spotName,
			g_planetForm, r.body, r.bodyBefore, OriginText(r.originBefore).text, coords[0], coords[1], g_tries, tid);
		g_slot.store(Slot::Running, std::memory_order_release);
		LARGE_INTEGER freq, start, end;
		QueryPerformanceFrequency(&freq);
		QueryPerformanceCounter(&start);
		g_land.land(&r.out, r.body, coords, 0, false, 0);
		QueryPerformanceCounter(&end);
		r.endedMs = GetTickCount64();
		r.ms = static_cast<double>(end.QuadPart - start.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);

		// A cell handle alone does not prove that the game asked for the travel (plan 1.1).
		const LandView after = LandRead();
		r.travelAfter = after.travelPending;
		r.originAfter = after.origin;
		const char* why = nullptr;
		if (r.out.cell == *g_land.nullCell) {
			why = "no cell";  // the game refused the landing
		} else if (!r.travelAfter) {
			why = "no travel request";  // the cell did not resolve, or a home ship and no marker
		} else if (after.body != r.body) {
			why = "body not set";
		} else if (r.bodyBefore == r.body && r.originAfter == r.originBefore) {
			why = "origin unchanged";  // another spot of the same body must move the origin
		}
		Finish(why);
	}
}
