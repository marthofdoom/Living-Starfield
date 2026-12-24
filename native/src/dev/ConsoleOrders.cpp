// Dev build only (LS_DEV_DENSITYTEST): three console commands for W7 (Docs/PLAN-STARTER.md 6.6), answered in the log. The game
// itself does not know them and says so.
//   ls map                the sites of the map's view, one line each, with the number for the next one
//   ls travel <number>    a trip to that site, as the map screen will ask for it
//   ls travel             how the last trip went
#include "ConsolePeek.h"
#include "DevInternal.h"
#include "LandSeats.h"
#include "Log.h"
#include "SiteSeats.h"

#include <cstddef>
#include <memory>

namespace ls::dev
{
	const void* g_consoleQueue = nullptr;

	namespace
	{
		std::uint64_t                         g_seen = 0;
		bool                                  g_wanted = false;
		std::shared_ptr<const sites::MapView> g_before;  // the view that was there when `ls map` came

		void Take(const char* statement)
		{
			std::uint64_t identity = 0;
			switch (ReadOrder(statement, identity)) {
			case Order::None:
				break;
			case Order::Travel:
				if (!travel::TravelToSite(identity)) {
					log::Line("LS dev ls travel: not taken, %s", sites::Text(travel::LastTrip()));
				}
				break;
			case Order::Status:
				log::Line("LS dev ls travel: %s, %s", sites::Text(travel::LastTrip()), travel::LastTripWhy().c_str());
				break;
			case Order::Map:
				g_before = sites::Map().Latest();
				g_wanted = true;
				sites::Map().Want();
				break;
			case Order::Wrong:
				log::Line("LS dev ls: \"map\", \"travel <number of a site>\" or \"travel\"");
				break;
			}
		}
	}

	void OrdersBeforeDrain()
	{
		if (g_consoleQueue) {
			PeekConsole(g_consoleQueue, g_seen, &Take);
		}
	}

	void OrdersAfterDrain()
	{
		if (!g_wanted) {
			return;
		}
		const std::shared_ptr<const sites::MapView> view = sites::Map().Latest();
		if (!view || view == g_before) {
			return;
		}
		g_wanted = false;
		g_before.reset();
		log::Line("LS dev map: hour=%u sites=%zu bodies=%zu systems=%zu", view->Hour(), view->Sites().size(), view->Bodies().size(), view->Systems().size());
		constexpr std::size_t kMost = 200;
		std::size_t           n = 0;
		for (const sites::MapSite& s : view->Sites()) {
			if (!s.Known()) {
				continue;
			}
			if (++n > kMost) {
				log::Line("LS dev map: ... and more");
				break;
			}
			log::Line("LS dev map: ls travel %016llX planet=%08X place=%.6f,%.6f %s flags=%03X marker=%08X type=%u holder=%u condition=%u visited=%u trip: %s", static_cast<unsigned long long>(s.identity),
				s.planet, s.longitude, s.latitude, s.Standing() ? "stands" : "gone", s.flags, s.marker, s.markerType, s.holder, s.condition, s.lastVisitHour,
				s.trip == sites::TripSays::Nothing ? "yes" : sites::Text(s.trip));
		}
	}

	void OrdersForget()
	{
		g_consoleQueue = nullptr;
		g_wanted = false;
		g_before.reset();
	}
}
