#include "Store.h"

#include "SpineTables.h"

#include <algorithm>

namespace ls::spine
{
	std::size_t Store::Find(const std::vector<Slot>& slots, const FormRef& ref)
	{
		const std::uint64_t key = KeyOf(ref);
		const auto at = std::lower_bound(slots.begin(), slots.end(), key, [](const Slot& s, std::uint64_t k) { return s.key < k; });
		return at != slots.end() && at->key == key ? at->row : Tables::kNone;
	}

	template <class Row>
	std::vector<Store::Slot> Store::Slots(const std::vector<Row>& rows) const
	{
		std::vector<std::uint16_t> index;
		for (const std::string& plugin : tables_->plugins) {
			index.push_back(state_->plugins.Find(plugin));
		}
		std::vector<Slot> slots;
		for (std::size_t i = 0; i < rows.size(); ++i) {
			const FormKey& key = rows[i].key;
			if (index[key.plugin] != save::PlugTable::kFull) {
				slots.push_back({ KeyOf({ index[key.plugin], key.local }), i });
			}
		}
		std::sort(slots.begin(), slots.end(), [](const Slot& a, const Slot& b) { return a.key < b.key; });
		return slots;
	}

	void Store::MakeSlots()
	{
		plugins_ = state_->plugins.Names().size();
		bodies_ = Slots(tables_->bodies);
		systems_ = Slots(tables_->systems);
	}

	std::size_t Store::BodyOf(const FormRef& ref)
	{
		if (plugins_ != state_->plugins.Names().size()) {
			MakeSlots();
		}
		return Find(bodies_, ref);
	}

	void Store::Bind(const Tables& tables, save::State& state)
	{
		tables_ = &tables;
		state_ = &state;
		MakeSlots();
		bodyAt_.assign(tables.bodies.size(), Tables::kNone);
		systemAt_.assign(tables.systems.size(), Tables::kNone);
		const auto place = [](const std::vector<Slot>& slots, std::vector<std::size_t>& at, const FormRef& ref, std::size_t record) {
			const std::size_t row = Find(slots, ref);
			if (row != Tables::kNone && at[row] == Tables::kNone) {
				at[row] = record;
			}
		};
		for (std::size_t i = 0; i < state.spine.bodies.size(); ++i) {
			place(bodies_, bodyAt_, state.spine.bodies[i].body, i);
		}
		for (std::size_t i = 0; i < state.spine.systems.size(); ++i) {
			place(systems_, systemAt_, state.spine.systems[i].system, i);
		}
	}

	bool Store::Ref(const FormKey& key, FormRef& ref) const
	{
		ref = { state_->plugins.IndexOf(tables_->plugins[key.plugin]), key.local };
		return ref.plugin != save::PlugTable::kFull;
	}

	// The start of a campaign (7.3): the holder of its system, and StartLevel.
	BodyRecord Store::StartBody(std::size_t body) const
	{
		BodyRecord r;
		r.holder = tables_->systems[tables_->bodies[body].system].owner;
		r.level = LevelAtStart(body);
		return r;
	}

	// A record keeps the start level of the day it was made. The rule or the system's keywords (another mod) may be others today.
	void Store::SetUnmoved(BodyRecord& record, std::size_t body) const
	{
		if (record.levelSince == 0) {
			record.level = LevelAtStart(body);
		}
	}

	BodyRecord Store::Body(std::size_t body) const
	{
		if (bodyAt_[body] == Tables::kNone) {
			return StartBody(body);
		}
		BodyRecord r = state_->spine.bodies[bodyAt_[body]];
		SetUnmoved(r, body);
		return r;
	}

	SystemRecord Store::System(std::size_t system) const
	{
		return systemAt_[system] != Tables::kNone ? state_->spine.systems[systemAt_[system]] : SystemRecord{};
	}

	BodyRecord* Store::WriteBody(std::size_t body)
	{
		std::vector<BodyRecord>& records = state_->spine.bodies;
		if (bodyAt_[body] == Tables::kNone) {
			BodyRecord r = StartBody(body);
			if (!Ref(tables_->bodies[body].key, r.body)) {
				return nullptr;
			}
			bodyAt_[body] = records.size();
			records.push_back(r);
		}
		SetUnmoved(records[bodyAt_[body]], body);
		return &records[bodyAt_[body]];
	}

	SystemRecord* Store::WriteSystem(std::size_t system)
	{
		std::vector<SystemRecord>& records = state_->spine.systems;
		if (systemAt_[system] == Tables::kNone) {
			SystemRecord r;
			if (!Ref(tables_->systems[system].key, r.system)) {
				return nullptr;
			}
			systemAt_[system] = records.size();
			records.push_back(r);
		}
		return &records[systemAt_[system]];
	}

	bool Store::HumanSitesOpen(std::size_t body) const
	{
		return !tables_->bodies[body].closed || (Body(body).flags & kBody_Opened);
	}
}
