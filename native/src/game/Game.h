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

	// TESFile: compile index u8 +0x218, 0xFF = not loaded (Game.IsPluginInstalled; marth Loot Fix Game.h)
	inline constexpr std::size_t  kFile_CompileIndex = 0x218;
	inline constexpr std::uint8_t kNotLoaded = 0xFF;

	// Setting object (SettingT<GameSettingCollection>): vtable +0, value +8 (u32 or f32), default +0x10, name +0x18
	inline constexpr std::size_t kSetting_Vtable = 0x0;
	inline constexpr std::size_t kSetting_Value = 0x8;
	inline constexpr std::size_t kSetting_Name = 0x18;

	// Save/load manager [0x5E6D6E8]: request word +0x50, last start +0x950 (frame/LoadWatch.h)

	// Engine functions the release calls. Nothing else is called.
	using LookupFormFn = void* (*)(std::uint32_t id);                     // 0x5DE3B0, id 47401
	using LookupFileFn = void* (*)(void* dataHandler, const char* name);  // 0x598430, id 46372
}
