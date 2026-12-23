// The per-save file on Linux: format 1, the form on disk, the campaign's way through saves and loads with files in memory
// (every case of Docs/PLAN-STARTER.md 3.5), the LD2 guard, retention, golden files (12.1 items 5 and 9).
#include "HostTest.h"
#include "HostTestCampaign.h"

#include "CampaignId.h"
#include "CoSave.h"
#include "Files.h"
#include "FormDisk.h"
#include "GroupRows.h"
#include "LoadGuard.h"
#include "Notice.h"
#include "Session.h"
#include "SettingLimits.h"

#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <type_traits>

using namespace ls;
using namespace ls::save;
using namespace hosttest;

namespace
{
	using Bytes = std::vector<std::uint8_t>;

	Bytes WriteFile(const State& s, const Moment& m) { return save::Write(s, m); }
	Verdict ReadBytes(const Bytes& b, Loaded& l)
	{
		const char* why = "";
		return save::Read(b.data(), b.size(), l, why);
	}

	// A file taken apart and put together again with fresh CRCs.
	struct Parts
	{
		Bytes header;
		struct Section
		{
			Bytes header, payload;
		};
		std::vector<Section> sections;

		explicit Parts(const Bytes& file) : header(file.begin(), file.begin() + kHeaderSize)
		{
			for (std::size_t at = kHeaderSize; at < file.size();) {
				const std::uint32_t length = GetLe<std::uint32_t>(file.data() + at + 16);
				const auto          h = file.begin() + static_cast<std::ptrdiff_t>(at);
				sections.push_back({ Bytes(h, h + kSectionHeaderSize), Bytes(h + kSectionHeaderSize, h + kSectionHeaderSize + length) });
				at += kSectionHeaderSize + length + 4;
			}
		}
		Section* Find(const char* tag)
		{
			for (Section& s : sections) {
				if (std::memcmp(s.header.data(), tag, 4) == 0) return &s;
			}
			return nullptr;
		}
		void Add(const char* tag, std::uint16_t version, std::uint16_t flags, Bytes payload)
		{
			Bytes h(kSectionHeaderSize, 0);
			std::memcpy(h.data(), tag, 4);
			SetLe(h.data() + 4, version);
			SetLe(h.data() + 6, flags);
			SetLe<std::uint32_t>(h.data() + 12, 1);
			sections.push_back({ h, std::move(payload) });
		}
		Bytes Join()
		{
			Bytes out = header;
			SetLe(out.data() + 10, static_cast<std::uint16_t>(sections.size()));
			SetLe(out.data() + 68, Crc32(out.data(), 68));
			for (Section& s : sections) {
				SetLe(s.header.data() + 16, static_cast<std::uint32_t>(s.payload.size()));
				const std::size_t at = out.size();
				out.insert(out.end(), s.header.begin(), s.header.end());
				out.insert(out.end(), s.payload.begin(), s.payload.end());
				PushLe(out, Crc32(out.data() + at, out.size() - at));
			}
			return out;
		}
	};

	State FullState()
	{
		State s;
		s.campaign = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
		s.fromSeq = 41;
		s.fromKey = 0xABCDEF;
		s.dllAbsent = s.backfillOwed = true;
		s.plugins.IndexOf("Starfield.esm");
		s.plugins.IndexOf("LivingStarfield.esm");
		s.world = { 5000, 12, 3, 1, 0x1122334455667788u, { 0x0102030405060708u, 0x1112131415161718u }, { 0.5f, 1.0f, 2.0f } };
		sites::Entry a, b;  // every field another value
		a.site = { 0xA1A2A3A4A5A6A7A8u, { 0, 0x100007 }, { 1, 0x200001 }, { 0, 0x300001 }, { FormRef::kRunTime, 0xFF800001 }, { FormRef::kRunTime, 0xFF000001 }, 0.1, -1.25, 1, 0, 0x211,
			10, 11, 12, 13, 14, 1767225600001u, 40, 2, 3 };
		a.status = { 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 };
		b.site.identity = 0xB1;
		b.site.kind = 2;
		b.site.flags = 0x41;
		b.site.marker = { 0, 0x5000 };
		s.sites.entries = { a, b };
		s.sites.pending = { { { FormRef::kRunTime, 0xFF000002 }, { 0, 0x100008 }, { 1, 0x200002 }, 1.5, -0.75, 4999, 'S' } };
		s.sites.undrained = { { { 0, 0x5001 }, 2, 4998 } };
		s.sites.tombs = { { 0xC1C2C3C4C5C6C7C8u, 4000, 17, 0x210 } };
		s.spine.bodies.push_back({ { 0, 0x05DEB5 }, 7, 4, 41, 42, 7, 43, 44, 0x8000000000000005u, 45, 46, 47, 48, 49, 50, 51, 52, 53 });
		s.spine.bodies.push_back({ { 1, 0x000999 } });
		s.spine.presences = { { { 0, 0x05DEB5 }, 63, 1.5f, 0.25f, 54, 55, 56 } };
		s.spine.systems = { { { 0, 0x0149F0 }, 57, 58, 59 } };
		s.spine.factions = { { 3, 60, 14.5f, 6.25f, 61, { 0, 0x05DEB6 }, 62 } };
		s.spine.events = { { 63, 1, { 1, 3 }, { 0, 0x05DEB5 }, 0xD1D2D3D4D5D6D7D8u, 0xE1E2E3E4E5E6E7E8u }, { 64, 2, {}, {}, 1, 2 } };
		return s;
	}
	Moment FullMoment()
	{
		Moment m;
		m.seq = 42;
		m.key = 0x123456;
		m.amnesty = true;
		m.days = 208.375f;
		m.gameVersion = 0x01100F40;
		m.pluginVersion = 0x00010000;
		m.utcMs = 1767225600000u;
		m.options = "LS_Density_SitesPerBlock=10\nLS_Spacing_Standard=300\n";
		m.queued = { { { FormRef::kRunTime, 0xFF800007 }, 1, 5001 } };
		return m;
	}
	std::string SitesOf(const State& s)  // as text: every field
	{
		Loaded l;
		l.state.sites = s.sites;
		l.state.spine = s.spine;
		return Dump(l);
	}
	// What a file of the two holds: UNDR has the state's events and then those of the queue.
	State InFile(State s, const Moment& m)
	{
		s.sites.undrained.insert(s.sites.undrained.end(), m.queued.begin(), m.queued.end());
		return s;
	}
	bool Same(const State& a, const State& b)
	{
		bool ok = a.campaign == b.campaign && a.dllAbsent == b.dllAbsent && a.backfillOwed == b.backfillOwed && a.plugins.Names() == b.plugins.Names() &&
		          a.world.tickHour == b.world.tickHour && a.world.startHour == b.world.startHour && a.world.simVersion == b.world.simVersion &&
		          a.world.runInDone == b.world.runInDone && a.world.seed == b.world.seed && std::equal(a.world.random, a.world.random + 2, b.world.random) &&
		          std::equal(a.world.pace, a.world.pace + 3, b.world.pace) && a.carried.size() == b.carried.size();
		ok = ok && SitesOf(a) == SitesOf(b);
		for (std::size_t i = 0; ok && i < a.carried.size(); ++i) {
			ok = a.carried[i].header == b.carried[i].header && a.carried[i].payload == b.carried[i].payload;
		}
		return ok;
	}
}

static void TestFormat()
{
	const auto text = reinterpret_cast<const std::uint8_t*>("123456789");
	Check(Crc32(text, 9) == 0xCBF43926u && Crc32(text, 0) == 0, "file: CRC-32 of \"123456789\" is CBF43926");
	{
		Ids            ids;
		const Campaign c = { 0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0xF0 };
		SetCampaign(ids, c);
		std::uint32_t seq = 0, key = 0;
		Check(ids.campaign[0] == 0x452301 && ids.campaign[2] == 0xF0EFCD && BytesOf(ids) == c && FolderName(c) == "0123456789ABCDEFF0" &&
		          FileName(12, 0xA1B2C) == "s00000012-0A1B2C.lsv" && ParseFileName("s00000012-0A1B2C.lsv", seq, key) && seq == 12 && key == 0xA1B2C &&
		          !ParseFileName("s00000012-0A1B2C.lsv.bad", seq, key) && !ParseFileName("s0000001x-0A1B2C.lsv", seq, key) && !ParseFileName("s00000012-0A1B2G.lsv", seq, key) &&
		          !ParseFileName("", seq, key) && FileName(kIdLimit - 1, kIdLimit - 1).size() == 20,
			"file: campaign bytes, folder name and file name, there and back");
	}
	{
		PlugTable t;
		const bool ok = t.IndexOf("Starfield.esm") == 0 && t.IndexOf("Mod.esm") == 1 && t.IndexOf("STARFIELD.ESM") == 0 && t.IndexOf("") == PlugTable::kFull && t.Names().size() == 2;
		std::vector<std::string> names = t.Names();
		names.resize(0xFFFE, "x");
		t.Set(std::move(names));
		Check(ok && t.IndexOf("one more.esm") == PlugTable::kFull && t.Name(0xFFFE) == nullptr, "file: PLUG: one index per name, case ignored, append only, full at 0xFFFE");
	}
	const State  s = FullState();
	const Moment m = FullMoment();
	const Bytes  file = WriteFile(s, m);
	Loaded       l;
	{
		const bool good = ReadBytes(file, l) == Verdict::Good;
		Check(good && Same(l.state, InFile(s, m)) && l.seq == 42 && l.key == 0x123456 && l.writtenFromSeq == 41 && l.writtenFromKey == 0xABCDEF && l.state.fromSeq == 42 &&
		          l.state.fromKey == 0x123456 && l.flags == (kFile_Amnesty | kFile_DllAbsent | kFile_Backfill) && l.hour == 5001 && l.days == 208.375f &&
		          l.gameVersion == m.gameVersion && l.pluginVersion == m.pluginVersion && l.utcMs == m.utcMs && l.options == m.options && l.dropped == 0 && l.format == 1,
			"file: round trip of header, PLUG, WRLD and OPTS");
		State empty;
		Check(ReadBytes(WriteFile(empty, Moment{}), l) == Verdict::Good && Same(l.state, empty) && l.flags == kFile_NoSim, "file: round trip of an empty state");
		Check(HourOf(0) == 0 && HourOf(1.0f) == 24 && HourOf(0.99f) == 23 && HourOf(-1) == 0 && HourOf(NAN) == 0 && HourOf(1e30f) == 0, "file: hours of a clock value");
	}
	{
		Loaded     x;
		const bool good = ReadBytes(file, x) == Verdict::Good && x.state.sites.entries.size() == 2 && x.state.sites.undrained.size() == 2 && x.state.sites.undrained[1].hour == 5001 &&
		                  !x.noLedger;
		// The places the table of 6.1 gives.
		const Bytes site = Parts(file).Find("SITE")->payload, status = Parts(file).Find("SITS")->payload;
		const bool  places = site.size() == 192 && status.size() == 64 && GetLe<std::uint64_t>(site.data()) == 0xA1A2A3A4A5A6A7A8u && GetLe<double>(site.data() + 38) == 0.1 &&
		                    site[54] == 1 && GetLe<std::uint16_t>(site.data() + 56) == 0x211 && GetLe<std::uint32_t>(site.data() + 70) == 13 && GetLe<std::uint16_t>(site.data() + 90) == 3 &&
		                    status[24] == 27 && GetLe<std::uint32_t>(status.data() + 28) == 31;
		Check(good && places, "file: round trip of SITE, SITS, PEND, UNDR (the state's and the queue's) and TOMB, every field at its place");
		// The places of 7.3, as the writer's comments give them.
		const auto payload = [&](const char* tag) { return Parts(file).Find(tag)->payload; };
		const Bytes body = payload("BODY"), presence = payload("BDFC"), system = payload("SYST"), faction = payload("FACT"), event = payload("EVNT");
		Check(body.size() == 112 && body[8] == 4 && GetLe<std::uint32_t>(body.data() + 10) == 42 && GetLe<std::uint16_t>(body.data() + 14) == 7 &&
		          GetLe<std::uint64_t>(body.data() + 22) == 0x8000000000000005u && body[30] == 45 && GetLe<std::uint32_t>(body.data() + 34) == 49 && GetLe<std::uint16_t>(body.data() + 48) == 53 &&
		          std::all_of(body.begin() + 50, body.begin() + 56, [](std::uint8_t b) { return b == 0; }) && presence.size() == 20 && GetLe<float>(presence.data() + 8) == 1.5f &&
		          GetLe<std::uint16_t>(presence.data() + 18) == 56 && system.size() == 24 && GetLe<std::uint32_t>(system.data() + 8) == 58 && faction.size() == 24 &&
		          GetLe<float>(faction.data() + 4) == 14.5f && faction[22] == 62 && event.size() == 64 && GetLe<std::uint64_t>(event.data() + 16) == 0xD1D2D3D4D5D6D7D8u &&
		          GetLe<std::uint64_t>(event.data() + 24) == 0xE1E2E3E4E5E6E7E8u,
			"file: BODY 56, BDFC 20, SYST 24, FACT 24 and EVNT 32 bytes a record, every field at its place");
		{
			Parts brief(file);
			auto& cut = *brief.Find("SYST");
			SetLe<std::uint16_t>(cut.header.data() + 8, 12);
			cut.payload.resize(12);
			Loaded v, w;
			const bool refused = ReadBytes(brief.Join(), v) == Verdict::Bad;
			Parts zero(file);
			zero.Find("BODY")->payload[8] = 0;
			State many;
			for (std::uint32_t i = 0; i < spine::kKeepEvents + 5; ++i) many.spine.Log({ i, 1, {}, {}, 0, 0 });
			Check(refused && ReadBytes(zero.Join(), w) == Verdict::Good && w.state.spine.bodies[0].level == spine::kLevel_Sparse && many.spine.events.size() == spine::kKeepEvents &&
			          many.spine.events.front().hour == 5 && many.spine.events.back().hour == spine::kKeepEvents + 4,
				"file: a body never has level 0; too short a record is refused; the event log keeps the newest 1,024");
		}
		{
			// BODY of version 1: flag 1 meant "closed".
			State old;
			old.plugins.IndexOf("Mod.esm");
			old.plugins.IndexOf("Starfield.esm");
			const auto add = [&](std::uint16_t plugin, std::uint32_t local, std::uint16_t flags) {
				spine::BodyRecord b;
				b.body = { plugin, local };
				b.flags = flags;
				old.spine.bodies.push_back(b);
			};
			add(1, 0x05DEB5, 7);  // Earth, closed
			add(1, 0x03F59E, 6);  // Vectera, opened
			add(1, 0x03F59A, 6);  // Mars never was closed
			add(0, 0x05DEB5, 0);  // another plugin's
			Parts one(WriteFile(old, Moment{}));
			const bool two = GetLe<std::uint16_t>(one.Find("BODY")->header.data() + 4) == 2;
			SetLe<std::uint16_t>(one.Find("BODY")->header.data() + 4, 1);
			std::rotate(one.sections.begin(), one.sections.begin() + 1, one.sections.end());  // PLUG last
			Loaded v, w;
			const bool  read = ReadBytes(one.Join(), v) == Verdict::Good && v.state.spine.bodies.size() == 4;
			const auto& b = v.state.spine.bodies;
			const bool  turned = read && b[0].flags == 6 && b[1].flags == 7 && b[2].flags == 6 && b[3].flags == 0;
			const bool  same = ReadBytes(WriteFile(v.state, Moment{}), w) == Verdict::Good && SitesOf(w.state) == SitesOf(v.state);
			Parts       both(WriteFile(old, Moment{}));
			both.sections.push_back(*one.Find("BODY"));
			Check(two && turned && same && ReadBytes(both.Join(), w) == Verdict::Bad, "file: BODY version 1 is read: its \"closed\" becomes \"not opened\", an open one of its five bodies \"opened\"; two versions in one file are bad");
		}
		// SITS in another order and with a stranger; no SITE at all.
		Parts p(file);
		auto& st = *p.Find("SITS");
		std::swap_ranges(st.payload.begin(), st.payload.begin() + 32, st.payload.begin() + 32);
		Loaded y, z;
		const bool joined = ReadBytes(p.Join(), y) == Verdict::Good && SitesOf(y.state) == SitesOf(x.state);
		State owes = s;
		owes.backfillOwed = false;
		Parts clean(WriteFile(owes, m));
		std::erase_if(clean.sections, [](const Parts::Section& s) { return std::memcmp(s.header.data(), "SITE", 4) == 0; });
		const bool with = ReadBytes(WriteFile(owes, m), z) == Verdict::Good && !z.state.backfillOwed;
		Check(joined && with && ReadBytes(clean.Join(), z) == Verdict::Good && z.noLedger && z.state.backfillOwed && z.state.sites.entries.empty(),
			"file: SITS finds its site whatever the order; a file without SITE owes the backfill");
	}
	{
		bool shorter = true, flipped = true;
		for (std::size_t n = 0; n < file.size(); ++n) {
			shorter &= ReadBytes(Bytes(file.begin(), file.begin() + static_cast<std::ptrdiff_t>(n)), l) == Verdict::Bad;
		}
		for (std::size_t n = 0; n < file.size() * 8; ++n) {
			Bytes b = file;
			b[n / 8] ^= static_cast<std::uint8_t>(1 << (n % 8));
			flipped &= ReadBytes(b, l) == Verdict::Bad;
		}
		Bytes longer = file;
		longer.push_back(0);
		Check(shorter && ReadBytes(longer, l) == Verdict::Bad, "file: cut at every length, or with a byte more: bad");
		Check(flipped, "file: every single changed bit: bad (header CRC or section CRC)");
	}
	{
		// Good CRCs over wrong numbers: never read out of bounds, always bad.
		const auto with = [&](const auto& change) {
			Parts p(file);
			change(p);
			return ReadBytes(p.Join(), l);
		};
		bool ok = with([](Parts& p) { SetLe<std::uint32_t>(p.Find("WRLD")->header.data() + 12, 0x7FFFFFFF); }) == Verdict::Bad;
		ok &= with([](Parts& p) { SetLe<std::uint32_t>(p.Find("PLUG")->header.data() + 12, 0xFFFFFFFF); }) == Verdict::Bad;
		ok &= with([](Parts& p) { SetLe<std::uint16_t>(p.Find("PLUG")->payload.data(), 0xFFFF); }) == Verdict::Bad;
		ok &= with([](Parts& p) { p.sections.erase(p.sections.begin() + 1); }) == Verdict::Bad;  // no WRLD
		ok &= with([](Parts& p) { p.sections.push_back(p.sections[0]); }) == Verdict::Bad;       // PLUG twice
		ok &= with([](Parts& p) { SetLe<std::uint16_t>(p.header.data() + 8, 0xFFFF); }) == Verdict::Bad;
		ok &= with([](Parts& p) { SetLe<std::uint16_t>(p.header.data() + 4, 0); }) == Verdict::Bad;
		Check(ok, "file: wrong counts, lengths and section lists behind good CRCs: bad");
	}
	{
		Parts longer(file), shorter(file);
		auto& a = *longer.Find("WRLD");
		SetLe<std::uint16_t>(a.header.data() + 8, 80);
		a.payload.resize(80, 0x55);
		auto& b = *shorter.Find("WRLD");
		SetLe<std::uint16_t>(b.header.data() + 8, 40);
		b.payload.resize(40);
		Loaded     x, y;
		const bool ok = ReadBytes(longer.Join(), x) == Verdict::Good && Same(x.state, InFile(s, m)) && ReadBytes(shorter.Join(), y) == Verdict::Good &&
		                y.state.world.random[1] == s.world.random[1] && y.state.world.pace[0] == 0;
		Check(ok, "file: a longer record is read as far as it is known, a shorter one is filled with 0");
	}
	{
		Parts newer(file), other(file);
		SetLe<std::uint16_t>(newer.header.data() + 4, 7);
		SetLe<std::uint16_t>(newer.header.data() + 6, 2);
		SetLe<std::uint16_t>(other.header.data() + 4, 7);
		Check(ReadBytes(newer.Join(), l) == Verdict::Newer && ReadBytes(other.Join(), l) == Verdict::Good && Same(l.state, InFile(s, m)) && l.format == 7,
			"file: a format whose oldest reader is newer than ours is refused; a newer format that ours may read is read");
	}
	{
		// A section of a later version: kept over three saves while PLUG grows, byte for byte; without the flag dropped.
		Parts p(file);
		Bytes payload;
		for (int i = 0; i < 300; ++i) payload.push_back(static_cast<std::uint8_t>(i * 7));
		p.Add("FUTR", 3, kSection_Carry, payload);
		p.Add("WRLD", 9, kSection_Carry, { 1, 2, 3 });  // a known tag in an unknown version
		p.Add("GONE", 1, 0, { 9, 9 });
		Bytes bytes = p.Join();
		bool  ok = true;
		for (int save = 0; save < 3; ++save) {
			Loaded x;
			ok &= ReadBytes(bytes, x) == Verdict::Good && x.dropped == (save == 0 ? 1u : 0u) && x.state.carried.size() == 2 && x.state.carried[0].payload == payload &&
			      std::memcmp(x.state.carried[0].header.data(), "FUTR", 4) == 0 && GetLe<std::uint16_t>(x.state.carried[0].header.data() + 4) == 3 &&
			      x.state.carried[1].payload == Bytes{ 1, 2, 3 } && x.state.plugins.Names().size() == 2u + static_cast<unsigned>(save);
			ok &= *x.state.plugins.Name(0) == "Starfield.esm" && *x.state.plugins.Name(1) == "LivingStarfield.esm";
			x.state.plugins.IndexOf("New" + std::to_string(save) + ".esm");
			bytes = WriteFile(x.state, m);
		}
		Check(ok, "file: an unknown section with the carry flag survives three saves in which PLUG grows; one without it is dropped");
	}
	{
		// The ledger at its limit, with as many sites waiting and every tomb: under 5 ms.
		State big = s;
		for (const std::uint32_t entries : { 0u, 200u, 2000u }) {
			big.sites.entries.assign(entries, s.sites.entries[0]);
			big.sites.pending.assign(entries, s.sites.pending[0]);
			big.sites.tombs.assign(entries ? limits::kKeepTombs : 0, s.sites.tombs[0]);
			big.spine.bodies.assign(entries ? 1726 : 0, s.spine.bodies[0]);  // every body and system of the game, the whole event log
			big.spine.presences.assign(entries, s.spine.presences[0]);
			big.spine.systems.assign(entries ? 120 : 0, s.spine.systems[0]);
			big.spine.events.assign(entries ? spine::kKeepEvents : 0, s.spine.events[0]);
			const char* const folder = std::getenv("TMPDIR");
			const std::string path = std::string(folder ? folder : ".") + "/hosttest.lsv";
			double            best = 1e9;
			std::size_t       size = 0;
			for (int i = 0; i < 9; ++i) {
				const auto  begun = std::chrono::steady_clock::now();
				const Bytes b = WriteFile(big, m);
				std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
				best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begun).count());
				size = b.size();
			}
			std::remove(path.c_str());
			char what[160];
			std::snprintf(what, sizeof(what), "file: serialize and write %u sites and as much of the world: %.2f ms for %zu bytes (limit 5 ms, no flush)", entries, best, size);
			Check(best < 5, what);
		}
	}
}

// No field is added to a frozen record, not even into its spare bytes. The records in memory are filled with FF as raw bytes,
// so a new member is not 0 either, and in the file every byte must be FF but the spare ones.
static void TestSpareBytes()
{
	const auto full = [](auto& record) {
		static_assert(std::is_trivially_copyable_v<std::remove_reference_t<decltype(record)>>);
		std::memset(static_cast<void*>(&record), 0xFF, sizeof(record));
	};
	State  s;
	Moment m;
	full(s.world);
	full(s.sites.entries.emplace_back());
	full(s.sites.pending.emplace_back());
	full(s.sites.undrained.emplace_back());
	full(s.sites.tombs.emplace_back());
	full(s.spine.bodies.emplace_back());
	full(s.spine.presences.emplace_back());
	full(s.spine.systems.emplace_back());
	full(s.spine.factions.emplace_back());
	full(s.spine.events.emplace_back());
	m.seq = m.key = m.gameVersion = m.pluginVersion = 0xFFFFFFFF;
	m.utcMs = ~0ull;
	m.days = 208.375f;
	struct Range
	{
		std::size_t from, to;
	};
	const struct
	{
		const char*        tag;
		std::size_t        size;
		std::vector<Range> spare;
	} records[] = { { "WRLD", 64, { { 11, 16 }, { 52, 64 } } }, { "SITE", 96, { { 92, 96 } } }, { "SITS", 32, {} }, { "PEND", 40, { { 39, 40 } } }, { "UNDR", 12, { { 7, 8 } } },
		{ "TOMB", 16, { { 13, 14 } } }, { "BODY", 56, { { 50, 56 } } }, { "BDFC", 20, {} }, { "SYST", 24, { { 14, 24 } } }, { "FACT", 24, { { 23, 24 } } }, { "EVNT", 32, {} } };
	const Bytes file = WriteFile(s, m);
	Parts       parts(file);
	bool        ok = GetLe<std::uint16_t>(file.data() + 22) == 0 && GetLe<std::uint32_t>(file.data() + 64) == 0;
	for (const Parts::Section& section : parts.sections) ok &= GetLe<std::uint16_t>(section.header.data() + 10) == 0;
	Parts used = parts;  // the same with something in the spare bytes, as if a later DLL had put it there
	for (const auto& r : records) {
		Parts::Section* const section = parts.Find(r.tag);
		if (!section || section->payload.size() != r.size || GetLe<std::uint16_t>(section->header.data() + 8) != r.size) {
			ok = false;
			continue;
		}
		for (std::size_t i = 0; i < r.size; ++i) {
			const bool spare = std::any_of(r.spare.begin(), r.spare.end(), [&](const Range& at) { return i >= at.from && i < at.to; });
			if (section->payload[i] != (spare ? 0 : 0xFF)) {
				std::printf("     %s +%zu is %02X\n", r.tag, i, unsigned{ section->payload[i] });
				ok = false;
			}
			if (spare) used.Find(r.tag)->payload[i] = 0x55;
		}
	}
	Check(ok, "file: with FF in every byte of the records in memory, the spare bytes of format 1 are 0 and every other one is FF: no field was added");
	Loaded     l;
	const bool read = ReadBytes(used.Join(), l) == Verdict::Good;
	Parts      again(WriteFile(l.state, m));
	ok = read && again.sections.size() == parts.sections.size();
	for (std::size_t i = 0; ok && i < parts.sections.size(); ++i) ok = again.sections[i].header == parts.sections[i].header && again.sections[i].payload == parts.sections[i].payload;
	Check(ok, "file: what stands in the spare bytes of a file is not read: they are 0 again in the next one");
}

// The files of format 1 are frozen (Docs/PLAN-STARTER.md 3.4). `write` only makes one that is not there: a new format's.
static void TestGolden(const std::string& folder, bool write)
{
	State carried = FullState();
	{
		Parts p(WriteFile(carried, FullMoment()));
		p.Add("FUTR", 3, kSection_Carry, { 1, 2, 3, 4, 5 });
		Loaded l;
		ReadBytes(p.Join(), l);
		carried = l.state;
	}
	const struct
	{
		const char* name;
		State       state;
		Moment      moment;
	} files[] = { { "v1-empty", State{}, Moment{} }, { "v1-full", FullState(), FullMoment() }, { "v1-carried", carried, FullMoment() } };
	for (const auto& f : files) {
		const std::string path = folder + "/" + f.name;
		if (write && !std::ifstream(path + ".lsv")) {
			const Bytes b = WriteFile(f.state, f.moment);
			Loaded      l;
			ReadBytes(b, l);
			std::ofstream(path + ".lsv", std::ios::binary).write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
			std::ofstream(path + ".txt", std::ios::binary) << Dump(l);
		}
		std::ifstream     a(path + ".lsv", std::ios::binary), b(path + ".txt", std::ios::binary);
		const Bytes       bytes{ std::istreambuf_iterator<char>(a), {} };
		const std::string text{ std::istreambuf_iterator<char>(b), {} };
		Loaded            l;
		const bool        good = ReadBytes(bytes, l) == Verdict::Good && !text.empty() && Dump(l) == text && Same(l.state, InFile(f.state, f.moment));
		char              what[160];
		std::snprintf(what, sizeof(what), "golden file %s.lsv: reads as its .txt says, and the writer still makes the same %zu bytes", f.name, bytes.size());
		Check(good && WriteFile(f.state, f.moment) == bytes, what);
	}
	// Files of stages W3 to W5, kept as those wrote them.
	const struct
	{
		const char* name;
		const char* what;
		bool        noLedger;
		std::size_t sites, bodies;
	} old[] = { { "w3-full", "of the stage before the ledger: reads as its .txt says, backfill owed", true, 0, 0 }, { "w4-full", "of the stage before the world state: reads as its .txt says", false, 2, 0 },
		{ "w5-full", "with BODY version 1: reads as its .txt says", false, 2, 2 } };
	for (const auto& f : old) {
		const std::string path = folder + "/" + f.name;
		std::ifstream     a(path + ".lsv", std::ios::binary);
		const Bytes       bytes{ std::istreambuf_iterator<char>(a), {} };
		Loaded            l;
		const bool        read = ReadBytes(bytes, l) == Verdict::Good;
		if (write && !std::ifstream(path + ".txt")) {
			std::ofstream(path + ".txt", std::ios::binary) << Dump(l);
		}
		std::ifstream     b(path + ".txt", std::ios::binary);
		const std::string text{ std::istreambuf_iterator<char>(b), {} };
		char              what[160];
		std::snprintf(what, sizeof(what), "golden file %s.lsv, %s", f.name, f.what);
		Check(read && l.noLedger == f.noLedger && l.state.backfillOwed && l.state.sites.entries.size() == f.sites && l.state.spine.bodies.size() == f.bodies && !text.empty() && Dump(l) == text, what);
	}
}

// An update of the plugin: a save made with the file of an older stage is loaded, played and saved with this one.
static void TestUpgrade(const std::string& folder)
{
	const State now = InFile(FullState(), FullMoment());  // nobody handles the events of UNDR in this session: they stay
	State       w5 = now, w4 = now;
	w5.spine.bodies[0].flags = 6;  // BODY version 1: flag 1 on Earth was "closed", so it is not an opened one
	w4.spine = {};
	State w3 = w4;
	w3.sites = {};
	const struct
	{
		const char*  name;
		const State& want;
	} files[] = { { "w3-full", w3 }, { "w4-full", w4 }, { "w5-full", w5 }, { "v1-full", now } };
	for (const auto& f : files) {
		std::ifstream      in(folder + "/" + f.name + ".lsv", std::ios::binary);
		const Bytes        bytes{ std::istreambuf_iterator<char>(in), {} };
		Campaigns          c;
		const std::string  campaign = FolderName(f.want.campaign);
		Ids                ids;
		SetCampaign(ids, f.want.campaign);
		const std::array<float, 5> save = { static_cast<float>(ids.campaign[0]), static_cast<float>(ids.campaign[1]), static_cast<float>(ids.campaign[2]), 42, static_cast<float>(0x123456) };
		c.files.folders[0][campaign][FileName(42, 0x123456)].bytes = bytes;
		c.days = 208.375f;
		c.Frame();
		c.Load(save);
		State want = f.want;
		want.world.tickHour = 5001;  // no world in this session: the hour is the clock's
		const State held = c.s.Copy();
		bool ok = Same(held, want) && held.fromSeq == 42 && held.fromKey == 0x123456 && !Logged("!!!!") && !Logged("played without this plugin;") && !c.Precise() && c.files.bad.empty();
		// Saved again it is a file of today.
		c.days += 0.5f;
		c.Frame();
		const std::array<float, 5> next = c.Save();
		const Bytes                made = c.files.folders[0][campaign][c.Name(next)].bytes;
		want.world.tickHour = 5013;
		Loaded l;
		ok = ok && next[3] == 43 && ReadBytes(made, l) == Verdict::Good && Same(l.state, want) && l.format == 1 && l.dropped == 0 && !l.noLedger && (l.flags & kFile_Backfill) &&
		     l.writtenFromSeq == 42 && l.writtenFromKey == 0x123456 && GetLe<std::uint16_t>(Parts(made).Find("BODY")->header.data() + 4) == 2;
		// And it is loaded like any other. The old file is as it was.
		c.Load(next);
		ok = ok && Same(c.s.Copy(), want) && c.files.folders[0][campaign][FileName(42, 0x123456)].bytes == bytes;
		char what[160];
		std::snprintf(what, sizeof(what), "upgrade: %s.lsv through a session: every field is in today's state, the next file is one of today, a backfill stays owed", f.name);
		Check(ok, what);
	}
}

// ---------------------------------------------------------------- a form on disk

namespace
{
	struct FakeFile
	{
		alignas(8) std::uint8_t bytes[0x300] = {};
		FakeFile(const char* name, std::uint32_t flags, std::uint8_t full, std::uint8_t medium, std::uint16_t small)
		{
			std::strcpy(reinterpret_cast<char*>(bytes + game::kFile_Name), name);
			SetLe(bytes + game::kFile_Flags, flags);
			bytes[0x218] = full;
			bytes[0x219] = medium;
			SetLe(bytes + 0x21A, small);
		}
	};
	// As the engine lays out the loaded files (0x5B62A0): u32 count and pointer for full, small and medium files.
	struct FileLists
	{
		std::uint32_t fullCount, pad0;
		FakeFile**    full;
		std::uint32_t smallCount, pad1;
		FakeFile**    small;
		std::uint32_t mediumCount, pad2;
		FakeFile**    medium;
	};
	FakeFile  g_master{ "Starfield.esm", 0, 0, 0, 0 };
	FakeFile  g_full{ "LivingStarfield.esm", 0, 0x12, 0, 0 };
	FakeFile  g_medium{ "Medium.esm", kFile_Medium, 0xFD, 0x34, 0 };
	FakeFile  g_small{ "Small.esm", kFile_Small, 0xFE, 0, 0x567 };
	FakeFile* g_fulls[0x13] = {};
	FakeFile* g_smalls[0x568] = {};
	FakeFile* g_mediums[0x35] = {};
	alignas(8) std::uint8_t g_handler[game::kData_FilesByKind + sizeof(FileLists)];

	using LeafFile = void*(__attribute__((ms_abi)) *)(void*, std::uint32_t);
	using LeafLocal = void(__attribute__((ms_abi)) *)(void*, std::uint32_t*);
	LeafFile  g_leafFile = nullptr;
	LeafLocal g_leafLocal = nullptr;
	std::uint32_t g_missingForm = 0;
}

static void TestFormDisk()
{
	// The engine's two functions are leaves without a relocation: run from the exe's own bytes.
	auto* const code = static_cast<std::uint8_t*>(mmap(nullptr, 8192, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
	std::memcpy(code, g_image.data() + kSaveRanges[0].At(), kSaveRanges[0].size);
	std::memcpy(code + 4096, g_image.data() + kSaveRanges[1].At(), kSaveRanges[1].size);
	g_leafFile = reinterpret_cast<LeafFile>(code);
	g_leafLocal = reinterpret_cast<LeafLocal>(code + 4096);
	for (FakeFile*& f : g_fulls) f = &g_master;
	g_fulls[0x12] = &g_full;
	g_smalls[0x567] = &g_small;
	g_mediums[0x34] = &g_medium;
	const FileLists lists{ 0x13, 0, g_fulls, 0x568, 0, g_smalls, 0x35, 0, g_mediums };
	std::memcpy(g_handler + game::kData_FilesByKind, &lists, sizeof(lists));

	FormEngine e;
	e.dataHandler = g_handler;
	e.lookupFile = [](void*, const char* name) -> void* {
		for (FakeFile* f : { &g_master, &g_full, &g_medium, &g_small }) {
			if (std::strcmp(name, reinterpret_cast<const char*>(f->bytes + game::kFile_Name)) == 0) return f;
		}
		return nullptr;
	};
	e.lookupForm = [](std::uint32_t id) -> void* { return id == g_missingForm ? nullptr : &g_handler; };
	e.fileOfId = [](void* lists_, std::uint32_t id) -> void* { return g_leafFile(lists_, id); };
	e.localToRuntime = [](void* file, std::uint32_t* id) { g_leafLocal(file, id); };

	struct Vector
	{
		std::uint32_t id;
		std::uint16_t plugin;
		std::uint32_t local;
		const char*   name;
	};
	const Vector vectors[] = { { 0x0001A2B3, 0, 0x01A2B3, "Starfield.esm" }, { 0x12000802, 1, 0x000802, "LivingStarfield.esm" }, { 0xFD34ABCD, 2, 0xABCD, "Medium.esm" },
		{ 0xFE567ABC, 3, 0xABC, "Small.esm" }, { 0xFF001234, FormRef::kRunTime, 0xFF001234, nullptr }, { 0, FormRef::kNone, 0, nullptr } };
	PlugTable    plugins;
	bool         ok = true;
	for (const Vector& v : vectors) {
		FormRef       ref, back;
		std::uint8_t  disk[FormRef::kSize];
		std::uint32_t id = 1;
		void*         form = nullptr;
		ok &= ToDisk(e, v.id, plugins, ref) == FormFault::Ok && ref.plugin == v.plugin && ref.local == v.local && (!v.name || *plugins.Name(ref.plugin) == v.name);
		SetRef(disk, ref);
		back = GetRef(disk);
		ok &= back == ref && FromDisk(e, back, plugins, id, form) == FormFault::Ok && id == v.id && (form != nullptr) == (v.id != 0);
	}
	Check(ok && plugins.Names().size() == 4, "form on disk: full, medium, small, run-time and no form, there and back through the exe's own two functions");
	{
		// The reader that makes no call, against the exe's own code; also with update files, which have no index.
		static FakeFile update{ "Update.esm", kFile_Update, 0, 0, 0 };
		bool            same = true;
		const auto      compare = [&] {
			void* const files = g_handler + game::kData_FilesByKind;
			for (std::uint32_t top = 0; top < 0xFF; ++top) {
				for (const std::uint32_t low : { 0x000001u, 0x34ABCDu, 0x567ABCu, 0x568001u, 0x35FFFFu, 0xFFFFFFu }) {
					same &= FileOfIdRead(files, top << 24 | low) == g_leafFile(files, top << 24 | low);
				}
			}
		};
		compare();
		FakeFile* const first = g_fulls[1];
		FakeFile* const second = g_fulls[2];
		FakeFile* const third = g_fulls[3];
		g_fulls[1] = &update;
		compare();
		g_fulls[2] = nullptr;
		g_fulls[3] = &update;
		compare();
		g_fulls[1] = first;
		compare();
		g_fulls[2] = second;
		g_fulls[3] = third;
		Check(same && FileOfIdRead(g_handler + game::kData_FilesByKind, 0xFE567ABC) == &g_small, "form on disk: the file of an id without an engine call equals the exe's own function");
	}
	// Another load order: the same bytes name the same forms.
	{
		g_full.bytes[0x218] = 0x05;
		g_small.bytes[0x21A] = 0x01;
		g_small.bytes[0x21B] = 0x00;
		g_medium.bytes[0x219] = 0x02;
		std::uint32_t a = 0, b = 0, c = 0;
		void*         form = nullptr;
		const bool    moved = FromDisk(e, { 1, 0x802 }, plugins, a, form) == FormFault::Ok && FromDisk(e, { 2, 0xABCD }, plugins, b, form) == FormFault::Ok &&
		                   FromDisk(e, { 3, 0xABC }, plugins, c, form) == FormFault::Ok && a == 0x05000802 && b == 0xFD02ABCD && c == 0xFE001ABC;
		bool same = true;
		for (std::uint32_t local = 1; local < 0x1000000; local += 0x1235) {
			for (FakeFile* f : { &g_master, &g_full, &g_medium, &g_small }) {
				std::uint32_t id = local;
				g_leafLocal(f, &id);
				same &= id == RuntimeId(GetLe<std::uint32_t>(f->bytes + game::kFile_Flags), f->bytes[0x218], f->bytes[0x219], GetLe<std::uint16_t>(f->bytes + 0x21A), local);
			}
		}
		Check(moved && same, "form on disk: another load order gives the new run-time ids; the arithmetic of FormDisk.h equals the exe's");
	}
	{
		std::uint32_t id = 1;
		void*         form = &id;
		FormRef       ref;
		bool          bad = FromDisk(e, { 9, 1 }, plugins, id, form) == FormFault::BadIndex && id == 0 && form == nullptr;
		bad &= FromDisk(e, { 3, 0x1ABC }, plugins, id, form) == FormFault::BadLocal && FromDisk(e, { 2, 0x1ABCD }, plugins, id, form) == FormFault::BadLocal &&
		       FromDisk(e, { 0, 0 }, plugins, id, form) == FormFault::BadLocal && FromDisk(e, { FormRef::kRunTime, 0x12000802 }, plugins, id, form) == FormFault::BadLocal;
		g_missingForm = 0x05000999;
		bad &= FromDisk(e, { 1, 0x999 }, plugins, id, form) == FormFault::NoForm && id == 0;
		plugins.IndexOf("Gone.esm");
		bad &= FromDisk(e, { 4, 0x800 }, plugins, id, form) == FormFault::NoFile;
		g_small.bytes[0x218] = 0xFF;
		bad &= FromDisk(e, { 3, 0xABC }, plugins, id, form) == FormFault::NoFile;
		bad &= ToDisk(e, 0x77000001, plugins, ref) == FormFault::NoFile && ref == FormRef{};
		e.dataHandler = nullptr;
		bad &= ToDisk(e, 0x12000802, plugins, ref) == FormFault::NoFile && FromDisk(e, { 1, 0x802 }, plugins, id, form) == FormFault::NoFile;
		Check(bad, "form on disk: a bad index, a local id beyond the plugin's mask, a missing plugin or form are told apart and never give an id");
	}
	munmap(code, 8192);
}

// ---------------------------------------------------------------- the session

static void TestSession()
{
	{
		Campaigns  c;
		SaveReport r;
		c.Save(&r);
		const bool before = r.what == What::NotInStep && g_globals.All() == kNoGlobals && c.files.writes == 0 && !c.Precise();
		c.Frame();
		const auto campaign = c.Folder();
		const bool made = c.Precise() && c.s.InStep() && campaign != "000000000000000000" && g_globals.Get(3) == 0 && !c.s.Copy().backfillOwed && Logged("LS campaign new");
		const auto one = c.Save(&r);
		const bool first = r.what == What::Written && r.seq == 1 && one[3] == 1 && one[4] == static_cast<float>(r.key) && r.key != 0 && r.campaign == campaign;
		c.Frame();
		const auto two = c.Save(&r);
		const auto f = c.File(campaign, c.Name(two));
		Check(before && made && first && r.seq == 2 && two[4] != one[4] && c.files.folders[0][campaign].size() == 2 && f.seq == 2 && FolderName(f.state.campaign) == campaign &&
		          f.flags == kFile_NoSim && f.hour == 2400 && c.s.InStep(),
			"session: a new game: no file before the first frame, then a campaign, precise; each save its own file, named by the globals it carries");
		// Load one, then two, then one again.
		c.Load(one);
		const bool back = c.Precise() && g_globals.All() == one && c.s.Copy().fromSeq == 1 && c.Folder() == campaign;
		c.Load(one);
		const bool twice = std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("LS file s00000001-") == 0; }) == 2 && c.Precise();
		const auto branch = c.Save(&r);
		Check(back && twice && r.seq == 2 && branch[4] != two[4] && c.files.folders[0][campaign].size() == 3 && c.File(campaign, c.Name(branch)).writtenFromSeq == 1,
			"session: a load reads its own file, the same save twice reads it twice; a save from an older one gets another key, nothing is written over");
	}
	{
		// A save between the load's end and the first frame; a save while a load is open.
		Campaigns c;
		c.Frame();
		const auto save = c.Save();
		c.s.PreLoad();
		SaveReport r;
		const auto zero = c.Save(&r);
		const bool open = r.what == What::OpenLoad && zero == kNoGlobals && c.s.LoadOpen() && !c.Precise();
		c.Frame();  // a frame job that did not ask: nothing happens
		const bool quiet = g_globals.All() == kNoGlobals;
		g_globals.Set(save);
		c.s.LoadDone();
		const auto between = c.Save(&r);
		Check(open && quiet && r.what == What::NotInStep && between == save && c.files.writes == 1 && !c.Precise(),
			"session: a save while a load is open or before the first frame after it: no file, the globals untouched, amnesty");
		c.Frame();
		c.Save(&r);
		Check(r.what == What::Written && r.seq == 2 && c.Precise(), "session: after that frame saves are written again");
	}
	{
		// A failed load, then a good load of another campaign, then a save (finding 1 of the first review).
		Campaigns c;
		c.Frame();
		const auto a = c.Save();
		const auto folderA = c.Folder();
		c.Load(kNoGlobals);  // a save from before the plugin: another campaign
		const auto folderB = c.Folder();
		const auto b = c.Save();
		c.Load(a);
		c.days += 1;
		c.Frame();
		const std::uint32_t tick = c.s.Copy().world.tickHour;
		c.s.PreLoad();
		c.s.EndFailedLoad();
		const bool restored = g_globals.All() == a && !c.s.LoadOpen() && !c.s.InStep();
		SaveReport r;
		c.Save(&r);
		const bool none = r.what == What::NotInStep;
		c.Frame();
		const bool keeps = c.Folder() == folderA && c.s.InStep() && c.Precise() && c.s.Copy().world.tickHour == tick && Logged("why=failed load");
		c.s.PreLoad();
		c.s.EndFailedLoad();
		c.Load(b);
		const auto n = c.Save(&r);
		Check(restored && none && keeps && folderA != folderB && r.campaign == folderB && c.File(folderB, c.Name(n)).state.campaign == c.s.Copy().campaign && c.Folder() == folderB,
			"session: a failed load gives the globals back and keeps the state; then a good load of another campaign: the next file is that one's");
	}
	{
		// The ends are counted once, whatever the order.
		Campaigns c;
		c.s.LoadDone();
		c.s.EndFailedLoad();
		const bool unopened = !c.s.LoadOpen() && c.s.LoadsStarted() == 0;
		c.s.PreLoad();
		c.s.PreLoad();  // the end of the first was never seen
		c.s.LoadDone();
		c.s.LoadDone();
		Check(unopened && !c.s.LoadOpen() && c.s.LoadsStarted() == 2, "session: ends without a load count nothing; a load that never ended is closed by the next");
	}
	{
		// The LD2 guard: a true result, a false one, an exception (the MSVC form is driven by LoadTest).
		static Session* session = nullptr;
		Campaigns       c;
		session = &c.s;
		c.Frame();
		const auto save = c.Save();
		const auto run = [&](LoadReadFn read) { return GuardedLoad(read, [] { session->PreLoad(); }, [] { session->EndFailedLoad(); }, 1, 2, 3, 4); };
		const bool good = run([](LoadWord a, LoadWord b, LoadWord x, LoadWord d) -> LoadWord { return a == 1 && b == 2 && x == 3 && d == 4 ? 0xABCD01 : 0; }) == 0xABCD01 &&
		                  c.s.LoadOpen() && g_globals.All() == kNoGlobals;
		g_globals.Set(save);
		FinishedLoad([](LoadWord, LoadWord) -> LoadWord { return 0; }, [] { session->LoadDone(); }, 0, 0);
		c.Frame();
		const bool no = run([](LoadWord, LoadWord, LoadWord, LoadWord) -> LoadWord { return 0xABCD00; }) == 0xABCD00 && !c.s.LoadOpen() && g_globals.All() == save;
		bool       threw = false, threwLate = false;
		try {
			run([](LoadWord, LoadWord, LoadWord, LoadWord) -> LoadWord { throw std::runtime_error("read"); });
		} catch (const std::runtime_error&) {
			threw = !c.s.LoadOpen() && g_globals.All() == save;
		}
		c.s.PreLoad();
		try {
			FinishedLoad([](LoadWord, LoadWord) -> LoadWord { throw std::runtime_error("work"); }, [] { session->LoadDone(); }, 0, 0);
		} catch (const std::runtime_error&) {
			threwLate = !c.s.LoadOpen();
		}
		Check(good && no && threw && threwLate && c.s.LoadsStarted() == 4, "session: the LD2 guard counts the end on false and on an exception, passes every argument and the whole result");
	}
	{
		// Files missing, bad, in trash, unreadable.
		Campaigns  c;
		SaveReport r;
		c.Frame();
		const auto s1 = c.Save(), s2 = c.Save(), s3 = c.Save();
		const auto folder = c.Folder();
		auto&      disk = c.files.folders[0][folder];
		c.files.Move(folder, c.Name(s2), true);
		c.Load(s2);
		const bool trash = c.Precise() && c.s.Copy().fromSeq == 2 && disk.count(c.Name(s2)) == 1 && !Logged("has no file") && Logged("taken back from trash");
		disk.erase(c.Name(s3));
		c.Load(s3);
		State      st = c.s.Copy();
		const bool missing = !c.Precise() && st.backfillOwed && st.fromSeq == 2 && Logged("s00000002") && Logged("is the base, not verified") && c.Folder() == folder;
		const auto s4 = c.Save(&r);
		const auto f4 = c.File(folder, c.Name(s4));
		const bool owed = r.what == What::Written && (f4.flags & kFile_Backfill) && (f4.flags & kFile_Amnesty) && f4.seq == 4;
		c.Load(s4);
		const bool still = !c.Precise() && c.s.Copy().backfillOwed;
		Check(trash && missing && owed && still, "session: a file in trash is taken back; a missing one: the next older file as base, amnesty, backfill owed until it is done");

		// The nearest older file lies in trash: it is the base, not one further back; it stays there.
		{
			const Bytes four = disk[c.Name(s4)].bytes;
			c.files.Move(folder, c.Name(s2), true);
			disk.erase(c.Name(s4));
			g_log.clear();
			c.Load(s4);
			Check(c.s.Copy().fromSeq == 2 && !c.Precise() && Logged("LS !!!! this save has no file: trash: s00000002") && c.files.folders[1][folder].count(c.Name(s2)) == 1,
				"session: the older base is looked for in trash too");
			disk[c.Name(s4)].bytes = four;
			c.files.Move(folder, c.Name(s2), false);
		}
		disk[c.Name(s2)].bytes[100] ^= 1;
		c.Load(s2);
		const bool bad = c.files.bad == std::vector<std::string>{ c.Name(s2) } && !c.Precise() && c.s.Copy().fromSeq == 1;
		disk[c.Name(s1)].bytes.resize(50);
		c.Load(s1);
		const bool none = c.files.bad.size() == 2 && c.s.Copy().fromSeq == 0 && c.s.Copy().backfillOwed && Logged("an empty state") && c.Folder() == folder;
		c.files.unreadable = true;
		const std::size_t files = disk.size();
		c.Load(s4);
		const bool locked = c.files.bad.size() == 2 && disk.size() == files && !c.Precise();
		c.files.unreadable = false;
		c.Load(s4);
		Check(bad && none && locked && c.s.Copy().fromSeq == 4, "session: a file with a wrong CRC becomes .bad; one that cannot be opened now is left alone");

		// Another save's file under this name.
		disk[c.Name(s3)] = disk[c.Name(s4)];
		c.Load(s3);
		Check(c.files.bad.size() == 3 && Logged("it is the file of another save"), "session: a file whose header names another save is not taken");
	}
	{
		// The write fails: the globals name a file that is not there.
		Campaigns  c;
		SaveReport r;
		c.Frame();
		const auto s1 = c.Save();
		c.files.failWrites = true;
		const auto s2 = c.Save(&r);
		const bool failed = r.what == What::Failed && s2[3] == 2 && c.s.InStep();
		c.files.failWrites = false;
		const auto s3 = c.Save(&r);
		const bool goes = r.what == What::Written && r.seq == 3;
		c.Load(s2);
		Check(failed && goes && !c.Precise() && c.s.Copy().fromSeq == 1 && s3[3] == 3 && s1[3] == 1, "session: a failed write is said; its save later loads from the older file, unverified");
	}
	{
		// A newer version's file: nothing of that campaign is written, others are.
		Campaigns  c;
		SaveReport r;
		c.Frame();
		const auto s1 = c.Save();
		const auto folder = c.Folder();
		Parts      p(c.files.folders[0][folder][c.Name(s1)].bytes);
		SetLe<std::uint16_t>(p.header.data() + 4, 9);
		SetLe<std::uint16_t>(p.header.data() + 6, 9);
		c.files.folders[0][folder][c.Name(s1)].bytes = p.Join();
		c.Load(s1);
		const int  writes = c.files.writes;
		const auto after = c.Save(&r);
		const bool closed = r.what == What::NewerFile && after == s1 && c.files.writes == writes && !c.Precise() && c.files.bad.empty();
		c.Load(s1);
		c.Save(&r);
		const bool stays = r.what == What::NewerFile;
		c.Load(kNoGlobals);
		c.Save(&r);
		Check(closed && stays && r.what == What::Written && r.campaign != folder, "session: a newer version's file: amnesty, no file and no change of the globals for that campaign; another is written");
	}
	{
		// A save from before the plugin; the main menu after a game; the DLL absent for a session; clocks.
		Campaigns c;
		c.Load(kNoGlobals);
		const bool old = !c.Precise() && c.s.Copy().backfillOwed && Logged("from before this plugin");
		const auto folder = c.Folder();
		g_globals.Set(kNoGlobals);  // a game reset puts the record values back
		c.Frame();
		const bool fresh = c.Precise() && c.Folder() != folder && !c.s.Copy().backfillOwed;
		Check(old && fresh, "session: globals 0 after a load: a new campaign that owes a backfill; 0 without a load: a new game, precise");
		c.Frame();
		const auto s1 = c.Save();
		c.days += 5;
		c.Load(s1);
		const State absent = c.s.Copy();
		const auto  s2 = c.Save();
		Check(absent.dllAbsent && absent.backfillOwed && !c.Precise() && absent.world.tickHour == HourOf(c.days) && (c.File(c.Folder(), c.Name(s2)).flags & kFile_DllAbsent) &&
		          Logged("played without this plugin"),
			"session: a save ahead of its file's clock: played without the plugin: flag, backfill owed, hours caught up");
		Campaigns d;
		d.Frame();
		const auto save = d.Save();
		d.days += static_cast<float>(limits::kDllAbsentDays / 2);
		d.Load(save);
		const bool tolerant = d.Precise() && !d.s.Copy().dllAbsent && Logged("LS the save's clock is 7.");
		d.days = 50;
		g_log.clear();
		d.Load(save);
		const bool loadBack = Logged("the state's clock is ahead of the loaded save") && !Logged("clock went back") && d.Precise() && d.s.Copy().world.tickHour == 1200;
		d.days = 40;
		d.Frame();
		const bool said = Logged("LS !!!! clock went back tick=1200 now=960");
		d.s.Frame(Clock{});
		Check(tolerant && loadBack && said && d.s.Copy().world.tickHour == 960, "session: a clock a few minutes ahead is no absence; one going back is said, with !!!! only without a load");
	}
	{
		// Forms gone, random numbers gone, the counter at its end.
		Campaigns  c;
		SaveReport r;
		c.Frame();
		g_formGone = true;
		const bool gone = !c.Refresh();
		c.Save(&r);
		const bool closed = r.what == What::NotInStep;
		g_formGone = false;
		c.Refresh();
		c.Save(&r);
		Check(gone && closed && r.what == What::Written, "session: while a global is not there nothing is written");
		g_random = 7;
		g_randomFails = true;
		c.Load(kNoGlobals);
		const auto x = c.Save();
		const auto y = c.Save();
		Check(c.Folder() != "000000000000000000" && x[4] != 0 && y[4] != 0 && x[4] != y[4], "session: without the system's random numbers the clock makes the ids");
		Ids last;
		SetCampaign(last, c.s.Copy().campaign);
		g_globals.Set({ x[0], x[1], x[2], static_cast<float>(kIdLimit - 2), 5 });
		c.Frame();
		c.Save(&r);
		const bool lastOne = r.what == What::Written && r.seq == kIdLimit - 1;
		const auto end = c.Save(&r);
		Check(lastOne && r.what == What::SeqFull && end[3] == static_cast<float>(kIdLimit - 1), "session: the save counter stops at its last value instead of wrapping");
		g_globals.Set({ -1, 5e9f, 0, 0, 0 });
		Check(c.s.cells.Read().NoCampaign(), "session: a global that holds no id reads as 0");
	}
	{
		Campaigns c;
		c.Frame();
		c.s.SetOptions("LS_Density_SitesPerBlock=7\n");
		const auto s1 = c.Save();
		Check(c.File(c.Folder(), c.Name(s1)).options == "LS_Density_SitesPerBlock=7\n", "session: the options in use are written into the file");
	}
}

static void TestRetention()
{
	const std::uint64_t   day = 24ull * 3600 * 1000, now = 2000 * day;
	std::vector<FileInfo> files;
	const auto            add = [&](std::uint32_t seq, std::uint64_t age) { files.push_back({ FileName(seq, seq), seq, seq, now - age * day }); };
	for (std::uint32_t i = 0; i < 500; ++i) add(i, 500 - i);  // seq 499 is 1 day old, seq 0 is 500
	const auto beyond = Beyond(files, now, 400, 30);
	Check(beyond.size() == 100 && std::find(beyond.begin(), beyond.end(), FileName(99, 99)) != beyond.end() && std::find(beyond.begin(), beyond.end(), FileName(100, 100)) == beyond.end(),
		"retention: of 500 old files the newest 400 stay");
	for (FileInfo& f : files) f.modifiedMs = now - 3 * day;
	Check(Beyond(files, now, 400, 30).empty() && Beyond(files, now - 10 * day, 400, 30).empty(), "retention: files younger than 30 days stay, however many; so does one from the future");

	MemoryFiles m;
	for (std::uint32_t i = 0; i < 900; ++i) m.folders[0]["C"][FileName(i, 1)] = { {}, now - (900 - i) * day };
	m.folders[0]["C"]["notes.txt"] = {};
	const RetentionReport r = Retain(m, "C", now);
	const bool            first = r.moved == 500 && r.deleted == 100 && r.failed == 0 && m.folders[0]["C"].size() == 401 && m.folders[1]["C"].size() == 400;
	const RetentionReport again = Retain(m, "C", now);
	Check(first && again.moved == 0 && again.deleted == 0, "retention: 900 files over 900 days: 400 stay, 400 lie in trash, 100 beyond both rules are deleted; a second pass does nothing");
	MemoryFiles young;
	for (std::uint32_t i = 0; i < 900; ++i) young.folders[1]["C"][FileName(i, 1)] = { {}, now - 200 * day };
	Check(Retain(young, "C", now).deleted == 0, "retention: nothing in trash is deleted before a year");
}

void TestSave(const std::string& golden, bool write)
{
	TestFormat();
	TestSpareBytes();
	TestGolden(golden, write);
	TestUpgrade(golden);
	TestFormDisk();
	TestSession();
	TestRetention();
}
