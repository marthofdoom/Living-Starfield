#include "Ledger.h"

#include "Log.h"

#include <algorithm>

// Sites the engine has made (seats T2 to T4, Docs/PLAN-STARTER.md 6.3): kept in PEND with the planet, the layout and the
// position nothing else can tell later, until somebody touches the site or it is gone again.
namespace ls::sites
{
	void Ledger::DrainCreated(Book& book)
	{
		Creation c;
		if (!created_.Pop(c)) {
			return;
		}
		const std::lock_guard hold(book.lock);
		std::uint32_t         body = 0;
		FormRef               planet;
		do {
			if (c.stamp != book.stamp) {
				++stale_;
				continue;
			}
			if (c.body != body) {
				body = c.body;
				planet = PlanetOf(book, body);
			}
			if (!planet.Any() || c.instance == 0) {
				++lost_;
				continue;
			}
			const FormRef       ref = RefOf(book, c.instance), layout = RefOf(book, c.layout);
			const std::uint64_t identity = IdentityOf(book, planet, layout, c.longitude, c.latitude);
			// The creation of a site that has left the ledger can come late: it names the layout, and the site has left all the same.
			const bool left = std::any_of(book.state.sites.pending.begin(), book.state.sites.pending.end(), [&](const Pending& p) {
				return p.instance == ref && p.route == kRoute_Left && p.longitude == c.longitude && p.latitude == c.latitude && (!p.layout.Any() || p.layout == layout);
			});
			DropPending(book, ref);
			book.state.sites.pending.push_back({ ref, planet, layout, c.longitude, c.latitude, book.hour, left ? std::uint8_t{ kRoute_Left } : static_cast<std::uint8_t>(c.route) });

			Entry* const held = ByInstance(book, ref);
			if (held && held->site.identity != identity) {
				if ((held->site.flags & kSite_Weak) && ((held->site.flags & kSite_NoPosition) || (held->site.longitude == c.longitude && held->site.latitude == c.latitude))) {
					Enter(book, c.instance);  // its own creation came late: now it is known
					continue;
				}
				Leave(*held, kRemoval_Missing);  // the engine has given its id to another site
				log::Line("LS site %016llX: gone, its form id is another site's now", static_cast<unsigned long long>(held->site.identity));
			}
			// The same place again: planet, layout and position; the layout of an entry from the backfill is not known. A site that left at the ledger's limit waits for a touch (6.5).
			if ((identity && ByIdentity(book, identity)) || GoneAt(book, planet, layout, c.longitude, c.latitude)) {
				Enter(book, c.instance);
			}
		} while (created_.Pop(c));
	}
}
