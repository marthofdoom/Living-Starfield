#pragma once
#include "Factions.h"

// Made by native/data/tables.py from factions.toml and mission_bodies.toml: change those, not this.
namespace ls::spine
{
	enum FactionId : std::uint16_t
	{
		kFaction_Nobody = 0,
		kFaction_UnitedColonies = 1,
		kFaction_Freestar = 2,
		kFaction_CrimsonFleet = 3,
		kFaction_Ecliptic = 4,
		kFaction_Spacers = 5,
		kFaction_Zealots = 6,
		kFaction_HouseVaruun = 7,
		kFaction_TerranArmada = 8,
		kFaction_Neon = 9,
		kFaction_Paradiso = 10,
		kFaction_RedMile = 11,
		kFaction_Constellation = 12,
		kFaction_List = 13,
		kFaction_TradeAuthority = 14,
		kFaction_Trackers = 15,
		kFaction_Settlers = 16,
		kFaction_Player = 17,
		kFactionCount = 18,
	};
	static_assert(kFactionCount <= kFactionLimit);
	inline constexpr FactionRow kFactions[kFactionCount] = {
		{ kFaction_Nobody, "nobody", { "", 0x000000 }, 0x000000 },
		{ kFaction_UnitedColonies, "United Colonies", { "Starfield.esm", 0x05BD93 }, 0x05BD8B },
		{ kFaction_Freestar, "Freestar Collective", { "Starfield.esm", 0x0638E5 }, 0x1E79B9 },
		{ kFaction_CrimsonFleet, "Crimson Fleet", { "Starfield.esm", 0x010B30 }, 0x1E79B8 },
		{ kFaction_Ecliptic, "Ecliptic", { "Starfield.esm", 0x27028D }, 0x000000 },
		{ kFaction_Spacers, "Spacers", { "Starfield.esm", 0x27BB8C }, 0x000000 },
		{ kFaction_Zealots, "Va'ruun Zealots", { "Starfield.esm", 0x27872A }, 0x000000 },
		{ kFaction_HouseVaruun, "House Va'ruun", { "Starfield.esm", 0x2758C5 }, 0x1E79B6 },
		{ kFaction_TerranArmada, "Terran Armada", { "SFBGS050.esm", 0x00F298 }, 0x000000 },
		{ kFaction_Neon, "Neon and Ryujin security", { "Starfield.esm", 0x26FDEA }, 0x000000 },
		{ kFaction_Paradiso, "Paradiso", { "Starfield.esm", 0x26310C }, 0x000000 },
		{ kFaction_RedMile, "Red Mile", { "Starfield.esm", 0x2B209D }, 0x000000 },
		{ kFaction_Constellation, "Constellation", { "Starfield.esm", 0x0191DC }, 0x000000 },
		{ kFaction_List, "LIST", { "Starfield.esm", 0x1A2C9B }, 0x000000 },
		{ kFaction_TradeAuthority, "Trade Authority", { "Starfield.esm", 0x199907 }, 0x000000 },
		{ kFaction_Trackers, "Trackers Alliance", { "Starfield.esm", 0x0AF3CC }, 0x000000 },
		{ kFaction_Settlers, "settlers", { "Starfield.esm", 0x2C5F7E }, 0x000000 },
		{ kFaction_Player, "the player's side", { "Starfield.esm", 0x01C21C }, 0x000000 },
	};

	inline constexpr MissionRow kMissions[16] = {
		{ "Vectera", { "Starfield.esm", 0x03F59E }, { { "Starfield.esm", 0x01638D } }, 1, false },
		{ "Earth", { "Starfield.esm", 0x05DEB5 }, { { "Starfield.esm", 0x2A8001 } }, 1, false },
		{ "Tau Ceti II", { "Starfield.esm", 0x05E0A0 }, { { "Starfield.esm", 0x2B1808 } }, 1, false },
		{ "Suvorov", { "Starfield.esm", 0x05E235 }, { { "Starfield.esm", 0x24EEF8 } }, 1, false },
		{ "Freya III", { "Starfield.esm", 0x05E2DD }, { { "Starfield.esm", 0x256B02 }, { "Starfield.esm", 0x257DE1 } }, 2, false },
		{ "Kavnyk I-a", { "ShatteredSpace.esm", 0x0026BF }, {  }, 0, false },
		{ "Kavnyk I-c", { "ShatteredSpace.esm", 0x0026C0 }, {  }, 0, false },
		{ "Kavnyk II-a", { "ShatteredSpace.esm", 0x0026C1 }, {  }, 0, false },
		{ "Kavnyk II-b", { "ShatteredSpace.esm", 0x0026C2 }, {  }, 0, false },
		{ "Kavnyk II-c", { "ShatteredSpace.esm", 0x0026C3 }, {  }, 0, false },
		{ "Kavnyk II-d", { "ShatteredSpace.esm", 0x0026C4 }, {  }, 0, false },
		{ "Kavnyk II-e", { "ShatteredSpace.esm", 0x0026C5 }, {  }, 0, false },
		{ "Va'ruun'kai", { "ShatteredSpace.esm", 0x000801 }, {  }, 0, false },
		{ "Kavnyk I", { "ShatteredSpace.esm", 0x0026BC }, {  }, 0, false },
		{ "Kavnyk II", { "ShatteredSpace.esm", 0x0026BD }, {  }, 0, false },
		{ "Porrima II", { "Starfield.esm", 0x05E3E6 }, {  }, 0, false },
	};
}
