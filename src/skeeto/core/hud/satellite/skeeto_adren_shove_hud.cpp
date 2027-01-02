#include "hud/shared/skeeto_hud_finish.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include <algorithm>
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/satellite/skeeto_shove_hud_skin.h"
#include "hud/satellite/skeeto_shove_hud_art.h"
#include "hud/satellite/skeeto_adren_shove_hud_bus_externs.h"
#include "hud/satellite/skeeto_satellite_hud_externs.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include <Windows.h>
#include <cstdio>
#include "settings/skeeto_settings_save_schedule.h"

bool g_optAdrenHud = false;
int g_adrenHudAlign = 5;
bool g_adrenHudAbs = false;
int g_adrenHudOffX = 0;
int g_adrenHudOffY = 140;
int g_adrenHudFont = 28;
int g_adrenHudScale = 100;
int g_adrenHudLayoutFont = 28;
bool g_optShoveHud = false;
int g_shoveHudAlign = 5;
bool g_shoveHudAbs = false;
int g_shoveHudOffX = 0;
int g_shoveHudOffY = 220;
int g_shoveHudFont = 18;
int g_shoveHudScale = 100;
int g_shoveHudLayoutFont = 18;

void AdrenHudResetPos() {
	g_adrenHudAlign = 5;
	g_adrenHudOffX = 0;
	g_adrenHudOffY = 140;
	g_adrenHudAbs = false;
}
void ShoveHudResetPos() {
	g_shoveHudAlign = 5;
	g_shoveHudOffX = 0;
	g_shoveHudOffY = 220;
	g_shoveHudAbs = false;
}
void ClampAdrenHud() { ClampHud6(&g_adrenHudAlign, &g_adrenHudOffX, &g_adrenHudOffY, &g_adrenHudFont, g_adrenHudAbs); }
void ClampShoveHud() { ClampHud6(&g_shoveHudAlign, &g_shoveHudOffX, &g_shoveHudOffY, &g_shoveHudFont, g_shoveHudAbs); }
void AdrenHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_adrenHudAbs, &g_adrenHudOffX, &g_adrenHudOffY, g_adrenHudAlign, dx, dy);
}
void ShoveHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_shoveHudAbs, &g_shoveHudOffX, &g_shoveHudOffY, g_shoveHudAlign, dx, dy);
}

static unsigned long g_adrenHudFontId = 0;
static int g_adrenHudFontTall = 0;
static unsigned long g_adrenHudFontSmId = 0;
static int g_adrenHudFontSmTall = 0;
static unsigned long g_shoveHudFontId = 0;
static int g_shoveHudFontTall = 0;

static float AdrenDurationCvar() {
	void* var = CvarFind("adrenaline_duration");
	if (!var) return 15.f;
	void* parent = CvarParent(var);
	if (!parent || !PtrCommitted(parent)) return 15.f;
	uint8_t* p = (uint8_t*)parent;
	if (!PtrCommitted(p + 0x2C)) return 15.f;
	const float f = *(float*)(p + 0x2C);
	if (f >= 1.f && f <= 120.f) return f;
	return 15.f;
}

void AdrenHudInvalidateFont() {
	g_adrenHudFontId = 0;
	g_adrenHudFontTall = 0;
	g_adrenHudFontSmId = 0;
	g_adrenHudFontSmTall = 0;
}

static void AdrenHudEnsureFonts() {
	ClampAdrenHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	int sm = g_adrenHudFont * 11 / 20;
	if (sm < 14) sm = 14;
	const int mainWant = HudFontPx(g_adrenHudFont), smWant = HudFontPx(sm);
	if (!g_adrenHudFontId || g_adrenHudFontTall != mainWant) {
		static SurfOwnedHudFont adrenMainFont;
		unsigned long f = SurfAcquireOwnedHudFont(adrenMainFont, mainWant, 800, flags);
		if (f) { g_adrenHudFontId = f; g_adrenHudFontTall = mainWant; }
	}
	if (!g_adrenHudFontSmId || g_adrenHudFontSmTall != smWant) {
		static SurfOwnedHudFont adrenSmallFont;
		unsigned long f = SurfAcquireOwnedHudFont(adrenSmallFont, smWant, 650, flags);
		if (f) { g_adrenHudFontSmId = f; g_adrenHudFontSmTall = smWant; }
	}
}

// Local estimate — stock L4D2 does not replicate an adrenaline CountdownTimer.
static bool g_adrenWas = false;
static bool g_adrenRefresh = false; // set on local adrenaline_used (re-inject while active)
static float g_adrenEndLocal = 0.f;
static float g_adrenDurLocal = 15.f;

// Event thread / HandleEvent only. Paint consumes via AdrenHudSample.
void AdrenHudOnLocalUsed() {
	g_adrenRefresh = true;
}

// Local player only — no entity-table scan.
// Stock L4D2 only replicates m_bAdrenalineActive (no CountdownTimer recvprop).
// Duration is always local: adrenaline_duration cvar + adrenaline_used refresh.
static bool AdrenHudSample(float* remainOut, float* durOut) {
	if (!remainOut || !durOut) return false;
	*remainOut = 0.f;
	*durOut = AdrenDurationCvar();
	if (!g_entlist || g_offAdrenalineActive < 0 || g_offAdrenalineActive > 0x4000)
		return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	const uint8_t* base = (const uint8_t*)me;
	if (!PtrCommitted((void*)(base + g_offAdrenalineActive))) return false;
	const bool active = (*(const unsigned char*)(base + g_offAdrenalineActive) != 0);
	const float now = EngClientCurTime();

	if (active) {
		float rem = 0.f;
		float dur = AdrenDurationCvar();
		if (!g_adrenWas || g_adrenRefresh) {
			// Fresh inject, or re-inject while still active (bool stays true).
			g_adrenDurLocal = dur;
			g_adrenEndLocal = now + dur;
			g_adrenRefresh = false;
			rem = dur;
		} else {
			rem = g_adrenEndLocal - now;
			dur = g_adrenDurLocal;
		}
		g_adrenWas = true;
		if (rem < 0.f) rem = 0.f;
		if (dur < 0.5f) dur = AdrenDurationCvar();
		*remainOut = rem;
		*durOut = dur;
		return rem > 0.02f;
	}
	g_adrenWas = false;
	g_adrenRefresh = false;
	g_adrenEndLocal = 0.f;
	return false;
}

void AdrenHudPaint() {
	const bool preview = HudMenuPage(27);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optAdrenHud, 27)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	AdrenHudEnsureFonts();
	if (!g_adrenHudFontId) return;

	float remain = 0.f, dur = 15.f;
	bool on = AdrenHudSample(&remain, &dur);
	if ((preview || HudLayoutPeer(g_optAdrenHud, 27)) && !on) {
		on = true;
		remain = 9.4f;
		dur = 15.f;
	}
	if (!on) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_adrenHudScale;

	float frac = (dur > 0.01f) ? (remain / dur) : 0.f;
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	const bool urgent = remain < 4.f;
	const DWORD tick = SkeetoAnimationMs();
	const float pulse = 0.55f + 0.45f * (0.5f + 0.5f * float(sin(double(tick) * 0.011)));

	const int padX = HudScalePx(10, sc);
	const int padY = HudScalePx(8, sc);
	const int ampW = 18;
	const int ampH = 52;
	const int h1 = std::max(g_adrenHudFontTall, HudScalePx(g_adrenHudLayoutFont, sc)) + 2;
	const int h2 = std::max(g_adrenHudFontSmTall, HudScalePx(HudSmLayoutBase(g_adrenHudLayoutFont), sc)) + 2;
	const int ecgH = 14;
	const int gap = 12;
	wchar_t timeBuf[24]{};
	if (remain >= 10.f)
		swprintf_s(timeBuf, 24, L"%.0f", remain);
	else
		swprintf_s(timeBuf, 24, L"%.1f", remain);
	const wchar_t* label = UiText(UiId::Text_d8df1ca7, L"肾上腺素");
	const wchar_t* unit = UiText(UiId::Text_73d18cc8, L"秒");
	const int digitH = g_adrenHudFontTall;
	const int digitW = skfinish::DigitsWidth(digitH, timeBuf);
	const int timeW = std::max(digitW, SurfTextWFont(g_adrenHudFontId, timeBuf));
	const int labW = g_adrenHudFontSmId ? SurfTextWFont(g_adrenHudFontSmId, label) : 0;
	const int unitW = g_adrenHudFontSmId ? SurfTextWFont(g_adrenHudFontSmId, unit) + 4 : 0;
	const int rightW = std::max(labW, timeW + unitW) + 8;
	const int panelW = padX * 2 + ampW + gap + rightW;
	const int panelH = padY * 2 + (ampH > (h2 + 4 + h1 + 4 + ecgH) ? ampH : (h2 + 4 + h1 + 4 + ecgH));

	int x = 0, y = 0;
	HudFinalizePos(&g_adrenHudAbs, &g_adrenHudOffX, &g_adrenHudOffY, g_adrenHudAlign, sw, sh, panelW, panelH, &x, &y);

	const int ar = urgent ? 255 : 255;
	const int ag = urgent ? (int)(72 + 40 * pulse) : 196;
	const int ab = urgent ? (int)(140 + 40 * pulse) : 64;
	const int aGlow = (int)(70 + 50 * pulse);

	// Soft dark plate — not HudGlassPanel / left-stripe family.
	SurfColor(6, 10, 16, 150);
	SurfFill(x, y, x + panelW, y + panelH);
	SurfColor(ar, ag, ab, aGlow);
	SurfOutline(x, y, x + panelW, y + panelH);
	SurfColor(ar, ag, ab, 28);
	SurfFill(x + 1, y + 1, x + panelW - 1, y + 3);

	// Ampoule body (vertical serum).
	const int ax0 = x + padX;
	const int ay0 = y + (panelH - ampH) / 2;
	const int ax1 = ax0 + ampW;
	const int ay1 = ay0 + ampH;
	SurfColor(255, 255, 255, 28);
	SurfFill(ax0 + 2, ay0, ax1 - 2, ay0 + 4); // cap
	SurfColor(ar, ag, ab, 200);
	SurfOutline(ax0, ay0 + 4, ax1, ay1);
	SurfColor(12, 18, 26, 210);
	SurfFill(ax0 + 2, ay0 + 6, ax1 - 2, ay1 - 2);
	const int liquidH = (int)((ampH - 12) * frac + 0.5f);
	if (liquidH > 0) {
		const int ly1 = ay1 - 2;
		const int ly0 = ly1 - liquidH;
		SurfColor(urgent ? 255 : 64, urgent ? 90 : 220, urgent ? 160 : 255, 210);
		SurfFill(ax0 + 3, ly0, ax1 - 3, ly1);
		SurfColor(255, 255, 255, 70);
		SurfFill(ax0 + 4, ly0, ax0 + 7, ly1); // highlight
	}
	// Needle tip
	SurfColor(ar, ag, ab, 220);
	SurfLine(ax0 + ampW / 2, ay1, ax0 + ampW / 2, ay1 + 4);

	const int tx = ax1 + gap;
	int ty = y + padY;
	if (g_adrenHudFontSmId)
		SurfTextAt(g_adrenHudFontSmId, tx, ty, RGB(ar, ag, ab), label);
	ty += h2 + 2;
	const COLORREF ink = RGB(255, 244, 220);
	const int digitY = ty + (h1 - digitH) / 2;
	if (!skfinish::Digits(tx, digitY, digitH, ink, timeBuf))
		SurfTextAt(g_adrenHudFontId, tx, digitY, ink, timeBuf);
	if (g_adrenHudFontSmId)
		SurfTextAt(g_adrenHudFontSmId, tx + timeW + 4, ty + (h1 - h2) / 2, RGB(200, 210, 220), unit);
	ty += h1 + 2;

	// ECG trace — short polyline under the clock.
	const int ecgW = rightW;
	const int ey = ty + ecgH / 2;
	const int ex0 = tx;
	// Keep the peak on the sample grid so the trace never drops out.
	const int phase = int(tick / 84 % 12) * 3;
	SurfColor(ar, ag, ab, 90);
	SurfFill(ex0, ey, ex0 + ecgW, ey + 1);
	SurfColor(ar, ag, ab, 230);
	int px = ex0;
	int py = ey;
	for (int i = 0; i < ecgW; i += 3) {
		const int t = (i + phase + 1) % 36;
		int ny = ey;
		if (t == 10) ny = ey - 7;
		else if (t == 13) ny = ey + 5;
		else if (t == 16) ny = ey - 2;
		const int nx = ex0 + i;
		SurfLine(px, py, nx, ny);
		px = nx;
		py = ny;
	}

	if (preview) {
		SurfColor(ar, ag, ab, 160);
		SurfOutline(x - 1, y - 1, x + panelW + 1, y + panelH + 1);
	}
}

// Shove fatigue ConVars split into coop vs versus families. Known modes win over
// any sticky helper flag; realism uses the vs pair (community-verified).
static bool ShoveUseVsPenaltyCvars() {
	const char* mode = ReadMpGamemode();
	if (mode && mode[0]) {
		if (!_stricmp(mode, "coop") || !_stricmp(mode, "survival")
			|| !_stricmp(mode, "holdout"))
			return false;
		if (!_stricmp(mode, "versus") || !_stricmp(mode, "scavenge")
			|| !_stricmp(mode, "realism"))
			return true;
	}
	// Mutations / unknown mode: engine flag when readable.
	return ConVarReadIntBounded(CvarFind("playercontrolledzombies"), 0, 1) == 1;
}

static int ShoveMaxPenaltyCvar() {
	static int s_cached = 8;
	static DWORD s_at = 0;
	static bool s_vs = false;
	const DWORD now = GetTickCount();
	const bool vs = ShoveUseVsPenaltyCvars();
	if (s_at && (now - s_at) < 500u && s_vs == vs) return s_cached;
	const char* primary = vs ? "z_gun_swing_vs_max_penalty" : "z_gun_swing_coop_max_penalty";
	const int def = vs ? 6 : 8;
	// Diamond row stays bounded; servers may raise the ConVar far above paint budget.
	// Do not fall across coop/vs families — a failed coop read must not become vs 6.
	const int n = CvarGetIntRange(primary, 2, 16, def);
	s_cached = n;
	s_vs = vs;
	s_at = now;
	return s_cached;
}

static float ShoveIntervalCvar() {
	void* var = CvarFind("z_gun_swing_interval");
	int n = 0;
	float f = 0.7f;
	if (var && CvarReadPair(var, &n, &f) && f == f && f > 0.15f && f < 4.f)
		return f;
	return 0.7f;
}

void ShoveHudInvalidateFont() {
	g_shoveHudFontId = 0;
	g_shoveHudFontTall = 0;
	shove_art::Invalidate();
}
static void ShoveHudEnsureFonts() {
	ClampShoveHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_shoveHudFont);
	if (!g_shoveHudFontId || g_shoveHudFontTall != want) {
		static SurfOwnedHudFont shoveFont;
		unsigned long f = SurfAcquireOwnedHudFont(shoveFont, want, 700, flags);
		if (f) { g_shoveHudFontId = f; g_shoveHudFontTall = want; }
	}
}

// Local player only.
// m_iShovePenalty often stays sticky on the client until the next shove, even
// though the game already lets you shove again after idle / fatigue CD ends.
// Mirror that with a light local decay while next-shove CD is clear; once we
// decay, ignore sticky high raw until the next shove pulse.
static bool ShoveHudSample(int* penOut, int* maxOut, float* cdOut) {
	if (!penOut || !maxOut || !cdOut) return false;
	*penOut = 0;
	*maxOut = ShoveMaxPenaltyCvar();
	*cdOut = 0.f;
	if (!g_entlist || g_offShovePenalty < 0 || g_offShovePenalty > 0x4000) return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	const uint8_t* base = (const uint8_t*)me;
	if (!PtrCommitted((void*)(base + g_offShovePenalty))) return false;

	int raw = *(const int*)(base + g_offShovePenalty);
	if (raw < 0 || raw > 16)
		raw = (int)(*(const unsigned char*)(base + g_offShovePenalty));
	if (raw < 0) raw = 0;
	if (raw > *maxOut) raw = *maxOut;

	float nextTs = 0.f;
	const float now = EngClientCurTime();
	if (g_offNextShoveTime >= 0 && g_offNextShoveTime <= 0x4000
		&& PtrCommitted((void*)(base + g_offNextShoveTime))) {
		nextTs = *(const float*)(base + g_offNextShoveTime);
		if (nextTs > now && nextTs - now < 8.f)
			*cdOut = nextTs - now;
	}

	static int s_disp = 0;
	static float s_lastNext = 0.f;
	static float s_idle = 0.f;
	static float s_lastNow = 0.f;
	static int s_lastLocal = 0;
	static bool s_ignoreSticky = false;
	if (local != s_lastLocal) {
		s_lastLocal = local;
		s_disp = raw;
		s_lastNext = nextTs;
		s_idle = 0.f;
		s_lastNow = now;
		s_ignoreSticky = false;
	}

	const bool shovePulse = (nextTs > s_lastNext + 0.05f);
	s_lastNext = nextTs;
	if (shovePulse) {
		s_disp = raw;
		s_ignoreSticky = false;
		s_idle = 0.f;
	} else if (!s_ignoreSticky) {
		if (raw != s_disp) s_disp = raw;
	} else if (raw < s_disp) {
		s_disp = raw;
		if (raw <= 0) s_ignoreSticky = false;
	}

	const float dt = (s_lastNow > 0.f && now >= s_lastNow) ? (now - s_lastNow) : 0.f;
	s_lastNow = now;
	if (dt > 0.f && dt < 0.5f) {
		if (*cdOut > 0.02f) {
			s_idle = 0.f;
		} else if (s_disp > 0) {
			if (s_disp >= *maxOut) {
				// Fatigue lockout finished — clear HUD without waiting for another shove.
				s_disp = 0;
				s_ignoreSticky = true;
				s_idle = 0.f;
			} else {
				s_idle += dt;
				const float step = ShoveIntervalCvar();
				while (s_idle >= step && s_disp > 0) {
					s_idle -= step;
					--s_disp;
					s_ignoreSticky = true;
				}
			}
		}
	}

	*penOut = s_disp;
	return s_disp > 0 || *cdOut > 0.02f;
}

void ShoveHudPaint() {
	const bool preview = HudMenuPage(28);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optShoveHud, 28)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;

	int pen = 0, maxP = 6;
	float cd = 0.f;
	bool on = ShoveHudSample(&pen, &maxP, &cd);
	if ((preview || HudLayoutPeer(g_optShoveHud, 28)) && !on) {
		on = true;
		pen = 3;
		maxP = 6;
		cd = 0.55f;
	}
	if (!on) return;
	ShoveHudEnsureFonts();
	const int skin = shove_hud::Resolve(g_shoveHudTexture);
	if (maxP < 2) maxP = 6;
	if (pen > maxP) pen = maxP;
	const int left = maxP - pen; // shoves until full fatigue

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_shoveHudScale;
	const int padX = HudScalePx(10, sc), padY = HudScalePx(8, sc);
	const bool fat = (pen >= maxP);
	const float cooldownFraction = cd > .02f ? (cd / 1.2f > 1.f ? 1.f : cd / 1.2f) : 0.f;
	const bool compact = maxP > 8;

	if (skin) {
		if (!g_shoveHudFontId) return;
		const int slot = HudScalePx(14, sc);
		const int gap = HudScalePx(4, sc);
		const int rowW = maxP * slot + (maxP - 1) * gap;
		const int h1 = HudScalePx(g_shoveHudLayoutFont, sc) + 2;
		wchar_t title[40]{};
		if (fat)
			wcsncpy(title, UiText(UiId::Text_90346e5e, L"推击疲劳"), 39);
		else
			swprintf_s(title, 40, UiText(UiId::Text_b0719d80, L"剩余推击：%d"), left);
		const int labelInset = HudScalePx(16, sc);
		const int captionW = SurfTextWFont(g_shoveHudFontId, title);
		const int textW = captionW + 2 * labelInset;
		const int trackPanelW = padX * 2 + (rowW > 120 ? rowW : 120);
		const int panelW = textW > trackPanelW ? textW : trackPanelW;
		const int panelH = padY * 2 + h1 + 6 + slot + 10 + 6;
		int x = 0, y = 0;
		HudFinalizePos(&g_shoveHudAbs, &g_shoveHudOffX, &g_shoveHudOffY, g_shoveHudAlign, sw, sh, panelW, panelH, &x, &y);
		const int sx0 = x + (panelW - rowW) / 2;
		const int sy0 = y + padY + h1 + 6;
		if (shove_hud::Draw(skin, x, y, panelW, panelH, HudScalePx(27, sc),
			sx0, sy0, slot, gap, maxP, pen, cooldownFraction)) {
			SurfTextAt(g_shoveHudFontId, x + labelInset, y + padY,
				fat ? RGB(255, 159, 149) : RGB(224, 240, 255), title);
			return;
		}
	}

	// Custom shove meter stays on the original HUD anchor.
	// Remaining count, fatigue pips, cooldown rail.
	const int digitH = HudScalePx(g_shoveHudFont, sc);
	const int pipW = HudScalePx(compact ? 7 : 9, sc);
	const int pipH = HudScalePx(compact ? 12 : 16, sc);
	const int pipGap = HudScalePx(3, sc);
	const int railH = HudScalePx(5, sc);
	const int railGap = HudScalePx(5, sc);
	const int colGap = HudScalePx(10, sc);
	const shove_art::Atlas* art = shove_art::Acquire(digitH, pipW, pipH, railH);
	const int shown = fat ? 0 : left;
	const int digits = shown >= 10 ? 2 : 1;
	wchar_t count[8]{};
	swprintf_s(count, 8, L"%d", shown);
	int useDigitH = digitH, usePipW = pipW, usePipH = pipH, useRailH = railH;
	if (art) {
		useDigitH = art->digitH;
		usePipW = art->pipW;
		usePipH = art->pipH;
		useRailH = art->railH;
	}
	const int countW = art ? digits * art->digitAdvance - (art->digitAdvance - art->digitW)
		: (g_shoveHudFontId ? SurfTextWFont(g_shoveHudFontId, count) : useDigitH);
	const int rowW = maxP * usePipW + (maxP - 1) * pipGap;
	const int meterH = usePipH + railGap + useRailH;
	const int panelW = padX * 2 + countW + colGap + rowW;
	const int panelH = padY * 2 + ((useDigitH > meterH) ? useDigitH : meterH);
	int x = 0, y = 0;
	HudFinalizePos(&g_shoveHudAbs, &g_shoveHudOffX, &g_shoveHudOffY, g_shoveHudAlign, sw, sh, panelW, panelH, &x, &y);

	const COLORREF paper = fat ? RGB(255, 168, 132) : RGB(236, 242, 238);
	const COLORREF mint = fat ? RGB(255, 132, 96) : RGB(126, 198, 214);
	const COLORREF mute = RGB(148, 162, 166);
	const COLORREF ink = RGB(8, 12, 16);

	if (art) {
		auto blit = [&](shove_art::Region r, int dx, int dy, int dw, int dh, COLORREF c, int alpha) {
			if (dw <= 0 || dh <= 0 || alpha <= 0 || r.w <= 0 || r.h <= 0) return true;
			const float u0 = (r.x - .5f) / (art->width - 1), u1 = (r.x + r.w - .5f) / (art->width - 1);
			const float v0 = (r.y - .5f) / (art->height - 1), v1 = (r.y + r.h - .5f) / (art->height - 1);
			SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), alpha);
			return SurfDrawTexturedUv(dx, dy, dx + dw, dy + dh, art->id, u0, v0, u1, v1);
		};
		auto stamp = [&](shove_art::Mark key, int dx, int dy, COLORREF c, int alpha = 255) {
			const auto r = art->marks[key];
			return blit(r, dx, dy, r.w, r.h, c, alpha);
		};
		auto nine = [&](shove_art::Mark key, int dx, int dy, int dw, int dh, COLORREF c, int alpha) {
			const auto r = art->marks[key];
			const int cnr = art->corner;
			if (dw < 2 * cnr || dh < 2 * cnr) return blit(r, dx, dy, dw, dh, c, alpha);
			const shove_art::Region tl{r.x, r.y, cnr, cnr};
			const shove_art::Region tr{r.x + r.w - cnr, r.y, cnr, cnr};
			const shove_art::Region bl{r.x, r.y + r.h - cnr, cnr, cnr};
			const shove_art::Region br{r.x + r.w - cnr, r.y + r.h - cnr, cnr, cnr};
			const shove_art::Region top{r.x + cnr, r.y, r.w - 2 * cnr, cnr};
			const shove_art::Region bot{r.x + cnr, r.y + r.h - cnr, r.w - 2 * cnr, cnr};
			const shove_art::Region leftR{r.x, r.y + cnr, cnr, r.h - 2 * cnr};
			const shove_art::Region rightR{r.x + r.w - cnr, r.y + cnr, cnr, r.h - 2 * cnr};
			const shove_art::Region mid{r.x + cnr, r.y + cnr, r.w - 2 * cnr, r.h - 2 * cnr};
			return blit(tl, dx, dy, cnr, cnr, c, alpha)
				&& blit(tr, dx + dw - cnr, dy, cnr, cnr, c, alpha)
				&& blit(bl, dx, dy + dh - cnr, cnr, cnr, c, alpha)
				&& blit(br, dx + dw - cnr, dy + dh - cnr, cnr, cnr, c, alpha)
				&& blit(top, dx + cnr, dy, dw - 2 * cnr, cnr, c, alpha)
				&& blit(bot, dx + cnr, dy + dh - cnr, dw - 2 * cnr, cnr, c, alpha)
				&& blit(leftR, dx, dy + cnr, cnr, dh - 2 * cnr, c, alpha)
				&& blit(rightR, dx + dw - cnr, dy + cnr, cnr, dh - 2 * cnr, c, alpha)
				&& blit(mid, dx + cnr, dy + cnr, dw - 2 * cnr, dh - 2 * cnr, c, alpha);
		};
		auto rail = [&](shove_art::Mark key, int dx, int dy, int dw, float part, COLORREF c, int alpha) {
			const auto r = art->marks[key];
			const int cap = r.h;
			if (part <= 0.f || dw <= 0) return true;
			if (part > 1.f) part = 1.f;
			const int fillW = int(dw * part + .5f);
			if (fillW <= 0) return true;
			if (fillW <= cap || r.w <= 2 * cap)
				return blit({r.x, r.y, (std::max)(1, int(r.w * part + .5f)), r.h}, dx, dy, fillW, r.h, c, alpha);
			const shove_art::Region head{r.x, r.y, cap, r.h};
			const shove_art::Region body{r.x + cap, r.y, r.w - 2 * cap, r.h};
			const shove_art::Region tail{r.x + r.w - cap, r.y, cap, r.h};
			if (fillW < dw) {
				const int bodyW = fillW - cap;
				return blit(head, dx, dy, cap, r.h, c, alpha)
					&& (bodyW <= 0 || blit(body, dx + cap, dy, bodyW, r.h, c, alpha));
			}
			return blit(head, dx, dy, cap, r.h, c, alpha)
				&& blit(body, dx + cap, dy, dw - 2 * cap, r.h, c, alpha)
				&& blit(tail, dx + dw - cap, dy, cap, r.h, c, alpha);
		};

		const auto faults = g_surfTextureDrawFaults;
		bool ok = nine(shove_art::Plate, x, y, panelW, panelH, ink, 100);
		ok = ok && nine(shove_art::Edge, x, y, panelW, panelH, mint, 210);
		const int numY = y + (panelH - art->digitH) / 2;
		int numX = x + padX;
		if (shown >= 10) {
			ok = ok && blit(art->digits[shown / 10], numX, numY, art->digitW, art->digitH, paper, 255);
			numX += art->digitAdvance;
		}
		ok = ok && blit(art->digits[shown % 10], numX, numY, art->digitW, art->digitH, paper, 255);
		const int railX = x + padX + countW + colGap;
		const int pipY = y + (panelH - meterH) / 2;
		for (int i = 0; i < maxP && ok; ++i) {
			const int sx = railX + i * (usePipW + pipGap);
			if (i < pen) ok = stamp(shove_art::PipSpent, sx, pipY, fat ? mint : mute, fat ? 230 : 170);
			else ok = stamp(shove_art::Pip, sx, pipY, mint, 240);
		}
		const int coolY = pipY + usePipH + railGap;
		ok = ok && rail(shove_art::Rail, railX, coolY, rowW, 1.f, mute, 160);
		if (cooldownFraction > 0.f)
			ok = ok && rail(shove_art::RailFill, railX, coolY, rowW, cooldownFraction, mint, 230);
		if (ok) {
			if (preview) {
				SurfColor(80, 230, 255, 150);
				SurfOutline(x, y, x + panelW, y + panelH);
			}
			return;
		}
		// A temporary draw miss does not invalidate the uploaded pixels.
		if (g_surfTextureDrawFaults != faults) shove_art::RetireFaulted();
	}

	if (!g_shoveHudFontId) return;
	skfinish::Plate(x, y, panelW, panelH, mint, 100);
	const int numY = y + (panelH - g_shoveHudFontTall) / 2;
	SurfTextAt(g_shoveHudFontId, x + padX, numY, paper, count);
	const int railX = x + padX + countW + colGap;
	const int pipY = y + (panelH - meterH) / 2;
	for (int i = 0; i < maxP; ++i) {
		const int sx = railX + i * (usePipW + pipGap);
		if (i < pen) SurfColor(fat ? 255 : 148, fat ? 132 : 162, fat ? 96 : 166, 180);
		else SurfColor(GetRValue(mint), GetGValue(mint), GetBValue(mint), 220);
		SurfFill(sx, pipY, sx + usePipW, pipY + usePipH);
	}
	const int coolY = pipY + usePipH + railGap;
	skfinish::Meter(railX, coolY, rowW, useRailH, cooldownFraction, mint);
	if (preview) {
		SurfColor(80, 230, 255, 150);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}
