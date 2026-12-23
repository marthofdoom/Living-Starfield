#pragma once
// Part of LoadTestSave.h: a session of the game without the DLL between two with it (Docs/PLAN-STARTER.md 3.5, 12.1 item 9).
// The seats are taken out as the game's own file has them; its saves then go on naming the last file of ours.
namespace
{
	void ScenarioAbsent()
	{
		using namespace twosites;
		WorldModel();
		Model();
		Put<std::uint32_t>(g_world, 0x80, kBody);
		const bool started = StartSaves();
		Frames(1);
		MakeCreations(kBody, positions);
		Put<std::uint32_t>(extra[0], 0x18, 0x23);  // the engine sets its flag, then sends the event
		Event(&g_discoveredSource, markers[0], 0);
		Frames(1);
		const Kept    one = Save();
		const auto    file = ReadAll(FileOf(one));
		std::uint32_t kept = 0, created = 0;
		SectionOf(file, "SITE", kept);
		SectionOf(file, "PEND", created);
		Check(started && GoodFile(one, 4) && kept == 1 && created == 1 && TickOf(one) == 2400 && Logged("mode=precise") && Seat(3, records[0]) == 0,
			"absent: a session with the DLL: one of two sites is discovered and kept, a save");

		// The game without us: a new run (other ids for every placed site), thirty hours, the other site is discovered, a save.
		Redirects(Image(), false);
		RestoreSeats(Image(), g_pristine);
		Redirects(Image(), true);
		SetCampaign(kNothing);
		Load(one);
		for (std::uint32_t i = 0; i < 2; ++i) {
			Put<std::uint32_t>(instances[i], 0x28, kKept + 0x200 + i);
			Put<std::uint32_t>(markers[i], 0x28, kMarker + 0x200 + i);
			Put<std::uint32_t>(entries[i][1], 8, kMarker + 0x200 + i);
			for (auto& [id, form] : g_forms) {
				id = form == instances[i] || form == markers[i] ? id + 0x200 : id;
			}
		}
		GoTo(101.25f);
		Put<std::uint32_t>(extra[1], 0x18, 0x23);
		removed = 0;
		const bool vanilla = Seat(3, records[0]) == 0x7701 && removed == 1;
		const Kept two = Save();
		Check(vanilla && two == one && FileCount() == 1 && ReadAll(FileOf(one)) == file, "absent: a session without the DLL: the game would delete either site; its save names the last file, which nobody touches");

		// With us again: the main menu, then that save.
		Redirects(Image(), false);
		SetCampaign(kNothing);
		Put<std::uint32_t>(g_world, 0x80, 0);
		const bool again = LoadPlugin();
		Redirects(Image(), true);
		DataLoaded();
		Frames(2);
		Check(again && g_task && Logged("LS campaign new") && Logged("patches=") && !Logged("LS REFUSED") && !Logged("ahead of its file"), "absent: the DLL is back: the main menu");
		Load(two);
		Put<std::uint32_t>(g_world, 0x80, kBody);
		removed = 0;
		const bool open = Seat(3, records[0]) == 0 && Seat(3, records[1]) == 0 && removed == 0;
		Frames(1);
		Check(open && Logged("LS the save is 30.00 hours ahead of its file: played without this plugin; mode=amnesty backfill=1") && Logged("LS sites=1 live=1 resolved=0 attached=1") &&
		          Logged("LS backfill records=2 discovered=2 examined=0 scan_byte=2 no_marker=0 unresolved=0 unknown=0: done") && Logged("mode=precise backfill=0 absent=1") &&
		          Seat(3, records[0]) == 0 && Seat(3, records[1]) == 0 && removed == 0 && g_messages.empty(),
			"absent: GameDaysPassed is ahead of the file's: the ledger is kept, the backfill enters what was discovered without us, precise in the same frame, both are kept");
		const Kept three = Save();
		const auto caught = ReadAll(FileOf(three));
		SectionOf(caught, "SITE", kept);
		SectionOf(caught, "PEND", created);
		Check(FolderOf(three) == FolderOf(one) && three[3] == 2 && GoodFile(three, 2 | 4) && kept == 2 && created == 0 && TickOf(three) == 2430 && ReadAll(FileOf(one)) == file,
			"absent: the world has caught up the thirty hours; the next file has both sites and header flag 2, and owes nothing");
		Load(three);
		Frames(1);
		Check(Count("played without this plugin;") == 1 && Count("LS backfill records=") == 1 && Logged("LS sites=2 live=2 resolved=2 attached=0") && Count("absent=1") == 2 &&
		          Seat(3, records[1]) == 0 && GoodFile(Save(), 2 | 4),
			"absent: its own load finds nothing amiss: no second backfill");
	}
}
