#pragma once
#include "CoSave.h"
#include "Game.h"

#include <atomic>
#include <cstdint>
#include <string>

// Which campaign and which file a save belongs to: the five globals LS_CampaignA, B, C, LS_SaveSeq and LS_SaveKey (0x800
// to 0x804), carried by the save itself (Docs/PLAN-STARTER.md 3.1). No OS call.
namespace ls::save
{
	struct Ids
	{
		std::uint32_t campaign[3] = {};  // 24 bits each
		std::uint32_t seq = 0, key = 0;  // 24 bits each

		bool operator==(const Ids&) const = default;
		bool NoCampaign() const { return (campaign[0] | campaign[1] | campaign[2]) == 0; }
	};
	inline constexpr std::uint32_t kIdLimit = 0x1000000;  // a float holds every integer below

	Campaign      BytesOf(const Ids& ids);
	void          SetCampaign(Ids& ids, const Campaign& bytes);
	std::string   FolderName(const Campaign& bytes);                                          // 18 hex digits
	std::string   FileName(std::uint32_t seq, std::uint32_t key);                             // s00000012-0A1B2C.lsv
	bool          ParseFileName(const std::string& name, std::uint32_t& seq, std::uint32_t& key);  // exactly that form
	std::uint64_t Fnv1a64(const std::uint8_t* data, std::size_t size);

	// The value cells of the five globals. The frame job looks the forms up again at every run; the save and load threads use the
	// cells it left, because they may not call the engine. A full game reset releases the forms and makes new ones: its seats have
	// the cells forgotten before, and found again behind it (core/DataEpoch.h), since a load may follow before any frame.
	class Cells
	{
	public:
		// The frame job and data load. `why` names the first global that is not there or is not one; empty when the forms went away
		// meanwhile: then nothing is kept, and the next run asks again.
		bool Refresh(game::LookupFormFn lookup, std::uint8_t fileIndex, const char*& why);
		void Renew(game::LookupFormFn lookup, std::uint8_t fileIndex);  // DataEpoch::LoadFn: behind the plugin loader
		void Forget();                                                  // DataEpoch::DropFn
		bool Ready() const { return ready_.load(std::memory_order_acquire); }

		using Raw = float[5];
		void ReadRaw(Raw& values) const;
		void WriteRaw(const Raw& values) const;
		Ids  Read() const;  // a value that is no id reads as 0
		void Write(const Ids& ids) const;

	private:
		static bool Find(game::LookupFormFn lookup, std::uint8_t fileIndex, std::uint8_t* (&cells)[5], const char*& why);
		void        Store(std::uint8_t* const (&cells)[5]);

		std::atomic<std::uint8_t*> cell_[5] = {};
		std::atomic<bool>          ready_{ false };
	};

	void LogCampaign(const Cells& cells);
}
