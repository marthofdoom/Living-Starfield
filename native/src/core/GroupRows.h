#pragma once
#include "Checks.h"

// The rows that one check group needs beside its seats (Docs/PLAN-STARTER.md 10.1): engine functions, globals and code
// that only this group relies on. A miss leaves out the group; the rows of Checks.h stand the whole plugin down.
namespace ls
{
	struct RowSet
	{
		const Seat*   rows;
		std::uint32_t rowCount;
		const Range*  ranges;
		std::uint32_t rangeCount;
	};

	// Checks every row and hands each one's line to `each(ok, line)`. True when all are good.
	template <class Each>
	bool VerifySet(const RowSet& set, const AddressLibrary& library, const ImageView& image, Each&& each)
	{
		bool good = true;
		char line[400];
		for (std::uint32_t i = 0; i < set.rowCount; ++i) {
			const bool ok = VerifySeat(set.rows[i], library, image, line, sizeof(line));
			each(ok, static_cast<const char*>(line));
			good &= ok;
		}
		for (std::uint32_t i = 0; i < set.rangeCount; ++i) {
			const bool ok = VerifyRange(set.ranges[i], library, image, line, sizeof(line));
			each(ok, static_cast<const char*>(line));
			good &= ok;
		}
		return good;
	}

	// Group S-save: the per-save file.
	enum SaveRow : std::uint32_t
	{
		kFn_FileOfId = 0,
		kFn_LocalToRuntime,
		kData_Calendar,
		kData_MyGamesFolder,  // char[0x104], UTF-8, ends with a backslash
		kData_LocalSavePath,  // const char*
		kSaveRowCount
	};
	inline constexpr std::uint32_t kSaveRangeCount = 9;
	extern const Seat              kSaveRows[kSaveRowCount];
	extern const Range             kSaveRanges[kSaveRangeCount];
	extern const RowSet            kSaveSet;

	// Group "notice": the player message. No seat.
	enum NoticeRow : std::uint32_t
	{
		kFn_MakeString = 0,
		kFn_NoticeSource,
		kFn_SendEvent,
		kFn_ReleaseString,
		kData_NoticeVtable,
		kData_PlayerPointer,
		kNoticeRowCount
	};
	inline constexpr std::uint32_t kNoticeRangeCount = 1;
	extern const Seat              kNoticeRows[kNoticeRowCount];
	extern const Range             kNoticeRanges[kNoticeRangeCount];
	extern const RowSet            kNoticeSet;
}
