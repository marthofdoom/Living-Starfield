#include "Systems.h"

#include "Clock.h"
#include "Log.h"
#include "SpineTables.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace ls::spine
{
	namespace
	{
		using game::At;

		// Keywords of Starfield.esm, load index 0.
		constexpr std::uint32_t kKeyword_StarSystem = 0x00149F;     // LocTypeStarSystem
		constexpr std::uint32_t kKeyword_SettledSystem = 0x061990;  // LocTypeSettledSystem
		constexpr std::uint32_t kKeyword_Test = 0x2235B6;           // LocTypeTest
		constexpr std::uint32_t kEarth = 0x05DEB5, kMars = 0x03F59A;
		constexpr int           kClimb = 8;
		constexpr double        kNoDistance = 1e300;  // the engine answers with the largest double

		// A visitor of 0x593280: the engine calls its third function for each form, with the form array's lock held: 0 stops.
		class Forms
		{
		public:
			virtual void          Unused0() {}
			virtual std::uint32_t Unused1(void*) { return 1; }
			virtual std::uint32_t Visit(void* form)
			{
				list.push_back(form);
				return 1;
			}
			std::vector<void*> list;
		};

		template <class Each>
		void Keywords(const void* object, std::size_t count, std::size_t pointers, Each&& each)
		{
			const auto* const   list = At<const void* const*>(object, pointers);
			const std::uint32_t n = list ? At<std::uint32_t>(object, count) : 0;
			for (std::uint32_t i = 0; i < n; ++i) {
				if (list[i]) {
					each(At<std::uint32_t>(list[i], game::kForm_Id));
				}
			}
		}
		bool LocationHas(const void* location, std::uint32_t keyword)
		{
			bool has = false;
			Keywords(location, game::kLocation_KeywordCount, game::kLocation_Keywords, [&](std::uint32_t id) { has |= id == keyword; });
			return has;
		}

		std::vector<std::uint32_t> KeywordsOf(const Engine& engine, void* planet)  // form ids
		{
			void* pair[2] = {};
			engine.keywords(planet, pair);
			std::vector<std::uint32_t> ids;
			if (pair[0]) {
				Keywords(pair[0], game::kComponent_KeywordCount, game::kComponent_Keywords, [&](std::uint32_t id) { ids.push_back(id); });
			}
			engine.release(&pair[1]);
			return ids;
		}

		float DayOf(const Engine& engine, void* planet)
		{
			const void* const stores = engine.store();
			void* const       store = stores ? At<void*>(stores, game::kStores_Orbits) : nullptr;
			float             answer = 0;  // stays 0 without an orbit record
			void* const       arguments[2] = { planet, &answer };
			if (store) {
				engine.dayLength(store, arguments);
			}
			return DayHours(answer);
		}

		// False: no loaded plugin owns the id.
		bool KeyOf(const Engine& engine, std::uint32_t id, std::map<std::string, std::uint16_t>& index, Tables& tables, FormKey& key)
		{
			const char* const plugin = save::OwnerOf(engine.forms, id, key.local);
			if (!plugin) {
				return false;
			}
			const auto [at, added] = index.try_emplace(plugin, static_cast<std::uint16_t>(tables.plugins.size()));
			if (added) {
				tables.plugins.emplace_back(plugin);
			}
			key.plugin = at->second;
			return true;
		}

		System SystemOf(void* location)
		{
			System s;
			s.location = At<std::uint32_t>(location, game::kForm_Id);
			s.settled = LocationHas(location, kKeyword_SettledSystem);
			s.noHumans = LocationHas(location, presence::kKeyword_NoHumans);
			for (const FactionRow& f : kFactions) {
				if (f.systemOwner && s.owner == kFaction_Nobody && LocationHas(location, f.systemOwner)) {
					s.owner = f.id;
				}
			}
			return s;
		}

		void Resolve(const Engine& engine, Tables& tables, std::uint32_t& active, std::uint32_t& closed)
		{
			std::uint32_t     id = 0;
			void*             form = nullptr;
			std::vector<bool> listed(tables.bodies.size(), false);
			for (std::uint32_t i = 0; i < std::size(kMissions); ++i) {
				const MissionRow& row = kMissions[i];
				if (save::FromPlugin(engine.forms, row.body.plugin, row.body.local, id, form) == save::FormFault::NoFile) {
					continue;  // of an add-on that is not in this game
				}
				const std::size_t body = tables.BodyAt(id);
				Mission           m;
				m.row = i;
				bool there = body != Tables::kNone;
				for (std::uint32_t q = 0; q < row.questCount; ++q) {
					save::FromPlugin(engine.forms, row.quests[q].plugin, row.quests[q].local, m.quests[q], form);
					there &= form && At<std::uint8_t>(form, game::kForm_Type) == game::kType_Quest;
				}
				if (body != Tables::kNone) {
					listed[body] = true;
					tables.bodies[body].closed = there && !row.open;
				}
				if (there && row.questCount) {
					m.body = static_cast<std::uint32_t>(body);
					tables.missions.push_back(m);
				} else if (!there) {
					log::Line("LS !!!! spine: the body %s or its quest is not in this game: human sites may come there", row.name);
				}
			}
			std::uint32_t unlisted = 0;
			for (const Body& b : tables.bodies) {
				closed += b.closed;
			}
			for (std::size_t i = 0; i < tables.bodies.size(); ++i) {
				unlisted += tables.bodies[i].noHumans && !listed[i];
			}
			if (unlisted) {
				log::Line("LS spine: %u bodies carry the no-humans mark and have no row in mission_bodies.toml: they stay closed to human sites", unlisted);
			}
			active = 0;
			for (const FactionRow& f : kFactions) {
				if (f.form.local && save::FromPlugin(engine.forms, f.form.plugin, f.form.local, id, form) == save::FormFault::Ok) {
					tables.factionForms[f.id] = id;
					++active;
				}
			}
		}
	}

	std::size_t Tables::BodyAt(std::uint32_t form) const
	{
		const auto at = std::lower_bound(bodies.begin(), bodies.end(), form, [](const Body& b, std::uint32_t f) { return b.form < f; });
		return at != bodies.end() && at->form == form ? static_cast<std::size_t>(at - bodies.begin()) : kNone;
	}

	std::vector<std::vector<std::uint32_t>> Lanes(std::size_t count, const std::vector<double>& distance)
	{
		std::vector<std::vector<std::uint32_t>> lanes(count);
		const auto of = [&](std::size_t a, std::size_t b) { return distance[a * count + b]; };
		const auto link = [&](std::size_t a, std::size_t b) {
			if (std::find(lanes[a].begin(), lanes[a].end(), b) == lanes[a].end()) {
				lanes[a].push_back(static_cast<std::uint32_t>(b));
				lanes[b].push_back(static_cast<std::uint32_t>(a));
			}
		};
		for (std::size_t a = 0; a < count; ++a) {
			std::vector<std::size_t> near;
			for (std::size_t b = 0; b < count; ++b) {
				if (b != a && of(a, b) < kNoDistance) {
					near.push_back(b);
				}
			}
			std::stable_sort(near.begin(), near.end(), [&](std::size_t x, std::size_t y) { return of(a, x) < of(a, y); });
			for (std::size_t i = 0; i < near.size() && i < kNearest; ++i) {
				link(a, near[i]);
			}
		}
		for (;;) {
			std::vector<bool>        in(count, false);
			std::vector<std::size_t> open;
			if (count) {
				in[0] = true;
				open.push_back(0);
			}
			while (!open.empty()) {
				const std::size_t a = open.back();
				open.pop_back();
				for (const std::uint32_t b : lanes[a]) {
					if (!in[b]) {
						in[b] = true;
						open.push_back(b);
					}
				}
			}
			std::size_t from = count, to = count;
			for (std::size_t a = 0; a < count; ++a) {
				for (std::size_t b = 0; b < count; ++b) {
					if (in[a] && !in[b] && of(a, b) < (from == count ? kNoDistance : of(from, to))) {
						from = a;
						to = b;
					}
				}
			}
			if (from == count) {
				break;
			}
			link(from, to);
		}
		for (std::vector<std::uint32_t>& l : lanes) {
			std::sort(l.begin(), l.end());
		}
		return lanes;
	}

	void Build(const Engine& engine, Tables& tables)
	{
		tables = Tables{};
		Forms planets;
		engine.walkForms(engine.forms.dataHandler, game::kType_Planet, &planets);

		std::map<std::string, std::uint16_t>   plugins;
		std::map<std::uint32_t, void*>         locations;  // of the systems, by form id
		std::uint32_t noStar = 0, noLocation = 0, noSystem = 0, moons = 0, noHumans = 0;
		std::vector<std::pair<Body, std::uint32_t>> found;
		for (void* const planet : planets.list) {
			Body b;
			b.form = At<std::uint32_t>(planet, game::kForm_Id);
			if (At<std::uint32_t>(planet, game::kPlanet_Body) != b.form) {
				continue;  // the engine's own copy of a planet
			}
			engine.star(&b.star, b.form);
			if (!b.star) {
				++noStar;
				continue;
			}
			engine.parent(&b.parent, b.form);
			b.parent = b.parent == b.star ? 0 : b.parent;
			void* location = engine.surface(b.form);
			if (!location) {
				++noLocation;
				continue;
			}
			for (int step = 0; location && step < kClimb && !LocationHas(location, kKeyword_StarSystem); ++step) {
				location = At<void*>(location, game::kLocation_Parent);
			}
			const std::uint32_t system = location ? At<std::uint32_t>(location, game::kForm_Id) : 0;
			if (!location || !LocationHas(location, kKeyword_StarSystem) || LocationHas(location, kKeyword_Test) || !KeyOf(engine, b.form, plugins, tables, b.key)) {
				++noSystem;
				continue;
			}
			const std::vector<std::uint32_t> keywords = KeywordsOf(engine, planet);
			b.noHumans = b.closed = std::find(keywords.begin(), keywords.end(), presence::kKeyword_NoHumans) != keywords.end();
			b.nature = presence::NatureOf(keywords);
			b.dayHours = DayOf(engine, planet);
			moons += b.parent != 0;
			noHumans += b.noHumans;
			locations.emplace(system, location);
			found.emplace_back(b, system);
		}
		std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first.form < b.first.form; });
		for (const auto& [id, location] : locations) {
			System s = SystemOf(location);
			KeyOf(engine, id, plugins, tables, s.key);
			tables.systems.push_back(std::move(s));
		}
		for (auto& [body, location] : found) {
			body.system = static_cast<std::uint32_t>(std::distance(locations.begin(), locations.find(location)));
			System& s = tables.systems[body.system];
			if (!s.body) {
				s.body = body.form;
				s.star = body.star;
			}
			tables.bodies.push_back(body);
		}

		const std::size_t   count = tables.systems.size();
		std::vector<double> distance(count * count, 0);
		for (std::size_t a = 0; a < count; ++a) {
			for (std::size_t b = a + 1; b < count; ++b) {
				distance[a * count + b] = distance[b * count + a] = engine.distance(tables.systems[a].body, tables.systems[b].body, 2);
			}
		}
		auto        lanes = Lanes(count, distance);
		std::size_t links = 0;
		for (std::size_t i = 0; i < count; ++i) {
			links += lanes[i].size();
			tables.systems[i].lanes = std::move(lanes[i]);
		}
		std::uint32_t factions = 0, closed = 0;
		if (count) {
			Resolve(engine, tables, factions, closed);
		}
		log::Line("LS spine bodies=%zu systems=%zu moons=%u no_humans=%u closed=%u lanes=%zu missions=%zu factions=%u; left out: no star %u, no location %u, no system %u", tables.bodies.size(),
			count, moons, noHumans, closed, links / 2, tables.missions.size(), factions, noStar, noLocation, noSystem);
		if (tables.BodyAt(kEarth) != Tables::kNone && tables.BodyAt(kMars) != Tables::kNone) {
			const double apart = engine.distance(kEarth, kMars, 1);
			const bool   good = apart >= 78000 && apart <= 78700;
			log::Line("LS %sspine: Earth to Mars %.0f%s", good ? "" : "!!!! ", apart, good ? "" : ", expected 78,000 to 78,700: a plugin moved them, or the distance function changed");
		}
	}
}
