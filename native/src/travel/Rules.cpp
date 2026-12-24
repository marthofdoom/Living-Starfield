#include "Rules.h"

#include "SeatTable.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <type_traits>

namespace ls::travel
{
	namespace
	{
		// The engine's course (0x2104ED0; ranges of kRuleSet).
		constexpr std::size_t kCourse_Star = 0x0;
		constexpr std::size_t kCourse_Body = 0x4;
		constexpr std::size_t kCourse_LegCount = 0x28;
		constexpr std::size_t kCourse_Legs = 0x30;
		constexpr std::size_t kCourse_Mode = 0x68;
		constexpr std::size_t kCourse_Cost = 0x70;
		constexpr std::size_t kCourse_Fuel = 0x74;
		constexpr std::size_t kCourse_LightYears = 0x78;  // f32
		constexpr std::size_t kCourse_Verdict = 0xE8;
		constexpr std::size_t kLegSize = 0x28;  // star +0, body +4
		constexpr std::size_t kLeg_Reached = 0x8;  // u8
		constexpr std::size_t kCourseRoom = 0x100;

		constexpr std::uint32_t kMode_Explored = 2;  // 1, as 0x2104ED0 makes it: through unexplored systems too

		constexpr std::uint32_t kControl_Orbit = 0x100;
		constexpr std::uint32_t kControl_GravJump = 0x4000;
		constexpr std::uint32_t kControl_FarTravel = 0x8000;
		constexpr std::uint8_t  kType_ActorValue = 0x6D;

		constexpr std::uint32_t kCall = 5, kEntry = 16;

		struct FarTravelEvent  // 0x16BC5D6 to 0x16BC5E4
		{
			void*         ship;
			void*         from;
			void*         to;
			std::uint32_t step;
			std::uint32_t pad = 0;
		};
		static_assert(sizeof(FarTravelEvent) == 0x20);
		struct EventCarrier  // 0x16BC600 to 0x16BC60C
		{
			const void*     vtable;
			FarTravelEvent* event;
			void*           source;
		};
		static_assert(sizeof(EventCarrier) == 0x18);

		struct Place
		{
			const Seat&         row;
			const std::uint8_t* at;

			bool Is(std::initializer_list<std::uint8_t> bytes, std::uint32_t from = 0) const
			{
				return std::equal(bytes.begin(), bytes.end(), at + from);
			}
			std::uintptr_t Relative() const  // E8 or E9 rel32
			{
				return reinterpret_cast<std::uintptr_t>(at) + kCall + static_cast<std::uintptr_t>(static_cast<std::intptr_t>(game::At<std::int32_t>(at, 1)));
			}
			bool Vanilla() const { return std::memcmp(at, row.bytes, row.byteCount) == 0; }
		};

		// Where the jump at `at` (14 readable bytes) leads; 0: it is none.
		std::uintptr_t JumpAt(const std::uint8_t* at)
		{
			if (at[0] == 0xE9) {
				return reinterpret_cast<std::uintptr_t>(at) + kCall + static_cast<std::uintptr_t>(static_cast<std::intptr_t>(game::At<std::int32_t>(at, 1)));
			}
			if (at[0] == 0xFF && at[1] == 0x25 && game::At<std::uint32_t>(at, 2) == 0) {
				return game::At<std::uintptr_t>(at, 6);
			}
			return at[0] == 0x48 && at[1] == 0xB8 && at[10] == 0xFF && at[11] == 0xE0 ? game::At<std::uintptr_t>(at, 2) : 0;
		}

		// Where the jump at `to` leads; 0: no jump is there, or it leads to where no code is.
		std::uintptr_t Next(const CodeLook& look, std::uintptr_t to)
		{
			const std::uintptr_t next = look.isCode(to) && look.isCode(to + 13) ? JumpAt(reinterpret_cast<const std::uint8_t*>(to)) : 0;
			return next && look.isCode(next) ? next : 0;
		}

		// The code a call ends in, behind the jumps of a trampoline. A plugin may make one for each call it redirects (Starfield Engine
		// Fixes does), so two calls with different targets can lead to the same function.
		std::uintptr_t EndOf(const CodeLook& look, std::uintptr_t to)
		{
			for (int hops = 0; hops < 5; ++hops) {
				const std::uintptr_t next = Next(look, to);
				if (!next) {
					break;
				}
				to = next;
			}
			return to;
		}

		// Whose code runs there. A plugin's hook goes through a jump in memory of no module first: a few of those are looked through.
		std::string Whose(const CodeLook& look, std::uintptr_t to)
		{
			char name[128] = {};
			for (int hops = 0; look.moduleOf && hops < 5; ++hops) {
				if (look.moduleOf(to, name, sizeof(name))) {
					return std::string(", ") + name;
				}
				to = look.isCode(to) && look.isCode(to + 13) ? JumpAt(reinterpret_cast<const std::uint8_t*>(to)) : 0;
				if (!to) {
					break;
				}
			}
			return ", in no module";
		}

		// Our seat's call: through the jump in SFSE's branch pool into this plugin.
		bool LeadsToUs(const CodeLook& look, std::uintptr_t to)
		{
			for (int hops = 0; look.ours && to && hops < 5; ++hops) {
				if (look.ours(to)) {
					return true;
				}
				to = look.isCode(to) && look.isCode(to + 13) ? JumpAt(reinterpret_cast<const std::uint8_t*>(to)) : 0;
			}
			return false;
		}

		// The places in the whole functions and the ranges that are looked at by themselves.
		bool ByItself(std::uint32_t at)
		{
			const auto in = [at](const Seat& s) { return at >= s.At() && at < s.At() + s.byteCount; };
			return std::any_of(kRuleRows + kRule_SiteAllowed, kRuleRows + kRule_OrbitHud + 1, in) || in(kRuleRows[kRule_CountJumps]) || in(seats::kSeats[seats::kTT5]);
		}

		std::uint64_t HashOf(const ImageView& image, const WholeCode& code)
		{
			std::uint64_t hash = 0xCBF29CE484222325;
			for (std::uint32_t at = code.rva; at < code.rva + code.size; ++at) {
				hash = (hash ^ (ByItself(at) ? 0 : image.base[at])) * 0x100000001B3;
			}
			return hash;
		}

		// Where a changed function leaves the game: its first jump or call into code outside the exe. A guess for the log only: the bytes
		// are not read as instructions, but what the game itself has there leads to no code outside.
		std::string WayOut(const ImageView& image, const CodeLook& look, const WholeCode& code)
		{
			for (std::uint32_t at = code.rva; at < code.rva + code.size; ++at) {
				const std::uint8_t* const p = image.base + at;
				const std::uintptr_t      to = ByItself(at) ? 0 : (*p == 0xE8 ? reinterpret_cast<std::uintptr_t>(p) + kCall + static_cast<std::uintptr_t>(static_cast<std::intptr_t>(game::At<std::int32_t>(p, 1))) : JumpAt(p));
				const auto                base = reinterpret_cast<std::uintptr_t>(image.base);
				if (to && (to < base || to >= base + image.size) && look.isCode(to)) {
					char text[64];
					std::snprintf(text, sizeof(text), ": at 0x%X it leads to other code", at);
					return text + Whose(look, to);
				}
			}
			return {};
		}

		void Tell(LineSink out, bool followed, const char* name, std::uint32_t rva, const std::uint8_t* found, const std::uint8_t* vanilla, std::uint32_t size, const char* means)
		{
			char       a[64] = {}, b[64] = {}, line[560];
			const auto hex = [size](const std::uint8_t* p, char* to) {
				for (std::uint32_t i = 0; i < size; ++i) {
					std::snprintf(to + i * 3, 4, i + 1 < size ? "%02X " : "%02X", p[i]);
				}
			};
			hex(found, a);
			hex(vanilla, b);
			std::snprintf(line, sizeof(line), "%s: %s at 0x%X: bytes [%s], expected [%s]: %s", followed ? "trips to sites follow a changed place" : "!!!! no trips to sites", name, rva, a, b, means);
			out(line);
		}
	}

	Steps FollowRules(const ImageView& image, const CodeLook& look, LineSink out)
	{
		Steps      steps;
		bool       ok = true;
		const auto isCode = look.isCode;
		const auto place = [&](std::uint32_t row) { return Place{ kRuleRows[row], image.base + kRuleRows[row].At() }; };
		const auto tell = [&](const Place& p, const char* means, std::uintptr_t to = 0) {
			const std::string text = std::string(means ? means : "not understood") + (to ? Whose(look, to) : "");
			Tell(out, means != nullptr, p.row.name, p.row.At(), p.at, p.row.bytes, p.row.byteCount, text.c_str());
			steps.changed += means != nullptr;
			ok &= means != nullptr;
		};

		// The functions. Every caller runs what is there now, the star map and we alike; what must be known is that it still is one.
		for (std::uint32_t i = 0; i < kRuleEntryCount; ++i) {
			const Place p = place(i);
			if (p.Vanilla()) {
				continue;
			}
			std::uintptr_t to = JumpAt(p.at);
			to = to && isCode(to) ? to : 0;
			const bool returns = p.Is({ 0xC3 }) || (p.Is({ 0xB0 }) && p.Is({ 0xC3 }, 2)) || (p.Is({ 0xB8 }) && p.Is({ 0xC3 }, 5)) || p.Is({ 0x31, 0xC0, 0xC3 }) || p.Is({ 0x33, 0xC0, 0xC3 });
			// A course that is not made, or not freed, is nothing the star map could work with; nor is a source or a system that is none.
			const bool must = i == kRule_CourseMake || i == kRule_CourseEnd || i == kRule_Land || i == kRule_FarTravelSource || i == kRule_CourseStart;
			tell(p, to ? "it jumps to other code" : (returns && !must ? "it returns at once" : nullptr), to);
		}

		// The star map's calls.
		const auto call = [&](std::uint32_t row) -> std::uintptr_t {
			const Place p = place(row);
			if (p.Vanilla()) {
				return p.Relative();
			}
			if (p.Is({ 0xE8 }) && isCode(p.Relative())) {
				tell(p, "it calls other code", p.Relative());
				return p.Relative();
			}
			const bool gone = p.Is({ 0x90, 0x90, 0x90, 0x90, 0x90 }) || p.Is({ 0x0F, 0x1F, 0x44, 0x00, 0x00 });
			tell(p, gone ? "the call is gone" : nullptr);
			return 0;
		};
		steps.allowed = call(kRule_SiteAllowed);
		steps.add = call(kRule_SiteAdd);
		steps.cost = call(kRule_SiteCost);
		steps.pay = call(kRule_SitePay);

		// The surface map's calls and the HUD's, for a landing from the orbit: one answer, or none that is the game's.
		constexpr std::uint32_t kOrbitCalls = kRule_OrbitHud - kRule_OrbitFree + 1;
		std::uintptr_t          leads[kOrbitCalls] = {};  // 0: nowhere
		bool                    agree = true;
		for (std::uint32_t i = 0; i < kOrbitCalls; ++i) {
			const Place p = place(kRule_OrbitFree + i);
			leads[i] = p.Is({ 0xE8 }) && isCode(p.Relative()) ? p.Relative() : 0;
			agree &= leads[i] != 0 && EndOf(look, leads[i]) == EndOf(look, leads[0]);
		}
		for (std::uint32_t i = 0; i < kOrbitCalls; ++i) {
			const Place p = place(kRule_OrbitFree + i);
			if (p.Vanilla()) {
				continue;
			}
			if (agree) {
				tell(p, "it calls other code", leads[i]);
			} else {
				Tell(out, false, p.row.name, p.row.At(), p.at, p.row.bytes, p.row.byteCount,
					(leads[i] ? "it calls other code" + Whose(look, leads[i]) + ", and the four calls for a landing from the orbit do not lead to the same" : std::string("not understood")).c_str());
			}
		}
		steps.orbit = agree ? leads[0] : 0;
		ok &= agree;

		// test al, al; jne +0x1B: over the message and the way out.
		if (const Place p = place(kRule_SiteBranch); !p.Vanilla()) {
			const bool test = p.Is({ 0x84, 0xC0 }) || p.Is({ 0x90, 0x90 });
			if ((test && p.Is({ 0xEB, 0x1B }, 2)) || p.Is({ 0xEB, 0x1D })) {
				steps.answer = Steps::Answer::Always;
				tell(p, "it always goes on");
			} else if (test && p.Is({ 0x90, 0x90 }, 2)) {
				steps.answer = Steps::Answer::Never;
				tell(p, "it never goes on");
			} else {
				tell(p, nullptr);
			}
		}

		// The star map's call of Land: the game's, or our own seat's. Another mod's is no step of ours.
		if (const Seat& own = seats::kSeats[seats::kTT5]; std::memcmp(image.base + own.At(), own.bytes, own.byteCount) != 0) {
			const Place p{ own, image.base + own.At() };
			const bool  call5 = p.Is({ 0xE8 });
			if (!call5 || !LeadsToUs(look, p.Relative())) {
				Tell(out, false, "the star map lands", own.At(), p.at, own.bytes, own.byteCount,
					("not understood" + (call5 && isCode(p.Relative()) ? ": it calls other code" + Whose(look, p.Relative()) : std::string())).c_str());
				ok = false;
			}
		}

		// The rest of what the star map does around them, and the layouts: as it is, or no trip.
		bool       told[kRuleWholeCount] = {};
		const auto wholeOf = [](std::uint32_t at) {
			return static_cast<std::uint32_t>(std::find_if(std::begin(kRuleWholes), std::end(kRuleWholes), [at](const WholeCode& w) { return at >= w.rva && at < w.rva + w.size; }) - std::begin(kRuleWholes));
		};
		for (const Range& r : kRuleRanges) {
			const std::uint8_t* const at = image.base + r.At();
			for (std::uint32_t i = 0; i < r.size; ++i) {
				if (at[i] != r.bytes[i] && !ByItself(r.At() + i)) {
					const std::uint32_t from = i < kEntry ? 0 : i - kEntry / 2;
					const std::uintptr_t to = from == 0 && r.size >= kEntry ? JumpAt(at) : 0;
					const std::uint32_t  whole = wholeOf(r.At());
					const std::string    way = to && isCode(to) ? ": it jumps to other code" + Whose(look, to) : (whole < kRuleWholeCount && !told[whole] ? WayOut(image, look, kRuleWholes[whole]) : std::string());
					Tell(out, false, r.name, r.At() + from, at + from, r.bytes + from, r.size - from < kEntry ? r.size - from : kEntry, ("not understood" + way).c_str());
					if (whole < kRuleWholeCount) {
						told[whole] = true;
					}
					ok = false;
					break;
				}
			}
		}
		// And all of the five functions, where no range has said it already.
		for (std::uint32_t i = 0; i < kRuleWholeCount; ++i) {
			const WholeCode& w = kRuleWholes[i];
			if (const std::uint64_t hash = told[i] ? w.hash : HashOf(image, w); hash != w.hash) {
				char line[400];
				std::snprintf(line, sizeof(line), "!!!! no trips to sites: %s, 0x%X to 0x%X: its code is not the game's (%016llX, expected %016llX): not understood%s", w.name, w.rva, w.rva + w.size - 1,
					static_cast<unsigned long long>(hash), static_cast<unsigned long long>(w.hash), WayOut(image, look, w).c_str());
				out(line);
				ok = false;
			}
		}
		if (const std::uint64_t hash = HashOf(image, kRuleInside); hash != kRuleInside.hash) {
			char line[400];
			std::snprintf(line, sizeof(line), "trips to sites follow a changed place: %s, 0x%X to 0x%X: its code is not the game's (%016llX, expected %016llX): it runs for our trips as for the star map's%s", kRuleInside.name,
				kRuleInside.rva, kRuleInside.rva + kRuleInside.size - 1, static_cast<unsigned long long>(hash), static_cast<unsigned long long>(kRuleInside.hash), WayOut(image, look, kRuleInside).c_str());
			out(line);
			++steps.changed;
		}
		steps.ok = ok;
		return steps;
	}

	bool RulesInPlace(const AddressLibrary& library, const ImageView& image, LineSink out)
	{
		bool good = true;
		char line[400];
		for (const Seat& row : kRuleRows) {
			if (!VerifySeat(row, library, image, line, sizeof(line))) {
				out(line);
				good = false;
			}
		}
		for (const Range& r : kRuleRanges) {
			if (library.Rva(r.id) != r.rva || r.At() + r.size > image.size) {
				std::snprintf(line, sizeof(line), "%s: id %u resolves to 0x%X, expected 0x%X", r.name, r.id, library.Rva(r.id), r.rva);
				out(line);
				good = false;
			}
		}
		const auto whole = [&](const WholeCode& w) {
			if (library.Rva(w.id) != w.rva || w.rva + w.size + kEntry > image.size) {
				std::snprintf(line, sizeof(line), "%s: id %u resolves to 0x%X, expected 0x%X", w.name, w.id, library.Rva(w.id), w.rva);
				out(line);
				good = false;
			}
		};
		std::for_each(std::begin(kRuleWholes), std::end(kRuleWholes), whole);
		whole(kRuleInside);
		return good;
	}

	RuleEngine RuleEngineAt(std::uintptr_t base)
	{
		const auto set = [base](auto& to, RuleRow row) { to = reinterpret_cast<std::remove_reference_t<decltype(to)>>(base + kRuleRows[row].At()); };
		RuleEngine e;
		set(e.open, kRule_DestinationOpen);
		set(e.orbitControl, kRule_OrbitControl);
		set(e.travelControl, kRule_TravelControl);
		set(e.makeCourse, kRule_CourseMake);
		set(e.endCourse, kRule_CourseEnd);
		set(e.costCourse, kRule_CourseCost);
		set(e.addBody, kRule_CourseAdd);
		set(e.copyCourse, kRule_CourseCopy);
		set(e.undock, kRule_Undock);
		set(e.homeShip, kRule_HomeShip);
		set(e.formOfBody, kRule_FormOfBody);
		set(e.gravJumpEvent, kRule_GravJumpEvent);
		set(e.farTravelSource, kRule_FarTravelSource);
		set(e.sendEvent, kRule_SendEvent);
		set(e.farTravelVtable, kRule_FarTravelVtable);
		set(e.payingShip, kRule_FuelShip);
		set(e.refOfHandle, kRule_RefOfHandle);
		set(e.release, kRule_RefRelease);
		set(e.freeText, kRule_FreeText);
		set(e.incursion, kRule_Incursion);
		set(e.shipPart, kRule_ShipPart);
		set(e.power, kRule_PartPower);
		set(e.currentBody, kRule_CurrentBody);
		set(e.shipOf, kRule_ShipOf);
		set(e.inSpace, kRule_InSpace);
		set(e.jumps, kRule_ShipJumps);
		set(e.docked, kRule_ShipDocked);
		set(e.controls, kRule_Controls);
		set(e.lastShip, kRule_LastShip);
		set(e.cruise, kRule_Cruise);
		set(e.gravPart, kRule_GravPart);
		set(e.closed, kRule_TextClosed);
		set(e.incursionText, kRule_TextIncursion);
		set(e.gravJump, kRule_TextGravJump);
		set(e.farTravel, kRule_TextFarTravel);
		set(e.noPower, kRule_TextPower);
		e.player = reinterpret_cast<void* const*>(base + kLandRows[kData_LandPlayer].At());
		return e;
	}

	const char* Text(RuleSays says)
	{
		switch (says) {
		case RuleSays::Go: return "go";
		case RuleSays::Changed: return "another mod has changed the game's travel code";
		case RuleSays::Jumps: return "the ship is in a grav jump";
		case RuleSays::NotAllowed: return "the game does not allow fast travel now";
		case RuleSays::NoControl: return "travel is switched off now";
		case RuleSays::Closed: return "the place is closed to fast travel";
		case RuleSays::There: return "you are at that body already";
		case RuleSays::NoShip: return "there is no ship for the trip";
		case RuleSays::NoCourse: return "no course can be set to it";
		case RuleSays::Fuel: return "the ship holds too little fuel for the route";
		case RuleSays::Range: return "a jump of the route is out of the ship's range";
		case RuleSays::Unexplored: return "the route leads through an unexplored system";
		case RuleSays::NoPower: return "the grav drive has no power";
		}
		return "";
	}

	Rules::~Rules()
	{
		if (course_) {
			e_.endCourse(room_);
		}
		if (ship_) {
			e_.release(ship_);
		}
	}

	RuleSays Rules::Say(RuleSays says, const char* const* text)
	{
		const char* const words = text ? *text : nullptr;
		why_ = words && *words ? words : Text(says);
		return says;
	}

	// 0x16BA641 to 0x16BA675. The string is the engine's own kind: 16 bytes, the text inline or behind a pointer.
	RuleSays Rules::AskGame(AllowedFn asked, std::uint32_t body, bool surface, Steps::Answer answer)
	{
		bool allowed = true;
		if (asked) {
			alignas(8) char text[16] = {};
			text[0xC] = 1;
			allowed = asked(body, false, surface, text);
			char* const far = game::At<std::uint16_t>(text, 0xC) > 0xC ? game::At<char*>(text, 0) : nullptr;
			const char* words = far ? far : text;
			Say(RuleSays::NotAllowed, &words);
			if (far) {
				e_.freeText(far);
			}
		} else {
			Say(RuleSays::NotAllowed);
		}
		if (answer != Steps::Answer::Asked) {
			allowed = answer == Steps::Answer::Always;
		}
		return allowed ? RuleSays::Go : RuleSays::NotAllowed;
	}

	const std::uint8_t* Rules::LastLeg() const
	{
		return Course<const std::uint8_t*>(kCourse_Legs) + (Course<std::uint32_t>(kCourse_LegCount) - 1) * kLegSize;
	}

	// 0x16BAD66 to 0x16BADA6: a course that fails, once more through explored systems only. The star map calls the functions here,
	// not what a mod put in the place of its first two calls (ranges of kRuleSet).
	void Rules::TryExplored(std::uint32_t body)
	{
		alignas(16) std::uint8_t second[kCourseRoom] = {};
		e_.makeCourse(second);
		std::memcpy(second + kCourse_Mode, &kMode_Explored, sizeof(kMode_Explored));
		e_.addBody(second, body);
		e_.costCourse(second);
		if (game::At<std::uint32_t>(second, kCourse_Verdict) == 0) {
			e_.copyCourse(room_, second);
			verdict_ = 0;
		}
		e_.endCourse(second);
	}

	// 0x16BB6C0, the travel button: only for another body than the one the player is at.
	RuleSays Rules::AskButton()
	{
		const auto* const last = LastLeg();
		const auto        star = game::At<std::uint32_t>(last, 0), body = game::At<std::uint32_t>(last, 4);
		const auto        here = Course<std::uint32_t>(kCourse_Body);
		if (body == 0 || body == here) {
			return RuleSays::Go;
		}
		void* const controls = *e_.controls;
		const bool  jump = e_.travelControl(controls, kControl_GravJump), far = e_.travelControl(controls, kControl_FarTravel);
		const bool  sameStar = star == Course<std::uint32_t>(kCourse_Star);
		if (!far && (sameStar || !jump)) {
			return Say(RuleSays::NoControl, e_.incursion(here) ? e_.incursionText : (sameStar ? e_.farTravel : e_.gravJump));
		}
		if (*e_.cruise) {
			void* const value = *e_.gravPart;
			void* const part = e_.shipPart(ship_, value && game::At<std::uint8_t>(value, game::kForm_Type) == kType_ActorValue ? value : nullptr);
			if (!part || e_.power(part) <= 0) {
				return Say(RuleSays::NoPower, e_.noPower);
			}
		}
		return RuleSays::Go;
	}

	RuleSays Rules::Ask(std::uint32_t body)
	{
		body_ = body;
		steps_ = e_.follow();
		if (!steps_.ok) {
			return Say(RuleSays::Changed);
		}
		void* const ship = e_.shipOf(*e_.player, true);
		const bool  inSpace = ship && e_.inSpace(ship, false);
		if (inSpace && e_.jumps(ship)) {
			return Say(RuleSays::Jumps);
		}
		std::uint32_t here = 0;
		e_.currentBody(&here);
		if (inSpace && here == body) {
			// The landing from the orbit (0x1689370, 0x17E2810). The surface map and the HUD ask the game first, with `surface` set
			// (0x1689C9D, 0x16866F1, 0x1686E10, 0x1551C33); what a mod did to the star map's own call is not theirs, what it did to
			// these four is ours. The game says no to the player's docked ship; a station it does not mind.
			if (AskGame(reinterpret_cast<AllowedFn>(steps_.orbit), body, true, Steps::Answer::Asked) != RuleSays::Go) {
				return RuleSays::NotAllowed;
			}
			if (!e_.orbitControl(*e_.controls, kControl_Orbit)) {
				return Say(RuleSays::NoControl);
			}
			return e_.open(body, true) ? RuleSays::Go : Say(RuleSays::Closed, e_.closed);
		}

		if (AskGame(reinterpret_cast<AllowedFn>(steps_.allowed), body, false, steps_.answer) != RuleSays::Go) {
			return RuleSays::NotAllowed;
		}
		if (!e_.open(body, true)) {  // of a place on a surface: the star map asks when it shows one (0x1688273)
			return Say(RuleSays::Closed, e_.closed);
		}
		e_.makeCourse(room_);
		course_ = true;
		e_.payingShip(&ship_);
		if (!steps_.add) {
			return Say(RuleSays::NoCourse);  // the star map's own course stays empty, and its travel button does nothing
		}
		switch (reinterpret_cast<CourseAddFn>(steps_.add)(room_, body)) {
		case 0: break;
		case 2: return Say(RuleSays::There);
		case 6: return Say(RuleSays::Closed, e_.closed);
		default: return Say(RuleSays::NoCourse);
		}
		if (steps_.cost) {
			reinterpret_cast<CourseFn>(steps_.cost)(room_);
		}
		if (!ship_) {
			return Say(RuleSays::NoShip);
		}
		if (Course<std::uint32_t>(kCourse_LegCount) == 0) {
			return Say(RuleSays::NoCourse);
		}
		verdict_ = Course<std::uint32_t>(kCourse_Verdict);
		if (game::At<std::uint8_t>(LastLeg(), kLeg_Reached) == 0) {
			TryExplored(body);
		}
		switch (verdict_) {
		case 0: break;
		case 1: return Say(RuleSays::Fuel);
		case 2: return Say(RuleSays::Range);
		case 3: return Say(RuleSays::Unexplored);
		default: return Say(RuleSays::NoCourse);
		}
		return AskButton();
	}

	// 0x16BC159 and 0x16BC1C0 to 0x16BC1DB.
	void Rules::Leave()
	{
		if (!course_) {
			return;
		}
		e_.homeShip(false);
		void* last = nullptr;
		e_.refOfHandle(&last, e_.lastShip);
		if (last) {
			if (e_.docked(last)) {
				e_.undock(last);
			}
			e_.release(last);
		}
		e_.costCourse(room_);
	}

	std::uint32_t Rules::Fuel() const { return course_ ? Course<std::uint32_t>(kCourse_Fuel) : 0; }

	bool Rules::Pay()
	{
		if (!course_ || !steps_.pay || !ship_) {
			return false;
		}
		reinterpret_cast<PayFn>(steps_.pay)(ship_, room_ + kCourse_Cost);
		return true;
	}

	// 0x16BC5AB to 0x16BC679. The landing from the orbit (0x1689370) tells nobody.
	void Rules::Report()
	{
		if (!course_) {
			return;
		}
		void* const to = e_.formOfBody(body_);
		if (const float lightYears = Course<float>(kCourse_LightYears); lightYears < 0.0f || lightYears > 0.0f) {
			e_.gravJumpEvent(0, ship_, to);
			e_.gravJumpEvent(2, ship_, to);
			return;
		}
		void* const from = e_.formOfBody(Course<std::uint32_t>(kCourse_Body));
		for (const std::uint32_t step : { 0u, 1u }) {
			FarTravelEvent event{ ship_, from, to, step };
			void* const    source = e_.farTravelSource();
			EventCarrier   carrier{ e_.farTravelVtable, &event, source };
			e_.sendEvent(source, &carrier);
		}
	}
}
