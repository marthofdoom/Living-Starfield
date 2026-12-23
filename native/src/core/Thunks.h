#pragma once
#include "SeatTable.h"

// The thunks behind the seats of SeatTable.h. In this stage (W2) every thunk calls its original with every argument and
// returns its result unchanged. They run on any thread, some of them under the site manager's write lock: no lock, no
// allocation, no log line, no call into the engine or SFSE.
namespace ls::seats
{
	// Before any seat is written: where the originals are; no subscriber, observe mode off.
	void  ResetThunks(std::uintptr_t base);
	void* ThunkOf(SeatIndex seat);  // null for a seat without one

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

	// Observe mode (off unless the dev build's test ini asks for it): every call through a seat also leaves an event;
	// LogObserved, called in the frame job, writes them as `LS seat` lines.
	void SetObserve(bool on);
	void LogObserved(std::uint32_t mainThreadId);
}
