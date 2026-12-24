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

	bool HoldSaves(const LandEngine& engine)
	{
		constexpr std::size_t  kPlayer_Switches = 0xF64;  // u8: bit 0 no saves (0x1846F6E, 0x20149D2)
		constexpr std::uint8_t kNoSaves = 0x1;
		void* const            player = engine.canHoldSaves ? Read<void*>(engine.player, 0) : nullptr;
		if (!player) {
			return false;
		}
		std::atomic_ref<std::uint8_t>(*(static_cast<std::uint8_t*>(player) + kPlayer_Switches)).fetch_or(kNoSaves);
		return true;
	}
}
