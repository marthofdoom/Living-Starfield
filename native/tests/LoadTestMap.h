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
	alignas(16) std::uint8_t g_ship[0x200], g_dockedShip[0x200], g_controls[0x100], g_gravDrive[0x40];
	bool                     g_aboard = false, g_inSpace = false, g_jumps = false, g_docked = false;
	int                      g_badShipCalls = 0;

	// The engine's travel rules (travel/Rules.h). The redirects lie at the start of the engine's functions: to the plugin they are
	// another mod's jumps, which it follows. They are out while it looks at data load.
	bool          g_allows = true, g_open = true, g_otherDocked = false;
	std::uint32_t g_verdict = 0, g_explored = 3, g_paid = 0, g_paidElsewhere = 0, g_controlMask = 0xFFFFFFFF;
	int           g_shipRefs = 0, g_courses = 0, g_texts = 0;
	std::string   g_order, g_told;  // the calls of a trip; the grav jump events behind it
	float         g_lightYears = 0;
	std::uint8_t  g_legs[2][0x28];  // of the first course and of the one through explored systems
	constexpr std::uint32_t kElsewhere = 0x16CD570;  // code of the game that nothing calls here
	void RuleModel()
	{
		const auto over = [](std::uint32_t at, const void* to) { g_lateRedirects.push_back({ at, {}, to, {}, 0 }); };
		over(0x2116840, reinterpret_cast<const void*>(+[](void* player, bool any) -> void* { return g_badShipCalls += player != g_player || !any || !g_drainRan, g_aboard ? g_ship : nullptr; }));
		over(0xB58D50, reinterpret_cast<const void*>(+[](void* ref, bool any) -> bool { return g_badShipCalls += ref != g_ship || any, g_inSpace; }));
		over(0x211A7B0, reinterpret_cast<const void*>(+[](void* ship) -> bool { return g_badShipCalls += ship != g_ship, g_jumps; }));
		over(0x2139810, reinterpret_cast<const void*>(+[](void* ship) -> bool { return g_badShipCalls += ship != g_ship && ship != g_dockedShip, ship == g_ship ? g_docked : g_otherDocked; }));
		over(0x17E73D0, reinterpret_cast<const void*>(+[](std::uint32_t body, bool a, bool b, std::uint8_t* text) -> bool {
			g_order += "allowed ";
			g_badShipCalls += body != twosites::kBody || a || b != (g_aboard && g_inSpace && g_whereabouts == twosites::kBody) || Get<std::uint64_t>(text, 0) != 0 || Get<std::uint32_t>(text, 0xC) != 1;
			const bool docked = b && g_docked;
			if (!g_allows || docked) {
				static char combat[] = "You cannot fast travel during combat!", dock[] = "You cannot travel while ship is docked.";
				Put<char*>(text, 0, docked ? dock : combat);
				Put<std::uint16_t>(text, 0xC, docked ? sizeof(dock) : sizeof(combat));
				++g_texts;
			}
			return g_allows && !docked;
		}));
		over(0x22C7560, reinterpret_cast<const void*>(+[](void*) { --g_texts; }));
		over(0x17E72D0, reinterpret_cast<const void*>(+[](std::uint32_t body, bool surface) -> bool { return g_badShipCalls += body != twosites::kBody || !surface, g_open; }));
		const auto control = +[](void* controls, std::uint32_t mask) -> bool { return g_badShipCalls += controls != g_controls, (g_controlMask & mask) != 0; };
		over(0x22F72E0, reinterpret_cast<const void*>(control));
		over(0x22F7380, reinterpret_cast<const void*>(control));
		over(0x2104ED0, reinterpret_cast<const void*>(+[](std::uint8_t* course) -> void* {
			g_order += "make ";
			Put<std::uint32_t>(course, 0, 11);
			Put<std::uint32_t>(course, 4, g_whereabouts);
			Put<std::uint32_t>(course, 0x68, 1);
			return ++g_courses, course;
		}));
		over(0x1560110, reinterpret_cast<const void*>(+[](void*) { g_order += "end ", --g_courses; }));
		over(0x2104FF0, reinterpret_cast<const void*>(+[](std::uint8_t* course, std::uint32_t body) -> std::uint32_t {
			const bool second = Get<std::uint32_t>(course, 0x68) == 2;
			g_order += second ? "add2 " : "add ";
			auto* const legs = g_legs[second];
			Put<std::uint32_t>(legs, 0, 11);
			Put<std::uint32_t>(legs, 4, body);
			Put<std::uint8_t>(legs, 8, (second ? g_explored : g_verdict) == 0);
			Put<std::uint32_t>(course, 0x28, 1);
			Put<void*>(course, 0x30, legs);
			return 0;
		}));
		over(0x21058F0, reinterpret_cast<const void*>(+[](std::uint8_t* course) {
			const bool second = Get<std::uint32_t>(course, 0x68) == 2;
			g_order += second ? "cost2 " : "cost ";
			const bool explored = second || Get<void*>(course, 0x30) == g_legs[1];
			Put<std::uint32_t>(course, 0x74, explored ? 50 : 35);
			Put<float>(course, 0x78, g_lightYears);
			Put<std::uint32_t>(course, 0xE8, explored ? g_explored : g_verdict);
		}));
		over(0x2104D10, reinterpret_cast<const void*>(+[](std::uint8_t* to, const std::uint8_t* from) -> void* {
			g_order += "copy ";
			g_badShipCalls += Get<std::uint32_t>(from, 0xE8) != 0 || Get<std::uint32_t>(from, 0x68) != 2;
			Put<void*>(to, 0x30, Get<void*>(from, 0x30));
			return to;
		}));
		over(0x2138E90, reinterpret_cast<const void*>(+[](void* ship) { g_order += "undock ", g_badShipCalls += ship != g_dockedShip, g_otherDocked = false; }));
		over(0x17E06A0, reinterpret_cast<const void*>(+[](bool keepOwner) { g_order += "home ", g_badShipCalls += keepOwner; }));
		over(0x215F4D0, reinterpret_cast<const void*>(+[](std::uint32_t step, void* ship, void* to) { g_told += "jump" + std::to_string(step) + " ", g_badShipCalls += ship != g_ship || to != g_otherForm; }));
		over(0x911600, reinterpret_cast<const void*>(+[](std::uint32_t body) -> void* { return body == twosites::kBody ? g_otherForm : g_outside; }));
		over(0x210ED60, reinterpret_cast<const void*>(+[](void* ship, const void* cost) {
			g_order += "pay ";
			g_badShipCalls += ship != g_ship || !Get<std::uint8_t>(g_player, 0xA9D);  // behind a landing that worked
			g_paid += Get<std::uint32_t>(cost, 4);
		}));
		over(kElsewhere, reinterpret_cast<const void*>(+[](void*, const void* cost) { g_paidElsewhere += Get<std::uint32_t>(cost, 4); }));
		over(0x17E0490, reinterpret_cast<const void*>(+[](void** out) -> void** { return *out = g_ship, ++g_shipRefs, out; }));
		over(0x2BAD20, reinterpret_cast<const void*>(+[](void** out, const std::uint32_t* handle) -> void** {
			return g_badShipCalls += handle != reinterpret_cast<const std::uint32_t*>(Image() + 0x5E88644), *out = g_dockedShip, ++g_shipRefs, out;
		}));
		over(0x384600, reinterpret_cast<const void*>(+[](void*) { --g_shipRefs; }));
		over(0x17E3E90, reinterpret_cast<const void*>(+[](std::uint32_t) -> bool { return false; }));
		over(0x215A6E0, reinterpret_cast<const void*>(+[](void*, void* value) -> void* { return value; }));
		over(0x21507A0, reinterpret_cast<const void*>(+[](void*) -> std::int32_t { return 0; }));
		Put<void*>(Image(), 0x61DF328, g_controls);
		Put<std::uint8_t>(g_gravDrive, 0x2E, 0x6D);
		Put<void*>(Image(), 0x5EA0F28, g_gravDrive);
		Put<std::uint8_t>(Image(), 0x5EAA5AE, 0);
	}
	bool Balanced() { return g_shipRefs == 0 && g_courses == 0 && g_texts == 0 && g_badShipCalls == 0; }
	// Types the trip and lets it run; what Land is asked for is `g_lands`.
	void Trip()
	{
		g_order.clear();
		g_told.clear();
		g_farTravel.clear();
		g_paid = g_paidElsewhere = 0;
		SetTravel(false);
		Type("ls travel 90BE2CF66E84EAC8");
		Pass();
		Pass();
	}

	void ScenarioMapTrip()
	{
		using namespace twosites;
		RuleModel();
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
		Check(Logged("LS trips to sites follow the game's travel rules: 0 places changed by another mod"), "maptrip: at data load the rules are the game's own");
		g_otherDocked = true;
		Type((std::string("ls travel ") + id).c_str());
		DrainPass();
		const bool early = g_lands.empty();
		Pass();
		Check(early && going(1) && Logged("LS travel site=90BE2CF66E84EAC8 ok: going") && g_badDrains == 0, "maptrip: ls travel <number>: one landing at the site's place, behind the console drain, outside the frame job");
		Check(g_order == "allowed make add cost home undock cost pay end " && g_paid == 35 && Balanced() && Logged("trips to sites follow a changed place: pay the fuel at 0x210ED60") && Logged(" fuel=35 "),
			"maptrip: the game's rules first, the docked ship leaves, the fuel is paid behind the landing; functions that begin with a jump are followed, and the log says so");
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
		g_paid = 0;
		g_aboard = g_inSpace = g_docked = true;
		g_whereabouts = kBody;  // in its orbit
		Type((std::string("ls travel ") + id).c_str());
		Pass();
		Pass();
		const bool docked = going(2) && Logged("LS travel site=90BE2CF66E84EAC8 refused: the game's travel rules, You cannot travel while ship is docked.");
		g_docked = false;
		g_allows = false;
		Type((std::string("ls travel ") + id).c_str());
		Pass();
		Pass();
		const bool combat = going(2) && Logged("LS travel site=90BE2CF66E84EAC8 refused: the game's travel rules, You cannot fast travel during combat!") && Balanced();
		g_allows = true;
		g_jumps = true;
		Type((std::string("ls travel ") + id).c_str());
		Pass();
		Pass();
		const bool jumps = going(2) && Logged("refused: the game's travel rules, the ship is in a grav jump");
		g_jumps = false;
		Type((std::string("ls travel ") + id).c_str());
		DrainPass();
		Frames(1);
		Put<std::uint32_t>(g_manager, 0x50, 1);  // the autosave is asked for
		DrainPass();
		const bool saves = going(2);
		Put<std::uint32_t>(g_manager, 0x50, 0);
		alignas(16) static std::uint8_t mainObject[0x40]{};
		mainObject[0x2E] = 0x82;  // `savequit` in the same drain; the engine's own answer still says that no reset runs
		Put<void*>(Image(), kMainObject, mainObject);
		DrainPass();
		const bool quits = going(2);
		Put<void*>(Image(), kMainObject, nullptr);
		std::thread(&DrainPass).join();
		const bool other = going(2);
		DrainPass();
		Check(combat, "maptrip: a landing from the orbit of the body itself: the game is asked, as the surface map asks it, and says no in combat");
		Check(docked && jumps && saves && quits && other && going(3) && g_badShipCalls == 0, "maptrip: refused docked in space and in a grav jump; held back by a save request, by a reset that is asked for and on another thread; from the ship in space it lands");
		Check(g_paid == 0 && Balanced(), "maptrip: from the orbit of the body itself no fuel is paid");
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

		// The rules' own answers; nothing is paid, nothing lands, and the words are the game's.
		SetTravel(false);
		g_aboard = g_inSpace = false;
		g_whereabouts = kEarthForm;
		g_allows = false;
		Trip();
		Type("ls travel");
		Pass();
		const bool fight = Logged("refused: the game's travel rules, You cannot fast travel during combat!") && Logged("LS dev ls travel: the game's travel rules, You cannot fast travel during combat!");
		g_allows = true;
		g_open = false;
		Trip();
		const bool closed = Logged("travel rules, Fast travel is currently unavailable to this location.");
		g_open = true;
		g_verdict = 1;
		Trip();
		const bool fuel = Logged("travel rules, the ship holds too little fuel for the route");
		g_verdict = 2;
		Trip();
		const bool range = Logged("travel rules, a jump of the route is out of the ship's range");
		g_verdict = 0;
		g_controlMask = 0;
		Trip();
		const bool farOff = Logged("travel rules, Far Travel is currently disabled.");
		g_controlMask = 0xFFFFFFFF;
		Put<std::uint8_t>(Image(), 0x5EAA5AE, 1);
		Trip();
		const bool power = Logged("travel rules, You need to exit cruise and allocate power to the grav drive before traveling.");
		Put<std::uint8_t>(Image(), 0x5EAA5AE, 0);
		Check(fight && closed && fuel && range && farOff && power && g_lands.size() == 3 && g_paid == 0 && Balanced(),
			"maptrip: combat, a closed place, too little fuel, out of range, far travel switched off, no power: refused with the game's words where it has some, nothing paid");

		// The events behind a landing: far travel, or a grav jump when the course has light years.
		Trip();
		const auto seen = [](std::size_t i) { return g_farTravel.size() == 2 && g_farTravel[i].ship == g_ship && g_farTravel[i].from == g_outside && g_farTravel[i].to == g_otherForm && g_farTravel[i].step == i; };
		const bool inside = going(4) && seen(0) && seen(1) && g_told.empty();
		g_lightYears = 7.5f;
		Trip();
		g_lightYears = 0;
		Check(inside && going(5) && g_told == "jump0 jump2 " && g_farTravel.empty() && g_badMessages == 0 && Balanced(), "maptrip: whoever listens to the star map's trips hears of ours: far travel begins and ends, or a grav jump");

		// The course fails, the one through explored systems does not: the star map takes that one, and so do we.
		g_verdict = 3;
		g_explored = 0;
		Trip();
		Check(going(6) && g_order == "allowed make add cost make add2 cost2 copy end home cost pay end " && g_paid == 50 && Balanced() && Logged(" fuel=50 "),
			"maptrip: a route through an unexplored system: the star map's second course, through explored ones, is taken and paid");
		g_verdict = 0;
		g_explored = 3;
	}

	// Patches of other mods in the star map's code, planted between trips.
	void Plant(std::uint32_t at, std::initializer_list<std::uint8_t> bytes)
	{
		std::copy(bytes.begin(), bytes.end(), Image() + at);
		FlushInstructionCache(GetCurrentProcess(), Image() + at, bytes.size());
	}
	void ScenarioModTrip()
	{
		using namespace twosites;
		RuleModel();
		// There before the plugin loads: another mod's jump at the start of Land, and no fuel call in the star map.
		std::uint8_t jump[12] = { 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0 };
		Put<const void*>(jump, 2, reinterpret_cast<const void*>(&FakeLand));
		std::memcpy(Image() + kLand, jump, sizeof(jump));
		Plant(0x16BC20C, { 0x90, 0x90, 0x90, 0x90, 0x90 });
		g_autoArrive = false;
		const bool started = StartMap();
		g_queueLines = false;
		Check(started && Logged("LS installed T5") && Logged("LS trips to sites follow a changed place: Land (travel to a planet surface) at 0x17DEC70: bytes [48 B8 ") && Logged("it jumps to other code, ") &&
		          Logged("LS trips to sites follow a changed place: the star map pays the fuel at 0x16BC20C: bytes [90 90 90 90 90], expected [E8 4F 2B A5 00]: the call is gone") &&
		          Logged("LS trips to sites follow the game's travel rules: 2 places changed by another mod"),
			"modtrip: a mod's jump in Land and its NOPed fuel call at data load: both told, nothing refused");
		Trip();
		Check(g_lands.size() == 1 && Logged(" ok: going") && Logged("nothing is paid: the star map does not pay either") && g_paid == 0 && Balanced(), "modtrip: the trip lands through the mod's jump and costs no fuel");
		std::int32_t       d = static_cast<std::int32_t>(kElsewhere) - 0x16BC20C - 5;
		const auto         b = [&](int i) { return static_cast<std::uint8_t>(d >> (8 * i)); };
		Plant(0x16BC20C, { 0xE8, b(0), b(1), b(2), b(3) });
		Trip();
		Check(g_lands.size() == 2 && g_paid == 0 && g_paidElsewhere == 35 && Logged("it calls other code, ") && Balanced(), "modtrip: a fuel call that leads to other code: ours goes there too");
		Plant(0x16BC20C, { 0xE8, 0x00, 0x00, 0x00, 0x7F });
		Trip();
		const bool nowhere = g_lands.size() == 2 && Logged("LS !!!! no trips to sites: the star map pays the fuel at 0x16BC20C: bytes [E8 00 00 00 7F], expected [E8 4F 2B A5 00]: not understood") &&
		                     Logged("refused: the game's travel rules, another mod has changed the game's travel code") && g_order.empty();
		Frames(2);
		const bool told = std::count_if(g_messages.begin(), g_messages.end(), [](const std::string& m) { return m.find("no trip to the site, another mod changed the game's travel code") != std::string::npos; }) == 1;
		Plant(0x16BC20C, { 0xE8, 0x4F, 0x2B, 0xA5, 0x00 });
		Check(nowhere && told && Balanced(), "modtrip: a call to where no code is, planted while the game runs: refused before the engine is asked anything, one log line, one message");
		// A mod's jump in front of the star map's whole trip: nothing says what it does with the fuel.
		std::uint8_t vanilla[sizeof(jump)];
		std::memcpy(vanilla, Image() + 0x16BBDE0, sizeof(vanilla));
		Put<const void*>(jump, 2, reinterpret_cast<const void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")));
		std::memcpy(Image() + 0x16BBDE0, jump, sizeof(jump));
		Trip();
		std::memcpy(Image() + 0x16BBDE0, vanilla, sizeof(vanilla));
		Check(g_lands.size() == 2 && g_order.empty() && g_paid == 0 && Logged("LS !!!! no trips to sites: the star map travels at 0x16BBDE0: bytes [48 B8 ") && Logged("]: not understood: it jumps to other code, ntdll.dll+0x") && Balanced(),
			"modtrip: a jump in front of the star map's trip: refused before the engine is asked anything, with a log line that names the module (the message comes once per load)");
		// In the middle of it, where no range lies.
		std::memcpy(vanilla, Image() + 0x16BC160, sizeof(vanilla));
		std::memcpy(Image() + 0x16BC160, jump, sizeof(jump));
		Trip();
		std::memcpy(Image() + 0x16BC160, vanilla, sizeof(vanilla));
		Check(g_lands.size() == 2 && g_order.empty() && Logged("LS !!!! no trips to sites: the star map travels, 0x16BBDE0 to 0x16BC6E4: its code is not the game's (") && Logged("not understood: at 0x16BC160 it leads to other code, ntdll.dll+0x") && Balanced(),
			"modtrip: a jump in the middle of it: the same, by the function's hash; our own seat in it is no change");
		// Another mod's call where our seat was.
		std::uint8_t seat[5];
		std::memcpy(seat, Image() + 0x16BC5A6, sizeof(seat));
		Plant(0x16BC5A6, { 0xE8, 0xC5, 0x26, 0x12, 0x01 });
		Trip();
		const bool taken = g_lands.size() == 2 && g_order.empty() && Logged("LS !!!! no trips to sites: the star map lands at 0x16BC5A6: bytes [E8 C5 26 12 01], expected [E8 C5 26 12 00]: not understood");
		std::memcpy(Image() + 0x16BC5A6, seat, sizeof(seat));
		Check(taken && seat[0] == 0xE8 && std::memcmp(seat + 1, "\xC5\x26\x12", 3) != 0, "modtrip: the star map's call of Land with another target than our seat: no trip");
		// At the start of a function that runs inside the ones we call: followed, and told. It is not run here.
		std::memcpy(vanilla, Image() + 0x2110180, sizeof(vanilla));
		std::memcpy(Image() + 0x2110180, jump, sizeof(jump));
		g_allows = false;
		Trip();
		std::memcpy(Image() + 0x2110180, vanilla, sizeof(vanilla));
		g_allows = true;
		Check(g_lands.size() == 2 && g_order == "allowed " && Logged("LS trips to sites follow a changed place: what the count of a course runs: the fuel and the range of each jump at 0x2110180: bytes [48 B8 ") && Balanced(),
			"modtrip: a jump at the start of a function inside the count of a course: followed, and the log says so");
		Plant(0x16BA65D, { 0xEB });
		g_allows = false;
		Trip();
		Plant(0x16BA65D, { 0x75 });
		Check(g_lands.size() == 3 && g_paid == 35 && Logged("it always goes on"), "modtrip: a branch that always goes on: combat does not hold our trip either, and it is paid");
		g_texts = 0;
		g_allows = true;
		Plant(0x16BA68E, { 0x0F, 0x1F, 0x44, 0x00, 0x00 });
		Trip();
		Plant(0x16BA68E, { 0xE8, 0x5D, 0xA9, 0xA4, 0x00 });
		Check(g_lands.size() == 3 && Logged("travel rules, no course can be set to it") && Balanced(), "modtrip: a star map that sets no course any more: no trip either");

		// Land refuses after it has set the planet: no save from then on, a fault, with a message that comes again; the next trip that
		// arrives gives the game its saves back.
		const bool saves = Get<std::uint8_t>(g_player, 0xF64) == 0 && !Logged("saves go on");
		g_messages.clear();
		SetTravel(false);
		Put<std::uint32_t>(g_planet, 0x80, kEarthForm);
		g_noTravel = true;
		Trip();
		Frames(2);
		g_noTravel = false;
		const bool half = Logged("LS !!!! the landing was refused after the game had set body") && Logged("refused: the game refused the landing halfway, no travel request") && g_paid == 0 && g_messages.size() == 1 &&
		                  g_messages[0].find("no saving since a trip failed halfway") != std::string::npos && Logged("saves are off from now on, until a later trip arrives, another save is loaded or a script allows them") && Get<std::uint8_t>(g_player, 0xF64) == 1;
		const auto wait = [](std::uint64_t ms) {
			for (const std::uint64_t end = g_clock + ms; g_clock < end; g_clock += 484) {
				Frames(1);
			}
		};
		wait(175000);
		const bool once = g_messages.size() == 1;
		wait(10000);
		const bool again = once && g_messages.size() == 2 && g_messages[1] == g_messages[0] && Get<std::uint8_t>(g_player, 0xF64) == 1;
		Trip();
		Frames(2);
		const bool under = Get<std::uint8_t>(g_player, 0xF64) == 1;
		g_whereabouts = kBody;
		SetTravel(false);
		Frames(1);
		const bool back = Get<std::uint8_t>(g_player, 0xF64) == 0 && Logged("is put right by a later trip: the game saves again");
		wait(400000);
		Check(half && saves && g_lands.size() == 5 && g_paid == 35 && Balanced(), "modtrip: refused after the planet was set: no fuel, no more saves, a fault in the log and one message; the next trip works");
		Check(again && under && back && g_messages.size() == 2, "modtrip: the message comes again after three minutes; the next trip that arrives gives the game its saves back, and there are no more");

		// Starfield Engine Fixes without the travel limits: its nine calls, each through a jump of its own in the branch pool to one
		// function that says yes. In combat and docked, our trips go as the player's own do.
		constexpr std::uint32_t kCalls[] = { 0x154F5DC, 0x1551C33, 0x16866F1, 0x1686E10, 0x1689C9D, 0x168C56A, 0x16BA64D, 0x16EACD7, 0x210E28E };
		static int              asked = 0;
		const auto              yes = +[](std::uint32_t body, bool, bool, void*) -> bool { return asked += body == twosites::kBody, true; };
		std::uint8_t*           stub = g_pool + kPoolSize - std::size(kCalls) * 14;
		std::uint8_t            before[std::size(kCalls)][5];
		const auto              plant = [&](std::size_t i) {
			std::memcpy(before[i], Image() + kCalls[i], 5);
			std::uint8_t to[14] = { 0xFF, 0x25 };
			Put<const void*>(to, 6, reinterpret_cast<const void*>(yes));
			std::memcpy(stub + i * 14, to, sizeof(to));
			const std::int32_t rel = static_cast<std::int32_t>(stub + i * 14 - (Image() + kCalls[i]) - 5);
			Plant(kCalls[i], { 0xE8, static_cast<std::uint8_t>(rel), static_cast<std::uint8_t>(rel >> 8), static_cast<std::uint8_t>(rel >> 16), static_cast<std::uint8_t>(rel >> 24) });
		};
		const std::size_t was = g_lands.size();
		g_noTravel = false;
		g_allows = false;
		g_messages.clear();
		for (std::size_t i = 0; i < 2; ++i) plant(i);  // it stopped halfway: the HUD's call alone
		g_whereabouts = kEarthForm;
		Trip();
		const bool part = g_lands.size() == was && asked == 0 && g_order.empty() && Logged("LS !!!! no trips to sites: the HUD asks for a landing from the orbit at 0x1551C33: bytes [E8 ") &&
		                  Logged(", and the four calls for a landing from the orbit do not lead to the same") && Logged("refused: the game's travel rules, another mod has changed the game's travel code");
		for (std::size_t i = 2; i < std::size(kCalls); ++i) plant(i);
		Trip();
		const bool course = g_lands.size() == was + 1 && asked == 1 && g_order.starts_with("make add cost ") && g_paid == 35 && Balanced() && Logged(" ok: going") &&
		                    Logged("LS trips to sites follow a changed place: the surface map asks for a landing from the orbit at a marker at 0x1686E10: bytes [E8 ") && Count("]: it calls other code, in no module") >= 5;  // this program itself is none while it stands for the game
		g_whereabouts = kBody;
		g_aboard = g_inSpace = g_docked = true;
		Trip();
		const bool orbit = g_lands.size() == was + 2 && asked == 2 && g_order.empty() && g_paid == 0 && Balanced() && Logged(" ok: going");
		g_aboard = g_inSpace = g_docked = false;
		g_allows = true;
		for (std::size_t i = 0; i < std::size(kCalls); ++i) std::copy_n(before[i], 5, Image() + kCalls[i]);
		FlushInstructionCache(GetCurrentProcess(), Image(), 0x3000000);
		Check(part, "modtrip: Starfield Engine Fixes' patch of the travel limits, stopped after two of its nine calls: no trip, and the line names the call");
		Check(course && orbit, "modtrip: all nine: in combat a trip over a course goes, and docked in the orbit of the body a landing, as the player's own do");
	}
#endif
}
