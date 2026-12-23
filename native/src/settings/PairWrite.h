#pragma once
#include <cstdint>

// The Min and Max requests per block (Docs/PLAN-DENSITY-CHANCES.md 4.4). No OS calls: HostTest drives it with a model of
// our stores, a reader's two loads and the engine's own writes.
//
// The engine's reader loads Max, then Min, a few instructions apart (0x18AD81A, 0x18AD83C), possibly on another thread,
// and Min >= Max gives an unbounded count. So every store is decided from the two live values read just before it, and
// each store leaves Min < Max:
//   1 read live Min and Max; target (N - 2, N)
//   2 a load is armed (requested, not yet run): nothing
//   3 live Min >= live Max: write both now, the order whose middle state is valid (exempt from the wait)
//   8 the live pair differs from what we last saw or stored (the engine or another mod wrote it), or a forced poll after
//     a load: start the wait before any store (a reader may still hold a Max loaded before that write)
//   4 live Max differs and target Max > live Min: store Max
//   5 else live Min differs and target Min < live Max: store Min
//   6 else on target
//   7 after a store by 4 or 5: no pair store for kWaitFrames gated frames and kWaitMs
// The hold of rule 8 is reported once (Action::Hold, why=Foreign or Load) with the live pair; the caller logs it.
namespace ls
{
	struct Pair
	{
		std::uint32_t min = 0, max = 0;
		bool operator==(const Pair&) const = default;
	};

	class PairWriter
	{
	public:
		enum class Action : std::uint8_t
		{
			None,      // armed, waiting, or on target: nothing to write
			Hold,      // rule 8 started the wait now (log it): nothing written
			StoreMax,  // write `value` to Max
			StoreMin,  // write `value` to Min
			Repair,    // rule 3: write `first` then `second`; maxFirst says which is Max
		};
		enum class Why : std::uint8_t
		{
			Foreign,
			Load,
		};
		struct Step
		{
			Action        action = Action::None;
			Why           why = Why::Foreign;
			std::uint32_t value = 0;
			bool          maxFirst = false;
		};

		PairWriter(std::uint64_t waitFrames, std::uint64_t waitMs) : waitFrames_(waitFrames), waitMs_(waitMs) {}

		// Starts (or restarts) the wait of rules 7 and 8 at this frame and time.
		void StartWait(std::uint64_t frame, std::uint64_t ms)
		{
			waiting_ = true;
			waitFrame_ = frame;
			waitMs0_ = ms;
		}

		// A forced poll (a load has run, LoadSeen::Loaded or GapLoad): wait before the next store (rule 8, why=load). The
		// next Decide that is not armed and not a repair returns Hold with why=Load, so the caller logs the hold once,
		// with the live pair.
		void OnLoad(std::uint64_t frame, std::uint64_t ms)
		{
			StartWait(frame, ms);
			loadHold_ = true;
		}

		// `frame`: gated frames run so far; `ms`: a millisecond clock. The caller performs the returned store(s) at once.
		Step Decide(Pair live, Pair target, bool armed, std::uint64_t frame, std::uint64_t ms)
		{
			Step s;
			if (armed) {
				return s;
			}
			if (live.min >= live.max) {
				s.action = Action::Repair;
				// Min first when its middle state (target Min, live Max) is valid; else Max first when (live Min, target
				// Max) is; else either (no valid middle exists).
				s.maxFirst = !(target.min < live.max);
				known_ = target;
				have_ = true;
				loadHold_ = false;  // rule 3 is exempt from the wait; the repair line is the log
				return s;
			}
			if (!have_ || !(live == known_) || loadHold_) {
				s.action = Action::Hold;
				s.why = have_ && !loadHold_ ? Why::Foreign : Why::Load;
				known_ = live;
				have_ = true;
				loadHold_ = false;
				StartWait(frame, ms);
				return s;
			}
			if (waiting_) {
				if (frame - waitFrame_ < waitFrames_ || ms - waitMs0_ < waitMs_) {
					return s;
				}
				waiting_ = false;
			}
			if (live.max != target.max && target.max > live.min) {
				s.action = Action::StoreMax;
				s.value = target.max;
				known_ = { live.min, target.max };
			} else if (live.min != target.min && target.min < live.max) {
				s.action = Action::StoreMin;
				s.value = target.min;
				known_ = { target.min, live.max };
			} else {
				return s;
			}
			StartWait(frame, ms);
			return s;
		}

		bool Waiting() const { return waiting_; }

	private:
		std::uint64_t waitFrames_, waitMs_;
		bool          have_ = false;
		Pair          known_{};
		bool          waiting_ = false;
		bool          loadHold_ = false;  // OnLoad ran: the next Decide reports Hold why=Load
		std::uint64_t waitFrame_ = 0, waitMs0_ = 0;
	};
}
