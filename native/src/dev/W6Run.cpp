// Dev build only (LS_DEV_DENSITYTEST): the game session of stage W6 (Docs/PLAN-STARTER.md 12.2), one run without a human.
// Started with `coc QASmoke`; everything it needs it makes itself, under save names of its own.
//
// [W6] keys of LivingStarfield-test.ini ([Auto] must be off):
//   bEnabled=1
//   sPrefix=ls_w6_        every save of the run: <prefix>base, script, a, b, obs, b8, k10_0, k10_50, k10_200
//   sSpotA=, sSpotB=      <PNDT form id, hex> <longitude> <latitude>, degrees; two different planets
//   sMore=                further landings on the planet of A for K10; the first one given replaces the built-in list
//   iSiteTries=12         K3: at so many markers the player is put, at most, until three have been discovered
//   iMaxMinutes=45        then what is left counts as failed, and the game is closed
//   bQuit=1               0: the game stays open at the end
//
// The script below is one coroutine that the frame job resumes once a run: `co_await Next{}` is the next run. All of it is
// on the engine main thread. Engine calls it makes itself are those the ledger's backfill makes in the same place (the walk,
// the marker data, the scan state), the calendar's advance as travel time calls it, and the player message; the landing goes
// through seat T5 (Landing.cpp), all else through the console route (AutoRun.cpp).
//
// Lines: the tags of the plan's table (K0, KT, ...), then one `W6 <check> pass|FAIL|skip: ...` per check, at the end
// `W6 done pass=n fail=m skip=k`.
#include "DevInternal.h"
#include "Log.h"
#include "Notice.h"
#include "SaveSeats.h"
#include "SiteSeats.h"
#include "SpineSeats.h"
#include "Thunks.h"
#include "TravelSeats.h"

#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <coroutine>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iterator>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ls::dev
{
	namespace
	{
		using game::At;

		// ------------------------------------------------------------ the coroutine
		// Who goes on next. Every suspension comes back to Resume(): the compiler does not promise a tail call from part to part.
		std::coroutine_handle<> g_resume;
		bool                    g_yield = false;  // and only in the next run
		void                    Resume()
		{
			for (g_yield = false; g_resume && !g_yield;) {
				std::exchange(g_resume, nullptr).resume();
			}
		}

		struct Next
		{
			bool await_ready() const noexcept { return false; }
			void await_suspend(std::coroutine_handle<> h) const noexcept
			{
				g_resume = h;
				g_yield = true;
			}
			void await_resume() const noexcept {}
		};

		// A part of the script; `co_await part()` runs it to its end. False: it did not work, the line is written.
		class [[nodiscard]] Part
		{
		public:
			struct promise_type
			{
				bool                    value = false;
				std::coroutine_handle<> caller;
				std::exception_ptr      thrown;

				Part get_return_object() { return Part(std::coroutine_handle<promise_type>::from_promise(*this)); }
				std::suspend_always initial_suspend() noexcept { return {}; }
				struct Back
				{
					bool await_ready() const noexcept { return false; }
					void await_suspend(std::coroutine_handle<promise_type> h) const noexcept { g_resume = h.promise().caller; }
					void await_resume() const noexcept {}
				};
				Back final_suspend() noexcept { return {}; }
				void return_value(bool v) { value = v; }
				void unhandled_exception() { thrown = std::current_exception(); }
			};

			explicit Part(std::coroutine_handle<promise_type> h) :
				handle_(h)
			{}
			Part(Part&& other) noexcept :
				handle_(std::exchange(other.handle_, nullptr))
			{}
			Part(const Part&) = delete;
			Part& operator=(const Part&) = delete;
			Part& operator=(Part&&) = delete;
			~Part()
			{
				if (handle_) {
					handle_.destroy();
				}
			}

			bool await_ready() const noexcept { return false; }
			void await_suspend(std::coroutine_handle<> caller) noexcept
			{
				handle_.promise().caller = caller;
				g_resume = handle_;
			}
			bool await_resume() { return Result(); }

			void Start() { g_resume = handle_; }
			bool Done() const { return handle_ && handle_.done(); }
			bool Result() const
			{
				if (handle_.promise().thrown) {
					std::rethrow_exception(handle_.promise().thrown);
				}
				return handle_.promise().value;
			}

		private:
			std::coroutine_handle<promise_type> handle_;
		};

		// ------------------------------------------------------------ the ini
		struct Spot
		{
			std::string   name;
			std::uint32_t planet = 0;  // PNDT form id
			double        lon = 0, lat = 0;
		};
		struct Config
		{
			bool              enabled = false, quit = true;
			std::string       prefix = "ls_w6_";
			Spot              a{ "A", 0x0003F59A, 12.6, 5.45 };   // Mars
			Spot              b{ "B", 0x0005DEDA, 33.6, 7.05 };   // Enlil
			std::vector<Spot> more;
			std::uint32_t     siteTries = 12;
			std::uint64_t     maxMs = 45 * 60000ull;
		};
		Config g_cfg;

		// Landings on Mars that worked in the density runs (Docs/PLAN-LANDING.md).
		constexpr double kMars[][2] = { { 192.6, 5.45 }, { 102.6, 5.45 }, { 282.6, 5.45 }, { 240.3, 48.05 }, { 60.3, 48.05 }, { 150.3, 48.05 }, { 330.3, 48.05 }, { 56.3, 8.05 },
			{ 146.3, 8.05 } };

		constexpr std::uint32_t kSmall = 50, kLarge = 200;  // K10
		constexpr double        kDays = 8;
		constexpr double        kLimit = 3900;       // the playable border is at 3950 from the world origin
		constexpr double        kWithin = 300;       // of the position Land returned
		constexpr std::uint32_t kEarth = 0x0005DEB5, kMarsForm = 0x0003F59A;
		constexpr std::uint32_t kFlagCompleted = 1u << 1, kFlagFailed = 1u << 6;
		constexpr std::uint32_t kQuests[] = { 0x0001638D, 0x002B1808, 0x0024EEF8 };  // MQ104B, UC02, CF03
		constexpr std::uint32_t kFinishQuest = 0x0024EEF8;

		// ------------------------------------------------------------ the verdicts
		enum Check : std::uint32_t
		{
			kK0,
			kK1bScript,
			kK1bMenu,
			kKT,
			kK2,
			kK3,
			kK3Scan,
			kK3Hand,
			kKB,
			kK4Observe,
			kK4Unload,
			kK4Precise,
			kK5,
			kK6b,
			kK6,
			kK7,
			kK8,
			kK9,
			kK10,
			kK11,
			kK12,
			kKQ,
			kKM,
			kCheckCount
		};
		constexpr const char* kName[kCheckCount] = { "K0", "K1b script", "K1b menu", "KT", "K2", "K3", "K3 scan", "K3 hand scanner", "KB", "K4 observe", "K4 R2", "K4 precise", "K5", "K6b", "K6",
			"K7", "K8", "K9", "K10", "K11", "K12", "KQ", "KM" };
		enum class Verdict : std::uint8_t
		{
			None,
			Pass,
			Fail,
			Skip,
		} g_verdict[kCheckCount];

		void Say(Check check, Verdict verdict, const char* format, ...)
		{
			char    text[600];
			va_list args;
			va_start(args, format);
			std::vsnprintf(text, sizeof(text), format, args);
			va_end(args);
			if (verdict == Verdict::Skip && check == kK1bMenu) {
				log::Line("K1b menu: skipped");
			}
			log::Line("W6 %s %s: %s", kName[check], verdict == Verdict::Pass ? "pass" : (verdict == Verdict::Skip ? "skip" : "FAIL"), text);
			g_verdict[check] = verdict;
		}
		Verdict Is(bool good) { return good ? Verdict::Pass : Verdict::Fail; }

		// ------------------------------------------------------------ what the run knows
		std::uint64_t g_ms = 0, g_lastMs = 0, g_startMs = 0, g_lastStall = 0;
		std::uint32_t g_main = 0;
		bool          g_ended = false;
		const char*   g_doing = "boot";
		const sites::Engine* g_engine = nullptr;

		// Before the session's own frame, so before anything of ours has changed the globals.
		bool          g_firstFrame = false, g_firstZero = false;
		std::uint32_t g_zeroFrames = 0;  // until the player is in the world: a new game's reset makes it zero once more
		std::uint32_t g_firstLoads = 0;
		std::uint32_t g_loadsSeen = 0;
		save::Ids     g_afterLoad;

		std::vector<std::uint64_t> g_flushUs;
		std::uint32_t              g_savesSeen = 0;

		// The marker events, from the engine's own threads.
		struct MarkerEvent
		{
			std::uint32_t reference = 0, cell = 0, tid = 0;
			std::uint8_t  touch = 0;
		};
		Ring<MarkerEvent, 256> g_markers;
		template <sites::Touch Kind>
		class Sink
		{
		public:
			virtual void*         Destroy(std::uint32_t) { return this; }  // never freed: the DLL is pinned
			virtual std::uint32_t Process(const void* event, void*)
			{
				const void* const reference = event ? At<const void*>(event, 0) : nullptr;
				if (reference && (Kind != sites::kTouch_Examined || At<std::uint8_t>(event, game::kScanned_Kind) == game::kScannedKind_Marker)) {
					const void* const cell = At<const void*>(reference, game::kRef_Cell);
					g_markers.Push({ At<std::uint32_t>(reference, game::kForm_Id), cell ? At<std::uint32_t>(cell, game::kForm_Id) : 0, GetCurrentThreadId(), Kind });
				}
				return 0;
			}
		};
		Sink<sites::kTouch_Discovered> g_discovered;
		Sink<sites::kTouch_Examined>   g_examined;

		// A site over a load: a form id is kept only by the sites that are in the world when the load begins, all others get a new
		// one (LOG W6: 33 of 38 after they had been removed). So what the script knows of a site is its place, and the ids are
		// looked up again behind every load (FindAgain).
		struct Spotted
		{
			std::uint32_t body = 0;
			double        longitude = 0, latitude = 0;
			bool          operator==(const Spotted&) const = default;
		};
		struct Followed
		{
			bool          have = false;
			Spotted       place;
			std::uint32_t instance = 0, marker = 0;  // now; 0 = the engine has no such site, or not built
		};
		Followed g_touched;  // of K4: the seats count for its instance
		Followed g_scanned;  // of K3 and KB: the site of the marker that was scanned

		// What the seats P1 to P7 saw, in observe and in watch mode.
		struct Seats
		{
			std::uint32_t calls = 0, yes = 0;  // yes: removed (RemoveOne), may be removed (CanRemove)
		};
		Seats         g_seats[seats::kSeatCount], g_touchedSeats[seats::kSeatCount];
		Ring<std::uint32_t, 4096> g_unloaded;  // the instances seat P2 (route R2) removed, in order
		void          OnSeen(seats::SeatIndex seat, std::uint32_t site, bool yes)
		{
			++g_seats[seat].calls;
			g_seats[seat].yes += yes;
			if (yes && site && seat == seats::kP2) {
				g_unloaded.Push(site);
			}
			if (site && site == g_touched.instance) {
				++g_touchedSeats[seat].calls;
				g_touchedSeats[seat].yes += yes;
			}
		}
		void ClearSeats()
		{
			std::fill(std::begin(g_seats), std::end(g_seats), Seats{});
			std::fill(std::begin(g_touchedSeats), std::end(g_touchedSeats), Seats{});
		}
		void LogRoutes(const char* mode)
		{
			struct Route
			{
				seats::SeatIndex seat;
				const char*      text;
			};
			constexpr Route kRoutes[] = { { seats::kP1, "R1" }, { seats::kP2, "R2" }, { seats::kP3, "R4 old=0" }, { seats::kP4, "R4 old=1" }, { seats::kP5, "R5 loop=1" }, { seats::kP6, "R5 loop=2" },
				{ seats::kP7, "R3" } };
			for (const Route& r : kRoutes) {
				if (g_seats[r.seat].calls) {
					log::Line("%s route=%s calls=%u yes=%u touched.site=%08X calls=%u yes=%u", mode, r.text, g_seats[r.seat].calls, g_seats[r.seat].yes, g_touched.instance, g_touchedSeats[r.seat].calls,
						g_touchedSeats[r.seat].yes);
				}
			}
		}

		// ------------------------------------------------------------ reading the world
		void* Form(std::uint32_t id) { return id ? g_engine->forms.lookupForm(id) : nullptr; }
		void* World(std::uint32_t instance)
		{
			void* const form = Form(instance);
			return form && At<std::uint8_t>(form, game::kForm_Type) == game::kType_Worldspace ? form : nullptr;
		}

		std::vector<sites::Record> Records()
		{
			std::vector<sites::Record> out;
			out.reserve(4096);
			if (!sites::Walk(*g_engine, out)) {
				out.clear();
			}
			std::erase_if(out, [](const sites::Record& r) { return r.instance == 0; });
			return out;
		}

		Spotted       PlaceOf(const sites::Record& r) { return { r.body, r.longitude, r.latitude }; }
		// The instance the engine has at the place; 0 = none.
		std::uint32_t InstanceAt(const std::vector<sites::Record>& all, const Spotted& place)
		{
			const auto at = std::find_if(all.begin(), all.end(), [&](const sites::Record& r) { return r.instance != 0 && PlaceOf(r) == place; });
			return at == all.end() ? 0 : at->instance;
		}

		// As the ledger's backfill asks for the markers of a site.
		class MarkerRefs
		{
		public:
			virtual void          Unused0() {}
			virtual std::uint32_t Unused1(const void*) { return 1; }
			virtual std::uint32_t Visit(const void* entry)
			{
				if (At<const void*>(entry, game::kEntry_Type) == type) {
					ids.push_back(At<std::uint32_t>(entry, game::kEntry_Reference));
				}
				return 1;
			}
			const void*                type = nullptr;
			std::vector<std::uint32_t> ids;
		};
		struct Marker
		{
			std::uint32_t reference = 0, instance = 0, body = 0, location = 0, flags = 0;
			Spotted       place;
			std::uint8_t  scan = 0;
			bool          named = false;     // the site's location names a marker
			bool          resolved = false;  // and it is there, with its data
			bool          byte = false;      // the record's own
			float         pos[3]{};
			bool          Discovered() const { return (flags & game::kMarkerFlag_Discovered) != 0; }
		};
		// The marker's data as it is now. False: it does not resolve.
		bool Look(Marker& m)
		{
			constexpr std::size_t kRef_Position = 0x8C;  // the discovery loop's own reads (0x1A60078 on)
			void* const           form = Form(m.reference);
			const std::uint8_t    type = form ? At<std::uint8_t>(form, game::kForm_Type) : std::uint8_t{ 0 };
			void* const           reference = type >= game::kType_FirstReference && type <= game::kType_LastReference ? form : nullptr;
			void* const           extra = reference ? At<void*>(reference, game::kRef_Extra) : nullptr;
			const void* const     data = extra ? g_engine->markerData(extra) : nullptr;
			m.resolved = data != nullptr;
			if (!data) {
				return false;
			}
			m.flags = At<std::uint32_t>(data, game::kMarker_Flags);
			m.scan = g_engine->scanState(reference);
			for (std::size_t i = 0; i < 3; ++i) {
				m.pos[i] = At<float>(reference, kRef_Position + i * 4);
			}
			return true;
		}
		Marker MarkerOf(const sites::Record& r)
		{
			Marker      m;
			m.instance = r.instance;
			m.body = r.body;
			m.place = PlaceOf(r);
			m.byte = r.scanByte;
			const void* const world = World(r.instance);
			void* const       location = world ? At<void*>(world, game::kWorld_Location) : nullptr;
			MarkerRefs        refs;
			refs.type = *g_engine->markerType;
			if (!location || !refs.type) {
				return m;
			}
			m.location = At<std::uint32_t>(location, game::kForm_Id);
			g_engine->walkLocation(location, &refs);
			for (const std::uint32_t id : refs.ids) {
				Marker one = m;
				one.reference = id;
				one.named = true;
				if (Look(one)) {
					return one;
				}
				m = one;
			}
			return m;
		}

		// Behind a load: the ids of the sites the script follows, and whether the marker's scan has followed it to a new id, as
		// the backfill relies on. For the marker of a placed site the engine keeps the scan per body under a 12-byte key, not the
		// form id (0x13070C0 -> 0x7B7EB0 -> 0x7B8030), and a load gives the key the new id (0x18107A0; Docs/PLAN-STARTER.md 6.3).
		void FindAgain()
		{
			const std::vector<sites::Record> all = Records();
			for (Followed* const f : { &g_touched, &g_scanned }) {
				if (!f->have) {
					continue;
				}
				const std::uint32_t before = f->instance;
				const auto          at = std::find_if(all.begin(), all.end(), [&](const sites::Record& r) { return PlaceOf(r) == f->place; });
				const Marker        m = at == all.end() ? Marker{} : MarkerOf(*at);
				f->instance = m.instance;
				f->marker = m.reference;
				log::Line("W6 the %s site at %.6f %.6f on body %u: %08X -> %08X marker=%08X scanned=%u flags=%02X", f == &g_touched ? "touched" : "scanned", f->place.longitude, f->place.latitude, f->place.body, before,
					f->instance, f->marker, unsigned{ m.scan }, m.flags);
			}
		}

		// The run-time ids of what the session's state names.
		std::uint32_t IdOf(const save::State& state, const save::FormRef& ref)
		{
			std::uint32_t id = 0;
			void*         form = nullptr;
			return save::FromDisk(g_engine->forms, ref, state.plugins, id, form) == save::FormFault::Ok ? id : 0;
		}
		std::set<std::uint32_t> Entered()  // the instances in the ledger
		{
			std::set<std::uint32_t> out;
			const save::State       state = save::DevSession().Copy();
			for (const sites::Entry& e : state.sites.entries) {
				out.insert(IdOf(state, e.site.instance));
			}
			out.erase(0);
			return out;
		}

		// Every site that was in PEND at one of the looks since the landing: created, not touched yet.
		std::set<std::uint32_t> g_pendingIds;
		void TakePending()
		{
			const save::State state = save::DevSession().Copy();
			for (const sites::Pending& p : state.sites.pending) {
				g_pendingIds.insert(IdOf(state, p.instance));
			}
		}

		double Days()
		{
			const travel::Engine* const e = travel::Reads();
			const void* const           calendar = e ? *e->calendar : nullptr;
			const void* const           days = calendar ? At<const void*>(calendar, game::kCalendar_DaysPassed) : nullptr;
			return days ? static_cast<double>(At<float>(days, game::kGlobal_Value)) : -1;
		}

		std::string IdsText(const save::Ids& ids)
		{
			char text[80];
			std::snprintf(text, sizeof(text), "%06X%06X%06X/%u/%06X", ids.campaign[0], ids.campaign[1], ids.campaign[2], ids.seq, ids.key);
			return text;
		}

		// ------------------------------------------------------------ parts
		Part Wait(std::uint64_t ms)
		{
			for (const std::uint64_t from = g_ms; g_ms - from < ms;) {
				co_await Next{};
			}
			co_return true;
		}

		// The game is idle and has been for holdMs, without a frame gap over 1 s.
		Part Idle(std::uint64_t holdMs, std::uint64_t limitMs)
		{
			const std::uint64_t from = g_ms;
			std::uint64_t       since = 0;
			while (g_ms - from < limitMs) {
				if (!LandCanStart(LandRead()) || g_lastStall == g_ms) {
					since = 0;
				} else if (!since) {
					since = g_ms;
				}
				if (since && g_ms - since >= holdMs) {
					co_return true;
				}
				co_await Next{};
			}
			const LandView v = LandRead();
			log::Line("W6 the game was not idle for %llu s in %llu s: have=%d in.world=%d travel=%d lock=%u pcm=%u/%u pending=%llu", static_cast<unsigned long long>(holdMs / 1000),
				static_cast<unsigned long long>(limitMs / 1000), v.have, v.inWorld, v.travelPending, v.lockOwner, v.pcmQueued, v.pcmWaiting, static_cast<unsigned long long>(ConsolePending()));
			co_return false;
		}

		// Waits until the file is another one than `before` and has not changed for 3 s, and the seat SV1 has seen a save.
		SaveFile g_file;
		Part     Written(std::string path, SaveFile before, std::uint32_t saves, bool ours, std::uint64_t limitMs)
		{
			const std::uint64_t from = g_ms;
			std::uint64_t       steady = 0, next = g_ms;
			g_file = {};
			while (g_ms - from < limitMs) {
				if (g_ms >= next) {
					next = g_ms + 500;
					const SaveFile f = ReadSaveFile(path);
					if (!f.have || f == before) {
						steady = 0;
					} else if (!steady || !(f == g_file)) {
						steady = g_ms;
					}
					g_file = f;
				}
				if (steady && g_ms - steady >= 3000 && ConsolePending() == 0 && (!ours || save::DevLastSave().count != saves)) {
					co_return true;
				}
				co_await Next{};
			}
			log::Line("W6 not written in %llu s: %s have=%d saves.seen=%u pending=%llu", static_cast<unsigned long long>(limitMs / 1000), path.empty() ? "(folder not known)" : path.c_str(),
				g_file.have ? 1 : 0, save::DevLastSave().count - saves, static_cast<unsigned long long>(ConsolePending()));
			co_return false;
		}
		// `save <prefix><name>`. In observe mode the plugin has no part in it.
		Part Save(const char* name)
		{
			const std::string   file = g_cfg.prefix + name, path = SaveFilePath(file);
			const SaveFile      before = ReadSaveFile(path);
			const std::uint32_t saves = save::DevLastSave().count;
			const bool          ours = !seats::Observing();
			if (!ConsoleLine(("save " + file).c_str())) {
				co_return false;
			}
			if (!co_await Written(path, before, saves, ours, 120000)) {
				co_return false;
			}
			log::Line("W6 saved %s sfs.bytes=%llu", file.c_str(), static_cast<unsigned long long>(g_file.size));
			co_return !ours || save::DevLastSave().written;
		}

		Part Load(const char* name)
		{
			const std::string   file = g_cfg.prefix + name;
			const std::uint32_t loads = save::LoadsStarted();
			const std::uint64_t from = g_ms;
			if (!ConsoleLine(("load " + file).c_str())) {
				co_return false;
			}
			while (save::LoadsStarted() == loads || save::LoadOpen()) {
				if (g_ms - from > 180000) {
					log::Line("W6 the load of %s did not run in 180 s", file.c_str());
					co_return false;
				}
				co_await Next{};
			}
			if (!co_await Idle(5000, 180000)) {
				co_return false;
			}
			for (const std::uint64_t since = g_ms; !(save::DevSession().CurrentMode() == save::Mode::Precise && sites::DevLedger().Settled());) {
				if (g_ms - since > 30000) {
					log::Line("W6 after the load of %s: no precise mode in 30 s", file.c_str());
					co_return false;
				}
				co_await Next{};
			}
			log::Line("W6 loaded %s after %llu ms", file.c_str(), static_cast<unsigned long long>(g_ms - from));
			FindAgain();
			co_return true;
		}

		// Lands and waits for the arrival (the tests of AutoRun.cpp), then until the number of site records stays the same for 5 s.
		float g_arrived[3]{};
		Part  Land(Spot spot)
		{
			if (!co_await Idle(5000, 120000)) {
				co_return false;
			}
			if (!LandPost(spot.name.c_str(), spot.planet, spot.lon, spot.lat)) {
				log::Line("W6 landing %s could not be posted", spot.name.c_str());
				co_return false;
			}
			const std::uint64_t from = g_ms;
			LandResult          landing;
			while (!LandTake(landing)) {
				if (g_ms - from > 60000) {
					LandCancel();
					log::Line("W6 landing %s: the call was not run in 60 s: tries=%u off.main=%u", spot.name.c_str(), landing.tries, landing.offMain);
					co_return false;
				}
				co_await Next{};
			}
			if (!landing.ok) {
				log::Line("W6 landing %s failed: %s", spot.name.c_str(), landing.reason);
				co_return false;
			}
			const std::uint64_t called = g_ms;
			std::uint64_t       look = g_ms;
			g_pendingIds.clear();
			// The loading screen may have run in the frame gap of the call itself.
			bool screen = g_ms - landing.endedMs > 1000;
			for (;;) {
				if (g_ms >= look) {
					look = g_ms + 1000;
					TakePending();
				}
				const LandView v = LandRead();
				screen = screen || g_lastStall > called;
				const bool over = screen ? g_ms - (std::max)(g_lastStall, called) >= 10000 : g_ms - called >= 20000;
				const bool there = landing.out.marker || (std::fabs(v.pos[0] - landing.out.pos[0]) <= kWithin && std::fabs(v.pos[1] - landing.out.pos[1]) <= kWithin);
				if (over && there && v.have && !v.travelPending && v.inWorld && v.exterior && v.body == landing.body && v.origin == landing.originAfter && ConsolePending() == 0) {
					std::memcpy(g_arrived, v.pos, sizeof(g_arrived));
					break;
				}
				if (g_ms - called > 300000) {
					log::Line("W6 landing %s: no arrival in 300 s: body=%u want=%u in.world=%d exterior=%d travel=%d pos=%.1f %.1f %.1f", spot.name.c_str(), v.body, landing.body, v.inWorld, v.exterior,
						v.travelPending, v.pos[0], v.pos[1], v.pos[2]);
					co_return false;
				}
				co_await Next{};
			}
			std::size_t         count = 0;
			std::uint64_t       since = g_ms;
			const std::uint64_t arrived = g_ms;
			while (g_ms - since < 5000 && g_ms - arrived < 60000) {
				if (const std::size_t now = Records().size(); now != count) {
					count = now;
					since = g_ms;
				}
				TakePending();
				(void)co_await Wait(1000);
			}
			log::Line("W6 landed spot=%s body=%u site.records=%zu after %llu ms", spot.name.c_str(), landing.body, count, static_cast<unsigned long long>(g_ms - from));
			co_return true;
		}

		// The calendar's own function, as travel time calls it (16.1).
		Part Advance()
		{
			const travel::Engine* const e = travel::Reads();
			void* const                 calendar = e ? *e->calendar : nullptr;
			const void* const           scaleForm = calendar ? At<const void*>(calendar, game::kCalendar_TimeScale) : nullptr;
			const float                 scale = scaleForm ? At<float>(scaleForm, game::kGlobal_Value) : 0;
			const float                 seconds = travel::RealSeconds(kDays * 24, scale);
			const double                before = Days();
			if (!(seconds > 0) || before < 0) {
				log::Line("W6 the clock cannot be moved: no calendar, or no TimeScale (%g)", static_cast<double>(scale));
				co_return false;
			}
			e->advance(calendar, seconds);
			(void)co_await Wait(3000);  // the world's hourly ticks run in the frames after it
			const double after = Days();
			log::Line("W6 clock days=%.4f -> %.4f timescale=%g real.seconds=%.0f", before, after, static_cast<double>(scale), static_cast<double>(seconds));
			co_return std::fabs(after - before - kDays) < 0.1;
		}

		// The player to a position: only the axes that are off, again and again, until `until` or the time is over.
		template <class Until>
		Part Hold(double x, double y, double z, std::uint64_t limitMs, Until until)
		{
			std::uint64_t next = g_ms;
			for (const std::uint64_t from = g_ms; g_ms - from < limitMs && !until();) {
				if (g_ms >= next && ConsolePending() == 0) {
					next = g_ms + 300;
					const LandView v = LandRead();
					const double   want[3] = { x, y, z };
					for (const int i : { 2, 0, 1 }) {  // up first
						if (std::fabs(v.pos[i] - want[i]) > (i == 2 ? 2 : 15)) {
							char line[96];
							std::snprintf(line, sizeof(line), "player.setpos %c %.1f", "xyz"[i], want[i]);
							ConsoleLine(line, true);
						}
					}
				}
				co_await Next{};
			}
			co_return until();
		}

		// ------------------------------------------------------------ K3
		std::vector<std::uint32_t> g_found;  // instances the engine has reported discovered; no load comes between their use
		struct Told
		{
			std::uint32_t total = 0, good = 0;  // events; sites that PEND knew and the ledger has now
		} g_told;
		void DrainMarkers(const std::vector<Marker>& all)
		{
			MarkerEvent e;
			while (g_markers.Pop(e)) {
				Marker m;
				m.reference = e.reference;
				const bool        have = Look(m);
				const auto        known = std::find_if(all.begin(), all.end(), [&](const Marker& k) { return k.reference == e.reference; });
				const save::State state = save::DevSession().Copy();
				std::uint32_t     site = 0;
				for (const sites::Entry& entry : state.sites.entries) {
					if (entry.site.kind != sites::kKind_Fixed && IdOf(state, entry.site.marker) == e.reference) {
						site = IdOf(state, entry.site.instance);
					}
				}
				const bool pend = site && g_pendingIds.count(site) != 0;
				log::Line("K3 marker ref=%08X cell=%08X site=%08X pend=%d touch=%u tid=%u main=%d flags=%02X -> %02X", e.reference, e.cell, site, pend ? 1 : 0, unsigned{ e.touch }, e.tid,
					e.tid == g_main ? 1 : 0, known != all.end() ? known->flags : 0, have ? m.flags : 0);
				++g_told.total;
				if (site && e.touch == sites::kTouch_Discovered) {
					if (std::find(g_found.begin(), g_found.end(), site) == g_found.end()) {
						g_found.push_back(site);
						g_told.good += pend;
					}
				}
			}
		}
		std::vector<Marker> MarkersHere(bool within)
		{
			const LandView      v = LandRead();
			std::vector<Marker> out;
			for (const sites::Record& r : Records()) {
				if (r.body != v.body) {
					continue;
				}
				const Marker m = MarkerOf(r);
				if (m.resolved && (!within || (std::fabs(m.pos[0]) <= kLimit && std::fabs(m.pos[1]) <= kLimit))) {
					out.push_back(m);
				}
			}
			const auto apart = [&](const Marker& m) { return std::hypot(m.pos[0] - v.pos[0], m.pos[1] - v.pos[1]); };
			std::stable_sort(out.begin(), out.end(), [&](const Marker& a, const Marker& b) { return apart(a) < apart(b); });
			return out;
		}

		Part Scan(const std::vector<Marker>& all)
		{
			// Far and not discovered. The hand scanner needs its view open and the marker near the crosshair: no call from code makes
			// that. The scan is stored by the function the scanner and Papyrus SetScanned use, 0x13070C0, without an event. Not
			// through the console: `cf` finds only functions of a script on the reference (0xC60C80), and a marker has none.
			const auto remote = std::find_if(all.rbegin(), all.rend(), [](const Marker& m) {
				Marker now = m;
				return Look(now) && !now.Discovered() && now.scan == 1;
			});
			if (remote == all.rend()) {
				Say(kK3Scan, Verdict::Fail, "no undiscovered marker that can be scanned among %zu", all.size());
				co_return true;
			}
			Marker before = *remote;
			(void)Look(before);
			if (!g_setScanned) {
				Say(kK3Scan, Verdict::Fail, "no route to store a scan");
				co_return true;
			}
			g_setScanned(Form(before.reference), true, 0x0D, false);
			Marker now = before;
			for (const std::uint64_t from = g_ms; g_ms - from < 10000 && now.scan != game::kScanState_Scanned;) {
				(void)co_await Wait(250);
				(void)Look(now);
			}
			const bool stored = now.scan == game::kScanState_Scanned;
			bool kept = false;
			if (stored) {
				g_scanned = { true, before.place, before.instance, before.reference };
				// What the scanner's event would have told the ledger: else the site goes when the player leaves the planet.
				sites::DevLedger().OnMarker(before.reference, sites::kTouch_Examined, save::LoadsStarted());
				(void)co_await Wait(1000);
				kept = Entered().count(before.instance) != 0;
			}
			log::Line("K3 scan ref=%08X site=%08X scanned=%u -> %u flags=%02X -> %02X in.ledger=%d", before.reference, before.instance, unsigned{ before.scan }, unsigned{ now.scan }, before.flags,
				now.flags, kept ? 1 : 0);
			Say(kK3Scan, Is(stored && kept && !now.Discovered()), "%s, the marker is %s; the site, examined from far away, is %s the ledger", stored ? "stored" : "not stored",
				now.Discovered() ? "discovered by it" : "still undiscovered", kept ? "in" : "NOT in");
			co_return true;
		}

		Part Markers()
		{
			const std::vector<Marker> all = MarkersHere(true);
			log::Line("K3 markers within reach=%zu nearest.m=%.0f", all.size(),
				all.empty() ? -1.0 : std::hypot(all[0].pos[0] - static_cast<double>(g_arrived[0]), all[0].pos[1] - static_cast<double>(g_arrived[1])));
			DrainMarkers(all);
			std::uint32_t tries = 0;
			for (const Marker& m : all) {
				if (g_told.good >= 3 || tries >= g_cfg.siteTries) {
					break;
				}
				Marker now = m;
				if (!Look(now) || now.Discovered()) {
					continue;
				}
				++tries;
				// Bit 5 is set just before the event is sent.
				const bool shown = co_await Hold(m.pos[0], m.pos[1], m.pos[2] + 3.0, 15000, [&] { return Look(now) && now.Discovered(); });
				(void)co_await Wait(1000);
				DrainMarkers(all);
				const LandView v = LandRead();
				log::Line("K3 try %u site=%08X ref=%08X at=%.0f %.0f %.0f player=%.0f %.0f %.0f shown=%d", tries, m.instance, m.reference, m.pos[0], m.pos[1], m.pos[2], v.pos[0], v.pos[1], v.pos[2],
					shown ? 1 : 0);
			}
			(void)co_await Hold(g_arrived[0], g_arrived[1], g_arrived[2] + 2.0, 5000, [] { return false; });
			DrainMarkers(all);
			Say(kK3, Is(g_told.good >= 3), "%zu sites discovered with %u teleports, %u of them were waiting in PEND; %u events", g_found.size(), tries, g_told.good, g_told.total);
			Say(kK3Hand, Verdict::Skip, "the hand scanner cannot be driven from code, so ObjectScannedEvent (touch=2) and its thread are not seen");
			co_await Scan(all);
			if (g_found.empty() && !all.empty()) {
				log::Line("W6 no site was discovered by itself: the ledger is told of the nearest one, for K4");
				sites::DevLedger().OnMarker(all[0].reference, sites::kTouch_Discovered, save::LoadsStarted());
				g_found.push_back(all[0].instance);
			}
			(void)co_await Wait(1000);
			// For K4 the site that was only examined: vanilla keeps a discovered one the player stood in by itself (LOG W6), so that
			// one would prove nothing.
			g_touched = g_scanned;
			if (!g_touched.have && !g_found.empty()) {
				const std::vector<sites::Record> now = Records();
				const auto at = std::find_if(now.begin(), now.end(), [](const sites::Record& r) { return r.instance == g_found[0]; });
				if (at != now.end()) {
					g_touched = { true, PlaceOf(*at), at->instance, MarkerOf(*at).reference };
				}
			}
			co_return g_touched.have;
		}

		// ------------------------------------------------------------ the other checks
		void FirstFrame()
		{
			log::Line("K6b first frame campaign.zero=%d loads=%u; in the world: loads=%u, frames that began with campaign zero=%u", g_firstZero ? 1 : 0, g_firstLoads, save::LoadsStarted(), g_zeroFrames);
			Say(kK6b, Is(g_firstFrame && g_firstZero && save::LoadsStarted() == 0), "a new game: campaign %s at the first frame, %u loads seen by LD2", g_firstZero ? "zero" : "not zero", save::LoadsStarted());
		}
		void Galaxy()
		{
			const travel::Engine* const e = travel::Reads();
			const double                apart = e && e->distance ? e->distance(kEarth, kMarsForm, travel::kThousandKm) : -1;
			log::Line("KT tables=%d earth.mars=%.0f", spine::HasTables() ? 1 : 0, apart);
			Say(kKT, Is(spine::HasTables() && apart >= 78000 && apart <= 78700), "the galaxy's tables %s, Earth to Mars %.0f (78000 to 78700); counts in the line LS spine bodies=",
				spine::HasTables() ? "are there" : "are missing", apart);
		}
		void OnDisk()
		{
			const save::LastSave&     s = save::DevLastSave();
			const save::Ids           ids = save::DevSession().cells.Read();
			const std::string         campaign = save::FolderName(save::BytesOf(ids)), name = save::FileName(s.seq, s.key);
			std::vector<std::uint8_t> bytes;
			const bool                read = save::DevFiles().Read(campaign, name, false, bytes) == save::FileRead::Ok;
			std::string               folder = SaveFilePath("");
			folder.resize(folder.size() >= 4 ? folder.size() - 4 : 0);
			log::Line("K7 file %sLivingStarfield\\%s\\%s bytes=%zu", folder.c_str(), campaign.c_str(), name.c_str(), bytes.size());
			Say(kK7, Is(read && s.written && bytes.size() == s.bytes && !folder.empty()), "read back %zu of %u bytes", bytes.size(), s.bytes);
		}

		bool Quest(std::uint32_t id, std::uint32_t& flags)
		{
			const void* const form = Form(id);
			if (!form || At<std::uint8_t>(form, game::kForm_Type) != game::kType_Quest) {
				return false;
			}
			flags = At<std::uint32_t>(form, game::kQuest_Flags);
			log::Line("KQ quest=%08X flags=%08X bit1=%u bit6=%u", id, flags, (flags & kFlagCompleted) ? 1u : 0u, (flags & kFlagFailed) ? 1u : 0u);
			return true;
		}
		bool g_unfinished = false;

		// Every record of the site manager with what the backfill would ask about it; nothing is changed.
		void BackfillWalk()
		{
			std::set<std::uint32_t> bodies;
			std::uint32_t           noMarker = 0, unresolved = 0, unknown = 0, discovered = 0, scanned = 0;
			const auto              records = Records();
			const std::uint32_t     here = LandRead().body;
			bool                    elsewhere = false;
			for (const sites::Record& r : records) {
				bodies.insert(r.body);
				if (!World(r.instance)) {
					++unknown;
					log::Line("KB body=%u ws=%08X unknown", r.body, r.instance);
					continue;
				}
				const Marker m = MarkerOf(r);
				noMarker += !m.named;
				unresolved += m.named && !m.resolved;
				discovered += m.resolved && m.Discovered();
				scanned += m.resolved && m.scan == game::kScanState_Scanned;
				elsewhere = elsewhere || (g_scanned.have && m.place == g_scanned.place && m.resolved && r.body != here && m.scan == game::kScanState_Scanned);
				log::Line("KB body=%u ws=%08X loc=%08X marker=%08X flags=%02X scanned=%u byte=%u%s", r.body, r.instance, m.location, m.reference, m.flags, unsigned{ m.scan }, r.scanByte ? 1u : 0u,
					m.named && !m.resolved ? " unresolved" : "");
			}
			log::Line("KB records=%zu bodies=%zu discovered=%u scanned=%u no_marker=%u unresolved=%u unknown=%u", records.size(), bodies.size(), discovered, scanned, noMarker, unresolved, unknown);
			Say(kKB, Is(bodies.size() >= 2 && unresolved == 0 && unknown == 0 && (elsewhere || !g_scanned.have)), "%zu planets, unresolved=%u unknown=%u, the marker %08X scanned on body %u %s from body %u",
				bodies.size(), unresolved, unknown, g_scanned.marker, g_scanned.place.body, !g_scanned.have ? "(none: K3 scan failed) is not asked for" : (elsewhere ? "answers 2" : "does not answer 2"), here);
		}

		void ScriptSaved(bool written)
		{
			const save::LastSave& s = save::DevLastSave();
			log::Line("K1b script tid=%u main.tid=%u main=%d", s.tid, g_main, s.tid == g_main ? 1 : 0);
			Say(kK1bScript, Is(written && s.tid == g_main), "a save by Game.RequestSaveByName (the request bit of RequestSave, with a name): %s, %s thread", written ? "written" : "not written",
				s.tid == g_main ? "the main" : "another");
		}

		void FlushTimes()
		{
			std::vector<std::uint64_t> v = g_flushUs;
			std::sort(v.begin(), v.end());
			if (v.empty()) {
				Say(kK8, Verdict::Fail, "no save of ours was seen");
				return;
			}
			log::Line("K8 flush.us n=%zu min=%llu median=%llu max=%llu", v.size(), static_cast<unsigned long long>(v.front()), static_cast<unsigned long long>(v[v.size() / 2]),
				static_cast<unsigned long long>(v.back()));
			Say(kK8, Verdict::Pass, "printed, no limit is set for it");
		}

		// K10: tells the ledger of sites of this planet, one marker event each, until `target` are kept.
		Part TouchUpTo(std::size_t target)
		{
			const std::set<std::uint32_t> entered = Entered();
			std::size_t                   left = target - (std::min)(target, sites::DevLedger().Protected()), told = 0;
			const std::vector<Marker>     all = MarkersHere(false);
			for (const Marker& m : all) {
				if (left == 0) {
					break;
				}
				if (!entered.count(m.instance)) {
					sites::DevLedger().OnMarker(m.reference, sites::kTouch_Discovered, save::LoadsStarted());
					--left;
					++told;
				}
			}
			(void)co_await Wait(2000);
			log::Line("K10 kept=%zu of %zu markers=%zu told=%zu", sites::DevLedger().Protected(), target, all.size(), told);
			co_return sites::DevLedger().Protected() >= target;
		}
		// Each save is made on planet B after 8 days, so of the other planet only kept sites are left (route R4).
		struct Size
		{
			std::size_t   kept = 0;
			std::uint64_t bytes = 0;
		} g_sizes[3];
		Part SizeWith(std::size_t target, std::size_t& next, Size& size)
		{
			while (sites::DevLedger().Protected() < target && next < g_cfg.more.size()) {
				if (!co_await Land(g_cfg.more[next++])) {
					co_return false;
				}
				co_await TouchUpTo(target);
			}
			char name[24];
			std::snprintf(name, sizeof(name), "k10_%zu", target);
			// Route R5 asks only when more than uLandingKeepBufferSize (3) landing places of the planet are remembered (0x77DA20),
			// so here and not in K4. Watched only: what it says has no verdict.
			ClearSeats();
			seats::SetWatch(true);
			const bool left = co_await Land(g_cfg.b);
			seats::SetWatch(false);
			LogRoutes("K10 leaving");
			if (!left || !co_await Advance() || !co_await Save(name)) {
				co_return false;
			}
			size = { sites::DevLedger().Protected(), g_file.size };
			log::Line("K10 protected=%zu target=%zu records=%zu sfs.bytes=%llu lsv.bytes=%u", size.kept, target, Records().size(), static_cast<unsigned long long>(size.bytes), save::DevLastSave().bytes);
			co_return size.kept >= target && size.kept <= target + 10;  // the game discovers one by itself where the player arrives beside it
		}

		// ------------------------------------------------------------ the script
		// Every `co_return false` leaves the checks that were not reached without a verdict: they count as failed.
		Part Script()
		{
			g_doing = "boot";
			for (const std::uint64_t from = g_ms; !(LandRead().inWorld && g_console.console && *g_console.console);) {
				if (g_ms - from > 300000) {
					log::Line("W6 the player is not in the world after 300 s: is the start-up command `coc QASmoke` there?");
					co_return false;
				}
				co_await Next{};
			}
			if (!co_await Idle(10000, 180000)) {
				co_return false;
			}
			g_engine = sites::DevEngine();
			if (!g_engine || !travel::Reads()) {
				log::Line("W6 the site ledger or travel time does not work in this session (see the LS !!!! lines)");
				co_return false;
			}
			g_markers.Reset();
			g_unloaded.Reset();
			if (!sites::DevAddSinks(&g_discovered, &g_examined)) {
				log::Line("W6 no marker events in this session");
				co_return false;
			}
			seats::SetSeen(&OnSeen);
			FirstFrame();
			Galaxy();
			Say(kK1bMenu, Verdict::Skip, "nothing here presses keys");
			Say(kK6, Verdict::Skip, "no save near the Unity");
			Say(kK9, Verdict::Skip, "optional: no mission board without a human");
			Say(kK11, Verdict::Skip, "with W7");
			Say(kK12, Verdict::Skip, "the DT travel lines are in this log; the trips of 16.6 need the star map");
			ConsoleLine("tgm");

			g_doing = "K0, K1b, K7";
			if (!co_await Save("base")) {
				co_return false;
			}
			const save::Ids saved = save::DevSession().cells.Read();
			OnDisk();
			{
				const std::string   file = g_cfg.prefix + "script", path = SaveFilePath(file);
				const SaveFile      before = ReadSaveFile(path);
				const std::uint32_t saves = save::DevLastSave().count;
				const bool          asked = ConsoleLine(("cgf \"Game.RequestSaveByName\" \"" + file + "\"").c_str());
				const bool          written = asked && co_await Written(path, before, saves, true, 60000);
				ScriptSaved(written);
			}
			const save::Ids changed = save::DevSession().cells.Read();
			if (!co_await Load("base")) {
				co_return false;
			}
			log::Line("K0 globals after load %s, at the save %s, before the load %s", IdsText(g_afterLoad).c_str(), IdsText(saved).c_str(), IdsText(changed).c_str());
			Say(kK0, Is(g_afterLoad == saved && !(changed == saved) && !saved.NoCampaign()), "%s", saved.NoCampaign() ? "the save had no campaign" : !(g_afterLoad == saved) ? "not those of the save" :
				changed == saved ? "equal to those of the save, but nothing had changed them before the load" : "equal to those of the save");

			g_doing = "KM, KQ";
			{
				const bool sent = notice::DevSend("Living Starfield: test message of the W6 session");
				log::Line("KM message sent=%d", sent ? 1 : 0);
				Say(kKM, Is(sent), "%s", sent ? "sent; whether the HUD shows it is for the screenshot of these seconds" : "no route for it, or no player");
				std::uint32_t flags = 0;
				for (const std::uint32_t id : kQuests) {
					g_unfinished = (Quest(id, flags) && !(flags & kFlagCompleted)) || g_unfinished;
				}
				char line[64];
				std::snprintf(line, sizeof(line), "completequest %08X", kFinishQuest);  // read again after the next load
				ConsoleLine(line);
			}
			(void)co_await Wait(8000);

			g_doing = "K3";
			if (!co_await Land(g_cfg.a) || !co_await Markers()) {
				co_return false;
			}

			g_doing = "K2, K5, KQ";
			if (!co_await Save("a")) {
				co_return false;
			}
			const std::vector<sites::Record> before = Records();
			if (!co_await Load("a")) {
				co_return false;
			}
			{
				const std::vector<sites::Record> after = Records();
				std::size_t                      resolved = 0, same = 0;
				for (const sites::Record& r : before) {
					resolved += World(r.instance) != nullptr;
					same += std::any_of(after.begin(), after.end(), [&](const sites::Record& a) {
						return a.instance == r.instance && a.body == r.body && a.longitude == r.longitude && a.latitude == r.latitude;
					});
				}
				log::Line("K2 resolved %zu/%zu same.place=%zu", resolved, before.size(), same);
				Say(kK2, Is(!before.empty() && resolved == before.size() && same == before.size()), "%zu of %zu instances of before the save resolve, %zu at their place", resolved, before.size(), same);
				log::Line("K5 records before=%zu after=%zu", before.size(), after.size());
				Say(kK5, Is(after.size() >= before.size()), "records before the load %zu, after it %zu", before.size(), after.size());
				std::uint32_t flags = 0;
				const bool    done = Quest(kFinishQuest, flags) && (flags & kFlagCompleted) && !(flags & kFlagFailed);
				Say(kKQ, Is(g_unfinished && done), "%s; the quest %08X, finished by the console and then loaded, has %s", g_unfinished ? "an unfinished quest has bit 1 clear" : "no unfinished quest was found",
					kFinishQuest, done ? "bit 1 set and bit 6 clear" : "other bits");
			}
			// K4. Vanilla first: what the engine removes with the plugin out of its way, from the same saves the plugin's turn starts
			// from. The touched site has to be among them, else its survival later would prove nothing. Sites are compared by their
			// place: each load below gives those that were removed before it other ids.
			const std::vector<sites::Record> atA = Records();
			const std::uint32_t              bodyA = LandRead().body;
			std::vector<Spotted>             untouched;  // of planet A
			{
				const std::set<std::uint32_t> entered = Entered();
				for (const sites::Record& r : atA) {
					if (r.body == bodyA && !entered.count(r.instance)) {
						untouched.push_back(PlaceOf(r));
					}
				}
			}
			const auto say = [&] {
				log::Line("K4 site touched=%08X in.ledger=%d untouched=%zu on body %u", g_touched.instance, Entered().count(g_touched.instance) ? 1 : 0, untouched.size(), bodyA);
			};
			say();

			g_doing = "K4 observe R2";
			g_unloaded.Reset();
			ClearSeats();
			seats::SetObserve(true);
			log::Line("K4 observe mode on");
			const bool left = co_await Land(g_cfg.b);
			(void)co_await Wait(500);
			LogRoutes("K4 observe leaving");
			seats::SetObserve(false);  // before the load: the plugin has to count it
			log::Line("K4 observe mode off");
			if (!left) {
				co_return false;
			}
			std::vector<Spotted> removed;  // by route R2, by its own seat's word; places, before the load makes the ids old
			for (std::uint32_t id = 0; g_unloaded.Pop(id);) {
				if (const auto at = std::find_if(atA.begin(), atA.end(), [&](const sites::Record& r) { return r.instance == id; }); at != atA.end()) {
					removed.push_back(PlaceOf(*at));
				}
			}
			const auto  wasRemoved = [&](const Spotted& place) { return std::find(removed.begin(), removed.end(), place) != removed.end(); };
			const Seats unload = g_seats[seats::kP2];

			if (!co_await Load("a")) {
				co_return false;
			}
			if (!wasRemoved(g_touched.place)) {
				log::Line("K4 vanilla keeps %08X by itself: another one is examined", g_touched.instance);
				const std::set<std::uint32_t> entered = Entered();
				for (const Marker& m : MarkersHere(false)) {
					if (wasRemoved(m.place) && !entered.count(m.instance)) {
						sites::DevLedger().OnMarker(m.reference, sites::kTouch_Examined, save::LoadsStarted());
						g_touched = { true, m.place, m.instance, m.reference };
						break;
					}
				}
				(void)co_await Wait(1000);
				say();
			}
			const bool goes = wasRemoved(g_touched.place);
			Say(kK4Unload, Is(unload.yes != 0 && goes), "vanilla, R2 on leaving the planet: %u asked, %u removed, the touched site %08X %s", unload.calls, unload.yes, g_touched.instance,
				goes ? "among them" : "NOT among them");
			std::erase(untouched, g_touched.place);

			g_doing = "KB, K4 precise R2";
			ClearSeats();
			seats::SetWatch(true);
			const bool away = co_await Land(g_cfg.b);
			seats::SetWatch(false);
			LogRoutes("K4 precise leaving");
			const Seats r2 = g_touchedSeats[seats::kP2];
			if (!away || !co_await Save("b") || !co_await Load("b")) {
				co_return false;
			}
			BackfillWalk();

			g_doing = "K4 observe R4";
			ClearSeats();
			seats::SetObserve(true);
			log::Line("K4 observe mode on");
			const bool aged = co_await Advance() && co_await Save("obs");
			(void)co_await Wait(500);
			LogRoutes("K4 observe save");
			seats::SetObserve(false);
			log::Line("K4 observe mode off");
			if (!aged) {
				co_return false;
			}
			{
				const Seats old = g_seats[seats::kP4], one = g_touchedSeats[seats::kP4], never = g_touchedSeats[seats::kP3];
				Say(kK4Observe, Is(one.yes + never.yes != 0), "vanilla, R4 at the save 8 days later: old=1 asked %u, removed %u, the touched site %s", old.calls, old.yes,
					one.yes + never.yes ? "among them" : "NOT among them");
			}

			g_doing = "K4 precise R4";
			if (!co_await Load("b")) {
				co_return false;
			}
			ClearSeats();
			seats::SetWatch(true);
			const bool saved8 = co_await Advance() && co_await Save("b8");
			(void)co_await Wait(500);
			seats::SetWatch(false);
			LogRoutes("K4 precise save");
			if (!saved8) {
				co_return false;
			}
			std::uint32_t refused = 0, gave = r2.yes;
			for (const seats::SeatIndex s : { seats::kP1, seats::kP3, seats::kP4 }) {
				refused += g_touchedSeats[s].calls - g_touchedSeats[s].yes;
				gave += g_touchedSeats[s].yes;
			}
			const std::vector<sites::Record> there = Records();
			const std::size_t gone = static_cast<std::size_t>(std::count_if(untouched.begin(), untouched.end(), [&](const Spotted& place) { return InstanceAt(there, place) == 0; }));
			if (!co_await Land(g_cfg.a)) {
				co_return false;
			}
			// No load since the last look: still the same instance, not one the landing has made again at the place.
			const std::uint32_t site = g_touched.instance;
			const bool          kept = site && World(site) && InstanceAt(there, g_touched.place) == site && InstanceAt(Records(), g_touched.place) == site;
			log::Line("K4 precise touched=%08X kept=%d refused R2=%u R4=%u removed=%u untouched.gone=%zu/%zu", site, kept ? 1 : 0, r2.calls - r2.yes, refused, gave, gone, untouched.size());
			Say(kK4Precise, Is(kept && r2.calls > r2.yes && refused != 0 && gave == 0 && gone != 0),
				"the touched site %s back on its planet, refused %u times on leaving and %u times 8 days later, removed %u; %zu of %zu untouched ones are gone", kept ? "is there" : "is NOT there",
				r2.calls - r2.yes, refused, gave, gone, untouched.size());

			g_doing = "K10";
			if (!co_await Load("base")) {
				co_return false;
			}
			{
				std::size_t next = 0;
				const bool  a = sites::DevLedger().Protected() == 0 && co_await Land(g_cfg.a) && co_await SizeWith(0, next, g_sizes[0]);
				const bool  b = a && co_await SizeWith(kSmall, next, g_sizes[1]);
				const bool  c = b && co_await SizeWith(kLarge, next, g_sizes[2]);
				const double sites = static_cast<double>(g_sizes[2].kept) - static_cast<double>(g_sizes[0].kept);
				Say(kK10, Is(a && b && c), "kept sites %zu, %zu, %zu: sfs bytes %llu, %llu, %llu; one costs about %.0f bytes", g_sizes[0].kept, g_sizes[1].kept, g_sizes[2].kept,
					static_cast<unsigned long long>(g_sizes[0].bytes), static_cast<unsigned long long>(g_sizes[1].bytes), static_cast<unsigned long long>(g_sizes[2].bytes),
					c && sites > 0 ? (static_cast<double>(g_sizes[2].bytes) - static_cast<double>(g_sizes[0].bytes)) / sites : 0.0);
			}
			co_return true;
		}

		// ------------------------------------------------------------ the frame
		std::uint64_t g_quitMs = 0;
		void          End(bool whole)
		{
			g_ended = true;
			g_resume = nullptr;
			seats::SetObserve(false);
			seats::SetWatch(false);
			LandCancel();
			if (!whole) {
				log::Line("W6 stopped during: %s", g_doing);
			}
			FlushTimes();
			std::uint32_t n[4] = {};
			for (std::uint32_t i = 0; i < kCheckCount; ++i) {
				if (g_verdict[i] == Verdict::None) {
					Say(static_cast<Check>(i), Verdict::Fail, "not reached");
				}
				++n[static_cast<std::uint32_t>(g_verdict[i])];
			}
			log::Line("W6 done pass=%u fail=%u skip=%u", n[1], n[2], n[3]);
			g_quitMs = g_ms + 3000;
		}

		void Watch()
		{
			const save::LastSave& s = save::DevLastSave();
			if (s.count != g_savesSeen) {
				g_savesSeen = s.count;
				if (s.written) {
					g_flushUs.push_back(s.flushUs);
				}
			}
			if (g_lastMs && g_ms - g_lastMs > 1000) {
				g_lastStall = g_ms;
			}
			g_lastMs = g_ms;
		}

		std::string Trim(const std::string& v)
		{
			const auto a = v.find_first_not_of(" \t\r");
			const auto b = v.find_last_not_of(" \t\r");
			return a == std::string::npos ? std::string() : v.substr(a, b - a + 1);
		}
		bool ReadSpot(const std::string& v, Spot& spot)
		{
			return sscanf_s(v.c_str(), "%x %lf %lf", &spot.planet, &spot.lon, &spot.lat) == 3 && spot.planet != 0 && std::fabs(spot.lat) >= 1 && std::fabs(spot.lat) <= 89 && std::fabs(spot.lon) <= 360;
		}
	}

	bool W6Enabled() { return g_cfg.enabled; }

	void W6ReadIni(const char* text, std::size_t size)
	{
		g_cfg = {};
		const std::string all(text, size);
		std::vector<Spot> more;
		bool              ours = false, bad = false;
		for (std::size_t at = 0; at < all.size();) {
			const std::size_t end = (std::min)(all.find('\n', at), all.size());
			const std::string line = Trim(all.substr(at, end - at));
			at = end + 1;
			if (line.empty() || line[0] == ';' || line[0] == '#') {
				continue;
			}
			if (line[0] == '[') {
				ours = line == "[W6]";
				continue;
			}
			const auto equals = line.find('=');
			if (!ours || equals == std::string::npos) {
				continue;
			}
			const std::string key = Trim(line.substr(0, equals)), v = Trim(line.substr(equals + 1));
			if (key == "bEnabled") {
				g_cfg.enabled = v == "1";
			} else if (key == "bQuit") {
				g_cfg.quit = v != "0";
			} else if (key == "sPrefix") {
				g_cfg.prefix = v;
			} else if (key == "sSpotA") {
				bad |= !ReadSpot(v, g_cfg.a);
			} else if (key == "sSpotB") {
				bad |= !ReadSpot(v, g_cfg.b);
			} else if (key == "sMore") {
				Spot s;
				bad |= !ReadSpot(v, s);
				more.push_back(s);
			} else if (key == "iSiteTries") {
				g_cfg.siteTries = static_cast<std::uint32_t>(std::strtoul(v.c_str(), nullptr, 10));
			} else if (key == "iMaxMinutes") {
				g_cfg.maxMs = std::strtoull(v.c_str(), nullptr, 10) * 60000;
			}
		}
		if (!g_cfg.enabled) {
			return;
		}
		// At least four letters or signs that are safe in a console line and a file name: the rig deletes by this prefix.
		const auto safe = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; };
		if (bad || g_cfg.prefix.size() < 4 || !std::all_of(g_cfg.prefix.begin(), g_cfg.prefix.end(), safe) || g_cfg.a.planet == g_cfg.b.planet || AutoEnabled()) {
			log::Line("W6 off: a bad spot, a bad sPrefix (letters, digits, _; at least 4), A and B on one planet, or [Auto] is on too");
			g_cfg.enabled = false;
			return;
		}
		if (more.empty()) {
			for (const auto& at : kMars) {
				more.push_back({ {}, kMarsForm, at[0], at[1] });
			}
		}
		for (std::size_t i = 0; i < more.size(); ++i) {
			more[i].name = "M" + std::to_string(i + 1);
		}
		g_cfg.more = more;
		log::Line("W6 on: prefix=%s A=%08X %g %g B=%08X %g %g more=%zu, at most %llu min", g_cfg.prefix.c_str(), g_cfg.a.planet, g_cfg.a.lon, g_cfg.a.lat, g_cfg.b.planet, g_cfg.b.lon, g_cfg.b.lat,
			g_cfg.more.size(), static_cast<unsigned long long>(g_cfg.maxMs / 60000));
	}

	void W6BeforeFrame()
	{
		if (!g_cfg.enabled || !save::DevSession().cells.Ready()) {
			return;
		}
		if (!g_firstFrame) {
			g_firstFrame = true;
			g_firstZero = save::DevSession().cells.Read().NoCampaign();
			g_firstLoads = save::LoadsStarted();
		}
		g_zeroFrames += save::DevSession().cells.Read().NoCampaign();
		if (const std::uint32_t loads = save::LoadsStarted(); loads != g_loadsSeen) {  // no load is open: the frame job does not run then
			g_loadsSeen = loads;
			g_afterLoad = save::DevSession().cells.Read();
		}
	}

	void W6Tick(std::uint64_t ms, std::uint32_t mainTid)
	{
		if (!g_cfg.enabled || LandRunning()) {
			return;  // never inside the landing call
		}
		static Part& script = *new Part(Script());  // never freed: it may be left in the middle
		g_ms = ms;
		g_main = mainTid;
		Watch();
		if (g_ended) {
			if (g_quitMs && g_ms >= g_quitMs) {
				g_quitMs = 0;
				if (g_cfg.quit) {
					ConsoleLine("qqq");
				}
			}
			return;
		}
		if (!g_startMs) {
			g_startMs = ms;
			script.Start();
		}
		if (!g_console.execute) {
			log::Line("W6 no console route (a dev check failed): nothing can be done and the game does not close itself");
			End(false);
			return;
		}
		if (ms - g_startMs > g_cfg.maxMs) {
			log::Line("W6 the time is over");
			End(false);
			return;
		}
		Resume();
		if (script.Done()) {
			bool whole = false;
			try {
				whole = script.Result();
			} catch (...) {
				log::Line("W6 a C++ exception in the script");
			}
			End(whole);
		}
	}
}
