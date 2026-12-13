#include "hud/satellite/skeeto_si_presence_hud.h"

#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "clientux/listen/skeeto_listen_director.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include <algorithm>
#include <cstring>
#include "settings/skeeto_memory_si_settings.h"
#include "platform/skeeto_player_resource.h"
#include "bus/helpers/skeeto_surf_helpers.h"

static SurfOwnedHudFont siPresenceHudFontSlot;
static SurfOwnedHudFont siPresenceHudBigFontSlot;

#include <cstdio>
#include <cwchar>

// Paint owns the sample and font caches. Event/level paths publish only a reset.
static DWORD g_siPresenceHudSampleAt = 0;
static int g_siPresenceTotal = 0;
static int g_siPresenceSmokers = 0;
static bool g_siPresenceHaveSample = false;
static std::atomic<bool> g_siPresenceResetPending{false};

namespace {
constexpr int kCommonSlots = 2048;
struct CommonPresence {
	bool host = false, authoritative = false, initialized = false;
	int value = -1, cursor = 1, last = 0, count = 0;
	DWORD nextSlice = 0, nextNative = 0;
	unsigned seenDeaths = 0;
	unsigned present[kCommonSlots]{};
};
CommonPresence commonPresence;
std::atomic<unsigned> commonDeaths[kCommonSlots]{};
std::atomic<unsigned> commonDeathRevision{0};

bool IsCommonNetClass(const ClientClass* cc) {
	return cc && cc->table && cc->table->name && std::strcmp(cc->table->name, "DT_Infected") == 0;
}
}
static void SiPresenceCommonReset() {
	if (commonPresence.initialized) commonPresence = {};
}

static void SiPresenceCommonClearDeaths() {
	if (commonDeathRevision.exchange(0, std::memory_order_acq_rel))
		for (auto& handle : commonDeaths) handle.store(0, std::memory_order_relaxed);
}

void SiPresenceHudOnCommonDeath(int victim) {
	if (!g_optSiPresenceCommon || !g_entlist || victim <= 0 || victim >= kCommonSlots || g_hudPostMissionQuiet)
		return;
	if (!IsCommonNetClass(EntClientClass(victim))) return;
	const unsigned handle = static_cast<unsigned>(EntGetRefHandle(EntGet(victim)));
	if (!handle || handle == ~0u || (handle & 0xfffu) != unsigned(victim)) return;
	// Remember the full identity, never just the slot: a newly spawned common
	// may reuse the slot before the next Paint. A duplicate death is idempotent.
	if (commonDeaths[victim].exchange(handle, std::memory_order_relaxed) != handle)
		commonDeathRevision.fetch_add(1, std::memory_order_release);
}

static void SiPresenceCommonSample(bool enabled, bool host, DWORD now) {
	auto& s = commonPresence;
	if (!enabled || g_hudPostMissionQuiet || !g_entlist || EngDrawingLoading()) {
		SiPresenceCommonReset();
		return;
	}
	if (!s.initialized || s.host != host) {
		SiPresenceCommonReset();
		s.initialized = true;
		s.host = host;
	}
	if (host && (!s.nextNative || LONG(now - s.nextNative) >= 0)) {
		s.nextNative = now + 100u;
		int count = 0;
		if (ListenLiveCommonCount(count)) {
			s.value = count;
			s.authoritative = true;
		} else if (s.authoritative) {
			const bool wasHost = s.host;
			s = {};
			s.initialized = true;
			s.host = wasHost;
			s.nextNative = now + 100u;
		}
	}
	if (s.authoritative) return;

	const auto revision = commonDeathRevision.load(std::memory_order_acquire);
	if (s.seenDeaths != revision) {
		s.seenDeaths = revision;
		for (int i = 1; i <= s.last; ++i) {
			if (s.present[i] && s.present[i] == commonDeaths[i].load(std::memory_order_relaxed)) {
				s.present[i] = 0;
				--s.count;
			}
		}
		if (s.value >= 0) s.value = s.count;
	}
	if (s.nextSlice && LONG(now - s.nextSlice) < 0) return;
	const int highest = (std::min)(EntHighestIndex(), kCommonSlots - 1);
	if (highest < 1) { s.value = -1; return; }
	for (int i = highest + 1; i <= s.last; ++i) {
		if (s.present[i]) { s.present[i] = 0; --s.count; }
	}
	s.last = highest;
	if (s.cursor > highest) s.cursor = 1;
	const int end = (std::min)(s.cursor + 255, highest);
	for (; s.cursor <= end; ++s.cursor) {
		unsigned handle = 0;
		if (IsCommonNetClass(EntClientClass(s.cursor)) && !EntNetDormant(s.cursor)) {
			handle = static_cast<unsigned>(EntGetRefHandle(EntGet(s.cursor)));
			if (handle == ~0u || (handle & 0xfffu) != unsigned(s.cursor)
				|| handle == commonDeaths[s.cursor].load(std::memory_order_relaxed)) handle = 0;
		}
		auto& previous = s.present[s.cursor];
		s.count += int(handle != 0) - int(previous != 0);
		previous = handle;
	}
	if (s.cursor > highest) {
		s.cursor = 1;
		s.value = s.count;
	} else if (s.value >= 0) {
		s.value = s.count;
	}
	s.nextSlice = now + 25u;
}

void SiPresenceHudResetSample() {
	SiPresenceCommonReset();
    g_siPresenceHudSampleAt = 0;
    g_siPresenceHaveSample = false;
    g_siPresenceTotal = g_siPresenceSmokers = 0;
}
static void SiPresenceHudSampleImpl() {
	// Boundary invalidation precedes the 500ms throttle and any resource reads.
	// Round-end PlayerResource can still report last-round live infected.
	if (g_hudPostMissionQuiet || !g_engine || !g_entlist || !EngInGame() || EngDrawingLoading()) {
		SiPresenceHudResetSample();
		return;
	}
	const DWORD now = GetTickCount();
	if (g_siPresenceHudSampleAt && now - g_siPresenceHudSampleAt < 500u) return;
	g_siPresenceHudSampleAt = now;
	g_siPresenceHaveSample = false;
	void* pr = TabPrFindInfectedResource();
	int total = 0, smokers = 0;
	if (pr) {
		for (int i = 1; i <= 32; ++i) {
			TabPrInfectedRow row{};
			if (!TabPrReadInfected(pr, i, row)) continue;
			if (row.team != 3 || row.alive == 0 || row.ghost != 0) continue;
			if ((row.zombieClass >= 1 && row.zombieClass <= 6) || row.zombieClass == 8) {
				++total;
				if (row.zombieClass == 1) ++smokers;
			}
		}
		g_siPresenceTotal = total;
		g_siPresenceSmokers = smokers;
		g_siPresenceHaveSample = true;
		return;
	}

	// Fallback: entity slots (PVS-sensitive).
	if (g_offTeam < 0 || g_offTeam > 0x4000
		|| g_offZombieClass < 0 || g_offZombieClass > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offIsGhost < 0 || g_offIsGhost > 0x4000) return;
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!EntReadable(e) || !EntNetworkable(i)) continue;
		const int* team = (const int*)((const uint8_t*)e + g_offTeam);
		const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
		const uint8_t* life = (const uint8_t*)e + g_offLifeState;
		const uint8_t* ghost = (const uint8_t*)e + g_offIsGhost;
		if (!PtrCommitted(team) || !PtrCommitted(zc)
			|| !PtrCommitted(life) || !PtrCommitted(ghost)) continue;
		if (*team != 3 || *life != 0 || *ghost != 0) continue;
		if ((*zc >= 1 && *zc <= 6) || *zc == 8) {
			++total;
			if (*zc == 1) ++smokers;
		}
	}
	g_siPresenceTotal = total;
	g_siPresenceSmokers = smokers;
	g_siPresenceHaveSample = true;
}

void SiPresenceHudRequestReset() {
	g_siPresenceResetPending.store(true, std::memory_order_release);
}

void SiPresenceHudPumpReset() {
	if (g_siPresenceResetPending.exchange(false, std::memory_order_acq_rel)) {
		SiPresenceCommonClearDeaths();
		SiPresenceHudResetSample();
	}
}

void SiPresenceHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY,
		g_siPresenceHudAlign, dx, dy);
}

static COLORREF SiPresenceCommonColor(int count) {
	if (count <= 0) return RGB(196, 204, 208);
	if (count < 10) return RGB(76, 222, 126);
	if (count < 20) return RGB(190, 224, 74);
	if (count <= 30) return RGB(248, 154, 58);
	if (count <= 60) return RGB(72, 148, 255);
	return RGB(190, 112, 238);
}

static COLORREF SiPresenceTotalColor(int count) {
	if (count <= 0) return RGB(196, 204, 208);
	if (count <= 3) return RGB(76, 222, 126);
	// The requested ranges overlap at six; the higher-alert orange tier wins.
	if (count < 6) return RGB(190, 224, 74);
	if (count <= 8) return RGB(248, 154, 58);
	return RGB(190, 112, 238);
}

static COLORREF SiPresenceSmokerColor(int count) {
	return count > 0 ? RGB(238, 78, 82) : RGB(196, 204, 208);
}

void SiPresenceHudPaint(int page) {
	const bool preview = HudMenuPage(page);
	if (!HudWantsDraw(g_optSiPresenceTotal || g_optSiPresenceSmoker || g_optSiPresenceCommon, page)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || !MenuEnsureSurf()) return;
	if (g_optSiPresenceTotal || g_optSiPresenceSmoker) SiPresenceHudSampleImpl();
	const bool host = ListenIsHost();
	SiPresenceCommonSample(g_optSiPresenceCommon, host, GetTickCount());
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const bool showTotal = g_optSiPresenceTotal || preview;
	const bool showSmoker = g_optSiPresenceSmoker || preview;
	const bool showCommon = g_optSiPresenceCommon || preview;
	const int cells = int(showTotal) + int(showSmoker) + int(showCommon);
	if (cells <= 0) return;
	const int sc = HudClampScale(g_siPresenceHudScale);
	const int labelPx = HudScalePx(g_siPresenceHudLayoutFont, sc);
	const int bigPx = HudScalePx(g_siPresenceHudLayoutFont + 12, sc);
	const unsigned long labelFont = HudAcquireLayoutFont(labelPx, siPresenceHudFontSlot, 700);
	const unsigned long bigFont = HudAcquireLayoutFont(bigPx, siPresenceHudBigFontSlot, 800);
	if (!labelFont || !bigFont) return;
	const int pad = HudScalePx(7, sc);
	const int titleH = labelPx + HudScalePx(5, sc);
	const int cellW = HudScalePx(92, sc);
	const int bodyH = bigPx + HudScalePx(12, sc);
	const int gap = HudScalePx(3, sc);
	const wchar_t* commonLabel = UiText(UiId::SiPresenceCommon, L"普感");
	const int panelW = pad * 2 + cells * cellW + (cells - 1) * gap;
	const int panelH = pad * 2 + titleH + bodyH;
	int x = 0, y = 0;
	HudFinalizePos(&g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY,
		g_siPresenceHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF cyan = RGB(68, 219, 230);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	SurfColor(54, 72, 88, 230);
	SurfFill(x + pad, y + pad + titleH - 1, x + panelW - pad, y + pad + titleH);
	SurfColor(GetRValue(cyan), GetGValue(cyan), GetBValue(cyan), 230);
	SurfFill(x, y, x + panelW, y + HudScalePx(2, sc));
	HudCornerBrackets(x, y, panelW, panelH, HudScalePx(9, sc), cyan, preview ? 220 : 130);
	SurfTextAt(labelFont, x + pad, y + pad, RGB(188, 216, 224), L"THREAT SCAN");
	int cx = x + pad;
	auto cell = [&](const wchar_t* label, int value, bool sampled, int previewValue, COLORREF color, int width) {
		const int cy = y + pad + titleH;
		SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), 34);
		SurfFill(cx, cy, cx + width, cy + bodyH);
		SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), 210);
		SurfFill(cx, cy, cx + HudScalePx(2, sc), cy + bodyH);
		SurfTextAt(labelFont, cx + HudScalePx(7, sc), cy + HudScalePx(4, sc), color, label);
		wchar_t valueText[16]{};
		if (sampled || preview)
			swprintf_s(valueText, 16, L"%d", sampled ? value : previewValue);
		else
			wcsncpy_s(valueText, 16, L"--", _TRUNCATE);
		const int valueW = SurfTextWFont(bigFont, valueText);
		SurfTextAt(bigFont, cx + width - HudScalePx(7, sc) - valueW,
			cy + bodyH - bigPx - HudScalePx(3, sc), color, valueText);
		cx += width + gap;
	};
	const int totalForColor = g_siPresenceHaveSample ? g_siPresenceTotal : (preview ? 4 : 0);
	const int smokerForColor = g_siPresenceHaveSample ? g_siPresenceSmokers : (preview ? 1 : 0);
	if (showTotal) cell(UiText(UiId::Text_b1024cf3, L"特感"), g_siPresenceTotal, g_siPresenceHaveSample, 4, SiPresenceTotalColor(totalForColor), cellW);
	if (showCommon) cell(commonLabel, commonPresence.value, commonPresence.value >= 0, 18,
		SiPresenceCommonColor(commonPresence.value >= 0 ? commonPresence.value : (preview ? 18 : 0)), cellW);
	if (showSmoker) cell(UiText(UiId::SiPresenceSmoker, L"舌头"), g_siPresenceSmokers, g_siPresenceHaveSample, 1, SiPresenceSmokerColor(smokerForColor), cellW);
}
