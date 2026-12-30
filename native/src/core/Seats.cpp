#include "Seats.h"

#include "Log.h"
#include "Notice.h"
#include "Patch.h"
#include "Thunks.h"

#include <cstring>
#include <string>

namespace ls::seats
{
	static_assert(sizeof(Planned::original) == patch::kPatchSize && kJumpSize >= patch::kAbsoluteJumpSize);

	const char* WithoutRefused(const char* line) { return std::strncmp(line, kRefused, sizeof(kRefused) - 1) == 0 ? line + sizeof(kRefused) - 1 : line; }

	namespace
	{
		enum class State : std::uint8_t
		{
			Off,  // a check or a step failed: nothing of this group is ever written
			Ready,
			Installed,
		};
		State   g_state[kGroupCount];
		Planned g_planned[kSeatCount];

		void NotInstalled(std::uint32_t group, const char* why)
		{
			log::Line("LS !!!! seat group %s: not installed: %s", kGroups[group].name, WithoutRefused(why));
			// S-land: the log only. No player can ask for a trip before the map screen is there; its stage takes this test away.
			if (group != kGroup_Land) {
				notice::Raise(static_cast<notice::Fault>(notice::kFault_GroupReset + group));
			}
		}

		// Every seat and row of the group; the first failure in one loud line with what was expected and what was found.
		bool VerifyGroup(std::uint32_t index, const AddressLibrary& library, const ImageView& image, bool quiet)
		{
			const Group& group = kGroups[index];
			bool         good = true;
			const auto   each = [&](bool ok, const char* line) {
				if (!ok && good) {
					NotInstalled(index, line);
				} else if (!ok) {
					log::Line("LS !!!! seat group %s: %s", group.name, WithoutRefused(line));
				} else if (!quiet) {
					log::Line("LS %s", line);
				}
				good &= ok;
			};
			const RowSet seats{ kSeats + group.first, group.count, nullptr, 0 };
			VerifySet(seats, library, image, each);
			if (group.rows) {
				VerifySet(*group.rows, library, image, each);
			}
			return good;
		}
	}
	static_assert(static_cast<std::uint32_t>(notice::kFault_NoSeats) - notice::kFault_GroupReset == kGroupCount);

	std::uint8_t* AllocateJumps(const SFSETrampolineInterface* trampoline, PluginHandle handle, std::uint32_t count)
	{
		const std::size_t size = kJumpSize * count + 15;
		void* const       pool = trampoline ? trampoline->AllocateFromBranchPool(handle, size) : nullptr;
		if (!pool || !patch::IsWritableCode(pool, size)) {
			return nullptr;
		}
		return reinterpret_cast<std::uint8_t*>((reinterpret_cast<std::uintptr_t>(pool) + 15) & ~std::uintptr_t{ 15 });
	}

	const char* PlanSeat(const Seat& seat, void* thunk, std::uint8_t* jump, std::uintptr_t base, Planned& planned)
	{
		if (!thunk) {
			return "it has no thunk";
		}
		if (seat.kind != Kind::CallSite || seat.byteCount != patch::kPatchSize || patch::TouchesForbiddenSlot(seat.At(), patch::kPatchSize)) {
			return "it is not a call site this plugin may write";
		}
		planned.at = reinterpret_cast<std::uint8_t*>(base + seat.At());
		std::memcpy(planned.original, seat.bytes, patch::kPatchSize);
		patch::WriteAbsoluteJump(jump, reinterpret_cast<std::uint64_t>(thunk));
		if (!patch::BuildRelative(planned.replacement, 0xE8, reinterpret_cast<std::uint64_t>(planned.at), reinterpret_cast<std::uint64_t>(jump))) {
			return "SFSE's branch pool is too far from the game code";
		}
		return nullptr;
	}

	bool WriteSeats(const char* tag, const char* failTag, const Seat* seats, const Planned* planned, std::uint32_t count, std::uintptr_t base)
	{
		for (std::uint32_t i = 0; i < count; ++i) {
			if (patch::ReplaceBytes(planned[i].at, planned[i].original, planned[i].replacement, patch::kPatchSize, base)) {
				continue;
			}
			log::Line("%s could not write seat %s, undoing the earlier ones", failTag, seats[i].name);
			for (std::uint32_t j = i + 1; j-- > 0;) {
				const Planned& u = planned[j];
				// Seat i itself: ReplaceBytes also fails when it has stored and then finds other bytes than it wrote.
				if (j == i && std::memcmp(u.at, u.replacement, patch::kPatchSize) != 0) {
					continue;
				}
				if (!patch::ReplaceBytes(u.at, u.replacement, u.original, patch::kPatchSize, base)) {
					log::Line("%s !!!! could not undo seat %s: quit and restart the game", tag, seats[j].name);
				}
			}
			return false;
		}
		for (std::uint32_t i = 0; i < count; ++i) {
			log::Line("%s installed %s at 0x%X", tag, seats[i].name, seats[i].At());
		}
		return true;
	}

	void Plan(const AddressLibrary& library, const ImageView& image, const SFSETrampolineInterface* trampoline, PluginHandle handle)
	{
		for (State& state : g_state) {
			state = State::Off;
		}
		const auto base = reinterpret_cast<std::uintptr_t>(image.base);
		ResetThunks(base);
		std::uint8_t* const jumps = AllocateJumps(trampoline, handle, kSeatCount);
		if (!jumps) {
			log::Line("LS !!!! no seat group is installed: SFSE's branch pool is full or not writable");
			notice::Raise(notice::kFault_NoSeats);
			return;
		}
		for (std::uint32_t g = 0; g < kGroupCount; ++g) {
			const Group& group = kGroups[g];
			bool         good = VerifyGroup(g, library, image, false);
			for (std::uint32_t i = group.first; good && i < group.first + group.count; ++i) {
				if (const char* why = PlanSeat(kSeats[i], ThunkOf(static_cast<SeatIndex>(i)), jumps + i * kJumpSize, base, g_planned[i])) {
					NotInstalled(g, (std::string(kSeats[i].name) + ": " + why).c_str());
					good = false;
				}
			}
			g_state[g] = good ? State::Ready : State::Off;
		}
	}

	std::uint32_t Install(const AddressLibrary& library, const ImageView& image)
	{
		std::uint32_t installed = 0;
		for (std::uint32_t g = 0; g < kGroupCount; ++g) {
			const Group& group = kGroups[g];
			if (g_state[g] != State::Ready) {
				continue;
			}
			g_state[g] = State::Off;
			if (group.needs != g && g_state[group.needs] != State::Installed) {
				NotInstalled(g, (std::string("it needs ") + kGroups[group.needs].name).c_str());
				continue;
			}
			if (!VerifyGroup(g, library, image, true)) {
				continue;
			}
			// Off from ResetThunks until the last seat is written and read back: a thunk of a half-written group, or of one
			// that could not be undone, only calls its original.
			const std::string failTag = std::string("LS !!!! seat group ") + group.name + ":";
			if (!WriteSeats("LS", failTag.c_str(), kSeats + group.first, g_planned + group.first, group.count, reinterpret_cast<std::uintptr_t>(image.base))) {
				NotInstalled(g, "a seat could not be written (see the line above)");
				continue;
			}
			SetLive(static_cast<GroupIndex>(g), true);
			g_state[g] = State::Installed;
			installed += group.count;
		}
		return installed;
	}

	void Refuse(GroupIndex group, const char* why)
	{
		if (g_state[group] == State::Ready) {
			g_state[group] = State::Off;
			NotInstalled(group, why);
		}
	}

	bool Installed(GroupIndex group) { return g_state[group] == State::Installed; }
}
