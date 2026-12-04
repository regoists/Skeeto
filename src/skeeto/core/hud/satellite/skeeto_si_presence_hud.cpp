#include "hud/satellite/skeeto_si_presence_hud.h"

#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "settings/skeeto_memory_si_settings.h"
#include "platform/skeeto_player_resource.h"
#include "bus/helpers/skeeto_surf_helpers.h"

#include <cstdio>
#include <cwchar>

// Paint owns the sample and font caches. Event/level paths publish only a reset.
static unsigned long g_siPresenceHudFontId = 0;
static int g_siPresenceHudFontTall = 0;
static unsigned long g_siPresenceHudBigFontId = 0;
static int g_siPresenceHudBigFontTall = 0;
static DWORD g_siPresenceHudSampleAt = 0;
static int g_siPresenceTotal = 0;
static int g_siPresenceSmokers = 0;
static bool g_siPresenceHaveSample = false;
static std::atomic<bool> g_siPresenceResetPending{false};

void SiPresenceHudResetSample() {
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
	if (g_siPresenceResetPending.exchange(false, std::memory_order_acq_rel))
		SiPresenceHudResetSample();
}

void SiPresenceHudInvalidateFont() {
	g_siPresenceHudFontId = 0;
	g_siPresenceHudFontTall = 0;
	g_siPresenceHudBigFontId = 0;
	g_siPresenceHudBigFontTall = 0;
}

void SiPresenceHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY,
		g_siPresenceHudAlign, dx, dy);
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
	if (!HudWantsDraw(g_optSiPresenceTotal || g_optSiPresenceSmoker, page)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || !MenuEnsureSurf()) return;
	if (g_optSiPresenceTotal || g_optSiPresenceSmoker) SiPresenceHudSampleImpl();
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const bool showTotal = g_optSiPresenceTotal || preview;
	const bool showSmoker = g_optSiPresenceSmoker || preview;
	const int cells = (showTotal ? 1 : 0) + (showSmoker ? 1 : 0);
	if (cells <= 0) return;
	const int sc = HudClampScale(g_siPresenceHudScale);
	const int labelPx = HudScalePx(g_siPresenceHudLayoutFont, sc);
	const int bigPx = HudScalePx(g_siPresenceHudLayoutFont + 12, sc);
	const unsigned long labelFont = HudAcquireLayoutFont(labelPx,
		&g_siPresenceHudFontId, &g_siPresenceHudFontTall, 700);
	const unsigned long bigFont = HudAcquireLayoutFont(bigPx,
		&g_siPresenceHudBigFontId, &g_siPresenceHudBigFontTall, 800);
	if (!labelFont || !bigFont) return;
	const int pad = HudScalePx(7, sc);
	const int titleH = labelPx + HudScalePx(5, sc);
	const int cellW = HudScalePx(92, sc);
	const int bodyH = bigPx + HudScalePx(12, sc);
	const int gap = HudScalePx(3, sc);
	const int panelW = pad * 2 + cells * cellW + (cells - 1) * gap;
	const int panelH = pad * 2 + titleH + bodyH;
	int x = 0, y = 0;
	HudFinalizePos(&g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY,
		g_siPresenceHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF cyan = RGB(68, 219, 230);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	// Offset rails and a compact scanner notch intentionally distinguish this
	// card from the rectangular network/memory readouts.
	SurfColor(54, 72, 88, 230);
	SurfFill(x + pad, y + pad + titleH - 1, x + panelW - pad, y + pad + titleH);
	SurfColor(GetRValue(cyan), GetGValue(cyan), GetBValue(cyan), 230);
	SurfFill(x, y, x + panelW - HudScalePx(18, sc), y + HudScalePx(2, sc));
	SurfFill(x + panelW - HudScalePx(13, sc), y, x + panelW, y + HudScalePx(2, sc));
	HudCornerBrackets(x, y, panelW, panelH, HudScalePx(9, sc), cyan, preview ? 220 : 130);
	SurfTextAt(labelFont, x + pad, y + pad, RGB(188, 216, 224), L"THREAT SCAN");
	int cx = x + pad;
	auto cell = [&](const wchar_t* label, int value, COLORREF color) {
		const int cy = y + pad + titleH;
		SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), 34);
		SurfFill(cx, cy, cx + cellW, cy + bodyH);
		SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), 210);
		SurfFill(cx, cy, cx + HudScalePx(2, sc), cy + bodyH);
		SurfTextAt(labelFont, cx + HudScalePx(7, sc), cy + HudScalePx(4, sc), color, label);
		wchar_t valueText[16]{};
		if (g_siPresenceHaveSample || preview)
			swprintf_s(valueText, 16, L"%d", g_siPresenceHaveSample ? value : (label[0] == L'S' ? 1 : 4));
		else
			wcsncpy_s(valueText, 16, L"--", _TRUNCATE);
		const int valueW = SurfTextWFont(bigFont, valueText);
		SurfTextAt(bigFont, cx + cellW - HudScalePx(7, sc) - valueW,
			cy + bodyH - bigPx - HudScalePx(3, sc), color, valueText);
		cx += cellW + gap;
	};
	const int totalForColor = g_siPresenceHaveSample ? g_siPresenceTotal : (preview ? 4 : 0);
	const int smokerForColor = g_siPresenceHaveSample ? g_siPresenceSmokers : (preview ? 1 : 0);
	if (showTotal) cell(UiText(UiId::Text_b1024cf3, L"特感"), g_siPresenceTotal, SiPresenceTotalColor(totalForColor));
	if (showSmoker) cell(L"SMOKER", g_siPresenceSmokers, SiPresenceSmokerColor(smokerForColor));
}
