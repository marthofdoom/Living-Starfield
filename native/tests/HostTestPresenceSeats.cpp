// What the plugin does at a data load and around each landing area (presence/PresenceSeats.cpp), on Linux, on the stand-in game of
// PresenceForms.h (Docs/PLAN-ALPHA.md 9.1 items 3 and 5).
#include "HostTest.h"
#include "PresenceForms.h"

#include "GroupRows.h"
#include "PresenceSeats.h"

#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace ls::presence
{
	struct StatePeer
	{
		static std::mutex& Mutex(State& s) { return s.mutex_; }
	};
}

using namespace ls;
using namespace ls::presence;

namespace
{
	constexpr std::uint8_t  kIndex = 0x42;
	constexpr std::uint32_t kMars = 0x03F59A, kEarth = 0x05DEB5, kEnlil = 0x05DEDA;

	std::uintptr_t g_vtable[0x400 / 8];
	std::uintptr_t Exe() { return reinterpret_cast<std::uintptr_t>(g_vtable) - kNodeVtableRva; }

	struct Rig;
	Rig* g_rig = nullptr;
	struct Rig  // one game with the plugin in it
	{
		std::vector<std::uint8_t> memory = std::vector<std::uint8_t>(PresenceForms::kSize);
		PresenceForms             game;
		DataEpoch                 data;
		Blocks                    blocks{ data };
		std::uint32_t             body = kMars;
		std::uint8_t              planets[0x100] = {};
		void*                     planetState = planets;
		int                       lookups = 0, originals = 0;
		std::uint64_t             ms = 0;

		// What the engine finds when it makes a landing area.
		std::vector<std::uint32_t> quotas;
		float                      gates[2] = { -1, -1 };
		bool                       shut = false, open = false;
		std::function<void()>      inside;

		explicit Rig(bool addon = true) : game(memory.data(), Exe(), kIndex, addon)
		{
			g_rig = this;
			g_vtable[0x318 / 8] = reinterpret_cast<std::uintptr_t>(&PresenceForms::Add);
			g_vtable[0x328 / 8] = reinterpret_cast<std::uintptr_t>(&PresenceForms::Take);
			g_vtable[0x360 / 8] = reinterpret_cast<std::uintptr_t>(&PresenceForms::Read);
			g_log.clear();
		}
		Engine TheEngine()
		{
			Engine e;
			e.base = Exe();
			e.lookupForm = [](std::uint32_t id) {
				++g_rig->lookups;
				return PresenceForms::now->Form(id);
			};
			e.read = &PresenceForms::Read;
			e.release = &PresenceForms::Release;
			e.add = &PresenceForms::Add;
			e.take = &PresenceForms::Take;
			e.planetState = &planetState;
			e.ms = [] { return g_rig->ms; };
			e.onMain = [] { return true; };
			return e;
		}
		void Open(bool world = true) { blocks.Open(TheEngine(), kIndex, world); }
		// A landing area: what the engine's function gets and gives.
		std::uintptr_t Land(std::uint32_t where)
		{
			PresenceForms::Put<std::uint32_t>(planets, 0x80, where);
			return blocks.Run(
				[](std::uintptr_t manager, std::uintptr_t request) -> std::uintptr_t {
					Rig& r = *g_rig;
					++r.originals;
					if (manager != 0x3333 || request != 0x4444) return 0;
					if (!PresenceForms::now->Gone()) {
						r.quotas = r.game.Quotas();
						r.gates[0] = r.game.Gate(false);
						r.gates[1] = r.game.Gate(true);
						r.shut = r.game.BodyTests(0);
						r.open = r.game.BodyTests(0x60);
					}
					if (r.inside) std::exchange(r.inside, nullptr)();
					return 0x5555;
				},
				0x3333, 0x4444);
		}
		void Publish(std::vector<Row> rows) { blocks.state.Publish(std::move(rows), blocks.state.Generation()); }
		std::vector<std::uint32_t> Want(const Place& p)
		{
			std::vector<std::uint32_t> all;
			for (const Branch& b : kBranches) all.push_back(presence::Want(b, p, b.vanilla));
			return all;
		}
		bool Clean() const { return game.wrong == 0 && game.reads == game.releases; }
	};
	std::vector<std::uint32_t> Vanilla()
	{
		std::vector<std::uint32_t> all;
		for (const Branch& b : kBranches) all.push_back(b.vanilla);
		return all;
	}
	Row RowFor(std::uint32_t body, std::uint8_t level, std::uint8_t traits, Habitability habit, bool closed = false, bool opened = false) { return { body, level, level, { traits, habit }, closed, opened }; }
	std::vector<Row> Rows() { return { RowFor(kMars, 2, 2, kHabit_Low), RowFor(kEarth, 2, 1, kHabit_Low, true, true), RowFor(kEnlil, 1, 2, kHabit_Low) }; }

	// ---------------------------------------------------------------- the data load

	void TestDataLoad()
	{
		{
			Rig                      r;
			const std::vector<void*> before = r.game.Children(PresenceForms::kHuman);
			r.Open();
			std::vector<void*> left;
			for (void* const child : before) {
				if (std::none_of(std::begin(kSettlerLeaves), std::end(kSettlerLeaves), [&](std::uint32_t id) { return r.game.Form(id) == child; })) left.push_back(child);
			}
			Check(before.size() == 116 && left.size() == 90 && r.game.Children(PresenceForms::kHuman) == left && r.game.takes == 26 && Logged("LS presence settler leaves taken=26 absent=0 children=116->90 load=1"),
				"data load: the 26 settler leaves are taken out of the game's branch, the other 90 stay in their order");
			Check(r.game.SystemTests(837) == 9 && r.game.SystemTests(860) == 0 && Logged("LS gate found records=9 system=9 body=6") && Logged("LS gate system written=9 param=pointer load=1"), "data load: the nine system tests ask for our form");
			Check(r.game.adds == 0 && Logged("LS presence linked branch=sites engine=94 ours=0 missing=0") && Logged("LS presence linked branch=settlers engine=27 ours=0 missing=0") && Logged("LS presence branch=sites ok") &&
			          Logged("LS presence branch=settlers ok"),
				"data load: the engine has linked our two branches and their leaves: nothing is added");
			Check(r.Clean() && r.game.Quotas() == Vanilla() && r.game.Gate(false) == 0 && r.game.Gate(true) == 0 && Logged("LS presence forms found=45 load=1") && Logged("LS presence data load=1 index=42 thread=main") &&
			          std::none_of(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("!!!!") != std::string::npos; }),
				"data load: 45 forms; no quota and no gate is written yet, and nothing is wrong");
		}
		{
			Rig r(false);
			r.Open();
			Check(Logged("children=108->82 load=1"), "data load: without the add-on's leaves 82 are left");
		}
		// The empty ground around temples.
		{
			Rig        r;
			const bool before = r.game.General();
			r.Open();
			Check(before && r.game.GeneralAsksUs() && Logged("LS temple rule written=1 r=1500 load=1"), "temples: the game's branch for ordinary sites asks for our form of the clear ground");
			g_log.clear();
			r.blocks.Drop();
			r.blocks.Load(kIndex);
			r.blocks.Log();
			Check(r.game.GeneralAsksUs() && Logged("LS temple rule written=0 r=1500 load=2"), "temples: what is done already is left");
		}
		const auto left = [](const char* line, const std::function<void(PresenceForms&)>& change) {
			Rig                       r;
			std::uint8_t* const       item = r.game.ItemOf(PresenceForms::kGeneral, 861);
			std::vector<std::uint8_t> bytes;
			change(r.game);
			bytes.assign(item, item + 0x40);
			r.Open();
			const auto lines = std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("LS temple rule") == 0; });
			const bool good = Logged(line) && lines == 1 && std::equal(bytes.begin(), bytes.end(), item) && r.game.SystemTests(837) == 9 && r.game.takes == 26;
			if (!good) std::printf("     %s\n", line);
			return good;
		};
		bool off = left("LS temple rule skip why=the condition has another", [](PresenceForms& g) { PresenceForms::Put<float>(g.ItemOf(PresenceForms::kGeneral, 861), 0x10, 3999); });
		off &= left("LS temple rule skip why=vtable differs", [](PresenceForms& g) { PresenceForms::Put<std::uintptr_t>(g.Form(PresenceForms::kGeneral), 0, 0x1234); });
		off &= left("LS temple rule off why=a forced result", [](PresenceForms& g) { PresenceForms::Put<std::uint32_t>(g.Form(g.Ours(PresenceForms::kClear)), 0x58, 1); });
		off &= left("LS temple rule off why=the condition has another", [](PresenceForms& g) { PresenceForms::Put<float>(g.ItemOf(g.Ours(PresenceForms::kClear), 861), 0x10, 1500); });
		off &= left("LS temple rule off why=form not found", [](PresenceForms& g) { g.Remove(g.Ours(PresenceForms::kClear)); });
		off &= left("LS temple rule off why=form not found", [](PresenceForms& g) { g.Remove(PresenceForms::kTemple); });
		{
			Rig r;
			r.game.Remove(PresenceForms::kGeneral);
			r.Open();
			off &= Logged("LS temple rule skip why=form not found") && r.game.takes == 26;
		}
		Check(off, "temples: another shape of the branch or of our form: one line, the branch keeps every condition, all else goes on");
		// Leaves.
		{
			Rig r;
			r.game.Unhang(PresenceForms::kHuman, kSettlerLeaves[3]);
			r.game.Remove(kSettlerLeaves[7]);
			PresenceForms::Put<std::uint8_t>(r.game.Form(kSettlerLeaves[9]), 0x2E, 0xBD);
			r.Open();
			Check(r.game.takes == 24 && Logged("LS presence settler leaves taken=23 absent=3 children=115->92 load=1"), "leaves: one that another mod has moved, one that is gone and one that is no leaf are absent, no error");
		}
		{
			Rig r;
			r.game.deaf = true;
			r.Open();
			Check(r.game.takes == 26 && Logged("taken=0 absent=26 children=116->116") && !Logged("!!!!"), "leaves: the engine takes none out: all absent");
		}
		{
			Rig r;
			r.game.deaf = r.game.lies = true;
			r.Open();
			Check(r.game.takes == 1 && Logged("LS !!!! presence settler leaves taken=1 absent=0 children=116->116: the count is wrong"), "leaves: a count that does not drop: said, and the rest stay");
		}
		{
			Rig r;
			g_vtable[0x328 / 8] ^= 0x10;
			r.Open();
			const bool slot = r.game.takes == 0 && Logged("LS !!!! presence settler leaves: the game's branch is not as expected");
			Rig        s;
			PresenceForms::Put<std::uintptr_t>(s.game.Form(PresenceForms::kHuman), 0, 0x1234);
			s.Open();
			Rig t;
			t.Open(false);
			Check(slot && s.game.takes == 0 && Logged("LS presence no world state: quotas as loaded") && t.game.takes == 0 && t.game.SystemTests(837) == 9 && !Logged("settler leaves"),
				"leaves: another function in the slot, another vtable, or no world state: nothing is called");
		}
		// Links.
		{
			Rig r;
			r.game.Unhang(PresenceForms::kParent, r.game.Ours(0x5001));
			for (const std::uint32_t i : { 0x5180u, 0x5185u, 0x5199u }) r.game.Unhang(r.game.Ours(0x5001), r.game.Ours(i));
			r.Open();
			const std::vector<void*> leaves = r.game.Children(r.game.Ours(0x5001));
			Check(r.game.adds == 4 && r.game.wrong == 0 && Logged("branch=settlers engine=23 ours=4 missing=0") && Logged("branch=settlers ok") && leaves.size() == 26 && leaves[23] == r.game.Form(r.game.Ours(0x5180)) &&
			          leaves[25] == r.game.Form(r.game.Ours(0x5199)) && r.game.Children(PresenceForms::kParent).back() == r.game.Form(r.game.Ours(0x5001)) && r.game.takes == 26,
				"links: a branch and three leaves that the engine has not linked are added, in the order of their ids");
		}
		{
			Rig r;
			for (const std::uint32_t i : { 0x5100u, 0x5101u }) r.game.Unhang(r.game.Ours(0x5000), r.game.Ours(i));
			r.game.deaf = true;
			r.Open();
			const bool deaf = r.game.adds == 2 && Logged("branch=sites engine=92 ours=0 missing=2") && Logged("LS presence branch=sites refused why=not every node") && Logged("branch=settlers ok");
			r.game.deaf = false;
			r.Publish(Rows());
			(void)r.Land(kMars);
			const bool shut = r.gates[0] == 0 && r.gates[1] == 1;
			Rig        s;
			s.game.Unhang(PresenceForms::kParent, s.game.Ours(0x5000));
			g_vtable[0x318 / 8] ^= 0x10;
			s.Open();
			Check(deaf && shut && s.game.adds == 0 && Logged("branch=sites engine=93 ours=0 missing=1"), "links: what cannot be added refuses that branch alone, and its gate stays shut; another function in the slot is not called");
		}
		// A branch of ours that is not as it must be: refused by itself, and without the settlers' the game keeps its own.
		const auto refused = [](const char* why, const std::function<void(PresenceForms&, void*)>& change) {
			Rig r;
			change(r.game, r.game.Form(r.game.Ours(0x5001)));
			r.Open();
			r.Publish(Rows());
			(void)r.Land(kMars);
			const bool good = Logged((std::string("LS presence branch=settlers refused why=") + why).c_str()) && r.game.takes == 0 && r.gates[1] == 0;
			if (!good) std::printf("     %s\n", why);
			return good && Logged("LS presence branch=sites ok") == (r.gates[0] == 1);
		};
		bool all = refused("its quota would not be asked for", [](PresenceForms&, void* node) { PresenceForms::Put<std::uint32_t>(node, 0x90, 0); });
		all &= refused("its gate is not there, or not a constant global", [](PresenceForms& g, void*) { PresenceForms::Put<std::uint32_t>(g.Form(g.Ours(0x808)), 0x20, 0); });
		all &= refused("the condition has another", [](PresenceForms& g, void*) { PresenceForms::Put<float>(g.ItemOf(g.Ours(0x5001), 861), 0x10, 3000); });
		all &= refused("the condition has another", [](PresenceForms& g, void*) { PresenceForms::Put<std::uint8_t>(g.ItemOf(g.Ours(0x5001), 861), 0x38, 0x60); });
		all &= refused("no such condition", [](PresenceForms& g, void*) { PresenceForms::Put<const void*>(g.ItemOf(g.Ours(0x5001), 74), 0x28, g.Form(g.Ours(0x806))); });
		all &= refused("another number", [](PresenceForms& g, void*) { PresenceForms::Put<const void*>(g.ItemOf(g.Ours(0x5001), 837), 8, nullptr); });
		all &= refused("not every node", [](PresenceForms&, void* node) { PresenceForms::Put<std::uintptr_t>(node, 0, 0x1234); });
		all &= refused("a form that it asks for", [](PresenceForms& g, void*) { PresenceForms::Put<std::uint32_t>(g.Form(g.Ours(0x807)), 0x58, 1); });
		Check(all, "branches: a wrong limit, gate, condition, count, vtable or condition form: that branch is refused, its gate stays shut, no settler leaf is taken out of the game's");
		{
			Rig r;
			PresenceForms::Put<std::uint32_t>(r.game.Form(r.game.Ours(0x807)), 0x58, 2);
			r.Open();
			Check(Logged("LS gate forced=2") && Logged("LS gate off why=a forced result") && r.game.SystemTests(860) == 9 && !Logged("LS gate system written"), "systems: our form with a forced answer: said, and no test is edited");
			Rig s;
			PresenceForms::Put<std::uintptr_t>(s.game.ItemOf(0x05B14F, 860), 0x28, kKeyword_NoHumans);
			s.game.Remove(0x24F5B4);
			s.Open();
			Check(Logged("LS gate skip record=05B14F why=param is an id") && Logged("LS gate skip record=24F5B4 why=form not found") && Logged("LS gate system written=7 param=id"), "systems: a record that is not as expected is left out, with its reason");
		}
		// Not installed: nothing at all. Our file gone or under another index.
		{
			Rig r;
			r.blocks.Load(kIndex);
			const bool off = r.lookups == 0 && g_log.empty() && r.game.General() && r.Land(kMars) == 0x5555 && r.game.reads == 0;
			r.Open();
			g_log.clear();
			const int asked = r.lookups;
			r.blocks.Drop();
			r.blocks.Load(DataEpoch::kNotActive);
			r.blocks.Log();
			(void)r.Land(kMars);
			Check(off && r.lookups == asked && r.game.reads == 0 && r.originals == 2 && g_log.size() == 1 && Logged("LS presence our file is not active any more"), "data load: without seat T1 no form is asked for; without our file nothing is written, one line");
		}
	}

	// ---------------------------------------------------------------- landing areas

	void TestLandings()
	{
		Rig r;
		r.Open();
		g_log.clear();
		r.game.Gate(false) = r.game.Gate(true) = 1;  // whoever set them
		const bool first = r.Land(kMars) == 0x5555 && r.quotas == Vanilla() && r.gates[0] == 0 && r.gates[1] == 0;
		r.blocks.Log();
		Check(first && Logged("level=0 step=0") && Logged("gate=0/0 stale=0 writes=0 load=1"), "landing: before a world state is published: the load order's quotas, both gates shut");

		bool same = true, gates = true;
		int  bodies = 0;
		for (const std::uint8_t level : { 1, 2, 3, 4 }) {
			for (const std::uint8_t traits : { 0, 1, 2, 5 }) {
				for (const Habitability habit : { kHabit_Low, kHabit_Medium, kHabit_High }) {
					for (const bool closed : { false, true }) {
						r.Publish({ RowFor(kMars, level, traits, habit, closed) });
						r.game.Gate(false) = r.game.Gate(true) = static_cast<float>(bodies % 2);  // the value of the landing before, or what a reset has made of it
						const Place p{ level, StepOf(level, 2, 4), { traits, habit }, !closed };
						same &= r.Land(kMars) == 0x5555 && r.quotas == r.Want(p) && r.shut;
						gates &= r.gates[0] == 1 && r.gates[1] == (SettlersOf(p) ? 1.0f : 0.0f);
						++bodies;
						r.blocks.Log();
					}
				}
			}
		}
		Check(same && bodies == 96 && r.Clean(), "landing: every kind of body: each quota as the table has it when the engine asks; what the reader hands out is given back each time");
		Check(gates, "landing: both gates are stored before each call, whatever they were; the settlers' is shut on a sparse harsh world and on a closed one");
		bool base = true;
		for (const std::string& line : g_log) base &= line.find("LS presence block ") != 0 || line.find(" base=186 ") != std::string::npos;
		Check(base && !Logged("fight") && !Logged("another writer"), "landing: the load order's sum is 186 in every line");

		r.Publish(Rows());
		g_log.clear();
		(void)r.Land(0x123456);
		r.blocks.Log();
		const Place nobody{ 1, 2, { 0, kHabit_Low }, true };
		Check(r.quotas == r.Want(nobody) && Logged("LS presence block body=00123456 level=1 step=2 traits=0 habit=low open=1 unknown=1 sum=25 base=186 gate=1/0"), "landing: a body in no row is sparse, without a trait");
		r.planetState = nullptr;
		const bool landed = r.Land(kMars) == 0x5555;
		r.blocks.Log();
		Check(landed && Logged("LS presence block body=00000000 level=1 "), "landing: no planet state: no body");
		r.planetState = r.planets;

		// A branch without its component, and one whose form is another thing.
		g_log.clear();
		r.game.without = r.game.Form(kBranches[2].form);
		void* const other = r.game.Form(kBranches[4].form);
		const auto  was = PresenceForms::Get<std::uintptr_t>(other, 0);
		PresenceForms::Put<std::uintptr_t>(other, 0, 0x1234);
		const std::vector<std::uint32_t> before = r.game.Quotas();
		const int                        reads = r.game.reads;
		(void)r.Land(kMars);
		const bool skipped = r.quotas[2] == before[2] && r.quotas[4] == before[4] && r.quotas[0] == r.Want({ 2, 4, { 2, kHabit_Low }, true })[0] && r.game.reads - reads >= 35 && r.Clean();
		r.game.without = nullptr;
		PresenceForms::Put<std::uintptr_t>(other, 0, was);
		Check(skipped, "landing: a branch without a quota component, or with another vtable, is left out");

		// The rows are another world's: a load has begun.
		r.blocks.state.Forget();
		std::vector<Row> moved = Rows();
		(void)r.Land(kEarth);
		const Place closed{ 2, 4, { 1, kHabit_Low }, false };
		Check(r.quotas == r.Want(closed) && r.gates[1] == 0 && r.shut, "landing: while a world is being loaded: the level of the data, and a closed body stays closed though its mission was done");
	}

	void TestOpened()
	{
		Rig r;
		r.Open();
		r.Publish(Rows());
		g_log.clear();
		(void)r.Land(kEarth);
		r.blocks.Log();
		const Place open{ 2, 4, { 1, kHabit_Low }, true };
		Check(r.open && r.quotas == r.Want(open) && r.gates[1] == 1 && r.game.BodyTests(0) && Logged("LS gate body back written=6") && !Logged("overlap"), "opened: the mission is done: the six body tests are open during the call and shut behind it, the open pattern");
		g_log.clear();
		(void)r.Land(kMars);
		r.blocks.Log();
		Check(r.shut && !Logged("LS gate body back"), "opened: on any other body they are never touched");

		r.inside = [&] { r.blocks.state.Forget(); };
		(void)r.Land(kEarth);
		Check(r.open && r.game.BodyTests(0), "opened: a load that begins during the call: shut behind it all the same");

		// A second call inside the first, on another thread.
		r.Publish(Rows());
		g_log.clear();
		bool between = false;
		r.inside = [&] {
			std::thread([&] { (void)r.Land(kEarth); }).join();
			between = r.game.BodyTests(0x60);
		};
		(void)r.Land(kEarth);
		r.blocks.Log();
		Check(between && r.game.BodyTests(0) && std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("LS presence overlap") == 0; }) == 1 && Logged("LS gate body back written=0") && Logged("LS gate body back written=6"),
			"opened: two calls at once: shut only behind the second, and said");
	}

	void TestReload()
	{
		Rig r;
		static std::uint8_t index = kIndex;
		r.data.Start([] { return index; });
		r.data.Subscribe(DataEpoch::kSubscriber_Presence, [] { g_rig->blocks.Drop(); }, [](std::uint8_t now) { g_rig->blocks.Load(now); });
		r.Open();
		r.Publish(Rows());
		(void)r.Land(kEarth);
		r.blocks.Log();
		r.game.Quota(0) = 40;  // nobody of ours

		// The forms go and come back at other addresses; a landing area in between is the game's own business.
		g_log.clear();
		r.data.Before();
		r.game.Free();
		const int  reads = r.game.reads;
		const bool inside = r.Land(kMars) == 0x5555 && r.game.reads == reads && r.game.Gone() && r.blocks.state.Stale() == 1;
		std::vector<std::uint8_t> memory(PresenceForms::kSize);
		index = 0x4A;
		PresenceForms again(memory.data(), Exe(), index);
		r.data.After();
		const bool quiet = g_log.empty();  // the reset's thread writes no line
		PresenceForms::Put<std::uint32_t>(r.planets, 0x80, kMars);
		(void)r.blocks.Run([](std::uintptr_t, std::uintptr_t) -> std::uintptr_t { return 0; }, 0, 0);  // before the frame job has run once
		const bool landed = again.Quotas() == r.Want({ 2, 4, { 2, kHabit_Low }, true }) && again.Gate(false) == 1 && again.Gate(true) == 1 && again.SystemTests(837) == 9 && again.GeneralAsksUs() && again.Children(PresenceForms::kHuman).size() == 90;
		r.blocks.Log();
		Check(inside && r.game.Gone() && quiet, "reload: from the release of the forms to the end of the plugin loader a landing area gets the engine's call and nothing else; the old memory is never touched, no line is written");
		Check(landed && again.wrong == 0 && again.reads == again.releases && Logged("LS gate system written=9 param=pointer load=2") && Logged("LS temple rule written=1 r=1500 load=2") && Logged("LS presence settler leaves taken=26 absent=0 children=116->90 load=2") &&
		          Logged("LS presence data load=2 index=4A") && Logged("base=186 gate=1/1") && Logged("LS presence stale=1") && !Logged("!!!!"),
			"reload: the new forms, under our file's new index: edited, linked, the leaves taken out and the quotas written, base 186 again");

		// The forms go while a call is between its copy of the pointers and its decision.
		again.onRead = [] {
			PresenceForms::now->onRead = nullptr;
			g_rig->data.Before();
		};
		const std::vector<std::uint32_t> before = again.Quotas();
		again.Gate(false) = again.Gate(true) = 7;
		PresenceForms::Put<std::uint32_t>(r.planets, 0x80, kEnlil);
		const std::uintptr_t result = r.blocks.Run([](std::uintptr_t, std::uintptr_t) -> std::uintptr_t { return 0x5555; }, 0, 0);
		Check(result == 0x5555 && again.Quotas() == before && again.Gate(false) == 7 && again.Gate(true) == 7 && r.blocks.state.Stale() == 2, "reload: it begins while a call reads the quotas: that call writes nothing, no gate either");
		r.data.After();
		r.blocks.Log();
		Check(Logged("LS !!!! presence: a landing area was being made while the game released its data"), "reload: and the next data load says so");
	}

	void TestKeptForms()  // one that keeps the forms (request 1)
	{
		Rig r;
		r.Open();
		const auto reset = [&] {  // the frame behind it, and one more
			g_log.clear();
			r.blocks.AfterReset(kIndex);
			r.blocks.Rewrite(kIndex);
			r.blocks.Log();
			r.blocks.Rewrite(kIndex);
		};
		const auto lines = [](const char* start) { return std::count_if(g_log.begin(), g_log.end(), [&](const std::string& l) { return l.find(start) == 0; }); };
		reset();
		const bool still = Logged("LS gate system ours=9 vanilla=0 other=0 rewritten=0") && Logged("LS temple rule ours=1 vanilla=0 other=0 rewritten=0") && Logged("LS presence settler leaves back=0") && !Logged("gate system left=") && r.game.takes == 26;
		std::vector<std::uint8_t> memory(PresenceForms::kSize);
		PresenceForms             again(memory.data(), Exe(), kIndex);  // the lists made anew
		reset();
		bool parted = true;  // what only block creation reads is written again
		for (const Record& test : kSystemTests) parted &= (again.ItemOf(test.form, 837) != nullptr) == (test.form == 0x05B14F || test.form == 0x05FF72 || test.form == 0x103CA3);
		Check(still && Logged("LS gate system ours=0 vanilla=9 other=0 rewritten=3") && Logged("LS temple rule ours=0 vanilla=1 other=0 rewritten=1") && again.GeneralAsksUs() && Logged("LS presence settler leaves back=26 again=26") && again.Children(PresenceForms::kHuman).size() == 90 &&
		          lines("LS temple rule") == 1 && lines("LS gate system ours=") == 1,
			"reset without a reload: the edits are counted; what it has undone is done again, once");
		Check(parted && again.SystemTests(860) == 6 && Logged("LS !!!! gate system left=6"), "reset without a reload: a test that quests and scans read too is not written while they may run, and the log says so");
		auto* const item = again.ItemOf(PresenceForms::kGeneral, 837);
		if (!item) {
			return;  // the check above has failed
		}
		PresenceForms::Put<float>(item, 0x10, 1);
		reset();
		const bool other = Logged("LS temple rule ours=0 vanilla=0 other=1 rewritten=0") && PresenceForms::Get<float>(item, 0x10) == 1;
		again.Remove(again.Ours(PresenceForms::kClear));
		reset();
		const bool gone = Logged("LS temple rule off why=form not found") && lines("LS temple rule") == 1;
		PresenceForms next(memory.data(), Exe(), kIndex);
		PresenceForms::Put<std::uint32_t>(next.Form(next.Ours(PresenceForms::kClear)), 0x58, 1);
		reset();
		Check(other, "reset without a reload: a temple test in another shape is counted and left");
		Check(gone && Logged("LS temple rule off why=a forced result") && lines("LS temple rule") == 1 && next.General(), "reset without a reload: our form of the clear ground is refused: one line with the reason, as at a data load");
	}

	void TestRewriteWaits()  // the reset has undone the edits, and a landing area is being made
	{
		const auto lines = [](const char* start) { return std::count_if(g_log.begin(), g_log.end(), [&](const std::string& l) { return l.find(start) == 0; }); };
		{
			Rig r;
			r.Open();
			std::vector<std::uint8_t> memory(PresenceForms::kSize);
			PresenceForms             again(memory.data(), Exe(), kIndex);
			const auto                asLoaded = [&] { return again.General() && again.SystemTests(860) == 9 && again.SystemTests(837) == 0; };
			g_log.clear();
			bool held = false, said = false;
			r.inside = [&] {
				r.blocks.AfterReset(kIndex);
				for (int frame = 0; frame < 5; ++frame) r.blocks.Rewrite(kIndex);
				held = asLoaded() && lines("LS presence rewrite waits") == 1 && g_log.size() == 2;  // and the leaves
				r.ms += 9'999;
				r.blocks.Rewrite(kIndex);
				held &= g_log.size() == 2;
				for (int more = 0; more < 2; ++more) {
					r.ms += 10'000;
					r.blocks.Rewrite(kIndex);
					r.blocks.Rewrite(kIndex);
				}
				said = lines("LS !!!! presence rewrite still waits") == 2 && g_log.size() == 4 && asLoaded();
			};
			(void)r.Land(kMars);
			Check(held && asLoaded(), "rewrite: refused while a landing area is being made: every condition stays as the game has it");
			Check(said, "rewrite: it does not wait in silence: at once, then every ten seconds");
			r.blocks.Rewrite(kIndex);
			const bool then = again.GeneralAsksUs() && again.SystemTests(837) == 3 && Logged("LS temple rule ours=0 vanilla=1 other=0 rewritten=1");
			if (auto* const item = again.ItemOf(PresenceForms::kGeneral, 837)) {
				PresenceForms::Put<std::uint8_t>(item, 0x38, 0);  // would be counted as another shape
			}
			for (int frame = 0; frame < 5; ++frame) r.blocks.Rewrite(kIndex);
			Check(then && lines("LS temple rule") == 1 && lines("LS gate system ours=") == 1, "rewrite: done in the first frame without a landing area in the making, and only once");
		}
		{
			// The data is loaded again in between: its edits are the load's.
			Rig r;
			r.Open();
			r.inside = [&] {
				r.blocks.AfterReset(kIndex);
				r.blocks.Rewrite(kIndex);
			};
			(void)r.Land(kMars);
			r.blocks.Drop();
			r.blocks.Load(kIndex);
			r.blocks.Log();
			g_log.clear();
			r.blocks.Rewrite(kIndex);
			Check(g_log.empty(), "rewrite: a data load takes the place of one that waits");
		}
		{
			// A landing area that begins while the stores are made waits before the engine reads anything.
			Rig r;
			r.Open();
			std::thread other;
			bool        waits = false;
			{
				const State::Alone hold(r.blocks.state);
				waits = static_cast<bool>(hold);
				other = std::thread([&] { (void)r.Land(kMars); });
				for (int i = 0; i < 2000 && r.blocks.state.Calls() == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				waits &= r.blocks.state.Calls() == 1 && r.game.reads == 0 && r.originals == 0;
			}
			other.join();
			bool busy = false;
			r.inside = [&] { busy = !State::Alone(r.blocks.state); };
			(void)r.Land(kMars);
			r.blocks.Drop();
			Check(waits && r.originals == 2 && busy && !State::Alone(r.blocks.state), "rewrite: a landing area that begins during the stores waits for their end; while one is made, or the forms are gone, nobody is alone");
		}
	}

	void TestNoWorld()  // the check rows of the world state fit, and then the galaxy gives no system
	{
		{
			Rig r;
			r.game.Unhang(PresenceForms::kHuman, kSettlerLeaves[3]);  // another mod's doing
			r.Open();
			const std::vector<void*> left = r.game.Children(PresenceForms::kHuman);
			g_log.clear();
			r.blocks.GiveBack();
			const bool waits = r.game.adds == 0 && r.game.Children(PresenceForms::kHuman).size() == 90;
			r.blocks.state.SetNoWorld();
			r.inside = [&] { r.blocks.GiveBack(); };
			(void)r.Land(kMars);
			const bool busy = r.game.adds == 0;  // while a landing area is made
			r.blocks.GiveBack();
			r.blocks.GiveBack();
			const std::vector<void*> now = r.game.Children(PresenceForms::kHuman);
			bool                     all = now.size() == 115 && std::equal(left.begin(), left.end(), now.begin());
			for (std::size_t i = 0; i < std::size(kSettlerLeaves); ++i) all &= (std::count(now.begin(), now.end(), r.game.Form(kSettlerLeaves[i])) == 1) == (i != 3);
			Check(waits && busy && all && r.game.adds == 25 && r.game.wrong == 0 && Logged("LS presence no world state: settler leaves given back=25 missing=0 children=90->115") && g_log.size() == 1,
				"no world: the leaves that we took go back into the game's branch, once, and not while a landing area is made; the one another mod has taken out stays out");
			const bool landed = r.Land(kMars) == 0x5555 && r.quotas == Vanilla() && r.gates[0] == 0 && r.gates[1] == 0;
			// Tables after all, without a new data load: the game keeps its settlers, ours stay shut.
			r.Publish(Rows());
			(void)r.Land(kMars);
			Check(landed && r.gates[0] == 1 && r.gates[1] == 0 && r.quotas == r.Want({ 2, 4, { 2, kHabit_Low }, true }), "no world: a landing area is the game's own; a world state that comes later opens the work places, not a second branch of settlers");
			g_log.clear();
			r.blocks.AfterReset(kIndex);
			r.blocks.Rewrite(kIndex);
			Check(r.game.Children(PresenceForms::kHuman).size() == 115 && !Logged("settler leaves"), "no world: a reset without a reload leaves them where they are");
			// The next data load begins anew.
			r.blocks.state.SetNoWorld();
			r.blocks.Drop();
			r.blocks.Load(kIndex);
			r.blocks.GiveBack();
			r.Publish(Rows());
			(void)r.Land(kMars);
			Check(r.game.Children(PresenceForms::kHuman).size() == 90 && r.gates[1] == 1, "no world: the next data load takes them out again and waits for its own world state");
		}
		{
			// A frame that ran inside the reset has found the galaxy half taken apart (review 2 of A2, finding 1).
			Rig r;
			r.Open();
			r.blocks.Drop();
			r.blocks.state.SetNoWorld();
			r.blocks.Load(kIndex);
			const bool forgotten = !r.blocks.state.NoWorld();
			r.blocks.GiveBack();
			r.Publish(Rows());
			(void)r.Land(kMars);
			Check(forgotten && r.game.adds == 0 && r.game.Children(PresenceForms::kHuman).size() == 90 && r.gates[1] == 1, "no world: said between the release and the new forms, it does not count for them: settlers come from one branch only");
		}
		{
			// A data load behind which our settler branch is refused has taken nothing: there is nothing to give back.
			Rig r;
			r.Open();
			r.blocks.Drop();
			PresenceForms::Put<std::uint32_t>(r.game.Form(r.game.Ours(0x5001)), 0x90, 0);
			r.blocks.Load(kIndex);
			r.blocks.state.SetNoWorld();
			r.blocks.GiveBack();
			Check(r.game.takes == 26 && r.game.adds == 0, "no world: only what this data load has taken out is given back");
		}
		{
			Rig r;
			r.Open();
			r.Publish(Rows());
			(void)r.Land(kEnlil);
			const bool sparse = r.quotas != Vanilla();
			r.blocks.state.SetNoWorld();  // the tables were asked for again
			(void)r.Land(kEnlil);
			presence::Row row;
			Check(sparse && r.quotas == Vanilla() && r.gates[0] == 0 && r.gates[1] == 0 && !r.blocks.state.Find(kEnlil, row) && !r.blocks.state.Current(), "no world: rows of before do not count any more: the load order's quotas come back");
		}
		{
			Rig r;
			r.Open();
			r.game.deaf = true;
			r.blocks.state.SetNoWorld();
			r.blocks.GiveBack();
			const bool deaf = r.game.adds == 26 && Logged("LS !!!! presence no world state: settler leaves given back=0 missing=26 children=90->90");
			Rig        s;
			s.Open();
			g_vtable[0x318 / 8] ^= 0x10;
			s.blocks.state.SetNoWorld();
			s.blocks.GiveBack();
			Check(deaf && s.game.adds == 0 && Logged("LS !!!! presence no world state: settler leaves given back=0 missing=26"), "no world: leaves that cannot be put back are said; another function in the slot is not called");
		}
	}

	bool Free(State& s)  // does somebody hold the state's mutex?
	{
		bool free = false;
		std::thread([&] {
			free = StatePeer::Mutex(s).try_lock();
			if (free) StatePeer::Mutex(s).unlock();
		}).join();
		return free;
	}

	void TestLocks()
	{
		Rig r;
		r.Open();
		r.Publish(Rows());
		static bool free;
		static int  asked;
		free = true;
		asked = 0;
		r.game.onRead = [] {
			++asked;
			free &= Free(g_rig->blocks.state);
		};
		r.inside = [&] { free &= Free(r.blocks.state); };
		(void)r.Land(kEarth);
		r.game.onRead = nullptr;
		Check(free && asked > 36, "locks: no lock of ours is held while a function of the engine runs");

		// A call counts before it gets its pointers: the release of the forms must see it.
		std::unique_lock held(StatePeer::Mutex(r.blocks.state));
		std::thread      other([&] { (void)r.Land(kMars); });
		for (int i = 0; i < 500 && r.blocks.state.Calls() == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
		const bool counted = r.blocks.state.Calls() == 1;
		held.unlock();
		other.join();
		Check(counted && r.blocks.state.Calls() == 0, "locks: a call is counted before it copies the pointers");
	}

	// The vtable slots in the file: seats::Refuse asks the same of the game (presence::SlotsAt).
	void TestSlots()
	{
		const auto slot = [](std::size_t at) { return PresenceForms::Get<std::uint64_t>(g_image.data(), kPresenceRows[kData_NodeVtable].At() + at); };
		const auto row = [](PresenceRow i) { return 0x140000000ull + kPresenceRows[i].At(); };
		Check(slot(kSlot_AddChild) == row(kFn_AddChild) && slot(kSlot_TakeChild) == row(kFn_TakeChild) && slot(kSlot_ReadQuota) == row(kFn_ReadQuota) && slot(0x368) == 0x1407C5700, "exe: slots +0x318, +0x328 and +0x360 of the node vtable; +0x368 is the getter that writes");
		Check(kPresenceRows[kData_NodeVtable].At() == kNodeVtableRva && kPresenceRows[kData_ConditionVtable].At() == kFormVtableRva && kPresenceRows[kData_BlockPlanetState].At() == 0x5FD9C30, "exe: the vtables and the planet state are the rows'");
		// SlotsAt on a copy whose pointers are moved to where it lies.
		std::vector<std::uint8_t> copy(g_image.begin(), g_image.end());
		const auto                base = reinterpret_cast<std::uintptr_t>(copy.data());
		for (const std::size_t at : { kSlot_AddChild, kSlot_TakeChild, kSlot_ReadQuota }) PresenceForms::Put<std::uint64_t>(copy.data(), kNodeVtableRva + at, slot(at) - 0x140000000ull + base);
		bool all = SlotsAt(base) == nullptr;
		for (const std::size_t at : { kSlot_AddChild, kSlot_TakeChild, kSlot_ReadQuota }) {
			copy[kNodeVtableRva + at] ^= 0x10;
			all &= SlotsAt(base) != nullptr;
			copy[kNodeVtableRva + at] ^= 0x10;
		}
		Check(all, "slots: each one that holds another function refuses the group");
	}
}

void TestPresenceSeats()
{
	TestDataLoad();
	TestLandings();
	TestOpened();
	TestReload();
	TestKeptForms();
	TestRewriteWaits();
	TestNoWorld();
	TestLocks();
	TestSlots();
}
