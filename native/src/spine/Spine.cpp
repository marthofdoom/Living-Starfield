#include "Spine.h"

#include "DataEpoch.h"
#include "Log.h"

#include <algorithm>
#include <utility>

namespace ls::spine
{
	namespace
	{
		using game::At;

		const void* Pointer(void* const* at) { return *static_cast<const void* const volatile*>(at); }
	}

	void Spine::Start(const Engine* engine, const Rules& rules)
	{
		works_ = engine != nullptr;
		engine_ = engine ? *engine : Engine{};
		rules_ = rules;
		tables_ = Tables{};
		due_ = true;
		presence_ = nullptr;
		bandCell_.store(nullptr, std::memory_order_relaxed);
		Renew();
	}

	void Spine::Renew()
	{
		store_.Unbind();
		onBody_ = arrived_ = false;
		body_ = 0;
		at_ = system_ = Tables::kNone;
		countedHour_ = 0;
	}

	// Null while the game resets (4.3): then nothing is asked and nothing runs in this frame.
	bool Spine::TablesReady(const Book& book)
	{
		if (!Pointer(engine_.galaxy) || !Pointer(engine_.calendar)) {
			return false;
		}
		if (due_) {
			Renew();
			const std::uint64_t begun = book.micros();
			Build(engine_, tables_);
			log::Line("LS spine tables made in %llu us", static_cast<unsigned long long>(book.micros() - begun));
			if (tables_.systems.empty()) {
				log::Line("LS !!!! spine tables empty: no world state in this session, its hours wait; saves and sites are not affected");
			}
			due_ = false;
		}
		return !tables_.systems.empty();
	}

	void Spine::AskMissions(Asked& asked) const
	{
		for (std::size_t i = 0; i < tables_.missions.size(); ++i) {
			bool done = true;
			for (const std::uint32_t id : tables_.missions[i].quests) {
				const void* const quest = id ? engine_.forms.lookupForm(id) : nullptr;
				// Completed and not failed: a failed quest has both bits (0xD09FE0).
				done &= !id || (quest && At<std::uint8_t>(quest, game::kForm_Type) == game::kType_Quest && (At<std::uint32_t>(quest, game::kQuest_Flags) & 0x42) == 2);
			}
			asked.missionsDone |= done ? 1u << i : 0;
		}
	}

	void Spine::FindPlayer()
	{
		const void* const   planets = Pointer(engine_.planetState);
		const std::uint32_t body = planets ? At<std::uint32_t>(planets, game::kPlanetState_Body) : 0;
		const bool          was = std::exchange(onBody_, body != 0);
		if (!body || (was && body == body_)) {
			return;
		}
		if (body != body_) {
			const void* const form = engine_.planetForm(body);
			body_ = body;
			at_ = form ? tables_.BodyAt(At<std::uint32_t>(form, game::kForm_Id)) : Tables::kNone;
		}
		arrived_ = true;  // also on the body it left last: whether that is another visit, Visit says by the hours
	}

	// A visit goes on while its last hour is this one or the one before: a load into it is not a new one.
	void Spine::Visit(std::uint32_t hour)
	{
		hour = std::max(hour, 1u);  // 0 means never
		const bool arrived = std::exchange(arrived_, false);
		if (at_ == Tables::kNone) {
			return;
		}
		const BodyRecord before = store_.Body(at_);
		if (!arrived && before.lastVisit == hour) {
			return;
		}
		const auto  goesOn = [&](std::uint32_t last) { return last != 0 && hour <= last + 1; };
		const auto  add = [](std::uint16_t& count) { count = static_cast<std::uint16_t>(count + (count < 0xFFFF)); };
		BodyRecord* body = store_.WriteBody(at_);
		if (!body) {
			return;
		}
		body->flags |= kBody_Visited | kBody_Landed;
		body->firstLanding = body->firstLanding ? body->firstLanding : hour;
		body->lastVisit = hour;
		if (arrived && !goesOn(before.lastVisit)) {
			add(body->visits);
		}
		const std::size_t system = tables_.bodies[at_].system;
		const std::uint32_t last = store_.System(system).lastVisit;
		if (SystemRecord* const s = store_.WriteSystem(system)) {
			s->lastVisit = hour;
			if (arrived && system != system_ && !goesOn(last)) {
				add(s->visits);
			}
		}
		system_ = system;
	}

	// The sites of the ledger per body; gone ones are known all the same. A fixed place is no site of ours.
	void Spine::CountSites()
	{
		std::vector<std::uint16_t> known(tables_.bodies.size(), 0);
		for (const sites::Entry& e : store_.State().sites.entries) {
			const std::size_t body = e.site.kind != sites::kKind_Fixed ? store_.BodyOf(e.site.planet) : Tables::kNone;
			if (body != Tables::kNone && known[body] < 0xFFFF) {
				++known[body];
			}
		}
		for (std::size_t i = 0; i < known.size(); ++i) {
			if (store_.Body(i).knownSites != known[i]) {
				if (BodyRecord* const body = store_.WriteBody(i)) {
					body->knownSites = known[i];
				}
			}
		}
	}

	bool Spine::BandUnknown()
	{
		void* const value = bandCell_.load(std::memory_order_acquire);
		if (!value || game::LoadF(value) == 0) {
			return false;
		}
		game::StoreF(value, 0);
		return true;
	}

	void Spine::StoreBand(std::uint8_t level, const Book& book)
	{
		void*      value = nullptr;
		const auto find = [&] {
			const std::uint8_t  index = g_dataEpoch.EsmIndex();
			const std::uint32_t id = std::uint32_t{ index } << 24 | engine_.band;
			void* const         global = engine_.band && index != DataEpoch::kNotActive ? engine_.forms.lookupForm(id) : nullptr;
			const bool          good = global && At<std::uint8_t>(global, game::kForm_Type) == game::kType_Global && At<std::uint32_t>(global, game::kForm_Id) == id;
			value = good ? static_cast<std::uint8_t*>(global) + game::kGlobal_Value : nullptr;
			return good;
		};
		if (g_dataEpoch.Keep(find, [&] { bandCell_.store(value, std::memory_order_seq_cst); }, [&] { DropBand(); })) {
			if (game::LoadF(value) != level) {
				game::StoreF(value, level);
				log::Line("LS presence band %u (body %08X)", unsigned{ level }, body_);
			}
			// A load that began before the store may have cleared the global already: one of the two sees the other.
			std::atomic_thread_fence(std::memory_order_seq_cst);
			if (book.LoadBegun()) {
				BandUnknown();
			}
		}
	}

	// By body id, as the tables are. The level of a body that nothing has moved is that of the data: open to people unless its system
	// carries LocTypeNoHumanPresence. The start level of the records follows another keyword (LocTypeSettledSystem), so it only tells
	// whether something has moved the body.
	std::vector<presence::Row> Spine::Rows() const
	{
		std::vector<presence::Row> rows;
		rows.reserve(tables_.bodies.size());
		for (std::size_t i = 0; i < tables_.bodies.size(); ++i) {
			const Body&         b = tables_.bodies[i];
			const std::uint8_t  level = store_.Body(i).level;
			presence::Row       row;
			row.body = b.form;
			row.base = tables_.systems[b.system].noHumans ? kLevel_Sparse : kLevel_Settled;
			row.level = level != store_.LevelAtStart(i) ? level : row.base;
			row.nature = b.nature;
			row.closed = b.closed;
			row.opened = b.closed && store_.HumanSitesOpen(i);
			rows.push_back(row);
		}
		return rows;
	}

	void Spine::Frame(Book& book)
	{
		if (!works_) {
			return;
		}
		// Before the world state is looked at: a load that begins from here on makes the rows of this frame the old world's.
		const std::uint32_t generation = presence_ ? presence_->Generation() : 0;
		if (!TablesReady(book)) {
			BandUnknown();
			return;
		}
		FindPlayer();
		Asked asked;
		const bool ticks = book.clock && book.state.world.tickHour < book.hour;
		if (ticks) {
			AskMissions(asked);
		}
		bool                       publish = presence_ && (ticks || !presence_->Current());
		std::vector<presence::Row> rows;
		std::uint8_t               level = 0;
		{
			const std::lock_guard hold(book.lock);
			if (book.LoadBegun()) {
				return;
			}
			if (!store_.Bound()) {
				store_.Bind(tables_, book.state);
				publish = presence_ != nullptr;  // also behind new tables: they unbind it
			}
			if (ticks) {
				RunTicks(store_, rules_, book.hour, asked, book.micros);
			}
			if (book.clock && onBody_) {
				Visit(book.hour);
			}
			if (book.clock && countedHour_ != book.hour + 1) {
				countedHour_ = book.hour + 1;
				CountSites();
			}
			if (onBody_) {
				level = at_ != Tables::kNone ? store_.Body(at_).level : std::uint8_t{ kLevel_Sparse };  // not in the tables: nobody's
			}
			if (publish) {
				rows = Rows();
			}
		}
		if (publish) {
			presence_->Publish(std::move(rows), generation);
		}
		if (level) {
			StoreBand(level, book);
		} else if (BandUnknown()) {
			log::Line("LS presence band unknown: no surface is loaded");
		}
	}
}
