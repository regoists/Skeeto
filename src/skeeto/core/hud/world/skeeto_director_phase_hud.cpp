#include "clientux/listen/skeeto_listen_director.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "hud/world/skeeto_director_phase_hud_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <algorithm>
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdint>

bool g_optDirectorPhaseHud = false;
int g_dirPhaseHudAlign = 4;
bool g_dirPhaseHudAbs = false;
int g_dirPhaseHudOffX = 0;
int g_dirPhaseHudOffY = 122;
int g_dirPhaseHudFont = 24;
int g_dirPhaseHudScale = 100;
int g_dirPhaseHudMode = 1;           // 1 = flash 5s on change, 2 = always on
unsigned long g_dirPhaseFontId = 0;
int g_dirPhaseFontTall = 0;

void DirectorPhaseHudResetPos() {
	g_dirPhaseHudAlign = 4;
	g_dirPhaseHudOffX = 0;
	g_dirPhaseHudOffY = 122;
	g_dirPhaseHudAbs = false;
}

static void** g_dirTempoSlot = nullptr;
static bool g_dirTempoTried = false;
static int g_dirPhaseState = -1;
static DWORD g_dirPhaseSampleAt = 0;
static DWORD g_dirPhaseFlashBorn = 0;
static DWORD g_dirPhaseFlashUntil = 0;
static constexpr DWORD kDirPhaseFlashMs = 5000u;
static constexpr DWORD kDirPhaseFadeInMs = 100u;
static constexpr DWORD kDirPhaseFadeOutMs = 450u;

void DirectorPhaseHudReset() {
	g_dirPhaseState = -1;
	g_dirPhaseSampleAt = 0;
	g_dirPhaseFlashBorn = 0;
	g_dirPhaseFlashUntil = 0;
}

bool DirectorPhaseHudFlashActive() {
	return g_dirPhaseFlashUntil && SkeetoAnimationMs() < g_dirPhaseFlashUntil;
}

void ClampDirectorPhaseHud() {
	ClampHud6(&g_dirPhaseHudAlign, &g_dirPhaseHudOffX, &g_dirPhaseHudOffY, &g_dirPhaseHudFont, g_dirPhaseHudAbs);
	g_dirPhaseHudScale = HudClampScale(g_dirPhaseHudScale);
	if (g_dirPhaseHudMode < 1) g_dirPhaseHudMode = 1;
	if (g_dirPhaseHudMode > 2) g_dirPhaseHudMode = 2;
}

void DirectorPhaseHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_dirPhaseHudAbs, &g_dirPhaseHudOffX, &g_dirPhaseHudOffY, g_dirPhaseHudAlign, dx, dy);
}

void DirectorPhaseHudSample() {
	if (!g_optDirectorPhaseHud || !g_engine || !EngInGame() || EngDrawingLoading()) return;
	const DWORD now = SkeetoAnimationMs();
	// Director tempo is a coarse state machine. Sampling it at 20 Hz keeps the
	// transition HUD immediate while avoiding repeated pointer-chain reads at
	// the monitor refresh rate.
	if (g_dirPhaseSampleAt && now - g_dirPhaseSampleAt < 50u) return;
	g_dirPhaseSampleAt = now;
	int next = 0;
	if (!DirectorTempoRead(&next)) {
		if (g_dirPhaseState >= 0)
			DirectorPhaseHudReset();
		return;
	}
	if (next == g_dirPhaseState) return;
	const bool baseline = g_dirPhaseState < 0;
	g_dirPhaseState = next;
	if (baseline) return;
	g_dirPhaseFlashBorn = now;
	g_dirPhaseFlashUntil = now + kDirPhaseFlashMs;
}

void DirectorPhaseHudPaint() {
	const bool preview = HudMenuPage(kMenuPageDirectorPhaseHud);
	if (!HudWantsDraw(g_optDirectorPhaseHud, kMenuPageDirectorPhaseHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	DirectorPhaseHudSample();
	const DWORD now = SkeetoAnimationMs();
	const bool always = g_dirPhaseHudMode == 2;
	const bool flashing = g_dirPhaseFlashUntil && now < g_dirPhaseFlashUntil;
	const bool peerSnap = HudLayoutPeer(g_optDirectorPhaseHud, kMenuPageDirectorPhaseHud)
		&& !always && (!flashing || g_dirPhaseState < 0);
	if (!preview && !always && !flashing && !peerSnap) return;
	if (!preview && !peerSnap && g_dirPhaseState < 0) return;
	// Flash mode spends almost all of its time inactive; only touch Surface and
	// font caches after deciding that this Paint will actually draw.
	if (!MenuEnsureSurf()) return;
	ClampDirectorPhaseHud();
	const int want = HudFontPx(g_dirPhaseHudFont);
	if (!g_dirPhaseFontId || g_dirPhaseFontTall != want) {
		static SurfOwnedHudFont phaseFont;
		g_dirPhaseFontId = SurfAcquireOwnedHudFont(phaseFont, want, 900, kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline);
		g_dirPhaseFontTall = want;
	}
	if (!g_dirPhaseFontId) return;
	const bool hold = preview || peerSnap;
	const int state = hold ? 0 : g_dirPhaseState;
	const wchar_t* text = DirectorTempoName(state);
	const COLORREF accent = DirectorTempoColor(state);
	int alpha = 255;
	if (!hold && !always) {
		const DWORD elapsed = now - g_dirPhaseFlashBorn;
		if (elapsed < kDirPhaseFadeInMs)
			alpha = (int)(elapsed * 255u / kDirPhaseFadeInMs);
		else if (elapsed + kDirPhaseFadeOutMs > kDirPhaseFlashMs)
			alpha = (int)((kDirPhaseFlashMs - elapsed) * 255u / kDirPhaseFadeOutMs);
		if (alpha < 12) return;
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = g_dirPhaseHudScale;
	const int textW = SurfTextWFont(g_dirPhaseFontId, text);
	const int textH = g_dirPhaseFontTall + 2;
	const int padX = HudScalePx(12, sc), padY = HudScalePx(7, sc);
	const int step = HudScalePx(5, sc), column = HudScalePx(3, sc);
	const int panelW = textW + padX * 3 + 5 * step;
	const int panelH = textH + padY * 2;
	int x = 0, y = 0;
	HudFinalizePos(&g_dirPhaseHudAbs, &g_dirPhaseHudOffX, &g_dirPhaseHudOffY,
		g_dirPhaseHudAlign, sw, sh, panelW, panelH, &x, &y);
	skfinish::Plate(x, y, panelW, panelH, accent, alpha * 102 / 255);
	// A distinct silhouette shows build-up, peak, fade and rest without relying on color.
	constexpr int envelope[4][5] = { {2, 4, 6, 8, 10}, {8, 10, 9, 10, 8}, {10, 8, 6, 4, 2}, {2, 3, 2, 3, 2} };
	const int bottom = y + padY + textH;
	SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), alpha);
	for (int i = 0; i < 5; ++i) {
		const int left = x + padX + i * step;
		SurfFill(left, bottom - (envelope[state][i] * textH + 5) / 10, left + column, bottom);
	}
	SurfTextAt(g_dirPhaseFontId, x + panelW - padX - textW, y + padY, RGB(244, 242, 234), text);
}

bool DirectorTempoRead(int* outTempo) {
	if (!outTempo) return false;
	if (!g_dirTempoTried) {
		g_dirTempoTried = true;
		const uintptr_t hit = FindPat("client.dll",
			"A1 ?? ?? ?? ?? 89 7D F8 C7 45 F4 ?? ?? ?? ?? 85 C0 74 34 8B 80 EC 10 00 00 83 F8 03");
		if (hit && PtrCommitted((void*)hit) && PtrCommitted((void*)(hit + 4))) {
			const uintptr_t slotVa = *(uint32_t*)(hit + 1);
			if (slotVa && PtrCommitted((void*)slotVa))
				g_dirTempoSlot = (void**)slotVa;
		}
		if (g_dirTempoSlot)
			Log("director tempo: slot=%p", (void*)g_dirTempoSlot);
		else
			Log("director tempo: client pattern missing; phase labels disabled");
	}
	if (!g_dirTempoSlot || !PtrCommitted(g_dirTempoSlot)) return false;
	void* dir = *g_dirTempoSlot;
	if (!dir || !IfaceAlive(dir)) return false;
	int* p = (int*)((uint8_t*)dir + 0x10EC);
	if (!PtrCommitted(p)) return false;
	const int tempo = *p;
	if (tempo < 0 || tempo > 3) return false;
	*outTempo = tempo;
	return true;
}

void DirectorPhaseHudInvalidateFont() {
	g_dirPhaseFontId = 0;
	g_dirPhaseFontTall = 0;
}

void DirectorPhaseSettingsResetDefaults() {
	g_optDirectorPhaseHud = false;
	g_dirPhaseHudMode = 1;
	DirectorPhaseHudResetPos();
	DirectorPhaseHudReset();
}

static const SkeetoSettingsField kDirectorPhaseHudFields[] = {
	SkeetoField("director_phase_hud", g_optDirectorPhaseHud),
	SkeetoField("director_phase_hud_abs", g_dirPhaseHudAbs),
	SkeetoField("director_phase_hud_align", g_dirPhaseHudAlign),
	SkeetoField("director_phase_hud_offset_x", g_dirPhaseHudOffX),
	SkeetoField("director_phase_hud_offset_y", g_dirPhaseHudOffY),
	SkeetoField("director_phase_hud_font", g_dirPhaseHudFont),
	SkeetoField("director_phase_hud_scale", g_dirPhaseHudScale),
	SkeetoField("director_phase_hud_mode", g_dirPhaseHudMode).Normalize([](int v) -> int { return (v == 2) ? 2 : 1; }),
};

struct DirectorPhaseHudSettingsReg {
	DirectorPhaseHudSettingsReg() {
		SkeetoSettingsRegisterFields("director_phase_hud", kDirectorPhaseHudFields, nullptr, &DirectorPhaseSettingsResetDefaults);
	}
};
static DirectorPhaseHudSettingsReg g_directorPhaseHudSettingsReg;
