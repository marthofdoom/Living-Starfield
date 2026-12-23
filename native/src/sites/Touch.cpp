#include "Ledger.h"

// The third touch: the player's cell lies inside a placed site (Docs/PLAN-STARTER.md 6.3), polled once a second.
namespace ls::sites
{
	void Ledger::PollVisit(Book& book)
	{
		void* const player = *engine_->player;
		const Place place = player ? PlaceOf(player) : Place{};
		if (place.what != Place::What::Site) {
			visited_ = 0;
			return;
		}
		if (place.instance == visited_ && book.hour == visitedHour_) {
			return;
		}
		bool known = false;
		{
			const std::lock_guard hold(book.lock);
			known = ByInstance(book, RefOf(book, place.instance)) != nullptr;
		}
		if (!known && !walked_) {
			walked_ = Walk(*engine_, records_);
		}
		const std::lock_guard hold(book.lock);
		visited_ = place.instance;
		visitedHour_ = book.hour;
		if (!IsPlaced(book, place.instance)) {
			return;  // a plugin's own worldspace, not one of the site manager's
		}
		Mark(book, *Enter(book, place.instance), kTouch_Visited, book.hour, true);
	}
}
