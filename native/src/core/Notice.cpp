#include "Notice.h"

#include "Log.h"

#include <atomic>

namespace ls::notice
{
	namespace
	{
		constexpr const char* kText[kFaultCount] = {
			"Living Starfield: it cannot see the game loading its data again, another change is in the way. See LivingStarfield.log",
			"Living Starfield: saving its own data is off, another change is in the way. See LivingStarfield.log",
			"Living Starfield: sites cannot be kept, another change is in the way. See LivingStarfield.log",
			"Living Starfield: quest sites cannot be kept, another change is in the way. See LivingStarfield.log",
			"Living Starfield: new sites are not observed, another change is in the way. See LivingStarfield.log",
			"Living Starfield: trips may take no game time, another change is in the way. See LivingStarfield.log",
			"Living Starfield: no direct trips to known sites, another change is in the way. See LivingStarfield.log",
			"Living Starfield: the number of sites on a world is the game's, another change is in the way. See LivingStarfield.log",
			"Living Starfield: only its settings work, SFSE had no room for more. See LivingStarfield.log",
			"Living Starfield: the data of this save was not found, it starts from older data. See LivingStarfield.log",
			"Living Starfield: its data for this save could not be written. See LivingStarfield.log",
			"Living Starfield: this save needs a newer version of the mod. See LivingStarfield.log",
			"Living Starfield: more sites are kept than its limit, none may go. See LivingStarfield.log",
			"Living Starfield: no trip to the site, another mod changed the game's travel code. See LivingStarfield.log",
			"Living Starfield: the trip failed halfway, load a save from before the trip. See LivingStarfield.log",
			"Living Starfield: no saving since a trip failed halfway. Load an older save or land elsewhere. See LivingStarfield.log",
		};
		constexpr std::uint32_t kLasting = (1u << kLastingFaults) - 1;
		constexpr std::uint32_t kEachTime = 1u << kFault_TripHalfway | 1u << kFault_TripHoldsSaves;

		std::atomic<std::uint32_t> g_raised{ 0 };
		// The frame job only.
		Route         g_route;
		bool          g_haveStamp = false;
		std::uint32_t g_stamp = 0;
		std::uint32_t g_sent = 0;  // since the load of g_stamp

		void Send(const char* text)
		{
			Event event;
			g_route.makeString(&event.text, text, true);
			void* const source = g_route.source();
			Carrier     carrier{ g_route.vtable, &event, source };
			g_route.send(source, &carrier);
			g_route.release(&event.second);
			g_route.release(&event.text);
		}
	}

	const char* Text(Fault fault) { return fault < kFaultCount ? kText[fault] : ""; }

	void Raise(Fault fault) { g_raised.fetch_or(1u << fault, std::memory_order_acq_rel); }

	void Reset()
	{
		g_raised = 0;
		g_route = Route{};
		g_haveStamp = false;
		g_sent = 0;
	}

	void SetRoute(const Route& route) { g_route = route; }
	bool CanTell() { return g_route.send != nullptr; }

	void Frame(std::uint32_t loadStamp)
	{
		if (!g_haveStamp || g_stamp != loadStamp) {
			g_haveStamp = true;
			g_stamp = loadStamp;
			g_sent = 0;
		}
		if ((g_raised.load(std::memory_order_acquire) & ~(g_sent & kLasting)) == 0 || (g_route.send && !*g_route.player)) {
			return;
		}
		const std::uint32_t raised = g_raised.fetch_and(kLasting, std::memory_order_acq_rel) & ~g_sent;
		g_sent |= raised & ~kEachTime;
		for (std::uint32_t i = 0; i < kFaultCount; ++i) {
			if (raised & (1u << i)) {
				log::Line("LS message%s: %s", g_route.send ? "" : " not sent, no route", kText[i]);
				if (g_route.send) {
					Send(kText[i]);
				}
			}
		}
	}

#ifdef LS_DEV_DENSITYTEST
	bool DevSend(const char* text)
	{
		if (!g_route.send || !*g_route.player) {
			return false;
		}
		Send(text);
		return true;
	}
#endif
}
