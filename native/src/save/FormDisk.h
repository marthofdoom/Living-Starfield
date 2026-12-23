#pragma once
#include "CoSave.h"
#include "Game.h"

#include <cstdint>

// A form on disk is 6 bytes: an index into PLUG and the id inside that plugin (Docs/PLAN-STARTER.md 3.3, reading R3).
// The load order may change between a save and its load; the plugin's name and the local id do not.
namespace ls::save
{
	struct FormRef
	{
		static constexpr std::uint16_t kNone = 0xFFFF;
		static constexpr std::uint16_t kRunTime = 0xFFFE;  // `local` is a whole run-time id (0xFF......), valid for this save only
		static constexpr std::size_t   kSize = 6;

		std::uint16_t plugin = kNone;
		std::uint32_t local = 0;
		bool          operator==(const FormRef&) const = default;
	};
	inline void SetRef(std::uint8_t* p, const FormRef& ref)
	{
		SetLe(p, ref.plugin);
		SetLe(p + 2, ref.local);
	}
	inline FormRef GetRef(const std::uint8_t* p) { return { GetLe<std::uint16_t>(p), GetLe<std::uint32_t>(p + 2) }; }

	// --- the arithmetic of 0x5B78C0 (READ: masks 0x5B78EC to 0x5B7912, top byte and index 0x5B7915 to 0x5B799C) ---

	inline constexpr std::uint32_t kFile_Small = 0x100;   // tested first, as the engine does
	inline constexpr std::uint32_t kFile_Medium = 0x400;

	constexpr std::uint32_t LocalMask(std::uint32_t fileFlags) { return fileFlags & kFile_Small ? 0xFFF : (fileFlags & kFile_Medium ? 0xFFFF : 0xFFFFFF); }
	// A local id above the file's mask would be cut by the engine and name another form.
	constexpr bool LocalFits(std::uint32_t fileFlags, std::uint32_t local) { return local != 0 && (local & ~LocalMask(fileFlags)) == 0; }
	// What the engine's function makes of a local id, for the tests: the plugin calls the function itself.
	constexpr std::uint32_t RuntimeId(std::uint32_t fileFlags, std::uint8_t full, std::uint8_t medium, std::uint16_t small, std::uint32_t local)
	{
		local &= LocalMask(fileFlags);
		if (fileFlags & kFile_Small) {
			return 0xFE000000u | (std::uint32_t{ small } << 12) | local;
		}
		return fileFlags & kFile_Medium ? 0xFD000000u | (std::uint32_t{ medium } << 16) | local : (std::uint32_t{ full } << 24) | local;
	}

	// --- with the engine's functions; frame job only ---

	struct FormEngine
	{
		game::LookupFileFn     lookupFile = nullptr;      // 0x598430
		game::LookupFormFn     lookupForm = nullptr;      // 0x5DE3B0
		game::FileOfIdFn       fileOfId = nullptr;        // 0x5B62A0
		game::LocalToRuntimeFn localToRuntime = nullptr;  // 0x5B78C0
		void*                  dataHandler = nullptr;     // [0x5FD9B28]
	};
	enum class FormFault : std::uint8_t
	{
		Ok,
		NoFile,     // no loaded file owns the id (disk form: its plugin is not loaded or not active)
		BadIndex,   // the index is not in PLUG
		BadLocal,   // the local id does not fit into the plugin
		NoForm,     // the plugin is there, the form is not
		TableFull,  // PLUG has no room
	};
	// Appends the file's name to PLUG when it is new. An id without a file gives "none" and NoFile.
	FormFault ToDisk(const FormEngine& engine, std::uint32_t id, PlugTable& plugins, FormRef& ref);
	// `id` and `form` are 0 and null unless the result is Ok; "none" is Ok with 0 and null. The caller checks the type byte.
	FormFault FromDisk(const FormEngine& engine, const FormRef& ref, const PlugTable& plugins, std::uint32_t& id, void*& form);
}
