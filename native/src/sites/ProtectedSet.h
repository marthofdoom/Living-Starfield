#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

// The form ids of the instances the guards keep (Docs/PLAN-STARTER.md 5.2). Read on any thread under the engine's locks:
// one pointer read and one probe, no lock, no allocation. Written by the frame job only.
namespace ls::sites
{
	class ProtectedSet
	{
	public:
		static constexpr std::size_t kSlots = 65536;
		static constexpr std::size_t kMost = kSlots / 4 * 3;  // ids in one table, so a probe stays short and always ends

		void Reset()
		{
			for (Table& table : tables_) {
				Clear(table);
			}
			now_.store(&tables_[0], std::memory_order_release);
			count_ = 0;
		}

		bool Contains(std::uint32_t id) const
		{
			const Table& table = *now_.load(std::memory_order_acquire);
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

		// False: the table is full (nothing was entered).
		bool Insert(std::uint32_t id)
		{
			if (Contains(id)) {
				return true;
			}
			return Put(*now_.load(std::memory_order_relaxed), id, count_);
		}

		// The only way an id leaves: the idle table is filled and becomes the current one. A reader that still probes the old
		// table finds it whole, as long as two rebuilds never happen in one frame. False: not every id found room; the
		// current table is then left as it is.
		bool Rebuild(const std::vector<std::uint32_t>& ids)
		{
			Table&      idle = now_.load(std::memory_order_relaxed) == &tables_[0] ? tables_[1] : tables_[0];
			std::size_t count = 0;
			Clear(idle);
			for (const std::uint32_t id : ids) {
				if (!Has(idle, id) && !Put(idle, id, count)) {
					return false;
				}
			}
			count_ = count;
			now_.store(&idle, std::memory_order_release);
			return true;
		}

		std::size_t Count() const { return count_; }  // frame job

	private:
		using Table = std::atomic<std::uint32_t>[kSlots];

		static std::size_t Start(std::uint32_t id) { return (id * 0x9E3779B1u) >> 16; }
		static void        Clear(Table& table)
		{
			for (auto& slot : table) {
				slot.store(0, std::memory_order_relaxed);
			}
		}
		static bool Has(const Table& table, std::uint32_t id)
		{
			std::size_t i = Start(id);
			while (table[i].load(std::memory_order_relaxed) != 0 && table[i].load(std::memory_order_relaxed) != id) {
				i = (i + 1) % kSlots;
			}
			return table[i].load(std::memory_order_relaxed) == id;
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

		Table               tables_[2]{};
		std::atomic<Table*> now_{ &tables_[0] };
		std::size_t         count_ = 0;
	};
	static_assert(ProtectedSet::kSlots == std::size_t{ 1 } << 16);  // Start gives 16 bits
}
