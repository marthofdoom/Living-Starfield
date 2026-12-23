#pragma once
#include "Tunables.h"

#include <cmath>
#include <cstdint>

// Hours (Docs/PLAN-STARTER.md 7.4, 6.2; Docs/PRESENCE-TIMESCALE.md 3): one universal clock for every place, on the ground, in
// orbit and in empty space alike. A local day exists only as a length in universal hours. No OS call, no engine call.
namespace ls::spine
{
	inline constexpr float kLongestDay = 72, kDayWithoutSpin = 24;

	// The engine's answer (24 / turns, signed; 0 without an orbit record; infinite for a body that always shows one face) as
	// the length of a day in universal hours. Without a spin the engine's own wait counts 24 (0x839AEC to 0x839B0E).
	inline float DayHours(float answer)
	{
		const float hours = std::fabs(answer);
		return std::isfinite(hours) && hours > 0 ? std::fmin(hours, kLongestDay) : kDayWithoutSpin;
	}

	// The hour from which a site shows its new holder: one local day after the change, at most 72 hours.
	inline std::uint32_t CleanupDue(std::uint32_t holderSince, float dayHours)
	{
		const float wait = std::fmin(dayHours * kTunables[kTune_CleanupDays].def, kTunables[kTune_CleanupCap].def);
		return holderSince + static_cast<std::uint32_t>(std::ceil(wait - 0.01f));  // 24 / 0.96f is a little above 25
	}
}
