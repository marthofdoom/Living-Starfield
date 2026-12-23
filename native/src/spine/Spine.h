#pragma once
#include "Store.h"
#include "Tick.h"

#include <atomic>
#include <cstdint>
#include <mutex>

// The world state in the frame job (Docs/PLAN-STARTER.md 7): the tables once the galaxy is there and again after a game
// reset, the ticks up to the clock's hour, the body the player is on, the band global. No OS call; the engine is reached
// through the pointers of Engine only. SpineSeats.cpp puts it into the DLL.
//
// Threads: the frame job only. The engine is asked with no lock of ours held; every change of the state with the state lock.
namespace ls::spine
{
	class Spine
	{
	public:
		// Null: the check rows do not fit. Then the hours of a campaign wait, and a later session runs them.
		void Start(const Engine* engine, const Rules& rules = kRules);

		struct Book  // what the session lends for one frame
		{
			std::mutex&   lock;
			save::State&  state;
			std::uint32_t hour = 0;  // of the clock
			bool          clock = false;  // there is one now
			std::uint32_t stamp = 0;  // loads begun = loads ended
			std::uint64_t (*micros)() = nullptr;
			const std::atomic<std::uint32_t>* begun = nullptr;  // the live count of loads begun; null in tests

			bool LoadBegun() const { return begun && begun->load(std::memory_order_acquire) != stamp; }
		};
		void Renew();  // the state was made anew
		void OnReset() { due_ = true; }  // a game reset has ended: the tables are asked for again
		void Frame(Book& book);

		const Tables& World() const { return tables_; }
		const Store&  Records() const { return store_; }

	private:
		bool TablesReady(const Book& book);
		void AskMissions(Asked& asked) const;
		void FindPlayer();
		void Visit(std::uint32_t hour);
		void CountSites();
		void StoreBand(std::uint8_t level) const;

		Engine      engine_;
		bool        works_ = false;
		Rules       rules_;
		Tables      tables_;
		Store       store_;
		bool        due_ = true;          // the tables are to be made
		const void* galaxy_ = nullptr;    // compared only: another one, or another calendar, is a reset this job did not see
		const void* calendar_ = nullptr;

		// The body whose surface is loaded. In orbit there is none: the last one stays.
		bool          onBody_ = false;           // now
		std::uint32_t body_ = 0;                 // the last one (body id); 0 = not known yet
		std::size_t   at_ = Tables::kNone;       // its row
		std::size_t   system_ = Tables::kNone;   // of the last visit
		bool          arrived_ = false;          // the visit is not written yet
		std::uint32_t countedHour_ = 0;          // of the last count of known sites, plus 1
	};
}
