#pragma once
// Part of LoadTest.cpp: a full game reset through the finished DLL's own seats R1 and R2 (Docs/PLAN-STARTER.md 4.3). A small model
// of the engine's part stands behind them: the first original releases our file's forms, which here means that their memory is
// filled with 0xDD and must stay so, the second makes new ones, under another index of our file.
namespace
{
	constexpr std::uint8_t   kNewIndex = 0x4A;
	alignas(16) std::uint8_t g_newOptions[12][0x100], g_newYesNo[0x100], g_newGlobals[5][0x80], g_newBand[0x80];
	bool                     g_formsAway = false, g_formsNew = false;
	int                      g_askedWhileAway = 0;

	// Our file's forms from the first release on.
	bool OwnForms(std::uint32_t id, void*& form)
	{
		form = nullptr;
		if (g_formsAway) {
			++g_askedWhileAway;
			return true;
		}
		if (!g_formsNew || (id >> 24) == 0) {
			return false;
		}
		const std::uint32_t local = id & 0xFFFFFF;
		if ((id >> 24) == Get<std::uint8_t>(g_file, 0x218)) {
			form = local >= 0x800 && local <= 0x804 ? g_newGlobals[local - 0x800] :
			       local == 0x805                   ? g_newBand :
			       local >= 0x901 && local <= 0x90C ? g_newOptions[local - 0x901] :
			       local == 0x914                   ? g_newYesNo :
			                                          nullptr;
		}
		return true;
	}

	void MakeNewForms(std::uint8_t index)
	{
		const auto make = [&](std::uint8_t* form, std::uint32_t local, std::uint8_t type) {
			Put<std::uint32_t>(form, 0x28, std::uint32_t{ index } << 24 | local);
			Put<std::uint8_t>(form, 0x2E, type);
		};
		for (std::uint32_t i = 0; i < 12; ++i) {
			std::memset(g_newOptions[i], 0, sizeof(g_newOptions[i]));
			make(g_newOptions[i], 0x901 + i, 0xD8);
			Put<std::int8_t>(g_newOptions[i], 0x7C, 1);
			Put<float>(g_newOptions[i], 0x74, kDefaults[i]);
		}
		std::memset(g_newYesNo, 0, sizeof(g_newYesNo));
		make(g_newYesNo, 0x914, 0xD8);
		Put<std::uint16_t>(g_newYesNo, 0x68, 0x0101);
		for (std::uint32_t i = 0; i < 5; ++i) {
			std::memset(g_newGlobals[i], 0, sizeof(g_newGlobals[i]));
			make(g_newGlobals[i], 0x800 + i, 0x0A);
			g_campaign[i] = g_newGlobals[i];
		}
		std::memset(g_newBand, 0, sizeof(g_newBand));
		make(g_newBand, 0x805, 0x0A);
	}

	// S-reset cannot be installed: no per-save file, and the settings go on with the index the file has at each poll.
	void ScenarioNoReset()
	{
		Image()[kRelease[20].at + 1] ^= 1;
		SaveModel();
		const bool ok = LoadPlugin();
		Image()[kRelease[20].at + 1] ^= 1;
		g_ownForms = &OwnForms;
		Redirects(Image(), true);
		DataLoaded();
		Option(0) = 6;
		Frames(20);
		Check(ok && g_task && Logged("LS !!!! seat group S-reset: not installed: R1 ") && Logged("LS !!!! seat group S-save: not installed: it needs S-reset") && !Logged("LS REFUSED") &&
		          Logged("LS installed P1") && Setting(2) == 18 && Save() == kNothing && FileCount() == 0 && g_messages.size() == 2,
			"noreset: a changed byte at R1: S-reset and S-save are out, two messages, no file; the settings apply");
		// A reset nobody sees but the engine's own answer: our file has another index afterwards.
		MakeNewForms(kNewIndex);
		g_formsNew = true;
		Put<std::uint8_t>(g_file, 0x218, kNewIndex);
		Put<float>(g_newOptions[0], 0x74, 8);
		Frames(20);
		Check(Setting(2) == 24, "noreset: after a reset the settings follow our file's new index");
		g_fileLoaded = false;
		Frames(20);
		Check(Count("LivingStarfield.esm is not active after the game loaded its data again") == 1, "noreset: our file is not there any more: one line, and the job ends");
	}
}
