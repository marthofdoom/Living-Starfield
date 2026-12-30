#include "GroupRows.h"

// Starfield.exe 1.16.244.0 (Docs/PLAN-STARTER.md 4.3 and 14): what group S-reset relies on beside its two seats, all in the one
// function that resets the game (0x1896280). No OS calls: HostTest checks every row against the exe.
namespace ls
{
	const Seat kResetRows[kResetRowCount] = {
		// rcx = the data handler; no other argument, the callers do not read a result.
		{ "release all forms", Kind::CheckCode, 46352, 0x593680, 0x0, { 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41 }, 16, 0, 0x0 },
		// The same; its dl is stored at entry and not read.
		{ "load all plugins", Kind::CheckCode, 46376, 0x5994A0, 0x0, { 0x88, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41 }, 16, 0, 0x0 },
	};

	namespace
	{
		// 0x1897167: cmp [r13 + 0x2E], dil (0); jge 0x1897CBB: only a request from 0x80 on releases the forms and loads them again.
		constexpr std::uint8_t kFullOnly[] = { 0x41, 0x38, 0x7D, 0x2E, 0x0F, 0x8D, 0x47, 0x0B, 0x00, 0x00 };
		// 0x189752E and 0x1897B12: mov rcx, [0x5FD9B28], the data handler, right before each of the two calls.
		constexpr std::uint8_t kHandlerForRelease[] = { 0x48, 0x8B, 0x0D, 0xF3, 0x25, 0x74, 0x04 };
		constexpr std::uint8_t kHandlerForLoad[] = { 0x48, 0x8B, 0x0D, 0x0F, 0x20, 0x74, 0x04 };
	}

	const Range kResetRanges[kResetRangeCount] = {
		{ "a reset from request 0x80 on is a full one", 99468, 0x1896280, 0xEE7, sizeof(kFullOnly), kFullOnly },
		{ "a full reset releases the forms of the data handler", 99468, 0x1896280, 0x12AE, sizeof(kHandlerForRelease), kHandlerForRelease },
		{ "a full reset loads the plugins into the data handler", 99468, 0x1896280, 0x1892, sizeof(kHandlerForLoad), kHandlerForLoad },
	};

	const RowSet kResetSet{ kResetRows, kResetRowCount, kResetRanges, kResetRangeCount };
}
