#include "Travel.h"

#include "Log.h"

#include <algorithm>
#include <cmath>

namespace ls::sites
{
	const char* Text(TripSays says)
	{
		switch (says) {
		case TripSays::Nothing: return "nothing asked";
		case TripSays::Waits: return "waits";
		case TripSays::Going: return "going";
		case TripSays::Unknown: return "no such site";
		case TripSays::NotKnown: return "neither discovered nor examined";
		case TripSays::NoPlace: return "its place is not known";
		case TripSays::Jumps: return "the ship is in a grav jump";
		case TripSays::Docked: return "the ship is docked";
		case TripSays::Busy: return "the game was busy for too long";
		case TripSays::Refused: return "the game refused the landing";
		case TripSays::Loaded: return "a load has begun";
		case TripSays::Off: return "the landing call is not installed";
		}
		return "";
	}

	TripSays MayTravel(const Site& site)
	{
		if (!(site.flags & kSite_Travel)) {
			return TripSays::NotKnown;
		}
		// The two numbers of a file go into the engine's trigonometry.
		constexpr double kTurn = 6.2831853071795865;
		const bool       place = !(site.flags & kSite_NoPosition) && site.planet.Any() && std::abs(site.longitude) <= kTurn && std::abs(site.latitude) <= kTurn;
		return place ? TripSays::Nothing : TripSays::NoPlace;
	}

	void Traveler::Start()
	{
		works_.store(false, std::memory_order_release);
		step_.store(Step::Idle, std::memory_order_release);
		says_.store(TripSays::Off, std::memory_order_release);
	}

	void Traveler::Open(const save::FormEngine& forms, const travel::LandEngine& land, ChargeFn charge)
	{
		forms_ = forms;
		land_ = land;
		charge_ = charge;
		says_.store(TripSays::Nothing, std::memory_order_release);
		works_.store(true, std::memory_order_release);
	}

	bool Traveler::Ask(std::uint64_t identity, std::uint32_t stamp)
	{
		Step idle = Step::Idle;
		if (!works_.load(std::memory_order_acquire) || !step_.compare_exchange_strong(idle, Step::Asking, std::memory_order_acq_rel)) {
			return false;
		}
		identity_ = identity;
		stamp_ = stamp;
		says_.store(TripSays::Waits, std::memory_order_release);
		step_.store(Step::Asked, std::memory_order_release);
		return true;
	}

	void Traveler::End(TripSays says, const char* why)
	{
		log::Line("LS travel site=%016llX %s: %s%s%s", static_cast<unsigned long long>(identity_), says == TripSays::Going ? "ok" : "refused", Text(says), why ? ", " : "", why ? why : "");
		says_.store(says, std::memory_order_release);
		step_.store(Step::Idle, std::memory_order_release);
	}

	void Traveler::Frame(const save::State& state, std::uint32_t stamp, std::uint64_t nowMs)
	{
		const Step step = step_.load(std::memory_order_acquire);
		if (step != Step::Asked && step != Step::Posted) {
			return;
		}
		if (stamp != stamp_) {
			return End(TripSays::Loaded, nullptr);  // it was asked for in another world
		}
		if (step == Step::Posted) {
			if (nowMs - postedMs_ > kPatienceMs) {
				End(TripSays::Busy, nullptr);
			}
			return;
		}
		const auto& entries = state.sites.entries;
		const auto  entry = std::find_if(entries.begin(), entries.end(), [&](const Entry& e) { return e.site.identity == identity_; });
		if (entry == entries.end()) {
			return End(TripSays::Unknown, nullptr);
		}
		const Site& s = entry->site;
		if (const TripSays says = MayTravel(s); says != TripSays::Nothing) {
			return End(says, nullptr);
		}
		void* form = nullptr;
		if (save::FromDisk(forms_, s.planet, state.plugins, planet_, form) != save::FormFault::Ok || !form || game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_Planet) {
			return End(TripSays::NoPlace, "its planet is not in this game");
		}
		longitude_ = s.longitude;
		latitude_ = s.latitude;
		postedMs_ = nowMs;
		tries_ = 0;
		log::Line("LS travel site=%016llX planet=%08X lon=%.6f lat=%.6f flags=%X", static_cast<unsigned long long>(identity_), planet_, longitude_, latitude_, unsigned{ s.flags });
		step_.store(Step::Posted, std::memory_order_release);
	}

	// Logs: it runs on the frame job's thread and never inside it.
	void Traveler::OnDrain(std::uint32_t stamp, std::uint32_t thread)
	{
		if (!Posted()) {
			return;
		}
		if (stamp != stamp_) {
			return End(TripSays::Loaded, nullptr);
		}
		const travel::LandState before = travel::ReadLandState(land_);
		if (travel::LandBusy(before) || !before.inWorld) {
			++tries_;
			return;
		}
		switch (travel::AskShip(land_)) {
		case travel::ShipSays::Jumps: return End(TripSays::Jumps, nullptr);
		case travel::ShipSays::Docked: return End(TripSays::Docked, nullptr);
		case travel::ShipSays::Nothing: break;
		}
		std::uint32_t body = 0;
		if (const char* const why = travel::BodyOf(land_, planet_, body)) {
			return End(TripSays::NoPlace, why);
		}
		// Written before the call: after a hang or a crash inside it this line is the last one.
		log::Line("LS travel site=%016llX lands: body=%u from=%u tries=%u tid=%u", static_cast<unsigned long long>(identity_), body, before.body, tries_, thread);
		travel::LandOut out;
		travel::CallLand(land_, out, body, longitude_, latitude_);
		if (const char* const why = travel::LandRefused(land_, out, body, travel::ReadLandState(land_))) {
			return End(TripSays::Refused, why);
		}
		charge_(thread);  // a trip like the star map's (16.3): the watcher charges it when the player is at another body
		End(TripSays::Going, nullptr);
	}
}
