#pragma once
#include "GroupRows.h"
#include "Ledger.h"

#include <cstdint>

// The site ledger in the DLL: the engine's addresses, the thunks of groups S-sites and S-create, the two event sinks. The
// rules are in Ledger.h; the session of save/SaveSeats.cpp runs it.
namespace ls::sites
{
	// Data load, before the seats are written. `works`: every row of kSitesSet is good; else the ledger only carries a
	// file's sites along and the mode stays amnesty. `count`: the rows of kCountSet are good.
	Ledger* Start(std::uintptr_t base, void* dataHandler, bool works, bool count);
	// Data load, the seats are written: subscribes to the engine's events. `guarded`: group S-sites is installed. Without it
	// the two settings that make the engine delete by number are raised (5.6).
	void Open(bool guarded, bool saving);

	// --- the thunks (core/Thunks.cpp): any thread, the site manager's lock held by the engine ---
	Ledger::Word OnRemove(Ledger::OriginalFn original, Ledger::Word record, Removal route);       // P1 to P4
	Ledger::Word OnTest(Ledger::OriginalFn original, Ledger::Word instance);                      // P5, P6
	Ledger::Word OnQuestRemove(Ledger::OriginalFn original, Ledger::Word record);                 // P7
}
