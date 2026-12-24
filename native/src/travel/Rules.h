#pragma once
#include "AddressLibrary.h"
#include "Checks.h"
#include "Game.h"
#include "GroupRows.h"

#include <cstddef>
#include <cstdint>
#include <string>

// The game's own fast-travel rules, for a trip to a site (Docs/PLAN-STARTER.md 6.6): is travel allowed now, is the body open, the
// course, its range and fuel. The engine's functions decide, in the star map's order, so every setting, perk, actor value and
// difficulty another mod changes counts for our trips as it does for the star map's. No OS call and no log line.
//
// Changed code follows the policy "log and follow" (Docs/PLAN-STARTER.md 10.1): FollowRules reads the star map's calls and the first
// bytes of every function at data load and before each trip, and says what they mean:
//   a call that leads to other code       our call goes there too
//   a call that is replaced by nothing    the step is left out, as in the star map
//   a function that begins with a jump    it is called as it is: the star map's call goes the same way
//   a function that returns at once       the same
//   anything else                         no trips, with the address and both byte strings in the log
//
// The same for the functions that run inside them and carry a rule of the trip (the count of the fuel, the range, the locks). A change in
// the middle of such a function reaches our trips by itself, unseen; the one that counts the fuel and the range of each jump is looked
// at whole, for a line in the log only.
//
// A landing from the orbit is asked for at four places (three of the surface map, one of the HUD). All four must lead to the same
// code in the end: that is what our landing asks then. When they differ, no one answer is the game's, and there are no trips.
//
// The five functions of the star map and the surface map that run the player's own trip are looked at whole. We call none of them, so
// a change in the middle of one (a jump over the fuel, a limit that is another) cannot reach our trips, and nothing in the bytes says
// what it does. To log it and go on would hold our trips to limits the player's own trips no longer have, or let them skip ones a mod
// has added; so it refuses, with a line and the message, until the code is the game's again.
//
// What is followed is called with the game's own arguments, but not from the star map: a hook of a call site that takes the star
// map from a register of the caller (r14 there), or finds it 0x1258 before the course, gets another value from us and may crash
// where vanilla would not. Nothing in the changed bytes shows that, so the log names whose code it is before it runs.
namespace ls::travel
{
	using AllowedFn = bool (*)(std::uint32_t body, bool notDocked, bool surface, void* text);  // 0x17E73D0: false leaves the reason in `text`
	using OpenFn = bool (*)(std::uint32_t body, bool surface);              // 0x17E72D0
	using ControlFn = bool (*)(void* controls, std::uint32_t mask);         // 0x22F72E0, 0x22F7380
	using CourseFn = void* (*)(void* course);                               // 0x2104ED0; 0x1560110 and 0x21058F0, whose result is not used
	using CourseAddFn = std::uint32_t (*)(void* course, std::uint32_t body);  // 0x2104FF0
	using CourseCopyFn = void* (*)(void* to, const void* from);             // 0x2104D10: the legs, and counts again
	using ShipFn = void (*)(void* ship);                                    // 0x2138E90
	using PayFn = void (*)(void* ship, const void* cost);                   // 0x210ED60
	using HomeShipFn = void (*)(bool keepOwner);                            // 0x17E06A0
	using FormOfBodyFn = void* (*)(std::uint32_t body);                     // 0x911600
	using GravJumpEventFn = void (*)(std::uint32_t step, void* ship, void* to);  // 0x215F4D0
	using EventSourceFn = void* (*)();                                      // 0x2160430
	using SendEventFn = void (*)(void* source, void* carrier);              // 0x22C9300
	using PayingShipFn = void** (*)(void** out);                            // 0x17E0490: a counted reference
	using RefOfHandleFn = void** (*)(void** out, const std::uint32_t* handle);  // 0x2BAD20: a counted reference
	using ReleaseFn = void (*)(void* reference);                            // 0x384600; and 0x22C7560 for a string's text
	using IncursionFn = bool (*)(std::uint32_t body);                       // 0x17E3E90
	using ShipPartFn = void* (*)(void* ship, void* actorValue);             // 0x215A6E0
	using PowerFn = std::int32_t (*)(void* part);                           // 0x21507A0

	// What the changed bytes mean. An address 0: the star map does not make this call any more.
	struct Steps
	{
		enum class Answer : std::uint8_t
		{
			Asked,   // of 0x17E73D0
			Always,  // the branch goes on whatever it says
			Never,
		};
		bool           ok = false;  // else no trips
		std::uint32_t  changed = 0;  // places that are not vanilla and that are followed
		std::uintptr_t allowed = 0, add = 0, cost = 0, pay = 0;
		std::uintptr_t orbit = 0;  // what the surface map and the HUD ask for a landing from the orbit; never 0 when `ok`
		Answer         answer = Answer::Asked;
	};
	struct CodeLook
	{
		bool (*isCode)(std::uintptr_t address) = nullptr;  // may the game run there?
		bool (*moduleOf)(std::uintptr_t address, char* name, std::size_t size) = nullptr;  // whose code it is; false: no module's
		bool (*ours)(std::uintptr_t address) = nullptr;  // is it this plugin's? Our seat TT5 lies in one of the five functions
	};
	// One line for each place that is not vanilla; one that leads to other code names the module it ends in.
	Steps FollowRules(const ImageView& image, const CodeLook& look, LineSink out);
	// Data load, with the address library: every id leads where the rows say.
	bool RulesInPlace(const AddressLibrary& library, const ImageView& image, LineSink out);

	struct RuleEngine
	{
		Steps (*follow)() = nullptr;
		OpenFn               open = nullptr;
		ControlFn            orbitControl = nullptr, travelControl = nullptr;
		CourseFn             makeCourse = nullptr, endCourse = nullptr, costCourse = nullptr;
		CourseAddFn          addBody = nullptr;
		CourseCopyFn         copyCourse = nullptr;
		ShipFn               undock = nullptr;
		HomeShipFn           homeShip = nullptr;
		FormOfBodyFn         formOfBody = nullptr;
		GravJumpEventFn      gravJumpEvent = nullptr;
		EventSourceFn        farTravelSource = nullptr;
		SendEventFn          sendEvent = nullptr;
		const void*          farTravelVtable = nullptr;
		PayingShipFn         payingShip = nullptr;
		RefOfHandleFn        refOfHandle = nullptr;
		ReleaseFn            release = nullptr, freeText = nullptr;
		IncursionFn          incursion = nullptr;
		ShipPartFn           shipPart = nullptr;
		PowerFn              power = nullptr;
		game::CurrentBodyFn  currentBody = nullptr;
		game::ShipOfFn       shipOf = nullptr;
		game::InSpaceFn      inSpace = nullptr;
		game::OfShipFn       jumps = nullptr, docked = nullptr;
		void* const*         player = nullptr;
		void* const*         controls = nullptr;
		const std::uint32_t* lastShip = nullptr;
		const std::uint8_t*  cruise = nullptr;
		void* const*         gravPart = nullptr;
		// The game's own words, in its language; null or pointing to null: ours.
		const char* const*   closed = nullptr;
		const char* const*   incursionText = nullptr;
		const char* const*   gravJump = nullptr;
		const char* const*   farTravel = nullptr;
		const char* const*   noPower = nullptr;
	};
	RuleEngine RuleEngineAt(std::uintptr_t base);  // from kRuleRows, without `follow`

	enum class RuleSays : std::uint8_t
	{
		Go,
		Changed,     // the code is not what this plugin knows
		Jumps,       // the ship is in a grav jump
		NotAllowed,  // 0x17E73D0: docked, in combat, encumbered, in the air, hostiles near, a script's lock, no ship: the text tells
		NoControl,   // a script or a menu has switched off what this trip needs
		Closed,      // the body is closed to fast travel
		There,       // in space at that body, without a ship to land with
		NoShip,      // none that could make the course
		NoCourse,    // the star map could not set one either
		Fuel,        // the route needs more than the ship holds
		Range,       // a jump of the route is longer than the ship can make
		Unexplored,  // a system on the way was never visited
		NoPower,     // cruising without power in the grav drive
	};
	const char* Text(RuleSays says);  // ours, for what the game gives no words

	// One trip, on the stack of seat T5: Ask, Leave, Land, Pay, Report.
	class Rules
	{
	public:
		explicit Rules(const RuleEngine& engine) :
			e_(engine) {}
		~Rules();
		Rules(const Rules&) = delete;
		Rules& operator=(const Rules&) = delete;

		// Costs nothing and changes nothing but the engine's own copies.
		RuleSays           Ask(std::uint32_t body);
		const std::string& Why() const { return why_; }  // the game's words for the last answer, else ours

		// Right before Land, as in the star map: the ship the player is aboard becomes the home ship when the game lets it, a docked
		// ship leaves its dock, and the fuel is worked out once more.
		void Leave();
		// Right after a Land that worked, and only then.
		bool          Pay();   // false: there is nothing to pay, or the star map does not make the call any more
		void          Report();  // behind it: the events of a grav jump or of far travel, for whoever listens to the star map's
		std::uint32_t Fuel() const;
		bool          InOrbit() const { return !course_; }  // a landing from the orbit of that very body: no course, no fuel
		std::uint32_t Changed() const { return steps_.changed; }

	private:
		RuleSays Say(RuleSays says, const char* const* text = nullptr);
		RuleSays AskGame(AllowedFn asked, std::uint32_t body, bool surface, Steps::Answer answer);
		void     TryExplored(std::uint32_t body);
		RuleSays AskButton();
		template <class T>
		T Course(std::size_t offset) const
		{
			return game::At<T>(room_, offset);
		}
		const std::uint8_t* LastLeg() const;  // of a course that has one

		const RuleEngine& e_;
		Steps             steps_;
		bool              course_ = false;
		std::uint32_t     body_ = 0;        // where it goes
		std::uint32_t     verdict_ = 0;     // of the course the star map would take
		void*             ship_ = nullptr;  // the one that pays; counted
		std::string       why_;
		alignas(16) std::uint8_t room_[0x100] = {};  // the engine's course: 0xF0 bytes
	};
}
