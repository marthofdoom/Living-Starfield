#pragma once
#include "GroupRows.h"
#include "Ledger.h"
#include "MapView.h"

#include <cstdint>

// The site ledger in the DLL: the engine's addresses, the thunks of groups S-sites and S-create, the two event sinks. The
// rules are in Ledger.h; the session of save/SaveSeats.cpp runs it.
namespace ls::sites
{
	// Data load, before the seats are written. `works`: every row of kSitesSet is good; else the ledger only carries a
	// file's sites along and the mode stays amnesty. `count`: the rows of kCountSet are good. `markers`: those of kMarkerSet.
	Ledger* Start(std::uintptr_t base, void* dataHandler, bool works, bool count, bool markers);
	// Data load, after Start: the view for the map screen (MapView.h). Its Want and Latest are for any thread.
	MapSource& Map();
	// Data load, the seats are written: subscribes to the engine's events. `guarded`: group S-sites is installed. Without it
	// the two settings that make the engine delete by number are raised (5.6).
	void Open(bool guarded, bool saving);

	// --- the thunks (core/Thunks.cpp): any thread, the site manager's lock held by the engine ---
	Ledger::Word OnRemove(Ledger::OriginalFn original, Ledger::Word record, Removal route);       // P1 to P4
	Ledger::Word OnTest(Ledger::OriginalFn original, Ledger::Word instance);                      // P5, P6
	Ledger::Word OnQuestRemove(Ledger::OriginalFn original, Ledger::Word record);                 // P7

#ifdef LS_DEV_DENSITYTEST
	// For the game session of the dev build (Docs/PLAN-STARTER.md 12.2). The frame job, after Start.
	Ledger&       DevLedger();
	const Engine* DevEngine();  // null: the ledger has no engine in this session
	// Adds a sink of the caller's to each of the two marker events, beside the ledger's own. False: Open has added none.
	bool DevAddSinks(void* discovered, void* scanned);
#endif
}
