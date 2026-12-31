#pragma once
#include <cstddef>
#include <cstdint>

// Made by native/data/tables.py from presence.toml, site_leaves.toml and esm/ids.toml: change those, not this.
// Form ids are Starfield.esm's (load index 0) or local ids of our file.
namespace ls::presence
{
	inline constexpr std::uint32_t kSettledLowSites = 34, kFloorSites = 18, kTestedMaxSites = 40;

	enum Kind : std::uint8_t  // of a branch: what the patterns set its quota by
	{
		kKind_Trait,
		kKind_Caves,
		kKind_Natural,
		kKind_OverlayA,
		kKind_OverlayB,  // traits to here: the firm part
		kKind_Biomes,
		kKind_Dungeons,
		kKind_Human,     // the game's own human places
		kKind_Sites,     // ours: work places
		kKind_Settlers,  // ours
	};
	enum Habitability : std::uint8_t
	{
		kHabit_Low,
		kHabit_Medium,
		kHabit_High,
		kHabitCount
	};
	struct Branch
	{
		std::uint32_t form;     // of Starfield.esm; of our file where `ours`
		bool          ours;
		Kind          kind;
		std::uint8_t  vanilla;  // its quota in the plugin file
		std::uint32_t trait;    // kKind_Trait: the keyword of the trait
	};
	struct Pattern  // the three steps of a kind of world
	{
		std::uint8_t total[3], firm[3], perTrait[3], biomes[3], dungeons[3], human[3], sites[3];
		bool         traitsOnTop;  // of `total` and `firm`; else the traits are a part of both
	};
	struct Record  // whose conditions are edited
	{
		std::uint32_t form;
		bool          ours, node;  // of our file; a branch node, else a condition form
	};
	struct ClosedSystem
	{
		const char*   name;
		std::uint32_t keyword;
	};
	struct SiteBranch  // of our file, with its content nodes at firstLeaf, firstLeaf + 1, ...
	{
		std::uint32_t form, gate, firstLeaf, leaves;
	};

	inline constexpr Branch kBranches[] = {
		{ 0x380F28, false, kKind_Caves, 4, 0 },
		{ 0x06191F, false, kKind_Natural, 2, 0 },
		{ 0x20583C, false, kKind_OverlayA, 4, 0 },
		{ 0x2C40FA, false, kKind_OverlayB, 4, 0 },
		{ 0x163FD9, false, kKind_Biomes, 3, 0 },
		{ 0x061914, false, kKind_Dungeons, 1, 0 },
		{ 0x23408A, false, kKind_Human, 4, 0 },
		{ 0x111EE8, false, kKind_Trait, 6, 0x111F62 },
		{ 0x14EBA1, false, kKind_Trait, 6, 0x225596 },
		{ 0x21B188, false, kKind_Trait, 6, 0x221980 },
		{ 0x21B189, false, kKind_Trait, 6, 0x225584 },
		{ 0x21B18A, false, kKind_Trait, 6, 0x225585 },
		{ 0x21B18B, false, kKind_Trait, 6, 0x225586 },
		{ 0x21B18C, false, kKind_Trait, 6, 0x225587 },
		{ 0x21B18D, false, kKind_Trait, 6, 0x225588 },
		{ 0x21B18E, false, kKind_Trait, 6, 0x225589 },
		{ 0x21B18F, false, kKind_Trait, 6, 0x22558A },
		{ 0x21B190, false, kKind_Trait, 6, 0x22558B },
		{ 0x21B191, false, kKind_Trait, 6, 0x22558C },
		{ 0x21B192, false, kKind_Trait, 6, 0x22558D },
		{ 0x21B193, false, kKind_Trait, 6, 0x22558E },
		{ 0x21B194, false, kKind_Trait, 6, 0x22558F },
		{ 0x21B195, false, kKind_Trait, 6, 0x225590 },
		{ 0x21B196, false, kKind_Trait, 6, 0x225591 },
		{ 0x21B197, false, kKind_Trait, 6, 0x225592 },
		{ 0x21B198, false, kKind_Trait, 6, 0x225593 },
		{ 0x21B199, false, kKind_Trait, 6, 0x225594 },
		{ 0x21B19B, false, kKind_Trait, 6, 0x225595 },
		{ 0x21B19C, false, kKind_Trait, 6, 0x225597 },
		{ 0x23C68F, false, kKind_Trait, 6, 0x246C66 },
		{ 0x23C690, false, kKind_Trait, 6, 0x29081A },
		{ 0x23C691, false, kKind_Trait, 6, 0x290819 },
		{ 0x23C692, false, kKind_Trait, 6, 0x29081B },
		{ 0x23C693, false, kKind_Trait, 6, 0x29081C },
		{ 0x005000, true, kKind_Sites, 1, 0 },
		{ 0x005001, true, kKind_Settlers, 1, 0 },
	};
	inline constexpr std::size_t kBranchCount = sizeof(kBranches) / sizeof(kBranches[0]);
	inline constexpr std::size_t kBranch_Sites = 34, kBranch_Settlers = 35;

	// Steps 1 to 3 on sparse worlds, 4 to 6 on settled ones. kSettled by habitability.
	inline constexpr Pattern kSparse = { { 23, 25, 29 }, { 18, 20, 22 }, { 3, 3, 4 }, { 2, 2, 3 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 2 }, true };
	inline constexpr Pattern kSettledClosed = { { 34, 37, 40 }, { 26, 26, 26 }, { 6, 6, 6 }, { 3, 3, 3 }, { 1, 2, 3 }, { 3, 5, 7 }, { 1, 1, 1 }, false };
	inline constexpr Pattern kSettled[kHabitCount] = {
		{ { 34, 37, 40 }, { 18, 18, 18 }, { 6, 6, 6 }, { 3, 3, 3 }, { 1, 2, 3 }, { 2, 3, 3 }, { 9, 10, 12 }, true },  // low
		{ { 34, 37, 40 }, { 18, 18, 18 }, { 6, 6, 6 }, { 3, 3, 3 }, { 2, 3, 4 }, { 2, 2, 2 }, { 6, 8, 10 }, true },  // medium
		{ { 34, 37, 40 }, { 18, 18, 18 }, { 6, 6, 6 }, { 3, 3, 3 }, { 2, 3, 4 }, { 2, 2, 2 }, { 5, 7, 9 }, true },  // high
	};
	inline constexpr std::uint8_t kSettlers_Sparse[kHabitCount] = { 0, 1, 2 }, kSettlers_Settled[kHabitCount] = { 1, 3, 4 };
	inline constexpr std::uint8_t kContestedStep = 5, kMilitaryStep = 6;  // no slider yet

	// The scenery, one letter each: caves, natural, overlay A, overlay B. First the one, then the other over and over.
	inline constexpr char kDealFirst[] = "CANBCABCANBCAB", kDealThen[] = "CNCACNCB";

	// Keywords of a body that its habitability is read from (ClassOf).
	enum HabitatFlag : std::uint32_t
	{
		kIs_PressureExtreme = 1,
		kIs_GravityExtreme = 2,
		kIs_TemperatureExtreme = 4,
		kIs_Toxic = 8,
		kIs_NoAtmosphere = 16,
		kIs_NoWater = 32,
		kIs_NoMagnetosphere = 64,
		kIs_WeakMagnetosphere = 128,
		kIs_Oxygen = 256,
		kIs_Water = 512,
	};
	struct HabitatKeyword
	{
		std::uint32_t form;
		HabitatFlag   flag;
	};
	inline constexpr HabitatKeyword kHabitat[] = {
		{ 0x295EBE, kIs_PressureExtreme },
		{ 0x295EBA, kIs_GravityExtreme },
		{ 0x295EC8, kIs_TemperatureExtreme },
		{ 0x295EC2, kIs_TemperatureExtreme },
		{ 0x279292, kIs_Toxic },
		{ 0x279293, kIs_Toxic },
		{ 0x295EAA, kIs_NoAtmosphere },
		{ 0x295ECC, kIs_NoWater },
		{ 0x290FD1, kIs_NoMagnetosphere },
		{ 0x290FD0, kIs_WeakMagnetosphere },
		{ 0x290FCF, kIs_WeakMagnetosphere },
		{ 0x295EA4, kIs_Oxygen },
		{ 0x295EA3, kIs_Oxygen },
		{ 0x295EA2, kIs_Oxygen },
		{ 0x295ECA, kIs_Water },
		{ 0x295EC9, kIs_Water },
	};

	inline constexpr std::uint32_t kKeyword_NoHumans = 0x1EF941;  // LocTypeNoHumanPresence
	// "Not in a system with that keyword" becomes "not in a system that is closed to people".
	inline constexpr Record kSystemTests[] = {
		{ 0x1C3FB6, false, false },
		{ 0x05B14F, false, true },
		{ 0x05FF72, false, true },
		{ 0x103CA3, false, true },
		{ 0x2FA3BA, false, true },
		{ 0x2FFAD5, false, true },
		{ 0x1BEA12, false, true },
		{ 0x24F5B4, false, false },
		{ 0x19B983, false, false },
	};
	// Their test of the body is open while a landing area is made on a body whose mission is done.
	inline constexpr Record kBodyTests[] = {
		{ 0x1C3FB6, false, false },
		{ 0x05B14F, false, true },
		{ 0x05FF72, false, true },
		{ 0x103CA3, false, true },
		{ 0x005000, true, true },
		{ 0x005001, true, true },
	};
	inline constexpr std::size_t kBodyTestCount = sizeof(kBodyTests) / sizeof(kBodyTests[0]);

	// The condition form of our file (esm/ids.toml): one item per row, in this order.
	inline constexpr std::uint32_t kClosedForm = 0x000807;
	inline constexpr ClosedSystem kClosedSystems[] = {
		{ "Kryx", 0x1E79B8 },
		{ "Kavnyk", 0x11D575 },
	};
	inline constexpr std::size_t kClosedSystemCount = sizeof(kClosedSystems) / sizeof(kClosedSystems[0]);

	inline constexpr SiteBranch kSiteBranch = { 0x005000, 0x000806, 0x005100, 93 };
	inline constexpr SiteBranch kSettlerBranch = { 0x005001, 0x000808, 0x005180, 26 };

	// The empty ground around a Starborn temple: the condition form of our file, and the branch whose only condition, "farther than
	// kZoneClear from kKeyword_Zone", becomes "that form is true". Meters.
	inline constexpr std::uint32_t kClearForm = 0x000809, kClearParent = 0x05B627;
	inline constexpr std::uint32_t kKeyword_Zone = 0x1984BD, kKeyword_Temple = 0x20C59F, kKeyword_Marker = 0x111EA6;
	inline constexpr float kZoneClear = 4000, kTempleClear = 1500, kMarkerClear = 400;
	inline constexpr std::uint32_t kTempleWorlds[16] = {
		0x265AAA, 0x1730CD, 0x146C2B, 0x1730CB, 0x1730CE, 0x17147E, 0x023C8A, 0x0ED7A4,
		0x0ED7A0, 0x0ED79B, 0x0ED79F, 0x0ED7A5, 0x0ED7A1, 0x0ED7A2, 0x0ED79C, 0x0ED7A3,
	};

	// The settler layouts under the game's human branch.
	inline constexpr std::uint32_t kSettlerLeaves[] = {
		0x0D0F49, 0x175035, 0x281DFE, 0x281E15, 0x281E17, 0x281E18, 0x281E1F, 0x281E20,
		0x281E26, 0x281E2F, 0x281E30, 0x281E31, 0x281E32, 0x281E33, 0x281E36, 0x281E38,
		0x281E40, 0x281E41, 0x281E51, 0x281E5C, 0x281E62, 0x281E63, 0x281E65, 0x281E68,
		0x281E6D, 0x28E7BF,
	};
}
