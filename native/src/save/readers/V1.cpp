#include "CoSave.h"

// The sections of format 1. Never edited after the freeze (stage W6): a new format gets a reader of its own beside this
// one (Docs/PLAN-STARTER.md 3.4).
namespace ls::save
{
	namespace
	{
		bool Plug(const SectionView& s, Loaded& loaded, const char*& why)
		{
			std::vector<std::string> names;
			std::size_t              at = 0;
			for (std::uint32_t i = 0; i < s.count; ++i) {
				if (s.length - at < 2 || s.length - at - 2 < GetLe<std::uint16_t>(s.payload + at)) {
					why = "PLUG: a name does not fit";
					return false;
				}
				const std::size_t length = GetLe<std::uint16_t>(s.payload + at);
				names.emplace_back(reinterpret_cast<const char*>(s.payload + at + 2), length);
				at += 2 + length;
			}
			if (names.size() > 0xFFFE) {
				why = "PLUG: too many names";
				return false;
			}
			loaded.state.plugins.Set(std::move(names));
			return true;
		}

		bool Wrld(const SectionView& s, Loaded& loaded, const char*& why)
		{
			if (s.count != 1 || s.recordSize < 24) {
				why = "WRLD: not one record";
				return false;
			}
			const auto r = s.Record<kWorldSize>(0);
			World&     w = loaded.state.world;
			w.tickHour = GetLe<std::uint32_t>(r.data() + 0);
			w.startHour = GetLe<std::uint32_t>(r.data() + 4);
			w.simVersion = GetLe<std::uint16_t>(r.data() + 8);
			w.runInDone = r[10];
			w.seed = GetLe<std::uint64_t>(r.data() + 16);
			w.random[0] = GetLe<std::uint64_t>(r.data() + 24);
			w.random[1] = GetLe<std::uint64_t>(r.data() + 32);
			for (std::size_t i = 0; i < 3; ++i) {
				w.pace[i] = GetLe<float>(r.data() + 40 + i * 4);
			}
			return true;
		}

		bool Opts(const SectionView& s, Loaded& loaded, const char*&)
		{
			loaded.options.assign(reinterpret_cast<const char*>(s.payload), s.length);
			return true;
		}

		struct Section
		{
			char          tag[5];
			std::uint16_t version;
			bool          needed;  // a file without it is not a good one
			bool (*read)(const SectionView&, Loaded&, const char*& why);
		};
		constexpr Section kSections[] = {
			{ "PLUG", 1, true, Plug },
			{ "WRLD", 1, true, Wrld },
			{ "OPTS", 1, false, Opts },
		};
	}

	bool ReadSectionsV1(const std::vector<SectionView>& sections, Loaded& loaded, const char*& why)
	{
		bool seen[std::size(kSections)] = {};
		for (const SectionView& s : sections) {
			std::size_t known = 0;
			while (known < std::size(kSections) && (std::memcmp(kSections[known].tag, s.tag, 4) != 0 || kSections[known].version != s.version)) {
				++known;
			}
			if (known < std::size(kSections)) {
				if (seen[known]) {
					why = "a section is there twice";
					return false;
				}
				seen[known] = true;
				if (!kSections[known].read(s, loaded, why)) {
					return false;
				}
			} else if (s.flags & kSection_Carry) {
				Carried c;
				std::memcpy(c.header.data(), s.header, c.header.size());
				c.payload.assign(s.payload, s.payload + s.length);
				loaded.state.carried.push_back(std::move(c));
			} else {
				++loaded.dropped;
			}
		}
		for (std::size_t i = 0; i < std::size(kSections); ++i) {
			if (kSections[i].needed && !seen[i]) {
				why = "a section every file has is missing";
				return false;
			}
		}
		return true;
	}
}
