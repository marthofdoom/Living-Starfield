#pragma once
// Part of LoadTest.cpp: the per-save file through the finished DLL's own seats, release and dev (Docs/PLAN-STARTER.md 3.5,
// 4.2 to 4.5, 12.1 item 9). A small model of the engine's save and load stands behind SV1, LD2 and LD1: a save keeps the
// five campaign globals as they are when its original runs, a load puts them back. What the DLL did is seen in the files,
// the globals, the player messages and the log.
namespace
{
	using Kept = std::array<float, 5>;  // what a save holds of the five globals
	constexpr Kept kNothing = {};       // a save from before the plugin
	alignas(16) std::uint8_t g_calendar[0x40], g_daysPassed[0x60];
	constexpr std::uint32_t  kCalendar = 0x5FDCDF8, kResetState = 0x5FB5608, kWaitSlot = 0x3A3F1C8;
	constexpr std::uint32_t  kMakeString = 0x28CBA80, kNoticeSource = 0x14915A0, kSendEvent = 0x22C9300, kReleaseString = 0x28CAEA0, kNoticeVtable = 0x4C7E350;

	Kept Campaign() { return { Get<float>(g_campaign[0], 0x48), Get<float>(g_campaign[1], 0x48), Get<float>(g_campaign[2], 0x48), Get<float>(g_campaign[3], 0x48), Get<float>(g_campaign[4], 0x48) }; }
	void SetCampaign(const Kept& v)
	{
		for (int i = 0; i < 5; ++i) {
			Put<float>(g_campaign[i], 0x48, v[static_cast<std::size_t>(i)]);
		}
	}

	// --- the engine's part ---
	enum class Reader
	{
		Good,
		False,
		Cpp,
		AccessViolation,
	} g_reader = Reader::Good;
	Kept g_saved{}, g_toLoad{}, g_seenByReader{};
	int  g_saves = 0, g_reads = 0, g_afterLoads = 0;
	void (*g_onSave)() = nullptr;  // the engine's own work in a save
	std::string g_startIni;        // for StartSaves; empty: no test ini
	std::uintptr_t ModelSave(std::uintptr_t)
	{
		++g_saves;
		g_saved = Campaign();
		if (g_onSave) {
			g_onSave();
		}
		return 0x11;
	}
	std::uintptr_t ModelRead(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t)
	{
		++g_reads;
		g_seenByReader = Campaign();
		SetCampaign({ 77, 77, 77, 77, 77 });  // half way through
		switch (g_reader) {
		case Reader::False: return 0xFFFFFFFFFFFFFF00;
		case Reader::Cpp: throw 1234;
		case Reader::AccessViolation: *reinterpret_cast<volatile int*>(8) = 1; break;
		default: break;
		}
		SetCampaign(g_toLoad);
		return 0x101;
	}
	std::uintptr_t ModelAfterLoad(std::uintptr_t, std::uintptr_t)
	{
		++g_afterLoads;
		return 0x22;
	}

	using OneFn = std::uintptr_t (*)(std::uintptr_t);
	using FourFn = std::uintptr_t (*)(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t);
	Kept Save()  // 0x183C830, on a thread of its own, as a menu save
	{
		std::thread([] { reinterpret_cast<OneFn>(Through(kRelease[0].at))(1); }).join();
		return g_saved;
	}
	// 0x1841610: the reader; only when it says true the after-load work.
	void LoadCalls()
	{
		if (reinterpret_cast<FourFn>(Through(kRelease[1].at))(1, 2, 3, 4) & 0xFF) {
			reinterpret_cast<TwoFn>(Through(kRelease[2].at))(1, 1);
		}
	}
	bool LoadCallsCaught()  // the outer handler of the engine; no object to unwind here
	{
		__try {
			LoadCalls();
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			return true;
		}
		return false;
	}
	void EndOfLoad()  // what the load watch looks at
	{
		Put<std::uint64_t>(g_manager, 0x950, Get<std::uint64_t>(g_manager, 0x950) + 1000);
		g_clock += 3000;
	}
	void Load(const Kept& values, Reader how = Reader::Good)
	{
		g_toLoad = values;
		g_reader = how;
		std::thread([] { LoadCalls(); }).join();
		EndOfLoad();
		g_reader = Reader::Good;
	}
	void Frames(int n)
	{
		for (int i = 0; i < n; ++i) {
			g_clock += 16;
			Frame(Image());
		}
	}

	// --- the player message ---
	std::vector<std::string> g_messages;
	struct FarTravelSeen
	{
		void *        ship, *from, *to;
		std::uint32_t step;
	};
	std::vector<FarTravelSeen> g_farTravel;
	int                      g_badMessages = 0, g_stringsReleased = 0;
	void*                    FakeMakeString(void** slot, const char* text, bool keepCase)
	{
		g_badMessages += !keepCase || *slot != nullptr;
		*slot = const_cast<char*>(text);
		return slot;
	}
	void* FakeNoticeSource() { return g_console; }
	void  FakeSendEvent(void* source, void** carrier)
	{
		auto* const event = static_cast<std::uint8_t*>(carrier[1]);
		if (carrier[0] == Image() + 0x4D46B40) {  // far travel: the forms are LoadTestMap.h's to judge
			g_farTravel.push_back({ Get<void*>(event, 0), Get<void*>(event, 8), Get<void*>(event, 0x10), Get<std::uint32_t>(event, 0x18) });
			g_badMessages += carrier[2] != source || source != Image() + 0x82DB7D0;
			return;
		}
		g_badMessages += source != g_console || carrier[2] != source || carrier[0] != Image() + kNoticeVtable || Get<std::uint16_t>(event, 0x10) != 1 ||
		                 Get<void*>(event, 8) != nullptr || GetCurrentThreadId() != Get<std::uint32_t>(Image(), kMainThreadId);
		g_messages.emplace_back(Get<const char*>(event, 0));
	}
	void FakeReleaseString(void** slot)
	{
		++g_stringsReleased;
		*slot = nullptr;
	}

	// --- the files ---
	std::wstring Root() { return TestFolder() + L"__MO_Saves\\LivingStarfield\\"; }
	std::vector<std::string> Names(const std::wstring& folder, bool folders = false)
	{
		std::vector<std::string> out;
		WIN32_FIND_DATAW         data;
		const HANDLE             find = FindFirstFileW((folder + L"*").c_str(), &data);
		if (find == INVALID_HANDLE_VALUE) {
			return out;
		}
		do {
			std::string name;
			for (const wchar_t* c = data.cFileName; *c; ++c) {
				name += static_cast<char>(*c);
			}
			if (((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) == folders && name[0] != '.') {
				out.push_back(name);
			}
		} while (FindNextFileW(find, &data));
		FindClose(find);
		std::sort(out.begin(), out.end());
		return out;
	}
	void DeleteTree(const std::wstring& folder)
	{
		for (const std::string& f : Names(folder)) {
			DeleteFileW((folder + std::wstring(f.begin(), f.end())).c_str());
		}
		for (const std::string& f : Names(folder, true)) {
			DeleteTree(folder + std::wstring(f.begin(), f.end()) + L"\\");
		}
		RemoveDirectoryW(folder.substr(0, folder.size() - 1).c_str());
	}
	std::wstring FolderOf(const Kept& v)
	{
		std::wstring out;
		for (std::size_t i = 0; i < 9; ++i) {
			wchar_t text[4];
			swprintf_s(text, L"%02X", (static_cast<std::uint32_t>(v[i / 3]) >> (i % 3 * 8)) & 0xFF);
			out += text;
		}
		return Root() + out + L"\\";
	}
	std::wstring NameOf(const Kept& v)
	{
		wchar_t text[32];
		swprintf_s(text, L"s%08u-%06X.lsv", static_cast<std::uint32_t>(v[3]), static_cast<std::uint32_t>(v[4]));
		return text;
	}
	std::wstring FileOf(const Kept& v) { return FolderOf(v) + NameOf(v); }
	bool         Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
	std::uint32_t Crc(const std::uint8_t* data, std::size_t size)
	{
		std::uint32_t c = ~0u;
		for (std::size_t i = 0; i < size; ++i) {
			c ^= data[i];
			for (int k = 0; k < 8; ++k) {
				c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			}
		}
		return ~c;
	}
	// The file this save names is there, whole, and says so itself.
	bool GoodFile(const Kept& v, std::uint8_t flagsWant, std::uint8_t flagsMask = 0xFF)
	{
		const auto   b = ReadAll(FileOf(v));
		std::uint8_t campaign[9];
		for (std::size_t i = 0; i < 9; ++i) {
			campaign[i] = static_cast<std::uint8_t>(static_cast<std::uint32_t>(v[i / 3]) >> (i % 3 * 8));
		}
		return b.size() > 72 && std::memcmp(b.data(), "LSSV", 4) == 0 && Get<std::uint32_t>(b.data(), 68) == Crc(b.data(), 68) && std::memcmp(b.data() + 12, campaign, 9) == 0 &&
		       Get<std::uint32_t>(b.data(), 24) == static_cast<std::uint32_t>(v[3]) && Get<std::uint32_t>(b.data(), 28) == static_cast<std::uint32_t>(v[4]) &&
		       (b[21] & flagsMask) == flagsWant;
	}
	std::size_t FileCount()
	{
		std::size_t n = Names(Root()).size();
		for (const std::string& f : Names(Root(), true)) {
			const std::wstring folder = Root() + std::wstring(f.begin(), f.end()) + L"\\";
			n += Names(folder).size() + Names(folder + L"trash\\").size();
		}
		return n;
	}

	void SaveModel()  // after Begin
	{
		Put<void*>(Image(), kCalendar, g_calendar);
		Put<void*>(g_calendar, 0x30, g_daysPassed);
		Put<float>(g_daysPassed, 0x48, 100.0f);
		DeleteTree(Root());
		g_redirects.push_back({ kSaveGame1, {}, reinterpret_cast<const void*>(&ModelSave), {}, 0 });
		g_redirects.push_back({ kReadSave, {}, reinterpret_cast<const void*>(&ModelRead), {}, 0 });
		g_redirects.push_back({ kAfterLoad, {}, reinterpret_cast<const void*>(&ModelAfterLoad), {}, 0 });
		g_redirects.push_back({ kMakeString + 10, {}, reinterpret_cast<const void*>(&FakeMakeString), {}, 0 });
		g_redirects.push_back({ kNoticeSource + 13, { 0x48, 0x83, 0xC4, 0x28 }, reinterpret_cast<const void*>(&FakeNoticeSource), {}, 0 });  // add rsp, 0x28
		g_redirects.push_back({ kSendEvent + 11, {}, reinterpret_cast<const void*>(&FakeSendEvent), {}, 0 });
		g_redirects.push_back({ kReleaseString + 10, { 0x48, 0x83, 0xC4, 0x40, 0x41, 0x5C }, reinterpret_cast<const void*>(&FakeReleaseString), {}, 0 });  // add rsp, 0x40; pop r12
	}
	bool StartSaves()
	{
		SaveModel();
		DeleteFileW((TestFolder() + L"Data\\SFSE\\Plugins\\LivingStarfield-test.ini").c_str());
		if (!g_startIni.empty()) {
			WriteIni(g_startIni);
		}
		if (!LoadPlugin()) {
			return false;
		}
		Redirects(Image(), true);
		DataLoaded();
		return g_task && Logged("LS installed SV1") && Logged("LS campaign A=0 B=0 C=0 seq=0 key=0");
	}

	// The two sites of ScenarioSites through the scan's CreateSite call, on another thread.
	void MakeCreations(std::uint32_t body, const double (&positions)[2][2])
	{
		std::thread([&] {
			for (const auto& position : positions) {
				reinterpret_cast<SiteFn>(Through(kRelease[11].at))(body, 0, reinterpret_cast<std::uintptr_t>(g_layout), reinterpret_cast<std::uintptr_t>(position), 0, 0, 0, 0, 0, 0, 0);
			}
		}).join();
	}

	// ---------------- the scenarios

	void ScenarioSaves()
	{
		Check(StartSaves() && Campaign() == kNothing, "saves: the group S-save is installed; no campaign before the first frame");
		const Kept early = Save();
		Check(early == kNothing && g_saves == 1 && FileCount() == 0, "saves: a save before the first frame: the engine saves, no file, the globals stay 0");
		Frames(1);
		const Kept fresh = Campaign();
		Check(FolderOf(fresh) != FolderOf(kNothing) && fresh[3] == 0 && Logged("LS campaign new") && Logged("mode=precise backfill=0"), "saves: the first frame makes a campaign");
		const Kept one = Save();
		Check(one == Campaign() && one[3] == 1 && one[4] != 0 && GoodFile(one, 4) && FileCount() == 1 && FolderOf(one) == FolderOf(fresh),
			"saves: the five globals are stored before the engine's own work, and the file they name is there and whole");
		Frames(1);
		char line[200];
		std::snprintf(line, sizeof(line), "LS save s%08u-%06X.lsv bytes=", 1u, static_cast<unsigned>(one[4]));
		Check(Logged(line) && Logged("serialize.us=") && Logged("flush.us=") && Logged(" main=0") && Logged("LS save without a file of its own"),
			"saves: one line per save with its times and thread; the first one is said to have no file");
		const Kept two = Save();
		Check(two[3] == 2 && two[4] != one[4] && GoodFile(two, 4) && FileCount() == 2, "saves: the next save has a file of its own");

		// The same save twice.
		const std::string read = "LS file s00000001-";
		Load(one);
		Check(g_seenByReader == kNothing && Campaign() == one, "saves: during a load the globals are 0 until the save's own values come");
		const Kept between = Save();
		Check(between == one && FileCount() == 2, "saves: a save between the load and the next frame: no file, it names the file it was loaded from");
		Frames(1);
		Load(one);
		Frames(1);
		Check(Count(read.c_str()) == 2 && Count("mode=precise") == 3 && Logged("LS load begins tid=") && Logged("LS load ended tid="), "saves: the same save loaded twice is read twice; precise again");
		const Kept branch = Save();
		Check(branch[3] == 2 && branch[4] != two[4] && FileCount() == 3 && GoodFile(two, 4) && GoodFile(branch, 4), "saves: a save from an older one is written beside the newer one");

		// The reader fails in three ways; every time the end is counted once: the job runs on, and saves are written again.
		int  n = 0;
		Kept last = branch;
		for (const Reader how : { Reader::False, Reader::Cpp, Reader::AccessViolation }) {
			const int after = g_afterLoads;
			bool      left = how == Reader::False;
			if (how == Reader::False) {
				Load(two, how);
			} else {
				g_toLoad = two;
				g_reader = how;
				PretendToBeGame(kOwnBase);
				if (how == Reader::Cpp) {
					try {
						LoadCalls();
					} catch (int e) {
						left = e == 1234;
					}
				} else {
					left = LoadCallsCaught();
				}
				PretendToBeGame();
				g_reader = Reader::Good;
				EndOfLoad();
			}
			const bool restored = Campaign() == last;
			const Kept inWindow = Save();
			const bool none = inWindow == last && FileCount() == static_cast<std::size_t>(3 + n);
			Frames(1);
			const Kept next = Save();
			++n;
			const bool ok = left && restored && none && g_afterLoads == after && next[3] == last[3] + 1 && GoodFile(next, 4) && FolderOf(next) == FolderOf(one) &&
			                Count("LS reconcile why=failed load") == static_cast<std::size_t>(n) && Count("LS load failed tid=") == static_cast<std::size_t>(n);
			std::snprintf(line, sizeof(line), "saves: a load whose reader %s: the globals are given back, the end is counted once, saves are written again",
				how == Reader::False ? "says false" : how == Reader::Cpp ? "is left by a C++ exception" : "is left by an access violation its caller handles");
			Check(ok, line);
			last = next;
		}
		// Finding 1 of the first review: a failed load, then a good load of another campaign, then a save.
		Load(two, Reader::False);
		Load(kNothing);
		Frames(1);
		const Kept other = Save();
		Check(FolderOf(other) != FolderOf(one) && other[3] == 1 && GoodFile(other, 1 | 4 | 8) && Logged("from before this plugin"),
			"saves: then a good load of a save from before the plugin: another campaign, which owes a backfill; its file is its own");
		Frames(400);
		Check(!Logged("load seen by one detector only"), "saves: every load was seen by the load watch and by LD2");
		Put<std::uint64_t>(g_manager, 0x950, Get<std::uint64_t>(g_manager, 0x950) + 1000);
		g_clock += 5000;
		Frames(1);
		Check(Logged("LS load seen=GapLoad"), "saves: (a load the seat LD2 has not seen)");
		Frames(400);
		Check(Count("LS !!!! load seen by one detector only: the load watch, not the seat LD2") == 1, "saves: a load that only the load watch saw is said once");
		Check(g_messages.empty() && !Logged("dropped="), "saves: no player message in all that");
	}

	// A save while a load is open: from inside the reader.
	void ScenarioOpenLoad()
	{
		Check(StartSaves(), "openload: installed");
		Frames(1);
		const Kept one = Save();
		static bool         ran = false;
		static std::size_t  logBefore = 0;
		static float        spacing = 0;
		g_redirects.push_back({ kAfterLoad, {}, reinterpret_cast<const void*>(+[](std::uintptr_t, std::uintptr_t) -> std::uintptr_t {
			                       reinterpret_cast<OneFn>(Through(kRelease[0].at))(1);
			                       Option(2) = 600;
			                       logBefore = ReadLog().size();
			                       Frames(100);  // the main loop goes on while the worker loads
			                       ran = ReadLog().size() != logBefore;
			                       spacing = Global(1);
			                       return 0; }),
			{}, 0 });
		Redirects(Image(), true);
		g_toLoad = one;
		LoadCalls();
		Check(FileCount() == 1 && g_saved == one && !ran && spacing == 400, "openload: a save while a load is open: no file; the frame job does nothing at all until the load has ended");
		Frames(30);
		Check(Count("LS !!!! save during load, skipped") == 1 && Global(1) == 600 && Logged("mode=precise"), "openload: afterwards the save is said, the options are applied, the state is read");
	}

	// The two undo cases of 4.5 point 2: the thunks of a group that is not whole do nothing of their own.
	void ScenarioHalf()
	{
		SaveModel();
		bool all = true;
		int  cases = 0;
		for (int seat = 0; seat < 3; ++seat) {
			for (const bool undoFails : { false, true }) {
				DeleteTree(Root());
				g_messages.clear();
				SetCampaign(kNothing);
				bool ok = LoadPlugin();
				void* const real = HookImport(g_dll, "VirtualProtect", reinterpret_cast<void*>(&FakeVirtualProtect));
				g_realProtect = reinterpret_cast<VirtualProtectFn>(real);
				g_refuseAt = kBase + kRelease[seat].at;
				g_refuseGroupAfter = undoFails;
				g_refused = 0;
				Redirects(Image(), true);
				DataLoaded();
				g_refuseAt = 0;
				g_refuseGroupAfter = false;
				HookImport(g_dll, "VirtualProtect", real);
				int changed = 0;
				for (int i = 0; i < 3; ++i) {
					changed += std::memcmp(Image() + kRelease[i].at, g_pristine.data() + kRelease[i].at, 5) != 0;
				}
				ok &= g_task && changed == (undoFails ? seat : 0) && Count("LS !!!! could not undo seat") == static_cast<std::size_t>(changed);
				ok &= Logged("LS !!!! seat group S-save: could not write seat") && Logged("LS !!!! seat group S-save: not installed: ") && !Logged("LS REFUSED");
				Frames(2);
				const Kept values = { 1, 2, 3, 4, 5 };
				SetCampaign(values);
				g_saves = g_reads = g_afterLoads = 0;
				ok &= Save() == values && Campaign() == values && FileCount() == 0;
				g_toLoad = { 6, 7, 8, 9, 10 };
				LoadCalls();
				ok &= g_seenByReader == values && Campaign() == g_toLoad && g_saves == 1 && g_reads == 1 && g_afterLoads == 1;
				g_reader = Reader::False;
				LoadCalls();
				g_reader = Reader::Good;
				ok &= Campaign() == Kept{ 77, 77, 77, 77, 77 };  // nothing is given back either: vanilla
				Option(2) = 300.0f + 50 * cases;
				Frames(40);
				ok &= Global(1) == 300.0f + 50 * cases;  // the job runs: no load is thought open
				ok &= Campaign() == Kept{ 77, 77, 77, 77, 77 } && !Logged("LS load begins") && !Logged("LS campaign new") && FileCount() == 0;
				ok &= g_messages.size() == 2 && g_messages[0].find("saving its own data is off") != std::string::npos && g_messages[1].find("the number of sites on a world is the game's") != std::string::npos;
				if (!ok) {
					std::printf("     seat %d undoFails=%d changed=%d messages=%zu: not as expected\n", seat, undoFails, changed, g_messages.size());
				}
				all &= ok;
				++cases;
				Redirects(Image(), false);
				RestoreSeats(Image(), g_pristine);
			}
		}
		Check(all && cases == 6, "half: each write of S-save failing in turn, its undo working or failing too: a save, a load and a failed load run as without the plugin; one message, and one that the site quotas are the game's");
	}

	// The order of one write, seen at the DLL's imports.
	std::vector<std::string> g_steps;
	bool                     g_failMove = false, g_record = false;
	int                      g_failMoves = 0;  // this many renames fail first
	std::string              Narrow(const wchar_t* path)
	{
		std::string out;
		for (path = wcsrchr(path, L'\\') ? wcsrchr(path, L'\\') + 1 : path; *path; ++path) {
			out += static_cast<char>(*path);
		}
		return out.size() > 20 ? out.substr(20) : "";  // what follows sNNNNNNNN-KKKKKK.lsv
	}
	decltype(&FlushFileBuffers) g_realFlush = nullptr;
	decltype(&MoveFileExW)      g_realMove = nullptr;
	decltype(&CreateFileW)      g_realCreate = nullptr;
	HANDLE WINAPI RecordCreate(LPCWSTR path, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD how, DWORD flags, HANDLE from)
	{
		if (g_record) g_steps.push_back("create" + Narrow(path));
		return g_realCreate(path, access, share, security, how, flags, from);
	}
	BOOL WINAPI RecordFlush(HANDLE file)
	{
		if (g_record) g_steps.push_back("flush");
		return g_realFlush(file);
	}
	BOOL WINAPI RecordMove(LPCWSTR from, LPCWSTR to, DWORD flags)
	{
		if (g_record) g_steps.push_back("move" + Narrow(from) + ">" + Narrow(to));
		if (g_failMove || g_failMoves-- > 0) {
			SetLastError(ERROR_SHARING_VIOLATION);
			return FALSE;
		}
		return g_realMove(from, to, flags);
	}

	void ScenarioFiles()
	{
		// An unfinished file of a crashed session, and one that is not ours.
		const std::wstring old = Root() + L"0102030405060708AB\\", strange = Root() + L"notes\\";
		SaveModel();
		CreateDirectoryW(Root().c_str(), nullptr);
		CreateDirectoryW(old.c_str(), nullptr);
		CreateDirectoryW(strange.c_str(), nullptr);
		WriteAll(old + L"s00000001-000001.lsv.tmp", "x", 1);
		WriteAll(old + L"s00000001-000002.lsv", "x", 1);
		WriteAll(strange + L"s00000001-000001.lsv.tmp", "x", 1);
		DeleteFileW((TestFolder() + L"Data\\SFSE\\Plugins\\LivingStarfield-test.ini").c_str());
		bool ok = LoadPlugin();
		Redirects(Image(), true);
		DataLoaded();
		Check(ok && g_task && !Exists(old + L"s00000001-000001.lsv.tmp") && Exists(old + L"s00000001-000002.lsv") && Exists(strange + L"s00000001-000001.lsv.tmp") &&
		          Logged("LS 1 unfinished save file(s)"),
			"files: at data load an unfinished .tmp of any campaign is deleted, nothing else");
		DeleteTree(old);
		DeleteTree(strange);

		Frames(1);
		g_realCreate = reinterpret_cast<decltype(g_realCreate)>(HookImport(g_dll, "CreateFileW", reinterpret_cast<void*>(&RecordCreate)));
		g_realFlush = reinterpret_cast<decltype(g_realFlush)>(HookImport(g_dll, "FlushFileBuffers", reinterpret_cast<void*>(&RecordFlush)));
		g_realMove = reinterpret_cast<decltype(g_realMove)>(HookImport(g_dll, "MoveFileExW", reinterpret_cast<void*>(&RecordMove)));
		g_record = true;
		const Kept one = Save();
		g_record = false;
		Check(g_realCreate && g_realFlush && g_realMove && g_steps == std::vector<std::string>{ "create.tmp", "flush", "move.tmp>" } && GoodFile(one, 4) &&
		          !Exists(FileOf(one) + L".tmp"),
			"files: written as .tmp, flushed, then renamed");

		// The disk is full, so to say.
		g_failMove = true;
		const Kept lost = Save();
		g_failMove = false;
		Frames(1);
		Check(lost[3] == 2 && !Exists(FileOf(lost)) && !Exists(FileOf(lost) + L".tmp") && Logged("not written: rename, error 32") && g_messages.size() == 1 &&
		          g_messages[0].find("could not be written") != std::string::npos,
			"files: a write that fails: the save goes on, no half file is left, one line and one message");
		const Kept three = Save();
		Check(three[3] == 3 && GoodFile(three, 4), "files: the next save is written again");
		// Somebody holds the new file for a moment.
		g_steps.clear();
		g_messages.clear();
		g_failMoves = 3;
		g_record = true;
		const Kept patient = Save();
		g_record = false;
		Frames(1);
		Check(GoodFile(patient, 4) && std::count(g_steps.begin(), g_steps.end(), "move.tmp>") == 4 && g_messages.empty(), "files: a rename refused three times by a sharing violation is tried again and works");

		// That save has no file.
		g_messages.clear();
		Load(lost);
		Frames(3);
		Check(Logged("LS !!!! this save has no file: s00000001-") && Logged("mode=amnesty backfill=1") && g_messages.size() == 1 && g_messages[0].find("was not found") != std::string::npos,
			"files: a save without its file: the older one as base, amnesty, backfill owed, one message");
		const Kept four = Save();
		Check(GoodFile(four, 1 | 4 | 8), "files: its next file says that a backfill is owed");

		// In trash.
		CreateDirectoryW((FolderOf(three) + L"trash\\").c_str(), nullptr);
		MoveFileExW(FileOf(three).c_str(), (FolderOf(three) + L"trash\\" + NameOf(three)).c_str(), 0);
		g_messages.clear();
		Load(three);
		Frames(3);
		Check(Exists(FileOf(three)) && Names(FolderOf(three) + L"trash\\").empty() && Logged("taken back from trash") && g_messages.empty(), "files: a file in trash is taken back, no message");

		// A changed byte: .bad, twice.
		for (int i = 0; i < 2; ++i) {
			auto bytes = ReadAll(FileOf(one));
			if (bytes.empty()) {
				bytes = ReadAll(FileOf(three));
			}
			bytes.back() ^= 1;
			WriteAll(FileOf(three), bytes.data(), bytes.size());
			Load(three);
			Frames(1);
		}
		Check(!Exists(FileOf(three)) && Exists(FileOf(three) + L".bad") && Exists(FileOf(three) + L".bad1") && Logged("a section's CRC is wrong; kept as .bad"),
			"files: a file with a wrong CRC is renamed to .bad, never over an older one");

		// A newer version's file.
		auto newer = ReadAll(FileOf(four));
		Put<std::uint16_t>(newer.data(), 4, 2);
		Put<std::uint16_t>(newer.data(), 6, 2);
		Put<std::uint32_t>(newer.data(), 68, Crc(newer.data(), 68));
		WriteAll(FileOf(four), newer.data(), newer.size());
		g_messages.clear();
		Load(four);
		Frames(3);
		const std::size_t files = FileCount();
		const Kept        after = Save();
		Check(after == four && FileCount() == files && ReadAll(FileOf(four)) == newer && g_messages.size() == 1 && g_messages[0].find("newer version") != std::string::npos,
			"files: a newer version's file: nothing is written for that campaign, the globals stay, one message");
		Check(g_badMessages == 0 && g_stringsReleased >= 8, "files: every message had the shape of Debug.Notification, on the main thread, its two strings released");
		Check(Logged("LS message: Living Starfield:"), "files: messages are in the log too");
	}

	void ScenarioRetention()
	{
		Check(StartSaves(), "retention: installed");
		Frames(1);
		const Kept one = Save();
		// 419 old files of the campaign beside it: 420 in all, 20 beyond the newest 400.
		SYSTEMTIME day{ 2020, 1, 0, 1, 0, 0, 0, 0 };
		FILETIME   time;
		SystemTimeToFileTime(&day, &time);
		for (std::uint32_t i = 0; i < 419; ++i) {
			Kept v = one;
			v[3] = static_cast<float>(1000 + i);
			const HANDLE   f = CreateFileW(FileOf(v).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
			ULARGE_INTEGER t;
			t.LowPart = time.dwLowDateTime;
			t.HighPart = time.dwHighDateTime;
			t.QuadPart += i * 600000000ull;
			const FILETIME own{ t.LowPart, t.HighPart };
			SetFileTime(f, nullptr, nullptr, &own);
			CloseHandle(f);
		}
		Save();  // 421 files: 21 go
		bool seen = false;
		for (int i = 0; i < 1000 && !seen; ++i) {
			Frames(1);
			Sleep(10);
			seen = Logged("LS retention moved=21 deleted=0 failed=0");
		}
		const auto trash = Names(FolderOf(one) + L"trash\\");
		Check(seen && Names(FolderOf(one)).size() == 400 && trash.size() == 21 && trash.front().rfind("s00001000-", 0) == 0 && trash.back().rfind("s00001020-", 0) == 0,
			"retention: after a save, off the saving thread: the oldest files beyond 400 and 30 days go to trash");
	}

	// 4.3, the game reset: the engine's own function 0x187FDD0 runs in the image, on a real event.
	void ScenarioReset()
	{
		struct
		{
			std::uint32_t state, pad;
			HANDLE        event;
		} reset{ 0, 0, CreateEventW(nullptr, TRUE, FALSE, nullptr) };
		Put<const void*>(Image(), kWaitSlot, reinterpret_cast<const void*>(&WaitForSingleObject));
		Check(StartSaves(), "reset: installed");
		Frames(20);
		const Kept one = Save();
		Put<void*>(Image(), kResetState, &reset);
		Frames(20);
		Check(Logged("LS save s00000001-") && !Logged("a game reset has ended"), "reset: a reset object that is idle holds nothing back");
		reset.state = 1;
		Option(2) = 600;
		Put<void*>(Image(), kCalendar, nullptr);  // what the worker does (0x18976CD)
		SetCampaign(kNothing);
		const std::size_t log = ReadLog().size();
		g_clock += 60000;  // longer than the gap by which the load watch knows a load
		Put<std::uint64_t>(g_manager, 0x950, Get<std::uint64_t>(g_manager, 0x950) + 1000);  // the save manager did something meanwhile
		Frames(100);
		const Kept during = Save();
		Check(ReadLog().size() == log && Global(1) == 400 && Campaign() == kNothing && during == kNothing && FileCount() == 1, "reset: while it runs the job does nothing, the options poll included; a save gets no file");
		SetEvent(reset.event);
		Frames(1);
		Check(Logged("LS a game reset has ended") && Count("LS campaign new") == 2 && Logged("clock=none") && FolderOf(Campaign()) != FolderOf(one) && !Logged("GapLoad"),
			"reset: when it has ended, with no calendar yet, a new campaign begins");
		Check(Count("LS temple rule off why=form not found") == 2, "reset: the frame job looks at the temple rule again: at the data load and once behind the reset");
		Frames(20);
		const Kept noClock = Save();
		Put<void*>(Image(), kCalendar, g_calendar);
		Frames(1);
		Check(Global(1) == 600 && GoodFile(noClock, 4) && GoodFile(Save(), 4) && !Logged("clock went back"), "reset: then the options are applied and saves are written, with or without a calendar");
	}

	// The seats of S-save cannot work without the five globals.
	void ScenarioNoGlobals()
	{
		Put<std::uint32_t>(g_globals[15], 0x20, 0x40);  // constant: no save would carry it
		SaveModel();
		bool ok = LoadPlugin();
		Redirects(Image(), true);
		DataLoaded();
		int changed = 0;
		for (int i = 0; i < 3; ++i) {
			changed += std::memcmp(Image() + kRelease[i].at, g_pristine.data() + kRelease[i].at, 5) != 0;
		}
		Frames(2);
		Load(kNothing);
		Frames(2);
		ok &= g_task && changed == 0 && Logged("LS !!!! seat group S-save: not installed: the global LS_SaveKey of LivingStarfield.esm is not there") && !Logged("LS REFUSED") &&
		      Logged("LS installed P1") && Save() == kNothing && FileCount() == 0;
		Check(ok && g_messages.size() == 4 && std::count(g_messages.begin(), g_messages.end(), g_messages[0]) == 2 && std::count(g_messages.begin(), g_messages.end(), g_messages[1]) == 2 && g_messages[0] != g_messages[1],
			"noglobals: a constant LS_SaveKey: S-save is out, and S-presence with it; vanilla saves; a message for each, said again after a load");
	}

	void ScenarioNoRoute()
	{
		Image()[0x2003AE9] ^= 1;  // in Debug.Notification
		SaveModel();
		Image()[kRelease[0].at + 1] ^= 1;
		const bool ok = LoadPlugin();
		Redirects(Image(), true);
		DataLoaded();
		Frames(3);
		Check(ok && g_task && Logged("LS !!!! no player message can be shown: range Debug.Notification") && Logged("LS message not sent, no route: Living Starfield: saving its own data is off") &&
		          g_messages.empty() && !Logged("LS REFUSED"),
			"noroute: changed code of the message route: no message, the log says it, everything else goes on");
	}

	// Two placed sites on one body, as the site manager and the forms have them.
	namespace twosites
	{
		constexpr std::uint32_t kKept = 0xFF000100, kOther = 0xFF000101, kMarker = 0xFF800000, kSurfaceForm = 0x00001000, kBody = 77;
		alignas(16) std::uint8_t instances[2][0x300], extra[2][0x40], location[2][0x180], entries[2][2][0x18], markers[2][0x100], markerType[0x40];
		alignas(16) std::uint8_t manager[0x400], bodies[3][0x20], tiles[2][0x20], tileMap[0x40], tile[0x10], records[2][0x40], surface[0x300];
		void*                    list[2] = { records[0], records[1] };
		void*                    fulls[1] = { g_masterFile };
		const double             positions[2][2] = { { 0.5, -0.25 }, { 0.75, 0.125 } };
		std::uint32_t            removed = 0;  // by the engine's own RemoveOne
		void*                    scanned = nullptr;
		bool                     throws = false;

		void Model()  // before LoadPlugin
		{
			g_masterLoaded = true;
			std::memcpy(g_masterFile + 0x38, "Starfield.esm", 14);
			Put<std::uint32_t>(g_dataHandler, 0x1580, 1);
			Put<void*>(g_dataHandler, 0x1588, fulls);
			Put<std::uint32_t>(g_pndt, 0x28, kPlanetForm);
			Put<std::uint32_t>(g_pndt, 0x54, kBody);
			Put<std::uint32_t>(g_layout, 0x28, 0x000ABCDE);
			Put<std::uint32_t>(surface, 0x28, kSurfaceForm);
			Put<std::uint8_t>(surface, 0x2E, 0x56);
			Put<void*>(Image(), kMarkerType, markerType);
			g_forms.emplace_back(kSurfaceForm, surface);
			for (std::uint32_t i = 0; i < 2; ++i) {
				Put<std::uint32_t>(instances[i], 0x28, kKept + i);
				Put<std::uint8_t>(instances[i], 0x2E, 0x56);
				Put<void*>(instances[i], 0x2B0, location[i]);
				Put<std::uint32_t>(location[i], 0xF8, 2);  // read by the engine's own walk 0xAC18B0
				Put<void*>(location[i], 0x100, entries[i]);
				Put<void*>(entries[i][0], 0, g_file);
				Put<void*>(entries[i][1], 0, markerType);
				Put<std::uint32_t>(entries[i][1], 8, kMarker + i);
				Put<std::uint32_t>(markers[i], 0x28, kMarker + i);
				Put<std::uint8_t>(markers[i], 0x2E, 0x4A);
				Put<void*>(markers[i], 0xB0, g_cells[i]);
				Put<void*>(markers[i], 0xC8, extra[i]);
				Put<std::uint16_t>(extra[i], 0x20, 41);
				Put<void*>(g_cells[i], 0x110, instances[i]);
				Put<void*>(g_cells[i], 0x58, g_cellXY[i]);
				std::memcpy(records[i], positions[i], 16);
				Put<void*>(records[i], 0x10, instances[i]);
				Put<std::uint8_t>(records[i], 0x30, 1);  // as CreateSite may leave it: no sign of a scan
				g_forms.emplace_back(kKept + i, instances[i]);
				g_forms.emplace_back(kMarker + i, markers[i]);
				g_model.push_back({ positions[i][0], positions[i][1], 0, 0, 0, 0, 0, false, kBody });
			}
			// One body between two empty slots, one tile.
			for (auto& slot : bodies) Put<std::uint32_t>(slot, 0x18, 0xFFFFFFFF);
			Put<std::uint32_t>(bodies[1], 0, kBody);
			Put<void*>(bodies[1], 8, tileMap);
			Put<std::uint32_t>(bodies[1], 0x18, 0);
			Put<std::uint32_t>(tiles[0], 0x18, 0xFFFFFFFF);
			Put<void*>(tiles[1], 8, tile);
			Put<void*>(tileMap, 0x20, tiles);
			Put<std::uint64_t>(tileMap, 0x28, 2);
			Put<std::uint32_t>(tile, 0, 2);
			Put<void*>(tile, 8, list);
			Put<void*>(manager, 0x378, bodies);
			Put<std::uint64_t>(manager, 0x380, 3);
			Put<void*>(Image(), kPlanetContent, manager);
			g_redirects.push_back({ kCreateSite, {}, reinterpret_cast<const void*>(+[](std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t raw) -> std::uintptr_t {
				                       return reinterpret_cast<std::uintptr_t>(instances[std::memcmp(reinterpret_cast<const void*>(raw), positions[0], 16) != 0]);
			                       }),
				{}, 0 });
			g_redirects.push_back({ kOverlayAt + 10, {}, reinterpret_cast<const void*>(+[](void* world, const void*) -> void* {
				                       if (throws) {
					                       throw 1234;
				                       }
				                       return world == surface ? nullptr : world;
			                       }),
				{}, 0 });
			g_lateRedirects.push_back({ kRemoveOne, {}, reinterpret_cast<const void*>(+[](std::uintptr_t) -> std::uintptr_t { return ++removed, 0x7701; }), {}, 0 });
			g_lateRedirects.push_back({ kCanRemove, {}, reinterpret_cast<const void*>(+[](std::uintptr_t) -> std::uintptr_t { return 0x7701; }), {}, 0 });
			g_lateRedirects.push_back({ kScanState, {}, reinterpret_cast<const void*>(+[](void* reference) -> std::uintptr_t { return reference == scanned ? 0x7702 : 0x7701; }), {}, 0 });
		}
		std::uintptr_t Seat(int i, const void* argument) { return reinterpret_cast<OneFn>(Through(kRelease[i].at))(reinterpret_cast<std::uintptr_t>(argument)); }
		// A marker event on another thread, at the sink the DLL has given to this source last.
		std::uint32_t Event(const void* source, void* reference, std::uint8_t kind)
		{
			std::uint32_t result = 1;
			std::thread([&] {
				alignas(8) std::uint8_t e[0x18]{};
				Put<void*>(e, 0, reference);
				Put<std::uint8_t>(e, 0x12, kind);
				for (std::size_t i = g_sinks.size(); i-- > 0;) {
					if (g_sinks[i].first == source) {
						void* const object = g_sinks[i].second;
						result = (*static_cast<std::uint32_t (***)(void*, const void*, void*)>(object))[1](object, e, g_sinks[i].first);
						break;
					}
				}
			}).join();
			return result;
		}
	}

	// 12.1 item 9: a site through the seats T3, P1, P5 and P7, the two event sinks and a file (stage W4).
	void ScenarioSites()
	{
		using namespace twosites;
		SaveModel();
		Model();
		DeleteFileW((TestFolder() + L"Data\\SFSE\\Plugins\\LivingStarfield-test.ini").c_str());
		const bool loaded = LoadPlugin();
		Redirects(Image(), true);
		DataLoaded();
		Check(loaded && g_task && Logged("LS site ledger ready: guards installed") && g_sinks.size() == 2 && g_sinks[0].first == &g_discoveredSource && g_sinks[1].first == &g_scannedSource,
			"sites: the ledger is ready, one sink at each of the two sources");

		Check(Seat(3, records[0]) == 0 && Seat(7, instances[0]) == 0 && removed == 0, "sites: before the first frame it is amnesty: no site may go");
		Frames(1);
		const bool precise = Logged("mode=precise backfill=0");
		MakeCreations(kBody, positions);
		Frames(1);
		Check(precise && Seat(3, records[1]) == 0x7701 && removed == 1 && Seat(8, instances[1]) == 0x7701, "sites: in precise mode a site nobody has touched may go");
		MakeCreations(kBody, positions);
		const bool zero = Event(&g_scannedSource, markers[0], 5) == 0 && Event(&g_scannedSource, markers[0], 6) == 0 && Event(&g_discoveredSource, nullptr, 0) == 0;
		Frames(1);
		Check(zero && Logged("LS site 90BE2CF66E84EAC8 entered: instance=FF000100 kind=1 planet=0000:05DEDA layout=0000:0ABCDE lon=0.500000 lat=-0.250000") && !Logged("instance=FF000101") &&
		          Logged("touch=2 place=site") && Count("LS marker ref=") == 1,
			"sites: a scan event of kind 6 on another thread enters its site, with the planet and layout of its creation; another kind does nothing");
		removed = 0;
		bool kept = true;
		for (int i = 3; i < 7; ++i) kept &= Seat(i, records[0]) == 0;
		for (int i = 7; i < 9; ++i) kept &= Seat(i, instances[0]) == 0;
		Check(kept && removed == 0, "sites: P1 to P6 refuse a kept site, the engine's functions are not called");

		// Visited: the player's cell.
		SetCell(g_cells[1]);
		Sleep(1100);  // the poll goes by the performance counter
		Frames(1);
		SetCell(g_inside);
		Check(Logged(" entered: instance=FF000101 kind=1") && Seat(3, records[1]) == 0, "sites: the player inside a site: visited, kept");

		// Through a file.
		const Kept one = Save();
		Frames(1);
		Load(one);
		const bool open = Seat(3, records[1]) == 0 && removed == 0;
		Frames(1);
		Check(open && GoodFile(one, 4) && Logged("LS sites=2 live=2 resolved=2") && Count("mode=precise") == 2 && Seat(3, records[0]) == 0,
			"sites: saved and loaded: both resolve, precise, still kept");

		// A save from before the plugin: the engine's own walk over a location finds the discovered one.
		Put<std::uint32_t>(extra[0], 0x18, 0x23);
		Load(kNothing);
		Frames(1);
		Check(Logged("LS backfill records=2 discovered=1 examined=0 scan_byte=2 no_marker=0 unresolved=0 unknown=0: done") && Count("mode=precise") == 3 && Seat(3, records[0]) == 0 && Seat(3, records[1]) == 0x7701 &&
		          g_locks == g_unlocks && g_locks > 0,
			"sites: a save from before the plugin: the backfill enters the discovered site, precise in the same frame, the other may go");

		// The quest route is watched only.
		removed = 0;
		const bool gone = Seat(9, records[0]) == 0x7701 && removed == 1;
		Frames(1);
		Check(gone && Logged("the game removed its copy (reason 3)") && Seat(3, records[0]) == 0x7701 && g_messages.empty(), "sites: P7 lets the quest route through; the site is marked gone and no longer kept");

		// The same with a marker the engine calls scanned.
		scanned = markers[1];
		Put<std::uint32_t>(extra[0], 0x18, 0);
		Load(kNothing);
		Frames(1);
		Check(Logged("discovered=0 examined=1 scan_byte=2 no_marker=0 unresolved=0 unknown=0: done") && Seat(3, records[1]) == 0 && Seat(3, records[0]) == 0x7701,
			"sites: the backfill takes a site for examined when 0x1306E80 says so of its marker, not by the byte of its record");

		// The frame job is left by an exception: it does not run again, so nothing may go by what it knew.
		const Kept before = Save();
		throws = true;
		Event(&g_discoveredSource, markers[0], 0);
		PretendToBeGame(kOwnBase);
		Frames(1);
		PretendToBeGame();
		throws = false;
		removed = 0;
		const bool every = Seat(3, records[0]) == 0 && Seat(7, instances[0]) == 0 && removed == 0;
		Frames(3);
		const Kept after = Save();
		Check(GoodFile(before, 0, 8) && Logged("LS !!!! the frame job failed (C++ exception)") && every && Seat(3, records[0]) == 0 && GoodFile(after, 8, 8),
			"sites: the frame job fails: every site is kept from then on, and a file saved after it owes the backfill");
	}
}

#include "LoadTestWorld.h"
#include "LoadTestAbsent.h"
#include "LoadTestMap.h"
#include "LoadTestPresence.h"
#include "LoadTestReset.h"
#ifdef LS_DEV_DENSITYTEST
#include "LoadTestW6.h"
#endif

namespace
{
	struct SaveScenario
	{
		const wchar_t* name;
		void (*run)();
	};
	constexpr SaveScenario kSaveScenarios[] = {
		{ L"saves", ScenarioSaves },
		{ L"openload", ScenarioOpenLoad },
		{ L"half", ScenarioHalf },
		{ L"files", ScenarioFiles },
		{ L"retention", ScenarioRetention },
		{ L"reset", ScenarioReset },
		{ L"noreset", ScenarioNoReset },
		{ L"reload", ScenarioReload },
		{ L"presence", ScenarioPresence },
		{ L"nopresence", ScenarioNoPresence },
		{ L"noslot", ScenarioNoSlot },
		{ L"nopresenceworld", ScenarioNoPresenceWorld },
		{ L"nopresencetables", ScenarioNoPresenceTables },
		{ L"noglobals", ScenarioNoGlobals },
		{ L"noroute", ScenarioNoRoute },
		{ L"sites", ScenarioSites },
		{ L"absent", ScenarioAbsent },
		{ L"world", ScenarioWorld },
		{ L"noworld", ScenarioNoWorld },
		{ L"trips", ScenarioTrips },
		{ L"notrips", ScenarioNoTrips },
		{ L"notripseats", ScenarioNoTripSeats },
		{ L"rebuilt", ScenarioRebuilt },
#ifdef LS_DEV_DENSITYTEST
		{ L"templeoff", ScenarioTempleOff },
		{ L"templeword", ScenarioTempleWord },
		{ L"templenoword", ScenarioTempleNoWord },
		{ L"maptrip", ScenarioMapTrip },
		{ L"modtrip", ScenarioModTrip },
#endif
#ifdef LS_DEV_DENSITYTEST
		{ L"w6", ScenarioW6 },
		{ L"w6noland", ScenarioW6NoLand },
		{ L"w6nomove", ScenarioW6NoMove },
		{ L"w6other", ScenarioW6Other },
		{ L"w6time", ScenarioW6Time },
		{ L"w6off", ScenarioW6Off },
		{ L"w6refused", ScenarioW6Refused },
		{ L"w6prefix", ScenarioW6Prefix },
#endif
	};
}
