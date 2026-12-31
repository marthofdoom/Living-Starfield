#include "State.h"

#include "Game.h"
#include "Log.h"

#include <algorithm>
#include <utility>

namespace ls::presence
{
	// ------------------------------------------------------------------ data loads
	void State::Drop()
	{
		epoch_.store(kNone, std::memory_order_seq_cst);
		noWorld_.store(false, std::memory_order_seq_cst);  // the tables are asked for again
		Forget();
		if (Calls() != 0) {
			dropBusy_.store(true, std::memory_order_seq_cst);
		}
	}

	State::Loaded State::Load(const Forms& forms, std::uintptr_t base)
	{
		// Behind the plugin loader the epoch is still odd and goes on by one when everybody has loaded; at start-up it stands.
		const std::uint32_t now = data_.Epoch(), epoch = (now & 1) != 0 ? now + 1 : now;
		Loaded              loaded;
		loaded.dropBusy = dropBusy_.exchange(false, std::memory_order_seq_cst);
		const std::lock_guard lock(mutex_);
		forms_ = forms;
		forms_.epoch = epoch;
		base_ = base;
		// The settlers' gate stands as the new forms have it. A frame between Drop and here may have found the galaxy without a system,
		// and its word would give the leaves back beside our open branch.
		noWorld_.store(false, std::memory_order_seq_cst);
		std::fill(std::begin(quotas_), std::end(quotas_), Quota{});  // new components, with the plugin files' values
		loaded.openedLeft = std::exchange(opened_, 0);
		loaded.load = loads_.fetch_add(1, std::memory_order_relaxed) + 1;
		epoch_.store(epoch, std::memory_order_seq_cst);
		return loaded;
	}

	bool State::Now(std::uint32_t epoch) const
	{
		return epoch_.load(std::memory_order_seq_cst) == epoch && data_.Epoch() == epoch;
	}

	// ------------------------------------------------------------------ the world state
	const Row* State::RowOf(std::uint32_t body) const
	{
		const auto at = std::lower_bound(rows_.begin(), rows_.end(), body, [](const Row& row, std::uint32_t id) { return row.body < id; });
		return at != rows_.end() && at->body == body ? &*at : nullptr;
	}

	void State::Publish(std::vector<Row> rows, std::uint32_t generation)
	{
		std::uint32_t before = 0, repaired = 0;
		bool          compare = false;
		{
			const std::lock_guard lock(mutex_);
			compare = published_;
			before = std::exchange(rowsGeneration_, generation);
			rows_.swap(rows);
			published_ = true;
			repaired = Repair();
		}
		if (repaired) {
			log::Line("LS gate body repaired items=%u", repaired);
		}
		if (!compare || before != generation) {
			return;  // the rows before were another world's
		}
		// This thread is the only one that changes rows_, so it may read it here.
		for (const Row& old : rows) {
			const Row* const row = RowOf(old.body);
			if (row && row->level != old.level) {
				log::Line("LS presence level body=%08X from=%u to=%u", old.body, old.level, row->level);
			}
		}
	}

	void State::SetNoWorld()
	{
		const std::lock_guard lock(mutex_);
		rows_.clear();
		published_ = false;
		forms_.passed[kGate_Settlers] = false;
		noWorld_.store(true, std::memory_order_seq_cst);
	}

	bool State::Current() const
	{
		const std::lock_guard lock(mutex_);
		return published_ && rowsGeneration_ == Generation();
	}

	bool State::Find(std::uint32_t body, Row& row) const
	{
		const std::lock_guard lock(mutex_);
		const Row* const      found = RowOf(body);
		if (found) {
			row = *found;
		}
		return found != nullptr;
	}

	void State::SetStep(limits::OptionIndex option, float value)
	{
		(option == limits::kOpt_DensitySparse ? sparse_ : settled_).store(StepFrom(option, value), std::memory_order_relaxed);
	}

	// ------------------------------------------------------------------ one block
	bool State::Copy(Forms& forms)
	{
		const std::lock_guard lock(mutex_);
		if (!Now(forms_.epoch)) {
			stale_.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		forms = forms_;
		return true;
	}

	Decision State::Decide(const Forms& forms, std::uint32_t body, const Reading& reading, std::uint64_t ms)
	{
		Decision              d;
		const std::lock_guard lock(mutex_);
		if (!Now(forms.epoch)) {
			stale_.fetch_add(1, std::memory_order_relaxed);
			return d;
		}
		d.stale = false;
		if (published_) {
			const bool       current = rowsGeneration_ == Generation();
			const Row* const found = RowOf(body);
			const Row        row = found ? *found : Row{};  // sparse, no trait, low, not closed
			const bool       opened = current && row.opened;
			d.unknown = !found;
			d.place.level = current ? row.level : row.base;
			d.place.step = StepOf(d.place.level, sparse_.load(std::memory_order_relaxed), settled_.load(std::memory_order_relaxed));
			if (d.place.step == 0) {
				d.place.level = 0;  // no level of ours (a damaged record): the load order's quotas
			}
			d.place.nature = row.nature;
			d.place.open = !row.closed || opened;
			d.openBody = row.closed && opened;
		}
		d.gate[kGate_Sites] = SiteGate(d.place, forms.passed[kGate_Sites]) ? 1.0f : 0.0f;
		d.gate[kGate_Settlers] = SettlerGate(d.place, forms.passed[kGate_Settlers]) ? 1.0f : 0.0f;

		std::uint32_t trait = 0;  // the lowest quota of the trait branches: which of them this body has is not known here
		for (std::size_t i = 0; i < kBranchCount; ++i) {
			if (!reading.have[i]) {
				continue;
			}
			const Branch&       branch = kBranches[i];
			const std::uint32_t value = reading.value[i];
			const std::uint64_t bit = std::uint64_t{ 1 } << i;
			Quota&              quota = quotas_[i];
			if (quota.Observe(value)) {
				d.changed |= bit;
				d.fight |= quota.changes.Wrote(ms) ? bit : 0;
			}
			d.base += quota.loaded;
			d.scaled |= OfGame(branch.kind) && quota.loaded != branch.vanilla ? bit : 0;
			const std::uint32_t want = Want(branch, d.place, quota.loaded);
			if (want != 0 && want != value) {
				quota.ours.Add(want);
				d.store[i] = want;
			}
			if (d.place.level == 0) {
				continue;  // the load order's: none of ours is in the sum
			}
			if (branch.kind == kKind_Trait) {
				trait = trait == 0 || want < trait ? want : trait;
			} else if (branch.kind != kKind_Settlers || d.gate[kGate_Settlers] != 0) {
				d.sum += want;
			}
		}
		d.sum += d.place.nature.traits * trait;
		return d;
	}

	// ------------------------------------------------------------------ the body tests
	std::uint32_t State::SetBodyTests(const Forms& forms, Comparison comparison) const
	{
		std::uint32_t written = 0;
		for (std::size_t i = 0; i < kBodyTestCount; ++i) {
			Fault fault = Fault::None;
			if (std::uint8_t* const item = FindBodyTest(forms.bodyTests[i], kBodyTests[i].node, base_, forms.noHumans, fault)) {
				kStores.byte(item + kItem_Compare, WithComparison(ReadItem(item).compare, comparison));
				++written;
			}
		}
		return written;
	}

	bool State::OpenBody(const Forms& forms)
	{
		const std::lock_guard lock(mutex_);
		if (!Now(forms.epoch)) {
			return false;
		}
		++opened_;
		SetBodyTests(forms, kIs_AtLeast);
		return true;
	}

	std::uint32_t State::CloseBody(const Forms& forms)
	{
		const std::lock_guard lock(mutex_);
		// Else the forms are gone, and Load has set the count back.
		return Now(forms.epoch) && opened_ != 0 && --opened_ == 0 ? SetBodyTests(forms, kIs_Equal) : 0;
	}

	// A test that stayed open while no call runs that opened it. Under the mutex.
	std::uint32_t State::Repair()
	{
		std::uint32_t repaired = 0;
		if (opened_ != 0 || !Now(forms_.epoch)) {
			return 0;
		}
		for (std::size_t i = 0; i < kBodyTestCount; ++i) {
			Fault fault = Fault::None;
			if (std::uint8_t* const item = FindBodyTest(forms_.bodyTests[i], kBodyTests[i].node, base_, forms_.noHumans, fault);
				item && ReadItem(item).compare != 0) {
				kStores.byte(item + kItem_Compare, WithComparison(ReadItem(item).compare, kIs_Equal));
				++repaired;
			}
		}
		return repaired;
	}
}
