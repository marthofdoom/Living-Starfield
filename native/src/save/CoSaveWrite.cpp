#include "CoSave.h"
#include "FormDisk.h"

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

	std::uint16_t PlugTable::Find(std::string_view name) const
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
		return kFull;
	}

	std::uint16_t PlugTable::IndexOf(std::string_view name)
	{
		if (const std::uint16_t known = Find(name); known != kFull) {
			return known;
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
		// SITE, in the order of the table in 6.1.
		std::uint32_t Sites(const State& state, const Moment&, Bytes& out)
		{
			const std::size_t at = out.size();
			out.resize(at + state.sites.entries.size() * kSiteSize);
			std::uint8_t* r = out.data() + at;
			for (const sites::Entry& e : state.sites.entries) {
				const sites::Site& s = e.site;
				SetLe(r + 0, s.identity);
				SetRef(r + 8, s.planet);
				SetRef(r + 14, s.layout);
				SetRef(r + 20, s.location);
				SetRef(r + 26, s.marker);
				SetRef(r + 32, s.instance);
				SetLe(r + 38, s.longitude);
				SetLe(r + 46, s.latitude);
				r[54] = s.kind;
				r[55] = s.removedBy;
				SetLe(r + 56, s.flags);
				SetLe(r + 58, s.discoveredHour);
				SetLe(r + 62, s.examinedHour);
				SetLe(r + 66, s.firstVisitHour);
				SetLe(r + 70, s.lastTouchHour);
				SetLe(r + 74, s.lastSeenHour);
				SetLe(r + 78, s.discoveredUtc);
				SetLe(r + 86, s.markerType);
				SetLe(r + 88, s.revivals);
				SetLe(r + 90, s.markerCategory);
				r += kSiteSize;
			}
			return static_cast<std::uint32_t>(state.sites.entries.size());
		}
		// SITS, 6.2.
		std::uint32_t Statuses(const State& state, const Moment&, Bytes& out)
		{
			const std::size_t at = out.size();
			out.resize(at + state.sites.entries.size() * kStatusSize);
			std::uint8_t* r = out.data() + at;
			for (const sites::Entry& e : state.sites.entries) {
				const sites::Status& s = e.status;
				SetLe(r + 0, e.site.identity);
				SetLe(r + 8, s.holder);
				SetLe(r + 10, s.builder);
				SetLe(r + 12, s.prevHolder);
				SetLe(r + 14, s.holderChanges);
				SetLe(r + 16, s.holderSince);
				SetLe(r + 20, s.cleanupDue);
				r[24] = s.condition;
				r[25] = s.force;
				r[26] = s.boss;
				r[27] = s.weight;
				SetLe(r + 28, s.visitedLast);
				r += kStatusSize;
			}
			return static_cast<std::uint32_t>(state.sites.entries.size());
		}
		// PEND: instance +0, planet +6, layout +12, longitude +18, latitude +26, hour +34, route +38.
		std::uint32_t Created(const State& state, const Moment&, Bytes& out)
		{
			const std::size_t at = out.size();
			out.resize(at + state.sites.pending.size() * kPendingSize);
			std::uint8_t* r = out.data() + at;
			for (const sites::Pending& p : state.sites.pending) {
				SetRef(r + 0, p.instance);
				SetRef(r + 6, p.planet);
				SetRef(r + 12, p.layout);
				SetLe(r + 18, p.longitude);
				SetLe(r + 26, p.latitude);
				SetLe(r + 34, p.hour);
				r[38] = p.route;
				r += kPendingSize;
			}
			return static_cast<std::uint32_t>(state.sites.pending.size());
		}
		// UNDR: reference +0, touch +6, hour +8. What the last load left, then what waits in the queue now.
		std::uint32_t Undrained(const State& state, const Moment& moment, Bytes& out)
		{
			for (const std::vector<sites::Queued>* list : { &state.sites.undrained, &moment.queued }) {
				for (const sites::Queued& q : *list) {
					const std::size_t at = out.size();
					out.resize(at + kQueuedSize);
					SetRef(out.data() + at, q.reference);
					out[at + 6] = q.touch;
					SetLe(out.data() + at + 8, q.hour);
				}
			}
			return static_cast<std::uint32_t>(state.sites.undrained.size() + moment.queued.size());
		}
		// TOMB: identity +0, hour +8, reason +12, flags +14.
		std::uint32_t Tombs(const State& state, const Moment&, Bytes& out)
		{
			for (const sites::Tomb& t : state.sites.tombs) {
				const std::size_t at = out.size();
				out.resize(at + kTombSize);
				SetLe(out.data() + at, t.identity);
				SetLe(out.data() + at + 8, t.hour);
				out[at + 12] = t.reason;
				SetLe(out.data() + at + 14, t.flags);
			}
			return static_cast<std::uint32_t>(state.sites.tombs.size());
		}
		// BODY: body +0, flags +6, level +8, control +9, level_since +10, holder +14, holder_changes +16, holder_since +18,
		// contesting u64 +22, resources +30, mining +31, settlers +32, spacers +33, last_engagement +34, first_landing +38,
		// last_visit +42, visits +46, known_sites +48; the rest 0.
		std::uint32_t Bodies(const State& state, const Moment&, Bytes& out)
		{
			std::size_t at = out.size();
			out.resize(at + state.spine.bodies.size() * kBodySize);
			for (const spine::BodyRecord& b : state.spine.bodies) {
				std::uint8_t* const r = out.data() + at;
				SetRef(r + 0, b.body);
				SetLe(r + 6, b.flags);
				r[8] = b.level;
				r[9] = b.control;
				SetLe(r + 10, b.levelSince);
				SetLe(r + 14, b.holder);
				SetLe(r + 16, b.holderChanges);
				SetLe(r + 18, b.holderSince);
				SetLe(r + 22, b.contesting);
				r[30] = b.resources;
				r[31] = b.mining;
				r[32] = b.settlers;
				r[33] = b.spacers;
				SetLe(r + 34, b.lastEngagement);
				SetLe(r + 38, b.firstLanding);
				SetLe(r + 42, b.lastVisit);
				SetLe(r + 46, b.visits);
				SetLe(r + 48, b.knownSites);
				at += kBodySize;
			}
			return static_cast<std::uint32_t>(state.spine.bodies.size());
		}
		// BDFC: body +0, faction +6, strength f32 +8, arriving f32 +12, morale +16, supply +17, flags +18.
		std::uint32_t Presences(const State& state, const Moment&, Bytes& out)
		{
			std::size_t at = out.size();
			out.resize(at + state.spine.presences.size() * kPresenceSize);
			for (const spine::PresenceRecord& p : state.spine.presences) {
				std::uint8_t* const r = out.data() + at;
				SetRef(r + 0, p.body);
				SetLe(r + 6, p.faction);
				SetLe(r + 8, p.strength);
				SetLe(r + 12, p.arriving);
				r[16] = p.morale;
				r[17] = p.supply;
				SetLe(r + 18, p.flags);
				at += kPresenceSize;
			}
			return static_cast<std::uint32_t>(state.spine.presences.size());
		}
		// SYST: system +0, flags +6, last_visit +8, visits +12; the rest 0.
		std::uint32_t Systems(const State& state, const Moment&, Bytes& out)
		{
			std::size_t at = out.size();
			out.resize(at + state.spine.systems.size() * kSystemSize);
			for (const spine::SystemRecord& s : state.spine.systems) {
				std::uint8_t* const r = out.data() + at;
				SetRef(r + 0, s.system);
				SetLe(r + 6, s.flags);
				SetLe(r + 8, s.lastVisit);
				SetLe(r + 12, s.visits);
				at += kSystemSize;
			}
			return static_cast<std::uint32_t>(state.spine.systems.size());
		}
		// FACT: id +0, flags +2, reserve f32 +4, income f32 +8, battered_until +12, home +16, morale +22, 0 +23.
		std::uint32_t Factions(const State& state, const Moment&, Bytes& out)
		{
			std::size_t at = out.size();
			out.resize(at + state.spine.factions.size() * kFactionSize);
			for (const spine::FactionRecord& f : state.spine.factions) {
				std::uint8_t* const r = out.data() + at;
				SetLe(r + 0, f.id);
				SetLe(r + 2, f.flags);
				SetLe(r + 4, f.reserve);
				SetLe(r + 8, f.income);
				SetLe(r + 12, f.batteredUntil);
				SetRef(r + 16, f.home);
				r[22] = f.morale;
				at += kFactionSize;
			}
			return static_cast<std::uint32_t>(state.spine.factions.size());
		}
		// EVNT: hour +0, kind +4, two factions +6 and +8, body +10, site +16, value +24.
		std::uint32_t Events(const State& state, const Moment&, Bytes& out)
		{
			std::size_t at = out.size();
			out.resize(at + state.spine.events.size() * kEventSize);
			for (const spine::Event& e : state.spine.events) {
				std::uint8_t* const r = out.data() + at;
				SetLe(r + 0, e.hour);
				SetLe(r + 4, e.kind);
				SetLe(r + 6, e.factions[0]);
				SetLe(r + 8, e.factions[1]);
				SetRef(r + 10, e.body);
				SetLe(r + 16, e.site);
				SetLe(r + 24, e.value);
				at += kEventSize;
			}
			return static_cast<std::uint32_t>(state.spine.events.size());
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
			{ "SITE", 1, 0, kSiteSize, Sites },  // before SITS, which joins it by identity
			{ "SITS", 1, 0, kStatusSize, Statuses },
			{ "PEND", 1, 0, kPendingSize, Created },
			{ "UNDR", 1, 0, kQueuedSize, Undrained },
			{ "TOMB", 1, 0, kTombSize, Tombs },
			{ "BODY", 1, 0, kBodySize, Bodies },
			{ "BDFC", 1, 0, kPresenceSize, Presences },
			{ "SYST", 1, 0, kSystemSize, Systems },
			{ "FACT", 1, 0, kFactionSize, Factions },
			{ "EVNT", 1, 0, kEventSize, Events },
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
