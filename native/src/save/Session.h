#pragma once
#include "CampaignId.h"
#include "CoSave.h"
#include "Files.h"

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
// EndFailedLoad and LoadDone run on the load worker and touch only atomics and the five globals: while a load is open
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
		};

		// Before the seats are written: no campaign, no load, amnesty.
		void Start(const Outside& outside);

		// The load worker (seats LD2 and LD1). Every PreLoad gets exactly one of the two ends.
		void PreLoad();
		void EndFailedLoad();
		void LoadDone();

		// The saving thread (seat SV1), before the engine's own work.
		SaveReport PreSave(const Clock& clock);

		// The frame job, after its own test of LoadOpen. Steps 2 to 4 of 4.3: reconcile when something changed, the clock.
		void Frame(const Clock& clock);
		void SetOptions(std::string text);  // for section OPTS

		bool          LoadOpen() const { return started_.load(std::memory_order_acquire) != ended_.load(std::memory_order_acquire); }
		std::uint32_t LoadsStarted() const { return started_.load(std::memory_order_acquire); }  // the load stamp
		Mode          CurrentMode() const { return mode_.load(std::memory_order_acquire); }
		bool          InStep();
		State         Copy();  // tests

		Cells cells;

	private:
		bool          InStepLocked() const;
		void          Reconcile(const Ids& now, std::uint32_t ended, const Clock& clock);
		void          NewCampaign(bool fromLoad);
		void          Open(const Ids& ids);
		bool          TakeFile(const Ids& ids, const std::string& folder);
		void          TakeBase(const Ids& ids, const std::string& folder);
		void          Fresh(const Campaign& campaign);
		void          Block(const Campaign& campaign, const std::string& name);
		void          StepClock(const Clock& clock);
		void          Settle();  // the mode that fits the state
		std::uint32_t NewKey();

		std::atomic<std::uint32_t> started_{ 0 }, ended_{ 0 }, good_{ 0 };  // loads begun, ended either way, ended well
		std::atomic<bool>          force_{ false };                         // forceReconcile
		std::atomic<Mode>          mode_{ Mode::Amnesty };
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
		std::optional<float>  fileDays_;         // the loaded file's clock, until it was compared with the game's
		bool                  startClock_ = false;  // the state was made without a file: its hours start at the next clock
		bool                  loadedClock_ = false; // the first clock after a load
		std::string           options_;
		std::vector<Campaign> blocked_;          // campaigns a newer DLL has written, for this session
		std::uint64_t         keys_ = 0;
	};
}
