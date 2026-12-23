// Travel time on Linux: the rule of Docs/PLAN-STARTER.md 16.2 over the example trips of 16.5 (their distances are computed from
// Starfield.esm by tests/trips.py), and the watcher of 16.3 over a stand-in for the engine (12.1 item 13).
#include "HostTest.h"

#include "Charge.h"
#include "Watcher.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <vector>

using namespace ls;
using namespace ls::travel;

namespace
{
	constexpr double        kFar = std::numeric_limits<double>::max();  // what 0x911190 gives for a distance it does not know
	constexpr std::uint32_t kEarth = 0x5DEB5, kMars = 0x3F59A, kLuna = 0x5DEB6, kJemison = 0x200001, kNeon = 0x200002, kLost = 0x200003, kStationless = 0x200004;
	constexpr std::uint32_t kSol = 0x301, kCentauri = 0x302, kNarion = 0x303, kVolii = 0x304, kNowhere = 0x305;

	struct Game  // the engine's side; one at a time
	{
		std::map<std::uint32_t, std::uint32_t> star = { { kEarth, kSol }, { kMars, kSol }, { kLuna, kSol }, { kJemison, kCentauri }, { kNeon, kVolii }, { kLost, kNowhere } };
		std::map<std::uint32_t, double>        line = { { kSol, 0 }, { kCentauri, 4 }, { kNarion, 20 }, { kVolii, 10 } };  // light-years on a line
		std::map<std::uint32_t, double>        orbit = { { kEarth, 150000 }, { kMars, 228341 }, { kLuna, 150385.339 } };  // thousands of km
		std::uint32_t                          body = 0;
		std::vector<float>                     calls;  // seconds handed to the calendar
		double                                 hour = 0;
		int                                    bodyAsked = 0;
		alignas(8) std::uint8_t                player[0xB00] = {}, calendar[0x40] = {}, timeScale[0x60] = {};
		int                                    galaxy = 0;
		void*                                  pPlayer = player;
		void*                                  pCalendar = calendar;
		void*                                  pGalaxy = &galaxy;
		float                                  speed = 3e8f, spaceScale = 5;

		Game()
		{
			const void* const scale = timeScale;
			std::memcpy(calendar + game::kCalendar_TimeScale, &scale, 8);
			Scale(5);
		}
		void  Scale(float v) { std::memcpy(timeScale + game::kGlobal_Value, &v, 4); }
		float Scale() const { return game::At<float>(timeScale, game::kGlobal_Value); }
		void  Pending(bool on) { player[game::kPlayer_TravelPending] = on; }
	};
	Game* g_game = nullptr;
	int   g_badCalls = 0;

	std::uint32_t* StarOf(std::uint32_t* out, std::uint32_t body)
	{
		const bool isStar = g_game->line.count(body) || body == kNowhere;
		const auto found = g_game->star.find(body);
		*out = isStar ? body : found == g_game->star.end() ? 0 : found->second;
		return out;
	}
	double Distance(std::uint32_t a, std::uint32_t b, std::uint32_t unit)
	{
		if (a == b) {
			return 0;
		}
		std::uint32_t sa = 0, sb = 0;
		StarOf(&sa, a);
		StarOf(&sb, b);
		if (sa != sb) {
			return unit == 2 && g_game->line.count(sa) && g_game->line.count(sb) ? std::fabs(g_game->line[sa] - g_game->line[sb]) : kFar;
		}
		return unit == 1 && g_game->orbit.count(a) && g_game->orbit.count(b) ? std::fabs(g_game->orbit[a] - g_game->orbit[b]) : kFar;
	}

	struct Run
	{
		Game          g;
		Seen          seen;
		Watcher       watcher;
		std::uint64_t ms = 1000;
		World         world{ 1, 1 };
		bool          on = true, tables = true;

		explicit Run(bool seats = true)
		{
			g_game = &g;
			g_log.clear();
			seen.Reset();
			Engine e;
			e.body = [](std::uint32_t* out) {
				++g_game->bodyAsked;
				*out = g_game->body;
				return out;
			};
			e.star = &StarOf;
			e.distance = &Distance;
			e.advance = [](void* calendar, float seconds) {
				g_badCalls += calendar != g_game->calendar || !std::isfinite(seconds) || seconds <= 0;
				g_game->calls.push_back(seconds);
				g_game->hour += static_cast<double>(seconds) * g_game->Scale() / 3600;
			};
			e.player = &g.pPlayer;
			e.calendar = &g.pCalendar;
			e.galaxy = &g.pGalaxy;
			e.metresPerSecond = &g.speed;
			e.spaceScale = &g.spaceScale;
			watcher.Start(&e, &seen, seats);
		}
		void Polls(int n = 1)
		{
			for (int i = 0; i < n; ++i) {
				ms += Watcher::kPollMs;
				watcher.Frame({ world, ms, on, tables });
			}
		}
		// At a body, long enough for the watcher; the hours that cost.
		double To(std::uint32_t body)
		{
			const double before = g.hour;
			g.body = body;
			Polls(3);
			return g.hour - before;
		}
		void Plot(const std::vector<Entry>& entries) { seen.Jump(static_cast<std::uint32_t>(entries.size()), entries.data(), 5); }
	};
	bool Near(double a, double b, double by = 1e-3) { return std::fabs(a - b) <= by * std::max(1.0, std::fabs(b)); }
}

// ---------------------------------------------------------------- the rule

static void TestRule(const char* tripsPath)
{
	struct Example
	{
		const char* name;
		double      hours, by;  // of the table in 16.5
	};
	const Example examples[] = { { "Sol -> Alpha Centauri", 4.3, 0.05 }, { "Sol -> Tau Ceti", 11.9, 0.05 }, { "Alpha Centauri -> Narion", 16.0, 0.05 }, { "Alpha Centauri -> Cheyenne", 21.6, 0.05 },
		{ "Alpha Centauri -> Volii", 25.0, 0.05 }, { "Alpha Centauri -> Porrima", 36.4, 0.05 }, { "Alpha Centauri -> Kryx", 38.2, 0.05 }, { "Katydid -> Bardeen", 5.7 * 24, 0.05 * 24 },
		{ "Earth -> Mars", 22.0 / 60, 0.5 / 60 }, { "Earth -> Pluto", 22.1, 0.05 }, { "Earth -> Luna", 6.0 / 3600, 0.5 / 3600 } };
	std::ifstream in(tripsPath);
	std::string   kind, name;
	double        raw = 0;
	std::size_t   n = 0;
	while (in >> kind >> raw && std::getline(in >> std::ws, name)) {
		const auto   e = std::find_if(std::begin(examples), std::end(examples), [&](const Example& x) { return name == x.name; });
		const double hours = kind == "jump" ? JumpHours(raw) : FlightHours(raw * kMetresPerUnit, 3e8f, 5);
		bool         ok = e != std::end(examples) && Known(raw) && std::fabs(hours - e->hours) <= e->by;
		for (const float scale : { 5.0f, 15.0f, 30.0f }) {
			ok &= Near(static_cast<double>(RealSeconds(hours, scale)) * scale / 3600, hours, 1e-6);
		}
		char line[200];
		std::snprintf(line, sizeof(line), "travel: %s costs %.4f hours, at TimeScale 5, 15 and 30 alike", name.c_str(), hours);
		Check(ok, line);
		++n;
	}
	Check(n == std::size(examples), "travel: every example trip of 16.5 was computed from Starfield.esm");

	const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
	const float  fnan = std::numeric_limits<float>::quiet_NaN();
	Check(!Known(kFar) && !Known(inf) && !Known(nan) && !Known(-1) && Known(0) && Known(1e15) && !Known(1.1e15), "travel: the largest double, infinity and no number are no distance");
	Check(RealSeconds(4.3, 0) == 0 && RealSeconds(4.3, -5) == 0 && RealSeconds(4.3, fnan) == 0 && RealSeconds(0, 5) == 0 && RealSeconds(1001, 5) == 0 && RealSeconds(nan, 5) == 0 &&
	          RealSeconds(1000, 1e-30f) == 0 && RealSeconds(1000, 5) == 720000 && RealSeconds(2, 15) == 480,
		"travel: no seconds at a TimeScale of 0 or below, for no hours, or for more than 1,000");
	const double astronomical = 1.495978707e11, right = astronomical / 3e8 * 5 / 3600;
	Check(Near(right * 60, 41.6, 0.01) && FlightHours(astronomical, 6000, 5) == right && FlightHours(astronomical, 3e8f, 0) == right && FlightHours(astronomical, fnan, 101) == right &&
	          FlightHours(astronomical, 3e8f, fnan) == right && Near(FlightHours(astronomical, 6e8f, 10), right, 1e-9),
		"travel: a flight of one Earth-Sun distance takes 41.6 game minutes; settings that make no sense are replaced");
}

// ---------------------------------------------------------------- the seats' record

static void TestSeen()
{
	Seen          seen;
	Route         route;
	std::uint32_t stamp = 9;
	const Entry   three[3] = { { kCentauri, 0 }, { kNarion, 0x49 }, { kVolii, kNeon } };
	const bool    empty = seen.Last(route, stamp) && stamp == 0 && route.count == 0;
	seen.Jump(3, three, 7);
	const bool first = seen.Last(route, stamp) && stamp == 2 && route.count == 3 && route.entries[1].star == kNarion && route.entries[1].body == 0x49 && route.entries[2].body == kNeon &&
	                   seen.JumpThread() == 7;
	seen.Jump(0, three, 8);
	seen.Jump(17, three, 8);
	seen.Jump(2, nullptr, 8);
	const bool kept = seen.Last(route, stamp) && stamp == 2 && route.count == 3;
	Entry      sixteen[16];
	std::fill(std::begin(sixteen), std::end(sixteen), Entry{ kSol, kEarth });
	seen.Jump(16, sixteen, 8);
	Check(empty && first && kept && seen.Last(route, stamp) && stamp == 4 && route.count == 16 && route.entries[15].body == kEarth && seen.Flights() == 0,
		"travel: a route of 1 to 16 entries is copied with its stamp; none, too many and a null array leave the last one");
}

// ---------------------------------------------------------------- the watcher

static void TestTrips()
{
	Run r;
	r.g.body = kEarth;
	r.Polls(5);
	Check(r.g.calls.empty() && g_log.empty(), "travel: the first body is taken, nothing is charged");
	r.g.body = kMars;
	r.Polls(1);
	const bool waits = r.g.calls.empty();
	r.Polls(1);
	Check(waits && r.g.calls.size() == 1 && Near(r.g.hour * 60, 21.76, 1e-3) && Logged("LS travel from=0005DEB5 to=0003F59A kind=system") && Logged("legs=1 hours=0.3627 timescale=5"),
		"travel: Earth to Mars, not flown: charged once at the second poll, 22 minutes");
	r.Polls(20);
	Check(r.g.calls.size() == 1, "travel: standing there, landing and taking off cost nothing");
	Check(r.To(kMars) == 0 && Near(r.To(kEarth) * 60, 21.76, 1e-3), "travel: the way back costs the same");
	r.g.Scale(15);
	Check(Near(r.To(kMars) * 60, 21.76, 1e-3), "travel: on the ground, with a TimeScale of 15, the same");
	r.g.Scale(5);
	Check(Near(r.To(kJemison), 4) && Logged("kind=straight ly=4.000"), "travel: another system without a route: an hour a light-year, straight");
	r.g.Scale(0);
	const std::size_t calls = r.g.calls.size();
	Check(r.To(kEarth) == 0 && r.g.calls.size() == calls && Logged("not charged: TimeScale is not above 0"), "travel: no call at a TimeScale of 0; one line");
	r.g.Scale(5);
	Check(r.To(kEarth) == 0 && Near(r.To(kJemison), 4), "travel: and it is not caught up later");
}

static void TestRoutes()
{
	{
		Run r;
		r.To(kEarth);
		r.Plot({ { kCentauri, 0 }, { kNarion, 0x49 }, { kVolii, kNeon } });  // a body of 0 and a cell on the way
		Check(Near(r.To(kNeon), 4 + 16 + 10) && Logged("kind=route ly=30.000 metres=0 legs=3 hours=30.0000") && Logged("LS travel route tid=5 n=3 star/body 00000302/00000000 00000303/00000049"),
			"travel: a jump over three legs costs their sum, 30 hours, not the straight 10; bodies of 0 and cells do not matter");
		Check(Near(r.To(kEarth), 10), "travel: the route is used once: back, straight, 10 hours");
	}
	{
		Run r;
		r.To(kEarth);
		r.Plot({ { kCentauri, kJemison }, { kNarion, 1 } });
		Check(Near(r.To(kNeon), 10) && Logged("kind=straight"), "travel: a route that ends in another system than the player: the straight distance");
		r.Plot({ { 0, 0 }, { kSol, kEarth } });
		Check(Near(r.To(kEarth), 10), "travel: a route with an entry without a star: the straight distance");
		r.Plot({ { kNowhere, 0 }, { kVolii, kNeon } });
		Check(Near(r.To(kNeon), 10), "travel: a route with a leg of unknown length: the straight distance");
		r.Plot({ { kNarion, 0 }, { kSol, kEarth } });
		r.Polls(1);  // seen now
		r.ms += 10 * 60 * 1000 + 1;
		Check(Near(r.To(kEarth), 10), "travel: a route older than ten minutes is dropped");
		r.Plot({ { kNarion, 0 }, { kVolii, kNeon } });
		r.Polls(1);
		++r.world.loads;
		r.Polls(1);
		Check(Near(r.To(kNeon), 10), "travel: a route from before a load is dropped");
	}
}

static void TestNotKnown()
{
	Run r;
	r.To(kEarth);
	Check(r.To(kLost) == 0 && Logged("not charged: the distance is not known") && r.To(kEarth) == 0 && r.g.calls.empty(), "travel: a star with no known place (1.797e308): nothing, one line");
	r.g.orbit.erase(kMars);
	g_log.clear();
	Check(r.To(kMars) == 0 && r.g.calls.empty() && g_log.size() == 1 && Logged("not charged: the distance is not known"), "travel: a body with no known orbit (1.797e308): nothing, one line");
	Check(r.To(kStationless) == 0 && r.g.calls.empty() && Logged("not charged: a body has no star"), "travel: something that is no body in space: nothing");
	Check(r.To(kEarth) == 0 && Near(r.To(kJemison), 4), "travel: and the next trip is charged again");
	r.g.line[kVolii] = 5000;
	const std::size_t calls = r.g.calls.size();
	Check(r.To(kNeon) == 0 && r.g.calls.size() == calls && Logged("not charged: more hours than a trip may cost"), "travel: more than 1,000 hours are never charged");
}

static void TestWaits()
{
	Run r;
	r.To(kEarth);
	r.g.body = 0;
	r.Polls(10);
	Check(Near(r.To(kJemison), 4), "travel: no body for a while between two: one trip");
	r.g.Pending(true);
	Check(r.To(kEarth) == 0, "travel: a travel request that waits: not yet");
	r.g.Pending(false);
	r.Polls(1);
	const bool first = r.g.calls.size() == 1;
	r.Polls(1);
	Check(first && r.g.calls.size() == 2, "travel: once it is gone, two polls later");
	// A body seen for one poll only.
	r.g.body = kJemison;
	r.Polls(1);
	r.g.body = kEarth;
	r.Polls(3);
	r.g.body = kJemison;
	r.Polls(1);
	r.g.body = 0;
	r.Polls(1);
	r.g.body = kJemison;
	r.Polls(1);
	const bool none = r.g.calls.size() == 2;
	r.g.body = kEarth;
	r.Polls(3);
	Check(none && r.g.calls.size() == 2, "travel: another body for a single poll, or not twice in a row, is no arrival");
	const int asked = r.g.bodyAsked;
	for (int i = 0; i < 30; ++i) {
		r.ms += 16;
		r.watcher.Frame({ r.world, r.ms, true, true });
	}
	Check(r.g.bodyAsked == asked, "travel: the engine is asked twice a second, not every frame");
}

static void TestLoads()
{
	Run        r;
	const auto still = [&](const char* what, auto&& change) {
		r.To(kEarth);
		r.g.calls.clear();
		change();
		r.g.body = kNeon;
		r.Polls(4);
		Check(r.g.calls.empty(), what);
	};
	still("travel: a load between two polls costs nothing", [&] { ++r.world.loads; });
	still("travel: a new campaign costs nothing", [&] { ++r.world.states; });
	still("travel: a game reset costs nothing", [&] { r.watcher.OnReset(); });
	still("travel: a load after which there is no body for a while costs nothing", [&] {
		++r.world.loads;
		r.g.body = 0;
		r.Polls(5);
	});
	Check(Near(r.To(kEarth), 10), "travel: the first trip after it is charged");
	// Pointers that are null in a reset, a galaxy without tables: the engine is not asked.
	const int asked = r.g.bodyAsked;
	for (void** p : { &r.g.pPlayer, &r.g.pCalendar, &r.g.pGalaxy }) {
		void* const was = *p;
		*p = nullptr;
		r.Polls(3);
		*p = was;
	}
	r.tables = false;
	r.Polls(3);
	r.tables = true;
	Check(r.g.bodyAsked == asked, "travel: without a player, a calendar, a galaxy or its tables the engine is not asked");
	Watcher none;
	none.Start(nullptr, nullptr, true);
	none.Frame({ r.world, r.ms + 10000, true, true });
	Check(r.g.bodyAsked == asked, "travel: when a check row does not fit, never");
}

static void TestFlown()
{
	{
		Run r;
		r.To(kEarth);
		r.seen.Flight(3);  // TT1: the engine has added its own time
		Check(r.To(kMars) == 0 && r.g.calls.empty() && Logged("kind=flown"), "travel: a flight the engine has charged is not charged again");
		Check(Near(r.To(kEarth) * 60, 21.76, 1e-3), "travel: the next trip inside the system is, when it is not flown");
		r.seen.Flight(3);
		++r.world.loads;
		r.Polls(1);
		Check(Near(r.To(kMars) * 60, 21.76, 1e-3), "travel: a flight from before a load does not count");
	}
	Run r(false);  // the group S-travel is not installed
	r.To(kEarth);
	Check(r.To(kMars) == 0 && r.g.calls.empty() && Logged("without the seats"), "travel: without the seats nothing is charged inside a system");
	Check(Near(r.To(kJemison), 4), "travel: without the seats the straight distance between systems is");
}

// The option off: the clock is exactly the unmodded game's, and no trip made meanwhile is charged later.
static void TestOff()
{
	Run r;
	r.on = false;
	r.To(kEarth);
	r.Plot({ { kCentauri, 0 }, { kVolii, kNeon } });
	r.seen.Flight(3);
	for (const std::uint32_t body : { kNeon, kEarth, kMars, kLuna, kJemison, kLost, kEarth, kStationless }) {
		r.To(body);
	}
	const bool vanilla = r.g.calls.empty() && r.g.hour == 0 && g_log.empty();
	r.To(kEarth);
	r.on = true;
	r.Polls(5);
	Check(vanilla && r.g.calls.empty(), "travel: the option off: eight trips, the calendar is never called, no line; on again: nothing is caught up");
	Check(Near(r.To(kJemison), 4), "travel: on again: the next trip is charged");
	r.g.body = kEarth;
	r.Polls(1);
	r.on = false;
	r.Polls(3);
	Check(r.g.calls.size() == 1, "travel: switched off on the way: not charged");
}

void TestTravel(const char* tripsPath)
{
	TestRule(tripsPath);
	TestSeen();
	TestTrips();
	TestRoutes();
	TestNotKnown();
	TestWaits();
	TestLoads();
	TestFlown();
	TestOff();
	Check(g_badCalls == 0, "travel: every call gave the calendar itself and a finite number of seconds above 0");
}
