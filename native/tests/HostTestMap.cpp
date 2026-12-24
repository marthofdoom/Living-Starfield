// The map's view and the trip to a site on Linux (Docs/PLAN-STARTER.md 6.6, 12.1 item 12). The markers of rebuilt sites are in
// HostTestSites.cpp.
#include "HostTest.h"

#include "MapView.h"
#include "Notice.h"
#include "Travel.h"

#include <algorithm>
#include <atomic>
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
		alignas(8) std::uint8_t b[0x1000] = {};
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
		// The engine's travel rules. References are counted, courses too; `trace` is the order of the calls.
		Form                                           grav, controls, lastShip;
		void*                                          pControls = &controls;
		void*                                          pGrav = &grav;
		std::uint32_t                                  handle = 0x4711, mask = 0xFFFFFFFF, add = 0, verdict = 0, here = 0, legs = 1, star = 7, legStar = 7, fuel = 12, paid = 0;
		std::uint32_t                                  explored = 3, exploredFuel = 20;  // the verdict and the fuel of a course through explored systems only
		std::int32_t                                   power = 3;
		std::uint8_t                                   cruise = 0;
		bool                                           allowed = true, open = true, lastDocked = false, incursion = false, noShip = false, keepsPlace = false, holds = true;
		std::string                                    words;    // of the engine's refusal
		int                                            refs = 0, courses = 0, texts = 0, badCalls = 0;
		std::string                                    trace, events;
		float                                          lightYears = 0;
		travel::Steps                                  steps;
		const char *                                   tClosed = "closed!", *tIncursion = "incursion!", *tJump = "no jumps!", *tFar = "no far travel!", *tPower = "no power!";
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
		travel::RuleEngine Rules();
	};
	World* g_w = nullptr;
	void (*g_inLand)() = nullptr;  // what the engine might run inside Land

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
		e.canHoldSaves = holds;
		e.land = [](travel::LandOut* out, std::uint32_t body, const double* coords, std::uint32_t marker, bool ship, std::int32_t mode) {
			World& w = *g_w;
			w.calls.push_back({ body, marker, coords[0], coords[1], ship, mode, w.charged });
			w.trace += "Land ";
			if (g_inLand) g_inLand();
			out->cell = w.nextCell;
			SetLe(w.planetState.b + game::kPlanetState_Body, w.setsBody ? w.setsBody : body);
			if (!w.keepsPlace) SetLe(w.planetState.b + game::kPlanetState_Place, coords[0]);
			w.player.b[game::kPlayer_TravelPending] = w.requests;
			return out;
		};
		return e;
	}

	// The engine's side of travel/Rules.h. A course: 0xF0 bytes, whose list of legs the engine makes and frees.
	bool EngineAllows(std::uint32_t body, bool notDocked, bool surface, void* text)
	{
		World& w = *g_w;
		w.trace += "allowed ";
		auto* const t = static_cast<std::uint8_t*>(text);
		w.badCalls += body != 0x1002 || notDocked || surface != (w.inShip && w.inSpace && w.here == body) || t[0] != 0 || t[0xC] != 1 || t[0xD] != 0;
		if (!w.allowed) {
			SetLe<std::uint16_t>(t + 0xC, static_cast<std::uint16_t>(w.words.size() + 1));
			if (w.words.size() + 1 > 0xC) {
				char* const far = new char[w.words.size() + 1];
				std::strcpy(far, w.words.c_str());
				SetLe(t, reinterpret_cast<std::uint64_t>(far));
				++w.texts;
			} else {
				std::strcpy(static_cast<char*>(text), w.words.c_str());
			}
		}
		return w.allowed;
	}
	std::uint32_t EngineAdds(void* course, std::uint32_t body)
	{
		World& w = *g_w;
		auto* const c = static_cast<std::uint8_t*>(course);
		const auto  mode = game::At<std::uint32_t>(c, 0x68);
		w.trace += mode == 2 ? "add2 " : "add ";
		w.badCalls += body != 0x1002 || w.courses != static_cast<int>(mode);
		if (w.add == 0 && w.legs) {
			auto* const legs = new std::uint8_t[0x28 * w.legs]();
			SetLe(legs + 0x28 * (w.legs - 1), w.legStar);
			SetLe(legs + 0x28 * (w.legs - 1) + 4, body);
			for (std::uint32_t i = 0; i < w.legs; ++i) legs[0x28 * i + 8] = i + 1 < w.legs || (mode == 2 ? w.explored : w.verdict) == 0;
			SetLe(c + 0x28, w.legs);
			SetLe(c + 0x30, reinterpret_cast<std::uint64_t>(legs));
		}
		return w.add;
	}
	void* EngineCosts(void* course)
	{
		auto* const c = static_cast<std::uint8_t*>(course);
		const bool  second = game::At<std::uint32_t>(c, 0x68) == 2;
		g_w->trace += second ? "cost2 " : "cost ";
		SetLe(c + 0x78, g_w->lightYears);
		SetLe(c + 0x74, second ? g_w->exploredFuel : g_w->fuel);
		SetLe(c + 0xE8, second ? g_w->explored : g_w->verdict);
		return nullptr;
	}
	// The copy takes the legs and counts again: the first course then costs what the second one does.
	void* EngineCopies(void* to, const void* from)
	{
		World& w = *g_w;
		w.trace += "copy ";
		w.badCalls += w.courses != 2 || game::At<std::uint32_t>(to, 0x68) != 1 || game::At<std::uint32_t>(from, 0x68) != 2 || game::At<std::uint32_t>(from, 0xE8) != 0;
		delete[] game::At<std::uint8_t*>(to, 0x30);
		const auto  legs = game::At<std::uint32_t>(from, 0x28);
		auto* const copy = new std::uint8_t[0x28 * legs];
		std::memcpy(copy, game::At<const std::uint8_t*>(from, 0x30), 0x28 * legs);
		SetLe(static_cast<std::uint8_t*>(to) + 0x30, reinterpret_cast<std::uint64_t>(copy));
		w.fuel = w.exploredFuel;
		w.verdict = w.explored;
		EngineCosts(to);
		return to;
	}
	void EnginePays(void* ship, const void* cost)
	{
		g_w->trace += "pay ";
		g_w->badCalls += ship != &g_w->ship || g_w->courses != 1;
		g_w->paid += game::At<std::uint32_t>(cost, 4);
	}
	// The two kinds of event behind a landing that worked: "jump<step>", "far<step>", each with its places.
	void Event(const char* kind, std::uint32_t step, void* ship, void* from, void* to)
	{
		World&     w = *g_w;
		const auto id = [](void* form) { return form ? std::to_string(game::At<std::uint32_t>(form, game::kForm_Id)) : std::string("-"); };
		w.badCalls += ship != &w.ship || w.calls.size() != 1 || (w.steps.pay && w.trace.find("pay ") == std::string::npos && w.paid == 0);
		w.events += kind + std::to_string(step) + ":" + id(from) + ">" + id(to) + " ";
	}
	travel::RuleEngine World::Rules()
	{
		g_w = this;
		steps.ok = true;
		steps.allowed = reinterpret_cast<std::uintptr_t>(&EngineAllows);
		steps.orbit = steps.allowed;
		steps.add = reinterpret_cast<std::uintptr_t>(&EngineAdds);
		steps.cost = reinterpret_cast<std::uintptr_t>(&EngineCosts);
		steps.pay = reinterpret_cast<std::uintptr_t>(&EnginePays);
		grav.b[game::kForm_Type] = 0x6D;
		travel::RuleEngine e;
		e.follow = [] { return g_w->steps; };
		e.open = [](std::uint32_t body, bool surface) { return g_w->trace += "open ", g_w->badCalls += body != 0x1002 || !surface, g_w->open; };
		e.orbitControl = [](void* c, std::uint32_t mask) { return g_w->trace += "orbit ", g_w->badCalls += c != &g_w->controls || mask != 0x100, (g_w->mask & mask) != 0; };
		e.travelControl = [](void* c, std::uint32_t mask) { return g_w->badCalls += c != &g_w->controls || (mask != 0x4000 && mask != 0x8000), (g_w->mask & mask) != 0; };
		e.makeCourse = [](void* course) -> void* {
			auto* const c = static_cast<std::uint8_t*>(course);
			for (int i = 0; i < 0xF0; ++i) g_w->badCalls += c[i] != 0;
			g_w->badCalls += reinterpret_cast<std::uintptr_t>(course) % 16 != 0;
			SetLe(c, g_w->star);
			SetLe(c + 4, g_w->here);
			SetLe<std::uint32_t>(c + 0x68, 1);
			return ++g_w->courses, course;
		};
		e.endCourse = [](void* course) -> void* { return delete[] game::At<std::uint8_t*>(course, 0x30), --g_w->courses, nullptr; };
		e.costCourse = &EngineCosts;
		e.addBody = &EngineAdds;
		e.copyCourse = &EngineCopies;
		e.undock = [](void* ship) { g_w->trace += "undock ", g_w->badCalls += ship != &g_w->lastShip; };
		e.homeShip = [](bool keepOwner) { g_w->trace += "home ", g_w->badCalls += keepOwner || !g_w->calls.empty(); };
		e.formOfBody = [](std::uint32_t body) -> void* { return g_w->Forms().lookupForm(body); };
		e.gravJumpEvent = [](std::uint32_t step, void* ship, void* to) { Event("jump", step, ship, nullptr, to); };
		e.farTravelSource = []() -> void* { return &g_w->file; };
		e.farTravelVtable = &file;
		e.sendEvent = [](void* source, void* carrier) {
			g_w->badCalls += source != &g_w->file || game::At<void*>(carrier, 0) != &g_w->file || game::At<void*>(carrier, 0x10) != source;
			void* const event = game::At<void*>(carrier, 8);
			Event("far", game::At<std::uint32_t>(event, 0x18), game::At<void*>(event, 0), game::At<void*>(event, 8), game::At<void*>(event, 0x10));
		};
		e.payingShip = [](void** out) { return *out = g_w->noShip ? nullptr : &g_w->ship, g_w->refs += !g_w->noShip, out; };
		e.refOfHandle = [](void** out, const std::uint32_t* handle) { return g_w->badCalls += handle != &g_w->handle, *out = g_w->handle ? &g_w->lastShip : nullptr, g_w->refs += *out != nullptr, out; };
		e.release = [](void* ref) { g_w->badCalls += ref != &g_w->ship && ref != &g_w->lastShip, --g_w->refs; };
		e.freeText = [](void* text) { delete[] static_cast<char*>(text), --g_w->texts; };
		e.incursion = [](std::uint32_t body) { return g_w->badCalls += body != g_w->here, g_w->incursion; };
		e.shipPart = [](void* ship, void* value) -> void* { return g_w->badCalls += ship != &g_w->ship || (value && value != &g_w->grav), value; };
		e.power = [](void*) { return g_w->power; };
		e.currentBody = [](std::uint32_t* out) { return *out = g_w->here, out; };
		e.shipOf = [](void* player, bool any) -> void* { return player == g_w->pPlayer && any && g_w->inShip ? &g_w->ship : nullptr; };
		e.inSpace = [](void* ship, bool any) { return ship == &g_w->ship && !any && g_w->inSpace; };
		e.jumps = [](void* ship) { return ship == &g_w->ship && g_w->jumps; };
		e.docked = [](void* ship) { return ship == &g_w->ship ? g_w->docked : (ship == &g_w->lastShip && g_w->lastDocked); };
		e.player = &pPlayer;
		e.controls = &pControls;
		e.lastShip = &handle;
		e.cruise = &cruise;
		e.gravPart = &pGrav;
		e.closed = &tClosed;
		e.incursionText = &tIncursion;
		e.gravJump = &tJump;
		e.farTravel = &tFar;
		e.noPower = &tPower;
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
	// The names of the frame job's own table count; the state's belongs to the lock, and a save may add to it at any time.
	save::PlugTable names;
	names.Set({ "Starfield.esm", "Gone.esm" });
	state.plugins.Set({ "Not to be read.esm" });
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
	const MapView                  view(state, names, forms, &store, 4321, 9);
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
	const MapView bare(state, names, forms, nullptr, 1, 1);
	Check(bare.Sites().size() == kSites && bare.Bodies().empty() && bare.OfBody(0x1003).empty() && bare.HeldBy(3).size() == view.HeldBy(3).size(), "map: without the world's tables the sites are there, by holder and condition");

	// The source: made when wanted, old views stay whole, a new state forgets it.
	MapSource source;
	source.Start(&forms);
	source.Frame(state, names, &store, 1, 1);
	const bool none = !source.Latest();
	source.Want();
	source.Frame(state, names, &store, 2, 1);
	const auto first = source.Latest();
	source.Frame(state, names, &store, 3, 1);
	const bool same = first && first == source.Latest() && first->Hour() == 2;
	state.sites.entries.resize(10);
	source.Want();
	source.Frame(state, names, &store, 4, 1);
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
		for (std::uint32_t i = 0; seen < 1000 && std::chrono::steady_clock::now() < until; ++i) source.Frame(state, names, &store, i, 1);
		stop = true;
		reader.join();
		Check(bad == 0 && seen >= 1000, "map: a reader on another thread while views are made");
	}
	MapSource off;
	off.Start(nullptr);
	off.Want();
	off.Frame(state, names, &store, 1, 1);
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
	// The names of the frame job's own table count; the state's belongs to the lock, and a save may add to it at any time.
	save::PlugTable names;
	names.Set({ "Starfield.esm" });
	state.plugins.Set({ "Not to be read.esm" });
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
	t.Open(w.Forms(), w.Land(), w.Rules(), [](std::uint32_t thread) { world->charged += thread == 11; });
	const auto frame = [&](std::uint32_t stamp = 1) { t.Frame(state, names, stamp, ms += 16); };
	const auto drain = [&](std::uint32_t stamp = 1) { t.OnDrain(stamp, kMain); };
	const auto reset = [&] {
		w.calls.clear();
		w.charged = 0;
		w.paid = 0;
		w.trace.clear();
		w.events.clear();
		SetLe(w.planetState.b + game::kPlanetState_Place, 9.0);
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

	// The order of the star map: asked, the course, its cost; the ship leaves, the cost once more, Land, and only then the fuel.
	const auto clean = [&] { return w.refs == 0 && w.courses == 0 && w.texts == 0 && w.badCalls == 0; };
	const auto made = [&](std::uint32_t paid) { return t.Says() == TripSays::Going && w.calls.size() == 1 && w.charged == 1 && w.paid == paid && clean(); };
	w.here = 0x1001;
	Check(go(1) && made(12) && w.trace == "allowed open add cost home cost Land pay " && Logged("lands: body=4098 from=4097 fuel=12 tries=0"), "rules: on foot: the game is asked, the course is made, and the fuel is paid once, after the landing");
	w.lastDocked = true;
	Check(go(1) && made(12) && w.trace == "allowed open add cost home undock cost Land pay ", "rules: the last ship leaves its dock before the landing, the cost is worked out again behind it");
	w.lastDocked = false;
	// Who listens to the star map's trips hears of ours: far travel inside a system, from where the player was, and a grav jump.
	bool told = go(1) && made(12) && w.events == "far0:4097>4098 far1:4097>4098 ";
	w.lightYears = 7.5f;
	told &= go(1) && made(12) && w.events == "jump0:->4098 jump2:->4098 ";
	w.lightYears = 0;
	Check(told, "rules: behind the payment the events of the star map: far travel begins and ends, or a grav jump does when the course has light years");
	w.handle = 0;
	Check(go(1) && made(12), "rules: no last ship: nothing to undock");
	w.handle = 0x4711;

	// Each refusal: nothing is landed, paid, charged or kept, and the player is told why.
	const auto no = [&](const char* why) { return go(1) && t.Says() == TripSays::Rules && w.calls.empty() && w.charged == 0 && w.paid == 0 && clean() && t.Why() == why && Logged(why); };
	w.allowed = false;
	bool game = true;
	for (const char* words : { "You cannot fast travel during combat!", "short", "exactly 11." }) {
		w.words = words;
		game &= no(words);
	}
	w.words.clear();
	game &= no("the game does not allow fast travel now") && w.trace == "allowed ";
	w.allowed = true;
	Check(game, "rules: the game's no comes with the game's own words, long or short; without any, with ours");
	w.open = false;
	const bool closed = no("closed!") && w.trace == "allowed open ";
	w.tClosed = nullptr;
	const bool ours = no("the place is closed to fast travel");
	w.tClosed = "closed!";
	w.open = true;
	Check(closed && ours, "rules: a body that is closed to fast travel");
	bool course = true;
	for (const auto& [add, why] : { std::pair{ 1u, "no course can be set to it" }, { 2u, "you are at that body already" }, { 3u, "no course can be set to it" }, { 4u, "no course can be set to it" }, { 5u, "no course can be set to it" }, { 6u, "closed!" } }) {
		w.add = add;
		course &= no(why) && w.trace == "allowed open add ";
	}
	w.add = 0;
	w.legs = 0;
	course &= no("no course can be set to it");
	w.legs = 1;
	w.noShip = true;
	course &= no("there is no ship for the trip") && w.trace == "allowed open add cost ";
	w.noShip = false;
	Check(course, "rules: each answer of the course that is no course");
	bool verdict = true;
	for (const auto& [v, why] : { std::pair{ 1u, "the ship holds too little fuel for the route" }, { 2u, "a jump of the route is out of the ship's range" }, { 3u, "the route leads through an unexplored system" }, { 4u, "no course can be set to it" } }) {
		w.verdict = v;
		verdict &= no(why) && w.trace == "allowed open add cost add2 cost2 ";
	}
	w.verdict = 0;
	Check(verdict, "rules: too little fuel, out of range, an unexplored system on the way; the course through explored systems fails too, and the first one's reason stands");
	// As 0x16BAD0E to 0x16BADA6 has it: that course is tried only when the first fails, and is taken when it does not.
	bool explored = true;
	for (const std::uint32_t v : { 1u, 2u, 3u }) {
		w.verdict = v;
		w.explored = 0;
		w.fuel = 12;
		explored &= go(1) && made(20) && w.trace == "allowed open add cost add2 cost2 copy cost home cost Land pay " && Logged(" fuel=20 ");
	}
	w.verdict = 0;
	w.fuel = 12;
	explored &= go(1) && made(12) && w.trace == "allowed open add cost home cost Land pay ";
	w.legs = 3;
	w.verdict = 3;
	explored &= go(1) && made(20) && w.trace == "allowed open add cost add2 cost2 copy cost home cost Land pay ";
	w.legs = 1;
	w.explored = 3;
	w.verdict = 0;
	w.fuel = 12;
	Check(explored, "rules: a course that fails is tried through explored systems only, as the star map does, and that one's fuel is paid; a course that works is not");

	// The travel button's own tests (0x16BB6C0).
	const auto with = [&](std::uint32_t mask, std::uint32_t legStar) { w.mask = mask, w.legStar = legStar; };
	with(~0xC000u, 7);
	bool button = no("no far travel!");
	with(~0x8000u, 7);
	button &= no("no far travel!");
	with(~0x4000u, 7);
	button &= go(1) && made(12);
	with(~0xC000u, 8);
	button &= no("no jumps!");
	w.incursion = true;
	button &= no("incursion!");
	w.incursion = false;
	with(~0x8000u, 8);
	button &= go(1) && made(12);
	with(~0x4000u, 8);
	button &= go(1) && made(12);
	w.legs = 3;  // the last one counts
	with(~0xC000u, 8);
	button &= no("no jumps!");
	w.legs = 1;
	w.here = 0x1002;  // another place on the planet the player stands on: the button does not ask
	button &= go(1) && made(12);
	w.here = 0x1001;
	with(~0u, 7);
	Check(button, "rules: the travel controls: far travel inside a system, a grav jump or far travel to another, the incursion's words, and none of them for the planet the player is on");
	w.cruise = 1;
	bool power = go(1) && made(12);
	w.power = 0;
	power &= no("no power!");
	w.power = 3;
	w.grav.b[game::kForm_Type] = 0x6C;
	power &= no("no power!");
	w.grav.b[game::kForm_Type] = 0x6D;
	w.cruise = 0;
	Check(power, "rules: cruising needs power in the grav drive");

	// The ship. In the orbit of that very body it is the landing from the ship: no course and no fuel.
	w.inShip = true;
	w.docked = true;
	const bool ground = go(1) && made(12);  // on the ground it counts as docked too
	w.inSpace = true;
	const bool space = go(1) && made(12);   // docked in space, bound for elsewhere: the game's own test says no, here it says yes
	w.jumps = true;
	const bool jump = no("the ship is in a grav jump") && w.trace.empty();
	w.jumps = false;
	w.here = 0x1002;
	w.allowed = false;  // docked, space combat, hostiles near, a script's lock: the game tells, and nothing else is asked
	bool locks = true;
	for (const char* words : { "You cannot travel while ship is docked.", "locked" }) {
		w.words = words;
		locks &= no(words) && w.trace == "allowed ";
	}
	w.words.clear();
	w.allowed = true;
	const bool station = go(1) && made(0) && w.trace == "allowed orbit open Land ";  // the ship says docked, the game does not mind
	w.docked = false;
	const bool orbit = go(1) && made(0) && w.trace == "allowed orbit open Land " && Logged("orbit fuel=0") && w.events.empty();
	const travel::Steps own = w.steps;  // what a mod did to the star map's call and branch is not the surface map's
	w.steps.allowed = 0;
	w.steps.answer = travel::Steps::Answer::Always;
	w.allowed = false;
	const bool apart = no("the game does not allow fast travel now") && w.trace == "allowed ";
	// A mod that takes the game's limits away for both: Starfield Engine Fixes' function says yes, asks nobody and touches nothing.
	const auto yes = reinterpret_cast<std::uintptr_t>(+[](std::uint32_t, bool, bool, void*) { return g_w->trace += "yes ", true; });
	w.steps = own;
	w.steps.allowed = w.steps.orbit = yes;
	w.docked = true;
	const bool lifted = go(1) && made(0) && w.trace == "yes orbit open Land ";
	w.docked = false;
	w.here = 0x1001;
	const bool liftedCourse = go(1) && made(12) && w.trace == "yes open add cost home cost Land pay ";
	w.here = 0x1002;
	w.steps.orbit = own.orbit;  // for the star map only
	const bool half1 = no("the game does not allow fast travel now") && w.trace == "allowed ";
	Check(lifted && liftedCourse && half1, "rules: a mod that lifts the limits lifts them for our trips, over a course and from the orbit; one that lifts them for the star map only does so for the course only");
	w.allowed = true;
	w.steps = own;
	w.mask = ~0x100u;
	const bool off = no("travel is switched off now");
	w.mask = ~0u;
	w.open = false;
	const bool shut = no("closed!");
	w.open = true;
	w.inShip = w.inSpace = false;
	w.here = 0x1001;
	Check(ground && space && jump && locks && station && orbit && apart && off && shut,
		"rules: refused in a grav jump; in the orbit of the body the game is asked for a landing, as the surface map asks, then the orbit control: no course, no fuel");

	// A mod's patch, as FollowRules reads it (HostTestRules.cpp).
	const travel::Steps vanilla = w.steps;
	w.steps.pay = 0;
	const bool free = go(1) && made(0) && w.trace == "allowed open add cost home cost Land " && Logged("nothing is paid");
	w.steps = vanilla;
	w.steps.pay = reinterpret_cast<std::uintptr_t>(+[](void*, const void*) { g_w->paid += 1000; });
	const bool dear = go(1) && made(1000);
	w.steps = vanilla;
	w.steps.cost = 0;
	w.verdict = 2;
	const bool range = go(1) && made(12) && w.trace == "allowed open add add2 cost2 home cost Land pay ";  // the one behind the undocking is another call of the star map
	w.steps = vanilla;
	w.verdict = 0;
	w.steps.add = 0;
	const bool noAdd = no("no course can be set to it");
	w.steps = vanilla;
	w.allowed = false;
	w.steps.allowed = 0;
	const bool skipped = go(1) && made(12) && w.trace == "open add cost home cost Land pay ";
	w.steps = vanilla;
	w.steps.answer = travel::Steps::Answer::Always;
	const bool always = go(1) && made(12);
	w.allowed = true;
	w.steps.answer = travel::Steps::Answer::Never;
	const bool never = no("the game does not allow fast travel now");
	w.steps = vanilla;
	Check(free && dear && range && noAdd && skipped && always && never, "rules: each step a mod took out or led elsewhere is out or elsewhere for our trips too");
	const auto               notices = [&] {
		notice::Reset();
		return notice::Frame(1), g_log.clear();
	};
	notices();
	w.steps.ok = false;
	const bool changed = no("another mod has changed the game's travel code") && w.trace.empty();
	g_log.clear();
	notice::Frame(1);
	const bool toldChanged = Logged(notice::Text(notice::kFault_TripRules));
	w.steps = vanilla;
	Check(changed && toldChanged, "rules: code that is not understood: nothing of the engine is called, and the player is told");

	// The game's answers.
	notices();
	w.nextCell = w.nullCell;
	w.setsBody = 0x1001;  // it left the planet alone
	w.keepsPlace = true;
	const bool noCell = go(1) && t.Says() == TripSays::Refused && w.calls.size() == 1 && w.charged == 0 && w.paid == 0 && clean() && Logged("no cell") && w.events.empty() && w.trace == "allowed open add cost home cost Land ";
	w.nextCell = 0x1234;
	w.requests = false;
	const bool noRequest = go(1) && t.Says() == TripSays::Refused && w.charged == 0 && w.paid == 0 && Logged("no travel request");
	w.requests = true;
	const bool otherBody = go(1) && t.Says() == TripSays::Refused && w.paid == 0 && Logged("body not set");
	g_log.clear();
	notice::Frame(1);
	const bool quiet = !Logged("Living Starfield:");
	Check(noCell && noRequest && otherBody && quiet, "trip: what Land answers decides: no cell, no travel request and another body are refusals, and cost no fuel and no time");
	// It refused after it had set the planet: by the body alone, by the place on the same body alone.
	const auto half = [&] {
		notices();
		const bool says = go(1) && t.Says() == TripSays::Halfway && w.charged == 0 && w.paid == 0 && clean() && Logged("LS !!!! the landing was refused after the game had set body");
		g_log.clear();
		notice::Frame(1);
		return says && Logged(notice::Text(notice::kFault_TripHalfway));
	};
	w.requests = false;
	w.setsBody = 0;
	const bool body = half();
	const bool untold = w.player.b[0xF64] == 0;  // no route for a message: a block nobody hears of is none
	w.setsBody = 0x1001;
	w.keepsPlace = false;
	const bool place = half();
	w.setsBody = 0;
	w.requests = true;
	Check(body && place, "trip: a refusal that leaves the planet changed is a fault: the log tells what was before, and the player gets a message");
	{
		// The game's own switch then: bit 0 of the player's +0xF64. It lasts as long as its cause, and the player hears of it all the while.
		static std::vector<std::string> said;
		static void*                    someone = &w;
		const auto                      route = [&] {
			notice::Reset();
			notice::Route r;
			r.makeString = [](void** slot, const char* text, bool) -> void* { return *slot = const_cast<char*>(text), slot; };
			r.source = []() -> void* { return nullptr; };
			r.send = [](void*, notice::Carrier* c) { said.emplace_back(static_cast<const char*>(c->event->text)); };
			r.release = [](void**) {};
			r.player = &someone;
			notice::SetRoute(r);
			said.clear();
		};
		std::uint8_t&  bits = w.player.b[0xF64];
		travel::World  at{ 1, 1 };
		std::uint64_t  now = 1000;
		const auto     step = [&](std::uint64_t later = 16) {
			t.Watch(at, now += later);
			notice::Frame(at.loads);
		};
		const auto open = [&] { t.Open(w.Forms(), w.Land(), w.Rules(), [](std::uint32_t thread) { world->charged += thread == 11; }); };
		// Fails from the player's place 0x1001, with `was` in the byte before.
		const auto fails = [&](std::uint8_t was, std::uint32_t here = 0x1001) {
			t.Start();
			open();
			route();
			w.here = here;
			bits = was;
			step();
			w.requests = false;
			const bool ok = go(1) && t.Says() == TripSays::Halfway;
			w.requests = true;
			step();
			return ok;
		};
		// A trip that starts from where things are now, and the arrival.
		const auto again = [&](std::uint64_t identity) {
			w.calls.clear();
			w.trace.clear();
			w.paid = 0;
			const bool ok = t.Ask(identity, 1);
			frame();
			drain();
			return ok && t.Says() == TripSays::Going && clean() && w.player.b[game::kPlayer_TravelPending] == 1;
		};
		const auto arrive = [&](std::uint32_t body) {
			w.here = body;
			w.player.b[game::kPlayer_TravelPending] = 0;
		};
		const std::string held = notice::Text(notice::kFault_TripHoldsSaves), bad = notice::Text(notice::kFault_TripHalfway);
		const auto        told = [&](const std::string& what, std::size_t times) { return static_cast<std::size_t>(std::count(said.begin(), said.end(), what)) == times && said.size() == times; };

		bool ok = untold && fails(0x6) && bits == 0x7 && told(held, 1) && Logged("; saves are off from now on, until a later trip arrives, another save is loaded or a script allows them");
		w.holds = false;
		ok &= fails(0) && bits == 0 && told(bad, 1) && Logged("the game still makes them");
		w.holds = true;
		ok &= fails(0x1) && Logged("; a script holds the saves already; one made after it allows them again is a bad one") && !Logged("saves are off from now on");
		ok &= !Logged("until then") && !Logged("no save until");
		Check(ok, "halfway: saves are stopped with the game's own switch, not when it is not there or when nobody can be told; the message and the log say which, and promise nothing a script can undo");

		ok = fails(0x4) && bits == 0x5;
		for (int i = 0; i < 50; ++i) step();
		ok &= bits == 0x5 && told(held, 1) && again(1);
		step();
		ok &= bits == 0x5;  // under way
		arrive(0x1002);
		step();
		ok &= bits == 0x4 && Logged("is put right by a later trip: the game saves again");
		step(10 * travel::Halfway::kAgainMs);
		Check(ok && told(held, 1), "halfway: a later trip of ours that arrives gives the game its saves back, in the frame of the arrival, and the messages end");

		ok = fails(0) && bits == 1;
		SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_Body, 0x1003);  // the star map lands somewhere else
		SetLe(w.planetState.b + game::kPlanetState_Place, 2.0);
		w.player.b[game::kPlayer_TravelPending] = 1;
		step();
		ok &= bits == 1;
		arrive(0x1003);
		step();
		ok &= bits == 0;
		ok &= fails(0) && bits == 1;
		w.here = 0x1005;  // away through space, without a landing: the planet state still names the other body
		step();
		w.player.b[game::kPlayer_TravelPending] = 1;
		step();
		w.player.b[game::kPlayer_TravelPending] = 0;
		step();
		Check(ok && bits == 1, "halfway: so does one of the star map's; not one that leaves the planet state as it is");

		// Refused at another place of the body the player is at: the bodies say nothing then.
		ok = fails(0, 0x1002) && bits == 1;
		step();
		step();
		ok &= bits == 1;
		w.player.b[game::kPlayer_TravelPending] = 1;  // through a door
		step();
		w.player.b[game::kPlayer_TravelPending] = 0;
		step();
		ok &= bits == 1;
		w.player.b[game::kPlayer_TravelPending] = 1;
		SetLe(w.planetState.b + game::kPlanetState_Place, 3.0);
		step();
		ok &= bits == 1;
		w.player.b[game::kPlayer_TravelPending] = 0;
		step();
		ok &= bits == 0;
		ok &= fails(0, 0x1002) && bits == 1 && again(1);  // the same place, and this time it works
		arrive(0x1002);
		step();
		Check(ok && bits == 0, "halfway: refused on the player's own body: a trip that sets the place again ends it, a travel request that does not leaves it");

		// Whose bit it is.
		ok = fails(0x1) && bits == 1 && told(bad, 1) && again(1);
		arrive(0x1002);
		step();
		ok &= bits == 1 && Logged("is put right by a later trip") && !Logged("the game saves again");
		ok &= fails(0) && bits == 1;
		bits = 0x3;  // SetInChargen(true, true, false)
		step();
		ok &= Logged("a script holds the saves now as well") && again(1);
		arrive(0x1002);
		step();
		Check(ok && bits == 0x3, "halfway: a script's own bit stays, whether it was there before ours or came later");
		// Its hold ends while the fault is open: the game saves again, and the player hears of it at once, once.
		const auto again2 = [&] { return Logged("a script has allowed saves again: one made now is a bad one") && said.back() == bad; };
		ok = true;
		for (const int how : { 0, 1, 2 }) {  // there before the fault; taken over from us; set after another had been lifted
			ok &= fails(how == 0 ? 0x1 : 0) && bits == 1;
			if (how == 1) bits = 0x3;
			if (how == 2) {
				bits = 0;
				step();
				bits = 1;
			}
			step();
			if (how != 1) step();  // one it took over may end in the very next frame
			const std::size_t heard = said.size();
			ok &= how == 2 || !again2();
			g_log.clear();
			bits &= 0xFE;
			step();
			ok &= again2() && said.size() == heard + 1;
			g_log.clear();
			for (int i = 0; i < 50; ++i) step();
			ok &= said.size() == heard + 1 && !Logged("a script has allowed saves");
			ok &= again(1);
			arrive(0x1002);
			step();
			ok &= Logged("is put right by a later trip") && (bits & 1) == 0;
		}
		// Before the first look behind the refusal.
		t.Start();
		open();
		route();
		w.here = 0x1001;
		bits = 1;
		step();
		w.requests = false;
		ok &= go(1) && t.Says() == TripSays::Halfway;
		w.requests = true;
		bits = 0;
		step();
		ok &= again2();
		// It ends in the frame of the arrival: nothing is bad any more.
		ok &= fails(0x1) && again(1);
		arrive(0x1002);
		bits = 0;
		step();
		ok &= Logged("is put right by a later trip") && !Logged("a script has allowed saves") && told(bad, 1);
		// Without the game's switch its byte says nothing.
		w.holds = false;
		ok &= fails(0x1) && bits == 1;
		bits = 0;
		step();
		ok &= !Logged("a script has allowed saves") && told(bad, 1);
		w.holds = true;
		Check(ok, "halfway: a script's hold that ends before the fault does is told of in the next frame, once, whenever it began; not when the trip has arrived");
		ok = fails(0) && bits == 1;
		bits = 0;  // SetInChargen(false, false, false)
		step();
		ok &= bits == 0 && Logged("a script has allowed saves again: one made now is a bad one") && said.size() == 2 && said.back() == bad;
		bits = 1;  // and later its own true
		step(travel::Halfway::kAgainMs);
		ok &= said.size() == 3 && said.back() == bad && again(1);
		arrive(0x1002);
		step();
		Check(ok && bits == 1, "halfway: a script that allows saves has its way, and the player hears that one made now is a bad one; what it sets later is its own");

		// Every few minutes, until it is over.
		ok = fails(0);
		for (std::uint64_t i = 0; i < 60; ++i) step(travel::Halfway::kAgainMs / 4);
		ok &= travel::Halfway::kAgainMs <= 300000 && told(held, 16) && bits == 1;
		w.player.b[game::kPlayer_TravelPending] = 1;  // a request that never ends does not silence it
		for (std::uint64_t i = 0; i < 4; ++i) step(travel::Halfway::kAgainMs / 4);
		w.player.b[game::kPlayer_TravelPending] = 0;
		Check(ok && told(held, 17), "halfway: the message comes again every three minutes while the saves are held");

		// Another world: the byte is the save's then, also when a script had set it there.
		ok = true;
		for (const std::uint8_t saved : { 0x0, 0x1 }) {
			ok &= fails(0) && bits == 1;
			++at.loads;
			SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_Body, 0x1001);
			SetLe(w.planetState.b + game::kPlanetState_Place, 9.0);
			bits = saved;
			step();
			ok &= bits == saved && Logged("is over: another world is there");
			step(10 * travel::Halfway::kAgainMs);
			ok &= bits == saved && told(held, 1);
		}
		ok &= fails(0) && bits == 1;
		t.OtherWorld();  // a reset, then the new game's script
		SetLe<std::uint64_t>(w.player.b + game::kRef_Cell, 0);
		bits = 0;
		step();
		bits = 1;
		SetLe(w.player.b + game::kRef_Cell, reinterpret_cast<std::uint64_t>(&w.cell));
		SetLe<std::uint32_t>(w.planetState.b + game::kPlanetState_Body, 0x1001);
		step();
		step();
		ok &= bits == 1 && Logged("is over: another world is there");
		Check(ok, "halfway: a load or a new game ends it, and the bit that is there then is not ours to clear");
		ok = fails(0) && bits == 1;
		++at.loads;  // the load failed: the old world is still there
		step();
		step(travel::Halfway::kAgainMs);
		ok &= bits == 1 && told(held, 2) && again(1);
		arrive(0x1002);
		step();
		Check(ok && bits == 0, "halfway: a load that failed leaves it as it was: the messages go on, and a later trip ends it");

		ok = fails(0x2) && bits == 3;
		t.GiveUp();
		ok &= bits == 2 && Logged("nobody would tell the player any more") && fails(1) && bits == 1;
		t.GiveUp();
		Check(ok && bits == 1, "halfway: when the frame job gives up, our bit goes and a script's stays");

		// A trip that waits then: the drain's seat is still there, and nobody would tell of a refusal halfway.
		ok = true;
		for (const bool posted : { false, true }) {
			t.Start();
			open();
			route();
			w.here = 0x1001;
			bits = 0;
			reset();
			w.requests = false;  // it would be refused halfway
			ok &= t.Ask(1, 1);
			if (posted) frame();
			ok &= t.Posted() == posted;
			t.GiveUp();
			ok &= !t.Posted() && t.Says() == TripSays::Off && t.Why() == "no trips to sites in this session" && Logged(" refused: no trips to sites in this session");
			drain();
			drain();
			ok &= w.calls.empty() && w.trace.empty() && bits == 0 && !t.Ask(1, 1) && t.Says() == TripSays::Off;
			w.requests = true;
		}
		Check(ok, "trip: when the frame job gives up, a trip that waits ends, asked or posted: the drain lands nowhere, no save block is set, and no other one is taken");
		// It gives up inside the landing call itself: the trip ends as the game answers, and a refusal halfway blocks no save.
		static Traveler* failing = nullptr;
		failing = &t;
		ok = true;
		for (const bool works : { true, false }) {
			t.Start();
			open();
			route();
			bits = 0;
			w.requests = works;
			g_inLand = [] { failing->GiveUp(); };
			ok &= go(1) && t.Says() == (works ? TripSays::Going : TripSays::Halfway) && w.calls.size() == 1 && bits == 0 && clean() && !t.Ask(1, 1);
			ok &= works || Logged("the game still makes them");
			g_inLand = nullptr;
			w.requests = true;
		}
		Check(ok, "trip: the frame job gives up inside the landing call: the trip ends as the game answers, and no save is blocked that nobody would tell of");
		// Wishes on another thread meanwhile: none is left waiting.
		ok = true;
		for (int round = 0; round < 2000; ++round) {
			t.Start();
			open();
			std::atomic<bool> ready{ false };
			std::thread       asks([&] {
                ready = true;
                t.Ask(1, 1);
            });
			while (!ready) {
			}
			t.GiveUp();
			asks.join();
			ok &= !t.Posted() && t.Says() != TripSays::Waits && !t.Ask(1, 1);
			g_log.clear();
		}
		Check(ok, "trip: a wish on another thread while the frame job gives up is not taken or ends; none is left waiting (2,000 times)");
		notice::Reset();
		t.Start();
		open();
		bits = 0;
		w.here = 0x1001;
	}

	// The engine runs the frame job, or another drain, inside Land: the trip is under way and stays so.
	static Traveler*     trip = nullptr;
	static save::State*  world2 = nullptr;
	static std::uint64_t late = 0;
	static bool          kept = false;
	trip = &t;
	world2 = &state;
	late = ms + 10 * Traveler::kPatienceMs;
	g_inLand = [] {
		trip->Frame(*world2, world2->plugins, 1, late);
		trip->Frame(*world2, world2->plugins, 2, late);
		trip->OnDrain(1, 11);
		kept = trip->Says() == TripSays::Waits && !trip->Ask(2, 1) && !trip->Posted();
	};
	const bool nested = go(1) && kept && made(12);
	g_inLand = nullptr;
	Check(nested, "trip: a frame job, a drain and a wish inside the landing call change nothing: one landing, one answer, one payment");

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
