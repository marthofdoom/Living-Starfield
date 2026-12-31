#pragma once
#include "Game.h"
#include "Ring.h"
#include "State.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

// Site quotas and human presence in the game (Docs/PLAN-ALPHA.md 2): what is done at each data load, and around each call that makes
// a landing area (seat T1). No OS call; the engine is reached through the pointers of Engine only, so HostTest runs it on stand-ins.
//
//   who                                     calls
//   the main thread, once at start-up       Open
//   the reset's thread (R1, R2)             Drop, Load
//   the thread that makes a landing area    Run
//   the frame job                           GiveBack, Log, AfterReset, Rewrite
// Lines of Load and Run wait for the frame job: the log is written by one thread.
namespace ls::presence
{
	// A node (branch or leaf) and its quota component, read in Starfield.exe 1.16.244.0 (core/PresenceRows.cpp)
	inline constexpr std::size_t   kNode_ChildCount = 0x70, kNode_Children = 0x78;  // u32; one form* each
	inline constexpr std::size_t   kNode_Limits = 0x90;                             // u32 (NAM1): 2 = the node's own quota is asked for
	inline constexpr std::uint32_t kLimits_Own = 2;
	inline constexpr std::size_t   kQuota_Value = 0x54;  // u32
	inline constexpr std::size_t   kSlot_AddChild = 0x318, kSlot_TakeChild = 0x328, kSlot_ReadQuota = 0x360;
	inline constexpr std::uint8_t  kType_Branch = 0xBD, kType_Leaf = 0xBE;  // PCBN, PCCN
	inline constexpr std::uint32_t kMostChildren = 1000;

	using ReadQuotaFn = void* (*)(void* node, void** pair);                 // slot +0x360: pair[0] the component or null, pair[1] its owner
	using AddChildFn = void (*)(void* branch, void* child, std::int32_t at);  // slot +0x318; -1 = behind its sibling
	using TakeChildFn = bool (*)(void* branch, void* child, void* none);    // slot +0x328: false = it is no child of it
	using BlockFn = std::uintptr_t (*)(std::uintptr_t manager, std::uintptr_t request);

	struct Engine
	{
		std::uintptr_t           base = 0;  // of the exe, for the vtables
		game::LookupFormFn       lookupForm = nullptr;
		ReadQuotaFn              read = nullptr;
		game::ReleaseComponentFn release = nullptr;
		AddChildFn               add = nullptr;   // called only where the node's own slot holds it
		TakeChildFn              take = nullptr;  // the same
		void* const*             planetState = nullptr;
		std::uint64_t (*ms)() = nullptr;
		bool (*onMain)() = nullptr;
	};

	class Blocks
	{
	public:
		explicit Blocks(const DataEpoch& data) : state(data) { events_.Reset(); }

		// Start-up, when seat T1 is written: the first data load. `world`: the check rows of the world state fit; without it nothing is
		// ever published, so every quota stays as loaded and the settlers stay where the game has them.
		void Open(const Engine& engine, std::uint8_t index, bool world);
		// DataEpoch::DropFn and LoadFn.
		void Drop() { state.Drop(); }
		void Load(std::uint8_t index);

		std::uintptr_t Run(BlockFn original, std::uintptr_t manager, std::uintptr_t request);

		// The world state has found no system in this data load (State::NoWorld): the settler leaves go back into the game's branch.
		void GiveBack();
		void Log();
		// A game reset has ended that did not load the data again: are the edits still there?
		void AfterReset(std::uint8_t index);
		// The conditions, once after AfterReset: in the first frame in which no landing area is being made.
		void Rewrite(std::uint8_t index);

		State state;

	private:
		struct Event  // a call; no pointer
		{
			Decision      decision;  // decision.store is not used
			std::uint32_t body = 0, load = 0, writes = 0, back = 0;
			bool          overlap = false;
		};
		struct Records  // the game's and ours, for the time of one function only
		{
			void* noHumans = nullptr;
			void* closed = nullptr;  // our form, checked
			void* tests[std::size(kSystemTests)] = {};
		};
		struct Children
		{
			std::uint32_t count = 0;
			void**        list = nullptr;
			bool          Has(const void* child) const;
		};

		void  Say(const char* format, ...);
		void* Form(std::uint32_t id) const;
		void* Of(std::uint32_t form, bool ours, std::uint8_t index) const { return Form(ours ? std::uint32_t{ index } << 24 | form : form); }
		bool  IsNode(const void* form) const;
		bool  IsForm(const void* form) const;
		void* Gate(std::uint32_t form, std::uint8_t index) const;
		void  Find(Records& records, std::uint8_t index, bool say);
		void  EditSystems(const Records& records);
		const void* Clear(std::uint8_t index, bool say);  // our form of the ground clear of temples, checked; else null
		void  EditClear(std::uint8_t index);              // the game's branch for ordinary sites asks for it
		void  SayWait();
		bool  ChildrenOf(const void* node, Children& children) const;
		bool  HoldsSlot(const void* node, std::size_t slot, const void* function) const;
		// Our branch under its parent and its leaves under it; what is missing is added. True: all there.
		bool        Link(const SiteBranch& branch, void* node, std::uint8_t index, const char* name);
		const char* Refused(const void* node, const void* gate, const Records& records) const;
		bool        TakeSettlers(std::uint32_t& taken);  // the game's 26 out of its human branch; true: the count is right

		Engine            engine_;
		bool              on_ = false, world_ = false;
		// Of this data load: all were taken out as expected; which of kSettlerLeaves we took, a bit each.
		std::atomic<bool>          settlersOut_{ false };
		std::atomic<std::uint32_t> taken_{ 0 };
		std::atomic<bool>          rewrite_{ false };  // a reset without a data load has ended, Rewrite has not got through yet

		std::mutex               linesMutex_;
		std::vector<std::string> lines_;

		Ring<Event, 64> events_;
		// the frame job
		std::uint64_t dropped_ = 0, scaled_ = 0;
		std::uint32_t scaledLoad_ = 0, stale_ = 0;
		bool          waits_ = false;     // Rewrite has been put off
		std::uint64_t waitSaid_ = 0;      // when it was said last
	};

	// ------------------------------------------------------------------ in the DLL
	// Null, or why the nodes' vtable is not as the rows of core/PresenceRows.cpp have it.
	const char* SlotsAt(std::uintptr_t base);
	// Main thread, after seats::Install, only if seat T1 is written.
	void Open(std::uintptr_t base, game::LookupFormFn lookupForm, std::uint8_t index, bool world, std::uint64_t (*ms)(), bool (*onMain)());
	void Drop();                    // DataEpoch::DropFn
	void Load(std::uint8_t index);  // DataEpoch::LoadFn
	std::uintptr_t OnBlock(BlockFn original, std::uintptr_t manager, std::uintptr_t request);  // seat T1
	void   GiveBack();                 // the frame job
	void   Log();                      // the frame job
	void   AfterReset();               // the frame job
	void   Rewrite();                  // the frame job, each run
	State& World();
#ifdef LS_DEV_DENSITYTEST
	// SFSEPlugin_Load, from the test ini: false = no temple rule; `keyword` = the form id of the keyword that stands in our form in the
	// place of the temples', 0 = none. In memory only.
	void DevTemple(bool rule, std::uint32_t keyword);
#endif
}
