#pragma once
#include "AddressLibrary.h"

#include <cstddef>
#include <cstdint>

// Checks of the game code against the addresses and bytes read from Starfield.exe 1.16.244.0
// (Docs/PLAN-DENSITY-CHANCES.md 5). No OS calls: the plugin runs them on the mapped game, HostTest on the file on disk.
// The rows here are verification only: nothing at these addresses is written. The code seats (SeatTable.h, and the dev
// build's own in src/dev/DevTable.cpp; Kind::CallSite) use the same row type and the same checks.
namespace ls
{
	enum class Kind : std::uint8_t
	{
		CallSite,   // a code seat: the rel32 of one E8 call is redirected
		CheckCode,  // a function we call (or whose layout we rely on): id, address and first bytes verified, never written
		CheckData,  // a global we read or write: id -> address only
		Followed,   // engine code whose change another mod may intend: here id -> address only, travel::FollowRules reads the bytes
	};

	struct Seat
	{
		const char*   name;
		Kind          kind;
		std::uint32_t id;      // address library id of the function or global
		std::uint32_t rva;     // where that id must resolve to
		std::uint32_t offset;  // seat = rva + offset
		std::uint8_t  bytes[16];
		std::uint8_t  byteCount;
		std::uint32_t targetId;  // CallSite: the callee. Else 0
		std::uint32_t targetRva;

		constexpr std::uint32_t At() const { return rva + offset; }
	};

	// Engine code this plugin relies on without patching it. Any difference stands the plugin down.
	struct Range
	{
		const char*         name;
		std::uint32_t       id;      // the function that holds the range
		std::uint32_t       rva;     // where that id must resolve to
		std::uint32_t       offset;  // range = [rva + offset, rva + offset + size)
		std::uint32_t       size;
		const std::uint8_t* bytes;   // vanilla bytes, as in Starfield.exe 1.16.244.0

		constexpr std::uint32_t At() const { return rva + offset; }
	};

	struct ImageView
	{
		const std::uint8_t* base = nullptr;
		std::uint32_t       size = 0;
	};

	// Write one readable line either way and change nothing. A failure's line starts with kRefused; that word belongs to the
	// main table, whose failure stands the plugin down. A group's line is printed without it (seats::WithoutRefused).
	inline constexpr char kRefused[] = "REFUSED  ";
	bool VerifySeat(const Seat& seat, const AddressLibrary& library, const ImageView& image, char* line, std::size_t lineSize);
	bool VerifyRange(const Range& range, const AddressLibrary& library, const ImageView& image, char* line, std::size_t lineSize);

	enum CheckIndex : std::uint32_t
	{
		kFn_LookupFormByID = 0,
		kFn_LookupFileByName,
		kFn_OptionSetter,  // layout witness of BGSGameplayOption (kind +0x7C); never called
		kFn_ResetRunning,  // the frame job asks it first in every run: is a posted reset running? False for 0x85 and 0x86, hence JobGate's other tests
		kData_DataHandler,
		kData_EngineMainThread,
		kData_EngineFrame,
		kData_SaveLoadManager,
		kData_MainObject,  // its byte +0x2E: which reset is asked for or running
		kData_SettingMaxRequests,
		kData_SettingMinRequests,
		kData_SettingMaxPoints,
		kData_SettingMinPoints,
		kData_SettingPerScan,
		kCheckCount
	};

	enum RangeIndex : std::uint32_t
	{
		kRange_RegMaxRequests,
		kRange_RegMinRequests,
		kRange_RegMaxPoints,
		kRange_RegMinPoints,
		kRange_RegPerScan,
		kRange_ReadMax,
		kRange_ReadMin,
		kRange_MainThreadStore,
		kRange_FrameCount,
		kRange_SaveLoadManagerLoad,
		kRange_LoadRequestTest,
		kRange_ConsoleLoadRequest,
		kRange_LoadStartStamp,
		kRange_SaveStartStamp,
		kRange_ResetState,
		kRange_PassAsksReset,
		kRange_ResetRequestRead,
		kRange_ResetRequestCleared,
		kRangeCount
	};

	extern const Seat  kChecks[kCheckCount];
	extern const Range kRanges[kRangeCount];

	// The registered name of each setting (stored at object + 0x18 by its registration stub) and where the string is.
	struct SettingName
	{
		CheckIndex    object;
		std::uint32_t nameRva;
		const char*   name;
	};
	inline constexpr SettingName kSettingNames[] = {
		{ kData_SettingMaxRequests, 0x4B3CE70, "uPlanetContentMaxRequestsPerBlock:PlanetContent" },
		{ kData_SettingMinRequests, 0x4B3CE40, "uPlanetContentMinRequestsPerBlock:PlanetContent" },
		{ kData_SettingMaxPoints, 0x4B3CB40, "uPlanetContentMaxWorldspaceRequestsPoints:PlanetContent" },
		{ kData_SettingMinPoints, 0x4B3CB08, "uPlanetContentMinWorldspaceRequestsPoints:PlanetContent" },
		{ kData_SettingPerScan, 0x4B3CA98, "fPlanetContentMaxNewWorldspacesPerScan:PlanetContent" },
	};
	inline constexpr std::uint32_t kSettingVtableRva = 0x4AFA820;  // SettingT<GameSettingCollection> (registration 0x2D66A0, 0x2D65E0)

	// Runs every row; one line per row through `out` (all rows, even after the first failure). Returns the failures.
	using LineSink = void (*)(const char* line);
	std::uint32_t VerifyAll(const AddressLibrary& library, const ImageView& image, LineSink out, bool quiet);
}
