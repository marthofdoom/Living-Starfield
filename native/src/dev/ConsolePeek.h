#pragma once
// Dev build only (LS_DEV_DENSITYTEST), and HostTest: the statements that wait in the game's console queue, read before the pass's
// drain takes them. Nothing is written to the queue: the game runs what it does not know as well, and says that it does not know it.
#include <cstddef>
#include <cstdint>

namespace ls::dev
{
	namespace queue  // 0x591DC08; the ranges of DevTable.cpp read the same places
	{
		inline constexpr std::size_t   kReadBlock = 0x08, kPublished = 0x18, kNext = 0x30, kBlockEnd = 0x40;
		inline constexpr std::size_t   kSlot = 0x130, kSlotText = 0x50, kNextBlock = 0x2600;
		inline constexpr std::uint64_t kSlots = 0x20, kIndexBits = 0x7FFFFFFFFFFFFFFF;
	}

	// Main thread, before the drain. Calls `take` once for each statement that no earlier call has given. `seen`: the first index not
	// given yet, kept by the caller.
	void PeekConsole(const void* queue, std::uint64_t& seen, void (*take)(const char* statement));

	enum class Order : std::uint8_t
	{
		None,    // not ours
		Travel,  // ls travel <identity>
		Status,  // ls travel
		Map,     // ls map
		Wrong,   // ls <anything else>
	};
	Order ReadOrder(const char* statement, std::uint64_t& identity);
}
