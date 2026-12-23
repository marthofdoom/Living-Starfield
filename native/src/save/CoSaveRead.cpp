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

	namespace
	{
		template <class Add>
		void DumpSites(const sites::SiteData& d, Add&& add)
		{
			const auto id = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
			add("SITE count=%zu", d.entries.size());
			for (const sites::Entry& e : d.entries) {
				const sites::Site&   s = e.site;
				const sites::Status& t = e.status;
				add("  %016llX kind=%u by=%u flags=%u lon=%.17g lat=%.17g", id(s.identity), unsigned{ s.kind }, unsigned{ s.removedBy }, unsigned{ s.flags }, s.longitude,
					s.latitude);
				add("    planet=%04X:%06X layout=%04X:%06X location=%04X:%06X marker=%04X:%06X instance=%04X:%06X", unsigned{ s.planet.plugin }, s.planet.local,
					unsigned{ s.layout.plugin }, s.layout.local, unsigned{ s.location.plugin }, s.location.local, unsigned{ s.marker.plugin }, s.marker.local,
					unsigned{ s.instance.plugin }, s.instance.local);
				add("    hours=%u/%u/%u/%u/%u utc=%llu type=%u category=%u revivals=%u", s.discoveredHour, s.examinedHour, s.firstVisitHour, s.lastTouchHour, s.lastSeenHour,
					id(s.discoveredUtc), unsigned{ s.markerType }, unsigned{ s.markerCategory }, unsigned{ s.revivals });
				add("    holder=%u/%u/%u changes=%u since=%u due=%u condition=%u force=%u boss=%u weight=%u visited=%u", unsigned{ t.holder }, unsigned{ t.builder },
					unsigned{ t.prevHolder }, unsigned{ t.holderChanges }, t.holderSince, t.cleanupDue, unsigned{ t.condition }, unsigned{ t.force }, unsigned{ t.boss },
					unsigned{ t.weight }, t.visitedLast);
			}
			for (const sites::Pending& p : d.pending) {
				add("PEND instance=%04X:%08X planet=%04X:%06X layout=%04X:%06X lon=%.17g lat=%.17g hour=%u route=%c", unsigned{ p.instance.plugin }, p.instance.local,
					unsigned{ p.planet.plugin }, p.planet.local, unsigned{ p.layout.plugin }, p.layout.local, p.longitude, p.latitude, p.hour, p.route);
			}
			for (const sites::Queued& q : d.undrained) {
				add("UNDR ref=%04X:%08X touch=%u hour=%u", unsigned{ q.reference.plugin }, q.reference.local, unsigned{ q.touch }, q.hour);
			}
			for (const sites::Tomb& t : d.tombs) {
				add("TOMB %016llX hour=%u reason=%u flags=%u", id(t.identity), t.hour, unsigned{ t.reason }, unsigned{ t.flags });
			}
		}
	}

	namespace
	{
		template <class Add>
		void DumpWorld(const spine::WorldData& d, Add&& add)
		{
			const auto id = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
			for (const spine::BodyRecord& b : d.bodies) {
				add("BODY %04X:%06X flags=%u level=%u control=%u since=%u holder=%u changes=%u since=%u contesting=%016llX", unsigned{ b.body.plugin }, b.body.local, unsigned{ b.flags },
					unsigned{ b.level }, unsigned{ b.control }, b.levelSince, unsigned{ b.holder }, unsigned{ b.holderChanges }, b.holderSince, id(b.contesting));
				add("    resources=%u mining=%u settlers=%u spacers=%u engagement=%u landing=%u visit=%u visits=%u sites=%u", unsigned{ b.resources }, unsigned{ b.mining },
					unsigned{ b.settlers }, unsigned{ b.spacers }, b.lastEngagement, b.firstLanding, b.lastVisit, unsigned{ b.visits }, unsigned{ b.knownSites });
			}
			for (const spine::PresenceRecord& p : d.presences) {
				add("BDFC %04X:%06X faction=%u strength=%g arriving=%g morale=%u supply=%u flags=%u", unsigned{ p.body.plugin }, p.body.local, unsigned{ p.faction },
					static_cast<double>(p.strength), static_cast<double>(p.arriving), unsigned{ p.morale }, unsigned{ p.supply }, unsigned{ p.flags });
			}
			for (const spine::SystemRecord& s : d.systems) {
				add("SYST %04X:%06X flags=%u visit=%u visits=%u", unsigned{ s.system.plugin }, s.system.local, unsigned{ s.flags }, s.lastVisit, unsigned{ s.visits });
			}
			for (const spine::FactionRecord& f : d.factions) {
				add("FACT %u flags=%u reserve=%g income=%g battered=%u home=%04X:%06X morale=%u", unsigned{ f.id }, unsigned{ f.flags }, static_cast<double>(f.reserve),
					static_cast<double>(f.income), f.batteredUntil, unsigned{ f.home.plugin }, f.home.local, unsigned{ f.morale });
			}
			for (const spine::Event& e : d.events) {
				add("EVNT hour=%u kind=%u factions=%u/%u body=%04X:%06X site=%016llX value=%016llX", e.hour, unsigned{ e.kind }, unsigned{ e.factions[0] }, unsigned{ e.factions[1] },
					unsigned{ e.body.plugin }, e.body.local, id(e.site), id(e.value));
			}
		}
	}

	std::string Dump(const Loaded& l)
	{
		std::string out;
		char        line[320];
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
		if (l.noLedger) {
			add("no SITE, backfill owed=%u", l.state.backfillOwed ? 1u : 0u);
		} else {
			DumpSites(l.state.sites, add);
		}
		DumpWorld(l.state.spine, add);
		out += "OPTS " + l.options + '\n';
		add("dropped=%u", l.dropped);
		for (const Carried& c : l.state.carried) {
			add("carried %.4s version=%u length=%zu crc=%08X", reinterpret_cast<const char*>(c.header.data()), unsigned{ GetLe<std::uint16_t>(c.header.data() + 4) },
				c.payload.size(), Crc32(c.payload.data(), c.payload.size()));
		}
		return out;
	}
}
