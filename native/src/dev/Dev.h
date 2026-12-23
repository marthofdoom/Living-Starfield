#pragma once
// Dev build only (LS_DEV_DENSITYTEST): the density breaking-point test of Docs/PLAN-DENSITY-CHANCES.md 6. Never shipped:
// build.sh builds it into build/msvc-dev and proves the release translation units hold nothing of it.
#include "Apply.h"
#include "Checks.h"
#include "LoadWatch.h"

#include "PluginAPI.h"

#include <cstdint>
#include <string>

namespace ls::dev
{
	// Load: the observer seats T1 to T4b, T5, the console route and the landing call, id -> RVA -> bytes -> call target.
	// One line each.
	bool Verify(const AddressLibrary& library, const ImageView& image, bool quiet);
	// Load: branch pool entries and the planned writes. False: nothing will be patched.
	bool Plan(const SFSETrampolineInterface* trampoline, PluginHandle handle, std::uintptr_t base);
	// Data load, after Verify ran again: all six seats or none. Returns how many are installed; on a failed write it
	// undoes the earlier seats and calls Disarm.
	std::uint32_t Install();
	// Data load, when Verify failed again or a seat could not be written: forgets the planned seats and the console
	// route and the landing route, so nothing of the density test calls into the game (the automated run then fails at its
	// first tick, logged). `why` ends the `LS dev REFUSED` line.
	void Disarm(const char* why);

	// Data/SFSE/Plugins/LivingStarfield-test.ini (DensityTest.cpp). Without it the dev DLL behaves as the release.
	void ReadIni(const std::wstring& gameFolder, std::uintptr_t base);

	// The frame job, every gated run, before the poll: drains the ring into DT lines, frame and memory windows, steps,
	// and the automated run (AutoRun.cpp).
	void OnFrame(std::uint64_t runs, std::uint64_t ms, std::uint32_t mainTid);
	void OnLoadSeen(swl::LoadSeen seen, std::uint64_t ms);
	// The current step's density targets, or null (no ini, or no step started yet: then the sliders apply).
	const apply::DensityOverride* Override();
	// Check C2: `LS found` at every poll for 10 s after a stall or a load.
	bool LogFound(std::uint64_t ms);
	// After each poll: prints `DT step ready` once per step when every target is in memory.
	void AfterPoll(bool onTarget, std::uint64_t ms);
}
