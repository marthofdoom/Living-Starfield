#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

// Dev build only. Copied from marth Loot Fix src/probe/Ring.h, the event type made a parameter.
namespace ls
{
	// Bounded multi-producer, single-consumer queue in static storage. Push never waits for the consumer:
	// when the ring is full the event is dropped and counted.
	template <class Event, std::size_t Capacity>
	class Ring
	{
		static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");

	public:
		void Reset()
		{
			for (std::size_t i = 0; i < Capacity; ++i) {
				cells_[i].sequence.store(i, std::memory_order_relaxed);
			}
			head_.store(0, std::memory_order_relaxed);
			tail_ = 0;
			dropped_.store(0, std::memory_order_release);
		}

		bool Push(const Event& event)
		{
			std::uint64_t position = head_.load(std::memory_order_relaxed);
			for (;;) {
				Cell&      cell = cells_[position & (Capacity - 1)];
				const auto sequence = cell.sequence.load(std::memory_order_acquire);
				const auto difference = static_cast<std::int64_t>(sequence - position);
				if (difference == 0) {
					if (head_.compare_exchange_weak(position, position + 1, std::memory_order_relaxed)) {
						cell.event = event;
						cell.sequence.store(position + 1, std::memory_order_release);
						return true;
					}
				} else if (difference < 0) {
					dropped_.fetch_add(1, std::memory_order_relaxed);
					return false;
				} else {
					position = head_.load(std::memory_order_relaxed);
				}
			}
		}

		// Consumer thread only.
		bool Pop(Event& event)
		{
			Cell& cell = cells_[tail_ & (Capacity - 1)];
			if (cell.sequence.load(std::memory_order_acquire) != tail_ + 1) {
				return false;
			}
			event = cell.event;
			cell.sequence.store(tail_ + Capacity, std::memory_order_release);
			++tail_;
			return true;
		}

		std::uint64_t Dropped() const { return dropped_.load(std::memory_order_relaxed); }

	private:
		struct Cell
		{
			std::atomic<std::uint64_t> sequence{ 0 };
			Event                      event;
		};

		Cell                                   cells_[Capacity];
		alignas(64) std::atomic<std::uint64_t> head_{ 0 };
		alignas(64) std::uint64_t              tail_ = 0;
		alignas(64) std::atomic<std::uint64_t> dropped_{ 0 };
	};
}
