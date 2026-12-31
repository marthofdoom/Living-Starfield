#pragma once
// Part of LoadTestSave.h: the state of the world through the finished DLL (Docs/PLAN-STARTER.md 12.1 items 7 to 9): the tables
// asked of a small galaxy, the hourly ticks, a mission body, a visit, the band global and the file.
namespace
{
	constexpr std::uint32_t kEarthForm = 0x05DEB5, kSecondBody = 0x200002, kFirstSystem = 0x100001, kSecondSystem = 0x100002, kEarthQuest = 0x2A8001;
	constexpr std::uint32_t kGalaxy = 0x61E2288, kWalkForms = 0x593280, kStarOf = 0x231F9B0, kParentOf = 0x2332710, kSurfaceOf = 0x786690, kWordsOf = 0x48EC60, kGiveBack = 0x34ABA0,
	                        kStores = 0x23FF640, kDayOf = 0x1F1AE90, kDistanceOf = 0x911190;
	alignas(16) std::uint8_t g_bodies[2][0x80], g_systems[2][0x100], g_words[4][0x40], g_component[0x40], g_quest[0x140], g_band[0x80], g_world[0x100], g_stores[0x900], g_orbits[0x40];
	const void*              g_systemWords[2][3] = { { g_words[0], g_words[1], g_words[2] }, { g_words[0], g_words[1] } };  // both settled
	const void*              g_bodyWords[1] = { g_words[3] };
	int                      g_walks = 0, g_borrowed = 0;
	std::uint32_t            g_secondStar = 12;
	bool                     g_noBodies = false;  // the galaxy has nothing to give
	constexpr std::uint32_t  kBodyOfPlayer = 0x17E2710;
	std::uint32_t            g_whereabouts = 0;  // the body travel time sees the player at
	int                      g_bodyAsked = 0;
	double                   g_farOrbit = 0;  // thousands of km between the two bodies, when they share a star

	// The payload of a section of this save's file; null: it is not there. `count`: of its records.
	const std::uint8_t* SectionOf(const std::vector<std::uint8_t>& file, const char* tag, std::uint32_t& count)
	{
		for (std::size_t at = 72; at + 20 <= file.size(); at += 24 + Get<std::uint32_t>(file.data() + at, 16)) {
			if (std::memcmp(file.data() + at, tag, 4) == 0) {
				count = Get<std::uint32_t>(file.data() + at, 12);
				return file.data() + at + 20;
			}
		}
		count = 0;
		return nullptr;
	}
	std::uint32_t TickOf(const Kept& v)
	{
		const auto                file = ReadAll(FileOf(v));
		std::uint32_t             count = 0;
		const std::uint8_t* const world = SectionOf(file, "WRLD", count);
		return world ? Get<std::uint32_t>(world, 0) : 0;
	}
	void GoTo(float days) { Put<float>(g_daysPassed, 0x48, days); }

	void WorldModel()  // before StartSaves
	{
		static void*            fulls[1] = { g_masterFile };
		constexpr std::uint32_t words[4] = { 0x00149F, 0x061990, 0x05BD8B, 0x1EF941 };
		g_masterLoaded = true;
		std::memcpy(g_masterFile + 0x38, "Starfield.esm", 14);
		Put<std::uint32_t>(g_dataHandler, 0x1580, 1);
		Put<void*>(g_dataHandler, 0x1588, fulls);
		for (std::size_t i = 0; i < 4; ++i) Put<std::uint32_t>(g_words[i], 0x28, words[i]);
		for (std::uint32_t i = 0; i < 2; ++i) {
			Put<std::uint32_t>(g_bodies[i], 0x28, i ? kSecondBody : kEarthForm);
			Put<std::uint8_t>(g_bodies[i], 0x2E, 0xBA);
			Put<std::uint32_t>(g_bodies[i], 0x54, i ? kSecondBody : kEarthForm);
			Put<std::uint32_t>(g_systems[i], 0x28, i ? kSecondSystem : kFirstSystem);
			Put<std::uint8_t>(g_systems[i], 0x2E, 0x75);
			Put<std::uint32_t>(g_systems[i], 0x68, i ? 2 : 3);
			Put<const void*>(g_systems[i], 0x70, g_systemWords[i]);
		}
		Put<std::uint32_t>(g_component, 0x20, 1);
		Put<const void*>(g_component, 0x28, g_bodyWords);
		Put<std::uint32_t>(g_quest, 0x28, kEarthQuest);
		Put<std::uint8_t>(g_quest, 0x2E, 0x5B);
		const std::uint32_t band = std::uint32_t{ kIndex } << 24 | 0x805;
		Put<std::uint32_t>(g_band, 0x28, band);
		Put<std::uint8_t>(g_band, 0x2E, 0x0A);
		Put<void*>(g_stores, 0x8B0, g_orbits);
		g_forms = { { kEarthForm, g_bodies[0] }, { kSecondBody, g_bodies[1] }, { kEarthQuest, g_quest }, { band, g_band } };
		Put<std::uint32_t>(g_pndt, 0x54, kEarthForm);
		g_planetOf = g_bodies[0];
		Put<void*>(Image(), kPlanetState, g_world);
		Put<void*>(Image(), kGalaxy, g_world);

		const auto over = [](std::uint32_t at, const void* to) { g_lateRedirects.push_back({ at, {}, to, {}, 0 }); };
		over(kWalkForms, reinterpret_cast<const void*>(+[](void* handler, std::uint8_t type, void* visitor) -> std::uint32_t {
			g_walks += handler == g_dataHandler && type == 0xBA;
			for (auto& body : g_bodies) {
				if (g_noBodies) break;
				if ((*static_cast<std::uint32_t (***)(void*, void*)>(visitor))[2](visitor, body) == 0) return 0;
			}
			return 1;
		}));
		over(kStarOf, reinterpret_cast<const void*>(+[](std::uint32_t* out, std::uint32_t body) { return *out = body == kEarthForm ? 11 : g_secondStar, out; }));
		over(kParentOf, reinterpret_cast<const void*>(+[](std::uint32_t* out, std::uint32_t body) { return *out = body == kEarthForm ? 11 : 12, out; }));
		over(kSurfaceOf, reinterpret_cast<const void*>(+[](std::uint32_t body) -> void* { return g_systems[body != kEarthForm]; }));
		over(kWordsOf, reinterpret_cast<const void*>(+[](void* planet, void** pair) -> void* {
			pair[0] = planet == g_bodies[0] ? g_component : nullptr;
			pair[1] = g_component;
			++g_borrowed;
			return pair;
		}));
		over(kGiveBack, reinterpret_cast<const void*>(+[](void** owner) {
			if (*owner == g_component) --g_borrowed;
			else if (PresenceForms::now) PresenceForms::Release(owner);  // LoadTestPresence.h
		}));
		over(kStores, reinterpret_cast<const void*>(+[]() -> void* { return g_stores; }));
		over(kDayOf, reinterpret_cast<const void*>(+[](void* store, void* const* arguments) {
			if (store == g_orbits) *static_cast<float*>(arguments[1]) = 24;
		}));
		over(kDistanceOf, reinterpret_cast<const void*>(+[](std::uint32_t, std::uint32_t, std::uint32_t unit) -> double { return unit == 2 ? 4.4 : g_farOrbit; }));
		over(kBodyOfPlayer, reinterpret_cast<const void*>(+[](std::uint32_t* out) {
			g_bodyAsked += GetCurrentThreadId() == Get<std::uint32_t>(Image(), kMainThreadId);
			return *out = g_whereabouts, out;
		}));
	}
	bool StartWorld()
	{
		WorldModel();
		return StartSaves();
	}

	void ScenarioWorld()
	{
		Check(StartWorld() && g_walks == 0, "world: installed; the engine is not asked before the first frame");
		Frames(2);
		Check(Logged("LS spine bodies=2 systems=2 moons=0 no_humans=1 closed=1 lanes=1 missions=1") && g_walks == 1 && g_borrowed == 0 && Get<float>(g_band, 0x48) == 0, "world: the tables of the galaxy, made once; no body yet, the band global is left alone");
		Put<std::uint32_t>(g_world, 0x80, kEarthForm);
		Frames(1);
		const bool band = Get<float>(g_band, 0x48) == 2;
		const Kept one = Save();
		auto       file = ReadAll(FileOf(one));
		std::uint32_t n = 0;
		const std::uint8_t* body = SectionOf(file, "BODY", n);
		Check(band && GoodFile(one, 4) && n == 1 && body && Get<std::uint16_t>(body, 6) == 6 && body[8] == 2 && Get<std::uint16_t>(body, 14) == 1 && Get<std::uint16_t>(body, 46) == 1 &&
		          Get<std::uint32_t>(body, 38) == 2400 && TickOf(one) == 2400,
			"world: the player lands: the band is the settled one, the file has the body with its holder, still closed, visited once");
		Put<std::uint32_t>(g_quest, 0x114, 2);
		GoTo(100 + 30.1f / 24);
		Frames(1);
		const Kept two = Save();
		file = ReadAll(FileOf(two));
		const std::uint8_t* event = SectionOf(file, "EVNT", n);
		const bool          opened = n == 1 && event && Get<std::uint32_t>(event, 0) == 2401 && Get<std::uint16_t>(event, 4) == 1;
		body = SectionOf(file, "BODY", n);
		Check(opened && n == 1 && body && Get<std::uint16_t>(body, 6) == 7 && TickOf(two) == 2430 && Logged("the mission of Earth is done at hour 2401"),
			"world: thirty hours go by: thirty ticks, and the body whose mission is done is open");
		// Back to the first save: closed there, and open again an hour later.
		GoTo(100);
		Load(one);
		Frames(1);
		const Kept three = Save();
		file = ReadAll(FileOf(three));
		body = SectionOf(file, "BODY", n);
		const bool closed = n == 1 && body && Get<std::uint16_t>(body, 6) == 6 && Get<std::uint16_t>(body, 46) == 1 && TickOf(three) == 2400;
		GoTo(100 + 1.1f / 24);
		Frames(1);
		Check(closed && Count("the mission of Earth is done at hour 2401") == 2 && g_walks == 1, "world: an older save has its own world, and the tables stay");
		// A null galaxy, as in a reset: nothing runs, the hours wait.
		Put<void*>(Image(), kGalaxy, nullptr);
		GoTo(100 + 5.1f / 24);
		Frames(3);
		const bool waits = TickOf(Save()) == 2401;
		Put<void*>(Image(), kGalaxy, g_world);
		Frames(1);
		Check(waits && TickOf(Save()) == 2405 && !Logged("clock went back") && !Logged("the frame job failed"), "world: without a galaxy the hours wait, then they run");
	}

	// One changed byte in what the world asks of the engine.
	void ScenarioNoWorld()
	{
		Image()[kParentOf] ^= 1;
		const bool started = StartWorld();
		Frames(1);
		GoTo(101);
		Frames(2);
		const Kept one = Save();
		Check(started && Logged("LS !!!! no world state in this session, its hours wait: ") && g_walks == 0 && GoodFile(one, 4) && TickOf(one) == 2400 && Logged("mode=precise") && !Logged("LS REFUSED") &&
		          Get<float>(g_band, 0x48) == 0,
			"noworld: a changed function: the engine is not asked, the hours wait in the file; saves and sites go on");
	}

	// ---------------- travel time (16.3)

	constexpr std::uint32_t  kFlightSpeed = 0x5E9C5B8, kSpaceScale = 0x5EA6500, kRouteCount = 0x5F3A050, kRouteEntries = 0x5F3A058;
	alignas(16) std::uint8_t g_timeScale[0x60];

	void TravelModel()
	{
		g_lateRedirects.push_back({ kAdvance, {}, reinterpret_cast<const void*>(+[](std::uintptr_t calendar, float seconds) {
			                           FakeAdvance(calendar, seconds);
			                           const float hours = seconds * Get<float>(g_timeScale, 0x48) / 3600;
			                           Put<float>(g_daysPassed, 0x48, Get<float>(g_daysPassed, 0x48) + hours / 24);
		                           }),
			{}, 0 });
		g_lateRedirects.push_back({ kRequest, {}, reinterpret_cast<const void*>(&FakeMap<std::uintptr_t, std::uintptr_t>), {}, 0 });
		// The jump frees the route when it is the player's ship (0x1234), after the thunk has seen it.
		g_lateRedirects.push_back({ kGravJump, {}, reinterpret_cast<const void*>(+[](std::uintptr_t ship) {
			                           if (ship == 0x1234) {
				                           std::memset(Get<void*>(Image(), kRouteEntries), 0, 16);
				                           Put<std::uint32_t>(Image(), kRouteCount, 0);
				                           Put<void*>(Image(), kRouteEntries, nullptr);
			                           }
			                           return FakeOne<kGravJump>(ship);
		                           }),
			{}, 0 });
		Put<void*>(Image(), kPlayer, g_player);
		Put<float>(Image(), kFlightSpeed, 3e8f);
		Put<float>(Image(), kSpaceScale, 5);
		Put<float>(g_timeScale, 0x48, 5);
		Put<void*>(g_calendar, 0x38, g_timeScale);
	}
	bool StartTravel()
	{
		TravelModel();
		return StartWorld();
	}
	// At a body for more than a second: two polls and more. The hours it cost.
	double Travel(std::uint32_t body)
	{
		const std::size_t before = g_advanced.size();
		g_whereabouts = body;
		Frames(100);
		double hours = 0;
		for (std::size_t i = before; i < g_advanced.size(); ++i) {
			hours += g_advanced[i].calendar == reinterpret_cast<std::uintptr_t>(g_calendar) ? static_cast<double>(g_advanced[i].seconds) * 5 / 3600 : 1e9;
		}
		return hours;
	}
	// The star map sends the player off: seat TT3, on another thread.
	void Course()
	{
		std::thread([] {
			const std::uintptr_t a[2] = { 1, 2 };
			MapCall(kRelease[15].at, a, std::make_index_sequence<2>{});
		}).join();
	}
	// A trip to a place: seat TT6. The request says whether the player asked for it.
	void Place(bool player)
	{
		std::thread([player] {
			std::uint8_t request[0x98] = {};
			request[0x89] = player;
			const std::uintptr_t a[2] = { 1, reinterpret_cast<std::uintptr_t>(request) };
			MapCall(kRelease[18].at, a, std::make_index_sequence<2>{});
		}).join();
	}
	double Trip(std::uint32_t body)
	{
		Course();
		return Travel(body);
	}
	bool Is(double a, double b) { return std::fabs(a - b) < 1e-4 * (std::max)(1.0, b); }

	void ScenarioTrips()
	{
		Check(StartTravel() && Travel(kEarthForm) == 0 && g_bodyAsked > 0, "travel: installed; the first body costs nothing");
		const std::uint32_t begun = TickOf(Save());
		const bool          jumped = Is(Trip(kSecondBody), 4.4);
		const float         days = Get<float>(g_daysPassed, 0x48);
		const Kept          there = Save();
		Check(jumped && g_advanced.size() == 1 && Is(g_advanced[0].seconds, 4.4 * 720) && std::fabs(days - (100 + 4.4f / 24)) < 1e-4f && TickOf(there) == begun + 4 &&
		          Logged("LS travel from=0005DEB5 to=00200002 kind=straight ly=4.400 metres=0 legs=1 hours=4.4000 timescale=5"),
			"travel: another system: one call, 3,168 real seconds at TimeScale 5; the world's ticks follow the clock");
		// A jump over two legs, through TT2 on another thread; the engine frees its route afterwards.
		static std::uint32_t route[4] = { 13, 0, 11, kEarthForm };
		Put<std::uint32_t>(g_player, 0x37C, 0x10);  // the player flies a ship
		Put<std::uint32_t>(Image(), kRouteCount, 2);
		Put<void*>(Image(), kRouteEntries, route);
		const auto jump = [](std::uintptr_t ship) { std::thread([ship] { reinterpret_cast<OneFn>(Through(kRelease[14].at))(ship); }).join(); };
		jump(0x5678);  // another ship: no route is kept, and a quest moves the player there and back
		const bool other = Is(Travel(kEarthForm), 4.4) && Is(Travel(kSecondBody), 4.4) && !Logged("kind=moved") && !Logged("LS travel route");
		Check(other && g_calls.size() == 1, "travel: another ship's jump leaves no route; a quest's moves are charged, straight");
		g_calls.clear();
		jump(0x1234);
		const bool legs = g_calls.size() == 1 && g_calls[0] == Call{ kGravJump, 0x1234, 0, 0, 0 } && Is(Travel(kEarthForm), 8.8);
		Check(legs && Logged("kind=route ly=8.800 metres=0 legs=2 hours=8.8000"), "travel: a grav jump with a stop on the way costs its two legs");
		// Inside a system: not flown, then flown (TT1).
		g_secondStar = 11;
		g_farOrbit = 78341;
		Check(Is(Trip(kSecondBody) * 60, 21.7614) && Logged("kind=system ly=0.000 metres=78341000000 legs=1 hours=0.3627"), "travel: the same system, not flown: 22 game minutes");
		const std::size_t calls = g_advanced.size();
		std::thread([] { reinterpret_cast<AdvanceFn>(Through(kRelease[13].at))(reinterpret_cast<std::uintptr_t>(g_calendar), 600); }).join();
		const bool flown = g_advanced.size() == calls + 1 && g_advanced.back().seconds == 600 && Travel(kEarthForm) == 0 && g_advanced.size() == calls + 1;
		Check(flown && Logged("kind=flown"), "travel: flown: the engine's own time alone, once");
		// A request that waits; a load; the option.
		Course();
		SetTravel(true);
		const bool waits = Travel(kSecondBody) == 0;
		SetTravel(false);
		Check(waits && Is(Travel(kSecondBody) * 60, 21.7614), "travel: a travel request that waits holds the charge back");
		g_whereabouts = kEarthForm;
		Load(there);
		Check(Travel(kEarthForm) == 0, "travel: a load on another body costs nothing");
		Travel(kEarthForm);
		Place(false);
		const double script = Travel(kSecondBody);
		Travel(kEarthForm);
		Place(true);
		Check(Is(script * 60, 21.7614) && Is(Travel(kSecondBody) * 60, 21.7614), "travel: a trip to a place is charged, whether a script or the player asked for it");
		// The autosave of an arrival: bit 1 of the save manager's request word, some frames ahead of the save.
		Travel(kEarthForm);
		Course();
		const std::size_t done = g_advanced.size();
		g_whereabouts = kSecondBody;
		Put<std::uint32_t>(g_manager, 0x50, 1);
		Frames(1);
		const bool first = g_advanced.size() == done;
		Frames(1);
		const bool ahead = first && g_advanced.size() == done + 1;
		Frames(100);
		Put<std::uint32_t>(g_manager, 0x50, 0);
		Check(ahead && Travel(kSecondBody) == 0 && g_advanced.size() == done + 1, "travel: an autosave waits: the trip is charged in the second frame, before the save, once");
		Travel(kEarthForm);
		const std::size_t lines = Count("LS travel from=");
		Put<std::uint8_t>(g_yesNo, 0x68, 0);
		const float before = Get<float>(g_daysPassed, 0x48);
		double      off = Trip(kSecondBody);
		off += Trip(kEarthForm);
		g_secondStar = 12;
		off += Trip(kSecondBody);
		off += Trip(kEarthForm);
		Check(off == 0 && Get<float>(g_daysPassed, 0x48) == before && Count("LS travel from=") == lines, "travel: the option off: four trips, the calendar is not called, no line");
		Put<std::uint8_t>(g_yesNo, 0x68, 1);
		Check(Travel(kEarthForm) == 0 && Is(Trip(kSecondBody), 4.4), "travel: on again: nothing is caught up, the next trip is charged");
		// The player and the galaxy are gone, as in a reset.
		const int asked = g_bodyAsked;
		Put<void*>(Image(), kGalaxy, nullptr);
		Travel(kEarthForm);
		Put<void*>(Image(), kGalaxy, g_world);
		Put<void*>(Image(), kPlayer, nullptr);
		Travel(kEarthForm);
		Check(g_bodyAsked == asked && !Logged("LS REFUSED") && !Logged("the frame job failed") && !Logged("LS !!!! no travel time"), "travel: without a player or a galaxy the engine is not asked");
	}

	// One changed byte in what travel time asks of the engine.
	void ScenarioNoTrips()
	{
		Image()[kBodyOfPlayer + 0x9 + 3] ^= 1;
		const bool started = StartTravel();
		Travel(kEarthForm);
		Check(started && Travel(kSecondBody) == 0 && g_bodyAsked == 0 && Logged("LS !!!! no travel time in this session: ") && !Logged("LS REFUSED") && GoodFile(Save(), 4) && Logged("mode=precise"),
			"notrips: a changed function: the engine is not asked, no trip is charged; saves and the world go on");
	}

	// The seats of S-travel cannot be installed: a flight cannot be told from a fast travel.
	void ScenarioNoTripSeats()
	{
		Image()[kRelease[13].at + 2] ^= 1;
		const bool started = StartTravel();
		Travel(kEarthForm);
		Check(started && Is(Travel(kSecondBody), 4.4) && Logged("LS !!!! travel time only between systems in this session: the seat group S-travel is not installed") && Logged("LS !!!! seat group S-travel: not installed: ") && g_messages.size() == 1 &&
		          g_messages[0].find("trips may take no game time") != std::string::npos,
			"notripseats: only the move between systems is charged, one line and one message");
	}
}
