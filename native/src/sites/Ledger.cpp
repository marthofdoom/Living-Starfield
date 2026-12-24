#include "Ledger.h"

#include "Identity.h"
#include "Log.h"

#include <algorithm>
#include <cstring>

namespace ls::sites
{
	namespace
	{
		constexpr std::size_t   kQueueRoom = 4096;     // marker events between two frames
		constexpr std::size_t   kRecordRoom = 16384;   // the walk asks for more by itself
		constexpr std::uint64_t kLightPassMs = 60000;  // 6.4
		constexpr std::uint64_t kVisitPollMs = 1000;   // 6.3
	}

	void Ledger::Start(const Engine* engine)
	{
		engine_ = nullptr;
		if (engine) {
			engineCopy_ = *engine;
			engine_ = &engineCopy_;
		}
		protected_.Reset();
		created_.Reset();
		gone_.Reset();
		{
			const std::lock_guard hold(queueLock_);
			queue_.clear();
			queue_.reserve(kQueueRoom);
			queueDropped_ = 0;
		}
		countStopped_ = false;
		countStored_ = 0;
		dropsLogged_ = 0;
		stale_ = lost_ = 0;
		records_.clear();
		records_.reserve(kRecordRoom);
		Renew();
	}

	void Ledger::Renew()
	{
		due_ = true;
		unproven_ = full_ = tried_ = grownLogged_ = walked_ = false;
		limitDue_ = countDue_ = true;
		visited_ = visitedHour_ = 0;
		extra_.clear();
		reflag_.clear();
	}

	// ---------------------------------------------------------------- forms

	FormRef Ledger::RefOf(Book& book, std::uint32_t id)
	{
		FormRef ref;
		save::ToDisk(engine_->forms, id, book.state.plugins, ref);
		return ref;
	}

	FormRef Ledger::PlanetOf(Book& book, std::uint32_t body)
	{
		const void* const form = body ? engine_->planetForm(body) : nullptr;
		return form ? RefOf(book, game::At<std::uint32_t>(form, game::kForm_Id)) : FormRef{};
	}

	std::uint32_t Ledger::InstanceId(const Book& book, const Site& site) const
	{
		std::uint32_t id = 0;
		void*         form = nullptr;
		if (save::FromDisk(engine_->forms, site.instance, book.state.plugins, id, form) != save::FormFault::Ok || !form ||
			game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_Worldspace) {
			return 0;
		}
		return id;
	}

	std::uint64_t Ledger::IdentityOf(Book& book, const FormRef& planet, const FormRef& layout, double longitude, double latitude) const
	{
		const std::string* const planetPlugin = book.state.plugins.Name(planet.plugin);
		const std::string* const layoutPlugin = book.state.plugins.Name(layout.plugin);
		return planetPlugin && layoutPlugin ? GeneratedIdentity(*planetPlugin, planet.local, *layoutPlugin, layout.local, longitude, latitude) : 0;
	}

	// ---------------------------------------------------------------- entries

	Entry* Ledger::ByInstance(Book& book, const FormRef& instance)
	{
		for (Entry& e : book.state.sites.entries) {
			if (instance.Any() && e.site.instance == instance) {
				return &e;
			}
		}
		return nullptr;
	}

	Entry* Ledger::ByIdentity(Book& book, std::uint64_t identity)
	{
		for (Entry& e : book.state.sites.entries) {
			if (e.site.identity == identity) {
				return &e;
			}
		}
		return nullptr;
	}

	void Ledger::DropPending(Book& book, const FormRef& instance)
	{
		std::erase_if(book.state.sites.pending, [&](const Pending& p) { return p.instance == instance; });
	}

	// PEND names what leaves while the game has it (Limit.cpp), and follows it to its new id behind a load. A copy made again
	// since then has the identity of a tombstone. A weak site the game has deleted and made again is not known here.
	//
	// A tombstone holds the flags the site left with. A mark of the engine's that is not among them is a touch we have not seen,
	// of a session without the DLL or of the frame before a save: the site has not left then. Without an identity (a weak site), or
	// when the tombstone is no longer kept, nothing says what it left with: it stays out, until a touch this DLL sees.
	bool Ledger::HasLeft(Book& book, std::uint32_t instance, std::uint16_t marks)
	{
		const FormRef   ref = RefOf(book, instance);
		const SiteData& data = book.state.sites;
		const auto      pending = std::find_if(data.pending.begin(), data.pending.end(), [&](const Pending& p) { return p.instance == ref; });
		if (pending == data.pending.end() || ByInstance(book, ref)) {
			return false;
		}
		const std::uint64_t identity = IdentityOf(book, pending->planet, pending->layout, pending->longitude, pending->latitude);
		const auto          tomb = std::find_if(data.tombs.begin(), data.tombs.end(), [&](const Tomb& t) { return identity && t.identity == identity; });
		return tomb != data.tombs.end() ? (marks & ~tomb->flags) == 0 : pending->route == kRoute_Left;
	}

	bool Ledger::IsPlaced(Book& book, std::uint32_t instance)
	{
		const FormRef               ref = RefOf(book, instance);
		const std::vector<Pending>& pending = book.state.sites.pending;
		return ref.plugin == FormRef::kRunTime || ByInstance(book, ref) || std::any_of(pending.begin(), pending.end(), [&](const Pending& p) { return p.instance == ref; }) ||
		       (walked_ && std::any_of(records_.begin(), records_.end(), [&](const Record& r) { return r.instance == instance; }));
	}

	void Ledger::Protect(Entry& entry, std::uint32_t id)
	{
		countDue_ = countDue_ || !(entry.site.flags & kSite_Protected);
		entry.site.flags |= kSite_Protected;
		if (!protected_.Insert(id) && !full_) {
			full_ = true;
			log::Line("LS !!!! the table of kept sites is full (%zu): every site is kept from now on", protected_.Count());
		}
	}

	void Ledger::Attach(Entry& entry, const FormRef& instance, std::uint32_t id, bool revived)
	{
		Site& s = entry.site;
		s.instance = instance;
		s.flags &= static_cast<std::uint16_t>(~(kSite_Gone | kSite_Unverified));
		s.removedBy = kRemoval_None;
		s.revivals = static_cast<std::uint16_t>(s.revivals + (revived && s.revivals < 0xFFFF ? 1 : 0));
		Protect(entry, id);
		AskReflag(s);
	}

	// A gone entry whose place is this one: the same planet and position. A layout tells two places apart only when both are
	// known; an entry from the backfill has none. Of several the one touched last.
	Entry* Ledger::GoneAt(Book& book, const FormRef& planet, const FormRef& layout, double longitude, double latitude)
	{
		Entry* best = nullptr;
		for (Entry& e : book.state.sites.entries) {
			const Site& s = e.site;
			if ((s.flags & kSite_Gone) && !(s.flags & kSite_NoPosition) && s.kind != kKind_Fixed && planet.Any() && s.planet == planet && s.longitude == longitude && s.latitude == latitude &&
				(!s.layout.Any() || !layout.Any() || s.layout == layout) && (!best || s.lastTouchHour > best->site.lastTouchHour)) {
				best = &e;
			}
		}
		return best;
	}

	void Ledger::Leave(Entry& entry, Removal why)
	{
		Site& s = entry.site;
		s.flags = static_cast<std::uint16_t>((s.flags | kSite_Gone) & ~(kSite_Protected | kSite_Unverified | kSite_Pinned));
		s.removedBy = why;
		s.instance = FormRef{};
		if (s.marker.plugin == FormRef::kRunTime) {
			s.marker = FormRef{};
		}
		rebuild_ = countDue_ = true;
	}

	// The entry of a placed site: the one there is, a gone one that has come back, or a new one. What is known of the place
	// comes from its creation (PEND) and from the engine's own record of it, which the caller has walked for in this frame.
	Entry* Ledger::Enter(Book& book, std::uint32_t instance, std::size_t* named)
	{
		const auto     say = [named] { return !named || ++*named <= kNamed; };
		SiteData&      data = book.state.sites;
		const FormRef  ref = RefOf(book, instance);
		const auto     pending = std::find_if(data.pending.begin(), data.pending.end(), [&](const Pending& p) { return p.instance == ref; });
		const bool     made = pending != data.pending.end();
		FormRef        planet, layout;
		double         longitude = 0, latitude = 0;
		bool           placed = false, requested = false;
		if (made) {
			planet = pending->planet;
			layout = pending->layout;
			longitude = pending->longitude;
			latitude = pending->latitude;
			placed = true;
		}
		if (walked_) {
			const auto record = std::find_if(records_.begin(), records_.end(), [&](const Record& r) { return r.instance == instance; });
			if (record != records_.end()) {
				planet = planet.Any() ? planet : PlanetOf(book, record->body);
				longitude = record->longitude;
				latitude = record->latitude;
				placed = true;
				requested = record->requested;
			}
		}
		if (!layout.Any() && ref.plugin != FormRef::kRunTime) {
			layout = ref;  // placed as it is, without a copy: the worldspace is its own layout
		}
		const std::uint64_t identity = placed ? IdentityOf(book, planet, layout, longitude, latitude) : 0;

		Entry* known = ByInstance(book, ref);
		if (!known) {
			known = identity ? ByIdentity(book, identity) : nullptr;
			known = known || !placed ? known : GoneAt(book, planet, layout, longitude, latitude);
			if (known) {
				Attach(*known, ref, instance, true);
				if (say()) {
					log::Line("LS site %016llX is back as %08X, revivals=%u", static_cast<unsigned long long>(known->site.identity), instance, unsigned{ known->site.revivals });
				}
			}
		}
		if (known) {
			if ((known->site.flags & kSite_Weak) && identity && !ByIdentity(book, identity)) {
				log::Line("LS site %016llX is now known as %016llX", static_cast<unsigned long long>(known->site.identity), static_cast<unsigned long long>(identity));
				Site& s = known->site;
				book.state.spine.Log({ book.hour, spine::kEvent_SiteIdentity, {}, planet, s.identity, identity });
				s.identity = identity;
				s.planet = planet;
				s.layout = layout;
				s.longitude = longitude;
				s.latitude = latitude;
				s.flags &= static_cast<std::uint16_t>(~(kSite_Weak | kSite_NoPosition));
				std::erase_if(data.tombs, [&](const Tomb& t) { return t.identity == identity; });
			} else if (placed && ((known->site.flags & kSite_NoPosition) || (planet.Any() && !known->site.planet.Any()))) {
				// Entered while the site manager or the planet's form was not there. Without a layout it stays weak, but its
				// place is what a later run finds it by (Reconcile.cpp).
				Site& s = known->site;
				s.planet = planet.Any() ? planet : s.planet;
				s.layout = layout.Any() ? layout : s.layout;
				s.longitude = longitude;
				s.latitude = latitude;
				s.flags &= static_cast<std::uint16_t>(~kSite_NoPosition);
				countDue_ = true;
				log::Line("LS site %016llX has a place now: planet=%04X:%06X lon=%.6f lat=%.6f", static_cast<unsigned long long>(s.identity), unsigned{ planet.plugin }, planet.local, longitude, latitude);
			}
			DropPending(book, ref);
			return known;
		}

		Entry e;
		Site& s = e.site;
		s.identity = identity ? identity : WeakIdentity(book.state.campaign, instance, book.utcMs);
		s.kind = requested ? kKind_Quest : kKind_Generated;
		s.flags = static_cast<std::uint16_t>((identity ? 0 : kSite_Weak) | (placed ? 0 : kSite_NoPosition));
		s.planet = planet;
		s.layout = layout;
		s.longitude = longitude;
		s.latitude = latitude;
		s.lastSeenHour = book.hour;
		// It had left the ledger at its limit: the same place, its history starts anew (6.5).
		s.revivals = identity ? static_cast<std::uint16_t>(std::erase_if(data.tombs, [&](const Tomb& t) { return t.identity == identity; }) != 0) : std::uint16_t{ 0 };
		data.entries.push_back(e);
		limitDue_ = true;
		Attach(data.entries.back(), ref, instance, false);
		DropPending(book, ref);
		if (say()) {
			log::Line("LS site %016llX entered: instance=%08X kind=%u planet=%04X:%06X layout=%04X:%06X lon=%.6f lat=%.6f%s", static_cast<unsigned long long>(s.identity), instance,
				unsigned{ s.kind }, unsigned{ planet.plugin }, planet.local, unsigned{ layout.plugin }, layout.local, longitude, latitude, identity ? "" : " weak");
		}
		return &data.entries.back();
	}

	void Ledger::Mark(Book& book, Entry& entry, Touch touch, std::uint32_t hour, bool hourKnown)
	{
		Site&               s = entry.site;
		const std::uint32_t when = std::max(hour, 1u);  // 0 means never
		const std::uint16_t before = s.flags;
		const std::uint32_t stamp = hourKnown ? when : 0;
		switch (touch) {
		case kTouch_Discovered:
			if (!(s.flags & kSite_Discovered)) {
				s.flags |= kSite_Discovered | kSite_Travel;
				s.discoveredHour = stamp;
				s.discoveredUtc = hourKnown ? book.utcMs : 0;
			}
			break;
		case kTouch_Examined:
			if (!(s.flags & kSite_Examined)) {
				s.flags |= kSite_Examined | kSite_Travel;
				s.examinedHour = stamp;
			}
			break;
		case kTouch_Visited:
			if (!(s.flags & kSite_Visited)) {
				s.flags |= kSite_Visited;
				s.firstVisitHour = stamp;
			}
			entry.status.visitedLast = when;
			break;
		}
		// A touch the backfill finds has no hour of its own. New to the entry, it is younger than the last file: not the oldest.
		// One the entry has already says nothing: else every known site would be equally young and the limit had no order.
		if (hourKnown || s.flags != before) {
			s.lastTouchHour = std::max(s.lastTouchHour, when);
		}
	}

	// ---------------------------------------------------------------- the frame job

	void Ledger::Frame(Book& book)
	{
		if (!engine_) {
			return;
		}
		walked_ = false;
		if (due_) {
			DropOldQueue(book);
			Resolve(book, Pass::Load);
			if (due_) {
				return;  // the site manager is not there yet: everything waits, in amnesty
			}
			lastLight_ = book.nowMs;
		}
		if (book.state.backfillOwed && !tried_) {
			Backfill(book);
		}
		DrainCreated(book);
		DrainGone(book);
		DrainMarkers(book);
		if (book.nowMs - lastPoll_ >= kVisitPollMs) {
			lastPoll_ = book.nowMs;
			PollVisit(book);
		}
		if (book.nowMs - lastLight_ >= kLightPassMs) {
			lastLight_ = book.nowMs;
			walked_ = false;  // a walk of before DrainGone may name what is gone since
			Resolve(book, Pass::Light);
			if (book.state.backfillOwed && !tried_) {
				Backfill(book);  // that pass found too many missing
			}
		}
		if (!reflag_.empty()) {
			Reflag(book);
		}
		if (limitDue_) {
			Limit(book);
		}
		if (rebuild_) {
			Rebuild(book);
		}
		CountLimit(book);

		const std::uint64_t dropped = created_.Dropped() + gone_.Dropped();
		if (dropped != dropsLogged_ || stale_ || lost_) {
			log::Line("LS site events: rings full %llu in all, of an older load %u, without a use %u", static_cast<unsigned long long>(dropped), stale_, lost_);
			dropsLogged_ = dropped;
			stale_ = lost_ = 0;
		}
	}

	// Once a frame at most, for its cost. Guards may probe at any time (ProtectedSet.h).
	void Ledger::Rebuild(Book& book)
	{
		rebuild_ = false;
		std::vector<std::uint32_t> ids = extra_;
		{
			const std::lock_guard hold(book.lock);
			for (const Entry& e : book.state.sites.entries) {
				if (e.site.flags & kSite_Protected) {
					ids.push_back(InstanceId(book, e.site));
				}
			}
		}
		const bool fits = protected_.Rebuild(ids);
		if (!fits && !full_) {
			log::Line("LS !!!! the table of kept sites is full: every site is kept from now on");
		}
		full_ = !fits;
	}
}
