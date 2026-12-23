#pragma once
#include "CoSave.h"
#include "FormDisk.h"
#include "Landing.h"
#include "Records.h"

#include <atomic>
#include <cstdint>

// The trip straight to a site the player knows (Docs/PLAN-STARTER.md 6.6), standing or gone: the landing call at the entry's
// planet, longitude and latitude. The engine keeps its copy of a standing site; a gone one is built again on arrival. No OS call.
//
//   Ask      any thread (the map screen, the dev build's console command): a wish, one at a time
//   Frame    the frame job, the ledger's only writer: finds the entry and says whether it may be a target
//   OnDrain  seat T5, the engine main thread behind the pass's console drain and outside the frame job: asks the ship and lands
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
		Jumps,     // the ship is in a grav jump
		Docked,    // the ship is docked in space
		Busy,      // the game was busy for too long
		Refused,   // the game refused the landing
		Loaded,    // a load has begun meanwhile
		Off,       // the landing call is not installed in this session
	};
	const char* Text(TripSays says);

	TripSays MayTravel(const Site& site);  // Nothing, or why not

	class Traveler
	{
	public:
		using ChargeFn = void (*)(std::uint32_t thread);  // travel time: the player starts a trip (travel::OnMapTrip)

		void Start();  // no landing call yet: Ask is refused
		void Open(const save::FormEngine& forms, const travel::LandEngine& land, ChargeFn charge);  // data load, seat T5 is installed

		// Any thread. `stamp`: loads begun. False: there is no landing call, or a trip is under way; Says does not change then.
		bool     Ask(std::uint64_t identity, std::uint32_t stamp);
		TripSays Says() const { return says_.load(std::memory_order_acquire); }  // of the last trip asked for

		void Frame(const save::State& state, std::uint32_t stamp, std::uint64_t nowMs);
		bool Posted() const { return step_.load(std::memory_order_acquire) == Step::Posted; }
		void OnDrain(std::uint32_t stamp, std::uint32_t thread);

		static constexpr std::uint64_t kPatienceMs = 30000;

	private:
		enum class Step : std::uint8_t
		{
			Idle,
			Asking,  // Ask is writing
			Asked,   // the frame job's
			Posted,  // the drain's
		};
		void End(TripSays says, const char* why);

		save::FormEngine       forms_;
		travel::LandEngine     land_;
		ChargeFn               charge_ = nullptr;
		std::atomic<bool>      works_{ false };
		std::atomic<Step>      step_{ Step::Idle };
		std::atomic<TripSays>  says_{ TripSays::Nothing };
		std::uint64_t          identity_ = 0;
		std::uint32_t          stamp_ = 0;
		// The engine main thread only (the frame job and the drain).
		std::uint32_t planet_ = 0;  // form id
		double        longitude_ = 0, latitude_ = 0;
		std::uint64_t postedMs_ = 0;
		std::uint32_t tries_ = 0;
	};
}
