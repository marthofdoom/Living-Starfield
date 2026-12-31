// Dev build only (LS_DEV_DENSITYTEST): the measurement side of the density breaking-point test
// (Docs/PLAN-DENSITY-CHANCES.md 6.2 and 6.3). Main thread only: everything here runs in the gated frame job.
#include "DataEpoch.h"
#include "Dev.h"
#include "DevInternal.h"
#include "Game.h"
#include "Log.h"
#include "Options.h"
#include "PresenceSeats.h"
#include "Thunks.h"

#include <Windows.h>
#include <Psapi.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace ls::dev
{
	namespace
	{
		struct Step
		{
			apply::DensityOverride t{};
		};

		std::vector<Step> g_steps;
		bool              g_haveIni = false;
		std::uint32_t     g_step = 0;  // 1-based once started; 0 = before the first step (the sliders apply)
		bool              g_ready = false;
		std::uint64_t     g_lastAdvanceMs = 0;
		bool              g_haveAdvance = false;

		// Manual mode guard (6.3): a load is taken as the start of the next step only when no block of land was made in
		// the kDecideMs after it (the player is in space, the load is not a landing) and the last advance is 60 s old.
		constexpr std::uint64_t kDecideMs = 10000;
		constexpr std::uint64_t kMinStepMs = 60000;
		bool                    g_pending = false;
		std::uint64_t           g_pendingMs = 0;
		std::uint64_t           g_pendingBlocks = 0;

		std::uint64_t g_qpcFreq = 1, g_qpcStart = 0;
		std::uint64_t g_lastQpc = 0;
		std::vector<float> g_window;
		std::uint64_t      g_windowStartMs = 0;
		std::uint64_t      g_lastMemMs = 0;
		std::uint64_t      g_foundUntilMs = 0;
		std::uint64_t      g_dropsLogged = 0;

		// The live Max (0) or Min (1) requests per block, read from the setting's cell; 0 when it cannot be found.
		std::uint32_t LiveSetting(std::uint32_t index)
		{
			const char* why = nullptr;
			void* const cell = options::SettingValue(index, why);
			return cell ? game::Load32(cell) : 0;
		}

		double Ms(std::uint64_t qpcDelta) { return static_cast<double>(qpcDelta) * 1000.0 / static_cast<double>(g_qpcFreq); }

		std::string Trim(std::string s)
		{
			const auto a = s.find_first_not_of(" \t\r");
			const auto b = s.find_last_not_of(" \t\r");
			return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
		}

		void Drain(std::uint64_t nowMs)
		{
			DevEvent e;
			while (g_ring.Pop(e)) {
				if (e.kind == 1) {
					log::Line("DT block ms=%.3f tid=%u main=%u drew=%u sites=%u planet=%08X serial=%llu", Ms(e.qpc1 - e.qpc0), e.tid, e.main, e.drew, e.sites,
						e.planet, static_cast<unsigned long long>(e.block));
				} else {
					char raw[40] = "-";
					if (e.haveRaw) {
						for (int i = 0; i < 16; ++i) {
							std::snprintf(raw + i * 2, 3, "%02X", e.raw[i]);
						}
					}
					char result[16];
					if (e.resultKind == 0) {
						std::snprintf(result, sizeof(result), "null");
					} else if (e.resultKind == 1) {
						std::snprintf(result, sizeof(result), "source");
					} else {
						std::snprintf(result, sizeof(result), "%08X", e.result);
					}
					log::Line("DT site route=%c planet=%08X src=%08X result=%s raw=%s block=%llu tid=%u t.ms=%.0f", e.route, e.planet, e.src, result, raw,
						static_cast<unsigned long long>(e.block), e.tid, Ms(e.qpc0 - g_qpcStart));
					if (e.resultKind == 2 && e.haveRaw) {  // its place in the world: a DT sitepos line, once the player stands there
						Site site;
						site.id = e.result;
						site.src = e.src;
						site.planet = e.planet;
						std::memcpy(&site.lon, e.raw, 8);
						std::memcpy(&site.lat, e.raw + 8, 8);
						SiteAdd(site, nowMs);
					}
				}
			}
			const std::uint64_t dropped = g_ring.Dropped();
			if (dropped != g_dropsLogged) {
				g_dropsLogged = dropped;
				log::Line("DT ring dropped=%llu", static_cast<unsigned long long>(dropped));
			}
		}

		void FrameWindow(std::uint64_t ms)
		{
			LARGE_INTEGER now;
			QueryPerformanceCounter(&now);
			const auto q = static_cast<std::uint64_t>(now.QuadPart);
			if (g_lastQpc) {
				const double gap = Ms(q - g_lastQpc);
				if (gap > 1000.0) {
					log::Line("DT stall ms=%.0f", gap);
					g_foundUntilMs = ms + 10000;
				} else {
					g_window.push_back(static_cast<float>(gap));
				}
			}
			g_lastQpc = q;
			if (g_windowStartMs == 0) {
				g_windowStartMs = ms;
			}
			if (ms - g_windowStartMs >= 10000) {
				if (!g_window.empty()) {
					std::vector<float> v = g_window;
					std::sort(v.begin(), v.end());
					const auto at = [&](double p) { return v[std::min(v.size() - 1, static_cast<std::size_t>(p * static_cast<double>(v.size())))]; };
					const auto over = [&](float t) { return static_cast<unsigned>(std::count_if(v.begin(), v.end(), [&](float x) { return x > t; })); };
					log::Line("DT frame window.s=10 n=%zu p50=%.2f p95=%.2f p99=%.2f max=%.2f over33=%u over100=%u", v.size(), at(0.50), at(0.95), at(0.99),
						v.back(), over(33.0f), over(100.0f));
				}
				g_window.clear();
				g_windowStartMs = ms;
			}
			if (ms - g_lastMemMs >= 10000) {
				g_lastMemMs = ms;
				PROCESS_MEMORY_COUNTERS c{};
				c.cb = sizeof(c);
				if (K32GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof(c))) {
					log::Line("DT mem ws.mb=%llu commit.mb=%llu", static_cast<unsigned long long>(c.WorkingSetSize >> 20),
						static_cast<unsigned long long>(c.PagefileUsage >> 20));
				}
			}
		}

		void Advance(std::uint64_t ms)
		{
			if (g_step >= g_steps.size()) {
				log::Line("DT step hold why=done steps=%zu", g_steps.size());
				return;
			}
			++g_step;
			g_ready = false;
			g_haveAdvance = true;
			g_lastAdvanceMs = ms;
			const auto& t = g_steps[g_step - 1].t;
			log::Line("DT step k=%u N=%u max=%u min=%u pts=%u scan=%g std=%g poi=%g", g_step, t.maxRequests, t.maxRequests, t.minRequests, t.maxPoints, t.perScan,
				t.spacingStandard, t.spacingPOI);
		}
	}

	void ReadIni(const std::wstring& gameFolder, std::uintptr_t)
	{
		LARGE_INTEGER f, s;
		QueryPerformanceFrequency(&f);
		QueryPerformanceCounter(&s);
		g_qpcFreq = static_cast<std::uint64_t>(f.QuadPart);
		g_qpcStart = static_cast<std::uint64_t>(s.QuadPart);
		const std::wstring path = gameFolder + L"Data\\SFSE\\Plugins\\LivingStarfield-test.ini";
		const HANDLE       file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			log::Line("DT ini %ls not found: the sliders apply, no step", path.c_str());
			return;
		}
		std::string text(1 << 16, '\0');
		DWORD       done = 0;
		ReadFile(file, text.data(), static_cast<DWORD>(text.size()), &done, nullptr);
		CloseHandle(file);
		text.resize(done);
		g_haveIni = true;
		bool          templeRule = true;  // the empty ground around temples (Docs/PLAN-ALPHA.md 15.4)
		std::uint32_t templeKeyword = 0;
		std::size_t   at = 0;
		while (at < text.size()) {
			std::size_t end = text.find('\n', at);
			if (end == std::string::npos) {
				end = text.size();
			}
			std::string line = Trim(text.substr(at, end - at));
			at = end + 1;
			if (line.rfind("bObserve", 0) == 0) {  // every call through a release seat as an `LS seat` line (Thunks.h)
				const bool on = line.find('=') != std::string::npos && Trim(line.substr(line.find('=') + 1)) == "1";
				seats::SetObserve(on);
				log::Line("DT ini observe=%u", on ? 1u : 0u);
				continue;
			}
			if (line.rfind("bTempleClear", 0) == 0 && line.find('=') != std::string::npos) {
				templeRule = Trim(line.substr(line.find('=') + 1)) != "0";
				continue;
			}
			if (line.rfind("uTempleKeyword", 0) == 0 && line.find('=') != std::string::npos) {  // a form id of the load order, hex
				const std::string v = Trim(line.substr(line.find('=') + 1));
				char*             end_ = nullptr;
				const unsigned long id = std::strtoul(v.c_str(), &end_, 16);
				if (v.empty() || v.size() > 8 || *end_ != '\0') {
					log::Line("DT ini uTempleKeyword refused (want a form id, up to 8 hex digits): %s", v.c_str());
				} else {
					templeKeyword = static_cast<std::uint32_t>(id);
				}
				continue;
			}
			if (line.rfind("step", 0) != 0 || line.find('=') == std::string::npos) {
				continue;
			}
			Step         st;
			unsigned     mx = 0, mn = 0, pts = 0;
			float        scan = 0, sd = 0, poi = 0;
			const char*  v = line.c_str() + line.find('=') + 1;
			if (sscanf_s(v, "%u %u %u %f %f %f", &mx, &mn, &pts, &scan, &sd, &poi) != 6 || mn >= mx || mx > 64 || pts == 0) {
				log::Line("DT ini step refused (want: max min points perscan standard poi, Min below Max): %s", line.c_str());
				continue;
			}
			st.t = { mx, mn, pts, scan, sd, poi };
			g_steps.push_back(st);
		}
		presence::DevTemple(templeRule, templeKeyword);
		if (!templeRule || templeKeyword) {
			log::Line("DT ini temple.clear=%u temple.keyword=%08X", templeRule ? 1u : 0u, templeKeyword);
		}
		log::Line("DT ini %ls: %zu steps", path.c_str(), g_steps.size());
		AutoReadIni(text.data(), text.size());
		W6ReadIni(text.data(), text.size());
	}

	const apply::DensityOverride* Override() { return g_haveIni && g_step > 0 ? &g_steps[g_step - 1].t : nullptr; }

	bool LogFound(std::uint64_t ms) { return ms < g_foundUntilMs; }

	void OnLoadSeen(swl::LoadSeen seen, std::uint64_t ms)
	{
		W6BeforeFrame();
		if (seen != swl::LoadSeen::Loaded && seen != swl::LoadSeen::GapLoad) {
			return;
		}
		g_foundUntilMs = ms + 10000;
		if (seen == swl::LoadSeen::Loaded) {  // a GapLoad may be a slow save (the game saves by itself after a travel)
			SiteForget();
		}
		if (!g_haveIni || g_steps.empty()) {
			return;
		}
		if (AutoEnabled()) {
			const bool ours = AutoAwaitingLoad();
			AutoOnLoaded(ms);
			if (ours) {
				Advance(ms);
			}
			return;
		}
		// Manual mode: only a load whose request was seen (Loaded) can start a step. A GapLoad may be a slow save (the start
		// moved during a long stop with no request seen), so it never advances: logged, the step holds.
		if (seen != swl::LoadSeen::Loaded) {
			log::Line("DT step hold why=gapload (no load request seen; a slow save looks the same)");
			return;
		}
		g_pending = true;
		g_pendingMs = ms;
		g_pendingBlocks = g_blockCalls.load(std::memory_order_relaxed);
	}

	void OnFrame(std::uint64_t, std::uint64_t ms, std::uint32_t mainTid)
	{
		Drain(ms);
		FrameWindow(ms);
		// Not within 10 s of a loading screen; in the automated run only from the arrival at a spot to its end.
		TravelTick(ms);
		SiteTick(ms, ms >= g_foundUntilMs && !W6Enabled() && (!AutoEnabled() || AutoStanding()));
		if (g_pending && ms - g_pendingMs >= kDecideMs) {
			g_pending = false;
			if (g_blockCalls.load(std::memory_order_relaxed) != g_pendingBlocks) {
				log::Line("DT step hold why=landed (blocks were made right after the load)");
			} else if (g_haveAdvance && ms - g_lastAdvanceMs < kMinStepMs) {
				log::Line("DT step hold why=soon");
			} else {
				Advance(ms);
			}
		}
		if (AutoEnabled()) {
			AutoTick(ms, g_ready, g_step, static_cast<std::uint32_t>(g_steps.size()));
		}
		W6Tick(ms, mainTid);
	}

	void LogForm()
	{
		static const std::uint8_t* before = nullptr;  // never dereferenced: it may be released memory
		const std::uint8_t         index = g_dataEpoch.EsmIndex();
		const auto* const form = index == DataEpoch::kNotActive ? nullptr : static_cast<const std::uint8_t*>(options::g_engine.lookupForm(std::uint32_t{ index } << 24 | 0x800));
		if (!before) {
			log::Line("LS dev form 800 at=%llX", static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(form)));
		} else {
			std::uint32_t id = 0;
			SIZE_T        read = 0;
			const bool    there = ReadProcessMemory(GetCurrentProcess(), before + game::kForm_Id, &id, sizeof(id), &read) && read == sizeof(id);
			log::Line("LS dev form 800 at=%llX before=%llX its.page=%s its.form.id=%08X", static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(form)),
				static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(before)), there ? "readable" : "gone", id);
		}
		before = form;
	}

	void AfterPoll(bool onTarget, std::uint64_t)
	{
		if (g_step > 0 && !g_ready && onTarget) {
			g_ready = true;
			log::Line("DT step ready k=%u live max=%u min=%u", g_step, LiveSetting(0), LiveSetting(1));
		}
	}
}
