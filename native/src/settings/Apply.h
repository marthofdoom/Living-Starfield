#pragma once
#include "SettingLimits.h"

#include <cstdint>
#include <string>

// Applying the options (Docs/PLAN-DENSITY-CHANCES.md 4.2 to 4.4). The arithmetic (FightCounter) has no OS calls and runs
// in HostTest; Poll (Apply.cpp) is the engine side, main thread only.
namespace ls::apply
{
	// "Another writer keeps changing it": our stores to one target, counted in a sliding window; true once, when the
	// count reaches the limit inside the window.
	class FightCounter
	{
	public:
		bool Wrote(std::uint64_t ms)
		{
			if (count_ == 0 || ms - start_ > limits::kFightWindowMs) {
				start_ = ms;
				count_ = 0;
			}
			++count_;
			if (count_ >= limits::kFightRewrites && !logged_) {
				logged_ = true;
				return true;
			}
			return false;
		}
		std::uint32_t Count() const { return count_; }

	private:
		std::uint64_t start_ = 0;
		std::uint32_t count_ = 0;
		bool          logged_ = false;
	};

	enum class Reason : std::uint8_t
	{
		DataLoad,
		Load,
		Poll,
	};

	// Dev build only: the density test's step replaces the four settings and two spacings (the sliders are ignored).
	struct DensityOverride
	{
		std::uint32_t maxRequests, minRequests, maxPoints;
		float         perScan, spacingStandard, spacingPOI;
	};

	// Compares what the options ask for with what is in memory and writes the difference. Keeps no "last applied"
	// state. Returns true when every target that can be applied is in memory. `logFound`: dev build, one `LS found` line.
	bool Poll(Reason reason, std::uint64_t frame, std::uint64_t ms, bool armed, const DensityOverride* override_, bool logFound);

	// A load has run (LoadSeen::Loaded or GapLoad): the pair waits before its next store (rule 8, why=load).
	void OnLoaded(std::uint64_t frame, std::uint64_t ms);

	// The options in use since the last poll, one "<editor id>=<value>" line each: section OPTS of the per-save file. Frame job.
	std::string OptionsText();

	// Options found at the last poll (2 in stage D, 11 in stage R, 13 in stage A).
	std::uint32_t OptionsFound();
}
