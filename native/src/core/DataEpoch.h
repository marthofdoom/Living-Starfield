#pragma once
#include <atomic>
#include <cstdint>

// The game's data inside one process (Docs/PLAN-STARTER.md 4.3). A full reset (quit to the main menu, a save with another plugin
// list, New Game Plus) releases every form and loads all plugins again: a form pointer from before is dead, and the index of our
// file may be another one. No OS call and no engine call; seats R1 and R2 (core/Thunks.cpp) drive it, HostTest too.
namespace ls
{
	class DataEpoch
	{
	public:
		static constexpr std::uint8_t kNotActive = 0xFF;

		// Who keeps form pointers. Order of the calls.
		enum Subscriber : std::uint32_t
		{
			kSubscriber_Save = 0,  // the five campaign globals
			kSubscriber_Spine,     // the band global
			kSubscriber_Presence,  // the nodes, conditions and gates of block creation
			kSubscriberCount
		};
		// Before the forms go, on the reset's thread inside the engine's teardown: nulls its pointers, atomic stores only. No lock, no
		// allocation, no log line, no engine call.
		using DropFn = void (*)();
		// Behind the plugin loader, on the same thread, no load open: may look forms up. The rest of the reset is still to come, the
		// galaxy is not there. `index`: our file, or kNotActive. Null = the next use finds the pointer again.
		using LoadFn = void (*)(std::uint8_t index);
		using FindFn = std::uint8_t (*)();

		// Data load, before a seat is written: `find` asks the game for our file's index. The epoch goes on.
		void Start(FindFn find)
		{
			find_ = find;
			for (Entry& entry : entries_) {
				entry = Entry{};
			}
			SetEsmIndex(find());
		}
		void Subscribe(Subscriber who, DropFn drop, LoadFn load) { entries_[who] = { drop, load }; }

		// Even: the data is there. Odd: from the release of the forms until everybody has the new ones.
		std::uint32_t Epoch() const { return epoch_.load(std::memory_order_seq_cst); }
		bool          Loading() const { return (Epoch() & 1) != 0; }
		// Our file's compile index now. Ask at every use: no copy anywhere.
		std::uint8_t EsmIndex() const { return esmIndex_.load(std::memory_order_acquire); }
		void         SetEsmIndex(std::uint8_t index) { esmIndex_.store(index, std::memory_order_release); }

		void Before()  // seat R1, before its original
		{
			epoch_.fetch_or(1, std::memory_order_seq_cst);
			for (const Entry& entry : entries_) {
				if (entry.drop) {
					entry.drop();
				}
			}
		}
		void After()  // seat R2, behind its original
		{
			epoch_.fetch_or(1, std::memory_order_seq_cst);  // R1 set it; if it never ran, the subscribers see the number that comes too
			const std::uint8_t index = find_ ? find_() : kNotActive;
			SetEsmIndex(index);
			for (const Entry& entry : entries_) {
				if (entry.load) {
					entry.load(index);
				}
			}
			epoch_.store((epoch_.load(std::memory_order_relaxed) | 1) + 1, std::memory_order_seq_cst);
		}

		// The one way to keep a form pointer, but for a subscriber's own load(). `find` looks up and says whether it is there, `store`
		// keeps it, `drop` nulls it; the last two with seq_cst stores, as DropFn does. A reset on another thread at any point leaves
		// null: either Before comes behind `store` and nulls it, or the last look here sees that the epoch has moved.
		template <class Find, class Store, class Drop>
		bool Keep(Find&& find, Store&& store, Drop&& drop) const
		{
			const std::uint32_t epoch = Epoch();
			if ((epoch & 1) != 0) {
				return false;
			}
			const bool found = find();
			if (Epoch() != epoch) {
				return false;  // what is kept now is the reset's business
			}
			if (found) {
				store();
			}
			if (!found || Epoch() != epoch) {
				drop();
				return false;
			}
			return true;
		}

	private:
		struct Entry
		{
			DropFn drop = nullptr;
			LoadFn load = nullptr;
		};
		std::atomic<std::uint32_t> epoch_{ 0 };
		std::atomic<std::uint8_t>  esmIndex_{ kNotActive };
		FindFn                     find_ = nullptr;
		Entry                      entries_[kSubscriberCount] = {};
	};

	inline DataEpoch g_dataEpoch;
}
