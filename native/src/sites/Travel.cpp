#include "Travel.h"

#include "Log.h"
#include "Notice.h"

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
		case TripSays::Rules: return "the game's travel rules";
		case TripSays::Busy: return "the game was busy for too long";
		case TripSays::Refused: return "the game refused the landing";
		case TripSays::Halfway: return "the game refused the landing halfway";
		case TripSays::Loaded: return "a load has begun";
		case TripSays::Off: return "no trips to sites in this session";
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
		halfway_.Reset();
	}

	void Traveler::Open(const save::FormEngine& forms, const travel::LandEngine& land, const travel::RuleEngine& rules, ChargeFn charge)
	{
		forms_ = forms;
		land_ = land;
		rules_ = rules;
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
		step_.store(Step::Asked);
		if (!works_.load()) {  // GiveUp came in between and may have seen no trip yet; one of the two sees the other's store
			Drop();
		}
		return true;
	}

	void Traveler::Drop()
	{
		for (Step waits : { Step::Asked, Step::Posted }) {
			if (step_.compare_exchange_strong(waits, Step::Running)) {
				return End(TripSays::Off, nullptr);
			}
		}
	}

	void Traveler::End(TripSays says, const char* why)
	{
		log::Line("LS travel site=%016llX %s: %s%s%s", static_cast<unsigned long long>(identity_), says == TripSays::Going ? "ok" : "refused", Text(says), why ? ", " : "", why ? why : "");
		{
			const std::lock_guard hold(textLock_);
			text_ = why ? why : "";
		}
		says_.store(says, std::memory_order_release);
		step_.store(Step::Idle, std::memory_order_release);
	}

	std::string Traveler::Why() const
	{
		const std::lock_guard hold(textLock_);
		return Says() == TripSays::Rules ? text_ : Text(Says());
	}

	void Traveler::Frame(const save::State& state, const save::PlugTable& plugins, std::uint32_t stamp, std::uint64_t nowMs)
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
		if (save::FromDisk(forms_, s.planet, plugins, planet_, form) != save::FormFault::Ok || !form || game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_Planet) {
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
		// From here to End the trip is the drain's alone: no frame job may give it up, whatever the engine runs inside its calls.
		Step posted = Step::Posted;
		if (!step_.compare_exchange_strong(posted, Step::Running, std::memory_order_acq_rel)) {
			return;
		}
		if (stamp != stamp_) {
			return End(TripSays::Loaded, nullptr);
		}
		const travel::LandState before = travel::ReadLandState(land_);
		if (travel::LandBusy(before) || !before.inWorld) {
			++tries_;
			step_.store(Step::Posted, std::memory_order_release);
			return;
		}
		std::uint32_t body = 0;
		if (const char* const why = travel::BodyOf(land_, planet_, body)) {
			return End(TripSays::NoPlace, why);
		}
		travel::Rules rules(rules_);
		switch (rules.Ask(body)) {
		case travel::RuleSays::Go: return Land(body, before, rules, thread);
		case travel::RuleSays::Changed: notice::Raise(notice::kFault_TripRules); [[fallthrough]];
		default: return End(TripSays::Rules, rules.Why().c_str());
		}
	}

	void Traveler::Land(std::uint32_t body, const travel::LandState& before, travel::Rules& rules, std::uint32_t thread)
	{
		rules.Leave();
		const std::uint32_t fuel = rules.Fuel();
		// Written before the call: after a hang or a crash inside it this line is the last one.
		log::Line("LS travel site=%016llX lands: body=%u from=%u %s=%u tries=%u tid=%u", static_cast<unsigned long long>(identity_), body, before.body, rules.InOrbit() ? "orbit fuel" : "fuel", fuel, tries_,
			thread);
		travel::LandOut out;
		travel::CallLand(land_, out, body, longitude_, latitude_);
		const travel::LandState after = travel::ReadLandState(land_);
		if (const char* const why = travel::LandRefused(land_, out, body, after)) {
			if (!travel::LandLeftHalfway(before, after)) {
				return End(TripSays::Refused, why);
			}
			using Saves = travel::Halfway::Saves;
			std::uint32_t at = 0;
			rules_.currentBody(&at);
			const Saves saves = halfway_.Begin(land_, after, at, notice::CanTell() && works_.load(std::memory_order_acquire));
			// The switch is the game's own, and a script can turn it as well: no promise that there is no save until the load.
			const char* const then = saves == Saves::Held ? "saves are off from now on, until a later trip arrives, another save is loaded or a script allows them" :
				saves == Saves::HeldBefore                ? "a script holds the saves already; one made after it allows them again is a bad one" :
															"a save made now is a bad one, and the game still makes them";
			log::Line("LS !!!! the landing was refused after the game had set body %u, place %.6f %.6f (before: %u, %.6f %.6f): the player is still where they were, load a save from before the trip; %s", after.body,
				after.place[0], after.place[1], before.body, before.place[0], before.place[1], then);
			Tell();
			return End(TripSays::Halfway, why);
		}
		// The star map pays first and then lands. We pay for a trip that is made: the game's own function takes the fuel, or takes
		// none when its rules or a mod say so.
		if (!rules.Pay() && fuel) {
			log::Line("LS travel site=%016llX nothing is paid: the star map does not pay either", static_cast<unsigned long long>(identity_));
		}
		rules.Report();
		halfway_.Landed();
		charge_(thread);  // a trip like the star map's (16.3): the watcher charges it when the player is at another body
		End(TripSays::Going, nullptr);
	}

	void Traveler::Tell() { notice::Raise(halfway_.Ours() ? notice::kFault_TripHoldsSaves : notice::kFault_TripHalfway); }

	void Traveler::Watch(const travel::World& world, std::uint64_t nowMs)
	{
		using News = travel::Halfway::News;
		switch (halfway_.Step(land_, rules_.currentBody, world, nowMs)) {
		case News::None: break;
		case News::Again: Tell(); break;
		case News::Lifted:
			log::Line("LS !!!! the landing refused halfway is not put right, but a script has allowed saves again: one made now is a bad one");
			notice::Raise(notice::kFault_TripHalfway);
			break;
		case News::Taken: log::Line("LS the landing refused halfway is not put right, and a script holds the saves now as well: they stay off until it allows them, and the player is told then"); break;
		case News::Righted: log::Line("LS the landing refused halfway is put right by a later trip%s", halfway_.Ours() ? ": the game saves again" : ""); break;
		case News::Loaded: log::Line("LS the landing refused halfway is over: another world is there"); break;
		}
	}

	void Traveler::GiveUp()
	{
		works_.store(false);
		Drop();
		if (halfway_.GiveUp(land_)) {
			log::Line("LS !!!! the landing refused halfway is not put right, but nobody would tell the player any more: the game saves again, and a save made now is a bad one");
		}
	}
}
