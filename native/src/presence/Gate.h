#pragma once
#include "PresenceTables.h"

#include <cstddef>
#include <cstdint>

// The conditions of the game's records in memory, and the three edits this plugin makes in them (Docs/PLAN-ALPHA.md 0.3, 2.2, 2.3, 15.2).
// Works on memory that is handed in and calls nothing of the engine: HostTest runs it on stand-ins.
namespace ls::presence
{
	// ------------------------------------------------------------------ layout, read in Starfield.exe 1.16.244.0 (HostTestPresence.cpp holds the bytes)
	// A condition: 0x40 bytes, a singly linked list
	inline constexpr std::size_t kItem_Next = 0x8;
	inline constexpr std::size_t kItem_Value = 0x10;     // f32, or a global with flag 4
	inline constexpr std::size_t kItem_Function = 0x20;  // u16
	inline constexpr std::size_t kItem_Param = 0x28;     // of a form parameter: the form
	inline constexpr std::size_t kItem_Compare = 0x38;   // u8: comparison << 5 | flags
	inline constexpr std::size_t kItem_Size = 0x40;
	inline constexpr std::uint8_t kFlags = 0x1F, kFlag_Or = 0x01;
	// The first item. The condition itself lies 8 bytes before
	inline constexpr std::size_t kNode_Conditions = 0x68;  // BGSPlanetContentManagerBranchNode
	inline constexpr std::size_t kForm_Conditions = 0x40;  // BGSConditionForm
	inline constexpr std::size_t kForm_Forced = 0x58;      // u32 of BGSConditionForm: not 0 = its answer, whatever the list says

	inline constexpr std::uint32_t kNodeVtableRva = 0x4B41200, kFormVtableRva = 0x4B6E3E8;

	enum Function : std::uint16_t
	{
		kFn_GlobalValue = 74,
		kFn_ConditionForm = 837,  // IsTrueForConditionForm
		kFn_BodyKeyword = 858,
		kFn_SystemKeyword = 860,
		kFn_LocationDistance = 861,
	};
	enum Comparison : std::uint8_t
	{
		kIs_Equal = 0,
		kIs_Greater = 2,
		kIs_AtLeast = 3,
	};
	inline constexpr std::size_t kMostItems = 64;

	// ------------------------------------------------------------------ reading
	enum class Fault : std::uint8_t
	{
		None,
		NoForm,
		Vtable,
		TooLong,  // more than kMostItems
		NoItem,   // the list has no such test
		ParamIsId,
		Shape,    // another value, comparison or flag, or a second item of the kind
		Count,
		Forced,
	};
	const char* FaultText(Fault fault);

	struct Item
	{
		std::uint16_t function;
		const void*   param;
		float         value;
		std::uint8_t  compare;  // the byte
	};
	Item ReadItem(const std::uint8_t* item);

	// The items of a record in their order; the first qword of the form is held against `vtable` first.
	Fault Items(const void* form, bool node, std::uintptr_t base, std::uint8_t* (&items)[kMostItems], std::size_t& count);

	// Is the list exactly this? (our own two branches)
	Fault ListIs(const void* form, bool node, std::uintptr_t base, const Item* want, std::size_t count);

	// Our form of the closed systems: one "the system has this keyword" per row, joined by OR, no forced answer.
	Fault CheckClosedForm(const void* form, std::uintptr_t base, const void* const (&keywords)[kClosedSystemCount]);

	// Our form of the ground clear of temples: farther than kZoneClear from `zone`, kTempleClear from `temple` and kMarkerClear from
	// `marker` (locations with that keyword), joined by AND, no forced answer.
	Fault CheckClearForm(const void* form, std::uintptr_t base, const void* zone, const void* temple, const void* marker);

	// ------------------------------------------------------------------ writing
	// Aligned stores; the test puts its own in to see their order.
	struct Stores
	{
		void (*pointer)(void* at, const void* value);
		void (*word)(void* at, std::uint16_t value);
		void (*byte)(void* at, std::uint8_t value);
		void (*real)(void* at, float value);
	};
	extern const Stores kStores;

	// "The system has LocTypeNoHumanPresence == 0" becomes "our form is true == 0". Data load only. `done`: it was so already.
	// Any fault: the record is as it was.
	Fault EditSystemTest(const void* form, bool node, std::uintptr_t base, const void* noHumans, const void* closed, bool& done, const Stores& stores = kStores);

	// "Farther than kZoneClear from a location with `zone`", the only condition of the game's branch, becomes "`clear` is true", written
	// as > 0.5: the comparison byte stays. `done`: it was so already. Any fault: the record is as it was.
	Fault EditClearTest(const void* node, std::uintptr_t base, const void* zone, const void* clear, bool& done, const Stores& stores = kStores);

	// The item "the body has LocTypeNoHumanPresence == 0", as the game or as we left it; null with a fault.
	std::uint8_t* FindBodyTest(const void* form, bool node, std::uintptr_t base, const void* noHumans, Fault& fault);
	inline constexpr std::uint8_t WithComparison(std::uint8_t old, Comparison c) { return static_cast<std::uint8_t>((old & kFlags) | (c << 5)); }
}
