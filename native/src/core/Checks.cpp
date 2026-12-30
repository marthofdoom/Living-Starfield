#include "Checks.h"

#include <cstdio>
#include <cstring>

namespace ls
{
	namespace
	{
		void Hex(const std::uint8_t* p, std::size_t n, char* out)
		{
			for (std::size_t i = 0; i < n; ++i) {
				std::snprintf(out + i * 3, 4, "%02X ", p[i]);
			}
			out[n ? n * 3 - 1 : 0] = 0;
		}

		bool Inside(const ImageView& image, std::uint32_t rva, std::uint32_t length)
		{
			return rva != 0 && rva < image.size && length <= image.size - rva;
		}
	}

	bool VerifySeat(const Seat& seat, const AddressLibrary& library, const ImageView& image, char* line, std::size_t lineSize)
	{
		const std::uint32_t resolved = library.Rva(seat.id);
		if (resolved != seat.rva) {
			std::snprintf(line, lineSize, "REFUSED  %s: id %u resolves to 0x%X, expected 0x%X", seat.name, seat.id, resolved, seat.rva);
			return false;
		}

		const std::uint32_t at = resolved + seat.offset;
		if (!Inside(image, at, seat.byteCount ? seat.byteCount : 1)) {
			std::snprintf(line, lineSize, "REFUSED  %s: 0x%X is outside the game image", seat.name, at);
			return false;
		}

		if (seat.kind != Kind::Followed && seat.byteCount != 0 && std::memcmp(image.base + at, seat.bytes, seat.byteCount) != 0) {
			char found[56];
			char expected[56];
			Hex(image.base + at, seat.byteCount, found);
			Hex(seat.bytes, seat.byteCount, expected);
			std::snprintf(line, lineSize, "REFUSED  %s: bytes at 0x%X are [%s], expected [%s] (another mod or another game build changed them)",
				seat.name, at, found, expected);
			return false;
		}

		if (seat.targetId != 0) {
			const std::uint32_t target = library.Rva(seat.targetId);
			if (target != seat.targetRva) {
				std::snprintf(line, lineSize, "REFUSED  %s: target id %u resolves to 0x%X, expected 0x%X", seat.name, seat.targetId, target, seat.targetRva);
				return false;
			}
			if (seat.kind == Kind::Followed) {
				std::snprintf(line, lineSize, "verified %s: id %u, 0x%X", seat.name, seat.id, at);
				return true;
			}
			std::int32_t displacement;
			std::memcpy(&displacement, image.base + at + 1, sizeof(displacement));
			const auto          found = static_cast<std::uint64_t>(std::int64_t{ at } + 5 + displacement);
			const std::uint64_t expected = target;
			if (found != expected) {
				std::snprintf(line, lineSize, "REFUSED  %s: points at 0x%llX, expected 0x%llX", seat.name,
					static_cast<unsigned long long>(found), static_cast<unsigned long long>(expected));
				return false;
			}
		}

		std::snprintf(line, lineSize, "verified %s: id %u, 0x%X", seat.name, seat.id, at);
		return true;
	}

	bool VerifyRange(const Range& range, const AddressLibrary& library, const ImageView& image, char* line, std::size_t lineSize)
	{
		const std::uint32_t resolved = library.Rva(range.id);
		if (resolved != range.rva) {
			std::snprintf(line, lineSize, "REFUSED  range %s: id %u resolves to 0x%X, expected 0x%X", range.name, range.id, resolved, range.rva);
			return false;
		}
		const std::uint32_t at = resolved + range.offset;
		if (!Inside(image, at, range.size)) {
			std::snprintf(line, lineSize, "REFUSED  range %s: 0x%X is outside the game image", range.name, at);
			return false;
		}
		for (std::uint32_t i = 0; i < range.size; ++i) {
			if (image.base[at + i] != range.bytes[i]) {
				std::snprintf(line, lineSize,
					"REFUSED  range %s (0x%X-0x%X): byte at 0x%X is %02X, vanilla is %02X (another mod changed engine code this plugin relies on)",
					range.name, at, at + range.size, at + i, image.base[at + i], range.bytes[i]);
				return false;
			}
		}
		std::snprintf(line, lineSize, "verified range %s: 0x%X-0x%X is vanilla", range.name, at, at + range.size);
		return true;
	}

	// Starfield.exe 1.16.244.0. Order is CheckIndex. Docs/PLAN-DENSITY-CHANCES.md 5.
	const Seat kChecks[kCheckCount] = {
		{ "LookupFormByID", Kind::CheckCode, 47401, 0x5DE3B0, 0x0, { 0x89, 0x4C, 0x24, 0x08, 0x53, 0x48, 0x83, 0xEC }, 8, 0, 0x0 },
		{ "LookupFileByName", Kind::CheckCode, 46372, 0x598430, 0x0, { 0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x48, 0x83 }, 8, 0, 0x0 },
		// mov rcx..: push rbx; sub rsp, 0x30; movsx rax, byte [rcx + 0x7C]: the option's kind byte (never called).
		{ "gameplay option setter (layout witness)", Kind::CheckCode, 39521, 0x3ADDF0, 0x0,
			{ 0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x0F, 0xBE, 0x41, 0x7C }, 11, 0, 0x0 },
		// true while a posted game reset has not ended (Docs/PLAN-STARTER.md 4.3). No argument, bool in al.
		{ "is a game reset running", Kind::CheckCode, 99355, 0x187FDD0, 0x0, { 0x40, 0x56, 0x48, 0x83, 0xEC, 0x20, 0xBE, 0x08 }, 8, 0, 0x0 },
		{ "data handler pointer", Kind::CheckData, 937572, 0x5FD9B28, 0x0, { 0 }, 0, 0, 0x0 },
		{ "engine main thread id", Kind::CheckData, 883601, 0x5E71700, 0x0, { 0 }, 0, 0, 0x0 },
		{ "engine frame counter", Kind::CheckData, 810311, 0x58D5870, 0x0, { 0 }, 0, 0, 0x0 },
		{ "save/load manager pointer", Kind::CheckData, 883588, 0x5E6D6E8, 0x0, { 0 }, 0, 0, 0x0 },
		{ "main object pointer", Kind::CheckData, 883591, 0x5E71710, 0x0, { 0 }, 0, 0, 0x0 },
		{ "setting uPlanetContentMaxRequestsPerBlock", Kind::CheckData, 890477, 0x5E8F0A8, 0x0, { 0 }, 0, 0, 0x0 },
		{ "setting uPlanetContentMinRequestsPerBlock", Kind::CheckData, 890474, 0x5E8F088, 0x0, { 0 }, 0, 0, 0x0 },
		{ "setting uPlanetContentMaxWorldspaceRequestsPoints", Kind::CheckData, 890501, 0x5E8F1A8, 0x0, { 0 }, 0, 0, 0x0 },
		{ "setting uPlanetContentMinWorldspaceRequestsPoints", Kind::CheckData, 890498, 0x5E8F188, 0x0, { 0 }, 0, 0, 0x0 },
		{ "setting fPlanetContentMaxNewWorldspacesPerScan", Kind::CheckData, 890504, 0x5E8F1C8, 0x0, { 0 }, 0, 0, 0x0 },
	};

	namespace
	{
		// Registration stubs: sub rsp, 0x28; mov r8d, <code default> (or vmovss xmm2 for the float); lea rdx, <name>;
		// lea rcx, <setting object>. The two lea rel32 are part of the range, so the name and object are verified too.
		constexpr std::uint8_t kRegMaxRequests[] = { 0x48, 0x83, 0xEC, 0x28, 0x41, 0xB8, 0x03, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x15, 0x7F, 0xE6, 0xAE,
			0x04, 0x48, 0x8D, 0x0D, 0xB0, 0x08, 0xE4, 0x05 };
		constexpr std::uint8_t kRegMinRequests[] = { 0x48, 0x83, 0xEC, 0x28, 0x41, 0xB8, 0x02, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x15, 0x7F, 0xE6, 0xAE,
			0x04, 0x48, 0x8D, 0x0D, 0xC0, 0x08, 0xE4, 0x05 };
		constexpr std::uint8_t kRegMaxPoints[] = { 0x48, 0x83, 0xEC, 0x28, 0x41, 0xB8, 0x1E, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x15, 0xCF, 0xE1, 0xAE,
			0x04, 0x48, 0x8D, 0x0D, 0x30, 0x08, 0xE4, 0x05 };
		constexpr std::uint8_t kRegMinPoints[] = { 0x48, 0x83, 0xEC, 0x28, 0x41, 0xB8, 0x0A, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x15, 0xC7, 0xE1, 0xAE,
			0x04, 0x48, 0x8D, 0x0D, 0x40, 0x08, 0xE4, 0x05 };
		constexpr std::uint8_t kRegPerScan[] = { 0x48, 0x83, 0xEC, 0x28, 0xC5, 0xFA, 0x10, 0x15, 0x1C, 0x60, 0xEB, 0x04, 0x48, 0x8D, 0x15, 0xF5,
			0xE0, 0xAE, 0x04, 0x48, 0x8D, 0x0D, 0x1E, 0x08, 0xE4, 0x05 };

		// The request count (0x18AD7A0): mov ecx, [Max value 0x5E8F0B0]; test ecx, ecx; jne; ... mov edi, [Min value 0x5E8F090].
		// Count = Min + random(Max - Min), so Min must stay below Max (PairWrite.h).
		constexpr std::uint8_t kReadMax[] = { 0x8B, 0x0D, 0x90, 0x18, 0x5E, 0x04, 0x85, 0xC9, 0x75, 0x05 };
		constexpr std::uint8_t kReadMin[] = { 0x8B, 0x3D, 0x4E, 0x18, 0x5E, 0x04 };

		// Copied from marth Loot Fix Seats.cpp (same reading): the main thread id store, the frame count, load detection.
		constexpr std::uint8_t kMainThreadStore[] = { 0xFF, 0x15, 0x7D, 0x6B, 0x1A, 0x02, 0x89, 0x05, 0x5F, 0x8E, 0x5D, 0x04 };
		constexpr std::uint8_t kFrameCount[] = { 0xFF, 0x05, 0x9E, 0xCD, 0x04, 0x04 };
		constexpr std::uint8_t kSaveLoadManagerLoad[] = { 0x4C, 0x8B, 0x35, 0x1D, 0xD5, 0x61, 0x04 };
		constexpr std::uint8_t kLoadRequestTest[] = { 0x41, 0x8B, 0x46, 0x50, 0xA9, 0xD4, 0x40, 0x00, 0x00 };
		constexpr std::uint8_t kConsoleLoadRequest[] = { 0x81, 0x4F, 0x50, 0x00, 0x40, 0x00, 0x00 };
		constexpr std::uint8_t kLoadStartStamp[] = { 0x48, 0x89, 0x83, 0x50, 0x09, 0x00, 0x00 };
		constexpr std::uint8_t kSaveStartStamp[] = { 0x48, 0x89, 0x87, 0x50, 0x09, 0x00, 0x00 };

		// 0x187FE52: the reset's record [0x5FB5608] is there, its event (+0x8) is not signalled and its state (+0x0) is 1: al = 1.
		constexpr std::uint8_t kResetState[] = { 0x48, 0x8B, 0x0D, 0xAF, 0x57, 0x73, 0x04, 0x48, 0x8B, 0x7C, 0x24, 0x40, 0x48, 0x85, 0xC9, 0x74, 0x2C, 0x48, 0x8B, 0x49,
			0x08, 0x33, 0xD2, 0xFF, 0x15, 0x59, 0xF3, 0x1B, 0x02, 0x85, 0xC0, 0x74, 0x1C, 0x48, 0x8B, 0x05, 0x8E, 0x57, 0x73, 0x04,
			0x83, 0x38, 0x01, 0x75, 0x10, 0xB0, 0x01 };
		// 0x1885D72: the frame pass runs the task queues (our job is in there), then asks the same function.
		constexpr std::uint8_t kPassAsksReset[] = { 0xE8, 0x89, 0x5A, 0x00, 0x00, 0xE8, 0x54, 0xA0, 0xFF, 0xFF, 0x84, 0xC0, 0x0F, 0x85, 0xEF, 0x00, 0x00, 0x00 };
		// 0x189603D: the reset's dispatcher: mov rsi, [0x5E71710]; movzx r14d, byte [rsi + 0x2E], the request; mov byte [rsi + 0x2A], 0.
		constexpr std::uint8_t kResetRequestRead[] = { 0x48, 0x8B, 0x35, 0xCC, 0xB6, 0x5D, 0x04, 0x44, 0x0F, 0xB6, 0x76, 0x2E, 0xC6, 0x46, 0x2A, 0x00 };
		// 0x1897E12: the end of the reset: mov byte [r13 + 0x2E], 0.
		constexpr std::uint8_t kResetRequestCleared[] = { 0x41, 0xC6, 0x45, 0x2E, 0x00 };
	}

	const Range kRanges[kRangeCount] = {
		{ "registration of uPlanetContentMaxRequestsPerBlock", 4054, 0x4E7E0, 0x0, sizeof(kRegMaxRequests), kRegMaxRequests },
		{ "registration of uPlanetContentMinRequestsPerBlock", 4053, 0x4E7B0, 0x0, sizeof(kRegMinRequests), kRegMinRequests },
		{ "registration of uPlanetContentMaxWorldspaceRequestsPoints", 4062, 0x4E960, 0x0, sizeof(kRegMaxPoints), kRegMaxPoints },
		{ "registration of uPlanetContentMinWorldspaceRequestsPoints", 4061, 0x4E930, 0x0, sizeof(kRegMinPoints), kRegMinPoints },
		{ "registration of fPlanetContentMaxNewWorldspacesPerScan", 4063, 0x4E990, 0x0, sizeof(kRegPerScan), kRegPerScan },
		{ "request count reads Max", 99805, 0x18AD7A0, 0x7A, sizeof(kReadMax), kReadMax },
		{ "request count reads Min", 99805, 0x18AD7A0, 0x9C, sizeof(kReadMin), kReadMin },
		{ "startup stores the engine main thread id", 99482, 0x1898870, 0x25, sizeof(kMainThreadStore), kMainThreadStore },
		{ "main loop counts frames", 99406, 0x1888410, 0x6BC, sizeof(kFrameCount), kFrameCount },
		{ "save/load requests are handled on the manager", 98691, 0x18501B0, 0x14, sizeof(kSaveLoadManagerLoad), kSaveLoadManagerLoad },
		{ "save/load requests: the load group 0x40D4", 98691, 0x18501B0, 0x72, sizeof(kLoadRequestTest), kLoadRequestTest },
		{ "console load requests with bit 0x4000", 98699, 0x1851E00, 0x147, sizeof(kConsoleLoadRequest), kConsoleLoadRequest },
		{ "a load stores its start time", 98640, 0x1841460, 0xAD, sizeof(kLoadStartStamp), kLoadStartStamp },
		{ "a save stores its start time", 98622, 0x183C590, 0x6D, sizeof(kSaveStartStamp), kSaveStartStamp },
		{ "a posted game reset is running: state 1, its event not set", 99355, 0x187FDD0, 0x82, sizeof(kResetState), kResetState },
		{ "the frame pass asks for a running reset after the tasks", 99398, 0x1885CB0, 0xC2, sizeof(kPassAsksReset), kPassAsksReset },
		{ "a reset reads its request at main object +0x2E", 99467, 0x1896020, 0x1D, sizeof(kResetRequestRead), kResetRequestRead },
		{ "a reset clears its request at its end", 99468, 0x1896280, 0x1B92, sizeof(kResetRequestCleared), kResetRequestCleared },
	};

	std::uint32_t VerifyAll(const AddressLibrary& library, const ImageView& image, LineSink out, bool quiet)
	{
		std::uint32_t bad = 0;
		char          line[400];
		for (const Seat& seat : kChecks) {
			const bool ok = VerifySeat(seat, library, image, line, sizeof(line));
			bad += ok ? 0 : 1;
			if (out && (!ok || !quiet)) {
				out(line);
			}
		}
		for (const Range& range : kRanges) {
			const bool ok = VerifyRange(range, library, image, line, sizeof(line));
			bad += ok ? 0 : 1;
			if (out && (!ok || !quiet)) {
				out(line);
			}
		}
		return bad;
	}
}
