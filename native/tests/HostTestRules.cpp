// The game's fast-travel rules (travel/Rules.h) against the exe on Linux: where the rows' functions are called from, and what the
// policy "log and follow" makes of planted bytes (Docs/PLAN-STARTER.md 10.1, 12.1 item 12). The order of the steps is in
// HostTestMap.cpp, on stand-ins.
#include "HostTest.h"

#include "GroupRows.h"
#include "Rules.h"
#include "SeatTable.h"
#include "Version.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

using namespace ls;
using travel::Steps;

namespace
{
	std::uint32_t Target(std::uint32_t at, std::uint32_t length, std::uint32_t tail = 0)  // a rel32 or rip operand at the end of an instruction, `tail` bytes before it
	{
		std::int32_t rel;
		std::memcpy(&rel, g_image.data() + at + length - tail - 4, 4);
		return static_cast<std::uint32_t>(static_cast<std::int64_t>(at) + length + rel);
	}

	std::vector<std::string> g_lines;
	void                     Take(const char* line) { g_lines.push_back(line); }
	bool                     Said(const char* part)
	{
		for (const std::string& l : g_lines) {
			if (l.find(part) != std::string::npos) {
				return true;
			}
		}
		return false;
	}
	std::uintptr_t g_code = 0;  // the one address outside the image that holds code
	std::uintptr_t g_first = 0, g_last = 0, g_stub = 0, g_stubSize = 64;
	int            g_ownPlace = 0;  // stands for this plugin's code
	const auto     g_own = reinterpret_cast<std::uintptr_t>(&g_ownPlace);
	bool           IsOurs(std::uintptr_t a) { return a == g_own; }
	bool           IsCode(std::uintptr_t a) { return a == g_code || (a >= g_first && a < g_last) || (a >= g_stub && a < g_stub + g_stubSize); }
	// The one address outside is a mod's; the stub is memory of no module.
	bool ModuleOf(std::uintptr_t a, char* name, std::size_t size)
	{
		const bool mod = a == g_code;
		return (mod || (a >= g_first && a < g_last)) && std::snprintf(name, size, "%s+0x%X", mod ? "Mod.dll" : "Starfield.exe", mod ? 0x10u : static_cast<unsigned>(a - g_first)) > 0;
	}
}

static void TestRuleCalls()
{
	struct Use
	{
		std::uint32_t row, at, length, tail;
	};
	// Two places of the engine for each function where the star map gives only one.
	const Use uses[] = {
		{ kRule_Allowed, 0x16BA64D, 5, 0 }, { kRule_Allowed, 0x1689C9D, 5, 0 }, { kRule_Allowed, 0x16866F1, 5, 0 }, { kRule_Allowed, 0x1686E10, 5, 0 }, { kRule_Allowed, 0x1551C33, 5, 0 },
		 { kRule_DestinationOpen, 0x1688273, 5, 0 }, { kRule_DestinationOpen, 0x21050AF, 5, 0 }, { kRule_OrbitControl, 0x17E287C, 5, 0 },
		{ kRule_TravelControl, 0x16BB715, 5, 0 }, { kRule_TravelControl, 0x16BB72A, 5, 0 }, { kRule_CourseMake, 0x155FBE0, 5, 0 }, { kRule_CourseMake, 0x16B71DF, 5, 0 },
		{ kRule_CourseEnd, 0x15600C3, 5, 0 }, { kRule_CourseEnd, 0x16B84D5, 5, 0 }, { kRule_CourseAdd, 0x155FBF8, 5, 0 }, { kRule_CourseAdd, 0x16BA68E, 5, 0 },
		{ kRule_CourseCost, 0x16BA69D, 5, 0 }, { kRule_CourseCost, 0x16BC1DB, 5, 0 }, { kRule_CourseAdd, 0x16BAD7B, 5, 0 }, { kRule_CourseCost, 0x16BAD87, 5, 0 },
		{ kRule_CourseCopy, 0x16BADA1, 5, 0 }, { kRule_CourseCopy, 0x16BC90D, 5, 0 }, { kRule_Undock, 0x16BC1CF, 5, 0 }, { kRule_HomeShip, 0x16BC15B, 5, 0 }, { kRule_HomeShip, 0x210E4DE, 5, 0 },
		{ kRule_HomeShip, 0x1A5C239, 5, 0 }, { kRule_FormOfBody, 0x16BC5AD, 5, 0 }, { kRule_FormOfBody, 0x16BC5CE, 5, 0 }, { kRule_FormOfBody, 0x17BEEDB, 5, 0 },
		{ kRule_GravJumpEvent, 0x16BC664, 5, 0 }, { kRule_GravJumpEvent, 0x16BC674, 5, 0 }, { kRule_GravJumpEvent, 0x210DF94, 5, 0 }, { kRule_FarTravelSource, 0x16BC5F4, 5, 0 },
		{ kRule_FarTravelSource, 0x17BEF07, 5, 0 }, { kRule_SendEvent, 0x16BC617, 5, 0 }, { kRule_SendEvent, 0x17BEF2A, 5, 0 }, { kRule_FarTravelVtable, 0x16BC5F9, 7, 0 },
		{ kRule_FarTravelVtable, 0x17BEF0C, 7, 0 }, { kRule_Pay, 0x16BC20C, 5, 0 }, { kRule_Pay, 0x16D3C5E, 5, 0 },
		{ kRule_FuelShip, 0x16BC1F8, 5, 0 }, { kRule_FuelShip, 0x17E7403, 5, 0 }, { kRule_CurrentBody, 0x2104F21, 5, 0 },
		{ kRule_RefOfHandle, 0x1884A6C, 5, 0 }, { kRule_RefRelease, 0x16BB842, 5, 0 }, { kRule_RefRelease, 0x17E741B, 5, 0 }, { kRule_FreeText, 0x16BACF1, 5, 0 }, { kRule_Incursion, 0x16BB79D, 5, 0 },
		{ kRule_ShipPart, 0x16BB82B, 5, 0 }, { kRule_ShipPart, 0x210EDCC, 5, 0 }, { kRule_PartPower, 0x16BB84F, 5, 0 }, { kRule_ShipOf, 0x17E2847, 5, 0 }, { kRule_ShipOf, 0x17DED85, 5, 0 },
		{ kRule_InSpace, 0x17E2859, 5, 0 }, { kRule_ShipJumps, 0x17E2865, 5, 0 }, { kRule_ShipDocked, 0x16BC1C3, 5, 0 }, { kRule_ShipDocked, 0x17E7608, 5, 0 }, { kRule_Land, 0x16BC5A6, 5, 0 },
		{ kRule_Land, 0x1689434, 5, 0 }, { kRule_Controls, 0x17E286E, 7, 0 }, { kRule_Controls, 0x16BB70E, 7, 0 }, { kRule_LastShip, 0x16BC197, 6, 0 }, { kRule_LastShip, 0x17E04CF, 6, 0 },
		// Inside the functions we call: a rule of the trip.
		{ kRule_CountShip, 0x2105936, 5, 0 }, { kRule_CountShip, 0x2104EA2, 5, 0 }, { kRule_CountJumps, 0x17E01D0, 5, 0 }, { kRule_CountJumps, 0x210E08D, 5, 0 }, { kRule_OnTheWay, 0x2110339, 5, 0 },
		{ kRule_OnTheWay, 0x21105A0, 5, 0 }, { kRule_JumpRange, 0x21051A1, 5, 0 }, { kRule_JumpRange, 0x21101BD, 5, 0 }, { kRule_FuelRate, 0x21103FB, 5, 0 }, { kRule_FuelRate, 0x2110B4E, 5, 0 },
		{ kRule_FuelRange, 0x2105193, 5, 0 }, { kRule_LightYears, 0x21051B5, 5, 0 }, { kRule_LightYears, 0x21103A4, 5, 0 }, { kRule_Explored, 0x21104EB, 5, 0 }, { kRule_CourseStart, 0x210513D, 5, 0 },
		{ kRule_CoursePath, 0x2105209, 5, 0 }, { kRule_LegsWithin, 0x21056B1, 5, 0 }, { kRule_ClosedList, 0x17E72ED, 5, 0 }, { kRule_ClosedList, 0x17E7372, 5, 0 }, { kRule_LocksNear, 0x17E7548, 5, 0 },
		{ kRule_LocksPlayer, 0x17E75CB, 5, 0 }, { kRule_LocksOther, 0x17E75DA, 5, 0 }, { kRule_TakeFuel, 0x210EE0C, 5, 0 }, { kRule_MayBeHome, 0x17E0742, 5, 0 }, { kRule_MakeHome, 0x17E0781, 5, 0 },
		{ kRule_Cruise, 0x16BB7F3, 7, 1 }, { kRule_GravPart, 0x16BB80B, 7, 0 }, { kRule_GravPart, 0x210EDB5, 7, 0 }, { kRule_TextClosed, 0x1A29457, 7, 0 }, { kRule_TextIncursion, 0x16BB7B4, 7, 0 },
		{ kRule_TextFarTravel, 0x16BB7D0, 7, 0 }, { kRule_TextGravJump, 0x16BB7D9, 8, 0 }, { kRule_TextPower, 0x16BB85B, 7, 0 },
	};
	bool seen[kRuleRowCount] = {}, ok = true;
	for (const Use& u : uses) {
		ok &= Target(u.at, u.length, u.tail) == kRuleRows[u.row].At();
		seen[u.row] = true;
	}
	for (std::uint32_t i = 0; i < kRuleRowCount; ++i) {
		ok &= seen[i] || (i >= kRule_SiteAllowed && i <= kRule_OrbitHud);
	}
	ok &= kRuleRows[kRule_SiteAllowed].At() == 0x16BA64D && kRuleRows[kRule_SiteBranch].At() == 0x16BA65B && kRuleRows[kRule_SiteAdd].At() == 0x16BA68E && kRuleRows[kRule_SiteCost].At() == 0x16BA69D &&
	      kRuleRows[kRule_SitePay].At() == 0x16BC20C && kRuleRows[kRule_OrbitFree].At() == 0x1689C9D && kRuleRows[kRule_OrbitPlace].At() == 0x16866F1 && kRuleRows[kRule_OrbitMarker].At() == 0x1686E10 &&
	      kRuleRows[kRule_OrbitHud].At() == 0x1551C33;
	Check(ok, "rules: every function, global and text of the rows is what the engine's own code calls and reads at the places named in GAME-FACTS");
	// god mode: the two reads of [0x5ED3D77] this build never copies; Debug.SetGodMode writes it (0x2003B60).
	Check(Target(0x210ED87, 7, 1) == 0x5ED3D77 && Target(0x210ED9E, 7, 1) == 0x5F468B0, "rules: the fuel is free under the byte 0x5ED3D77, unless [0x5F468B0] is 5: the engine's own test, not ours");
}

static void TestFollow()
{
	std::vector<std::uint8_t> copy = g_image;
	const ImageView           view{ copy.data(), static_cast<std::uint32_t>(copy.size()) };
	const std::uint8_t*       base = copy.data();
	g_first = reinterpret_cast<std::uintptr_t>(base) + 0x1000;
	g_last = reinterpret_cast<std::uintptr_t>(base) + 0x3000000;
	const auto at = [&](std::uint32_t rva) { return reinterpret_cast<std::uintptr_t>(base) + rva; };
	const auto follow = [&] {
		g_lines.clear();
		return travel::FollowRules(view, { &IsCode, &ModuleOf, &IsOurs }, &Take);
	};
	const auto same = [&](const Steps& s) {
		return s.ok && s.allowed == at(0x17E73D0) && s.orbit == at(0x17E73D0) && s.add == at(0x2104FF0) && s.cost == at(0x21058F0) && s.pay == at(0x210ED60) && s.answer == Steps::Answer::Asked;
	};
	Steps s = follow();
	Check(same(s) && s.changed == 0 && g_lines.empty(), "follow: the exe as it is: the star map's four calls and the one for a landing from the orbit to the game's functions, nothing to tell");

	// Plants bytes, looks, and puts the old ones back.
	const auto plant = [&](std::uint32_t rva, const std::vector<std::uint8_t>& bytes) {
		std::vector<std::uint8_t> old(copy.begin() + rva, copy.begin() + rva + static_cast<std::ptrdiff_t>(bytes.size()));
		std::copy(bytes.begin(), bytes.end(), copy.begin() + rva);
		const Steps r = follow();
		std::copy(old.begin(), old.end(), copy.begin() + rva);
		return r;
	};
	const auto rel = [&](std::uint8_t opcode, std::uint32_t from, std::uint32_t to) {
		std::vector<std::uint8_t> b(5, opcode);
		const std::int32_t        d = static_cast<std::int32_t>(to) - static_cast<std::int32_t>(from) - 5;
		std::memcpy(b.data() + 1, &d, 4);
		return b;
	};
	const auto far = [](std::vector<std::uint8_t> head, std::uintptr_t to, std::vector<std::uint8_t> tail) {
		const auto* const p = reinterpret_cast<const std::uint8_t*>(&to);
		head.insert(head.end(), p, p + 8);
		head.insert(head.end(), tail.begin(), tail.end());
		return head;
	};
	constexpr std::uint32_t kCave = 0x2000100, kData = 0x5000000;
	const auto              foreign = reinterpret_cast<std::uintptr_t>(&TestFollow);
	g_code = foreign;

	// The functions.
	bool jumps = true, nowhere = true, returns = true, bytes = true;
	for (std::uint32_t i = 0; i < kRuleEntryCount; ++i) {
		const std::uint32_t rva = kRuleRows[i].At();
		for (const auto& b : { rel(0xE9, rva, kCave), far({ 0xFF, 0x25, 0, 0, 0, 0 }, foreign, {}), far({ 0x48, 0xB8 }, foreign, { 0xFF, 0xE0 }) }) {
			s = plant(rva, b);
			jumps &= same(s) && s.changed == 1 && g_lines.size() == 1 && Said("trips to sites follow a changed place: ") && Said("it jumps to other code") && Said(kRuleRows[i].name);
		}
		for (const auto& b : { rel(0xE9, rva, kData), far({ 0xFF, 0x25, 0, 0, 0, 0 }, foreign + 1, {}), far({ 0x48, 0xB8 }, foreign + 1, { 0xFF, 0xE0 }) }) {
			nowhere &= !plant(rva, b).ok && Said("!!!! no trips to sites: ") && Said("not understood");
		}
		const bool must = i == kRule_CourseMake || i == kRule_CourseEnd || i == kRule_Land || i == kRule_FarTravelSource || i == kRule_CourseStart;
		for (const auto& b : { std::vector<std::uint8_t>{ 0xC3 }, { 0xB0, 0x01, 0xC3 }, { 0x31, 0xC0, 0xC3 }, { 0x33, 0xC0, 0xC3 }, { 0xB8, 1, 0, 0, 0, 0xC3 } }) {
			s = plant(rva, b);
			returns &= must ? !s.ok : (same(s) && s.changed == 1 && Said("it returns at once"));
		}
		for (std::uint32_t n = 0; n < kRuleRows[i].byteCount; ++n) {
			bytes &= !plant(rva + n, { static_cast<std::uint8_t>(copy[rva + n] ^ 0x10) }).ok && g_lines.size() == 1;
		}
	}
	Check(jumps, "follow: each of the 47 functions, the 18 inside the ones we call too, with a jump to other code at its start, of three kinds: called as it is, with one line");
	Check(nowhere, "follow: a jump to where no code is: no trips");
	Check(returns, "follow: a function that returns at once is called as it is; a course that is not made or freed or starts nowhere, Land, and the source of an event are not");
	Check(bytes, "follow: each of their first 16 bytes (of one 11), changed alone: no trips, one line");

	// The calls.
	struct Site
	{
		RuleRow row;
		std::uintptr_t Steps::*step;
	};
	bool other = true, gone = true, wrong = true;
	for (const Site& c : { Site{ kRule_SiteAllowed, &Steps::allowed }, { kRule_SiteAdd, &Steps::add }, { kRule_SiteCost, &Steps::cost }, { kRule_SitePay, &Steps::pay } }) {
		const std::uint32_t rva = kRuleRows[c.row].At();
		s = plant(rva, rel(0xE8, rva, kCave));
		other &= s.ok && s.*c.step == at(kCave) && s.changed == 1 && Said("it calls other code");
		s.*c.step = at(kRuleRows[c.row].targetRva);
		other &= same(s);  // the other three as they were
		for (const auto& b : { std::vector<std::uint8_t>{ 0x90, 0x90, 0x90, 0x90, 0x90 }, { 0x0F, 0x1F, 0x44, 0x00, 0x00 } }) {
			s = plant(rva, b);
			gone &= s.ok && s.*c.step == 0 && s.changed == 1 && Said("the call is gone");
			s.*c.step = at(kRuleRows[c.row].targetRva);
			gone &= same(s);
		}
		for (const auto& b : { rel(0xE8, rva, kData), rel(0xE9, rva, kCave), { 0x90, 0x90, 0x90, 0x90 }, { 0xB0, 0x01, 0x90, 0x90, 0x90 }, { 0xCC } }) {
			wrong &= !plant(rva, b).ok && Said("!!!! no trips to sites: ") && Said("not understood");
		}
	}
	Check(other, "follow: a call of the star map that leads to other code: ours goes there, the other steps stay");
	Check(gone, "follow: a call replaced by nothing, five NOPs or one long one: that step is left out, the others stay");
	Check(wrong, "follow: a call to where no code is, a jump, half a NOP and other code in its place: no trips");
	plant(0x16BC20C, { 0xCC });
	Check(g_lines.size() == 1 && g_lines[0] == "!!!! no trips to sites: the star map pays the fuel at 0x16BC20C: bytes [CC 4F 2B A5 00], expected [E8 4F 2B A5 00]: not understood",
		"follow: the line names the place, its address, the bytes found and the bytes expected");

	// Whose code it is: at once, behind the jumps a plugin's trampoline makes, and when nobody's.
	alignas(8) static std::uint8_t stub[64];
	const auto                     stubAt = reinterpret_cast<std::uintptr_t>(stub);
	const auto                     put = [&](std::size_t at2, const std::vector<std::uint8_t>& b) { std::copy(b.begin(), b.end(), stub + at2); };
	g_stub = stubAt;
	const std::vector<std::uint8_t> toStub = far({ 0xFF, 0x25, 0, 0, 0, 0 }, stubAt, {});
	const auto                      says = [&](std::uint32_t rva, const std::vector<std::uint8_t>& b, const char* text, bool ok) { return plant(rva, b).ok == ok && g_lines.size() == 1 && g_lines[0].ends_with(text); };
	bool                            whose = says(0x21058F0, far({ 0x48, 0xB8 }, foreign, { 0xFF, 0xE0 }), "]: it jumps to other code, Mod.dll+0x10", true);
	whose &= says(0x16BC20C, rel(0xE8, 0x16BC20C, kCave), "]: it calls other code, Starfield.exe+0x1FFF100", true);
	put(0, far({ 0xFF, 0x25, 0, 0, 0, 0 }, foreign, {}));
	whose &= says(0x21058F0, toStub, "]: it jumps to other code, Mod.dll+0x10", true);
	put(0, { 0xE9, 27, 0, 0, 0 });  // to +32, and from there to the mod
	put(32, far({ 0x48, 0xB8 }, foreign, { 0xFF, 0xE0 }));
	whose &= says(0x21058F0, toStub, "]: it jumps to other code, Mod.dll+0x10", true) && says(0x16BBDE0, toStub, "]: not understood: it jumps to other code, Mod.dll+0x10", false);
	put(0, { 0xEB, 0xFE });  // no jump this knows
	whose &= says(0x21058F0, toStub, "]: it jumps to other code, in no module", true);
	put(0, { 0xE9, 0xFB, 0xFF, 0xFF, 0xFF });  // to itself
	whose &= says(0x21058F0, toStub, "]: it jumps to other code, in no module", true);
	g_stub = 0;
	Check(whose, "follow: the line names the module whose code it leads to, through the jumps of a trampoline too, and says when it is in none");

	constexpr std::uint32_t kBranch = 0x16BA65B;
	bool                    always = true, never = true, odd = true;
	for (const auto& b : { std::vector<std::uint8_t>{ 0x84, 0xC0, 0xEB, 0x1B }, { 0x90, 0x90, 0xEB, 0x1B }, { 0xEB, 0x1D, 0x90, 0x90 }, { 0xEB, 0x1D } }) {
		s = plant(kBranch, b);
		always &= s.ok && s.answer == Steps::Answer::Always && s.changed == 1;
	}
	for (const auto& b : { std::vector<std::uint8_t>{ 0x84, 0xC0, 0x90, 0x90 }, { 0x90, 0x90, 0x90, 0x90 } }) {
		s = plant(kBranch, b);
		never &= s.ok && s.answer == Steps::Answer::Never && s.changed == 1;
	}
	for (const auto& b : { std::vector<std::uint8_t>{ 0x84, 0xC0, 0x74, 0x1B }, { 0x84, 0xC0, 0xEB, 0x1C }, { 0x85 }, { 0x84, 0xC0, 0x75, 0x1D } }) {
		odd &= !plant(kBranch, b).ok;
	}
	Check(always && never && odd, "follow: the branch behind the first call: always on, never on, and anything else is no trip");

	bool        ranges = true;
	std::size_t n = 0;
	const auto  orbitCall = [](std::uint32_t at2) { return std::any_of(kRuleRows + kRule_OrbitFree, kRuleRows + kRule_OrbitHud + 1, [&](const Seat& c) { return at2 >= c.At() && at2 < c.At() + 5; }); };
	std::size_t calls = 0;
	for (const Range& r : kRuleRanges) {
		for (std::uint32_t i = 0; i < r.size; ++i, ++n) {
			if (orbitCall(r.At() + i)) {  // TestOrbitCalls
				++calls;
				continue;
			}
			ranges &= !plant(r.At() + i, { static_cast<std::uint8_t>(copy[r.At() + i] ^ 0x10) }).ok && g_lines.size() == 1 && Said(r.name);
		}
	}
	char line[200];
	std::snprintf(line, sizeof(line), "follow: each of the %zu bytes of the star map's own tests and of the layouts, changed alone: no trips", n - calls);
	Check(ranges && n > 1000 && calls == 20, line);
	// What none of the calls would show: a jump in front of what the player's own trip runs, and the two calls behind the undocking.
	bool entries = true;
	for (const std::uint32_t entry : { 0x16BA600u, 0x16BB6C0u, 0x16BBDE0u, 0x1689370u, 0x17E2810u }) {
		for (const auto& b : { rel(0xE9, entry, kCave), far({ 0xFF, 0x25, 0, 0, 0, 0 }, foreign, {}), far({ 0x48, 0xB8 }, foreign, { 0xFF, 0xE0 }), std::vector<std::uint8_t>{ 0xC3 } }) {
			entries &= !plant(entry, b).ok && g_lines.size() == 1 && Said("!!!! no trips to sites: ") && Said("not understood");
		}
	}
	for (const std::uint32_t call : { 0x16BC1DBu, 0x16BC1EEu }) {
		for (const auto& b : { rel(0xE8, call, kCave), std::vector<std::uint8_t>{ 0x90, 0x90, 0x90, 0x90, 0x90 } }) {
			entries &= !plant(call, b).ok && g_lines.size() == 1 && Said("the star map counts the cost again");
		}
	}
	Check(entries, "follow: a jump at the start of the star map's three functions, of the surface map's landing and of its test, and another target of the two calls before the payment: no trips, one line each");
	// The five functions whole: any byte, and the jumps of review 3 in the middle of them.
	const auto alone = [](std::uint32_t at2) {
		const Seat& own = seats::kSeats[seats::kTT5];
		for (std::uint32_t i = kRule_SiteAllowed; i <= kRule_SitePay; ++i) {
			if (at2 >= kRuleRows[i].At() && at2 < kRuleRows[i].At() + kRuleRows[i].byteCount) return true;
		}
		return at2 >= own.At() && at2 < own.At() + own.byteCount;
	};
	bool        whole = true;
	std::size_t bytesOf = 0, skipped = 0;
	for (const WholeCode& f : kRuleWholes) {
		for (std::uint32_t at2 = f.rva; at2 < f.rva + f.size; ++at2) {
			if (alone(at2)) {
				++skipped;
				continue;
			}
			++bytesOf;
			whole &= !plant(at2, { static_cast<std::uint8_t>(copy[at2] ^ 0x10) }).ok && g_lines.size() == 1 && Said("!!!! no trips to sites: ");
		}
		whole &= copy[f.rva + f.size] == 0xCC || copy[f.rva + f.size] == 0x48;  // the next one, or the space before it
	}
	std::snprintf(line, sizeof(line), "follow: each of the %zu bytes of the five functions that run the player's own trip, changed alone: no trips, one line", bytesOf);
	Check(whole && bytesOf == 0x889 + 0x71E + 0x905 + 0x78F + 0x90 - 29 && skipped == 29, line);
	bool middle = true;
	for (const std::uint32_t from : { 0x16BA621u, 0x16BA6E8u, 0x16BB6D0u, 0x16BB760u, 0x16BBE80u, 0x16BC160u, 0x16BC1B4u, 0x16BC211u, 0x1689390u, 0x17E2820u, 0x17E2826u }) {
		char way[64];
		std::snprintf(way, sizeof(way), ": at 0x%X it leads to other code, Mod.dll+0x10", from);
		middle &= !plant(from, rel(0xE9, from, kCave)).ok && g_lines.size() == 1 && Said("not understood");
		for (const auto& b : { far({ 0xFF, 0x25, 0, 0, 0, 0 }, foreign, {}), far({ 0x48, 0xB8 }, foreign, { 0xFF, 0xE0 }) }) {
			middle &= !plant(from, b).ok && g_lines.size() == 1 && Said("!!!! no trips to sites: ") && Said("not understood") && Said(way);
		}
	}
	Check(middle, "follow: a jump at each of the 11 places of review 3 in the middle of those functions: no trips, one line that names the place and the module");
	// The count of the fuel and the range, which runs for our trips too: any byte behind the first 16 is told, and nothing else.
	bool inside = true;
	for (std::uint32_t at2 = kRuleInside.rva + 16; at2 < kRuleInside.rva + kRuleInside.size; ++at2) {
		s = plant(at2, { static_cast<std::uint8_t>(copy[at2] ^ 0x10) });
		inside &= same(s) && s.changed == 1 && g_lines.size() == 1 && g_lines[0].starts_with("trips to sites follow a changed place: what the count of a course runs: the fuel and the range of each jump, 0x2110180 to 0x21105B9: its code is not the game's (");
	}
	// Where Starfield Engine Fixes' bNoGravJumpLimit writes: out of range, unexplored, too little fuel, each a verdict it makes 0.
	for (const auto& [rva, b] : { std::pair{ 0x21103EFu, std::vector<std::uint8_t>{ 0xB8, 0, 0, 0, 0 } }, { 0x211045Au, { 0x41, 0xBE, 0, 0, 0, 0 } }, { 0x211058Eu, { 0x41, 0xBE, 0, 0, 0, 0 } } }) {
		s = plant(rva, b);
		inside &= same(s) && s.changed == 1 && g_lines.size() == 1 && g_lines[0].ends_with("): it runs for our trips as for the star map's");
	}
	copy[0x21103F0] = copy[0x211045C] = copy[0x2110590] = 0;  // the three at once, as it does them
	s = follow();
	inside &= same(s) && s.changed == 1 && g_lines.size() == 1;
	copy[0x21103F0] = g_image[0x21103F0], copy[0x211045C] = g_image[0x211045C], copy[0x2110590] = g_image[0x2110590];
	s = plant(0x21103EF, far({ 0xFF, 0x25, 0, 0, 0, 0 }, foreign, {}));
	inside &= same(s) && s.changed == 1 && g_lines[0].ends_with(": at 0x21103EF it leads to other code, Mod.dll+0x10");
	inside &= copy[kRuleInside.rva + kRuleInside.size] == 0xCC;
	Check(inside, "follow: a change anywhere in the count of the fuel and the range: the trips go on, and one line says so, with the module when the change leads to one");
	// Our own seat in one of them, and another mod's call in its place.
	const Seat& own = seats::kSeats[seats::kTT5];
	const auto seat = [&](std::uintptr_t to) {  // through a jump, as from SFSE's branch pool
		const std::vector<std::uint8_t> jump = far({ 0xFF, 0x25, 0, 0, 0, 0 }, to, {});
		std::copy(jump.begin(), jump.end(), copy.begin() + kCave);
		const Steps r = plant(own.At(), rel(0xE8, own.At(), kCave));
		std::copy_n(g_image.begin() + kCave, jump.size(), copy.begin() + kCave);
		return r;
	};
	const bool mine = same(seat(g_own)) && g_lines.empty();
	const bool theirs = !seat(foreign).ok && g_lines.size() == 1 && Said("!!!! no trips to sites: the star map lands at 0x16BC5A6: bytes [E8 ") && Said("not understood: it calls other code, ");
	const bool cut = !plant(own.At(), { 0x90, 0x90, 0x90, 0x90, 0x90 }).ok && g_lines.size() == 1 && Said("the star map lands");
	Check(mine && theirs && cut, "follow: the star map's call of Land may lead to our own seat; to another mod's code or nowhere: no trips");
	Check(same(follow()) && copy == g_image, "follow: the copy is the exe again");

	// The ids, at data load.
	std::vector<std::uint8_t> ids = g_libBytes;
	bool                      all = travel::RulesInPlace(g_library, view, &Take);
	const auto                moved = [&](std::uint32_t id) {
		std::uint32_t rva = 0;
		std::memcpy(&rva, ids.data() + 96 + id * 4, 4);
		const std::uint32_t wrongRva = rva + 8;
		std::memcpy(ids.data() + 96 + id * 4, &wrongRva, 4);
		AddressLibrary lib;
		g_lines.clear();
		const auto        has = [id](const auto& r) { return r.id == id; };
		const std::size_t uses = static_cast<std::size_t>(std::count_if(std::begin(kRuleRows), std::end(kRuleRows), [&](const Seat& r) { return has(r) || r.targetId == id; }) + std::count_if(std::begin(kRuleRanges), std::end(kRuleRanges), has) + std::count_if(std::begin(kRuleWholes), std::end(kRuleWholes), has) + has(kRuleInside));
		all &= !lib.Load(ids.data(), ids.size(), kGameVersion) && !travel::RulesInPlace(lib, view, &Take) && g_lines.size() == uses;
		std::memcpy(ids.data() + 96 + id * 4, &rva, 4);
	};
	for (const Seat& r : kRuleRows) moved(r.id);
	for (const Range& r : kRuleRanges) moved(r.id);
	for (const WholeCode& f : kRuleWholes) moved(f.id);
	Check(all, "rules: each id that has moved is refused at data load, by every row, range and whole function that rests on it");
}

// The question before a landing from the orbit. Starfield Engine Fixes with bDisableFastTravelRestrictions, as its DLL does it: it finds
// the calls of 0x17E73D0 in the order of their addresses, wants nine, and redirects each through a jump of its own (FF 25, 14 bytes, in
// SFSE's branch pool) to one function that says yes. A failure stops it with the first ones done; we take every subset.
static void TestOrbitCalls()
{
	constexpr std::uint32_t   kCalls[] = { 0x154F5DC, 0x1551C33, 0x16866F1, 0x1686E10, 0x1689C9D, 0x168C56A, 0x16BA64D, 0x16EACD7, 0x210E28E };
	constexpr std::uint32_t   kOrbit = 0b11110, kStarMap = 1 << 6, kAll = 0x1FF, kStub = 14, kPool = 0x400;
	std::vector<std::uint8_t> copy = g_image;
	const auto                size = static_cast<std::uint32_t>(copy.size());
	copy.resize(size + kPool);  // the pool: near, and outside the exe
	const ImageView view{ copy.data(), size };
	const auto      at = [&](std::uint32_t rva) { return reinterpret_cast<std::uintptr_t>(copy.data()) + rva; };
	const auto      foreign = reinterpret_cast<std::uintptr_t>(&TestOrbitCalls);
	g_first = at(0x1000);
	g_last = at(0x3000000);
	g_code = foreign;
	g_stub = at(size);
	g_stubSize = kPool;
	const auto jump = [&](std::uint32_t from, std::uintptr_t to) {  // as at 0x30D6E of its DLL
		const std::uint8_t head[6] = { 0xFF, 0x25 };
		std::memcpy(copy.data() + from, head, 6);
		std::memcpy(copy.data() + from + 6, &to, 8);
	};
	const auto call = [&](std::uint32_t from, std::uint32_t to) {
		const std::int32_t d = static_cast<std::int32_t>(to) - static_cast<std::int32_t>(from) - 5;
		copy[from] = 0xE8;
		std::memcpy(copy.data() + from + 1, &d, 4);
	};
	const auto restore = [&] {
		for (const std::uint32_t c : kCalls) std::copy_n(g_image.begin() + c, 5, copy.begin() + c);
	};
	const auto follow = [&] {
		g_lines.clear();
		return travel::FollowRules(view, { &IsCode, &ModuleOf, &IsOurs }, &Take);
	};
	const auto lines = [](const char* start, const char* end) { return std::count_if(g_lines.begin(), g_lines.end(), [&](const std::string& l) { return l.starts_with(start) && l.ends_with(end); }); };
	constexpr const char* kYes = "trips to sites follow a changed place: ";
	constexpr const char* kNo = "!!!! no trips to sites: ";
	bool                  nine = false, subsets = true, all = true;
	int                   followed = 0;
	for (std::uint32_t i = 0; i < std::size(kCalls); ++i) all &= Target(kCalls[i], 5) == 0x17E73D0;
	for (std::uint32_t set = 0; set <= kAll; ++set) {
		for (std::uint32_t i = 0; i < std::size(kCalls); ++i) {
			if (set & (1u << i)) {
				jump(size + i * kStub, foreign);
				call(kCalls[i], size + i * kStub);
			}
		}
		const Steps         s = follow();
		const std::uint32_t orbit = set & kOrbit, star = (set & kStarMap) != 0;
		const auto          planted = static_cast<std::uint32_t>(__builtin_popcount(orbit));
		const bool          one = orbit == 0 || orbit == kOrbit;
		bool                good = s.ok == one && s.allowed == (star ? at(size + 6 * kStub) : at(0x17E73D0)) && s.changed == star + (one ? planted : 0) && s.add == at(0x2104FF0) && s.pay == at(0x210ED60) &&
		            s.answer == Steps::Answer::Asked && g_lines.size() == star + planted && lines(kYes, "]: it calls other code, Mod.dll+0x10") == static_cast<long>(s.changed) &&
		            lines(kNo, "]: it calls other code, Mod.dll+0x10, and the four calls for a landing from the orbit do not lead to the same") == (one ? 0 : static_cast<long>(planted));
		good &= !one || (orbit ? s.orbit >= at(size + kStub) && s.orbit < at(size + 5 * kStub) : s.orbit == at(0x17E73D0));
		subsets &= good;
		followed += s.ok;
		nine |= set == kAll && good && s.ok && s.changed == 5;
		restore();
	}
	Check(all && nine, "orbit: Starfield Engine Fixes without the travel limits, all nine calls of 0x17E73D0 planted, each through a jump of its own: followed, by the star map's course and by a landing from the orbit, five lines");
	Check(subsets && followed == 64, "orbit: each of the 512 subsets of those nine: followed while the four calls for a landing from the orbit agree, else no trips and a line for each changed one");

	bool lead = true, odd = true, bytes = true;
	for (std::uint32_t i = 1; i <= 4; ++i) call(kCalls[i], 0x2000100);  // at once, all to one place
	lead &= follow().orbit == at(0x2000100);
	jump(size, foreign);
	jump(size + kStub, at(size));
	jump(size + 2 * kStub, at(size + kStub));
	for (std::uint32_t i = 1; i <= 4; ++i) call(kCalls[i], size + (i % 3) * kStub);  // one, two and three jumps to the same function
	lead &= follow().ok && g_lines.size() == 4;
	jump(size, at(0x17E73D0));  // a mod that only passes on: the game's own answer
	restore();
	call(kCalls[1], size);
	const Steps on = follow();
	lead &= on.ok && on.changed == 1 && on.orbit == at(0x17E73D0);
	Check(lead, "orbit: the four calls agree when they end in the same code, over whatever jumps");
	jump(size, foreign);
	jump(size + kStub, at(0x2000100));
	jump(size + 2 * kStub, at(0x5000000));  // to where no code is
	jump(size + 3 * kStub, at(0x5000000));
	for (std::uint32_t i = 1; i <= 4; ++i) call(kCalls[i], size + (i == 3 ? kStub : 0));
	odd &= !follow().ok && g_lines.size() == 4 && Said(", Starfield.exe+0x1FFF100, and the four calls");
	for (std::uint32_t i = 1; i <= 4; ++i) call(kCalls[i], size + (2 + i % 2) * kStub);
	odd &= !follow().ok;
	for (std::uint32_t i = 1; i <= 4; ++i) call(kCalls[i], 0x5000000);
	odd &= !follow().ok && lines(kNo, "]: not understood") == 4;
	for (std::uint32_t i = 1; i <= 4; ++i) std::fill_n(copy.begin() + kCalls[i], 5, std::uint8_t{ 0x90 });  // what is in al then is nobody's answer
	odd &= !follow().ok && lines(kNo, "]: not understood") == 4;
	restore();
	for (std::uint32_t i = 1; i <= 4; ++i) {
		for (std::uint32_t b = 0; b < 5; ++b) {
			copy[kCalls[i] + b] ^= 0x10;
			bytes &= !follow().ok && g_lines.size() == 1 && g_lines[0].starts_with(kNo);
			copy[kCalls[i] + b] ^= 0x10;
		}
	}
	Check(odd && bytes, "orbit: four calls that end in different code, in none, or are gone, and each of their 20 bytes changed alone: no trips");
	Check(follow().ok && g_lines.empty(), "orbit: the copy is the exe again");
	g_stub = 0;
	g_stubSize = 64;
}

void TestRules()
{
	TestRuleCalls();
	TestFollow();
	TestOrbitCalls();
}
