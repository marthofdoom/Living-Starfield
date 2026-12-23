#pragma once
#include "Checks.h"
#include "Game.h"
#include "SettingLimits.h"

#include <cstdint>

// The engine side of the settings (Docs/PLAN-DENSITY-CHANCES.md 4.2): our option forms, the target globals and the
// setting objects, each looked up or checked at every poll and never cached (whether a game reset rebuilds plugin forms
// was not read). Main thread only (the frame job).
namespace ls::options
{
	struct Engine
	{
		std::uintptr_t     base = 0;
		game::LookupFormFn lookupForm = nullptr;
		std::uint8_t       index = game::kNotLoaded;  // our file's compile index
	};
	extern Engine g_engine;

	enum class Read : std::uint8_t
	{
		Ok,
		Missing,   // no form (not in this build of the ESM, or not loaded)
		WrongType, // not a gameplay option, or not of the kind asked for
	};

	// The current value of option `i`, as stored (f32 +0x74).
	Read ReadOption(std::uint32_t i, float& value);
	// The current value of the yes/no option with this local id (u8 +0x68).
	Read ReadYesNo(std::uint32_t local, bool& value);

	// The value cell of a Starfield.esm global, or null with `why` set: not found, not type 0x0A, not constant.
	float* GlobalValue(std::uint32_t id, const char*& why);

	// The value cell of a setting object (object + 8), or null with `why` set when its vtable or its name pointer is not
	// the one the registration stub stores (Checks.h kSettingNames).
	void* SettingValue(std::uint32_t settingIndex, const char*& why);
}
