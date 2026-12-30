#pragma once
// A campaign on Linux: the session with its files in memory and the five globals as the engine keeps them. Used by
// HostTestSave.cpp and HostTestSites.cpp.
#include "HostTest.h"

#include "CampaignId.h"
#include "CoSave.h"
#include "Files.h"
#include "Ledger.h"
#include "Notice.h"
#include "Session.h"

#include <array>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace hosttest
{
	using namespace ls;
	using namespace ls::save;
	using Bytes = std::vector<std::uint8_t>;

	struct MemoryFiles : Files
	{
		struct Entry
		{
			Bytes         bytes;
			std::uint64_t modified = 0;
		};
		std::map<std::string, std::map<std::string, Entry>> folders[2];  // [trash][campaign][name]
		std::vector<std::string>                            bad;
		std::uint64_t                                       now = 1000;
		bool                                                failWrites = false, unreadable = false;
		int                                                 writes = 0;

		WriteReport Write(const std::string& c, const std::string& n, const Bytes& b) override
		{
			++writes;
			WriteReport r;
			if (failWrites) {
				r.step = "write";
				r.error = 112;
				return r;
			}
			folders[0][c][n] = { b, ++now };
			r.ok = true;
			return r;
		}
		FileRead Read(const std::string& c, const std::string& n, bool trash, Bytes& b) override
		{
			const auto& f = folders[trash][c];
			const auto  at = f.find(n);
			if (at == f.end()) return FileRead::Missing;
			if (unreadable) return FileRead::Unreadable;
			b = at->second.bytes;
			return FileRead::Ok;
		}
		std::vector<FileInfo> List(const std::string& c, bool trash) override
		{
			std::vector<FileInfo> out;
			for (const auto& [name, entry] : folders[trash][c]) {
				FileInfo i;
				i.name = name;
				i.modifiedMs = entry.modified;
				if (ParseFileName(name, i.seq, i.key)) out.push_back(i);
			}
			return out;
		}
		bool Move(const std::string& c, const std::string& n, bool toTrash) override
		{
			auto node = folders[!toTrash][c].extract(n);
			if (node.empty()) return false;
			folders[toTrash][c].insert(std::move(node));
			return true;
		}
		bool MarkBad(const std::string& c, const std::string& n) override
		{
			bad.push_back(n);
			return folders[0][c].erase(n) == 1;
		}
		bool DeleteFromTrash(const std::string& c, const std::string& n) override { return folders[1][c].erase(n) == 1; }
	};

	struct Globals  // the five forms, as the engine keeps them, and what a save holds of them
	{
		alignas(8) std::uint8_t form[5][0x60] = {};
		using Values = Cells::Raw;
		void Init(std::uint8_t index = 0x12)
		{
			std::memset(form, 0, sizeof(form));
			for (std::uint32_t i = 0; i < 5; ++i) {
				form[i][game::kForm_Type] = game::kType_Global;
				SetLe(form[i] + game::kForm_Id, std::uint32_t{ index } << 24 | (0x800 + i));
			}
		}
		float Get(int i) const { return game::At<float>(form[i], game::kGlobal_Value); }
		void  Set(const std::array<float, 5>& v)
		{
			for (int i = 0; i < 5; ++i) SetLe(form[i] + game::kGlobal_Value, v[static_cast<std::size_t>(i)]);
		}
		std::array<float, 5> All() const { return { Get(0), Get(1), Get(2), Get(3), Get(4) }; }
	};
	inline Globals              g_globals;
	inline bool                 g_formGone = false;
	inline std::uint64_t        g_random = 1;
	inline bool                 g_randomFails = false;
	inline std::uint64_t        g_micros = 0;

	struct Campaigns  // one session with a console-like driver
	{
		MemoryFiles files;
		Session     s;
		sites::Ledger* ledger = nullptr;
		spine::Spine*  world = nullptr;
		sites::Traveler*  trips = nullptr;
		sites::MapSource* map = nullptr;
		float       days = 100;

		explicit Campaigns(sites::Ledger* sites = nullptr, spine::Spine* spine = nullptr, sites::Traveler* traveler = nullptr, sites::MapSource* view = nullptr) :
			ledger(sites), world(spine), trips(traveler), map(view)
		{
			Boot();
		}
		void Boot()  // the game starts
		{
			notice::Reset();
			g_log.clear();
			g_globals.Init();
			g_formGone = false;
			g_randomFails = false;
			Session::Outside o;
			o.files = &files;
			o.random = [](void* out, std::size_t size) {
				for (std::size_t i = 0; i < size; ++i) {
					g_random = g_random * 6364136223846793005u + 1442695040888963407u;
					static_cast<std::uint8_t*>(out)[i] = static_cast<std::uint8_t>(g_random >> 33);
				}
				return !g_randomFails;
			};
			o.utcMs = []() -> std::uint64_t { return 1767225600000u; };
			o.micros = []() -> std::uint64_t { return ++g_micros; };
			o.gameVersion = 1;
			o.pluginVersion = 2;
			o.ledger = ledger;
			o.spine = world;
			o.trips = trips;
			o.map = map;
			s.Start(o);
			Refresh();
		}
		bool Refresh()
		{
			const char* why = "";
			return s.cells.Refresh([](std::uint32_t id) -> void* { return g_formGone && id == 0x12000803 ? nullptr : (id >> 24) == 0x12 ? g_globals.form[(id & 0xFFFFFF) - 0x800] : nullptr; },
				0x12, why);
		}
		Clock Now() const { return { true, days }; }
		void  Frame() { s.Frame(Now()); }
		// A save: the seat, then the engine keeps the globals.
		std::array<float, 5> Save(SaveReport* report = nullptr)
		{
			const SaveReport r = s.PreSave(Now());
			if (report) *report = r;
			return g_globals.All();
		}
		void Load(const std::array<float, 5>& values, bool good = true, bool frame = true)
		{
			s.PreLoad();
			if (good) {
				g_globals.Set(values);
				s.LoadDone();
			} else {
				s.EndFailedLoad();
			}
			if (frame) Frame();
		}
		std::string  Folder() { return FolderName(s.Copy().campaign); }
		std::string  Name(const std::array<float, 5>& v) const { return FileName(static_cast<std::uint32_t>(v[3]), static_cast<std::uint32_t>(v[4])); }
		bool         Precise() const { return s.CurrentMode() == Mode::Precise; }
		Loaded       File(const std::string& folder, const std::string& name)
		{
			Loaded l;
			const Bytes& b = files.folders[0][folder][name].bytes;
			const char*  why = "";
			save::Read(b.data(), b.size(), l, why);
			return l;
		}
	};
	using What = SaveReport::What;
	constexpr std::array<float, 5> kNoGlobals = {};
}
