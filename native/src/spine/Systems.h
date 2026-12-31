#pragma once
#include "Density.h"
#include "Factions.h"
#include "FormDisk.h"
#include "Game.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// The planets, moons and star systems of the loaded game (Docs/PLAN-STARTER.md 7.2), asked of the engine once and again after
// a game reset. Form ids and numbers only, no pointer. Systems.cpp fills them; the engine is reached through the pointers of
// Engine only, so HostTest runs it on stand-ins.
namespace ls::spine
{
	struct Engine
	{
		save::FormEngine         forms;
		game::WalkFormsFn        walkForms = nullptr;
		game::BodyOfBodyFn       star = nullptr, parent = nullptr;
		game::SurfaceOfBodyFn    surface = nullptr;
		game::BodyKeywordsFn     keywords = nullptr;
		game::ReleaseComponentFn release = nullptr;
		game::ComponentStoreFn   store = nullptr;
		game::DayLengthFn        dayLength = nullptr;
		game::DistanceFn         distance = nullptr;
		game::PlanetFormFn       planetForm = nullptr;
		// Null or pointing to null while the game resets: read again at every use.
		void* const* galaxy = nullptr;
		void* const* planetState = nullptr;
		void* const* calendar = nullptr;
		std::uint32_t band = 0;  // local id of the global LS_PresenceBand in our file, 0 = none
	};

	struct FormKey  // a form by its plugin's file name (an index into Tables::plugins) and the id inside it
	{
		std::uint16_t plugin = 0;
		std::uint32_t local = 0;
	};
	struct Body
	{
		std::uint32_t form = 0;  // also the engine's body id
		FormKey       key;
		std::uint32_t star = 0, parent = 0;  // body ids; parent 0 = a planet, else the moon's planet
		std::uint32_t system = 0;            // index into Tables::systems
		float         dayHours = 0;          // at most 72
		bool          noHumans = false;      // carries LocTypeNoHumanPresence itself
		presence::Nature nature;             // its traits and habitability, by its keywords
		bool          closed = false;        // no human sites until its record says "opened": the mark, or as its row says
	};
	struct System
	{
		std::uint32_t location = 0;  // form id
		FormKey       key;
		std::uint32_t star = 0;
		std::uint16_t owner = 0;     // faction id of its keyword
		bool          settled = false;   // carries LocTypeSettledSystem
		bool          noHumans = false;  // carries LocTypeNoHumanPresence
		std::uint32_t body = 0;      // one of its bodies, for distances
		std::vector<std::uint32_t> lanes;  // neighbours, indices
	};
	// The level of a world that nothing has moved yet (marth, 2026-12-30; Docs/PLAN-ALPHA.md 2.4): settled where the game says so, sparse
	// everywhere else, also where it says neither. A system closed to people (Kryx, Kavnyk) carries both marks: sparse.
	inline Level StartLevel(const System& system) { return system.settled && !system.noHumans ? kLevel_Settled : kLevel_Sparse; }

	struct Mission  // a row of mission_bodies.toml with quests, all of them in this game
	{
		std::uint32_t row = 0;  // of kMissions
		std::uint32_t body = 0;  // index into Tables::bodies
		std::uint32_t quests[2] = {};  // form ids; 0 = none
	};
	struct Tables
	{
		std::vector<std::string> plugins;
		std::vector<Body>        bodies;   // by form id
		std::vector<System>      systems;  // by location form id
		std::vector<Mission>     missions;
		std::uint32_t            factionForms[kFactionLimit] = {};  // form ids; 0 = the row is inactive

		static constexpr std::size_t kNone = static_cast<std::size_t>(-1);
		std::size_t BodyAt(std::uint32_t form) const;  // index or kNone
	};

	// The frame job, no lock of ours held. Logs what it found.
	void Build(const Engine& engine, Tables& tables);

	// Lanes: each system with its four nearest, both ways; then the shortest link between parts, until all hang together
	// (Docs/PRESENCE-TIMESCALE.md 6). `distance(a, b)` in light-years; a value that is no distance links nothing.
	inline constexpr std::size_t kNearest = 4;
	std::vector<std::vector<std::uint32_t>> Lanes(std::size_t count, const std::vector<double>& distance);
}
