#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "settings/skeeto_hud_gate_settings.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_instrument_skin.h"
#include "hud/satellite/skeeto_elim_hud_externs.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_ui_text.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>

void ElimNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_elimAbs, &g_elimOffX, &g_elimOffY, g_elimAlign, dx, dy);
}
void SpeedNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_speedAbs, &g_speedOffX, &g_speedOffY, g_speedAlign, dx, dy);
}
void TimerNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_timerAbs, &g_timerOffX, &g_timerOffY, g_timerAlign, dx, dy);
}

static int g_elimCkptZk[kCkptZkN]{};
static bool g_elimCkptHaveSample = false;

void ElimCkptResetSample() {
	g_elimCkptHaveSample = false;
}

// Paint: local m_checkpointZombieKills deltas drive elim CI/SI/Witch/Tank counts.
void ElimCkptPaintPump() {
	if ((!g_optElim && !HudSuitePartEnabled(HudPartKills)) || !CkptZombieKillsReady()) {
		g_elimCkptHaveSample = false;
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !FeedbackLocalSurvivorActive() || !g_engine || !EngInGame()) {
		g_elimCkptHaveSample = false;
		return;
	}
	const int local = g_dbgLocalEnt.load(std::memory_order_relaxed);
	if (local <= 0) { g_elimCkptHaveSample = false; return; }
	void* me = EntGet(local);
	if (!EntReadable(me)) { g_elimCkptHaveSample = false; return; }
	int zk[kCkptZkN]{};
	if (!CkptReadZombieKills(me, zk)) return;
	if (!g_elimCkptHaveSample) {
		memcpy(g_elimCkptZk, zk, sizeof(zk));
		g_elimCkptHaveSample = true;
		return;
	}
	// A chapter/checkpoint reset invalidates the whole sample, not just one counter.
	for (int i = 0; i < kCkptZkN; ++i) {
		if (zk[i] < g_elimCkptZk[i]) {
			memcpy(g_elimCkptZk, zk, sizeof(zk));
			return;
		}
	}
	bool changed = false;
	for (int i = 0; i < kCkptZkN; ++i) {
		if (zk[i] == g_elimCkptZk[i]) continue;
		const int d = zk[i] - g_elimCkptZk[i];
		g_elimCkptZk[i] = zk[i];
		changed = true;
		if (i == 0) g_elimCi.fetch_add(d, std::memory_order_relaxed);
		else if (i >= 1 && i <= 6) g_elimSi.fetch_add(d, std::memory_order_relaxed);
		else if (i == 7) {
			g_elimWitch.fetch_add(d, std::memory_order_relaxed);
			g_elimSi.fetch_add(d, std::memory_order_relaxed);
		} else if (i == 8) g_elimTank.fetch_add(d, std::memory_order_relaxed);
	}
	if (changed) ElimPersistMarkChanged();
}

static SurfOwnedHudFont hudLayoutFontSlot;
static SurfOwnedHudFont hudLayoutSubFontSlot;

static DWORD g_roundT0 = 0;
static bool g_roundTiming = false;
static DWORD g_roundFrozenMs = 0;

static unsigned long g_speedFontId = 0;
static int g_speedFontTall = 0;
static unsigned long g_timerFontId = 0;
static int g_timerFontTall = 0;

void RoundTimerOnStart() {
	g_roundT0 = GetTickCount();
	g_roundTiming = true;
	g_roundFrozenMs = 0;
}

void RoundTimerOnEnd() {
	if (g_roundTiming) {
		g_roundFrozenMs = GetTickCount() - g_roundT0;
		g_roundTiming = false;
	}
}

DWORD RoundElapsedMs() {
	if (g_roundTiming) {
		DWORD now = GetTickCount();
		if (now >= g_roundT0) return now - g_roundT0;
		return 0;
	}
	return g_roundFrozenMs;
}

void ElimHudInvalidateSpeedTimerFonts() {
	g_speedFontId = 0;
	g_speedFontTall = 0;
	g_timerFontId = 0;
	g_timerFontTall = 0;
}

void SurfEnsureSpeedTimerFonts() {
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int speedWant = HudFontPx(g_speedFont);
	const int timerWant = HudFontPx(g_timerFont);
	if (!g_speedFontId || g_speedFontTall != speedWant) {
		static SurfOwnedHudFont speedFont;
		unsigned long f = SurfAcquireOwnedHudFont(speedFont, speedWant, 800, flags);
		if (f) {
			g_speedFontId = f;
			g_speedFontTall = speedWant;
		}
	}
	if (!g_timerFontId || g_timerFontTall != timerWant) {
		static SurfOwnedHudFont timerFont;
		unsigned long f = SurfAcquireOwnedHudFont(timerFont, timerWant, 800, flags);
		if (f) {
			g_timerFontId = f;
			g_timerFontTall = timerWant;
		}
	}
	SurfEnsureHudSubFont();
}

bool ElimLineOn(int i) {
	return i >= 0 && i < kElimLineCount && (g_elimShow & (1 << i)) != 0;
}

void ElimSetLine(int i, bool on) {
	if (i < 0 || i >= kElimLineCount) return;
	if (on)
		g_elimShow |= (1 << i);
	else
		g_elimShow &= ~(1 << i);
	g_elimShow &= kElimShowAll;
}

const wchar_t* ElimPresetName() {
	if (g_elimShow == kElimShowAll) return UiText(UiId::Text_3e616b8c, L"完整");
	if (g_elimShow == kElimShowCompact) return UiText(UiId::Text_2da3cd40, L"精简");
	return UiText(UiId::Text_c84b66c6, L"自定义");
}

static const wchar_t* ElimLabel(int which) {
	static const wchar_t* kEn[] = {
		L"Special Infected Kills",
		L"Common Infected Kills",
		L"SI Melee Kills",
		L"Skeet Kills",
		L"Melee Skeets",
		L"Headshot rate",
		L"Tank Kills",
		L"Witch Kills"
	};
	static const wchar_t* kZh[] = {
		L"特感击杀",
		L"普感击杀",
		L"特感刀杀",
		L"空爆数量",
		L"刀爆数量",
		L"爆头率",
		L"Tank 击杀",
		L"Witch 击杀"
	};
	if (which < 0 || which >= kElimLineCount) return L"";
	return UiHudLanguage(g_elimLang) ? kZh[which] : kEn[which];
}

int ElimCountAt(int which) {
	switch (which) {
	case 0: return g_elimSi.load(std::memory_order_relaxed);
	case 1: return g_elimCi.load(std::memory_order_relaxed);
	case 2: return g_elimSiMelee.load(std::memory_order_relaxed);
	case 3: return g_elimSkeet.load(std::memory_order_relaxed);
	case 4: return g_elimMeleeSkeet.load(std::memory_order_relaxed);
	case 6: return g_elimTank.load(std::memory_order_relaxed);
	case 7: return g_elimWitch.load(std::memory_order_relaxed);
	default: return 0;
	}
}

static void ElimFormatCount(int v, wchar_t* buf, int cap) {
	if (!buf || cap < 4) return;
	if (v < 0) v = 0;
	if (g_elimNumStyle == 1) {
		if (v < 10000) {
			swprintf_s(buf, cap, L"%d", v);
			return;
		}
		if (v < 100000000) {
			const double w = (double)v / 10000.0;
			if (w < 100.0) {
				swprintf_s(buf, cap, L"%.1f万", w);
				return;
			}
			if (w < 9999.5) {
				swprintf_s(buf, cap, L"%.0f万", w);
				return;
			}
		}
		swprintf_s(buf, cap, L"%.2f亿", (double)v / 100000000.0);
		return;
	}
	if (g_elimNumStyle == 2) {
		if (v < 1000) {
			swprintf_s(buf, cap, L"%d", v);
			return;
		}
		if (v < 1000000) {
			swprintf_s(buf, cap, L"%.1fK", (double)v / 1000.0);
			return;
		}
		const double m = (double)v / 1000000.0;
		if (m < 10.0)
			swprintf_s(buf, cap, L"%.2fM", m);
		else if (m < 100.0)
			swprintf_s(buf, cap, L"%.1fM", m);
		else
			swprintf_s(buf, cap, L"%.0fM", m);
		return;
	}
	swprintf_s(buf, cap, L"%d", v);
}

const wchar_t* ElimNumStyleName() {
	switch (g_elimNumStyle) {
	case 1: return UiText(UiId::Text_e4dadb6f, L"万/亿缩写");
	case 2: return UiText(UiId::Text_e61f7bba, L"K/M 缩写");
	default: return UiText(UiId::Text_25627ddc, L"完整数字");
	}
}

const wchar_t* ElimTankModeName() {
	return g_elimTankMode == 1 ? UiText(UiId::ElimTankModeAll, L"任意 Tank 死亡")
		: UiText(UiId::ElimTankModeOwn, L"仅自己击杀");
}

void ElimFormatLine(int which, wchar_t* buf, int cap) {
	if (!buf || cap < 8) return;
	if (which == 5) {
		const int tot = g_elimHsPool.load(std::memory_order_relaxed);
		const int hs = g_elimHs.load(std::memory_order_relaxed);
		if (tot <= 0)
			swprintf_s(buf, cap, L"%s: --", ElimLabel(5));
		else
			swprintf_s(buf, cap, L"%s: %d%%", ElimLabel(5), (hs * 100 + tot / 2) / tot);
		return;
	}
	wchar_t val[16]{};
	ElimFormatCount(ElimCountAt(which), val, 16);
	swprintf_s(buf, cap, L"%s: %s", ElimLabel(which), val);
}

static void ElimFormatValue(int which, wchar_t* buf, int cap) {
	if (!buf || cap < 4) return;
	if (which == 5) {
		const int tot = g_elimHsPool.load(std::memory_order_relaxed);
		const int hs = g_elimHs.load(std::memory_order_relaxed);
		if (tot <= 0) {
			swprintf_s(buf, cap, L"--");
			return;
		}
		swprintf_s(buf, cap, L"%d%%", (hs * 100 + tot / 2) / tot);
		return;
	}
	ElimFormatCount(ElimCountAt(which), buf, cap);
}

static COLORREF ElimLineColor(int which) {
	switch (which) {
	case 0: return RGB(255, 118, 88);
	case 1: return RGB(255, 214, 96);
	case 2: return RGB(186, 214, 255);
	case 3: return RGB(64, 220, 255);
	case 4: return RGB(130, 255, 168);
	case 6: return RGB(255, 96, 72);
	case 7: return RGB(214, 176, 255);
	default: return RGB(255, 186, 110);
	}
}

float LocalHorizSpeed() {
	if (!g_entlist || g_offAbsVelocity < 0 || g_offAbsVelocity > 0x4000) return 0.f;
	const int local = EngLocal();
	if (local <= 0) return 0.f;
	void* me = EntGet(local);
	if (!EntReadable(me)) return 0.f;
	float* pv = (float*)((uint8_t*)me + g_offAbsVelocity);
	if (!PtrCommitted(pv)) return 0.f;
	return sqrtf(pv[0] * pv[0] + pv[1] * pv[1]);
}

void ElimPaintHud() {
	const bool preview = HudMenuPage(5) || HudMenuPage(kMenuPageElimLines);
	if (!preview && !HudWantsDraw(g_optElim, 5)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	SurfEnsureHudFont();
	SurfEnsureSpeedTimerFonts();
	if (!g_hudFont) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_elimScale;
	const int layoutPx = HudScalePx(g_elimLayoutFont, sc);
	const int layoutSubPx = HudScalePx(20, sc);
	unsigned long layoutFont = HudAcquireLayoutFont(layoutPx, hudLayoutFontSlot, 700);
	unsigned long layoutSub =
		HudAcquireLayoutFont(layoutSubPx, hudLayoutSubFontSlot, 650);
	if (!layoutFont) return;

	int ids[kElimLineCount]{};
	wchar_t vals[kElimLineCount][16]{};
	int nLines = 0;
	int labW = 0;
	int valW = 0;
	for (int i = 0; i < kElimLineCount; ++i) {
		if (!ElimLineOn(i)) continue;
		ids[nLines] = i;
		ElimFormatValue(i, vals[nLines], 16);
		const int lw = SurfTextWFont(layoutFont, ElimLabel(i));
		const int vw = SurfTextWFont(layoutFont, vals[nLines]);
		if (lw > labW) labW = lw;
		if (vw > valW) valW = vw;
		++nLines;
	}
	if (nLines <= 0 && !preview && !HudLayoutPeer(g_optElim, 5)) return;

	const wchar_t* title = UiHudLanguage(g_elimLang) ? L"击杀统计" : L"ELIMS";
	const wchar_t* tag = UiHudLanguage(g_elimLang) ? L"战斗" : L"COMBAT";
	const int titleW = SurfTextWFont(layoutFont, title);
	const int tagW = layoutSub ? SurfTextWFont(layoutSub, tag) : 0;
	if (g_elimTexture) {
		using namespace instrument;
		const int rowH = layoutPx + HudScalePx(5, sc);
		const int textH = nLines > 0 ? nLines * rowH : layoutPx;
		const int textWidth = labW + HudScalePx(7, sc);
		Size size{HudScalePx(158, sc), HudScalePx(137, sc)};
		size = Fit(size, ElimTitle, titleW, layoutPx);
		size = Fit(size, ElimLabels, textWidth, textH);
		size = Fit(size, ElimValues, valW, textH);
		int px = 0, py = 0;
		if (DrawPlate(Elims, &g_elimAbs, &g_elimOffX, &g_elimOffY, g_elimAlign,
			sw, sh, size, &px, &py)) {
			SurfTextAt(layoutFont, px + Px(size.w, ElimTitle.left),
				CenterY(py, size, ElimTitle, layoutPx), RGB(252, 244, 231), title);
			int ty = py + Px(size.h, ElimLabels.top);
			const int leftX = px + Px(size.w, ElimLabels.left);
			const int valRight = px + Px(size.w, ElimValues.right);
			for (int i = 0; i < nLines; ++i, ty += rowH) {
				const COLORREF lc = ElimLineColor(ids[i]);
				SurfColor(GetRValue(lc), GetGValue(lc), GetBValue(lc), 220);
				SurfFill(leftX, ty + HudScalePx(3, sc), leftX + HudScalePx(2, sc), ty + layoutPx);
				SurfTextAt(layoutFont, leftX + HudScalePx(7, sc), ty, RGB(250, 244, 232), ElimLabel(ids[i]));
				SurfTextAt(layoutFont, valRight - SurfTextWFont(layoutFont, vals[i]), ty,
					RGB(31, 24, 20), vals[i]);
			}
			return;
		}
	}
	// Keep labels on the player's font. The counter column accepts both
	// tabular scores and localized abbreviations rendered by ISurface.
	const int digitH = (std::max)(kSurfOwnedFontMinPx, g_hudFontTall * 9 / 10);
	const int lh = (std::max)(layoutPx, g_hudFontTall) + HudScalePx(6, sc);
	const int titleH = (std::max)(lh, layoutSubPx + HudScalePx(4, sc));
	const int padX = HudScalePx(13, sc);
	const int padY = HudScalePx(7, sc);
	const int tab = HudScalePx(10, sc);
	int scoreWidths[kElimLineCount]{}, fallbackWidths[kElimLineCount]{};
	valW = (std::max)(valW, skfinish::DigitsWidth(digitH, L"000"));
	for (int i = 0; i < nLines; ++i) {
		labW = (std::max)(labW, SurfTextWFont(g_hudFont, ElimLabel(ids[i])));
		scoreWidths[i] = skfinish::DigitsWidth(digitH, vals[i]);
		fallbackWidths[i] = SurfTextWFont(g_hudFont, vals[i]);
		valW = (std::max)({valW, scoreWidths[i], fallbackWidths[i]});
	}
	const int inner = (std::max)(labW + tab + valW, (std::max)(titleW, SurfTextWFont(g_hudFont, title)) + tagW)
		+ HudScalePx(18, sc);
	const int panelW = padX * 2 + inner;
	const int panelH = padY * 2 + titleH + nLines * lh;
	int x = 0, y = 0;
	HudFinalizePos(&g_elimAbs, &g_elimOffX, &g_elimOffY, g_elimAlign, sw, sh, panelW, panelH, &x, &y);
	const int tx = x + padX, right = tx + inner;
	const COLORREF accent = RGB(255, 176, 108);
	skfinish::Plate(x, y, panelW, panelH, accent, preview ? 160 : 115);
	int ty = y + padY;
	SurfTextAt(g_hudFont, tx, ty + (titleH - g_hudFontTall) / 2, RGB(255, 248, 231), title);
	if (layoutSub)
		SurfTextAt(layoutSub, right - tagW, ty + (titleH - layoutSubPx) / 2, accent, tag);
	ty += titleH;
	for (int i = 0; i < nLines; ++i, ty += lh) {
		const COLORREF lc = ElimLineColor(ids[i]);
		const int cy = ty + lh / 2;
		const int mark = HudScalePx(4, sc);
		SurfColor(GetRValue(lc), GetGValue(lc), GetBValue(lc), 224);
		SurfFill(tx, cy - mark / 2, tx + mark, cy - mark / 2 + mark);
		SurfColor(GetRValue(lc), GetGValue(lc), GetBValue(lc), 24);
		SurfFill(right - valW - mark, ty + 1, right + mark, ty + lh - 1);
		SurfTextAt(g_hudFont, tx + tab, cy - g_hudFontTall / 2, RGB(207, 222, 233), ElimLabel(ids[i]));
		if (!skfinish::Digits(right - scoreWidths[i], cy - digitH / 2, digitH, lc, vals[i]))
			SurfTextAt(g_hudFont, right - fallbackWidths[i], cy - g_hudFontTall / 2, lc, vals[i]);
	}
}

void SpeedPaintHud() {
	const bool preview = HudMenuPage(13);
	if (!HudWantsDraw(g_optSpeed, 13)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	SurfEnsureSpeedTimerFonts();
	if (!g_speedFontId) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_speedScale;

	const int spd = (int)(LocalHorizSpeed() + 0.5f);
	wchar_t num[16]{};
	swprintf_s(num, 16, L"%d", spd);
	const wchar_t* lab = UiText(UiId::Text_ba77560c, L"速度");
	const wchar_t* unit = L" u/s";
	const int numW = SurfTextWFont(g_speedFontId, num);
	const int unitW = g_hudSubFont ? SurfTextWFont(g_hudSubFont, unit) : 0;
	const int labW = g_hudSubFont ? SurfTextWFont(g_hudSubFont, lab) : 32;
	const int numH = g_speedFontTall > 0 ? g_speedFontTall + 2 : 28;
	const int labH = g_hudSubFontTall > 0 ? g_hudSubFontTall + 2 : HudScalePx(14, sc);
	COLORREF numCol = RGB(255, 236, 210);
	if (spd >= 300) numCol = RGB(255, 96, 88);
	else if (spd >= 240) numCol = RGB(255, 214, 96);
	else if (spd >= 180) numCol = RGB(130, 255, 168);

	if (g_speedTexture) {
		using namespace instrument;
		const int reserved = SurfTextWFont(g_speedFontId, L"8888");
		Size size = Fit({HudScalePx(272, sc), HudScalePx(50, sc)}, SpeedDigits,
			numW > reserved ? numW : reserved, numH);
		size = Fit(size, SpeedUnit, unitW, g_hudSubFontTall);
		int x = 0, y = 0;
		if (DrawPlate(Speed, &g_speedAbs, &g_speedOffX, &g_speedOffY, g_speedAlign, sw, sh, size, &x, &y)) {
			SurfTextAt(g_speedFontId, x + Px(size.w, SpeedDigits.right) - numW,
				CenterY(y, size, SpeedDigits, numH), numCol, num);
			if (g_hudSubFont)
				DrawCenter(x, y, size, SpeedUnit, g_hudSubFont, unitW, g_hudSubFontTall,
					RGB(225, 205, 181), unit);
			const int bx = x + Px(size.w, 7), by = y + Px(size.h, 77);
			HudSegGauge(bx, by, Px(size.w, 82), Px(size.h, 10), spd * 100 / 400, numCol, 10);
			return;
		}
	}

	const int padX = HudScalePx(12, sc), padY = HudScalePx(7, sc);
	const int digitH = g_speedFontTall;
	const int digitW = skfinish::DigitsWidth(digitH, num);
	const int labelW = (std::max)(labW, unitW);
	const int readoutW = (std::max)({digitW, numW, skfinish::DigitsWidth(digitH, L"000"),
		skfinish::DigitsWidth(HudScalePx(g_speedLayoutFont, sc), L"000")});
	const int coreH = (std::max)({labH * 2, numH, HudScalePx(g_speedLayoutFont, sc)});
	const int inner = (std::max)(HudScalePx(108, sc), labelW + padX + readoutW);
	const int panelW = padX * 2 + inner;
	const int panelH = padY * 2 + coreH + HudScalePx(11, sc);
	int x = 0, y = 0;
	HudFinalizePos(&g_speedAbs, &g_speedOffX, &g_speedOffY, g_speedAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = spd < 180 ? RGB(97, 217, 237) : numCol;
	skfinish::Plate(x, y, panelW, panelH, accent, preview ? 155 : 105);
	const int tx = x + padX, cy = y + padY + coreH / 2;
	if (g_hudSubFont) {
		SurfTextAt(g_hudSubFont, tx, cy - labH, RGB(214, 232, 244), lab);
		SurfTextAt(g_hudSubFont, tx, cy, accent, unit + 1);
	}
	if (!skfinish::Digits(tx + inner - digitW, cy - digitH / 2, digitH, numCol, num))
		SurfTextAt(g_speedFontId, tx + inner - numW, cy - numH / 2, numCol, num);

	// Sixteen 25 u/s steps. Only the illuminated edge follows velocity.
	const int base = y + panelH - padY;
	const int gap = (std::max)(1, HudScalePx(2, sc));
	for (int i = 0; i < 16; ++i) {
		const int left = tx + inner * i / 16, right = tx + inner * (i + 1) / 16 - gap;
		const int rise = HudScalePx(3, sc) + HudScalePx(6, sc) * i / 15;
		const int live = (std::clamp)(spd - 25 * i, 0, 25);
		SurfColor(145, 191, 212, 68);
		SurfFill(left, base - rise, right, base);
		if (live) {
			SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 235);
			SurfFill(left, base - rise, left + (live * (right - left) + 24) / 25, base);
		}
	}
}

void TimerPaintHud() {
	const bool preview = HudMenuPage(14);
	if (!HudWantsDraw(g_optTimer, 14)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	SurfEnsureSpeedTimerFonts();
	if (!g_timerFontId) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_timerScale;

	DWORD ms = RoundElapsedMs();
	if (preview && ms == 0 && !g_roundTiming) ms = 0;
	const int totalSec = (int)(ms / 1000);
	const int h = totalSec / 3600;
	const int m = (totalSec / 60) % 60;
	const int s = totalSec % 60;
	wchar_t num[20]{};
	if (h > 0)
		swprintf_s(num, 20, L"%d:%02d:%02d", h, m, s);
	else
		swprintf_s(num, 20, L"%02d:%02d", m, s);
	const wchar_t* lab = UiText(UiId::Text_33bb0588, L"回合时间");
	const int numW = SurfTextWFont(g_timerFontId, num);
	const int labW = g_hudSubFont ? SurfTextWFont(g_hudSubFont, lab) : 48;
	const int numH = g_timerFontTall > 0 ? g_timerFontTall + 2 : 24;
	const int labH = g_hudSubFontTall > 0 ? g_hudSubFontTall + 2 : 14;

	if (g_timerTexture) {
		using namespace instrument;
		const int reserved = SurfTextWFont(g_timerFontId, L"88:88:88");
		Size size = Fit({HudScalePx(226, sc), HudScalePx(56, sc)}, TimerDigits,
			numW > reserved ? numW : reserved, numH);
		if (g_hudSubFont) size = Fit(size, TimerLabel, labW + 8, g_hudSubFontTall);
		int x = 0, y = 0;
		if (DrawPlate(Timer, &g_timerAbs, &g_timerOffX, &g_timerOffY, g_timerAlign, sw, sh, size, &x, &y)) {
			const COLORREF green = RGB(120, 230, 150);
			if (g_hudSubFont) {
				const int labelY = CenterY(y, size, TimerLabel, g_hudSubFontTall);
				const int labelX = CenterX(x, size, TimerLabel, labW);
				if (g_roundTiming) {
					SurfColor(120, 230, 150, ((GetTickCount() / 500) & 1) ? 240 : 80);
					SurfFill(labelX - 7, labelY + 4, labelX - 3, labelY + 8);
				}
				SurfTextAt(g_hudSubFont, labelX, labelY, RGB(176, 230, 190), lab);
			}
			DrawCenter(x, y, size, TimerDigits, g_timerFontId, numW, numH, RGB(230, 255, 236), num);
			HudSegGauge(x + Px(size.w, 10), y + Px(size.h, 85), Px(size.w, 79),
				HudScalePx(2, sc), (totalSec % 60) * 100 / 59, green, 12);
			return;
		}
	}

	const int padX = HudScalePx(13, sc), padY = HudScalePx(8, sc);
	const int digitH = g_timerFontTall;
	const int digitW = skfinish::DigitsWidth(digitH, num);
	const int numBoxH = (std::max)(numH, HudScalePx(g_timerLayoutFont, sc));
	const int gap = HudScalePx(5, sc);
	const int trackH = HudScalePx(3, sc);
	const int inner = (std::max)({HudScalePx(112, sc), numW, digitW, labW + padX + gap,
		skfinish::DigitsWidth(HudScalePx(g_timerLayoutFont, sc), num)});
	const int panelW = padX * 2 + inner;
	const int panelH = padY * 2 + labH + gap * 2 + numBoxH + trackH;
	int x = 0, y = 0;
	HudFinalizePos(&g_timerAbs, &g_timerOffX, &g_timerOffY, g_timerAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = g_roundTiming ? RGB(104, 240, 192) : RGB(255, 191, 100);
	const COLORREF white = RGB(255, 250, 231);
	skfinish::Plate(x, y, panelW, panelH, accent, preview ? 155 : 105);
	const int tx = x + padX, ty = y + padY;
	if (g_hudSubFont)
		SurfTextAt(g_hudSubFont, tx, ty, RGB(208, 227, 240), lab);
	const int light = HudScalePx(8, sc);
	const int bx = tx + inner - light, by = ty + (labH - light) / 2;
	if (g_roundTiming) {
		SurfColor(104, 240, 192, 125 + (int)(ms % 1000) * 120 / 1000);
		SurfFill(bx, by, bx + light, by + light);
	} else {
		SurfColor(255, 191, 100, 232);
		SurfFill(bx, by, bx + trackH, by + light);
		SurfFill(bx + light - trackH, by, bx + light, by + light);
	}
	const int cy = ty + labH + gap + numBoxH / 2;
	if (!skfinish::Digits(tx + (inner - digitW) / 2, cy - digitH / 2, digitH, white, num))
		SurfTextAt(g_timerFontId, tx + (inner - numW) / 2, cy - numH / 2, white, num);
	const int lineY = y + panelH - padY - trackH;
	skfinish::Meter(tx, lineY, inner, trackH, (ms % 60000) / 60000.f, accent);
	SurfColor(5, 16, 27, 210);
	for (int i = 1; i < 12; ++i) {
		const int tick = tx + i * inner / 12;
		SurfFill(tick, lineY, tick + 1, lineY + trackH);
	}
}
