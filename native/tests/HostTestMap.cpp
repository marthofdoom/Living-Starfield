// The map's view and the trip to a site on Linux (Docs/PLAN-STARTER.md 6.6, 12.1 item 12). The markers of rebuilt sites are in
// HostTestSites.cpp.
#include "HostTest.h"

#include "MapView.h"
#include "Travel.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <thread>

using namespace ls;
using namespace ls::sites;
using save::SetLe;

namespace
{
	struct Form
	{
		alignas(8) std::uint8_t b[0xB00] = {};
	};
	// Starfield.esm with bodies 0x1000 + n and layouts 0x9000 + n; the player, the planet state and a ship.
	struct World
	{
		std::map<std::uint32_t, std::unique_ptr<Form>> forms;
		Form                                           file, planetState, player, cell, ship;
		void*                                          pPlayer = &player;
		void*                                          pPlanetState = &planetState;
		std::uint32_t                                  nullCell = 0x77, nextCell = 0x1234;
		bool                                           inShip = false, inSpace = false, jumps = false, docked = false, requests = true;
		std::uint32_t                                  setsBody = 0;  // 0: the one asked for
		int                                            looked = 0, charged = 0;
		struct Call
		{
			std::uint32_t body, marker;
			double        lon, lat;
			bool          ship;
			std::int32_t  mode;
			int           chargedBefore;
		};
		std::vector<Call> calls;

		World()
		{
			std::strcpy(reinterpret_cast<char*>(file.b + game::kFile_Name), "Starfield.esm");
			file.b[game::kFile_CompileIndex] = 0;
			SetLe(player.b + game::kRef_Cell, reinterpret_cast<std::uint64_t>(&cell));
			SetLe<std::uint32_t>(planetState.b + game::kPlanetState_Body, 0x1001);
		}
		void Make(std::uint32_t id, std::uint8_t type)
		{
			auto f = std::make_unique<Form>();
			SetLe(f->b + game::kForm_Id, id);
			f->b[game::kForm_Type] = type;
			SetLe(f->b + game::kPlanet_Body, id);
			forms[id] = std::move(f);
		}
		save::FormEngine   Forms();
		travel::LandEngine Land();
	};
	World* g_w = nullptr;

	save::FormEngine World::Forms()
	{
		g_w = this;
		save::FormEngine e;
		e.dataHandler = &file;
		e.lookupFile = [](void*, const char* name) -> void* { return std::strcmp(name, "Starfield.esm") == 0 ? &g_w->file : nullptr; };
		e.lookupForm = [](std::uint32_t id) -> void* {
			++g_w->looked;
			const auto f = g_w->forms.find(id);
			return f == g_w->forms.end() ? nullptr : f->second.get();
		};
		e.fileOfId = [](void*, std::uint32_t) -> void* { return &g_w->file; };
		e.localToRuntime = [](void*, std::uint32_t*) {};
		return e;
	}
	travel::LandEngine World::Land()
	{
		g_w = this;
		travel::LandEngine e;
		e.lookupForm = Forms().lookupForm;
		e.planetOf = [](std::uint32_t body) -> void* { return g_w->Forms().lookupForm(body); };
		e.player = &pPlayer;
		e.planetState = &pPlanetState;
		e.nullCell = &nullCell;
		e.shipOf = [](void* player, bool any) -> void* { return player == g_w->pPlayer && any && g_w->inShip ? &g_w->ship : nullptr; };
		e.inSpace = [](void* ship, bool any) { return ship == &g_w->ship && !any && g_w->inSpace; };
		e.jumps = [](void* ship) { return ship == &g_w->ship && g_w->jumps; };
		e.docked = [](void* ship) { return ship == &g_w->ship && g_w->docked; };
		e.land = [](travel::LandOut* out, std::uint32_t body, const double* coords, std::uint32_t marker, bool ship, std::int32_t mode) {
			World& w = *g_w;
			w.calls.push_back({ body, marker, coords[0], coords[1], ship, mode, w.charged });
			out->cell = w.nextCell;
			SetLe(w.planetState.b + game::kPlanetState_Body, w.setsBody ? w.setsBody : body);
			w.player.b[game::kPlayer_TravelPending] = w.requests;
			return out;
		};
		return e;
	}

	Entry Make(std::uint64_t identity, std::uint32_t planet, std::uint16_t flags)
	{
		Entry e;
		e.site.identity = identity;
		e.site.kind = kKind_Generated;
		e.site.planet = { 0, planet };
		e.site.flags = flags;
		e.site.longitude = 0.5;
		e.site.latitude = -0.25;
		return e;
	}
	constexpr std::uint16_t kKnown = kSite_Discovered | kSite_Travel;
}

static void TestMapView()
{
	constexpr std::uint32_t kBodies = 300, kSystems = 60, kSites = 2000;
	World                   w;
	const save::FormEngine  forms = w.Forms();
	spine::Tables           tables;
	tables.plugins = { "Starfield.esm" };
	for (std::uint32_t i = 0; i < kSystems; ++i) {
		spine::System s;
		s.location = 0x5000 + i;
		s.key = { 0, s.location };
		s.owner = static_cast<std::uint16_t>(i % 5);
		s.star = i;
		tables.systems.push_back(s);
	}
	for (std::uint32_t i = 0; i < kBodies; ++i) {
		spine::Body b;
		b.form = 0x1000 + i;
		b.key = { 0, b.form };
		b.system = i % kSystems;
		b.parent = i % 3 ? 0x1000 + i - i % 3 : 0;
		tables.bodies.push_back(b);
		w.Make(b.form, game::kType_Planet);
	}
	for (std::uint32_t i = 0; i < 40; ++i) w.Make(0x9000 + i, game::kType_Worldspace);
	w.Make(0x8000, 0x4A);
	auto         owned = std::make_unique<save::State>();
	save::State& state = *owned;
	state.plugins.Set({ "Starfield.esm", "Gone.esm" });
	for (std::uint32_t i = 0; i < kSites; ++i) {
		Entry e = Make(0x9E3779B97F4A7C15ull * (i + 1), 0x1000 + i * 7 % kBodies, static_cast<std::uint16_t>((i % 4 ? kKnown : std::uint16_t{ kSite_Visited }) | (i % 10 ? 0 : 8)));
		e.site.layout = { 0, 0x9000 + i % 40 };
		e.site.marker = i % 10 ? save::FormRef{ 0, 0x8000 } : save::FormRef{};
		e.site.markerType = static_cast<std::uint16_t>(i % 30);
		e.site.discoveredHour = i;
		e.status.holder = static_cast<std::uint16_t>(i % 9);
		e.status.condition = static_cast<std::uint8_t>(i % 6);
		e.status.boss = 2;
		e.status.visitedLast = i * 2;
		state.sites.entries.push_back(e);
	}
	state.sites.entries[5].site.planet = { 1, 0x1005 };        // its plugin is not there
	state.sites.entries[6].site.flags |= kSite_NoPosition;
	state.sites.entries[7].site.planet = { 0, 0x9001 };        // a form that is no planet
	state.sites.entries[8].site.kind = kKind_Fixed;
	state.sites.entries[8].site.flags = kSite_Discovered | kSite_NoPosition | kSite_Travel;
	spine::Store store;
	store.Bind(tables, state);
	store.WriteBody(3)->holder = 7;
	store.WriteSystem(4)->visits = 11;

	const auto                     begin = std::chrono::steady_clock::now();
	const MapView                  view(state, forms, &store, 4321, 9);
	const auto                     us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count();
	const std::span<const MapSite> all = view.Sites();
	bool                           ok = all.size() == kSites && view.Bodies().size() == kBodies && view.Systems().size() == kSystems && view.Hour() == 4321 && view.Stamp() == 9;
	// Every entry is there once with its values, in the lists of its body, system, holder and condition and in no other.
	std::size_t inBodies = 0, inSystems = 0, held = 0, conditions = 0;
	for (std::uint32_t i = 0; i < kSites; ++i) {
		const Entry&         e = state.sites.entries[i];
		const MapSite* const m = view.Find(e.site.identity);
		ok &= m && m->flags == e.site.flags && m->markerType == e.site.markerType && m->discoveredHour == e.site.discoveredHour && m->holder == e.status.holder && m->condition == e.status.condition &&
		      m->boss == 2 && m->lastVisitHour == i * 2 && m->longitude == 0.5 && m->latitude == -0.25 && m->layout == 0x9000 + i % 40 && m->Standing() == (i % 10 != 0) &&
		      m->marker == (i % 10 ? 0x8000u : 0u) && (i == 5 || i == 7 ? m->planet == 0 : m->planet == e.site.planet.local) && m->Known() == ((e.site.flags & kSite_Travel) != 0);
	}
	for (const MapBody& b : view.Bodies()) {
		const auto list = view.OfBody(b.form);
		inBodies += list.size();
		ok &= std::all_of(list.begin(), list.end(), [&](const MapSite& m) { return m.planet == b.form; }) && list.size() == b.count;
	}
	for (std::size_t s = 0; s < kSystems; ++s) {
		const auto list = view.OfSystem(view.Systems()[s].location);
		inSystems += list.size();
		ok &= std::all_of(list.begin(), list.end(), [&](const MapSite& m) { return m.planet && view.Bodies()[m.planet - 0x1000].system == s; });
	}
	for (std::uint16_t f = 0; f < 12; ++f) {
		held += view.HeldBy(f).size();
		ok &= std::all_of(view.HeldBy(f).begin(), view.HeldBy(f).end(), [&](std::uint32_t i) { return all[i].holder == f; });
	}
	for (std::uint8_t c = 0; c < 9; ++c) {
		conditions += view.InCondition(c).size();
		ok &= std::all_of(view.InCondition(c).begin(), view.InCondition(c).end(), [&](std::uint32_t i) { return all[i].condition == c; });
	}
	ok &= inBodies == kSites - 2 && inSystems == kSites - 2 && held == kSites && conditions == kSites && view.HeldBy(9).empty() && view.InCondition(7).empty() && view.OfBody(0x77).empty() &&
	      view.OfSystem(0x77).empty() && !view.Find(1) && all[kSites - 1].planet == 0 && all[kSites - 2].planet == 0;
	char line[200];
	std::snprintf(line, sizeof(line), "map: a view of 2,000 sites, 300 bodies and 60 systems: each site once by body, system, holder, condition and identity");
	Check(ok, line);
	const auto& e = state.sites.entries;
	Check(view.Find(e[1].site.identity)->trip == TripSays::Nothing && view.Find(e[4].site.identity)->trip == TripSays::NotKnown && view.Find(e[5].site.identity)->trip == TripSays::NoPlace &&
	          view.Find(e[6].site.identity)->trip == TripSays::NoPlace && view.Find(e[7].site.identity)->trip == TripSays::NoPlace && view.Find(e[8].site.identity)->trip == TripSays::NoPlace &&
	          view.Find(e[10].site.identity)->trip == TripSays::Nothing && !view.Find(e[10].site.identity)->Standing(),
		"map: a site says whether TravelToSite takes it, a gone one too, or why not");
	Check(view.Bodies()[3].record.holder == 7 && view.Bodies()[4].record.holder == 4 && view.Systems()[4].record.visits == 11 && view.Systems()[4].owner == 4 && view.Bodies()[4].parent == 0x1003,
		"map: bodies and systems with their records, or their start values");
	Check(w.looked <= 300 + 40 + 5 && us < 200000, "map: each form is looked up once");
	std::printf("     a view of 2,000 sites: %lld us\n", static_cast<long long>(us));
	const MapView bare(state, forms, nullptr, 1, 1);
	Check(bare.Sites().size() == kSites && bare.Bodies().empty() && bare.OfBody(0x1003).empty() && bare.HeldBy(3).size() == view.HeldBy(3).size(), "map: without the world's tables the sites are there, by holder and condition");

	// The source: made when wanted, old views stay whole, a new state forgets it.
	MapSource source;
	source.Start(&forms);
	source.Frame(state, &store, 1, 1);
	const bool none = !source.Latest();
	source.Want();
	source.Frame(state, &store, 2, 1);
	const auto first = source.Latest();
	source.Frame(state, &store, 3, 1);
	const bool same = first && first == source.Latest() && first->Hour() == 2;
	state.sites.entries.resize(10);
	source.Want();
	source.Frame(state, &store, 4, 1);
	const bool fresh = source.Latest()->Sites().size() == 10 && first->Sites().size() == kSites;
	source.Forget();
	Check(none && same && fresh && !source.Latest() && first->Find(e[1].site.identity), "map: a view is made when one is wanted; a reader keeps the old one; a new state forgets it");
	{
		std::atomic<bool>          stop{ false };
		std::atomic<std::uint64_t> bad{ 0 }, seen{ 0 };
		std::thread                reader([&] {
			while (!stop) {
				source.Want();
				if (const auto v = source.Latest()) {
					bad += v->Sites().size() != 10 || !v->Find(state.sites.entries[1].site.identity);
					++seen;
				}
			}
		});
		const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(20);
		for (std::uint32_t i = 0; seen < 1000 && std::chrono::steady_clock::now() < until; ++i) source.Frame(state, &store, i, 1);
		stop = true;
		reader.join();
		Check(bad == 0 && seen >= 1000, "map: a reader on another thread while views are made");
	}
	MapSource off;
	off.Start(nullptr);
	off.Want();
	off.Frame(state, &store, 1, 1);
	Check(!off.Latest(), "map: no engine, no view");
}

static void TestTrips()
{
	World w;
	w.Make(0x1001, game::kType_Planet);
	w.Make(0x1002, game::kType_Planet);
	w.Make(0x9000, game::kType_Worldspace);
	auto         owned = std::make_unique<save::State>();
	save::State& state = *owned;
	state.plugins.Set({ "Starfield.esm" });
	auto& entries = state.sites.entries;
	entries = { Make(1, 0x1002, kKnown | kSite_Protected), Make(2, 0x1002, kKnown | kSite_Gone), Make(3, 0x1002, kSite_Visited), Make(4, 0x1002, kKnown | kSite_NoPosition),
		Make(5, 0x1003, kKnown), Make(6, 0x1002, kSite_Examined | kSite_Travel), Make(7, 0x9000, kKnown), Make(8, 0x1002, kKnown) };
	entries[7].site.longitude = std::numeric_limits<double>::quiet_NaN();
	Traveler          t;
	static World*     world = nullptr;
	const std::size_t kMain = 11;
	world = &w;
	std::uint64_t ms = 5000;
	t.Start();
	Check(!t.Ask(1, 1) && t.Says() == TripSays::Off, "trip: refused while there is no landing call");
	t.Open(w.Forms(), w.Land(), [](std::uint32_t thread) { world->charged += thread == 11; });
	const auto frame = [&](std::uint32_t stamp = 1) { t.Frame(state, stamp, ms += 16); };
	const auto drain = [&](std::uint32_t stamp = 1) { t.OnDrain(stamp, kMain); };
	const auto reset = [&] {
		w.calls.clear();
		w.charged = 0;
		w.player.b[game::kPlayer_TravelPending] = 0;
		SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_Body, 0x1001);
		g_log.clear();
	};
	const auto go = [&](std::uint64_t identity) {
		reset();
		const bool asked = t.Ask(identity, 1);
		drain();  // the frame job comes first
		const bool early = w.calls.empty();
		frame();
		drain();
		drain();
		return asked && early;
	};
	Check(go(1) && t.Says() == TripSays::Going && w.calls.size() == 1 && w.calls[0].body == 0x1002 && w.calls[0].lon == 0.5 && w.calls[0].lat == -0.25 && w.calls[0].marker == 0 && !w.calls[0].ship &&
	          w.calls[0].mode == 0 && w.charged == 1 && Logged("LS travel site=0000000000000001 lands: body=4098 from=4097") && Logged("LS travel site=0000000000000001 ok: going"),
		"trip: a discovered site: one landing at the entry's place with cow's arguments, from the drain, and travel time is told");
	Check(go(2) && t.Says() == TripSays::Going && w.calls.size() == 1, "trip: a gone site is a target like any other");
	Check(go(6) && t.Says() == TripSays::Going && w.calls.size() == 1, "trip: so is one that was only examined");
	const auto refused = [&](std::uint64_t identity, TripSays says) { return go(identity) && t.Says() == says && w.calls.empty() && w.charged == 0 && Logged(" refused: "); };
	Check(refused(3, TripSays::NotKnown), "trip: an entry without flag 512 is refused");
	Check(refused(4, TripSays::NoPlace) && refused(5, TripSays::NoPlace) && refused(7, TripSays::NoPlace) && refused(8, TripSays::NoPlace) && refused(99, TripSays::Unknown),
		"trip: refused without a position, with a planet that is not there or no planet, with a number that is none, and for no entry");

	// The ship.
	w.inShip = true;
	const bool landed = go(1) && t.Says() == TripSays::Going;
	w.docked = true;
	const bool landedDocked = go(1) && t.Says() == TripSays::Going;  // on the ground it counts as docked too
	w.inSpace = true;
	const bool dock = refused(1, TripSays::Docked);
	w.jumps = true;
	const bool jump = refused(1, TripSays::Jumps);
	w.jumps = w.docked = false;
	const bool space = go(1) && t.Says() == TripSays::Going && w.calls.size() == 1;
	w.inShip = w.inSpace = false;
	Check(landed && landedDocked && dock && jump && space, "trip: from the ship on the ground and in space; refused in a grav jump and docked in space");

	// The game's answers.
	w.nextCell = w.nullCell;
	const bool noCell = go(1) && t.Says() == TripSays::Refused && w.calls.size() == 1 && w.charged == 0 && Logged("no cell");
	w.nextCell = 0x1234;
	w.requests = false;
	const bool noRequest = go(1) && t.Says() == TripSays::Refused && w.charged == 0 && Logged("no travel request");
	w.requests = true;
	w.setsBody = 0x1001;
	const bool otherBody = go(1) && t.Says() == TripSays::Refused && Logged("body not set");
	w.setsBody = 0;
	Check(noCell && noRequest && otherBody, "trip: what Land answers decides: no cell, no travel request and another body are refusals, and cost no time");

	// Busy: each reason alone holds the call back; it runs when the last is gone.
	reset();
	bool       waits = t.Ask(2, 1) && !t.Ask(1, 1) && t.Says() == TripSays::Waits;
	const auto held = [&] {
		drain();
		return w.calls.empty() && t.Says() == TripSays::Waits;
	};
	frame();
	w.player.b[game::kPlayer_TravelPending] = 1;
	waits &= held();
	w.player.b[game::kPlayer_TravelPending] = 0;
	SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_LockOwner, 5);
	waits &= held();
	SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_LockOwner, 0);
	SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_LockWord, 0x00400000);
	waits &= held();
	SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_LockWord, 0x3);  // readers only
	w.pPlayer = nullptr;
	waits &= held();
	w.pPlayer = &w.player;
	w.pPlanetState = nullptr;
	waits &= held();
	w.pPlanetState = &w.planetState;
	SetLe<std::uint64_t>(w.player.b + game::kRef_Cell, 0);
	waits &= held();
	SetLe(w.player.b + game::kRef_Cell, reinterpret_cast<std::uint64_t>(&w.cell));
	drain();
	Check(waits && w.calls.size() == 1 && t.Says() == TripSays::Going && Logged("tries=6"), "trip: held back while a travel request, a writer of the planet state or no world is there; a second one is not taken");
	reset();
	w.player.b[game::kPlayer_TravelPending] = 1;
	const bool asked = t.Ask(1, 1);
	frame();
	ms += Traveler::kPatienceMs - 100;
	frame();
	drain();
	const bool patient = t.Says() == TripSays::Waits;
	ms += 200;
	frame();
	w.player.b[game::kPlayer_TravelPending] = 0;
	drain();
	Check(asked && patient && t.Says() == TripSays::Busy && w.calls.empty(), "trip: given up after 30 s of a busy game, and not made later");

	// A load between any two steps.
	reset();
	bool loaded = t.Ask(1, 1);
	frame(2);
	loaded &= t.Says() == TripSays::Loaded && t.Ask(1, 2);
	frame(2);
	drain(3);
	loaded &= t.Says() == TripSays::Loaded && t.Ask(1, 3);
	frame(3);
	frame(4);
	drain(4);
	Check(loaded && t.Says() == TripSays::Loaded && w.calls.empty(), "trip: a load ends it at each step");
}

void TestMap()
{
	TestMapView();
	TestTrips();
}
