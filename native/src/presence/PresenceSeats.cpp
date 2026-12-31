#include "PresenceSeats.h"

#include "GroupRows.h"
#include "Log.h"

#include <cstdarg>
#include <cstdio>
#include <iterator>
#include <utility>

namespace ls::presence
{
	namespace
	{
		using game::At;

		constexpr std::uint32_t kParent = 0x2CCF39;         // PCM_BlockCreation_PrimaryContentOther: ours hang under it, as the human branch does
		constexpr std::uint32_t kHumanBranch = 0x23408A;    // where the game has its settler places
		constexpr std::uint32_t kSettledPlaces = 0x0C21AD;  // the location keyword of the distance test
		constexpr float         kFromPeople = 4000;         // meters

		constexpr const char* kHabitNames[kHabitCount] = { "low", "medium", "high" };

		constexpr Stores kLook = {  // the edits only look
			[](void*, const void*) {},
			[](void*, std::uint16_t) {},
			[](void*, std::uint8_t) {},
			[](void*, float) {},
		};

#ifdef LS_DEV_DENSITYTEST
		bool          g_devRule = true;
		std::uint32_t g_devKeyword = 0;
#endif

		constexpr std::uint64_t kSayWaitMs = 10'000;  // a landing area takes less than a second

		// Read by the engine only while it makes a landing area, so only inside a call of seat T1: the branches under the root 0x05B625,
		// which nothing but 0x18ABD60 walks. The condition forms are quests' too, the other branches belong to scans and quest requests.
		constexpr bool OnlyForBlocks(const Record& test)
		{
			for (const Record& r : kBodyTests) {
				if (r.form == test.form) {
					return test.node;
				}
			}
			return false;
		}

		std::uint8_t TypeOf(const void* form) { return At<std::uint8_t>(form, game::kForm_Type); }
	}

	// ------------------------------------------------------------------ lines
	void Blocks::Say(const char* format, ...)
	{
		char    text[400];
		va_list arguments;
		va_start(arguments, format);
		std::vsnprintf(text, sizeof(text), format, arguments);
		va_end(arguments);
		const std::lock_guard lock(linesMutex_);
		lines_.emplace_back(text);
	}

	void Blocks::Log()
	{
		std::vector<std::string> lines;
		{
			const std::lock_guard lock(linesMutex_);
			lines.swap(lines_);
		}
		for (const std::string& line : lines) {
			log::Line("%s", line.c_str());
		}
		const auto each = [](std::uint64_t bits, const char* what) {
			for (std::size_t i = 0; i < kBranchCount; ++i) {
				if ((bits >> i) & 1) {
					log::Line(what, kBranches[i].form);
				}
			}
		};
		Event e;
		while (events_.Pop(e)) {
			const Decision& d = e.decision;
			log::Line("LS presence block body=%08X level=%u step=%u traits=%u habit=%s open=%u unknown=%u sum=%u base=%u gate=%u/%u stale=%u writes=%u load=%u", e.body,
				unsigned{ d.place.level }, unsigned{ d.place.step }, unsigned{ d.place.nature.traits }, kHabitNames[d.place.nature.habit], unsigned{ d.place.open },
				unsigned{ d.unknown }, d.sum, d.base, unsigned{ d.gate[kGate_Sites] != 0 }, unsigned{ d.gate[kGate_Settlers] != 0 }, state.Stale(), e.writes, e.load);
			if (d.openBody) {
				log::Line("LS gate body back written=%u", e.back);
			}
			if (e.overlap) {
				log::Line("LS presence overlap: two landing areas were made at once, the later quotas held for both");
			}
			if (scaledLoad_ != e.load) {
				scaledLoad_ = e.load;
				scaled_ = 0;
			}
			each(d.scaled & ~scaled_, "LS presence branch=%06X has another mod's quota: ours follow it");
			scaled_ |= d.scaled;
			each(d.changed, "LS presence branch=%06X: another writer has set its quota, it counts as loaded now");
			each(d.fight, "LS fight branch=%06X: another writer keeps setting its quota");
		}
		if (const std::uint32_t stale = state.Stale(); stale != stale_) {
			stale_ = stale;
			log::Line("LS presence stale=%u: a landing area was made without the forms of this data load, nothing was written for it", stale);
		}
		if (const std::uint64_t dropped = events_.Dropped(); dropped != dropped_) {
			dropped_ = dropped;
			log::Line("LS !!!! presence: %llu block lines are missing, the ring was full", static_cast<unsigned long long>(dropped));
		}
	}

	// ------------------------------------------------------------------ forms
	void* Blocks::Form(std::uint32_t id) const
	{
		void* const form = engine_.lookupForm(id);
		return form && At<std::uint32_t>(form, game::kForm_Id) == id ? form : nullptr;
	}
	bool Blocks::IsNode(const void* form) const { return form && At<std::uintptr_t>(form, 0) == engine_.base + kNodeVtableRva; }
	bool Blocks::IsForm(const void* form) const { return form && At<std::uintptr_t>(form, 0) == engine_.base + kFormVtableRva; }

	// Constant only: a save would carry any other global into a game without this plugin.
	void* Blocks::Gate(std::uint32_t form, std::uint8_t index) const
	{
		void* const gate = Of(form, true, index);
		return gate && TypeOf(gate) == game::kType_Global && (At<std::uint32_t>(gate, game::kForm_Flags) & game::kFlag_Constant) != 0 ? gate : nullptr;
	}

	void Blocks::Find(Records& records, std::uint8_t index, bool say)
	{
		records.noHumans = Form(kKeyword_NoHumans);
		for (std::size_t i = 0; i < std::size(kSystemTests); ++i) {
			records.tests[i] = Of(kSystemTests[i].form, kSystemTests[i].ours, index);
		}
		void* const closed = Of(kClosedForm, true, index);
		const void* keywords[kClosedSystemCount];
		for (std::size_t i = 0; i < kClosedSystemCount; ++i) {
			keywords[i] = Form(kClosedSystems[i].keyword);
		}
		if (const std::uint32_t forced = IsForm(closed) ? At<std::uint32_t>(closed, kForm_Forced) : 0; forced && say) {
			Say("LS gate forced=%u", forced);
		}
		const Fault fault = records.noHumans ? CheckClosedForm(closed, engine_.base, keywords) : Fault::NoForm;
		if (fault == Fault::None) {
			records.closed = closed;
		} else if (say) {
			Say("LS gate off why=%s", FaultText(fault));
		}
	}

	// ------------------------------------------------------------------ the systems without people
	void Blocks::EditSystems(const Records& records)
	{
		if (!records.closed) {
			return;
		}
		std::uint32_t written = 0;
		bool          ids = false;
		for (std::size_t i = 0; i < std::size(kSystemTests); ++i) {
			bool        done = false;
			const Fault fault = EditSystemTest(records.tests[i], kSystemTests[i].node, engine_.base, records.noHumans, records.closed, done);
			if (fault != Fault::None) {
				ids |= fault == Fault::ParamIsId;
				Say("LS gate skip record=%06X why=%s", kSystemTests[i].form, FaultText(fault));
			}
			written += fault == Fault::None && !done;
		}
		Say("LS gate system written=%u param=%s load=%u", written, ids ? "id" : "pointer", state.Loads() + 1);
	}

	// ------------------------------------------------------------------ the empty ground around temples
	// Nothing of it is kept: the item and the form are looked up each time and are gone with the data.
	const void* Blocks::Clear(std::uint8_t index, bool say)
	{
		const void* const form = Of(kClearForm, true, index);
		const void*       temple = Form(kKeyword_Temple);
#ifdef LS_DEV_DENSITYTEST
		if (!g_devRule) {
			if (say) {
				Say("LS temple rule off (dev)");
			}
			return nullptr;
		}
		if (g_devKeyword) {
			const void* const other = Form(g_devKeyword);
			std::uint8_t*     items[kMostItems];
			std::size_t       count = 0;
			if (temple && other && Items(form, false, engine_.base, items, count) == Fault::None && count == 3 && ReadItem(items[1]).param == temple) {
				kStores.pointer(items[1] + kItem_Param, other);
			}
			if (say) {
				Say("LS temple rule asks for keyword=%08X (dev)", g_devKeyword);
			}
			temple = other;
		}
#endif
		const Fault fault = CheckClearForm(form, engine_.base, Form(kKeyword_Zone), temple, Form(kKeyword_Marker));
		if (fault != Fault::None && say) {
			Say("LS temple rule off why=%s", FaultText(fault));
		}
		return fault == Fault::None ? form : nullptr;
	}

	void Blocks::EditClear(std::uint8_t index)
	{
		const void* const clear = Clear(index, true);
		if (!clear) {
			return;
		}
		bool done = false;
		if (const Fault fault = EditClearTest(Form(kClearParent), engine_.base, Form(kKeyword_Zone), clear, done); fault != Fault::None) {
			Say("LS temple rule skip why=%s", FaultText(fault));
			return;
		}
		Say("LS temple rule written=%u r=%g load=%u", unsigned{ !done }, kTempleClear, state.Loads() + 1);
	}

	// ------------------------------------------------------------------ children
	bool Blocks::Children::Has(const void* child) const
	{
		for (std::uint32_t i = 0; i < count; ++i) {
			if (list[i] == child) {
				return true;
			}
		}
		return false;
	}

	bool Blocks::ChildrenOf(const void* node, Children& children) const
	{
		children = {};
		if (!IsNode(node)) {
			return false;
		}
		children.count = At<std::uint32_t>(node, kNode_ChildCount);
		children.list = At<void**>(node, kNode_Children);
		return children.count <= kMostChildren && (children.count == 0 || children.list);
	}

	bool Blocks::HoldsSlot(const void* node, std::size_t slot, const void* function) const
	{
		return IsNode(node) && At<const void*>(At<const void*>(node, 0), slot) == function;
	}

	bool Blocks::Link(const SiteBranch& branch, void* node, std::uint8_t index, const char* name)
	{
		std::uint32_t there = 0, ours = 0, missing = 0;
		const auto    hang = [&](void* under, void* child, std::uint8_t type) {
			Children children;
			if (!child || TypeOf(child) != type || !ChildrenOf(under, children)) {
				++missing;
			} else if (children.Has(child)) {
				++there;
			} else if (!HoldsSlot(under, kSlot_AddChild, reinterpret_cast<const void*>(engine_.add))) {
				++missing;
			} else {
				engine_.add(under, child, -1);
				++(ChildrenOf(under, children) && children.Has(child) ? ours : missing);
			}
		};
		hang(Form(kParent), IsNode(node) ? node : nullptr, kType_Branch);
		for (std::uint32_t i = 0; i < branch.leaves; ++i) {
			hang(node, Of(branch.firstLeaf + i, true, index), kType_Leaf);
		}
		Say("LS presence linked branch=%s engine=%u ours=%u missing=%u", name, there, ours, missing);
		return missing == 0;
	}

	const char* Blocks::Refused(const void* node, const void* gate, const Records& records) const
	{
		const void* const settled = Form(kSettledPlaces);
		if (!gate) {
			return "its gate is not there, or not a constant global";
		}
		if (!settled || !records.closed) {
			return "a form that it asks for is not there";
		}
		const Item want[] = {
			{ kFn_GlobalValue, gate, 1.0f, WithComparison(0, kIs_Equal) },
			{ kFn_LocationDistance, settled, kFromPeople, WithComparison(0, kIs_Greater) },
			{ kFn_ConditionForm, records.closed, 0.0f, WithComparison(0, kIs_Equal) },
			{ kFn_BodyKeyword, records.noHumans, 0.0f, WithComparison(0, kIs_Equal) },
		};
		if (const Fault fault = ListIs(node, true, engine_.base, want, std::size(want)); fault != Fault::None) {
			return FaultText(fault);
		}
		return At<std::uint32_t>(node, kNode_Limits) != kLimits_Own ? "its quota would not be asked for" : nullptr;
	}

	bool Blocks::TakeSettlers(std::uint32_t& taken)
	{
		taken = 0;
		void* const branch = Form(kHumanBranch);
		Children    children;
		if (!ChildrenOf(branch, children) || children.count == 0 || !HoldsSlot(branch, kSlot_TakeChild, reinterpret_cast<const void*>(engine_.take))) {
			Say("LS !!!! presence settler leaves: the game's branch is not as expected, they stay in it");
			return false;
		}
		const std::uint32_t before = children.count;
		std::uint32_t       absent = 0;
		static_assert(std::size(kSettlerLeaves) <= 32, "a bit of taken_ each");
		for (std::size_t i = 0; i < std::size(kSettlerLeaves); ++i) {
			void* const leaf = Form(kSettlerLeaves[i]);
			const bool  went = leaf && TypeOf(leaf) == kType_Leaf && engine_.take(branch, leaf, nullptr);
			++(went ? taken : absent);
			taken_.fetch_or(went ? 1u << i : 0, std::memory_order_seq_cst);
			if (!ChildrenOf(branch, children) || children.count != before - taken) {
				Say("LS !!!! presence settler leaves taken=%u absent=%u children=%u->%u: the count is wrong, the rest stay", taken, absent, before, children.count);
				return false;
			}
		}
		Say("LS presence settler leaves taken=%u absent=%u children=%u->%u load=%u", taken, absent, before, children.count, state.Loads() + 1);
		return true;
	}

	// Without a world state our settler branch stays shut, so the game must have its own again. Each leaf we took goes behind the last
	// one: it has no sibling before it any more, and the branch picks among its children at random.
	void Blocks::GiveBack()
	{
		if (!state.NoWorld() || state.Calls() != 0) {  // a landing area is being made: the next frame
			return;
		}
		const std::uint32_t taken = taken_.exchange(0, std::memory_order_seq_cst);
		if (!taken) {
			return;
		}
		settlersOut_.store(false, std::memory_order_seq_cst);
		void* const branch = Form(kHumanBranch);
		Children    children;
		const bool  can = ChildrenOf(branch, children) && HoldsSlot(branch, kSlot_AddChild, reinterpret_cast<const void*>(engine_.add));
		const std::uint32_t before = children.count;
		std::uint32_t       back = 0, missing = 0;
		for (std::size_t i = 0; i < std::size(kSettlerLeaves); ++i) {
			if (((taken >> i) & 1) == 0) {
				continue;  // another mod's business
			}
			void* const leaf = can ? Form(kSettlerLeaves[i]) : nullptr;
			if (leaf && TypeOf(leaf) == kType_Leaf && !children.Has(leaf)) {
				engine_.add(branch, leaf, -1);
			}
			++(leaf && ChildrenOf(branch, children) && children.Has(leaf) ? back : missing);
		}
		log::Line("LS %spresence no world state: settler leaves given back=%u missing=%u children=%u->%u", missing ? "!!!! " : "", back, missing, before, children.count);
	}

	// ------------------------------------------------------------------ a data load
	void Blocks::Open(const Engine& engine, std::uint8_t index, bool world)
	{
		engine_ = engine;
		world_ = world;
		on_ = true;
		if (!world) {
			Say("LS presence no world state: quotas as loaded");
		}
		Load(index);
		Log();
	}

	// Forms only: behind the plugin loader there is no galaxy yet (trap 26).
	void Blocks::Load(std::uint8_t index)
	{
		if (!on_) {
			return;
		}
		rewrite_.store(false, std::memory_order_seq_cst);  // the edits below are of the new forms
		settlersOut_.store(false, std::memory_order_seq_cst);
		taken_.store(0, std::memory_order_seq_cst);
		if (index == DataEpoch::kNotActive) {
			Say("LS presence our file is not active any more: quotas as loaded");
			return;
		}
		Records records;
		Find(records, index, true);

		Forms         forms;
		std::uint32_t found = 0;
		const auto    keep = [&](void* form, bool good, std::uint32_t id) {
			if (!good) {
				Say("LS !!!! presence form=%06X is not there, or not what it was", id);
				return static_cast<void*>(nullptr);
			}
			++found;
			return form;
		};
		for (std::size_t i = 0; i < kBranchCount; ++i) {
			void* const node = Of(kBranches[i].form, kBranches[i].ours, index);
			forms.nodes[i] = keep(node, IsNode(node), kBranches[i].form);
		}
		std::uint32_t body = 0;
		for (std::size_t i = 0; i < kBodyTestCount; ++i) {
			void* const record = Of(kBodyTests[i].form, kBodyTests[i].ours, index);
			forms.bodyTests[i] = keep(record, kBodyTests[i].node ? IsNode(record) : IsForm(record), kBodyTests[i].form);
			Fault fault = Fault::None;
			if (FindBodyTest(forms.bodyTests[i], kBodyTests[i].node, engine_.base, records.noHumans, fault)) {
				++body;
			} else {
				Say("LS gate skip record=%06X test=body why=%s", kBodyTests[i].form, FaultText(fault));
			}
		}
		forms.noHumans = keep(records.noHumans, records.noHumans != nullptr, kKeyword_NoHumans);
		const SiteBranch* const branches[] = { &kSiteBranch, &kSettlerBranch };  // kGate_Sites, kGate_Settlers
		for (std::size_t i = 0; i < std::size(branches); ++i) {
			void* const gate = Gate(branches[i]->gate, index);
			forms.gates[i] = keep(gate, gate != nullptr, branches[i]->gate);
		}

		std::uint32_t there = 0, system = 0;
		for (std::size_t i = 0; i < std::size(kSystemTests); ++i) {
			bool done = false;
			there += records.tests[i] != nullptr;
			system += records.closed && EditSystemTest(records.tests[i], kSystemTests[i].node, engine_.base, records.noHumans, records.closed, done, kLook) == Fault::None;
		}
		Say("LS gate found records=%u system=%u body=%u", there, system, body);
		EditSystems(records);
		EditClear(index);

		constexpr const char* names[] = { "sites", "settlers" };
		constexpr std::size_t nodes[] = { kBranch_Sites, kBranch_Settlers };
		for (std::size_t i = 0; i < std::size(branches); ++i) {
			void* const       node = forms.nodes[nodes[i]];
			const bool        linked = Link(*branches[i], node, index, names[i]);
			const char* const why = linked ? Refused(node, forms.gates[i], records) : "not every node of it hangs in the tree";
			forms.passed[i] = !why;
			if (why) {
				Say("LS presence branch=%s refused why=%s", names[i], why);
			} else {
				Say("LS presence branch=%s ok", names[i]);
			}
		}
		if (forms.passed[kGate_Settlers] && world_) {
			std::uint32_t taken = 0;
			settlersOut_.store(TakeSettlers(taken), std::memory_order_seq_cst);
		}

		const State::Loaded loaded = state.Load(forms, engine_.base);  // last: from here on they are used
		if (loaded.dropBusy) {
			Say("LS !!!! presence: a landing area was being made while the game released its data");
		}
		if (loaded.openedLeft) {
			Say("LS !!!! presence: %u calls had opened the body tests while the game released its data", loaded.openedLeft);
		}
		Say("LS presence forms found=%u load=%u", found, loaded.load);
		Say("LS presence data load=%u index=%02X thread=%s", loaded.load, unsigned{ index }, engine_.onMain() ? "main" : "other");
	}

	// Request 1 reads constant globals from the plugin again and may do so with more (not reachable with the default settings). The
	// gates come back with the next landing area; here the leaves, in Rewrite the conditions.
	void Blocks::AfterReset(std::uint8_t index)
	{
		if (!on_ || index == DataEpoch::kNotActive) {
			return;
		}
		waits_ = false;
		rewrite_.store(true, std::memory_order_seq_cst);
		Children children;
		if (!settlersOut_.load(std::memory_order_seq_cst) || !ChildrenOf(Form(kHumanBranch), children)) {
			return;
		}
		std::uint32_t back = 0;
		for (const std::uint32_t id : kSettlerLeaves) {
			void* const leaf = Form(id);
			back += leaf && children.Has(leaf);
		}
		if (back && state.Calls() == 0) {
			std::uint32_t taken = 0;
			TakeSettlers(taken);
			log::Line("LS presence settler leaves back=%u again=%u", back, taken);
		} else {
			log::Line("LS presence settler leaves back=%u", back);
		}
	}

	void Blocks::SayWait()
	{
		const std::uint64_t now = engine_.ms();
		if (!waits_) {
			waits_ = true;
			waitSaid_ = now;
			log::Line("LS presence rewrite waits: a landing area is being made, until then the conditions stay as the reset has left them");
		} else if (now - waitSaid_ >= kSayWaitMs) {
			waitSaid_ = now;
			log::Line("LS !!!! presence rewrite still waits: in no frame so far has there been no landing area in the making");
		}
	}

	// No order of the stores helps a reader that is in the middle of the item (Gate.cpp, EditClearTest), so there must be none. A
	// record that others read too is only looked at: nothing of ours can hold quests and scans back.
	void Blocks::Rewrite(std::uint8_t index)
	{
		if (!rewrite_.load(std::memory_order_seq_cst)) {
			return;
		}
		if (state.Calls() != 0) {  // spares the lookups; State::Alone is what counts
			SayWait();
			return;
		}
		Records records;
		Find(records, index, false);
		const void* const clear = Clear(index, false);
		const void* const general = Form(kClearParent);
		const void* const zone = Form(kKeyword_Zone);
		std::uint32_t     ours = 0, vanilla = 0, other = 0, rewritten = 0, left = 0;
		bool              good = false, done = false, written = false;
		bool              alone = false;
		{
			const State::Alone hold(state);
			alone = static_cast<bool>(hold);
			for (std::size_t i = 0; alone && records.closed && i < std::size(kSystemTests); ++i) {
				const auto edit = [&](const Stores& stores, bool& was) {
					return EditSystemTest(records.tests[i], kSystemTests[i].node, engine_.base, records.noHumans, records.closed, was, stores) == Fault::None;
				};
				bool was = false;
				if (!edit(kLook, was)) {
					++other;
				} else if (was) {
					++ours;
				} else {
					++vanilla;
					if (OnlyForBlocks(kSystemTests[i])) {
						rewritten += edit(kStores, was);
					} else {
						++left;
					}
				}
			}
			if (alone && clear) {
				good = EditClearTest(general, engine_.base, zone, clear, done, kLook) == Fault::None;
				bool was = false;
				written = good && !done && EditClearTest(general, engine_.base, zone, clear, was) == Fault::None;
			}
		}
		if (!alone) {
			SayWait();
			return;
		}
		rewrite_.store(false, std::memory_order_seq_cst);
		if (records.closed) {
			log::Line("LS gate system ours=%u vanilla=%u other=%u rewritten=%u", ours, vanilla, other, rewritten);
		}
		if (left) {
			log::Line("LS !!!! gate system left=%u: quests and scans read these at any time, they stay as the game has them until it loads its data again", left);
		}
		if (clear) {
			log::Line("LS temple rule ours=%u vanilla=%u other=%u rewritten=%u", unsigned{ good && done }, unsigned{ good && !done }, unsigned{ !good }, unsigned{ written });
		} else {
			(void)Clear(index, true);  // for its reason
		}
	}

	// ------------------------------------------------------------------ a landing area
	// No lookup, no log line, no allocation, and no lock of ours across a call of the engine.
	std::uintptr_t Blocks::Run(BlockFn original, std::uintptr_t manager, std::uintptr_t request)
	{
		const State::Call call(state);  // before Copy: Drop must see a call that has its pointers
		Forms             forms;
		if (!state.Copy(forms)) {
			return original(manager, request);
		}
		Event e;
		e.overlap = call.Overlap();
		e.load = state.Loads();
		const void* const planets = *static_cast<void* const volatile*>(engine_.planetState);
		e.body = planets ? At<std::uint32_t>(planets, game::kPlanetState_Body) : 0;

		// The component is asked for each time and never kept (trap 8); what it hands out is given back also when it is null (trap 3).
		const auto component = [&](std::size_t i, auto&& use) {
			void* const node = forms.nodes[i];
			if (!IsNode(node)) {
				return;
			}
			void* pair[2] = {};
			engine_.read(node, pair);
			if (pair[0]) {
				use(static_cast<std::uint8_t*>(pair[0]) + kQuota_Value);
			}
			engine_.release(&pair[1]);
		};
		Reading reading;
		for (std::size_t i = 0; i < kBranchCount; ++i) {
			component(i, [&](std::uint8_t* quota) {
				reading.value[i] = game::Load32(quota);
				reading.have[i] = true;
			});
		}
		Decision& d = e.decision;
		d = state.Decide(forms, e.body, reading, engine_.ms());
		if (d.stale) {
			return original(manager, request);  // the data went in between
		}
		for (std::size_t i = 0; i < kBranchCount; ++i) {
			if (d.store[i] != 0) {
				component(i, [&](std::uint8_t* quota) {
					game::Store32(quota, d.store[i]);
					++e.writes;
				});
			}
		}
		for (std::size_t i = 0; i < std::size(forms.gates); ++i) {  // at every call: a reset may have set them back
			if (forms.gates[i]) {
				game::StoreF(static_cast<std::uint8_t*>(forms.gates[i]) + game::kGlobal_Value, d.gate[i]);
			}
		}
		const bool           opened = d.openBody && state.OpenBody(forms);
		const std::uintptr_t result = original(manager, request);
		e.back = opened ? state.CloseBody(forms) : 0;
		events_.Push(e);
		return result;
	}

	// ------------------------------------------------------------------ in the DLL
	namespace
	{
		Blocks g_blocks{ g_dataEpoch };

		std::uintptr_t RowAt(std::uintptr_t base, PresenceRow row) { return base + kPresenceRows[row].At(); }
	}

	const char* SlotsAt(std::uintptr_t base)
	{
		const struct
		{
			std::size_t slot;
			PresenceRow row;
			const char* why;
		} slots[] = {
			{ kSlot_AddChild, kFn_AddChild, "vtable slot +0x318 of a branch node is another function" },
			{ kSlot_TakeChild, kFn_TakeChild, "vtable slot +0x328 of a branch node is another function" },
			{ kSlot_ReadQuota, kFn_ReadQuota, "vtable slot +0x360 of a branch node is another function" },
		};
		for (const auto& s : slots) {
			if (At<std::uintptr_t>(reinterpret_cast<const void*>(RowAt(base, kData_NodeVtable)), s.slot) != RowAt(base, s.row)) {
				return s.why;
			}
		}
		return nullptr;
	}

	void Open(std::uintptr_t base, game::LookupFormFn lookupForm, std::uint8_t index, bool world, std::uint64_t (*ms)(), bool (*onMain)())
	{
		Engine e;
		e.base = base;
		e.lookupForm = lookupForm;
		e.read = reinterpret_cast<ReadQuotaFn>(RowAt(base, kFn_ReadQuota));
		e.release = reinterpret_cast<game::ReleaseComponentFn>(RowAt(base, kFn_ReleaseQuota));
		e.add = reinterpret_cast<AddChildFn>(RowAt(base, kFn_AddChild));
		e.take = reinterpret_cast<TakeChildFn>(RowAt(base, kFn_TakeChild));
		e.planetState = reinterpret_cast<void* const*>(RowAt(base, kData_BlockPlanetState));
		e.ms = ms;
		e.onMain = onMain;
		g_blocks.Open(e, index, world);
	}
	void           Drop() { g_blocks.Drop(); }
	void           Load(std::uint8_t index) { g_blocks.Load(index); }
	std::uintptr_t OnBlock(BlockFn original, std::uintptr_t manager, std::uintptr_t request) { return g_blocks.Run(original, manager, request); }
	void           GiveBack() { g_blocks.GiveBack(); }
	void           Log() { g_blocks.Log(); }
	void           AfterReset() { g_blocks.AfterReset(g_dataEpoch.EsmIndex()); }
	void           Rewrite() { g_blocks.Rewrite(g_dataEpoch.EsmIndex()); }
	State&         World() { return g_blocks.state; }
#ifdef LS_DEV_DENSITYTEST
	void DevTemple(bool rule, std::uint32_t keyword)
	{
		g_devRule = rule;
		g_devKeyword = keyword;
	}
#endif
}
