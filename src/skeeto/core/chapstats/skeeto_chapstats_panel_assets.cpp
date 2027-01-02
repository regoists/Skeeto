#include "chapstats/skeeto_chapstats_panel_assets.h"

#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "shared/skeeto_runtime.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "chapstats/skeeto_chapstats_layout.h"
#include "panels/skeeto_panel_type.h"
#include "settings/skeeto_chapstats_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "tab/skeeto_tab_avatar.h"

#include <algorithm>

static DWORD g_csWarmSnapAt = 0;
static int g_csWarmLayout = -1, g_csWarmScale = -1, g_csWarmRows = -1;
static int g_csWarmRes = -1, g_csWarmRawPct = -1, g_csWarmEpoch = -1;
static PanelTheme g_csWarmTheme = PanelTheme::Count;
static ChapStatsPanelFonts g_csFonts{};
static int g_csFontEpoch = -1;
void ChapStatsResetPanelWarmup() {
	g_csWarmSnapAt = 0;
	g_csWarmLayout = g_csWarmScale = g_csWarmRows = -1;
	g_csWarmRes = g_csWarmRawPct = g_csWarmEpoch = -1;
	g_csWarmTheme = PanelTheme::Count;
}

const ChapStatsPanelFonts& ChapStatsPanelFontCache() {
	return g_csFonts;
}

// allowCreate=false (not in game / loading): reuse the cached set even if the
// quiet-band scale wants a slightly different px. Returning false blanked the
// whole panel for the entire load after a one-step shrink.
bool ChapStatsEnsureFonts(int sc, bool allowCreate) {
	static PanelTheme fontTheme = PanelTheme::Count;
	const auto theme = g_chapStatsSettings.style.theme;
	const int floorPx = theme == PanelTheme::Classic ? 0 : kSurfOwnedFontMinPx;
	const int pxT = (std::max)(floorPx, HudScalePxPanel(21, sc, g_chapStatsSettings.resScale));
	const int pxN = (std::max)(floorPx, HudScalePxPanel(16, sc, g_chapStatsSettings.resScale));
	const int pxS = (std::max)(floorPx, HudScalePxPanel(12, sc, g_chapStatsSettings.resScale));
	if (g_csFonts.title && g_csFonts.name && g_csFonts.number && g_csFonts.smallId
		&& g_csFontEpoch == SurfUiFontEpoch()) {
		if (fontTheme == theme && g_csFonts.titlePx == pxT && g_csFonts.namePx == pxN && g_csFonts.smallPx == pxS)
			return true;
		if (!allowCreate)
			return true;
	}
	if (!allowCreate) return false;
	const int fl = kFontFlagAntiAlias | kFontFlagDropShadow;
	const auto& faces = panel_ui::Typeface(theme);
	static SurfOwnedHudFont titleFont;
	g_csFonts.title = SurfAcquireOwnedHudFont(titleFont, pxT, 800, fl, faces.title);
	static SurfOwnedHudFont nameFont;
	g_csFonts.name = SurfAcquireOwnedHudFont(nameFont, pxN, 600, fl);
	static SurfOwnedHudFont numberFont;
	g_csFonts.number = SurfAcquireOwnedHudFont(numberFont, pxN, 800, fl, faces.number);
	static SurfOwnedHudFont smallIdFont;
	g_csFonts.smallId = SurfAcquireOwnedHudFont(smallIdFont, pxS, 700, fl);
	fontTheme = theme;
	g_csFonts.titlePx = pxT;
	g_csFonts.namePx = pxN;
	g_csFonts.smallPx = pxS;
	g_csFontEpoch = SurfUiFontEpoch();
	return g_csFonts.name && g_csFonts.smallId && g_csFonts.number;
}

int chapter_ui::FitScale(int scale, bool resScale, int designW, int designH, int maxW, int maxH, PanelTheme theme) {
	int sc = HudClampScale(scale);
	if (theme != PanelTheme::Classic) {
		// Avoid squeezing a 12px glyph into less than a 20-unit line when
		// manual size and screen scaling stack. Screen bounds still win.
		const int step = HudScalePxPanel(100, 100, resScale) * kHudScaleStep;
		const int minPct = kSurfOwnedFontMinPx * 100 / 20;
		sc = (std::max)(sc, ((minPct * 100 + step - 1) / step) * kHudScaleStep);
	}
	const int wantW = HudScalePxPanel(designW, sc, resScale);
	if (wantW > maxW && wantW > 0) sc = sc * maxW / wantW;
	const int wantH = HudScalePxPanel(designH, sc, resScale);
	if (wantH > maxH && maxH > 0 && wantH > 0) sc = sc * maxH / wantH;
	const int fit = sc;
	sc = HudClampScale(sc);
	if (sc > fit && sc - kHudScaleStep >= kHudScaleMin) sc -= kHudScaleStep;
	return sc;
}

static void ChapStatsWarmDesign(int* designW, int* designH, int* maxWidthPct) {
	const ChapStatsSet& frozenRecords = ChapStatsFrozenRecords();
	if (!designW || !designH || !maxWidthPct) return;
	const int n = (frozenRecords.n >= 0 && frozenRecords.n <= kCsRecMax) ? frozenRecords.n : 0;
	const int total = n; // FreezeData snapshots only present survivor rows.
	const int maxRows = g_chapStatsSettings.maxRows <= 4 ? 4 : (g_chapStatsSettings.maxRows <= 8 ? 8 : (g_chapStatsSettings.maxRows <= 12 ? 12 : 16));
	const int shown = total < maxRows ? total : maxRows;
	const int count = shown > 0 ? shown : 1;
	const int more = total - shown;
	if (g_chapStatsSettings.style.theme != PanelTheme::Classic) {
		const bool selfOnly = g_chapStatsSettings.view == 1;
		const auto layout = chapter_ui::Measure(g_chapStatsSettings.layout, selfOnly ? 1 : shown, selfOnly ? 0 : more);
		*designW = layout.width;
		*designH = layout.height;
		*maxWidthPct = 94;
		return;
	}
	if (g_chapStatsSettings.layout == 1) {
		const int cardW = count < 4 ? 220 : (count <= 8 ? 180 : 118);
		const int cardH = 508;
		*designW = count * cardW + (count > 1 ? (count - 1) * 14 : 0);
		*designH = 52 + cardH + (more > 0 ? 22 : 8);
		*maxWidthPct = 96;
		return;
	}
	if (g_chapStatsSettings.layout == 3) {
		const int cols = count < 4 ? count : 4;
		const int rows = (count + cols - 1) / cols;
		const int cardW = count < 4 ? 350 : (count <= 8 ? 320 : 294);
		const int cardH = rows >= 3 ? 162 : (rows == 2 ? 188 : 220);
		*designW = cols * cardW + (cols - 1) * 12 + 24;
		*designH = 72 + rows * cardH + (rows - 1) * 10 + (more > 0 ? 24 : 12);
		*maxWidthPct = 94;
		return;
	}
	const int tier = shown < 4 ? 0 : (shown <= 8 ? 1 : 2);
	const int rowH = tier == 0 ? 48 : (tier == 1 ? 38 : 28);
	*designW = (g_chapStatsSettings.layout == 2 || g_chapStatsSettings.layout == 4) ? 1240 : 940;
	*designH = 64 + 30 + count * rowH + (more > 0 ? 22 : 0) + 10;
	*maxWidthPct = 94;
}

// Build fonts at the quiet-band size while still in-game — loading Paint must not
// create fonts and must not blank the panel over a one-step scale mismatch.
static bool ChapStatsWarmFonts() {
	if (!MenuEnsureSurf()) return false;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 320 || sh < 240) return false;
	int designW = 940, designH = 280, maxWidthPct = 94;
	ChapStatsWarmDesign(&designW, &designH, &maxWidthPct);
	const int bandTop = sh * 60 / 480 + sh / 60;
	const int bandBot = sh * 415 / 480 - sh / 60;
	return ChapStatsEnsureFonts(chapter_ui::FitScale(g_chapStatsSettings.scale, g_chapStatsSettings.resScale,
		designW, designH, sw * maxWidthPct / 100, bandBot - bandTop, g_chapStatsSettings.style.theme), true);
}

// BOT rows have no Steam friendsID. TAB / teammate HUD bind vgui/s_panel_* in
// live in-game Paint; the settle snapshot is quiet and must not CreateNewTextureID
// during the loading image. Bind the 8 survivor portraits while still in-game
// and keep the ISurface ids for quiet draw.
static int g_csFaceTex[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static int g_csFaceEpoch = -1;

static void ChapStatsWarmArt() {
	const auto& settings = g_chapStatsSettings;
	if (settings.style.theme != PanelTheme::Classic && settings.view != 2)
		panel_ui::Warm(settings.style.theme);
}

void ChapStatsPrefetchFaces() {
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !g_surf) return;
	// map_transition can be followed immediately by a loading Paint. Use
	// the existing throttled portrait prefetch while uploads are still safe.
	ChapStatsWarmArt();
	if (g_csFaceEpoch != SurfUiFontEpoch()) {
		for (int i = 0; i < 8; ++i) g_csFaceTex[i] = -1;
		g_csFaceEpoch = SurfUiFontEpoch();
	}
	for (int ch = 0; ch < 8; ++ch) {
		if (g_csFaceTex[ch] >= 0) continue;
		g_csFaceTex[ch] = TeamHudBindFace(ch, false);
	}
}

static int ChapStatsFaceTex(int ch) {
	if (ch < 0 || ch > 7) return -1;
	if (g_csFaceEpoch == SurfUiFontEpoch() && g_csFaceTex[ch] >= 0)
		return g_csFaceTex[ch];
	return -1;
}

// Steam if available; else s_panel face. No "?" letter in the avatar box —
// solid fill only when both miss. Never replaces an already-uploaded Steam tex.
int ChapStatsAvatarOrFace(uint32_t acct, int ch, bool quiet) {
	if (acct) {
		const int steam = TabAvatarTex(acct);
		if (steam >= 0) return steam;
	}
	if (ch < 0 || ch > 7) return -1;
	if (!quiet) {
		const int face = TeamHudBindFace(ch, false);
		if (face >= 0) {
			g_csFaceTex[ch] = face;
			g_csFaceEpoch = SurfUiFontEpoch();
			return face;
		}
	}
	return ChapStatsFaceTex(ch);
}

// Paint / Tick only: fonts + face binds. Never call from FireGameEvent.
void ChapStatsWarmAfterFreeze(int rawResolutionScale) {
	if (!ChapStatsSnapshot().valid) return;
	bool needFace = (g_csFaceEpoch != SurfUiFontEpoch());
	if (!needFace) {
		for (int i = 0; i < 8; ++i)
			if (g_csFaceTex[i] < 0) { needFace = true; break; }
	}
	const int rows = g_chapStatsSettings.view == 1 ? 1 : g_chapStatsSettings.maxRows;
	const bool configChanged = g_csWarmSnapAt != ChapStatsSnapshot().frozenAt || g_csWarmLayout != g_chapStatsSettings.layout
		|| g_csWarmScale != g_chapStatsSettings.scale || g_csWarmRows != rows
		|| g_csWarmRes != (g_chapStatsSettings.resScale ? 1 : 0)
		|| g_csWarmRawPct != rawResolutionScale || g_csWarmEpoch != SurfUiFontEpoch()
		|| g_csWarmTheme != g_chapStatsSettings.style.theme;
	const bool needFont = !g_csFonts.title || !g_csFonts.name || !g_csFonts.number || !g_csFonts.smallId
		|| g_csFontEpoch != SurfUiFontEpoch();
	if (!needFont && !configChanged && !needFace) return;
	const bool fontReady = (needFont || configChanged) ? ChapStatsWarmFonts() : true;
	if (needFace) ChapStatsPrefetchFaces();
	else if (fontReady && configChanged) ChapStatsWarmArt();
	if (!fontReady) return;
	g_csWarmTheme = g_chapStatsSettings.style.theme;
	g_csWarmSnapAt = ChapStatsSnapshot().frozenAt;
	g_csWarmLayout = g_chapStatsSettings.layout;
	g_csWarmScale = g_chapStatsSettings.scale;
	g_csWarmRows = rows;
	g_csWarmRes = g_chapStatsSettings.resScale ? 1 : 0;
	g_csWarmRawPct = rawResolutionScale;
	g_csWarmEpoch = SurfUiFontEpoch();
	int faces = 0;
	for (int i = 0; i < 8; ++i)
		if (g_csFaceTex[i] >= 0) ++faces;
	Log("chapstats: warm fonts=%d faces=%d",
		(g_csFonts.name && g_csFonts.number && g_csFonts.smallId) ? 1 : 0, faces);
}
