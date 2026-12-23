#include "Thunks.h"

#include "Log.h"
#include "Ring.h"

#include <Windows.h>

#include <atomic>
#include <cstring>

namespace ls::seats
{
	namespace
	{
		using Word = std::uintptr_t;  // one integer or pointer argument; no seat's callee takes a float

		struct SeatEvent
		{
			std::uint32_t seat = 0;
			std::uint32_t tid = 0;
			Word          argument = 0;
			Word          result = 0;
		};

		Word                    g_original[kSeatCount];
		std::atomic<bool>       g_observe{ false };
		std::atomic<CreateFn>   g_created{ nullptr };
		Ring<SeatEvent, 4096>   g_events;
		std::uint64_t           g_dropsLogged = 0;

		void Note(SeatIndex seat, Word argument, Word result)
		{
			if (g_observe.load(std::memory_order_relaxed)) {
				g_events.Push({ seat, GetCurrentThreadId(), argument, result });
			}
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
			const Word result = reinterpret_cast<Word (*)(Word, Rest...)>(g_original[Seat])(first, rest...);
			Note(Seat, first, result);
			return result;
		}

		// CreateSite, 11 pointer-sized arguments (it reads its 5th to 11th from the stack and no float register at entry:
		// 0x18AB8D0 to 0x18AB8FC). ecx body id, r8 source worldspace, r9 16 bytes.
		template <SeatIndex Seat, char Route>
		Word CreateThunk(Word a1, Word a2, Word a3, Word a4, Word a5, Word a6, Word a7, Word a8, Word a9, Word a10, Word a11)
		{
			const auto original = reinterpret_cast<Word (*)(Word, Word, Word, Word, Word, Word, Word, Word, Word, Word, Word)>(g_original[Seat]);
			const CreateFn created = g_created.load(std::memory_order_acquire);
			if (!created) {
				const Word result = original(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
				Note(Seat, a1, result);
				return result;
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
			e.qpc0 = Qpc();
			const Word result = original(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
			e.qpc1 = Qpc();
			if (result && result != a3) {
				e.resultKind = 2;
				std::memcpy(&e.result, reinterpret_cast<const void*>(result + 0x28), 4);
			} else {
				e.resultKind = result ? 1 : 0;
			}
			created(e);
			Note(Seat, a1, result);
			return result;
		}
	}

	// The argument lists were read at each callee's entry (Docs/PLAN-STARTER.md 4.1).
	void* ThunkOf(SeatIndex seat)
	{
		switch (seat) {
		case kSV1: return reinterpret_cast<void*>(&PassThunk<kSV1>);                    // rcx
		case kLD2: return reinterpret_cast<void*>(&PassThunk<kLD2, Word, Word, Word>);  // rcx, rdx, r8b, r9b -> al
		case kLD1: return reinterpret_cast<void*>(&PassThunk<kLD1, Word>);              // rcx, dl
		case kP1: return reinterpret_cast<void*>(&PassThunk<kP1>);                      // rcx the site record -> al
		case kP2: return reinterpret_cast<void*>(&PassThunk<kP2>);
		case kP3: return reinterpret_cast<void*>(&PassThunk<kP3>);
		case kP4: return reinterpret_cast<void*>(&PassThunk<kP4>);
		case kP5: return reinterpret_cast<void*>(&PassThunk<kP5>);  // rcx the instance form, may be null -> al
		case kP6: return reinterpret_cast<void*>(&PassThunk<kP6>);
		case kP7: return reinterpret_cast<void*>(&PassThunk<kP7>);
		case kT2: return reinterpret_cast<void*>(&CreateThunk<kT2, 'B'>);
		case kT3: return reinterpret_cast<void*>(&CreateThunk<kT3, 'S'>);
		case kT4: return reinterpret_cast<void*>(&CreateThunk<kT4, 'L'>);
		default: return nullptr;
		}
	}

	void ResetThunks(std::uintptr_t base)
	{
		g_observe.store(false, std::memory_order_relaxed);
		g_created.store(nullptr, std::memory_order_relaxed);
		g_events.Reset();
		g_dropsLogged = 0;
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			g_original[i] = base + kSeats[i].targetRva;
		}
	}

	void SubscribeCreate(CreateFn subscriber) { g_created.store(subscriber, std::memory_order_release); }
	void SetObserve(bool on) { g_observe.store(on, std::memory_order_relaxed); }

	void LogObserved(std::uint32_t mainThreadId)
	{
		SeatEvent e;
		while (g_events.Pop(e)) {
			log::Line("LS seat %s tid=%u main=%u arg=%llX result=%llX", kSeats[e.seat].name, e.tid, e.tid == mainThreadId ? 1u : 0u,
				static_cast<unsigned long long>(e.argument), static_cast<unsigned long long>(e.result));
		}
		if (const std::uint64_t dropped = g_events.Dropped(); dropped != g_dropsLogged) {
			g_dropsLogged = dropped;
			log::Line("LS seat events dropped=%llu", static_cast<unsigned long long>(dropped));
		}
	}
}
