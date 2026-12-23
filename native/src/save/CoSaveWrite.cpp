#include "CoSave.h"

#include <cmath>

// Writes format 1 (Docs/PLAN-STARTER.md 3.3).
namespace ls::save
{
	std::uint32_t Crc32(const std::uint8_t* data, std::size_t size)
	{
		static const auto table = [] {
			std::array<std::uint32_t, 256> t{};
			for (std::uint32_t i = 0; i < 256; ++i) {
				std::uint32_t c = i;
				for (int k = 0; k < 8; ++k) {
					c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
				}
				t[i] = c;
			}
			return t;
		}();
		std::uint32_t crc = ~0u;
		for (std::size_t i = 0; i < size; ++i) {
			crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
		}
		return ~crc;
	}

	std::uint32_t HourOf(float days)
	{
		const double hours = std::floor(static_cast<double>(days) * 24);
		return hours > 0 && hours < 4294967295.0 ? static_cast<std::uint32_t>(hours) : 0;
	}

	std::uint16_t PlugTable::IndexOf(std::string_view name)
	{
		const auto same = [](std::string_view a, std::string_view b) {  // file names: ASCII case does not count
			if (a.size() != b.size()) {
				return false;
			}
			for (std::size_t i = 0; i < a.size(); ++i) {
				const auto low = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
				if (low(a[i]) != low(b[i])) {
					return false;
				}
			}
			return true;
		};
		for (std::size_t i = 0; i < names_.size(); ++i) {
			if (same(names_[i], name)) {
				return static_cast<std::uint16_t>(i);
			}
		}
		if (names_.size() >= 0xFFFE || name.empty() || name.size() > 0xFFFF) {
			return kFull;
		}
		names_.emplace_back(name);
		return static_cast<std::uint16_t>(names_.size() - 1);
	}

	namespace
	{
		using Bytes = std::vector<std::uint8_t>;

		// Each appends its payload and returns the number of records.
		std::uint32_t Plug(const State& state, const Moment&, Bytes& out)
		{
			for (const std::string& name : state.plugins.Names()) {
				PushLe(out, static_cast<std::uint16_t>(name.size()));
				out.insert(out.end(), name.begin(), name.end());
			}
			return static_cast<std::uint32_t>(state.plugins.Names().size());
		}
		std::uint32_t Wrld(const State& state, const Moment&, Bytes& out)
		{
			const World&       w = state.world;
			const std::size_t  at = out.size();
			out.resize(at + kWorldSize);
			std::uint8_t* const r = out.data() + at;
			SetLe(r + 0, w.tickHour);
			SetLe(r + 4, w.startHour);
			SetLe(r + 8, w.simVersion);
			SetLe(r + 10, w.runInDone);
			SetLe(r + 16, w.seed);
			SetLe(r + 24, w.random[0]);
			SetLe(r + 32, w.random[1]);
			for (std::size_t i = 0; i < 3; ++i) {
				SetLe(r + 40 + i * 4, w.pace[i]);
			}
			return 1;
		}
		std::uint32_t Opts(const State&, const Moment& moment, Bytes& out)
		{
			out.insert(out.end(), moment.options.begin(), moment.options.end());
			return 1;
		}

		struct Section
		{
			char          tag[5];
			std::uint16_t version, flags, recordSize;  // record size 0: strings or text
			std::uint32_t (*write)(const State&, const Moment&, Bytes&);
		};
		constexpr Section kSections[] = {
			{ "PLUG", 1, 0, 0, Plug },  // first: the others refer to it
			{ "WRLD", 1, 0, kWorldSize, Wrld },
			{ "OPTS", 1, kSection_Derived, 0, Opts },
		};
	}

	std::vector<std::uint8_t> Write(const State& state, const Moment& moment)
	{
		Bytes out(kHeaderSize, 0);
		for (const Section& s : kSections) {
			const std::size_t at = out.size();
			out.resize(at + kSectionHeaderSize);
			const std::uint32_t count = s.write(state, moment, out);
			std::uint8_t* const h = out.data() + at;
			std::memcpy(h, s.tag, 4);
			SetLe(h + 4, s.version);
			SetLe(h + 6, s.flags);
			SetLe(h + 8, s.recordSize);
			SetLe(h + 12, count);
			SetLe(h + 16, static_cast<std::uint32_t>(out.size() - at - kSectionHeaderSize));
			PushLe(out, Crc32(out.data() + at, out.size() - at));
		}
		for (const Carried& c : state.carried) {
			const std::size_t at = out.size();
			out.insert(out.end(), c.header.begin(), c.header.end());
			out.insert(out.end(), c.payload.begin(), c.payload.end());
			PushLe(out, Crc32(out.data() + at, out.size() - at));
		}

		std::uint8_t* const h = out.data();
		std::memcpy(h, kMagic, 4);
		SetLe(h + 4, kFormat);
		SetLe(h + 6, kOldestReader);
		SetLe(h + 8, static_cast<std::uint16_t>(kHeaderSize));
		SetLe(h + 10, static_cast<std::uint16_t>(std::size(kSections) + state.carried.size()));
		std::memcpy(h + 12, state.campaign.data(), state.campaign.size());
		h[21] = static_cast<std::uint8_t>((moment.amnesty ? kFile_Amnesty : 0) | (state.dllAbsent ? kFile_DllAbsent : 0) |
		                                  (state.world.simVersion == 0 ? kFile_NoSim : 0) | (state.backfillOwed ? kFile_Backfill : 0));
		SetLe(h + 24, moment.seq);
		SetLe(h + 28, moment.key);
		SetLe(h + 32, state.fromSeq);
		SetLe(h + 36, state.fromKey);
		SetLe(h + 40, HourOf(moment.days));
		SetLe(h + 44, moment.days);
		SetLe(h + 48, moment.gameVersion);
		SetLe(h + 52, moment.pluginVersion);
		SetLe(h + 56, moment.utcMs);
		SetLe(h + 68, Crc32(h, 68));
		return out;
	}
}
