#include "SaveFiles.h"

#include "CampaignId.h"

#include <Windows.h>

namespace ls::save
{
	namespace
	{
		constexpr std::size_t kPathMax = 0x104;                // both engine strings (0x183A790)
		constexpr LONGLONG    kLargestFile = 256ll << 20;

		std::wstring Wide(const std::string& ascii) { return { ascii.begin(), ascii.end() }; }

		std::uint64_t Micros()
		{
			LARGE_INTEGER now, frequency;
			QueryPerformanceCounter(&now);
			QueryPerformanceFrequency(&frequency);
			return static_cast<std::uint64_t>(static_cast<double>(now.QuadPart) * 1e6 / static_cast<double>(frequency.QuadPart));
		}

		// Calls `each` for every entry that fits the pattern.
		template <class Each>
		void Find(const std::wstring& pattern, Each&& each)
		{
			WIN32_FIND_DATAW data;
			const HANDLE     find = FindFirstFileW(pattern.c_str(), &data);
			if (find == INVALID_HANDLE_VALUE) {
				return;
			}
			do {
				each(data);
			} while (FindNextFileW(find, &data));
			FindClose(find);
		}

		// A virus scanner, the cloud or a backup holds a new file for a moment: five tries, 10 ms apart. The last error stays.
		template <class Try>
		bool Patiently(Try&& attempt)
		{
			for (int i = 0;; ++i) {
				if (attempt()) {
					return true;
				}
				const DWORD error = GetLastError();
				if (i == 4 || (error != ERROR_SHARING_VIOLATION && error != ERROR_LOCK_VIOLATION && error != ERROR_ACCESS_DENIED)) {
					return false;
				}
				Sleep(10);
			}
		}

		bool WriteWhole(HANDLE file, const std::vector<std::uint8_t>& bytes)
		{
			DWORD done = 0;
			return WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &done, nullptr) && done == bytes.size();
		}
	}

	void DiskFiles::SetFolder(const char* myGames, const char* const* localSavePath)
	{
		myGames_ = myGames;
		localSavePath_ = localSavePath;
	}

	std::wstring DiskFiles::Root() const
	{
		const char* const sub = localSavePath_ ? *localSavePath_ : nullptr;
		if (!myGames_ || !sub) {
			return {};
		}
		const std::size_t a = strnlen(myGames_, kPathMax), b = strnlen(sub, kPathMax);
		if (a == 0 || a == kPathMax || b == kPathMax) {
			return {};
		}
		const std::string path = std::string(myGames_, a) + std::string(sub, b);
		wchar_t           wide[2 * kPathMax];
		const int         length = MultiByteToWideChar(CP_UTF8, 0, path.data(), static_cast<int>(path.size()), wide, static_cast<int>(std::size(wide)));
		if (length <= 0) {
			return {};
		}
		std::wstring out(wide, static_cast<std::size_t>(length));
		if (out.back() != L'\\' && out.back() != L'/') {
			out += L'\\';
		}
		return out + L"LivingStarfield\\";
	}

	std::wstring DiskFiles::Folder(const std::string& campaign, bool trash) const
	{
		const std::wstring root = Root();
		return root.empty() ? root : root + Wide(campaign) + (trash ? L"\\trash\\" : L"\\");
	}

	WriteReport DiskFiles::Write(const std::string& campaign, const std::string& name, const std::vector<std::uint8_t>& bytes)
	{
		WriteReport        r;
		const std::wstring root = Root();
		if (root.empty()) {
			r.step = "find the save folder";
			return r;
		}
		const std::wstring folder = Folder(campaign, false);
		// The engine makes its save folder itself (0x183A7CD), our two are ours.
		CreateDirectoryW(root.substr(0, root.size() - std::size(L"LivingStarfield\\") + 1).c_str(), nullptr);
		CreateDirectoryW(root.c_str(), nullptr);
		CreateDirectoryW(folder.c_str(), nullptr);

		const std::wstring path = folder + Wide(name), unfinished = path + L".tmp";
		const std::uint64_t begun = Micros();
		const HANDLE        file = CreateFileW(unfinished.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			r.step = "create";
			r.error = GetLastError();
			return r;
		}
		const bool written = WriteWhole(file, bytes);
		if (!written) {
			r.step = "write";
			r.error = GetLastError();
		}
		r.writeUs = Micros() - begun;
		const bool flushed = written && FlushFileBuffers(file);
		if (written && !flushed) {
			r.step = "flush";
			r.error = GetLastError();
		}
		r.flushUs = Micros() - begun - r.writeUs;
		CloseHandle(file);
		r.ok = flushed && Patiently([&] { return MoveFileExW(unfinished.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; });
		if (flushed && !r.ok) {
			r.step = "rename";
			r.error = GetLastError();
		}
		if (!r.ok) {
			DeleteFileW(unfinished.c_str());
		}
		return r;
	}

	FileRead DiskFiles::Read(const std::string& campaign, const std::string& name, bool trash, std::vector<std::uint8_t>& bytes)
	{
		bytes.clear();
		const std::wstring folder = Folder(campaign, trash);
		if (folder.empty()) {
			return FileRead::Unreadable;
		}
		HANDLE file = INVALID_HANDLE_VALUE;
		if (!Patiently([&] {
				file = CreateFileW((folder + Wide(name)).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
				return file != INVALID_HANDLE_VALUE;
			})) {
			const DWORD error = GetLastError();
			return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? FileRead::Missing : FileRead::Unreadable;
		}
		LARGE_INTEGER size{};
		DWORD         done = 0;
		bool          ok = GetFileSizeEx(file, &size) && size.QuadPart <= kLargestFile;
		if (ok) {
			bytes.resize(static_cast<std::size_t>(size.QuadPart));
			ok = ::ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &done, nullptr) && done == bytes.size();
		}
		CloseHandle(file);
		return ok ? FileRead::Ok : FileRead::Unreadable;
	}

	std::vector<FileInfo> DiskFiles::List(const std::string& campaign, bool trash)
	{
		std::vector<FileInfo> out;
		const std::wstring    folder = Folder(campaign, trash);
		if (folder.empty()) {
			return out;
		}
		Find(folder + L"s*.lsv", [&](const WIN32_FIND_DATAW& data) {
			FileInfo info;
			for (const wchar_t* c = data.cFileName; *c; ++c) {
				info.name += *c < 128 ? static_cast<char>(*c) : '?';
			}
			if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 && ParseFileName(info.name, info.seq, info.key)) {
				const std::uint64_t time = std::uint64_t{ data.ftLastWriteTime.dwHighDateTime } << 32 | data.ftLastWriteTime.dwLowDateTime;
				info.modifiedMs = time / 10000 - 11644473600000ull;  // 100 ns since 1601 -> ms since 1970
				out.push_back(info);
			}
		});
		return out;
	}

	bool DiskFiles::Move(const std::string& campaign, const std::string& name, bool toTrash)
	{
		const std::wstring folder = Folder(campaign, false), trash = Folder(campaign, true);
		if (folder.empty()) {
			return false;
		}
		if (toTrash) {
			CreateDirectoryW(trash.c_str(), nullptr);
		}
		return MoveFileExW(((toTrash ? folder : trash) + Wide(name)).c_str(), ((toTrash ? trash : folder) + Wide(name)).c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
	}

	bool DiskFiles::MarkBad(const std::string& campaign, const std::string& name)
	{
		const std::wstring folder = Folder(campaign, false);
		if (folder.empty()) {
			return false;
		}
		const std::wstring path = folder + Wide(name);
		for (int i = 0; i < 100; ++i) {  // an older .bad is never written over
			if (MoveFileExW(path.c_str(), (path + L".bad" + (i ? std::to_wstring(i) : std::wstring())).c_str(), 0)) {
				return true;
			}
			if (GetLastError() != ERROR_ALREADY_EXISTS && GetLastError() != ERROR_FILE_EXISTS) {
				return false;
			}
		}
		return false;
	}

	bool DiskFiles::DeleteFromTrash(const std::string& campaign, const std::string& name)
	{
		const std::wstring trash = Folder(campaign, true);
		return !trash.empty() && DeleteFileW((trash + Wide(name)).c_str());
	}

	std::uint32_t DiskFiles::DeleteUnfinished()
	{
		std::uint32_t      deleted = 0;
		const std::wstring root = Root();
		if (root.empty()) {
			return 0;
		}
		Find(root + L"*", [&](const WIN32_FIND_DATAW& folder) {
			const std::wstring name = folder.cFileName;
			if ((folder.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 || name.size() != 18 || name.find_first_not_of(L"0123456789ABCDEFabcdef") != std::wstring::npos) {
				return;
			}
			Find(root + name + L"\\s*.lsv.tmp", [&](const WIN32_FIND_DATAW& file) { deleted += DeleteFileW((root + name + L"\\" + file.cFileName).c_str()) != 0; });
		});
		return deleted;
	}
}
