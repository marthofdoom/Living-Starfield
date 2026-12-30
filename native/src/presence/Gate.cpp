#include "Gate.h"

#include "Game.h"

namespace ls::presence
{
	namespace
	{
		using game::At;

		template <class T>
		void Store(void* at, T value)
		{
			*static_cast<volatile T*>(at) = value;
		}
	}

	const Stores kStores = {
		[](void* at, const void* value) { Store<const void*>(at, value); },
		[](void* at, std::uint16_t value) { Store(at, value); },
		[](void* at, std::uint8_t value) { Store(at, value); },
	};

	const char* FaultText(Fault fault)
	{
		switch (fault) {
		case Fault::None: return "ok";
		case Fault::NoForm: return "form not found";
		case Fault::Vtable: return "vtable differs";
		case Fault::TooLong: return "more than 64 conditions";
		case Fault::NoItem: return "no such condition";
		case Fault::ParamIsId: return "param is an id";
		case Fault::Shape: return "the condition has another value, comparison or flag";
		case Fault::Count: return "another number of conditions";
		case Fault::Forced: return "a forced result";
		}
		return "?";
	}

	Item ReadItem(const std::uint8_t* item)
	{
		return { At<std::uint16_t>(item, kItem_Function), At<const void*>(item, kItem_Param), At<float>(item, kItem_Value), At<std::uint8_t>(item, kItem_Compare) };
	}

	Fault Items(const void* form, bool node, std::uintptr_t base, std::uint8_t* (&items)[kMostItems], std::size_t& count)
	{
		count = 0;
		if (!form) {
			return Fault::NoForm;
		}
		if (At<std::uintptr_t>(form, 0) != base + (node ? kNodeVtableRva : kFormVtableRva)) {
			return Fault::Vtable;
		}
		for (auto* item = At<std::uint8_t*>(form, node ? kNode_Conditions : kForm_Conditions); item; item = At<std::uint8_t*>(item, kItem_Next)) {
			if (count == kMostItems) {
				return Fault::TooLong;
			}
			items[count++] = item;
		}
		return Fault::None;
	}

	Fault ListIs(const void* form, bool node, std::uintptr_t base, const Item* want, std::size_t count)
	{
		std::uint8_t* items[kMostItems];
		std::size_t   n = 0;
		if (const Fault fault = Items(form, node, base, items, n); fault != Fault::None) {
			return fault;
		}
		if (n != count) {
			return Fault::Count;
		}
		for (std::size_t i = 0; i < n; ++i) {
			const Item got = ReadItem(items[i]);
			if (got.function != want[i].function || got.param != want[i].param) {
				return Fault::NoItem;
			}
			if (got.value != want[i].value || got.compare != want[i].compare) {
				return Fault::Shape;
			}
		}
		return Fault::None;
	}

	Fault CheckClosedForm(const void* form, std::uintptr_t base, const void* const (&keywords)[kClosedSystemCount])
	{
		Item want[kClosedSystemCount];
		for (std::size_t i = 0; i < kClosedSystemCount; ++i) {
			if (!keywords[i]) {
				return Fault::NoForm;
			}
			want[i] = { kFn_SystemKeyword, keywords[i], 1.0f, WithComparison(i + 1 < kClosedSystemCount ? kFlag_Or : 0, kIs_Equal) };
		}
		const Fault fault = ListIs(form, false, base, want, kClosedSystemCount);
		return fault == Fault::None && At<std::uint32_t>(form, kForm_Forced) != 0 ? Fault::Forced : fault;
	}

	Fault EditSystemTest(const void* form, bool node, std::uintptr_t base, const void* noHumans, const void* closed, bool& done, const Stores& stores)
	{
		done = false;
		if (!noHumans || !closed) {
			return Fault::NoForm;
		}
		std::uint8_t* items[kMostItems];
		std::size_t   count = 0;
		if (const Fault fault = Items(form, node, base, items, count); fault != Fault::None) {
			return fault;
		}
		const std::uint32_t id = At<std::uint32_t>(noHumans, game::kForm_Id);
		std::uint8_t*       found = nullptr;
		for (std::size_t i = 0; i < count; ++i) {
			const Item item = ReadItem(items[i]);
			if (item.function == kFn_SystemKeyword && reinterpret_cast<std::uintptr_t>(item.param) == id) {
				return Fault::ParamIsId;
			}
			const bool ours = item.function == kFn_ConditionForm && item.param == closed;
			if (!ours && !(item.function == kFn_SystemKeyword && item.param == noHumans)) {
				continue;
			}
			if (found || item.value != 0 || item.compare != 0) {
				done = false;
				return Fault::Shape;
			}
			found = items[i];
			done = ours;
		}
		if (!found) {
			return Fault::NoItem;
		}
		if (!done) {
			stores.pointer(found + kItem_Param, closed);  // first: in between it is a keyword test for a form no system has
			stores.word(found + kItem_Function, kFn_ConditionForm);
		}
		return Fault::None;
	}

	std::uint8_t* FindBodyTest(const void* form, bool node, std::uintptr_t base, const void* noHumans, Fault& fault)
	{
		std::uint8_t* items[kMostItems];
		std::size_t   count = 0;
		fault = Items(form, node, base, items, count);
		std::uint8_t* found = nullptr;
		for (std::size_t i = 0; fault == Fault::None && i < count; ++i) {
			const Item item = ReadItem(items[i]);
			if (item.function != kFn_BodyKeyword || item.param != noHumans) {
				continue;
			}
			if (found || item.value != 0 || (item.compare != WithComparison(0, kIs_Equal) && item.compare != WithComparison(0, kIs_AtLeast))) {
				fault = Fault::Shape;
			}
			found = items[i];
		}
		if (fault == Fault::None && !found) {
			fault = Fault::NoItem;
		}
		return fault == Fault::None ? found : nullptr;
	}
}
