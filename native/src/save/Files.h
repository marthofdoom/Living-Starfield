#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

// What the per-save files need from a file system. SaveFiles.cpp is the real one; HostTest has one in memory. `campaign`
// is a folder name (FolderName), `name` a file name (FileName); `trash` means the campaign's trash\ folder.
namespace ls::save
{
	struct FileInfo
	{
		std::string   name;
		std::uint32_t seq = 0, key = 0;
		std::uint64_t modifiedMs = 0;  // UTC
	};
	struct WriteReport
	{
		bool          ok = false;
		std::uint32_t error = 0;  // of the operating system
		const char*   step = "";
		std::uint64_t writeUs = 0, flushUs = 0;
	};
	enum class FileRead : std::uint8_t
	{
		Ok,
		Missing,
		Unreadable,  // there, but it cannot be opened or read now: never renamed
	};

	class Files
	{
	public:
		virtual ~Files() = default;
		// Writes <name>.tmp whole, flushes it and renames it over <name>.
		virtual WriteReport           Write(const std::string& campaign, const std::string& name, const std::vector<std::uint8_t>& bytes) = 0;
		virtual FileRead              Read(const std::string& campaign, const std::string& name, bool trash, std::vector<std::uint8_t>& bytes) = 0;
		virtual std::vector<FileInfo> List(const std::string& campaign, bool trash) = 0;  // names ParseFileName takes, nothing else
		virtual bool                  Move(const std::string& campaign, const std::string& name, bool toTrash) = 0;
		virtual bool                  MarkBad(const std::string& campaign, const std::string& name) = 0;  // -> <name>.bad, never over an older one
		virtual bool                  DeleteFromTrash(const std::string& campaign, const std::string& name) = 0;

		std::mutex gate;  // held over a search for a file and over a retention pass, so neither sees the other half done
	};

	// Retention.cpp. Which files are neither among the `keep` newest nor younger than `days`.
	std::vector<std::string> Beyond(std::vector<FileInfo> files, std::uint64_t nowMs, std::uint32_t keep, std::uint32_t days);
	struct RetentionReport
	{
		std::uint32_t moved = 0, deleted = 0, failed = 0;
	};
	// One pass over one campaign with the numbers of SettingLimits.h; takes the gate.
	RetentionReport Retain(Files& files, const std::string& campaign, std::uint64_t nowMs);
}
