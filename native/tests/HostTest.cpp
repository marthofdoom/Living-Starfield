// Runs on Linux, without the game (Docs/PLAN-DENSITY-CHANCES.md 8.1 items 1 to 4, Docs/PLAN-STARTER.md 12.1 item 1).
// Checks every row of Checks.cpp, of SeatTable.h and of the dev build's DevTable.cpp against Starfield.exe and the address library with the plugin's own code, and tests
// the plain logic: SettingLimits.h (against esm/ids.toml), PairWrite.h (a model with a reader and the engine's own
// writes), the fight counter, and the FrameGate and LoadWatch tests of marth Loot Fix, unchanged.
// The group rules are in HostTestSeats.cpp, the per-save file in HostTestSave.cpp.
#include "HostTest.h"

#include "Apply.h"
#include "Checks.h"
#include "ConsolePeek.h"
#include "DevTable.h"
#include "FrameGate.h"
#include "GroupRows.h"
#include "LoadWatch.h"
#include "PairWrite.h"
#include "Patch.h"
#include "SeatTable.h"
#include "SettingLimits.h"
#include "Version.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

using namespace ls;
using namespace swl;

static int g_failures = 0;

void Check(bool ok, const char* what)
{
	std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	g_failures += !ok;
}

static std::vector<std::uint8_t> ReadFile(const char* path)
{
	std::ifstream in(path, std::ios::binary);
	return { std::istreambuf_iterator<char>(in), {} };
}

template <class T>
static T Get(const std::vector<std::uint8_t>& data, std::size_t offset)
{
	T value{};
	if (offset + sizeof(T) <= data.size()) {
		std::memcpy(&value, data.data() + offset, sizeof(value));
	}
	return value;
}

// ---------------------------------------------------------------- the exe

std::vector<std::uint8_t>        g_image, g_libBytes;
AddressLibrary                   g_library;
static std::uint32_t             g_textStart = 0, g_textEnd = 0;

static std::uint32_t Rel32Target(std::uint32_t at, std::uint32_t length)
{
	return static_cast<std::uint32_t>(static_cast<std::int64_t>(at) + length + Get<std::int32_t>(g_image, at + length - 4));
}

// Every E8 or E9 rel32 in .text that lands on `target`.
static std::vector<std::uint32_t> CallersOf(std::uint32_t target)
{
	std::vector<std::uint32_t> out;
	for (std::uint32_t i = g_textStart; i + 5 <= g_textEnd; ++i) {
		if ((g_image[i] == 0xE8 || g_image[i] == 0xE9) && Rel32Target(i, 5) == target) {
			out.push_back(i);
		}
	}
	return out;
}

// 8-byte pointers to `target` anywhere in the image.
static int PointersTo(std::uint32_t target)
{
	std::uint8_t        bytes[8];
	const std::uint64_t address = 0x140000000ull + target;
	std::memcpy(bytes, &address, sizeof(bytes));
	int n = 0;
	for (auto at = g_image.begin(); (at = std::search(at, g_image.end(), std::begin(bytes), std::end(bytes))) != g_image.end(); ++at) {
		++n;
	}
	return n;
}

static bool BytesAt(std::uint32_t at, std::initializer_list<std::uint8_t> bytes) { return std::equal(bytes.begin(), bytes.end(), g_image.begin() + at); }

// The 23 release seats (Docs/PLAN-STARTER.md 4.1, 4.3, 5.2, 6.3, 6.6, 16.3; Docs/PLAN-ALPHA.md 2.1).
static void TestSeats(const AddressLibrary& library, const std::vector<std::uint8_t>& lib)
{
	using namespace seats;
	const ImageView view{ g_image.data(), static_cast<std::uint32_t>(g_image.size()) };
	char            line[400];
	for (const Seat& seat : kSeats) {
		Check(VerifySeat(seat, library, view, line, sizeof(line)), line);
	}
	// The table is the plan's, and the groups cover it once, in order.
	{
		const std::uint32_t at[kSeatCount] = { 0x1897535, 0x1897B19, 0x183C987, 0x184177A, 0x18417EF, 0x18B31BA, 0x18B1DCB, 0x18B9FF5, 0x18BA02B, 0x77DA3A, 0x77DA65, 0x18B9E88, 0x18AD67F,
			0x18AEDAA, 0x18BA947, 0x17BD0E6, 0x21125F5, 0x16D4C7A, 0x16D4F5F, 0x16BC5A6, 0x1A28E49, 0x1886327, 0x76E18A };
		const char* const   tag[kSeatCount] = { "R1 ", "R2 ", "SV1 ", "LD2 ", "LD1 ", "P1 ", "P2 ", "P3 ", "P4 ", "P5 ", "P6 ", "P7 ", "T2 ", "T3 ", "T4 ", "TT1 ", "TT2 ",
			"TT3 ", "TT4 ", "TT5 ", "TT6 ", "T5 ", "T1 " };
		bool                ok = kSeatCount == 23;
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			ok &= kSeats[i].At() == at[i] && std::strncmp(kSeats[i].name, tag[i], std::strlen(tag[i])) == 0 && kSeats[i].kind == Kind::CallSite &&
			      kSeats[i].byteCount == 5 && kSeats[i].bytes[0] == 0xE8 && kSeats[i].targetId != 0;
		}
		std::uint32_t next = 0;
		for (std::uint32_t g = 0; g < kGroupCount; ++g) {
			ok &= kGroups[g].first == next && kGroups[g].count > 0 && kGroups[g].needs <= g;  // Install goes through them in this order
			next += kGroups[g].count;
		}
		ok &= next == kSeatCount && kGroups[kGroup_Reset].count == 2 && kGroups[kGroup_Save].count == 3 && kGroups[kGroup_Save].needs == kGroup_Reset && kGroups[kGroup_Sites].count == 6 && kGroups[kGroup_SitesQuest].count == 1 &&
		      kGroups[kGroup_SitesQuest].needs == kGroup_Sites && kGroups[kGroup_Create].count == 3 && kGroups[kGroup_Travel].count == 6 && kGroups[kGroup_Land].count == 1 &&
		      kGroups[kGroup_Presence].count == 1 && kGroups[kGroup_Presence].needs == kGroup_Save;
		Check(ok, "release seats: the 23 call sites of the plans, in groups S-reset 2, S-save 3 (needs S-reset), S-sites 6, P7 (needs S-sites), S-create 3, S-travel 6, S-land 1, S-presence 1 (needs S-save)");
	}
	// Each callee is reached only through the seats (and the calls named here): direct callers counted, no pointer to any.
	{
		struct Callee
		{
			const char*                name;
			std::uint32_t              id, rva;
			std::vector<std::uint32_t> callers;
		};
		const Callee callees[] = {
			// The forms are released and the plugins loaded by the full reset (R1, R2); the others are the end of the game and its start.
			{ "release all forms", 46352, 0x593680, { 0x574292, 0x1897535 } },
			{ "load all plugins", 46376, 0x5994A0, { 0x1883DC9, 0x1897B19 } },
			{ "RemoveOne", 99840, 0x18B40B0, { 0x18B1DCB, 0x18B31BA, 0x18B9E88, 0x18B9FF5, 0x18BA02B } },  // P2 P1 P7 P3 P4
			{ "CanRemove", 83309, 0x1328C90, { 0x77DA3A, 0x77DA65, 0x18B40F5 } },                          // P5 P6, inside RemoveOne
			{ "QueueDelete", 62400, 0xAD80D0, { 0x77DB14, 0x18B4123 } },
			{ "CreateSite", 99802, 0x18AB8D0, { 0x18AD67F, 0x18AEDAA, 0x18BA947 } },  // T2 T3 T4
			{ "block creation", 99803, 0x18ABD60, { 0x76E18A } },                     // T1
			{ "SaveGame", 98623, 0x183C830, { 0x183C65D } },
			{ "SaveGame part 1", 98647, 0x18425D0, { 0x183C987 } },  // SV1
			{ "the serializer", 0, 0x1814050, { 0x183C9A0 } },
			{ "read the save", 98380, 0x1815620, { 0x184177A } },   // LD2
			{ "after-load work", 98652, 0x1844B30, { 0x18417EF } },  // LD1
			{ "the calendar's advance", 99158, 0x18778E0, { 0x95E3BF, 0x17BD0E6, 0x1884785, 0x1A27F90, 0x1A38CCB } },  // TT1 the second
			{ "the grav jump", 119839, 0x210D7B0, { 0x21125F5 } },  // TT2
			// The star map's trips are the player's alone: nothing else reaches them (TT3, TT4 inside the first, TT5).
			{ "a trip to a body", 94930, 0x16D48B0, { 0x16D3C91, 0x17BEF83, 0x210E19F } },
			{ "a trip inside a system, not flown", 97632, 0x17BED40, { 0x210E450 } },
			{ "a trip to another system, not flown", 119841, 0x210DFF0, { 0x210E8EE } },
			{ "a ship's course", 119842, 0x210E240, { 0x16BB97B, 0x16BC2D2, 0x17E07C8 } },
			// Trips to a place (TT6): the console, the edge of the area, the scanner, the star map twice, Papyrus.
			{ "a trip to a place", 102646, 0x1A28CD0, { 0xC50346, 0x1386F83, 0x15F653C, 0x16BC05D, 0x16D3CD2, 0x200881C } },
			{ "the star map's course", 94697, 0x16BBDE0, { 0x16BB8EE } },
		};
		for (const Callee& c : callees) {
			const auto found = CallersOf(c.rva);
			std::snprintf(line, sizeof(line), "%s 0x%X: exactly %zu direct caller(s), as listed, and no pointer to it", c.name, c.rva, c.callers.size());
			Check((c.id == 0 || library.Rva(c.id) == c.rva) && found == c.callers && PointersTo(c.rva) == 0, line);
		}
	}
	// The full reset (S-reset): the byte the frame job looks at is the one the reset itself reads and clears, and the setting that
	// makes "quit to the main menu" a full reset is on unless the player turns it off.
	Check(Rel32Target(0x189603D, 7) == kChecks[kData_MainObject].At() && Rel32Target(0x189752E, 7) == kChecks[kData_DataHandler].At() &&
	          Rel32Target(0x1897B12, 7) == kChecks[kData_DataHandler].At() && Rel32Target(0x189716B, 6) > 0x1897B19 && BytesAt(0x189753A, { 0x49, 0x8D, 0x8D, 0x00, 0x02, 0x00, 0x00, 0xE8 }) &&
	          kResetRanges[1].At() + kResetRanges[1].size == kSeats[kR1].At() && kResetRanges[2].At() + kResetRanges[2].size == kSeats[kR2].At(),
		"exe: the reset reads its request in the main object, skips R1 and R2 below 0x80, and hands the data handler to both");
	Check(library.Rva(21624) == 0x1B5960 && BytesAt(0x1B5964, { 0x41, 0xB8, 0x02, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x15 }) &&
	          std::strcmp(reinterpret_cast<const char*>(g_image.data() + Rel32Target(0x1B596A, 7)), "iForceLoadGameFreshStart:SaveGame") == 0,
		"exe: iForceLoadGameFreshStart:SaveGame is registered with 2");
	// What the thunks' argument lists and results rest on (Thunks.cpp).
	Check(BytesAt(0x18B40B0, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xF9, 0x48, 0x8B, 0x51, 0x10 }) &&
	          BytesAt(0x1328C90, { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8B, 0xEC }) && BytesAt(0x1328C9E, { 0x48, 0x8B, 0xF9 }) &&
	          BytesAt(0xAD80D0, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20 }),
		"RemoveOne(rcx: site record, form at +0x10), CanRemove(rcx: form) and QueueDelete start with the plan's bytes");
	Check(BytesAt(0x18425EC, { 0x48, 0x8B, 0xF1 }) && BytesAt(0x1815620, { 0x48, 0x8B, 0xC4, 0x44, 0x88, 0x48, 0x20, 0x44, 0x88, 0x40, 0x18, 0x48, 0x89, 0x50, 0x10, 0x48, 0x89, 0x48, 0x08 }) &&
	          BytesAt(0x1844B5E, { 0x44, 0x0F, 0xB6, 0xFA, 0x4C, 0x8B, 0xE1 }),
		"SV1's callee keeps rcx; LD2's stores r9b, r8b, rdx, rcx; LD1's keeps dl and rcx");
	Check(BytesAt(0x184177F, { 0x44, 0x0F, 0xB6, 0xF0, 0x88, 0x85, 0xC0, 0x06, 0x00, 0x00, 0x84, 0xC0, 0x74, 0x7D }) && BytesAt(0x1817821, { 0xB0, 0x01 }) &&
	          BytesAt(0x18B31BF, { 0x84, 0xC0 }) && BytesAt(0x18B9FFA, { 0x84, 0xC0 }) && BytesAt(0x18B9E8D, { 0x84, 0xC0 }) && BytesAt(0x77DA3F, { 0x84, 0xC0 }) &&
	          BytesAt(0x77DA6A, { 0x84, 0xC0 }),
		"LD2's caller tests al and skips LD1 on false; P1, P3, P5, P6 and P7's callers test al");
	Check(CallersOf(0x17BCED0).empty() && PointersTo(0x17BCED0) == 1 && Get<std::uint64_t>(g_image, 0x4CA9F18) == 0x1417BCED0,
		"the flight end is reached only as slot 4 of the table at 0x4CA9EF8");
	Check(BytesAt(0x210D7CC, { 0x48, 0x8B, 0xF9 }) && BytesAt(0x21125F2, { 0x48, 0x8B, 0xCB }) && BytesAt(0x21125FA, { 0xE9, 0x90, 0x01, 0x00, 0x00 }) &&
	          BytesAt(0x18778F6, { 0x48, 0x8B, 0xF1 }) && BytesAt(0x17BD0EB, { 0x48, 0x8B, 0x05 }),
		"TT2's callee keeps rcx and its result is not used; TT1's keeps rcx and its result is not used");
	Check(BytesAt(0x16D4C75, { 0x48, 0x8D, 0x54, 0x24, 0x70 }) && BytesAt(0x16D4F5B, { 0x48, 0x8D, 0x55, 0x10 }) && BytesAt(0x1A6783A, { 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF9 }) &&
	          BytesAt(0x16BC58A, { 0x89, 0x4C, 0x24, 0x28, 0x88, 0x44, 0x24, 0x20 }) && BytesAt(0x17DEC91, { 0x41, 0x8B, 0xD9, 0x4D, 0x8B, 0xE8, 0x8B, 0xFA }) &&
	          BytesAt(0x1A28E44, { 0x48, 0x8D, 0x54, 0x24, 0x30 }),
		"TT3, TT4 and TT6 pass two arguments, TT5 six, none a float");
	Check(BytesAt(0x16D3CC6, { 0x41, 0xB1, 0x01 }) && BytesAt(0x16BC050, { 0x41, 0xB1, 0x01 }) && BytesAt(0x15F652C, { 0x41, 0xB1, 0x01 }) && BytesAt(0x1386F73, { 0x41, 0xB1, 0x01 }) &&
	          BytesAt(0x200880E, { 0x45, 0x33, 0xC9 }),
		"a trip to a place names the player from the maps and the scanner (r9b = 1), not from Papyrus (0)");
	Check(BytesAt(0x210DCF1, { 0x4C, 0x89, 0x2D, 0x60, 0xC3, 0xE2, 0x03, 0x4C, 0x89, 0x2D, 0x51, 0xC3, 0xE2, 0x03 }) && BytesAt(0x1A23CB0, { 0x83, 0x4B, 0x50, 0x01 }) &&
	          Rel32Target(0x210DCCA, 7) == kRouteRows[kData_RoutePlayer].At() && Rel32Target(0x210DCF1, 7) == kRouteRows[kData_RouteEntries].At() &&
	          Rel32Target(0x21159BA, 7) == kRouteRows[kData_RoutePlayer].At() && Rel32Target(0x1A23C82, 7) == 0x5E6D6E8,
		"the jump of the player's ship leaves no route; an arrival sets bit 1 of the save manager's request word");
	// Travel time: the code of the rows names the globals of the rows, and the two settings are what they are called.
	{
		const auto name = [](std::uint32_t lea) { return reinterpret_cast<const char*>(g_image.data() + Rel32Target(lea, 7)); };
		Check(Rel32Target(0x210D9DC, 6) == kRouteRows[kData_RouteCount].At() && Rel32Target(0x210D9ED, 7) == kRouteRows[kData_RouteEntries].At() &&
		          Rel32Target(0x17BD0BB, 8) == kTravelRows[kData_FlightTimeScale].At() && Rel32Target(0x17BD0DF, 7) == kSpineRows[kData_SpineCalendar].At() &&
		          Rel32Target(0x17E2719, 7) == kTravelRows[kData_TravelPlayer].At() && Rel32Target(0x17E27F6, 5) == 0x17E2610 &&
		          Rel32Target(0x17DF2E7, 8) == kTravelRows[kData_SpaceTimeScale].At() && Rel32Target(0x82EC3, 7) + 8 == kTravelRows[kData_FlightTimeScale].At() &&
		          std::strcmp(name(0x82EBC), "fSpaceshipFarTravelTimePassedScale") == 0 && Rel32Target(0x8C763, 7) + 8 == kTravelRows[kData_SpaceTimeScale].At() &&
		          std::strcmp(name(0x8C75C), "fCalendarTimeScaleSpace") == 0 && Rel32Target(0x17BD0CF, 8) == dev::kRows[dev::kData_FlightMetres].At() &&
		          Rel32Target(0x1A20434, 6) == dev::kRows[dev::kData_NullTarget].At(),
			"travel time: route, calendar, player and the two settings are the globals the engine's own code uses");
	}
	// A changed byte or a moved id is refused, for every seat.
	{
		std::vector<std::uint8_t> copy = g_image, ids = lib;
		const ImageView           changed{ copy.data(), view.size };
		bool                      all = true;
		const auto                moved = [&](std::uint32_t id, const Seat& seat) {
			std::uint32_t rva = 0;
			std::memcpy(&rva, ids.data() + 96 + id * 4, 4);
			const std::uint32_t wrong = rva + 8;
			std::memcpy(ids.data() + 96 + id * 4, &wrong, 4);
			AddressLibrary other;
			all &= !other.Load(ids.data(), ids.size(), kGameVersion) && !VerifySeat(seat, other, view, line, sizeof(line));
			std::memcpy(ids.data() + 96 + id * 4, &rva, 4);
		};
		for (const Seat& seat : kSeats) {
			for (std::uint32_t b = 0; b < 5; ++b) {
				copy[seat.At() + b] ^= 0x10;
				all &= !VerifySeat(seat, library, changed, line, sizeof(line)) && std::strstr(line, "expected [");
				copy[seat.At() + b] ^= 0x10;
			}
			moved(seat.id, seat);
			moved(seat.targetId, seat);
		}
		Check(all, "every release seat is refused when one of its bytes differs or its id or its callee's id resolves elsewhere");
	}
	// Installing one group must not trip a later check: no other row or range covers a release seat.
	{
		bool clear = true;
		for (const Seat& seat : kSeats) {
			const auto apart = [&](std::uint32_t at, std::uint32_t size) { return at + size <= seat.At() || seat.At() + 5 <= at; };
			for (const Seat& s : kChecks) clear &= apart(s.At(), s.byteCount);
			for (const Range& r : kRanges) clear &= apart(r.At(), r.size);
			for (const Seat& s : dev::kRows) clear &= apart(s.At(), s.byteCount);
			for (const Range& r : dev::kDevRanges) clear &= apart(r.At(), r.size);
			for (const Seat& s : kSeats) clear &= &s == &seat || apart(s.At(), 5);
		}
		Check(clear, "no check row, range or other seat covers a release seat's bytes");
	}
}

static void TestExe(const char* exePath, const char* libPath)
{
	const auto exe = ReadFile(exePath);
	auto       lib = ReadFile(libPath);
	if (exe.size() < 0x1000 || lib.size() < 96) {
		Check(false, "cannot read the input files");
		return;
	}
	const auto pe = Get<std::uint32_t>(exe, 0x3C);
	const auto sections = Get<std::uint16_t>(exe, pe + 6);
	const auto optional = pe + 24;
	const auto imageSize = Get<std::uint32_t>(exe, optional + 56);
	g_image.assign(imageSize, 0);
	for (std::uint32_t i = 0; i < sections; ++i) {
		const auto header = optional + Get<std::uint16_t>(exe, pe + 20) + i * 40;
		const auto virtualSize = Get<std::uint32_t>(exe, header + 8);
		const auto rva = Get<std::uint32_t>(exe, header + 12);
		const auto rawSize = Get<std::uint32_t>(exe, header + 16);
		const auto raw = Get<std::uint32_t>(exe, header + 20);
		std::memcpy(g_image.data() + rva, exe.data() + raw, std::min(virtualSize, rawSize));
		if (std::memcmp(exe.data() + header, ".text", 6) == 0) {
			g_textStart = rva;
			g_textEnd = rva + virtualSize;
		}
	}
	const ImageView view{ g_image.data(), imageSize };

	AddressLibrary library;
	const char*    error = library.Load(lib.data(), lib.size(), kGameVersion);
	Check(!error, error ? error : "address library loads (format 5, 1.16.244.0)");
	g_libBytes = lib;
	g_library.Load(g_libBytes.data(), g_libBytes.size(), kGameVersion);

	char line[400];
	for (const Seat& seat : kChecks) {
		Check(VerifySeat(seat, library, view, line, sizeof(line)), line);
	}
	for (const Range& range : kRanges) {
		Check(VerifyRange(range, library, view, line, sizeof(line)), line);
	}
	for (const Seat& seat : dev::kRows) {
		Check(VerifySeat(seat, library, view, line, sizeof(line)), line);
	}
	for (const Range& range : dev::kDevRanges) {
		Check(VerifyRange(range, library, view, line, sizeof(line)), line);
	}
	Check(VerifyAll(library, view, nullptr, true) == 0, "VerifyAll: every release row passes");

	TestSeats(library, lib);

	// Each registration stub names the expected string and object: lea rdx, <name> and lea rcx, <object>.
	const std::uint32_t stubs[5] = { kRanges[kRange_RegMaxRequests].At(), kRanges[kRange_RegMinRequests].At(), kRanges[kRange_RegMaxPoints].At(),
		kRanges[kRange_RegMinPoints].At(), kRanges[kRange_RegPerScan].At() };
	for (int i = 0; i < 5; ++i) {
		const std::uint32_t leaRdx = stubs[i] + (i == 4 ? 12 : 10);
		const std::uint32_t leaRcx = leaRdx + 7;
		const SettingName&  s = kSettingNames[i];
		const bool          ok = Get<std::uint16_t>(g_image, leaRdx) == 0x8D48 && Get<std::uint16_t>(g_image, leaRcx) == 0x8D48 &&
		                Rel32Target(leaRdx, 7) == s.nameRva && std::strcmp(reinterpret_cast<const char*>(g_image.data() + s.nameRva), s.name) == 0 &&
		                Rel32Target(leaRcx, 7) == kChecks[s.object].At();
		std::snprintf(line, sizeof(line), "registration stub 0x%X names \"%s\" and the object 0x%X", stubs[i], s.name, kChecks[s.object].At());
		Check(ok, line);
	}
	// Both registration functions store the vtable 0x4AFA820 (lea rax, [rip + x]; mov [rcx], rax at 0x2D66CB / 0x2D660C).
	Check(Get<std::uint8_t>(g_image, 0x2D66CB) == 0x48 && Rel32Target(0x2D66CB, 7) == kSettingVtableRva && Rel32Target(0x2D660C, 7) == kSettingVtableRva &&
	          Rel32Target(stubs[0] + 24, 5) == 0x2D66A0 && Rel32Target(stubs[4] + 26, 5) == 0x2D65E0,
		"the u32 and f32 registrations (0x2D66A0, 0x2D65E0) store the vtable 0x4AFA820 and name +0x18, value +8");
	// The request count reads exactly the values we write: Max at 0x5E8F0B0, Min at 0x5E8F090 (object + 8).
	Check(Rel32Target(kRanges[kRange_ReadMax].At(), 6) == kChecks[kData_SettingMaxRequests].At() + 8 &&
	          Rel32Target(kRanges[kRange_ReadMin].At(), 6) == kChecks[kData_SettingMinRequests].At() + 8,
		"the request count reads Max at 0x5E8F0B0 and Min at 0x5E8F090 (setting object + 8)");

	// The dev seats: calls whose callers are exactly these.
	const auto callers = [&](std::uint32_t t) { return CallersOf(t); };
	Check(callers(0x18AD7A0) == std::vector<std::uint32_t>{ 0x18ACC1A }, "the request count 0x18AD7A0 has one caller, 0x18ACC1A in block creation (T4b)");
	Check(callers(0x18AB8D0) == (std::vector<std::uint32_t>{ 0x18AD67F, 0x18AEDAA, 0x18BA947 }), "CreateSite 0x18AB8D0 has three callers: T2, T3, T4");
	// T5 and the landing call (Docs/PLAN-LANDING.md). T5 sees every drain: one rel32 reference, and no 8-byte
	// pointer to the drain anywhere in the image.
	Check(callers(0x1EA3130) == std::vector<std::uint32_t>{ 0x1886327 }, "the console queue drain 0x1EA3130 has one caller, 0x1886327 in the pass (T5)");
	Check(PointersTo(0x1EA3130) == 0, "no pointer to the console queue drain 0x1EA3130 in the image");
	Check(callers(0x17DEC70) == (std::vector<std::uint32_t>{ 0xC68FD9, 0xC7BEE1, 0x155ED0A, 0x155EE45, 0x1689434, 0x16BC5A6, 0x17C6BCA }),
		"Land 0x17DEC70 has the seven callers of the plan: cow, the lop body, ship HUD land, lopm, the star map (two), the same-body reload");
	const auto row = [](std::uint32_t i) { return dev::kRows[i].At(); };
	const auto land = [](LandRow i) { return kLandRows[i].At(); };
	// The data rows are the globals the checked code uses: rip-relative operands inside the ranges and calls below.
	Check(Rel32Target(0x17DEE54, 7) == land(kData_LandPlanetState) && Rel32Target(0x17DEE63, 6) == land(kData_NullCellHandle) &&
	          Rel32Target(0x17DF155, 7) == land(kData_LandPlayer) && Rel32Target(0x17C68BD, 7) == land(kData_LandPlanetState),
		"Land reads the planet state, the null cell handle and the player from the rows' addresses");
	Check(Rel32Target(0x1827FF8, 7) == row(dev::kData_PlanetContent) && Rel32Target(0x1827FFF, 5) == 0x18B2CB0 && Rel32Target(0x18B2D2D, 5) == 0x18B1B40,
		"the planet content wait (+0x348, +0x34C) runs on the object at the planet content row's address");
	Check(Rel32Target(0xC68FD9, 5) == land(kFn_Land) && Rel32Target(0x17DEE5B, 5) == 0x78B030 && Rel32Target(0x78B080, 5) == 0x22CC3D0 &&
	          Rel32Target(0x17DF168, 5) == 0x1A67830 && Rel32Target(0x1886320, 7) == land(kData_ConsoleObject),
		"cow -> Land -> the planet setter -> the write lock; Land -> the travel request; the drain runs on the console object");
	// The bootstrap save's file: <My Games folder><sLocalSavePath><name>.sfs, for the save (0x183C830) and for the console's
	// load (0xC8A5D0) alike.
	Check(Rel32Target(0x183A77C, 7) == kSaveRows[kData_MyGamesFolder].At() && Rel32Target(0x183A789, 7) == kSaveRows[kData_LocalSavePath].At() &&
	          Rel32Target(0x183C942, 5) == 0x183A740 && Rel32Target(0xC8A664, 5) == 0x183A740 && Rel32Target(0x183C925, 7) == 0x4CAEF14 &&
	          std::strcmp(reinterpret_cast<const char*>(g_image.data() + 0x4CAEF14), ".sfs") == 0,
		"a save and the console load both name <My Games folder><sLocalSavePath><name>.sfs from the rows' addresses");
	// The site check: CreateSite's 16 bytes reach the name "Lat...Lon..." and the registration of the instance; the game places
	// such a pair with 0x78D370; the console queue drain walks the attached cells; a cell's overlay; the ref's 3D.
	{
		const std::uint8_t keepsR9[] = { 0x4D, 0x8B, 0xF1, 0x4D, 0x8B, 0xE8 };  // 0x18AB8F6: mov r14, r9; mov r13, r8
		const std::uint8_t keepsR8[] = { 0x4D, 0x8B, 0xF0, 0x48, 0x8B, 0xF2 };  // 0xAD066F: mov r14, r8; mov rsi, rdx
		Check(std::memcmp(g_image.data() + 0x18AB8F6, keepsR9, sizeof(keepsR9)) == 0 && std::memcmp(g_image.data() + 0xAD066F, keepsR8, sizeof(keepsR8)) == 0 &&
		          Rel32Target(0x18ABA7E, 5) == 0xAD0650 && Rel32Target(0xAD069D, 5) == 0xAD55B0 && Rel32Target(0xAD5632, 7) == 0x4B91498 &&
		          std::strcmp(reinterpret_cast<const char*>(g_image.data() + 0x4B91498), "Lat%s%i%06iLon%s%i%06i") == 0,
			"CreateSite's 16 bytes name the instance: \"Lat%s%i%06iLon%s%i%06i\" of the double at +8, then of the one at +0");
	}
	Check(Rel32Target(0x141CE3E, 7) == land(kData_LandPlanetState) && Rel32Target(0x141CE66, 5) == row(dev::kFn_PlaceOnPlanet) &&
	          Rel32Target(0x78D3E8, 5) == 0x96EB90 && Rel32Target(0x78D3F8, 5) == 0x96EB90 && Rel32Target(0x78D489, 5) == 0x99FF50,
		"0x78D370(planet state, out, {lon, lat}): both points through the same grid function; the height from the terrain 0x99FF50");
	Check(Rel32Target(0x1EA338B, 7) == row(dev::kData_TES) && Rel32Target(0x1EA3392, 5) == row(dev::kFn_ForEachCell) &&
	          Rel32Target(0xAD347C, 5) == row(dev::kFn_OverlayAt),
		"the console queue drain walks the attached cells of the TES row's object; the game's cell test asks the overlay function");
	{
		// The Papyrus registration: lea r9, <function>; lea rdx, "Is3DLoaded"; the ref's own function (+0x560) reads +0xB8.
		Check(Rel32Target(0x20886E0, 7) == row(dev::kFn_Is3DLoaded) && std::strcmp(reinterpret_cast<const char*>(g_image.data() + Rel32Target(0x20886EE, 7)), "Is3DLoaded") == 0,
			"Is3DLoaded is the Papyrus function of that name");
	}
	{
		const Seat&  t5 = seats::kSeats[seats::kT5];
		const Range& before = kLandRanges[0];
		Check(t5.At() == 0x1886327 && t5.targetRva == 0x1EA3130 && before.At() + before.size == t5.At() && BytesAt(0x188632C, { 0xE8, 0xBF, 0xC3, 0xF2, 0xFF }) &&
		          ((t5.At() + 1) & ~63u) == 0x1886300 && ((t5.At() + 4) & ~63u) == 0x1886300,
			"T5 is at 0x1886327, right behind the pass's checked drain range, and its result is not used; its rel32 lies in the cache line 0x1886300");
	}
	// The markers: the functions of the rows are the Papyrus natives of those names, and each takes its marker's data from 0x50A840.
	{
		const auto native = [&](std::uint32_t function, const char* name) {
			// lea r9, <function> (4C 8D 0D), and within the next bytes lea rdx, "<name>" (48 8D 15).
			for (std::uint32_t at = 0x1F00000; at < 0x2100000; ++at) {
				if (g_image[at] == 0x4C && g_image[at + 1] == 0x8D && g_image[at + 2] == 0x0D && Rel32Target(at, 7) == function) {
					for (std::uint32_t k = at + 7; k < at + 32; ++k) {
						if (g_image[k] == 0x48 && g_image[k + 1] == 0x8D && g_image[k + 2] == 0x15 && std::strcmp(reinterpret_cast<const char*>(g_image.data() + Rel32Target(k, 7)), name) == 0) {
							return true;
						}
					}
				}
			}
			return false;
		};
		Check(native(kMarkerRows[kFn_ShowMarker].At(), "SetMarkerVisibleOnStarMap") && native(kMarkerRows[kFn_AllowTravel].At(), "EnableFastTravel") &&
		          native(kMarkerRows[kFn_DiscoverMarker].At(), "SetMarkerDiscovered") && !native(kMarkerRows[kFn_DiscoverMarker].At(), "EnableFastTravel"),
			"the marker functions are the Papyrus natives SetMarkerVisibleOnStarMap, EnableFastTravel and SetMarkerDiscovered");
		Check(Rel32Target(0x208045E, 5) == kSiteRows[kFn_MarkerData].At() && Rel32Target(0x2080598, 5) == kSiteRows[kFn_MarkerData].At() &&
		          Rel32Target(0x206C43C, 5) == kSiteRows[kFn_MarkerData].At() && Rel32Target(0x206C4CF, 5) == 0x1A1C890 && Rel32Target(0x18BBC9B, 5) == kSiteRows[kFn_MarkerData].At(),
			"each stores into the marker data the ledger reads; only EnableFastTravel sends the maps' event");
	}
	// Every new row and range is refused when one of its bytes differs or its id resolves elsewhere.
	{
		std::vector<std::uint8_t> copy = g_image;
		const ImageView           changed{ copy.data(), imageSize };
		bool                      all = true;
		int                       n = 0;
		for (std::uint32_t i = 0; i < dev::kRowCount; ++i) {
			for (std::uint32_t b = 0; b < dev::kRows[i].byteCount; ++b, ++n) {
				copy[row(i) + b] ^= 0x10;
				all &= !VerifySeat(dev::kRows[i], library, changed, line, sizeof(line));
				copy[row(i) + b] ^= 0x10;
			}
		}
		for (const Range& range : dev::kDevRanges) {
			for (std::uint32_t b = 0; b < range.size; ++b, ++n) {
				copy[range.At() + b] ^= 0x10;
				all &= !VerifyRange(range, library, changed, line, sizeof(line));
				copy[range.At() + b] ^= 0x10;
			}
		}
		std::snprintf(line, sizeof(line), "dev rows and ranges: each of their %d bytes, changed alone, is refused", n);
		Check(all && n > 800, line);
		all = true;
		std::vector<std::uint8_t> ids = lib;
		const auto                moved = [&](std::uint32_t id, const auto& verify) {
            std::uint32_t rva = 0;
            std::memcpy(&rva, ids.data() + 96 + id * 4, 4);
            const std::uint32_t wrong = rva + 8;
            std::memcpy(ids.data() + 96 + id * 4, &wrong, 4);
            AddressLibrary other;
            all &= !other.Load(ids.data(), ids.size(), kGameVersion) && !verify(other);
            std::memcpy(ids.data() + 96 + id * 4, &rva, 4);
		};
		for (std::uint32_t i = 0; i < dev::kRowCount; ++i) {
			moved(dev::kRows[i].id, [&](const AddressLibrary& l) { return VerifySeat(dev::kRows[i], l, view, line, sizeof(line)); });
		}
		for (const Range& range : dev::kDevRanges) {
			moved(range.id, [&](const AddressLibrary& l) { return VerifyRange(range, l, view, line, sizeof(line)); });
		}
		Check(all, "every dev row and range is refused when its address library id resolves elsewhere");
	}
	// CreateSite saves rdx and r9 as integers at entry and reads no float register before them.
	const std::uint8_t createSiteEntry[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x4C, 0x89, 0x4C, 0x24, 0x20, 0x48, 0x89, 0x54, 0x24, 0x10 };
	Check(std::memcmp(g_image.data() + 0x18AB8D0, createSiteEntry, sizeof(createSiteEntry)) == 0,
		"CreateSite entry stores rbx, r9, rdx (integer arguments; the thunk forwards 11 pointer-sized ones)");
	// No row of ours touches Engine Fixes' vtable slot or marth Loot Fix's main-loop seat.
	bool       clear = true;
	const auto free = [](const Seat& s) { return !patch::TouchesForbiddenSlot(s.At(), 5) && !(s.At() < 0x1888504 + 5 && 0x1888504 < s.At() + 5); };
	clear &= std::all_of(std::begin(dev::kRows), std::end(dev::kRows), free) && std::all_of(std::begin(seats::kSeats), std::end(seats::kSeats), free);
	Check(clear, "no seat, release or dev, touches 0x4CB9BE8 (Starfield Engine Fixes) or 0x1888504 (marth Loot Fix S10)");
	// Atomic windows: every seat's changed bytes lie in one 8-byte window inside one 64-byte line, so ReplaceBytes installs
	// and undoes each with one locked compare-exchange. Install writes E8 rel32 over E8 rel32 (BuildRelative 0xE8), so the
	// changed span is at most the rel32: checked for the worst case (every rel32 byte differs) and for real branch-pool
	// targets on both sides. T2 (0x18AD67F) crosses 0x18AD680 with its E8 only; its rel32 0x18AD680-0x18AD683 is one
	// aligned dword. The image base is 64 KB aligned, so an RVA's place in its line is the address's.
	{
		const auto covered = [](std::uintptr_t from, std::size_t count) {
			const std::uintptr_t w = patch::AtomicWindow(from, count);
			return w != ~std::uintptr_t{ 0 } && w <= from && from + count <= w + 8 && (w & ~63ull) == ((w + 7) & ~63ull);
		};
		bool              all = true;
		std::vector<Seat> every(std::begin(seats::kSeats), std::end(seats::kSeats));
		every.insert(every.end(), dev::kRows, dev::kRows + dev::kSeatCount);
		for (const Seat& seat : every) {
			const std::uintptr_t at = 0x140000000ull + seat.At();
			bool                 ok = seat.bytes[0] == 0xE8;
			std::uint8_t         worst[patch::kPatchSize];
			std::memcpy(worst, seat.bytes, sizeof(worst));
			for (int k = 1; k < 5; ++k) {
				worst[k] ^= 0xFF;
			}
			std::size_t first = 0;
			std::size_t count = patch::ChangedSpan(seat.bytes, worst, patch::kPatchSize, first);
			ok &= first == 1 && count == 4 && covered(at + first, count);
			for (const std::int64_t d : { -0x7FFF0000ll, -0x10000ll, 0x10000ll, 0x7FFF0000ll }) {
				std::uint8_t real[patch::kPatchSize];
				ok &= patch::BuildRelative(real, 0xE8, at, static_cast<std::uint64_t>(static_cast<std::int64_t>(at) + d));
				count = patch::ChangedSpan(seat.bytes, real, patch::kPatchSize, first);
				ok &= count > 0 && first >= 1 && first + count <= 5 && covered(at + first, count);
			}
			std::snprintf(line, sizeof(line), "seat %s at 0x%X: E8 rel32, changed bytes 0x%X-0x%X inside one atomic window (line 0x%X)", seat.name,
				seat.At(), seat.At() + 1, seat.At() + 4, (seat.At() + 1) & ~63u);
			Check(ok, line);
			all &= ok;
		}
		std::size_t first = 9;
		const std::uint8_t x[5] = { 1, 2, 3, 4, 5 }, y[5] = { 1, 9, 3, 9, 5 }, z[5] = { 9, 2, 3, 4, 9 };
		Check(patch::ChangedSpan(x, x, 5, first) == 0 && patch::ChangedSpan(x, y, 5, first) == 3 && first == 1 && patch::ChangedSpan(x, z, 5, first) == 5 &&
		          first == 0,
			"ChangedSpan: equal bytes trimmed at both ends, none changed gives 0, an inner equal byte is kept");
		const std::uintptr_t t2 = 0x140000000ull + seats::kSeats[seats::kT2].At();
		Check(all && every.size() == 24 && seats::kSeats[seats::kT2].At() == 0x18AD67F && patch::AtomicWindow(t2, patch::kPatchSize) == ~std::uintptr_t{ 0 } &&
		          patch::AtomicWindow(t2 + 1, 4) == t2 + 1,
			"every seat's changed bytes lie in one atomic window; T2's full 5 bytes have none (they cross 0x18AD680), its rel32 is the aligned qword 0x18AD680");
	}

	// Wrong input is refused.
	{
		ImageView changed = view;
		std::vector<std::uint8_t> copy = g_image;
		copy[kChecks[kFn_LookupFormByID].At() + 2] ^= 1;
		changed.base = copy.data();
		Check(!VerifySeat(kChecks[kFn_LookupFormByID], library, changed, line, sizeof(line)) && std::strstr(line, "REFUSED"), line);
		copy[kRanges[kRange_ReadMax].At()] ^= 1;
		Check(VerifyAll(library, changed, nullptr, true) == 2, "VerifyAll: two changed bytes, two refusals");
		AddressLibrary bad;
		std::vector<std::uint8_t> lib2 = lib;
		std::uint32_t             wrong = 0x5DE3B1;
		std::memcpy(lib2.data() + 96 + 47401 * 4, &wrong, 4);
		bad.Load(lib2.data(), lib2.size(), kGameVersion);
		Check(!VerifySeat(kChecks[kFn_LookupFormByID], bad, view, line, sizeof(line)), "an id that resolves elsewhere is refused");
		const std::uint16_t other[4] = { 1, 16, 242, 0 };
		Check(bad.Load(lib.data(), lib.size(), other) != nullptr, "an address library for another game version is refused");
	}
}

// ---------------------------------------------------------------- SettingLimits.h against esm/ids.toml

static std::string Unquote(std::string v)
{
	const auto hash = v.find('#');
	if (v.find('"') == std::string::npos && hash != std::string::npos) {
		v = v.substr(0, hash);
	}
	while (!v.empty() && (v.back() == ' ' || v.back() == '\r' || v.back() == '\t')) {
		v.pop_back();
	}
	if (v.size() >= 2 && v.front() == '"') {
		v = v.substr(1, v.find('"', 1) - 1);
	}
	return v;
}

static void TestIds(const char* idsPath)
{
	std::ifstream                                   in(idsPath);
	std::vector<std::map<std::string, std::string>> options;
	std::string                                     line;
	bool                                            inOption = false;
	while (std::getline(in, line)) {
		if (line.rfind("[[option]]", 0) == 0) {
			options.emplace_back();
			inOption = true;
			continue;
		}
		if (!line.empty() && line[0] == '[') {
			inOption = false;
			continue;
		}
		const auto eq = line.find(" = ");
		if (inOption && eq != std::string::npos && line[0] != '#') {
			options.back()[line.substr(0, eq)] = Unquote(line.substr(eq + 3));
		}
	}
	// The yes/no option is the last of SettingLimits.h; in ids.toml, by its id, it stands before those of stage A.
	std::stable_partition(options.begin(), options.end(), [](auto& o) { return o["kind"] != "bool"; });
	const bool yesNo = options.size() == limits::kOptionCount + 1 && options.back()["kind"] == "bool" && options.back()["edid"] == limits::kTravelTimeName &&
	                   std::stoul(options.back()["id"], nullptr, 0) == limits::kTravelTimeOption && options.back()["default"] == "true";
	Check(yesNo && std::count_if(options.begin(), options.end(), [](auto& o) { return o["kind"] == "numeric"; }) == limits::kOptionCount,
		"esm/ids.toml lists 14 numeric options and LS_TravelTime, yes by default, as SettingLimits.h");
	for (std::size_t i = 0; i < options.size() && i < limits::kOptionCount; ++i) {
		auto&                 o = options[i];
		const limits::Option& l = limits::kOptions[i];
		char                  what[200];
		std::snprintf(what, sizeof(what), "ids.toml == SettingLimits.h for %s (id, min, max, step, default, retired)", l.edid);
		Check(o["edid"] == l.edid && std::stoul(o["id"], nullptr, 0) == l.local && std::stof(o["min"]) == l.min && std::stof(o["max"]) == l.max &&
		          std::stof(o["step"]) == l.step && std::stof(o["default"]) == l.def && (o["retired"] == "true") == l.retired,
			what);
		if (i >= limits::kOpt_Chance0 && i < limits::kOpt_Chance0 + 9) {
			std::snprintf(what, sizeof(what), "ids.toml glob of %s == SettingLimits.h (%06X %s)", l.edid, limits::kChanceGlobals[i - limits::kOpt_Chance0],
				limits::kChanceNames[i - limits::kOpt_Chance0]);
			Check(std::stoul(o["glob"], nullptr, 0) == limits::kChanceGlobals[i - limits::kOpt_Chance0] && o["target"] == limits::kChanceNames[i - limits::kOpt_Chance0],
				what);
		}
	}
	if (options.size() >= 3) {
		Check(std::stoul(options[1]["glob"], nullptr, 0) == limits::kGlobalSpacingStandard && std::stoul(options[2]["glob"], nullptr, 0) == limits::kGlobalSpacingPOI,
			"ids.toml spacing globals == SettingLimits.h");
	}
}

static void TestLimits()
{
	using namespace limits;
	for (const Option& o : kOptions) {
		bool ok = Snap(o, o.min).value == o.min && Snap(o, o.min).exact && Snap(o, o.max).value == o.max && Snap(o, o.max).exact &&
		          Snap(o, o.min - 3 * o.step).value == o.min && !Snap(o, o.min - 3 * o.step).exact && Snap(o, o.max + 1000).value == o.max &&
		          Snap(o, o.def).value == o.def && Snap(o, NAN).value == o.def && !Snap(o, NAN).exact &&
		          std::fmod(o.min, o.step) == 0 && std::fmod(o.def - o.min, o.step) == 0;
		for (float v = o.min; v <= o.max; v += o.step) {
			ok &= Snap(o, v).exact && Snap(o, v + o.step * 0.3f).value == v && !Snap(o, v + o.step * 0.3f).exact;
		}
		char what[160];
		std::snprintf(what, sizeof(what), "limits %s: min, max, off step, out of range, not a number", o.edid);
		Check(ok, what);
	}
	bool all = true;
	for (std::uint32_t n = 4; n <= 10; ++n) {
		float v[kOptionCount];
		for (std::uint32_t i = 0; i < kOptionCount; ++i) v[i] = kOptions[i].def;
		v[kOpt_SitesPerBlock] = static_cast<float>(n);
		const Targets t = Compute(v);
		all &= t.maxRequests == 10 && t.minRequests == 8 && t.maxPoints == 30 && t.perScan == 8.0f;
	}
	Check(all && kRequestsFull == 10, "limits: 10 requests per block (Min 8, points 30, per scan 8.0), whatever the retired option says");
	Check(StoredChance(90, 1.1) == 98 && StoredChance(90, 1.0) == 89 && StoredChance(5, 1.0) == 4 && StoredChance(100, 1.1) == 98 && StoredChance(0, 1.0) == 0,
		"limits: chance 90 x 1.1 -> stored 98; 90 -> 89; 5 -> 4; never 99 or more, never below 0");
	bool never = true;
	for (float p = 0; p <= 200; p += 0.5f) {
		for (double b : { 1.0, 1.05, 1.1, 2.0 }) {
			const float s = StoredChance(p, b);
			never &= s >= 0 && s <= 98;
		}
	}
	Check(never, "limits: no stored chance outside 0 to 98 for any percent and boost");
	// The rounding rule: a half rounds up. Every step 5..90 at boost 1.1, with the boost computed three ways, against the
	// integer (p x 11 + 5) / 10 (exact half-up), capped at 99, minus 1.
	bool halfUp = true;
	for (int p = 0; p <= 100; ++p) {
		const long exact = std::min(99L, std::max(1L, static_cast<long>((p * 11 + 5) / 10)));
		for (double b : { 1.1, 1.0 + 0.1, 11.0 / 10.0, static_cast<double>(1.1f) }) {
			halfUp &= StoredChance(static_cast<float>(p), b) == static_cast<float>(exact - 1);
		}
	}
	Check(halfUp && StoredChance(85, 1.1) == 93 && StoredChance(5, 1.1) == 5 && StoredChance(15, 1.1) == 16 && StoredChance(25, 1.1) == 27,
		"limits: rounding rule half up: 85 x 1.1 = 93.5 -> 94 (stored 93), 5.5 -> 6, 16.5 -> 17, 27.5 -> 28; every percent 0..100 at boost 1.1 "
		"(three ways to compute 1.1) equals (p x 11 + 5) / 10");
	const Targets d = Defaults();
	const float   esm[9] = { 24, 34, 69, 34, 59, 84, 49, 74, 89 };
	Check(d.maxRequests == 10 && d.minRequests == 8 && d.maxPoints == 30 && d.perScan == 8.0f && d.spacingStandard == 300 && d.spacingPOI == 400 &&
	          std::equal(std::begin(esm), std::end(esm), d.chance),
		"limits: the default options ask for exactly the ESM overrides (10, 8, 30, 8.0, 300, 400; 24 .. 89): a default setup writes nothing");
	{
		// marth 2026-12-22: High 70 / 85 / 90, Low and Medium 25/35, 35/60, 50/75. With the later 1.1 boost the High tiers
		// give 77, 94 (93.5 rounded up) and 99 (stored 98).
		float v[kOptionCount];
		for (std::uint32_t i = 0; i < kOptionCount; ++i) v[i] = kOptions[i].def;
		const Targets b = Compute(v, 1.1);
		const float   want[9] = { 27, 38, 76, 38, 65, 93, 54, 82, 98 };  // 27.5, 38.5, 77, 38.5, 66, 93.5, 55, 82.5, 99
		const float   def[9] = { 25, 35, 70, 35, 60, 85, 50, 75, 90 };
		bool          ok = std::equal(std::begin(want), std::end(want), b.chance);
		for (int i = 0; i < 9; ++i) ok &= kOptions[kOpt_Chance0 + i].def == def[i];
		Check(ok, "limits: chance defaults 25/35/70, 35/60/85, 50/75/90; at boost 1.1 High gives 77, 94, 99 (stored 76, 93, 98), the rest half up");
	}
}

// ---------------------------------------------------------------- PairWrite.h model

struct Model
{
	Pair          mem{};
	PairWriter    w{ limits::kPairWaitFrames, limits::kPairWaitMs };
	std::uint64_t frame = 0, ms = 1000;
	std::uint64_t lastEngineFrame = 0, lastEngineMs = 0;
	bool          engineWrote = false;
	bool          loaded = false;  // a load ran: the job calls apply::OnLoaded (StartWait) before the forced poll
	bool          ok = true;
	int           stores = 0;
	// Rule 7: frame and time of our last store by rule 4 or 5.
	bool          haveOur = false;
	std::uint64_t ourFrame = 0, ourMs = 0;
	// A reader that loaded Max may hold it for anything less than the wait. Every Max value that was overwritten, with
	// the frame and time it was overwritten: a Min we store while such a value may still be held must be below it.
	struct Held
	{
		std::uint32_t max;
		std::uint64_t frame, ms;
	};
	std::vector<Held> held;
	int               ruleSevenFails = 0, heldFails = 0;

	void MaxChanged(std::uint32_t old)
	{
		held.push_back({ old, frame, ms });
	}
	bool MayHold(const Held& h) const { return frame - h.frame < limits::kPairWaitFrames || ms - h.ms < limits::kPairWaitMs; }

	void Engine(bool max, std::uint32_t v)
	{
		if (max && mem.max != v) MaxChanged(mem.max);
		(max ? mem.max : mem.min) = v;
		engineWrote = true;
		lastEngineFrame = frame;
		lastEngineMs = ms;
	}

	// One gated run. Checks every state our store leaves and every pair a reader can make across it.
	PairWriter::Action Turn(Pair target, bool armed = false)
	{
		++frame;
		ms += 16;
		if (loaded) {
			loaded = false;
			w.OnLoad(frame, ms);
		}
		const Pair before = mem;
		const auto s = w.Decide(mem, target, armed, frame, ms);
		switch (s.action) {
		case PairWriter::Action::StoreMax:
		case PairWriter::Action::StoreMin:
			// rule 7: at least the wait after our previous store by rule 4 or 5
			if (haveOur && (frame - ourFrame < limits::kPairWaitFrames || ms - ourMs < limits::kPairWaitMs)) {
				ok = false;
				++ruleSevenFails;
			}
			haveOur = true;
			ourFrame = frame;
			ourMs = ms;
			if (s.action == PairWriter::Action::StoreMax) {
				if (mem.max != s.value) MaxChanged(mem.max);
			} else {
				// a reader holding an older Max pairs it with this Min
				for (const Held& h : held) {
					if (MayHold(h) && s.value >= h.max) {
						ok = false;
						++heldFails;
					}
				}
			}
			(s.action == PairWriter::Action::StoreMax ? mem.max : mem.min) = s.value;
			++stores;
			ok &= mem.min < mem.max;                         // the state the store leaves
			ok &= mem.min < before.max && before.min < mem.max;  // a reader: Max before, Min after (and the other way)
			// rule 8: no store of ours less than the wait after a write by someone else
			ok &= !engineWrote || (frame - lastEngineFrame >= limits::kPairWaitFrames && ms - lastEngineMs >= limits::kPairWaitMs);
			break;
		case PairWriter::Action::Repair: {
			const Pair mid = s.maxFirst ? Pair{ before.min, target.max } : Pair{ target.min, before.max };
			const bool anyValid = target.min < before.max || target.max > before.min;
			ok &= !anyValid || mid.min < mid.max;
			if (mem.max != target.max) MaxChanged(mem.max);  // rule 3 is exempt from the wait (the state was already invalid)
			mem = target;
			ok &= mid.max > mem.min || !anyValid;  // a reader: Max of the middle state, Min after
			++stores;
			break;
		}
		default:
			break;
		}
		ok &= !armed || s.action == PairWriter::Action::None;
		return s.action;
	}

	bool RunTo(Pair target, int turns)
	{
		for (int i = 0; i < turns; ++i) {
			Turn(target);
			if (mem == target && !w.Waiting()) {
				return true;
			}
		}
		return mem == target;
	}
};

static void TestPairWrite()
{
	const auto P = [](std::uint32_t n) { return Pair{ n - 2, n }; };
	const std::uint32_t lo = 4, hi = 10;
	// Every ordered pair of N, a load (the engine's reset to Max 3, Min 2, then the plugin values 10, 8 in either record
	// order) placed at every point of the run, the plugin values at several distances after the reset. The load is seen
	// at the next run (LoadWatch), as in the game. Not modelled, because nothing can see it: a foreign write that puts
	// back the same pair between two of our runs outside a load (Docs: _local/HANDOFF-DR.md, residual risk).
	int  runs = 0;
	bool all = true;
	for (std::uint32_t a = lo; a <= hi; ++a) {
		for (std::uint32_t b = lo; b <= hi; ++b) {
			for (int resetAt = -1; resetAt < 400; resetAt += (resetAt < 10 ? 1 : 7)) {
				for (int order = 0; order < 2; ++order) {
					for (int later : { 0, 1, 3, 60 }) {
						Model m;
						m.mem = P(10);  // the ESM values at the first sight
						all &= m.RunTo(P(a), 1000);
						m.engineWrote = false;
						for (int t = 0; t < 1200; ++t) {
							if (t == resetAt) {  // a load: the engine's reset, seen by LoadWatch at the next run
								m.Engine(true, 3);
								m.Engine(false, 2);
								m.loaded = true;
							}
							if (resetAt >= 0 && t == resetAt + later) {
								m.Engine(order == 0, order == 0 ? 10 : 8);
								m.Engine(order != 0, order == 0 ? 8 : 10);
							}
							m.Turn(P(b));
						}
						all &= m.ok && m.mem == P(b);
						++runs;
					}
				}
			}
		}
	}
	char what[400];
	std::snprintf(what, sizeof(what),
		"pair: %d runs (every ordered N pair 4..10, reset and plugin writes at every point, both record orders): every state Min < Max, no reader pair "
		"Min >= Max across our store, no store within the wait after a foreign write, target reached",
		runs);
	Check(all, what);

	// The example that broke the first draft (plan 4.4): lowering 10 to 6, Min 4 stored, then a load during the wait.
	{
		Model m;
		m.mem = P(10);
		m.RunTo(P(10), 300);
		bool sawBad = false, firstMin = false;
		for (int t = 0; t < 2000; ++t) {
			const auto act = m.Turn(P(6));
			if (act == PairWriter::Action::StoreMin && !firstMin) {
				firstMin = m.mem == Pair{ 4, 10 };
				m.Engine(true, 3);  // a load during the wait: reset, then the plugin values
				m.Engine(false, 2);
				m.Engine(true, 10);
				m.Engine(false, 8);
			}
			sawBad |= m.mem.min == 8 && m.mem.max == 6;
		}
		Check(firstMin && !sawBad && m.ok && m.mem == P(6), "pair: 10 -> 6, Min 4 stored, a load restores 10/8 during the wait: never Min 8 with Max 6, reaches 6/4");
	}
	// Rule 8: a reader holding a pre-reset Max is never paired with our Min (the reset writes 3/2, target N = 5).
	{
		Model m;
		m.mem = P(10);
		m.RunTo(P(10), 300);
		m.Engine(true, 3);
		m.Engine(false, 2);
		const std::uint32_t heldMax = 3;  // a reader loaded Max during the reset
		bool                bad = false;
		std::uint64_t       lastForeign = m.frame;
		for (int t = 0; t < 400; ++t) {
			const Pair before = m.mem;
			m.Turn(P(5));
			if (before.min != m.mem.min && m.frame - lastForeign < limits::kPairWaitFrames) {
				bad |= m.mem.min >= heldMax;
			}
		}
		Check(!bad && m.ok && m.mem == P(5), "pair: the hold of rule 8: our Min 3 is stored only after the wait, never paired with a held Max 3");
	}
	// Every invalid start is repaired in one turn, in the order whose middle state is valid.
	{
		bool ok = true;
		for (std::uint32_t n = lo; n <= hi; ++n) {
			for (std::uint32_t mn = 0; mn <= 14; ++mn) {
				for (std::uint32_t mx = 0; mx <= mn; ++mx) {
					Model m;
					m.mem = { mn, mx };
					const auto act = m.Turn(P(n));
					ok &= act == PairWriter::Action::Repair && m.mem == P(n) && m.ok;
					ok &= m.Turn(P(n)) == PairWriter::Action::None;  // on target, nothing more
				}
			}
		}
		Check(ok, "pair: every invalid start (Min >= Max) repaired in one turn to the target, valid middle state when one exists");
	}
	// Rule 7, the wait between our own two stores: 4/6 -> 8/10 is Max 10 then Min 8. A reader that loaded Max 6 before
	// our Max store must not meet our Min 8: the Min store comes at least the wait after the Max store, every later 4/5
	// store at least the wait after the one before (the model checks both on every store, in every test above too).
	{
		Model m;
		m.mem = P(6);
		m.RunTo(P(6), 400);
		const int     before = m.stores;
		std::uint64_t maxFrame = 0, maxMs = 0, minFrame = 0, minMs = 0;
		bool          order = true;
		for (int t = 0; t < 2000 && !(m.mem == P(10) && !m.w.Waiting()); ++t) {
			const auto act = m.Turn(P(10));
			if (act == PairWriter::Action::StoreMax) {
				maxFrame = m.frame;
				maxMs = m.ms;
				order &= m.mem == Pair{ 4, 10 };
			} else if (act == PairWriter::Action::StoreMin) {
				minFrame = m.frame;
				minMs = m.ms;
				order &= maxFrame != 0 && m.mem == Pair{ 8, 10 };
			}
		}
		const bool waited = minFrame - maxFrame >= limits::kPairWaitFrames && minMs - maxMs >= limits::kPairWaitMs;
		Check(m.ok && order && waited && m.stores - before == 2 && m.ruleSevenFails == 0 && m.heldFails == 0 && m.mem == P(10),
			"pair: rule 7: 4/6 -> 8/10 stores Max 10, waits the full wait (frames and ms), then Min 8; a reader holding Max 6 never meets Min 8");
	}
	// The model catches a broken rule 7: two of our stores back to back fail it.
	{
		Model m;
		m.haveOur = true;
		m.ourFrame = m.frame + 1;
		m.ourMs = m.ms + 16;
		m.mem = P(6);
		m.w.Decide(m.mem, P(6), false, m.frame, m.ms);  // first sight: Hold
		m.w = PairWriter{ 0, 0 };                        // a writer without the wait
		m.w.Decide(m.mem, P(6), false, m.frame, m.ms);
		m.Turn(P(10));
		Check(!m.ok && m.ruleSevenFails == 1, "pair: the model's rule 7 check fails a store less than the wait after our previous one");
	}
	// A load armed: nothing at all, not even a repair.
	{
		Model m;
		m.mem = { 8, 3 };
		bool ok = m.Turn(P(6), true) == PairWriter::Action::None && m.mem == Pair{ 8, 3 };
		m.mem = P(10);
		ok &= m.Turn(P(4), true) == PairWriter::Action::None && m.mem == P(10) && m.ok;
		Check(ok, "pair: while a load is armed nothing is written");
	}
	// A target change during the wait.
	{
		bool ok = true;
		for (std::uint32_t a = lo; a <= hi; ++a) {
			for (std::uint32_t b = lo; b <= hi; ++b) {
				for (std::uint32_t c = lo; c <= hi; ++c) {
					Model m;
					m.mem = P(a);
					m.RunTo(P(a), 400);
					int t = 0;
					while (m.stores == 0 && t++ < 400) m.Turn(P(b));
					for (int i = 0; i < 10; ++i) m.Turn(P(b));  // inside the wait
					ok &= m.RunTo(P(c), 2000) && m.ok;
				}
			}
		}
		Check(ok, "pair: a target change during the wait (every a -> b -> c): valid all along, the last target reached");
	}
	// The forced poll after a load starts the wait (why=load): no store for the wait.
	{
		Model m;
		m.mem = P(10);
		m.RunTo(P(10), 300);
		m.w.OnLoad(m.frame, m.ms);
		bool none = true;
		int  holds = 0;
		for (std::uint64_t i = 0; i + 1 < limits::kPairWaitFrames; ++i) {
			const auto act = m.Turn(P(4));
			holds += act == PairWriter::Action::Hold;
			none &= act == PairWriter::Action::None || (act == PairWriter::Action::Hold && i == 0);
		}
		Check(none && holds == 1 && m.RunTo(P(4), 2000) && m.ok,
			"pair: after a forced poll (a load ran) one Hold why=load (one log line), no store for the wait, then the target");
		Model q;
		q.mem = P(10);
		q.RunTo(P(10), 300);
		q.w.OnLoad(q.frame, q.ms);
		const auto st = q.w.Decide(q.mem, P(10), false, q.frame + 1, q.ms + 16);
		const auto st2 = q.w.Decide(q.mem, P(10), false, q.frame + 2, q.ms + 32);
		Check(st.action == PairWriter::Action::Hold && st.why == PairWriter::Why::Load && st2.action == PairWriter::Action::None,
			"pair: a load with the pair unchanged reports one Hold why=load, then nothing");
	}
}

static void TestFight()
{
	apply::FightCounter f;
	bool                logged = false;
	for (std::uint32_t i = 0; i < 4; ++i) logged |= f.Wrote(1000 + i * 1000);
	const bool fifth = f.Wrote(6000);
	const bool again = f.Wrote(7000);
	apply::FightCounter slow;
	bool                slowLogged = false;
	for (std::uint32_t i = 0; i < 20; ++i) slowLogged |= slow.Wrote(1000 + i * 61000ull);
	Check(!logged && fifth && !again && !slowLogged, "fight: the 5th rewrite within 60 s is logged once; one rewrite a minute never");
}

// ---------------------------------------------------------------- marth Loot Fix's tests, unchanged

static void TestFrameGate()
{
	using R = FrameGate::Result;
	FrameGate g;
	Check(g.Step(0, 0, 5) == R::NotMain && g.Step(0, 7, 5) == R::NotMain && g.Frames() == 0, "frame gate: main thread id 0: no run (fail closed)");
	Check(g.Step(7, 8, 5) == R::NotMain && g.Frames() == 0, "frame gate: another thread: no run, the frame is not claimed");
	Check(g.Step(7, 7, 5) == R::Run && g.Frames() == 1, "frame gate: the first main-thread call runs");
	Check(g.Step(7, 7, 5) == R::SameFrame && g.SameFrames() == 1, "frame gate: the same frame again: no run");
	Check(g.Step(7, 8, 6) == R::NotMain && g.Step(7, 7, 6) == R::Run && g.Frames() == 2, "frame gate: the next frame runs (another thread first did not claim it)");
	FrameGate w;
	Check(w.Step(7, 7, 0xFFFFFFFFu) == R::Run && w.Step(7, 7, 0) == R::Run && w.Step(7, 7, 0) == R::SameFrame, "frame gate: the counter wraps from 0xFFFFFFFF to 0");
	Check(g.Calls() == 7 && g.NotMainCalls() == 4 && g.SameFrames() == 1 && g.Frames() == 2, "frame gate: counters");
}

static void TestLoadWatch()
{
	LoadWatch w;
	Check(WatchLoad(w, 0, 100, 0) == LoadSeen::None, "load watch: first seat, nothing requested: nothing");
	Check(WatchLoad(w, 0, 100, 16) == LoadSeen::None, "load watch: same start, nothing requested: nothing");
	Check(WatchLoad(w, 0x4000, 100, 16) == LoadSeen::Requested && WatchLoad(w, 0x4000, 100, 16) == LoadSeen::None,
		"load watch: a console load request is seen once, not again while it waits");
	Check(WatchLoad(w, 0, 200, 3165) == LoadSeen::Loaded && WatchLoad(w, 0, 200, 16) == LoadSeen::None,
		"load watch: the start moved while armed: the load ran, cleared once");
	Check(WatchLoad(w, 0, 300, 40) == LoadSeen::NotALoad, "load watch: the start moved with no request and no stop: a save, nothing cleared");
	Check(WatchLoad(w, 0x2, 300, 16) == LoadSeen::None && WatchLoad(w, 0, 400, 5000) == LoadSeen::NotALoad,
		"load watch: a save request seen, then the start moved after a long stop: still a save");
	Check(WatchLoad(w, 0, 500, 5000) == LoadSeen::GapLoad, "load watch: the start moved with no request seen and the main loop stopped: taken as a load");
	Check(WatchLoad(w, 0x40, 500, 16) == LoadSeen::Requested && WatchLoad(w, 0, 500, 16) == LoadSeen::None &&
	          WatchLoad(w, 0, 600, 16) == LoadSeen::NotALoad,
		"load watch: a request dropped without a load disarms; a later start is not taken as that load");
	Check(WatchLoad(w, 0x80, 600, 16) == LoadSeen::Requested && WatchLoad(w, 0x10, 700, 3000) == LoadSeen::Loaded &&
	          WatchLoad(w, 0x10, 800, 3000) == LoadSeen::Loaded,
		"load watch: a request still there after its load stays armed for the next one");
	LoadWatch first;
	Check(WatchLoad(first, 0x4, 9, 0) == LoadSeen::Requested && WatchLoad(first, 0, 10, 0) == LoadSeen::Loaded,
		"load watch: a request already there at the first seat is armed");
	Check(ClearsPending(LoadSeen::Loaded) && ClearsPending(LoadSeen::GapLoad) && !ClearsPending(LoadSeen::Requested) && !ClearsPending(LoadSeen::None) &&
	          !ClearsPending(LoadSeen::NotALoad),
		"load watch: only a load that has run counts (Loaded, GapLoad)");
}

// The dev build's console commands: what waits in the game's queue, over its blocks of 32.
static void TestConsolePeek()
{
	static std::vector<std::string> got;
	const auto                      put = [](void* at, std::size_t offset, std::uint64_t v) { std::memcpy(static_cast<std::uint8_t*>(at) + offset, &v, 8); };
	std::vector<std::vector<std::uint8_t>> blocks(3, std::vector<std::uint8_t>(0x2608));
	std::vector<std::string>               texts;
	for (int i = 0; i < 80; ++i) texts.push_back("line " + std::to_string(i));
	for (std::uint64_t i = 0; i < 80; ++i) put(blocks[i / 32].data(), (i % 32) * dev::queue::kSlot + dev::queue::kSlotText, reinterpret_cast<std::uint64_t>(texts[i].c_str()));
	for (int i = 0; i < 2; ++i) put(blocks[i].data(), dev::queue::kNextBlock, reinterpret_cast<std::uint64_t>(blocks[i + 1].data()));
	std::uint8_t  q[0x50] = {};
	std::uint64_t seen = 0;
	const auto    peek = [&](std::uint64_t next, std::uint64_t published, std::uint64_t block, std::uint64_t end) {
		put(q, dev::queue::kNext, next);
		put(q, dev::queue::kPublished, published);
		put(q, dev::queue::kReadBlock, reinterpret_cast<std::uint64_t>(blocks[block].data()));
		put(q, dev::queue::kBlockEnd, end);
		got.clear();
		dev::PeekConsole(q, seen, [](const char* s) { got.push_back(s); });
		return got.size();
	};
	bool ok = peek(0, 0, 0, 32) == 0 && peek(0, 3, 0, 32) == 3 && got[2] == "line 2" && peek(0, 3, 0, 32) == 0;  // the drain left them
	ok &= peek(3, 0x8000000000000005, 0, 32) == 2 && got[0] == "line 3";
	ok &= peek(0x8000000000000000, 9, 0, 32) == 0;                                                              // the next block is being taken
	ok &= peek(30, 70, 0, 32) == 40 && got[0] == "line 30" && got[2] == "line 32" && got[39] == "line 69";        // over two block ends
	ok &= peek(64, 70, 1, 64) == 0 && peek(64, 71, 1, 64) == 1 && got[0] == "line 70";                          // the drain has not gone on yet
	Check(ok, "console: each waiting statement is given once, over block ends, and none while the queue changes hands");
	using dev::Order;
	std::uint64_t id = 0;
	const auto    is = [&](const char* text, Order order) { return dev::ReadOrder(text, id) == order; };
	Check(is("ls travel 9E3779B97F4A7C15", Order::Travel) && id == 0x9E3779B97F4A7C15 && is("  LS  Travel   1f \r\n", Order::Travel) && id == 0x1F && is("ls map", Order::Map) && is("ls travel", Order::Status) &&
	          is("ls travel 12345678901234567", Order::Wrong) && is("ls travel 0x12", Order::Wrong) && is("ls", Order::None) && is("lsd 1", Order::None) && is("cow Akila 1 1", Order::None) &&
	          is("ls mapp", Order::Wrong) && is("", Order::None),
		"console: ls map, ls travel <number> and ls travel are read; the game's own statements are not ours");
}

int main(int argc, char** argv)
{
	const bool write = argc == 8 && std::strcmp(argv[7], "write") == 0;  // once per file format, by hand: the golden files
	if (argc != 7 && !write) {
		std::puts("usage: HostTest <Starfield.exe> <versionlib-1-16-244-0.bin> <esm/ids.toml> <tests/golden> <trips.txt> <presence.txt> [write]");
		return 2;
	}
	TestExe(argv[1], argv[2]);
	TestIds(argv[3]);
	TestLimits();
	TestPairWrite();
	TestFight();
	TestFrameGate();
	TestLoadWatch();
	TestConsolePeek();
	TestSeatGroups();
	TestReset();
	TestSites();
	TestSpine();
	TestPresence(argv[6]);
	TestPresenceSeats();
	TestRules();
	TestMap();
	TestTravel(argv[5]);
	TestSave(argv[4], write);
	std::printf("HostTest: %d failure(s)\n", g_failures);
	return g_failures != 0;
}
