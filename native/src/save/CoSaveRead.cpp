#include "CoSave.h"

#include <cstdio>

// Reads a per-save file of any format this DLL knows: the header and the frame of the sections here, their content in the
// reader of the file's format (readers/). A newer format whose "oldest reader" is one of ours is read with that reader.
namespace ls::save
{
	Verdict Read(const std::uint8_t* data, std::size_t size, Loaded& loaded, const char*& why)
	{
		loaded = Loaded{};
		why = "";
		if (size < kHeaderSize || std::memcmp(data, kMagic, 4) != 0) {
			why = "no LSSV header";
			return Verdict::Bad;
		}
		if (GetLe<std::uint32_t>(data + 68) != Crc32(data, 68)) {
			why = "the header's CRC is wrong";
			return Verdict::Bad;
		}
		loaded.format = GetLe<std::uint16_t>(data + 4);
		const auto        oldest = GetLe<std::uint16_t>(data + 6);
		const std::size_t headerSize = GetLe<std::uint16_t>(data + 8);
		const auto        sectionCount = GetLe<std::uint16_t>(data + 10);
		std::memcpy(loaded.state.campaign.data(), data + 12, loaded.state.campaign.size());
		loaded.flags = data[21];
		loaded.seq = GetLe<std::uint32_t>(data + 24);
		loaded.key = GetLe<std::uint32_t>(data + 28);
		loaded.writtenFromSeq = GetLe<std::uint32_t>(data + 32);
		loaded.writtenFromKey = GetLe<std::uint32_t>(data + 36);
		loaded.hour = GetLe<std::uint32_t>(data + 40);
		loaded.days = GetLe<float>(data + 44);
		loaded.gameVersion = GetLe<std::uint32_t>(data + 48);
		loaded.pluginVersion = GetLe<std::uint32_t>(data + 52);
		loaded.utcMs = GetLe<std::uint64_t>(data + 56);
		loaded.state.fromSeq = loaded.seq;
		loaded.state.fromKey = loaded.key;
		loaded.state.dllAbsent = (loaded.flags & kFile_DllAbsent) != 0;
		loaded.state.backfillOwed = (loaded.flags & kFile_Backfill) != 0;
		if (oldest > kFormat) {
			return Verdict::Newer;
		}
		if (loaded.format == 0 || oldest == 0 || oldest > loaded.format || headerSize < kHeaderSize || headerSize > size) {
			why = "the header's numbers do not fit";
			return Verdict::Bad;
		}

		std::vector<SectionView> sections;
		std::size_t              at = headerSize;
		for (std::uint32_t i = 0; i < sectionCount; ++i) {
			if (size - at < kSectionHeaderSize + 4) {
				why = "the file ends inside a section's header";
				return Verdict::Bad;
			}
			SectionView s;
			s.header = data + at;
			std::memcpy(s.tag, s.header, 4);
			s.version = GetLe<std::uint16_t>(s.header + 4);
			s.flags = GetLe<std::uint16_t>(s.header + 6);
			s.recordSize = GetLe<std::uint16_t>(s.header + 8);
			s.count = GetLe<std::uint32_t>(s.header + 12);
			s.length = GetLe<std::uint32_t>(s.header + 16);
			s.payload = s.header + kSectionHeaderSize;
			if (size - at - kSectionHeaderSize - 4 < s.length) {
				why = "the file ends inside a section";
				return Verdict::Bad;
			}
			if (GetLe<std::uint32_t>(s.payload + s.length) != Crc32(s.header, kSectionHeaderSize + s.length)) {
				why = "a section's CRC is wrong";
				return Verdict::Bad;
			}
			if (s.recordSize != 0 && std::uint64_t{ s.recordSize } * s.count > s.length) {
				why = "a section's records do not fit into it";
				return Verdict::Bad;
			}
			sections.push_back(s);
			at += kSectionHeaderSize + s.length + 4;
		}
		if (at != size) {
			why = "bytes after the last section";
			return Verdict::Bad;
		}
		return ReadSectionsV1(sections, loaded, why) ? Verdict::Good : Verdict::Bad;
	}

	std::string Dump(const Loaded& l)
	{
		std::string out;
		char        line[200];
		const auto  add = [&](const char* format, auto... values) {
			std::snprintf(line, sizeof(line), format, values...);
			out += line;
			out += '\n';
		};
		out += "campaign=";
		for (const std::uint8_t b : l.state.campaign) {
			std::snprintf(line, sizeof(line), "%02x", b);
			out += line;
		}
		out += '\n';
		add("format=%u flags=%u seq=%u key=%06X from=%u/%06X", unsigned{ l.format }, unsigned{ l.flags }, l.seq, l.key, l.writtenFromSeq, l.writtenFromKey);
		add("hour=%u days=%.6f game=%08X plugin=%08X utc=%llu", l.hour, static_cast<double>(l.days), l.gameVersion, l.pluginVersion,
			static_cast<unsigned long long>(l.utcMs));
		add("PLUG count=%zu", l.state.plugins.Names().size());
		for (const std::string& name : l.state.plugins.Names()) {
			out += "  " + name + '\n';
		}
		const World& w = l.state.world;
		add("WRLD tick=%u start=%u sim=%u runin=%u seed=%016llX random=%016llX/%016llX pace=%g/%g/%g", w.tickHour, w.startHour, unsigned{ w.simVersion },
			unsigned{ w.runInDone }, static_cast<unsigned long long>(w.seed), static_cast<unsigned long long>(w.random[0]),
			static_cast<unsigned long long>(w.random[1]), static_cast<double>(w.pace[0]), static_cast<double>(w.pace[1]), static_cast<double>(w.pace[2]));
		out += "OPTS " + l.options + '\n';
		add("dropped=%u", l.dropped);
		for (const Carried& c : l.state.carried) {
			add("carried %.4s version=%u length=%zu crc=%08X", reinterpret_cast<const char*>(c.header.data()), unsigned{ GetLe<std::uint16_t>(c.header.data() + 4) },
				c.payload.size(), Crc32(c.payload.data(), c.payload.size()));
		}
		return out;
	}
}
