#pragma once
#include "Apply.h"
#include "DataEpoch.h"
#include "Density.h"
#include "Gate.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

// What the presence quotas know between two landing areas (Docs/PLAN-ALPHA.md 2.4, 3.4): the pointers of one data load, the quotas
// the load order gave the branches, and how settled each body is. No engine call and no lookup. One small mutex, never held while a
// function of the engine runs; Drop and Forget take no lock.
//
//   who                               calls
//   the reset's thread                Drop, Load
//   the frame job (main thread)       Generation, Publish, SetNoWorld, NoWorld, SetStep, Forget, Alone
//   the thread of the save load       Forget
//   the thread that makes a block     Copy, Decide, OpenBody, CloseBody, inside one Call
namespace ls::presence
{
	// Every form pointer this plugin keeps for the quotas: 45, all found at a data load. A null one is skipped.
	struct Forms
	{
		void*         nodes[kBranchCount] = {};         // in the order of kBranches
		void*         bodyTests[kBodyTestCount] = {};  // of kBodyTests
		void*         noHumans = nullptr;               // the keyword
		void*         gates[2] = {};                    // our globals: sites, settlers
		bool          passed[2] = {};                   // our branches are as they must be: their gates may open
		std::uint32_t epoch = 0;                        // the data load they belong to; State sets it
	};
	inline constexpr std::size_t kGate_Sites = 0, kGate_Settlers = 1;

	struct Row  // a body
	{
		std::uint32_t body = 0;  // form id
		std::uint8_t  base = spine::kLevel_Sparse, level = spine::kLevel_Sparse;  // of the data; of the world state
		Nature        nature;
		bool          closed = false, opened = false;
	};

	// The values we have stored to one quota: bit v = the value v.
	class OwnValues
	{
	public:
		// Above kMostQuota: `Want` gives only the load order's own number back there, and that one is Quota::loaded.
		void Add(std::uint32_t v) { bits_ |= v <= kMostQuota ? std::uint64_t{ 1 } << v : 0; }
		bool Has(std::uint32_t v) const { return v <= kMostQuota && ((bits_ >> v) & 1) != 0; }

	private:
		std::uint64_t bits_ = 0;
	};

	struct Quota  // of a branch, for one data load
	{
		bool                have = false;
		std::uint32_t       loaded = 0;  // as the plugin files, or another writer after them, have it
		OwnValues           ours;
		apply::FightCounter changes;

		// `value` has just been read from memory. True: it is another writer's, and the load order's from now on.
		bool Observe(std::uint32_t value)
		{
			if (have && (value == loaded || ours.Has(value))) {
				return false;
			}
			const bool changed = have;
			have = true;
			loaded = value;
			ours = {};
			return changed;
		}
	};

	struct Reading  // what the quotas in memory say, before a block is made
	{
		std::uint32_t value[kBranchCount] = {};
		bool          have[kBranchCount] = {};
	};
	struct Decision
	{
		bool          stale = true;  // the forms are not there any more: write nothing
		std::uint32_t store[kBranchCount] = {};  // 0 = leave it
		float         gate[2] = {};              // to be stored in any case
		bool          openBody = false;          // its mission is done: OpenBody around the call
		// for the log
		Place         place;
		bool          unknown = false;  // the body is in no row
		std::uint32_t sum = 0;          // of the quotas that count on this body: its traits' only, the settlers' where their gate is open
		std::uint32_t base = 0;         // of the load order's quotas
		std::uint64_t scaled = 0, changed = 0, fight = 0;  // a bit per branch: another mod's quota; another writer; it keeps on
	};

	class State
	{
	public:
		explicit State(const DataEpoch& data) : data_(data) {}
		State(const State&) = delete;
		State& operator=(const State&) = delete;

		// ------------------------------------------------------------------ data loads
		// Before the forms go: atomics only, no lock, no log line.
		void Drop();
		struct Loaded
		{
			std::uint32_t load = 0;                     // data loads of the process
			bool          dropBusy = false;             // a block was being made while the forms went
			std::uint32_t openedLeft = 0;               // body tests that were still open
		};
		// The new forms. The epoch comes last: until then nobody uses them.
		Loaded        Load(const Forms& forms, std::uintptr_t base);
		std::uint32_t Loads() const { return loads_.load(std::memory_order_relaxed); }

		// ------------------------------------------------------------------ the world state
		std::uint32_t Generation() const { return generation_.load(std::memory_order_seq_cst); }
		void          Forget() { generation_.fetch_add(1, std::memory_order_seq_cst); }
		// `rows` by body id; `generation`: read before the world state they were made from.
		void Publish(std::vector<Row> rows, std::uint32_t generation);
		// The galaxy has given no system: there will be no rows, those of before do not count any more, and every landing area gets the
		// load order's quotas. The settlers' gate stays shut until the next data load, because the game's own branch gets its settlers
		// back (Blocks::GiveBack).
		void SetNoWorld();
		bool NoWorld() const { return noWorld_.load(std::memory_order_seq_cst); }  // in this data load
		// The rows are those of the world that is loaded now.
		bool Current() const;
		bool Find(std::uint32_t body, Row& row) const;
		void SetStep(limits::OptionIndex option, float value);  // LS_Density_Sparse or LS_Density_Settled

		// ------------------------------------------------------------------ one block
		class Call  // counts the calls that run
		{
		public:
			explicit Call(State& state) : state_(state), overlap_(state.calls_.fetch_add(1, std::memory_order_seq_cst) != 0) {}
			~Call() { state_.calls_.fetch_sub(1, std::memory_order_seq_cst); }
			Call(const Call&) = delete;
			Call& operator=(const Call&) = delete;
			bool  Overlap() const { return overlap_; }

		private:
			State& state_;
			bool   overlap_;
		};
		// For edits of what only the making of a landing area reads. True: none is being made, and one that begins waits in Copy until this
		// is gone, before the engine reads anything. A call counts itself first and then takes the mutex; this takes the mutex first and
		// then looks at the count: so one of the two always sees the other. No engine call and no log line while it lives.
		class Alone
		{
		public:
			explicit Alone(State& state) : lock_(state.mutex_), alone_(state.Calls() == 0 && state.Now(state.forms_.epoch)) {}
			explicit operator bool() const { return alone_; }

		private:
			const std::lock_guard<std::mutex> lock_;
			const bool                        alone_;
		};
		std::uint32_t Calls() const { return calls_.load(std::memory_order_seq_cst); }
		std::uint32_t Stale() const { return stale_.load(std::memory_order_relaxed); }

		// Step 1: false = the forms are not those of this data load, nothing may be read or written.
		bool Copy(Forms& forms);
		// Step 5. What it says to store is in OwnValues before anybody can store it.
		Decision Decide(const Forms& forms, std::uint32_t body, const Reading& reading, std::uint64_t ms);
		// Steps 7 and 9: the six body tests, for the time of the call. False: nothing was opened, so nothing is to be closed.
		bool OpenBody(const Forms& forms);
		// How many tests it has put back: 0 while another call has them open, and behind a data load.
		std::uint32_t CloseBody(const Forms& forms);

	private:
		friend struct StatePeer;  // HostTest: holds the mutex to see who waits for it
		static constexpr std::uint32_t kNone = 0xFFFFFFFF;  // odd: no data load has this number

		bool              Now(std::uint32_t epoch) const;  // the forms of `epoch` are there
		std::uint32_t     SetBodyTests(const Forms& forms, Comparison comparison) const;
		std::uint32_t     Repair();
		const Row*        RowOf(std::uint32_t body) const;

		const DataEpoch&           data_;
		std::atomic<std::uint32_t> epoch_{ kNone };
		std::atomic<std::uint32_t> generation_{ 0 }, calls_{ 0 }, stale_{ 0 }, loads_{ 0 };
		std::atomic<bool>          dropBusy_{ false }, noWorld_{ false };
		std::atomic<std::uint8_t>  sparse_{ static_cast<std::uint8_t>(limits::kOptions[limits::kOpt_DensitySparse].def) };
		std::atomic<std::uint8_t>  settled_{ static_cast<std::uint8_t>(limits::kOptions[limits::kOpt_DensitySettled].def) };

		mutable std::mutex mutex_;  // everything below
		Forms              forms_;
		std::uintptr_t     base_ = 0;  // of the game's exe, for the vtables
		Quota              quotas_[kBranchCount];
		std::uint32_t      opened_ = 0;
		std::vector<Row>   rows_;
		std::uint32_t      rowsGeneration_ = 0;
		bool               published_ = false;
	};
}
