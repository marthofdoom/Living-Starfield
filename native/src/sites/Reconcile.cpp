#include "Ledger.h"

#include "Log.h"
#include "SettingLimits.h"

#include <algorithm>
#include <tuple>

// The ledger against the live forms (Docs/PLAN-STARTER.md 6.4): after every load and at a campaign's start, as a light
// pass once a minute, and behind a backfill that ran to its end, which decides about what is missing.
//
// A load gives new form ids to the placed sites that are not in the world at that moment: to all of them in a new run of the
// game, and within one run to those the engine has removed since the save (LOG W6: 33 of 38; READ: their loader 0x18B3E30 asks
// the table of 0x180B410 for them). The ids of our file are then the old ones: free, or another form's. So behind a load the
// place decides, from the engine's own records, and an id counts only where they do not contradict it.
namespace ls::sites
{
	namespace
	{
		bool CanMove(const Site& s) { return !(s.flags & kSite_NoPosition) && s.kind != kKind_Fixed; }
		bool IsRunTime(std::uint32_t id) { return (id >> 24) == 0xFF; }
	}

	// A site without a planet is asking: whether this record of its position is known to be somebody else's, by its planet or by
	// its instance.
	bool Ledger::IsPlaceOfAnother(Book& book, const Record& record, const void* self)
	{
		const SiteData& data = book.state.sites;
		const FormRef   planet = PlanetOf(book, record.body), instance = RefOf(book, record.instance);
		const auto      there = [&](const auto& s) {
			return &s != self && ((instance.Any() && s.instance == instance) || (planet.Any() && s.planet == planet && s.longitude == record.longitude && s.latitude == record.latitude));
		};
		return std::any_of(data.entries.begin(), data.entries.end(), [&](const Entry& e) { return CanMove(e.site) && there(e.site); }) ||
		       std::any_of(data.pending.begin(), data.pending.end(), there);
	}

	// The instances the last walk found at this place whose form is there. No planet: the engine had no form for it when the
	// site was entered, and the position decides alone. Two bodies can have a site at the same two numbers, so what is known to
	// be another one's is left out, and who looks for the site takes the answer only when it is one instance.
	std::vector<std::uint32_t> Ledger::HeldAt(Book& book, const FormRef& planet, double longitude, double latitude, const void* self)
	{
		if (places_.empty()) {
			for (const Record& r : records_) {
				if (r.instance && r.longitude == r.longitude && r.latitude == r.latitude) {  // a number: they are sorted
					places_.push_back(r);
				}
			}
			std::sort(places_.begin(), places_.end(), [](const Record& a, const Record& b) { return std::tie(a.longitude, a.latitude) < std::tie(b.longitude, b.latitude); });
		}
		std::vector<std::uint32_t> out;
		if (longitude != longitude || latitude != latitude) {
			return out;
		}
		const auto place = std::tie(longitude, latitude);
		auto       at = std::lower_bound(places_.begin(), places_.end(), place, [](const Record& r, const auto& p) { return std::tie(r.longitude, r.latitude) < p; });
		for (; at != places_.end() && at->longitude == longitude && at->latitude == latitude; ++at) {
			const void* const form = engine_->forms.lookupForm(at->instance);
			if (form && game::At<std::uint8_t>(form, game::kForm_Type) == game::kType_Worldspace && (planet.Any() ? PlanetOf(book, at->body) == planet : !IsPlaceOfAnother(book, *at, self))) {
				out.push_back(at->instance);
			}
		}
		return out;
	}

	// The engine's records say that this instance is not the site of that place: they hold another one there, or it elsewhere,
	// or nothing there and it nowhere. The last says something only of an id the game gave out itself, and only while ids work.
	bool Ledger::IsOther(Book& book, std::uint32_t id, const FormRef& planet, double longitude, double latitude, const void* self)
	{
		const std::vector<std::uint32_t> held = HeldAt(book, planet, longitude, latitude, self);
		if (!held.empty()) {
			return std::find(held.begin(), held.end(), id) == held.end();
		}
		return std::any_of(records_.begin(), records_.end(), [&](const Record& r) { return r.instance == id; }) || (idsWork_ && IsRunTime(id));
	}

	// The same for an entry whose own place is not known: the instance is in no record, or at the place of another entry or of
	// a created site. An id that went to a site nobody knows is not noticed: that one is kept too.
	bool Ledger::IsOtherWithoutPlace(Book& book, std::uint32_t id)
	{
		const auto record = std::find_if(records_.begin(), records_.end(), [&](const Record& r) { return r.instance == id; });
		if (record == records_.end()) {
			return idsWork_ && IsRunTime(id);
		}
		const SiteData& data = book.state.sites;
		const FormRef   planet = PlanetOf(book, record->body);
		const auto      there = [&](const auto& s) { return s.planet == planet && s.longitude == record->longitude && s.latitude == record->latitude; };
		return std::any_of(data.entries.begin(), data.entries.end(), [&](const Entry& e) { return CanMove(e.site) && there(e.site); }) ||
		       std::any_of(data.pending.begin(), data.pending.end(), there);
	}

	// PEND behind a load: the layouts are known here only. A created site whose id is not its own any more gets the one of its
	// place, or none. Returns how many were found again.
	std::size_t Ledger::MovePending(Book& book)
	{
		std::vector<Pending>&    pending = book.state.sites.pending;
		std::vector<std::size_t> moved;
		for (std::size_t i = 0; i < pending.size(); ++i) {
			Pending& p = pending[i];
			Site     probe;
			probe.instance = p.instance;
			const std::uint32_t id = InstanceId(book, probe);
			if (id == 0 || IsOther(book, id, p.planet, p.longitude, p.latitude, &p)) {
				p.instance = FormRef{};  // of all of them first: an old id may be the new one of the next
				moved.push_back(i);
			}
		}
		std::size_t found = 0;
		for (const std::size_t i : moved) {
			const std::vector<std::uint32_t> held = HeldAt(book, pending[i].planet, pending[i].longitude, pending[i].latitude, &pending[i]);
			if (!pending[i].planet.Any() && held.size() != 1) {
				continue;
			}
			for (const std::uint32_t id : held) {
				const FormRef ref = RefOf(book, id);
				if (std::none_of(pending.begin(), pending.end(), [&](const Pending& p) { return p.instance == ref; })) {
					pending[i].instance = ref;
					++found;
					break;
				}
			}
		}
		return found;
	}

	// An entry whose place the engine's own records hold under an instance that is no entry's: the same planet and the same
	// position. The missing entries come first: a gone one must not take their place.
	void Ledger::FindMoved(Book& book, std::vector<std::size_t>& missing, bool gone, std::size_t& moved, std::size_t& back)
	{
		SiteData&   data = book.state.sites;
		std::size_t named = 0;
		const auto  found = [&](Entry& e) {
			Site& s = e.site;
			if (!CanMove(s)) {
				return false;
			}
			const std::vector<std::uint32_t> held = HeldAt(book, s.planet, s.longitude, s.latitude, &s);
			if (!s.planet.Any() && held.size() > 1) {
				// One of them is the site. None is taken for it, and none may go.
				if (!(s.flags & kSite_Gone) || s.removedBy == kRemoval_Missing) {
					extra_.insert(extra_.end(), held.begin(), held.end());
					rebuild_ = true;
					log::Line("LS site %016llX has no planet, and the game holds %zu sites at its position: none is taken for it, all are kept", static_cast<unsigned long long>(s.identity), held.size());
				}
				return false;
			}
			for (const std::uint32_t id : held) {
				const FormRef ref = RefOf(book, id);
				const bool    other = std::any_of(data.pending.begin(), data.pending.end(),
					   [&](const Pending& p) { return p.instance == ref && p.layout.Any() && s.layout.Any() && p.layout != s.layout; });  // the spot holds another layout now
				if (other || ByInstance(book, ref)) {
					continue;
				}
				const bool wasGone = (s.flags & kSite_Gone) != 0;
				Attach(e, ref, id, wasGone);
				if (s.marker.plugin == FormRef::kRunTime) {
					s.marker = FormRef{};  // an id of the older instance
				}
				s.lastSeenHour = book.hour;
				Enter(book, id);  // known by its instance now: PEND may name a weak one, and is done with it
				if (++named <= kNamed) {
					log::Line("LS site %016llX is %s as %08X", static_cast<unsigned long long>(s.identity), wasGone ? "back" : "held by the game now", id);
				}
				return true;
			}
			return false;
		};
		moved = std::erase_if(missing, [&](std::size_t i) { return found(data.entries[i]); });
		if (gone) {
			for (Entry& e : data.entries) {
				back += (e.site.flags & kSite_Gone) && found(e);
			}
		}
		if (named > kNamed) {
			log::Line("LS ... and %zu more: %zu sites found again by their place, %zu of them were gone", named - kNamed, named, back);
		}
	}

	void Ledger::Resolve(Book& book, Pass pass)
	{
		SiteData&                  data = book.state.sites;
		std::vector<std::size_t>   missing;
		std::vector<std::uint32_t> ids(data.entries.size(), 0);
		std::size_t                live = 0, found = 0, moved = 0, back = 0, blind = 0, placeless = 0;
		bool                       gone = false, ask = !data.pending.empty();
		{
			const std::lock_guard hold(book.lock);  // a save may add to PLUG
			for (std::size_t i = 0; i < data.entries.size(); ++i) {
				const Site& s = data.entries[i].site;
				// A fixed place has no instance. Any other one without is one whose id was another site's.
				if ((s.flags & kSite_Gone) || (!s.instance.Any() && s.kind == kKind_Fixed)) {
					gone = gone || ((s.flags & kSite_Gone) && CanMove(s));
					continue;
				}
				++live;
				ids[i] = InstanceId(book, s);
				blind += s.kind != kKind_Fixed && (s.flags & kSite_NoPosition);
				if (ids[i]) {
					++found;
					placeless += s.kind != kKind_Fixed && !CanMove(s);
					ask = ask || s.kind != kKind_Fixed;
				} else if (pass != Pass::Light || !(s.flags & kSite_Unverified)) {
					missing.push_back(i);
				}
			}
		}
		// What was called gone too early is found again by the walk of the next load.
		gone = gone && pass != Pass::Light;
		ask = ask && pass != Pass::Light;  // between two loads an id stays, and Create.cpp sees one that is given away
		if ((!missing.empty() || gone || ask || placeless) && !walked_) {
			walked_ = Walk(*engine_, records_);
			if (!walked_ && (!missing.empty() || gone || ask)) {
				return;  // no site manager now: the load's pass stays due, the light one comes again
			}
		}

		const std::lock_guard hold(book.lock);
		if (book.LoadBegun()) {
			return;  // the world is being taken down: what did not resolve says nothing
		}
		limitDue_ = countDue_ = true;
		if (pass != Pass::Light) {
			due_ = false;
			rebuild_ = true;
		}
		places_.clear();
		std::size_t others = 0, renamed = 0;
		if (ask) {
			std::size_t held = 0, resolves = 0;
			for (const Record& r : records_) {
				const void* const form = r.instance ? engine_->forms.lookupForm(r.instance) : nullptr;
				held += r.instance != 0;
				resolves += form && game::At<std::uint8_t>(form, game::kForm_Type) == game::kType_Worldspace;
			}
			idsWork_ = held != 0 && resolves == held;
			for (std::size_t i = 0; i < data.entries.size(); ++i) {
				Site& s = data.entries[i].site;
				if (ids[i] && s.kind != kKind_Fixed && (CanMove(s) ? IsOther(book, ids[i], s.planet, s.longitude, s.latitude, &s) : IsOtherWithoutPlace(book, ids[i]))) {
					ids[i] = 0;
					s.instance = FormRef{};
					missing.push_back(i);
					--found;
					++others;
				}
			}
			renamed = MovePending(book);
		}
		for (std::size_t i = 0; i < data.entries.size(); ++i) {
			if (ids[i]) {
				Entry& e = data.entries[i];
				e.site.lastSeenHour = book.hour;
				e.site.flags &= static_cast<std::uint16_t>(~kSite_Unverified);
				if (e.site.kind != kKind_Fixed) {
					Protect(e, ids[i]);
				}
				if (pass == Pass::Load && e.site.revivals) {
					AskReflag(e.site);  // the save may have been made between its return and its marker's
				}
			}
		}
		if (!missing.empty() || gone) {
			FindMoved(book, missing, gone, moved, back);
		}

		if (pass == Pass::Load && blind) {
			// Nothing here finds a site again whose id is new and whose place nobody knows, and an id that some record names can be
			// a stranger's. The engine's own marks of what the player discovered or examined lead to it: the backfill enters it
			// anew, in this frame, before any guard is precise.
			book.state.backfillOwed = true;
			log::Line("LS %zu sites have no known place: the backfill looks for them", blind);
		}
		if (pass != Pass::Load && walked_) {
			// In the run in which it was entered the id leads to its place. Behind a load the backfill comes first: it enters the
			// real site if the id is a stranger's now.
			for (std::size_t i = 0; i < ids.size(); ++i) {
				if (ids[i] && data.entries[i].site.kind != kKind_Fixed && (!CanMove(data.entries[i].site) || !data.entries[i].site.planet.Any())) {
					Enter(book, ids[i]);  // the entry of that id: it gets what the record says
				}
			}
		}
		if (!missing.empty()) {
			const std::size_t allowed = std::max<std::size_t>(limits::kMissingSites, live * limits::kMissingPercent / 100);
			// Behind the backfill's walk any number may be missing: every instance the engine holds has an id that resolves
			// (else the backfill were not done) and there is at least one, so ids work, and what neither its id nor its place
			// finds is not in this world. To keep every site for it would keep nothing.
			const bool proven = pass == Pass::Walked && std::any_of(records_.begin(), records_.end(), [](const Record& r) { return r.instance != 0; });
			if (proven || (pass != Pass::Walked && book.trusted && !unproven_ && missing.size() <= allowed)) {
				std::size_t named = 0;
				for (const std::size_t i : missing) {
					Leave(data.entries[i], kRemoval_Missing);
					if (++named <= allowed) {
						log::Line("LS site %016llX is missing: its seed stays", static_cast<unsigned long long>(data.entries[i].site.identity));
					}
				}
				if (named > allowed) {
					log::Line("LS ... and %zu more: %zu sites are missing", named - allowed, named);
				}
			} else {
				for (const std::size_t i : missing) {
					data.entries[i].site.flags |= kSite_Unverified;
				}
				if (pass == Pass::Walked) {
					unproven_ = book.state.backfillOwed = true;
					log::Line("LS !!!! %zu of %zu kept sites are not in this world, and the game holds no site that could show whether ids work: none is given up, every site is kept until the next load",
						missing.size(), live);
				} else if (book.trusted && !unproven_) {
					book.state.backfillOwed = true;
					tried_ = false;
					log::Line("LS !!!! %zu of %zu kept sites are not in this world (limit %zu): the backfill decides", missing.size(), live, allowed);
				} else {
					log::Line("LS not verified: %zu of %zu kept sites are not in this world (limit %zu)", missing.size(), live, allowed);
				}
			}
		}

		// Gone and without a place: nothing can bring it back, and it would count toward the limit for good. A worldspace of the
		// running game that no record of the site manager names would leave one behind for each visit after a load.
		const std::size_t dropped = std::erase_if(data.entries, [](const Entry& e) { return (e.site.flags & kSite_Gone) && (e.site.flags & kSite_NoPosition) && e.site.kind != kKind_Fixed; });
		if (dropped) {
			log::Line("LS %zu gone sites without a known place are not kept", dropped);
		}

		const std::size_t before = data.pending.size();
		std::erase_if(data.pending, [&](const Pending& p) {
			Site probe;
			probe.instance = p.instance;
			return InstanceId(book, probe) == 0 || ByInstance(book, p.instance) != nullptr;
		});
		if (others || renamed) {
			log::Line("LS the game has given sites other form ids: %zu ids of kept ones were not theirs any more, %zu created ones found again at their place", others, renamed);
		}
		if (pass != Pass::Light) {
			log::Line("LS sites=%zu live=%zu resolved=%zu attached=%zu back=%zu missing=%zu created=%zu (dropped %zu) left=%zu waiting=%zu", data.entries.size(), live, found, moved, back,
				missing.size(), data.pending.size(), before - data.pending.size(), data.tombs.size(), data.undrained.size());
		}
	}
}
