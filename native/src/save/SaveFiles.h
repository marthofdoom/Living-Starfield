#pragma once
#include "Files.h"

#include <string>
#include <vector>

namespace ls::save
{
	// The files on disk: <My Games folder><sLocalSavePath>LivingStarfield\<campaign>\ and its trash\ (Docs/PLAN-STARTER.md
	// 3.2), built from the engine's two strings at every call, as the game does (0x183A740).
	class DiskFiles final : public Files
	{
	public:
		void SetFolder(const char* myGames, const char* const* localSavePath);

		WriteReport           Write(const std::string& campaign, const std::string& name, const std::vector<std::uint8_t>& bytes) override;
		FileRead              Read(const std::string& campaign, const std::string& name, bool trash, std::vector<std::uint8_t>& bytes) override;
		std::vector<FileInfo> List(const std::string& campaign, bool trash) override;
		bool                  Move(const std::string& campaign, const std::string& name, bool toTrash) override;
		bool                  MarkBad(const std::string& campaign, const std::string& name) override;
		bool                  DeleteFromTrash(const std::string& campaign, const std::string& name) override;

		// Every unfinished <name>.tmp of every campaign. Before the first save of a session. Returns how many.
		std::uint32_t DeleteUnfinished();

	private:
		std::wstring Root() const;  // with a backslash at its end; empty = not known
		std::wstring Folder(const std::string& campaign, bool trash) const;

		const char*        myGames_ = nullptr;
		const char* const* localSavePath_ = nullptr;
	};
}
