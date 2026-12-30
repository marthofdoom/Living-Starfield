#include "Thunks.h"

#include "DataEpoch.h"
#include "Game.h"
#include "LandSeats.h"
#include "LoadGuard.h"
#include "Log.h"
#include "PresenceSeats.h"
#include "Ring.h"
#include "SaveSeats.h"
#include "SiteSeats.h"
#include "TravelSeats.h"

#include <Windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>

namespace ls::seats
{
	namespace
	{
		using Word = std::uintptr_t;  // one integer or pointer argument; only the callee of TT1 takes a float

		struct SeatEvent
		{
			std::uint32_t seat = 0;
			std::uint32_t tid = 0;
			Word          argument = 0;
			Word          result = 0;
			std::uint32_t site = 0;           // P1 to P7: form id of the instance worldspace, 0 = none
			double        position[2] = {};  // P1 to P4, P7: longitude, latitude (radians); TT1: the seconds, 0
			std::uint32_t epoch = 0;          // R1 and R2: the data epoch behind the thunk's work
			std::uint8_t  request = 0;        // and what the reset was asked for with
		};

		Word                    g_original[kSeatCount];
		const std::uint8_t* const volatile* g_mainObject = nullptr;
		std::atomic<bool>       g_live[kGroupCount];
		std::atomic<bool>       g_observe{ false };
		std::atomic<CreateFn>   g_created[kConsumerCount];
		Ring<SeatEvent, 4096>   g_events;
		std::uint64_t           g_dropsLogged = 0;
#ifdef LS_DEV_DENSITYTEST
		std::atomic<bool> g_watch{ false };
		SeenFn            g_seen = nullptr;  // the frame job only
		std::atomic<void (*)()> g_beforeDrain{ nullptr }, g_afterDrain{ nullptr };
		std::atomic<BlockBeforeFn> g_beforeBlock{ nullptr };
		std::atomic<BlockAfterFn>  g_afterBlock{ nullptr };
#endif

		constexpr bool TakesForm(std::uint32_t seat) { return seat == kP5 || seat == kP6; }  // CanRemove
		constexpr bool TakesRecord(std::uint32_t seat) { return seat >= kP1 && seat <= kP7 && !TakesForm(seat); }  // RemoveOne

		template <SeatIndex Seat>
		bool Live()
		{
			constexpr GroupIndex group = GroupOf(Seat);
			return g_live[group].load(std::memory_order_acquire);
		}

		// Before the call: RemoveOne clears the record's form, and CanRemove's form may be gone afterwards.
		SeatEvent Seen(SeatIndex seat, Word argument)
		{
			SeatEvent e;
			e.seat = seat;
			e.tid = GetCurrentThreadId();
			e.argument = argument;
			const void* form = TakesForm(seat) ? reinterpret_cast<const void*>(argument) : nullptr;
			if (TakesRecord(seat) && argument) {
				const auto* const record = reinterpret_cast<const std::uint8_t*>(argument);
				std::memcpy(e.position, record + game::kSite_Position, sizeof(e.position));
				form = game::At<const void*>(record, game::kSite_Form);
			}
			e.site = form ? game::At<std::uint32_t>(form, game::kForm_Id) : 0;
			return e;
		}

		std::uint64_t Qpc()
		{
			LARGE_INTEGER v;
			QueryPerformanceCounter(&v);
			return static_cast<std::uint64_t>(v.QuadPart);
		}

		// A result narrower than a register is passed back as the whole register, so nothing is lost either way.
		// An exception of the original unwinds through.
		template <SeatIndex Seat, class... Rest>
		Word PassThunk(Word first, Rest... rest)
		{
			const auto original = reinterpret_cast<Word (*)(Word, Rest...)>(g_original[Seat]);
			if (!Live<Seat>() || !g_observe.load(std::memory_order_relaxed)) {
				return original(first, rest...);
			}
			SeatEvent e = Seen(Seat, first);
			e.result = original(first, rest...);
			g_events.Push(e);
			return e.result;
		}

		// The two of group S-reset: rcx the data handler, rdx handed on as it is; the callers read no result.
		template <SeatIndex Seat>
		Word ResetThunk(Word dataHandler, Word second)
		{
			const auto original = reinterpret_cast<Word (*)(Word, Word)>(g_original[Seat]);
			if (!Live<Seat>()) {
				return original(dataHandler, second);
			}
			SeatEvent e = Seen(Seat, dataHandler);
			e.request = game::ResetRequest(g_mainObject);
			if constexpr (Seat == kR1) {
				g_dataEpoch.Before();
			}
			e.result = original(dataHandler, second);
			if constexpr (Seat == kR2) {
				g_dataEpoch.After();
			}
			e.epoch = g_dataEpoch.Epoch();
			bool note = g_observe.load(std::memory_order_relaxed);
#ifdef LS_DEV_DENSITYTEST
			note = true;  // rare, and the runs of 12.3 look for it
#endif
			if (note) {
				g_events.Push(e);
			}
			return e.result;
		}

		// The three of group S-save.
		template <SeatIndex Seat>
		bool SaveWork()
		{
			return Live<Seat>() && !g_observe.load(std::memory_order_relaxed);
		}
		Word SaveThunk(Word manager)
		{
			if (!SaveWork<kSV1>()) {
				return PassThunk<kSV1>(manager);
			}
			save::OnSave();
			return reinterpret_cast<Word (*)(Word)>(g_original[kSV1])(manager);
		}
		Word ReadSaveThunk(Word a, Word b, Word c, Word d)
		{
			if (!SaveWork<kLD2>()) {
				return PassThunk<kLD2>(a, b, c, d);
			}
			return save::GuardedLoad(reinterpret_cast<save::LoadReadFn>(g_original[kLD2]), &save::OnLoad, &save::OnLoadFailed, a, b, c, d);
		}
		Word AfterLoadThunk(Word manager, Word flag)
		{
			if (!SaveWork<kLD1>()) {
				return PassThunk<kLD1>(manager, flag);
			}
			return save::FinishedLoad(reinterpret_cast<Word (*)(Word, Word)>(g_original[kLD1]), &save::OnLoadDone, manager, flag);
		}

		// Groups S-sites (RemoveOne, CanRemove).
		constexpr sites::Removal RouteOf(SeatIndex seat)
		{
			switch (seat) {
			case kP1: return sites::kRemoval_Count;
			case kP2: return sites::kRemoval_Unload;
			case kP3: return sites::kRemoval_NeverVisited;
			case kP4: return sites::kRemoval_Old;
			default: return sites::kRemoval_Quest;
			}
		}
		template <SeatIndex Seat>
		Word SiteThunk(Word argument)
		{
			if (!Live<Seat>() || g_observe.load(std::memory_order_relaxed)) {
				return PassThunk<Seat>(argument);
			}
			const auto original = reinterpret_cast<Word (*)(Word)>(g_original[Seat]);
#ifdef LS_DEV_DENSITYTEST
			if (g_watch.load(std::memory_order_relaxed)) {
				SeatEvent e = Seen(Seat, argument);
				e.result = TakesForm(Seat) ? sites::OnTest(original, argument) :
				                             (Seat == kP7 ? sites::OnQuestRemove(original, argument) : sites::OnRemove(original, argument, RouteOf(Seat)));
				g_events.Push(e);
				return e.result;
			}
#endif
			if constexpr (TakesForm(Seat)) {
				return sites::OnTest(original, argument);
			} else if constexpr (Seat == kP7) {
				return sites::OnQuestRemove(original, argument);
			} else {
				return sites::OnRemove(original, argument, RouteOf(Seat));
			}
		}

		// CreateSite, 11 pointer-sized arguments (it reads its 5th to 11th from the stack and no float register at entry:
		// 0x18AB8D0 to 0x18AB8FC). ecx body id, r8 source worldspace, r9 16 bytes.
		template <SeatIndex Seat, char Route>
		Word CreateThunk(Word a1, Word a2, Word a3, Word a4, Word a5, Word a6, Word a7, Word a8, Word a9, Word a10, Word a11)
		{
			const auto original = reinterpret_cast<Word (*)(Word, Word, Word, Word, Word, Word, Word, Word, Word, Word, Word)>(g_original[Seat]);
			const bool     live = Live<Seat>();
			const bool     observe = live && g_observe.load(std::memory_order_relaxed);
			CreateFn       created[kConsumerCount] = {};
			bool           any = false;
			for (std::uint32_t i = 0; live && i < kConsumerCount; ++i) {
				created[i] = g_created[i].load(std::memory_order_acquire);
				any = any || created[i];
			}
			SeatEvent      seen;
			if (observe) {
				seen = Seen(Seat, a1);
			}
			const auto note = [&](Word result) {
				if (observe) {
					seen.result = result;
					g_events.Push(seen);
				}
				return result;
			};
			if (!any) {
				return note(original(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11));
			}
			SiteCreated e;
			e.route = Route;
			e.planet = static_cast<std::uint32_t>(a1);
			if (a3) {
				std::memcpy(&e.src, reinterpret_cast<const void*>(a3 + 0x28), 4);
			}
			if (a4) {
				std::memcpy(e.raw, reinterpret_cast<const void*>(a4), 16);
				e.haveRaw = 1;
			}
			e.node = a7;
			e.qpc0 = Qpc();
			const Word result = original(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
			e.qpc1 = Qpc();
			if (result && result != a3) {
				e.resultKind = 2;
				std::memcpy(&e.result, reinterpret_cast<const void*>(result + 0x28), 4);
			} else {
				e.resultKind = result ? 1 : 0;
			}
			for (const CreateFn each : created) {
				if (each) {
					each(e);
				}
			}
			return note(result);
		}

		// The calendar's advance takes its seconds in xmm1 (0x18778FF) and returns nothing.
		void FlightThunk(Word calendar, float seconds)
		{
			const auto original = reinterpret_cast<void (*)(Word, float)>(g_original[kTT1]);
			if (Live<kTT1>()) {
				travel::OnFlightCharged(GetCurrentThreadId());
				if (g_observe.load(std::memory_order_relaxed)) {
					SeatEvent e = Seen(kTT1, calendar);
					e.position[0] = seconds;
					g_events.Push(e);
				}
			}
			original(calendar, seconds);
		}
		Word JumpThunk(Word ship)
		{
			if (!Live<kTT2>()) {
				return PassThunk<kTT2>(ship);
			}
			const travel::Plotted before = travel::BeforeJump();
			const Word            result = PassThunk<kTT2>(ship);
			travel::AfterJump(before, GetCurrentThreadId());
			return result;
		}
		// The star map sends the player off (TT3 to TT6). Integer and pointer arguments only, the fifth and sixth on the stack.
		Word PlaceThunk(Word slot, Word request)  // TT6
		{
			if (Live<kTT6>() && *reinterpret_cast<const std::uint8_t*>(request + game::kRequest_ByPlayer) != 0) {
				travel::OnMapTrip(GetCurrentThreadId());
			}
			return PassThunk<kTT6>(slot, request);
		}
		template <SeatIndex Seat, class... Rest>
		Word MapThunk(Word first, Rest... rest)
		{
			if (Live<Seat>()) {
				travel::OnMapTrip(GetCurrentThreadId());
			}
			return PassThunk<Seat>(first, rest...);
		}

		// Block creation: a landing area is made, on a worker thread. The caller does not read the result (0x76E18F).
		Word BlockThunk(Word manager, Word request)
		{
			const auto original = reinterpret_cast<Word (*)(Word, Word)>(g_original[kT1]);
			if (!Live<kT1>()) {
				return original(manager, request);
			}
#ifdef LS_DEV_DENSITYTEST
			const auto  before = g_beforeBlock.load(std::memory_order_acquire);
			void* const kept = before ? before() : nullptr;
#endif
			const Word result = g_observe.load(std::memory_order_relaxed) ? PassThunk<kT1>(manager, request) : presence::OnBlock(original, manager, request);
#ifdef LS_DEV_DENSITYTEST
			if (before) {
				g_afterBlock.load(std::memory_order_acquire)(kept);
			}
#endif
			return result;
		}

		// The pass's call of the console queue drain, where a typed `cow` runs the landing call. The drain runs first; then a trip to
		// a site that is asked for. No event in observe mode: it runs in every pass. The caller does not read the result (0x188632C).
		Word DrainThunk(Word console)
		{
			const auto original = reinterpret_cast<Word (*)(Word)>(g_original[kT5]);
			if (!Live<kT5>()) {
				return original(console);
			}
#ifdef LS_DEV_DENSITYTEST
			if (const auto before = g_beforeDrain.load(std::memory_order_acquire)) {
				before();
			}
#endif
			const Word result = original(console);
			if (!g_observe.load(std::memory_order_relaxed)) {
				travel::OnDrain(GetCurrentThreadId());
			}
#ifdef LS_DEV_DENSITYTEST
			if (const auto after = g_afterDrain.load(std::memory_order_acquire)) {
				after();
			}
#endif
			return result;
		}
	}

	// The argument lists were read at each callee's entry (Docs/PLAN-STARTER.md 4.1).
	void* ThunkOf(SeatIndex seat)
	{
		switch (seat) {
		case kR1: return reinterpret_cast<void*>(&ResetThunk<kR1>);  // rcx the data handler
		case kR2: return reinterpret_cast<void*>(&ResetThunk<kR2>);
		case kSV1: return reinterpret_cast<void*>(&SaveThunk);       // rcx
		case kLD2: return reinterpret_cast<void*>(&ReadSaveThunk);  // rcx, rdx, r8b, r9b -> al
		case kLD1: return reinterpret_cast<void*>(&AfterLoadThunk);  // rcx, dl
		case kP1: return reinterpret_cast<void*>(&SiteThunk<kP1>);  // rcx the site record -> al
		case kP2: return reinterpret_cast<void*>(&SiteThunk<kP2>);
		case kP3: return reinterpret_cast<void*>(&SiteThunk<kP3>);
		case kP4: return reinterpret_cast<void*>(&SiteThunk<kP4>);
		case kP5: return reinterpret_cast<void*>(&SiteThunk<kP5>);  // rcx the instance form, may be null -> al
		case kP6: return reinterpret_cast<void*>(&SiteThunk<kP6>);
		case kP7: return reinterpret_cast<void*>(&SiteThunk<kP7>);
		case kT2: return reinterpret_cast<void*>(&CreateThunk<kT2, sites::kRoute_Block>);
		case kT3: return reinterpret_cast<void*>(&CreateThunk<kT3, sites::kRoute_Scan>);
		case kT4: return reinterpret_cast<void*>(&CreateThunk<kT4, sites::kRoute_Arrival>);
		case kTT1: return reinterpret_cast<void*>(&FlightThunk);  // rcx, xmm1
		case kTT2: return reinterpret_cast<void*>(&JumpThunk);    // rcx the ship's part
		case kTT3: return reinterpret_cast<void*>(&MapThunk<kTT3, Word>);  // rcx the player's slot, rdx the request -> rax
		case kTT4: return reinterpret_cast<void*>(&MapThunk<kTT4, Word>);
		case kTT5: return reinterpret_cast<void*>(&MapThunk<kTT5, Word, Word, Word, Word, Word>);  // rcx out, edx, r8, r9d, u8, i32 -> rax
		case kTT6: return reinterpret_cast<void*>(&PlaceThunk);  // rcx the player's slot, rdx the request
		case kT5: return reinterpret_cast<void*>(&DrainThunk);  // rcx the console object
		case kT1: return reinterpret_cast<void*>(&BlockThunk);  // rcx the manager, rdx the request
		default: return nullptr;
		}
	}

	void ResetThunks(std::uintptr_t base)
	{
		for (auto& live : g_live) {
			live.store(false, std::memory_order_release);
		}
		g_observe.store(false, std::memory_order_relaxed);
		for (auto& created : g_created) {
			created.store(nullptr, std::memory_order_relaxed);
		}
		g_events.Reset();
		g_dropsLogged = 0;
		g_mainObject = reinterpret_cast<const std::uint8_t* const volatile*>(base + kChecks[kData_MainObject].At());
#ifdef LS_DEV_DENSITYTEST
		SubscribeDrain(nullptr, nullptr);
		SubscribeBlock(nullptr, nullptr);
#endif
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			g_original[i] = base + kSeats[i].targetRva;
		}
	}

	void SubscribeCreate(CreateConsumer consumer, CreateFn subscriber) { g_created[consumer].store(subscriber, std::memory_order_release); }
	void SetLive(GroupIndex group, bool live) { g_live[group].store(live, std::memory_order_release); }
	void SetObserve(bool on) { g_observe.store(on, std::memory_order_relaxed); }
	bool Observing() { return g_observe.load(std::memory_order_relaxed); }
#ifdef LS_DEV_DENSITYTEST
	void SetWatch(bool on) { g_watch.store(on, std::memory_order_relaxed); }
	void SubscribeDrain(void (*before)(), void (*after)())
	{
		g_beforeDrain.store(before, std::memory_order_release);
		g_afterDrain.store(after, std::memory_order_release);
	}
	void SubscribeBlock(BlockBeforeFn before, BlockAfterFn after)
	{
		if (after) {
			g_afterBlock.store(after, std::memory_order_release);  // stays when it is taken back: a call may be under way
		}
		g_beforeBlock.store(before, std::memory_order_release);
	}
	void SetSeen(SeenFn reader) { g_seen = reader; }
#endif

	void LogObserved(std::uint32_t mainThreadId)
	{
		SeatEvent e;
		while (g_events.Pop(e)) {
#ifdef LS_DEV_DENSITYTEST
			if (g_seen && e.seat >= kP1 && e.seat <= kP7) {
				g_seen(static_cast<SeatIndex>(e.seat), e.site, (e.result & 0xFF) != 0);
			}
#endif
			char site[80] = "";
			if (TakesRecord(e.seat)) {
				std::snprintf(site, sizeof(site), " site=%08X lon=%.6f lat=%.6f", e.site, e.position[0], e.position[1]);
			} else if (TakesForm(e.seat)) {
				std::snprintf(site, sizeof(site), " site=%08X", e.site);
			} else if (e.seat == kTT1) {
				std::snprintf(site, sizeof(site), " seconds=%.3f", e.position[0]);
			} else if (e.seat == kR1 || e.seat == kR2) {
				std::snprintf(site, sizeof(site), " request=%02X epoch=%u", e.request, e.epoch);
			}
			log::Line("LS seat %s tid=%u main=%u arg=%llX result=%llX%s", kSeats[e.seat].name, e.tid, e.tid == mainThreadId ? 1u : 0u,
				static_cast<unsigned long long>(e.argument), static_cast<unsigned long long>(e.result), site);
		}
		if (const std::uint64_t dropped = g_events.Dropped(); dropped != g_dropsLogged) {
			g_dropsLogged = dropped;
			log::Line("LS seat events dropped=%llu", static_cast<unsigned long long>(dropped));
		}
	}
}
