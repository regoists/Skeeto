#include "clientux/listen/skeeto_listen_director.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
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
static unsigned long g_dirPhaseFontId = 0;
static int g_dirPhaseFontTall = 0;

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

// Encode the director state, not sampled audio. The attack and release
// silhouettes run in opposite directions; rest is a low, even pulse.
void DirectorTempoWave(int x, int cy, int step, int height, int tempo, int alpha) {
	constexpr int shapes[4][kDirectorWaveSamples] = {
		{ 1, 2, 4, 3, 6, 5, 8, 10, 6 },
		{ 5, 9, 7, 10, 8, 10, 7, 9, 5 },
		{ 6, 10, 8, 5, 6, 3, 4, 2, 1 },
		{ 1, 2, 3, 2, 1, 2, 3, 2, 1 }
	};
	const COLORREF ink = DirectorTempoColor(tempo);
	const int width = (step + 1) / 2;
	SurfColor(GetRValue(ink), GetGValue(ink), GetBValue(ink), alpha);
	for (int i = 0; i < kDirectorWaveSamples; ++i) {
		const int h = (std::max)(width, (height * shapes[tempo][i] + 5) / 10);
		const int top = cy - h / 2;
		SurfFill(x, top, x + width, top + h);
		x += step;
	}
}

void DirectorPhaseHudPaint(RECT& bounds) {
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
	static SurfOwnedHudFont phaseFont;
	const int want = HudFontPx(g_dirPhaseHudFont);
	if (!g_dirPhaseFontId || g_dirPhaseFontTall != want) {
		g_dirPhaseFontId = SurfAcquireOwnedHudFont(phaseFont, want, 900, kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline);
		g_dirPhaseFontTall = want;
	}
	if (!g_dirPhaseFontId) return;
	const bool hold = preview || peerSnap;
	const int state = hold ? 0 : g_dirPhaseState;
	const wchar_t* text = DirectorTempoName(state);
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
	const int textH = phaseFont.linePx;
	const int pad = HudScalePx(7, sc), step = (std::max)(2, HudScalePx(4, sc));
	const int labelX = pad * 2 + kDirectorWaveSamples * step;
	const int panelW = labelX + textW + pad;
	const int panelH = textH + pad;
	int x = 0, y = 0;
	HudFinalizePos(&g_dirPhaseHudAbs, &g_dirPhaseHudOffX, &g_dirPhaseHudOffY,
		g_dirPhaseHudAlign, sw, sh, panelW, panelH, &x, &y);
	bounds = {x, y, x + panelW, y + panelH};
	skfinish::Ribbon(x, y, panelW, panelH, alpha * 108 / 255);
	DirectorTempoWave(x + pad, y + panelH / 2, step, textH, state, alpha);
	SurfTextAt(g_dirPhaseFontId, x + labelX, y + pad / 2, RGB(249, 246, 233), text);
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
