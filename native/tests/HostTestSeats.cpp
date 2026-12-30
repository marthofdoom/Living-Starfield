// The group rules of core/Seats.cpp on Linux, over a copy of the exe with stand-ins for the memory writes and the thunks:
// refused groups, their log lines and player messages (Docs/PLAN-STARTER.md 4.5 points 1, 2 and 5; 10.1; 10.3).
#include "HostTest.h"

#include "Checks.h"
#include "GroupRows.h"
#include "Log.h"
#include "Notice.h"
#include "Patch.h"
#include "Seats.h"
#include "Thunks.h"
#include "Version.h"

#include <sys/mman.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

using namespace ls;

// ---------------------------------------------------------------- stand-ins

std::vector<std::string> g_log;

bool Logged(const char* part)
{
	return std::any_of(g_log.begin(), g_log.end(), [&](const std::string& line) { return line.find(part) != std::string::npos; });
}

void ls::log::Line(const char* format, ...)
{
	char    line[1024];
	va_list args;
	va_start(args, format);
	std::vsnprintf(line, sizeof(line), format, args);
	va_end(args);
	g_log.emplace_back(line);
}

namespace
{
	int  g_writes = 0;       // calls of ReplaceBytes so far
	int  g_failFrom = -1;    // from this call on every write fails; -1 = none
	int  g_failTo = -1;      // up to this call
	bool g_storeThenFail = false;  // the failing write has stored its bytes: only its read-back failed
	bool g_live[seats::kGroupCount];
	bool          g_wroteWhileLive = false;  // a seat was changed while its own group's thunks were live
	std::uint8_t* g_base = nullptr;
}

bool patch::ReplaceBytes(void* address, const void* expected, const void* replacement, std::size_t size, std::uintptr_t)
{
	const int n = g_writes++;
	for (std::uint32_t i = 0; i < seats::kSeatCount; ++i) {
		g_wroteWhileLive |= g_base + seats::kSeats[i].At() == address && g_live[seats::GroupOf(static_cast<seats::SeatIndex>(i))];
	}
	if (std::memcmp(address, expected, size) != 0) {
		return false;
	}
	const bool fails = g_failFrom >= 0 && n >= g_failFrom && n <= g_failTo;
	if (!fails || (g_storeThenFail && n == g_failFrom)) {
		std::memcpy(address, replacement, size);
	}
	return !fails;
}
bool patch::IsWritableCode(const void* address, std::size_t) { return address != nullptr; }

void seats::ResetThunks(std::uintptr_t)
{
	std::fill(std::begin(g_live), std::end(g_live), false);
}
void  seats::SetLive(GroupIndex group, bool live) { g_live[group] = live; }
void* seats::ThunkOf(SeatIndex seat) { return reinterpret_cast<void*>(0x7000000000ull + seat); }

// ---------------------------------------------------------------- the tests

namespace
{
	struct Game  // a copy of the exe with a branch pool behind it
	{
		std::uint8_t* base;
		std::size_t   size;
		std::uint8_t* pool;
		Game() : size(g_image.size())
		{
			base = static_cast<std::uint8_t*>(mmap(nullptr, size + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
			pool = base + size;
			std::memcpy(base, g_image.data(), size);
		}
		~Game() { munmap(base, size + 4096); }
		ImageView View() const { return { base, static_cast<std::uint32_t>(size) }; }
		bool      SeatsAre(bool original, seats::GroupIndex g) const
		{
			const seats::Group& group = seats::kGroups[g];
			bool                all = true;
			for (std::uint32_t i = group.first; i < group.first + group.count; ++i) {
				all &= (std::memcmp(base + seats::kSeats[i].At(), seats::kSeats[i].bytes, 5) == 0) == original;
			}
			return all;
		}
	};
	void*                  g_poolForStandIn = nullptr;
	SFSETrampolineInterface Trampoline()
	{
		SFSETrampolineInterface t{};
		t.AllocateFromBranchPool = [](PluginHandle, std::size_t) { return g_poolForStandIn; };
		return t;
	}

	// The messages the notice sends, through stand-ins with the engine's call shapes.
	std::vector<std::string> g_messages;
	int                      g_released = 0;
	const int                g_vtable = 0;
	void*                    g_playerObject = nullptr;
	int                      g_source = 0;
	bool                     g_shapeOk = true;
	notice::Route            Route()
	{
		notice::Route r;
		r.makeString = [](void** slot, const char* text, bool keepCase) -> void* {
			g_shapeOk &= keepCase;
			*slot = const_cast<char*>(text);
			return slot;
		};
		r.source = []() -> void* { return &g_source; };
		r.send = [](void* source, notice::Carrier* c) {
			g_shapeOk &= source == &g_source && c->source == source && c->vtable == &g_vtable && c->event->kind == 1 && c->event->second == nullptr;
			g_messages.emplace_back(static_cast<const char*>(c->event->text));
		};
		r.release = [](void** slot) {
			++g_released;
			*slot = nullptr;
		};
		r.vtable = &g_vtable;
		r.player = &g_playerObject;
		return r;
	}
	bool Sent(notice::Fault f) { return std::count(g_messages.begin(), g_messages.end(), std::string(notice::Text(f))) == 1; }

	// Is `g` out when `group` is? What needs it falls with it, step by step (S-reset: S-save, and with that S-presence).
	bool Falls(std::uint32_t g, std::uint32_t group)
	{
		for (; g != group; g = seats::kGroups[g].needs) {
			if (seats::kGroups[g].needs == g) return false;
		}
		return true;
	}

	// No line about a group may read as a stand-down of the whole plugin.
	bool GroupWording()
	{
		return std::none_of(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("REFUSED") != std::string::npos; });
	}
}

static void TestGroupRows()
{
	const ImageView view{ g_image.data(), static_cast<std::uint32_t>(g_image.size()) };
	char            line[400];
	for (const RowSet* set : { &kResetSet, &kSaveSet, &kNoticeSet, &kSitesSet, &kCountSet, &kSpineSet, &kRouteSet, &kTravelSet, &kLandSet, &kRuleSet, &kSaveHoldSet, &kMarkerSet, &kPresenceSet }) {
		VerifySet(*set, g_library, view, [](bool ok, const char* l) { Check(ok, l); });
		// One changed byte or one moved id is refused.
		std::vector<std::uint8_t> copy = g_image, ids = g_libBytes;
		const ImageView           changed{ copy.data(), view.size };
		bool                      all = true;
		int                       n = 0;
		const auto                moved = [&](std::uint32_t id, const auto& verify) {
			std::uint32_t rva = 0;
			std::memcpy(&rva, ids.data() + 96 + id * 4, 4);
			const std::uint32_t wrong = rva + 8;
			std::memcpy(ids.data() + 96 + id * 4, &wrong, 4);
			AddressLibrary other;
			all &= !other.Load(ids.data(), ids.size(), kGameVersion) && !verify(other);
			std::memcpy(ids.data() + 96 + id * 4, &rva, 4);
		};
		for (std::uint32_t i = 0; i < set->rowCount; ++i) {
			const Seat& row = set->rows[i];
			for (std::uint32_t b = 0; b < row.byteCount && row.kind != Kind::Followed; ++b, ++n) {  // those are HostTestRules.cpp's
				copy[row.At() + b] ^= 0x10;
				all &= !VerifySeat(row, g_library, changed, line, sizeof(line));
				copy[row.At() + b] ^= 0x10;
			}
			moved(row.id, [&](const AddressLibrary& l) { return VerifySeat(row, l, view, line, sizeof(line)); });
		}
		for (std::uint32_t i = 0; i < set->rangeCount; ++i) {
			const Range& range = set->ranges[i];
			for (std::uint32_t b = 0; b < range.size; ++b, ++n) {
				copy[range.At() + b] ^= 0x10;
				all &= !VerifyRange(range, g_library, changed, line, sizeof(line));
				copy[range.At() + b] ^= 0x10;
			}
			moved(range.id, [&](const AddressLibrary& l) { return VerifyRange(range, l, view, line, sizeof(line)); });
		}
		std::snprintf(line, sizeof(line), "group rows of %s: each of their %d bytes, changed alone, and each moved id is refused", set == &kResetSet ? "S-reset" : (set == &kSaveSet ? "S-save" : (set == &kNoticeSet ? "the player message" : (set == &kSitesSet ? "the site ledger" : (set == &kCountSet ? "the count limits" : (set == &kSpineSet ? "the world state" : (set == &kRouteSet ? "S-travel" : (set == &kTravelSet ? "travel time" : (set == &kLandSet ? "S-land" : (set == &kRuleSet ? "the travel rules" : (set == &kSaveHoldSet ? "the switch that stops saves" : (set == &kMarkerSet ? "the markers" : "S-presence"))))))))))), n);
		Check(all && n > 50, line);
		// An installed seat must not trip them at a later look.
		bool clear = true;
		for (const Seat& seat : seats::kSeats) {
			const auto apart = [&](std::uint32_t at, std::uint32_t size) { return at + size <= seat.At() || seat.At() + 5 <= at; };
			for (std::uint32_t i = 0; i < set->rowCount; ++i) clear &= apart(set->rows[i].At(), set->rows[i].byteCount);
			for (std::uint32_t i = 0; i < set->rangeCount; ++i) clear &= apart(set->ranges[i].At(), set->ranges[i].size);
		}
		Check(clear, "no group row covers a release seat's bytes");
	}
}

void TestSeatGroups()
{
	using namespace seats;
	TestGroupRows();

	const SFSETrampolineInterface trampoline = Trampoline();
	const auto                    reset = [](Game& game) {
		g_log.clear();
		g_writes = 0;
		g_failFrom = g_failTo = -1;
		g_storeThenFail = false;
		g_wroteWhileLive = false;
		g_base = game.base;
		g_poolForStandIn = game.pool;
		g_messages.clear();
		notice::Reset();
		notice::SetRoute(Route());
		static int player = 0;
		g_playerObject = &player;
	};
	{
		Game game;
		reset(game);
		Plan(g_library, game.View(), &trampoline, 1);
		const std::uint32_t n = Install(g_library, game.View());
		notice::Frame(0);
		Check(n == kSeatCount && std::all_of(std::begin(g_live), std::end(g_live), [](bool b) { return b; }) && game.SeatsAre(false, kGroup_Save) && g_messages.empty() &&
		          GroupWording(),
			"groups: all 23 seats installed, every group live, no message");
	}
	// One bad byte at each seat and each group row: that group (and what needs it) is out, nothing of it is written, one
	// message, and no line reads REFUSED.
	{
		bool        all = true;
		int         cases = 0;
		const auto  spoil = [&](std::uint32_t at, GroupIndex group, bool atInstall) {
			Game game;
			reset(game);
			if (!atInstall) game.base[at] ^= 0x10;
			Plan(g_library, game.View(), &trampoline, 1);
			if (atInstall) game.base[at] ^= 0x10;
			Install(g_library, game.View());
			game.base[at] ^= 0x10;
			notice::Frame(0);
			const std::string start = std::string("LS !!!! seat group ") + kGroups[group].name + ": not installed: ";
			for (std::uint32_t g = 0; g < kGroupCount; ++g) {
				const bool out = Falls(g, group);
				all &= Installed(static_cast<GroupIndex>(g)) != out && g_live[g] != out && game.SeatsAre(out, static_cast<GroupIndex>(g));
				all &= Sent(static_cast<notice::Fault>(notice::kFault_GroupReset + g)) == (out && g != kGroup_Land);  // S-land: the log only, before the map
			}
			all &= Logged(start.c_str()) && (Logged("expected [") || Logged("vanilla is")) && GroupWording() && !g_wroteWhileLive;
			++cases;
		};
		for (std::uint32_t i = 0; i < kSeatCount; ++i) {
			spoil(kSeats[i].At() + 1, GroupOf(static_cast<SeatIndex>(i)), false);
			spoil(kSeats[i].At() + 1, GroupOf(static_cast<SeatIndex>(i)), true);
		}
		for (std::uint32_t i = 0; i < kResetRangeCount; ++i) {
			spoil(kResetRanges[i].At(), kGroup_Reset, i & 1);
		}
		for (std::uint32_t i = 0; i < kSaveRangeCount; ++i) {
			spoil(kSaveRanges[i].At(), kGroup_Save, i & 1);
		}
		for (std::uint32_t i = 0; i < kPresenceRangeCount; ++i) {
			spoil(kPresenceRanges[i].At(), kGroup_Presence, i & 1);
		}
		for (std::uint32_t i = 0; i < kRouteRangeCount; ++i) {
			spoil(kRouteRanges[i].At(), kGroup_Travel, i & 1);
		}
		for (std::uint32_t i = 0; i < kLandRangeCount; ++i) {
			// Code that the ledger rests on too takes both groups out.
			const bool shared = std::any_of(std::begin(kSiteRanges), std::end(kSiteRanges),
				[&](const Range& r) { return r.At() <= kLandRanges[i].At() && kLandRanges[i].At() < r.At() + r.size; });
			if (!shared) {
				spoil(kLandRanges[i].At(), kGroup_Land, i & 1);
			}
		}
		char what[200];
		std::snprintf(what, sizeof(what), "groups: %d single bad bytes, at Plan or at Install: that group alone is out with its line and its message (S-land: the line only), never \"REFUSED\"", cases);
		Check(all, what);
	}
	// Every write fails in turn, with and without its bytes stored; then also the undoes behind it.
	{
		bool all = true;
		for (std::uint32_t seat = 0; seat < kSeatCount; ++seat) {
			for (const bool stored : { false, true }) {
				Game game;
				reset(game);
				Plan(g_library, game.View(), &trampoline, 1);
				g_failFrom = g_failTo = static_cast<int>(seat);
				g_storeThenFail = stored;
				Install(g_library, game.View());
				const GroupIndex group = GroupOf(static_cast<SeatIndex>(seat));
				all &= !Installed(group) && !g_live[group] && game.SeatsAre(true, group) && GroupWording() && !Logged("could not undo") &&
				       Logged((std::string("LS !!!! seat group ") + kGroups[group].name + ": could not write seat ").c_str());
			}
			Game game;  // no undo works either: the group stays half written and is not live
			reset(game);
			Plan(g_library, game.View(), &trampoline, 1);
			const GroupIndex group = GroupOf(static_cast<SeatIndex>(seat));
			const int        undoes = static_cast<int>(seat - kGroups[group].first);
			g_failFrom = static_cast<int>(seat);
			g_failTo = g_failFrom + undoes;
			Install(g_library, game.View());
			all &= !Installed(group) && !g_live[group] && (undoes == 0) == !Logged("LS !!!! could not undo seat") && GroupWording() && !g_wroteWhileLive;
		}
		Check(all, "groups: each write failing in turn (before or after its store) undoes the whole group; a failed undo is said; the group is never live");
	}
	{
		Game game;
		reset(game);
		Plan(g_library, game.View(), &trampoline, 1);
		Refuse(kGroup_Save, "the global LS_SaveKey is not there");
		const std::uint32_t n = Install(g_library, game.View());
		notice::Frame(0);
		Check(n == kSeatCount - 4 && game.SeatsAre(true, kGroup_Save) && game.SeatsAre(true, kGroup_Presence) && Sent(notice::kFault_GroupSave) && Sent(notice::kFault_GroupPresence) && g_messages.size() == 2 &&
		          Logged("LS !!!! seat group S-save: not installed: the global LS_SaveKey is not there"),
			"groups: Refuse between Plan and Install leaves out that group and what needs it");
		reset(game);
		g_poolForStandIn = nullptr;
		Plan(g_library, game.View(), &trampoline, 1);
		notice::Frame(0);
		Check(Install(g_library, game.View()) == 0 && Sent(notice::kFault_NoSeats) && g_messages.size() == 1 && Logged("LS !!!! no seat group is installed"),
			"groups: a full branch pool: no group, one line, one message");
	}
	// The player message.
	{
		Game game;
		reset(game);
		bool ascii = true;
		for (std::uint32_t f = 0; f < notice::kFaultCount; ++f) {
			const std::string text = notice::Text(static_cast<notice::Fault>(f));
			ascii &= text.size() <= 120 && text.find("Living Starfield") == 0 && std::all_of(text.begin(), text.end(), [](char c) { return c >= 32 && c < 127; });
		}
		std::int32_t target = 0;
		std::memcpy(&target, g_image.data() + 0x2003B0D, 4);
		Check(g_image[0x2003B0C] == 0xE8 && 0x2003B11u + static_cast<std::uint32_t>(target) == kNoticeRows[kFn_SendEvent].At() &&
		          kNoticeRanges[0].rva + kNoticeRanges[0].offset + kNoticeRanges[0].size == 0x2003B0D,
			"exe: Debug.Notification's last call goes to our send function; its target is not asked for in the game, where another mod may have changed it");
		Check(ascii, "message: every text is ASCII, at most 120 characters, and names the mod");
		g_released = 0;
		g_playerObject = nullptr;
		notice::Raise(notice::kFault_GroupSites);
		notice::Raise(notice::kFault_WriteFailed);
		notice::Frame(0);
		const bool waits = g_messages.empty();
		int        player = 0;
		g_playerObject = &player;
		notice::Frame(0);
		notice::Frame(0);
		const bool once = g_messages.size() == 2 && g_released == 4;
		notice::Raise(notice::kFault_WriteFailed);
		notice::Frame(0);
		const bool notAgain = g_messages.size() == 2;
		notice::Frame(1);  // a load later
		const bool lasting = g_messages.size() == 3 && g_messages.back() == notice::Text(notice::kFault_GroupSites);
		notice::Raise(notice::kFault_WriteFailed);
		notice::Frame(1);
		Check(waits && once && notAgain && lasting && g_messages.size() == 4 && g_shapeOk,
			"message: waits for the player object, once per fault and load; a group's fault is said again after a load; the call shapes of Debug.Notification");
		bool each = true;
		for (const notice::Fault f : { notice::kFault_TripHalfway, notice::kFault_TripHoldsSaves }) {
			for (std::size_t n = 1; n <= 3; ++n) {
				notice::Raise(f);
				notice::Frame(1);
				notice::Frame(1);
				each &= std::count(g_messages.begin(), g_messages.end(), std::string(notice::Text(f))) == static_cast<std::ptrdiff_t>(n);
			}
		}
		Check(each && notice::CanTell(), "message: those of a trip that failed halfway come each time they are raised, within one load too");
		g_messages.resize(4);
		notice::Reset();
		g_log.clear();
		notice::Raise(notice::kFault_GroupSave);
		notice::Frame(0);
		Check(Logged("LS message not sent, no route") && g_messages.size() == 4, "message: without a verified route only the log line");
	}
}
