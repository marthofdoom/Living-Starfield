#include "Options.h"

#include <cstring>

namespace ls::options
{
	Engine g_engine;

	Read ReadOption(std::uint32_t i, float& value)
	{
		if (g_engine.index == game::kNotLoaded || i >= limits::kOptionCount) {
			return Read::Missing;
		}
		void* const form = g_engine.lookupForm((std::uint32_t{ g_engine.index } << 24) | limits::kOptions[i].local);
		if (!form) {
			return Read::Missing;
		}
		// The kind byte is read every poll: a numeric option reads garbage if it is not 1 (plan 4.6).
		if (game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_GameplayOption ||
		    game::At<std::int8_t>(form, game::kOption_Kind) != game::kOptionKind_Numeric) {
			return Read::WrongType;
		}
		value = game::LoadF(static_cast<std::uint8_t*>(form) + game::kOption_Value);
		return Read::Ok;
	}

	float* GlobalValue(std::uint32_t id, const char*& why)
	{
		void* const form = g_engine.lookupForm(id);  // Starfield.esm: load index 0
		if (!form) {
			why = "not found";
			return nullptr;
		}
		if (game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_Global) {
			why = "not a global (type 0x0A)";
			return nullptr;
		}
		if (game::At<std::uint32_t>(form, game::kForm_Id) != id) {
			why = "form id differs";
			return nullptr;
		}
		if ((game::At<std::uint32_t>(form, game::kForm_Flags) & game::kFlag_Constant) == 0) {
			why = "not constant (a save would restore it)";
			return nullptr;
		}
		return reinterpret_cast<float*>(static_cast<std::uint8_t*>(form) + game::kGlobal_Value);
	}

	void* SettingValue(std::uint32_t settingIndex, const char*& why)
	{
		const SettingName& s = kSettingNames[settingIndex];
		auto* const object = reinterpret_cast<std::uint8_t*>(g_engine.base + kChecks[s.object].At());
		if (game::At<std::uintptr_t>(object, game::kSetting_Vtable) != g_engine.base + kSettingVtableRva) {
			why = "vtable is not SettingT<GameSettingCollection>";
			return nullptr;
		}
		const auto name = game::At<std::uintptr_t>(object, game::kSetting_Name);
		if (name != g_engine.base + s.nameRva || std::strcmp(reinterpret_cast<const char*>(name), s.name) != 0) {
			why = "name is not the registered one";
			return nullptr;
		}
		return object + game::kSetting_Value;
	}
}
