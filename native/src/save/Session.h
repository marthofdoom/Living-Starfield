#pragma once
#include "CampaignId.h"
#include "CoSave.h"
#include "Files.h"
#include "Ledger.h"
#include "MapView.h"
#include "Spine.h"
#include "Travel.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

// The state of the campaign in memory and its way through saves and loads (Docs/PLAN-STARTER.md 3.5, 4.2, 4.3). No OS
// call and no engine call: HostTest drives every case of it on Linux, LoadTest through the DLL's seats.
//
// Threads: PreSave runs on the saving thread and Frame on the engine main thread; both take the state lock. PreLoad,
// EndFailedLoad and LoadDone run on the load worker and touch only atomics, the five globals and the band global: while a load is open
// Frame and PreSave do nothing.
namespace ls::save
{
	enum class Mode : std::uint8_t
	{
		Amnesty,  // nothing of the engine's may be refused or trusted yet: later stages keep every site
		Precise,
	};

	struct Clock
	{
		bool  have = false;
		float days = 0;  // GameDaysPassed
	};

	struct SaveReport
	{
		enum class What : std::uint8_t
		{
			Written,
			Failed,      // the globals name a file that is not there
			OpenLoad,    // nothing done, the same for all below
			NotInStep,   // the frame job has not seen this campaign yet, or not reconciled the last load
			NewerFile,   // a newer DLL's files: this campaign is not written in this session
			SeqFull,
		};
		What          what = What::NotInStep;
		std::uint32_t seq = 0, key = 0, bytes = 0;
		std::uint64_t serializeUs = 0;
		WriteReport   write;
		std::string   campaign;
	};

	class Session
	{
	public:
		struct Outside
		{
			Files*        files = nullptr;
			bool (*random)(void* out, std::size_t size) = nullptr;
			std::uint64_t (*utcMs)() = nullptr;
			std::uint64_t (*micros)() = nullptr;
			std::uint32_t gameVersion = 0, pluginVersion = 0;
			sites::Ledger* ledger = nullptr;  // null: no site ledger in this session, sites of a file are only carried along
			spine::Spine*  spine = nullptr;   // null: no world state, the hours go by without ticks
			sites::Traveler*  trips = nullptr;  // null: no trips to sites
			sites::MapSource* map = nullptr;    // null: no view for a map
		};

		// Before the seats are written: no campaign, no load, amnesty.
		void Start(const Outside& outside);

		// The load worker (seats LD2 and LD1). Every PreLoad gets exactly one of the two ends.
		void PreLoad();
		void EndFailedLoad();
		void LoadDone();

		// The saving thread (seat SV1), before the engine's own work.
		SaveReport PreSave(const Clock& clock);

		// The frame job, after its own test of LoadOpen. Steps 2 to 5 of 4.3: reconcile when something changed, the clock, the
		// world's ticks, the ledger. The clock comes before the ledger: only it can tell that the save was played on without
		// the DLL, and no site may be given up before that is known. Behind the ledger the trip to a site and the map's view, which
		// only read it.
		void Frame(const Clock& clock);
		void SetOptions(std::string text);  // for section OPTS
		// The frame job will not run again in this session: amnesty for good, and the files saved from now on owe the backfill.
		void GiveUp();

		bool          LoadOpen() const { return started_.load(std::memory_order_acquire) != ended_.load(std::memory_order_acquire); }
		std::uint32_t LoadsStarted() const { return started_.load(std::memory_order_acquire); }  // the load stamp
		// The frame job: goes up when the state is brought in step with another save, a new game or the main menu.
		std::uint32_t States() const { return states_; }
		// Precise only for the very world it was decided for: from the start of a load on it is amnesty, whatever the frame job
		// stores meanwhile.
		Mode          CurrentMode() const { return !LoadOpen() && preciseFor_.load(std::memory_order_acquire) == LoadsStarted() + 1 ? Mode::Precise : Mode::Amnesty; }
		bool          InStep();
		State         Copy();  // tests

		Cells cells;

	private:
		bool          InStepLocked() const;
		void          Reconcile(const Ids& now, std::uint32_t ended);
		void          NewCampaign(bool fromLoad);
		void          Open(const Ids& ids);
		bool          TakeFile(const Ids& ids, const std::string& folder);
		void          TakeBase(const Ids& ids, const std::string& folder);
		void          Fresh(const Campaign& campaign);
		void          Block(const Campaign& campaign, const std::string& name);
		void          StepClock(const Clock& clock);
		void          Settle(bool reconciled, const Clock& clock);  // the mode that fits the state
		std::uint32_t NewKey();

		std::atomic<std::uint32_t> started_{ 0 }, ended_{ 0 }, good_{ 0 };  // loads begun, ended either way, ended well
		std::atomic<bool>          force_{ false };                         // forceReconcile
		std::atomic<std::uint32_t> preciseFor_{ 0 };  // loads begun, plus 1, when the frame job called this world precise; 0 = amnesty
		Cells::Raw                 beforeLoad_ = {};  // the load worker only

		std::mutex            lock_;  // everything below
		Outside               out_;
		bool                  have_ = false;     // a state is there
		bool                  trusted_ = false;  // a new game, or this save's own file
		bool                  newer_ = false;    // of a blocked campaign
		Ids                   ids_;              // what the globals hold while in step
		State                 state_;
		std::uint32_t         stamp_ = 0;        // ended_ when the state was made
		std::uint32_t         goodSeen_ = 0;
		std::uint32_t         hour_ = 0;         // of the clock, as last seen; the state's tickHour follows it
		std::optional<float>  fileDays_;         // the loaded file's clock, until it was compared with the game's
		bool                  startClock_ = false;  // the state was made without a file: its hours start at the next clock
		bool                  loadedClock_ = false; // the first clock after a load
		std::string           options_;
		PlugTable             names_;            // the frame job's own copy of state_.plugins, for what reads it without the lock
		std::uint32_t         states_ = 0;       // reconciles so far; the frame job only
		std::vector<Campaign> blocked_;          // campaigns a newer DLL has written, for this session
		std::uint64_t         keys_ = 0;
	};
}
