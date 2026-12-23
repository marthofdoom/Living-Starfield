#include "Ledger.h"

#include "Log.h"
#include "Notice.h"
#include "SettingLimits.h"

#include <algorithm>

// The ledger's own limit (Docs/PLAN-STARTER.md 6.5) and the engine's count limit (5.4).
namespace ls::sites
{
	namespace
	{
		bool Counts(const Site& s) { return s.kind != kKind_Fixed; }
	}

	void Ledger::Limit(Book& book)
	{
		limitDue_ = false;
		SiteData&                data = book.state.sites;
		std::vector<std::size_t> order;
		for (std::size_t i = 0; i < data.entries.size(); ++i) {
			if (Counts(data.entries[i].site)) {
				order.push_back(i);
			}
		}
		if (order.size() <= limits::kKeepSites) {
			grownLogged_ = false;
			return;
		}
		std::size_t excess = order.size() - limits::kKeepSites;
		std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return data.entries[a].site.lastTouchHour < data.entries[b].site.lastTouchHour; });

		// The engine is asked with no lock of ours held, the oldest first, and no more than needed.
		std::vector<std::size_t>   leave, pinned;
		std::vector<std::uint32_t> ids(data.entries.size(), 0);
		{
			const std::lock_guard hold(book.lock);
			for (const std::size_t i : order) {
				ids[i] = data.entries[i].site.flags & kSite_Gone ? 0 : InstanceId(book, data.entries[i].site);
			}
		}
		for (const std::size_t i : order) {
			if (leave.size() == excess) {
				break;
			}
			const Site&         s = data.entries[i].site;
			const std::uint32_t id = ids[i];
			void* const         form = id ? engine_->forms.lookupForm(id) : nullptr;
			// The player's ship or outpost is there; a quest wants it; the player is in it.
			if (form && (s.kind == kKind_Quest || id == visited_ || !engine_->canRemove(form))) {
				pinned.push_back(i);
			} else {
				leave.push_back(i);
			}
		}
		const std::lock_guard hold(book.lock);
		for (const std::size_t i : pinned) {
			data.entries[i].site.flags |= kSite_Pinned;
		}
		for (const std::size_t i : leave) {
			const Site& s = data.entries[i].site;
			// While the game still has it, a touch can bring it back (6.5): only PEND can tell its identity then. And the engine's
			// mark must not: PEND shows a backfill that it has left (HasLeft), also for a weak one.
			if (ids[i] && !(s.flags & kSite_NoPosition)) {
				DropPending(book, s.instance);
				data.pending.push_back({ s.instance, s.planet, s.layout, s.longitude, s.latitude, book.hour, kRoute_Left });
			}
			data.tombs.push_back({ s.identity, book.hour, kRemoval_Limit, s.flags });
			book.state.spine.Log({ book.hour, spine::kEvent_SiteLeft, {}, s.planet, s.identity, s.lastTouchHour });
			log::Line("LS site %016llX leaves the ledger, last touched at hour %u: the game may delete it now", static_cast<unsigned long long>(s.identity), s.lastTouchHour);
		}
		std::sort(leave.begin(), leave.end(), std::greater<>());
		for (const std::size_t i : leave) {
			data.entries.erase(data.entries.begin() + static_cast<std::ptrdiff_t>(i));
		}
		if (data.tombs.size() > limits::kKeepTombs) {
			data.tombs.erase(data.tombs.begin(), data.tombs.end() - static_cast<std::ptrdiff_t>(limits::kKeepTombs));
		}
		rebuild_ = countDue_ = true;
		excess -= leave.size();
		if (excess && !grownLogged_) {
			grownLogged_ = true;
			log::Line("LS !!!! %zu sites more than the limit of %u, and the game or a quest needs every old one: the ledger grows", excess, limits::kKeepSites);
			notice::Raise(notice::kFault_LedgerGrown);
		}
	}

	std::uint32_t Ledger::CurrentBody() const
	{
		const void* const state = *static_cast<void* const volatile*>(engine_->planetState);
		return state ? game::At<std::uint32_t>(state, game::kPlanetState_Body) : 0;
	}

	// Route R1 counts the candidates of other planets than the player's. The sites we keep there must not push out the ones
	// the game keeps by itself, so its limit is raised by their number; those on the player's own planet are never candidates.
	void Ledger::CountLimit(Book& book)
	{
		std::uint8_t* const setting = engine_->maxSavedOverlays;
		const std::uint32_t body = CurrentBody();
		if (!setting || countStopped_ || (!countDue_ && body == countBody_)) {
			return;
		}
		countDue_ = false;
		countBody_ = body;
		std::uint32_t elsewhere = 0;
		{
			const std::lock_guard hold(book.lock);
			const FormRef         here = PlanetOf(book, body);
			for (const Entry& e : book.state.sites.entries) {
				elsewhere += (e.site.flags & kSite_Protected) && !(here.Any() && e.site.planet == here);
			}
		}
		const std::uint32_t want = limits::kVanillaSavedOverlays + elsewhere, now = game::Load32(setting + game::kSetting_Value);
		if (countStored_ == 0 && now != limits::kVanillaSavedOverlays) {
			countStopped_ = true;
			log::Line("LS !!!! uPlanetContentMaxSavedOverlays is %u, not %u: something else set it, it is left alone", now, limits::kVanillaSavedOverlays);
			return;
		}
		if (want != now) {
			game::Store32(setting + game::kSetting_Value, want);
			log::Line("LS uPlanetContentMaxSavedOverlays %u -> %u (kept sites on other planets: %u)", now, want, elsewhere);
		}
		countStored_ = want;
	}
}
