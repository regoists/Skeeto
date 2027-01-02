#include "clientux/combat/skeeto_attack_attribution.h"
#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "settings/skeeto_hud_gate_settings.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_instrument_skin.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/skeeto_paint_pawn.h"
#include "hud/shared/skeeto_status_fonts.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "navigation/skeeto_navigation.h"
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

void ElimOnChapterLoad(bool sameMap) {
	// Campaign wipes may reload the very same chapter. Only mode 2 counts
	// these as resets. Modes 1 and 3 keep their totals across chapter changes.
	if (g_elimMode == 1 || g_elimMode == 3) return;
	if (g_elimMode == 2 || !sameMap) ElimResetCounts();
}

void ElimOnMissionLost() {
	if (g_elimMode == 2) ElimResetCounts();
}

void ElimCreditIdleKills(int common, int special, int witch, int tank) {
	if (!g_optElim && !HudSuitePartEnabled(HudPartKills)) return;
	// All-deaths mode already counts a non-local Tank via the normal event path.
	if (g_elimTankMode == 1) tank = 0;
	if (common) g_elimCi.fetch_add(common, std::memory_order_relaxed);
	if (special || witch) g_elimSi.fetch_add(special + witch, std::memory_order_relaxed);
	if (witch) g_elimWitch.fetch_add(witch, std::memory_order_relaxed);
	if (tank) g_elimTank.fetch_add(tank, std::memory_order_relaxed);
	if (common || special || witch || tank) ElimPersistMarkChanged();
}

// Paint: local m_checkpointZombieKills deltas drive elim CI/SI/Witch/Tank counts.
void ElimCkptPaintPump() {
	if ((!g_optElim && !HudSuitePartEnabled(HudPartKills)) || !CkptZombieKillsReady()) {
		g_elimCkptHaveSample = false;
		return;
	}
	// A kill and player_bot_replace may arrive together. Read the outgoing
	// human's last delta once, then disarm until control returns.
	const bool active = FeedbackLocalSurvivorActive();
	const bool leaving = !active && g_elimCkptHaveSample && g_paintPawn.team.load(std::memory_order_relaxed) == 1;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| (!active && !leaving) || !g_engine || !EngInGame()) {
		g_elimCkptHaveSample = false;
		return;
	}
	const int local = g_paintPawn.index.load(std::memory_order_relaxed);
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
	if (leaving) g_elimCkptHaveSample = false;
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

static DWORD g_roundT0 = 0;
static bool g_roundTiming = false;
static DWORD g_roundFrozenMs = 0;

static unsigned long g_speedFontId = 0;
static int g_speedFontTall = 0;
static unsigned long g_timerFontId = 0;
static int g_timerFontTall = 0;
static unsigned long g_speedTimerLabelFont = 0;
static int g_speedTimerLabelTall = 0;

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
	return g_roundTiming ? GetTickCount() - g_roundT0 : g_roundFrozenMs;
}

void ElimHudInvalidateSpeedTimerDigits() {
	g_speedFontId = 0;
	g_speedFontTall = 0;
	g_timerFontId = 0;
	g_timerFontTall = 0;
}

void ElimHudInvalidateSpeedTimerFonts() {
	ElimHudInvalidateSpeedTimerDigits();
	// Keep the last row height for layout while font creation is suspended.
	g_speedTimerLabelFont = 0;
}

static void EnsureSpeedTimerFonts() {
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

	const int labelWant = HudFontPx(20);
	if (!g_speedTimerLabelFont || g_speedTimerLabelTall != labelWant) {
		static SurfOwnedHudFont labelFont;
		const unsigned long f = HudAcquireLayoutFont(labelWant, labelFont, 650);
		if (f) {
			g_speedTimerLabelFont = f;
			g_speedTimerLabelTall = labelWant;
		}
	}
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

// Only move the painted panel. The saved anchor remains the starting point
// on every frame, including while the minimap is being moved or resized.
static void ElimPosition(int sw, int sh, instrument::Size panel, int& x, int& y,
	const DirectorHudBounds& bounds) {
	HudFinalizePos(&g_elimAbs, &g_elimOffX, &g_elimOffY, g_elimAlign, sw, sh, panel.w, panel.h, &x, &y);
	if (HudMenuPage(kMenuPageElimHud) && MenuPositionEditing()) return;
	RECT map{};
	int mx, my, size;
	if (skeeto_nav::MinimapBounds(mx, my, size)) map = {mx, my, mx + size, my + size};

	const RECT* rows[8];
	int count = 0;
	auto add = [&](const RECT& r) {
		if (r.right > r.left && r.bottom > r.top) rows[count++] = &r;
	};
	add(map);
	add(bounds.threats);
	add(bounds.director);
	add(bounds.pressure);
	add(bounds.phase);
	add(bounds.local);
	const int ox = x, oy = y;
	auto overlap = [&](int px, int py, int first, int end, int gap) {
		// Preserve the existing clearance along an axis that did not move.
		const int dx = px == ox ? 0 : gap, dy = py == oy ? 0 : gap;
		int total = 0;
		for (int i = first; i < end; ++i) {
			const RECT& r = *rows[i];
			const int w = (std::min)(px + panel.w + dx, int(r.right)) - (std::max)(px - dx, int(r.left));
			const int h = (std::min)(py + panel.h + dy, int(r.bottom)) - (std::max)(py - dy, int(r.top));
			if (w > 0 && h > 0) total += w * h;
		}
		return total;
	};
	int covered = overlap(x, y, 0, count, 0);
	if (!covered) return;

	// Headers help choose a free destination but never displace a clear anchor.
	const int primary = count;
	add(bounds.mission);
	add(bounds.kills);
	int headers = overlap(x, y, primary, count, 0);
	int travel = 0;
	// Crossing two edges also finds pockets between the map and another row.
	// Try a flush fit only if the normal gutter left no clear position.
	for (int gap = HudScalePx(12, 100); ; gap = 0) {
		int xs[1 + 2 * _countof(rows)]{ox}, ys[1 + 2 * _countof(rows)]{oy};
		for (int i = 0; i < count; ++i) {
			const RECT& r = *rows[i];
			xs[2*i+1] = r.right + gap;
			xs[2*i+2] = r.left - panel.w - gap;
			ys[2*i+1] = r.bottom + gap;
			ys[2*i+2] = r.top - panel.h - gap;
		}
		for (int j = 0; j <= 2*count; ++j) {
			for (int i = 0; i <= 2*count; ++i) {
				int px, py;
				HudPlaceAbs(sw, sh, panel.w, panel.h, xs[i], ys[j], &px, &py);
				const int distance = std::abs(px - ox) + std::abs(py - oy);
				if (!covered && !headers && distance >= travel) continue;
				const int area = overlap(px, py, 0, primary, gap);
				if (area > covered) continue;
				const int extra = overlap(px, py, primary, count, gap);
				if (area == covered && (extra > headers || (extra == headers && distance >= travel))) continue;
				covered = area;
				headers = extra;
				travel = distance;
				x = px;
				y = py;
			}
		}
		if (!gap || (!covered && !headers)) break;
	}
}

void ElimPaintHud(const DirectorHudBounds& bounds) {
	const bool preview = HudMenuPage(5) || HudMenuPage(kMenuPageElimLines);
	if (!preview && !HudWantsDraw(g_optElim, 5)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	HudStatusEnsureFont();
	if (!g_hudFont) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_elimScale;
	const int layoutPx = HudScalePx(g_elimLayoutFont, sc);
	const unsigned long layoutFont = HudAcquireLayoutFont(layoutPx, hudLayoutFontSlot, 700);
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
	const int titleW = SurfTextWFont(layoutFont, title);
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
		const int plate = ResolvePlate(Elims, size, sw, sh);
		if (plate >= 0) ElimPosition(sw, sh, size, px, py, bounds);
		if (plate >= 0 && DrawPlatePart(Elims, plate, px, py, size,
			{0, 0, 100, 100}, {0, 0, 512, Elims.usedHeight})) {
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
	// One stable board. The category glyphs carry the old colour key;
	// reserve a separate column for counts, percentages and compact units.
	using skfinish::Stamp;
	static constexpr Stamp symbols[] = {Stamp::Special, Stamp::Common, Stamp::Knife, Stamp::Skeet,
		Stamp::Slash, Stamp::Headshot, Stamp::Tank, Stamp::Witch};
	static_assert(_countof(symbols) == kElimLineCount);
	const int digitH = g_hudFontTall;
	const int gap = HudScalePx(5, sc);
	const int sign = (std::max)({digitH, layoutPx, hudLayoutFontSlot.linePx});
	const int row = (std::max)(sign + HudScalePx(3, sc), digitH + gap);
	const int inset = HudScalePx(10, sc);
	const int topH = row + HudScalePx(3, sc);
	int scoreWidths[kElimLineCount]{}, fallbackWidths[kElimLineCount]{};
	// A first headshot can change "--" to "100%" in one frame.
	const wchar_t* reserve = ElimLineOn(5) ? L"100%" : L"000";
	valW = (std::max)({valW, skfinish::DigitsWidth(digitH, reserve), SurfTextWFont(g_hudFont, reserve)});
	int breaks = 0;
	auto group = [](int id) { return id < 2 ? 0 : id < 6 ? 1 : 2; };
	for (int i = 0; i < nLines; ++i) {
		labW = (std::max)(labW, SurfTextWFont(g_hudFont, ElimLabel(ids[i])));
		scoreWidths[i] = skfinish::DigitsWidth(digitH, vals[i]);
		fallbackWidths[i] = SurfTextWFont(g_hudFont, vals[i]);
		valW = (std::max)({valW, scoreWidths[i], fallbackWidths[i]});
		if (i && group(ids[i]) != group(ids[i-1])) ++breaks;
	}
	const int titleText = SurfTextWFont(g_hudFont, title);
	const int inner = sign + gap + (std::max)({labW + 2*gap + valW, titleW, titleText});
	const int panelW = inner + 2*inset;
	const int panelH = 2*gap + topH + nLines*row + breaks*gap;
	int x = 0, y = 0;
	ElimPosition(sw, sh, {panelW, panelH}, x, y, bounds);
	const int left = x + inset, right = left + inner, labelX = left + sign + gap;
	const COLORREF paper = RGB(250, 244, 230), coral = RGB(255, 121, 94);
	skfinish::Wash(x, y, panelW, panelH, RGB(9, 15, 23), 103);
	skfinish::Wash(x, y, panelW, topH + gap, RGB(175, 56, 32), 66);
	const int titleY = y + gap + row/2;
	skfinish::Emblem(Stamp::Tally, left, titleY-sign/2, sign, coral);
	SurfTextAt(g_hudFont, labelX, titleY-digitH/2, paper, title);
	const int hair = titleY + row/2;
	skfinish::Wash(left, hair, inner, HudScalePx(2, sc), coral, 215);
	int ty = y + gap + topH;
	for (int i = 0; i < nLines; ++i, ty += row) {
		const int id = ids[i];
		if (i && group(id) != group(ids[i-1])) {
			skfinish::Wash(left, ty+gap/2, inner, 1, RGB(207, 226, 242), 100);
			ty += gap;
		}
		const int cy = ty + row/2;
		const COLORREF tint = ElimLineColor(id);
		skfinish::Emblem(symbols[id], left, cy-sign/2, sign, tint);
		const bool empty = !wcscmp(vals[i], L"0") || !wcscmp(vals[i], L"--");
		const COLORREF value = empty ? RGB(178, 192, 203) : id < 2 ? tint : paper;
		SurfTextAt(g_hudFont, labelX, cy-digitH/2, RGB(225, 234, 241), ElimLabel(id));
		if (!skfinish::Digits(right-scoreWidths[i], cy-digitH/2, digitH, value, vals[i]))
			SurfTextAt(g_hudFont, right-fallbackWidths[i], cy-digitH/2, value, vals[i]);
	}
}

static void HudSegGauge(int x, int y, int w, int h, int pct, COLORREF fg, int segs) {
	const int gap = 2;
	const int segW = (w - gap * (segs - 1)) / segs;
	for (int i = 0; i < segs; ++i) {
		const int sx = x + i * (segW + gap);
		SurfColor(255, 255, 255, 22);
		SurfFill(sx, y, sx + segW, y + h);
		const int thresh = (i + 1) * 100 / segs;
		if (pct >= thresh) {
			SurfColor(GetRValue(fg), GetGValue(fg), GetBValue(fg), 220);
			SurfFill(sx, y, sx + segW, y + h);
		}
	}
}

void SpeedPaintHud() {
	if (!HudWantsDraw(g_optSpeed, 13)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	EnsureSpeedTimerFonts();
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
	const int unitW = g_speedTimerLabelFont ? SurfTextWFont(g_speedTimerLabelFont, unit) : 0;
	const int labW = g_speedTimerLabelFont ? SurfTextWFont(g_speedTimerLabelFont, lab) : 32;
	const int numH = g_speedFontTall > 0 ? g_speedFontTall + 2 : 28;
	const int labH = g_speedTimerLabelTall > 0 ? g_speedTimerLabelTall + 2 : HudScalePx(14, sc);
	COLORREF numCol = RGB(255, 236, 210);
	if (spd >= 300) numCol = RGB(255, 96, 88);
	else if (spd >= 240) numCol = RGB(255, 214, 96);
	else if (spd >= 180) numCol = RGB(130, 255, 168);

	if (g_speedTexture) {
		using namespace instrument;
		const int reserved = SurfTextWFont(g_speedFontId, L"8888");
		Size size = Fit({HudScalePx(272, sc), HudScalePx(50, sc)}, SpeedDigits,
			numW > reserved ? numW : reserved, numH);
		size = Fit(size, SpeedUnit, unitW, g_speedTimerLabelTall);
		int x = 0, y = 0;
		if (DrawPlate(Speed, &g_speedAbs, &g_speedOffX, &g_speedOffY, g_speedAlign, sw, sh, size, &x, &y)) {
			SurfTextAt(g_speedFontId, x + Px(size.w, SpeedDigits.right) - numW,
				CenterY(y, size, SpeedDigits, numH), numCol, num);
			if (g_speedTimerLabelFont)
				DrawCenter(x, y, size, SpeedUnit, g_speedTimerLabelFont, unitW, g_speedTimerLabelTall,
					RGB(225, 205, 181), unit);
			const int bx = x + Px(size.w, 7), by = y + Px(size.h, 77);
			HudSegGauge(bx, by, Px(size.w, 82), Px(size.h, 10), spd * 100 / 400, numCol, 10);
			return;
		}
	}

	const int gap = HudScalePx(5, sc);
	const int digitH = g_speedFontTall;
	const int digitW = skfinish::DigitsWidth(digitH, num);
	const int labelW = (std::max)(labW, unitW);
	const int icon = (std::max)(kSurfOwnedFontMinPx, HudScalePx(26, sc));
	const int numBox = (std::max)({digitW, numW, skfinish::DigitsWidth(digitH, L"000"),
		skfinish::DigitsWidth(HudScalePx(g_speedLayoutFont, sc), L"000")});
	const int faceH = (std::max)({labH*2, numH, icon, HudScalePx(g_speedLayoutFont, sc)});
	const int width = icon + numBox + 2*gap + labelW;
	const int rail = (std::max)(5, HudScalePx(11, sc));
	const int panelW = width + gap*4, panelH = faceH + rail + gap*2;
	int x = 0, y = 0;
	HudFinalizePos(&g_speedAbs, &g_speedOffX, &g_speedOffY, g_speedAlign, sw, sh, panelW, panelH, &x, &y);
	const int x0 = x + gap*2, right = x0 + icon + gap + numBox, cy = y + gap + faceH/2;
	const COLORREF accent = spd < 180 ? RGB(113, 222, 247) : numCol;
	skfinish::Ribbon(x, y, panelW, panelH, 100);
	skfinish::Emblem(skfinish::Stamp::Speed, x0, cy-icon/2, icon, accent);
	if (!skfinish::Digits(right-digitW, cy-digitH/2, digitH, numCol, num))
		SurfTextAt(g_speedFontId, right-numW, cy-numH/2, numCol, num);
	if (g_speedTimerLabelFont) {
		SurfTextAt(g_speedTimerLabelFont, right+gap, cy-labH, RGB(217, 227, 238), lab);
		SurfTextAt(g_speedTimerLabelFont, right+gap, cy, accent, unit+1);
	}
	skfinish::Tachometer(x0, y+gap+faceH, width, rail, spd, accent);
}

void TimerPaintHud() {
	if (!HudWantsDraw(g_optTimer, 14)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	EnsureSpeedTimerFonts();
	if (!g_timerFontId) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_timerScale;

	const DWORD ms = RoundElapsedMs();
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
	const int numH = g_timerFontTall > 0 ? g_timerFontTall + 2 : 24;

	if (g_timerTexture) {
		using namespace instrument;
		const int labW = g_speedTimerLabelFont ? SurfTextWFont(g_speedTimerLabelFont, lab) : 48;
		const int reserved = SurfTextWFont(g_timerFontId, L"88:88:88");
		Size size = Fit({HudScalePx(226, sc), HudScalePx(56, sc)}, TimerDigits,
			numW > reserved ? numW : reserved, numH);
		if (g_speedTimerLabelFont) size = Fit(size, TimerLabel, labW + 8, g_speedTimerLabelTall);
		int x = 0, y = 0;
		if (DrawPlate(Timer, &g_timerAbs, &g_timerOffX, &g_timerOffY, g_timerAlign, sw, sh, size, &x, &y)) {
			const COLORREF green = RGB(120, 230, 150);
			if (g_speedTimerLabelFont) {
				const int labelY = CenterY(y, size, TimerLabel, g_speedTimerLabelTall);
				const int labelX = CenterX(x, size, TimerLabel, labW);
				if (g_roundTiming) {
					SurfColor(120, 230, 150, ((GetTickCount() / 500) & 1) ? 240 : 80);
					SurfFill(labelX - 7, labelY + 4, labelX - 3, labelY + 8);
				}
				SurfTextAt(g_speedTimerLabelFont, labelX, labelY, RGB(176, 230, 190), lab);
			}
			DrawCenter(x, y, size, TimerDigits, g_timerFontId, numW, numH, RGB(230, 255, 236), num);
			HudSegGauge(x + Px(size.w, 10), y + Px(size.h, 85), Px(size.w, 79),
				HudScalePx(2, sc), (totalSec % 60) * 100 / 59, green, 12);
			return;
		}
	}

	static SurfOwnedHudFont caption;
	const auto font = SurfAcquireOwnedHudFont(caption, HudFontPx(20), 600,
		kFontFlagAntiAlias | kFontFlagDropShadow, "Microsoft YaHei");
	const auto label = font ? font : g_speedTimerLabelFont;
	const int labH = (font ? caption.linePx : g_speedTimerLabelTall) + 2;
	const int labW = label ? SurfTextWFont(label, lab) : 0;
	const int gap = HudScalePx(5, sc);
	const int digitH = g_timerFontTall;
	const int digitW = skfinish::DigitsWidth(digitH, num);
	const int faceH = (std::max)(numH, HudScalePx(g_timerLayoutFont, sc));
	const int watch = (std::max)(24, faceH + labH);
	const int figures = (std::max)({digitW, numW, skfinish::DigitsWidth(HudScalePx(g_timerLayoutFont, sc), num)});
	const int panelW = 4*gap + watch + (std::max)(figures, labW + 2*gap);
	const int panelH = watch + 2*gap;
	int x = 0, y = 0;
	HudFinalizePos(&g_timerAbs, &g_timerOffX, &g_timerOffY, g_timerAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = g_roundTiming ? RGB(114, 243, 200) : RGB(255, 189, 98);
	const COLORREF white = RGB(255, 250, 231);
	const int left = x + gap, top = y + gap, tx = left + watch + gap;
	skfinish::Wash(x, y, panelW, panelH, RGB(7, 19, 28), 106);
	const float angle = float(ms % 60000) * (6.2831853f/60000.f);
	if (skfinish::Stopwatch(left, top, watch, accent, angle)) {
		const int cx = left + watch/2, cy = top + watch*57/100;
		const int unit = (std::max)(1, watch/18);
		SurfColor(255, 254, 241, 255);
		if (g_roundTiming) SurfFill(cx-unit, cy-unit, cx+unit, cy+unit);
		else {
			SurfFill(cx-2*unit, cy-2*unit, cx-unit, cy+2*unit);
			SurfFill(cx+unit, cy-2*unit, cx+2*unit, cy+2*unit);
		}
	} else skfinish::Meter(left, top+watch/2, watch, gap, (ms % 60000)/60000.f, accent);
	if (label) SurfTextAt(label, tx, top, accent, lab);
	const int cy = top + labH + faceH/2;
	if (!skfinish::Digits(tx, cy-digitH/2, digitH, white, num))
		SurfTextAt(g_timerFontId, tx, cy-numH/2, white, num);
}
