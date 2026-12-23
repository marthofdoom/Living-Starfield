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

		explicit Run(bool seats = true, Charged charged = kCharged)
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
			watcher.Start(&e, &seen, seats, charged);
		}
		void Polls(int n = 1)
		{
			for (int i = 0; i < n; ++i) {
				ms += Watcher::kPollMs;
				watcher.Frame({ world, ms, on, tables, false });
			}
		}
		// A trip started from the star map.
		double To(std::uint32_t body)
		{
			seen.Mark(Seen::kMap, 4);
			return Moved(body);
		}
		// At a body, long enough for the watcher; the hours that cost.
		double Moved(std::uint32_t body)
		{
			const double before = g.hour;
			g.body = body;
			Polls(3);
			return g.hour - before;
		}
		// The player's ship jumps along a route.
		void Plot(const std::vector<Entry>& entries)
		{
			Route route;
			route.count = static_cast<std::uint32_t>(entries.size());
			std::copy(entries.begin(), entries.end(), route.entries);
			seen.Jump(route, 5);
		}
		// One frame of the game with an autosave asked for.
		void Autosave()
		{
			ms += 16;
			watcher.Frame({ world, ms, on, tables, true });
		}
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
	const auto    of = [](std::uint32_t count, Entry entry) {
        Route r;
        r.count = count;
        std::fill(std::begin(r.entries), std::end(r.entries), entry);
        return r;
	};
	const bool empty = seen.Last(route, stamp) && stamp == 0 && route.count == 0 && seen.Newest() == 0;
	seen.Jump(of(3, { kVolii, kNeon }), 7);
	const bool first = seen.Last(route, stamp) && stamp == 2 && route.count == 3 && route.entries[2].star == kVolii && route.entries[2].body == kNeon && seen.Thread() == 7;
	seen.Jump(of(0, {}), 8);
	seen.Jump(of(17, { kSol, kEarth }), 8);
	const bool kept = seen.Last(route, stamp) && stamp == 2 && route.count == 3 && seen.Newest() == (3u << 2 | Seen::kJump);
	seen.Jump(of(16, { kSol, kEarth }), 8);
	Check(empty && first && kept && seen.Last(route, stamp) && stamp == 4 && route.count == 16 && route.entries[15].body == kEarth,
		"travel: a route of 1 to 16 entries is kept with its stamp; a jump without one leaves the last route, and counts");
	seen.Mark(Seen::kFlight, 9);
	const std::uint32_t flight = seen.Newest();
	seen.Mark(Seen::kMap, 10);
	Check(Seen::KindOf(flight) == Seen::kFlight && flight >> 2 == 5 && seen.Newest() == (6u << 2 | Seen::kMap) && seen.Thread() == 10, "travel: the marks are counted and the newest names its kind");
}

// ---------------------------------------------------------------- the watcher

static void TestTrips()
{
	Run r;
	r.g.body = kEarth;
	r.Polls(5);
	Check(r.g.calls.empty() && g_log.empty(), "travel: the first body is taken, nothing is charged");
	r.seen.Mark(Seen::kMap, 4);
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
		Check(Near(r.Moved(kNeon), 4 + 16 + 10) && Logged("kind=route ly=30.000 metres=0 legs=3 hours=30.0000") && Logged("LS travel route tid=5 n=3 star/body 00000302/00000000 00000303/00000049"),
			"travel: a jump over three legs costs their sum, 30 hours, not the straight 10; bodies of 0 and cells do not matter");
		Check(Near(r.To(kEarth), 10), "travel: the route is used once: back, straight, 10 hours");
	}
	{
		Run r;
		r.To(kEarth);
		r.Plot({ { kCentauri, kJemison }, { kNarion, 1 } });
		Check(Near(r.Moved(kNeon), 10) && Logged("kind=straight"), "travel: a route that ends in another system than the player: the straight distance");
		r.Plot({ { 0, 0 }, { kSol, kEarth } });
		Check(Near(r.Moved(kEarth), 10), "travel: a route with an entry without a star: the straight distance");
		r.Plot({ { kNowhere, 0 }, { kVolii, kNeon } });
		Check(Near(r.Moved(kNeon), 10), "travel: a route with a leg of unknown length: the straight distance");
		r.Plot({ { kNarion, 0 }, { kSol, kEarth } });
		r.Polls(60);  // the jump led nowhere
		Check(Near(r.To(kEarth), 10), "travel: a route that led nowhere for 60 polls is dropped");
		r.Plot({ { kNarion, 0 }, { kVolii, kNeon } });
		r.Polls(1);
		++r.world.loads;
		r.Polls(2);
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
	// A body seen for one poll only, while a trip is on its way.
	r.seen.Mark(Seen::kMap, 4);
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
		r.watcher.Frame({ r.world, r.ms, true, true, false });
	}
	Check(r.g.bodyAsked == asked, "travel: the engine is asked twice a second, not every frame");
}

static void TestLoads()
{
	Run        r;
	const auto still = [&](const char* what, auto&& change) {
		r.To(kEarth);
		r.g.calls.clear();
		g_log.clear();
		r.seen.Mark(Seen::kMap, 4);  // from before
		change();
		r.g.body = kNeon;
		r.Polls(4);
		Check(r.g.calls.empty() && !Logged("to=00200002"), what);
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
	// The first body after a load: a passing answer is not taken.
	for (const bool reset : { false, true }) {
		r.g.calls.clear();
		if (reset) {
			r.watcher.OnReset();
		} else {
			++r.world.loads;
		}
		r.g.body = kJemison;
		r.Polls(1);
		r.seen.Mark(Seen::kMap, 4);
		const double hours = r.Moved(kNeon);
		Check(hours == 0 && r.g.calls.empty() && Near(r.To(kEarth), 10), reset ? "travel: the first body after a game reset needs two polls too" : "travel: the first body after a load needs two polls: a passing answer costs nothing");
	}
	Run empty;
	empty.tables = false;
	empty.Polls(Watcher::kTablePolls - 1);
	const bool early = g_log.empty();
	empty.Polls(100);
	Check(early && g_log.size() == 1 && Logged("LS !!!! no travel time: the tables of the galaxy are empty"), "travel: no tables of the galaxy for ten seconds: one line");
	g_game = &r.g;
	const int before = r.g.bodyAsked;
	Watcher   none;
	none.Start(nullptr, nullptr, true);
	none.Frame({ r.world, r.ms + 10000, true, true, true });
	Check(r.g.bodyAsked == before, "travel: when a check row does not fit, never");
}

static void TestFlown()
{
	{
		Run r;
		r.To(kEarth);
		r.seen.Mark(Seen::kFlight, 3);  // TT1: the engine has added its own time
		Check(r.Moved(kMars) == 0 && r.g.calls.empty() && Logged("kind=flown"), "travel: a flight the engine has charged is not charged again");
		Check(Near(r.To(kEarth) * 60, 21.76, 1e-3), "travel: the next trip inside the system is, when it is not flown");
		r.seen.Mark(Seen::kFlight, 3);
		++r.world.loads;
		r.Polls(2);
		Check(Near(r.To(kMars) * 60, 21.76, 1e-3), "travel: a flight from before a load does not count");
	}
	{
		// A flight to a station in orbit: the body stays the same, or there is none.
		Run r;
		r.To(kEarth);
		r.seen.Mark(Seen::kFlight, 3);
		r.Polls(3);
		Check(Near(r.To(kMars) * 60, 21.76, 1e-3), "travel: a flight that led to no other body, then a trip from the star map: the newest mark counts, it is charged");
		r.seen.Mark(Seen::kFlight, 3);
		r.g.body = 0;
		r.Polls(200);
		Check(Near(r.To(kEarth) * 60, 21.76, 1e-3), "travel: the same from a place without a body");
		r.g.calls.clear();
		r.seen.Mark(Seen::kFlight, 3);
		r.Polls(20);
		Check(r.Moved(kMars) == 0 && r.g.calls.empty() && Logged("kind=flown"), "travel: a flight that arrives twenty polls later is still the engine's");
	}
	for (const bool every : { false, true }) {
		Run r(true, every ? Charged::EveryMove : Charged::StarMapOnly);
		r.To(kEarth);
		r.seen.Mark(Seen::kFlight, 3);
		r.Polls(59);
		r.g.Pending(true);
		r.Polls(500);
		r.g.Pending(false);
		const bool waits = r.Moved(kMars) == 0 && Logged("kind=flown");
		r.seen.Mark(Seen::kFlight, 3);
		r.Polls(60);
		g_log.clear();
		const double hours = r.Moved(kEarth);
		Check(waits && !Logged("kind=flown") && (every ? Near(hours * 60, 21.76, 1e-3) : hours == 0),
			every ? "travel: every move charged: 60 polls after a flight that led nowhere the next move is charged; polls with a request waiting do not count" :
			        "travel: the star map only: 60 polls after a flight that led nowhere its mark is gone");
	}
	Run r(false, Charged::EveryMove);  // the group S-travel is not installed
	r.To(kEarth);
	r.seen.Reset();
	Check(r.Moved(kMars) == 0 && r.g.calls.empty() && Logged("a flight cannot be told"), "travel: every move charged, without the seats: nothing inside a system");
	Check(Near(r.Moved(kJemison), 4), "travel: and the straight distance between systems");
	Run q(false, Charged::StarMapOnly);
	q.Moved(kEarth);
	Check(q.Moved(kJemison) == 0 && q.g.calls.empty() && Logged("not charged: without the seats"), "travel: the star map only, without the seats: nothing");
}

// Who started it (16.2).
static void TestStarted()
{
	Check(kCharged == Charged::EveryMove, "travel: every move to another body is charged");
	{
		Run r;
		r.Moved(kEarth);
		Check(Near(r.Moved(kJemison), 4) && Near(r.Moved(kEarth), 4) && Near(r.Moved(kMars) * 60, 21.76, 1e-3) && r.g.calls.size() == 3 && !Logged("kind=moved"),
			"travel: an arrest, a quest or the console moves the player to another system, back and on to Mars: each charged once");
		const std::size_t calls = r.g.calls.size();
		r.Polls(100);
		Check(r.g.calls.size() == calls && Near(r.To(kEarth) * 60, 21.76, 1e-3) && r.g.calls.size() == calls + 1, "travel: a move is charged once, and a trip from the star map once");
		// A jump to a place without a body, then a flight to a planet of that system: the jump is still owed.
		r.Plot({ { kNarion, 1 }, { kVolii, 2 } });
		r.g.body = 0;
		r.Polls(300);
		r.seen.Mark(Seen::kFlight, 3);
		Check(Near(r.Moved(kNeon), 20 + 10) && Logged("kind=route ly=30.000"), "travel: a jump to a station, then a flight to a planet there: the jump's legs, once");
	}
	{
		// What moves the player without a trip: a load, a new game, a New Game Plus start (a new campaign, a game reset, or
		// a galaxy and a calendar that are others).
		Run        r;
		int        other = 0;
		const auto still = [&](const char* what, auto&& change) {
			r.Moved(kEarth);
			r.g.calls.clear();
			change();
			r.g.body = kNeon;
			r.Polls(4);
			Check(r.g.calls.empty(), what);
		};
		still("travel: a load places the player: nothing", [&] { ++r.world.loads; });
		still("travel: a new game or New Game Plus start (a new campaign) places the player: nothing", [&] { ++r.world.states; });
		still("travel: the same after a game reset", [&] { r.watcher.OnReset(); });
		still("travel: the same when the galaxy is another one", [&] { r.g.pGalaxy = &other; });
		still("travel: the same when the calendar is another one", [&] {
			static Game g2;
			r.g.pCalendar = g2.pCalendar;
		});
	}
	{
		Run r(true, Charged::StarMapOnly);
		r.Moved(kEarth);
		const bool free = r.Moved(kJemison) == 0 && r.Moved(kEarth) == 0 && r.Moved(kMars) == 0;
		Check(free && r.g.calls.empty() && Logged("from=0005DEB5 to=00200001 kind=moved ly=0.000 metres=0 legs=1 hours=0.0000 timescale=5 not charged: the player has not started it"),
			"travel: the other rule: a move the player did not start costs nothing");
		Check(Near(r.To(kJemison), 4) && r.Moved(kEarth) == 0, "travel: a trip from the star map is charged; the move after it is not");
		r.seen.Mark(Seen::kMap, 4);
		r.Polls(60);
		Check(r.Moved(kMars) == 0, "travel: a trip that did not begin does not make a later move cost time");
	}
}

// An autosave waits a few frames after the arrival: the trip is charged before it.
static void TestAutosave()
{
	{
		Run r;
		r.Moved(kEarth);
		r.g.body = kJemison;
		r.Autosave();
		const bool first = r.g.calls.empty();
		r.Autosave();
		const bool once = r.g.calls.size() == 1 && Near(r.g.hour, 4);
		r.Autosave();
		r.Polls(3);
		Check(first && once && r.g.calls.size() == 1, "travel: a move and its autosave: charged in the second frame, once");
		++r.world.loads;
		r.g.body = kNeon;
		r.Autosave();
		r.Autosave();
		r.Polls(3);
		Check(r.g.calls.size() == 1, "travel: a move's save right after a load charges nothing");
	}
	{
		Run r(true, Charged::StarMapOnly);
		r.To(kEarth);
		r.seen.Mark(Seen::kMap, 4);
		r.g.Pending(true);
		r.Autosave();
		r.g.Pending(false);
		const bool there = r.g.calls.empty();
		r.Autosave();
		const bool here = r.g.calls.empty();
		r.g.body = kJemison;
		r.Autosave();
		const bool first = r.g.calls.empty();
		r.Autosave();
		const bool once = r.g.calls.size() == 1 && Near(r.g.hour, 4);
		for (int i = 0; i < 200; ++i) {
			r.Autosave();
		}
		Check(there && here && first && once && r.g.calls.size() == 1, "travel: an autosave is asked for: the arrival is charged in the second frame, once");
		const int asked = r.g.bodyAsked;
		r.g.body = kEarth;
		r.Autosave();
		r.Autosave();
		r.Autosave();
		Check(r.g.calls.size() == 1 && r.g.bodyAsked == asked + 3 && r.Moved(kEarth) == 0, "travel: a save while no trip of the player's is on its way charges nothing");
		r.seen.Mark(Seen::kMap, 4);
		for (int i = 0; i < 100; ++i) {
			r.Autosave();  // 100 frames are three polls
		}
		Check(Near(r.Moved(kJemison), 4), "travel: frames with a save asked for do not use up the 60 polls");
		++r.world.loads;
		r.seen.Mark(Seen::kMap, 4);
		r.g.body = kNeon;
		r.Autosave();
		r.Autosave();
		r.Polls(3);
		Check(r.g.calls.size() == 2, "travel: a save right after a load charges nothing");
	}
	// A body that is there in one frame only is no arrival, and the first frame of the old one is no second look at it.
	for (const bool again : { false, true }) {
		Run r;
		r.Moved(kEarth);
		const std::size_t before = r.g.calls.size();
		for (int i = 0; i < (again ? 4 : 1); ++i) {
			r.g.body = kJemison;
			r.Autosave();
			r.g.body = kEarth;
			r.Autosave();
		}
		for (int i = 0; i < 5; ++i) {
			r.Autosave();
		}
		r.Polls(5);
		Check(r.g.calls.size() == before, again ? "travel: a wrong body in every other frame with a save asked for charges nothing" : "travel: a wrong body for one frame with a save asked for charges nothing");
	}
}

// The option off: the clock is exactly the unmodded game's, and no trip made meanwhile is charged later.
static void TestOff()
{
	Run r;
	r.on = false;
	r.To(kEarth);
	r.Plot({ { kCentauri, 0 }, { kVolii, kNeon } });
	r.seen.Mark(Seen::kFlight, 3);
	for (const std::uint32_t body : { kNeon, kEarth, kMars, kLuna, kJemison, kLost, kEarth, kStationless }) {
		r.To(body);
	}
	const bool vanilla = r.g.calls.empty() && r.g.hour == 0 && g_log.empty();
	r.To(kEarth);
	r.on = true;
	r.Polls(5);
	Check(vanilla && r.g.calls.empty(), "travel: the option off: eight trips, the calendar is never called, no line; on again: nothing is caught up");
	Check(Near(r.To(kJemison), 4), "travel: on again: the next trip is charged");
	r.seen.Mark(Seen::kMap, 4);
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
	TestStarted();
	TestAutosave();
	TestOff();
	Check(g_badCalls == 0, "travel: every call gave the calendar itself and a finite number of seconds above 0");
}
