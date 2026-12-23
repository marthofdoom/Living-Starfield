#pragma once
#include "Records.h"
#include "WorldRecords.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

// The per-save file, format 1 (Docs/PLAN-STARTER.md 3.3). No OS call and no engine call: HostTest runs all of it.
//
// File: a header of 72 bytes, then the sections. Section: a header of 20 bytes (tag char[4], version u16, flags u16,
// record size u16, 0 u16, count u32, length u32), `length` bytes of payload, CRC32 of the section's header and payload.
// Little endian throughout.
//
// Format 1 is frozen (stage W6, Docs/PLAN-STARTER.md 3.4): no field is added to a section that is there. New state gets a
// new section: a field of State below, a row in the writer's table (CoSaveWrite.cpp) with kSection_Carry, and a reader of
// its own that takes the section out of State::carried, where readers/V1.cpp leaves what it does not know.
namespace ls::save
{
	inline constexpr char          kMagic[4] = { 'L', 'S', 'S', 'V' };
	inline constexpr std::uint16_t kFormat = 1;        // what CoSaveWrite.cpp writes
	inline constexpr std::uint16_t kOldestReader = 1;  // the oldest format a reader must know to read what we write
	inline constexpr std::size_t   kHeaderSize = 72;
	inline constexpr std::size_t   kSectionHeaderSize = 20;
	inline constexpr std::size_t   kWorldSize = 64;
	inline constexpr std::size_t   kSiteSize = 96;     // SITE
	inline constexpr std::size_t   kStatusSize = 32;   // SITS
	inline constexpr std::size_t   kPendingSize = 40;  // PEND
	inline constexpr std::size_t   kQueuedSize = 12;   // UNDR
	inline constexpr std::size_t   kTombSize = 16;     // TOMB
	inline constexpr std::size_t   kBodySize = 56;     // BODY
	inline constexpr std::size_t   kPresenceSize = 20; // BDFC
	inline constexpr std::size_t   kSystemSize = 24;   // SYST
	inline constexpr std::size_t   kFactionSize = 24;  // FACT
	inline constexpr std::size_t   kEventSize = 32;    // EVNT

	enum FileFlag : std::uint8_t
	{
		kFile_Amnesty = 1,     // written in amnesty
		kFile_DllAbsent = 2,   // a session without the DLL was detected before
		kFile_NoSim = 4,       // sim_version 0
		kFile_Backfill = 8,    // backfill owed (6.4): in every next file until a backfill has finished
	};
	enum SectionFlag : std::uint16_t
	{
		kSection_Carry = 1,    // a reader that does not know the tag or the version keeps the bytes and writes them back
		kSection_Derived = 2,  // may be dropped
	};

	using Campaign = std::array<std::uint8_t, 9>;  // LS_CampaignA, B, C, 24 bits each, low byte first

	// CRC-32 (reflected 0xEDB88320, as zlib).
	std::uint32_t Crc32(const std::uint8_t* data, std::size_t size);

	// The file names of the plugins a form in this file chain belongs to. Append only: index n means the same plugin in
	// every later file of the campaign.
	class PlugTable
	{
	public:
		static constexpr std::uint16_t kFull = 0xFFFF;  // no room (index 0xFFFE and 0xFFFF have a meaning of their own)

		std::uint16_t                   IndexOf(std::string_view name);     // appends a new name
		std::uint16_t                   Find(std::string_view name) const;  // kFull: not there
		const std::string*              Name(std::uint16_t index) const { return index < names_.size() ? &names_[index] : nullptr; }
		const std::vector<std::string>& Names() const { return names_; }
		void                            Set(std::vector<std::string> names) { names_ = std::move(names); }

	private:
		std::vector<std::string> names_;
	};

	// Section WRLD, one record of 64 bytes: tick_hour +0, start_hour +4, sim_version u16 +8, run_in_done u8 +10, seed u64
	// +16, random generator u64 x 2 +24, pace f32 x 3 +40; the rest is 0.
	struct World
	{
		std::uint32_t tickHour = 0;   // last universal hour processed
		std::uint32_t startHour = 0;  // when the campaign began
		std::uint16_t simVersion = 0;
		std::uint8_t  runInDone = 0;
		std::uint64_t seed = 0;       // FNV-1a 64 of the 9 campaign bytes
		std::uint64_t random[2] = {};
		float         pace[3] = {};   // in force; 0 = none yet
	};

	// A section this DLL does not know, kept byte for byte.
	struct Carried
	{
		std::array<std::uint8_t, kSectionHeaderSize> header{};
		std::vector<std::uint8_t>                    payload;
	};

	// Everything of a campaign that a file carries from save to save.
	struct State
	{
		Campaign             campaign{};
		std::uint32_t        fromSeq = 0, fromKey = 0;  // the file this session's state was loaded from; 0, 0 = a new campaign
		bool                 dllAbsent = false;
		bool                 backfillOwed = false;
		PlugTable            plugins;
		World                world;
		sites::SiteData      sites;
		spine::WorldData     spine;
		std::vector<Carried> carried;
	};

	// What belongs to one save only.
	struct Moment
	{
		std::uint32_t    seq = 0, key = 0;
		bool             amnesty = false;
		float            days = 0;  // GameDaysPassed
		std::uint32_t    gameVersion = 0, pluginVersion = 0;
		std::uint64_t    utcMs = 0;
		std::string_view options;  // section OPTS, for diagnosis only
		std::vector<sites::Queued> queued;  // marker events the frame job has not seen: section UNDR, after the state's own
	};

	// floor(days x 24); 0 for a value that is no time.
	std::uint32_t HourOf(float days);

	std::vector<std::uint8_t> Write(const State& state, const Moment& moment);

	enum class Verdict : std::uint8_t
	{
		Good,
		Bad,    // too short, a wrong mark or CRC, a section that does not fit
		Newer,  // written by a newer DLL in a way this one would misread
	};
	struct Loaded
	{
		State         state;  // fromSeq and fromKey are this file's own seq and key
		std::uint32_t seq = 0, key = 0;
		std::uint32_t writtenFromSeq = 0, writtenFromKey = 0;
		std::uint8_t  flags = 0;
		std::uint16_t format = 0;
		std::uint32_t hour = 0;
		float         days = 0;
		std::uint32_t gameVersion = 0, pluginVersion = 0;
		std::uint64_t utcMs = 0;
		std::string   options;
		std::uint32_t dropped = 0;  // unknown sections without the carry flag
		bool          noLedger = false;  // no section SITE: written before stage W4, the backfill is owed
	};
	// `why` says what is wrong with a Bad file.
	Verdict Read(const std::uint8_t* data, std::size_t size, Loaded& loaded, const char*& why);

	// The state as text, for HostTest's golden files.
	std::string Dump(const Loaded& loaded);

	// --- little-endian bytes ---

	template <class T>
	T GetLe(const std::uint8_t* p)
	{
		T v;  // every platform this runs on is little endian
		std::memcpy(&v, p, sizeof(v));
		return v;
	}
	template <class T>
	void SetLe(std::uint8_t* p, T v)
	{
		std::memcpy(p, &v, sizeof(v));
	}
	template <class T>
	void PushLe(std::vector<std::uint8_t>& out, T v)
	{
		const std::size_t at = out.size();
		out.resize(at + sizeof(v));
		SetLe(out.data() + at, v);
	}

	// One section as it lies in a file. The reader has checked its CRC and that `count` records fit into the payload.
	struct SectionView
	{
		char                tag[5] = {};
		std::uint16_t       version = 0, flags = 0, recordSize = 0;
		std::uint32_t       count = 0, length = 0;
		const std::uint8_t* header = nullptr;
		const std::uint8_t* payload = nullptr;

		// Record `i` in the size this reader knows: a shorter one is filled up with 0, the rest of a longer one is left out.
		template <std::size_t Size>
		std::array<std::uint8_t, Size> Record(std::uint32_t i) const
		{
			std::array<std::uint8_t, Size> out{};
			std::memcpy(out.data(), payload + std::size_t{ i } * recordSize, recordSize < Size ? recordSize : Size);
			return out;
		}
	};
	// The sections of format 1 (readers/V1.cpp). False: `why`.
	bool ReadSectionsV1(const std::vector<SectionView>& sections, Loaded& loaded, const char*& why);
}
