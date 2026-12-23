#pragma once
// Part of LoadTestSave.h: the state of the world through the finished DLL (Docs/PLAN-STARTER.md 12.1 items 7 to 9): the tables
// asked of a small galaxy, the hourly ticks, a mission body, a visit, the band global and the file.
namespace
{
	constexpr std::uint32_t kEarthForm = 0x05DEB5, kSecondBody = 0x200002, kFirstSystem = 0x100001, kSecondSystem = 0x100002, kEarthQuest = 0x2A8001;
	constexpr std::uint32_t kGalaxy = 0x61E2288, kWalkForms = 0x593280, kStarOf = 0x231F9B0, kParentOf = 0x2332710, kSurfaceOf = 0x786690, kWordsOf = 0x48EC60, kGiveBack = 0x34ABA0,
	                        kStores = 0x23FF640, kDayOf = 0x1F1AE90, kDistanceOf = 0x911190;
	alignas(16) std::uint8_t g_bodies[2][0x80], g_systems[2][0x100], g_words[4][0x40], g_component[0x40], g_quest[0x140], g_band[0x80], g_world[0x100], g_stores[0x900], g_orbits[0x40];
	const void*              g_systemWords[2][3] = { { g_words[0], g_words[1], g_words[2] }, { g_words[0] } };
	const void*              g_bodyWords[1] = { g_words[3] };
	int                      g_walks = 0, g_borrowed = 0;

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

	bool StartWorld()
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
			Put<std::uint32_t>(g_systems[i], 0x68, i ? 1 : 3);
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
				if ((*static_cast<std::uint32_t (***)(void*, void*)>(visitor))[2](visitor, body) == 0) return 0;
			}
			return 1;
		}));
		over(kStarOf, reinterpret_cast<const void*>(+[](std::uint32_t* out, std::uint32_t body) { return *out = body == kEarthForm ? 11 : 12, out; }));
		over(kParentOf, reinterpret_cast<const void*>(+[](std::uint32_t* out, std::uint32_t body) { return *out = body == kEarthForm ? 11 : 12, out; }));
		over(kSurfaceOf, reinterpret_cast<const void*>(+[](std::uint32_t body) -> void* { return g_systems[body != kEarthForm]; }));
		over(kWordsOf, reinterpret_cast<const void*>(+[](void* planet, void** pair) -> void* {
			pair[0] = planet == g_bodies[0] ? g_component : nullptr;
			pair[1] = g_component;
			++g_borrowed;
			return pair;
		}));
		over(kGiveBack, reinterpret_cast<const void*>(+[](void** owner) { g_borrowed -= *owner == g_component; }));
		over(kStores, reinterpret_cast<const void*>(+[]() -> void* { return g_stores; }));
		over(kDayOf, reinterpret_cast<const void*>(+[](void* store, void* const* arguments) {
			if (store == g_orbits) *static_cast<float*>(arguments[1]) = 24;
		}));
		over(kDistanceOf, reinterpret_cast<const void*>(+[](std::uint32_t, std::uint32_t, std::uint32_t unit) -> double { return unit == 2 ? 4.4 : 0; }));
		return StartSaves();
	}

	void ScenarioWorld()
	{
		Check(StartWorld() && g_walks == 0, "world: installed; the engine is not asked before the first frame");
		Frames(2);
		Check(Logged("LS spine bodies=2 systems=2 moons=0 no_humans=1 lanes=1 missions=1") && g_walks == 1 && g_borrowed == 0 && Get<float>(g_band, 0x48) == 0, "world: the tables of the galaxy, made once; no body yet, the band global is left alone");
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
}
