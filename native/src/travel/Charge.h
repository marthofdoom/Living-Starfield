#pragma once
#include "Tunables.h"

#include <cmath>
#include <cstdint>

// What a trip costs, and which one does (Docs/PLAN-STARTER.md 16.2), in game hours. No OS call and no engine call: HostTest runs all of it.
namespace ls::travel
{
	// Which arrivals at another body cost time. This line is the whole switch between the two rules (16.2, marth 2026-12-23).
	enum class Charged
	{
		StarMapOnly,  // only a trip the player started: from the star map, the scanner, the console or the cockpit
		EveryMove,    // a quest's or a script's move too; loads, new games and a New Game Plus start are no moves (Watcher)
	};
	inline constexpr Charged kCharged = Charged::EveryMove;

	// The engine's answer for a distance it does not know is the largest double, before any unit factor. So the raw answer is
	// tested, before it is multiplied by anything.
	inline constexpr double kNoDistance = 1e15;
	inline bool Known(double raw) { return raw >= 0 && raw <= kNoDistance; }

	inline constexpr std::uint32_t kLightYears = 2, kThousandKm = 1;  // units of 0x911190 between stars, inside a system
	inline constexpr double        kMetresPerUnit = 1e6;              // of kThousandKm
	inline constexpr double        kMaxTravelHours = 1000;            // a guard: more is never charged

	inline double JumpHours(double lightYears) { return lightYears * spine::kTunables[spine::kTune_JumpHoursPerLightYear].def; }

	// The rule of the engine's own flight in game hours, whatever time scale is in force where the player stands.
	// `metresPerSecond`: fSpaceshipFarTravelTimePassedScale; `spaceScale`: fCalendarTimeScaleSpace, both as they are now.
	inline double FlightHours(double metres, float metresPerSecond, float spaceScale)
	{
		const double speed = std::isfinite(metresPerSecond) && metresPerSecond >= 1e6f ? metresPerSecond : 3e8;
		const double scale = spaceScale >= 0.1f && spaceScale <= 100 ? spaceScale : 5.0;
		return metres / speed * scale / 3600;
	}

	inline bool Chargeable(double hours) { return hours > 0 && hours <= kMaxTravelHours; }

	// The calendar takes real seconds and multiplies them by TimeScale. 0: no call may be made.
	inline float RealSeconds(double hours, float timeScale)
	{
		const double seconds = Chargeable(hours) && timeScale > 0 ? hours * 3600 / timeScale : 0;
		return seconds < 1e9 ? static_cast<float>(seconds) : 0.0f;
	}

	// The route of a jump as the engine holds it: count [0x5F3A050], entries [0x5F3A058].
	struct Entry
	{
		std::uint32_t star = 0;
		std::uint32_t body = 0;  // may be 0 or a cell: never used for a distance
	};
	static_assert(sizeof(Entry) == 8);
	inline constexpr std::uint32_t kMostLegs = 16;
	struct Route
	{
		std::uint32_t count = 0;
		Entry         entries[kMostLegs];
	};

	inline bool Usable(const Route& route, std::uint32_t newStar)
	{
		if (route.count == 0 || route.count > kMostLegs || route.entries[route.count - 1].star != newStar) {
			return false;
		}
		for (std::uint32_t i = 0; i < route.count; ++i) {
			if (route.entries[i].star == 0) {
				return false;
			}
		}
		return true;
	}

	// Light-years over the legs of a usable route, from star to star; false: one leg is not known.
	template <class Distance>
	bool SumOfLegs(const Route& route, std::uint32_t oldStar, Distance&& distance, double& lightYears)
	{
		double        sum = 0;
		std::uint32_t from = oldStar;
		for (std::uint32_t i = 0; i < route.count; ++i) {
			const double leg = distance(from, route.entries[i].star, kLightYears);
			if (!Known(leg)) {
				return false;
			}
			sum += leg;
			from = route.entries[i].star;
		}
		lightYears = sum;
		return true;
	}
}
