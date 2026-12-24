#include "Ledger.h"

#include "Log.h"

#include <algorithm>
#include <cstring>
#include <utility>

// The walk over the engine's site records and the backfill (Docs/PLAN-STARTER.md 6.4): sites the player touched without us,
// before the plugin, in a session without the DLL, or while our file was lost.
namespace ls::sites
{
	namespace
	{
		using game::At;

		// Calls each(key, value pointer) for the used slots of one of the engine's two hash tables.
		template <class Each>
		void Slots(const void* table, std::size_t entries, std::size_t capacity, Each&& each)
		{
			const auto* const first = At<const std::uint8_t*>(table, entries);
			const auto        count = first ? At<std::uint64_t>(table, capacity) : 0;
			for (std::uint64_t i = 0; i < count; ++i) {
				const std::uint8_t* const slot = first + i * game::kHash_Stride;
				const void* const         value = At<const void*>(slot, game::kHash_Value);
				if (At<std::uint32_t>(slot, game::kHash_Next) != game::kHash_Empty && value) {
					each(At<std::uint32_t>(slot, 0), value);
				}
			}
		}

		// A visitor of 0xAC18B0: the engine calls its third function for each reference of the location, 1 = go on.
		class MarkerEntries
		{
		public:
			explicit MarkerEntries(const void* markerType) :
				type_(markerType)
			{}
			virtual void          Unused0() {}
			virtual std::uint32_t Unused1(const void*) { return 1; }
			virtual std::uint32_t Visit(const void* entry)
			{
				if (At<const void*>(entry, game::kEntry_Type) == type_) {
					references.push_back(At<std::uint32_t>(entry, game::kEntry_Reference));
				}
				return 1;
			}
			std::vector<std::uint32_t> references;

		private:
			const void* type_;
		};
	}

	// The engine's own walk (0x18B0DC0 with 0x18BAA00). Plain values only, into room made before the lock is taken.
	bool Walk(const Engine& engine, std::vector<Record>& records)
	{
		for (;;) {
			records.clear();
			auto* const manager = static_cast<std::uint8_t*>(*static_cast<void* const volatile*>(engine.manager));
			if (!manager) {
				return false;
			}
			std::size_t seen = 0;
			engine.lock(manager + game::kManager_Lock);
			Slots(manager, game::kManager_Bodies, game::kManager_BodyCapacity, [&](std::uint32_t body, const void* tiles) {
				Slots(tiles, game::kTiles_Entries, game::kTiles_Capacity, [&](std::uint32_t, const void* tile) {
					const auto* const   list = At<const std::uint8_t* const*>(tile, game::kTile_Records);
					const std::uint32_t count = list ? At<std::uint32_t>(tile, game::kTile_Count) : 0;
					for (std::uint32_t i = 0; i < count; ++i) {
						const std::uint8_t* const o = list[i];
						if (!o || ++seen > records.capacity()) {
							continue;
						}
						Record            r;
						const void* const form = At<const void*>(o, game::kSite_Form);
						r.body = body;
						r.instance = form ? At<std::uint32_t>(form, game::kForm_Id) : 0;
						r.longitude = At<double>(o, game::kSite_Position);
						r.latitude = At<double>(o, game::kSite_Position + 8);
						r.scanByte = At<std::uint8_t>(o, game::kSite_Scanned) == 1;
						r.requested = At<const void*>(o, game::kSite_Requester) != nullptr;
						records.push_back(r);
					}
				});
			});
			engine.unlock(manager + game::kManager_Lock);
			if (seen <= records.capacity()) {
				return true;
			}
			records.reserve(seen + seen / 4);
		}
	}

	std::vector<std::uint32_t> Ledger::MarkersOf(const void* world) const
	{
		void* const   location = At<void*>(world, game::kWorld_Location);
		MarkerEntries markers(*engine_->markerType);
		if (location && *engine_->markerType) {
			engine_->walkLocation(location, &markers);
		}
		return std::move(markers.references);
	}

	void Ledger::Backfill(Book& book)
	{
		const void* const markerType = *engine_->markerType;
		// The scan state is read through the planet state, which is null while the game resets.
		if (!markerType || !*static_cast<void* const volatile*>(engine_->planetState) || (!walked_ && !Walk(*engine_, records_))) {
			return;  // tried again in the next frame
		}
		walked_ = true;
		tried_ = true;

		struct Found
		{
			std::uint32_t instance = 0;
			Marker        marker;
			bool          discovered = false, examined = false;
		};
		std::vector<Found> touched;
		std::uint32_t      discovered = 0, examined = 0, scanBytes = 0, noMarker = 0, unresolved = 0, unknown = 0;
		for (const Record& r : records_) {
			const void* const world = r.instance ? engine_->forms.lookupForm(r.instance) : nullptr;
			if (!world || At<std::uint8_t>(world, game::kForm_Type) != game::kType_Worldspace) {
				unknown += r.instance != 0;  // the engine holds it and its id says nothing: then no id can be trusted
				continue;                    // else nothing is built there
			}
			Found f;
			f.instance = r.instance;
			scanBytes += r.scanByte;
			const std::vector<std::uint32_t> markers = MarkersOf(world);
			bool                             open = false;
			for (const std::uint32_t id : markers) {
				void* const reference = ReferenceOf(id);
				void* const extra = reference ? At<void*>(reference, game::kRef_Extra) : nullptr;
				const void* data = extra ? engine_->markerData(extra) : nullptr;
				open = open || !reference;
				// Not the record's byte +0x30: the engine sets that for some sites when it makes them (0x18ABB8B; LOG W6: 0 for
				// others). For the log only, so that a session shows both.
				f.examined = f.examined || (data && engine_->scanState(reference) == game::kScanState_Scanned);
				if (data && (!f.marker.have || (At<std::uint32_t>(data, game::kMarker_Flags) & game::kMarkerFlag_Discovered))) {
					f.marker = MarkerOf(id, reference);
					f.discovered = f.discovered || (At<std::uint32_t>(data, game::kMarker_Flags) & game::kMarkerFlag_Discovered) != 0;
				}
			}
			// No location, or no marker among its references: normal, and such a site can never have been discovered. Only a
			// marker that is named and does not resolve leaves a question open.
			noMarker += markers.empty();
			if (open && !f.discovered) {
				++unresolved;
				extra_.push_back(r.instance);
			}
			discovered += f.discovered;
			examined += f.examined;
			if (f.discovered || f.examined) {
				touched.push_back(f);
			}
		}

		const bool done = unresolved == 0 && unknown == 0;
		{
			const std::lock_guard hold(book.lock);
			if (book.LoadBegun()) {
				return;
			}
			std::size_t named = 0, left = 0;
			for (const Found& f : touched) {
				// The engine's mark is older than its leaving (6.5): it stays out until somebody touches it.
				if (HasLeft(book, f.instance, static_cast<std::uint16_t>((f.discovered ? kSite_Discovered : 0) | (f.examined ? kSite_Examined : 0)))) {
					++left;
					continue;
				}
				Entry* const e = Enter(book, f.instance, &named);
				if (f.marker.have) {
					e->site.marker = RefOf(book, f.marker.reference);
					e->site.markerType = f.marker.type;
					e->site.markerCategory = f.marker.category;
				}
				if (f.discovered) {
					Mark(book, *e, kTouch_Discovered, book.hour, false);
				}
				if (f.examined) {
					Mark(book, *e, kTouch_Examined, book.hour, false);
				}
			}
			if (named > kNamed) {
				log::Line("LS ... and %zu more: %zu sites entered or came back", named - kNamed, named);
			}
			if (left) {
				log::Line("LS %zu sites that had left the ledger at its limit stay out", left);
			}
			if (done) {
				book.state.backfillOwed = false;
				book.trusted = true;  // the ledger now knows this world; what still does not resolve is judged by 6.4
			}
			rebuild_ = true;
		}
		log::Line("LS backfill records=%zu discovered=%u examined=%u scan_byte=%u no_marker=%u unresolved=%u unknown=%u: %s", records_.size(), discovered, examined, scanBytes, noMarker,
			unresolved, unknown, done ? "done" : "still owed, every site is kept until the next load");
		if (done) {
			Resolve(book, Pass::Walked);
		}
	}
}
