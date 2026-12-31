#pragma once
// What the game holds in memory for the making of landing areas, as one run of its plugin loader leaves it: the branch nodes with
// their quotas, conditions and children, the condition forms, the keywords, our own records. HostTest and LoadTest both run the
// plugin's data-load step and its seat T1 on it. The layout is that of Docs/PLAN-ALPHA.md 6, written here on its own.
#include "PresenceTables.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <map>
#include <memory>
#include <vector>

class PresenceForms
{
public:
	static constexpr std::size_t   kSize = 0x80000;
	static constexpr std::uint32_t kNodeVtable = 0x4B41200, kFormVtable = 0x4B6E3E8;
	static constexpr std::uint32_t kParent = 0x2CCF39, kHuman = 0x23408A, kPlaces = 0x0C21AD, kNoHumans = 0x1EF941, kOther = 0x300000,
	                               kGeneral = 0x05B627, kZone = 0x1984BD, kTemple = 0x20C59F, kMarker = 0x111EA6, kClear = 0x809;
	static inline PresenceForms*   now = nullptr;  // the stand-ins of the engine's functions work on these

	// `memory`: kSize bytes, kept by the caller. `exe`: where the vtables are counted from. `index`: our file's. `addon`: with the eight
	// leaves of SFBGS00D.esm.
	PresenceForms(std::uint8_t* memory, std::uintptr_t exe, std::uint8_t index, bool addon = true) : memory_(memory), exe_(exe), index_(index)
	{
		using namespace ls::presence;
		std::memset(memory_, 0, kSize);
		void* const noHumans = Make(kNoHumans, 0x04);
		void* const places = Make(kPlaces, 0x04);
		void* const other = Make(0x0CC6C3, 0x04);
		void* const closed = Make(Ours(kClosedForm), 0x82, kFormVtable);
		for (std::size_t i = 0; i < kClosedSystemCount; ++i) {
			Condition(closed, false, 860, Make(kClosedSystems[i].keyword, 0x04), 1, i + 1 < kClosedSystemCount ? 0x01 : 0x00);
		}
		for (const Branch& b : kBranches) {
			void* const node = Node(b.ours ? Ours(b.form) : b.form, 0xBD, b.vanilla);
			if (!b.ours) Condition(node, true, 858, other, 1, 0);
		}
		for (const Record& r : kSystemTests) {
			void* const form = r.node ? Node(r.form, 0xBD, 1) : Make(r.form, 0x82, kFormVtable);
			const bool  body = std::any_of(std::begin(kBodyTests), std::end(kBodyTests), [&](const Record& b) { return b.form == r.form && !b.ours; });
			Condition(form, r.node, 861, places, 4000, 0x40);
			if (body) Condition(form, r.node, 858, noHumans, 0, 0);
			Condition(form, r.node, 860, noHumans, 0, 0);
		}
		Node(kParent, 0xBD, 0);
		Hang(kParent, kHuman);
		for (std::uint32_t i = 0; i < (addon ? 90u : 82u); ++i) {  // the settlers' among them
			if (i % 3 == 0 && i / 3 < std::size(kSettlerLeaves)) Leaf(kHuman, kSettlerLeaves[i / 3]);
			Leaf(kHuman, kOther + i);
		}
		for (const SiteBranch* const b : { &kSiteBranch, &kSettlerBranch }) {
			void* const gate = Make(Ours(b->gate), 0x0A);
			Put<std::uint32_t>(gate, 0x20, 0x40);
			void* const node = Form(Ours(b->form));
			Condition(node, true, 74, gate, 1, 0);
			Condition(node, true, 861, places, 4000, 0x40);
			Condition(node, true, 837, closed, 0, 0);
			Condition(node, true, 858, noHumans, 0, 0);
			Hang(kParent, Ours(b->form));
			for (std::uint32_t i = 0; i < b->leaves; ++i) Leaf(Ours(b->form), Ours(b->firstLeaf + i));
		}
		// The game's branch for ordinary sites, and our form of the ground clear of temples.
		void* const zone = Make(kZone, 0x04);
		void* const clear = Make(Ours(kClear), 0x82, kFormVtable);
		Condition(Node(kGeneral, 0xBD, 0), true, 861, zone, 4000, 0x40);
		Condition(clear, false, 861, zone, 4000, 0x40);
		Condition(clear, false, 861, Make(kTemple, 0x04), 1500, 0x40);
		Condition(clear, false, 861, Make(kMarker, 0x04), 400, 0x40);
		now = this;
	}

	std::uint32_t Ours(std::uint32_t local) const { return std::uint32_t{ index_ } << 24 | local; }
	void*         Form(std::uint32_t id) const
	{
		const auto at = forms_.find(id);
		return at != forms_.end() ? at->second : nullptr;
	}
	void Remove(std::uint32_t id) { forms_.erase(id); }  // the lookup does not know it any more

	template <class T>
	static T Get(const void* at, std::size_t offset)
	{
		T value;
		std::memcpy(&value, static_cast<const std::uint8_t*>(at) + offset, sizeof(value));
		return value;
	}
	template <class T>
	static void Put(void* at, std::size_t offset, T value)
	{
		std::memcpy(static_cast<std::uint8_t*>(at) + offset, &value, sizeof(value));
	}

	std::uint32_t& Quota(std::size_t branch)
	{
		const ls::presence::Branch& b = ls::presence::kBranches[branch];
		return *reinterpret_cast<std::uint32_t*>(Get<std::uint8_t*>(Form(b.ours ? Ours(b.form) : b.form), kComponent) + 0x54);
	}
	std::vector<std::uint32_t> Quotas()
	{
		std::vector<std::uint32_t> all;
		for (std::size_t i = 0; i < ls::presence::kBranchCount; ++i) all.push_back(Quota(i));
		return all;
	}
	float& Gate(bool settlers) { return *reinterpret_cast<float*>(static_cast<std::uint8_t*>(Form(Ours(settlers ? 0x808 : 0x806))) + 0x48); }
	std::vector<void*> Children(std::uint32_t id) const
	{
		void* const* const list = Get<void**>(Form(id), 0x78);
		return { list, list + Get<std::uint32_t>(Form(id), 0x70) };
	}
	// Its conditions: function, comparison and flags, in order.
	std::uint8_t* ItemOf(std::uint32_t id, std::uint16_t function) const
	{
		const bool node = Get<std::uintptr_t>(Form(id), 0) == exe_ + kNodeVtable;
		for (auto* item = Get<std::uint8_t*>(Form(id), node ? 0x68 : 0x40); item; item = Get<std::uint8_t*>(item, 8)) {
			if (Get<std::uint16_t>(item, 0x20) == function) return item;
		}
		return nullptr;
	}
	int SystemTests(std::uint16_t function) const  // how many of the nine records have it
	{
		int n = 0;
		for (const auto& r : ls::presence::kSystemTests) n += ItemOf(r.form, function) != nullptr;
		return n;
	}
	bool GeneralIs(std::uint16_t function, std::uint32_t param, float value) const  // the one condition of the game's branch
	{
		const auto* const item = ItemOf(kGeneral, function);
		return item && Get<void*>(item, 0x28) == Form(param) && Get<float>(item, 0x10) == value && Get<std::uint8_t>(item, 0x38) == 0x40 && !Get<void*>(item, 8);
	}
	bool General() const { return GeneralIs(861, kZone, 4000); }                // as the game has it
	bool GeneralAsksUs() const { return GeneralIs(837, Ours(kClear), 0.5f); }  // as the plugin leaves it
	bool BodyTests(std::uint8_t compare) const
	{
		bool all = true;
		for (const auto& r : ls::presence::kBodyTests) {
			const auto* const item = ItemOf(r.ours ? Ours(r.form) : r.form, 858);
			all &= item && Get<std::uint8_t>(item, 0x38) == compare;
		}
		return all;
	}
	void Unhang(std::uint32_t parent, std::uint32_t child) { TakeOut(Form(parent), Form(child)); }

	// The forms go: nobody may touch this memory from here on.
	void Free() { std::memset(memory_, 0xDD, kSize); }
	bool Gone() const
	{
		return std::all_of(memory_, memory_ + kSize, [](std::uint8_t b) { return b == 0xDD; });
	}
	bool Has(const void* at) const { return at >= memory_ && at < memory_ + kSize; }

	// ---------------------------------------------------------------- the engine's functions
	static void* Read(void* node, void** pair)
	{
		++now->reads;
		if (now->onRead) now->onRead();
		if (!now->Has(node)) {
			++now->wrong;
			pair[0] = pair[1] = nullptr;
			return pair;
		}
		pair[0] = node == now->without ? nullptr : Get<void*>(node, kComponent);
		pair[1] = Get<void*>(node, kComponent);
		return pair;
	}
	static void Release(void** owner) { ++(owner && now->Has(*owner) ? now->releases : now->wrong); }
	static void Add(void* branch, void* child, std::int32_t at)
	{
		++now->adds;
		now->wrong += at != -1 || !now->Has(branch) || !now->Has(child);
		if (!now->deaf) now->HangUnder(branch, child);
	}
	static bool Take(void* branch, void* child, void* none)
	{
		++now->takes;
		now->wrong += none != nullptr || !now->Has(branch) || !now->Has(child);
		return now->deaf ? now->lies : now->TakeOut(branch, child);
	}

	int   reads = 0, releases = 0, adds = 0, takes = 0, wrong = 0;
	void* without = nullptr;             // a node that has no component
	bool  deaf = false, lies = false;    // Add and Take do nothing; Take says all the same that it did
	void (*onRead)() = nullptr;

private:
	static constexpr std::size_t kComponent = 0xA0;  // of a stand-in node: where the engine keeps it is not known here

	std::uint8_t* Room(std::size_t size)
	{
		std::uint8_t* const at = memory_ + used_;
		used_ += (size + 15) & ~std::size_t{ 15 };
		return used_ <= kSize ? at : nullptr;
	}
	void* Make(std::uint32_t id, std::uint8_t type, std::uint32_t vtable = 0x1000)
	{
		void*& form = forms_[id];
		if (!form) {
			form = Room(0xB0);
			Put<std::uintptr_t>(form, 0, exe_ + vtable);
			Put<std::uint32_t>(form, 0x28, id);
			Put<std::uint8_t>(form, 0x2E, type);
		}
		return form;
	}
	void* Node(std::uint32_t id, std::uint8_t type, std::uint32_t quota)
	{
		void* const node = Make(id, type, kNodeVtable);
		std::uint8_t* const component = Room(0x60);
		Put<std::uint32_t>(component, 0x54, quota);
		Put<void*>(node, kComponent, component);
		Put<void*>(node, 0x78, type == 0xBD ? Room(140 * sizeof(void*)) : nullptr);
		Put<std::uint32_t>(node, 0x90, 2);
		return node;
	}
	void Hang(std::uint32_t parent, std::uint32_t child) { HangUnder(Form(parent), Form(child)); }
	void Leaf(std::uint32_t parent, std::uint32_t id)
	{
		Node(id, 0xBE, 0);
		Hang(parent, id);
	}
	static void HangUnder(void* parent, void* child)
	{
		const auto count = Get<std::uint32_t>(parent, 0x70);
		Get<void**>(parent, 0x78)[count] = child;
		Put<std::uint32_t>(parent, 0x70, count + 1);
		Put<void*>(child, 0x48, parent);
	}
	static bool TakeOut(void* parent, void* child)
	{
		void** const list = Get<void**>(parent, 0x78);
		const auto   count = Get<std::uint32_t>(parent, 0x70);
		void** const at = std::find(list, list + count, child);
		if (at == list + count) return false;
		std::copy(at + 1, list + count, at);
		Put<std::uint32_t>(parent, 0x70, count - 1);
		Put<void*>(child, 0x48, nullptr);
		return true;
	}
	void Condition(void* form, bool node, std::uint16_t function, const void* param, float value, std::uint8_t compare)
	{
		std::uint8_t* item = Room(0x40);
		Put<const void*>(item, 0, nullptr);
		Put<std::uint16_t>(item, 0x20, function);
		Put<const void*>(item, 0x28, param);
		Put<float>(item, 0x10, value);
		Put<std::uint8_t>(item, 0x38, compare);
		std::uint8_t* from = static_cast<std::uint8_t*>(form) + (node ? 0x68 : 0x40);
		while (Get<std::uint8_t*>(from, 0)) from = Get<std::uint8_t*>(from, 0) + 8;
		Put<void*>(from, 0, item);
	}

	std::uint8_t*                  memory_;
	std::uintptr_t                 exe_;
	std::uint8_t                   index_;
	std::size_t                    used_ = 0;
	std::map<std::uint32_t, void*> forms_;
};
