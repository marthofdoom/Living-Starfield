// The world state on Linux: the tables over a stand-in for the engine's galaxy, the records on demand, the ticks through whole
// campaigns, the mission bodies, visits and the band (Docs/PLAN-STARTER.md 12.1 items 7 and 8).
#include "HostTest.h"
#include "HostTestCampaign.h"

#include "Clock.h"
#include "DataEpoch.h"
#include "SpineTables.h"
#include "Tunables.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>

using namespace ls;
using namespace ls::spine;
using namespace hosttest;
using save::SetLe;

namespace
{
	// ---------------------------------------------------------------- the engine's galaxy

	constexpr std::uint32_t kStarSystem = 0x00149F, kSettled = 0x061990, kTestType = 0x2235B6, kNoHumansWord = 0x1EF941;
	constexpr std::uint32_t kEarth = 0x05DEB5, kMars = 0x03F59A, kLuna = 0x05DEB6, kVectera = 0x03F59E, kTauCeti = 0x05E0A0, kSuvorov = 0x05E235, kFreya = 0x05E2DD, kPorrima = 0x05E3E6, kModBody = 0x05000800;
	constexpr std::uint32_t kBandForm = 0x12000805;
	constexpr double        kFar = std::numeric_limits<double>::max();

	struct Form
	{
		alignas(8) std::uint8_t b[0x300] = {};
	};
	struct Galaxy
	{
		std::map<std::uint32_t, std::unique_ptr<Form>>                    forms;
		std::map<std::uint32_t, std::vector<const void*>>                 words;  // keyword lists by form id
		std::map<std::uint32_t, std::uint32_t>                            star, parent, surface;
		std::map<std::uint32_t, float>                                    day;
		std::map<std::uint32_t, double>                                   place;  // by star, light-years on a line
		std::vector<std::unique_ptr<Form>>                                parts;
		std::vector<void*>                                                planets;
		std::vector<std::uint8_t>                                         stores = std::vector<std::uint8_t>(0x900);
		Form                                                              file, modFile, dlcFile, handler, planetState, galaxy, calendar, holder;
		bool                                                              modLoaded = true, dlcLoaded = false, badLock = false;
		int                                                               borrowed = 0, walks = 0;
		std::mutex*                                                       stateLock = nullptr;
		std::function<void(std::uint32_t)>                                onLookup;
		void*                                                             pGalaxy = &galaxy;
		void*                                                             pPlanetState = &planetState;
		void*                                                             pCalendar = &calendar;

		Form* Make(std::uint32_t id, std::uint8_t type)
		{
			auto f = std::make_unique<Form>();
			SetLe(f->b + game::kForm_Id, id);
			f->b[game::kForm_Type] = type;
			return (forms[id] = std::move(f)).get();
		}
		static void Point(void* at, std::size_t offset, const void* to) { SetLe(static_cast<std::uint8_t*>(at) + offset, reinterpret_cast<std::uint64_t>(to)); }
		void        Keywords(std::uint32_t id, std::initializer_list<std::uint32_t> list)
		{
			auto& w = words[id];
			w.clear();
			for (const std::uint32_t k : list) w.push_back(forms.count(k) ? forms[k].get() : Make(k, 4));
		}
		Form* Location(std::uint32_t id, std::initializer_list<std::uint32_t> list, const Form* above = nullptr)
		{
			Keywords(id, list);
			Form* const l = Make(id, game::kType_Location);
			SetLe(l->b + game::kLocation_KeywordCount, static_cast<std::uint32_t>(words[id].size()));
			Point(l->b, game::kLocation_Keywords, words[id].data());
			Point(l->b, game::kLocation_Parent, above);
			return l;
		}
		Form* Planet(std::uint32_t id, std::uint32_t itsStar, std::uint32_t itsParent, std::uint32_t system, bool noHumans = false, float itsDay = 24)
		{
			Form* const p = Make(id, game::kType_Planet);
			SetLe(p->b + game::kPlanet_Body, id);
			planets.push_back(p);
			star[id] = itsStar;
			parent[id] = itsParent;
			day[id] = itsDay;
			if (system) {
				// Two places between the surface and the system, as Starfield has them.
				const std::uint32_t at = 0x300000 + id % 0x10000;
				Location(at + 0x10000, {}, Location(at, { 0x1234 }, forms[system].get()));
				surface[id] = at + 0x10000;
			}
			if (noHumans) Keywords(id, { 0x1234, kNoHumansWord });
			return p;
		}

		explicit Galaxy(std::initializer_list<std::uint32_t> without = {})
		{
			std::strcpy(reinterpret_cast<char*>(file.b + game::kFile_Name), "Starfield.esm");
			std::strcpy(reinterpret_cast<char*>(modFile.b + game::kFile_Name), "Mod.esm");
			modFile.b[game::kFile_CompileIndex] = 5;
			std::strcpy(reinterpret_cast<char*>(dlcFile.b + game::kFile_Name), "ShatteredSpace.esm");
			dlcFile.b[game::kFile_CompileIndex] = 6;
			Location(0x100001, { kStarSystem, kSettled, 0x05BD8B });  // Sol: the United Colonies
			Location(0x100002, { kStarSystem });
			Location(0x100003, { kStarSystem, kSettled, 0x1E79B9 });  // the Freestar Collective
			Location(0x100004, { kStarSystem, kSettled });
			Location(0x100005, { kStarSystem });
			Location(0x100006, { kStarSystem });
			Location(0x100007, { kStarSystem, kTestType });
			Location(0x05000900, { kStarSystem });
			Planet(kEarth, 11, 11, 0x100001, true);
			Planet(kMars, 11, 11, 0x100001, false, 24 / 0.96f);
			Planet(kLuna, 11, kEarth, 0x100001, false, std::numeric_limits<float>::infinity());
			Planet(kVectera, 12, 0x200002, 0x100002, true, 153);
			Planet(0x200002, 12, 12, 0x100002, false, -5832);
			Planet(0x200003, 13, 13, 0x100003, false, 50);
			Planet(kTauCeti, 14, 14, 0x100004, true);
			Planet(kSuvorov, 15, 15, 0x100005, true);
			Planet(kFreya, 16, 16, 0x100006, true);
			Planet(kModBody, 17, 17, 0x05000900);
			Planet(kPorrima, 14, 14, 0x100004);  // the mark is on its location: the body carries none
			Planet(0x200010, 0, 0, 0x100001);    // no star
			Planet(0x200011, 11, 11, 0);         // no surface location
			Planet(0x200012, 18, 18, 0x100007);  // of a test system
			Form* const copy = Planet(0x200013, 11, 11, 0x100001);
			SetLe<std::uint32_t>(copy->b + game::kPlanet_Body, kMars);  // the engine's own copy
			day.erase(0x200003 + 0);
			day[0x200003] = 50;
			day.erase(kSuvorov);  // no orbit record
			for (const MissionRow& m : kMissions) {
				for (std::uint32_t q = 0; q < m.questCount; ++q) Make(m.quests[q].local, game::kType_Quest);
			}
			for (const FactionRow& f : kFactions) {
				if (f.form.local && std::strcmp(f.form.plugin, "Starfield.esm") == 0) Make(f.form.local, 0x0D);
			}
			Make(kBandForm, game::kType_Global);
			for (const std::uint32_t id : without) {
				std::erase(planets, forms.count(id) ? forms[id].get() : nullptr);
				forms.erase(id);
			}
			place = { { 11, 0 }, { 12, 5 }, { 13, 9 }, { 14, 12 }, { 15, 100 }, { 16, 104 }, { 17, 110 } };
			Point(stores.data(), game::kStores_Orbits, &holder);
		}
		void  Quest(std::uint32_t id, std::uint32_t flags) { SetLe(forms[id]->b + game::kQuest_Flags, flags); }
		void  On(std::uint32_t body) { SetLe(planetState.b + game::kPlanetState_Body, body); }
		float Band() { return game::At<float>(forms[kBandForm].get(), game::kGlobal_Value); }
		void  Touch()  // every call of the engine: no lock of ours held
		{
			if (stateLock) {
				const bool free = stateLock->try_lock();
				badLock |= !free;
				if (free) stateLock->unlock();
			}
		}
		spine::Engine Pointers();
	};
	Galaxy* g_galaxy = nullptr;

	spine::Engine Galaxy::Pointers()
	{
		g_galaxy = this;
		spine::Engine e;
		e.forms.dataHandler = handler.b;
		e.forms.lookupFile = [](void*, const char* name) -> void* {
			Galaxy& g = *g_galaxy;
			if (std::strcmp(name, "ShatteredSpace.esm") == 0) return g.dlcLoaded ? &g.dlcFile : nullptr;
			return std::strcmp(name, "Starfield.esm") == 0 ? &g.file : (std::strcmp(name, "Mod.esm") == 0 && g.modLoaded ? static_cast<void*>(&g.modFile) : nullptr);
		};
		e.forms.lookupForm = [](std::uint32_t id) -> void* {
			Galaxy& g = *g_galaxy;
			g.Touch();
			if (g.onLookup) g.onLookup(id);
			const auto f = g.forms.find(id);
			return f == g.forms.end() ? nullptr : f->second.get();
		};
		e.forms.fileOfId = [](void*, std::uint32_t id) -> void* {
			Galaxy& g = *g_galaxy;
			if ((id >> 24) == 6) return g.dlcLoaded ? &g.dlcFile : nullptr;
			return (id >> 24) == 0 ? &g.file : ((id >> 24) == 5 && g.modLoaded ? static_cast<void*>(&g.modFile) : nullptr);
		};
		e.forms.localToRuntime = [](void* f, std::uint32_t* id) { *id = (*id & 0xFFFFFF) | (f == &g_galaxy->modFile ? 0x05000000 : f == &g_galaxy->dlcFile ? 0x06000000 : 0); };
		e.walkForms = [](void*, std::uint8_t type, void* visitor) -> std::uint32_t {
			Galaxy& g = *g_galaxy;
			g.Touch();
			++g.walks;
			using Visit = std::uint32_t (*)(void*, void*);
			for (void* const p : g.planets) {
				if (type == game::kType_Planet && (*static_cast<Visit**>(visitor))[2](visitor, p) == 0) return 0;  // the engine calls the third function
			}
			return 1;
		};
		e.star = [](std::uint32_t* out, std::uint32_t body) {
			g_galaxy->Touch();
			*out = g_galaxy->star[body];
			return out;
		};
		e.parent = [](std::uint32_t* out, std::uint32_t body) {
			*out = g_galaxy->parent[body];
			return out;
		};
		e.surface = [](std::uint32_t body) -> void* {
			const auto s = g_galaxy->surface.find(body);
			return s == g_galaxy->surface.end() ? nullptr : g_galaxy->forms[s->second].get();
		};
		e.keywords = [](void* planet, void** pair) -> void* {
			Galaxy&    g = *g_galaxy;
			const auto w = g.words.find(game::At<std::uint32_t>(planet, game::kForm_Id));
			pair[1] = &g;
			++g.borrowed;
			if (w == g.words.end()) {
				pair[0] = nullptr;
				return pair;
			}
			Form* const c = g.parts.emplace_back(std::make_unique<Form>()).get();
			SetLe(c->b + game::kComponent_KeywordCount, static_cast<std::uint32_t>(w->second.size()));
			Point(c->b, game::kComponent_Keywords, w->second.data());
			pair[0] = c;
			return pair;
		};
		e.release = [](void** owner) { g_galaxy->borrowed -= *owner == g_galaxy; };
		e.store = []() -> void* { return g_galaxy->stores.data(); };
		e.dayLength = [](void* store, void* const* arguments) {
			const auto d = g_galaxy->day.find(game::At<std::uint32_t>(arguments[0], game::kForm_Id));
			if (store == &g_galaxy->holder && d != g_galaxy->day.end()) *static_cast<float*>(arguments[1]) = d->second;
		};
		e.distance = [](std::uint32_t a, std::uint32_t b, std::uint32_t unit) -> double {
			Galaxy& g = *g_galaxy;
			if (unit == 1) return a == kEarth && b == kMars ? 78341 : kFar;
			const auto x = g.place.find(g.star[a]), y = g.place.find(g.star[b]);
			return x == g.place.end() || y == g.place.end() ? kFar : std::fabs(x->second - y->second);
		};
		e.planetForm = [](std::uint32_t body) -> void* {
			const auto f = g_galaxy->forms.find(body);
			return f == g_galaxy->forms.end() ? nullptr : f->second.get();
		};
		e.galaxy = &pGalaxy;
		e.planetState = &pPlanetState;
		e.calendar = &pCalendar;
		e.band = kBandForm & 0xFFFFFF;
		g_dataEpoch.SetEsmIndex(kBandForm >> 24);
		return e;
	}

	std::string WorldOf(const State& s)  // as text: every field of the world
	{
		Loaded l;
		l.state.world = s.world;
		l.state.plugins = s.plugins;
		l.state.spine = s.spine;
		return Dump(l);
	}

	// A world of its own under a Spine, without a session.
	struct Run
	{
		Galaxy      g;
		State       state;
		std::mutex  lock;
		Spine       spine;
		std::uint32_t hour = 100;
		bool          clock = true;

		explicit Run(std::initializer_list<std::uint32_t> without = {}, const Rules& rules = kRules) : g(without)
		{
			g_log.clear();
			g.stateLock = &lock;
			state.world.tickHour = state.world.startHour = hour;
			state.world.random[0] = 1;
			state.world.random[1] = 2;
			const spine::Engine e = g.Pointers();
			spine.Start(&e, rules);
		}
		void Frame()
		{
			Spine::Book book{ lock, state, hour, clock, 0, []() -> std::uint64_t { return ++g_micros; }, nullptr };
			spine.Frame(book);
		}
		void Pass(std::uint32_t hours)
		{
			for (std::uint32_t i = 0; i < hours; ++i) {
				++hour;
				Frame();
			}
		}
		std::size_t       At(std::uint32_t body) const { return spine.World().BodyAt(body); }
		BodyRecord        Of(std::uint32_t body) const { return spine.Records().Body(At(body)); }
		bool              Open(std::uint32_t body) const { return spine.Records().HumanSitesOpen(At(body)); }
	};
	std::uint32_t QuestOf(const char* name, int which = 0)
	{
		for (const MissionRow& m : kMissions) {
			if (std::strcmp(m.name, name) == 0) return m.quests[which].local;
		}
		return 0;
	}
}

// ---------------------------------------------------------------- numbers

static void TestNumbers()
{
	bool due = true;
	const struct
	{
		float         answer;
		std::uint32_t wait;
	} days[] = { { 4, 4 }, { 24, 24 }, { 24 / 0.96f, 25 }, { 50, 50 }, { 153, 72 }, { -5832, 72 }, { 0, 24 }, { INFINITY, 24 }, { NAN, 24 }, { -24, 24 } };
	for (const auto& d : days) due &= CleanupDue(1000, DayHours(d.answer)) == 1000 + d.wait;
	Check(due, "world: clean-up is due after one local day, at most 72 hours: 4, 24, 25, 50, 153, 5,832, the other way round; without a spin 24");
	bool range = true;
	for (const Tunable& t : kTunables) range &= t.name && InRange(t);
	Check(range && kTunables[kTune_Engagement].def == 0.048f && kTunables[kTune_HoldShare].def == 0.60f && kTunables[kTune_WeightMega].def == 20 && kTunables[kTune_CleanupCap].def == 72 && kTickHours == 1,
		"world: every tunable's default lies in its range; the numbers of the plan");
	bool ids = kFactionLimit == 64 && FactionBit(63) == 0x8000000000000000u && FactionBit(31) == 0x80000000u && FactionBit(32) == 0x100000000u && FactionBit(64) == 0;
	for (std::uint16_t i = 0; i < kFactionCount; ++i) ids &= kFactions[i].id == i;
	Check(ids, "world: faction ids are their rows, and each of 64 has a bit of its own");
	save::World a, b;
	a.random[0] = b.random[0] = 1;
	a.random[1] = b.random[1] = 2;
	const std::uint64_t first = NextRandom(a), second = NextRandom(a);
	Check(first == 3 && NextRandom(b) == first && NextRandom(b) == second && second != first && a.random[0] == b.random[0], "world: the random generator goes on from its two numbers");

	// Three near each other, a pair far away, one without a distance.
	const std::vector<double> at = { 0, 1, 2, 3, 4, 5, 100, 101, 1e9 };
	std::vector<double>       distance;
	for (std::size_t i = 0; i < 9; ++i) {
		for (std::size_t j = 0; j < 9; ++j) distance.push_back(i == j ? 0 : (i == 8 || j == 8 ? kFar : std::fabs(at[i] - at[j])));
	}
	const auto lanes = Lanes(9, distance);
	bool       both = true;
	for (std::uint32_t i = 0; i < 9; ++i) {
		for (const std::uint32_t j : lanes[i]) both &= std::count(lanes[j].begin(), lanes[j].end(), i) == 1 && j != i;
	}
	// 6 and 7 name each other and 5, 4, 3 as their nearest.
	Check(both && lanes[8].empty() && lanes[6] == std::vector<std::uint32_t>({ 3, 4, 5, 7 }) && lanes[0] == std::vector<std::uint32_t>({ 1, 2, 3, 4 }) && Lanes(0, {}).empty() && Lanes(1, { 0 })[0].empty(),
		"world: lanes go to the four nearest, both ways; a system without a distance has none");
	std::vector<double> parts;
	for (int i = 0; i < 10; ++i) {
		for (int j = 0; j < 10; ++j) parts.push_back(std::fabs((i + (i > 4 ? 1000 : 0)) - (j + (j > 4 ? 1000 : 0))));
	}
	const auto two = Lanes(10, parts);
	Check(two[4] == std::vector<std::uint32_t>({ 0, 1, 2, 3, 5 }) && two[5].front() == 4 && two[3].size() == 4, "world: two parts are joined by their shortest link, once");
}

// ---------------------------------------------------------------- tables and start values

static void TestTables()
{
	{
		Run r;
		r.Frame();
		const Tables& t = r.spine.World();
		bool          bodies = t.bodies.size() == 11 && t.systems.size() == 7 && t.missions.size() == 5 && r.g.borrowed == 0 && !r.g.badLock && std::is_sorted(t.bodies.begin(), t.bodies.end(), [](const Body& a, const Body& b) { return a.form < b.form; });
		const auto    body = [&](std::uint32_t id) { return t.bodies[t.BodyAt(id)]; };
		bodies &= body(kEarth).parent == 0 && body(kLuna).parent == kEarth && body(kLuna).system == body(kEarth).system && body(kEarth).noHumans && !body(kMars).noHumans && body(kLuna).dayHours == 24 &&
		          std::fabs(body(kMars).dayHours - 25) < 0.01f && body(0x200003).dayHours == 50 && body(kVectera).dayHours == 72 && body(kSuvorov).dayHours == 24 &&
		          t.plugins[body(kModBody).key.plugin] == "Mod.esm" && body(kModBody).key.local == 0x800;
		for (const std::uint32_t left : { 0x200010u, 0x200011u, 0x200012u, 0x200013u, 0u }) bodies &= t.BodyAt(left) == Tables::kNone;
		const spine::System& sol = t.systems[body(kEarth).system];
		bodies &= sol.owner == kFaction_UnitedColonies && sol.settled && t.systems[body(0x200003).system].owner == kFaction_Freestar && t.systems[body(kTauCeti).system].owner == kFaction_Nobody &&
		          t.factionForms[kFaction_UnitedColonies] == 0x05BD93 && t.factionForms[kFaction_TerranArmada] == 0;
		Check(bodies && Logged("LS spine bodies=11 systems=7 moons=2 no_humans=5 closed=6 lanes=") && Logged("LS spine: Earth to Mars 78341") && !Logged("!!!!"),
			"world: planets, moons and systems of the game; records without a star, a place or a real system are left out; a faction of a missing plugin is inactive");

		bool start = r.state.spine.bodies.empty() && r.state.spine.systems.empty(), five = true;
		int  closed = 0;
		for (std::size_t i = 0; i < t.bodies.size(); ++i) {
			const BodyRecord b = r.spine.Records().Body(i);
			const auto&      s = t.systems[t.bodies[i].system];
			start &= b.level == (t.bodies[i].system == body(kEarth).system || t.bodies[i].form == 0x200003 || t.bodies[i].form == kTauCeti || t.bodies[i].form == kPorrima ? kLevel_Settled : kLevel_Sparse) && b.holder == s.owner && b.flags == 0 && b.visits == 0;
			closed += t.bodies[i].closed;
			const bool shut = t.bodies[i].noHumans || t.bodies[i].form == kPorrima;
			five &= t.bodies[i].closed == shut && r.spine.Records().HumanSitesOpen(i) != shut;
		}
		Check(start && five && closed == 6, "world: with no record yet every body has its start values: its system's holder, settled or sparse and never 0, the five of the missions and Porrima II closed");
	}
	{
		Run r({ kFreya, QuestOf("Vectera") });
		r.Frame();
		Check(r.spine.World().missions.size() == 3 && Logged("the body Vectera or its quest is not in this game") && Logged("the body Freya III or its quest") && r.Open(kVectera) && !r.Open(kEarth),
			"world: a mission body whose quest is missing is open; a missing body is only logged");
	}
	{
		Run r;
		r.g.planets.clear();
		r.Frame();
		r.Pass(3);
		Check(r.spine.World().systems.empty() && Logged("LS !!!! spine tables empty") && r.g.walks == 1 && r.state.world.tickHour == 100, "world: no system at all: said once, no tick, the hours wait");
	}
	{
		Run r;
		r.g.On(kMars);
		r.g.pGalaxy = nullptr;
		r.Frame();
		const bool none = r.g.walks == 0;
		r.g.pGalaxy = &r.g.galaxy;
		r.g.pCalendar = nullptr;
		r.Frame();
		const bool still = r.g.walks == 0 && r.g.Band() == 0;
		r.g.pCalendar = &r.g.calendar;
		r.Frame();
		const bool once = r.g.walks == 1 && r.g.Band() == 2;
		r.g.pPlanetState = nullptr;
		r.Pass(2);
		const bool kept = r.g.walks == 1 && r.g.Band() == 0 && r.state.world.tickHour == 102;
		r.spine.OnReset();
		r.Frame();
		const bool again = r.g.walks == 2;
		r.Frame();
		Check(none && still && once && kept && again && r.g.walks == 2, "world: a null galaxy or calendar: nothing asked; made once, and again after a game reset; a null planet state is no body");
	}
	{
		Spine s;
		s.Start(nullptr);
		State       state;
		std::mutex  lock;
		Spine::Book book{ lock, state, 50, true, 0, []() -> std::uint64_t { return 0; }, nullptr };
		s.Frame(book);
		Check(state.world.tickHour == 0 && state.spine.bodies.empty(), "world: without its engine rows it does nothing");
	}
}

// ---------------------------------------------------------------- missions

static void TestMissions()
{
	Run r;
	r.Frame();
	r.g.Quest(QuestOf("Earth"), 0x02);
	r.g.Quest(QuestOf("Suvorov"), 0x42);          // failed
	r.g.Quest(QuestOf("Vectera"), 0x01);          // running
	r.g.Quest(QuestOf("Freya III"), 0xFF000002);  // one of two; other bits do not matter
	r.Frame();
	const bool wait = !r.Open(kEarth);  // no hour has gone by
	r.Pass(1);
	const bool one = r.Open(kEarth) && !r.Open(kSuvorov) && !r.Open(kVectera) && !r.Open(kFreya) && !r.Open(kTauCeti);
	const auto& events = r.state.spine.events;
	const bool  told = events.size() == 1 && events[0].kind == kEvent_BodyOpened && events[0].hour == 101 && events[0].body.local == kEarth && r.state.spine.bodies.size() == 1 &&
	                  Logged("LS spine: the mission of Earth is done at hour 101");
	r.g.Quest(QuestOf("Freya III", 1), 0x02);
	r.g.Quest(QuestOf("Earth"), 0);  // what is open stays open
	r.Pass(2);
	const BodyRecord freya = r.Of(kFreya);
	Check(wait && one && told && r.Open(kFreya) && r.Open(kEarth) && r.state.spine.bodies.size() == 2 && events.size() == 2 && (freya.flags & kBody_Opened) && freya.level == kLevel_Sparse && !r.g.badLock,
		"world: a mission body opens at the next hour when its quests are completed: not failed, both of Freya III, once, for good");
	r.g.forms.erase(QuestOf("Tau Ceti II"));
	r.Pass(1);
	Check(!r.Open(kTauCeti), "world: a quest that is gone completes nothing");

	// Shattered Space: ten more bodies, seven of them marked, their rows name no quest. One more with the mark and no row.
	constexpr std::uint32_t kUnlisted = 0x200020;
	Run                     dlc;
	dlc.g.dlcLoaded = true;
	std::vector<std::uint32_t> ten;
	for (const MissionRow& m : kMissions) {
		if (std::strcmp(m.body.plugin, "ShatteredSpace.esm") != 0) continue;
		const bool marked = m.body.local >= 0x0026BF;  // not Va'ruun'kai, Kavnyk I and II: their system is closed
		dlc.g.Planet(ten.emplace_back(0x06000000 | m.body.local), 12, 12, 0x100002, marked);
	}
	dlc.g.Planet(kUnlisted, 12, 12, 0x100002, true);
	dlc.Frame();
	for (const MissionRow& m : kMissions) {
		for (std::uint32_t q = 0; q < m.questCount; ++q) dlc.g.Quest(m.quests[q].local, 0x02);
	}
	dlc.g.On(ten[0]);
	dlc.Pass(30);
	bool shut = ten.size() == 10 && !dlc.Open(kPorrima) && !dlc.Open(kUnlisted) && dlc.Open(kEarth) && dlc.Open(kMars) && dlc.Of(ten[0]).visits == 1 && dlc.state.spine.events.size() == 5;
	for (const std::uint32_t body : ten) shut &= !dlc.Open(body);
	Check(shut && dlc.spine.World().missions.size() == 5 && Logged("no_humans=13 closed=17 ") && Logged("LS spine: 1 bodies carry the no-humans mark and have no row") && !Logged("!!!!"),
		"world: the ten bodies of Shattered Space, Porrima II and one without a row stay closed, whatever is completed; they are not missed when the add-on is not there");

	// The table changes under a save: only what a mission has opened is in the records.
	Tables table = dlc.spine.World();
	State  saved = dlc.state;
	Store  store;
	const std::size_t kept = table.BodyAt(ten[0]), opened = table.BodyAt(kEarth), plain = table.BodyAt(kMars);
	table.bodies[kept].closed = false;
	table.bodies[plain].closed = true;
	store.Bind(table, saved);
	store.WriteBody(plain);
	const bool changed = store.HumanSitesOpen(kept) && !store.HumanSitesOpen(plain) && store.HumanSitesOpen(opened);
	table.missions.push_back({ 0, static_cast<std::uint32_t>(plain), {} });
	Asked asked;
	asked.missionsDone = 1u << (table.missions.size() - 1);
	saved.world.tickHour = 200;
	RunTicks(store, kRules, 201, asked, []() -> std::uint64_t { return 0; });
	Check(changed && store.HumanSitesOpen(plain) && saved.spine.events.size() == 6, "world: a row added, changed or taken away later counts for bodies that already have a record");
}

// ---------------------------------------------------------------- visits, known sites, band

static void TestPlayer()
{
	Run r;
	r.Frame();
	const bool untouched = r.g.Band() == 0;
	r.g.On(kLuna);
	r.Frame();
	r.Pass(3);
	BodyRecord luna = r.Of(kLuna);
	const bool first = luna.flags == (kBody_Visited | kBody_Landed) && luna.visits == 1 && luna.firstLanding == 100 && luna.lastVisit == 103 && r.g.Band() == 2 && r.state.spine.systems.size() == 1 &&
	                   r.state.spine.systems[0].visits == 1 && r.state.spine.systems[0].lastVisit == 103;
	r.g.On(0);  // orbit
	r.Pass(5);
	const bool orbit = r.Of(kLuna).lastVisit == 103 && r.g.Band() == 0 && Logged("LS presence band unknown");
	r.g.On(kMars);
	r.Pass(5);
	const bool same = r.Of(kMars).visits == 1 && r.state.spine.systems[0].visits == 1 && r.state.spine.systems[0].lastVisit == 113;
	r.g.On(0x200002);
	r.Pass(1);
	const bool sparse = r.g.Band() == 1 && r.state.spine.systems.size() == 2;
	r.g.On(kLuna);
	r.Pass(1);
	luna = r.Of(kLuna);
	Check(untouched && first && orbit && same && sparse && luna.visits == 2 && luna.firstLanding == 100 && r.state.spine.systems[0].visits == 2,
		"world: visits of bodies and systems; the band global follows the level of the body whose surface is loaded and is 0 without one");
	r.spine.Renew();  // a load, still on the moon
	r.Frame();
	const bool goes = r.Of(kLuna).visits == 2;
	r.spine.Renew();
	r.hour += 50;
	r.Frame();
	Check(goes && r.Of(kLuna).visits == 3 && r.g.Band() == 2, "world: a load during a visit is not another visit");
	r.g.On(0x200011);  // a body without a place in the tables
	r.Frame();
	const std::size_t records = r.state.spine.bodies.size();
	Check(r.g.Band() == 1 && records == 3, "world: on a body that is not in the tables the band is sparse and nothing is written");

	sites::Entry e;
	e.site.kind = sites::kKind_Generated;
	const std::uint16_t starfield = r.state.plugins.IndexOf("Starfield.esm");
	e.site.planet = { starfield, kSuvorov };
	r.state.sites.entries.assign(3, e);
	r.state.sites.entries[1].site.flags |= sites::kSite_Gone;
	r.state.sites.entries[2].site.kind = sites::kKind_Fixed;
	r.Pass(1);
	const bool two = r.Of(kSuvorov).knownSites == 2 && r.state.spine.bodies.size() == records + 1 && !r.Open(kSuvorov);
	r.state.sites.entries.clear();
	r.Pass(1);
	Check(two && r.Of(kSuvorov).knownSites == 0 && !r.g.badLock, "world: known sites are counted every hour, without the fixed places; a body with none gets no record");
	r.state.sites.entries.assign(1, e);
	r.state.sites.entries[0].site.planet = { r.state.plugins.IndexOf("Mod.esm"), 0x800 };  // a name PLUG did not have before
	r.Pass(1);
	Check(r.Of(kModBody).knownSites == 1, "world: a body is found by a plugin name that came into the file later");
}

// Away and back to the same body, with no landing in between.
static void TestReturn()
{
	Run r;
	r.g.On(kMars);
	r.Pass(3);  // to hour 103
	r.g.On(0);
	r.Pass(1);
	r.g.On(kMars);
	r.Frame();
	const bool within = r.Of(kMars).visits == 1 && r.Of(kMars).lastVisit == 104;
	r.g.On(0);
	r.Pass(200);
	r.g.On(kMars);
	r.Pass(2);
	const BodyRecord mars = r.Of(kMars);
	Check(within && mars.visits == 2 && mars.firstLanding == 101 && mars.lastVisit == 306 && r.state.spine.systems.size() == 1 && r.state.spine.systems[0].visits == 1,
		"world: landing again on the body that was left last is another visit, within the hour the same one; the system counts no visit, it was not seen to be left");
}

static void TestBand()
{
	Galaxy              g;
	const spine::Engine engine = g.Pointers();
	Spine               world;
	world.Start(&engine);
	Campaigns c(nullptr, &world);
	g.On(kMars);
	c.Frame();
	const auto v = c.Save();
	const bool landed = g.Band() == 2;
	c.s.PreLoad();
	const bool begun = g.Band() == 0;
	g_globals.Set(v);
	g.On(0);  // the save was made in orbit
	c.Frame();
	c.s.LoadDone();
	const bool ended = g.Band() == 0;
	c.Frame();
	c.Frame();
	const bool orbit = g.Band() == 0;
	g.On(0x200002);
	c.Frame();
	Check(landed && begun && ended && orbit && g.Band() == 1, "world: the band is 0 from the begin of a load until the player's body is found, and in orbit after it");
	c.Load(v, false, false);
	const bool failed = g.Band() == 0;
	c.Frame();
	const bool again = g.Band() == 1;
	// The load begins between the frame's test and its store.
	g.On(kMars);
	bool during = false;
	g.onLookup = [&](std::uint32_t id) {
		if (id == kBandForm && !during) {
			during = true;
			c.s.PreLoad();
		}
	};
	c.Frame();
	g.onLookup = nullptr;
	const bool raced = during && g.Band() == 0;
	g_globals.Set(v);
	c.s.LoadDone();
	c.Frame();
	const bool found = g.Band() == 2;
	world.OnReset();
	const bool reset = g.Band() == 0;
	c.Frame();
	g.pCalendar = nullptr;
	c.Frame();
	const bool none = g.Band() == 0;
	g.pCalendar = &g.calendar;
	c.Frame();
	const bool back = g.Band() == 2;
	c.s.GiveUp();
	Check(failed && again && raced && found && reset && none && back && g.Band() == 0 && !g.badLock,
		"world: the band after a failed load, a load that begins while it is stored, a game reset, without a calendar, and when the frame job ends");
}

// A full reset: the band global is released and made anew, here under another index of our file.
static void TestBandReset()
{
	Run                 r;
	static spine::Spine* s_spine;
	static std::uint8_t  s_index;
	s_spine = &r.spine;
	s_index = kBandForm >> 24;
	g_dataEpoch.Start([]() -> std::uint8_t { return s_index; });
	g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Save, nullptr, nullptr);
	g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Spine, [] { s_spine->DropBand(); }, nullptr);
	r.g.On(kMars);
	r.Frame();
	const bool before = r.g.Band() == 2;
	const auto old = std::move(r.g.forms[kBandForm]);
	r.g.forms.erase(kBandForm);
	const auto untouched = [&] { return std::all_of(std::begin(old->b), std::end(old->b), [](std::uint8_t x) { return x == 0xDD; }); };
	g_dataEpoch.Before();
	std::memset(old->b, 0xDD, sizeof(old->b));
	r.spine.ForgetBand();  // a load, or the frame job's end
	r.spine.OnReset();
	r.Frame();
	const bool   away = untouched();
	constexpr std::uint32_t kNew = 0x15000805;
	Form* const  now = r.g.Make(kNew, game::kType_Global);
	Form* const  foreign = r.g.Make(kBandForm, game::kType_Global);
	SetLe(foreign->b + game::kGlobal_Value, 7.0f);
	s_index = 0x15;
	g_dataEpoch.After();
	const auto value = [](const Form* f) { return game::At<float>(f->b, game::kGlobal_Value); };
	r.spine.OnReset();
	const bool unknown = value(now) == 0;
	r.Frame();
	Check(before && away && unknown && value(now) == 2 && value(foreign) == 7 && untouched(),
		"world: a full reset: the released band global is not written to again; the next frame finds the new one, not another file's global under our old index");
	// The forms go between the lookup and the store.
	r.g.On(kLuna);
	bool gone = false;
	r.g.onLookup = [&](std::uint32_t id) {
		if (id == kNew && !gone) {
			gone = true;
			g_dataEpoch.Before();
		}
	};
	r.Frame();
	r.g.onLookup = nullptr;
	const float left = value(now);
	r.spine.ForgetBand();
	Check(gone && left == 2 && value(now) == 2, "world: the band global goes while the frame looks it up: nothing is written to it");
	g_dataEpoch.After();
	s_index = kBandForm >> 24;
	g_dataEpoch.Start([]() -> std::uint8_t { return s_index; });
}

// What the site quotas are set by (Docs/PLAN-ALPHA.md 2.4): a row for each body, and when it is made anew.
static void TestPresenceRows()
{
	Run             r;
	presence::State known(g_dataEpoch);
	r.spine.SetPresence(&known);
	const auto words = [&](std::uint32_t location, std::initializer_list<std::uint32_t> list) {
		r.g.Keywords(location, list);
		Form* const l = r.g.forms[location].get();
		SetLe(l->b + game::kLocation_KeywordCount, static_cast<std::uint32_t>(list.size()));
		Galaxy::Point(l->b, game::kLocation_Keywords, r.g.words[location].data());
	};
	words(0x100002, { kStarSystem, kNoHumansWord });
	words(0x100003, { kStarSystem, kSettled, kNoHumansWord });  // as Kryx
	r.g.Keywords(kMars, { 0x111F62, 0x1234, 0x225584, 0x295EC8, 0x295EBE });  // two traits, two extremes
	r.g.Keywords(0x200002, { 0x295EA3, 0x295EC9 });                          // oxygen and water
	const auto is = [&](std::uint32_t body, std::uint8_t base, std::uint8_t level, std::uint8_t traits, presence::Habitability habit, bool closed, bool opened) {
		presence::Row row;
		return known.Find(body, row) && row.body == body && row.base == base && row.level == level && row.nature.traits == traits && row.nature.habit == habit && row.closed == closed && row.opened == opened;
	};
	presence::Row nobody;
	const bool    before = !known.Current() && !known.Find(kMars, nobody);
	r.Frame();
	Check(before && known.Current() && is(kMars, 2, 2, 2, presence::kHabit_Low, false, false) && is(kLuna, 2, 2, 0, presence::kHabit_Medium, false, false) && is(0x200002, 1, 1, 0, presence::kHabit_High, false, false) &&
	          is(kEarth, 2, 2, 0, presence::kHabit_Medium, true, false) && !known.Find(0x200010, nobody),
		"presence rows: traits, habitability and closed of each body, from the first frame on");
	Check(is(0x200003, 1, 1, 0, presence::kHabit_Medium, false, false) && is(kSuvorov, 1, 1, 0, presence::kHabit_Medium, true, false) && is(kModBody, 1, 1, 0, presence::kHabit_Medium, false, false),
		"presence rows: settled only by the game's word; a system without a mark is sparse, and one that carries both, as Kryx does");
	bool alike = true;
	for (const Body& b : r.spine.World().bodies) {
		presence::Row row;
		alike &= known.Find(b.form, row) && row.level == r.Of(b.form).level && row.base == row.level;
	}
	Check(alike, "presence rows: the quotas and the world state have one level for every body");

	// Something moves a body; a mission is done.
	const std::size_t records = r.state.spine.bodies.size();
	r.g.On(kLuna);
	r.Frame();
	r.state.spine.bodies.back().level = kLevel_Contested;
	r.state.spine.bodies.back().levelSince = 1;  // whoever moves a level stamps it
	const bool written = r.state.spine.bodies.size() == records + 1;
	for (const MissionRow& m : kMissions) {
		if (m.body.local == kEarth) r.g.Quest(m.quests[0].local, 2);
	}
	const bool still = is(kLuna, 2, 2, 0, presence::kHabit_Medium, false, false);
	g_log.clear();
	r.Pass(1);
	Check(written && still && is(kLuna, 2, 3, 0, presence::kHabit_Medium, false, false) && is(kEarth, 2, 2, 0, presence::kHabit_Medium, true, true) && Logged("LS presence level body=0005DEB6 from=2 to=3"),
		"presence rows: after a tick: a level that has moved, a closed body whose mission is done");

	// The campaign's globals change without a load (Session::Frame): only Renew says so, and the rows are the new world's in that frame.
	r.spine.Renew();
	for (BodyRecord& b : r.state.spine.bodies) {
		if (b.body.local == kLuna) b.level = kLevel_Military;
	}
	r.Frame();
	Check(is(kLuna, 2, 4, 0, presence::kHabit_Medium, false, false), "presence rows: a world bound anew without a load has its rows in the same frame");

	// They are the old world's from the begin of a load, of a reset, and when the frame job ends.
	r.spine.ForgetBand();
	const bool load = !known.Current();
	r.Frame();
	const bool again = known.Current();
	r.spine.OnReset();
	const bool reset = !known.Current();
	r.Frame();
	bool begun = false;
	r.g.onLookup = [&](std::uint32_t) {
		if (!begun) {
			begun = true;
			r.spine.ForgetBand();  // the load worker, while this frame looks at the world that is left
		}
	};
	r.Pass(1);
	r.g.onLookup = nullptr;
	const bool raced = begun && !known.Current();
	r.Frame();
	Check(load && again && reset && raced && known.Current() && !r.g.badLock, "presence rows: a load or a reset makes them the old world's until the next frame; rows of a frame in which a load begins are never the new world's");

	// The session tells of its loads.
	Galaxy              g;
	const spine::Engine engine = g.Pointers();
	Spine               world;
	world.Start(&engine);
	world.SetPresence(&known);
	Campaigns c(nullptr, &world);
	c.Frame();
	const bool there = known.Current();
	c.s.PreLoad();
	const bool gone = !known.Current();
	c.s.LoadDone();
	c.Frame();
	c.Frame();
	const bool back = known.Current();
	c.s.GiveUp();
	Check(there && gone && back && !known.Current(), "presence rows: the begin of a load and the end of the frame job make them the old world's");
}

// A record keeps the start level of the day it was made (marth, 2026-12-30: the rule has changed; a mod can change the keywords).
static void TestSavedLevels()
{
	State made;
	const auto add = [&](std::uint32_t body, std::uint8_t level, std::uint32_t since) {
		BodyRecord b;
		b.body = { made.plugins.IndexOf("Starfield.esm"), body };
		b.level = level;
		b.levelSince = since;
		made.spine.bodies.push_back(b);
	};
	add(0x200002, kLevel_Settled, 0);    // no mark: settled by the rule of before
	add(kMars, kLevel_Sparse, 0);        // settled, sparse when the record was made
	add(kSuvorov, kLevel_Settled, 90);   // no mark: something has moved it, to what another rule starts with
	add(kLuna, kLevel_Settled, 1);       // moved away and back to its start level
	add(0x200003, kLevel_Sparse, 0);     // settled as well
	Loaded      l;
	const char* why = "";
	const Bytes file = save::Write(made, Moment{});
	const bool  read = save::Read(file.data(), file.size(), l, why) == Verdict::Good && l.state.spine.bodies == made.spine.bodies;

	Run             r;
	presence::State known(g_dataEpoch);
	r.spine.SetPresence(&known);
	r.state.plugins = l.state.plugins;
	r.state.spine = l.state.spine;
	r.g.On(0x200002);
	r.Frame();
	const auto is = [&](std::uint32_t body, std::uint8_t base, std::uint8_t level) {
		presence::Row row;
		return known.Find(body, row) && row.base == base && row.level == level && r.Of(body).level == level;
	};
	Check(read && is(0x200002, 1, 1) && r.g.Band() == 1 && is(kMars, 2, 2) && is(0x200003, 2, 2), "saved levels: a record that nothing has moved takes today's start level, whatever level it was saved with");
	Check(is(kSuvorov, 1, 2) && is(kLuna, 2, 2), "saved levels: one that something has moved keeps its own");
	const auto saved = [&](std::uint32_t body) {
		for (const BodyRecord& b : r.state.spine.bodies) {
			if (b.body.local == body) return unsigned{ b.level };
		}
		return 0u;
	};
	Check(saved(0x200002) == 1 && saved(kSuvorov) == 2, "saved levels: a record that is written to holds the level that counts");
}

// No system: whoever sets the quotas is told, and asked again behind a reset.
static void TestNoSystems()
{
	Run             r;
	presence::State known(g_dataEpoch);
	r.spine.SetPresence(&known);
	const auto planets = std::exchange(r.g.planets, {});
	r.Frame();
	const bool told = known.NoWorld() && !known.Current();
	r.g.planets = planets;
	r.Frame();
	const bool stays = known.NoWorld() && !known.Current();
	known.Drop();
	(void)known.Load({}, 0);
	const bool anew = !known.NoWorld();
	r.spine.OnReset();
	r.Frame();
	Check(told && stays && anew && !known.NoWorld() && known.Current(), "presence rows: a galaxy without a system is told to the quotas, until the next data load gives one");
}

// ---------------------------------------------------------------- ticks through whole campaigns

namespace
{
	// Rules as a simulation would have them: chance, all bodies, records made on the way, events.
	void Chance(TickContext& t)
	{
		const std::uint64_t r = NextRandom(t.world);
		const std::size_t   body = r % t.store.World().bodies.size();
		if (BodyRecord* const b = t.store.WriteBody(body)) {
			b->resources = static_cast<std::uint8_t>(r >> 20);
			b->holderChanges = static_cast<std::uint16_t>(b->holderChanges + 1);
			b->holderSince = t.hour;
		}
	}
	void Daily(TickContext& t)
	{
		Event e;
		e.hour = t.hour;
		e.kind = 900;
		e.value = NextRandom(t.world);
		t.store.State().spine.Log(e);
	}
	constexpr Rule  kTestList[] = { { "chance", 1, Chance }, { "daily", 24, Daily } };
	constexpr Rules kTestRules{ kTestList, 2 };
}

static void TestTicks()
{
	Galaxy              g;
	const spine::Engine engine = g.Pointers();
	const auto          play = [&](std::uint32_t hours, auto&& how) {
        Spine world;
        world.Start(&engine, kTestRules);
        g_random = 77;  // the same campaign each time
        Campaigns c(nullptr, &world);
        c.Frame();
        how(c, hours);
        const State s = c.s.Copy();
        return std::pair(s.world.tickHour == 2400 + hours && s.world.startHour == 2400, WorldOf(s));
	};
	const auto atOnce = [](Campaigns& c, std::uint32_t hours) {
		c.days += (static_cast<float>(hours) + 0.01f) / 24;
		for (int i = 0; i < 4; ++i) c.Frame();
	};
	const auto hourly = [](Campaigns& c, std::uint32_t hours) {
		for (std::uint32_t i = 1; i <= hours; ++i) {
			c.days = 100 + (static_cast<float>(i) + 0.01f) / 24;
			c.Frame();
		}
	};
	const auto saved = [](Campaigns& c, std::uint32_t hours) {
		for (std::uint32_t i = 1; i <= hours; ++i) {
			c.days = 100 + (static_cast<float>(i) + 0.01f) / 24;
			c.Frame();
			if (i % 37 == 1) c.Load(c.Save());
		}
	};
	const auto cut = [](Campaigns& c, std::uint32_t hours) {  // saved in the middle of catching up, and the game started again
		c.days += (static_cast<float>(hours) + 0.01f) / 24;
		c.Frame();
		const auto v = c.Save();
		c.Boot();
		c.Load(v);
		for (int i = 0; i < 4; ++i) c.Frame();
	};
	for (const std::uint32_t hours : { 1u, 800u, 2400u }) {
		const auto a = play(hours, atOnce), b = play(hours, hourly), c = play(hours, saved);
		char       what[160];
		std::snprintf(what, sizeof(what), "world: %u hours in one go, hour by hour, and with saves and loads in between give the same world", hours);
		Check(a.first && b.first && c.first && a.second == b.second && b.second == c.second, what);
	}
	Check(play(2400, cut) == play(2400, atOnce), "world: a save in the middle of catching up, loaded after a new start of the game, goes on to the same world");
	{
		Spine world;
		world.Start(&engine, kTestRules);
		Campaigns c(nullptr, &world);
		c.Frame();
		c.days += 100;
		c.Frame();
		const std::uint32_t after = c.s.Copy().world.tickHour;
		c.Frame();
		c.Frame();
		Check(after > 2400 && after < 4800 && c.s.Copy().world.tickHour == 4800, "world: a frame runs what fits into its millisecond, the next frames the rest");
		const std::string before = WorldOf(c.s.Copy());
		c.days = 150;
		g_log.clear();
		c.Frame();
		State s = c.s.Copy();
		const bool back = s.world.tickHour == 3600 && Logged("clock went back");
		s.world.tickHour = 4800;
		Check(back && WorldOf(s) == before, "world: the clock goes back: said, no tick, the hour is taken over");
	}
	{
		// The world cannot run in this session: its hours wait for the next one.
		Spine none, world;
		none.Start(nullptr);
		world.Start(&engine, kTestRules);
		g_random = 77;
		Campaigns c(nullptr, &none);
		c.Frame();
		c.days += 800.01f / 24;
		c.Frame();
		const bool waits = c.s.Copy().world.tickHour == 2400;
		const auto v = c.Save();
		const bool full = c.File(c.Folder(), c.Name(v)).hour == 3200;
		c.world = &world;
		c.Boot();
		c.Load(v);
		c.Frame();
		Check(waits && full && WorldOf(c.s.Copy()) == play(800, atOnce).second, "world: hours without the world wait, and a later session runs them all");
	}
	{
		// A load begins while the engine is asked about the quests: the frame changes nothing.
		Spine world;
		world.Start(&engine);
		Campaigns c(nullptr, &world);
		c.Frame();
		const auto v = c.Save();
		c.days += 1;
		bool begun = false;
		g.onLookup = [&](std::uint32_t id) {
			if (id == QuestOf("Earth") && !begun) {
				begun = true;
				c.s.PreLoad();
			}
		};
		c.Frame();
		g.onLookup = nullptr;
		const bool still = begun && c.s.Copy().world.tickHour == 2400;
		g_globals.Set(v);
		c.s.LoadDone();
		c.Frame();
		Check(still && c.s.Copy().world.tickHour == 2424, "world: a load that begins while the engine is asked stops the frame; after it the hours run");
	}
}

static void TestEventOrder()
{
	// The ledger logs at the clock's hour while the ticks are still behind.
	Run r({}, kTestRules);
	r.hour += 2400;
	r.Frame();
	const std::uint32_t behind = r.state.world.tickHour;
	r.state.spine.Log({ r.hour, kEvent_SiteLeft, {}, {}, 1, 0 });
	r.state.spine.Log({ r.hour, kEvent_SiteLeft, {}, {}, 2, 0 });
	Loaded      l;
	const char* why = "";
	const Bytes file = save::Write(r.state, Moment{});
	save::Read(file.data(), file.size(), l, why);
	for (int i = 0; i < 4; ++i) r.Frame();
	const auto& e = r.state.spine.events;
	const bool  sorted = std::is_sorted(e.begin(), e.end(), [](const Event& a, const Event& b) { return a.hour < b.hour; });
	const bool  last = e.size() == 102 && e[100].site == 1 && e[101].site == 2 && e[99].kind == 900;
	WorldData full;
	for (std::uint32_t i = 0; i < kKeepEvents; ++i) full.Log({ 10 + i, 1, {}, {}, 0, 0 });
	full.Log({ 500, 2, {}, {}, 0, 0 });
	full.Log({ 5, 3, {}, {}, 0, 0 });
	Check(behind > 100 && behind < 2500 && r.state.world.tickHour == 2500 && sorted && last && l.state.spine.events.back().site == 2 && full.events.size() == kKeepEvents && full.events.front().hour == 11 &&
	          full.events[490].kind == 2,
		"world: the event log stays in the order of the hours while ticks are caught up over frames and saves; the oldest hours leave a full log");
}

// ---------------------------------------------------------------- the load order changes

static void TestLoadOrder()
{
	Run r;
	r.g.On(kModBody);
	r.Pass(5);
	const std::string before = WorldOf(r.state);
	const bool        there = r.state.spine.bodies.size() == 1 && r.state.spine.systems.size() == 1 && r.Of(kModBody).visits == 1;
	// The plugin is gone, then back.
	r.g.modLoaded = false;
	r.g.On(0);
	r.spine.OnReset();
	const std::uint32_t hour = r.hour;
	r.Frame();
	const bool gone = r.At(kModBody) == Tables::kNone && r.spine.World().bodies.size() == 10 && WorldOf(r.state) == before;
	Loaded      l;
	const char* why = "";
	const Bytes file = save::Write(r.state, Moment{});
	const bool  kept = save::Read(file.data(), file.size(), l, why) == Verdict::Good && WorldOf(l.state) == before;
	r.g.modLoaded = true;
	r.spine.OnReset();
	r.Frame();
	Check(there && gone && kept && r.hour == hour && r.Of(kModBody).visits == 1 && r.state.spine.bodies.size() == 1, "world: the record of a missing plugin's body is kept, written back, and found again");
	// Every other body with the names of PLUG in another order.
	State other;
	other.plugins.IndexOf("Third.esm");
	other.plugins.IndexOf("STARFIELD.esm");
	BodyRecord mars;
	mars.body = { 1, kMars };
	mars.level = kLevel_Military;
	mars.levelSince = 1;
	other.spine.bodies = { mars, mars };
	other.spine.bodies[1].level = kLevel_Contested;
	Store store;
	store.Bind(r.spine.World(), other);
	const bool found = store.Body(r.At(kMars)).level == kLevel_Military && store.WriteBody(r.At(kMars)) == other.spine.bodies.data() && store.BodyOf({ 1, kMars }) == r.At(kMars) &&
	                   store.BodyOf({ 0, kMars }) == Tables::kNone && store.BodyOf({}) == Tables::kNone;
	std::vector<std::string> names = other.plugins.Names();
	names.resize(0xFFFE, "x");
	other.plugins.Set(std::move(names));
	Check(found && !store.WriteBody(r.At(kModBody)) && other.spine.bodies.size() == 2, "world: records are found by plugin name, whatever its case and index; the first of two counts; no room in PLUG: no record");
}

void TestSpine()
{
	TestNumbers();
	TestTables();
	TestMissions();
	TestPlayer();
	TestReturn();
	TestBand();
	TestBandReset();
	TestPresenceRows();
	TestSavedLevels();
	TestNoSystems();
	TestTicks();
	TestEventOrder();
	TestLoadOrder();
}
