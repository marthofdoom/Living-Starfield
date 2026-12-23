#pragma once
#include <cstdint>

// The rows of native/data/factions.toml and mission_bodies.toml. SpineTables.h, made from those files by data/tables.py, holds
// them; what they are for: Docs/PLAN-STARTER.md 2.3 and 7.7.
namespace ls::spine
{
	inline constexpr std::uint16_t kFactionLimit = 64;  // an id is a bit of a u64 in the save file

	struct PluginForm
	{
		const char*   plugin = "";
		std::uint32_t local = 0;  // 0 = none
	};
	struct FactionRow
	{
		std::uint16_t id;
		const char*   name;
		PluginForm    form;         // the game's own faction
		std::uint32_t systemOwner;  // a keyword of Starfield.esm on the systems it owns; 0 = none
	};
	struct MissionRow
	{
		const char*   name;
		PluginForm    body;       // its PlanetData form
		PluginForm    quests[2];  // every one of them has to be completed
		std::uint32_t questCount;  // 0: nothing opens the body
		bool          open;        // open from the start, whatever the game's mark says; no quests then
	};

	constexpr std::uint64_t FactionBit(std::uint16_t id) { return id < kFactionLimit ? std::uint64_t{ 1 } << id : 0; }
}
