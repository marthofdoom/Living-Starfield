#include "Landing.h"

#include <atomic>

namespace ls::travel
{
	namespace
	{
		template <class T>
		T Read(const void* base, std::size_t offset)
		{
			return *reinterpret_cast<const volatile T*>(static_cast<const std::uint8_t*>(base) + offset);
		}
	}

	LandState ReadLandState(const LandEngine& engine)
	{
		LandState         s;
		const void* const player = engine.player ? Read<void*>(engine.player, 0) : nullptr;
		const void* const state = engine.planetState ? Read<void*>(engine.planetState, 0) : nullptr;
		if (!player || !state) {
			return s;
		}
		s.have = true;
		s.inWorld = Read<void*>(player, game::kRef_Cell) != nullptr;
		s.travelPending = Read<std::uint8_t>(player, game::kPlayer_TravelPending) != 0;
		s.body = Read<std::uint32_t>(state, game::kPlanetState_Body);
		s.lockOwner = Read<std::uint32_t>(state, game::kPlanetState_LockOwner);
		s.lockWord = Read<std::uint32_t>(state, game::kPlanetState_LockWord);
		s.place[0] = Read<double>(state, game::kPlanetState_Place);
		s.place[1] = Read<double>(state, game::kPlanetState_Place + 8);
		return s;
	}

	const char* BodyOf(const LandEngine& engine, std::uint32_t planetForm, std::uint32_t& body)
	{
		body = 0;
		void* const form = engine.lookupForm(planetForm);
		if (!form || Read<std::uint8_t>(form, game::kForm_Type) != game::kType_Planet) {
			return "bad form";
		}
		body = Read<std::uint32_t>(form, game::kPlanet_Body);
		if (body == 0) {
			return "no body";
		}
		return engine.planetOf(body) == form ? nullptr : "body mismatch";
	}

	void CallLand(const LandEngine& engine, LandOut& out, std::uint32_t body, double longitude, double latitude)
	{
		const double coords[2] = { longitude, latitude };
		out = LandOut{};
		out.cell = *engine.nullCell;  // a path that leaves it untouched reads as failure
		engine.land(&out, body, coords, 0, false, 0);
	}

	const char* LandRefused(const LandEngine& engine, const LandOut& out, std::uint32_t body, const LandState& after)
	{
		if (out.cell == *engine.nullCell) {
			return "no cell";  // the game refused the landing
		}
		if (!after.travelPending) {
			return "no travel request";  // the cell did not resolve, or a home ship and no marker
		}
		return after.body != body ? "body not set" : nullptr;
	}

	namespace
	{
		constexpr std::size_t  kPlayer_Switches = 0xF64;  // u8, one bit for each argument of SetInChargen (0x20149C0)
		constexpr std::uint8_t kNoSaves = 0x1;            // read by 0x1846F6E
		constexpr std::uint8_t kOtherSwitches = 0x6;

		std::atomic_ref<std::uint8_t> Switches(void* player) { return std::atomic_ref<std::uint8_t>(static_cast<std::uint8_t*>(player)[kPlayer_Switches]); }
	}

	Halfway::Saves Halfway::Begin(const LandEngine& engine, const LandState& after, std::uint32_t at, bool tells)
	{
		ours_ &= open_;
		open_ = true;
		bad_ = last_ = { after.body, { after.place[0], after.place[1] } };
		apart_ = at != 0 && at != after.body;
		lastAt_ = at;
		landed_ = trip_ = look_ = timed_ = theirs_ = false;
		void* const player = engine.canHoldSaves && tells ? Read<void*>(engine.player, 0) : nullptr;
		if (!player) {
			return ours_ ? Saves::Held : Saves::GoOn;
		}
		const std::uint8_t before = Switches(player).fetch_or(kNoSaves);
		if ((before & kNoSaves) == 0) {
			ours_ = true;
			others_ = before & kOtherSwitches;
		}
		theirs_ = !ours_;
		return ours_ ? Saves::Held : Saves::HeldBefore;
	}

	Halfway::News Halfway::Step(const LandEngine& engine, game::CurrentBodyFn body, const World& world, std::uint64_t nowMs)
	{
		if (world != world_) {
			world_ = world;
			look_ = true;
		}
		if (!open_) {
			look_ = false;
			return News::None;
		}
		if (!timed_) {
			timed_ = true;
			toldMs_ = nowMs;
		}
		const LandState s = ReadLandState(engine);
		if (!s.have || !s.inWorld) {
			return News::None;  // no world to say anything of; the main menu
		}
		std::uint32_t at = 0;
		body(&at);
		// A load that failed leaves the old world, and with it all of this. In any other the byte is the save's or a new game's.
		if (look_) {
			look_ = false;
			if (!last_.Is(s) || at != lastAt_) {
				open_ = ours_ = false;
				return News::Loaded;
			}
		}
		last_ = { s.body, { s.place[0], s.place[1] } };
		lastAt_ = at;
		const auto switches = Switches(Read<void*>(engine.player, 0));
		if (ours_) {
			const std::uint8_t now = switches.load();
			if ((now & kNoSaves) == 0) {
				ours_ = false;
				return News::Lifted;
			}
			if ((now & kOtherSwitches) != others_) {
				ours_ = false;
				theirs_ = true;
				return News::Taken;
			}
		}
		if (s.travelPending) {
			trip_ = true;
		} else if (at != 0 && at == s.body) {
			// Two bodies at first: one of the two has moved since. On one body only the place was wrong: a landing of ours has set it
			// again, or a trip of the game's has.
			if (apart_ || landed_ || (trip_ && !bad_.Is(s))) {
				if (ours_) {
					switches.fetch_and(static_cast<std::uint8_t>(~kNoSaves));
				}
				open_ = false;
				return News::Righted;  // Ours() still tells whose bit it was
			}
		}
		// A script's hold ends as ours may: from here on the game writes saves that name two places. A bit it sets only now is its own.
		if (!ours_ && engine.canHoldSaves) {
			const bool before = theirs_;
			theirs_ = (switches.load() & kNoSaves) != 0;
			if (before && !theirs_) {
				return News::Lifted;
			}
		}
		if (nowMs - toldMs_ >= kAgainMs) {
			toldMs_ = nowMs;
			return News::Again;
		}
		return News::None;
	}

	bool Halfway::GiveUp(const LandEngine& engine)
	{
		void* const player = open_ && ours_ ? Read<void*>(engine.player, 0) : nullptr;
		const bool  held = player && (Switches(player).load() & (kNoSaves | kOtherSwitches)) == (kNoSaves | others_);
		if (held) {
			Switches(player).fetch_and(static_cast<std::uint8_t>(~kNoSaves));
		}
		open_ = ours_ = false;
		return held;
	}
}
