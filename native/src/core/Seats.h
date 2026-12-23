#pragma once
#include "SeatTable.h"

#include "PluginAPI.h"

// Installs the seats of SeatTable.h, group by group, and carries the same steps for the dev build's own seats
// (DevSeats.cpp). Seats.cpp is the only source that may write game code; build.sh checks it.
namespace ls::seats
{
	// SFSEPlugin_Load: verifies every group and prepares the verified ones (branch pool jumps, the originals for the
	// thunks). A group that fails gets one loud line and is left out; nothing is written into the game yet.
	void Plan(const AddressLibrary& library, const ImageView& image, const SFSETrampolineInterface* trampoline, PluginHandle handle);
	// Data load: verifies the prepared groups again (another plugin may have written there since) and installs them, each
	// whole or not at all. Returns how many seats are installed.
	std::uint32_t Install(const AddressLibrary& library, const ImageView& image);
	bool          Installed(GroupIndex group);

	// --- the steps, also for the dev build's own seats ---

	struct Planned
	{
		std::uint8_t* at = nullptr;
		std::uint8_t  original[5]{};
		std::uint8_t  replacement[5]{};
	};
	inline constexpr std::size_t kJumpSize = 16;  // an absolute jump, padded

	// `count` aligned jump slots in SFSE's branch pool; null when it is full or not writable.
	std::uint8_t* AllocateJumps(const SFSETrampolineInterface* trampoline, PluginHandle handle, std::uint32_t count);
	// Writes the jump to `thunk` into `jump` and builds the call that leads there. Null, or why not.
	const char* PlanSeat(const Seat& seat, void* thunk, std::uint8_t* jump, std::uintptr_t base, Planned& planned);
	// Writes `count` seats, all or none: a failed write undoes the earlier ones. Log lines start with `tag`.
	bool WriteSeats(const char* tag, const Seat* seats, const Planned* planned, std::uint32_t count, std::uintptr_t base);
}
