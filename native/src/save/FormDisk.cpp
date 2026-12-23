#include "FormDisk.h"

// No OS call: HostTest runs it on stand-ins for the engine's four functions.
namespace ls::save
{
	const char* OwnerOf(const FormEngine& engine, std::uint32_t id, std::uint32_t& local)
	{
		// The id's own index names the file that owns the form, never one that overrides it.
		const void* const file = engine.dataHandler ? engine.fileOfId(static_cast<std::uint8_t*>(engine.dataHandler) + game::kData_FilesByKind, id) : nullptr;
		if (!file) {
			return nullptr;
		}
		local = id & LocalMask(game::At<std::uint32_t>(file, game::kFile_Flags));
		return static_cast<const char*>(file) + game::kFile_Name;
	}

	FormFault ToDisk(const FormEngine& engine, std::uint32_t id, PlugTable& plugins, FormRef& ref)
	{
		ref = FormRef{};
		if (id == 0) {
			return FormFault::Ok;
		}
		if ((id >> 24) == 0xFF) {
			ref = { FormRef::kRunTime, id };
			return FormFault::Ok;
		}
		std::uint32_t     local = 0;
		const char* const plugin = OwnerOf(engine, id, local);
		if (!plugin) {
			return FormFault::NoFile;
		}
		const std::uint16_t index = plugins.IndexOf(plugin);
		if (index == PlugTable::kFull) {
			return FormFault::TableFull;
		}
		ref = { index, local };
		return FormFault::Ok;
	}

	void* FileOfIdRead(void* filesByKind, std::uint32_t id)
	{
		const auto pick = [&](std::size_t count, std::size_t array, std::uint32_t index) -> void* {
			return index < game::At<std::uint32_t>(filesByKind, count) ? game::At<void* const*>(filesByKind, array)[index] : nullptr;
		};
		const std::uint32_t top = id >> 24;
		if (top == 0xFE) {
			return pick(0x10, 0x18, id >> 12 & 0xFFF);
		}
		if (top == 0xFD) {
			return pick(0x20, 0x28, id >> 16 & 0xFF);
		}
		// The update files (flag 0x200) that follow the first file have no index of their own (0x5B62E9 to 0x5B6324).
		const std::uint32_t count = game::At<std::uint32_t>(filesByKind, 0);
		std::uint32_t       index = top;
		for (std::uint32_t i = 0; top != 0 && i < count; ++i) {
			const void* const file = game::At<void* const*>(filesByKind, 8)[i];
			if (file && (game::At<std::uint32_t>(file, game::kFile_Flags) & kFile_Update)) {
				++index;
			} else if (file && i != 0) {
				break;
			}
		}
		return pick(0, 8, index);
	}

	FormFault FromPlugin(const FormEngine& engine, const char* plugin, std::uint32_t local, std::uint32_t& id, void*& form)
	{
		id = 0;
		form = nullptr;
		void* const file = engine.dataHandler ? engine.lookupFile(engine.dataHandler, plugin) : nullptr;
		if (!file || game::At<std::uint8_t>(file, game::kFile_CompileIndex) == game::kNotLoaded) {
			return FormFault::NoFile;
		}
		if (!LocalFits(game::At<std::uint32_t>(file, game::kFile_Flags), local)) {
			return FormFault::BadLocal;
		}
		std::uint32_t found = local;
		engine.localToRuntime(file, &found);
		form = engine.lookupForm(found);
		if (!form) {
			return FormFault::NoForm;
		}
		id = found;
		return FormFault::Ok;
	}

	FormFault FromDisk(const FormEngine& engine, const FormRef& ref, const PlugTable& plugins, std::uint32_t& id, void*& form)
	{
		id = 0;
		form = nullptr;
		if (ref.plugin == FormRef::kNone) {
			return FormFault::Ok;
		}
		if (ref.plugin != FormRef::kRunTime) {
			const std::string* const name = plugins.Name(ref.plugin);
			return name ? FromPlugin(engine, name->c_str(), ref.local, id, form) : FormFault::BadIndex;
		}
		if ((ref.local >> 24) != 0xFF) {
			return FormFault::BadLocal;
		}
		form = engine.lookupForm(ref.local);
		if (!form) {
			return FormFault::NoForm;
		}
		id = ref.local;
		return FormFault::Ok;
	}
}
