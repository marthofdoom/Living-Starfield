#include "MapView.h"

#include <algorithm>
#include <map>
#include <numeric>
#include <tuple>

namespace ls::sites
{
	namespace
	{
		// The indices of `sites` in the order of a value, and the part of them that has it.
		template <class Value>
		std::vector<std::uint32_t> By(const std::vector<MapSite>& sites, Value&& value)
		{
			std::vector<std::uint32_t> order(sites.size());
			std::iota(order.begin(), order.end(), 0u);
			std::stable_sort(order.begin(), order.end(), [&](std::uint32_t a, std::uint32_t b) { return value(sites[a]) < value(sites[b]); });
			return order;
		}
		template <class Value, class Key>
		std::span<const std::uint32_t> With(const std::vector<MapSite>& sites, const std::vector<std::uint32_t>& order, Value&& value, Key key)
		{
			const auto first = std::partition_point(order.begin(), order.end(), [&](std::uint32_t i) { return value(sites[i]) < key; });
			const auto last = std::partition_point(first, order.end(), [&](std::uint32_t i) { return value(sites[i]) == key; });
			return { order.data() + (first - order.begin()), static_cast<std::size_t>(last - first) };
		}
		template <class Row, class Key>
		const Row* FindRow(const std::vector<Row>& rows, Key Row::*key, Key value)
		{
			const auto at = std::lower_bound(rows.begin(), rows.end(), value, [&](const Row& r, Key v) { return r.*key < v; });
			return at != rows.end() && (*at).*key == value ? &*at : nullptr;
		}
		constexpr auto kHolder = [](const MapSite& s) { return s.holder; };
		constexpr auto kCondition = [](const MapSite& s) { return s.condition; };
		constexpr auto kIdentity = [](const MapSite& s) { return s.identity; };
	}

	MapView::MapView(const save::State& state, const save::PlugTable& plugins, const save::FormEngine& forms, const spine::Store* world, std::uint32_t hour, std::uint32_t stamp) :
		hour_(hour), stamp_(stamp)
	{
		if (world && world->Bound() && &world->State() == &state) {
			const spine::Tables& tables = world->World();
			systems_.resize(tables.systems.size());
			for (std::size_t i = 0; i < systems_.size(); ++i) {
				const spine::System& s = tables.systems[i];
				systems_[i].location = s.location;
				systems_[i].star = s.star;
				systems_[i].owner = s.owner;
				systems_[i].record = world->System(i);
			}
			bodies_.resize(tables.bodies.size());
			for (std::size_t i = 0; i < bodies_.size(); ++i) {
				const spine::Body& b = tables.bodies[i];
				bodies_[i].form = b.form;
				bodies_[i].parent = b.parent;
				bodies_[i].system = b.system;
				bodies_[i].record = world->Body(i);
			}
		}

		// Two thousand sites lie on a few hundred bodies and have a few hundred layouts: each form is looked up once.
		std::map<std::tuple<std::uint8_t, std::uint16_t, std::uint32_t>, std::uint32_t> known;
		const auto id = [&](const FormRef& ref, std::uint8_t type) {
			const auto [at, fresh] = known.try_emplace({ type, ref.plugin, ref.local }, 0u);
			if (fresh && ref.Any()) {
				void* form = nullptr;
				if (save::FromDisk(forms, ref, plugins, at->second, form) != save::FormFault::Ok || !form || (type && game::At<std::uint8_t>(form, game::kForm_Type) != type)) {
					at->second = 0;
				}
			}
			return at->second;
		};
		struct Row
		{
			std::size_t system, body;
			MapSite     site;
		};
		std::vector<Row> rows;
		rows.reserve(state.sites.entries.size());
		for (const Entry& e : state.sites.entries) {
			const Site&   s = e.site;
			const Status& t = e.status;
			MapSite       m;
			m.identity = s.identity;
			m.planet = id(s.planet, game::kType_Planet);
			m.layout = id(s.layout, game::kType_Worldspace);
			m.marker = id(s.marker, 0);
			m.longitude = s.longitude;
			m.latitude = s.latitude;
			m.flags = s.flags;
			m.kind = s.kind;
			m.markerType = s.markerType;
			m.markerCategory = s.markerCategory;
			m.discoveredHour = s.discoveredHour;
			m.examinedHour = s.examinedHour;
			m.firstVisitHour = s.firstVisitHour;
			m.lastVisitHour = t.visitedLast;
			m.revivals = s.revivals;
			m.holder = t.holder;
			m.builder = t.builder;
			m.prevHolder = t.prevHolder;
			m.holderSince = t.holderSince;
			m.condition = t.condition;
			m.force = t.force;
			m.boss = t.boss;
			m.weight = t.weight;
			m.trip = MayTravel(s);
			if (m.trip == TripSays::Nothing && !m.planet) {
				m.trip = TripSays::NoPlace;
			}
			const MapBody* const body = m.planet ? FindRow(bodies_, &MapBody::form, m.planet) : nullptr;
			rows.push_back({ body ? body->system : kNone, body ? static_cast<std::size_t>(body - bodies_.data()) : kNone, m });
		}
		std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return std::tie(a.system, a.body, a.site.identity) < std::tie(b.system, b.body, b.site.identity); });
		sites_.reserve(rows.size());
		const auto count = [&](auto& owner) {
			owner.first = owner.count++ ? owner.first : sites_.size();
		};
		for (const Row& r : rows) {
			if (r.body != kNone) {
				count(systems_[r.system]);
				count(bodies_[r.body]);
			}
			sites_.push_back(r.site);
		}
		byHolder_ = By(sites_, kHolder);
		byCondition_ = By(sites_, kCondition);
		byIdentity_ = By(sites_, kIdentity);
	}

	std::span<const MapSite> MapView::OfBody(std::uint32_t planet) const
	{
		const MapBody* const b = FindRow(bodies_, &MapBody::form, planet);
		return b ? Sites().subspan(b->first, b->count) : std::span<const MapSite>{};
	}

	std::span<const MapSite> MapView::OfSystem(std::uint32_t location) const
	{
		const MapSystem* const s = FindRow(systems_, &MapSystem::location, location);
		return s ? Sites().subspan(s->first, s->count) : std::span<const MapSite>{};
	}

	std::span<const std::uint32_t> MapView::HeldBy(std::uint16_t faction) const { return With(sites_, byHolder_, kHolder, faction); }
	std::span<const std::uint32_t> MapView::InCondition(std::uint8_t condition) const { return With(sites_, byCondition_, kCondition, condition); }

	const MapSite* MapView::Find(std::uint64_t identity) const
	{
		const auto at = With(sites_, byIdentity_, kIdentity, identity);
		return at.empty() ? nullptr : &sites_[at.front()];
	}

	// ----------------------------------------------------------------

	void MapSource::Start(const save::FormEngine* forms)
	{
		works_ = forms != nullptr;
		forms_ = forms ? *forms : save::FormEngine{};
		want_.store(false, std::memory_order_relaxed);
		Forget();
	}

	std::shared_ptr<const MapView> MapSource::Latest() const
	{
		const std::lock_guard hold(lock_);
		return latest_;
	}

	void MapSource::Put(std::shared_ptr<const MapView> view)
	{
		const std::lock_guard hold(lock_);
		latest_.swap(view);  // the old one goes behind the lock, if nobody holds it
	}

	void MapSource::Forget() { Put(nullptr); }

	void MapSource::Frame(const save::State& state, const save::PlugTable& plugins, const spine::Store* world, std::uint32_t hour, std::uint32_t stamp)
	{
		if (works_ && want_.exchange(false, std::memory_order_acq_rel)) {
			Put(std::make_shared<const MapView>(state, plugins, forms_, world, hour, stamp));
		}
	}
}
