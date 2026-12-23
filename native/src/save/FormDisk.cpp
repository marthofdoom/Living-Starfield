#include "FormDisk.h"

// No OS call: HostTest runs it on stand-ins for the engine's four functions.
namespace ls::save
{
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
		// The id's own index names the file that owns the form, never one that overrides it.
		const void* const file = engine.dataHandler ? engine.fileOfId(static_cast<std::uint8_t*>(engine.dataHandler) + game::kData_FilesByKind, id) : nullptr;
		if (!file) {
			return FormFault::NoFile;
		}
		const std::uint16_t index = plugins.IndexOf(static_cast<const char*>(file) + game::kFile_Name);
		if (index == PlugTable::kFull) {
			return FormFault::TableFull;
		}
		ref = { index, id & LocalMask(game::At<std::uint32_t>(file, game::kFile_Flags)) };
		return FormFault::Ok;
	}

	FormFault FromDisk(const FormEngine& engine, const FormRef& ref, const PlugTable& plugins, std::uint32_t& id, void*& form)
	{
		id = 0;
		form = nullptr;
		if (ref.plugin == FormRef::kNone) {
			return FormFault::Ok;
		}
		std::uint32_t found = ref.local;
		if (ref.plugin != FormRef::kRunTime) {
			const std::string* const name = plugins.Name(ref.plugin);
			if (!name) {
				return FormFault::BadIndex;
			}
			void* const file = engine.dataHandler ? engine.lookupFile(engine.dataHandler, name->c_str()) : nullptr;
			if (!file || game::At<std::uint8_t>(file, game::kFile_CompileIndex) == game::kNotLoaded) {
				return FormFault::NoFile;
			}
			if (!LocalFits(game::At<std::uint32_t>(file, game::kFile_Flags), ref.local)) {
				return FormFault::BadLocal;
			}
			engine.localToRuntime(file, &found);
		} else if ((found >> 24) != 0xFF) {
			return FormFault::BadLocal;
		}
		form = engine.lookupForm(found);
		if (!form) {
			return FormFault::NoForm;
		}
		id = found;
		return FormFault::Ok;
	}
}
