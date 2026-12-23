#include "Files.h"
#include "SettingLimits.h"

#include <algorithm>

// Which per-save files stay (Docs/PLAN-STARTER.md 3.6). No OS call: HostTest runs it.
namespace ls::save
{
	std::vector<std::string> Beyond(std::vector<FileInfo> files, std::uint64_t nowMs, std::uint32_t keep, std::uint32_t days)
	{
		std::sort(files.begin(), files.end(), [](const FileInfo& a, const FileInfo& b) { return a.modifiedMs != b.modifiedMs ? a.modifiedMs > b.modifiedMs : a.seq > b.seq; });
		std::vector<std::string> out;
		const std::uint64_t      age = std::uint64_t{ days } * 24 * 3600 * 1000;
		for (std::size_t i = keep; i < files.size(); ++i) {
			if (nowMs > files[i].modifiedMs && nowMs - files[i].modifiedMs > age) {
				out.push_back(files[i].name);
			}
		}
		return out;
	}

	RetentionReport Retain(Files& files, const std::string& campaign, std::uint64_t nowMs)
	{
		const std::lock_guard hold(files.gate);
		RetentionReport       report;
		for (const std::string& name : Beyond(files.List(campaign, false), nowMs, limits::kKeepFiles, limits::kKeepDays)) {
			++(files.Move(campaign, name, true) ? report.moved : report.failed);
		}
		for (const std::string& name : Beyond(files.List(campaign, true), nowMs, limits::kTrashKeepFiles, limits::kTrashKeepDays)) {
			++(files.DeleteFromTrash(campaign, name) ? report.deleted : report.failed);
		}
		return report;
	}
}
