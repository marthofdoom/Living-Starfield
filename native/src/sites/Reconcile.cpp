#include "Ledger.h"

#include "Log.h"
#include "SettingLimits.h"

#include <algorithm>
#include <tuple>

// The ledger against the live forms (Docs/PLAN-STARTER.md 6.4): after every load and at a campaign's start, as a light
// pass once a minute, and behind a backfill that ran to its end, which decides about what is missing.
namespace ls::sites
{
	namespace
	{
		bool CanMove(const Site& s) { return !(s.flags & kSite_NoPosition) && s.kind != kKind_Fixed && s.planet.Any(); }
	}

	// An entry whose place the engine's own records hold under an instance that is no entry's: the same planet and the same
	// position. The missing entries come first: a gone one must not take their place.
	void Ledger::FindMoved(Book& book, std::vector<std::size_t>& missing, bool gone, std::size_t& moved, std::size_t& back)
	{
		SiteData&                  data = book.state.sites;
		std::vector<const Record*> places;
		for (const Record& r : records_) {
			if (r.instance && r.longitude == r.longitude && r.latitude == r.latitude) {  // a number: they are sorted
				places.push_back(&r);
			}
		}
		const auto before = [](const Record* a, const Record* b) { return std::tie(a->longitude, a->latitude) < std::tie(b->longitude, b->latitude); };
		std::sort(places.begin(), places.end(), before);

		const auto found = [&](Entry& e) {
			Site& s = e.site;
			if (!CanMove(s) || s.longitude != s.longitude || s.latitude != s.latitude) {
				return false;
			}
			Record place;
			place.longitude = s.longitude;
			place.latitude = s.latitude;
			const auto [first, last] = std::equal_range(places.begin(), places.end(), &place, before);
			for (auto at = first; at != last; ++at) {
				const std::uint32_t id = (*at)->instance;
				const void* const   form = engine_->forms.lookupForm(id);
				if (!form || game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_Worldspace || PlanetOf(book, (*at)->body) != s.planet) {
					continue;
				}
				const FormRef ref = RefOf(book, id);
				const bool    other = std::any_of(data.pending.begin(), data.pending.end(),
					   [&](const Pending& p) { return p.instance == ref && p.layout.Any() && s.layout.Any() && p.layout != s.layout; });  // the spot holds another layout now
				if (other || ByInstance(book, ref)) {
					continue;
				}
				const bool wasGone = (s.flags & kSite_Gone) != 0;
				Attach(e, ref, id, wasGone);
				s.lastSeenHour = book.hour;
				Enter(book, id);  // known by its instance now: PEND may name a weak one, and is done with it
				log::Line("LS site %016llX is %s as %08X", static_cast<unsigned long long>(s.identity), wasGone ? "back" : "held by the game now", id);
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
	}

	void Ledger::Resolve(Book& book, Pass pass)
	{
		SiteData&                  data = book.state.sites;
		std::vector<std::size_t>   missing;
		std::vector<std::uint32_t> ids(data.entries.size(), 0);
		std::size_t                live = 0, found = 0, moved = 0, back = 0;
		bool                       gone = false;
		{
			const std::lock_guard hold(book.lock);  // a save may add to PLUG
			for (std::size_t i = 0; i < data.entries.size(); ++i) {
				const Site& s = data.entries[i].site;
				if ((s.flags & kSite_Gone) || !s.instance.Any()) {
					gone = gone || ((s.flags & kSite_Gone) && CanMove(s));
					continue;
				}
				++live;
				ids[i] = InstanceId(book, s);
				if (ids[i]) {
					++found;
				} else if (pass != Pass::Light || !(s.flags & kSite_Unverified)) {
					missing.push_back(i);
				}
			}
		}
		// What was called gone too early is found again by the walk of the next load.
		gone = gone && pass != Pass::Light;
		if ((!missing.empty() || gone) && !walked_) {
			walked_ = Walk(*engine_, records_);
			if (!walked_) {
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
		for (std::size_t i = 0; i < data.entries.size(); ++i) {
			if (ids[i]) {
				Entry& e = data.entries[i];
				e.site.lastSeenHour = book.hour;
				e.site.flags &= static_cast<std::uint16_t>(~kSite_Unverified);
				if (e.site.kind != kKind_Fixed) {
					Protect(e, ids[i]);
				}
			}
		}
		if (!missing.empty() || gone) {
			FindMoved(book, missing, gone, moved, back);
		}

		if (!missing.empty()) {
			const std::size_t allowed = std::max<std::size_t>(limits::kMissingSites, live * limits::kMissingPercent / 100);
			// Behind the backfill's walk any number may be missing: every instance the engine holds has an id that resolves
			// (else the backfill were not done) and there is at least one, so ids work, and what neither its id nor its place
			// finds is not in this world. To keep every site for it would keep nothing.
			const bool proven = pass == Pass::Walked && std::any_of(records_.begin(), records_.end(), [](const Record& r) { return r.instance != 0; });
			if (proven || (pass != Pass::Walked && book.trusted && !unproven_ && missing.size() <= allowed)) {
				for (const std::size_t i : missing) {
					Leave(data.entries[i], kRemoval_Missing);
					log::Line("LS site %016llX is missing: its seed stays", static_cast<unsigned long long>(data.entries[i].site.identity));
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

		const std::size_t before = data.pending.size();
		std::erase_if(data.pending, [&](const Pending& p) {
			Site probe;
			probe.instance = p.instance;
			return InstanceId(book, probe) == 0 || ByInstance(book, p.instance) != nullptr;
		});
		if (pass != Pass::Light) {
			log::Line("LS sites=%zu live=%zu resolved=%zu attached=%zu back=%zu missing=%zu created=%zu (dropped %zu) left=%zu waiting=%zu", data.entries.size(), live, found, moved, back,
				missing.size(), data.pending.size(), before - data.pending.size(), data.tombs.size(), data.undrained.size());
		}
	}
}
