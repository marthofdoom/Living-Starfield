#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

// The form ids of the instances the guards keep (Docs/PLAN-STARTER.md 5.2). Read on any thread under the engine's locks:
// no lock, no allocation, a bounded number of steps. Written by the frame job only.
//
// Two tables; the low bit of swaps_ names the current one. A reader can be stopped for any time between its read of the
// counter and its probe, so the table it probes may be cleared and filled again under it. A "yes" is always safe (at worst
// a site is kept a little longer). A "no" counts only if the counter has not moved since: a table is written over only
// after the swap that made it idle, and the two fences make sure that a reader that saw any of that writing also sees that swap.
namespace ls::sites
{
	class ProtectedSet
	{
	public:
		static constexpr std::size_t kSlots = 65536;
		static constexpr std::size_t kMost = kSlots / 4 * 3;  // ids in one table, so a probe stays short and always ends
		static constexpr int         kTries = 8;              // probes for one question; after that the answer is "kept"

		void Reset()
		{
			Clear(Idle());
			Swap();
			Clear(Idle());
			count_ = 0;
		}

		bool Contains(std::uint32_t id) const
		{
			return Contains(id, [] {});
		}

		// `stopped` runs between the read of the counter and the probe: the host test holds a reader there.
		template <class Stopped>
		bool Contains(std::uint32_t id, Stopped&& stopped) const
		{
			if (id == 0) {
				return false;
			}
			for (int i = 0; i < kTries; ++i) {
				const std::uint32_t swaps = swaps_.load(std::memory_order_acquire);
				stopped();
				if (Has(tables_[swaps & 1], id)) {
					return true;
				}
				std::atomic_thread_fence(std::memory_order_acquire);  // with the one in Idle()
				if (swaps_.load(std::memory_order_relaxed) == swaps) {
					return false;
				}
			}
			return true;  // a swap during every probe: unknown, so keep it
		}

		// False: the table is full (nothing was entered).
		bool Insert(std::uint32_t id)
		{
			Table& current = tables_[swaps_.load(std::memory_order_relaxed) & 1];
			return Has(current, id) || Put(current, id, count_);
		}

		// The only way an id leaves: the idle table is filled and becomes the current one. False: not every id found room; the
		// current table is then left as it is.
		bool Rebuild(const std::vector<std::uint32_t>& ids)
		{
			Table&      idle = Idle();
			std::size_t count = 0;
			Clear(idle);
			for (const std::uint32_t id : ids) {
				if (!Has(idle, id) && !Put(idle, id, count)) {
					return false;
				}
			}
			count_ = count;
			Swap();
			return true;
		}

		std::size_t Count() const { return count_; }  // frame job

	private:
		using Table = std::atomic<std::uint32_t>[kSlots];

		// The table to write over. The fence comes before the first of those writes.
		Table& Idle()
		{
			Table& idle = tables_[(swaps_.load(std::memory_order_relaxed) + 1) & 1];
			std::atomic_thread_fence(std::memory_order_release);
			return idle;
		}
		void Swap() { swaps_.fetch_add(1, std::memory_order_release); }

		static std::size_t Start(std::uint32_t id) { return (id * 0x9E3779B1u) >> 16; }
		static void        Clear(Table& table)
		{
			for (auto& slot : table) {
				slot.store(0, std::memory_order_relaxed);
			}
		}
		// Ends after kSlots steps even in a table that is being written over.
		static bool Has(const Table& table, std::uint32_t id)
		{
			for (std::size_t i = Start(id), n = 0; n < kSlots; i = (i + 1) % kSlots, ++n) {
				const std::uint32_t found = table[i].load(std::memory_order_relaxed);
				if (found == id) {
					return id != 0;
				}
				if (found == 0) {
					return false;
				}
			}
			return false;
		}
		static bool Put(Table& table, std::uint32_t id, std::size_t& count)
		{
			if (id == 0) {
				return true;  // no form: nothing to keep
			}
			if (count >= kMost) {
				return false;
			}
			std::size_t i = Start(id);
			while (table[i].load(std::memory_order_relaxed) != 0) {
				i = (i + 1) % kSlots;
			}
			table[i].store(id, std::memory_order_release);
			++count;
			return true;
		}

		Table                      tables_[2]{};
		std::atomic<std::uint32_t> swaps_{ 0 };
		std::size_t                count_ = 0;
	};
	static_assert(ProtectedSet::kSlots == std::size_t{ 1 } << 16);  // Start gives 16 bits
}
