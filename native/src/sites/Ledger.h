#pragma once
#include "CoSave.h"
#include "FormDisk.h"
#include "Game.h"
#include "ProtectedSet.h"
#include "Records.h"
#include "Ring.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

// The site ledger and the site protection (Docs/PLAN-STARTER.md 5 and 6): which sites the player has discovered, examined
// or visited, and the guards that keep the engine from deleting those. No OS call; the engine is reached through the
// pointers of Engine only, so HostTest runs all of it on stand-ins. SiteSeats.cpp puts it into the DLL.
//
//   Ledger.cpp     entries: enter, touch, revive; the frame job's order
//   Guards.cpp     what the seats P1 to P7 answer, and the removals they saw
//   Create.cpp     sites the engine has made (T2 to T4), PEND
//   Discovery.cpp  marker events (discovered, examined), UNDR
//   Touch.cpp      the site the player is in (visited)
//   Reconcile.cpp  the ledger against the live forms after a load and once a minute
//   Backfill.cpp   the walk over the engine's site records; sites touched without us
//   Reflag.cpp     the map marker of a site that was built again
//   Limit.cpp      the ledger's limit, the engine's count limit
//
// Threads: the guards, OnCreated and OnMarker on any thread, with engine locks held: one ring push or one push under the
// queue mutex. CopyQueue on the saving thread, under the state lock; it may add to PLUG. Everything else is the frame job,
// the only writer of the sites: it reads them without the state lock, but PLUG and every change only with it. The
// manager's lock is taken with no lock of ours held.
namespace ls::sites
{
	struct Engine
	{
		save::FormEngine     forms;
		game::OverlayAtFn    overlayAt = nullptr;
		game::WorldOfRefFn   worldOfRef = nullptr;
		game::PlanetFormFn   planetForm = nullptr;
		game::MarkerDataFn   markerData = nullptr;
		game::WalkLocationFn walkLocation = nullptr;
		game::ScanStateFn    scanState = nullptr;
		game::ManagerLockFn  lock = nullptr, unlock = nullptr;
		game::CanRemoveFn    canRemove = nullptr;
		// All three or none: the markers of rebuilt sites are told that the player knows them.
		game::MarkerFlagFn showMarker = nullptr, allowTravel = nullptr;
		game::DiscoverFn   discoverMarker = nullptr;
		// Null or pointing to null while the game resets: read again at every use.
		void* const* manager = nullptr;
		void* const* planetState = nullptr;
		void* const* player = nullptr;
		void* const* markerType = nullptr;
		// Setting objects; null = its check failed, the setting is left alone.
		std::uint8_t* maxSavedOverlays = nullptr;
	};

	// One record of the engine's site manager, copied under its lock.
	struct Record
	{
		std::uint32_t body = 0, instance = 0;  // body id, form id (0 = no instance)
		double        longitude = 0, latitude = 0;
		bool          scanByte = false, requested = false;  // scanByte: game::kSite_Scanned
	};
	// False: the manager is not there now.
	bool Walk(const Engine& engine, std::vector<Record>& records);

	class Ledger
	{
	public:
		using Word = std::uintptr_t;  // a seat's argument or result as the whole register
		using OriginalFn = Word (*)(Word);

		// Before the seats are written. Null: no engine to ask, the data of a file is only carried along.
		void Start(const Engine* engine);
		void LeaveCount() { countStopped_ = true; }  // the engine's count limit is somebody else's

		// --- any thread ---
		struct Now
		{
			bool          amnesty = true;
			std::uint32_t stamp = 0;  // loads begun
		};
		Word GuardRemove(OriginalFn original, Word record, Removal route, Now now);
		Word GuardTest(OriginalFn original, Word instance, Now now);
		Word WatchRemove(OriginalFn original, Word record, Removal route, Now now);
		struct Creation
		{
			std::uint32_t body = 0, layout = 0, instance = 0;  // body id, two form ids
			double        longitude = 0, latitude = 0;
			std::uint32_t stamp = 0;
			char          route = 0;
		};
		void OnCreated(const Creation& creation) { created_.Push(creation); }
		void OnMarker(std::uint32_t reference, Touch touch, std::uint32_t stamp);

		// --- the saving thread, under the state lock ---
		void CopyQueue(std::uint32_t stamp, std::uint32_t hour, save::PlugTable& plugins, std::vector<Queued>& out);

		// --- the frame job ---
		struct Book  // what the session lends for one frame
		{
			std::mutex&   lock;
			save::State&  state;
			bool&         trusted;  // the state is a new game's or this save's own file; true again after a whole backfill
			std::uint32_t stamp = 0;  // loads begun = loads ended
			std::uint32_t hour = 0;
			std::uint64_t utcMs = 0;
			std::uint64_t nowMs = 0;  // any clock that only goes forward
			const std::atomic<std::uint32_t>* begun = nullptr;  // the live count of loads begun; null in tests

			bool LoadBegun() const { return begun && begun->load(std::memory_order_acquire) != stamp; }
		};
		void Renew();  // the state was made anew, or a load failed: everything is resolved again
		void Frame(Book& book);
		bool Settled() const { return engine_ && !due_ && !unproven_ && !full_; }  // the guards may trust the protected set
		std::size_t Protected() const { return protected_.Count(); }

	private:
		static constexpr std::size_t kNamed = 5;  // log lines of one kind for a pass: they are written one by one, under the state lock

		struct Gone
		{
			std::uint32_t instance = 0;
			double        longitude = 0, latitude = 0;
			std::uint32_t stamp = 0;
			Removal       route = kRemoval_None;
		};
		struct Marked
		{
			std::uint32_t reference = 0;
			std::uint32_t stamp = 0;
			Touch         touch = kTouch_Discovered;
		};
		struct Marker
		{
			std::uint32_t reference = 0;  // form id
			std::uint16_t type = 0, category = 0;
			bool          have = false;
		};
		struct Rebuilt  // its marker is to be told
		{
			FormRef       instance;
			std::uint64_t askedMs = 0;
			std::uint32_t tries = 0;
		};
		struct Found  // a marker of an instance
		{
			std::uint32_t id = 0;
			void*         reference = nullptr;
			void*         data = nullptr;
			std::uint32_t flags = 0;
			bool          same = false;  // the type the entry knows
		};
		struct Place
		{
			enum class What : std::uint8_t
			{
				Nowhere,  // an interior, space, or no cell at all
				Fixed,    // on a worldspace, not inside a placed site
				Site,
			} what = What::Nowhere;
			std::uint32_t instance = 0;
			void*         form = nullptr;
		};

		// Ledger.cpp; all under the state lock
		FormRef       RefOf(Book& book, std::uint32_t id);
		FormRef       PlanetOf(Book& book, std::uint32_t body);
		std::uint32_t InstanceId(const Book& book, const Site& site) const;  // 0 = none now
		Entry*        ByInstance(Book& book, const FormRef& instance);
		Entry*        ByIdentity(Book& book, std::uint64_t identity);
		std::uint64_t IdentityOf(Book& book, const FormRef& planet, const FormRef& layout, double longitude, double latitude) const;  // 0 = not known
		Entry*        Enter(Book& book, std::uint32_t instance, std::size_t* named = nullptr);  // named: counts the new and the returned ones, and past kNamed they have no line
		void          Mark(Book& book, Entry& entry, Touch touch, std::uint32_t hour, bool hourKnown);
		void          Attach(Entry& entry, const FormRef& instance, std::uint32_t id, bool revived);
		Entry*        GoneAt(Book& book, const FormRef& planet, const FormRef& layout, double longitude, double latitude);
		void          Leave(Entry& entry, Removal why);
		void          Protect(Entry& entry, std::uint32_t id);
		void          DropPending(Book& book, const FormRef& instance);
		bool          HasLeft(Book& book, std::uint32_t instance, std::uint16_t marks);  // it left the ledger at its limit, and the engine has no newer mark; marks: of kSite_Discovered, kSite_Examined
		bool          IsPlaced(Book& book, std::uint32_t instance);  // a site of the site manager, not a worldspace a plugin put there

		// Discovery.cpp, Touch.cpp
		void*  ReferenceOf(std::uint32_t id) const;  // null: no such form, or one that is not a reference
		void   DropOldQueue(Book& book);
		Place  PlaceOf(void* reference) const;
		Marker MarkerOf(std::uint32_t id, void* reference) const;
		using Owners = std::vector<std::pair<std::uint32_t, std::uint32_t>>;  // marker reference, instance of its site
		Owners MarkerOwners();
		void   TouchMarker(Book& book, std::uint32_t reference, Touch touch, std::uint32_t hour, const Owners& owners);
		void   DrainMarkers(Book& book);
		void   PollVisit(Book& book);

		void DrainCreated(Book& book);
		void DrainGone(Book& book);
		enum class Pass : std::uint8_t
		{
			Load,    // after a load, at a campaign's start
			Light,   // once a minute
			Walked,  // behind a backfill that ran to its end
		};
		void Resolve(Book& book, Pass pass);
		std::vector<std::uint32_t> HeldAt(Book& book, const FormRef& planet, double longitude, double latitude, const void* self);  // self: the Site or Pending it is asked for
		bool        IsPlaceOfAnother(Book& book, const Record& record, const void* self);
		bool        IsOther(Book& book, std::uint32_t id, const FormRef& planet, double longitude, double latitude, const void* self);
		bool        IsOtherWithoutPlace(Book& book, std::uint32_t id);
		std::size_t MovePending(Book& book);
		void FindMoved(Book& book, std::vector<std::size_t>& missing, bool gone, std::size_t& moved, std::size_t& back);
		void Backfill(Book& book);
		std::vector<std::uint32_t> MarkersOf(const void* world) const;  // the marker references a site's location names
		void  AskReflag(const Site& site);
		Found FindMarker(std::uint32_t instance, const Site& site) const;
		void  Reflag(Book& book);
		void Limit(Book& book);
		void Rebuild(Book& book);
		void CountLimit(Book& book);
		std::uint32_t CurrentBody() const;

		const Engine* engine_ = nullptr;
		Engine        engineCopy_;
		ProtectedSet  protected_;

		Ring<Creation, 4096> created_;
		Ring<Gone, 1024>     gone_;
		std::mutex           queueLock_;  // the marker queue; nothing else is done under it
		std::vector<Marked>  queue_;      // never grows past the space made in Start
		std::uint32_t        queueDropped_ = 0;

		// The frame job only.
		bool                       due_ = true;      // to be resolved
		bool                       unproven_ = false;  // entries are missing and the walk could not show that ids work: amnesty until the next load
		bool                       full_ = false;    // the protected set had no room
		bool                       tried_ = false;   // the backfill has run in this world, for what is missing now
		bool                       rebuild_ = false;
		bool                       limitDue_ = false, countDue_ = false;
		std::uint32_t              countBody_ = 0;
		bool                       grownLogged_ = false;
		bool                       countStopped_ = false;  // the setting was not vanilla's: left alone
		std::uint32_t              countStored_ = 0;       // 0 = not yet
		std::uint64_t              lastLight_ = 0, lastPoll_ = 0;
		std::uint32_t              visited_ = 0, visitedHour_ = 0;  // the site the player is in (form id), its last touch
		std::vector<Record>        records_;                 // the last walk, of this frame when walked_
		bool                       walked_ = false;
		std::vector<Record>        places_;                  // of Resolve: records_ in the order of their positions
		bool                       idsWork_ = false;         // of Resolve: the walk held an instance, and each one's id resolves
		std::vector<std::uint32_t> extra_;  // instances kept without an entry: their marker did not resolve in the backfill, or one of them is a missing entry's and nothing says which
		std::vector<Rebuilt>       reflag_;
		std::uint64_t              dropsLogged_ = 0;
		std::uint32_t              stale_ = 0, lost_ = 0;  // since the last log line: entries of an older load, entries without a use
	};
}
