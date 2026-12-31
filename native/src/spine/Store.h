#pragma once
#include "CoSave.h"
#include "Systems.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// The records of the world state against the tables of this session (Docs/PLAN-STARTER.md 7.1, 7.3). Every body and system of
// the tables always has a state: its record, or the start values until something is written to it. A record whose plugin is
// not loaded is kept as it is and written back. No OS call, no engine call.
//
// Everything here runs under the state lock, on the frame job. A pointer or an index is good until the next record is made.
namespace ls::spine
{
	class Store
	{
	public:
		// The state or the tables were made anew.
		void Bind(const Tables& tables, save::State& state);
		void Unbind() { state_ = nullptr; }
		bool Bound() const { return state_ != nullptr; }

		const Tables& World() const { return *tables_; }
		save::State&  State() const { return *state_; }

		// `level` is the one that counts: the start level as long as nothing has moved it.
		BodyRecord   Body(std::size_t body) const;
		SystemRecord System(std::size_t system) const;
		// For writing: makes the record. Null: PLUG has no room for one more plugin name.
		BodyRecord*   WriteBody(std::size_t body);
		SystemRecord* WriteSystem(std::size_t system);

		std::uint8_t LevelAtStart(std::size_t body) const { return StartLevel(tables_->systems[tables_->bodies[body].system]); }

		// Whether human sites may be placed on the body (item 7 asks this, and only for the placement of sites).
		bool HumanSitesOpen(std::size_t body) const;
		// Which body of the tables a form on disk is; kNone.
		std::size_t BodyOf(const FormRef& ref);

	private:
		struct Slot  // a body or system by its form on disk
		{
			std::uint64_t key = 0;  // plugin index in PLUG << 32 | local id
			std::size_t   row = 0;
		};
		static std::uint64_t KeyOf(const FormRef& ref) { return std::uint64_t{ ref.plugin } << 32 | ref.local; }
		static std::size_t   Find(const std::vector<Slot>& slots, const FormRef& ref);
		template <class Row>
		std::vector<Slot> Slots(const std::vector<Row>& rows) const;
		void              MakeSlots();
		bool              Ref(const FormKey& key, FormRef& ref) const;
		BodyRecord        StartBody(std::size_t body) const;
		void              SetUnmoved(BodyRecord& record, std::size_t body) const;

		const Tables*            tables_ = nullptr;
		save::State*             state_ = nullptr;
		std::size_t              plugins_ = 0;        // the size of PLUG when the slots were made
		std::vector<Slot>        bodies_, systems_;   // by key; only plugins that PLUG named then
		std::vector<std::size_t> bodyAt_, systemAt_;  // per row of the tables its record, or kNone
	};
}
