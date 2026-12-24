#pragma once
#include "CoSave.h"
#include "FormDisk.h"
#include "Landing.h"
#include "Records.h"
#include "Rules.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

// The trip straight to a site the player knows (Docs/PLAN-STARTER.md 6.6), standing or gone: the landing call at the entry's
// planet, longitude and latitude. The engine keeps its copy of a standing site; a gone one is built again on arrival. Whether it may
// be made now, over what range and for how much fuel is the game's to say (travel/Rules.h): a trip that is refused costs nothing.
// No OS call.
//
//   Ask      any thread (the map screen, the dev build's console command): a wish, one at a time
//   Frame    the frame job, the ledger's only writer: finds the entry and says whether it may be a target
//   OnDrain  seat T5, the engine main thread behind the pass's console drain and outside the frame job: asks the rules, lands, pays
namespace ls::sites
{
	enum class TripSays : std::uint8_t
	{
		Nothing,   // none was asked for; of a site: it may be travelled to
		Waits,     // for the frame job or for the game
		Going,     // the game has asked for the travel
		Unknown,   // no such entry
		NotKnown,  // neither discovered nor examined
		NoPlace,   // no position, or a planet that is not in this game: a fixed place has a marker and no position
		Rules,     // the game's fast-travel rules say no: Why tells which
		Busy,      // the game was busy for too long
		Refused,   // the game refused the landing
		Halfway,   // it refused after it had moved the planet: a fault, with a notice
		Loaded,    // a load has begun meanwhile
		Off,       // no trips in this session: the landing call is not installed, or the frame job has failed
	};
	const char* Text(TripSays says);

	TripSays MayTravel(const Site& site);  // Nothing, or why not

	class Traveler
	{
	public:
		using ChargeFn = void (*)(std::uint32_t thread);  // travel time: the player starts a trip (travel::OnMapTrip)

		void Start();  // no landing call yet: Ask is refused
		void Open(const save::FormEngine& forms, const travel::LandEngine& land, const travel::RuleEngine& rules, ChargeFn charge);  // data load, seat T5 is installed

		// Any thread. `stamp`: loads begun. False: there is no landing call, or a trip is under way; Says does not change then.
		bool     Ask(std::uint64_t identity, std::uint32_t stamp);
		TripSays Says() const { return says_.load(std::memory_order_acquire); }  // of the last trip asked for
		// For the player: why it is refused, in the game's words where it gives some. Any thread; it holds a mutex for the copy only.
		std::string Why() const;

		// `plugins`: a table no other thread adds to; not the state's, which a save may change at any time.
		void Frame(const save::State& state, const save::PlugTable& plugins, std::uint32_t stamp, std::uint64_t nowMs);
		bool Posted() const { return step_.load(std::memory_order_acquire) == Step::Posted; }
		void OnDrain(std::uint32_t stamp, std::uint32_t thread);

		// The frame job, every frame, a trip under way or not: what a landing refused halfway has left behind (travel::Halfway).
		void Watch(const travel::World& world, std::uint64_t nowMs);
		void OtherWorld() { halfway_.OtherWorld(); }  // a game reset has ended
		// The frame job has failed and will not run again: no trip is taken any more, and one that waits ends. Seat T5 stays, and it
		// would run a posted one with nobody to end it, or to tell of a landing refused halfway.
		void GiveUp();

		static constexpr std::uint64_t kPatienceMs = 30000;

	private:
		enum class Step : std::uint8_t
		{
			Idle,
			Asking,  // Ask is writing
			Asked,   // the frame job's
			Posted,  // the drain's
			Running,  // the drain is at it
		};
		void End(TripSays says, const char* why);
		void Drop();  // ends a trip that nobody will run
		void Tell();  // the player: what the refusal has left
		void Land(std::uint32_t body, const travel::LandState& before, travel::Rules& rules, std::uint32_t thread);

		save::FormEngine       forms_;
		travel::LandEngine     land_;
		travel::RuleEngine     rules_;
		ChargeFn               charge_ = nullptr;
		std::atomic<bool>      works_{ false };
		std::atomic<Step>      step_{ Step::Idle };
		std::atomic<TripSays>  says_{ TripSays::Nothing };
		mutable std::mutex     textLock_;
		std::string            text_;  // for TripSays::Rules, written before it
		std::uint64_t          identity_ = 0;
		std::uint32_t          stamp_ = 0;
		// The engine main thread only (the frame job and the drain).
		std::uint32_t planet_ = 0;  // form id
		double        longitude_ = 0, latitude_ = 0;
		std::uint64_t postedMs_ = 0;
		std::uint32_t tries_ = 0;
		travel::Halfway halfway_;
	};
}
