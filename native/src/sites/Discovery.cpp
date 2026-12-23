#include "Ledger.h"

#include "Identity.h"
#include "Log.h"

#include <algorithm>

// Marker events: the engine's MapMarkerDiscoveredEvent and ObjectScannedEvent (Docs/PLAN-STARTER.md 6.3). The senders hold
// engine locks and run on any thread, so a sink only notes the marker's form id; the frame job does the rest.
namespace ls::sites
{
	void Ledger::OnMarker(std::uint32_t reference, Touch touch, std::uint32_t stamp)
	{
		if (reference == 0) {
			return;
		}
		const std::lock_guard hold(queueLock_);
		if (queue_.size() < queue_.capacity()) {
			queue_.push_back({ reference, stamp, touch });
		} else {
			++queueDropped_;
		}
	}

	// What a save finds here is not handled yet and stays where it is; a load of that save replays the copy.
	void Ledger::CopyQueue(std::uint32_t stamp, std::uint32_t hour, save::PlugTable& plugins, std::vector<Queued>& out)
	{
		if (!engine_) {
			return;
		}
		save::FormEngine forms = engine_->forms;
		forms.fileOfId = &save::FileOfIdRead;  // no engine call on this thread
		const std::lock_guard hold(queueLock_);
		for (const Marked& m : queue_) {
			Queued q;
			if (m.stamp == stamp && save::ToDisk(forms, m.reference, plugins, q.reference) == save::FormFault::Ok) {
				q.touch = m.touch;
				q.hour = hour;
				out.push_back(q);
			}
		}
	}

	Ledger::Place Ledger::PlaceOf(void* reference) const
	{
		static constexpr std::int32_t kNoCell[2] = {};  // what the engine asks with for a cell without coordinates (0x4DA97A0)
		Place             place;
		const void* const cell = game::At<const void*>(reference, game::kRef_Cell);
		if (cell && (game::At<std::uint8_t>(cell, game::kCell_Kind) & 1)) {
			return place;
		}
		// A marker is a persistent reference. While its own cell is not attached it lies in the persistent cell of its
		// worldspace (form flag 0x400, no coordinates) or in none; then only a worldspace that is itself a placed site can
		// tell. Far markers, the ones a scanner examines, are of that kind.
		const bool        inGrid = cell && (game::At<std::uint32_t>(cell, game::kForm_Flags) & game::kCell_Unplaced) == 0;
		void* const       world = inGrid ? game::At<void*>(cell, game::kCell_Worldspace) : engine_->worldOfRef(reference);
		const void* const coords = inGrid ? game::At<const void*>(cell, game::kCell_Exterior) : nullptr;
		if (!world || game::At<std::uint8_t>(world, game::kForm_Type) != game::kType_Worldspace) {
			return place;
		}
		void* const overlay = engine_->overlayAt(world, coords ? coords : kNoCell);
		if (!overlay || (!inGrid && overlay != world)) {
			place.what = Place::What::Fixed;
			return place;
		}
		place.what = Place::What::Site;
		place.form = overlay;
		place.instance = game::At<std::uint32_t>(overlay, game::kForm_Id);
		return place;
	}

	Ledger::Marker Ledger::MarkerOf(std::uint32_t id, void* reference) const
	{
		Marker            marker;
		void* const       extra = reference ? game::At<void*>(reference, game::kRef_Extra) : nullptr;
		const void* const data = extra ? engine_->markerData(extra) : nullptr;
		marker.reference = id;
		if (data) {
			marker.have = true;
			marker.type = game::At<std::uint16_t>(data, game::kMarker_Type);
			marker.category = game::At<std::uint16_t>(data, game::kMarker_Category);
		}
		return marker;
	}

	// Under the state lock. The engine is asked by form ids only: nothing of the event is kept.
	void Ledger::TouchMarker(Book& book, std::uint32_t reference, Touch touch, std::uint32_t hour)
	{
		void* const form = engine_->forms.lookupForm(reference);
		if (!form) {
			++lost_;
			return;
		}
		Place        place = PlaceOf(form);
		const Marker marker = MarkerOf(reference, form);
		log::Line("LS marker ref=%08X touch=%u place=%s site=%08X type=%u category=%u", reference, unsigned{ touch },
			place.what == Place::What::Site ? "site" : (place.what == Place::What::Fixed ? "fixed" : "none"), place.instance, unsigned{ marker.type }, unsigned{ marker.category });
		if (place.what == Place::What::Site && !IsPlaced(book, place.instance)) {
			place.what = Place::What::Fixed;  // a plugin's own worldspace, not one of the site manager's
		}
		if (place.what == Place::What::Nowhere || (place.what == Place::What::Fixed && touch != kTouch_Discovered)) {
			return;
		}
		Entry*        entry = nullptr;
		const FormRef markerRef = RefOf(book, reference);
		if (place.what == Place::What::Site) {
			entry = Enter(book, place.instance);
		} else {
			// A city or a hand-placed site: the marker itself is the place (kind 2).
			const std::string* const plugin = book.state.plugins.Name(markerRef.plugin);
			const std::uint64_t      identity = plugin ? FixedIdentity(*plugin, markerRef.local) : WeakIdentity(book.state.campaign, reference, book.utcMs);
			entry = ByIdentity(book, identity);
			if (!entry) {
				Entry e;
				e.site.identity = identity;
				e.site.kind = kKind_Fixed;
				e.site.flags = static_cast<std::uint16_t>(kSite_NoPosition | (plugin ? 0 : kSite_Weak));
				e.site.planet = PlanetOf(book, CurrentBody());  // the discovery loop sees the loaded surface only
				e.site.lastSeenHour = book.hour;
				book.state.sites.entries.push_back(e);
				entry = &book.state.sites.entries.back();
			}
		}
		entry->site.marker = markerRef;
		if (marker.have) {
			entry->site.markerType = marker.type;
			entry->site.markerCategory = marker.category;
		}
		Mark(book, *entry, touch, hour, true);
	}

	// Whether the engine's own record of the site is wanted: it is not in the ledger yet.
	bool Ledger::NeedsWalk(Book& book, std::uint32_t reference)
	{
		void* const form = engine_->forms.lookupForm(reference);
		const Place place = form ? PlaceOf(form) : Place{};
		if (place.what != Place::What::Site) {
			return false;
		}
		const std::lock_guard hold(book.lock);
		return !ByInstance(book, RefOf(book, place.instance));
	}

	void Ledger::DrainMarkers(Book& book)
	{
		// Only the front is taken now, and it stays in the queue until its touches are in the ledger: a save in between finds
		// each event in one of the two.
		std::vector<Marked> front;
		{
			const std::lock_guard hold(queueLock_);
			front = queue_;
			lost_ += queueDropped_;
			queueDropped_ = 0;
		}
		std::vector<Queued>& undrained = book.state.sites.undrained;
		if (front.empty() && undrained.empty()) {
			return;
		}
		// Of the loaded save: events its last session had not handled.
		std::vector<std::pair<std::uint32_t, Queued>> replay;
		{
			const std::lock_guard hold(book.lock);
			for (const Queued& q : undrained) {
				std::uint32_t id = 0;
				void*         form = nullptr;
				if (save::FromDisk(engine_->forms, q.reference, book.state.plugins, id, form) == save::FormFault::Ok && form && q.touch >= kTouch_Discovered && q.touch <= kTouch_Examined) {
					replay.emplace_back(id, q);
				} else {
					++lost_;
				}
			}
		}
		bool walk = false;
		for (const auto& [id, q] : replay) {
			walk = walk || NeedsWalk(book, id);
		}
		for (const Marked& m : front) {
			walk = walk || (m.stamp == book.stamp && NeedsWalk(book, m.reference));
		}
		walked_ = walked_ || (walk && Walk(*engine_, records_));

		const std::lock_guard hold(book.lock);
		undrained.clear();
		for (const auto& [id, q] : replay) {
			TouchMarker(book, id, static_cast<Touch>(q.touch), q.hour);
		}
		for (const Marked& m : front) {
			if (m.stamp == book.stamp) {
				TouchMarker(book, m.reference, m.touch, book.hour);
			} else {
				++stale_;
			}
		}
		const std::lock_guard queue(queueLock_);
		queue_.erase(queue_.begin(), queue_.begin() + static_cast<std::ptrdiff_t>(front.size()));
	}
}
