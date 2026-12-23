// Dev build only (LS_DEV_DENSITYTEST), and HostTest. No OS call. See ConsolePeek.h.
#include "ConsolePeek.h"

#include "Game.h"

#include <cstdlib>
#include <cstring>

namespace ls::dev
{
	void PeekConsole(const void* q, std::uint64_t& seen, void (*take)(const char* statement))
	{
		const std::uint64_t end = game::At<std::uint64_t>(q, queue::kPublished) & queue::kIndexBits;
		std::uint64_t       at = game::At<std::uint64_t>(q, queue::kNext);
		if (at > queue::kIndexBits || at >= end) {
			return;  // another thread takes the next block, or nothing waits
		}
		const std::uint8_t* block = game::At<const std::uint8_t*>(q, queue::kReadBlock);
		std::uint64_t       blockEnd = game::At<std::uint64_t>(q, queue::kBlockEnd);
		for (; at < end && block; ++at) {
			if (at == blockEnd) {
				block = game::At<const std::uint8_t*>(block, queue::kNextBlock);
				blockEnd += queue::kSlots;
				if (!block) {
					return;
				}
			}
			if (at < seen) {
				continue;  // the drain has left it: it waits for the console's own object
			}
			seen = at + 1;
			if (const char* const text = game::At<const char*>(block + (at % queue::kSlots) * queue::kSlot, queue::kSlotText)) {
				take(text);
			}
		}
	}

	Order ReadOrder(const char* statement, std::uint64_t& identity)
	{
		char        text[64];
		std::size_t n = 0;
		for (const char* p = statement; *p && n < sizeof(text) - 1; ++p) {
			const char c = *p == '\t' ? ' ' : (*p >= 'A' && *p <= 'Z' ? static_cast<char>(*p + 32) : *p);
			if (c != ' ' || (n && text[n - 1] != ' ')) {
				text[n++] = c;
			}
		}
		while (n && (text[n - 1] == ' ' || text[n - 1] == '\n' || text[n - 1] == '\r')) --n;
		text[n] = 0;
		if (std::strncmp(text, "ls ", 3) != 0) {
			return Order::None;
		}
		const char* const rest = text + 3;
		if (std::strcmp(rest, "map") == 0) {
			return Order::Map;
		}
		if (std::strcmp(rest, "travel") == 0) {
			return Order::Status;
		}
		if (std::strncmp(rest, "travel ", 7) == 0 && std::strlen(rest + 7) <= 16 && std::strspn(rest + 7, "0123456789abcdef") == std::strlen(rest + 7)) {
			identity = std::strtoull(rest + 7, nullptr, 16);
			return Order::Travel;
		}
		return Order::Wrong;
	}
}
