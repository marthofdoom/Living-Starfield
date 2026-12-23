#pragma once
#include "GroupRows.h"
#include "Session.h"

#include <cstdint>
#include <string>

// The per-save file in the DLL: the engine's folder and clock, the worker that keeps the files few, and what the thunks of
// group S-save (core/Thunks.cpp) and the frame job (Main.cpp) call. The rules are in Session.h.
namespace ls::save
{
	// Data load, before the seats are written: looks up the five globals. False: `why`.
	bool Start(std::uintptr_t base, game::LookupFormFn lookup, std::uint8_t fileIndex, sites::Ledger* ledger, spine::Spine* spine, const char*& why);
	// Data load, the group is installed: deletes unfinished files of the last session and starts the worker.
	void Open();

	// --- the thunks. No log line: what happened goes through a ring to LogEvents. No exception leaves them. ---
	void OnSave();        // seat SV1, before the original
	void OnLoad();        // seat LD2, before the original
	void OnLoadFailed();  // seat LD2, the original answered false or was left by an exception
	void OnLoadDone();    // seat LD1, after the original

	// --- the site thunks and event sinks, any thread ---
	bool Amnesty();  // also while a load is open

	// --- the frame job ---
	bool          LoadOpen();
	std::uint32_t LoadsStarted();
	std::uint32_t States();                      // Session::States
	void          LogEvents(std::uint32_t mainThreadId);
	void          Frame();                       // only while the group is installed
	void          SetOptions(std::string text);
	void          GiveUp();                      // the frame job has failed and will not run again
	void          LogCampaign();
}
