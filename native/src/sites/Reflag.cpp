#include "Ledger.h"

#include "Log.h"

#include <algorithm>

// The map marker of a site that was built again (Docs/PLAN-STARTER.md 6.6). The engine makes a new marker for a new instance, and
// that one says "unknown". The entry says that the player has discovered the place, so the marker is told: shown on the maps,
// a target of fast travel, discovered. The engine's own functions do it, those behind the Papyrus natives SetMarkerVisibleOnStarMap,
// SetMarkerDiscovered and EnableFastTravel. None of them sends the discovery event (READ: they store the bit and mark the
// reference changed); the last one tells the engine's maps.
//
// Only a discovered site: a scan alone leaves the marker unknown in the engine too, and a visit marks nothing.
namespace ls::sites
{
	namespace
	{
		constexpr std::size_t   kReflagsAFrame = 64;
		constexpr std::uint64_t kReflagEveryMs = 1000;
		constexpr std::uint32_t kReflagTries = 60;  // a minute: the marker is a reference of the instance, it may come a while after it
		constexpr std::uint32_t kMarkerFlagsWanted = game::kMarkerFlag_Visible | game::kMarkerFlag_Travel | game::kMarkerFlag_StarMap | game::kMarkerFlag_Discovered;
	}

	// Under the state lock. The site has an instance it did not have before, or a load may have come between that and its marker.
	void Ledger::AskReflag(const Site& site)
	{
		if (engine_->discoverMarker && (site.flags & kSite_Discovered) && site.instance.Any() && site.kind != kKind_Fixed) {
			reflag_.push_back({ site.instance, 0, 0 });
		}
	}

	// The marker of the instance that is the entry's: one that is discovered already, else one of the entry's marker type. A site may
	// hold more than one, and telling the game that another place is known cannot be taken back: Id 0 when none is certain now.
	Ledger::Found Ledger::FindMarker(std::uint32_t instance, const Site& site) const
	{
		Found             best;
		const void* const world = engine_->forms.lookupForm(instance);
		if (!world || game::At<std::uint8_t>(world, game::kForm_Type) != game::kType_Worldspace) {
			return best;
		}
		for (const std::uint32_t id : MarkersOf(world)) {
			void* const reference = ReferenceOf(id);
			// Deleted or not enabled: the engine's own walk leaves such a marker alone (0x18BBC8B).
			if (!reference || (game::At<std::uint32_t>(reference, game::kForm_Flags) & game::kRef_NotThere)) {
				continue;
			}
			void* const extra = game::At<void*>(reference, game::kRef_Extra);
			void* const data = extra ? engine_->markerData(extra) : nullptr;
			if (!data) {
				continue;
			}
			const Found f{ id, reference, data, game::Load32(static_cast<std::uint8_t*>(data) + game::kMarker_Flags) };
			if (f.flags & game::kMarkerFlag_Discovered) {
				return f;
			}
			if (!best.id && site.markerType != 0 && game::At<std::uint16_t>(data, game::kMarker_Type) == site.markerType) {
				best = f;
			}
		}
		return best;
	}

	// The frame job. The markers are asked and told with no lock of ours held.
	void Ledger::Reflag(Book& book)
	{
		std::size_t done = 0, told = 0, lost = 0;
		for (std::size_t i = 0; i < reflag_.size() && done < kReflagsAFrame;) {
			Rebuilt& r = reflag_[i];
			if (r.tries && book.nowMs - r.askedMs < kReflagEveryMs) {
				++i;
				continue;
			}
			if (book.LoadBegun()) {
				return;
			}
			++done;
			Entry* const        e = ByInstance(book, r.instance);
			std::uint32_t       id = 0;
			if (e && !(e->site.flags & kSite_Gone)) {
				const std::lock_guard hold(book.lock);  // a save may add to PLUG
				id = InstanceId(book, e->site);
			}
			const Found         f = id ? FindMarker(id, e->site) : Found{};
			if (!f.id) {
				r.askedMs = book.nowMs;
				if (e && !(e->site.flags & kSite_Gone) && ++r.tries < kReflagTries) {
					++i;
					continue;
				}
				lost += e && !(e->site.flags & kSite_Gone);
				reflag_.erase(reflag_.begin() + static_cast<std::ptrdiff_t>(i));  // gone again, or it has no marker
				continue;
			}
			if (!(f.flags & game::kMarkerFlag_Discovered)) {
				// The three functions store bits 4, 5 and 1; bit 0 has none of its own but AddToMap, which also shows a message. The
				// one that sends the event is the last: it finds all of them set.
				game::Store32(static_cast<std::uint8_t*>(f.data) + game::kMarker_Flags, f.flags | game::kMarkerFlag_Visible);
				engine_->showMarker(nullptr, 0, f.reference, true);
				engine_->discoverMarker(nullptr, 0, f.reference);
				engine_->allowTravel(nullptr, 0, f.reference, true);
				const std::uint32_t now = game::Load32(static_cast<std::uint8_t*>(f.data) + game::kMarker_Flags);
				if (++told <= kNamed || (now & kMarkerFlagsWanted) != kMarkerFlagsWanted) {
					log::Line("LS site %016llX is built again: its marker %08X is discovered, flags %X -> %X", static_cast<unsigned long long>(e->site.identity), f.id, f.flags, now);
				}
			}
			{
				const std::lock_guard hold(book.lock);
				e->site.marker = RefOf(book, f.id);
			}
			reflag_.erase(reflag_.begin() + static_cast<std::ptrdiff_t>(i));
		}
		if (told > kNamed) {
			log::Line("LS ... and %zu more: %zu markers of sites that were built again are discovered", told - kNamed, told);
		}
		if (lost) {
			log::Line("LS %zu sites that were built again have no marker of theirs: it stays unknown on the maps", lost);
		}
	}
}
