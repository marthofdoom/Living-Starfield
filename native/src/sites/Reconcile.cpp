#include "Ledger.h"

#include "Log.h"
#include "SettingLimits.h"

#include <algorithm>
#include <cstring>

// The ledger against the live forms (Docs/PLAN-STARTER.md 6.4): after every load and at a campaign's start, and as a light
// pass once a minute.
namespace ls::sites
{
	void Ledger::Resolve(Book& book, bool light)
	{
		SiteData&                  data = book.state.sites;
		std::vector<std::size_t>   missing;
		std::vector<std::uint32_t> ids(data.entries.size(), 0);
		std::size_t                live = 0, found = 0, attached = 0;
		{
			const std::lock_guard hold(book.lock);  // a save may add to PLUG
			for (std::size_t i = 0; i < data.entries.size(); ++i) {
				const Site& s = data.entries[i].site;
				if ((s.flags & kSite_Gone) || !s.instance.Any()) {
					continue;
				}
				++live;
				ids[i] = InstanceId(book, s);
				if (ids[i]) {
					++found;
				} else if (!light || !(s.flags & kSite_Unverified)) {
					missing.push_back(i);
				}
			}
		}
		if (!missing.empty() && !walked_) {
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
		if (!light) {
			due_ = false;
			broken_ = false;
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
		// An instance under another id: the same planet and the same 16 bytes of position in the engine's own records.
		std::erase_if(missing, [&](std::size_t i) {
			Entry& e = data.entries[i];
			for (const Record& r : records_) {
				if (r.instance == 0 || (e.site.flags & kSite_NoPosition) || std::memcmp(&r.longitude, &e.site.longitude, 8) != 0 || std::memcmp(&r.latitude, &e.site.latitude, 8) != 0 ||
					!e.site.planet.Any() || PlanetOf(book, r.body) != e.site.planet) {
					continue;
				}
				const FormRef ref = RefOf(book, r.instance);
				if (ByInstance(book, ref)) {
					continue;
				}
				Attach(e, ref, r.instance, false);
				e.site.lastSeenHour = book.hour;
				DropPending(book, ref);
				++attached;
				log::Line("LS site %016llX is held by the game as %08X now", static_cast<unsigned long long>(e.site.identity), r.instance);
				return true;
			}
			return false;
		});

		if (!missing.empty()) {
			const std::size_t allowed = std::max<std::size_t>(limits::kMissingSites, live * limits::kMissingPercent / 100);
			if (book.trusted && missing.size() <= allowed) {
				for (const std::size_t i : missing) {
					Leave(data.entries[i], kRemoval_Missing);
					log::Line("LS site %016llX is missing: its seed stays", static_cast<unsigned long long>(data.entries[i].site.identity));
				}
			} else {
				for (const std::size_t i : missing) {
					data.entries[i].site.flags |= kSite_Unverified;
				}
				// An older base is not expected to fit; the backfill that is owed for it ends in a pass of its own.
				broken_ = broken_ || book.trusted;
				log::Line("LS %s %zu of %zu kept sites are not in this world (limit %zu)%s", book.trusted ? "!!!!" : "older data:", missing.size(), live, allowed,
					book.trusted ? ": something is wrong with the ids as a whole; every site is kept in this session" : "");
			}
		}

		const std::size_t before = data.pending.size();
		std::erase_if(data.pending, [&](const Pending& p) {
			Site probe;
			probe.instance = p.instance;
			return InstanceId(book, probe) == 0 || ByInstance(book, p.instance) != nullptr;
		});
		if (!light) {
			log::Line("LS sites=%zu live=%zu resolved=%zu attached=%zu missing=%zu created=%zu (dropped %zu) left=%zu waiting=%zu", data.entries.size(), live, found, attached,
				missing.size(), data.pending.size(), before - data.pending.size(), data.tombs.size(), data.undrained.size());
		}
	}
}
