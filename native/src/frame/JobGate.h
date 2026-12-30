#pragma once
#include "DataEpoch.h"

#include <cstdint>

// Whether the frame job may run while no load is open (Docs/PLAN-STARTER.md 4.3): never while the game takes its data apart. No OS
// call and no engine call: the caller hands in what the engine says. The frame job only.
namespace ls
{
	class JobGate
	{
	public:
		enum class Step : std::uint8_t
		{
			Wait,           // nothing of the game may be touched in this run
			Run,
			RunAfterReset,  // the first run behind a reset: what was asked of the old data is asked again
			GiveUp,         // the game has loaded its data without our file
		};

		// Data load.
		void Start(std::uint32_t epoch)
		{
			epoch_ = epoch;
			resetSeen_ = reloaded_ = false;
		}

		// `running`: the engine's own answer (0x187FDD0): a posted reset has not ended. `request`: the reset's byte: also in an inline
		// reset (0x85, 0x86), where the first says no. That one runs on an executor worker; the main loop waits for it (0x189D9B0) and
		// may run small frames meanwhile (0x189DB2F), this job with them. The byte only holds back; whether the data was loaded again
		// the epoch says. `epoch`, `index`: DataEpoch.
		Step Next(bool running, std::uint8_t request, std::uint32_t epoch, std::uint8_t index)
		{
			if (running) {
				resetSeen_ = true;
				return Step::Wait;
			}
			if (request != 0 || (epoch & 1) != 0) {
				return Step::Wait;
			}
			reloaded_ = epoch != epoch_;
			const bool reset = resetSeen_ || reloaded_;
			resetSeen_ = false;
			epoch_ = epoch;
			if (index == DataEpoch::kNotActive) {
				return Step::GiveUp;
			}
			return reset ? Step::RunAfterReset : Step::Run;
		}
		bool Reloaded() const { return reloaded_; }  // the last RunAfterReset: the forms are new ones

	private:
		std::uint32_t epoch_ = 0;  // of the last run
		bool          resetSeen_ = false;
		bool          reloaded_ = false;
	};
}
