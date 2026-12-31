// The presence quotas on Linux: the tables against the plan's numbers and the game's files, the two edits of conditions on
// stand-ins made from the real records, and what is kept between two landing areas (Docs/PLAN-ALPHA.md 9.1 items 1 to 4).
#include "HostTest.h"

#include "Checks.h"
#include "Density.h"
#include "Game.h"
#include "Gate.h"
#include "State.h"
#include "Systems.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>

namespace ls::presence
{
	struct StatePeer
	{
		static std::mutex& Mutex(State& s) { return s.mutex_; }
	};
}

using namespace ls;
using namespace ls::presence;

namespace
{
	using Kind = presence::Kind;  // not that of a seat (Checks.h)
	constexpr std::uintptr_t kExe = 0x140000000;  // where the stand-in game is mapped

	Place At(std::uint8_t level, std::uint8_t step, std::uint8_t traits, Habitability habit, bool open = true) { return { level, step, { traits, habit }, open }; }

	std::uint32_t Table(Kind kind, const Place& p)  // Want with the load order's values unchanged
	{
		for (const Branch& b : kBranches) {
			if (b.kind == kind) return Want(b, p, b.vanilla);
		}
		return 0;
	}
	std::uint32_t FirmPart(const Place& p) { return p.nature.traits * Table(kKind_Trait, p) + Table(kKind_Caves, p) + Table(kKind_Natural, p) + Table(kKind_OverlayA, p) + Table(kKind_OverlayB, p); }
	std::uint32_t HumanPart(const Place& p) { return Table(kKind_Dungeons, p) + Table(kKind_Human, p) + Table(kKind_Sites, p) + SettlersOf(p); }  // places people have built
	std::uint32_t Built(const Place& p) { return Table(kKind_Biomes, p) + Table(kKind_Dungeons, p) + Table(kKind_Human, p) + Table(kKind_Sites, p); }

	// ---------------------------------------------------------------- the patterns

	void TestDensity()
	{
		using spine::kLevel_Contested, spine::kLevel_Military, spine::kLevel_Settled, spine::kLevel_Sparse;
		// marth's six numbers, 2026-12-30, by low, medium, high; the firm part by step. Written here on their own.
		const std::uint32_t settlers[2][3] = { { 0, 1, 2 }, { 1, 3, 4 } };
		const std::uint32_t totals[7] = { 0, 23, 25, 29, 34, 37, 40 }, sparseFirm[4] = { 0, 18, 20, 22 };
		// marth's answer Q11: the human places without settlers and with them, and the trait sites on top, by the number of traits.
		const std::uint32_t human[7] = { 0, 3, 3, 4, 13, 16, 19 };
		const std::uint32_t onTop[7][6] = { {}, { 0, 3, 6, 6, 4, 5 }, { 0, 3, 6, 6, 4, 5 }, { 0, 4, 8, 6, 8, 5 }, { 0, 6, 12, 12, 12, 10 }, { 0, 6, 12, 12, 12, 10 }, { 0, 6, 12, 12, 12, 10 } };
		bool                firm = true, sums = true, one = true, grows = true, gates = true, closedAlike = true, people = true, scenes = true;
		int                 worlds = 0;
		for (std::uint8_t step = 1; step <= 6; ++step) {
			const std::uint8_t level = step < 4 ? kLevel_Sparse : kLevel_Settled;
			for (std::uint8_t t = 0; t <= 5; ++t) {
				for (const Habitability habit : { kHabit_Low, kHabit_Medium, kHabit_High }) {
					for (const bool open : { true, false }) {
						const Place         p = At(level, step, t, habit, open);
						const std::uint32_t s = open ? settlers[level - 1][habit] : 0;
						const bool          top = level == kLevel_Sparse || open;  // else the traits are inside the closed pattern
						const std::uint32_t extra = top ? onTop[step][t] : 0, f = level == kLevel_Sparse ? sparseFirm[step] : (open ? 18 : 26);
						firm &= FirmPart(p) == f + extra && f >= kFloorSites;
						sums &= FirmPart(p) + Built(p) + (level == kLevel_Sparse ? 0 : s) == totals[step] + extra;
						if (top) {
							const Place bare = At(level, step, 0, habit, open);
							people &= HumanPart(p) == human[step] + (level == kLevel_Sparse ? s : 0);
							for (const Kind kind : { kKind_Dungeons, kKind_Human, kKind_Sites, kKind_Settlers }) people &= Table(kind, p) == Table(kind, bare);
							for (const Kind kind : { kKind_Caves, kKind_Natural, kKind_OverlayA, kKind_OverlayB, kKind_Biomes }) scenes &= Table(kind, p) == Table(kind, bare);
							scenes &= p.nature.traits * Table(kKind_Trait, p) == extra;
						}
						for (const Branch& b : kBranches) one &= Want(b, p, b.vanilla) >= 1;
						gates &= SettlersOf(p) == s && SettlerGate(p, true) == (s != 0) && !SettlerGate(p, false) && Table(kKind_Settlers, p) == (s ? s : 1) && SiteGate(p, true) && !SiteGate(p, false);
						if (step != 1 && step != 4) {
							const Place before = At(level, step - 1, t, habit, open);
							for (const Kind kind : { kKind_Dungeons, kKind_Human, kKind_Sites, kKind_Settlers }) grows &= Table(kind, p) >= Table(kind, before);
						}
						if (level == kLevel_Settled && !open) closedAlike &= Table(kKind_Human, p) == 3u + 2 * (step - 4) && Table(kKind_Sites, p) == 1 && Table(kKind_Dungeons, p) == step - 3u;
						++worlds;
					}
				}
			}
		}
		Check(firm && worlds == 216, "density: the firm part is exactly the plan's on every body at every step, never below 18 without its traits");
		Check(people, "density: human places are 13 / 16 / 19 on every open settled world and 3 / 3 / 4 with the settlers on top on sparse ones, branch by branch the same whatever its traits");
		Check(scenes, "density: trait sites come on top: they take nothing from caves, natural features, landing spots and biomes; from three traits on they share two traits' worth");
		Check(sums && kSettledLowSites == 34 && kTestedMaxSites == 40 && totals[4] == kSettledLowSites && totals[6] == kTestedMaxSites, "density: every settled world sums to 34 / 37 / 40, every sparse one to 23 / 25 / 29 and its settlers, each with its trait sites on top");
		Check(one && grows, "density: no quota is 0, and from one step to the next no human quota falls");
		Check(gates, "density: settlers are marth's six numbers; their gate is shut for sparse and low, on a closed body and without a branch that passed, open else");
		Check(closedAlike, "density: a closed settled world has the closed pattern, whatever its traits and habitability");

		// 3.2: the open settled rows, D / V / W by class and step, and the scenery table number for number.
		const std::uint32_t rows[3][3][3] = {
			{ { 1, 2, 3 }, { 2, 3, 3 }, { 9, 10, 12 } }, { { 2, 3, 4 }, { 2, 2, 2 }, { 6, 8, 10 } }, { { 2, 3, 4 }, { 2, 2, 2 }, { 5, 7, 9 } }
		};
		bool open = true;
		for (std::uint8_t t = 0; t < 4; ++t) {
			for (std::uint8_t c = 0; c < 3; ++c) {
				for (std::uint8_t i = 0; i < 3; ++i) {
					const Place p = At(kLevel_Settled, 4 + i, t, static_cast<Habitability>(c));
					open &= Table(kKind_Dungeons, p) == rows[c][0][i] && Table(kKind_Human, p) == rows[c][1][i] && Table(kKind_Sites, p) == rows[c][2][i] && Table(kKind_Biomes, p) == 3;
				}
			}
		}
		Check(open, "density: dungeons, human places and work places of every settled open world, number for number");
		const struct
		{
			std::uint8_t  level, first, last, traits;
			Habitability  habit;
			bool          open;
			std::uint32_t want[3][5];  // by step: traits x per trait, caves, natural, A, B
		} scenery[] = {
			{ 1, 1, 3, 0, kHabit_Low, true, { { 0, 6, 3, 5, 4 }, { 0, 7, 4, 5, 4 }, { 0, 8, 4, 5, 5 } } },
			{ 1, 1, 3, 1, kHabit_High, true, { { 3, 6, 3, 5, 4 }, { 3, 7, 4, 5, 4 }, { 4, 8, 4, 5, 5 } } },
			{ 1, 1, 3, 2, kHabit_Medium, true, { { 6, 6, 3, 5, 4 }, { 6, 7, 4, 5, 4 }, { 8, 8, 4, 5, 5 } } },
			{ 2, 4, 6, 0, kHabit_Low, true, { { 0, 6, 3, 5, 4 }, { 0, 6, 3, 5, 4 }, { 0, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 1, kHabit_Medium, true, { { 6, 6, 3, 5, 4 }, { 6, 6, 3, 5, 4 }, { 6, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 2, kHabit_Low, true, { { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 2, kHabit_High, true, { { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 3, kHabit_High, true, { { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 4, kHabit_Low, true, { { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 }, { 12, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 5, kHabit_Low, true, { { 10, 6, 3, 5, 4 }, { 10, 6, 3, 5, 4 }, { 10, 6, 3, 5, 4 } } },
			{ 2, 4, 6, 0, kHabit_Low, false, { { 0, 10, 5, 6, 5 }, { 0, 10, 5, 6, 5 }, { 0, 10, 5, 6, 5 } } },
			{ 2, 4, 6, 1, kHabit_Low, false, { { 6, 7, 4, 5, 4 }, { 6, 7, 4, 5, 4 }, { 6, 7, 4, 5, 4 } } },
		};
		bool same = true;
		for (const auto& r : scenery) {
			for (std::uint8_t step = r.first; step <= r.last; ++step) {
				const Place         p = At(r.level, step, r.traits, r.habit, r.open);
				const std::uint32_t got[5] = { r.traits * Table(kKind_Trait, p), Table(kKind_Caves, p), Table(kKind_Natural, p), Table(kKind_OverlayA, p), Table(kKind_OverlayB, p) };
				const bool          good = std::equal(std::begin(got), std::end(got), r.want[step - r.first]);
				if (!good) std::printf("     level %u step %u traits %u habit %u open %u: %u %u %u %u %u\n", r.level, step, r.traits, r.habit, r.open, got[0], got[1], got[2], got[3], got[4]);
				same &= good;
			}
		}
		Check(same, "density: the scenery table of the plan, number for number");

		bool most = true;
		for (const Pattern* const pattern : { &kSparse, &kSettledClosed, &kSettled[0], &kSettled[1], &kSettled[2] }) most &= pattern->traitsOnTop == (pattern != &kSettledClosed);
		Check(most, "density: only on a closed settled world are the traits a part of the total: nobody can be crowded out there");
		bool war = true;
		for (std::uint8_t t = 0; t < 3; ++t) {
			for (const Branch& b : kBranches) {
				war &= Want(b, At(kLevel_Contested, StepOf(kLevel_Contested, 1, 4), t, kHabit_Medium), b.vanilla) == Want(b, At(kLevel_Settled, 5, t, kHabit_Medium), b.vanilla);
				war &= Want(b, At(kLevel_Military, StepOf(kLevel_Military, 1, 4), t, kHabit_High), b.vanilla) == Want(b, At(kLevel_Settled, 6, t, kHabit_High), b.vanilla);
			}
		}
		Check(war, "density: contested is settled at step 5, military at step 6");

		// Another load order.
		bool firmHolds = true, scaled = true, ours = true, still = true;
		for (std::uint32_t loaded = 0; loaded <= 100; ++loaded) {
			for (std::uint8_t step = 1; step <= 6; ++step) {
				const Place p = At(step < 4 ? kLevel_Sparse : kLevel_Settled, step, 1, kHabit_Low);
				for (const Branch& b : kBranches) {
					const std::uint32_t got = Want(b, p, loaded), table = Number(b.kind, p);
					still &= Want(b, Place{}, loaded) == loaded;
					if (loaded == 0) {
						still &= got == 0;
						continue;
					}
					const double exact = std::floor(table * double(loaded) / b.vanilla + 0.5);
					if (!OfGame(b.kind)) ours &= got == table;
					else if (Firm(b.kind)) firmHolds &= got >= table && got == std::min(63.0, std::max<double>(table, exact));
					else scaled &= got == std::min(63.0, std::max(1.0, exact));
				}
			}
		}
		Check(firmHolds && scaled && ours && still, "density: another mod's quota is a factor, a half rounds up, 63 at most; the firm part never falls below the table; 0 = no limit stays 0; without a level nothing changes");

		// The sliders.
		bool steps = StepOf(kLevel_Sparse, 2, 4) == 2 && StepOf(kLevel_Settled, 2, 4) == 4 && StepOf(kLevel_Contested, 1, 4) == 5 && StepOf(kLevel_Military, 1, 4) == 6 && StepOf(0, 2, 4) == 0 && StepOf(5, 2, 4) == 0;
		const struct
		{
			float        value;
			std::uint8_t sparse, settled;
		} values[] = { { 1, 1, 4 }, { 2, 2, 4 }, { 3, 3, 4 }, { 4, 3, 4 }, { 5, 3, 5 }, { 6, 3, 6 }, { 10, 3, 6 }, { 0, 1, 4 }, { -7, 1, 4 }, { 4.6f, 3, 5 }, { 1.4f, 1, 4 }, { NAN, 2, 4 } };
		for (const auto& v : values) steps &= StepFrom(limits::kOpt_DensitySparse, v.value) == v.sparse && StepFrom(limits::kOpt_DensitySettled, v.value) == v.settled;
		Check(steps, "density: the step of each level; an option outside its range or no number still gives a step of its own band");

		// A body's class and traits from its keywords. One stand-in for each rule.
		constexpr std::uint32_t kPressure = 0x295EBE, kGravity = 0x295EBA, kFreeze = 0x295EC8, kInferno = 0x295EC2, kToxic = 0x279292, kCorrosive = 0x279293, kNoAir = 0x295EAA, kDry = 0x295ECC, kNoField = 0x290FD1, kWeak = 0x290FCF,
		                        kVeryWeak = 0x290FD0, kOxygen = 0x295EA3, kOcean = 0x295EC9;
		const struct
		{
			std::vector<std::uint32_t> words;
			Habitability               habit;
		} natures[] = {
			{ {}, kHabit_Medium },
			{ { kOxygen, kOcean }, kHabit_High },
			{ { kOxygen }, kHabit_Medium },
			{ { kOcean }, kHabit_Medium },
			{ { kOxygen, kOcean, kWeak }, kHabit_Medium },
			{ { kOxygen, kOcean, kVeryWeak }, kHabit_Medium },
			{ { kOxygen, kOcean, kPressure }, kHabit_Medium },
			{ { kOxygen, kOcean, kGravity }, kHabit_Medium },
			{ { kOxygen, kOcean, kFreeze }, kHabit_Medium },
			{ { kOxygen, kOcean, kInferno }, kHabit_Medium },
			{ { kOxygen, kOcean, kPressure, kGravity }, kHabit_Low },
			{ { kFreeze, kGravity }, kHabit_Low },
			{ { kFreeze, kInferno }, kHabit_Medium },  // one extreme: the temperature
			{ { kOxygen, kOcean, kToxic }, kHabit_Low },
			{ { kCorrosive }, kHabit_Low },
			{ { kNoField, kOxygen, kOcean }, kHabit_Low },
			{ { kNoAir }, kHabit_Low },
			{ { kDry }, kHabit_Low },
			{ { kDry, kWeak }, kHabit_Low },
		};
		bool classes = true;
		for (const auto& n : natures) classes &= NatureOf(n.words).habit == n.habit && NatureOf(n.words).traits == 0;
		const std::vector<std::uint32_t> three = { 0x111F62, 0x1234, 0x29081C, kOxygen, kOcean, 0x225584 };
		Check(classes && NatureOf(three).traits == 3 && NatureOf(three).habit == kHabit_High, "density: habitability by the game's rules, one stand-in for each; three traits among other keywords");
	}

	// ---------------------------------------------------------------- conditions

	struct Bytes
	{
		alignas(8) std::uint8_t b[0x100] = {};
	};
	void Point(void* at, const void* to) { std::memcpy(at, &to, sizeof(to)); }
	template <class T>
	void Set(void* at, T value)
	{
		std::memcpy(at, &value, sizeof(value));
	}
	struct Keywords  // forms by id
	{
		std::map<std::uint32_t, std::unique_ptr<Bytes>> forms;
		void* operator[](std::uint32_t id)
		{
			auto& f = forms[id];
			if (!f) {
				f = std::make_unique<Bytes>();
				Set(f->b + game::kForm_Id, id);
			}
			return f->b;
		}
	};
	struct List  // a record with its conditions
	{
		Bytes                              form;
		std::deque<Bytes>                  items;
		std::vector<std::array<std::uint8_t, 0x100>> before;
		bool                               node;

		explicit List(bool isNode) : node(isNode) { Set<std::uintptr_t>(form.b, kExe + (node ? kNodeVtableRva : kFormVtableRva)); }
		List& Add(std::uint16_t function, const void* param, float value = 0, std::uint8_t compare = 0)
		{
			std::uint8_t* const from = items.empty() ? form.b + (node ? kNode_Conditions : kForm_Conditions) : items.back().b + kItem_Next;
			std::uint8_t* const item = items.emplace_back().b;
			Set(item + kItem_Function, function);
			Point(item + kItem_Param, param);
			Set(item + kItem_Value, value);
			Set(item + kItem_Compare, compare);
			Point(from, item);
			return *this;
		}
		void Keep()
		{
			before.clear();
			for (const Bytes& i : items) std::memcpy(before.emplace_back().data(), i.b, sizeof(i.b));
		}
		bool Same(std::size_t except = 1000) const
		{
			bool same = true;
			for (std::size_t i = 0; i < items.size(); ++i) same &= i == except || std::memcmp(before[i].data(), items[i].b, sizeof(items[i].b)) == 0;
			return same;
		}
	};

	std::vector<std::pair<std::size_t, std::uint64_t>> g_stores;  // offset in the item, value
	const std::uint8_t*                                g_item = nullptr;
	const Stores                                       kRecorded = {
        [](void* at, const void* value) { g_stores.emplace_back(static_cast<std::uint8_t*>(at) - g_item, reinterpret_cast<std::uint64_t>(value)); kStores.pointer(at, value); },
        [](void* at, std::uint16_t value) { g_stores.emplace_back(static_cast<std::uint8_t*>(at) - g_item, value); kStores.word(at, value); },
        [](void* at, std::uint8_t value) { g_stores.emplace_back(static_cast<std::uint8_t*>(at) - g_item, value); kStores.byte(at, value); },
        [](void* at, float value) { g_stores.emplace_back(static_cast<std::uint8_t*>(at) - g_item, std::bit_cast<std::uint32_t>(value)); kStores.real(at, value); },
	};

	void TestGate()
	{
		Keywords    k;
		const void* noHumans = k[kKeyword_NoHumans];
		const void* closed = k[0x01000807];
		const void* other = k[0x0CC6C3];
		bool        done = true;
		{
			List l(true);
			l.Add(861, other, 4000, 0x40).Add(kFn_SystemKeyword, noHumans).Add(kFn_BodyKeyword, noHumans);
			l.Keep();
			g_stores.clear();
			g_item = l.items[1].b;
			const bool edited = EditSystemTest(l.form.b, true, kExe, noHumans, closed, done, kRecorded) == Fault::None && !done;
			const Item now = ReadItem(l.items[1].b);
			const bool order = g_stores.size() == 2 && g_stores[0] == std::pair<std::size_t, std::uint64_t>{ kItem_Param, reinterpret_cast<std::uint64_t>(closed) } && g_stores[1] == std::pair<std::size_t, std::uint64_t>{ kItem_Function, 837 };
			std::memcpy(l.before[1].data() + kItem_Param, &closed, 8);
			Set<std::uint16_t>(l.before[1].data() + kItem_Function, 837);
			const bool only = l.Same() && now.function == 837 && now.param == closed && now.value == 0 && now.compare == 0;
			const bool again = EditSystemTest(l.form.b, true, kExe, noHumans, closed, done, kRecorded) == Fault::None && done && g_stores.size() == 2 && l.Same();
			Check(edited && order && only, "gate: the system test becomes a test of our form: the pointer first, then the function, nothing else in the list");
			Check(again, "gate: a second run finds it done and writes nothing");
		}
		const auto refused = [&](const char* what, Fault want, bool node, const std::function<void(List&)>& make, const void* form = nullptr) {
			List l(node);
			make(l);
			l.Keep();
			g_stores.clear();
			const Fault got = EditSystemTest(form ? form : l.form.b, node, kExe, noHumans, closed, done, kRecorded);
			const bool  good = got == want && !done && g_stores.empty() && l.Same();
			if (!good) std::printf("     %s: %s\n", what, FaultText(got));
			return good;
		};
		bool no = refused("wrong function", Fault::NoItem, false, [&](List& l) { l.Add(kFn_BodyKeyword, noHumans); });
		no &= refused("another keyword", Fault::NoItem, false, [&](List& l) { l.Add(kFn_SystemKeyword, other); });
		no &= refused("value 1", Fault::Shape, false, [&](List& l) { l.Add(kFn_SystemKeyword, noHumans, 1); });
		no &= refused("OR", Fault::Shape, false, [&](List& l) { l.Add(kFn_SystemKeyword, noHumans, 0, 0x01); });
		no &= refused("a global as value", Fault::Shape, false, [&](List& l) { l.Add(kFn_SystemKeyword, noHumans, 0, 0x04); });
		no &= refused("!=", Fault::Shape, false, [&](List& l) { l.Add(kFn_SystemKeyword, noHumans, 0, 0x20); });
		no &= refused("the id as parameter", Fault::ParamIsId, false, [&](List& l) { l.Add(kFn_SystemKeyword, reinterpret_cast<const void*>(std::uintptr_t{ kKeyword_NoHumans })); });
		no &= refused("two of them", Fault::Shape, false, [&](List& l) { l.Add(kFn_SystemKeyword, noHumans).Add(kFn_SystemKeyword, noHumans); });
		no &= refused("ours in another shape", Fault::Shape, false, [&](List& l) { l.Add(kFn_ConditionForm, closed, 1); });
		no &= refused("65 conditions", Fault::TooLong, true, [&](List& l) {
			l.Add(kFn_SystemKeyword, noHumans);
			for (int i = 0; i < 64; ++i) l.Add(kFn_BodyKeyword, other);
		});
		no &= refused("no condition", Fault::NoItem, true, [](List&) {});
		no &= refused("a wrong vtable", Fault::Vtable, true, [&](List& l) { l.Add(kFn_SystemKeyword, noHumans); Set<std::uintptr_t>(l.form.b, kExe + kFormVtableRva); });
		no &= EditSystemTest(nullptr, true, kExe, noHumans, closed, done) == Fault::NoForm && !done;
		{
			List l(false);
			l.Add(kFn_SystemKeyword, nullptr).Add(kFn_ConditionForm, nullptr);
			no &= EditSystemTest(l.form.b, false, kExe, nullptr, closed, done) == Fault::NoForm && EditSystemTest(l.form.b, false, kExe, noHumans, nullptr, done) == Fault::NoForm;
			List most(true);
			for (int i = 0; i < 63; ++i) most.Add(kFn_BodyKeyword, other);
			most.Add(kFn_SystemKeyword, noHumans);
			no &= EditSystemTest(most.form.b, true, kExe, noHumans, closed, done) == Fault::None;
		}
		Check(no, "gate: a record in any other shape is refused and keeps every byte: twelve cases; 64 conditions are taken, 65 not");

		// Our own form of the closed systems.
		const void* keywords[kClosedSystemCount] = { k[kClosedSystems[0].keyword], k[kClosedSystems[1].keyword] };
		const auto  own = [&](const std::function<void(List&)>& change, std::uint8_t first = 1) {
			List l(false);
			l.Add(kFn_SystemKeyword, keywords[0], 1, first).Add(kFn_SystemKeyword, keywords[1], 1, 0);
			change(l);
			return CheckClosedForm(l.form.b, kExe, keywords);
		};
		const bool mine = own([](List&) {}) == Fault::None && own([](List& l) { Set<std::uint32_t>(l.form.b + kForm_Forced, 1); }) == Fault::Forced && own([&](List& l) { l.Add(kFn_SystemKeyword, other, 1); }) == Fault::Count &&
		                  own([](List&) {}, 0) == Fault::Shape && own([&](List& l) { Point(l.items[1].b + kItem_Param, other); }) == Fault::NoItem && own([](List& l) { Set<float>(l.items[0].b + kItem_Value, 0); }) == Fault::Shape &&
		                  own([](List& l) { Set<std::uint16_t>(l.items[0].b + kItem_Function, 858); }) == Fault::NoItem && own([](List& l) { Set<std::uintptr_t>(l.form.b, kExe + kNodeVtableRva); }) == Fault::Vtable &&
		                  CheckClosedForm(nullptr, kExe, keywords) == Fault::NoForm;
		const void* missing[kClosedSystemCount] = { keywords[0], nullptr };
		List        l(false);
		l.Add(kFn_SystemKeyword, keywords[0], 1, 1).Add(kFn_SystemKeyword, nullptr, 1, 0);
		Check(mine && CheckClosedForm(l.form.b, kExe, missing) == Fault::NoForm, "gate: our form is taken only as generated: a keyword per closed system, joined by OR, no forced result");

		// The body test.
		bool body = WithComparison(0x1F, kIs_AtLeast) == 0x7F && WithComparison(0x7F, kIs_Equal) == 0x1F && WithComparison(0, kIs_AtLeast) == 0x60 && WithComparison(0x60, kIs_Equal) == 0;
		List b(true);
		b.Add(kFn_SystemKeyword, noHumans).Add(kFn_BodyKeyword, other).Add(kFn_BodyKeyword, noHumans);
		Fault fault = Fault::NoForm;
		body &= FindBodyTest(b.form.b, true, kExe, noHumans, fault) == b.items[2].b && fault == Fault::None;
		Set<std::uint8_t>(b.items[2].b + kItem_Compare, 0x60);
		body &= FindBodyTest(b.form.b, true, kExe, noHumans, fault) == b.items[2].b && fault == Fault::None;
		for (const std::uint8_t compare : { 0x20, 0x40, 0x80, 0xA0, 0x01, 0x04, 0x61 }) {
			Set<std::uint8_t>(b.items[2].b + kItem_Compare, compare);
			body &= !FindBodyTest(b.form.b, true, kExe, noHumans, fault) && fault == Fault::Shape;
		}
		Set<std::uint8_t>(b.items[2].b + kItem_Compare, 0);
		Set<float>(b.items[2].b + kItem_Value, 1);
		body &= !FindBodyTest(b.form.b, true, kExe, noHumans, fault) && fault == Fault::Shape && !FindBodyTest(nullptr, true, kExe, noHumans, fault) && fault == Fault::NoForm;
		Check(body, "gate: the body test is found as the game or as we left it and in no other shape; the comparison is stored, the flags stay");
	}

	// The empty ground around temples (15.2): the numbers are written here on their own.
	void TestClear()
	{
		Keywords    k;
		const void* zone = k[0x1984BD];
		const void* temple = k[0x20C59F];
		const void* marker = k[0x111EA6];
		const void* clear = k[0x01000809];
		const void* other = k[0x0CC6C3];
		bool        done = true;
		Check(kClearForm == 0x809 && kClearParent == 0x05B627 && kKeyword_Zone == 0x1984BD && kKeyword_Temple == 0x20C59F && kKeyword_Marker == 0x111EA6 && kZoneClear == 4000 && kTempleClear == 1500 && kMarkerClear == 400 &&
		          std::set<std::uint32_t>(std::begin(kTempleWorlds), std::end(kTempleWorlds)).size() == 16,
			"clear: 1,500 m around a temple, 400 m around the anomaly marker, the game's own 4,000 m; 16 temples");
		{
			List l(true);
			l.Add(861, zone, 4000, 0x40);
			Set<std::uint8_t>(l.items[0].b + kItem_Compare + 1, 0x7E);  // whatever else the game keeps there
			l.Keep();
			g_stores.clear();
			g_item = l.items[0].b;
			const bool edited = EditClearTest(l.form.b, kExe, zone, clear, done, kRecorded) == Fault::None && !done;
			const std::vector<std::pair<std::size_t, std::uint64_t>> want = { { 0x28, reinterpret_cast<std::uint64_t>(clear) }, { 0x10, 0x3F000000 }, { 0x20, 837 } };
			const bool order = g_stores == want;
			std::memcpy(l.before[0].data() + 0x28, &clear, 8);
			Set<float>(l.before[0].data() + 0x10, 0.5f);
			Set<std::uint16_t>(l.before[0].data() + 0x20, 837);
			const Item now = ReadItem(l.items[0].b);
			const bool only = l.Same() && now.compare == 0x40;
			const bool again = EditClearTest(l.form.b, kExe, zone, clear, done, kRecorded) == Fault::None && done && g_stores.size() == 3 && l.Same();
			Check(edited && order && only, "clear: the game's test becomes a test of our form: the pointer, the value, then the function; not the comparison, nothing else");
			Check(again, "clear: a second run finds it done and writes nothing");
		}
		const auto refused = [&](const char* what, Fault want, const std::function<void(List&)>& make) {
			List l(true);
			make(l);
			l.Keep();
			g_stores.clear();
			const Fault got = EditClearTest(l.form.b, kExe, zone, clear, done, kRecorded);
			const bool  good = got == want && !done && g_stores.empty() && l.Same();
			if (!good) std::printf("     %s: %s\n", what, FaultText(got));
			return good;
		};
		bool no = refused("two items", Fault::Count, [&](List& l) { l.Add(861, zone, 4000, 0x40).Add(861, other, 4000, 0x40); });
		no &= refused("ours and another", Fault::Count, [&](List& l) { l.Add(837, clear, 0.5f, 0x40).Add(858, other); });
		no &= refused("no item", Fault::NoItem, [](List&) {});
		no &= refused("another function", Fault::NoItem, [&](List& l) { l.Add(860, zone, 4000, 0x40); });
		no &= refused("another keyword", Fault::NoItem, [&](List& l) { l.Add(861, temple, 4000, 0x40); });
		no &= refused("another form", Fault::NoItem, [&](List& l) { l.Add(837, other, 0.5f, 0x40); });
		no &= refused("3999 m", Fault::Shape, [&](List& l) { l.Add(861, zone, 3999, 0x40); });
		no &= refused("OR", Fault::Shape, [&](List& l) { l.Add(861, zone, 4000, 0x41); });
		no &= refused("a global as value", Fault::Shape, [&](List& l) { l.Add(861, zone, 4000, 0x44); });
		no &= refused(">=", Fault::Shape, [&](List& l) { l.Add(861, zone, 4000, 0x60); });
		no &= refused("the id as parameter", Fault::ParamIsId, [&](List& l) { l.Add(861, reinterpret_cast<const void*>(std::uintptr_t{ 0x1984BD }), 4000, 0x40); });
		no &= refused("no parameter", Fault::NoItem, [](List& l) { l.Add(861, nullptr, 4000, 0x40); });
		no &= refused("ours == 1", Fault::Shape, [&](List& l) { l.Add(837, clear, 1, 0); });
		no &= refused("ours, half done", Fault::NoItem, [&](List& l) { l.Add(861, clear, 0.5f, 0x40); });
		no &= refused("a wrong vtable", Fault::Vtable, [&](List& l) { l.Add(861, zone, 4000, 0x40); Set<std::uintptr_t>(l.form.b, kExe + kFormVtableRva); });
		{
			List l(true);
			l.Add(861, zone, 4000, 0x40);
			no &= EditClearTest(nullptr, kExe, zone, clear, done) == Fault::NoForm && !done && EditClearTest(l.form.b, kExe, nullptr, clear, done) == Fault::NoForm && EditClearTest(l.form.b, kExe, zone, nullptr, done) == Fault::NoForm &&
			      ReadItem(l.items[0].b).function == 861;
		}
		Check(no, "clear: a branch in any other shape is refused and keeps every byte: fifteen cases, and a form that is not there");

		// Our own form.
		struct Test
		{
			const void*  keyword;
			float        meters;
			std::uint8_t compare = 0x40;
		};
		const auto own = [&](const std::vector<Test>& tests, const std::function<void(List&)>& change = [](List&) {}) {
			List l(false);
			for (const Test& t : tests) l.Add(861, t.keyword, t.meters, t.compare);
			change(l);
			return CheckClearForm(l.form.b, kExe, zone, temple, marker);
		};
		const std::vector<Test> good = { { zone, 4000 }, { temple, 1500 }, { marker, 400 } };
		bool                    mine = own(good) == Fault::None;
		for (const float r : { 300.0f, 1499.0f, 1501.0f }) mine &= own({ { zone, 4000 }, { temple, r }, { marker, 400 } }) == Fault::Shape;
		mine &= own({ { zone, 3999 }, { temple, 1500 }, { marker, 400 } }) == Fault::Shape && own({ { zone, 4000 }, { temple, 1500 }, { marker, 500 } }) == Fault::Shape;
		mine &= own({ { temple, 1500 }, { zone, 4000 }, { marker, 400 } }) == Fault::NoItem && own({ { zone, 4000 }, { marker, 400 }, { temple, 1500 } }) == Fault::NoItem;
		mine &= own({ { zone, 4000 }, { temple, 1500 } }) == Fault::Count && own({ { zone, 4000 }, { temple, 1500 }, { marker, 400 }, { other, 1 } }) == Fault::Count;
		for (std::size_t i = 0; i < 3; ++i) {
			for (const std::uint8_t compare : { 0x41, 0x44, 0x60, 0x80 }) {
				auto tests = good;
				tests[i].compare = compare;
				mine &= own(tests) == Fault::Shape;
			}
		}
		for (const std::uint32_t forced : { 1u, 2u }) mine &= own(good, [&](List& l) { Set<std::uint32_t>(l.form.b + kForm_Forced, forced); }) == Fault::Forced;
		mine &= own(good, [](List& l) { Set<std::uint16_t>(l.items[1].b + kItem_Function, 858); }) == Fault::NoItem && own(good, [](List& l) { Set<std::uintptr_t>(l.form.b, kExe + kNodeVtableRva); }) == Fault::Vtable;
		mine &= CheckClearForm(nullptr, kExe, zone, temple, marker) == Fault::NoForm;
		{
			List l(false);
			l.Add(861, zone, 4000, 0x40).Add(861, nullptr, 1500, 0x40).Add(861, marker, 400, 0x40);
			mine &= CheckClearForm(l.form.b, kExe, zone, nullptr, marker) == Fault::NoForm;
		}
		Check(mine, "clear: our form is taken only as generated: three distances in their order, joined by AND, no other radius, no forced result");
	}

	// ---------------------------------------------------------------- the game's code behind Gate.h: the bytes are the rows of core/PresenceRows.cpp

	void TestRows()
	{
		// BGSPlanetContentManagerBranchNode, BGSConditionForm
		Check(g_library.Rva(403060) == kNodeVtableRva && g_library.Rva(409684) == kFormVtableRva, "exe: the ids of the two vtables resolve to Gate.h's addresses");
		// The numbers in those instructions are the constants of Gate.h.
		const auto at = [](std::uint32_t rva) { return std::size_t{ g_image[rva] }; };
		Check(at(0x7C2B37 + 3) + 8 == kNode_Conditions && at(0x9E552A + 3) + 8 == kForm_Conditions && at(0x9E5AB8 + 3) == at(0x9E552A + 3) && at(0x9E5A07 + 2) == kForm_Forced && at(0xE46011 + 1) == kItem_Size && at(0xE46050 + 3) == kItem_Next &&
		          at(0xE47DE8 + 3) == kItem_Function && at(0xE47DF0 + 3) == kItem_Param && at(0xE47E09 + 2) == kItem_Compare && at(0xE47E12 + 4) == kItem_Value,
			"exe: conditions: the offsets of Gate.h are the ones in these instructions");
		const std::uint32_t cases[6] = { 0xE479B9, 0xE479D9, 0xE479F0, 0xE47A05, 0xE47A1A, 0xE47A27 };
		Check(std::memcmp(g_image.data() + 0xE47C20, cases, sizeof(cases)) == 0 && cases[kIs_AtLeast] == 0xE46D70 + 0xC95, "exe: conditions: the six comparisons in the order ==, !=, >, >=, <, <=; the one we store is >=");
	}

	// ---------------------------------------------------------------- the plugin files (presence_facts.py)

	struct Fact
	{
		std::string              kind;
		std::vector<std::string> words;
		std::uint32_t            Hex(std::size_t i) const { return static_cast<std::uint32_t>(std::stoul(words.at(i), nullptr, 16)); }
	};
	std::vector<Fact> ReadFacts(const char* path)
	{
		std::vector<Fact> facts;
		std::ifstream     in(path);
		std::string       line, word;
		while (std::getline(in, line)) {
			std::istringstream words(line);
			Fact&              f = facts.emplace_back();
			words >> f.kind;
			while (words >> word) f.words.push_back(word);
		}
		return facts;
	}
	std::unique_ptr<List> ListOf(const Fact& fact, Keywords& k)  // as the game's loader makes it, each form id a pointer
	{
		auto l = std::make_unique<List>(fact.words[3] == "1");
		for (std::size_t i = 4; i < fact.words.size(); ++i) {
			std::uint8_t c[32];
			for (std::size_t b = 0; b < 32; ++b) c[b] = static_cast<std::uint8_t>(std::stoul(fact.words[i].substr(2 * b, 2), nullptr, 16));
			l->Add(game::At<std::uint16_t>(c, 8), k[game::At<std::uint32_t>(c, 12)], game::At<float>(c, 4), c[0]);
		}
		return l;
	}

	void TestFacts(const char* path)
	{
		const std::vector<Fact> facts = ReadFacts(path);
		const auto              each = [&](const char* kind, const std::function<void(const Fact&)>& f) {
            for (const Fact& fact : facts) {
                if (fact.kind == kind) f(fact);
            }
		};
		// Quotas and traits.
		std::map<std::uint32_t, int> copies;
		bool                         quotas = true, traits = true;
		std::uint32_t                sum = 0, all = 0;
		each("branch", [&](const Fact& f) {
			const auto b = std::find_if(std::begin(kBranches), std::end(kBranches), [&](const Branch& x) { return x.form == f.Hex(1) && x.ours == (f.words[2] == "1"); });
			if (b == std::end(kBranches)) {
				quotas = false;
				return;
			}
			quotas &= std::stoul(f.words[3]) == b->vanilla;
			if (copies[b->form]++ == 0) {
				all += b->vanilla;
				sum += b->ours ? 0 : b->vanilla;
			}
			if (b->kind == kKind_Trait) traits &= f.words[5] == "858" && f.Hex(6) == b->trait && f.Hex(4) == 0x23C695;
		});
		std::set<std::uint32_t> words;
		for (const Branch& b : kBranches) {
			if (b.kind == kKind_Trait) words.insert(b.trait);
		}
		Check(quotas && copies.size() == kBranchCount && kBranchCount == 36 && sum == 184 && all == 186, "files: each branch has the quota of the table, in every official file that has it: 184 together, 186 with ours");
		Check(traits && words.size() == 27, "files: the 27 trait branches test 27 keywords of the body with function 858 first");

		// The nine and the six records: the plugin's own edit on the real conditions.
		Keywords                         k;
		const void*                      noHumans = k[kKeyword_NoHumans];
		const void*                      closed = k[0x01000000 | kClosedForm];
		std::map<std::uint32_t, int>     systems, bodies;
		std::vector<std::string>         general;  // the bytes of its condition, a file each
		std::string                      zoneTest;
		bool                             clearForm = false, clearEdit = true;
		bool                             system = true, body = true, branches = true, form = false;
		each("list", [&](const Fact& f) {
			const auto          l = ListOf(f, k);
			const std::uint32_t id = f.Hex(1);
			const bool          own = f.words[2] == "1";
			for (const Record& r : kSystemTests) {
				if (r.form != id || r.ours != own) continue;
				l->Keep();
				bool done = true;
				std::size_t at = 0;
				while (at < l->items.size() && ReadItem(l->items[at].b).function != kFn_SystemKeyword) ++at;
				system &= r.node == l->node && EditSystemTest(l->form.b, r.node, kExe, noHumans, closed, done) == Fault::None && !done && l->Same(at) && ReadItem(l->items[at].b).function == 837;
				++systems[id];
			}
			for (const Record& r : kBodyTests) {
				if (r.form != id || r.ours != own) continue;
				Fault fault = Fault::None;
				body &= r.node == l->node && FindBodyTest(l->form.b, r.node, kExe, noHumans, fault) != nullptr;
				++bodies[id];
			}
			if (own && id == kClosedForm) {
				const void* keywords[kClosedSystemCount];
				for (std::size_t i = 0; i < kClosedSystemCount; ++i) keywords[i] = k[kClosedSystems[i].keyword];
				form = CheckClosedForm(l->form.b, kExe, keywords) == Fault::None;
			}
			if (!own && id == kClearParent) {
				bool done = true;
				clearEdit &= l->node && EditClearTest(l->form.b, kExe, k[0x1984BD], k[0x01000809], done) == Fault::None && !done && ReadItem(l->items[0].b).function == 837;
				general.push_back(f.words[4]);
			}
			if (own && id == kClearForm) {
				clearForm = CheckClearForm(l->form.b, kExe, k[0x1984BD], k[0x20C59F], k[0x111EA6]) == Fault::None;
				zoneTest = f.words[4];
			}
			for (const SiteBranch& b : { kSiteBranch, kSettlerBranch }) {
				if (!own || id != b.form) continue;
				const Item want[] = { { kFn_GlobalValue, k[0x01000000 | b.gate], 1, 0 }, { kFn_LocationDistance, k[0x0C21AD], 4000, WithComparison(0, kIs_Greater) }, { kFn_ConditionForm, closed, 0, 0 }, { kFn_BodyKeyword, noHumans, 0, 0 } };
				branches &= ListIs(l->form.b, true, kExe, want, 4) == Fault::None && ListIs(l->form.b, true, kExe, want, 3) == Fault::Count;
			}
		});
		Check(system && systems.size() == 9 && std::size(kSystemTests) == 9, "files: each of the nine records, in every official file that has it, has one system test that the edit takes");
		Check(body && bodies.size() == 6 && kBodyTestCount == 6, "files: each of the six records has one body test, our two branches included");
		Check(form && branches, "files: our condition form and the four conditions of our two branches are what the plugin asks for");

		Check(clearEdit && clearForm && general.size() == 2 && general[0] == general[1] && general[0] == zoneTest,
			"files: the game's branch for ordinary sites, in Starfield.esm and ShatteredSpace.esm, has the one test that the edit takes; our form of the clear ground is what the plugin asks for, and its first test is that one, byte for byte");

		std::set<std::uint32_t> leaves;
		each("leaf", [&](const Fact& f) {
			if (f.words[1] == "PCCN" && f.Hex(2) == 0x23408A) leaves.insert(f.Hex(0));
		});
		Check(leaves == std::set<std::uint32_t>(std::begin(kSettlerLeaves), std::end(kSettlerLeaves)) && leaves.size() == 26 && kSettlerBranch.leaves == 26 && kSiteBranch.leaves == 93, "files: the 26 settler leaves are content nodes under 0x23408A");
		std::map<std::uint32_t, std::uint32_t> above;
		each("parent", [&](const Fact& f) { above[f.Hex(0)] = f.Hex(1); });
		Check(above[0x23408A] == 0x2CCF39 && above[0x2CCF39] == 0x225373 && above[0x225373] == 0x05B627 && above[0x05B627] == 0x05B625 && above[0x061914] != 0, "files: 0x23408A hangs under 0x2CCF39, 0x225373, 0x05B627 and 0x05B625");

		// Every body with a biome.
		std::map<std::string, int> classes;
		std::map<int, int>         traitCount;
		std::size_t                wrong = 0;
		each("body", [&](const Fact& f) {
			std::vector<std::uint32_t> list;
			for (std::size_t i = 2; i < f.words.size(); ++i) list.push_back(f.Hex(i));
			const Nature n = NatureOf(list);
			const char*  names[] = { "low", "medium", "high" };
			++classes[names[n.habit]];
			++traitCount[n.traits];
			wrong += f.words[1] != names[n.habit];
		});
		Check(wrong == 0 && classes["high"] == 58 && classes["medium"] == 192 && classes["low"] == 1195, "files: the class of all 1,445 bodies with a biome is the one the game's own forms give: 58 high, 192 medium, 1,195 low");
		Check(traitCount == std::map<int, int>{ { 0, 768 }, { 1, 386 }, { 2, 174 }, { 3, 108 }, { 4, 6 }, { 5, 3 } }, "files: their traits: 768 none, 386 one, 174 two, 108 three, 6 four, 3 five");

		// The start levels (marth, 2026-12-30), by the marks of the real systems.
		std::map<std::string, spine::System> marks;
		std::map<std::string, std::string>   systemOf;
		std::map<std::string, Nature>        natures;
		each("system", [&](const Fact& f) {
			marks[f.words[0]].settled = f.words[1] == "1";
			marks[f.words[0]].noHumans = f.words[2] == "1";
		});
		each("place", [&](const Fact& f) { systemOf[f.words[0]] = f.words[1]; });
		each("body", [&](const Fact& f) {
			std::vector<std::uint32_t> list;
			for (std::size_t i = 2; i < f.words.size(); ++i) list.push_back(f.Hex(i));
			natures[f.words[0]] = NatureOf(list);
		});
		int settledSystems = 0, settledBodies = 0, unmarked = 0;
		for (const auto& [name, s] : marks) {
			settledSystems += spine::StartLevel(s) == spine::kLevel_Settled;
			unmarked += !s.settled && !s.noHumans;
		}
		for (const auto& [body, system] : systemOf) settledBodies += spine::StartLevel(marks.at(system)) == spine::kLevel_Settled;
		Check(marks.size() == 121 && settledSystems == 10 && unmarked == 84 && systemOf.size() == 1445 && settledBodies == 145,
			"files: ten of the 121 systems start settled, with 145 of the 1,445 bodies; the 84 without a mark, the 25 without people and the two closed ones start sparse");
		const auto as = [&](const char* body, bool open = true) {
			const auto  normal = [](limits::OptionIndex option) { return StepFrom(option, limits::kOptions[option].def); };
			const auto  level = spine::StartLevel(marks.at(systemOf.at(body)));
			const Place p{ level, StepOf(level, normal(limits::kOpt_DensitySparse), normal(limits::kOpt_DensitySettled)), natures.at(body), open };
			struct
			{
				std::uint32_t level, settlers, human, all;
			} n{ p.level, SettlersOf(p), 0, 0 };
			n.human = HumanPart(p);
			n.all = FirmPart(p) + Table(kKind_Biomes, p) + n.human;
			return n;
		};
		const auto hawking = as("starfield.esm:05de21"), khayyam = as("starfield.esm:05dfdf"), mars = as("starfield.esm:03f59a");
		Check(hawking.level == 1 && hawking.settlers == 1 && hawking.human == 4 && hawking.all == 26, "files: Hawking IV (no trait) starts sparse: 26 places at the default sliders, 4 of them human, one of these settlers'");
		Check(khayyam.level == 1 && khayyam.settlers == 2 && khayyam.human == 5 && khayyam.all == 30, "files: Khayyam II (one trait) starts sparse: 30 places, 5 of them human, two of these settlers', 3 trait sites on top");
		const auto jemison = as("starfield.esm:03f5a1"), akila = as("starfield.esm:05e2b6"), luna = as("starfield.esm:05deb6"), europa = as("starfield.esm:05debc"), codos = as("starfield.esm:05e2b9");
		Check(mars.level == 2 && mars.settlers == 1 && mars.human == 13 && mars.all == 46, "files: Mars (two traits) starts settled: 46 places, 13 of them human, 12 trait sites on top");
		Check(jemison.level == 2 && jemison.settlers == 4 && jemison.human == 13 && jemison.all == 46 && natures.at("starfield.esm:03f5a1").traits == 3 && akila.level == 2 && akila.settlers == 4 && akila.human == 13 && akila.all == 46 &&
		          natures.at("starfield.esm:05e2b6").traits == 2,
			"files: Jemison (three traits) and Akila (two) start settled: 46 places, 13 of them human, four of these settlers'");
		Check(luna.level == 2 && luna.settlers == 1 && luna.human == 13 && luna.all == 34 && europa.level == 2 && europa.settlers == 1 && europa.human == 13 && europa.all == 34 && codos.level == 2 && codos.settlers == 3 && codos.human == 13 &&
		          codos.all == 34,
			"files: Luna, Europa and Codos (no trait) start settled: 34 places, 13 of them human");
		// Every body: the level always shows (Q11), and nobody lives where the game or a row of ours says so.
		const std::set<std::string> shut = { "starfield.esm:03f59e", "starfield.esm:05deb5", "starfield.esm:05e3e6" };  // Vectera, Earth, Porrima II
		std::map<std::uint32_t, int> settledAll, sparseHuman;
		bool                         shows = true, nobody = true;
		for (const auto& [body, system] : systemOf) {
			const bool open = !shut.count(body);
			const auto n = as(body.c_str(), open);
			if (n.level == 1) {
				shows &= n.human == 3 + n.settlers && n.human <= 5;
				++sparseHuman[n.human];
			} else if (open) {
				shows &= n.human == 13;
				++settledAll[n.all];
			} else {
				nobody &= n.settlers == 0 && n.all == 34;
			}
			nobody &= (system != "SKryx" && system != "SKavnyk") || n.level == 1;
		}
		Check(shows && settledAll == std::map<std::uint32_t, int>{ { 34, 85 }, { 40, 31 }, { 46, 26 } } && sparseHuman.size() == 3,
			"files: all 142 open settled bodies have 13 human places (85 have 34 places, 31 with one trait 40, 26 with two or three 46); no sparse one has more than 5");
		Check(nobody && systemOf.at("starfield.esm:05e3e6") == "SPorrima", "files: Vectera, Earth and Porrima II have the closed pattern: 34 places and no settlers; every body of Kryx and Kavnyk is sparse, behind the systems' own closure");
		// Kryx and Kavnyk carry both marks. Their human places are in the quotas and never appear: the system tests ask for our form.
		const auto candore = as("starfield.esm:05e238"), suvorov = as("starfield.esm:05e235", false);
		Check(marks.at("SKryx").settled && marks.at("SKryx").noHumans && marks.at("SKavnyk").settled && marks.at("SKavnyk").noHumans && candore.level == 1 && candore.all == 25 && candore.human == 3 && candore.settlers == 0 &&
		          suvorov.level == 1 && suvorov.settlers == 0 && suvorov.all == 28 && suvorov.human == 3,
			"files: the closed systems carry both marks and count as sparse: Candore has 25 places, 22 of them scenery, Suvorov 3 trait sites more, and no settlers");
	}

	// ---------------------------------------------------------------- the state

	constexpr std::uint32_t kMars = 0x03F59A, kEnlil = 0x05DEDA, kEarth = 0x05DEB5;

	Row RowFor(std::uint32_t body, std::uint8_t level, std::uint8_t traits, Habitability habit, bool closed = false, bool opened = false) { return { body, level, level, { traits, habit }, closed, opened }; }
	std::vector<Row> Rows() { return { RowFor(kMars, 2, 2, kHabit_Low), RowFor(kEarth, 2, 1, kHabit_Low, true), RowFor(kEnlil, 1, 2, kHabit_Medium) }; }

	struct World  // the quotas and body tests in memory, under one data load
	{
		std::array<std::uint32_t, kBranchCount> quota{};
		Keywords                                k;
		std::vector<std::unique_ptr<List>>      lists;
		Forms                                   forms;

		World()
		{
			for (std::size_t i = 0; i < kBranchCount; ++i) {
				quota[i] = kBranches[i].vanilla;
				forms.nodes[i] = &quota[i];
			}
			forms.noHumans = k[kKeyword_NoHumans];
			for (std::size_t i = 0; i < kBodyTestCount; ++i) {
				lists.push_back(std::make_unique<List>(kBodyTests[i].node));
				lists.back()->Add(kFn_SystemKeyword, k[0x1234], 0, 0x1).Add(kFn_BodyKeyword, forms.noHumans);
				forms.bodyTests[i] = lists.back()->form.b;
			}
			forms.passed[0] = forms.passed[1] = true;
		}
		Reading Read() const
		{
			Reading r;
			for (std::size_t i = 0; i < kBranchCount; ++i) {
				r.value[i] = quota[i];
				r.have[i] = true;
			}
			return r;
		}
		void Write(const Decision& d)
		{
			for (std::size_t i = 0; i < kBranchCount; ++i) {
				if (d.store[i]) quota[i] = d.store[i];
			}
		}
		bool Tests(std::uint8_t compare) const
		{
			bool all = true;
			for (const auto& l : lists) all &= l->items[1].b[kItem_Compare] == compare && l->items[0].b[kItem_Compare] == 0x1;
			return all;
		}
	};
	std::uint32_t QuotaOf(const World& w, Kind kind)
	{
		for (std::size_t i = 0; i < kBranchCount; ++i) {
			if (kBranches[i].kind == kind) return w.quota[i];
		}
		return 0;
	}
	bool Wrote(const Decision& d) { return std::any_of(std::begin(d.store), std::end(d.store), [](std::uint32_t v) { return v != 0; }); }
	Decision Block(State& s, World& w, std::uint32_t body, std::uint64_t ms = 0)  // a whole call, without its original
	{
		const State::Call call(s);
		Forms             forms;
		if (!s.Copy(forms)) return {};
		const Decision d = s.Decide(forms, body, w.Read(), ms);
		w.Write(d);
		return d;
	}

	// Does it end while somebody else holds the state's mutex?
	bool EndsUnderLock(State& s, const std::function<void()>& does)
	{
		std::atomic<bool> ended{ false };
		std::unique_lock  held(StatePeer::Mutex(s));
		std::thread       other([&] {
            does();
            ended = true;
        });
		for (int i = 0; i < 200 && !ended; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
		const bool free = ended;
		held.unlock();
		other.join();
		return free;
	}

	void TestWorldState()
	{
		{
			DataEpoch data;
			State     s(data);
			World     w;
			(void)s.Load(w.forms, kExe);
			const Decision none = Block(s, w, kMars);
			Check(!none.stale && !Wrote(none) && none.place.level == 0 && none.gate[0] == 0 && none.gate[1] == 0 && none.base == 186 && none.sum == 0 && !s.Current(), "state: nothing published yet: no quota is stored, both gates are shut");

			s.Publish(Rows(), s.Generation());
			Row found;
			Check(s.Find(kMars, found) && found.nature.traits == 2 && s.Find(kEnlil, found) && found.level == 1 && !s.Find(kMars + 1, found) && !s.Find(0, found) && !s.Find(0xFFFFFFFF, found) && s.Current(), "state: a body is found by its id, another is not");

			const Decision mars = Block(s, w, kMars), again = Block(s, w, kMars);
			Check(mars.place.level == 2 && mars.place.step == 4 && mars.place.open && mars.sum == 46 && mars.base == 186 && mars.gate[0] == 1 && mars.gate[1] == 1 && std::count(std::begin(mars.store), std::end(mars.store), 0u) == 31 &&
			          QuotaOf(w, kKind_Human) == 2 && QuotaOf(w, kKind_Sites) == 9 && QuotaOf(w, kKind_Caves) == 6 && !Wrote(again) && again.sum == 46 && again.gate[0] == 1,
				"state: Mars: five quotas are stored (caves, natural, overlay A, the human branch, our work places), 46 sites, both gates; the second landing stores no quota and both gates");
			const Decision enlil = Block(s, w, kEnlil);
			const Decision unknown = Block(s, w, 0x123456);
			const Decision back = Block(s, w, kMars);
			Check(enlil.sum == 32 && enlil.place.step == 2 && enlil.base == 186 && !enlil.unknown && unknown.unknown && unknown.place.level == 1 && unknown.place.nature.traits == 0 && unknown.place.open && unknown.sum == 25 && unknown.gate[1] == 0 && unknown.gate[0] == 1 &&
			          back.sum == 46 && back.base == 186 && back.changed == 0,
				"state: a sparse world, a body in no row (sparse, no trait, low, open; the settlers' gate shuts), and Mars again: the load order's quotas are known all along");

			// Each stored quota is what Want says for the load order's.
			bool as = true;
			for (std::size_t i = 0; i < kBranchCount; ++i) as &= w.quota[i] == Want(kBranches[i], back.place, kBranches[i].vanilla);
			Check(as, "state: what is in memory afterwards is Want of every branch");

			s.SetStep(limits::kOpt_DensitySettled, 6);
			s.SetStep(limits::kOpt_DensitySparse, 1);
			const Decision six = Block(s, w, kMars), one = Block(s, w, kEnlil);
			Check(six.sum == 52 && six.place.step == 6 && one.place.step == 1 && one.sum == 30, "state: the sliders' steps count from the next landing on");
		}
		{
			// A closed body, before and after its mission; rows of another world.
			DataEpoch data;
			State     s(data);
			World     w;
			(void)s.Load(w.forms, kExe);
			std::vector<Row> rows = Rows();
			rows[1].opened = true;
			rows[0].level = 3;
			std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.body < b.body; });
			s.Publish(Rows(), s.Generation());
			const Decision shut = Block(s, w, kEarth);
			g_log.clear();
			s.Publish(rows, s.Generation());
			const bool     told = g_log.size() == 1 && Logged("LS presence level body=0003F59A from=2 to=3");
			const Decision open = Block(s, w, kEarth), contested = Block(s, w, kMars);
			s.Publish(rows, s.Generation());
			const bool once = g_log.size() == 1;
			Check(told && once, "state: a changed level is said once");
			Check(!shut.place.open && !shut.openBody && shut.gate[0] == 1 && shut.gate[1] == 0 && shut.sum == 34 && open.place.open && open.openBody && open.gate[1] == 1 && open.sum == 40 && contested.place.step == 5 && contested.sum == 49,
				"state: a closed body: the closed pattern, no settlers; when its mission is done the open one; a contested world step 5");

			s.Forget();
			const Decision after = Block(s, w, kEarth), base = Block(s, w, kMars);
			Check(!s.Current() && !after.place.open && !after.openBody && after.place.level == 2 && base.place.level == 2 && base.place.nature.traits == 2 && base.sum == 46, "state: after a load began the rows are not valid: base level and nature, closed stays closed");
			s.Publish(Rows(), s.Generation());
			Check(g_log.size() == 1 && s.Current(), "state: levels are not compared across a load");

			const std::uint32_t before = s.Generation();
			s.Forget();
			s.Publish(rows, before);
			Check(!s.Current() && Block(s, w, kMars).place.level == 2 && !Block(s, w, kEarth).openBody, "state: rows made from the world before a load are never valid, though they are published behind its begin");
			g_log.clear();
			s.Publish(Rows(), s.Generation());
			Check(s.Current() && g_log.empty(), "state: and the next rows are, again without a comparison");
			Row        bad = RowFor(kMars, 9, 0, kHabit_Low);
			s.Publish({ bad }, s.Generation());
			World      fresh;
			const bool harmless = Block(s, fresh, kMars).place.level == 0;
			// Another mod's quota that is no bit of OwnValues: the sparse landing takes 63, level 0 gives it back.
			bool wide = true;
			for (const std::uint32_t loaded : { 64u, 65u, 127u, 200u }) {
				DataEpoch other;
				State     t(other);
				World     big;
				(void)t.Load(big.forms, kExe);
				const std::size_t human = static_cast<std::size_t>(std::find_if(std::begin(kBranches), std::end(kBranches), [](const Branch& b) { return b.kind == kKind_Human; }) - std::begin(kBranches));
				big.quota[human] = loaded;
				t.Publish(Rows(), t.Generation());
				(void)Block(t, big, kEnlil);
				const bool scaled = big.quota[human] == Want(kBranches[human], At(1, 2, 2, kHabit_Medium), loaded) && big.quota[human] != loaded;
				t.Publish({ bad }, t.Generation());
				(void)Block(t, big, kMars);
				const bool given = big.quota[human] == loaded;
				big.quota[human] = loaded % 64;  // another writer, by chance the value whose bit a wrong shift would have set
				wide &= scaled && given && Block(t, big, kMars).changed == std::uint64_t{ 1 } << human;
			}
			OwnValues values;
			values.Add(kMostQuota);
			values.Add(kMostQuota + 1);
			Check(wide && values.Has(63) && !values.Has(0) && !values.Has(64), "state: a load order's quota above 63 comes back as it was, and is not taken for one of ours");
			Check(harmless && fresh.quota[0] == 4, "state: a level that is none of ours changes nothing");
			s.Publish(Rows(), s.Generation());
			(void)Block(s, w, kEnlil);
			const bool sparse = QuotaOf(w, kKind_Human) != 4;
			s.Publish({ bad }, s.Generation());
			const Decision none = Block(s, w, kMars), twice = Block(s, w, kMars);
			bool           all = true;
			for (std::size_t i = 0; i < kBranchCount; ++i) all &= w.quota[i] == kBranches[i].vanilla;
			Check(sparse && all && none.sum == 0 && none.gate[0] == 0 && none.gate[1] == 0 && !Wrote(twice) && twice.changed == 0 && twice.base == 186, "state: behind a sparse landing it gets the load order's quotas back, once");
		}
		{
			DataEpoch  data;
			State      s(data);
			World      w;
			const bool free = EndsUnderLock(s, [&] { s.Forget(); }) && EndsUnderLock(s, [&] { s.Drop(); });
			const bool waits = !EndsUnderLock(s, [&] { s.Publish(Rows(), s.Generation()); });
			Row        row;
			Check(free && waits && s.Find(kMars, row), "state: Forget and Drop wait for nobody; Publish waits for a reader and then stores");
		}
	}

	void TestQuotas()
	{
		{
			DataEpoch data;
			State     s(data);
			World     w;
			(void)s.Load(w.forms, kExe);
			s.Publish(Rows(), s.Generation());
			(void)Block(s, w, kEnlil);
			s.Forget();
			const Decision settled = Block(s, w, kMars);
			Check(settled.base == 186 && settled.sum == 46 && settled.changed == 0, "quotas: a sparse landing, a load, a settled one: the load order's quotas are still the first");

			std::size_t human = 0;
			while (kBranches[human].kind != kKind_Human) ++human;
			w.quota[human] = 8;  // another plugin, while the game runs
			const Decision other = Block(s, w, kMars, 1000);
			Check(other.changed == std::uint64_t{ 1 } << human && other.scaled == other.changed && other.base == 190 && w.quota[human] == 4 && other.fight == 0, "quotas: another writer's value is the load order's from then on: 8 instead of 4 doubles our number");
			std::uint64_t fight = 0;
			std::uint32_t at = 0;
			for (std::uint32_t i = 2; i <= 6; ++i) {
				w.quota[human] = 20 + i;
				const Decision d = Block(s, w, kMars, 1000 * i);
				if (d.fight && !at) at = i;
				fight |= d.fight;
			}
			Check(at == 5 && fight == std::uint64_t{ 1 } << human, "quotas: the fifth change of one branch within a minute is a fight, said once");

			World empty;
			Reading r = empty.Read();
			r.have[human] = r.have[kBranch_Settlers] = false;
			State fresh(data);
			(void)fresh.Load(empty.forms, kExe);
			fresh.Publish(Rows(), fresh.Generation());
			const Decision d = fresh.Decide([&] { Forms f; (void)fresh.Copy(f); return f; }(), kMars, r, 0);
			Check(d.store[human] == 0 && d.base == 181 && d.sum == 43, "quotas: a branch that could not be read is left alone and is missing in the sums");
			empty.quota[human] = 0;
			State unlimited(data);
			(void)unlimited.Load(empty.forms, kExe);
			unlimited.Publish(Rows(), unlimited.Generation());
			Check(Block(unlimited, empty, kMars).store[human] == 0 && empty.quota[human] == 0, "quotas: a branch without a limit stays without one");
			World refused;
			refused.forms.passed[0] = refused.forms.passed[1] = false;
			State no(data);
			(void)no.Load(refused.forms, kExe);
			no.Publish(Rows(), no.Generation());
			const Decision gates = Block(no, refused, kMars);
			Check(gates.gate[0] == 0 && gates.gate[1] == 0 && gates.sum == 45 && refused.quota[human] == 2, "quotas: a branch of ours that did not pass keeps its gate shut; the game's branches get their quotas");
		}

		// Every order of the steps of two calls and of three: read, decide, write, end.
		const std::vector<std::vector<std::uint32_t>> casts = { { kEnlil, kEnlil }, { kEnlil, kMars }, { kEarth, kEnlil }, { kEnlil, kMars, kEarth }, { kEnlil, kEnlil, kMars } };
		std::size_t                                   orders = 0, wrong = 0;
		for (const auto& cast : casts) {
			for (int second = 0; second < 2; ++second) {  // a landing before all of them: memory holds a value of ours already
				std::vector<int> order;
				for (std::size_t c = 0; c < cast.size(); ++c) order.insert(order.end(), 4, static_cast<int>(c));
				do {
					DataEpoch data;
					State     s(data);
					World     w;
					(void)s.Load(w.forms, kExe);
					s.SetStep(limits::kOpt_DensitySettled, 6);
					s.Publish(Rows(), s.Generation());
					if (second) (void)Block(s, w, kEarth);
					struct Running
					{
						std::unique_ptr<State::Call> call;
						Forms                        forms;
						Reading                      reading;
						Decision                     decision;
						int                          step = 0;
					};
					std::vector<Running> run(cast.size());
					for (const int c : order) {
						Running& r = run[c];
						switch (r.step++) {
						case 0:
							r.call = std::make_unique<State::Call>(s);
							(void)s.Copy(r.forms);
							r.reading = w.Read();
							break;
						case 1: r.decision = s.Decide(r.forms, cast[c], r.reading, 0); break;
						case 2: w.Write(r.decision); break;
						default: r.call.reset();
						}
						wrong += r.decision.changed != 0;
					}
					const Decision last = Block(s, w, kMars);
					wrong += last.base != 186 || last.changed != 0 || last.sum != 52 || s.Calls() != 0 || std::any_of(run.begin(), run.end(), [](const Running& r) { return r.decision.base != 186; });
					++orders;
				} while (std::next_permutation(order.begin(), order.end()));
			}
		}
		char what[200];
		std::snprintf(what, sizeof(what), "quotas: every order of the steps of two calls and of three (%zu), and one more landing: no value of ours is ever taken for the load order's", orders);
		Check(wrong == 0 && orders == 2 * (3 * 70 + 2 * 34650), what);
		DataEpoch         data;
		State             s(data);
		const State::Call first(s);
		const State::Call other(s);
		Check(!first.Overlap() && other.Overlap() && s.Calls() == 2, "quotas: a second call at once is seen");
	}

	State* g_reloaded = nullptr;
	World* g_newWorld = nullptr;
	bool   g_usedInside = false;
	std::uint32_t g_loads = 0;

	void TestDataLoads()
	{
		DataEpoch data;
		State     s(data);
		World     first, second;
		Forms     forms;
		Check(!s.Copy(forms) && s.Stale() == 1, "reload: before the first data load the forms are not there");
		(void)s.Load(first.forms, kExe);
		s.Publish(Rows(), s.Generation());
		(void)Block(s, first, kEnlil);
		Check(s.Copy(forms) && forms.nodes[3] == &first.quota[3] && forms.bodyTests[5] == first.forms.bodyTests[5], "reload: a call works on its own copy of the pointers");
		const std::uint32_t generation = s.Generation();
		const Reading       old = first.Read();

		g_reloaded = &s;
		g_newWorld = &second;
		second.quota[0] = 5;  // another plugin list
		data.Subscribe(DataEpoch::kSubscriber_Spine, [] { g_reloaded->Drop(); },
			[](std::uint8_t) {
				g_loads = g_reloaded->Load(g_newWorld->forms, kExe).load;
				Forms f;
				g_usedInside = g_reloaded->Copy(f);  // everybody has loaded only when the epoch is even again
			});
		data.Before();
		const std::uint64_t stale = s.Stale();
		Forms               none;
		const bool          away = !s.Copy(none) && none.nodes[0] == nullptr && s.Decide(forms, kMars, old, 0).stale && !s.OpenBody(forms) && first.Tests(0) && s.Stale() == stale + 2 && s.Generation() == generation + 1;
		data.After();
		const bool     late = s.Decide(forms, kMars, old, 0).stale && !s.OpenBody(forms) && first.Tests(0) && second.Tests(0);
		const Decision fresh = Block(s, second, kEnlil);
		Check(away && !g_usedInside, "reload: from the release of the forms until every subscriber has the new ones: no pointer is given out, nothing decided, no body test touched");
		Check(late, "reload: a call that copied its pointers before the reload decides nothing behind it");
		Check(!fresh.stale && fresh.base == 187 && fresh.changed == 0 && fresh.scaled == 1 && g_loads == 2, "reload: the new data's quotas are learned anew, as at the first landing");

		// The game has loaded its plugins again, but R1 was never seen: whatever that means, the forms are the new ones.
		World third;
		g_newWorld = &third;
		data.After();
		const Decision alone = Block(s, third, kEnlil);
		Check(!data.Loading() && !g_usedInside && s.Copy(forms) && forms.nodes[3] == &third.quota[3] && !alone.stale && alone.base == 186 && alone.sum == 32, "reload: the end of a data load without its begin: the new forms are used from then on");

		// The same, seen from the data load at start-up and from a call that was running.
		{
			const State::Call running(s);
			s.Drop();
		}
		(void)Block(s, second, kMars);  // stale
		Forms use;
		const State::Loaded report = s.Load(second.forms, kExe);
		Check(report.dropBusy && report.load == 4 && s.Copy(use) && !s.Load(second.forms, kExe).dropBusy, "reload: a block that was being made while the forms went is reported, once");
	}

	void TestBodyTests()
	{
		DataEpoch data;
		State     s(data);
		World     w, next;
		(void)s.Load(w.forms, kExe);
		std::vector<Row> rows = Rows();
		rows[1].opened = true;
		std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.body < b.body; });
		s.Publish(rows, s.Generation());
		Forms a, b;
		(void)s.Copy(a);
		(void)s.Copy(b);
		const bool shut = w.Tests(0);
		const bool one = s.OpenBody(a) && w.Tests(0x60);
		const bool two = s.OpenBody(b) && w.Tests(0x60);
		s.Forget();  // a load begins meanwhile
		g_log.clear();
		s.Publish(rows, s.Generation());
		const bool kept = w.Tests(0x60) && g_log.empty();
		s.CloseBody(a);
		const bool still = w.Tests(0x60);
		s.CloseBody(b);
		Check(shut && one && two && kept && still && w.Tests(0), "bodies: six tests are open for the time of the call, to the end of the last of two, a load in between or not; every flag stays");

		w.lists[2]->items[1].b[kItem_Compare] = 0x60;
		s.Publish(rows, s.Generation());
		Check(w.Tests(0) && Logged("LS gate body repaired items=1"), "bodies: a test that was left open is put back and said");

		(void)s.OpenBody(a);
		s.Drop();
		g_log.clear();
		s.Publish(rows, s.Generation());
		s.CloseBody(a);
		const bool alone = w.Tests(0x60) && g_log.empty();
		data.Before();
		const State::Loaded report = s.Load(next.forms, kExe);
		data.After();
		(void)s.Copy(b);
		(void)s.OpenBody(b);
		s.CloseBody(a);  // the old call comes back
		const bool open = next.Tests(0x60);
		s.CloseBody(b);
		Check(alone && report.openedLeft == 1 && open && next.Tests(0), "bodies: behind a data load nobody writes to the old tests, and a call of before does not close the new ones");
	}

	void TestThreads()  // two threads that make blocks, one that publishes and forgets; the first landings of 400 data loads
	{
		std::atomic<int> wrong{ 0 }, blocks{ 0 };
		for (int round = 0; round < 400; ++round) {
			DataEpoch        data;
			State            s(data);
			World            w;
			std::atomic<int> ready{ 0 };
			(void)s.Load(w.forms, kExe);
			s.Publish(Rows(), s.Generation());
			const auto maker = [&](std::uint32_t body) {
				++ready;
				while (ready < 2) {}
				for (int n = 0; n < 6; ++n) {
					const State::Call call(s);
					Forms             forms;
					if (!s.Copy(forms)) {
						++wrong;
						continue;
					}
					Reading r;
					for (std::size_t i = 0; i < kBranchCount; ++i) {
						r.value[i] = game::Load32(forms.nodes[i]);
						r.have[i] = true;
					}
					const Decision d = s.Decide(forms, body, r, 0);
					for (std::size_t i = 0; i < kBranchCount; ++i) {
						if (d.store[i]) game::Store32(forms.nodes[i], d.store[i]);
					}
					wrong += d.stale || d.base != 186 || d.changed != 0 || d.unknown;
					++blocks;
				}
			};
			std::thread one(maker, kMars), two(maker, kEnlil);
			for (int i = 0; i < 20; ++i) {
				const std::uint32_t g = s.Generation();
				if (i % 3 == 0) s.Forget();
				s.Publish(Rows(), g);
			}
			one.join();
			two.join();
			wrong += s.Calls() != 0;
		}
		Check(wrong == 0 && blocks == 400 * 12, "state: two threads that land while the world state is published and forgotten: the load order's quotas are never lost, no body is missing");
	}
}

void TestPresence(const char* factsPath)
{
	TestDensity();
	TestGate();
	TestClear();
	TestRows();
	TestFacts(factsPath);
	TestWorldState();
	TestQuotas();
	TestDataLoads();
	TestBodyTests();
	TestThreads();
}
