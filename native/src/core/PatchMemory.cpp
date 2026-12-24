#include "Patch.h"

#include <Windows.h>
#include <intrin.h>

#include <cstdio>
#include <cstring>

namespace ls::patch
{
	bool ReplaceBytes(void* address, const void* expected, const void* replacement, std::size_t size, std::uintptr_t imageBase)
	{
		const auto at = reinterpret_cast<std::uintptr_t>(address);
		if (at >= imageBase && at - imageBase < 0xFFFFFFFFu &&
			TouchesForbiddenSlot(static_cast<std::uint32_t>(at - imageBase), static_cast<std::uint32_t>(size))) {
			return false;
		}
		if (std::memcmp(address, expected, size) != 0) {
			return false;
		}
		// Only the bytes that differ are stored (for an E8 rel32 seat: the rel32, never the E8), all in one locked store.
		std::size_t       first = 0;
		const std::size_t count = ChangedSpan(expected, replacement, size, first);
		if (count == 0) {
			return true;
		}
		const std::uintptr_t from = at + first;
		const std::uintptr_t window = AtomicWindow(from, count);
		if (window == ~std::uintptr_t{ 0 }) {
			return false;
		}

		DWORD oldProtect = 0;
		if (!VirtualProtect(reinterpret_cast<void*>(window), 8, PAGE_EXECUTE_READWRITE, &oldProtect)) {
			return false;
		}
		auto* const target = reinterpret_cast<volatile long long*>(window);
		long long   before;
		std::memcpy(&before, reinterpret_cast<const void*>(window), sizeof(before));
		long long after = before;
		std::memcpy(reinterpret_cast<std::uint8_t*>(&after) + (from - window), static_cast<const std::uint8_t*>(replacement) + first, count);
		const bool written = _InterlockedCompareExchange64(target, after, before) == before;
		DWORD      ignored = 0;
		VirtualProtect(reinterpret_cast<void*>(window), 8, oldProtect, &ignored);
		FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(window), 8);
		return written && std::memcmp(address, replacement, size) == 0;
	}

	bool IsWritableCode(const void* address, std::size_t size)
	{
		MEMORY_BASIC_INFORMATION info{};
		if (!address || !VirtualQuery(address, &info, sizeof(info))) {
			return false;
		}
		const auto end = reinterpret_cast<std::uintptr_t>(address) + size;
		const auto regionEnd = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
		const DWORD protect = info.Protect & 0xFF;
		return info.State == MEM_COMMIT && (protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY) && end <= regionEnd;
	}

	bool IsCode(const void* address)
	{
		MEMORY_BASIC_INFORMATION info{};
		if (!address || !VirtualQuery(address, &info, sizeof(info))) {
			return false;
		}
		constexpr DWORD kExecute = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
		return info.State == MEM_COMMIT && (info.Protect & kExecute) != 0 && (info.Protect & PAGE_GUARD) == 0;
	}

	bool ModuleOf(const void* address, char* name, std::size_t size)
	{
		HMODULE module = nullptr;
		wchar_t path[MAX_PATH] = {};
		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<const wchar_t*>(address), &module) || !module) {
			return false;
		}
		// Of a longer path the start would be left, which names nothing.
		const DWORD    length = GetModuleFileNameW(module, path, MAX_PATH);
		const wchar_t* file = path;
		for (const wchar_t* p = path; *p; ++p) {
			file = *p == L'\\' || *p == L'/' ? p + 1 : file;
		}
		char        ascii[80] = "?";
		std::size_t n = 0;
		for (; length != 0 && length < MAX_PATH && file[n] && n + 1 < sizeof(ascii); ++n) {
			ascii[n] = file[n] >= L' ' && file[n] < 127 ? static_cast<char>(file[n]) : '?';
			ascii[n + 1] = 0;
		}
		std::snprintf(name, size, "%s+0x%llX", ascii, static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(address) - reinterpret_cast<std::uintptr_t>(module)));
		return true;
	}

	bool IsOurs(const void* address)
	{
		MEMORY_BASIC_INFORMATION there{}, here{};
		static const char        kHere = 0;
		return VirtualQuery(address, &there, sizeof(there)) && VirtualQuery(&kHere, &here, sizeof(here)) && there.State == MEM_COMMIT && there.AllocationBase == here.AllocationBase;
	}
}
