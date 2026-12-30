#include "CampaignId.h"

#include "DataEpoch.h"

#include "Log.h"

#include <cstdio>

namespace ls::save
{
	Campaign BytesOf(const Ids& ids)
	{
		Campaign out;
		for (std::size_t i = 0; i < out.size(); ++i) {
			out[i] = static_cast<std::uint8_t>(ids.campaign[i / 3] >> (i % 3 * 8));
		}
		return out;
	}

	void SetCampaign(Ids& ids, const Campaign& bytes)
	{
		for (std::size_t i = 0; i < 3; ++i) {
			ids.campaign[i] = bytes[i * 3] | std::uint32_t{ bytes[i * 3 + 1] } << 8 | std::uint32_t{ bytes[i * 3 + 2] } << 16;
		}
	}

	std::string FolderName(const Campaign& bytes)
	{
		std::string out;
		for (const std::uint8_t b : bytes) {
			out += "0123456789ABCDEF"[b >> 4];
			out += "0123456789ABCDEF"[b & 15];
		}
		return out;
	}

	std::string FileName(std::uint32_t seq, std::uint32_t key)
	{
		char text[32];
		std::snprintf(text, sizeof(text), "s%08u-%06X.lsv", seq, key);
		return text;
	}

	bool ParseFileName(const std::string& name, std::uint32_t& seq, std::uint32_t& key)
	{
		if (name.size() != 20) {
			return false;
		}
		seq = key = 0;
		for (std::size_t i = 1; i < 9; ++i) {
			if (name[i] < '0' || name[i] > '9') {
				return false;
			}
			seq = seq * 10 + static_cast<std::uint32_t>(name[i] - '0');
		}
		for (std::size_t i = 10; i < 16; ++i) {
			const char          c = name[i];
			const std::uint32_t digit = c >= '0' && c <= '9' ? c - '0' : (c >= 'A' && c <= 'F' ? c - 'A' + 10 : (c >= 'a' && c <= 'f' ? c - 'a' + 10 : 16));
			if (digit > 15) {
				return false;
			}
			key = key * 16 + digit;
		}
		return name[0] == 's' && name[9] == '-' && name.compare(16, 4, ".lsv") == 0;
	}

	std::uint64_t Fnv1a64(const std::uint8_t* data, std::size_t size)
	{
		std::uint64_t h = 0xCBF29CE484222325u;
		for (std::size_t i = 0; i < size; ++i) {
			h = (h ^ data[i]) * 0x100000001B3u;
		}
		return h;
	}

	bool Cells::Find(game::LookupFormFn lookup, std::uint8_t fileIndex, std::uint8_t* (&cells)[5], const char*& why)
	{
		static constexpr const char* kNames[5] = { "LS_CampaignA", "LS_CampaignB", "LS_CampaignC", "LS_SaveSeq", "LS_SaveKey" };
		for (std::uint32_t i = 0; i < 5; ++i) {
			const std::uint32_t id = std::uint32_t{ fileIndex } << 24 | (0x800 + i);
			auto* const         form = fileIndex == DataEpoch::kNotActive ? nullptr : static_cast<std::uint8_t*>(lookup(id));
			// Constant or not a global: the save would not carry it.
			if (!form || game::At<std::uint8_t>(form, game::kForm_Type) != game::kType_Global || game::At<std::uint32_t>(form, game::kForm_Id) != id ||
				(game::At<std::uint32_t>(form, game::kForm_Flags) & game::kFlag_Constant)) {
				why = kNames[i];
				return false;
			}
			cells[i] = form + game::kGlobal_Value;
		}
		return true;
	}

	void Cells::Store(std::uint8_t* const (&cells)[5])
	{
		for (std::uint32_t i = 0; i < 5; ++i) {
			cell_[i].store(cells[i], std::memory_order_seq_cst);
		}
		ready_.store(true, std::memory_order_seq_cst);
	}

	bool Cells::Refresh(game::LookupFormFn lookup, std::uint8_t fileIndex, const char*& why)
	{
		std::uint8_t* cells[5] = {};
		bool          all = false;
		const auto    find = [&] {
			all = Find(lookup, fileIndex, cells, why);
			return true;
		};
		const auto store = [&] {
			if (all) {
				Store(cells);
			} else {
				ready_.store(false, std::memory_order_seq_cst);
			}
		};
		if (!g_dataEpoch.Keep(find, store, [&] { Forget(); })) {
			why = "";
			return false;
		}
		return all;
	}

	void Cells::Renew(game::LookupFormFn lookup, std::uint8_t fileIndex)
	{
		std::uint8_t* cells[5] = {};
		const char*   why = "";
		if (Find(lookup, fileIndex, cells, why)) {
			Store(cells);
		} else {
			Forget();
		}
	}

	void Cells::Forget()
	{
		ready_.store(false, std::memory_order_seq_cst);
		for (auto& cell : cell_) {
			cell.store(nullptr, std::memory_order_seq_cst);
		}
	}

	void Cells::ReadRaw(Raw& values) const
	{
		for (std::size_t i = 0; i < 5; ++i) {
			const std::uint8_t* const cell = cell_[i].load(std::memory_order_relaxed);
			values[i] = cell ? game::LoadF(cell) : 0.0f;
		}
	}

	void Cells::WriteRaw(const Raw& values) const
	{
		for (std::size_t i = 0; i < 5; ++i) {
			if (std::uint8_t* const cell = cell_[i].load(std::memory_order_relaxed)) {
				game::StoreF(cell, values[i]);
			}
		}
	}

	Ids Cells::Read() const
	{
		Raw raw;
		ReadRaw(raw);
		const auto id = [](float v) { return v >= 0 && v < static_cast<float>(kIdLimit) ? static_cast<std::uint32_t>(v) : 0u; };
		return { { id(raw[0]), id(raw[1]), id(raw[2]) }, id(raw[3]), id(raw[4]) };
	}

	void Cells::Write(const Ids& ids) const
	{
		const Raw raw = { static_cast<float>(ids.campaign[0]), static_cast<float>(ids.campaign[1]), static_cast<float>(ids.campaign[2]), static_cast<float>(ids.seq),
			static_cast<float>(ids.key) };
		WriteRaw(raw);
	}

	void LogCampaign(const Cells& cells)
	{
		Cells::Raw v;
		cells.ReadRaw(v);
		log::Line("LS campaign A=%.9g B=%.9g C=%.9g seq=%.9g key=%.9g", static_cast<double>(v[0]), static_cast<double>(v[1]), static_cast<double>(v[2]), static_cast<double>(v[3]),
			static_cast<double>(v[4]));
	}
}
