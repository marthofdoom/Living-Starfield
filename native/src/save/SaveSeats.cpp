#include "SaveSeats.h"

#include "DataEpoch.h"
#include "Log.h"
#include "Notice.h"
#include "Ring.h"
#include "SaveFiles.h"
#include "Version.h"

#include <Windows.h>
#include <bcrypt.h>

#include <algorithm>

namespace ls::save
{
	namespace
	{
		struct Event
		{
			enum class Kind : std::uint8_t
			{
				LoadBegin,
				LoadEnd,
				LoadFailed,
				Save,
				SaveThrew,
				Retained,
			} kind = Kind::LoadBegin;
			SaveReport::What what = SaveReport::What::NotInStep;
			std::uint32_t    tid = 0;
			std::uint32_t    seq = 0, key = 0, bytes = 0, error = 0;
			std::uint64_t    serializeUs = 0, writeUs = 0, flushUs = 0;
			const char*      step = "";
			RetentionReport  retained;
		};

		Session              g_session;
		DiskFiles            g_files;
		Ring<Event, 256>     g_events;
		std::uint64_t        g_dropsLogged = 0;
		game::LookupFormFn   g_lookup = nullptr;
		const void* const*   g_calendar = nullptr;
		bool                 g_cellsLogged = false;
#ifdef LS_DEV_DENSITYTEST
		LastSave g_lastSave;
#endif

		// The worker: a retention pass after each save. Never ends; the DLL is pinned.
		HANDLE                   g_wake = nullptr;
		std::mutex               g_jobLock;
		std::vector<std::string> g_jobs;  // campaigns

		std::uint64_t UtcMs()
		{
			FILETIME now;
			GetSystemTimeAsFileTime(&now);
			return (std::uint64_t{ now.dwHighDateTime } << 32 | now.dwLowDateTime) / 10000 - 11644473600000ull;
		}
		std::uint64_t Micros()
		{
			LARGE_INTEGER now, frequency;
			QueryPerformanceCounter(&now);
			QueryPerformanceFrequency(&frequency);
			return static_cast<std::uint64_t>(static_cast<double>(now.QuadPart) * 1e6 / static_cast<double>(frequency.QuadPart));
		}
		bool Random(void* out, std::size_t size)
		{
			return BCryptGenRandom(nullptr, static_cast<PUCHAR>(out), static_cast<ULONG>(size), BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
		}

		// GameDaysPassed. Two reads, no engine call; the calendar is null while the game resets, so nothing is kept.
		Clock ReadClock()
		{
			Clock             clock;
			const void* const calendar = g_calendar ? *static_cast<const void* const volatile*>(g_calendar) : nullptr;
			const void* const days = calendar ? game::At<const void*>(calendar, game::kCalendar_DaysPassed) : nullptr;
			if (days) {
				clock.days = game::LoadF(static_cast<const std::uint8_t*>(days) + game::kGlobal_Value);
				clock.have = clock.days >= 0 && clock.days < 1e8f;
			}
			return clock;
		}

		DWORD WINAPI Worker(void*)
		{
			for (;;) {
				WaitForSingleObject(g_wake, INFINITE);
				std::vector<std::string> jobs;
				{
					const std::lock_guard hold(g_jobLock);
					jobs.swap(g_jobs);
				}
				for (const std::string& campaign : jobs) {
					Event e;
					e.kind = Event::Kind::Retained;
					e.tid = GetCurrentThreadId();
					try {
						e.retained = Retain(g_files, campaign, UtcMs());
					} catch (...) {
						e.retained.failed = 1;
					}
					if (e.retained.moved || e.retained.deleted || e.retained.failed) {
						g_events.Push(e);
					}
				}
			}
		}
	}

	bool Start(std::uintptr_t base, game::LookupFormFn lookup, sites::Ledger* ledger, spine::Spine* spine, sites::Traveler* trips, sites::MapSource* map,
		const char*& why)
	{
		Session::Outside outside;
		outside.files = &g_files;
		outside.random = &Random;
		outside.utcMs = &UtcMs;
		outside.micros = &Micros;
		outside.gameVersion = kGameVersionPacked;
		outside.pluginVersion = kPluginVersion;
		outside.ledger = ledger;
		outside.spine = spine;
		outside.trips = trips;
		outside.map = map;
		g_session.Start(outside);
		g_events.Reset();
		g_dropsLogged = 0;
		g_cellsLogged = false;
		g_lookup = lookup;
		g_calendar = reinterpret_cast<const void* const*>(base + kSaveRows[kData_Calendar].At());
		g_files.SetFolder(reinterpret_cast<const char*>(base + kSaveRows[kData_MyGamesFolder].At()),
			reinterpret_cast<const char* const*>(base + kSaveRows[kData_LocalSavePath].At()));
		return g_session.cells.Refresh(lookup, g_dataEpoch.EsmIndex(), why);
	}

	void Open()
	{
		if (const std::uint32_t deleted = g_files.DeleteUnfinished()) {
			log::Line("LS %u unfinished save file(s) of an earlier session deleted", deleted);
		}
		if (!g_wake) {
			g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
			const HANDLE thread = g_wake ? CreateThread(nullptr, 0, &Worker, nullptr, 0, nullptr) : nullptr;
			if (thread) {
				SetThreadPriority(thread, THREAD_PRIORITY_BELOW_NORMAL);
				CloseHandle(thread);
			} else {
				log::Line("LS !!!! no worker thread (error %lu): old per-save files are not cleaned up", GetLastError());
			}
		}
	}

	// ---------------------------------------------------------------- the thunks

	void OnSave()
	{
		Event e;
		e.tid = GetCurrentThreadId();
		e.kind = Event::Kind::Save;
		try {
			const SaveReport r = g_session.PreSave(ReadClock());
			e.what = r.what;
			e.seq = r.seq;
			e.key = r.key;
			e.bytes = r.bytes;
			e.serializeUs = r.serializeUs;
			e.writeUs = r.write.writeUs;
			e.flushUs = r.write.flushUs;
			e.error = r.write.error;
			e.step = r.write.step;
			g_events.Push(e);
			if (r.what == SaveReport::What::Written && g_wake) {
				{
					const std::lock_guard hold(g_jobLock);
					if (std::find(g_jobs.begin(), g_jobs.end(), r.campaign) == g_jobs.end()) {
						g_jobs.push_back(r.campaign);
					}
				}
				SetEvent(g_wake);
			}
		} catch (...) {
			e.kind = Event::Kind::SaveThrew;
			g_events.Push(e);
			notice::Raise(notice::kFault_WriteFailed);
		}
	}

	namespace
	{
		void PushLoad(Event::Kind kind)
		{
			Event e;
			e.kind = kind;
			e.tid = GetCurrentThreadId();
			g_events.Push(e);
		}
	}
	void OnLoad()
	{
		g_session.PreLoad();
		PushLoad(Event::Kind::LoadBegin);
	}
	void OnLoadFailed()
	{
		g_session.EndFailedLoad();
		PushLoad(Event::Kind::LoadFailed);
	}
	void OnLoadDone()
	{
		g_session.LoadDone();
		PushLoad(Event::Kind::LoadEnd);
	}

	void DropForms() { g_session.cells.Forget(); }
	void RenewForms(std::uint8_t fileIndex) { g_session.cells.Renew(g_lookup, fileIndex); }

	// ---------------------------------------------------------------- the frame job

	bool          Amnesty() { return g_session.CurrentMode() == Mode::Amnesty; }
	bool          LoadOpen() { return g_session.LoadOpen(); }
	std::uint32_t LoadsStarted() { return g_session.LoadsStarted(); }
	std::uint32_t States() { return g_session.States(); }
	void          SetOptions(std::string text) { g_session.SetOptions(std::move(text)); }
	void          GiveUp() { g_session.GiveUp(); }
	void          LogCampaign() { save::LogCampaign(g_session.cells); }
#ifdef LS_DEV_DENSITYTEST
	const LastSave& DevLastSave() { return g_lastSave; }
	Session&        DevSession() { return g_session; }
	Files&          DevFiles() { return g_files; }
#endif

	void LogEvents(std::uint32_t mainThreadId)
	{
		using What = SaveReport::What;
		Event e;
		while (g_events.Pop(e)) {
			const unsigned main = e.tid == mainThreadId ? 1u : 0u;
			switch (e.kind) {
			case Event::Kind::LoadBegin: log::Line("LS load begins tid=%u main=%u", e.tid, main); break;
			case Event::Kind::LoadEnd: log::Line("LS load ended tid=%u main=%u", e.tid, main); break;
			case Event::Kind::LoadFailed: log::Line("LS load failed tid=%u main=%u: the campaign globals have their old values again", e.tid, main); break;
			case Event::Kind::SaveThrew: log::Line("LS !!!! the per-save file could not be made (C++ exception) tid=%u", e.tid); break;
			case Event::Kind::Retained:
				log::Line("LS retention moved=%u deleted=%u failed=%u", e.retained.moved, e.retained.deleted, e.retained.failed);
				break;
			case Event::Kind::Save:
#ifdef LS_DEV_DENSITYTEST
				g_lastSave = { g_lastSave.count + 1, e.what == What::Written, e.tid, e.seq, e.key, e.bytes, e.flushUs };
#endif
				switch (e.what) {
				case What::Written:
					log::Line("LS save %s bytes=%u serialize.us=%llu write.us=%llu flush.us=%llu tid=%u main=%u", FileName(e.seq, e.key).c_str(), e.bytes,
						static_cast<unsigned long long>(e.serializeUs), static_cast<unsigned long long>(e.writeUs), static_cast<unsigned long long>(e.flushUs), e.tid, main);
					break;
				case What::Failed:
					log::Line("LS !!!! %s not written: %s, error %u; the save names a file that is not there tid=%u main=%u", FileName(e.seq, e.key).c_str(), e.step, e.error,
						e.tid, main);
					break;
				case What::OpenLoad: log::Line("LS !!!! save during load, skipped tid=%u main=%u", e.tid, main); break;
				case What::NotInStep: log::Line("LS save without a file of its own: the state is not in step yet; it names the file it was loaded from tid=%u main=%u", e.tid, main); break;
				case What::NewerFile: log::Line("LS save without a file: a newer version of this plugin wrote this campaign tid=%u main=%u", e.tid, main); break;
				case What::SeqFull: log::Line("LS !!!! save without a file: the save counter is at its end tid=%u main=%u", e.tid, main); break;
				}
				break;
			}
		}
		if (const std::uint64_t dropped = g_events.Dropped(); dropped != g_dropsLogged) {
			g_dropsLogged = dropped;
			log::Line("LS save events dropped=%llu", static_cast<unsigned long long>(dropped));
		}
	}

	void Frame()
	{
		const char* why = "";
		if (!g_session.cells.Refresh(g_lookup, g_dataEpoch.EsmIndex(), why)) {
			if (*why && !g_cellsLogged) {
				g_cellsLogged = true;
				log::Line("LS !!!! %s is gone: no per-save file until it is back", why);
			}
			return;
		}
		g_session.Frame(ReadClock());
	}
}
