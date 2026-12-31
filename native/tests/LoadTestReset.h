#pragma once
// Part of LoadTest.cpp: a full game reset through the finished DLL's own seats R1 and R2 (Docs/PLAN-STARTER.md 4.3). A small model
// of the engine's part stands behind them: the first original releases our file's forms, which here means that their memory is
// filled with 0xDD and must stay so, the second makes new ones, under another index of our file.
namespace
{
	constexpr std::uint8_t kNewIndex = 0x4A;
	struct OwnFile  // the forms of our file, as one plugin load has made them
	{
		alignas(16) std::uint8_t options[kOptionForms][0x100], yesNo[0x100], globals[5][0x80], band[0x80];
	};
	OwnFile g_own[3];
	int     g_ownNow = -1;  // which of them; -1: those of the first data load (LoadTest.cpp, LoadTestWorld.h)
	bool    g_formsAway = false;
	int     g_askedWhileAway = 0;

	bool OwnForms(std::uint32_t id, void*& form)
	{
		form = nullptr;
		if (g_formsAway) {
			++g_askedWhileAway;
			return true;
		}
		if (g_ownNow < 0 || (id >> 24) == 0) {
			return false;
		}
		OwnFile&            own = g_own[g_ownNow];
		const std::uint32_t local = id & 0xFFFFFF;
		if ((id >> 24) == Get<std::uint8_t>(g_file, 0x218)) {
			form = local >= 0x800 && local <= 0x804 ? own.globals[local - 0x800] :
			       local == 0x805                   ? own.band :
			       OptionAt(local) >= 0                ? own.options[OptionAt(local)] :
			       local == 0x914                   ? own.yesNo :
			                                          nullptr;
			if (!form && PresenceForms::now) form = PresenceForms::now->Form(id);
		}
		return true;
	}

	// The plugin loader's part: new forms, with the values of the records.
	void MakeForms(std::uint8_t index)
	{
		OwnFile&   own = g_own[++g_ownNow];
		const auto make = [&](std::uint8_t* form, std::uint32_t local, std::uint8_t type) {
			Put<std::uint32_t>(form, 0x28, std::uint32_t{ index } << 24 | local);
			Put<std::uint8_t>(form, 0x2E, type);
		};
		std::memset(&own, 0, sizeof(own));
		for (int i = 0; i < kOptionForms; ++i) {
			make(own.options[i], OptionId(i), 0xD8);
			Put<std::int8_t>(own.options[i], 0x7C, 1);
			Put<float>(own.options[i], 0x74, kDefaults[i]);
		}
		make(own.yesNo, 0x914, 0xD8);
		Put<std::uint16_t>(own.yesNo, 0x68, 0x0101);
		for (std::uint32_t i = 0; i < 5; ++i) {
			make(own.globals[i], 0x800 + i, 0x0A);
			g_campaign[i] = own.globals[i];
		}
		make(own.band, 0x805, 0x0A);
		Put<std::uint8_t>(g_file, 0x218, index);
	}

	// S-reset cannot be installed: no per-save file, and the settings go on with the index the file has at each poll.
	void ScenarioNoReset()
	{
		Image()[kRelease[20].at + 1] ^= 1;
		SaveModel();
		const bool ok = LoadPlugin();
		Image()[kRelease[20].at + 1] ^= 1;
		g_ownForms = &OwnForms;
		Redirects(Image(), true);
		DataLoaded();
		Option(2) = 600;
		Frames(20);
		Check(ok && g_task && Logged("LS !!!! seat group S-reset: not installed: R1 ") && Logged("LS !!!! seat group S-save: not installed: it needs S-reset") && !Logged("LS REFUSED") &&
		          Logged("LS installed P1") && Global(1) == 600 && Save() == kNothing && FileCount() == 0 && Logged("LS !!!! seat group S-presence: not installed: it needs S-save") && g_messages.size() == 3,
			"noreset: a changed byte at R1: S-reset, S-save and S-presence are out, three messages, no file; the settings apply");
		// A reset nobody sees but the engine's own answer: our file has another index afterwards.
		MakeForms(kNewIndex);
		Put<float>(g_own[g_ownNow].options[2], 0x74, 500);
		Frames(20);
		Check(Global(1) == 500, "noreset: after a reset the settings follow our file's new index");
		g_fileLoaded = false;
		Frames(20);
		Check(Count("LivingStarfield.esm is not active after the game loaded its data again") == 1, "noreset: our file is not there any more: one line, and the job ends");
	}

	// ---------------- the whole reset

	bool Gone(const void* at, std::size_t size)  // released memory nobody has written to
	{
		const auto* const b = static_cast<const std::uint8_t*>(at);
		return std::all_of(b, b + size, [](std::uint8_t x) { return x == 0xDD; });
	}
	bool FirstGone() { return Gone(g_options, sizeof(g_options)) && Gone(g_yesNo, sizeof(g_yesNo)) && Gone(g_globals[11], 5 * sizeof(g_globals[0])) && Gone(g_band, sizeof(g_band)); }
	int  g_releases = 0, g_pluginLoads = 0;
	bool g_loadInRelease = false;
	int  g_nextIndex = -1;  // of our file behind the next plugin load; -1: it is not in the list
	std::uintptr_t ModelRelease(std::uintptr_t handler, std::uintptr_t)
	{
		g_releases += handler == reinterpret_cast<std::uintptr_t>(g_dataHandler);
		if (g_ownNow < 0) {
			std::memset(g_options, 0xDD, sizeof(g_options));
			std::memset(g_yesNo, 0xDD, sizeof(g_yesNo));
			std::memset(g_globals[11], 0xDD, 5 * sizeof(g_globals[0]));
			std::memset(g_band, 0xDD, sizeof(g_band));
		} else {
			std::memset(&g_own[g_ownNow], 0xDD, sizeof(OwnFile));
		}
		FreePresence();
		g_formsAway = true;
		static std::uint8_t nowhere[5][0x80];
		for (int i = 0; i < 5; ++i) {
			g_campaign[i] = nowhere[i];  // where this model of the save and the load goes meanwhile
		}
		if (g_loadInRelease) {
			// The engine does not do this. The seat LD2 writes to the five globals and the band if a pointer to them is still kept: so
			// FirstGone tells whether R1 has dropped them before the forms went, and not behind it.
			g_loadInRelease = false;
			g_reader = Reader::False;
			LoadCalls();
			g_reader = Reader::Good;
			SetCampaign(kNothing);  // `nowhere` as it was
		}
		return 0;
	}
	std::uintptr_t ModelPluginLoad(std::uintptr_t handler, std::uintptr_t)
	{
		g_pluginLoads += handler == reinterpret_cast<std::uintptr_t>(g_dataHandler);
		if (g_nextIndex >= 0) {
			MakeForms(static_cast<std::uint8_t>(g_nextIndex));
		} else {
			g_fileLoaded = false;
		}
		if (g_presence) MakePresence(kNewIndex);
		g_formsAway = false;
		return 0;
	}
	void SeatR1() { reinterpret_cast<TwoFn>(Through(kRelease[20].at))(reinterpret_cast<std::uintptr_t>(g_dataHandler), 0); }
	void SeatR2() { reinterpret_cast<TwoFn>(Through(kRelease[21].at))(reinterpret_cast<std::uintptr_t>(g_dataHandler), 1); }

	void ScenarioReload()
	{
		struct
		{
			std::uint32_t state, pad;
			HANDLE        event;
		} posted{ 0, 0, CreateEventW(nullptr, TRUE, FALSE, nullptr) };
		alignas(16) static std::uint8_t mainObject[0x40]{};
		Put<const void*>(Image(), kWaitSlot, reinterpret_cast<const void*>(&WaitForSingleObject));
		Put<void*>(Image(), kResetState, &posted);
		Put<void*>(Image(), kMainObject, mainObject);
		g_ownForms = &OwnForms;
		g_lateRedirects.push_back({ kReleaseForms, {}, reinterpret_cast<const void*>(&ModelRelease), {}, 0 });
		g_lateRedirects.push_back({ kLoadPlugins, {}, reinterpret_cast<const void*>(&ModelPluginLoad), {}, 0 });
		g_lateRedirects.push_back({ kRemoveOne, {}, reinterpret_cast<const void*>(+[](std::uintptr_t) -> std::uintptr_t { return 0x7701; }), {}, 0 });
		g_lateRedirects.push_back({ kCanRemove, {}, reinterpret_cast<const void*>(+[](std::uintptr_t) -> std::uintptr_t { return 0x7701; }), {}, 0 });
		PresenceModel();
		const bool started = StartWorld();
		Put<std::uint32_t>(g_world, 0x80, kEarthForm);
		Frames(20);
		// A landing area on another body, as the engine finds it: by the game's quotas and ours, both gates open.
		const auto made = [] { return LandOn(kSecondBody) && QuotaIn(g_landed.quotas, 0x23408A) == 2 && QuotaIn(g_landed.quotas, 0x005000) == 6 && QuotaIn(g_landed.quotas, 0x005001) == 3 && g_landed.sites == 1 && g_landed.settlers == 1; };
		const bool first = made();
		Frames(1);
		Check(first && Logged("sum=34 base=186 gate=1/1 stale=0 writes=") && Logged("LS gate system written=9 param=pointer load=1") && Logged("LS presence settler leaves taken=26 absent=0 children=116->90 load=1"),
			"reload: a landing area before it: quotas and gates written, the settler leaves out, nine tests edited");
		const Kept one = Save();
		Check(started && Logged("LS installed R1 ") && Logged("LS installed R2 ") && GoodFile(one, 4) && Get<float>(g_band, 0x48) == 2, "reload: installed; on a body, with a save");

		// To the main menu and into a save, the plugin list changed: on a worker, the main thread goes on with its frames.
		const auto begin = [&](std::uint8_t request) {
			mainObject[0x2E] = request;
			ResetEvent(posted.event);
			posted.state = 1;
		};
		const auto end = [&] {
			mainObject[0x2E] = 0;
			SetEvent(posted.event);
			posted.state = 0;
		};
		begin(0x84);
		g_loadInRelease = true;
		std::thread(SeatR1).join();
		const std::size_t log = ReadLog().size();
		Check(g_reads == 1 && g_seenByReader == kNothing && FirstGone(), "reload: the kept pointers are dropped before the forms are released, not behind it: a load from inside the release writes to none of them");
		const bool between = LandOn(kSecondBody) && PresenceGone(0);
		Frames(40);
		const bool quiet = ReadLog().size() == log && g_askedWhileAway == 0 && FirstGone();
		g_nextIndex = kNewIndex;
		std::thread(SeatR2).join();
		Frames(40);
		const bool still = ReadLog().size() == log && g_releases == 1 && g_pluginLoads == 1;
		SetCampaign({ 9, 9, 9, 9, 9 });  // so that the zeros of the load are seen
		Put<float>(g_own[0].options[2], 0x74, 600);
		end();
		Load(one);  // before the job has run once
		const bool next = made() && g_presence->SystemTests(837) == 9 && g_presence->Children(0x23408A).size() == 90 && g_presence->GeneralAsksUs();
		Check(quiet && still && g_seenByReader == kNothing && FirstGone(),
			"reload: while the reset runs the job does nothing; the load right behind it zeroes the new globals, and nobody writes to the released ones");
		const std::size_t end84 = ReadLog().size();
		Frames(1);
		const bool atOnce = Global(1) == 600;  // the options poll is not due in this run
		Frames(19);
		const Kept two = Save();
		Check(between && PresenceGone(0) && next && Logged("LS presence forms found=45 load=2") && Logged("LS gate system written=9 param=pointer load=2") && Logged("LS temple rule written=1 r=1500 load=2") && Logged("LS presence settler leaves taken=26 absent=0 children=116->90 load=2") &&
		          Logged("LS presence data load=2 index=4A thread=other") && Count("sum=34 base=186 gate=1/1 stale=0 writes=") == 1 && Count("sum=34 base=186 gate=1/1 stale=1 writes=") == 1 && Logged("LS presence stale=1"),
			"reload: a landing area while the forms are away is the engine's alone; the next one, before the job has run, has the new forms, edited and with their quotas: nobody has read or written the released ones");
		Check(Logged("LS data loaded again index=4A") && Count("LS a game reset has ended") == 1 && Global(1) == 600 && FolderOf(two) == FolderOf(one) &&
		          two[3] == 2 && GoodFile(two, 4) && Get<float>(g_own[0].band, 0x48) == 2 && FirstGone() && g_walks == 2 && !Logged("is gone"),
			"reload: then options, campaign and band are read and written under our file's new index, and the galaxy's tables made anew");
		Frames(340);
		const std::string behind = ReadLog().substr(end84);
		Check(atOnce && Count("LS load seen=") == 1 && behind.find("LS load seen=Loaded gap.ms=0 ") != std::string::npos && behind.find("LS campaign A=") != std::string::npos &&
		          behind.find("LS campaign A=0 ") == std::string::npos && !Logged("load seen by one detector only"),
			"reload: that load, whose request no run saw and which leaves no gap, is handled as a load, once: the options at once, the campaign line, no `LS !!!!`");

		// New Game Plus: an inline reset. The main loop waits for it and runs small frames, and the engine's own answer says no all the while.
		mainObject[0x2E] = 0x86;
		SeatR1();
		SeatR2();
		const std::size_t inside = ReadLog().size();
		Put<void*>(Image(), kGalaxy, nullptr);
		Frames(3);
		const bool held = ReadLog().size() == inside && Campaign() == kNothing;
		Put<void*>(Image(), kGalaxy, g_world);
		mainObject[0x2E] = 0;
		const std::size_t campaigns = Count("LS campaign new");
		Frames(20);
		const Kept three = Save();
		Check(held && Count("LS campaign new") == campaigns + 1 && Count("LS a game reset has ended") == 2 && Count("LS load seen=") == 1 && FolderOf(three) != FolderOf(one) && three[3] == 1 && GoodFile(three, 4) &&
		          Get<float>(g_own[1].band, 0x48) == 2 && Gone(&g_own[0], sizeof(OwnFile)) && FirstGone() && g_walks == 3,
			"reload: New Game Plus inside a frame: nothing runs before its request byte is cleared; then a new campaign in the new globals");

		// The player has switched our file off and quits to the main menu.
		begin(0x82);
		g_nextIndex = -1;
		std::thread([] {
			SeatR1();
			SeatR2();
		}).join();
		end();
		const bool        vanilla = LandOn(kSecondBody) && Untouched() && PresenceGone(0) && PresenceGone(1) && PresenceGone(2);
		const std::size_t files = FileCount();
		const Kept        menu = Save();
		Frames(40);
		Load(three);
		Frames(40);
		(void)Save();
		Check(Count("LS !!!! LivingStarfield.esm is not active after the game loaded its data again: nothing more is applied until the game restarts") == 1 && FileCount() == files &&
		          Count("LS a game reset has ended") == 2 && Gone(&g_own[1], sizeof(OwnFile)) && Gone(&g_own[0], sizeof(OwnFile)) && FirstGone() && menu == kNothing,
			"reload: without our file: one line, no file for any save, and nobody writes to the released forms");
		Check(vanilla && Untouched() && Logged("LS presence data load=3 index=4A") && Count("LS presence our file is not active any more: quotas as loaded") == 1 && !Logged("LS !!!! presence") && !Logged("LS gate system ours=") && Logged("LS temple rule written=1 r=1500 load=3") && Count("LS temple rule") == 3,
			"reload: and a landing area is the unchanged game's: no form is read, one line");
		alignas(16) static std::uint8_t site[0x40]{}, instance[0x40]{};
		const auto                      seat = [](int i, const void* argument) { return reinterpret_cast<OneFn>(Through(kRelease[i].at))(reinterpret_cast<std::uintptr_t>(argument)); };
		bool                            pass = true;
		for (int i = 3; i < 7; ++i) pass &= seat(i, site) == 0x7701;
		for (int i = 7; i < 9; ++i) pass &= seat(i, instance) == 0x7701;
		Check(pass, "reload: and the game removes its sites as it does without the plugin");
#ifdef LS_DEV_DENSITYTEST
		Check(Count("LS seat R1 release the forms call tid=") == 2 && Count("LS seat R2 load the plugins call tid=") == 2 && Count(" request=84 epoch=") == 2 && Count(" request=86 epoch=") == 2 &&
		          Count("LS dev form 800 at=") == 3 && Count(" its.page=readable its.form.id=DDDDDDDD") == 2,
			"reload: dev: one line for each call through R1 and R2, and where global 0x800 was and is");
#endif
		CloseHandle(posted.event);
	}
}
