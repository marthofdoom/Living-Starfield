#pragma once
// Part of LoadTest.cpp: site quotas and human presence through the finished DLL (Docs/PLAN-ALPHA.md 9.1 item 6): what it does to the
// game's forms at a data load, and what the engine's function finds behind seat T1. The forms are those of PresenceForms.h, in pages
// of their own: released ones are filled with 0xDD and closed, so that a read of them is seen as well as a write.
namespace
{
	constexpr std::uint32_t kReadQuota = 0x7C56A0, kTakeChild = 0x7C1010, kAddChild = 0x7C0DC0;
	std::uint8_t*           g_presenceMemory[4] = {};
	int                     g_presenceNow = -1;
	std::unique_ptr<PresenceForms> g_presence;
	bool                    g_presenceAway = false;
	std::atomic<int>        g_touched{ 0 };  // accesses to released forms

	LONG CALLBACK Touched(EXCEPTION_POINTERS* e)
	{
		const EXCEPTION_RECORD& r = *e->ExceptionRecord;
		if (r.ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r.NumberParameters < 2) return EXCEPTION_CONTINUE_SEARCH;
		auto* const at = reinterpret_cast<std::uint8_t*>(r.ExceptionInformation[1]);
		for (std::uint8_t* const memory : g_presenceMemory) {
			if (memory && at >= memory && at < memory + PresenceForms::kSize) {
				++g_touched;
				DWORD old = 0;
				VirtualProtect(memory, PresenceForms::kSize, PAGE_READWRITE, &old);  // seen: the test goes on
				return EXCEPTION_CONTINUE_EXECUTION;
			}
		}
		return EXCEPTION_CONTINUE_SEARCH;
	}
	void MakePresence(std::uint8_t index)  // the plugin loader's part
	{
		std::uint8_t*& memory = g_presenceMemory[++g_presenceNow];
		memory = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, PresenceForms::kSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
		g_presence = std::make_unique<PresenceForms>(memory, kBase, index);
		g_presenceAway = false;
	}
	void FreePresence()
	{
		if (!g_presence) return;
		g_presence->Free();
		g_presenceAway = true;
		DWORD old = 0;
		VirtualProtect(g_presenceMemory[g_presenceNow], PresenceForms::kSize, PAGE_NOACCESS, &old);
	}
	bool PresenceGone(int which)  // released, and nobody has looked at it or written to it
	{
		DWORD old = 0;
		VirtualProtect(g_presenceMemory[which], PresenceForms::kSize, PAGE_READWRITE, &old);
		const bool gone = std::all_of(g_presenceMemory[which], g_presenceMemory[which] + PresenceForms::kSize, [](std::uint8_t b) { return b == 0xDD; });
		VirtualProtect(g_presenceMemory[which], PresenceForms::kSize, PAGE_NOACCESS, &old);
		return gone && g_touched == 0;
	}

	// Behind seat T1: what the engine finds when it makes a landing area.
	struct Landed
	{
		int                        calls = 0;
		std::vector<std::uint32_t> quotas;
		float                      sites = -1, settlers = -1;
		bool                       shut = false, open = false;
	};
	Landed         g_landed;
	std::uintptr_t ModelBlock(std::uintptr_t manager, std::uintptr_t request)
	{
		++g_landed.calls;
		if (!g_presenceAway) {
			g_landed.quotas = g_presence->Quotas();
			g_landed.sites = g_presence->Gate(false);
			g_landed.settlers = g_presence->Gate(true);
			g_landed.shut = g_presence->BodyTests(0);
			g_landed.open = g_presence->BodyTests(0x60);
		}
		return manager == 0x3333 && request == 0x4444 ? 0x5555 : 0;
	}
	bool LandOn(std::uint32_t body)  // on a worker, through the seat, without a run of the frame job
	{
		const auto     here = Get<std::uint32_t>(g_world, 0x80);
		std::uintptr_t result = 0;
		Put<std::uint32_t>(g_world, 0x80, body);
		g_landed = {};
		std::thread([&] { result = reinterpret_cast<TwoFn>(Through(kRelease[22].at))(0x3333, 0x4444); }).join();
		Put<std::uint32_t>(g_world, 0x80, here);
		return result == 0x5555 && g_landed.calls == 1;
	}

	void PresenceModel()  // before the plugin loads
	{
		MakePresence(kIndex);
		AddVectoredExceptionHandler(1, &Touched);
		g_lateRedirects.push_back({ kBlockCreation, {}, reinterpret_cast<const void*>(&ModelBlock), {}, 0 });
		g_lateRedirects.push_back({ kReadQuota, {}, reinterpret_cast<const void*>(&PresenceForms::Read), {}, 0 });
		// These two are called while the plugin looks at the code, too. Five bytes behind their checked prologue are free: a jump to a
		// stub that takes the four pushes back. mov [rsp + 0x10], rbx and mov [rsp + 0x18], rbp have changed no register.
		static std::uint8_t* const stubs = static_cast<std::uint8_t*>(VirtualAlloc(g_pool + kPoolSize + 0x100000, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
		std::uint8_t*              at = stubs;
		const auto                 over = [&](std::uint32_t function, std::uint8_t third, const void* to) {
			const std::uint8_t code[] = { 0x41, 0x5E, 0x41, third, 0x5F, 0x5E, 0x48, 0xB8 };  // pop r14; pop r13 or r12; pop rdi; pop rsi; mov rax, to
			std::memcpy(at, code, sizeof(code));
			Put<const void*>(at, 8, to);
			at[16] = 0xFF;  // jmp rax
			at[17] = 0xE0;
			Image()[function + 0x10] = 0xE9;
			Put<std::int32_t>(Image(), function + 0x11, static_cast<std::int32_t>(at - (Image() + function + 0x15)));
			at += 32;
		};
		over(kTakeChild, 0x5D, reinterpret_cast<const void*>(&PresenceForms::Take));
		over(kAddChild, 0x5C, reinterpret_cast<const void*>(&PresenceForms::Add));
		FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
	}
	std::uint32_t QuotaIn(const std::vector<std::uint32_t>& quotas, std::uint32_t branch)
	{
		for (std::size_t i = 0; i < quotas.size(); ++i) {
			if (ls::presence::kBranches[i].form == branch) return quotas[i];
		}
		return 0;
	}
	bool Vanilla(const std::vector<std::uint32_t>& quotas)
	{
		bool all = quotas.size() == ls::presence::kBranchCount;
		for (std::size_t i = 0; all && i < quotas.size(); ++i) all = quotas[i] == ls::presence::kBranches[i].vanilla;
		return all;
	}
	bool Untouched()  // the forms are as the game has made them
	{
		return g_presence->SystemTests(860) == 9 && g_presence->SystemTests(837) == 0 && g_presence->takes == 0 && g_presence->adds == 0 && g_presence->reads == 0 && g_presence->Gate(false) == 0 && g_presence->Gate(true) == 0 &&
		       g_presence->General() && Vanilla(g_presence->Quotas());
	}

	void ScenarioPresence()
	{
		PresenceModel();
		const bool started = StartWorld();
		Check(started && Logged("LS installed T1 ") && Logged("LS presence forms found=45 load=1") && Logged("LS presence data load=1 index=42 thread=main") && Logged("LS gate found records=9 system=9 body=6") &&
		          Logged("LS gate system written=9 param=pointer load=1") && Logged("LS presence linked branch=sites engine=94 ours=0 missing=0") && Logged("LS presence linked branch=settlers engine=27 ours=0 missing=0") &&
		          Logged("LS presence settler leaves taken=26 absent=0 children=116->90 load=1") && g_presence->SystemTests(837) == 9 && g_presence->wrong == 0 && !Logged("LS !!!! presence") &&
		          g_presence->GeneralAsksUs() && Logged("LS temple rule written=1 r=1500 load=1"),
			"presence: at the data load: ordinary sites stay 1,500 m away from temples, 45 forms, nine tests changed, our branches linked, 26 leaves taken out through the game's own function");
		const bool early = LandOn(kSecondBody) && Vanilla(g_landed.quotas) && g_landed.sites == 0 && g_landed.settlers == 0;
		Frames(20);
		const bool landed = LandOn(kSecondBody);
		const auto q = g_landed;
		Frames(1);
		Check(early && landed && QuotaIn(q.quotas, 0x380F28) == 6 && QuotaIn(q.quotas, 0x06191F) == 3 && QuotaIn(q.quotas, 0x20583C) == 5 && QuotaIn(q.quotas, 0x2C40FA) == 4 && QuotaIn(q.quotas, 0x163FD9) == 3 &&
		          QuotaIn(q.quotas, 0x061914) == 2 && QuotaIn(q.quotas, 0x23408A) == 2 && QuotaIn(q.quotas, 0x005000) == 6 && QuotaIn(q.quotas, 0x005001) == 3 && q.sites == 1 && q.settlers == 1 && q.shut &&
		          Logged("LS presence block body=00200002 level=2 step=4 traits=0 habit=medium open=1 unknown=0 sum=34 base=186 gate=1/1"),
			"presence: before the first frame the game's quotas; then an open world is made with 34 places, 3 of them settlers', by quotas that stand when the engine asks");
		const bool earth = LandOn(kEarthForm) && QuotaIn(g_landed.quotas, 0x061914) == 1 && QuotaIn(g_landed.quotas, 0x23408A) == 3 && QuotaIn(g_landed.quotas, 0x005000) == 1 && g_landed.sites == 1 && g_landed.settlers == 0 && g_landed.shut;
		Frames(1);
		Check(earth && Logged("LS presence block body=0005DEB5 level=2 step=4 traits=0 habit=medium open=0 unknown=0 sum=34 base=186 gate=1/0") && !Logged("LS gate body back"),
			"presence: a closed body: no settlers, its tests stay shut");
		Option(13) = 6;
		Frames(20);
		const bool step = LandOn(kSecondBody) && QuotaIn(g_landed.quotas, 0x005000) == 10;
		Frames(1);
		Check(step && Logged("level=2 step=6 traits=0 habit=medium open=1 unknown=0 sum=40 base=186 gate=1/1"), "presence: the density option moves the step of the next landing area");
		Option(13) = 4;
		// The mission is done an hour later; then a load begins and is not over yet.
		Put<std::uint32_t>(g_quest, 0x114, 2);
		GoTo(100 + 1.1f / 24);
		Frames(20);
		const bool opened = LandOn(kEarthForm) && g_landed.open && g_landed.settlers == 1 && g_presence->BodyTests(0);
		Frames(1);
		const bool back = Logged("LS gate body back written=6");
		const Kept one = Save();
		Load(one);
		const bool begun = LandOn(kEarthForm) && g_landed.shut && g_landed.settlers == 0 && QuotaIn(g_landed.quotas, 0x005000) == 1;
		Frames(2);
		const bool after = LandOn(kEarthForm) && g_landed.open;
		Check(opened && back && begun && after && g_presence->BodyTests(0) && g_presence->wrong == 0 && g_presence->reads == g_presence->releases,
			"presence: its mission done, it is open to people while its landing area is made; behind a load it is closed until a frame has seen the new world");
	}

	// Without seat T1, or with another function in a slot of the nodes' vtable: the unchanged game.
	void NoPresence(const char* why, const char* what)
	{
		PresenceModel();
		const bool started = StartWorld();
		Put<std::uint32_t>(g_world, 0x80, kEarthForm);
		Frames(20);
		const Kept one = Save();
		Check(started && Logged((std::string("LS !!!! seat group S-presence: not installed: ") + why).c_str()) && Untouched() && !Logged("LS presence forms") && !Logged("LS gate ") && !Logged("LS temple rule") && Get<float>(g_band, 0x48) == 2 && GoodFile(one, 4) &&
		          g_messages.size() == 1 && g_messages[0].find("the number of sites on a world is the game's") != std::string::npos && !Logged("LS REFUSED"),
			what);
	}
	void ScenarioNoPresence()
	{
		Image()[kRelease[22].at + 2] ^= 1;
		NoPresence("T1 ", "nopresence: a changed byte at T1: no form is touched, both gates stay shut, one message; saves and the world go on");
	}
#ifdef LS_DEV_DENSITYTEST
	void ScenarioTempleOff()  // the test ini switches the empty ground around temples off
	{
		PresenceModel();
		g_startIni = "bTempleClear=0\r\n";
		const bool started = StartWorld();
		Frames(1);
		Check(started && g_presence->General() && Count("LS temple rule off (dev)") == 1 && Count("LS temple rule") == 1 && g_presence->SystemTests(837) == 9, "templeoff: dev: bTempleClear=0: the game's branch is as loaded, everything else is applied");
	}
	void ScenarioTempleWord()  // and asks for the distance to other places than temples
	{
		PresenceModel();
		g_startIni = "uTempleKeyword=000C21AD\r\n";
		const bool        started = StartWorld();
		const auto* const clear = g_presence->ItemOf(g_presence->Ours(PresenceForms::kClear), 861);
		const auto* const second = Get<const std::uint8_t*>(clear, 8);
		Frames(1);
		Check(started && g_presence->GeneralAsksUs() && Get<const void*>(clear, 0x28) == g_presence->Form(PresenceForms::kZone) && Get<const void*>(second, 0x28) == g_presence->Form(PresenceForms::kPlaces) && Get<float>(second, 0x10) == 1500 &&
		          Logged("LS temple rule asks for keyword=000C21AD (dev)") && Logged("LS temple rule written=1 r=1500 load=1"),
			"templeword: dev: uTempleKeyword stands in our form in the place of the temples' keyword, in memory");
	}
	void ScenarioTempleNoWord()
	{
		PresenceModel();
		g_startIni = "uTempleKeyword=00ABCDEF\r\n";
		const bool started = StartWorld();
		Frames(1);
		Check(started && g_presence->General() && Logged("LS temple rule off why=form not found"), "templenoword: dev: a keyword that does not exist: no rule, and the log says so");
	}
#endif
	void ScenarioNoSlot()
	{
		Image()[0x4B41200 + 0x328] ^= 0x10;
		NoPresence("vtable slot +0x328 ", "noslot: another function in the vtable slot: the same");
	}
	void ScenarioNoPresenceTables()  // the check rows fit, but the galaxy gives no system: found out frames after the data load
	{
		g_noBodies = true;
		PresenceModel();
		const bool started = StartWorld();
		const bool taken = g_presence->takes == 26 && g_presence->Children(PresenceForms::kHuman).size() == 90;
		Frames(20);
		const bool landed = LandOn(kSecondBody) && Vanilla(g_landed.quotas) && g_landed.sites == 0 && g_landed.settlers == 0;
		Check(started && taken && landed && g_presence->adds == 26 && g_presence->Children(PresenceForms::kHuman).size() == 116 && g_presence->wrong == 0 && Count("LS !!!! spine tables empty") == 1 &&
		          Count("LS presence no world state: settler leaves given back=26 missing=0 children=90->116") == 1,
			"nopresencetables: the galaxy gives no system: quotas as loaded, both gates shut, and the game's branch gets its settlers back");
	}
	void ScenarioNoPresenceWorld()  // the world state cannot be used: the systems are open, the quotas the game's
	{
		Image()[kParentOf] ^= 1;
		PresenceModel();
		const bool started = StartWorld();
		Frames(20);
		const bool landed = LandOn(kSecondBody) && Vanilla(g_landed.quotas) && g_landed.sites == 0 && g_landed.settlers == 0;
		Check(started && landed && g_presence->takes == 0 && g_presence->SystemTests(837) == 9 && Count("LS presence no world state: quotas as loaded") == 1, "nopresenceworld: no world state: quotas as loaded, both gates shut, the settlers stay in the game's branch");
	}
}
