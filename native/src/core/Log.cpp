#include "Log.h"

#include <Windows.h>
#include <ShlObj.h>

#include <cstdarg>
#include <cstdio>
#include <string>

namespace ls::log
{
	namespace
	{
		// 16 MB in the release. The dev build raises it in Open (a density run of several hours writes far more) and gives the
		// cap line the density test's own tag, so tools/density_report.py rejects a run that reached it.
		std::uint64_t g_maxBytes = 16u * 1024 * 1024;
		const char*   g_fullTag = "LOG FULL:";

		HANDLE        g_file = INVALID_HANDLE_VALUE;
		std::uint64_t g_written = 0;

		void Write(const char* text, int length)
		{
			DWORD done = 0;
			WriteFile(g_file, text, static_cast<DWORD>(length), &done, nullptr);
			g_written += done;
		}
	}

	bool Open(const wchar_t* name)
	{
		PWSTR documents = nullptr;
		if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &documents))) {
			CoTaskMemFree(documents);
			return false;
		}
		std::wstring path = documents;
		CoTaskMemFree(documents);
		for (const wchar_t* part : { L"\\My Games", L"\\Starfield", L"\\SFSE", L"\\Logs" }) {
			path += part;
			CreateDirectoryW(path.c_str(), nullptr);
		}
		const std::wstring file = path + L"\\" + name + L".log";
		const std::wstring previous = path + L"\\" + name + L".previous.log";
		Close();
		g_written = 0;
#ifdef LS_DEV_DENSITYTEST
		g_maxBytes = 512ull * 1024 * 1024;
		g_fullTag = "DT log full:";
#endif
		MoveFileExW(file.c_str(), previous.c_str(), MOVEFILE_REPLACE_EXISTING);
		g_file = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		return g_file != INVALID_HANDLE_VALUE;
	}

	void Close()
	{
		if (g_file != INVALID_HANDLE_VALUE) {
			CloseHandle(g_file);
			g_file = INVALID_HANDLE_VALUE;
		}
	}

	void Line(const char* format, ...)
	{
		if (g_file == INVALID_HANDLE_VALUE || g_written > g_maxBytes) {
			return;
		}
		char       text[1024];
		SYSTEMTIME now;
		GetLocalTime(&now);
		int length = std::snprintf(text, sizeof(text), "[%02u:%02u:%02u.%03u] ", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);

		va_list arguments;
		va_start(arguments, format);
		const int body = std::vsnprintf(text + length, sizeof(text) - length - 2, format, arguments);
		va_end(arguments);
		if (body > 0) {
			const int room = static_cast<int>(sizeof(text)) - length - 3;
			length += body < room ? body : room;
		}
		text[length++] = '\r';
		text[length++] = '\n';
		Write(text, length);

		if (g_written > g_maxBytes) {
			char      full[160];
			const int n = std::snprintf(full, sizeof(full), "[%02u:%02u:%02u.%03u] %s %llu MB reached, nothing more is written this session\r\n", now.wHour,
				now.wMinute, now.wSecond, now.wMilliseconds, g_fullTag, static_cast<unsigned long long>(g_maxBytes >> 20));
			if (n > 0) {
				Write(full, n < static_cast<int>(sizeof(full)) ? n : static_cast<int>(sizeof(full)) - 1);
			}
		}
	}
}
