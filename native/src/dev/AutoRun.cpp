// Dev build only (LS_DEV_DENSITYTEST): the automated density test (Docs/PLAN-DENSITY-CHANCES.md 6.3, console-driven
// option; marth chose it on 2026-12-22, with one manual landing at the vanilla step to check equivalence).
//
// Route: the engine's console line executor 0x1EA1E10 (id 113576) with the console object [0x61E26B0] (id 938528), the
// same route marth Loot Fix's dev self-test drives (its Docs/PLAN-SELFTEST.md 3.2, OBSERVED working for coc, placeatme,
// kill). The executor only queues each statement; the main-loop pass runs the queue later in the same pass (range
// "the pass runs the console line queue"), so every action here is issued, then its effect is waited for at a later
// frame, bounded and logged. Called only from the gated frame job, on the engine main thread, as `(console, "%s", line)`.
//
// [Auto] keys of LivingStarfield-test.ini:
//   bEnabled=1
//   bBootstrap=1                 make sSave first: once the player stands in the world (started with `coc QASmoke`) save
//                                it, wait for its file, then load it. 0: sSave is a prepared save, loaded after the
//                                first load seen
//   sSave=<save name>            every step loads it; no planet of the test may have been visited in it
//   sOnce=<console line>         run once when the run starts (repeatable; e.g. tgm)
//   sSpot=<name>|<line>|<x> <y>  a spot: the travel line (e.g. cow <world> <cx> <cy>), then the start position
//                                (player.setpos x/y, game units); repeatable, in order (A, B, C, ...)
//   sSpot=<name>|land <PNDT form id, hex> <lon> <lat>|<x> <y>
//                                a landing (Landing.cpp, Docs/PLAN-LANDING.md): longitude and latitude in degrees,
//                                1 <= |lat| <= 89; x y is an offset from the arrival position (0 0: stay there). Any bad
//                                land spot turns the whole run off
//   bWalk=0                      0: after the settle, a second landing and a second measurement; 1: the walk instead
//   fFinalKm=20                  the second landing: so far from the spot, along its longitude, away from the equator. At
//                                least 14: the world origin must move (nearer, Land keeps the old one and the run fails)
//   iJumpWaitSeconds=20          how long to wait for new blocks, after the settle of each landing
//                                One `DT measure spot= where=<landing|final>` line each, after the site places; the
//                                final one is the one that counts
//   fLine=<dx> <dy>              the walk: added to x/y at every walk step (default 20 0). A land spot refuses a walk that
//                                starts or ends more than 3900 from the world origin (the playable border is at 3950)
//   iWalkStepMs=500  iSettleSeconds=10  iWalkSeconds=180
//   iLandDelaySeconds=5          how long the game must be idle before a landing is posted
//   sSavePrefix=LSDT_step        at the end of each step: save <prefix><k>
//   bVisit=0                     1: the site visits (off: their teleport is unreliable, many `player not there`)
//   iVisitSites=4                after the measurements of a land spot: the player is put at so many of the sites made at that
//                                landing, nearest to the arrival first (0: none). One `DT visit site=` line each
//   iVisitWaitSeconds=30         how long he is held above a site, at most, while its cells load
//   iVisitSeconds=6              how long he then stands on it before the line is written
// Nothing here presses keys or moves the camera, and nothing here calls the engine except through the console route and
// LandRead's reads: the landing is only posted (LandPost), as are the questions about sites (SiteCheck.cpp); seat T5
// calls the engine.
#include "DevInternal.h"
#include "Log.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace ls::dev
{
	namespace
	{
		struct Spot
		{
			std::string name, travel;
			double      x = 0, y = 0;
			bool          land = false;
			std::uint32_t planet = 0;  // PNDT form id
			double        lon = 0, lat = 0;
		};
		struct Config
		{
			bool                     enabled = false, bootstrap = false, badLand = false;
			std::string              save, savePrefix = "LSDT_step";
			std::vector<std::string> once;
			std::vector<Spot>        spots;
			double                   dx = 20, dy = 0;
			std::uint64_t            walkStepMs = 500, settleMs = 10000, walkMs = 180000, landDelayMs = 5000;
			bool                     walk = false, visit = false;
			double                   finalKm = 20;
			std::uint64_t            jumpWaitMs = 20000;
			std::uint64_t            visitSites = 4, visitWaitMs = 30000, visitMs = 6000;
		};
		Config g_cfg;

		enum class State : std::uint8_t
		{
			Boot,           // bBootstrap: waiting until the player stands in the world
			BootSave,       // `save <sSave>` is queued
			WaitFirstLoad,  // the coordinator loads any save (or the game's start-up command does)
			Loading,        // we asked for `load <save>`
			WaitReady,      // DT step ready
			Travel,         // the spot's travel line is queued; waiting for its loading screen to end
			LandWait,       // a land spot: waiting until the game is idle, then posting the landing
			LandCall,       // posted; seat T5 runs it after the console queue drain
			LandTravel,     // the game took the travel request; waiting for the arrival
			Settle,         // at the start position, standing
			Walk,
			VisitMap,   // the measurements are over; waiting until every site has its place
			VisitHold,  // above a site: held up by setpos z until the site's cells and refs are there
			VisitFall,  // let go; waiting until his height no longer changes
			VisitStay,  // standing there
			Saving,
			Done,
			Failed,
		};
		State         g_state = State::WaitFirstLoad;
		std::uint64_t g_since = 0;     // ms the state began
		std::uint64_t g_lastMs = 0;    // previous tick, for loading-screen gaps
		std::uint64_t g_lastStall = 0; // ms of the last gap over 1 s
		bool          g_sawStall = false;
		bool          g_awaiting = false;
		std::size_t   g_spot = 0;
		std::uint64_t g_nextWalk = 0;
		double        g_x = 0, g_y = 0;
		std::uint32_t g_walkSteps = 0;
		bool          g_onceDone = false;
		std::uint64_t g_idleSince = 0;  // Boot, LandWait: ms since when everything has been ready (0 = not ready)
		std::uint64_t g_nextNote = 0;   // Boot, LandWait: when the next waiting line is due
		std::string   g_savePath;       // BootSave: the file of sSave
		SaveFile      g_saveBefore;     // as it was before our `save` line
		SaveFile      g_saveNow;        // as last read
		std::uint64_t g_saveSteady = 0;  // ms since when g_saveNow is a new file that has not changed (0 = not yet)
		LandResult    g_landing;        // the call the current spot was reached with
		double        g_z0 = 0;         // the height at arrival

		// The measurements of the current spot.
		std::uint64_t g_blocks = 0;       // T1 calls as last seen
		std::uint64_t g_blockMs = 0;      // when that count last changed
		std::uint64_t g_blockBase = 0;    // at the spot's start, then at the second landing
		bool          g_second = false;   // the current landing is the second one of the spot
		bool          g_there = true;     // the player arrived where Land said
		double        g_lon = 0, g_lat = 0;  // of the current landing

		// The visits of the current spot.
		std::vector<Site> g_visits;
		std::size_t       g_visit = 0;
		double            g_ax = 0, g_ay = 0;       // where the player arrived at the spot
		double            g_hold = 0, g_drop = 0;   // the height he is held at, and let go from
		std::uint64_t     g_nextHold = 0, g_nextCount = 0;
		bool              g_countPosted = false, g_haveCount = false, g_steady = false;
		SiteCount         g_seen;                   // the last count
		double            g_steadyZ = 0;
		std::uint64_t     g_steadySince = 0;
		const char*       g_fall = "";              // how the fall ended

		constexpr double kHoldAbove = 100;       // the terrain, as far as it is known from afar
		constexpr double kHoldBlind = 1500;      // the player's height, when it is not known
		constexpr double kDropAbove = 30;        // the terrain, once the site's cells are there
		constexpr double kFellBelow = 200;       // the terrain: he has no ground under him
		constexpr double kUnderground = 5;       // below the terrain

		constexpr std::uint64_t kSaveSteadyMs = 5000;    // the save file unchanged for this long: written
		constexpr std::uint64_t kSaveLimitMs = 120000;

		constexpr std::uint64_t kBlockQuietMs = 3000;  // no new block for this long: the landing's blocks are logged
		constexpr std::uint64_t kThereLimitMs = 60000;  // the second landing: not at out.pos for this long: there=0
		constexpr double        kMinFinalKm = 14;       // over 9.6 km (half a tile) on one grid axis at least

		constexpr double kWalkLimit = 3900;    // 50 inside the playable border around the world origin
		constexpr double kArriveWithin = 300;  // of the position Land returned
		constexpr double kFollowWithin = 150;  // of the commanded position at the end of a walk
		constexpr double kFallLimit = 2000;    // below the arrival height at the end of a walk

		std::uint64_t Pending()
		{
			constexpr std::uint64_t kMask = 0x7FFFFFFFFFFFFFFFull;  // published minus run, modulo 2^63 (0x185F780's test)
			if (!g_console.queued || !g_console.done) {
				return 0;  // no route (AutoTick fails the run first)
			}
			return ((*g_console.queued & kMask) - (*g_console.done & kMask)) & kMask;
		}

		bool Console(const char* line, bool quiet = false)
		{
			if (!g_console.execute) {
				log::Line("DT auto cmd refused (no console route: a dev check failed): %s", line);
				return false;
			}
			if (!g_console.console || !*g_console.console) {
				log::Line("DT auto cmd refused (no console object yet): %s", line);
				return false;
			}
			if (!quiet) {
				log::Line("DT auto cmd %s", line);
			}
			g_console.execute(*g_console.console, "%s", line);  // the line is never the format
			return true;
		}

		void Enter(State s, std::uint64_t ms, const char* what)
		{
			g_state = s;
			g_since = ms;
			log::Line("DT auto state=%s", what);
		}

		void Fail(std::uint64_t ms, const char* format, ...)
		{
			char    text[700];
			va_list args;
			va_start(args, format);
			std::vsnprintf(text, sizeof(text), format, args);
			va_end(args);
			log::Line("DT auto FAILED: %s", text);
			Enter(State::Failed, ms, "failed");
		}

		struct ViewText
		{
			explicit ViewText(const LandView& v)
			{
				std::snprintf(text, sizeof(text), "have=%d body=%u in.world=%d exterior=%d travel=%d lock=%u/%08X pcm=%u/%u pending=%llu origin=%s pos=%.1f %.1f %.1f",
					v.have, v.body, v.inWorld, v.exterior, v.travelPending, v.lockOwner, v.lockWord, v.pcmQueued, v.pcmWaiting,
					static_cast<unsigned long long>(Pending()), OriginText(v.origin).text, v.pos[0], v.pos[1], v.pos[2]);
			}
			char text[320];
		};

		// The game is idle enough for a landing: nobody writes the planet state, no travel, no planet content work.
		bool LandIdle(const LandView& v)
		{
			return v.have && v.inWorld && !v.travelPending && v.lockOwner == 0 && (v.lockWord & kLockWriterBits) == 0 && v.pcmQueued == 0 &&
			       v.pcmWaiting == 0 && Pending() == 0;
		}

		// True once `ready` has held without a break for holdMs. A frame gap over 1 s in the last quietMs is a break.
		bool Held(bool ready, std::uint64_t ms, std::uint64_t quietMs, std::uint64_t holdMs)
		{
			if (!ready || (g_lastStall && ms - g_lastStall < quietMs)) {
				g_idleSince = 0;
				return false;
			}
			if (g_idleSince == 0) {
				g_idleSince = ms;
			}
			return ms - g_idleSince >= holdMs;
		}

		// A loading screen came and the frames have run 10 s without another, or 20 s passed with none.
		bool ScreenOver(std::uint64_t ms, std::uint64_t in) { return g_sawStall ? ms - g_lastStall >= 10000 : in >= 20000; }

		// `land <PNDT form id, hex> <lon> <lat>` (degrees); false: not a landing this run can make.
		bool ParseLand(Spot& s)
		{
			int consumed = 0;
			if (sscanf_s(s.travel.c_str(), "land %x %lf %lf %n", &s.planet, &s.lon, &s.lat, &consumed) != 3 ||
				static_cast<std::size_t>(consumed) != s.travel.size()) {
				return false;
			}
			s.land = true;
			return s.planet != 0 && std::isfinite(s.lon) && std::isfinite(s.lat) && std::isfinite(s.x) && std::isfinite(s.y) && std::fabs(s.lat) >= 1 &&
			       std::fabs(s.lat) <= 89 && std::fabs(s.lon) <= 360;
		}

		std::string Trim(const std::string& v)
		{
			const auto a = v.find_first_not_of(" \t");
			const auto b = v.find_last_not_of(" \t\r");
			return a == std::string::npos ? std::string() : v.substr(a, b - a + 1);
		}

		std::string Value(const std::string& line)
		{
			const auto at = line.find('=');
			return at == std::string::npos ? std::string() : Trim(line.substr(at + 1));
		}

		void StartSpot(std::uint64_t ms)
		{
			const Spot& s = g_cfg.spots[g_spot];
			log::Line("DT auto spot=%s", s.name.c_str());
			g_sawStall = false;
			SiteForget();  // from here a new site belongs to this spot
			g_blockBase = g_blockCalls.load(std::memory_order_relaxed);
			g_second = false;
			g_there = true;
			g_lon = s.lon;
			g_lat = s.lat;
			if (s.land) {
				g_idleSince = 0;
				g_nextNote = ms;
				Enter(State::LandWait, ms, "land wait");
				return;
			}
			Console(s.travel.c_str());
			Enter(State::Travel, ms, "travel");
		}

		void Place()
		{
			char line[96];
			std::snprintf(line, sizeof(line), "player.setpos x %.1f", g_x);
			Console(line);
			std::snprintf(line, sizeof(line), "player.setpos y %.1f", g_y);
			Console(line);
		}

		void TickBoot(std::uint64_t ms)
		{
			const LandView v = LandRead();
			if (ms >= g_nextNote) {
				g_nextNote = ms + 10000;
				log::Line("DT auto boot in.world=%d pending=%llu", v.inWorld, static_cast<unsigned long long>(Pending()));
			}
			if (Held(v.have && v.inWorld && Pending() == 0 && g_console.console && *g_console.console, ms, 1, 10000) &&
				Console(("save " + g_cfg.save).c_str())) {
				// The line runs in this pass's queue drain, after this frame job: the file is still the old one, if any.
				g_savePath = SaveFilePath(g_cfg.save);
				g_saveBefore = ReadSaveFile(g_savePath);
				g_saveNow = {};
				g_saveSteady = 0;
				g_nextNote = ms;
				Enter(State::BootSave, ms, "boot save");
			}
		}

		// The save is loaded only once its file is new (another write time or size than before the line) and no longer changing.
		void TickBootSave(std::uint64_t ms, std::uint64_t in)
		{
			if (ms >= g_nextNote) {
				g_nextNote = ms + 500;
				const SaveFile f = ReadSaveFile(g_savePath);
				if (!f.have || f == g_saveBefore) {
					g_saveSteady = 0;
				} else if (g_saveSteady == 0 || !(f == g_saveNow)) {
					g_saveSteady = ms;
				}
				g_saveNow = f;
			}
			const bool written = g_saveSteady != 0 && ms - g_saveSteady >= kSaveSteadyMs;
			if (in >= 20000 && written && Pending() == 0) {
				log::Line("DT auto boot saved size=%llu after %llu ms: %s", static_cast<unsigned long long>(g_saveNow.size), static_cast<unsigned long long>(in),
					g_savePath.c_str());
				if (Console(("load " + g_cfg.save).c_str())) {
					g_awaiting = true;
					Enter(State::Loading, ms, "loading (bootstrap)");
				}
			} else if (in > kSaveLimitMs) {
				Fail(ms, "the bootstrap save was not written in %llu s: have=%d new=%d size=%llu size.before=%llu pending=%llu path=%s",
					static_cast<unsigned long long>(kSaveLimitMs / 1000), g_saveNow.have, !(g_saveNow == g_saveBefore), static_cast<unsigned long long>(g_saveNow.size),
					static_cast<unsigned long long>(g_saveBefore.size), static_cast<unsigned long long>(Pending()), g_savePath.empty() ? "(unknown)" : g_savePath.c_str());
			}
		}

		void TickLandWait(std::uint64_t ms, std::uint64_t in)
		{
			const Spot&    s = g_cfg.spots[g_spot];
			const LandView v = LandRead();
			if (ms >= g_nextNote) {
				g_nextNote = ms + 10000;
				log::Line("DT auto land wait spot=%s planet=%08X lon=%g lat=%g %s", s.name.c_str(), s.planet, g_lon, g_lat, ViewText(v).text);
			}
			if (Held(LandIdle(v), ms, 5000, g_cfg.landDelayMs)) {
				if (!LandPost(s.name.c_str(), s.planet, g_lon, g_lat)) {
					Fail(ms, "land spot %s could not be posted (no landing route, or one is still posted) %s", s.name.c_str(), ViewText(v).text);
					return;
				}
				log::Line("DT auto land post spot=%s", s.name.c_str());
				Enter(State::LandCall, ms, "land call");
			} else if (in > 120000) {
				Fail(ms, "land spot %s not posted in 120 s, the game was never idle for %llu s: %s", s.name.c_str(),
					static_cast<unsigned long long>(g_cfg.landDelayMs / 1000), ViewText(v).text);
			}
		}

		void TickLandCall(std::uint64_t ms, std::uint64_t in)
		{
			const Spot& s = g_cfg.spots[g_spot];
			if (!LandTake(g_landing)) {
				if (in > 60000) {
					LandCancel();
					Fail(ms, "land spot %s: the console drain seat did not run the call in 60 s: tries=%u off.main=%u %s", s.name.c_str(), g_landing.tries,
						g_landing.offMain, ViewText(LandRead()).text);
				}
				return;
			}
			if (!g_landing.ok) {
				Fail(ms, "land %s spot=%s planet=%08X body=%u cell=%08X marker=%d travel=%d origin.before=%s origin=%s %s", g_landing.reason, s.name.c_str(), s.planet,
					g_landing.body, g_landing.out.cell, g_landing.out.marker ? 1 : 0, g_landing.travelAfter, OriginText(g_landing.originBefore).text,
					OriginText(g_landing.originAfter).text, ViewText(LandRead()).text);
				return;
			}
			// The call itself blocked the main thread: that part of the frame gap is no loading screen. But the player update
			// of the next pass comes before this frame job, so the loading screen may have run in the same gap already: then
			// more than 1 s went by since the call returned.
			g_sawStall = ms - g_landing.endedMs > 1000;  // g_lastStall is this gap's either way
			Enter(State::LandTravel, ms, "land travel");
		}

		// The player stands at the landing: the walk or the measurements start here, if all of it stays inside the playable area.
		void Arrived(const LandView& v, std::uint64_t ms)
		{
			const Spot&  s = g_cfg.spots[g_spot];
			// The most steps the walk can take: the first at once, then one every walkStepMs while less than walkMs have
			// passed, so walkMs / walkStepMs rounded up.
			const double steps = static_cast<double>(g_cfg.walkMs / g_cfg.walkStepMs + (g_cfg.walkMs % g_cfg.walkStepMs != 0));
			const double sx = v.pos[0] + s.x, sy = v.pos[1] + s.y;
			const double ex = sx + (g_cfg.walk ? steps * g_cfg.dx : 0), ey = sy + (g_cfg.walk ? steps * g_cfg.dy : 0);
			for (const double c : { sx, sy, ex, ey }) {
				if (!(std::fabs(c) <= kWalkLimit)) {
					Fail(ms, "land spot %s: the walk would leave the playable area: start %.1f %.1f, end %.1f %.1f, limit %.0f", s.name.c_str(), sx, sy, ex, ey,
						kWalkLimit);
					return;
				}
			}
			g_x = sx;
			g_y = sy;
			g_z0 = v.pos[2];
			g_ax = v.pos[0];
			g_ay = v.pos[1];
			if (s.x != 0 || s.y != 0) {
				Place();
			}
			Enter(State::Settle, ms, "settle");
		}

		void TickLandTravel(std::uint64_t ms, std::uint64_t in)
		{
			const Spot&    s = g_cfg.spots[g_spot];
			const LandView v = LandRead();
			const double   dx = static_cast<double>(v.pos[0]) - g_landing.out.pos[0], dy = static_cast<double>(v.pos[1]) - g_landing.out.pos[1];
			// Our request always carries out.pos (0x17DF01D): the other branch (0x17DEFBC, the position of a ref) is taken only
			// for Land's marker handle argument, and we pass 0. A marker the game made (out.marker: a home ship, or the overlay
			// branch) is put in the request as a handle of its own; what the arrival does with it is not proven, so then the
			// distance is only logged.
			const bool there = g_landing.out.marker || (std::fabs(dx) <= kArriveWithin && std::fabs(dy) <= kArriveWithin);
			if (v.have && !v.travelPending && v.inWorld && v.exterior && v.body == g_landing.body && v.origin == g_landing.originAfter && there &&
				Pending() == 0 && ScreenOver(ms, in)) {
				log::Line("DT auto arrived spot=%s land=1 body=%u exterior=%d origin=%s pos=%.1f %.1f %.1f from.out=%.1f %.1f loading.screen=%d after %llu ms",
					s.name.c_str(), v.body, v.exterior, OriginText(v.origin).text, v.pos[0], v.pos[1], v.pos[2], dx, dy, g_sawStall ? 1 : 0,
					static_cast<unsigned long long>(in));
				Arrived(v, ms);
			} else if (g_second && in >= kThereLimitMs && !there && v.have && !v.travelPending && v.inWorld && v.exterior && Pending() == 0) {
				log::Line("DT auto arrived spot=%s land=1 not at out.pos: from.out=%.1f %.1f after %llu ms", s.name.c_str(), dx, dy, static_cast<unsigned long long>(in));
				g_there = false;
				Arrived(v, ms);
			} else if (in > 300000) {
				Fail(ms, "land spot %s: no arrival in 300 s: out.pos=%.1f %.1f %.1f from.out=%.1f %.1f want body=%u origin=%s, loading.screen=%d %s", s.name.c_str(),
					g_landing.out.pos[0], g_landing.out.pos[1], g_landing.out.pos[2], dx, dy, g_landing.body, OriginText(g_landing.originAfter).text,
					g_sawStall ? 1 : 0, ViewText(v).text);
			}
		}

		void NoteWalk(const LandView& v)
		{
			log::Line("DT auto walk pos spot=%s step=%u want=%.1f %.1f real=%.1f %.1f %.1f", g_cfg.spots[g_spot].name.c_str(), g_walkSteps, g_x, g_y, v.pos[0],
				v.pos[1], v.pos[2]);
		}

		// The end of a land spot's walk: false when the player did not follow setpos, or fell out of the world (setpos x|y
		// leaves z alone, plan 4.6).
		bool WalkedWell(std::uint64_t ms)
		{
			const LandView v = LandRead();
			NoteWalk(v);
			const char* const name = g_cfg.spots[g_spot].name.c_str();
			if (!v.have || !v.inWorld) {
				Fail(ms, "land spot %s: the player is not in the world at the end of the walk: %s", name, ViewText(v).text);
				return false;
			}
			if (!(std::fabs(v.pos[0] - g_x) <= kFollowWithin && std::fabs(v.pos[1] - g_y) <= kFollowWithin)) {
				Fail(ms, "land spot %s: the player did not follow the walk: steps=%u want=%.1f %.1f real=%.1f %.1f %.1f limit %.0f", name, g_walkSteps, g_x, g_y,
					v.pos[0], v.pos[1], v.pos[2], kFollowWithin);
				return false;
			}
			if (!(v.pos[2] >= g_z0 - kFallLimit)) {
				Fail(ms, "land spot %s: the player fell out of the world: z=%.1f z.start=%.1f limit %.0f below, real=%.1f %.1f", name, v.pos[2], g_z0, kFallLimit,
					v.pos[0], v.pos[1]);
				return false;
			}
			log::Line("DT auto walked spot=%s steps=%u to x=%.1f y=%.1f real=%.1f %.1f %.1f z.start=%.1f", name, g_walkSteps, g_x, g_y, v.pos[0], v.pos[1], v.pos[2],
				g_z0);
			return true;
		}

		// The spot is done: the next one, or the end of the step.
		void NextSpot(std::uint64_t ms, std::uint32_t step)
		{
			if (++g_spot < g_cfg.spots.size()) {
				StartSpot(ms);
				return;
			}
			char line[96];
			std::snprintf(line, sizeof(line), "save %s%u", g_cfg.savePrefix.c_str(), step);
			Console(line);
			Enter(State::Saving, ms, "saving");
		}

		void SetZ(double z, bool quiet)
		{
			char line[96];
			std::snprintf(line, sizeof(line), "player.setpos z %.1f", z);
			Console(line, quiet);
		}

		// The landing's (or the move's) blocks are logged: at least one since the base, and none for a while.
		bool BlocksIn(std::uint64_t ms) { return g_blocks != g_blockBase && ms - g_blockMs >= kBlockQuietMs; }

		// What stands around the player now. The DT sitepos lines before this one are its sites.
		void NoteMeasure(std::uint64_t ms, bool final, bool timeout)
		{
			const LandView v = LandRead();
			const bool     there = g_there && v.have && v.inWorld && std::fabs(v.pos[0] - g_x) <= kFollowWithin && std::fabs(v.pos[1] - g_y) <= kFollowWithin;
			log::Line("DT measure spot=%s where=%s secondary=%d blocks=%llu sites=%zu placed=%d timeout=%d there=%d pos=%.1f %.1f %.1f want=%.1f %.1f "
			          "after %llu ms",
				g_cfg.spots[g_spot].name.c_str(), final ? "final" : "landing", final ? 0 : 1, static_cast<unsigned long long>(g_blocks - g_blockBase),
				Sites().size(), SitesPending() ? 0 : 1, timeout ? 1 : 0, there ? 1 : 0, v.pos[0], v.pos[1], v.pos[2], g_x, g_y,
				static_cast<unsigned long long>(ms - g_since));
		}

		// Where a point is on its hemisphere's tile square, in metres: the game's own projection (0x23321F0, 0x96ECB0; a port
		// that predicted the arrivals of Docs/PLAN-LANDING.md 4.7). A hemisphere is 256 tiles of 19.2 km a side.
		void GridPos(double lonDeg, double latDeg, double& u, double& v)
		{
			constexpr double kRadians = 3.14159265358979323846 / 180.0;
			constexpr double kSide = 256 * 19200.0;
			const double     c = std::cos(latDeg * kRadians);
			double           x = std::cos(lonDeg * kRadians) * c;
			const double     y = std::sin(lonDeg * kRadians) * c, z = std::sin(latDeg * kRadians);
			x = z < 0 ? -x : x;
			const double a = x / (std::fabs(z) + 1), b = y / (std::fabs(z) + 1);
			const auto   root = [](double t) { return std::fabs(t) < 1e-7 ? 0.0 : std::sqrt(t); };
			const double k = 2 * std::sqrt(2.0), p = 2 + a * a - b * b, q = 2 - a * a + b * b;
			u = ((root(p + a * k) - root(p - a * k)) * 0.25 + 0.5) * kSide;
			v = ((root(q + b * k) - root(q - b * k)) * 0.25 + 0.5) * kSide;
		}

		// The spot's second landing: fFinalKm along its longitude, away from the equator (toward it near the pole).
		void SecondLanding(std::uint64_t ms)
		{
			const Spot& s = g_cfg.spots[g_spot];
			double      u0 = 0, v0 = 0, u = 0, v = 0, lat = s.lat, km = 0;
			GridPos(s.lon, s.lat, u0, v0);
			double step = std::copysign(0.01, s.lat);
			while (km < g_cfg.finalKm) {
				lat += step;
				if (std::fabs(lat) > 89) {
					lat = s.lat;
					step = -step;
					continue;
				}
				if (lat * s.lat <= 0) {
					Fail(ms, "land spot %s: no point %.1f km away on its longitude", s.name.c_str(), g_cfg.finalKm);
					return;
				}
				GridPos(s.lon, lat, u, v);
				km = std::hypot(u - u0, v - v0) / 1000;
			}
			log::Line("DT auto jump spot=%s lon=%g lat=%g km=%.1f", s.name.c_str(), s.lon, lat, km);
			g_lat = lat;
			g_second = true;
			g_sawStall = false;
			SiteForget();  // the final reading is the second landing's alone
			g_blockBase = g_blocks;
			g_idleSince = 0;
			g_nextNote = ms;
			Enter(State::LandWait, ms, "land wait");
		}

		// Both readings of the spot are in: the visits, or the next spot.
		void Measured(std::uint64_t ms, std::uint32_t step)
		{
			if (g_cfg.spots[g_spot].land && g_cfg.visit && g_cfg.visitSites != 0 && SiteReady()) {
				Enter(State::VisitMap, ms, "visit map");
			} else {
				NextSpot(ms, step);
			}
		}

		void StartVisit(std::uint64_t ms)
		{
			const Site&    s = g_visits[g_visit];
			const LandView v = LandRead();
			g_seen = {};
			g_seen.site = s;
			g_haveCount = g_steady = false;
			g_fall = "";
			g_hold = s.groundKnown ? s.ground + kHoldAbove : std::max<double>(v.pos[2], 0) + kHoldBlind;
			g_x = s.x;
			g_y = s.y;
			log::Line("DT visit start %zu/%zu site=%08X src=%08X x=%.0f y=%.0f hold.z=%.1f ground.known=%d", g_visit + 1, g_visits.size(), s.id, s.src, g_x, g_y,
				g_hold, s.groundKnown ? 1 : 0);
			SetZ(g_hold, false);  // up first: x and y then put him above the ground of the site, not in it
			Place();
			g_nextHold = ms + 250;
			g_nextCount = ms + 2000;
			Enter(State::VisitHold, ms, "visit hold");
		}

		void TickVisitMap(std::uint64_t ms, std::uint64_t in, std::uint32_t step)
		{
			if (SitesPending() && in < 30000) {
				return;
			}
			const auto& all = Sites();
			g_visits.clear();
			// Without one of the game's checks nobody walks at a wrong place: only placed sites inside the playable area.
			std::copy_if(all.begin(), all.end(), std::back_inserter(g_visits),
				[](const Site& s) { return s.placed && std::fabs(s.x) <= kWalkLimit && std::fabs(s.y) <= kWalkLimit; });
			const std::size_t placed = g_visits.size();
			std::stable_sort(g_visits.begin(), g_visits.end(),
				[](const Site& a, const Site& b) { return std::hypot(a.x - g_ax, a.y - g_ay) < std::hypot(b.x - g_ax, b.y - g_ay); });
			g_visits.resize(static_cast<std::size_t>(std::min<std::uint64_t>(placed, g_cfg.visitSites)));
			log::Line("DT visit list spot=%s sites=%zu inside=%zu visits=%zu nearest.m=%.0f", g_cfg.spots[g_spot].name.c_str(), all.size(), placed, g_visits.size(),
				g_visits.empty() ? -1.0 : std::hypot(g_visits[0].x - g_ax, g_visits[0].y - g_ay));
			g_visit = 0;
			g_countPosted = false;
			if (g_visits.empty()) {
				NextSpot(ms, step);
			} else {
				StartVisit(ms);
			}
		}

		// One count at a time. True when a new one has come in.
		bool Count(std::uint64_t ms, bool post)
		{
			if (g_countPosted && SiteCountTake(g_seen)) {
				g_countPosted = false;
				g_haveCount = true;
				return true;
			}
			if (post && !g_countPosted) {
				g_countPosted = SiteCountPost(g_visits[g_visit], ms);
			}
			return false;
		}

		void TickVisitHold(std::uint64_t ms, std::uint64_t in)
		{
			const std::uint32_t before = g_seen.loaded;
			const bool          had = g_haveCount;
			if (Count(ms, ms >= g_nextCount)) {
				g_nextCount = ms + 1000;
				g_steady = had && g_seen.siteCells != 0 && g_seen.loaded != 0 && g_seen.loaded == before;
				if (g_seen.site.groundKnown) {
					g_hold = std::max<double>(g_hold, g_seen.site.ground + kHoldAbove);
				}
			}
			const LandView v = LandRead();
			if ((in >= 5000 && g_steady && v.pcmQueued == 0 && v.pcmWaiting == 0) || in >= g_cfg.visitWaitMs) {
				g_drop = g_seen.site.groundKnown ? g_seen.site.ground + kDropAbove : g_hold;
				log::Line("DT visit let go site=%08X after %llu ms from z=%.1f cells=%u site.cells=%u loaded=%u pcm=%u/%u", g_visits[g_visit].id,
					static_cast<unsigned long long>(in), g_drop, g_seen.cells, g_seen.siteCells, g_seen.loaded, v.pcmQueued, v.pcmWaiting);
				SetZ(g_drop, false);
				g_steadySince = ms;
				g_steadyZ = g_drop;
				Enter(State::VisitFall, ms, "visit fall");
			} else if (ms >= g_nextHold && Pending() == 0) {
				SetZ(g_hold, true);
				g_nextHold = ms + 250;
			}
		}

		void TickVisitFall(std::uint64_t ms, std::uint64_t in)
		{
			const LandView v = LandRead();
			if (std::fabs(v.pos[2] - g_steadyZ) > 0.5) {
				g_steadyZ = v.pos[2];
				g_steadySince = ms;
			}
			if (in >= 3000 && ms - g_steadySince >= 2000) {
				g_fall = "settled";
			} else if (v.pos[2] < (g_seen.site.groundKnown ? g_seen.site.ground - kFellBelow : g_drop - kFallLimit)) {
				g_fall = "fell";
			} else if (in >= 40000) {
				g_fall = "moving";
			} else {
				return;
			}
			g_haveCount = false;
			Enter(State::VisitStay, ms, "visit stay");
		}

		const char* Verdict(const LandView& v)
		{
			if (!v.have || !v.inWorld || !v.exterior) {
				return "not in the world";
			}
			if (std::fabs(v.pos[0] - g_x) > kFollowWithin || std::fabs(v.pos[1] - g_y) > kFollowWithin) {
				return "player not there";
			}
			if (!g_haveCount) {
				return "not counted";
			}
			if (g_seen.siteCells == 0) {
				return "no cells";
			}
			if (g_seen.loaded == 0) {
				return "not loaded";
			}
			const bool ground = g_seen.site.groundKnown;
			// The heights are comparable only where the refs' positions are seen to be in the player's frame (near).
			if (ground && g_seen.near_ != 0 && g_seen.zMax < g_seen.site.ground - kUnderground) {
				return "underground";
			}
			if (std::strcmp(g_fall, "settled") != 0) {
				return "no footing";
			}
			if (ground && v.pos[2] < g_seen.site.ground - kUnderground) {
				return "player underground";
			}
			return "seen";
		}

		void TickVisitStay(std::uint64_t ms, std::uint64_t in, std::uint32_t step)
		{
			// A count posted before the fall is dropped; the one of the line is made after he has stood there for a while.
			const bool due = in >= g_cfg.visitMs;
			if (Count(ms, due) && !due) {
				g_haveCount = false;
			}
			if (!(due && g_haveCount) && in < g_cfg.visitMs + 15000) {
				return;
			}
			const Site&    s = g_visits[g_visit];
			const LandView v = LandRead();
			char           ground[24] = "-";
			if (g_seen.site.groundKnown) {
				std::snprintf(ground, sizeof(ground), "%.1f", g_seen.site.ground);
			}
			log::Line("DT visit site=%08X dist.m=%.0f z=%.1f loaded=%u verdict=%s | src=%08X spot=%s ground.z=%s fall=%s refs=%u near=%u refs.z=%.1f..%.1f cells=%u "
			          "site.cells=%u own.world=%u player.in.site=%d pos=%.1f %.1f want=%.0f %.0f",
				s.id, std::hypot(s.x - g_ax, s.y - g_ay), v.pos[2], g_seen.loaded, Verdict(v), s.src, g_cfg.spots[g_spot].name.c_str(), ground, g_fall, g_seen.refs,
				g_seen.near_, g_seen.zMin, g_seen.zMax, g_seen.cells, g_seen.siteCells, g_seen.ownWorld, g_seen.playerInSite ? 1 : 0, v.pos[0], v.pos[1], g_x, g_y);
			if (g_countPosted) {  // never run: the next visit's counts must not be this site's
				SiteCancel();
				g_countPosted = false;
			}
			if (++g_visit < g_visits.size()) {
				StartVisit(ms);
			} else {
				NextSpot(ms, step);
			}
		}
	}

	bool AutoStanding() { return g_state >= State::Settle && g_state <= State::VisitStay; }

	bool          ConsoleLine(const char* line, bool quiet) { return Console(line, quiet); }
	std::uint64_t ConsolePending() { return Pending(); }
	bool          LandCanStart(const LandView& v) { return LandIdle(v); }

	bool AutoEnabled() { return g_cfg.enabled; }
	bool AutoAwaitingLoad() { return g_awaiting; }

	void AutoReadIni(const char* text, std::size_t size)
	{
		g_cfg = {};
		std::string all(text, size);
		std::size_t at = 0;
		bool        inAuto = false;
		while (at < all.size()) {
			std::size_t end = all.find('\n', at);
			if (end == std::string::npos) {
				end = all.size();
			}
			std::string line = all.substr(at, end - at);
			at = end + 1;
			while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
				line.pop_back();
			}
			if (line.empty() || line[0] == ';' || line[0] == '#') {
				continue;
			}
			if (line[0] == '[') {
				inAuto = line == "[Auto]";
				continue;
			}
			if (!inAuto) {
				continue;
			}
			const std::string v = Value(line);
			if (line.rfind("bEnabled", 0) == 0) {
				g_cfg.enabled = v == "1";
			} else if (line.rfind("sSavePrefix", 0) == 0) {
				g_cfg.savePrefix = v;
			} else if (line.rfind("sSave", 0) == 0) {
				g_cfg.save = v;
			} else if (line.rfind("sOnce", 0) == 0) {
				g_cfg.once.push_back(v);
			} else if (line.rfind("sSpot", 0) == 0) {
				const auto a = v.find('|'), b = v.rfind('|');
				Spot s;
				if (a != std::string::npos && b != a && sscanf_s(v.c_str() + b + 1, "%lf %lf", &s.x, &s.y) == 2) {
					s.name = v.substr(0, a);
					s.travel = Trim(v.substr(a + 1, b - a - 1));
					if (s.travel.rfind("land", 0) == 0 && !ParseLand(s)) {
						g_cfg.badLand = true;
						log::Line("DT auto ini land spot refused (want name|land <PNDT form id, hex> <lon> <lat>|x y, 1 <= |lat| <= 89, -360 <= lon <= 360): %s",
							v.c_str());
					}
					g_cfg.spots.push_back(s);
				} else {
					g_cfg.badLand |= a != std::string::npos && Trim(v.substr(a + 1)).rfind("land", 0) == 0;  // a run must not go on without one of its landings
					log::Line("DT auto ini spot refused (want name|console line|x y): %s", v.c_str());
				}
			} else if (line.rfind("bBootstrap", 0) == 0) {
				g_cfg.bootstrap = v == "1";
			} else if (line.rfind("iLandDelaySeconds", 0) == 0) {
				g_cfg.landDelayMs = std::strtoull(v.c_str(), nullptr, 10) * 1000;
			} else if (line.rfind("bWalk", 0) == 0) {
				g_cfg.walk = v == "1";
			} else if (line.rfind("bVisit", 0) == 0) {
				g_cfg.visit = v == "1";
			} else if (line.rfind("fFinalKm", 0) == 0) {
				const double km = std::strtod(v.c_str(), nullptr);
				g_cfg.finalKm = km >= kMinFinalKm ? km : kMinFinalKm;
			} else if (line.rfind("iJumpWaitSeconds", 0) == 0) {
				g_cfg.jumpWaitMs = std::strtoull(v.c_str(), nullptr, 10) * 1000;
			} else if (line.rfind("fLine", 0) == 0) {
				sscanf_s(v.c_str(), "%lf %lf", &g_cfg.dx, &g_cfg.dy);
			} else if (line.rfind("iVisitSites", 0) == 0) {
				g_cfg.visitSites = std::strtoull(v.c_str(), nullptr, 10);
			} else if (line.rfind("iVisitWaitSeconds", 0) == 0) {
				g_cfg.visitWaitMs = std::strtoull(v.c_str(), nullptr, 10) * 1000;
			} else if (line.rfind("iVisitSeconds", 0) == 0) {
				g_cfg.visitMs = std::strtoull(v.c_str(), nullptr, 10) * 1000;
			} else if (line.rfind("iWalkStepMs", 0) == 0) {
				g_cfg.walkStepMs = std::strtoull(v.c_str(), nullptr, 10);
			} else if (line.rfind("iSettleSeconds", 0) == 0) {
				g_cfg.settleMs = std::strtoull(v.c_str(), nullptr, 10) * 1000;
			} else if (line.rfind("iWalkSeconds", 0) == 0) {
				g_cfg.walkMs = std::strtoull(v.c_str(), nullptr, 10) * 1000;
			}
		}
		if (g_cfg.enabled && (g_cfg.save.empty() || g_cfg.spots.empty() || g_cfg.walkStepMs == 0 || g_cfg.save.find_first_of("%;\"") != std::string::npos)) {
			log::Line("DT auto off: [Auto] needs sSave (no %%, ; or \") and at least one sSpot");
			g_cfg.enabled = false;
		}
		if (g_cfg.enabled && g_cfg.badLand) {
			log::Line("DT auto off: a land spot was refused (see the line above)");
			g_cfg.enabled = false;
		}
		g_state = g_cfg.enabled && g_cfg.bootstrap ? State::Boot : State::WaitFirstLoad;
		if (g_cfg.enabled) {
			log::Line("DT auto on: save=%s spots=%zu bootstrap=%d line=%.1f,%.1f every %llu ms, settle %llu s, walk %llu s, visits %llu", g_cfg.save.c_str(), g_cfg.spots.size(),
				g_cfg.bootstrap ? 1 : 0, g_cfg.dx, g_cfg.dy, static_cast<unsigned long long>(g_cfg.walkStepMs), static_cast<unsigned long long>(g_cfg.settleMs / 1000),
				static_cast<unsigned long long>(g_cfg.walkMs / 1000), static_cast<unsigned long long>(g_cfg.visit ? g_cfg.visitSites : 0));
			log::Line("DT auto mode walk=%d final.km=%.1f jump.wait %llu s", g_cfg.walk ? 1 : 0, g_cfg.finalKm,
				static_cast<unsigned long long>(g_cfg.jumpWaitMs / 1000));
		}
	}

	void AutoOnLoaded(std::uint64_t ms)
	{
		if (g_state == State::WaitFirstLoad) {
			// Any first load: from here every step starts from the prepared save, loaded by us.
			std::string line = "load " + g_cfg.save;
			if (Console(line.c_str())) {
				g_awaiting = true;
				Enter(State::Loading, ms, "loading (first)");
			}
			return;
		}
		if (g_awaiting) {
			g_awaiting = false;
			Enter(State::WaitReady, ms, "wait step ready");
		}
	}

	void AutoTick(std::uint64_t ms, bool stepReady, std::uint32_t step, std::uint32_t steps)
	{
		if (LandRunning()) {
			return;  // never inside the call (the frame gate already stops a nested frame job)
		}
		if (g_lastMs && ms - g_lastMs > 1000) {
			g_lastStall = ms;
			g_sawStall = true;
		}
		g_lastMs = ms;
		if (!g_console.execute && g_state != State::Done && g_state != State::Failed) {
			log::Line("DT auto FAILED: no console route (a dev check failed at load or data load): the automated run does not start; landing route=%d",
				LandReady() ? 1 : 0);
			Enter(State::Failed, ms, "failed");
			return;
		}
		if (const std::uint64_t blocks = g_blockCalls.load(std::memory_order_relaxed); blocks != g_blocks) {
			g_blocks = blocks;
			g_blockMs = ms;
		}
		const std::uint64_t in = ms - g_since;
		switch (g_state) {
		case State::Boot:
			TickBoot(ms);
			return;
		case State::BootSave:
			TickBootSave(ms, in);
			return;
		case State::LandWait:
			TickLandWait(ms, in);
			return;
		case State::LandCall:
			TickLandCall(ms, in);
			return;
		case State::LandTravel:
			TickLandTravel(ms, in);
			return;
		case State::WaitFirstLoad:
		case State::Done:
		case State::Failed:
			return;
		case State::Loading:
			if (in > 300000) {
				log::Line("DT auto FAILED: the load of %s did not run in 300 s", g_cfg.save.c_str());
				Enter(State::Failed, ms, "failed");
			}
			return;
		case State::WaitReady:
			if (stepReady) {
				if (!g_onceDone) {
					g_onceDone = true;
					for (const std::string& l : g_cfg.once) {
						Console(l.c_str());
					}
				}
				g_spot = 0;
				StartSpot(ms);
			} else if (in > 120000) {
				log::Line("DT auto FAILED: no DT step ready 120 s after the load of step %u", step);
				Enter(State::Failed, ms, "failed");
			}
			return;
		case State::Travel:
			if (ScreenOver(ms, in)) {
				if (Pending() != 0) {
					return;
				}
				log::Line("DT auto arrived spot=%s loading.screen=%d after %llu ms", g_cfg.spots[g_spot].name.c_str(), g_sawStall ? 1 : 0,
					static_cast<unsigned long long>(in));
				g_x = g_cfg.spots[g_spot].x;
				g_y = g_cfg.spots[g_spot].y;
				Place();
				Enter(State::Settle, ms, "settle");
			} else if (in > 300000) {
				log::Line("DT auto FAILED: travel to spot %s did not finish in 300 s", g_cfg.spots[g_spot].name.c_str());
				Enter(State::Failed, ms, "failed");
			}
			return;
		case State::Settle:
			if (!g_cfg.walk) {
				const bool ready = in >= g_cfg.settleMs && BlocksIn(ms) && !SitesPending();
				if (ready || in >= g_cfg.settleMs + g_cfg.jumpWaitMs) {
					NoteMeasure(ms, g_second || !g_cfg.spots[g_spot].land, !ready);
					if (!g_second && g_cfg.spots[g_spot].land) {
						SecondLanding(ms);
					} else {
						Measured(ms, step);
					}
				}
			} else if (in >= g_cfg.settleMs) {
				g_walkSteps = 0;
				g_nextWalk = ms;
				Enter(State::Walk, ms, "walk");
			}
			return;
		case State::Walk:
			if (in >= g_cfg.walkMs) {
				if (g_cfg.spots[g_spot].land) {
					if (!WalkedWell(ms)) {
						return;
					}
				} else {
					log::Line("DT auto walked spot=%s steps=%u to x=%.1f y=%.1f", g_cfg.spots[g_spot].name.c_str(), g_walkSteps, g_x, g_y);
				}
				if (g_cfg.spots[g_spot].land && g_cfg.visit && g_cfg.visitSites != 0 && SiteReady()) {
					Enter(State::VisitMap, ms, "visit map");
				} else {
					NextSpot(ms, step);
				}
				return;
			}
			if (ms >= g_nextWalk && Pending() == 0) {
				if (g_cfg.spots[g_spot].land && g_walkSteps != 0 && g_walkSteps % 20 == 0) {
					NoteWalk(LandRead());  // before the next step: where the last one put the player
				}
				g_x += g_cfg.dx;
				g_y += g_cfg.dy;
				++g_walkSteps;
				Place();
				g_nextWalk = ms + g_cfg.walkStepMs;
			}
			return;
		case State::VisitMap:
			TickVisitMap(ms, in, step);
			return;
		case State::VisitHold:
			TickVisitHold(ms, in);
			return;
		case State::VisitFall:
			TickVisitFall(ms, in);
			return;
		case State::VisitStay:
			TickVisitStay(ms, in, step);
			return;
		case State::Saving:
			if (in >= 20000 && Pending() == 0) {
				if (step >= steps) {
					log::Line("DT auto done: %u steps", steps);
					Enter(State::Done, ms, "done");
					return;
				}
				std::string line = "load " + g_cfg.save;
				if (Console(line.c_str())) {
					g_awaiting = true;
					Enter(State::Loading, ms, "loading");
				}
			}
			return;
		}
	}
}
