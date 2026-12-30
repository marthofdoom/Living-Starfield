#include "Options.h"

#include "DataEpoch.h"

#include <cstring>

namespace ls::options
{
	Engine g_engine;

	namespace
	{
		// The kind byte is read every poll: an option of the other kind reads garbage (plan 4.6).
		Read FindOption(std::uint32_t local, std::int8_t kind, std::uint8_t*& form)
		{
			const std::uint8_t index = g_dataEpoch.EsmIndex();
			form = index == DataEpoch::kNotActive ? nullptr : static_cast<std::uint8_t*>(g_engine.lookupForm((std::uint32_t{ index } << 24) | local));
			if (!form) {
				return Read::Missing;
			}
			const bool good = game::At<std::uint8_t>(form, game::kForm_Type) == game::kType_GameplayOption && game::At<std::int8_t>(form, game::kOption_Kind) == kind;
			return good ? Read::Ok : Read::WrongType;
		}
	}

	Read ReadOption(std::uint32_t i, float& value)
	{
		if (i >= limits::kOptionCount || limits::kOptions[i].retired) {
			return Read::Missing;
		}
		std::uint8_t* form = nullptr;
		const Read    read = FindOption(limits::kOptions[i].local, game::kOptionKind_Numeric, form);
		if (read == Read::Ok) {
			value = game::LoadF(form + game::kOption_Value);
		}
		return read;
	}

	Read ReadYesNo(std::uint32_t local, bool& value)
	{
		std::uint8_t* form = nullptr;
		const Read    read = FindOption(local, game::kOptionKind_YesNo, form);
		if (read == Read::Ok) {
			value = game::At<std::uint8_t>(form, game::kOption_Yes) != 0;
		}
		return read;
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
