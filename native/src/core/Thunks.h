#pragma once
#include "SeatTable.h"

// The thunks behind the seats of SeatTable.h. Every thunk calls its original once with every argument and returns its
// result unchanged. In this stage (W3) only those of group S-save do more: SV1 writes the per-save file before the
// original, LD2 and LD1 count the load (save/SaveSeats.h). The others run on any thread, some of them under the site
// manager's write lock: no lock, no allocation, no log line, no call into the engine or SFSE.
namespace ls::seats
{
	// Before any seat is written: where the originals are; no subscriber, observe mode off.
	void  ResetThunks(std::uintptr_t base);
	void* ThunkOf(SeatIndex seat);  // null for a seat without one

	// Set after the last seat of a group is written and read back, clear before any seat of it is undone. A thunk of a group
	// that is not live calls its original and does nothing else: of a half-written group some seats lead here.
	void SetLive(GroupIndex group, bool live);

	// One finished CreateSite call (T2 to T4).
	struct SiteCreated
	{
		char          route = 0;       // 'B' T2, 'S' T3, 'L' T4
		std::uint8_t  resultKind = 0;  // 0 null (no site), 1 the source itself (no instance), 2 an instance
		std::uint8_t  haveRaw = 0;
		std::uint32_t planet = 0;  // body id
		std::uint32_t src = 0;     // form id of the source worldspace (the layout), 0 = none
		std::uint32_t result = 0;  // form id of the instance, for resultKind 2
		std::uint64_t qpc0 = 0, qpc1 = 0;
		std::uint8_t  raw[16] = {};  // longitude, latitude (radians, doubles)
	};
	// Called on the thread that created the site, after the call. The rules above hold for it too. Null = nobody.
	using CreateFn = void (*)(const SiteCreated& event);
	void SubscribeCreate(CreateFn subscriber);

	// Observe mode (off unless the dev build's test ini asks for it): every thunk calls its original, does none of its own
	// work, and leaves an event; LogObserved, called in the frame job, writes them as `LS seat` lines. P1 to P7 carry the
	// site: the form id of its instance worldspace, and for P1 to P4 and P7 its longitude and latitude.
	void SetObserve(bool on);
	bool Observing();
	void LogObserved(std::uint32_t mainThreadId);
}
