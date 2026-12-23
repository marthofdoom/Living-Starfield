#pragma once
#include "FormDisk.h"
#include "Records.h"
#include "Store.h"
#include "Travel.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <span>
#include <vector>

// What the finished map shows (Docs/PLAN-STARTER.md 6.6): the sites the ledger knows, their state and who holds them, by body, by
// system, by holder and by condition, with the state of each body and system. A copy: whoever holds one takes no lock and no part
// of the campaign's state, and it does not change. No OS call; the engine only gives forms for the ids of the file.
namespace ls::sites
{
	struct MapSite
	{
		std::uint64_t identity = 0;               // for TravelToSite; stays the same for as long as the campaign does, but for a weak site
		std::uint32_t planet = 0, layout = 0;     // form ids of this session; 0 = not known
		std::uint32_t marker = 0;                 // the engine's marker reference; 0 = none now
		double        longitude = 0, latitude = 0;  // radians; without a meaning when kSite_NoPosition is set
		std::uint16_t flags = 0;                  // Flag
		std::uint8_t  kind = 0;                   // Kind
		std::uint16_t markerType = 0, markerCategory = 0;
		std::uint32_t discoveredHour = 0, examinedHour = 0, firstVisitHour = 0, lastVisitHour = 0;
		std::uint16_t revivals = 0;
		std::uint16_t holder = 0, builder = 0, prevHolder = 0;
		std::uint32_t holderSince = 0;
		std::uint8_t  condition = 0, force = 0, boss = 0, weight = 0;
		TripSays      trip = TripSays::Nothing;   // Nothing: TravelToSite takes it; else why not

		bool Known() const { return (flags & kSite_Travel) != 0; }  // discovered or examined: to be shown. The others were only visited
		bool Standing() const { return !(flags & kSite_Gone); }     // the engine has a copy now; else a trip builds it again
	};
	struct MapBody
	{
		std::uint32_t     form = 0, parent = 0;  // planet form ids; parent 0 = a planet
		std::size_t       system = 0;            // index into Systems()
		spine::BodyRecord record;                // or the start values of a body nothing has happened to
		std::size_t       first = 0, count = 0;  // of Sites()
	};
	struct MapSystem
	{
		std::uint32_t       location = 0;  // form id
		std::uint32_t       star = 0;      // body id
		std::uint16_t       owner = 0;     // faction id of its keyword
		spine::SystemRecord record;
		std::size_t         first = 0, count = 0;
	};

	class MapView
	{
	public:
		static constexpr std::size_t kNone = spine::Tables::kNone;

		// The frame job. `plugins`: a table no other thread adds to; not the state's, which a save may change at any time. `world` null, or not bound to the state: no body and no system, and sites by holder and condition only.
		MapView(const save::State& state, const save::PlugTable& plugins, const save::FormEngine& forms, const spine::Store* world, std::uint32_t hour, std::uint32_t stamp);

		// In the order of their systems, then of their bodies; the ones of an unknown body last.
		std::span<const MapSite>   Sites() const { return sites_; }
		std::span<const MapBody>   Bodies() const { return bodies_; }    // by form id
		std::span<const MapSystem> Systems() const { return systems_; }  // by location form id

		std::span<const MapSite> OfBody(std::uint32_t planet) const;      // a planet's form id
		std::span<const MapSite> OfSystem(std::uint32_t location) const;  // a system's location form id
		std::span<const std::uint32_t> HeldBy(std::uint16_t faction) const;       // indices into Sites()
		std::span<const std::uint32_t> InCondition(std::uint8_t condition) const;
		const MapSite* Find(std::uint64_t identity) const;

		std::uint32_t Hour() const { return hour_; }    // of the clock when it was made
		std::uint32_t Stamp() const { return stamp_; }  // loads begun then

	private:
		std::vector<MapSite>       sites_;
		std::vector<MapBody>       bodies_;
		std::vector<MapSystem>     systems_;
		std::vector<std::uint32_t> byHolder_, byCondition_, byIdentity_;
		std::uint32_t              hour_ = 0, stamp_ = 0;
	};

	// One view at a time, made when somebody has asked for it.
	class MapSource
	{
	public:
		void Start(const save::FormEngine* forms);  // null: no view in this session
		// Any thread: a new view is made at the frame job's next run. The map asks when it opens and as often as it wants fresh numbers.
		void Want() { want_.store(true, std::memory_order_release); }
		// Any thread. Null: none yet, or a load has begun since. It holds a mutex for the copy of the pointer only.
		std::shared_ptr<const MapView> Latest() const;

		void Frame(const save::State& state, const save::PlugTable& plugins, const spine::Store* world, std::uint32_t hour, std::uint32_t stamp);  // the frame job
		void Forget();  // the state is made anew

	private:
		void Put(std::shared_ptr<const MapView> view);

		save::FormEngine               forms_;
		bool                           works_ = false;
		std::atomic<bool>              want_{ false };
		mutable std::mutex             lock_;
		std::shared_ptr<const MapView> latest_;
	};
}
