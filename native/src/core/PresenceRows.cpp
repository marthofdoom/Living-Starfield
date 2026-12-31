#include "GroupRows.h"

// Starfield.exe 1.16.244.0 (Docs/PLAN-ALPHA.md 6): what group S-presence relies on beside its seat T1: the quotas and the children of
// the nodes that sites are placed by, and conditions in memory. No OS calls: HostTest checks every row against the exe.
namespace ls
{
	// The slots of the node vtable (+0x318, +0x328, +0x360) hold three of these; presence::SlotsAt looks at them in the game, HostTest in
	// the file.
	const Seat kPresenceRows[kPresenceRowCount] = {
		{ "a branch node's quota component, to read", Kind::CheckCode, 52295, 0x7C56A0, 0x0, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x54, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48 }, 16, 0, 0x0 },
		{ "release a quota component", Kind::CheckCode, 37938, 0x34ABA0, 0x0, { 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0xC1, 0x48, 0x8B, 0x09, 0x48, 0x85, 0xC9, 0x74, 0x42, 0xF6 }, 16, 0, 0x0 },
		{ "take a child out of a branch node", Kind::CheckCode, 52231, 0x7C1010, 0x0, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x57, 0x41, 0x55, 0x41, 0x56 }, 16, 0, 0x0 },
		{ "add a child to a branch node", Kind::CheckCode, 52229, 0x7C0DC0, 0x0, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56 }, 16, 0, 0x0 },
		{ "a node's own limits hold when its NAM1 is 2", Kind::CheckCode, 52243, 0x7C2CB0, 0x0, { 0x83, 0xB9, 0x90, 0x00, 0x00, 0x00, 0x02 }, 7, 0, 0x0 },
		{ "branch node vtable", Kind::CheckData, 403060, 0x4B41200, 0x0, { 0 }, 0, 0, 0x0 },
		{ "condition form vtable", Kind::CheckData, 409684, 0x4B6E3E8, 0x0, { 0 }, 0, 0, 0x0 },
		{ "planet state pointer", Kind::CheckData, 937609, 0x5FD9C30, 0x0, { 0 }, 0, 0, 0x0 },
	};

	namespace
	{
		// 0x7C56D5: call 0x5DDBD0: the getter that reads; the one at slot +0x368 makes its component writable, and looks the same up to here
		constexpr std::uint8_t kReadGetter[] = { 0xE8, 0xF6, 0x84, 0xE1, 0xFF };
		// 0x768532: mov eax, [rdi + 0x54]
		constexpr std::uint8_t kQuotaRead[] = { 0x8B, 0x47, 0x54 };
		// 0x7C58B3: call [rax + 0x360]
		constexpr std::uint8_t kQuotaSlot[] = { 0xFF, 0x90, 0x60, 0x03, 0x00, 0x00 };
		// 0x7C102F: lea rdi, [rcx + 0x70]; mov eax, [rdi]
		constexpr std::uint8_t kTakeCount[] = { 0x48, 0x8D, 0x79, 0x70, 0x8B, 0x07 };
		// 0x7C1039: mov r8, [rdi + 8]
		constexpr std::uint8_t kTakeArray[] = { 0x4C, 0x8B, 0x47, 0x08 };
		// 0x7C114A: mov [rbp + 0x48], rsi; mov [rbp + 0x50], rsi (0)
		constexpr std::uint8_t kTakeLinks[] = { 0x48, 0x89, 0x75, 0x48, 0x48, 0x89, 0x75, 0x50 };
		// 0x7C0DE4: mov eax, [rcx + 0x70]; test eax, eax; je; mov rdx, [rcx + 0x78]
		constexpr std::uint8_t kAddArray[] = { 0x8B, 0x41, 0x70, 0x85, 0xC0, 0x74, 0x2F, 0x48, 0x8B, 0x51, 0x78 };
		// 0x7C0E1A: cmp r12d, -1; jne
		constexpr std::uint8_t kAddBySibling[] = { 0x41, 0x83, 0xFC, 0xFF, 0x75, 0x06 };
		// 0x7C0F1F: mov eax, 0x1D2; cmp byte [rax + rbp], 0; je
		constexpr std::uint8_t kAddLinks[] = { 0xB8, 0xD2, 0x01, 0x00, 0x00, 0x80, 0x3C, 0x28, 0x00, 0x74, 0x52 };
		// 0x7C0FAB: mov [rdi + 0x48], r14
		constexpr std::uint8_t kAddParent[] = { 0x4C, 0x89, 0x77, 0x48 };
		// 0x7C0FBE: mov [rdi + 0x50], rdx
		constexpr std::uint8_t kAddSibling[] = { 0x48, 0x89, 0x57, 0x50 };
		// 0x599515: mov byte [rax + r12], 1
		constexpr std::uint8_t kLoadingSet[] = { 0x42, 0xC6, 0x04, 0x20, 0x01 };
		// 0x599EBC: call 0x59AC20
		constexpr std::uint8_t kLoaderLinks[] = { 0xE8, 0x5F, 0x0D, 0x00, 0x00 };
		// 0x599F95: mov byte [rax + r14], 0
		constexpr std::uint8_t kLoadingClear[] = { 0x42, 0xC6, 0x04, 0x30, 0x00 };
		// 0x7C1405: mov eax, [r12 + 0x70]
		constexpr std::uint8_t kWalkCount[] = { 0x41, 0x8B, 0x44, 0x24, 0x70 };
		// 0x7C140E: mov rdi, [r12 + 0x78]
		constexpr std::uint8_t kWalkArray[] = { 0x49, 0x8B, 0x7C, 0x24, 0x78 };
		// 0x7683DD: mov rax, [rdi + 0x20]; test rax, rax; je; vmovss xmm1, [rax + 0x48]
		constexpr std::uint8_t kSpacing[] = { 0x48, 0x8B, 0x47, 0x20, 0x48, 0x85, 0xC0, 0x74, 0x07, 0xC5, 0xFA, 0x10, 0x48, 0x48 };
		// 0x18ABEFB: mov ebx, [rax + 0x80]
		constexpr std::uint8_t kBlockBody[] = { 0x8B, 0x98, 0x80, 0x00, 0x00, 0x00 };
		// 0x18ABFD9: call 0x22C8D10
		constexpr std::uint8_t kBlockLock[] = { 0xE8, 0x32, 0xCD, 0xA1, 0x00 };
		// 0x7C2B37: add rcx, 0x60
		constexpr std::uint8_t kNodeConditions[] = { 0x48, 0x83, 0xC1, 0x60 };
		// 0x9E552A: lea rcx, [r15 + 0x38]; mov rdx, r14
		constexpr std::uint8_t kFormConditions[] = { 0x49, 0x8D, 0x4F, 0x38, 0x49, 0x8B, 0xD6 };
		// 0x9E5AB8: lea rcx, [r8 + 0x38]
		constexpr std::uint8_t kFormEvaluated[] = { 0x49, 0x8D, 0x48, 0x38 };
		// 0x9E5A07: mov eax, [rcx + 0x58]
		constexpr std::uint8_t kFormForced[] = { 0x8B, 0x41, 0x58 };
		// 0xE46011: mov ecx, 0x40
		constexpr std::uint8_t kItemSize[] = { 0xB9, 0x40, 0x00, 0x00, 0x00 };
		// 0xE46050: lea rcx, [rax + 8]
		constexpr std::uint8_t kItemNext[] = { 0x48, 0x8D, 0x48, 0x08 };
		// 0xE47DE8: mov [rdi + 0x20], ax
		constexpr std::uint8_t kItemFunction[] = { 0x66, 0x89, 0x47, 0x20 };
		// 0xE47DF0: mov [rdi + 0x28], rax
		constexpr std::uint8_t kItemParam[] = { 0x48, 0x89, 0x47, 0x28 };
		// 0xE47E09: mov [rdi + 0x38], al
		constexpr std::uint8_t kItemCompare[] = { 0x88, 0x47, 0x38 };
		// 0xE47E12: vmovss [rdi + 0x10], xmm0
		constexpr std::uint8_t kItemValue[] = { 0xC5, 0xFA, 0x11, 0x47, 0x10 };
		// 0xE479A0: shr eax, 5; cmp eax, 5
		constexpr std::uint8_t kComparison[] = { 0xC1, 0xE8, 0x05, 0x83, 0xF8, 0x05 };
		// 0xE47A05: vmovss xmm0, [rbp + 0x1D8]; vcomiss xmm0, xmm1; setae
		constexpr std::uint8_t kAtLeast[] = { 0xC5, 0xFA, 0x10, 0x85, 0xD8, 0x01, 0x00, 0x00, 0xC5, 0xF8, 0x2F, 0xC1, 0x0F, 0x93, 0x85, 0xC8, 0x01, 0x00, 0x00 };
		// 0xBF5DA3: mov r14, rdx
		constexpr std::uint8_t kSystemKeyword[] = { 0x4C, 0x8B, 0xF2 };
		// 0xBF5EA1: mov rdx, r14; call [rax + 8]
		constexpr std::uint8_t kSystemPointer[] = { 0x49, 0x8B, 0xD6, 0xFF, 0x50, 0x08 };
		// 0x5C8F10: cmp rax, rbx
		constexpr std::uint8_t kLocationFirst[] = { 0x48, 0x3B, 0xC3 };
		// 0x5C8F35: cmp [rax], rbx
		constexpr std::uint8_t kLocationNext[] = { 0x48, 0x39, 0x18 };
		// 0xE0689: mov dword [rsp + 0x12208], 0x1345: 0x1000 + 837
		constexpr std::uint8_t kFormFunction[] = { 0xC7, 0x84, 0x24, 0x08, 0x22, 0x01, 0x00, 0x45, 0x13, 0x00, 0x00 };
		// 0xE06EA: lea rax, 0xC06E00
		constexpr std::uint8_t kFormHandler[] = { 0x48, 0x8D, 0x05, 0x0F, 0x67, 0xB2, 0x00 };
		// 0xC06E16: mov rsi, r9; mov rdi, rdx; test rdx, rdx
		constexpr std::uint8_t kFormParam[] = { 0x49, 0x8B, 0xF1, 0x48, 0x8B, 0xFA, 0x48, 0x85, 0xD2 };
		// 0xC06E27: call 0x9E5A00
		constexpr std::uint8_t kFormAsked[] = { 0xE8, 0xD4, 0xEB, 0xDD, 0xFF };
		// 0xE17FA: mov dword [rsp + 0x12BA8], 0x135D: 0x1000 + 861
		constexpr std::uint8_t kDistanceFunction[] = { 0xC7, 0x84, 0x24, 0xA8, 0x2B, 0x01, 0x00, 0x5D, 0x13, 0x00, 0x00 };
		// 0xE1856: lea rax, 0xBF6620
		constexpr std::uint8_t kDistanceHandler[] = { 0x48, 0x8D, 0x05, 0xC3, 0x4D, 0xB1, 0x00 };
		// 0xBF6647: mov dword [r9], 0x7F7FFFFF: the highest float there is
		constexpr std::uint8_t kDistanceNone[] = { 0x41, 0xC7, 0x01, 0xFF, 0xFF, 0x7F, 0x7F };
	}

	const Range kPresenceRanges[kPresenceRangeCount] = {
		{ "the quota getter is the one that reads", 52295, 0x7C56A0, 0x35, sizeof(kReadGetter), kReadGetter },
		{ "a quota is the u32 at +0x54 of its component", 51294, 0x768260, 0x2D2, sizeof(kQuotaRead), kQuotaRead },
		{ "the engine asks slot +0x360 for it", 52299, 0x7C5880, 0x33, sizeof(kQuotaSlot), kQuotaSlot },
		{ "the children: their count at +0x70", 52231, 0x7C1010, 0x1F, sizeof(kTakeCount), kTakeCount },
		{ "and their array at +0x78", 52231, 0x7C1010, 0x29, sizeof(kTakeArray), kTakeArray },
		{ "a child that is taken out has no parent and no sibling", 52231, 0x7C1010, 0x13A, sizeof(kTakeLinks), kTakeLinks },
		{ "add a child: the same count and array", 52229, 0x7C0DC0, 0x24, sizeof(kAddArray), kAddArray },
		{ "an index of -1 means behind its sibling", 52229, 0x7C0DC0, 0x5A, sizeof(kAddBySibling), kAddBySibling },
		{ "it sets the links when no plugins are being loaded on this thread", 52229, 0x7C0DC0, 0x15F, sizeof(kAddLinks), kAddLinks },
		{ "its parent", 52229, 0x7C0DC0, 0x1EB, sizeof(kAddParent), kAddParent },
		{ "its sibling", 52229, 0x7C0DC0, 0x1FE, sizeof(kAddSibling), kAddSibling },
		{ "the plugin loader says that it runs", 46376, 0x5994A0, 0x75, sizeof(kLoadingSet), kLoadingSet },
		{ "it links the content tree", 46376, 0x5994A0, 0xA1C, sizeof(kLoaderLinks), kLoaderLinks },
		{ "and then says that it has ended", 46376, 0x5994A0, 0xAF5, sizeof(kLoadingClear), kLoadingClear },
		{ "the walk over the tree reads that count", 52236, 0x7C1260, 0x1A5, sizeof(kWalkCount), kWalkCount },
		{ "and that array", 52236, 0x7C1260, 0x1AE, sizeof(kWalkArray), kWalkArray },
		{ "the spacing of a branch is the global of its NAM2", 51294, 0x768260, 0x17D, sizeof(kSpacing), kSpacing },
		{ "block creation reads its body from the planet state", 99803, 0x18ABD60, 0x19B, sizeof(kBlockBody), kBlockBody },
		{ "it takes the lock of the site manager itself", 99803, 0x18ABD60, 0x279, sizeof(kBlockLock), kBlockLock },
		{ "a node's conditions at +0x60", 52241, 0x7C2A70, 0xC7, sizeof(kNodeConditions), kNodeConditions },
		{ "a condition form's at +0x38", 59092, 0x9E5410, 0x11A, sizeof(kFormConditions), kFormConditions },
		{ "and evaluated from there", 59094, 0x9E5A00, 0xB8, sizeof(kFormEvaluated), kFormEvaluated },
		{ "its forced result at +0x58", 59094, 0x9E5A00, 0x7, sizeof(kFormForced), kFormForced },
		{ "a condition has 0x40 bytes", 71417, 0xE45FC0, 0x51, sizeof(kItemSize), kItemSize },
		{ "the next one at +8", 71417, 0xE45FC0, 0x90, sizeof(kItemNext), kItemNext },
		{ "its function at +0x20", 71431, 0xE47D00, 0xE8, sizeof(kItemFunction), kItemFunction },
		{ "its first parameter at +0x28", 71431, 0xE47D00, 0xF0, sizeof(kItemParam), kItemParam },
		{ "its comparison and flags at +0x38", 71431, 0xE47D00, 0x109, sizeof(kItemCompare), kItemCompare },
		{ "its value at +0x10", 71431, 0xE47D00, 0x112, sizeof(kItemValue), kItemValue },
		{ "the comparison is the upper three bits", 71429, 0xE46D70, 0xC30, sizeof(kComparison), kComparison },
		{ "comparison 3 is >=", 71429, 0xE46D70, 0xC95, sizeof(kAtLeast), kAtLeast },
		{ "the system test takes its keyword", 65320, 0xBF5D90, 0x13, sizeof(kSystemKeyword), kSystemKeyword },
		{ "and hands it on as a pointer", 65320, 0xBF5D90, 0x111, sizeof(kSystemPointer), kSystemPointer },
		{ "the keyword test of a location compares pointers", 47081, 0x5C8ED0, 0x40, sizeof(kLocationFirst), kLocationFirst },
		{ "in its list too", 47081, 0x5C8ED0, 0x65, sizeof(kLocationNext), kLocationNext },
		{ "function 837 is registered", 7982, 0xBFD90, 0x208F9, sizeof(kFormFunction), kFormFunction },
		{ "with this handler", 7982, 0xBFD90, 0x2095A, sizeof(kFormHandler), kFormHandler },
		{ "which takes the condition form from the first parameter", 65638, 0xC06E00, 0x16, sizeof(kFormParam), kFormParam },
		{ "and evaluates it", 65638, 0xC06E00, 0x27, sizeof(kFormAsked), kFormAsked },
		{ "function 861 is registered", 7982, 0xBFD90, 0x21A6A, sizeof(kDistanceFunction), kDistanceFunction },
		{ "with its handler", 7982, 0xBFD90, 0x21AC6, sizeof(kDistanceHandler), kDistanceHandler },
		{ "whose answer starts at the highest number", 65325, 0xBF6620, 0x27, sizeof(kDistanceNone), kDistanceNone },
	};

	const RowSet kPresenceSet{ kPresenceRows, kPresenceRowCount, kPresenceRanges, kPresenceRangeCount };
}
