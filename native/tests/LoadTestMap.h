#pragma once
// Part of LoadTestSave.h: stage W7 through the finished DLL (Docs/PLAN-STARTER.md 6.6, 12.1 item 12): the marker of a site that is
// built again, in both DLLs; and in the dev DLL the console commands of ConsoleOrders.cpp, with them the map's view and the trip to
// a site, from the typed line to the landing call. The release has no caller for a trip before the finished map.
namespace
{
	std::vector<std::string> g_markerCalls;
	bool                     g_badMarkerCall = false;
	void                     MarkerCall(void* vm, std::uint32_t stack, void* reference, bool on, std::uint32_t bit, const char* name)
	{
		g_badMarkerCall |= vm != nullptr || stack != 0 || !on || GetCurrentThreadId() != Get<std::uint32_t>(Image(), kMainThreadId);
		g_markerCalls.push_back(name);
		void* const data = Get<void*>(reference, 0xC8);
		Put<std::uint32_t>(data, 0x18, Get<std::uint32_t>(data, 0x18) | bit);
	}
	void MarkerRedirects()
	{
		const auto over = [](std::uint32_t at, const void* to) { g_lateRedirects.push_back({ at, {}, to, {}, 0 }); };
		over(0x2080560, reinterpret_cast<const void*>(+[](void* vm, std::uint32_t stack, void* ref, bool on) { MarkerCall(vm, stack, ref, on, 0x10, "star map"); }));
		over(0x206C400, reinterpret_cast<const void*>(+[](void* vm, std::uint32_t stack, void* ref, bool on) { MarkerCall(vm, stack, ref, on, 2, "travel"); }));
		over(0x2080440, reinterpret_cast<const void*>(+[](void* vm, std::uint32_t stack, void* ref) { MarkerCall(vm, stack, ref, true, 0x20, "discovered"); }));
	}

	// The world, the two sites on a body of the same system as Earth, the first one discovered.
	bool StartMap()
	{
		using namespace twosites;
		TravelModel();
		WorldModel();
		Model();
		g_planetOf = g_pndt;
		Put<void*>(Image(), kPlanetState, g_planet);  // where the landing call writes the body
		Put<std::uint32_t>(g_planet, 0x80, kBody);
		g_secondStar = 11;
		g_farOrbit = 78341;
		g_whereabouts = kEarthForm;
		if (!StartSaves()) {
			return false;
		}
		Frames(1);
		MakeCreations(kBody, positions);
		Put<std::uint32_t>(extra[0], 0x18, 0x23);
		Event(&g_discoveredSource, markers[0], 0);
		Frames(1);
		return Logged("LS site ledger ready: guards installed") && Logged(" entered: instance=FF000100 kind=1");
	}
	// The quest route takes the first site; the engine has its marker as new when it builds it again.
	void TakeAway()
	{
		twosites::Seat(9, twosites::records[0]);
		Frames(1);
		Put<std::uint32_t>(twosites::extra[0], 0x18, 0);
	}

	void ScenarioRebuilt()
	{
		using namespace twosites;
		Check(StartMap() && g_markerCalls.empty(), "rebuilt: a discovered site; its own marker is left alone");
		TakeAway();
		const bool gone = Logged("the game removed its copy (reason 3)") && g_markerCalls.empty();
		MakeCreations(kBody, positions);
		Frames(1);
		Check(gone && g_markerCalls == std::vector<std::string>{ "star map", "discovered", "travel" } && !g_badMarkerCall && Get<std::uint32_t>(extra[0], 0x18) == 0x33 && Get<std::uint32_t>(extra[1], 0x18) == 0 &&
		          Logged("is built again: its marker FF800000 is discovered, flags 0 -> 33"),
			"rebuilt: the game builds it again: its marker is discovered through the engine's three functions, on the main thread; the site nobody knows is left alone");
		Frames(200);
		const Kept one = Save();
		Load(one);
		Frames(200);
		Check(g_markerCalls.size() == 3 && GoodFile(one, 4) && Logged("LS sites=1 live=1 resolved=1"), "rebuilt: once; after its own save too");
	}

#ifdef LS_DEV_DENSITYTEST
	void Type(const char* line)
	{
		alignas(8) static std::uint8_t         block[0x2608];
		static std::vector<std::unique_ptr<std::string>> lines;
		lines.push_back(std::make_unique<std::string>(line));
		const auto i = Get<std::uint64_t>(Image(), kConsoleQueued);
		Put<void*>(Image(), kConsoleBlock, block);
		Put<std::uint64_t>(Image(), kConsoleBlockEnd, 0x20);
		Put<const char*>(block, i * 0x130 + 0x50, lines.back()->c_str());
		Put<std::uint64_t>(Image(), kConsoleQueued, i + 1);
	}
	alignas(16) std::uint8_t g_ship[0x200];
	bool                     g_aboard = false, g_inSpace = false, g_jumps = false, g_docked = false;
	int                      g_badShipCalls = 0;

	void ScenarioMapTrip()
	{
		using namespace twosites;
		const auto over = [](std::uint32_t at, const void* to) { g_lateRedirects.push_back({ at, {}, to, {}, 0 }); };
		over(0x2116840, reinterpret_cast<const void*>(+[](void* player, bool any) -> void* { return g_badShipCalls += player != g_player || !any || !g_drainRan, g_aboard ? g_ship : nullptr; }));
		over(0xB58D50, reinterpret_cast<const void*>(+[](void* ref, bool any) -> bool { return g_badShipCalls += ref != g_ship || any, g_inSpace; }));
		over(0x211A7B0, reinterpret_cast<const void*>(+[](void* ship) -> bool { return g_badShipCalls += ship != g_ship, g_jumps; }));
		over(0x2139810, reinterpret_cast<const void*>(+[](void* ship) -> bool { return g_badShipCalls += ship != g_ship, g_docked; }));
		g_autoArrive = false;
		const bool started = StartMap();
		g_queueLines = false;  // the lines typed here are not the automated run's
		const char* const id = "90BE2CF66E84EAC8";
		Type("ls map");
		Pass();
		Pass();
		Check(started && Logged("LS dev map: hour=2400 sites=1 bodies=2 systems=2") && Logged("LS dev map: ls travel 90BE2CF66E84EAC8 planet=0005DEDA place=0.500000,-0.250000 stands flags=") &&
		          Logged(" marker=FF800000 type=41 ") && Logged(" trip: yes") && Count("LS dev map: ls travel ") == 1,
			"maptrip: ls map: the known site with its number, place, marker and state, from the map's view");

		// A flight inside the system is the newest mark: the trip's own mark makes it a trip that costs time.
		Travel(kEarthForm);
		reinterpret_cast<AdvanceFn>(Through(kRelease[13].at))(reinterpret_cast<std::uintptr_t>(g_calendar), 600);
		const auto going = [&](std::size_t lands) {
			const LandCall c = g_lands.empty() ? LandCall{} : g_lands.back();
			return g_lands.size() == lands && c.body == kBody && c.lon == 0.5 && c.lat == -0.25 && c.marker == 0 && !c.ship && c.mode == 0 && c.main && !c.inTask && c.drained && c.cellBefore == kNullHandle;
		};
		Put<std::uint32_t>(g_planet, 0x80, kEarthForm);
		Type((std::string("ls travel ") + id).c_str());
		DrainPass();
		const bool early = g_lands.empty();
		Pass();
		Check(early && going(1) && Logged("LS travel site=90BE2CF66E84EAC8 ok: going") && g_badDrains == 0, "maptrip: ls travel <number>: one landing at the site's place, behind the console drain, outside the frame job");
		SetTravel(false);
		Check(Is(Travel(kBody) * 60, 21.7614) && Logged("kind=system"), "maptrip: the trip costs its time, as one from the star map");

		// Gone: built again by the landing, and its marker is discovered.
		TakeAway();
		Type("ls map");
		Pass();
		Pass();
		Type((std::string("LS Travel ") + id).c_str());
		Pass();
		Pass();
		Frames(1);
		SetTravel(false);
		Check(Logged("0.250000 gone flags=") && going(2) && Get<std::uint32_t>(extra[0], 0x18) == 0x33 && Logged("is built again: its marker FF800000 is discovered"),
			"maptrip: to a site the game has removed: the landing builds it again and its marker is discovered");

		// Held back, and refused.
		g_aboard = g_inSpace = g_docked = true;
		Type((std::string("ls travel ") + id).c_str());
		Pass();
		Pass();
		const bool docked = going(2) && Logged("LS travel site=90BE2CF66E84EAC8 refused: the ship is docked");
		g_docked = false;
		g_jumps = true;
		Type((std::string("ls travel ") + id).c_str());
		Pass();
		Pass();
		const bool jumps = going(2) && Logged("refused: the ship is in a grav jump");
		g_jumps = false;
		Type((std::string("ls travel ") + id).c_str());
		DrainPass();
		Frames(1);
		Put<std::uint32_t>(g_manager, 0x50, 1);  // the autosave is asked for
		DrainPass();
		const bool saves = going(2);
		Put<std::uint32_t>(g_manager, 0x50, 0);
		std::thread(&DrainPass).join();
		const bool other = going(2);
		DrainPass();
		Check(docked && jumps && saves && other && going(3) && g_badShipCalls == 0, "maptrip: refused docked in space and in a grav jump; held back by a save request and on another thread; from the ship in space it lands");
		SetTravel(false);
		Type("ls travel 1");
		Pass();
		Pass();
		Type("ls travel");
		Type("ls nothing");
		Pass();
		Check(g_lands.size() == 3 && Logged("LS travel site=0000000000000001 refused: no such site") && Logged("LS dev ls travel: no such site") && Logged("LS dev ls: \"map\""), "maptrip: an unknown number is refused; ls travel tells it; another word is answered");
		Type((std::string("ls travel ") + id).c_str());
		DrainPass();
		Frames(1);
		Load(Save());
		DrainPass();
		Pass();
		Check(g_lands.size() == 3 && Logged("refused: a load has begun"), "maptrip: a load ends a trip that waits");
	}
#endif
}
