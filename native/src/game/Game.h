#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

// Minimal declarations of the game objects this plugin touches (Docs/PLAN-DENSITY-CHANCES.md 9). Every offset was read
// in Starfield.exe 1.16.244.0. No engine headers are used.
namespace ls::game
{
	template <class T>
	inline T At(const void* base, std::size_t offset)
	{
		T value;
		std::memcpy(&value, static_cast<const std::uint8_t*>(base) + offset, sizeof(T));
		return value;
	}

	// One aligned 4-byte load or store, as the engine's own readers do (a reader sees the old or the new value).
	inline std::uint32_t Load32(const void* p) { return *static_cast<const volatile std::uint32_t*>(p); }
	inline void          Store32(void* p, std::uint32_t v) { *static_cast<volatile std::uint32_t*>(p) = v; }
	inline float LoadF(const void* p)
	{
		const std::uint32_t bits = Load32(p);
		float               f;
		std::memcpy(&f, &bits, sizeof(f));
		return f;
	}
	inline void StoreF(void* p, float f)
	{
		std::uint32_t bits;
		std::memcpy(&bits, &f, sizeof(bits));
		Store32(p, bits);
	}

	// TESForm
	inline constexpr std::size_t   kForm_Flags = 0x20;  // u32; bit 6 (0x40) = constant global
	inline constexpr std::size_t   kForm_Id = 0x28;     // u32
	inline constexpr std::size_t   kForm_Type = 0x2E;   // u8
	inline constexpr std::uint32_t kFlag_Constant = 0x40;

	// TESGlobal (type 0x0A): value f32 +0x48
	inline constexpr std::uint8_t kType_Global = 0x0A;
	inline constexpr std::size_t  kGlobal_Value = 0x48;

	// BGSGameplayOption (type 0xD8): kind i8 +0x7C (0 yes/no, 1 numeric, -1 invalid); numeric current value f32 +0x74
	inline constexpr std::uint8_t kType_GameplayOption = 0xD8;
	inline constexpr std::size_t  kOption_Kind = 0x7C;
	inline constexpr std::size_t  kOption_Value = 0x74;
	inline constexpr std::int8_t  kOptionKind_Numeric = 1;
	inline constexpr std::int8_t  kOptionKind_YesNo = 0;
	inline constexpr std::size_t  kOption_Yes = 0x68;  // u8: the value of a yes/no option (0x3AD78F, 0x3ADD33, 0x3ADD85)

	// TESFile: compile index u8 +0x218, 0xFF = not loaded (Game.IsPluginInstalled; marth Loot Fix Game.h)
	inline constexpr std::size_t  kFile_CompileIndex = 0x218;
	inline constexpr std::uint8_t kNotLoaded = 0xFF;
	inline constexpr std::size_t  kFile_Name = 0x38;    // char[], as LookupFileByName compares it (0x59846D)
	inline constexpr std::size_t  kFile_Flags = 0x1B8;  // u32: 0x100 small, 0x400 medium (0x5B78CF)

	// Main object [0x5E71710]: +0x2E the reset that is asked for or running, 0 = none (0x189603D; cleared at the end, 0x1897E12).
	// From 0x80 on it is a full one: the forms are released, all plugins loaded again. It is there during an inline reset too (0x85,
	// 0x86: inside the dispatcher 0x1896020, on the worker the main loop waits for), where the function behind ResetRunningFn says no.
	inline constexpr std::size_t kMain_ResetRequest = 0x2E;  // u8
	inline std::uint8_t ResetRequest(const std::uint8_t* const volatile* mainObject)
	{
		const std::uint8_t* const main = *mainObject;
		return main ? *static_cast<const volatile std::uint8_t*>(main + kMain_ResetRequest) : 0;
	}

	// Data handler [0x5FD9B28]: the loaded files by kind, what FileOfId takes (0x4997E9)
	inline constexpr std::size_t kData_FilesByKind = 0x1580;

	// Calendar [0x5FDCDF8], null while the game resets: +0x30 the global GameDaysPassed (0x182BD55)
	inline constexpr std::size_t kCalendar_DaysPassed = 0x30;
	inline constexpr std::size_t kCalendar_TimeScale = 0x38;  // the global TimeScale (0x18778F2)

	// The player [0x5F43230]: a travel request is waiting (0x1A20427)
	inline constexpr std::size_t kPlayer_TravelPending = 0xA9D;  // u8
	// a trip to a place, as 0x1A28CD0 hands it in: 1 when the player asked for it (map, scanner, console), 0 for a script (0x200880E)
	inline constexpr std::size_t kRequest_ByPlayer = 0x89;  // u8
	// and whether the player flies a ship (0x21159C4)
	inline constexpr std::size_t   kPlayer_Flags = 0x37C;  // u32
	inline constexpr std::uint32_t kPlayer_Pilots = 0x10;
	// The save/load manager's request word (frame/LoadWatch.h): a save is asked for, 1 an autosave (0x1A23CB0), 2 a script's save
	inline constexpr std::uint32_t kSaveLoad_SaveBits = 0x3;

	// Site record of the site manager: longitude and latitude f64 +0x00, +0x08 (radians), the instance worldspace +0x10
	inline constexpr std::size_t kSite_Position = 0x0;
	inline constexpr std::size_t kSite_Form = 0x10;
	inline constexpr std::size_t kSite_Requester = 0x20;  // form* or null: a quest asked for the site
	inline constexpr std::size_t kSite_Scanned = 0x30;    // u8: something in the site was scanned; CreateSite sets it too for some requests (0x18ABB8B: its argument 8 is 1, argument 6 is not 1): for the log only

	// Site manager [0x61E1D80] and its containers (the engine's own walk: 0x18B0DC0, 0x18BAA00)
	inline constexpr std::size_t   kManager_Lock = 0x300;
	inline constexpr std::size_t   kManager_Bodies = 0x378;        // entries
	inline constexpr std::size_t   kManager_BodyCapacity = 0x380;  // u64
	inline constexpr std::size_t   kTiles_Entries = 0x20;
	inline constexpr std::size_t   kTiles_Capacity = 0x28;         // u64
	inline constexpr std::size_t   kHash_Stride = 0x20;            // of both tables: key u32 +0, value pointer +8, next u32 +0x18
	inline constexpr std::size_t   kHash_Value = 0x8;
	inline constexpr std::size_t   kHash_Next = 0x18;
	inline constexpr std::uint32_t kHash_Empty = 0xFFFFFFFF;
	inline constexpr std::size_t   kTile_Count = 0x0;              // u32
	inline constexpr std::size_t   kTile_Records = 0x8;            // one pointer each

	// Worldspace (type 0x56), PlanetData (type 0xBA)
	inline constexpr std::uint8_t kType_Worldspace = 0x56;
	inline constexpr std::uint8_t kType_Planet = 0xBA;
	inline constexpr std::size_t  kWorld_Location = 0x2B0;

	// A location's reference entry: type form +0, reference form id u32 +8
	inline constexpr std::size_t kEntry_Type = 0x0;
	inline constexpr std::size_t kEntry_Reference = 0x8;

	// Reference and cell. The types of a reference: REFR, ACHR and the placed projectiles, PMIS to PHZD (the engine's table
	// 0x58CEB00; its own marker look-up asks for 0x4A, 0x17DEBEC)
	inline constexpr std::uint8_t  kType_FirstReference = 0x4A;
	inline constexpr std::uint8_t  kType_LastReference = 0x55;
	inline constexpr std::size_t   kRef_Cell = 0xB0;
	inline constexpr std::size_t   kRef_Extra = 0xC8;
	inline constexpr std::size_t   kCell_Kind = 0x48;           // u8: bit 0 interior
	inline constexpr std::size_t   kCell_Exterior = 0x58;       // cell coordinates i32 x, y
	inline constexpr std::size_t   kCell_Worldspace = 0x110;
	inline constexpr std::uint32_t kCell_Unplaced = 0x2400;     // form flags 0x400 (a worldspace's persistent cell), 0x2000: no cell of the grid

	// Map marker data (0x50A840)
	inline constexpr std::size_t   kMarker_Flags = 0x18;  // u32
	inline constexpr std::size_t   kMarker_Type = 0x20;   // u16
	inline constexpr std::size_t   kMarker_Category = 0x22;  // u16
	inline constexpr std::uint32_t kMarkerFlag_Visible = 0x1;
	inline constexpr std::uint32_t kMarkerFlag_Travel = 0x2;
	inline constexpr std::uint32_t kMarkerFlag_StarMap = 0x10;  // with bit 0, and without bit 2: 0x16841A4
	inline constexpr std::uint32_t kMarkerFlag_Discovered = 0x20;
	inline constexpr std::uint32_t kRef_NotThere = 0x820;  // of the form flags: deleted 0x20, disabled 0x800; the engine's own test (0x18BBC8B)

	// ObjectScannedEvent: the reference +0, u8 kind +0x12, 6 = map marker. MapMarkerDiscoveredEvent: the reference +0
	inline constexpr std::size_t  kScanned_Kind = 0x12;
	inline constexpr std::uint8_t kScannedKind_Marker = 6;

	// What 0x1306E80 answers: 0 nothing to scan, 1 not scanned, 2 scanned. It reads the planet state without a test for null, and
	// for a reference of another planet it may read that planet's biome map from disk (0x7BCD0F)
	inline constexpr std::uint8_t kScanState_Scanned = 2;

	// Planet state [0x5FD9C30]: the body whose surface is loaded
	inline constexpr std::size_t kPlanetState_Body = 0x80;  // u32
	inline constexpr std::size_t kPlanetState_Place = 0xB0;  // 2 x f64: the place on it, set together with the body (0x78B532)
	// and its write lock: the thread id of the writer and the lock word (0x78B077, 0x22CC3E0)
	inline constexpr std::size_t kPlanetState_LockOwner = 0x24;  // u32
	inline constexpr std::size_t kPlanetState_LockWord = 0x28;   // u32

	// Forms of the world state (Docs/PLAN-STARTER.md 7.2, 7.7). PlanetData: its body id +0x54 is its form id, except in the
	// engine's run-time copies. Location: a keyword list like that of the keyword component at +0x48, its parent at +0xC0.
	inline constexpr std::uint8_t kType_Location = 0x75;
	inline constexpr std::uint8_t kType_Quest = 0x5B;
	inline constexpr std::size_t  kPlanet_Body = 0x54;            // u32
	inline constexpr std::size_t  kLocation_KeywordCount = 0x68;  // u32
	inline constexpr std::size_t  kLocation_Keywords = 0x70;      // one form* each
	inline constexpr std::size_t  kLocation_Parent = 0xC0;
	inline constexpr std::size_t  kComponent_KeywordCount = 0x20;  // u32, what 0x48EC60 gives
	inline constexpr std::size_t  kComponent_Keywords = 0x28;
	inline constexpr std::size_t  kQuest_Flags = 0x114;            // u32: bit 1 completed, bit 6 failed (then bit 1 is set too)
	inline constexpr std::size_t  kStores_Orbits = 0x8B0;          // in what 0x23FF640 returns: the first argument of 0x1F1AE90

	// Setting object (SettingT<GameSettingCollection>): vtable +0, value +8 (u32 or f32), default +0x10, name +0x18
	inline constexpr std::size_t kSetting_Vtable = 0x0;
	inline constexpr std::size_t kSetting_Value = 0x8;
	inline constexpr std::size_t kSetting_Name = 0x18;

	// Save/load manager [0x5E6D6E8]: request word +0x50, last start +0x950 (frame/LoadWatch.h)

	// Engine functions the release calls. Beside them: the player message (core/Notice.h), the originals of the seats, the
	// two event sources and the function that adds a sink (sites/SiteSeats.cpp).
	using LookupFormFn = void* (*)(std::uint32_t id);                     // 0x5DE3B0, id 47401
	using LookupFileFn = void* (*)(void* dataHandler, const char* name);  // 0x598430, id 46372
	using FileOfIdFn = void* (*)(void* filesByKind, std::uint32_t id);    // 0x5B62A0, id 1015183
	using LocalToRuntimeFn = void (*)(void* file, std::uint32_t* id);     // 0x5B78C0, id 1015184
	using ResetRunningFn = bool (*)();                                    // 0x187FDD0, id 99355
	using ManagerLockFn = void (*)(void* lock);                           // 0x22C8D10 id 123819, 0x2B6720 id 35640
	using OverlayAtFn = void* (*)(void* world, const void* cellCoords);   // 0xAD3520, id 62344
	using WorldOfRefFn = void* (*)(void* reference);                      // 0x565C60, id 45851
	using PlanetFormFn = void* (*)(std::uint32_t body);                   // 0x7791D0, id 51562
	using MarkerDataFn = void* (*)(void* extraList);                      // 0x50A840, id 44761
	// Behind Papyrus natives: (vm, stack, reference, ...). The first two are used only to report a reference that is no marker.
	using MarkerFlagFn = void (*)(void* vm, std::uint32_t stack, void* reference, bool on);  // SetMarkerVisibleOnStarMap 0x2080560 id 118459, EnableFastTravel 0x206C400 id 118275
	using DiscoverFn = void (*)(void* vm, std::uint32_t stack, void* reference);  // SetMarkerDiscovered 0x2080440, id 118457
	using WalkLocationFn = std::uint32_t (*)(void* location, void* visitor);  // 0xAC18B0, id 62144
	using ScanStateFn = std::uint8_t (*)(void* reference);                // 0x1306E80, id 83007
	using CanRemoveFn = bool (*)(void* instance);                         // 0x1328C90, id 83309
	using WalkFormsFn = std::uint32_t (*)(void* dataHandler, std::uint8_t type, void* visitor);  // 0x593280, id 46349
	using BodyOfBodyFn = std::uint32_t* (*)(std::uint32_t* out, std::uint32_t body);  // star 0x231F9B0 id 124608, parent 0x2332710 id 124765
	using SurfaceOfBodyFn = void* (*)(std::uint32_t body);                // 0x786690, id 51710
	using BodyKeywordsFn = void* (*)(void* planet, void** pair);          // 0x48EC60, id 43026: the component or null, its owner
	using ReleaseComponentFn = void (*)(void** owner);                    // 0x34ABA0, id 37938
	using ComponentStoreFn = void* (*)();                                 // 0x23FF640, id 126578
	using DayLengthFn = void (*)(void* store, void* const* planetAndOut);  // 0x1F1AE90, id 114911
	using DistanceFn = double (*)(std::uint32_t a, std::uint32_t b, std::uint32_t unit);  // 0x911190, id 56998
	using CurrentBodyFn = std::uint32_t* (*)(std::uint32_t* out);         // 0x17E2710, id 97914: where the player is, in orbit too; 0 = nowhere
	using ShipOfFn = void* (*)(void* player, bool any);                   // 0x2116840, id 119881: the ship or station it is in, or null; not counted
	using InSpaceFn = bool (*)(void* reference, bool any);                // 0xB58D50, id 63482
	using OfShipFn = bool (*)(void* ship);                                // in a grav jump 0x211A7B0 id 119914, docked 0x2139810 id 120230
	using AdvanceClockFn = void (*)(void* calendar, float realSeconds);   // 0x18778E0, id 99158
}
