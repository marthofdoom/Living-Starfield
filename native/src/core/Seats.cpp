#include "Seats.h"

#include "Log.h"
#include "Patch.h"
#include "Thunks.h"

#include <cstring>

namespace ls::seats
{
	static_assert(sizeof(Planned::original) == patch::kPatchSize && kJumpSize >= patch::kAbsoluteJumpSize);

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

		// Every seat of the group; the first failure in one loud line with what was expected and what was found.
		bool VerifyGroup(const Group& group, const AddressLibrary& library, const ImageView& image, bool quiet)
		{
			bool good = true;
			char line[400];
			for (std::uint32_t i = group.first; i < group.first + group.count; ++i) {
				const bool ok = VerifySeat(kSeats[i], library, image, line, sizeof(line));
				if (!ok && good) {
					log::Line("LS !!!! seat group %s is not installed: %s", group.name, line);
				} else if (!ok || !quiet) {
					log::Line("LS %s", line);
				}
				good &= ok;
			}
			return good;
		}
	}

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

	bool WriteSeats(const char* tag, const Seat* seats, const Planned* planned, std::uint32_t count, std::uintptr_t base)
	{
		for (std::uint32_t i = 0; i < count; ++i) {
			const Planned& w = planned[i];
			if (patch::ReplaceBytes(w.at, w.original, w.replacement, patch::kPatchSize, base)) {
				continue;
			}
			log::Line("%s could not write seat %s, undoing the earlier ones", tag, seats[i].name);
			for (std::uint32_t j = i; j-- > 0;) {
				const Planned& u = planned[j];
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
			return;
		}
		for (std::uint32_t g = 0; g < kGroupCount; ++g) {
			const Group& group = kGroups[g];
			bool         good = VerifyGroup(group, library, image, false);
			for (std::uint32_t i = group.first; good && i < group.first + group.count; ++i) {
				if (const char* why = PlanSeat(kSeats[i], ThunkOf(static_cast<SeatIndex>(i)), jumps + i * kJumpSize, base, g_planned[i])) {
					log::Line("LS !!!! seat group %s is not installed: %s: %s", group.name, kSeats[i].name, why);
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
				log::Line("LS !!!! seat group %s is not installed: it needs %s", group.name, kGroups[group.needs].name);
				continue;
			}
			if (!VerifyGroup(group, library, image, true)) {
				continue;
			}
			if (!WriteSeats("LS", kSeats + group.first, g_planned + group.first, group.count, reinterpret_cast<std::uintptr_t>(image.base))) {
				log::Line("LS !!!! seat group %s is not installed: a seat could not be written (see the line above)", group.name);
				continue;
			}
			g_state[g] = State::Installed;
			installed += group.count;
		}
		return installed;
	}

	bool Installed(GroupIndex group) { return g_state[group] == State::Installed; }
}
