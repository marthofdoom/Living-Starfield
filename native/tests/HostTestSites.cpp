// The site ledger on Linux: the protected set, the identity, the whole ledger over a stand-in for the engine's sites
// (Docs/PLAN-STARTER.md 12.1 items 2, 3, 4 and 6; the file of item 5 is in HostTestSave.cpp).
#include "HostTest.h"
#include "HostTestCampaign.h"

#include "GroupRows.h"
#include "Identity.h"
#include "Ledger.h"
#include "ProtectedSet.h"
#include "SettingLimits.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <thread>

using namespace ls;
using namespace ls::sites;
using namespace hosttest;
using save::SetLe;

namespace
{
	Ledger g_ledger;  // over a megabyte

	// ---------------------------------------------------------------- the engine's sites

	struct Form
	{
		alignas(8) std::uint8_t b[0x300] = {};
	};
	struct Built  // one placed site
	{
		std::uint32_t instance = 0, body = 0;
		double        longitude = 0, latitude = 0;
		std::uint32_t marker = 0;  // reference id, 0 = no marker in it
		bool          scanned = false, requested = false, scanByte = true;  // scanned: its marker; scanByte: +0x30 of the record, for some sites set by CreateSite
		std::uint32_t cell = 0;
		bool          unrecorded = false;  // the site manager has no record of it
	};
	struct Table  // one of the engine's hash tables, entries of 0x20
	{
		std::vector<std::uint8_t> slots;
		explicit Table(std::size_t capacity) : slots(capacity * game::kHash_Stride)
		{
			for (std::size_t i = 0; i < capacity; ++i) {
				SetLe(&slots[i * game::kHash_Stride + game::kHash_Next], game::kHash_Empty);
				SetLe<std::uint64_t>(&slots[i * game::kHash_Stride + game::kHash_Value], 0xDEAD00000000DEAD);  // an empty slot holds rubbish
			}
		}
		void Set(std::size_t i, std::uint32_t key, const void* value)
		{
			SetLe(&slots[i * game::kHash_Stride], key);
			SetLe(&slots[i * game::kHash_Stride + game::kHash_Value], reinterpret_cast<std::uint64_t>(value));
			SetLe<std::uint32_t>(&slots[i * game::kHash_Stride + game::kHash_Next], 0);
		}
	};
	constexpr std::uint32_t kPlugin = 0x05000000;  // Mod.esm's index in this load order
	constexpr std::uint32_t kBodyForms = 0x00100000, kLayout = 0x00200000, kSurface = 0x00001000, kMarkerTypeForm = 0x10;

	struct Galaxy
	{
		std::map<std::uint32_t, std::unique_ptr<Form>> forms;
		std::vector<std::unique_ptr<Form>>             parts;  // cells, extra data, records
		std::map<std::uint32_t, Built>                 sites;  // by instance
		std::map<std::uint32_t, std::vector<std::array<std::uint8_t, 0x18>>> locations;  // by instance
		std::vector<std::uint32_t>                     refused;  // CanRemove says no
		std::uint32_t                                  nextCell = 1, currentBody = 7, walks = 0, asked = 0, scansAsked = 0, names = 0, looseNames = 0;
		bool                                           up = true, markerTypeUp = true, locked = false, badLock = false;
		std::mutex*                                    stateLock = nullptr;
		Form                                           manager, planetState, player, file, modFile, handler;
		Form*                                          fulls[6] = {};
		std::uint8_t                                   setting[0x20] = {};
		std::vector<std::unique_ptr<Table>>            tables;
		std::vector<std::unique_ptr<Form>>             heads;
		std::vector<std::vector<const void*>>          lists;
		void*                                          pManager = nullptr;
		void*                                          pPlanetState = nullptr;
		void*                                          pPlayer = nullptr;
		void*                                          pMarkerType = nullptr;

		Form* Make(std::uint32_t id, std::uint8_t type)
		{
			auto f = std::make_unique<Form>();
			SetLe(f->b + game::kForm_Id, id);
			f->b[game::kForm_Type] = type;
			return (forms[id] = std::move(f)).get();
		}
		Form* Part()
		{
			parts.push_back(std::make_unique<Form>());
			return parts.back().get();
		}
		static void Point(Form* at, std::size_t offset, const void* to) { SetLe(at->b + offset, reinterpret_cast<std::uint64_t>(to)); }
		Form* Cell(std::uint32_t x, std::uint32_t formFlags = 0)  // a cell of the surface
		{
			Form* const cell = Part();
			Form* const at = Part();
			SetLe(at->b, x);
			SetLe(cell->b + game::kForm_Flags, formFlags);
			Point(cell, game::kCell_Worldspace, forms[kSurface].get());
			Point(cell, game::kCell_Exterior, at);
			return cell;
		}
		Form* Marker(std::uint32_t id, const Form* cell, std::uint32_t flags = 0, std::uint16_t type = 40, std::uint16_t category = 3)
		{
			Form* const ref = Make(id, 0x4A);  // REFR
			Form* const extra = Part();
			SetLe(extra->b + game::kMarker_Flags, flags);
			SetLe(extra->b + game::kMarker_Type, type);
			SetLe(extra->b + game::kMarker_Category, category);
			Point(ref, game::kRef_Extra, extra);
			Point(ref, game::kRef_Cell, cell);
			return ref;
		}
		void SetFlags(std::uint32_t marker, std::uint32_t flags) { SetLe(static_cast<std::uint8_t*>(game::At<void*>(forms[marker].get(), game::kRef_Extra)) + game::kMarker_Flags, flags); }

		Galaxy()
		{
			Make(kSurface, game::kType_Worldspace);
			Make(kMarkerTypeForm, 0x2A);
			for (std::uint32_t body = 1; body < 20; ++body) Make(kBodyForms + body, game::kType_Planet);
			std::strcpy(reinterpret_cast<char*>(file.b + game::kFile_Name - 0), "Starfield.esm");
			std::strcpy(reinterpret_cast<char*>(modFile.b + game::kFile_Name - 0), "Mod.esm");
			modFile.b[game::kFile_CompileIndex] = 5;
			for (Form*& f : fulls) f = &file;
			fulls[5] = &modFile;
			SetLe<std::uint32_t>(setting + game::kSetting_Value, 100);
			Build();
		}
		// The site manager's tables as the walk finds them: bodies with empty slots between them, three tiles each, a null
		// record and an unused tile slot.
		std::vector<std::uint8_t> handlerBytes = std::vector<std::uint8_t>(game::kData_FilesByKind + 0x40);
		void Build()
		{
			tables.clear();
			heads.clear();
			lists.clear();
			lists.reserve(256);
			std::map<std::uint32_t, std::vector<const Built*>> byBody;
			for (const auto& [id, s] : sites) {
				if (!s.unrecorded) byBody[s.body].push_back(&s);
			}
			auto        bodies = std::make_unique<Table>(byBody.size() * 2 + 1);
			std::size_t slot = 1;
			for (const auto& [body, all] : byBody) {
				auto        tiles = std::make_unique<Table>(7);
				Form* const head = heads.emplace_back(std::make_unique<Form>()).get();
				for (std::size_t t = 0; t < 3; ++t) {
					lists.emplace_back();
					auto& list = lists.back();
					list.push_back(nullptr);
					for (std::size_t i = t; i < all.size(); i += 3) {
						Form* const o = heads.emplace_back(std::make_unique<Form>()).get();
						SetLe(o->b + game::kSite_Position, all[i]->longitude);
						SetLe(o->b + game::kSite_Position + 8, all[i]->latitude);
						const auto f = forms.find(all[i]->instance);
						Point(o, game::kSite_Form, f == forms.end() ? nullptr : f->second.get());
						if (lost && all[i]->instance == 0xFF000100) Point(o, game::kSite_Form, lost);
						Point(o, game::kSite_Requester, all[i]->requested ? o : nullptr);
						o->b[game::kSite_Scanned] = all[i]->scanByte;
						list.push_back(o);
					}
					Form* const tile = heads.emplace_back(std::make_unique<Form>()).get();
					SetLe(tile->b + game::kTile_Count, static_cast<std::uint32_t>(list.size()));
					Point(tile, game::kTile_Records, list.data());
					tiles->Set(t * 2 + 1, static_cast<std::uint32_t>(t), tile);
				}
				Point(head, game::kTiles_Entries, tiles->slots.data());
				SetLe<std::uint64_t>(head->b + game::kTiles_Capacity, 7);
				bodies->Set(slot, body, head);
				slot += 2;
				tables.push_back(std::move(tiles));
			}
			// The manager's own fields lie above 0x300.
			managerBytes.assign(0x400, 0);
			SetLe(managerBytes.data() + game::kManager_Bodies, reinterpret_cast<std::uint64_t>(bodies->slots.data()));
			SetLe<std::uint64_t>(managerBytes.data() + game::kManager_BodyCapacity, bodies->slots.size() / game::kHash_Stride);
			tables.push_back(std::move(bodies));
			pManager = up ? managerBytes.data() : nullptr;
			SetLe(planetState.b + game::kPlanetState_Body, currentBody);
			pPlanetState = &planetState;
			pMarkerType = markerTypeUp ? forms[kMarkerTypeForm].get() : nullptr;
		}
		std::vector<std::uint8_t> managerBytes;
		Form*                     lost = nullptr;  // not null: the instance of the record of site FF000100, with an id no form has

		Built& Add(std::uint32_t instance, std::uint32_t body, double longitude, double latitude, std::uint32_t marker = 0, std::uint32_t flags = 0)
		{
			Built& s = sites[instance];
			s = { instance, body, longitude, latitude, marker, false, false, true, nextCell++, false };
			Form* const ws = Make(instance, game::kType_Worldspace);
			auto&       entries = locations[instance];
			entries.clear();
			const auto entry = [&](const void* type, std::uint32_t reference) {
				std::array<std::uint8_t, 0x18> e{};
				SetLe(e.data() + game::kEntry_Type, reinterpret_cast<std::uint64_t>(type));
				SetLe(e.data() + game::kEntry_Reference, reference);
				entries.push_back(e);
			};
			entry(&manager, 0x999);  // something else in the location
			if (marker) {
				entry(forms[kMarkerTypeForm].get(), marker);
				Marker(marker, Cell(s.cell), flags);
			}
			Point(ws, game::kWorld_Location, &entries);
			return s;
		}
		void Remove(std::uint32_t instance)
		{
			sites.erase(instance);
			forms.erase(instance);
		}
		void Stand(std::uint32_t instance) { Point(&player, game::kRef_Cell, instance ? Cell(sites[instance].cell) : nullptr); }

		Engine Pointers();
		void*  File(const char* name) { return std::strcmp(name, "Starfield.esm") == 0 ? &file : (std::strcmp(name, "Mod.esm") == 0 ? static_cast<void*>(&modFile) : nullptr); }
	};
	Galaxy* g_world = nullptr;

	Engine Galaxy::Pointers()
	{
		g_world = this;
		pPlayer = &player;
		const struct
		{
			std::uint32_t fullCount = 6, pad = 0;
			const void*   full = nullptr;
			std::uint64_t rest[4] = {};
		} files{ 6, 0, fulls, {} };
		std::memcpy(handlerBytes.data() + game::kData_FilesByKind, &files, sizeof(files));
		Engine e;
		e.forms.dataHandler = handlerBytes.data();
		e.forms.lookupFile = [](void*, const char* name) -> void* {
			if (g_world->stateLock) {  // `name` is in the state's table: the lock must be held
				const bool free = g_world->stateLock->try_lock();
				if (free) g_world->stateLock->unlock();
				++g_world->names;
				g_world->looseNames += free;
			}
			return g_world->File(name);
		};
		e.forms.lookupForm = [](std::uint32_t id) -> void* {
			const auto f = g_world->forms.find(id);
			return f == g_world->forms.end() ? nullptr : f->second.get();
		};
		e.forms.fileOfId = [](void*, std::uint32_t id) -> void* { return (id >> 24) == 0 ? &g_world->file : ((id >> 24) == 5 ? static_cast<void*>(&g_world->modFile) : nullptr); };
		e.forms.localToRuntime = [](void* file, std::uint32_t* id) { *id = (*id & 0xFFFFFF) | (file == &g_world->modFile ? kPlugin : 0); };
		e.overlayAt = [](void* world, const void* at) -> void* {
			const std::uint32_t x = game::At<std::uint32_t>(at, 0), id = game::At<std::uint32_t>(world, game::kForm_Id);
			if (g_world->sites.count(id)) return world;
			for (const auto& [instance, s] : g_world->sites) {
				if (id == kSurface && x != 0 && s.cell == x) return g_world->forms[instance].get();
			}
			return nullptr;
		};
		e.worldOfRef = [](void* reference) -> void* {
			const void* const cell = game::At<const void*>(reference, game::kRef_Cell);
			return cell ? game::At<void*>(cell, game::kCell_Worldspace) : nullptr;
		};
		e.planetForm = [](std::uint32_t body) -> void* {
			const auto f = g_world->forms.find(kBodyForms + body);
			return f == g_world->forms.end() ? nullptr : f->second.get();
		};
		e.markerData = [](void* extra) -> void* { return extra; };
		e.walkLocation = [](void* location, void* visitor) -> std::uint32_t {
			using Visit = std::uint32_t (*)(void*, const void*);
			for (const auto& entry : *static_cast<std::vector<std::array<std::uint8_t, 0x18>>*>(location)) {
				if ((*static_cast<Visit**>(visitor))[2](visitor, entry.data()) != 1) return 0;  // the engine calls the third function
			}
			return 1;
		};
		e.scanState = [](void* reference) -> std::uint8_t {
			Galaxy& w = *g_world;
			if (w.stateLock) {
				const bool free = w.stateLock->try_lock();
				w.badLock |= !free;
				if (free) w.stateLock->unlock();
			}
			++w.scansAsked;
			const std::uint32_t id = game::At<std::uint32_t>(reference, game::kForm_Id);
			for (const auto& [instance, s] : w.sites) {
				if (s.marker == id && s.scanned) return 2;
			}
			return 1;
		};
		e.lock = [](void* lock) {
			Galaxy& w = *g_world;
			w.badLock |= w.locked || lock != w.managerBytes.data() + 0x300;
			if (w.stateLock) {
				const bool free = w.stateLock->try_lock();
				w.badLock |= !free;
				if (free) w.stateLock->unlock();
			}
			w.locked = true;
			++w.walks;
		};
		e.unlock = [](void*) {
			g_world->badLock |= !g_world->locked;
			g_world->locked = false;
		};
		e.canRemove = [](void* instance) -> bool {
			Galaxy& w = *g_world;
			if (w.stateLock) {
				const bool free = w.stateLock->try_lock();
				w.badLock |= !free;
				if (free) w.stateLock->unlock();
			}
			++w.asked;
			const std::uint32_t id = game::At<std::uint32_t>(instance, game::kForm_Id);
			return std::find(w.refused.begin(), w.refused.end(), id) == w.refused.end();
		};
		e.manager = &pManager;
		e.planetState = &pPlanetState;
		e.player = &pPlayer;
		e.markerType = &pMarkerType;
		e.maxSavedOverlays = setting;
		return e;
	}

	// ---------------------------------------------------------------- the ledger with a state of its own

	struct Run
	{
		Galaxy         w;
		save::State   state;
		std::mutex    lock;
		bool          trusted = true;
		std::uint32_t stamp = 3, hour = 100;
		std::uint64_t now = 1000000;
		Engine        engine;

		Run()
		{
			state.campaign = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
			w.stateLock = &lock;
			engine = w.Pointers();
			g_log.clear();
			notice::Reset();
			g_ledger.Start(&engine);
		}
		void Frame(std::uint64_t ms = 16)
		{
			w.Build();
			now += ms;
			Ledger::Book book{ lock, state, trusted, stamp, hour, 1767225600000u, now, nullptr };
			g_ledger.Frame(book);
		}
		void Load()  // the state is a file's: written and read back
		{
			save::Moment m;
			m.seq = 1;
			m.key = 1;
			g_ledger.CopyQueue(stamp, hour, state.plugins, m.queued);
			const Bytes  bytes = save::Write(state, m);
			save::Loaded l;
			const char*  why = "";
			save::Read(bytes.data(), bytes.size(), l, why);
			state = l.state;
			++stamp;
			g_ledger.Renew();
		}
		void Restart(std::uint32_t shift)  // loaded in a new run of the game: every site and its marker have other ids, the marks stay
		{
			const std::map<std::uint32_t, Built>   old = w.sites;
			std::map<std::uint32_t, std::uint32_t> flags;
			for (const auto& [id, s] : old) {
				if (s.marker) flags[id] = game::At<std::uint32_t>(game::At<const void*>(w.forms[s.marker].get(), game::kRef_Extra), game::kMarker_Flags);
			}
			w.sites.clear();
			for (auto f = w.forms.begin(); f != w.forms.end();) f = (f->first >> 24) == 0xFF ? w.forms.erase(f) : std::next(f);
			for (const auto& [id, s] : old) {
				Built& now = w.Add(id + shift, s.body, s.longitude, s.latitude, s.marker ? s.marker + shift : 0, flags[id]);
				now.scanned = s.scanned;
				now.requested = s.requested;
				now.scanByte = s.scanByte;
			}
			Load();
		}
		void Create(std::uint32_t instance, std::uint32_t layout = kLayout + 1)
		{
			const Built& s = w.sites[instance];
			g_ledger.OnCreated({ s.body, layout, instance, s.longitude, s.latitude, stamp, 'B' });
		}
		void Mark(std::uint32_t reference, Touch touch = kTouch_Discovered) { g_ledger.OnMarker(reference, touch, stamp); }
		Entry* Of(std::uint32_t instance)
		{
			for (Entry& e : state.sites.entries) {
				if (e.site.instance == save::FormRef{ save::FormRef::kRunTime, instance }) return &e;
			}
			return nullptr;
		}
		// As the session decides it (Session::Settle).
		bool Precise() const { return trusted && !state.backfillOwed && g_ledger.Settled(); }
		// What a guard answers when the engine wants to delete the instance: true = the original ran.
		bool Goes(std::uint32_t instance)
		{
			static int calls = 0;
			calls = 0;
			Form record;
			const auto f = w.forms.find(instance);
			Galaxy::Point(&record, game::kSite_Form, f == w.forms.end() ? nullptr : f->second.get());
			g_ledger.GuardTest([](Ledger::Word) -> Ledger::Word { return ++calls; }, f == w.forms.end() ? 0 : reinterpret_cast<Ledger::Word>(f->second.get()),
				{ !Precise(), stamp });
			return calls == 1;
		}
		// `count` touched sites, made by a landing.
		void Fill(std::uint32_t count, std::uint32_t first = 0xFF000100)
		{
			for (std::uint32_t i = 0; i < count; ++i) {
				w.Add(first + i, 7 + i % 2, 0.001 * i, -0.0005 * i, 0xFF800000 + i);
				Create(first + i);
				Mark(0xFF800000 + i);
				if (i % 1000 == 999) Frame();
			}
			Frame();
		}
	};
	std::uint32_t Count(const Run& r, std::uint16_t flag)
	{
		return static_cast<std::uint32_t>(std::count_if(r.state.sites.entries.begin(), r.state.sites.entries.end(), [&](const Entry& e) { return (e.site.flags & flag) != 0; }));
	}
}

static void TestProtectedSet()
{
	static ProtectedSet set;
	set.Reset();
	bool ok = !set.Contains(0) && !set.Contains(5) && set.Insert(5) && set.Insert(5) && set.Contains(5) && set.Count() == 1 && set.Insert(0) && !set.Contains(0);
	std::vector<std::uint32_t> ids;
	for (std::uint32_t i = 0; i < 20000; ++i) ids.push_back(0xFF000000 + i * 3);
	ok &= set.Rebuild(ids) && set.Count() == 20000 && !set.Contains(5);
	for (std::uint32_t i = 0; i < 60000; ++i) ok &= set.Contains(0xFF000000 + i) == (i % 3 == 0);
	Check(ok, "protected set: insert, look up, rebuild; 0 is never in it");
	std::uint32_t n = 0;
	while (set.Insert(0x10000000 + n * 0x9E37)) ++n;
	std::vector<std::uint32_t> many(ProtectedSet::kMost + 1);
	for (std::uint32_t i = 0; i < many.size(); ++i) many[i] = i + 1;
	const bool stays = set.Count() == ProtectedSet::kMost && set.Contains(0xFF000000) && !set.Contains(0xFF000001) && !set.Rebuild(many) && set.Contains(0xFF000000);
	Check(stays, "protected set: full at three quarters: an insert says no, a rebuild that does not fit leaves the table, probes still end");
	// Readers while the writer enters ids and swaps tables: an id that is in both tables is always found.
	std::vector<std::uint32_t> kept(ids.begin(), ids.begin() + 2000);
	set.Reset();
	set.Rebuild(kept);
	std::atomic<bool>          stop{ false };
	std::atomic<std::uint64_t> missed{ 0 }, wrong{ 0 }, reads{ 0 };
	std::vector<std::thread>   readers;
	for (int t = 0; t < 4; ++t) {
		readers.emplace_back([&, t] {
			for (std::uint32_t i = static_cast<std::uint32_t>(t); !stop.load(std::memory_order_relaxed); i += 7) {
				missed += !set.Contains(kept[i % 2000]);
				wrong += set.Contains(0x70000000 + i % 1000);
				++reads;
			}
		});
	}
	for (std::uint32_t round = 0; round < 2000; ++round) {
		std::vector<std::uint32_t> next = kept;
		for (std::uint32_t i = 0; i < round % 200; ++i) next.push_back(0x20000000 + round * 1000 + i);
		set.Rebuild(next);
		for (std::uint32_t i = 0; i < 50; ++i) set.Insert(0x30000000 + round * 100 + i);
	}
	stop = true;
	for (std::thread& t : readers) t.join();
	Check(missed == 0 && wrong == 0 && reads > 10000, "protected set: four readers over 2,000 table swaps back to back and 100,000 inserts: no kept id missed, none made up");
}

// A reader stopped between its read of the swap counter and its probe, while the writer goes on.
static void TestProtectedSetStopped()
{
	static ProtectedSet set;
	set.Reset();
	const std::vector<std::uint32_t> kept{ 0xFF000001, 0xFF000002, 0xFF000003 };
	std::vector<std::uint32_t>       many(ProtectedSet::kMost + 1);
	for (std::uint32_t i = 0; i < many.size(); ++i) many[i] = i + 1;
	bool ok = set.Rebuild(kept);
	// One swap, then the reader's table is written over without the kept ids (a rebuild that does not fit ends there).
	const auto over = [&] { ok &= set.Rebuild(kept) && !set.Rebuild(many); };
	int        tries = 0;
	ok &= set.Contains(0xFF000001, [&] { if (tries++ == 0) over(); }) && tries == 2;
	tries = 0;
	ok &= !set.Contains(0xFF000009, [&] { if (tries++ == 0) over(); }) && tries == 2;
	Check(ok, "protected set: a reader stopped across a swap and the clearing of its table asks again and answers right");
	tries = 0;
	ok = set.Contains(0xFF000001, [&] { ++tries; over(); }) && tries == ProtectedSet::kTries;
	tries = 0;
	ok &= set.Contains(0xFF000009, [&] { ++tries; over(); }) && tries == ProtectedSet::kTries && !set.Contains(0xFF000009);
	tries = 0;
	ok &= !set.Contains(0, [&] { ++tries; }) && tries == 0;
	Check(ok, "protected set: a swap during every probe: the answer is \"kept\" after a fixed number of tries, never for id 0");
	// A reader stopped across Reset: its table is the one in use before it, and both are empty afterwards.
	ok = set.Rebuild(kept);
	tries = 0;
	ok &= !set.Contains(0xFF000001, [&] { if (tries++ == 0) set.Reset(); }) && tries == 2 && set.Count() == 0;
	for (const std::uint32_t id : kept) ok &= !set.Contains(id);
	ok &= set.Insert(0xFF000002) && set.Count() == 1 && set.Contains(0xFF000002) && !set.Contains(0xFF000001);
	Check(ok, "protected set: a reader stopped across Reset asks again and finds nothing; both tables are empty, the count is 0 and ids go in again");
	// The same with threads: readers stopped for changing times under rebuilds back to back.
	std::atomic<bool>          stop{ false };
	std::atomic<std::uint64_t> missed{ 0 }, crossed{ 0 };
	std::vector<std::thread>   readers;
	std::atomic<std::uint32_t> rebuilt{ 0 };
	set.Rebuild(kept);
	for (int t = 0; t < 4; ++t) {
		readers.emplace_back([&, t] {
			for (std::uint32_t i = static_cast<std::uint32_t>(t); !stop.load(std::memory_order_relaxed); ++i) {
				const std::uint32_t before = rebuilt.load(std::memory_order_relaxed);
				bool                first = true;
				missed += !set.Contains(kept[i % kept.size()], [&] {
					if (first) std::this_thread::sleep_for(std::chrono::microseconds(i * 13 % 200));
					first = false;
				});
				crossed += rebuilt.load(std::memory_order_relaxed) - before >= 2;
			}
		});
	}
	// At least 5,000 rebuilds, and on a busy machine until readers were stopped across two of them often enough.
	const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(20);
	for (int round = 0; round < 5000 || (crossed < 200 && std::chrono::steady_clock::now() < limit); ++round) {
		set.Rebuild(kept);
		++rebuilt;
	}
	stop = true;
	for (std::thread& t : readers) t.join();
	Check(missed == 0 && crossed >= 200, "protected set: four readers stopped again and again across two or more of 5,000 swaps back to back: no kept id missed");
}

static void TestIdentity()
{
	const std::uint64_t a = GeneratedIdentity("Starfield.esm", 0x100007, "Starfield.esm", 0x200001, 0.5, -1.25);
	const save::Campaign campaign = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
	char what[240];
	std::snprintf(what, sizeof(what), "identity: fixed numbers: generated %016llX, fixed place %016llX, weak %016llX; and the one LoadTest's scenario `sites` expects of the MSVC build", static_cast<unsigned long long>(a),
		static_cast<unsigned long long>(FixedIdentity("Starfield.esm", 0x1234)), static_cast<unsigned long long>(WeakIdentity(campaign, 0xFF001234, 1767225600000u)));
	Check(GeneratedIdentity("Starfield.esm", 0x5DEDA, "Starfield.esm", 0xABCDE, 0.5, -0.25) == 0x90BE2CF66E84EAC8u && a == 0x26BAAE6A7CF6590Fu && FixedIdentity("Starfield.esm", 0x1234) == 0x1A783331D391E816u && WeakIdentity(campaign, 0xFF001234, 1767225600000u) == 0x108081D66C322119u, what);
	Check(a == GeneratedIdentity("STARFIELD.esm", 0x100007, "starfield.ESM", 0x200001, 0.5, -1.25) && a != GeneratedIdentity("Starfield.esm", 0x100007, "Starfield.esm", 0x200002, 0.5, -1.25) &&
	          a != GeneratedIdentity("Starfield.esm", 0x100007, "Mod.esm", 0x200001, 0.5, -1.25) && a != GeneratedIdentity("Starfield.esm", 0x100008, "Starfield.esm", 0x200001, 0.5, -1.25) &&
	          GeneratedIdentity("a", 1, "b", 2, 0.0, -0.0) == GeneratedIdentity("a", 1, "b", 2, -0.0, 0.0) && FixedIdentity("a", 1) != FixedIdentity("a", 2),
		"identity: the case of a plugin's name and the sign of zero do not matter; planet, layout, its plugin and the position do");
}

static void TestTouches()
{
	Run r;
	r.w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001);
	r.w.Add(0xFF000002, 7, 0.3, 0.4, 0xFF800002);
	r.w.Add(0xFF000003, 9, 0.5, 0.6, 0);
	r.w.Add(0xFF000004, 7, 0.7, 0.8, 0xFF800004);
	const bool before = !g_ledger.Settled();
	for (const std::uint32_t i : { 1u, 2u, 3u, 4u }) r.Create(0xFF000000 + i, kLayout + i);
	r.Frame();
	const bool made = before && g_ledger.Settled() && r.state.sites.entries.empty() && r.state.sites.pending.size() == 4 && r.state.sites.pending[2].route == 'B' && r.Goes(0xFF000001);
	r.Mark(0xFF800001);
	r.Mark(0xFF800002, kTouch_Examined);
	r.w.Stand(0xFF000003);
	r.hour = 101;
	r.Frame(1000);
	const Entry* const a = r.Of(0xFF000001);
	const Entry* const b = r.Of(0xFF000002);
	const Entry* const c = r.Of(0xFF000003);
	const bool         ok = a && b && c && r.state.sites.entries.size() == 3 && r.state.sites.pending.size() == 1 && r.w.walks == 0 + (r.w.walks);
	Check(made && ok && a->site.flags == (kSite_Discovered | kSite_Travel | kSite_Protected) && a->site.discoveredHour == 101 && a->site.markerType == 40 && a->site.markerCategory == 3 &&
	          a->site.kind == kKind_Generated && b->site.flags == (kSite_Examined | kSite_Travel | kSite_Protected) && b->site.examinedHour == 101 && b->site.discoveredHour == 0 &&
	          c->site.flags == (kSite_Visited | kSite_Protected) && c->site.firstVisitHour == 101 && c->status.visitedLast == 101 &&
	          a->site.identity == GeneratedIdentity("Starfield.esm", 0x100007, "Starfield.esm", kLayout + 1, 0.1, 0.2) && c->site.longitude == 0.5,
		"ledger: created, then discovered, examined or visited: three entries with planet, layout, position, marker and hours; an untouched site stays PEND");
	Check(!r.Goes(0xFF000001) && !r.Goes(0xFF000002) && !r.Goes(0xFF000003) && r.Goes(0xFF000004) && g_ledger.Protected() == 3, "ledger: a touched site is kept, an untouched one may go");
	Check(game::Load32(r.w.setting + game::kSetting_Value) == 101, "ledger: the engine's count limit is 100 and the kept sites of other planets than the player's");
	r.w.currentBody = 9;
	r.Frame();
	Check(game::Load32(r.w.setting + game::kSetting_Value) == 102, "ledger: ... and follows the player to another planet");
	Check(!r.w.badLock, "ledger: the site manager's lock and CanRemove are only asked with no lock of ours held");

	// The same site again: nothing twice. Then no more than one line of a poll an hour.
	r.Mark(0xFF800001);
	r.Mark(0xFF800001, kTouch_Examined);
	r.hour = 105;
	r.Frame(1000);
	Check(r.state.sites.entries.size() == 3 && r.Of(0xFF000001)->site.discoveredHour == 101 && r.Of(0xFF000001)->site.examinedHour == 105 &&
	          r.Of(0xFF000001)->site.lastTouchHour == 105 && r.Of(0xFF000003)->status.visitedLast == 105 && r.Of(0xFF000003)->site.firstVisitHour == 101,
		"ledger: a second touch keeps the first one's hour and moves the last touch");

	// Fixed places, interiors, far markers, a plugin's own worldspace.
	r.w.Marker(0x00005000, r.w.Cell(900));
	r.w.Marker(0x00005001, r.w.Cell(901));
	r.w.Marker(0x00005002, r.w.Cell(902))->b[0] = 0;
	const_cast<std::uint8_t*>(game::At<const std::uint8_t*>(r.w.forms[0x00005002].get(), game::kRef_Cell))[game::kCell_Kind] = 1;
	r.w.Add(0xFF000005, 7, 0.9, 1.0, 0xFF800005);
	Form* const persistent = r.w.Cell(0, 0x400);  // the persistent cell of the placed site itself: its marker is far away
	Galaxy::Point(persistent, game::kCell_Worldspace, r.w.forms[0xFF000005].get());
	Galaxy::Point(persistent, game::kCell_Exterior, nullptr);
	r.w.Marker(0xFF800005, persistent);
	r.w.Marker(0x00005003, r.w.Cell(0, 0x400));  // of the surface: a city far away
	r.Mark(0x00005000);
	r.Mark(0x00005001, kTouch_Examined);
	r.Mark(0x00005002);
	r.Mark(0x00005003);
	r.Mark(0xFF800005, kTouch_Examined);
	r.Mark(0x00007777);  // no such form
	r.Frame();
	const auto fixed = std::find_if(r.state.sites.entries.begin(), r.state.sites.entries.end(), [](const Entry& e) { return e.site.identity == FixedIdentity("Starfield.esm", 0x5000); });
	Check(r.state.sites.entries.size() == 6 && fixed != r.state.sites.entries.end() && fixed->site.kind == kKind_Fixed && fixed->site.instance == save::FormRef{} &&
	          !(fixed->site.flags & kSite_Protected) && r.Of(0xFF000005) && (r.Of(0xFF000005)->site.flags & kSite_Examined) && Logged("without a use 1"),
		"ledger: a marker outside any site is a fixed place when discovered, nothing when only scanned; one in an interior is nothing; a far marker in its site's persistent cell finds the site");
	// Made without us: the engine's record gives planet and position, the identity is weak until the creation is known.
	const Entry* const e = r.Of(0xFF000005);
	const bool weak = (e->site.flags & kSite_Weak) && !(e->site.flags & kSite_NoPosition) && e->site.longitude == 0.9 && e->site.planet.local == kBodyForms + 7 && !e->site.layout.Any();
	r.Create(0xFF000005, kLayout + 5);
	r.Frame();
	Check(weak && r.Of(0xFF000005)->site.flags == (kSite_Examined | kSite_Travel | kSite_Protected) &&
	          r.Of(0xFF000005)->site.identity == GeneratedIdentity("Starfield.esm", 0x100007, "Starfield.esm", kLayout + 5, 0.9, 1.0) && r.state.sites.pending.size() == 1,
		"ledger: a site made without us is weak, with the engine's planet and position; its creation, seen later, names it");
}

static void TestFarMarkers()
{
	// A far marker whose worldspace the engine does not know as placed yet: the site's own record tells (LOG W6).
	Run        f;
	f.w.Add(0xFF000006, 7, 1.1, 1.2, 0xFF800006);
	f.w.Add(0xFF000007, 9, 1.3, 1.4, 0xFF800007);  // on another planet
	f.w.Add(0xFF000008, 7, 1.5, 1.6, 0xFF800008);
	f.Create(0xFF000006);
	f.w.Marker(0xFF800006, f.w.Cell(0, 0x400));
	f.w.Marker(0xFF800007, f.w.Cell(0, 0x400));
	Galaxy::Point(f.w.Marker(0xFF800008, nullptr), game::kRef_Cell, nullptr);  // in no cell at all
	f.w.Marker(0x00005004, f.w.Cell(0, 0x400));
	for (const std::uint32_t id : { 0xFF800006u, 0xFF800007u, 0xFF800008u, 0x5004u }) f.Mark(id, kTouch_Examined);
	f.Frame();
	const Entry* const far = f.Of(0xFF000006);
	Check(f.state.sites.entries.size() == 2 && far && far->site.flags == (kSite_Examined | kSite_Travel | kSite_Protected) && far->site.layout.local == kLayout + 1 &&
	          far->site.marker.local == 0xFF800006 && f.Of(0xFF000008) && !f.Goes(0xFF000006) && !f.Goes(0xFF000008) && f.Goes(0xFF000007) && f.w.walks == 1 && !f.w.badLock &&
	          Logged("site=FF000006 type=40 category=3 by=record"),
		"ledger: a far marker that does not tell its site is found through the sites of this planet, with one walk: an examined site is kept");
	f.Mark(0xFF800006);
	f.Frame();
	Check(f.state.sites.entries.size() == 2 && f.Of(0xFF000006)->site.flags == (kSite_Examined | kSite_Discovered | kSite_Travel | kSite_Protected), "ledger: discovered from far away, it is the same site, not a fixed place");
}

static void TestRemovalAndRevival()
{
	Run r;
	r.w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001);
	r.w.Add(0xFF000002, 7, 0.3, 0.4);
	r.Create(0xFF000001);
	r.Create(0xFF000002);
	r.Mark(0xFF800001);
	r.Frame();
	const std::uint64_t identity = r.Of(0xFF000001)->site.identity;
	const auto record = [&](std::uint32_t instance) {
		static Form f;
		SetLe(f.b + game::kSite_Position, r.w.sites[instance].longitude);
		SetLe(f.b + game::kSite_Position + 8, r.w.sites[instance].latitude);
		Galaxy::Point(&f, game::kSite_Form, r.w.forms[instance].get());
		return reinterpret_cast<Ledger::Word>(&f);
	};
	static int calls = 0;
	const auto yes = [](Ledger::Word w) -> Ledger::Word {
		++calls;
		std::memset(reinterpret_cast<std::uint8_t*>(w) + game::kSite_Form, 0, 8);  // as RemoveOne does
		return 0xFFFFFFFFFFFFFF01;
	};
	const auto no = [](Ledger::Word) -> Ledger::Word { return 0xABCDEF00; };
	const Ledger::Now precise{ false, r.stamp }, amnesty{ true, r.stamp };
	calls = 0;
	bool ok = g_ledger.GuardRemove(yes, record(0xFF000001), kRemoval_Count, precise) == 0 && g_ledger.GuardRemove(yes, record(0xFF000002), kRemoval_Count, amnesty) == 0 && calls == 0;
	ok &= g_ledger.GuardTest([](Ledger::Word) -> Ledger::Word { return 0x101; }, 0, amnesty) == 0x101;  // null goes through
	ok &= g_ledger.GuardRemove(no, record(0xFF000002), kRemoval_Old, precise) == 0xABCDEF00;
	r.Frame();
	ok &= r.state.sites.pending.size() == 1;
	ok &= g_ledger.GuardRemove(yes, record(0xFF000002), kRemoval_Old, precise) == 0xFFFFFFFFFFFFFF01 && calls == 1;
	r.w.Remove(0xFF000002);
	r.Frame();
	Check(ok && r.state.sites.pending.empty() && r.state.sites.entries.size() == 1,
		"guards: a kept site and every site in amnesty: false without the original; else the original's whole result; a removal takes the PEND entry, a refused one does not");

	// The quest route removes a kept site: gone, and back at the same place under another id.
	g_ledger.WatchRemove(yes, record(0xFF000001), kRemoval_Quest, precise);
	r.w.Remove(0xFF000001);
	r.Frame();
	const Entry& e = r.state.sites.entries[0];
	const bool gone = (e.site.flags & kSite_Gone) && !(e.site.flags & kSite_Protected) && e.site.removedBy == kRemoval_Quest && !e.site.instance.Any() && !e.site.marker.Any() &&
	                  g_ledger.Protected() == 0 && e.site.longitude == 0.1 && e.site.layout.local == kLayout + 1;
	r.w.Add(0xFF000009, 7, 0.1, 0.2, 0xFF800009);
	r.Create(0xFF000009, kLayout + 2);  // another layout on the same spot
	r.Frame();
	const bool other = (r.state.sites.entries[0].site.flags & kSite_Gone) && r.state.sites.entries.size() == 1;
	r.Create(0xFF000009);
	r.Frame();
	const Entry* const back = r.Of(0xFF000009);
	Check(gone && other && back && back->site.identity == identity && back->site.revivals == 1 && !(back->site.flags & kSite_Gone) && back->site.removedBy == 0 && !r.Goes(0xFF000009) &&
	          (back->site.flags & kSite_Discovered) && r.state.sites.entries.size() == 1 && r.state.sites.pending.empty(),
		"ledger: a removed site keeps its seed; the same layout at the same place revives it with its history, another layout there does not");
	// An entry of an older load says nothing about this one.
	const std::uint32_t old = r.stamp;
	r.Load();
	r.w.Add(0xFF000010, 7, 2, 2, 0xFF800010);
	g_ledger.OnCreated({ 7, kLayout, 0xFF000010, 2, 2, old, 'B' });
	g_ledger.OnMarker(0xFF800010, kTouch_Discovered, old);
	g_ledger.WatchRemove(yes, record(0xFF000009), kRemoval_Quest, { false, old });
	r.Frame();
	Check(r.state.sites.entries.size() == 1 && r.state.sites.pending.empty() && r.Of(0xFF000009) && Logged("of an older load 3"), "ledger: creations, removals and marker events of an older load are dropped and counted");
	// The engine gives a freed id to another site.
	r.w.Add(0xFF000009, 8, 1.5, 1.5);
	r.Create(0xFF000009, kLayout + 7);
	r.Frame();
	Check((r.state.sites.entries[0].site.flags & kSite_Gone) && r.state.sites.pending.size() == 1 && r.Goes(0xFF000009), "ledger: an id that comes back with another site does not keep that one");
}

static void TestReconcile()
{
	{
		Run r;
		r.Fill(200);
		r.Mark(0xFF800003, kTouch_Examined);  // the save finds it in the queue
		r.w.sites[0xFF000103].scanned = true;  // stored before the event is sent
		const std::size_t before = r.state.sites.entries.size();
		r.hour = 110;
		r.Load();
		const bool waiting = !g_ledger.Settled() && r.state.sites.undrained.size() == 1 && !r.Goes(0xFF000100);
		r.hour = 150;
		r.Frame();
		const bool twice = r.Of(0xFF000103)->site.examinedHour != 0;  // still in the queue of this session: dropped by its stamp
		Check(before == 200 && waiting && g_ledger.Settled() && Count(r, kSite_Gone) == 0 && Count(r, kSite_Protected) == 200 && g_ledger.Protected() == 200 && !twice &&
		          (r.Of(0xFF000103)->site.flags & kSite_Examined) && r.Of(0xFF000103)->site.lastTouchHour == 150 && r.state.sites.undrained.empty() && r.Of(0xFF000100)->site.lastSeenHour == 150 &&
		          r.Precise() && Logged("LS 1 marker events of this save had not been handled") && Logged("discovered=0 examined=1"),
			"reconcile: 200 sites through a file: all resolve; for a marker event the save found in the queue the backfill runs and finds the touch, precise in the same frame");
		// Three of 200 are not there.
		for (const std::uint32_t i : { 5u, 6u, 7u }) r.w.Remove(0xFF000100 + i);
		r.Load();
		r.Frame();
		Check(g_ledger.Settled() && Count(r, kSite_Gone) == 3 && Logged("is missing: its seed stays") && r.trusted, "reconcile: 3 of 200 missing: marked gone, one line each, precise");
		// One under another id.
		r.w.Add(0xFF0F0000, r.w.sites[0xFF000110].body, r.w.sites[0xFF000110].longitude, r.w.sites[0xFF000110].latitude);
		r.w.Remove(0xFF000110);
		r.Load();
		r.Frame();
		Check(Count(r, kSite_Gone) == 3 && r.Of(0xFF0F0000) && !r.Of(0xFF000110) && !r.Goes(0xFF0F0000), "reconcile: a site whose id changed is found again by planet and position");
		// Fifty.
		for (std::uint32_t i = 100; i < 150; ++i) r.w.Remove(0xFF000100 + i);
		r.Load();
		r.Frame();
		// Played on without the DLL or not: the backfill's walk decides, in the same frame.
		const bool first = r.Precise() && Count(r, kSite_Gone) == 53 && Count(r, kSite_Unverified) == 0 && Logged("LS !!!! 50 of 197 kept sites are not in this world") &&
		                   Logged("LS backfill records=147") && Logged("LS ... and 47 more: 50 sites are missing") && !r.Goes(0xFF000101) && r.state.sites.tombs.empty() && r.state.sites.entries.size() == 200 &&
		                   std::count_if(r.state.sites.entries.begin(), r.state.sites.entries.end(), [](const Entry& e) {
			                   return (e.site.flags & kSite_Gone) && e.site.removedBy == kRemoval_Missing && e.site.planet.Any() && e.site.layout.Any() && !(e.site.flags & kSite_NoPosition);
		                   }) == 53;
		g_log.clear();
		bool later = true;
		for (int load = 0; load < 2; ++load) {
			r.Load();
			r.Frame();
			later &= r.Precise() && Count(r, kSite_Gone) == 53 && !Logged("LS !!!!") && !Logged("LS backfill");
		}
		Check(first && later, "reconcile: 50 of 200 missing: one loud line, the walk of the same frame shows that ids work, they are gone with their seed, precise in the first of three loads and after");
		// What was called gone too early comes back by itself.
		r.w.Add(0xFF0E0000, 7 + 120 % 2, 0.001 * 120, -0.0005 * 120, 0xFF8E0000);
		r.Load();
		r.Frame();
		const Entry* const back = r.Of(0xFF0E0000);
		Check(back && Count(r, kSite_Gone) == 52 && back->site.revivals == 1 && back->site.discoveredHour == 100 && back->site.layout.local == kLayout + 1 && !r.Goes(0xFF0E0000) && r.state.sites.entries.size() == 200,
			"reconcile: a gone site the engine's records hold again is found by planet and position at the next load, with its history");
		// Another layout on the spot, known by its creation: not the same place.
		r.w.Add(0xFF0E0001, 7 + 121 % 2, 0.001 * 121, -0.0005 * 121);
		r.Create(0xFF0E0001, kLayout + 9);
		r.Frame();
		r.Load();
		r.Frame();
		Check(!r.Of(0xFF0E0001) && Count(r, kSite_Gone) == 52 && r.state.sites.pending.size() == 1, "reconcile: another layout on the spot of a gone site does not bring it back");
	}
	{
		// Loaded in a new run of the game: every site has another form id, and the old ones are other sites' now (LOG W6).
		Run r;
		r.Fill(20);
		for (std::uint32_t i = 20; i < 30; ++i) {
			r.w.Add(0xFF000100 + i, 7 + i % 2, 0.001 * i, -0.0005 * i, 0xFF800000 + i);  // created, not touched
			r.Create(0xFF000100 + i, kLayout + 1 + i);
		}
		r.w.Add(0xFF000200, 7, 9, 9, 0xFF800200);  // nobody's
		r.Frame();
		const std::map<std::uint32_t, Built> old = r.w.sites;
		const std::uint32_t                  walksBefore = r.w.walks;
		const auto renumber = [&](auto&& to) {
			r.w.sites.clear();
			for (auto f = r.w.forms.begin(); f != r.w.forms.end();) f = (f->first >> 24) == 0xFF ? r.w.forms.erase(f) : std::next(f);
			for (const auto& [id, s] : old) r.w.Add(to(id), s.body, s.longitude, s.latitude, to(id) + 0x800000);
		};
		const auto shifted = [](std::uint32_t id) { return id == 0xFF000200 ? 0xFF000100u : id + 1; };  // each has the old id of the next one
		renumber(shifted);
		r.Load();
		r.Frame();
		bool ok = r.Precise() && Count(r, kSite_Gone) == 0 && Count(r, kSite_Protected) == 20 && g_ledger.Protected() == 20 && r.state.sites.pending.size() == 10 && r.w.walks == walksBefore + 1 &&
		          Logged("LS the game has given sites other form ids: 20 ids of kept ones were not theirs any more, 10 created ones found again") && Logged("resolved=0 attached=20 back=0 missing=0 created=10 (dropped 0)");
		ok &= std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("is held by the game now") != std::string::npos; }) == 5 &&
		      Logged("LS ... and 15 more: 20 sites found again by their place, 0 of them were gone");
		for (std::uint32_t i = 0; i < 20; ++i) {
			const Entry* const e = r.Of(shifted(0xFF000100 + i));
			ok &= e && e->site.longitude == 0.001 * i && !e->site.marker.Any() && !(e->site.flags & kSite_Weak) && !r.Goes(shifted(0xFF000100 + i));
		}
		ok &= r.Goes(0xFF000100) && r.Goes(shifted(0xFF000100 + 25));
		for (const Pending& p : r.state.sites.pending) {
			const std::uint32_t i = p.instance.local - 0xFF000101;
			ok &= i >= 20 && i < 30 && p.longitude == 0.001 * i && p.layout.local == kLayout + 1 + i;
		}
		r.Mark(0xFF000100 + 25 + 1 + 0x800000, kTouch_Examined);
		r.Frame();
		const Entry* const late = r.Of(0xFF000100 + 25 + 1);
		Check(ok && late && !(late->site.flags & kSite_Weak) && late->site.layout.local == kLayout + 26,
			"reconcile: a new run of the game, each old id is another site's: every kept site is found by its place, none keeps a stranger, and a created one still knows its layout");
		// The same ids in a load of the same run: nothing moves.
		g_log.clear();
		r.Load();
		r.Frame();
		Check(Logged("resolved=21 attached=0") && Logged("created=9 (dropped 0)") && !Logged("other form ids") && r.Precise(), "reconcile: a load in the same run finds every site by its id");
		// Once more, and one of them is not in the world: the id the file has for it is another kept site's.
		renumber([](std::uint32_t id) { return id == 0xFF000105 ? 0xFF000900u : id; });
		r.w.Remove(0xFF000900);
		r.Load();
		r.Frame();
		Check(r.Precise() && Count(r, kSite_Gone) == 1 && r.Of(0xFF000106)->site.longitude == 0.001 * 6 && r.Goes(0xFF000200) && Count(r, kSite_Protected) == 20,
			"reconcile: a kept site that is not in the world is gone, and its old id is not taken for it");
	}
	{
		// The same loss in the middle of a session: the minute's pass finds it.
		Run r;
		r.Fill(200);
		for (std::uint32_t i = 100; i < 150; ++i) r.w.Remove(0xFF000100 + i);
		r.Frame(61000);
		Check(r.Precise() && Count(r, kSite_Gone) == 50 && Logged("LS !!!! 50 of 200") && Logged("LS backfill records=150"), "reconcile: 50 of 200 vanish between two minutes: the same, in one frame");
	}
	{
		// The walk cannot show that ids work: one record's instance does not resolve.
		Run r;
		r.Fill(200);
		for (std::uint32_t i = 100; i < 150; ++i) r.w.Remove(0xFF000100 + i);
		const std::unique_ptr<Form> lost = std::make_unique<Form>(*r.w.forms[0xFF000100]);
		SetLe<std::uint32_t>(lost->b + game::kForm_Id, 0xFF0BAD00);
		bool nothing = true;
		for (int load = 0; load < 2; ++load) {
			r.Load();
			r.w.lost = lost.get();
			r.Frame();
			r.Frame(61000);
			nothing &= !r.Precise() && r.state.backfillOwed && Count(r, kSite_Gone) == 0 && Count(r, kSite_Unverified) == 50 && !r.Goes(0xFF000101) && !r.Goes(0xFF000100) &&
			           Logged("unknown=1: still owed") && std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("LS backfill") == 0; }) == 1;
			g_log.clear();
		}
		r.w.lost = nullptr;
		r.Load();
		r.Frame();
		Check(nothing && r.Precise() && Count(r, kSite_Gone) == 50, "reconcile: ids of the walk that do not resolve: nothing is marked, every site is kept, the flag stays; judged again at the next load");
	}
	{
		// No site in the engine's records at all: nothing shows that ids work.
		Run r;
		r.Fill(20);
		for (std::uint32_t i = 0; i < 20; ++i) r.w.Remove(0xFF000100 + i);
		r.Load();
		r.Frame();
		const bool kept = !r.Precise() && r.state.backfillOwed && Count(r, kSite_Gone) == 0 && Logged("no site that could show whether ids work");
		r.w.Add(0xFF0A0000, 7, 5, 5);
		r.Frame(61000);
		const bool session = !r.Precise() && Count(r, kSite_Gone) == 0;
		r.Load();
		r.Frame();
		Check(kept && session && r.Precise() && Count(r, kSite_Gone) == 20, "reconcile: an empty world proves nothing: amnesty for the session; the first load with a site in it decides");
	}
	{
		// The minute's pass: a site that vanished without a guard, PEND of a deleted site.
		Run r;
		r.Fill(4);
		r.w.Add(0xFF000900, 7, 3, 3);
		r.Create(0xFF000900);
		r.Frame();
		const bool pending = r.state.sites.pending.size() == 1;
		r.w.Remove(0xFF000900);
		r.w.Remove(0xFF000101);
		r.Frame(1000);
		const bool still = r.state.sites.pending.size() == 1 && Count(r, kSite_Gone) == 0;
		r.Frame(60000);
		Check(pending && still && r.state.sites.pending.empty() && Count(r, kSite_Gone) == 1 && g_ledger.Settled(), "reconcile: once a minute what is no longer there leaves PEND and is marked gone");
		// No site manager after a load: wait, in amnesty.
		r.w.Remove(0xFF000102);
		r.w.up = false;
		r.Load();
		r.Frame();
		r.Frame();
		const bool waits = !g_ledger.Settled() && Count(r, kSite_Gone) == 1;
		r.w.up = true;
		r.Frame();
		Check(waits && g_ledger.Settled() && Count(r, kSite_Gone) == 2, "reconcile: without the site manager it waits, in amnesty, and goes on when it is there");
	}
}

// An id behind a load that is a worldspace no record of the site manager names, and entries whose place is not known.
static void TestReconcileStrangers()
{
	const auto stranger = [](Run& r, std::uint32_t id) {
		r.w.Remove(id);
		r.w.Make(id, game::kType_Worldspace);
	};
	{
		Run r;
		r.Fill(20);
		r.w.Add(0xFF000200, 7, 3, 3);
		r.w.Add(0xFF000201, 7, 4, 4);
		r.Create(0xFF000200);
		r.Create(0xFF000201);
		r.Frame();
		stranger(r, 0xFF000105);
		stranger(r, 0xFF000200);
		r.Load();
		r.Frame();
		Check(r.Precise() && Count(r, kSite_Gone) == 1 && !r.Of(0xFF000105) && r.Goes(0xFF000105) && g_ledger.Protected() == 19 && r.state.sites.pending.size() == 1 &&
		          r.state.sites.pending[0].instance.local == 0xFF000201 && Logged("resolved=19 attached=0 back=0 missing=1 created=1 (dropped 1)"),
			"reconcile: an old id that is a worldspace in no record now, and nothing at the place: the kept site is gone, a created one leaves PEND, the stranger is not kept");
	}
	// Touched while the site manager was not there, and made without us: no position.
	const auto placeless = [](Run& r, std::uint32_t id) {
		r.w.up = false;
		r.Mark(id + 0x800000);
		r.Frame();
		r.w.up = true;
		const Entry* const e = r.Of(id);
		return e && (e->site.flags & kSite_NoPosition) && !r.Goes(id);
	};
	{
		Run r;
		r.Fill(5);
		r.w.Add(0xFF000300, 7, 5, 5, 0xFF800300);
		r.w.Add(0xFF000301, 7, 6, 6, 0xFF800301);
		bool ok = placeless(r, 0xFF000300) && placeless(r, 0xFF000301);
		r.Load();
		r.Frame();
		ok &= r.Precise() && Count(r, kSite_Gone) == 0 && r.Of(0xFF000300) && !r.Goes(0xFF000300) && !r.Goes(0xFF000301);
		stranger(r, 0xFF000300);
		r.Load();
		r.Frame();
		Check(ok && r.Precise() && Count(r, kSite_Gone) == 1 && !r.Of(0xFF000300) && r.Goes(0xFF000300) && !r.Goes(0xFF000301),
			"reconcile: an entry without a position is kept by its id while the engine has a record of that; in no record, it is gone");
		// In a new run its id is the one of a kept site with a place.
		r.w.Remove(0xFF000301);
		const Built was = r.w.sites[0xFF000102];
		r.w.Remove(0xFF000102);
		r.w.Add(0xFF000301, was.body, was.longitude, was.latitude, 0xFF800301);
		r.Load();
		r.Frame();
		const Entry* const e = r.Of(0xFF000301);
		Check(r.Precise() && Count(r, kSite_Gone) == 2 && e && e->site.longitude == was.longitude && !(e->site.flags & (kSite_NoPosition | kSite_Gone)) && !r.Goes(0xFF000301),
			"reconcile: an entry without a position gives its id up to the kept site of that place");
	}
	{
		// In a new run a site without a position has another id, and nothing of ours leads to it. The engine's own mark does.
		Run r;
		r.Fill(5);
		r.w.Add(0xFF000300, 7, 5, 5, 0xFF800300, 0x20);
		r.w.Add(0xFF000301, 7, 6, 6, 0xFF800301);
		bool ok = placeless(r, 0xFF000300) && placeless(r, 0xFF000301);
		r.w.Remove(0xFF000300);
		r.w.Remove(0xFF000301);
		r.w.Add(0xFF000400, 7, 5, 5, 0xFF800400, 0x20);
		r.w.Add(0xFF000401, 7, 7, 7, 0xFF800401);  // another one, never discovered
		r.Load();
		r.Frame();
		const Entry* const e = r.Of(0xFF000400);
		ok &= r.Precise() && Logged("LS 2 sites have no known place") && Logged("LS backfill records=7 ") && e && (e->site.flags & kSite_Discovered) && !(e->site.flags & kSite_NoPosition) &&
		      e->site.longitude == 5 && !r.Goes(0xFF000400) && !r.Of(0xFF000401) && r.Goes(0xFF000401) && Count(r, kSite_Gone) == 0 && r.state.sites.entries.size() == 6;
		g_log.clear();
		r.Load();
		r.Frame();
		Check(ok && r.Precise() && !Logged("LS backfill") && !r.Goes(0xFF000400) && r.state.sites.entries.size() == 6 && !r.w.badLock,
			"reconcile: missing entries without a position call the backfill in the same frame: what the engine has marked is kept under its new id; the next load calls none");
	}
}

// A worldspace of the running game that the site manager has no record of: each visit makes an entry, none stays behind.
static void TestNoRecord()
{
	Run r;
	r.Fill(5);
	bool ok = true;
	for (std::uint32_t i = 0; i < 4; ++i) {
		const std::uint32_t id = 0xFF000900 + i;
		r.w.Add(id, 7, 5, 5).unrecorded = true;
		r.w.Stand(id);
		r.Frame(2000);
		ok &= r.state.sites.entries.size() == 6 && r.Of(id) && (r.Of(id)->site.flags & kSite_NoPosition) && !r.Goes(id);
		r.w.Stand(0);
		r.Load();
		r.Frame();
		ok &= r.Precise() && r.state.sites.entries.size() == 5 && Count(r, kSite_Gone) == 0 && r.Goes(id);
	}
	Check(ok, "reconcile: a worldspace in no record, visited after each of four loads, leaves no gone entry behind");
	// Files of before have such entries; one with a place, and a fixed one, stay.
	const auto add = [&](std::uint64_t identity, std::uint8_t kind, std::uint16_t flags) {
		Entry e;
		e.site.identity = identity;
		e.site.kind = kind;
		e.site.flags = flags;
		r.state.sites.entries.push_back(e);
	};
	add(0x71, kKind_Generated, kSite_Gone | kSite_NoPosition | kSite_Weak | kSite_Visited);
	add(0x72, kKind_Generated, kSite_Gone | kSite_Visited);
	add(0x73, kKind_Fixed, kSite_NoPosition | kSite_Discovered);
	r.Load();
	r.Frame();
	Check(r.state.sites.entries.size() == 7 && Logged("LS 1 gone sites without a known place are not kept"), "reconcile: ... and one a file already has is dropped at its load; a gone one with a place stays");
}

// The marker of a site that is built again (6.6).
static void TestReflag()
{
	static std::vector<std::string> calls;  // of the engine's three functions, in order
	static bool                     shape = true;
	const auto                      arm = [](Run& r) {
		calls.clear();
		shape = true;
		static const auto store = [](void* vm, std::uint32_t stack, void* reference, bool on, std::uint32_t bit, const char* name) {
			Galaxy&    w = *g_world;
			const bool free = w.stateLock->try_lock();
			w.badLock |= !free;
			if (free) w.stateLock->unlock();
			shape &= !vm && stack == 0 && on && game::At<std::uint8_t>(reference, game::kForm_Type) == 0x4A;
			calls.push_back(name);
			auto* const data = game::At<std::uint8_t*>(reference, game::kRef_Extra);
			SetLe(data + game::kMarker_Flags, game::At<std::uint32_t>(data, game::kMarker_Flags) | bit);
		};
		r.engine.showMarker = [](void* vm, std::uint32_t stack, void* ref, bool on) { store(vm, stack, ref, on, 0x10, "star map"); };
		r.engine.allowTravel = [](void* vm, std::uint32_t stack, void* ref, bool on) { store(vm, stack, ref, on, 2, "travel"); };
		r.engine.discoverMarker = [](void* vm, std::uint32_t stack, void* ref) { store(vm, stack, ref, true, 0x20, "discovered"); };
		g_ledger.Start(&r.engine);
	};
	const auto flags = [](Run& r, std::uint32_t marker) { return game::At<std::uint32_t>(game::At<const void*>(r.w.forms[marker].get(), game::kRef_Extra), game::kMarker_Flags); };
	const auto rebuild = [](Run& r, std::uint32_t from, std::uint32_t to, std::uint32_t marker, std::uint32_t with) {  // the engine deletes the site and makes it again
		const Built old = r.w.sites[from];
		r.w.Remove(from);
		r.Load();
		r.Frame();
		Built& now = r.w.Add(to, old.body, old.longitude, old.latitude, marker, with);
		(void)now;
		r.Create(to);
	};
	{
		Run r;
		arm(r);
		r.Fill(4);
		const Entry* const  before = r.Of(0xFF000101);
		const std::uint64_t identity = before->site.identity;
		rebuild(r, 0xFF000101, 0xFF000501, 0xFF900001, 0x200);
		const bool gone = Count(r, kSite_Gone) == 1 && calls.empty();
		r.Frame();
		const Entry* const e = r.Of(0xFF000501);
		Check(gone && e && e->site.identity == identity && e->site.revivals == 1 && flags(r, 0xFF900001) == 0x233 && calls == (std::vector<std::string>{ "star map", "discovered", "travel" }) && shape &&
		          !r.w.badLock && e->site.marker == save::FormRef{ save::FormRef::kRunTime, 0xFF900001 } && e->site.markerType == 40 && Logged("is built again: its marker FF900001 is discovered, flags 200 -> 233"),
			"markers: a discovered site that is built again: bits 0, 1, 4 and 5 through the engine's functions, the event last, the new marker in the entry, no lock held");
		const std::uint32_t touched = e->site.lastTouchHour, found = e->site.discoveredHour;
		calls.clear();
		for (int i = 0; i < 5; ++i) r.Frame(2000);
		Check(calls.empty() && e->site.lastTouchHour == touched && e->site.discoveredHour == found, "markers: ... once, and it is no new discovery");
	}
	{
		// A marker that comes later, one the game has discovered itself, one that is not enabled, and one of another kind first.
		Run r;
		arm(r);
		r.Fill(4);
		rebuild(r, 0xFF000101, 0xFF000501, 0xFF900001, 0);
		auto marker = std::move(r.w.forms[0xFF900001]);
		r.w.forms.erase(0xFF900001);
		r.Frame();
		r.Frame(500);
		const bool waits = calls.empty();
		r.w.forms[0xFF900001] = std::move(marker);
		r.Frame(400);
		const bool notYet = calls.empty();
		r.Frame(1000);
		Check(waits && notYet && calls.size() == 3 && flags(r, 0xFF900001) == 0x33, "markers: one that does not resolve yet is asked for again every second");
		calls.clear();
		rebuild(r, 0xFF000102, 0xFF000502, 0xFF900002, 0x23);
		r.Frame();
		Check(calls.empty() && flags(r, 0xFF900002) == 0x23 && r.Of(0xFF000502)->site.marker.local == 0xFF900002, "markers: one the game has discovered itself is left alone, and is the entry's from then on");
		rebuild(r, 0xFF000103, 0xFF000503, 0xFF900003, 0);
		SetLe(r.w.forms[0xFF900003]->b + game::kForm_Flags, 0x800u);
		r.Frame();
		Check(calls.empty() && flags(r, 0xFF900003) == 0, "markers: a disabled one is not touched");
		SetLe(r.w.forms[0xFF900003]->b + game::kForm_Flags, 0u);
		r.w.Marker(0xFF900004, r.w.Cell(77), 0, 12);
		auto& entries = r.w.locations[0xFF000503];
		auto  first = entries.back();
		SetLe(first.data() + game::kEntry_Reference, 0xFF900004u);
		entries.insert(entries.begin(), first);
		r.Frame(2000);
		Check(calls.size() == 3 && flags(r, 0xFF900003) == 0x33 && flags(r, 0xFF900004) == 0, "markers: of two the one of the entry's type");
		// Two again, and the player has found the second one himself.
		calls.clear();
		rebuild(r, 0xFF000100, 0xFF000504, 0xFF900005, 0);
		r.w.Marker(0xFF900006, r.w.Cell(78), 0x23);
		auto& two = r.w.locations[0xFF000504];
		auto  second = two.back();
		SetLe(second.data() + game::kEntry_Reference, 0xFF900006u);
		two.push_back(second);
		r.Frame();
		Check(calls.empty() && flags(r, 0xFF900005) == 0 && r.Of(0xFF000504)->site.marker.local == 0xFF900006, "markers: one of two is discovered already: neither is touched");
	}
	{
		// Not discovered: a scan or a visit says nothing to the marker. And a site that is not there for a while longer.
		Run r;
		arm(r);
		r.w.Add(0xFF000700, 7, 1, 1, 0xFF800700);
		r.w.Add(0xFF000701, 7, 2, 1, 0xFF800701);
		r.w.Add(0xFF000702, 7, 3, 1);
		for (const std::uint32_t id : { 0xFF000700u, 0xFF000701u, 0xFF000702u }) r.Create(id);
		r.Mark(0xFF800700, kTouch_Examined);
		r.Mark(0xFF800701);
		r.w.Stand(0xFF000702);
		r.Frame(2000);
		r.w.Stand(0);
		rebuild(r, 0xFF000700, 0xFF000710, 0xFF900010, 0);
		r.Frame();
		Check(r.Of(0xFF000710) && r.state.sites.entries.size() == 3 && calls.empty() && flags(r, 0xFF900010) == 0, "markers: a site that was only examined keeps its unknown marker");
		// The save is made between the return and the marker: the load asks again.
		rebuild(r, 0xFF000701, 0xFF000711, 0xFF900011, 0);
		auto marker = std::move(r.w.forms[0xFF900011]);
		r.w.forms.erase(0xFF900011);
		r.Frame();
		r.Load();
		r.w.forms[0xFF900011] = std::move(marker);
		r.Frame();
		Check(calls.size() == 3 && flags(r, 0xFF900011) == 0x33 && !r.w.badLock, "markers: a load between the site's return and its marker's does not lose it");
	}
	{
		// Many at once, and one that never has a marker.
		Run r;
		arm(r);
		r.Fill(300);
		for (std::uint32_t i = 0; i < 300; ++i) r.w.Remove(0xFF000100 + i);
		r.w.Add(0xFF009999, 7, 1, 1);  // the walk proves that ids work
		r.trusted = false;
		r.state.backfillOwed = true;
		r.Load();
		r.Frame();
		const std::uint32_t gone = Count(r, kSite_Gone);
		for (std::uint32_t i = 0; i < 300; ++i) {
			r.w.Add(0xFF010000 + i, 7 + i % 2, 0.001 * i, -0.0005 * i, i ? 0xFF910000 + i : 0);
			r.Create(0xFF010000 + i);
		}
		std::size_t most = 0, frames = 0;
		for (std::size_t had = 0; frames < 20; ++frames, had = calls.size()) {
			r.Frame();
			most = std::max(most, calls.size() - had);
		}
		bool all = true;
		for (std::uint32_t i = 1; i < 300; ++i) all &= flags(r, 0xFF910000 + i) == 0x33;
		const bool quiet = !Logged("have no marker of theirs");
		for (int i = 0; i < 62; ++i) r.Frame(1000);
		Check(gone == 300 && all && calls.size() == 299 * 3 && most <= 64 * 3 && quiet && Logged("LS 1 sites that were built again have no marker of theirs"),
			"markers: 300 sites come back at once: at most 64 a frame; the one without a marker is given up after a minute");
	}
	{
		// Markers of other types only, and an entry whose type is not known: none is told, for as long as it is asked, and then no more.
		Run r;
		arm(r);
		r.Fill(4);
		r.Of(0xFF000102)->site.markerType = 0;
		rebuild(r, 0xFF000101, 0xFF000501, 0xFF900001, 0);
		SetLe<std::uint16_t>(game::At<std::uint8_t*>(r.w.forms[0xFF900001].get(), game::kRef_Extra) + game::kMarker_Type, 12);
		rebuild(r, 0xFF000102, 0xFF000502, 0xFF900002, 0);
		for (int i = 0; i < 55; ++i) r.Frame(1000);
		const bool waits = calls.empty() && !Logged("have no marker of theirs");
		for (int i = 0; i < 9; ++i) r.Frame(1000);
		const bool ends = calls.empty() && Logged("have no marker of theirs");
		SetLe<std::uint16_t>(game::At<std::uint8_t*>(r.w.forms[0xFF900001].get(), game::kRef_Extra) + game::kMarker_Type, 40);
		for (int i = 0; i < 5; ++i) r.Frame(1000);
		Check(waits && ends && calls.empty() && flags(r, 0xFF900001) == 0 && flags(r, 0xFF900002) == 0 && r.Of(0xFF000501)->site.marker != save::FormRef{ save::FormRef::kRunTime, 0xFF900001 },
			"markers: one of another type is never told and never the entry's: another place of the same site; after a minute it is not asked for again");
	}
	{
		// A site whose worldspace is a plugin's: its name comes out of PLUG, which a save may change at that moment.
		Run r;
		arm(r);
		r.Fill(4);
		r.w.Add(kPlugin + 0x100, 7, 1, 1, 0xFF800700);
		r.Create(kPlugin + 0x100);
		r.Mark(0xFF800700);
		r.Frame();
		rebuild(r, kPlugin + 0x100, kPlugin + 0x101, 0xFF900700, 0);
		r.w.names = r.w.looseNames = 0;
		r.Frame();
		Check(calls.size() == 3 && r.w.names > 0 && r.w.looseNames == 0, "markers: the ledger reads the names of the plugins under the state lock only, for a rebuilt site too");
	}
	{
		// Without the three functions nothing is stored.
		Run r;
		r.Fill(4);
		rebuild(r, 0xFF000101, 0xFF000501, 0xFF900001, 0);
		r.Frame();
		Check(r.Of(0xFF000501) && flags(r, 0xFF900001) == 0, "markers: without the verified functions the marker stays as the engine made it");
	}
}

// Sites entered while something of their place could not be told.
static void TestPlaces()
{
	{
		// The engine gives no form for the planet: the position alone finds the site again, at every restart.
		Run r;
		r.Fill(5);
		r.w.Add(0xFF000300, 25, 5, 5, 0xFF800300, 0x20);
		r.Mark(0xFF800300);
		r.Frame();
		const Entry* const  e = r.Of(0xFF000300);
		const std::uint64_t identity = e ? e->site.identity : 0;
		bool                ok = e && !e->site.planet.Any() && !(e->site.flags & kSite_NoPosition);
		for (std::uint32_t k = 1; k <= 4; ++k) {
			g_log.clear();
			r.Restart(0x1000);
			r.Frame();
			const Entry* const now = r.Of(0xFF000300 + k * 0x1000);
			ok &= r.Precise() && r.state.sites.entries.size() == 6 && Count(r, kSite_Gone) == 0 && !Logged("LS backfill") && now && now->site.identity == identity && !r.Goes(0xFF000300 + k * 0x1000);
		}
		Check(ok, "places: a site whose planet has no form is found by its position over four restarts: no backfill, no gone entry");
		// Its planet has one later.
		r.w.Make(kBodyForms + 25, game::kType_Planet);
		r.Restart(0x1000);
		r.Frame();
		const Entry* const named = r.Of(0xFF000300 + 5 * 0x1000);
		Check(named && named->site.identity == identity && named->site.planet.local == kBodyForms + 25 && !Logged("LS backfill"), "places: ... and it gets its planet when that has a form");
	}
	for (const bool visited : { true, false }) {
		// Touched while the site manager was not there. The engine has no mark of a visit: only the place leads to it.
		Run r;
		r.Fill(5);
		r.w.Add(0xFF000300, 7, 5, 5, 0xFF800300, visited ? 0 : 0x20);
		r.w.up = false;
		if (visited) {
			r.w.Stand(0xFF000300);
		} else {
			r.Mark(0xFF800300);
		}
		r.Frame(1000);
		const bool blind = r.Of(0xFF000300) && (r.Of(0xFF000300)->site.flags & kSite_NoPosition);
		const std::uint64_t identity = r.Of(0xFF000300)->site.identity;
		r.Frame(60000);  // still not there: nothing else of the minute's pass waits for it
		r.w.up = true;
		r.w.Stand(0);
		r.Frame(60000);
		const Entry* const e = r.Of(0xFF000300);
		const bool         placed = e && e->site.identity == identity && (e->site.flags & (kSite_NoPosition | kSite_Weak)) == kSite_Weak && e->site.planet.local == kBodyForms + 7 && e->site.longitude == 5 &&
		                    e->site.latitude == 5;
		const std::uint32_t walks = r.w.walks;
		r.Frame(60000);
		const bool quiet = r.w.walks == walks;
		g_log.clear();
		r.Restart(0x1000);
		r.Frame();
		const Entry* const now = r.Of(0xFF001300);
		Check(blind && placed && quiet && r.Precise() && !Logged("LS backfill") && now && now->site.identity == identity && (now->site.flags & (visited ? kSite_Visited : kSite_Discovered)) &&
		          !r.Goes(0xFF001300) && r.state.sites.entries.size() == 6 && Count(r, kSite_Gone) == 0 && !r.w.badLock,
			visited ? "places: a visited site entered without its place gets it in the minute's pass, with one walk; a restart keeps the site, without a backfill" :
			          "places: the same for a discovered one: no backfill, one entry, its history");
	}
	{
		// Saved before that, and in the new run its id is a site's nobody knows: that one is kept, and the real one too.
		Run r;
		r.Fill(5);
		r.w.Add(0xFF000300, 7, 5, 5, 0xFF800300, 0x20);
		r.w.up = false;
		r.Mark(0xFF800300);
		r.Frame();
		r.w.up = true;
		r.w.Remove(0xFF000300);
		r.w.Add(0xFF000300, 8, 6, 6, 0xFF800300);
		r.w.Add(0xFF000400, 7, 5, 5, 0xFF800400, 0x20);
		r.Load();
		r.Frame();
		const bool both = r.Precise() && Logged("LS 1 sites have no known place") && r.Of(0xFF000400) && !r.Goes(0xFF000400) && !r.Goes(0xFF000300);
		g_log.clear();
		r.Restart(0x1000);
		r.Frame();
		Check(both && r.Precise() && !Logged("LS backfill") && !r.Goes(0xFF001400) && r.state.sites.entries.size() == 7 && Count(r, kSite_Gone) == 0,
			"places: an entry loaded without its place calls the backfill even when its id is some site's now: the real one is kept; the next restart calls none");
	}
}

// Two bodies with a site at the same longitude and latitude; the game has no form for one of the bodies.
static void TestSamePosition()
{
	const auto add = [](Run& r, std::uint32_t id, std::uint32_t body, std::uint32_t flags = 0x20) { r.w.Add(id, body, 5, 5, id + 0x800000, flags); };
	{
		// The other one is a kept site, or a created one that nobody has touched: it is not taken, over three restarts.
		for (const bool kept : { true, false }) {
			Run r;
			add(r, 0xFF000300, 25);
			r.Mark(0xFF800300);
			r.Frame();
			add(r, 0xFF000200, 7, kept ? 0x20 : 0);
			r.Create(0xFF000200);
			if (kept) r.Mark(0xFF800200);
			r.Frame();
			const std::uint64_t mine = r.Of(0xFF000300)->site.identity;
			bool                ok = r.state.sites.entries.size() == (kept ? 2 : 1);
			for (std::uint32_t k = 0x1000; k <= 0x3000; k += 0x1000) {
				r.Restart(0x1000);
				r.Frame();
				r.Frame();
				const Entry* const e = r.Of(0xFF000300 + k);
				ok &= r.Precise() && e && e->site.identity == mine && !e->site.planet.Any() && !r.Goes(0xFF000300 + k) && r.Goes(0xFF000200 + k) == !kept && (r.Of(0xFF000200 + k) != nullptr) == kept &&
				      r.state.sites.entries.size() == (kept ? 2 : 1) && Count(r, kSite_Gone) == 0 && r.state.sites.pending.size() == (kept ? 0 : 1);
			}
			Check(ok, kept ? "places: a site without a planet does not take the kept site of another body at the same position, over three restarts" :
			                 "places: ... nor a created one of another body that nobody has touched");
			// Its own copy is no longer there: the other one is not it.
			r.w.Remove(0xFF003300);
			r.Restart(0x1000);
			r.Frame();
			Check(r.Precise() && Count(r, kSite_Gone) == 1 && (r.Of(0xFF004200) != nullptr) == kept && r.Goes(0xFF004200) == !kept,
				kept ? "places: ... nor when its own copy is gone" : "places: ... nor when its own copy is gone, for a created one");
		}
	}
	{
		// Nothing tells which of the two it is: it is neither, both are kept, no entry is added.
		Run r;
		r.Fill(3);
		add(r, 0xFF000300, 25);
		r.Mark(0xFF800300);
		r.Frame();
		add(r, 0xFF000200, 7, 0);
		bool ok = true;
		for (std::uint32_t k = 0x1000; k <= 0x3000; k += 0x1000) {
			g_log.clear();
			r.Restart(0x1000);
			r.Frame();
			r.Frame();
			ok &= r.Precise() && !r.Of(0xFF000200 + k) && !r.Of(0xFF000300 + k) && !r.Goes(0xFF000200 + k) && !r.Goes(0xFF000300 + k) && r.state.sites.entries.size() == 4 && Count(r, kSite_Gone) == 1 &&
			      Logged("none is taken for it, all are kept");
		}
		// The other one is made known: the site is found again.
		r.Create(0xFF003200);
		r.Frame();
		r.Restart(0x1000);
		r.Frame();
		Check(ok && r.Of(0xFF004300) && r.Of(0xFF004300)->site.revivals == 1 && !r.Goes(0xFF004300) && r.Goes(0xFF004200) && !r.w.badLock,
			"places: with two sites at its position and nothing known of either it takes none, and both are kept; known as another body's, one is left out and it is back");
	}
}

// Marker events a save found in the queue, replayed by a load (UNDR).
static void TestReplay()
{
	// Forms that are no references, with rubbish where a reference has its cell and its extra data.
	const auto other = [](Run& r, std::uint32_t id, std::uint8_t type) {
		Form* const f = r.w.Make(id, type);
		SetLe<std::uint64_t>(f->b + game::kRef_Cell, 0x10);
		SetLe<std::uint64_t>(f->b + game::kRef_Extra, 0x10);
	};
	constexpr std::uint8_t kTypes[] = { game::kType_Worldspace, 0x49, game::kType_Location };  // 0x49: CELL
	{
		// In a new run of the game the ids of three markers are a worldspace, a cell and a location; a fourth is another site's marker.
		Run r;
		r.w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001);
		r.w.Add(0xFF000002, 7, 0.3, 0.4, 0xFF800002);
		r.w.Add(0xFF000003, 9, 0.5, 0.6, 0xFF800003);
		r.w.Add(0xFF000004, 7, 0.7, 0.8, 0xFF800004);
		r.w.Add(0xFF000005, 7, 0.9, 1.0, 0xFF800005);
		for (std::uint32_t i = 1; i <= 5; ++i) r.Create(0xFF000000 + i, kLayout + i);
		r.Frame();
		for (std::uint32_t i = 1; i <= 4; ++i) r.Mark(0xFF800000 + i);
		const std::map<std::uint32_t, Built> old = r.w.sites;
		save::Moment m;
		g_ledger.CopyQueue(r.stamp, r.hour, r.state.plugins, m.queued);
		r.Load();
		const bool saved = m.queued.size() == 4 && r.state.sites.undrained.size() == 4;
		for (const auto& [id, s] : old) {
			r.w.Remove(id);
			r.w.forms.erase(s.marker);
		}
		for (const auto& [id, s] : old) r.w.Add(id + 0x100, s.body, s.longitude, s.latitude, id == 0xFF000005 ? 0xFF800004 : s.marker + 0x100, id == 0xFF000005 ? 0 : 0x23);  // the engine's save has the flags
		for (std::uint32_t i = 0; i < 3; ++i) other(r, 0xFF800001 + i, kTypes[i]);
		r.hour = 120;
		r.Frame();
		bool ok = saved && r.Precise() && r.state.sites.undrained.empty() && r.state.sites.entries.size() == 4 && !r.Of(0xFF000105) && r.Goes(0xFF000105) && !r.w.badLock;
		for (std::uint32_t i = 1; i <= 4; ++i) {
			const Entry* const e = r.Of(0xFF000100 + i);
			ok &= e && (e->site.flags & kSite_Discovered) && e->site.discoveredHour == 0 && e->site.layout.local == kLayout + i && !r.Goes(0xFF000100 + i);
		}
		Check(ok && Logged("LS 4 marker events of this save had not been handled") && Logged("LS backfill records=5 discovered=4"),
			"replay: events with run-time ids are not replayed: the ids are other forms' in a new run; the backfill finds the four sites, a stranger that has one of the ids is not touched");
	}
	{
		// The backfill cannot end in this load: the flag goes on into the next file.
		Run r;
		r.w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001);
		r.Create(0xFF000001);
		r.Frame();
		r.Mark(0xFF800001);
		r.w.SetFlags(0xFF800001, 0x23);
		r.Load();
		r.w.markerTypeUp = false;
		r.Frame();
		const bool owed = r.state.backfillOwed && r.state.sites.undrained.empty() && !r.Precise() && !r.Goes(0xFF000001);
		r.Load();
		const bool file = r.state.backfillOwed;
		r.w.markerTypeUp = true;
		r.Frame();
		Check(owed && file && r.Precise() && r.Of(0xFF000001), "replay: until that backfill has run every site is kept, and a file saved before it owes it");
	}
	{
		// A plugin's own ids: the plugin has changed, three of them are other forms now. The fourth is still a marker.
		Run r;
		const std::uint16_t plugin = r.state.plugins.IndexOf("Starfield.esm");
		for (std::uint32_t i = 0; i < 3; ++i) {
			other(r, 0x00006000 + i, kTypes[i]);
			r.state.sites.undrained.push_back({ { plugin, 0x6000 + i }, kTouch_Discovered, 90 });
		}
		r.w.Marker(0x00005000, r.w.Cell(900));
		r.state.sites.undrained.push_back({ { plugin, 0x5000 }, kTouch_Discovered, 90 });
		r.Frame();
		Check(r.state.sites.undrained.empty() && r.state.sites.entries.size() == 1 && r.state.sites.entries[0].site.identity == FixedIdentity("Starfield.esm", 0x5000) &&
		          r.state.sites.entries[0].site.discoveredHour == 90 && !Logged("LS backfill") && Logged("without a use 3") && r.Precise(),
			"replay: an event with a plugin's id is replayed with its hour; an id that is a worldspace, a cell or a location is dropped unread");
		// The same ids as events of this session.
		for (std::uint32_t i = 0; i < 3; ++i) r.Mark(0x00006000 + i);
		g_log.clear();
		r.Frame();
		Check(r.state.sites.entries.size() == 1 && Logged("without a use 3"), "replay: the same for an event of this session");
	}
}

static void TestBackfill()
{
	const auto owe = [](Run& r) {
		r.state.backfillOwed = true;
		r.trusted = false;
	};
	{
		Run r;
		owe(r);
		r.w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001, 0x23);          // discovered
		r.w.Add(0xFF000002, 9, 0.3, 0.4, 0xFF800002, 1).scanned = true;  // examined
		r.w.Add(0xFF000003, 9, 0.5, 0.6, 0xFF800003, 1);             // neither, though its record's byte +0x30 is 1
		r.w.Add(0xFF000004, 9, 0.7, 0.8).scanByte = false;           // no marker
		r.w.Add(0xFF000005, 9, 0.9, 0.9);
		SetLe<std::uint64_t>(r.w.forms[0xFF000005]->b + game::kWorld_Location, 0);  // no location
		r.w.Add(0xFF000006, 7, 0.1, 0.9, 0xFF800006, 0x20).requested = true;
		r.w.markerTypeUp = false;
		r.Frame();
		const bool waits = r.state.backfillOwed && !Logged("LS backfill");
		r.w.markerTypeUp = true;
		r.Frame();
		const Entry* const a = r.Of(0xFF000001);
		const Entry* const b = r.Of(0xFF000002);
		const Entry* const q = r.Of(0xFF000006);
		Check(waits && Logged("LS backfill records=6 discovered=2 examined=1 scan_byte=5 no_marker=2 unresolved=0 unknown=0: done") && !r.state.backfillOwed && r.trusted && g_ledger.Settled() &&
		          r.state.sites.entries.size() == 3 && a && a->site.flags == (kSite_Discovered | kSite_Travel | kSite_Protected | kSite_Weak) && a->site.discoveredHour == 0 &&
		          a->site.marker.local == 0xFF800001 && b && (b->site.flags & kSite_Examined) && b->site.planet.local == kBodyForms + 9 && b->site.latitude == 0.4 && !r.Of(0xFF000003) && r.Goes(0xFF000003) && r.w.scansAsked == 4 && q &&
		          q->site.kind == kKind_Quest && r.Goes(0xFF000004) && !r.Goes(0xFF000002) && !r.w.badLock,
			"backfill: two bodies, three tiles, empty slots: discovered and examined sites enter, sites without a marker or a location do not block, a site only made by the engine stays out, the flag is cleared");
	}
	{
		Run r;
		owe(r);
		r.w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001, 0x20);
		r.w.Add(0xFF000002, 7, 0.3, 0.4, 0xFF800002, 0x20);
		r.w.forms.erase(0xFF800002);  // named by the location, not there
		bool owed = true;
		for (int file = 0; file < 3; ++file) {
			r.Frame();
			r.Frame();
			owed &= r.state.backfillOwed && !r.trusted && g_ledger.Protected() == 2 && r.Of(0xFF000001) && !r.Of(0xFF000002) && Logged("unresolved=1 unknown=0: still owed") &&
			        std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("LS backfill") == 0; }) == 1;
			g_log.clear();
			r.Load();
			owed &= r.state.backfillOwed;
		}
		r.w.Marker(0xFF800002, r.w.Cell(r.w.sites[0xFF000002].cell), 0x20);
		r.Frame();
		Check(owed && !r.state.backfillOwed && r.trusted && r.Of(0xFF000002) && g_ledger.Settled(),
			"backfill: a marker that does not resolve keeps the flag over three files and its site; the next load's walk that finds it clears both");
	}
	{
		Run r;
		owe(r);
		for (std::uint32_t i = 0; i < 12; ++i) r.w.Add(0xFF000001 + i, 7, 0.1 * i, 0.2, 0xFF800001 + i, 0x20);
		r.Frame();
		const auto lines = [](const char* text) { return std::count_if(g_log.begin(), g_log.end(), [&](const std::string& l) { return l.find(text) != std::string::npos; }); };
		const bool twelve = r.Precise() && r.state.sites.entries.size() == 12 && lines(" entered: instance=") == 5 && lines("LS ... and 7 more: 12 sites entered or came back") == 1;
		g_log.clear();
		owe(r);
		r.Load();
		owe(r);
		r.Frame();
		Check(twelve && r.Precise() && Logged("LS backfill records=12 ") && lines(" entered") == 0 && r.state.sites.entries.size() == 12,
			"backfill: twelve sites entered are five lines and a total; a second backfill that enters none says nothing of them");
	}
	{
		// The older base after a lost file: what it knows and the world does not is no loss of ids.
		Run r;
		r.Fill(200);
		for (std::uint32_t i = 100; i < 150; ++i) r.w.Remove(0xFF000100 + i);
		r.Load();
		owe(r);
		r.Frame();
		Check(r.Precise() && Count(r, kSite_Gone) == 50 && Count(r, kSite_Unverified) == 0 && Logged("LS not verified: 50 of 200"),
			"backfill: an older base with 50 of 200 not in the world: the walk ends and shows that ids work, the 50 are gone, precise");
	}
	{
		// Sites known before a session without the DLL keep their age; one touched there is young.
		Run r;
		r.Fill(3);
		for (std::uint32_t i = 0; i < 3; ++i) r.Of(0xFF000100 + i)->site.lastTouchHour = 10 + i;
		for (std::uint32_t i = 0; i < 3; ++i) r.w.SetFlags(0xFF800000 + i, 0x20);
		r.w.sites[0xFF000102].scanned = true;  // examined since
		r.w.Add(0xFF000200, 7, 1, 1, 0xFF800200, 0x20);
		r.hour = 500;
		owe(r);
		r.Load();
		owe(r);
		r.Frame();
		Check(r.Precise() && r.Of(0xFF000100)->site.lastTouchHour == 10 && r.Of(0xFF000101)->site.lastTouchHour == 11 && r.Of(0xFF000102)->site.lastTouchHour == 500 && r.Of(0xFF000200) &&
		          r.Of(0xFF000200)->site.lastTouchHour == 500,
			"backfill: a known site keeps the hour of its last touch; a new site, or a touch new to a known one, is of now");
	}
	{
		// An entry of the backfill has no layout. Gone, it comes back at its place all the same: by its creation, which names
		// it, by a touch, by the walk after a load.
		Run r;
		owe(r);
		for (std::uint32_t i = 1; i <= 3; ++i) r.w.Add(0xFF000000 + i, 7, 0.1 * i, 0.5, 0xFF800000 + i, 0x20);
		r.w.Add(0xFF000010, 7, 3, 3);
		r.Frame();
		const bool weak = r.Precise() && Count(r, kSite_Weak) == 3;
		const std::uint64_t first = r.Of(0xFF000001)->site.identity, second = r.Of(0xFF000002)->site.identity, third = r.Of(0xFF000003)->site.identity;
		for (std::uint32_t i = 1; i <= 3; ++i) r.w.Remove(0xFF000000 + i);
		r.Load();
		r.Frame();
		const bool gone = Count(r, kSite_Gone) == 3;
		r.w.Add(0xFF000021, 7, 0.1, 0.5, 0xFF800021);
		r.Create(0xFF000021);
		r.Frame();
		const Entry* const a = r.Of(0xFF000021);
		const bool created = a && a->site.identity == GeneratedIdentity("Starfield.esm", 0x100007, "Starfield.esm", kLayout + 1, 0.1, 0.5) && !(a->site.flags & kSite_Weak) &&
		                     a->site.revivals == 1 && (a->site.flags & kSite_Discovered) && r.state.sites.pending.empty();
		const auto& events = r.state.spine.events;
		Check(created && events.size() == 1 && events[0].kind == spine::kEvent_SiteIdentity && events[0].hour == r.hour && events[0].site == first && events[0].value == a->site.identity &&
		          events[0].body == a->site.planet,
			"events: a site that gets its real identity is written down with both");
		r.w.Add(0xFF000022, 7, 0.2, 0.5, 0xFF800022);
		r.Mark(0xFF800022);
		r.Frame();
		const Entry* const b = r.Of(0xFF000022);
		const bool touched = b && b->site.identity == second && b->site.revivals == 1;
		r.w.Add(0xFF000023, 7, 0.1 * 3, 0.5, 0xFF800023);
		r.w.Add(0xFF000024, 8, 0.1 * 3, 0.5, 0xFF800024);  // the same numbers on another planet
		r.Load();
		r.Frame();
		const Entry* const d = r.Of(0xFF000023);
		Check(weak && gone && created && touched && d && d->site.identity == third && Count(r, kSite_Gone) == 0 && r.state.sites.entries.size() == 3 && !r.Of(0xFF000024) && r.Precise(),
			"backfill: a gone entry without a layout comes back at its place, by its creation, a touch or the walk after a load; no second entry");
	}
}

static void TestLimit()
{
	Run r;
	r.Fill(2000);
	const bool full = r.state.sites.entries.size() == 2000 && r.state.sites.tombs.empty();
	// The three oldest: refused by CanRemove, under the player's feet, a quest's; the fourth may go.
	for (std::uint32_t i = 0; i < 2000; ++i) r.Of(0xFF000100 + i)->site.lastTouchHour = 1000 + i;
	r.w.refused = { 0xFF000100 };
	r.w.Stand(0xFF000101);
	r.hour = 1001;
	r.Frame(1000);
	r.Of(0xFF000102)->site.kind = kKind_Quest;
	const std::uint64_t fourth = r.Of(0xFF000103)->site.identity;
	r.hour = 5000;
	r.w.asked = 0;
	r.w.Add(0xFF00F000, 7, 3, 3, 0xFF80F000);
	r.w.Marker(0x5000, r.w.Cell(9999));  // a fixed place does not count
	r.Create(0xFF00F000);
	r.Mark(0xFF80F000);
	r.Mark(0x5000);
	r.Frame();
	const SiteData& d = r.state.sites;
	Check(full && d.entries.size() == 2001 && r.Of(0xFF00F000) && !r.Of(0xFF000103) && r.Of(0xFF000100) && r.Of(0xFF000101) && r.Of(0xFF000102) && d.tombs.size() == 1 &&
	          d.tombs[0].identity == fourth && d.tombs[0].reason == kRemoval_Limit && d.tombs[0].hour == 5000 && r.Goes(0xFF000103) && !r.Goes(0xFF000100) && r.w.asked == 2 &&
	          (r.Of(0xFF000100)->site.flags & kSite_Pinned) && g_ledger.Protected() == 2000 && !r.w.badLock,
		"limit: site 2,001 pushes out the oldest that may go; one CanRemove refuses, the player's and a quest's stay; a fixed place does not count");
	const auto& events = r.state.spine.events;
	Check(events.size() == 1 && events[0].kind == spine::kEvent_SiteLeft && events[0].hour == 5000 && events[0].site == fourth && events[0].value == 1003 && events[0].body.local == kBodyForms + 8,
		"events: a site that leaves at the limit is written down with its last touch");
	// Found again: the same identity, its history starts anew.
	const bool pend = d.pending.size() == 1 && d.pending[0].instance.local == 0xFF000103 && d.pending[0].layout.local == kLayout + 1 && d.pending[0].longitude == 0.003;
	r.Mark(0xFF800003);
	r.Frame();
	const auto again = std::find_if(d.entries.begin(), d.entries.end(), [&](const Entry& e) { return e.site.longitude == 0.003 && e.site.latitude == -0.0015; });
	Check(pend && again != d.entries.end() && again->site.identity == fourth && !(again->site.flags & kSite_Weak) && again->site.revivals == 1 && again->site.discoveredHour == 5000 && d.entries.size() == 2001 &&
	          d.tombs.size() == 1 && d.tombs[0].identity != fourth,
		"limit: a site that left and is found again has the same identity, its history new, its tombstone gone");
	// Nothing may go: the ledger grows, and says so once.
	for (Entry& e : r.state.sites.entries) if (e.site.kind != kKind_Fixed) e.site.kind = kKind_Quest;
	r.w.Add(0xFF00F001, 7, 3, 4, 0xFF80F001).requested = true;
	r.Mark(0xFF80F001);
	r.Frame();
	r.Frame(61000);
	Check(d.entries.size() == 2002 && std::count_if(g_log.begin(), g_log.end(), [](const std::string& l) { return l.find("the ledger grows") != std::string::npos; }) == 1,
		"limit: with every site pinned the ledger grows past it, one line");
	Run s;
	SetLe<std::uint32_t>(s.w.setting + game::kSetting_Value, 250);
	s.Fill(3);
	Check(game::Load32(s.w.setting + game::kSetting_Value) == 250 && Logged("LS !!!! uPlanetContentMaxSavedOverlays is 250"), "limit: a count limit that is not vanilla's is left alone");
}

// A full ledger and a backfill: what has left at the limit stays out, though the engine still holds it and its mark.
static void TestLeftSites()
{
	constexpr std::uint32_t kAll = 2300, kFirst = 0xFF010000, kMarks = 0xFF900000;
	for (const bool made : { true, false }) {  // false: made without us, their layout is not known
		Run r;
		for (std::uint32_t i = 0; i < kAll; ++i) {
			r.w.Add(kFirst + i, 7 + i % 2, 0.001 * i, -0.0005 * i, kMarks + i, 0x20);
			if (made) r.Create(kFirst + i);
			r.Mark(kMarks + i);
			if (i % 100 == 99) {
				r.hour += 10;
				r.Frame();
			}
		}
		const auto kept = [&](std::uint32_t shift) {
			std::uint32_t n = 0;
			for (std::uint32_t i = 300; i < kAll; ++i) n += r.Of(kFirst + shift + i) != nullptr;
			return n;
		};
		const auto back = [&](std::uint32_t shift) {
			std::uint32_t n = 0;
			for (std::uint32_t i = 0; i < 300; ++i) n += r.Of(kFirst + shift + i) != nullptr;
			return n;
		};
		bool ok = r.state.sites.entries.size() == 2000 && kept(0) == 2000 && r.state.sites.tombs.size() == 300;
		// One entry that no place leads to, saved at once; then a new run of the game. It is dropped, and its successor takes its place.
		r.hour += 10;
		r.w.Add(0xFF0F0000, 7, 5, 5, 0xFF9F0000, 0x20);
		r.w.up = false;
		r.Mark(0xFF9F0000);
		r.Frame();
		r.w.up = true;
		r.hour += 10;
		r.Restart(0x4000);
		r.Frame();
		r.Frame();
		ok &= r.Precise() && Logged("LS backfill records=2301 discovered=2301") && kept(0x4000) == 1999 && back(0x4000) == 0 && r.Of(0xFF0F4000) && r.state.sites.entries.size() == 2000 &&
		      r.state.sites.tombs.size() == 301 && r.Goes(kFirst + 0x4000) && !r.Goes(kFirst + 0x4000 + 301) && Logged("301 sites that had left the ledger at its limit stay out");
		// A session without the DLL, or a lost file: the backfill is owed for another reason. Twice.
		for (std::uint32_t k = 2; k <= 3; ++k) {
			r.hour += 10;
			r.state.backfillOwed = true;
			r.Restart(0x4000);
			r.Frame();
			r.Frame();
			ok &= r.Precise() && kept(k * 0x4000) == 1999 && back(k * 0x4000) == 0 && r.state.sites.tombs.size() == 301;
		}
		if (made) {
			// The game deletes one that has left and makes it again: its tombstone has the identity of the copy.
			r.w.Remove(kFirst + 3 * 0x4000 + 9);
			r.Frame(60000);
			r.w.Add(0xFF0E0000, 7 + 9 % 2, 0.001 * 9, -0.0005 * 9, 0xFF9E0000, 0x20);
			r.Create(0xFF0E0000);
			r.Frame();
			r.state.backfillOwed = true;
			r.Load();
			r.Frame();
			ok &= r.Precise() && !r.Of(0xFF0E0000) && r.state.sites.tombs.size() == 301;
		}
		// The creation of one of them, seen again, changes nothing; a touch brings it back.
		const std::uint32_t one = kFirst + 3 * 0x4000 + 7;
		r.Create(one);
		r.Frame();
		r.state.backfillOwed = true;
		r.Load();
		r.Frame();
		ok &= !r.Of(one) && r.Precise();
		r.Mark(kMarks + 3 * 0x4000 + 7);
		r.hour += 10;
		r.Frame();
		Check(ok && r.Of(one) && !(r.Of(one)->site.flags & kSite_Weak) && r.state.sites.entries.size() == 2000 && !r.Goes(one) && !r.w.badLock,
			made ? "limit: a full ledger, 300 left at the limit: backfills over three restarts bring none of them back and push out no kept site for them; a touch does bring one back" :
			       "limit: the same for sites made without us, whose identity is a made-up one");
	}
	{
		// A site nobody has known yet enters by the backfill, also when the ledger is full.
		Run r;
		r.Fill(2000);
		r.hour += 10;
		r.w.Add(0xFF00F000, 7, 3, 3, 0xFF80F000, 0x20);
		r.state.backfillOwed = true;
		r.Load();
		r.Frame();
		Check(r.Of(0xFF00F000) && r.state.sites.entries.size() == 2000 && r.state.sites.tombs.size() == 1, "limit: a discovered site without a history still enters a full ledger by the backfill");
	}
}

// A site that left at the limit after a visit only, and is discovered or examined where this DLL does not see the event.
static void TestLeftAndTouched()
{
	for (const int how : { 0, 1, 2 }) {  // discovered without the DLL, examined without it, discovered in the frame before a save
		Run r;
		for (const std::uint32_t id : { 0xFF00F000u, 0xFF00F001u }) {
			r.w.Add(id, 7, 3, 3 + (id & 1), id + 0x800000);
			r.Create(id);
			r.w.Stand(id);
			r.Frame(2000);
		}
		r.w.Stand(0);
		r.Frame(2000);
		r.hour += 10;
		r.Fill(2000);
		const bool left = !r.Of(0xFF00F000) && !r.Of(0xFF00F001) && r.state.sites.tombs.size() == 2 && r.state.sites.tombs[0].flags == (kSite_Visited | kSite_Protected) && r.Goes(0xFF00F000);
		r.hour += 10;
		if (how == 1) {
			r.w.sites[0xFF00F000].scanned = true;
		} else {
			r.w.SetFlags(0xFF80F000, 0x23);
		}
		if (how == 2) {
			r.Mark(0xFF80F000);  // still in the queue when the save is made
		} else {
			r.state.backfillOwed = true;
		}
		r.Load();
		r.Frame();
		const Entry* const  e = r.Of(0xFF00F000);
		const std::uint16_t mark = how == 1 ? kSite_Examined : kSite_Discovered;
		bool ok = left && r.Precise() && e && (e->site.flags & (mark | kSite_Weak)) == mark && e->site.revivals == 1 && !r.Goes(0xFF00F000) && !r.Of(0xFF00F001) &&
		          r.state.sites.entries.size() == 2000 && r.state.sites.tombs.size() == 2;
		// It leaves again, with that mark: now the mark is the older one.
		r.hour += 10;
		if (e) r.Of(0xFF00F000)->site.lastTouchHour = 1;
		r.w.Add(0xFF00F002, 7, 4, 4, 0xFF80F002);
		r.Mark(0xFF80F002);
		r.Frame();
		ok &= !r.Of(0xFF00F000) && r.Of(0xFF00F002);
		r.state.backfillOwed = true;
		r.Load();
		r.Frame();
		Check(ok && r.Precise() && !r.Of(0xFF00F000) && Logged("LS 1 sites that had left the ledger at its limit stay out"),
			how == 0 ? "limit: a site that left after a visit and is discovered without the DLL is entered by the backfill and kept; left once more with that mark it stays out" :
			(how == 1 ? "limit: the same for one examined without the DLL" : "limit: the same for one whose discovery was still in the queue at a save"));
	}
}

static void TestTombs()
{
	Run r;
	for (std::uint32_t i = 0; i < limits::kKeepTombs; ++i) r.state.sites.tombs.push_back({ i + 1, 1, kRemoval_Limit, 0 });
	r.Fill(2010, 0xFF100000);
	Check(r.state.sites.entries.size() == 2000 && r.state.sites.tombs.size() == limits::kKeepTombs && r.state.sites.tombs[0].identity == 11, "limit: of those that left the newest 4,096 are kept");
}

// The session with its ledger: modes over loads, files without the ledger's sections, a load that fails or begins in between.
static void TestWithSession()
{
	Galaxy  w;
	Engine e = w.Pointers();
	g_ledger.Start(&e);
	Campaigns c(&g_ledger);
	const auto frame = [&] {
		w.Build();
		c.Frame();
	};
	const auto touch = [&](std::uint32_t i) {
		w.Add(0xFF000000 + i, 7, 0.1 * i, 0.2, 0xFF800000 + i, 0x20);
		g_ledger.OnCreated({ 7, kLayout, 0xFF000000 + i, 0.1 * i, 0.2, c.s.LoadsStarted(), 'B' });
		g_ledger.OnMarker(0xFF800000 + i, kTouch_Discovered, c.s.LoadsStarted());
	};
	frame();
	const bool fresh = c.Precise();
	touch(1);
	const auto inQueue = c.Save();  // not in step with a frame: the event is in the queue
	const auto queued = c.File(c.Folder(), c.Name(inQueue));
	frame();
	touch(2);
	frame();
	const auto s2 = c.Save();
	const auto f2 = c.File(c.Folder(), c.Name(s2));
	Check(fresh && queued.state.sites.entries.empty() && queued.state.sites.undrained.size() == 1 && queued.state.sites.undrained[0].reference.local == 0xFF800001 &&
	          f2.state.sites.entries.size() == 2 && f2.state.sites.undrained.empty(),
		"session with sites: a save writes the ledger, and the marker events still waiting into UNDR");

	// A file of stage W3: no section SITE.
	Bytes& bytes = c.files.folders[0][c.Folder()][c.Name(s2)].bytes;
	const Bytes whole = bytes;
	{
		save::Loaded l = f2;
		// Written again without the five sections: their tags become unknown ones without the carry flag.
		for (std::size_t at = save::kHeaderSize; at < bytes.size();) {
			const std::uint32_t length = save::GetLe<std::uint32_t>(bytes.data() + at + 16);
			for (const char* tag : { "SITE", "SITS", "PEND", "UNDR", "TOMB" }) {
				if (std::memcmp(bytes.data() + at, tag, 4) == 0) bytes[at] = 'x';
			}
			const std::size_t size = save::kSectionHeaderSize + length;
			SetLe(bytes.data() + at + size, save::Crc32(bytes.data() + at, size));
			at += size + 4;
		}
	}
	g_log.clear();
	w.Build();
	c.Load(s2, true, false);
	const bool open = !c.Precise();
	frame();
	const auto after = c.s.Copy();
	Check(open && Logged("is from before the site ledger") && Logged("LS backfill records=2 discovered=2") && c.Precise() && after.sites.entries.size() == 2 && !after.backfillOwed,
		"session with sites: a file from before the ledger is never precise with an empty one: it owes the backfill, which finds the sites");
	bytes = whole;

	// A failed load: amnesty until the ledger was held against the world again; the sites stay.
	c.Load(s2);
	const bool good = c.Precise();
	c.s.PreLoad();
	const bool during = !c.Precise();
	c.s.EndFailedLoad();
	const bool afterEnd = !c.Precise() || !c.s.InStep();
	w.up = false;
	w.Remove(0xFF000001);
	g_log.clear();
	frame();
	const bool held = !c.Precise() && Logged("why=failed load") && Logged("mode=amnesty");
	w.up = true;
	frame();
	Check(good && during && afterEnd && held && c.Precise() && c.s.Copy().sites.entries.size() == 2 && Logged("LS mode=precise"),
		"session with sites: a failed load goes back to precise only after the ledger was resolved again");

	// The frame job fails for good: nothing the ledger knew may let a site go, and the files owe the backfill.
	const auto beforeStop = c.Save();
	c.s.GiveUp();
	const bool stopped = !c.Precise() && c.s.InStep();
	const auto afterStop = c.Save();
	const auto stopFile = c.File(c.Folder(), c.Name(afterStop));
	c.s.PreLoad();
	g_globals.Set(s2);
	c.s.LoadDone();  // a load without a frame job
	Check(stopped && !c.Precise() && !c.File(c.Folder(), c.Name(beforeStop)).state.backfillOwed && stopFile.state.backfillOwed && stopFile.state.sites.entries.size() == 2,
		"session with sites: a frame job that has failed leaves amnesty for the session, over loads too; its saves owe the backfill");
	frame();

	// The global clock is not there: whether the DLL was away is not known.
	c.s.PreLoad();
	g_globals.Set(s2);
	c.s.LoadDone();
	w.Build();
	c.s.Frame(Clock{});
	const bool unknown = !c.Precise();
	frame();
	Check(unknown && c.Precise(), "session with sites: precise only once the save's clock was compared with its file's");
}

// The trip and the map read the names of the plugins with no lock held, while a save on its own thread adds one: its table moves
// then, and the memory the names were in goes to somebody else.
static void TestNamesWhileSaving()
{
	Galaxy w;
	Engine e = w.Pointers();
	w.Make(kPlugin + 0x108, game::kType_Planet);  // body 8 is the plugin's
	e.planetForm = [](std::uint32_t body) -> void* { return g_world->forms.at(body == 8 ? kPlugin + 0x108 : kBodyForms + body).get(); };
	g_ledger.Start(&e);
	static Traveler  trips;
	static MapSource map;
	Campaigns        c(&g_ledger, nullptr, &trips, &map);
	static Campaigns* campaign = nullptr;
	static bool       armed = false, whole = true, saved = false;
	campaign = &c;
	armed = saved = false;
	whole = true;
	save::FormEngine forms = e.forms;
	forms.lookupFile = [](void*, const char* name) -> void* {
		if (armed) {
			armed = false;
			std::thread saver([] {
				save::SaveReport r;
				g_ledger.OnMarker(kPlugin + 0x900, kTouch_Discovered, campaign->s.LoadsStarted());
				campaign->Save(&r);
				saved = r.what == What::Written && campaign->s.Copy().plugins.Names().size() == 2;
			});
			saver.join();
			std::vector<std::unique_ptr<char[]>> others;  // whoever gets the memory next
			for (std::size_t size = 32; size <= 256; size += 16) {
				for (int i = 0; i < 64; ++i) {
					others.push_back(std::make_unique<char[]>(size));
					std::memset(others.back().get(), 'x', size);
				}
			}
			whole &= std::strcmp(name, "Starfield.esm") == 0;
		}
		return g_world->File(name);
	};
	// The landing call is never reached here: the frame job alone reads the names.
	trips.Start();
	trips.Open(forms, travel::LandEngine{}, travel::RuleEngine{}, nullptr);
	map.Start(&forms);
	const auto frame = [&] {
		w.Build();
		c.Frame();
	};
	frame();
	w.Add(0xFF000001, 7, 0.1, 0.2, 0xFF800001, 0x20);
	g_ledger.OnCreated({ 7, kLayout, 0xFF000001, 0.1, 0.2, c.s.LoadsStarted(), 'B' });
	g_ledger.OnMarker(0xFF800001, kTouch_Discovered, c.s.LoadsStarted());
	frame();
	const auto state = c.s.Copy();
	const bool ready = state.sites.entries.size() == 1 && state.plugins.Names().size() == 1 && trips.Ask(state.sites.entries[0].site.identity, c.s.LoadsStarted());
	armed = true;
	frame();
	const bool trip = !armed && saved && whole && trips.Posted();
	trips.Start();
	// The same for the map, in a campaign whose table still has one name.
	c.Load(kNoGlobals);
	frame();
	const bool one = c.s.Copy().plugins.Names().size() <= 1;
	saved = false;
	map.Want();
	armed = true;
	frame();
	Check(ready && trip && one && !armed && saved && whole && map.Latest() && map.Latest()->Sites().size() == 1, "session: a save adds a plugin while the trip and the map read names: they read a table of their own");
	// A site on a planet of the plugin that came with that save, with no load in between.
	w.Add(0xFF000002, 8, 0.3, 0.4, 0xFF800002, 0x20);
	g_ledger.OnCreated({ 8, kLayout, 0xFF000002, 0.3, 0.4, c.s.LoadsStarted(), 'B' });
	g_ledger.OnMarker(0xFF800002, kTouch_Discovered, c.s.LoadsStarted());
	frame();
	const auto  after = c.s.Copy();
	const auto  on = std::find_if(after.sites.entries.begin(), after.sites.entries.end(), [](const auto& x) { return x.site.planet.local == 0x108; });
	const bool  there = on != after.sites.entries.end() && on->site.planet.plugin == 1;
	trips.Open(forms, travel::LandEngine{}, travel::RuleEngine{}, nullptr);
	Check(there && trips.Ask(on->site.identity, c.s.LoadsStarted()) && (frame(), trips.Posted()), "session: ... and that table follows the state's: a trip to a planet of the plugin that was added");
	trips.Start();
}

void TestSites()
{
	TestNamesWhileSaving();
	TestProtectedSet();
	TestProtectedSetStopped();
	TestIdentity();
	TestTouches();
	TestFarMarkers();
	TestRemovalAndRevival();
	TestReconcile();
	TestReconcileStrangers();
	TestNoRecord();
	TestReflag();
	TestPlaces();
	TestSamePosition();
	TestReplay();
	TestBackfill();
	TestLimit();
	TestLeftSites();
	TestLeftAndTouched();
	TestTombs();
	TestWithSession();
	// The marker's flag stores the backfill rests on (12.1 item 2); witnesses only, the DLL does not ask for them.
	const auto is = [](std::uint32_t at, std::initializer_list<std::uint8_t> bytes) { return std::equal(bytes.begin(), bytes.end(), g_image.begin() + at); };
	Check(is(0x208046B, { 0x83, 0x48, 0x18, 0x20 }) && is(0x206AAE8, { 0x8B, 0x40, 0x18, 0xD1, 0xE8, 0x24, 0x01 }) && is(0x2076408, { 0x0F, 0xB6, 0x40, 0x18, 0x24, 0x01 }),
		"exe: SetMarkerDiscovered stores bit 5 of the flags at +0x18; travel is bit 1, visible bit 0");
	// The marker is marked before its event is sent: or ecx, 0x23 and the store, then the call; the scan's store 0x13070C0, then the call.
	Check(is(0x1A600F1, { 0x83, 0xC9, 0x23, 0x41, 0x89, 0x4E, 0x18 }) && is(0x1A601DE, { 0xE8, 0x1D, 0x91, 0x86, 0x00 }) && is(0x15998A2, { 0xE8, 0x19, 0xD8, 0xD6, 0xFF }) &&
	          is(0x1599D88, { 0xE8, 0x73, 0xF5, 0xD2, 0x00 }),
		"exe: the discovery loop and the scan action store the touch before they send the event");
	// The table of record names: the types from REFR to PHZD; the engine's own look-up of a marker asks for REFR.
	Check(is(0x58CEB00 + 0x49 * 16 + 8, { 'C', 'E', 'L', 'L', 0x49 }) && is(0x58CEB00 + game::kType_FirstReference * 16 + 8, { 'R', 'E', 'F', 'R', 0x4A }) &&
	          is(0x58CEB00 + game::kType_LastReference * 16 + 8, { 'P', 'H', 'Z', 'D', 0x55 }) && is(0x58CEB00 + game::kType_Worldspace * 16 + 8, { 'W', 'R', 'L', 'D', 0x56 }) &&
	          is(0x17DEBEC, { 0x80, 0x78, 0x2E, 0x4A }),
		"exe: the form types 0x4A to 0x55 are the references, a cell is 0x49 and a worldspace 0x56");
	// CreateSite: byte +0x30 is 1 when [rbp + 0x7F] is 1 and the request's type is not 1.
	Check(is(0x18ABB8B, { 0x83, 0x7D, 0x7F, 0x01, 0x75, 0x09, 0x83, 0xF9, 0x01, 0x74, 0x04, 0xB0, 0x01, 0xEB, 0x02, 0x32, 0xC0, 0x88, 0x47, 0x30 }), "exe: CreateSite sets the scan byte under a condition");
}
