#pragma once
#include "SeatTable.h"

// The thunks behind the seats of SeatTable.h. Every thunk calls its original once with every argument and returns its
// result unchanged, but for the guards. R1 and R2 count the data epoch (core/DataEpoch.h), in observe mode too; they run on
// the thread of the reset, in the middle of the engine's teardown: no lock, no allocation, no log line. SV1 writes the per-save file before the original, LD2 and LD1 count the load
// (save/SaveSeats.h). P1 to P6 answer "no" for a site the ledger keeps, without calling the original, and P7 watches
// (sites/SiteSeats.h); T2 to T4 report the new site; TT1 to TT6
// tell travel time of a flight, a jump and a trip from the star map (travel/TravelSeats.h), in observe mode too: they only
// watch. T1 sets the quotas of the branches for the body and lets the engine make its landing area (presence/PresenceSeats.h). T5 runs the landing of a trip to a site behind the console queue drain (travel/LandSeats.h), on the engine main thread and
// with no lock held: it may log. Those of the sites run on any thread, most of them under the site manager's lock: no lock, no allocation, no log line, no call into the engine beside the original.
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
		std::uintptr_t node = 0;   // the content node (leaf) it was made for: a number, nobody reads through it
		std::uint64_t qpc0 = 0, qpc1 = 0;
		std::uint8_t  raw[16] = {};  // longitude, latitude (radians, doubles)
	};
	// Called on the thread that created the site, after the call. The rules above hold for it too. Null = nobody.
	using CreateFn = void (*)(const SiteCreated& event);
	enum CreateConsumer : std::uint32_t
	{
		kConsumer_Ledger = 0,
		kConsumer_Dev,  // the density test
		kConsumerCount
	};
	void SubscribeCreate(CreateConsumer consumer, CreateFn subscriber);

	// Observe mode (off unless the dev build's test ini asks for it): every thunk calls its original, does none of its own
	// work, and leaves an event; LogObserved, called in the frame job, writes them as `LS seat` lines. P1 to P7 carry the
	// site: the form id of its instance worldspace, and for P1 to P4 and P7 its longitude and latitude. TT1 carries the real
	// seconds the engine hands to the calendar.
	void SetObserve(bool on);
	bool Observing();
	void LogObserved(std::uint32_t mainThreadId);

#ifdef LS_DEV_DENSITYTEST
	// T5, every run of the drain, observe mode or not: before the original and behind it. Null = nobody.
	void SubscribeDrain(void (*before)(), void (*after)());
	// T1, every call, observe mode or not: around everything this plugin does there, on the calling thread. `after` gets what `before`
	// gave. Both or neither.
	using BlockBeforeFn = void* (*)();
	using BlockAfterFn = void (*)(void* kept);
	void SubscribeBlock(BlockBeforeFn before, BlockAfterFn after);
	// Watch mode: P1 to P7 work as in the release and leave the same events as in observe mode, with the guards' answer as the
	// result. The reader gets every event of both modes in LogObserved, before its line.
	void SetWatch(bool on);
	using SeenFn = void (*)(SeatIndex seat, std::uint32_t site, bool removed);
	void SetSeen(SeenFn reader);
#endif
}
