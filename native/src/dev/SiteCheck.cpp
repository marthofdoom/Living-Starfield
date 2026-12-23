// Dev build only (LS_DEV_DENSITYTEST): where the created sites are, and whether their objects are there.
//
// Position: the 16 bytes CreateSite gets are {longitude, latitude}, two doubles in radians (range "a site is named by its
// latitude +8 and longitude +0"). The game's own 0x78D370 (id 51762) turns such a pair into a world position: x and y are
// 100 x the cells from the world origin, in the frame of the player's position, and z is the height of the loaded terrain
// (0.0 when it knows none). One unit is one metre; a site's point is the middle of that cell, + 50 on both axes.
//
// Objects: the game's walk over the attached cells (0x585CB0, as the console queue drain itself calls it at 0x1EA3392),
// its test which placed overlay a cell belongs to (0xAD3520, as its own cell test 0xAD3440 calls it), its walk over a
// cell's refs (0xB1E190) and its Is3DLoaded (0x2075F00).
//
// As the landing call, these run only in seat T5, on the engine main thread after the console queue drain: the frame job
// posts one request and takes the result at a later frame.
#include "DevInternal.h"
#include "Log.h"

#include <Windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <iterator>

namespace ls::dev
{
	namespace
	{
		// Offsets, each proven by a range of DevTable.cpp.
		constexpr std::size_t   kForm_Flags = 0x20;       // u32
		constexpr std::size_t   kForm_Id = 0x28;          // u32
		constexpr std::size_t   kCell_Flags = 0x48;       // bit 0: interior
		constexpr std::size_t   kCell_Exterior = 0x58;    // its first 8 bytes: the cell's x and y, two i32
		constexpr std::size_t   kCell_Worldspace = 0x110;
		constexpr std::uint32_t kCell_NoOverlay = 0x2400;  // of the form flags: 0xAD3440 does not ask for these
		constexpr std::size_t   kRef_Position = 0x8C;      // 3 x f32
		constexpr std::size_t   kRef_Cell = 0xB0;

		constexpr std::uint64_t kQuietMs = 2000;    // no new site for this long: place them
		constexpr std::uint64_t kLimitMs = 30000;   // a posted request the seat never ran
		constexpr std::size_t   kPerRequest = 64;

		template <class T>
		T Read(const void* base, std::size_t offset)
		{
			return *reinterpret_cast<const volatile T*>(static_cast<const std::uint8_t*>(base) + offset);
		}

		enum class Slot : std::uint32_t
		{
			Idle,
			Posted,
			Done,
		};
		enum class Kind : std::uint8_t
		{
			Place,
			Count,
		};
		std::atomic<Slot> g_slot{ Slot::Idle };
		Kind              g_kind = Kind::Place;
		std::uint64_t     g_postedMs = 0;

		// Main thread only from here: the frame job and T5.
		std::vector<Site> g_sites;
		std::size_t       g_next = 0;  // g_sites before this one are placed (or cannot be)
		std::uint64_t     g_lastAddMs = 0;
		std::size_t       g_batch = 0;
		float             g_from[3]{};  // the player when the batch was placed
		std::uint32_t     g_body = 0;
		SiteCount         g_count;

		// Both of the game's walks take an object with a table of functions: the cell walk calls the second one with
		// (this, cell), the ref walk the third with (this, address of the ref pointer). 1 = go on.
		class Walk
		{
		public:
			Walk(SiteCount& out, const void* player) : _out(out), _player(player), _playerCell(Read<void*>(player, kRef_Cell)) {}
			virtual ~Walk() = default;
			virtual std::int32_t OnCell(void* cell)
			{
				++_out.cells;
				const void* const exterior = Read<void*>(cell, kCell_Exterior);
				void* const       world = Read<void*>(cell, kCell_Worldspace);
				if ((Read<std::uint8_t>(cell, kCell_Flags) & 1) != 0 || (Read<std::uint32_t>(cell, kForm_Flags) & kCell_NoOverlay) != 0 || !exterior || !world) {
					return 1;
				}
				const void* const overlay = g_siteRoute.overlayAt(world, exterior);
				if (!overlay || Read<std::uint32_t>(overlay, kForm_Id) != _out.id) {
					return 1;
				}
				++_out.siteCells;
				_out.ownWorld += overlay == world;
				_out.playerInSite |= cell == _playerCell;
				g_siteRoute.forEachRef(cell, this, false);
				return 1;
			}
			virtual std::int32_t OnRef(void** ref)
			{
				if (!ref || !*ref || *ref == _player) {
					return 1;
				}
				++_out.refs;
				if (!g_siteRoute.is3DLoaded(nullptr, 0, ref)) {
					return 1;
				}
				const float dx = Read<float>(*ref, kRef_Position) - _out.player[0], dy = Read<float>(*ref, kRef_Position + 4) - _out.player[1];
				const float z = Read<float>(*ref, kRef_Position + 8);
				_out.near_ += dx * dx + dy * dy <= SiteCount::kNear * SiteCount::kNear;
				_out.zMin = _out.loaded ? std::min(_out.zMin, z) : z;
				_out.zMax = _out.loaded ? std::max(_out.zMax, z) : z;
				++_out.loaded;
				return 1;
			}

		private:
			SiteCount&        _out;
			const void* const _player;
			const void* const _playerCell;
		};

		void PlaceSite(void* state, Site& s)
		{
			float        out[3]{};
			const double coords[2] = { s.lon, s.lat };
			g_siteRoute.place(state, out, coords);
			s.x = out[0] + 50;
			s.y = out[1] + 50;
			s.ground = out[2];
			s.groundKnown = out[2] != 0 && std::isfinite(out[2]);
			s.placed = std::isfinite(out[0]) && std::isfinite(out[1]);
		}

		void LogBatch()
		{
			for (std::size_t i = g_next; i < g_next + g_batch && i < g_sites.size(); ++i) {
				const Site& s = g_sites[i];
				if (!s.placed) {
					log::Line("DT sitepos id=%08X src=%08X planet=%08X not on the current body %08X", s.id, s.src, s.planet, g_body);
					continue;
				}
				char ground[24] = "-";
				if (s.groundKnown) {
					std::snprintf(ground, sizeof(ground), "%.1f", s.ground);
				}
				const double dx = static_cast<double>(s.x) - g_from[0], dy = static_cast<double>(s.y) - g_from[1];
				double       bearing = std::atan2(dx, dy) * 180.0 / 3.14159265358979323846;  // clockwise from +y (north)
				bearing += bearing < 0 ? 360 : 0;
				log::Line("DT sitepos id=%08X src=%08X x=%.0f y=%.0f ground.z=%s dist.m=%.0f bearing=%.0f player=%.1f %.1f %.1f", s.id, s.src, s.x, s.y, ground,
					std::hypot(dx, dy), bearing, g_from[0], g_from[1], g_from[2]);
			}
			g_next = std::min(g_next + g_batch, g_sites.size());
		}
	}

	bool SiteReady()
	{
		return g_siteRoute.place && g_siteRoute.forEachCell && g_siteRoute.forEachRef && g_siteRoute.overlayAt && g_siteRoute.is3DLoaded && g_siteRoute.tes && LandReady();
	}

	void SiteAdd(const Site& site, std::uint64_t ms)
	{
		g_sites.push_back(site);
		g_lastAddMs = ms;
	}

	void SiteForget()
	{
		if (g_next < g_sites.size()) {
			log::Line("DT sitepos dropped n=%zu (left before they were placed)", g_sites.size() - g_next);
		}
		SiteCancel();
		g_sites.clear();
		g_next = 0;
	}

	bool                     SitesPending() { return g_next < g_sites.size(); }
	const std::vector<Site>& Sites() { return g_sites; }

	void SiteTick(std::uint64_t ms, bool allowed)
	{
		const Slot slot = g_slot.load(std::memory_order_acquire);
		if (slot != Slot::Idle && g_kind == Kind::Place) {
			if (slot == Slot::Done) {
				LogBatch();
				g_slot.store(Slot::Idle, std::memory_order_release);
			} else if (ms - g_postedMs > kLimitMs) {
				SiteCancel();
			}
			return;
		}
		if (slot != Slot::Idle || !allowed || !SitesPending() || !SiteReady() || ms - g_lastAddMs < kQuietMs) {
			return;
		}
		g_kind = Kind::Place;
		g_batch = std::min(kPerRequest, g_sites.size() - g_next);
		g_postedMs = ms;
		g_slot.store(Slot::Posted, std::memory_order_release);
	}

	bool SiteCountPost(const Site& site, std::uint64_t ms)
	{
		if (!SiteReady() || g_slot.load(std::memory_order_acquire) != Slot::Idle) {
			return false;
		}
		g_kind = Kind::Count;
		g_count = {};
		g_count.id = site.id;
		g_count.site = site;
		g_postedMs = ms;
		g_slot.store(Slot::Posted, std::memory_order_release);
		return true;
	}

	bool SiteCountTake(SiteCount& count)
	{
		if (g_kind != Kind::Count || g_slot.load(std::memory_order_acquire) != Slot::Done) {
			return false;
		}
		count = g_count;
		g_slot.store(Slot::Idle, std::memory_order_release);
		return true;
	}

	void SiteCancel() { g_slot.store(Slot::Idle, std::memory_order_release); }

	void SiteOnDrain()
	{
		if (g_slot.load(std::memory_order_acquire) != Slot::Posted || !SiteReady()) {
			return;
		}
		const std::uint32_t mainId = g_mainThreadId ? *g_mainThreadId : 0;
		if (mainId == 0 || GetCurrentThreadId() != mainId) {
			return;  // fail closed: the request stays posted for the main thread
		}
		const LandView v = LandRead();
		if (!v.have || !v.inWorld || !v.exterior || v.travelPending || v.body == 0 || v.lockOwner != 0 || (v.lockWord & kLockWriterBits) != 0) {
			return;  // stays posted until the player stands on a planet and nobody changes it
		}
		void* const state = Read<void*>(g_land.planetState, 0);
		if (g_kind == Kind::Place) {
			g_body = v.body;
			std::copy(std::begin(v.pos), std::end(v.pos), std::begin(g_from));
			for (std::size_t i = g_next; i < g_next + g_batch && i < g_sites.size(); ++i) {
				if (g_sites[i].planet == v.body) {
					PlaceSite(state, g_sites[i]);
				}
			}
		} else {
			void* const tes = Read<void*>(g_siteRoute.tes, 0);
			if (!tes) {
				return;
			}
			std::copy(std::begin(v.pos), std::end(v.pos), std::begin(g_count.player));
			PlaceSite(state, g_count.site);
			Walk walk(g_count, Read<void*>(g_land.player, 0));
			g_siteRoute.forEachCell(tes, &walk, nullptr);
		}
		g_slot.store(Slot::Done, std::memory_order_release);
	}
}
