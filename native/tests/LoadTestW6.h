#pragma once
// Part of LoadTestSave.h, dev DLL only: the game session of stage W6 (src/dev/W6Run.cpp) from its ini to `W6 done`, against a
// model of what it asks of the game: landings that make sites, markers that are discovered when the player stands on them,
// saves and loads that keep the sites, and the removal routes P2, P4 and P5 through the DLL's own seats. As the first session
// showed: the engine keeps the sites the player was in by itself, and a marker he was never near does not tell its site; and
// a load gives a site that is not in the world at that moment (removed since the save) other form ids, in the same run too.
namespace
{
	constexpr std::uint32_t kPlanetA = 0x0003F59A, kPlanetB = 0x0005DEDA, kFinished = 0x0024EEF8;
	struct W6Site
	{
		alignas(16) std::uint8_t record[0x40], world[0x300], location[0x180], entries[2][0x18], marker[0x100], extra[0x40], cell[0x200], xy[0x10];
		std::uint32_t body, id;
		float         born;
		std::uint8_t  scan;
		bool          live;
		bool          reached;  // the player was there
	};
	struct W6Kept
	{
		Kept                                                        campaign;
		float                                                       days, pos[3];
		std::uint32_t                                               body, quest;
		std::uint8_t                                                origin[0x20];
		void*                                                       cell;
		std::vector<std::tuple<W6Site*, std::uint8_t, std::uint32_t>> sites;  // scan state, marker flags
	};
	std::vector<std::unique_ptr<W6Site>>     g_w6Sites;
	std::map<std::string, W6Kept>            g_w6Saves;
	std::map<std::uint32_t, void*>           g_w6Forms;
	std::vector<void*>                       g_w6Lists[2];
	W6Site*                                  g_w6New = nullptr;
	std::size_t                              g_w6Line = 0;
	std::uint32_t                            g_w6Lands = 0, g_w6PerLanding = 30;
	std::uint32_t                            g_w6NextId = 0xFF035000, g_w6Renamed = 0;  // for the sites a load makes again
	int                                      g_w6Quits = 0;
	bool                                     g_w6ByCount = false;  // what was scanned leaves by route R1, not R2
	alignas(16) std::uint8_t g_w6Manager[0x400], g_w6Bodies[2][0x20], g_w6TileMaps[2][0x40], g_w6Tiles[2][0x20], g_w6Tile[2][0x10], g_w6Type[0x40], g_w6Planets[2][0x80], g_w6Quests[3][0x140];
	constexpr std::uint32_t kW6Quests[3] = { 0x0001638D, 0x002B1808, kFinished };

	void W6Rebuild()
	{
		g_w6Forms.clear();
		for (int b = 0; b < 2; ++b) {
			g_w6Lists[b].clear();
			for (const auto& s : g_w6Sites) {
				if (s->live && s->body == (b ? kPlanetB : kPlanetA)) {
					g_w6Lists[b].push_back(s->record);
					g_w6Forms[s->id] = s->world;
					g_w6Forms[s->id + 0x800000] = s->marker;
				}
			}
			Put<std::uint32_t>(g_w6Bodies[b], 0, b ? kPlanetB : kPlanetA);
			Put<void*>(g_w6Bodies[b], 8, g_w6TileMaps[b]);
			Put<void*>(g_w6TileMaps[b], 0x20, g_w6Tiles[b]);
			Put<std::uint64_t>(g_w6TileMaps[b], 0x28, 1);
			Put<void*>(g_w6Tiles[b], 8, g_w6Tile[b]);
			Put<std::uint32_t>(g_w6Tile[b], 0, static_cast<std::uint32_t>(g_w6Lists[b].size()));
			Put<void*>(g_w6Tile[b], 8, g_w6Lists[b].data());
		}
		Put<void*>(g_w6Manager, 0x378, g_w6Bodies);
		Put<std::uint64_t>(g_w6Manager, 0x380, 2);
	}
	void W6SetId(W6Site& s, std::uint32_t id)
	{
		s.id = id;
		Put<std::uint32_t>(s.world, 0x28, id);
		Put<std::uint32_t>(s.location, 0x28, 0xFF400000 + (id & 0x3FFFFF));
		Put<std::uint32_t>(s.entries[1], 8, id + 0x800000);
		Put<std::uint32_t>(s.marker, 0x28, id + 0x800000);
		Put<std::uint32_t>(s.cell, 0x28, 0xFFC00000 + (id & 0x3FFFFF));
	}
	std::uintptr_t W6Seat(int i, void* argument) { return reinterpret_cast<OneFn>(Through(kRelease[i].at))(reinterpret_cast<std::uintptr_t>(argument)); }
	std::uint32_t  W6Here() { return Get<std::uint32_t>(g_planet, 0x80); }
	std::vector<W6Site*> W6Elsewhere(std::uint32_t body)
	{
		std::vector<W6Site*> out;
		for (const auto& s : g_w6Sites) {
			if (s->live && s->body != body) {
				out.push_back(s.get());
			}
		}
		return out;
	}
	std::uintptr_t W6Remove(std::uintptr_t record)
	{
		for (const auto& s : g_w6Sites) {
			if (reinterpret_cast<std::uintptr_t>(s->record) == record) {
				if (s->reached) {
					return 0;
				}
				s->live = false;
			}
		}
		W6Rebuild();
		return 1;
	}
	void W6OnSave()  // in the save itself: what is a week old on another planet goes
	{
		for (W6Site* const s : W6Elsewhere(W6Here())) {
			if (Get<float>(g_daysPassed, 0x48) - s->born >= 7) {
				W6Seat(6, s->record);
			}
		}
	}
	void W6Save(const std::string& name)
	{
		reinterpret_cast<OneFn>(Through(kRelease[0].at))(1);  // the console and a script: on the main thread
		W6Kept k{};
		k.campaign = g_saved;
		k.days = Get<float>(g_daysPassed, 0x48);
		k.body = W6Here();
		k.quest = Get<std::uint32_t>(g_w6Quests[2], 0x114);
		std::memcpy(k.origin, g_planet + 0xC8, sizeof(k.origin));
		std::memcpy(k.pos, g_player + 0x8C, sizeof(k.pos));
		k.cell = Get<void*>(g_player, 0xB0);
		for (const auto& s : g_w6Sites) {
			if (s->live) {
				k.sites.emplace_back(s.get(), s->scan, Get<std::uint32_t>(s->extra, 0x18));
			}
		}
		const std::string bytes(1000 + 10 * k.sites.size(), 'S');
		WriteAll(SaveFileOf(name), bytes.data(), bytes.size());
		g_w6Saves[name] = std::move(k);
	}
	void W6Load(const std::string& name)
	{
		g_loadStage = 0;
		const auto at = g_w6Saves.find(name);
		if (at == g_w6Saves.end()) {
			return;
		}
		const W6Kept& k = at->second;
		g_toLoad = k.campaign;
		std::vector<const W6Site*> there;
		for (const auto& s : g_w6Sites) {
			if (s->live) {
				there.push_back(s.get());
			}
			s->live = false;
		}
		for (const auto& [s, scan, flags] : k.sites) {
			s->live = true;
			if (std::find(there.begin(), there.end(), s) == there.end()) {
				W6SetId(*s, g_w6NextId++);
				++g_w6Renamed;
			}
			s->scan = scan;
			Put<std::uint32_t>(s->extra, 0x18, flags);
		}
		W6Rebuild();
		LoadCalls();
		Put<float>(g_daysPassed, 0x48, k.days);
		Put<std::uint32_t>(g_planet, 0x80, k.body);
		Put<std::uint32_t>(g_w6Quests[2], 0x114, k.quest);
		std::memcpy(g_planet + 0xC8, k.origin, sizeof(k.origin));
		SetPosition(k.pos[0], k.pos[1], k.pos[2]);
		SetCell(k.cell);
		EndOfLoad();
	}
	void W6Event(void* reference)
	{
		std::thread([reference] {
			for (const auto& [source, sink] : g_sinks) {
				if (source == &g_discoveredSource) {
					alignas(8) std::uint8_t e[0x18]{};
					Put<void*>(e, 0, reference);
					(*static_cast<std::uint32_t (***)(void*, const void*, void*)>(sink))[1](sink, e, source);
				}
			}
		}).join();
	}
	void W6AfterDrain()
	{
		for (; g_w6Line < g_consoleLines.size(); ++g_w6Line) {
			const std::string l = g_consoleLines[g_w6Line];
			unsigned          id = 0;
			if (l.rfind("save ", 0) == 0) {
				W6Save(l.substr(5));
			} else if (l.rfind("load ", 0) == 0) {
				W6Load(l.substr(5));
			} else if (l.rfind("cgf \"Game.RequestSaveByName\" \"", 0) == 0) {
				W6Save(l.substr(30, l.size() - 31));
			} else if (sscanf_s(l.c_str(), "completequest %x", &id) == 1 && id == kFinished) {
				Put<std::uint32_t>(g_w6Quests[2], 0x114, 0x801 | 2);
			}
			g_w6Quits += l == "qqq";
		}
		for (const auto& s : g_w6Sites) {
			const float dx = Get<float>(s->marker, 0x8C) - Get<float>(g_player, 0x8C), dy = Get<float>(s->marker, 0x90) - Get<float>(g_player, 0x90);
			const std::uint32_t flags = Get<std::uint32_t>(s->extra, 0x18);
			if (s->live && s->body == W6Here() && dx * dx + dy * dy < 2500 && !(flags & 0x20) && !Get<std::uint8_t>(g_player, 0xA9D)) {
				Put<std::uint32_t>(s->extra, 0x18, flags | 0x23);
				s->reached = true;
				W6Event(s->marker);
			}
		}
	}
	void* W6CreateSite(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t)
	{
		return g_w6New->world;
	}
	void W6Create(std::uint32_t body, std::uint32_t n)
	{
		std::uint32_t id = 0xFF000100;
		while (g_w6Forms.count(id)) {  // an id that is free again is given again
			++id;
		}
		g_w6Sites.push_back(std::make_unique<W6Site>());
		W6Site& s = *g_w6Sites.back();
		s.body = body;
		s.born = Get<float>(g_daysPassed, 0x48);
		s.scan = 1;
		s.live = true;
		const double position[2] = { 0.001 * static_cast<double>(g_w6Sites.size()), 0.0005 * static_cast<double>(n) };
		std::memcpy(s.record, position, 16);
		Put<void*>(s.record, 0x10, s.world);
		Put<std::uint8_t>(s.record, 0x30, 1);
		W6SetId(s, id);
		Put<std::uint8_t>(s.world, 0x2E, 0x56);
		Put<void*>(s.world, 0x2B0, s.location);
		Put<std::uint32_t>(s.location, 0xF8, 2);
		Put<void*>(s.location, 0x100, s.entries);
		Put<void*>(s.entries[0], 0, g_file);
		Put<void*>(s.entries[1], 0, g_w6Type);
		Put<float>(s.marker, 0x8C, g_landAt[0] + static_cast<float>(n % 2 ? 1 : -1) * static_cast<float>(150 + 100 * n));
		Put<float>(s.marker, 0x90, g_landAt[1] + 200);
		Put<float>(s.marker, 0x94, 40);
		Put<std::uint8_t>(s.marker, 0x2E, 0x4A);
		Put<void*>(s.marker, 0xB0, s.cell);
		Put<void*>(s.marker, 0xC8, s.extra);
		Put<std::uint16_t>(s.extra, 0x20, 41);
		Put<void*>(s.cell, 0x110, s.world);
		Put<void*>(s.cell, 0x58, s.xy);
		W6Rebuild();
		g_w6New = &s;
		reinterpret_cast<SiteFn>(Through(kRelease[11].at))(body, 0, reinterpret_cast<std::uintptr_t>(g_layout), reinterpret_cast<std::uintptr_t>(s.record), 0, 0, 0, 0, 0, 0, 0);
	}
	Out40* W6Land(Out40* out, std::uint32_t body, const double* coords, std::uint32_t marker, bool ship, std::int32_t mode)
	{
		// The planet he leaves: the engine asks of every site, and unloads every other one it may.
		for (W6Site* const s : W6Elsewhere(body)) {
			if (g_w6Lands > 6) {  // R5: only when it remembers more landing places than it keeps
				W6Seat(7, s->world);
			}
			W6Seat(g_w6ByCount && s->scan == 2 ? 3 : 4, s->record);
		}
		Out40* const result = FakeLand(out, body, coords, marker, ship, mode);
		SetOrigin({ 0, ++g_w6Lands, 1, 0, 0 });
		g_whereabouts = body;
		for (std::uint32_t i = 0; i < g_w6PerLanding && !g_nullCell; ++i) {
			W6Create(body, i);
		}
		return result;
	}

	bool StartW6(const std::string& ini)
	{
		const auto over = [](std::uint32_t at, const void* to) {
			for (Redirect& r : g_redirects) {
				r.to = r.at == at ? to : r.to;
			}
		};
		over(kLand + 17, reinterpret_cast<const void*>(&W6Land));
		over(kCreateSite, reinterpret_cast<const void*>(&W6CreateSite));
		over(kPlanetOf + 10, reinterpret_cast<const void*>(+[](std::uint32_t body) -> void* { return body == kPlanetA ? g_w6Planets[0] : body == kPlanetB ? g_w6Planets[1] : nullptr; }));
		over(kOverlayAt + 10, reinterpret_cast<const void*>(+[](void* world, const void*) -> void* {
			const auto at = std::find_if(g_w6Sites.begin(), g_w6Sites.end(), [&](const auto& s) { return s->world == world; });
			return world == g_worldspace || (at != g_w6Sites.end() && !(*at)->reached) ? nullptr : world;
		}));
		over(kLookupForm + 9, reinterpret_cast<const void*>(+[](std::uint32_t id) -> void* {
			const auto at = g_w6Forms.find(id);
			return at != g_w6Forms.end() ? at->second : id == kPlanetA ? g_w6Planets[0] : id == kPlanetB ? g_w6Planets[1] : FakeLookupForm(id);
		}));
		g_lateRedirects.push_back({ kRemoveOne, {}, reinterpret_cast<const void*>(&W6Remove), {}, 0 });
		g_lateRedirects.push_back({ kCanRemove, {}, reinterpret_cast<const void*>(+[](std::uintptr_t) -> std::uintptr_t { return 0x7701; }), {}, 0 });
		g_lateRedirects.push_back({ kSetScanned, {}, reinterpret_cast<const void*>(+[](void* reference, bool scanned, std::uint8_t reason, bool event) {
			                           for (const auto& s : g_w6Sites) {
				                           if (s->live && s->marker == reference && scanned && reason == 0x0D && !event) s->scan = 2;
			                           }
		                           }),
			{}, 0 });
		g_lateRedirects.push_back({ kScanState, {}, reinterpret_cast<const void*>(+[](void* reference) -> std::uintptr_t {
			                           for (const auto& s : g_w6Sites) {
				                           if (s->live && s->marker == reference) return 0x7700u + s->scan;
			                           }
			                           return 0x7700;
		                           }),
			{}, 0 });
		for (int i = 0; i < 2; ++i) {
			Put<std::uint32_t>(g_w6Planets[i], 0x28, i ? kPlanetB : kPlanetA);
			Put<std::uint8_t>(g_w6Planets[i], 0x2E, 0xBA);
			Put<std::uint32_t>(g_w6Planets[i], 0x54, i ? kPlanetB : kPlanetA);
		}
		g_onSave = &W6OnSave;
		g_afterDrain = &W6AfterDrain;
		g_farOrbit = 78341;
		g_startIni = ini;
		Put<std::uint32_t>(g_layout, 0x28, 0x000ABCDE);
		Put<void*>(Image(), kMarkerType, g_w6Type);
		const bool started = StartTravel();
		for (int i = 0; i < 3; ++i) {
			Put<std::uint32_t>(g_w6Quests[i], 0x28, kW6Quests[i]);
			Put<std::uint8_t>(g_w6Quests[i], 0x2E, 0x5B);
			Put<std::uint32_t>(g_w6Quests[i], 0x114, 0x801);
			g_forms.emplace_back(kW6Quests[i], g_w6Quests[i]);
		}
		Put<void*>(Image(), kPlanetState, g_planet);
		Put<void*>(Image(), kPlanetContent, g_w6Manager);
		W6Rebuild();
		return started;
	}
	void W6Lines()
	{
		const std::string log = ReadLog();
		for (std::size_t at = 0; at < log.size();) {
			const std::size_t end = (std::min)(log.find('\n', at), log.size());
			const std::string line = log.substr(at, end - at);
			at = end + 1;
			if (line.find("] W6 ") != std::string::npos || (line.find("] K") != std::string::npos && line.find("] KB body") == std::string::npos) || line.find("!!!!") != std::string::npos) {
				std::printf("     %s\n", line.c_str());
			}
		}
	}

	const char* const kW6Ini = "[W6]\r\nbEnabled=1\r\n";

	void ScenarioW6()
	{
		const bool          started = StartW6(kW6Ini);
		const std::uint64_t from = g_clock;
		const bool          done = PassesUntil("W6 done pass=", 45 * 60000);
		std::printf("     %llu simulated minutes, %zu console lines, %zu sites made\n", static_cast<unsigned long long>((g_clock - from) / 60000), g_consoleLines.size(), g_w6Sites.size());
		W6Lines();
		Check(started && done && Logged("W6 done pass=17 fail=0 skip=6"), "w6: the whole session on the model: 17 checks pass, 6 are skipped, none fails");
		Check(Logged("K6b first frame campaign.zero=1 loads=0") && Logged("KT tables=1 earth.mars=78341") && Logged("K1b menu: skipped") && Logged("K1b script tid=") && Logged("K0 globals after load") &&
		          Logged("K7 file ") && Logged("KM message sent=1") && g_messages.size() == 1 && Logged("KQ quest=0024EEF8 flags=00000803 bit1=1 bit6=0"),
			"w6: the lines of K0, K1b, K6b, K7, KM, KQ and KT");
		Check(Logged("pend=1 touch=1 tid=") && Logged("K3 scan ref=") && Logged("scanned=1 -> 2") && Logged("in.ledger=1") && Logged(" by=record") && Logged("K2 resolved 30/30") && Logged("K5 records before=30 after=30") && Logged("KB body=") &&
		          Logged(" unresolved=0 unknown=0"),
			"w6: the lines of K2, K3, K5 and KB");
		Check(Logged("K4 observe leaving route=R2") && Logged("K4 precise leaving route=R2") && Logged("K4 observe save route=R4 old=1") && Logged("K4 precise save route=R4 old=1") &&
		          Logged("kept=1 refused R2=1 R4=1 removed=0 untouched.gone=26/26") && Logged("K10 leaving route=R5") && !Logged("K4 vanilla keeps") &&
		          Logged("K10 protected=0 target=0") && Logged("K10 protected=50 target=50") && Logged("K10 protected=200 target=200") && Logged("K8 flush.us n="),
			"w6: the lines of K4, K8 and K10");
		Check(g_w6Renamed > 26 && Logged("W6 the touched site at ") && Logged(" -> FF035"), "w6: the model's loads gave the sites that had been removed other ids, and the script found its own again");
		bool named = true;
		for (const std::string& l : g_consoleLines) {
			named &= (l.rfind("save ", 0) != 0 && l.rfind("load ", 0) != 0) || l.compare(5, 6, "ls_w6_") == 0;
		}
		Passes(4000);
		Check(named && g_w6Quits == 1 && !g_consoleLines.empty() && g_consoleLines.back() == "qqq" && g_badMessages == 0 && !Logged("the frame job failed"),
			"w6: every save it makes or loads has the prefix; at the end one quit, and nothing after it");
		Passes(20000);
		Check(g_w6Quits == 1, "w6: it quits once");
	}

	void RunW6Stop(const char* what)
	{
		const bool done = PassesUntil("W6 done pass=", 50 * 60000);
		Passes(4000);
		Check(done && !Logged(" fail=0 ") && Count("W6 done pass=") == 1 && g_w6Quits == 1, what);
	}
	// No landing works: what was reached keeps its verdict, the rest fails, the game is closed.
	void ScenarioW6NoLand()
	{
		const bool started = StartW6(kW6Ini);
		g_nullCell = true;
		RunW6Stop("w6noland: a landing fails: the run ends at once, with the rest as failed, and closes the game");
		Check(started && Logged("W6 stopped during: K3") && Logged("W6 K0 pass") && Logged("W6 K2 FAIL: not reached"), "w6noland: the log says where, what passed before stays passed");
	}
	// The player never moves: K3 fails, the others go on.
	void ScenarioW6NoMove()
	{
		const bool started = StartW6(kW6Ini);
		g_followX = false;
		RunW6Stop("w6nomove: a teleport that does nothing: the run goes on to its end");
		Check(started && Logged("W6 K3 FAIL: 0 sites discovered with 12 teleports") && Logged("W6 K4 precise pass") && Logged("W6 K10 pass") && Logged("W6 done pass=16 fail=1 skip=6"),
			"w6nomove: only K3 fails, the ledger is told of a site by hand");
	}
	// The examined site is removed on leaving, but not by R2: that proves nothing for R2, and another one is taken.
	void ScenarioW6Other()
	{
		const bool started = StartW6(kW6Ini);
		g_w6ByCount = true;
		const bool done = PassesUntil("W6 done pass=", 45 * 60000);
		W6Lines();
		Check(started && done && Logged("K4 vanilla keeps ") && Logged("K4 observe leaving route=R1 calls=1 yes=1") && Logged("W6 K4 R2 pass") && Logged("kept=1 refused R2=1 R4=1 removed=0") &&
		          Logged("W6 done pass=17 fail=0 skip=6"),
			"w6other: a removal by another route does not count for R2: a site R2 removed is examined instead, found again by its place, and kept");
	}
	// The time limit, in the middle of a wait.
	void ScenarioW6Time()
	{
		const bool started = StartW6(std::string(kW6Ini) + "iMaxMinutes=3\r\n");
		RunW6Stop("w6time: after iMaxMinutes the run ends in the middle of what it does");
		Check(started && Logged("W6 the time is over") && Logged("W6 stopped during: "), "w6time: and says so");
	}
	void ScenarioW6Off()
	{
		const bool started = StartW6("[W6]\r\nsPrefix=ls_w6_\r\n");
		Passes(120000);
		Check(started && g_consoleLines.empty() && !Logged("W6 "), "w6off: without bEnabled=1 nothing of it runs");
	}
	void ScenarioW6Refused()
	{
		const bool started = StartW6(ShortRun(kSpotA) + kW6Ini);
		Passes(5000);
		Check(started && Logged("W6 off: ") && !Logged("W6 on: "), "w6refused: with the density run on as well it stays off");
	}
	void ScenarioW6Prefix()
	{
		const bool started = StartW6(std::string(kW6Ini) + "sPrefix=a b\r\n");
		Passes(60000);
		Check(started && Logged("W6 off: ") && g_consoleLines.empty(), "w6prefix: a prefix that is too short or not safe in a console line: off");
	}
}
