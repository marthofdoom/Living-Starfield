#include "Ledger.h"

#include "Log.h"

#include <cstring>

// What the seats P1 to P7 answer (Docs/PLAN-STARTER.md 5.2). Any thread, the site manager's lock held by the engine: a few
// atomic reads, one probe (at most ProtectedSet::kTries), one ring push. True is never returned without the original having removed the site: the callers
// would erase the record or count a removal that did not happen (5.3).
namespace ls::sites
{
	namespace
	{
		std::uint32_t IdOf(const void* form) { return form ? game::At<std::uint32_t>(form, game::kForm_Id) : 0; }
	}

	Ledger::Word Ledger::GuardRemove(OriginalFn original, Word record, Removal route, Now now)
	{
		// Read first: RemoveOne clears the record's form.
		const std::uint32_t id = record ? IdOf(game::At<const void*>(reinterpret_cast<const void*>(record), game::kSite_Form)) : 0;
		return now.amnesty || protected_.Contains(id) ? 0 : WatchRemove(original, record, route, now);
	}

	Ledger::Word Ledger::GuardTest(OriginalFn original, Word instance, Now now)
	{
		if (instance && (now.amnesty || protected_.Contains(IdOf(reinterpret_cast<const void*>(instance))))) {
			return 0;
		}
		return original(instance);  // it answers true for null (0x1328E1E)
	}

	Ledger::Word Ledger::WatchRemove(OriginalFn original, Word record, Removal route, Now now)
	{
		Gone gone;
		if (record) {
			const auto* const r = reinterpret_cast<const std::uint8_t*>(record);
			gone.instance = IdOf(game::At<const void*>(r, game::kSite_Form));
			gone.longitude = game::At<double>(r, game::kSite_Position);
			gone.latitude = game::At<double>(r, game::kSite_Position + 8);
		}
		gone.route = route;
		gone.stamp = now.stamp;
		const Word result = original(record);
		if ((result & 0xFF) != 0 && gone.instance != 0) {
			gone_.Push(gone);
		}
		return result;
	}

	// The frame job: what the seats saw removed.
	void Ledger::DrainGone(Book& book)
	{
		Gone gone;
		if (!gone_.Pop(gone)) {
			return;
		}
		const std::lock_guard hold(book.lock);
		do {
			if (gone.stamp != book.stamp) {
				++stale_;
				continue;
			}
			// An id of a deleted instance is free again: the position tells an entry of the same id apart.
			const FormRef ref = RefOf(book, gone.instance);
			const auto    same = [&](double longitude, double latitude) { return longitude == gone.longitude && latitude == gone.latitude; };
			std::erase_if(book.state.sites.pending, [&](const Pending& p) { return p.instance == ref && same(p.longitude, p.latitude); });
			Entry* const e = ByInstance(book, ref);
			if (e && ((e->site.flags & kSite_NoPosition) || same(e->site.longitude, e->site.latitude))) {
				Leave(*e, gone.route);
				log::Line("LS site %016llX: the game removed its copy (reason %u)", static_cast<unsigned long long>(e->site.identity), unsigned{ gone.route });
			}
		} while (gone_.Pop(gone));
	}
}
