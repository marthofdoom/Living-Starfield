#pragma once
#include <cstdint>

// The player message (Docs/PLAN-STARTER.md 10.3): the game's own HUD text, sent as the Papyrus native Debug.Notification
// (0x2003A60) sends it. No OS call. The log line of a fault is written where the fault is found, message or not.
namespace ls::notice
{
	enum Fault : std::uint32_t
	{
		kFault_GroupReset = 0,  // + seats::GroupIndex, in its order
		kFault_GroupSave,
		kFault_GroupSites,
		kFault_GroupSitesQuest,
		kFault_GroupCreate,
		kFault_GroupTravel,
		kFault_GroupLand,
		kFault_GroupPresence,
		kFault_NoSeats,
		kLastingFaults,        // the ones above stay for the session: said again after every load
		kFault_FileMissing = kLastingFaults,
		kFault_WriteFailed,
		kFault_NewerFile,
		kFault_LedgerGrown,
		kFault_TripRules,
		kFault_TripHalfway,     // told whenever it is raised, not once for each load
		kFault_TripHoldsSaves,  // the same, while we hold the game's saves back
		kFaultCount
	};
	const char* Text(Fault fault);  // ASCII, at most 120 characters

	// Any thread; one atomic operation.
	void Raise(Fault fault);

	// The engine's side, from the rows of the check group "notice" (GroupRows.h).
	struct Event  // 0x2003AB3 to 0x2003ADD
	{
		void*         text = nullptr;    // slot of a pooled string
		void*         second = nullptr;  // another slot, empty
		std::uint16_t kind = 1;
		std::uint8_t  pad[6] = {};
	};
	static_assert(sizeof(Event) == 0x18);
	struct Carrier  // 0x2003AE9 to 0x2003AFF
	{
		const void* vtable = nullptr;
		Event*      event = nullptr;
		void*       source = nullptr;
	};
	static_assert(sizeof(Carrier) == 0x18);
	struct Route
	{
		void* (*makeString)(void** slot, const char* text, bool keepCase) = nullptr;  // 0x28CBA80
		void* (*source)() = nullptr;                                                   // 0x14915A0
		void (*send)(void* source, Carrier* carrier) = nullptr;                        // 0x22C9300
		void (*release)(void** slot) = nullptr;                                        // 0x28CAEA0
		const void*  vtable = nullptr;                                                 // 0x4C7E350
		void* const* player = nullptr;                                                 // [0x5F43230]
	};

	// SFSEPlugin_Load: nothing raised, no route.
	void Reset();
	// Data load, before the first Frame. Never called when the group's check failed: then there is no message.
	void SetRoute(const Route& route);
	bool CanTell();  // there is a route
	// The frame job, no load open: sends what is raised once the player object is there, each fault at most once per load
	// stamp, but for the two of a trip that failed halfway: who raises those says how often.
	void Frame(std::uint32_t loadStamp);

#ifdef LS_DEV_DENSITYTEST
	bool DevSend(const char* text);  // the frame job, no load open: any text, at once. False: no route or no player object
#endif
}
