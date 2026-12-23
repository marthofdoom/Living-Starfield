#pragma once
#include <cstddef>
#include <cstdint>

namespace ls::save
{
	// A form on disk (Docs/PLAN-STARTER.md 3.3): an index into PLUG and the id inside that plugin. FormDisk.h turns it into
	// a form and back.
	struct FormRef
	{
		static constexpr std::uint16_t kNone = 0xFFFF;
		static constexpr std::uint16_t kRunTime = 0xFFFE;  // `local` is a whole run-time id (0xFF......), valid for this save only
		static constexpr std::size_t   kSize = 6;

		std::uint16_t plugin = kNone;
		std::uint32_t local = 0;
		bool          operator==(const FormRef&) const = default;
		bool          Any() const { return plugin != kNone; }
	};
}
