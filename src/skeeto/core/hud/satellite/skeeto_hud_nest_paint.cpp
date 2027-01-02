#include "bus/helpers/skeeto_event_player.h"
#include "clientux/listen/skeeto_listen_director.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/ammo/skeeto_overlay_frame.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "shared/skeeto_ui_text.h"
#include "clientux/system/skeeto_bot_names.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "settings/skeeto_cap_hud_settings.h"
#include "bus/helpers/skeeto_memread.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include <algorithm>
#include <cstring>
#include <cstdio>

bool g_optWitchStartleHud = false;     // witch_harasser_set screen banner
bool g_witchStartleHudAbs = false;
int g_witchStartleHudAlign = 4;
int g_witchStartleHudOffX = 0;
int g_witchStartleHudOffY = 90;
int g_witchStartleHudFont = 20;
int g_witchStartleHudScale = 100;
unsigned long g_witchStartleFontId = 0;
int g_witchStartleFontTall = 0;
DWORD g_witchStartleUntil = 0;
DWORD g_witchStartleT0 = 0;
wchar_t g_witchStartleName[24]{};

void ClampWitchStartleHud() {
	ClampHud6(&g_witchStartleHudAlign, &g_witchStartleHudOffX, &g_witchStartleHudOffY,
		&g_witchStartleHudFont, g_witchStartleHudAbs);
	g_witchStartleHudScale = HudClampScale(g_witchStartleHudScale);
}

bool g_optBwSelfHud = false;
bool g_bwSelfHudAbs = false;
int g_bwSelfHudAlign = 4;
int g_bwSelfHudOffX = 0;
int g_bwSelfHudOffY = 0;
int g_bwSelfHudScale = 100;

void ClampBwSelfHud() {
	if (g_bwSelfHudAlign < 0) g_bwSelfHudAlign = 0;
	if (g_bwSelfHudAlign > 5) g_bwSelfHudAlign = 5;
	ClampHudAbsCoord(g_bwSelfHudAbs, &g_bwSelfHudOffX, &g_bwSelfHudOffY, -400, 600);
	g_bwSelfHudScale = HudClampScale(g_bwSelfHudScale);
}
bool g_optItemHud = false;
int g_itemHudAlign = 4;
bool g_itemHudAbs = false;
int g_itemHudOffX = 150;
int g_itemHudOffY = 90;
int g_itemHudScale = 100;
int g_itemHudNade = 0;
int g_itemHudKit = 0;
int g_itemHudPills = 0;
DWORD g_itemHudSampleAt = 0;
bool g_optCustomDirectorHud = false;  // player intensity meters (no vanilla cvar)
bool g_dirHudAbs = false;
int g_dirHudX = 0;
int g_dirHudY = 14;
int g_dirHudScale = 100;
int g_dirHudFont = 24;
int g_dirHudLayoutFont = 24;

void DirHudResetPos() {
	g_dirHudAbs = false;
	g_dirHudX = 0;
	g_dirHudY = 14;
}
void DirHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_dirHudAbs, &g_dirHudX, &g_dirHudY, 4, dx, dy);
}

// Nest screen HUD leftovers: BwSelf / Item / Director / WitchStartle. Settings: team_world + satellite + ammo_map.

void WitchStartleHudResetPos() {
	g_witchStartleHudAlign = 4;
	g_witchStartleHudOffX = 0;
	g_witchStartleHudOffY = 90;
	g_witchStartleHudAbs = false;
}
void BwSelfHudResetPos() {
	g_bwSelfHudAbs = false;
	g_bwSelfHudAlign = 4;
	g_bwSelfHudOffX = 0;
	g_bwSelfHudOffY = 0;
}

void ItemHudResetPos() {
	g_itemHudAlign = 4;
	g_itemHudAbs = false;
	g_itemHudOffX = 150;
	g_itemHudOffY = 90;
}
void WitchStartleHudInvalidateFont() { g_witchStartleFontId = 0; g_witchStartleFontTall = 0; }
void WitchStartleHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_witchStartleHudAbs, &g_witchStartleHudOffX, &g_witchStartleHudOffY,
		g_witchStartleHudAlign, dx, dy);
}
void BwSelfHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_bwSelfHudAbs, &g_bwSelfHudOffX, &g_bwSelfHudOffY,
		g_bwSelfHudAlign, dx, dy);
}

void ItemHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_itemHudAbs, &g_itemHudOffX, &g_itemHudOffY, g_itemHudAlign, dx, dy);
}
// Local black-and-white (third-strike) screen badge — same cracked-heart ECG as world HUD.
void BwSelfHudPaint() {
	const bool preview = HudMenuPage(kMenuPageBwSelfHud);
	if (!HudWantsDraw(g_optBwSelfHud, kMenuPageBwSelfHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	if (!preview && IdleSwapHudQuietActive()) return;

	bool show = preview;
	if (!preview) {
		if (TeamHudLocalIsSpectating()) return;
		const int local = EngLocal();
		if (local <= 0) return;
		void* me = EntGet(local);
		if (!EntReadable(me)) return;
		if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
			const unsigned char* pl = (const unsigned char*)me + g_offLifeState;
			if (PtrCommitted(pl) && *pl != 0) return;
		}
		if (g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000) {
			const unsigned char* pi = (const unsigned char*)me + g_offIsIncapacitated;
			if (PtrCommitted(pi) && *pi != 0) return;
		}
		if (g_offThirdStrike >= 0 && g_offThirdStrike <= 0x4000) {
			const unsigned char* pt = (const unsigned char*)me + g_offThirdStrike;
			if (PtrCommitted(pt)) show = (*pt != 0);
		}
	}
	if (!show && HudLayoutPeer(g_optBwSelfHud, kMenuPageBwSelfHud))
		show = true;
	if (!show) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	const int sc = HudClampScale(g_bwSelfHudScale);
	// Base geometry is 2× menu scale so 100% matches the previous barely-readable 200%.
	const int drawSc = sc * 2;
	const int halfW = HudScalePx(14, sc) * 2;
	const int halfH = HudScalePx(12, sc) * 2;
	const int panelW = halfW * 2 + HudScalePx(4, sc) * 2;
	const int panelH = halfH * 2 + HudScalePx(4, sc) * 2;
	if (!g_bwSelfHudAbs) {
		g_bwSelfHudOffX = sw / 2 - panelW / 2;
		g_bwSelfHudOffY = sh / 2 + HudScalePx(72, sc);
		if (g_bwSelfHudOffX < 0) g_bwSelfHudOffX = 0;
		if (g_bwSelfHudOffY < 0) g_bwSelfHudOffY = 0;
		g_bwSelfHudAbs = true;
	}
	int x = 0, y = 0;
	HudPlaceAbs(sw, sh, panelW, panelH, g_bwSelfHudOffX, g_bwSelfHudOffY, &x, &y);
	const int cx = x + panelW / 2;
	const int cy = y + panelH / 2;
	const int pulse = 220 + (int)(((GetTickCount() / 110u) % 2u) * 28);
	WorldNoticeDrawBlackWhite(cx, cy, pulse, drawSc, WorldNoticeBadge::SelfBlackWhite);
}

void ItemHudSample() {
	const DWORD now = GetTickCount();
	if (g_itemHudSampleAt && now - g_itemHudSampleAt < 100u) return;
	g_itemHudSampleAt = now;
	g_itemHudNade = g_itemHudKit = g_itemHudPills = TW_None;
	const int local = EngLocal();
	if (local <= 0) return;
	void* me = EntGet(local);
	if (!EntReadable(me) || TeamHudLocalIsSpectating()) return;
	TeamHudSlot tmp{};
	// Same 100 ms cadence as before, but share the local inventory snapshot with
	// Team/Ammo HUD consumers instead of doing a second 16-handle walk.
	if (local <= 32)
		TeamHudReadWepsCached(me, local, &tmp, 100u);
	else
		TeamHudReadWeps(me, &tmp);
	g_itemHudNade = tmp.nade;
	g_itemHudKit = tmp.kit;
	g_itemHudPills = tmp.pills;
}

void ItemHudPaint() {
	const bool preview = HudMenuPage(kMenuPageItemHud);
	if (!preview && IdleSwapHudQuietActive()) return;
	if (!HudWantsDraw(g_optItemHud, kMenuPageItemHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf()) return;
	ItemHudSample();
	int items[3] = { g_itemHudNade, g_itemHudKit, g_itemHudPills };
	if (preview) {
		if (!items[0]) items[0] = TW_Molly;
		if (!items[1]) items[1] = TW_Kit;
		if (!items[2]) items[2] = TW_Pills;
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = HudClampScale(g_itemHudScale);
	const int pad = HudScalePx(6, sc);
	const int cell = HudScalePx(42, sc);
	const int gap = HudScalePx(4, sc);
	const int icon = HudScalePx(30, sc);
	const int panelW = pad * 2 + cell;
	const int panelH = pad * 2 + cell * 3 + gap * 2;
	int x = 0, y = 0;
	HudFinalizePos(&g_itemHudAbs, &g_itemHudOffX, &g_itemHudOffY, g_itemHudAlign,
		sw, sh, panelW, panelH, &x, &y);
	const COLORREF accents[3] = { RGB(255, 185, 86), RGB(92, 231, 193), RGB(125, 196, 255) };
	for (int i = 0; i < 3; ++i) {
		const int cy = y + pad + i * (cell + gap);
		const COLORREF c = items[i] ? accents[i] : RGB(122, 143, 160);
		skfinish::Plate(x, cy, panelW, cell, c, items[i] ? 102 : 66);
		const int mid = cy + cell / 2;
		// Small edge marks distinguish the three inventory slots even when empty.
		SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), items[i] ? 215 : 125);
		for (int k = 0; k <= i; ++k) {
			const int tick = mid + (2 * k - i) * gap / 2;
			SurfFill(x + panelW - pad, tick, x + panelW - pad / 2, tick + HudScalePx(2, sc));
		}
		if (items[i]) {
			const int ix = x + (panelW - icon) / 2;
			const int iy = cy + (cell - icon) / 2;
			TeamHudDrawIconEx(ix, iy, icon, icon, items[i], nullptr, false, false);
		} else {
			SurfFill(x + panelW / 2 - pad, mid, x + panelW / 2 + pad, mid + 1);
		}
	}
}

static COLORREF DirectorIntensityColor(int iv) {
	if (iv >= 85) return RGB(255, 72, 72);
	if (iv >= 50) return RGB(255, 186, 64);
	return RGB(80, 220, 120);
}

void DirectorHudPaint(RECT& bounds) {
	const bool preview = HudMenuPage(17);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optCustomDirectorHud, 17)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	TeamHudEnsureFonts();
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const TeamHudSlot* cols[kTeamHudMax + 1]{};
	int nCols = 0;
	auto pushCol = [&](const TeamHudSlot& sl) {
		if (!sl.present || nCols >= kTeamHudMax + 1) return;
		cols[nCols++] = &sl;
	};
	pushCol(g_teamHudLocal);
	for (int i = 0; i < kTeamHudMax; ++i)
		pushCol(g_teamHudSlots[i]);
	for (int a = 1; a < nCols; ++a) {
		const TeamHudSlot* t = cols[a];
		int j = a;
		while (j > 0 && cols[j - 1]->ent > t->ent) {
			cols[j] = cols[j - 1];
			--j;
		}
		cols[j] = t;
	}
	int n = nCols;
	if (n <= 0) {
		if (!preview && !HudLayoutPeer(g_optCustomDirectorHud, 17)) return;
		n = 4;
		for (int i = 0; i < n; ++i) cols[i] = nullptr;
	}
	const int sc = g_dirHudScale;
	const int face = HudScalePx(36, sc), meter = HudScalePx(9, sc);
	const int inset = HudScalePx(2, sc), gap = HudScalePx(6, sc);
	const int digitH = (std::max)(kSurfOwnedFontMinPx, HudScalePx(18, sc));
	static SurfOwnedHudFont numberSlot;
	const auto numberFont = HudAcquireLayoutFont(digitH, numberSlot, 700);
	const int digitsW = (std::max)(skfinish::DigitsWidth(digitH, L"100"), numberFont ? SurfTextWFont(numberFont, L"100") : 0);
	const int laneW = face + inset + meter;
	const int cellW = (std::max)(laneW, digitsW);
	// A large co-op party or 200% layout can exceed the screen width.
	const int perRow = (std::max)(1, (sw - gap) / (cellW + gap));
	const int rows = (n + perRow - 1) / perRow;
	const int columns = (n + rows - 1) / rows;
	const int deckW = columns * (cellW + gap) - gap;
	const int step = (std::max)(2, HudScalePx(4, sc));
	int tempo = 0;
	const bool haveTempo = DirectorTempoRead(&tempo) || preview;
	const wchar_t* mood = haveTempo ? DirectorTempoName(tempo) : nullptr;
	const int moodW = g_dirFont && mood ? SurfTextWFont(g_dirFont, mood) : 0;
	const int titleInset = kDirectorWaveSamples * step + 3 * gap;
	const int titleW = moodW ? titleInset + moodW : 0;
	// Reserve SUSTAIN_PEAK on smaller teams, so changing phase cannot move the roster.
	const int maxTitleW = moodW ? titleInset + SurfTextWFont(g_dirFont, DirectorTempoName(1)) : 0;
	const int titleH = moodW ? g_dirFontPx + gap : 0;
	const int stripH = (std::max)(digitH, numberSlot.linePx) + 2 * inset;
	const int panelW = (std::max)({deckW, maxTitleW, titleW});
	const int deckY = titleH + (moodW ? inset * 2 : 0);
	const int rowPitch = face + stripH + gap;
	const int panelH = deckY + rows * rowPitch - gap;
	int x = 0, y = 0;
	HudFinalizePos(&g_dirHudAbs, &g_dirHudX, &g_dirHudY, 4, sw, sh, panelW, panelH, &x, &y);
	bounds = {x, y, x + panelW, y + panelH};
	if (moodW) {
		const int side = (panelW - titleW) / 2, left = x + side;
		const int mid = y + titleH / 2;
		const COLORREF phase = DirectorTempoColor(tempo);
		skfinish::Ribbon(x, y, panelW, deckY, 108);
		if (side >= 8 * inset) {
			for (int i = 0; i < 4; ++i) {
				const int a = i * side / 4, b = (i + 1) * side / 4 - inset;
				SurfColor(GetRValue(phase), GetGValue(phase), GetBValue(phase), 48 + i * 60);
				SurfFill(x + a, mid, x + b, mid + inset);
				SurfFill(x + panelW - b, mid, x + panelW - a, mid + inset);
			}
		}
		DirectorTempoWave(left + gap, mid, step, g_dirFontPx, tempo, 255);
		SurfTextAt(g_dirFont, left + titleW - gap - moodW, y + gap / 2, RGB(249, 246, 233), mood);
	}

	// Each portrait and its VU meter share a baseline. Keep a full-height
	// continuous reading; mark the same 50/85 thresholds as DirectorIntensityColor.
	const int deckX = x + (panelW - deckW) / 2;
	for (int c = 0; c < n; ++c) {
		const TeamHudSlot* sp = cols[c];
		const int iv = sp ? sp->intensity : preview ? 22 + c * 24 : 0;
		const int cx = deckX + c % columns * (cellW + gap);
		const int fy = y + deckY + (c / columns) * rowPitch, baseline = fy + face;
		const int fx = cx + (cellW - laneW) / 2;
		const int bx = fx + face + inset;
		const COLORREF ink = DirectorIntensityColor(iv);
		if (c % columns == 0) {
			const int rowW = (std::min)(columns, n - c) * (cellW + gap) - gap;
			skfinish::Ribbon(deckX, baseline, rowW, stripH, 154);
		}
		SurfColor(6, 13, 23, 162);
		SurfFill(bx, fy, bx + meter, baseline);
		if (iv > 0) {
			const int top = baseline - (std::max)(1, (iv * face + 50) / 100);
			SurfColor(GetRValue(ink), GetGValue(ink), GetBValue(ink), 240);
			SurfFill(bx, top, bx + meter, baseline);
			SurfColor(255, 255, 255, 159);
			SurfFill(bx, top, bx + meter, top + 1);
		}
		const int mid = baseline - face / 2, high = baseline - (face * 85 + 50) / 100;
		if (face >= 28) {
			SurfColor(4, 14, 21, 124);
			for (int notch = 1; notch <= 4; ++notch) {
				const int yTick = fy + face * notch / 5;
				SurfFill(bx, yTick, bx + meter, yTick + 1);
			}
		}
		SurfColor(205, 233, 247, 202);
		SurfFill(bx + meter / 2, mid, bx + meter, mid + 1);
		SurfColor(255, 149, 94, 224);
		SurfFill(bx + meter / 2, high, bx + meter, high + 1);
		wchar_t value[12]{};
		swprintf_s(value, L"%d", iv);
		const int digitX = cx + (cellW - skfinish::DigitsWidth(digitH, value)) / 2;
		if (!skfinish::Digits(digitX, baseline + (stripH - digitH) / 2, digitH, ink, value) && numberFont)
			SurfTextAt(numberFont, cx + (cellW - SurfTextWFont(numberFont, value)) / 2,
				baseline + (stripH - numberSlot.linePx) / 2, ink, value);
		const bool present = sp && sp->present;
		const bool dead = present && sp->dead;
		const int idFace = TeamHudBindPlayerFace(present ? sp->steamAccount : 0,
			present ? sp->character : c, present && sp->incap);
		if (idFace >= 0) {
			const int brightness = dead ? 110 : 255;
			SurfColor(brightness, brightness, brightness, present ? 255 : 90);
			SurfDrawTextured(fx, fy, fx + face, fy + face, idFace);
		} else {
			SurfColor(30, 36, 46, 200);
			SurfFill(fx, fy, fx + face, fy + face);
		}
		if (dead) {
			const int inset = face / 4;
			const int right = fx + face - inset - 1;
			const int bottom = fy + face - inset - 1;
			SurfColor(255, 128, 128, 255);
			SurfLine(fx + inset, fy + inset, right, bottom);
			SurfLine(fx + inset, bottom, right, fy + inset);
		}
	}
	if (preview) {
		SurfColor(80, 210, 230, 170);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}

void WitchStartleHudClear() {
	g_witchStartleUntil = 0;
	g_witchStartleT0 = 0;
	g_witchStartleName[0] = 0;
}

void WitchStartleFillName(int entIdx, void* e, wchar_t* out, int cap) {
	if (!out || cap <= 0) return;
	out[0] = 0;
	int character = -1;
	if (e && g_offSurvivorCharacter >= 0 && g_offSurvivorCharacter <= 0x4000) {
		const int* pc = (const int*)((const uint8_t*)e + g_offSurvivorCharacter);
		if (PtrCommitted(pc) && *pc >= 0 && *pc <= 7)
			character = *pc;
	}
	PlayerInfo pi{};
	const bool havePi = entIdx > 0 && EngPlayerInfo(entIdx, &pi);
	character = TeamHudResolveAvatarProp(e, character, havePi ? &pi : nullptr);
	if (havePi && BotNameCopyForRole(character, pi, out, cap)) return;
	if (havePi && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, out, cap);
		out[cap - 1] = 0;
		if (out[0]) return;
	}
	wcsncpy(out, TeamHudCharName(character), cap - 1);
	out[cap - 1] = 0;
	if (!out[0] || (out[0] == L'?' && !out[1]))
		wcsncpy(out, UiText(UiId::Text_d455cf05, L"幸存者"), cap - 1);
	out[cap - 1] = 0;
}

void WitchStartleHudEnsureFonts() {
	ClampWitchStartleHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_witchStartleHudFont);
	if (!g_witchStartleFontId || g_witchStartleFontTall != want) {
		static SurfOwnedHudFont witchStartleFont;
		unsigned long f = SurfAcquireOwnedHudFont(witchStartleFont, want, 800, flags);
		if (f) { g_witchStartleFontId = f; g_witchStartleFontTall = want; }
	}
}

void WitchStartleHudPaint() {
	bool preview = HudMenuPage(kMenuPageWitchStartleHud);
	const bool peer = HudLayoutPeer(g_optWitchStartleHud, kMenuPageWitchStartleHud);
	if (!HudWantsDraw(g_optWitchStartleHud, kMenuPageWitchStartleHud)
		&& !(g_optWitchStartleHud && g_witchStartleUntil))
		return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	const DWORD now = SkeetoAnimationMs();
	const bool live = g_optWitchStartleHud && g_witchStartleUntil && now < g_witchStartleUntil;
	if (!preview && !live) {
		if (g_witchStartleUntil)
			WitchStartleHudClear();
		if (!peer) return;
		preview = true;
	}
	if (!MenuEnsureSurf()) return;
	WitchStartleHudEnsureFonts();
	if (!g_witchStartleFontId) return;

	int alpha = 255;
	if (!preview) {
		alpha = SkeetoNoticeAlpha(now - g_witchStartleT0, 4500u);
		if (alpha < 12) return;
	}

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	const int sc = g_witchStartleHudScale;
	wchar_t text[96]{};
	if (preview)
		wcsncpy(text, UiText(UiId::Text_3eb17d28, L"Ellis 惊扰了 Witch"), 95);
	else if (g_witchStartleName[0])
		swprintf_s(text, 96, UiText(UiId::Text_391e1347, L"%s 惊扰了 Witch"), g_witchStartleName);
	else
		wcsncpy(text, UiText(UiId::Text_265aa3d6, L"幸存者 惊扰了 Witch"), 95);
	text[95] = 0;
	const int textW = SurfTextWFont(g_witchStartleFontId, text);
	const int textH = g_witchStartleFontTall > 0 ? g_witchStartleFontTall + 2 : 20;
	const int stripe = HudScalePx(4, sc);
	const int icon = HudScalePx(22, sc);
	const int padX = HudScalePx(12, sc);
	const int padY = HudScalePx(8, sc);
	const int panelW = stripe + padX + icon + padX + textW + padX;
	const int panelH = padY * 2 + (textH > icon ? textH : icon);
	int x = 0, y = 0;
	HudFinalizePos(&g_witchStartleHudAbs, &g_witchStartleHudOffX, &g_witchStartleHudOffY,
		g_witchStartleHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 117, 151);
	skfinish::Plate(x, y, panelW, panelH, accent, alpha * 108 / 255);
	const int ix = x + stripe + padX, iy = y + (panelH - icon) / 2;
	const int center = ix + icon / 2;
	SurfColor(255, 94, 132, alpha * 90 / 255);
	SurfFill(ix, iy, ix + icon, iy + icon);
	SurfColor(255, 224, 224, alpha);
	SurfFill(center - stripe / 2, iy + icon / 6, center + (stripe + 1) / 2, iy + icon * 3 / 5);
	SurfFill(center - stripe / 2, iy + icon * 7 / 10, center + (stripe + 1) / 2, iy + icon * 7 / 8);
	const int tx = ix + icon + padX;
	SurfTextAt(g_witchStartleFontId, tx, y + (panelH - textH) / 2, RGB(255, 232, 224), text);
}

void WitchStartleOnEvent(void* ev) {
	if (!g_optWitchStartleHud && !g_optWorldWitchStartle) return;
	if (!ev || !SkeetoFeaturesOn()) return;
	if (!EvBool(ev, "first", true)) return;
	const int ent = EventPlayerSlot(ev, "userid");
	if (ent <= 0) return;
	void* e = EntGet(ent);
	if (!EntReadable(e) || g_offTeam < 0 || g_offTeam > 0x4000) return;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	if (!PtrCommitted(team) || *team != 2) return;

	wchar_t name[24]{};
	WitchStartleFillName(ent, e, name, 24);
	const DWORD now = SkeetoAnimationMs();
	if (g_optWitchStartleHud) {
		g_witchStartleT0 = now;
		g_witchStartleUntil = now + 4500u;
		wcsncpy(g_witchStartleName, name[0] ? name : UiText(UiId::Text_d455cf05, L"幸存者"), 23);
		g_witchStartleName[23] = 0;
	}
	if (g_optWorldWitchStartle && WorldNoticeSurvivorEnt(ent)) {
		int slot = -1;
		for (int i = 0; i < kTeamHudMax; ++i) {
			if (g_worldWitchStartleNotice[i].ent == ent) { slot = i; break; }
			if (slot < 0 && !g_worldWitchStartleNotice[i].until) slot = i;
		}
		if (slot < 0) slot = 0;
		g_worldWitchStartleNotice[slot].ent = ent;
		g_worldWitchStartleNotice[slot].born = now;
		g_worldWitchStartleNotice[slot].until = now + 5000u;
		g_worldWitchStartleAny = true;
	}
	Log("witch_harasser_set first=1 ent=%d", ent);
}
