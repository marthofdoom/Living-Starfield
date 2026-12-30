// A full game reset on Linux: the data epoch, and what keeps a form pointer across the release of all forms and the plugin loader
// (Docs/PLAN-STARTER.md 4.3).
#include "HostTest.h"
#include "HostTestCampaign.h"

#include "DataEpoch.h"
#include "JobGate.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>

using namespace ls;

namespace
{
	// What a subscriber keeps, and the calls it gets.
	std::string       g_calls;
	std::atomic<int*> g_kept{ nullptr };
	int               g_old = 0, g_new = 0;
	std::uint8_t      g_index = 0x12;
	DataEpoch*        g_epoch = nullptr;

	std::uint8_t Find()
	{
		g_calls += "find ";
		return g_index;
	}
	void Drop()
	{
		g_calls += g_epoch->Loading() ? "drop " : "drop-before-the-epoch ";
		g_kept.store(nullptr, std::memory_order_seq_cst);
	}
	void Load(std::uint8_t index)
	{
		g_calls += g_epoch->Loading() && g_epoch->EsmIndex() == index ? "load " : "load-too-early-or-late ";
		g_kept.store(&g_new, std::memory_order_seq_cst);
	}
	void OnAnotherThread(void (*work)()) { std::thread(work).join(); }

	void TestEpoch()
	{
		DataEpoch epoch;
		g_epoch = &epoch;
		g_calls.clear();
		epoch.Start(&Find);
		epoch.Subscribe(DataEpoch::kSubscriber_Save, &Drop, &Load);
		epoch.Subscribe(DataEpoch::kSubscriber_Spine, &Drop, nullptr);
		const bool begun = epoch.Epoch() == 0 && !epoch.Loading() && epoch.EsmIndex() == 0x12 && g_calls == "find ";
		g_kept = &g_old;
		g_calls.clear();
		epoch.Before();
		const bool open = epoch.Epoch() == 1 && epoch.Loading() && !g_kept.load() && g_calls == "drop drop ";
		g_index = 0x15;
		epoch.After();
		Check(begun && open && epoch.Epoch() == 2 && epoch.EsmIndex() == 0x15 && g_kept.load() == &g_new && g_calls == "drop drop find load ",
			"epoch: odd from R1 to R2; R1 has every kept pointer dropped, R2 asks for our file's index first, then has them kept again, and only then the epoch is even");
		epoch.Before();
		epoch.Before();
		const bool twice = epoch.Epoch() == 3;
		epoch.After();
		const bool closed = epoch.Epoch() == 4;
		epoch.After();
		Check(twice && closed && epoch.Epoch() == 6, "epoch: R1 twice stays odd, R2 alone still moves it on, to an even one");
		g_index = DataEpoch::kNotActive;
		epoch.Before();
		epoch.After();
		Check(epoch.Epoch() == 8 && epoch.EsmIndex() == DataEpoch::kNotActive, "epoch: our file not loaded any more: the index says so, the epoch goes on");
		g_index = 0x12;

		// Somebody keeps a pointer while the reset runs on another thread: it comes at every place in between.
		const auto store = [] { g_kept.store(&g_old, std::memory_order_seq_cst); };
		const auto drop = [] { g_kept.store(nullptr, std::memory_order_seq_cst); };
		const auto release = [] { g_epoch->Before(); };
		const auto whole = [] {
			g_epoch->Before();
			g_epoch->After();
		};
		const bool plain = epoch.Keep([] { return true; }, store, drop) && g_kept.load() == &g_old;
		Check(plain && !epoch.Keep([] { return false; }, store, drop) && !g_kept.load(), "keep: nothing in the way: what is found is kept, what is not found is dropped");
		bool stored = false;
		const auto noted = [&] {
			stored = true;
			store();
		};
		const bool behindFind = epoch.Keep([&] { OnAnotherThread(release); return true; }, noted, drop);
		const bool odd = epoch.Keep([] { return true; }, noted, drop);
		Check(!behindFind && !odd && !stored && !g_kept.load(), "keep: the forms go between the lookup and the store: nothing is stored, and nothing while they are away");
		epoch.After();
		const bool wholeBehindFind = epoch.Keep([&] { OnAnotherThread(whole); return true; }, noted, drop);
		Check(!wholeBehindFind && !stored && g_kept.load() == &g_new, "keep: a whole reset between the lookup and the store: the new pointer stays, the old one is not stored over it");
		const bool behindStore = epoch.Keep([] { return true; }, [&] { OnAnotherThread(release); store(); }, drop);
		Check(!behindStore && !g_kept.load(), "keep: the forms go right before the store: the old pointer is taken back");
		epoch.After();
		const bool wholeBehindStore = epoch.Keep([] { return true; }, [&] { OnAnotherThread(whole); store(); }, drop);
		Check(!wholeBehindStore && !g_kept.load() && !epoch.Loading(), "keep: a whole reset right before the store: the old pointer is taken back");

		// The same with two threads that know nothing of each other: once a reset is done and the keeper has come back, no old pointer.
		std::atomic<bool> stop{ false };
		std::atomic<int*> current{ &g_old };
		std::atomic<int*> kept{ nullptr };
		static std::atomic<int*>* s_kept;
		s_kept = &kept;
		static int       forms[2];
		static DataEpoch race;
		race.Start(&Find);
		race.Subscribe(DataEpoch::kSubscriber_Save, [] { s_kept->store(nullptr, std::memory_order_seq_cst); }, nullptr);
		current = &forms[0];
		std::atomic<int> rounds{ 0 };
		std::thread      keeper([&] {
            while (!stop.load()) {
                int* found = nullptr;
                race.Keep([&] { return found = current.load(), true; }, [&] { kept.store(found, std::memory_order_seq_cst); }, [&] { kept.store(nullptr, std::memory_order_seq_cst); });
                rounds.fetch_add(1);
            }
        });
		int wrong = 0;
		for (int i = 1; i <= 20000; ++i) {
			race.Before();
			current = &forms[i & 1];
			const int at = rounds.load();
			while (rounds.load() == at) std::this_thread::yield();  // the call that was under way has come back
			wrong += kept.load() != nullptr;
			race.After();
			for (int j = i % 50; j > 0; --j) std::this_thread::yield();
		}
		stop = true;
		keeper.join();
		Check(wrong == 0, "keep: 20,000 resets against a thread that keeps all the time: with the forms away nothing is ever left behind");
		g_calls.clear();
	}
}

namespace
{
	void TestGate()
	{
		using Step = JobGate::Step;
		constexpr std::uint8_t kIndex = 0x12;
		JobGate                gate;
		gate.Start(4);
		Check(gate.Next(false, 0, 4, kIndex) == Step::Run && gate.Next(false, 0, 4, kIndex) == Step::Run, "gate: no reset: every frame runs, the first one too");
		Check(gate.Next(false, 0, 5, kIndex) == Step::Wait && gate.Next(false, 0, 5, kIndex) == Step::Wait && gate.Next(false, 0, 6, kIndex) == Step::RunAfterReset && gate.Reloaded() &&
		          gate.Next(false, 0, 6, kIndex) == Step::Run,
			"gate: while the epoch is odd nothing runs; the first run behind it asks everything again, once");
		Check(gate.Next(false, 0, 10, kIndex) == Step::RunAfterReset && gate.Reloaded() && gate.Next(false, 0, 10, kIndex) == Step::Run,
			"gate: two whole resets between two runs, nothing of them seen: the epoch alone says so");
		// New Game Plus: an inline reset, the engine's main loop waits for it with small frames. The plugins are loaded, the galaxy is not there yet.
		bool held = true;
		for (const std::uint8_t request : { 0x86, 0x85, 0x82, 0x01 }) {
			held &= gate.Next(false, request, 12, kIndex) == Step::Wait;
		}
		Check(held && gate.Next(false, 0, 12, kIndex) == Step::RunAfterReset && gate.Reloaded(), "gate: the reset's request byte holds the job back until the reset is over, also with the epoch even and moved");
		Check(gate.Next(false, 0x01, 12, kIndex) == Step::Wait && gate.Next(false, 0, 12, kIndex) == Step::Run, "gate: the byte only holds back: whether there was a reset it does not say");
		Check(gate.Next(true, 0x01, 12, kIndex) == Step::Wait && gate.Next(false, 0, 12, kIndex) == Step::RunAfterReset && !gate.Reloaded() && gate.Next(false, 0, 12, kIndex) == Step::Run,
			"gate: a posted reset that keeps the forms: the engine's answer alone, and the forms are the old ones");
		Check(gate.Next(true, 0x82, 14, DataEpoch::kNotActive) == Step::Wait && gate.Next(false, 0x82, 14, DataEpoch::kNotActive) == Step::Wait &&
		          gate.Next(false, 0, 14, DataEpoch::kNotActive) == Step::GiveUp,
			"gate: our file is not in the new plugin list: the job gives up, and not before the reset is over");
	}
}

// ---------------------------------------------------------------- the campaign globals

namespace
{
	using hosttest::Campaigns;
	using hosttest::What;
	using save::SaveReport;
	using save::SetLe;

	// The game's forms by id. A released one keeps its memory here, filled with 0xDD: whoever writes to it is seen.
	struct Forms
	{
		std::map<std::uint32_t, hosttest::Globals*> files;  // by the index of the file: its five globals
		std::vector<std::uint32_t>                  asked;
		bool                                        away = false;
	};
	Forms                g_world;
	hosttest::Campaigns* g_campaigns = nullptr;
	std::uint8_t         g_ourIndex = 0x12;
	void*                Lookup(std::uint32_t id)
	{
		g_world.asked.push_back(id);
		const auto at = g_world.files.find(id >> 24);
		return g_world.away || at == g_world.files.end() || (id & 0xFFFFFF) - 0x800 > 4 ? nullptr : at->second->form[(id & 0xFFFFFF) - 0x800];
	}
	void Release(hosttest::Globals& forms)
	{
		std::memset(forms.form, 0xDD, sizeof(forms.form));
		g_world.away = true;
	}
	bool Untouched(const hosttest::Globals& forms)
	{
		const auto* const b = &forms.form[0][0];
		return std::all_of(b, b + sizeof(forms.form), [](std::uint8_t x) { return x == 0xDD; });
	}
	// What the frame job does first.
	bool Refresh(Campaigns& c, const char*& why) { return c.s.cells.Refresh(&Lookup, g_dataEpoch.EsmIndex(), why); }

	void TestGlobals()
	{
		using hosttest::Globals;
		Campaigns c;
		g_campaigns = &c;
		static Globals first, second, third, foreign;
		first.Init(0x12);
		g_world = Forms{};
		g_world.files = { { 0x12, &first } };
		g_ourIndex = 0x12;
		g_dataEpoch.Start([]() -> std::uint8_t { return g_ourIndex; });
		g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Save, [] { g_campaigns->s.cells.Forget(); }, [](std::uint8_t index) { g_campaigns->s.cells.Renew(&Lookup, index); });
		g_dataEpoch.Subscribe(DataEpoch::kSubscriber_Spine, nullptr, nullptr);
		const char* why = "";
		bool        ok = Refresh(c, why);
		c.Frame();
		SaveReport r = c.s.PreSave(c.Now());
		const auto kept = first.All();
		ok &= r.what == What::Written && kept[3] == 1 && c.files.writes == 1;

		// Quit to the main menu, then a load before the job has run once.
		g_dataEpoch.Before();
		Release(first);
		c.s.PreLoad();
		const bool notZeroed = Untouched(first);  // a failed load would put back what it read there
		c.s.EndFailedLoad();
		r = c.s.PreSave(c.Now());
		const bool away = notZeroed && !c.s.cells.Ready() && !Refresh(c, why) && !*why && Untouched(first) && r.what == What::NotInStep && c.files.writes == 1;
		second.Init(0x12);
		second.Set({ 9, 9, 9, 9, 9 });  // so that the zeros below are seen to be written
		g_world.files = { { 0x12, &second } };
		g_world.away = false;
		g_dataEpoch.After();
		c.s.PreLoad();
		const bool zeroed = second.All() == hosttest::kNoGlobals && Untouched(first);
		second.Set(kept);
		c.s.LoadDone();
		const bool frame = Refresh(c, why);
		c.Frame();
		r = c.s.PreSave(c.Now());
		Check(ok && away && zeroed && frame && r.what == What::Written && r.seq == 2 && c.files.writes == 2 && second.Get(3) == 2 && Untouched(first),
			"globals: while the forms are away nothing is written and nothing asked for; a load right behind the reset zeroes the new globals; nobody touches the released ones");

		// Another plugin list: ours is at 0x15 now, and at 0x12 is a file that has globals with the same local ids.
		g_dataEpoch.Before();
		Release(second);
		third.Init(0x15);
		foreign.Init(0x12);
		foreign.Set({ 41, 42, 43, 44, 45 });
		g_world.files = { { 0x12, &foreign }, { 0x15, &third } };
		g_world.away = false;
		g_world.asked.clear();
		g_ourIndex = 0x15;
		g_dataEpoch.After();
		c.s.PreLoad();
		third.Set(kept);
		c.s.LoadDone();
		const bool found = Refresh(c, why);
		c.Frame();
		r = c.s.PreSave(c.Now());
		Check(found && r.what == What::Written && third.Get(3) == 2 && foreign.All() == std::array<float, 5>{ 41, 42, 43, 44, 45 } && Untouched(second) && !g_world.asked.empty() &&
		          std::all_of(g_world.asked.begin(), g_world.asked.end(), [](std::uint32_t id) { return id >> 24 == 0x15; }),
			"globals: with another plugin list ours are found under the new index, and another file's globals under the old one are left alone");

		// A form with another id than the one asked for is not ours.
		SetLe(third.form[2] + game::kForm_Id, std::uint32_t{ 0x12000802 });
		const bool other = !Refresh(c, why) && std::strcmp(why, "LS_CampaignC") == 0 && !c.s.cells.Ready();
		SetLe(third.form[2] + game::kForm_Id, std::uint32_t{ 0x15000802 });
		Check(other && Refresh(c, why), "globals: a form that carries another id than the one asked for is refused");

		// The reset begins while the job looks the globals up.
		const auto racing = [](std::uint32_t id) -> void* {
			void* const form = Lookup(id);
			if ((id & 0xFFFFFF) == 0x804) {
				g_dataEpoch.Before();
				Release(third);
			}
			return form;
		};
		const bool raced = !c.s.cells.Refresh(racing, 0x15, why) && !*why && !c.s.cells.Ready();
		c.s.PreLoad();
		const bool noZeros = Untouched(third);
		c.s.EndFailedLoad();
		Check(raced && noZeros && Untouched(third), "globals: the forms go while the job looks them up: none is kept, and it is not called missing");

		// The new plugin list has not got our file.
		g_world.files = { { 0x12, &foreign } };
		g_world.away = false;
		g_world.asked.clear();
		g_ourIndex = DataEpoch::kNotActive;
		const int writes = c.files.writes;
		g_dataEpoch.After();
		JobGate gate;
		gate.Start(g_dataEpoch.Epoch() - 2);
		const bool gives = gate.Next(false, 0, g_dataEpoch.Epoch(), g_dataEpoch.EsmIndex()) == JobGate::Step::GiveUp;
		c.s.PreLoad();
		c.s.LoadDone();
		c.s.GiveUp();
		r = c.s.PreSave(c.Now());
		Check(gives && !c.s.cells.Ready() && !Refresh(c, why) && r.what == What::NotInStep && c.files.writes == writes && g_world.asked.empty() && Untouched(third) &&
		          foreign.All() == std::array<float, 5>{ 41, 42, 43, 44, 45 },
			"globals: without our file no form is asked for, no save gets a file, and the job gives up");
		g_ourIndex = 0x12;
		g_dataEpoch.Start([]() -> std::uint8_t { return g_ourIndex; });
	}
}

void TestReset()
{
	TestEpoch();
	TestGate();
	TestGlobals();
}
