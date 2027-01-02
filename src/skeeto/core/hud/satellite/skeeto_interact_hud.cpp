#include "hud/team/skeeto_team_roster.h"
// Screen interaction-progress HUD: owns its settings state, font, position helpers and Paint.
// INI keys stay in settings/skeeto_satellite_hud_settings.cpp.
#include "hud/satellite/skeeto_interact_hud.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/engine/skeeto_netvars.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/world/skeeto_map_hud.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "hud/interaction/skeeto_interaction_draw.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/hud_status.generated.h"
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>

bool g_optInteractHud = false;   // screen HUD: local player's own interaction progress
bool g_optInteractHudAbs = false;
int g_optInteractHudAlign = 4;
int g_interactHudOffX = 0;
int g_interactHudOffY = 168;
int g_interactHudFont = 14;
int g_interactHudScale = 100;

void ClampInteractHud() {
	ClampHud6(&g_optInteractHudAlign, &g_interactHudOffX, &g_interactHudOffY, &g_interactHudFont,
		g_optInteractHudAbs);
	g_interactHudScale = HudClampScale(g_interactHudScale);
}

void InteractHudResetPos() {
	g_optInteractHudAlign = 4;
	g_interactHudOffX = 0;
	g_interactHudOffY = 168;
	g_optInteractHudAbs = false;
}

void InteractHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
		g_optInteractHudAlign, dx, dy);
}

// Screen HUD: the local player's own interaction progress (revive, heal, refuel, hold-E interactions).
// Same visual language as the world notice bar, but laid out through the standard custom-HUD position,
// scale and font settings, so it can be moved and sized like every other screen HUD. Its own menu page
// draws a preview even without an interaction, which is what makes positioning possible.
int g_selfInteractionStyle = interaction_hud::kDefaultStyle;
static unsigned long g_interactHudFontId = 0;
static int g_interactHudFontPx = 0;

// Cache only the two map strings, never the source entity. A script can
// change either line while the player is still holding the same button.
static char g_promptTokens[2][64]{};
static interaction_hud::MapPrompt g_mapPrompt;

void InteractHudDropFont() {
	g_interactHudFontId = 0;
	g_interactHudFontPx = 0;
	g_promptTokens[0][0] = g_promptTokens[1][0] = 0;
	g_mapPrompt = {};
}

static const interaction_hud::MapPrompt* MapUsePrompt(void* pawn, bool scripted) {
	int handle = 0;
	if (!EntRead(pawn, g_offUseActionTarget, &handle)) return nullptr;
	void* target = EntFromHandleStrict(handle);
	if (!target) return nullptr;
	auto* type = EntClientClass(handle & 0xfff);
	if (!type || !type->name) return nullptr;
	if (scripted && strcmp(type->name, "CPointScriptUseTarget")) {
		// The action points to the usable model. Its linked script target
		// owns the strings, even when the model is an ordinary physics prop.
		static ClientClass* modelClass;
		static int link;
		if (modelClass != type) {
			link = FindOffset(type->table, "m_hScriptUseTarget");
			modelClass = type;
		}
		if (!EntRead(target, link, &handle)) return nullptr;
		target = EntFromHandleStrict(handle);
		if (!target) return nullptr;
		type = EntClientClass(handle & 0xfff);
	}
	if (!type || !type->name || strcmp(type->name, scripted ? "CPointScriptUseTarget" : "CButtonTimed"))
		return nullptr;
	struct Fields { ClientClass* type; int offset[2]; };
	static Fields fields[2]{};
	auto& f = fields[scripted];
	if (f.type != type) {
		f = {type, {FindOffset(type->table, "m_sUseString"), FindOffset(type->table, "m_sUseSubString")}};
	}
	for (int i = 0; i < 2; ++i) {
		// Both client receive tables declare 64-byte string buffers.
		char token[64];
		if (!EntReadBlock(target, f.offset[i], token, sizeof(token))) token[0] = 0;
		token[sizeof(token)-1] = 0;
		if (strcmp(token, g_promptTokens[i])) {
			strcpy_s(g_promptTokens[i], token);
			MapHudResolveText(token, g_mapPrompt.lines[i]);
		}
	}
	return &g_mapPrompt;
}

// Revive handles take priority. Only recognized timed actions replace the
// stock panel. A missing map label does not invalidate the player's timer.
static const wchar_t* InteractionCaption(void* pawn, const interaction_hud::MapPrompt** prompt = nullptr) {
	int action = 0;
	if (pawn) {
		if (EntReadHandleIndex(pawn, g_offReviveTarget) > 0)
			return UiText(UiId::InteractionRevive, L"救人中");
		if (EntReadHandleIndex(pawn, g_offReviveOwner) > 0)
			return UiText(UiId::InteractionHelped, L"正被救起");
		EntRead(pawn, g_offUseAction, &action);
	}
	// TerrorPlayerUseAction, shared/terror/terrorshared.h.
	switch (action) {
	case 1: return UiText(UiId::InteractionHeal, L"治疗中");
	case 2: return UiText(UiId::InteractionSupply, L"补给中");
	case 3: return UiText(UiId::InteractionRevive, L"救人中");
	case 4: return UiText(UiId::InteractionDefib, L"除颤中");
	case 6:
	case 7: return UiText(UiId::InteractionDeploy, L"部署中");
	case 8: return UiText(UiId::InteractionFuel, L"灌油中");
	case 9: return UiText(UiId::InteractionCola, L"交付中");
	case 10: // func_button_timed
	case 11: // point_script_use_target
		if (prompt) *prompt = MapUsePrompt(pawn, action == 11);
		return UiText(UiId::InteractionActive, L"互动中");
	default: return nullptr;
	}
}

SuiteInteraction InteractHudSample(const TeamHudSlot& owner) {
	// The previously painted roster may have changed before this Paint.
	void* pawn = owner.ent > 0 ? EntGet(owner.ent) : nullptr;
	if (pawn != owner.sampledPawn || !EntReadable(pawn)) return {};
	const auto progress = ReadSurvivorProgress(pawn);
	const float frac = progress.TimedFraction();
	if (frac < 0.f) return {};
	const interaction_hud::MapPrompt* prompt = nullptr;
	const auto* caption = InteractionCaption(pawn, &prompt);
	if (!caption) return {};
	return {pawn, caption, frac, progress.remaining, prompt};
}

void InteractHudPaint(const TeamHudSlot* suiteOwner, const SuiteInteraction& sample) {
	if (suiteOwner && (!sample.pawn || suiteOwner->sampledPawn != sample.pawn)) return;
	const bool preview = HudMenuPage(kMenuPageInteractHud);
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw <= 0 || sh <= 0) return;

	float frac = sample.fraction, remain = sample.remain;
	const auto* caption = sample.caption;
	const auto theme = interaction_hud::StyleSuite(g_selfInteractionStyle);
	if (!suiteOwner) {
		const int local = EngLocal();
		void* pawn = local >= 1 ? EntGet(local) : nullptr;
		const auto progress = EntReadable(pawn) ? ReadSurvivorProgress(pawn) : SurvivorProgress{};
		frac = progress.TimedFraction();
		remain = progress.remaining;
		if (frac < 0.f) {
			if (!preview) return;
			pawn = nullptr;
			frac = 0.62f;
			remain = 1.4f;
		}
		if (theme != HudSuite::Off) {
			caption = InteractionCaption(pawn);
			if (!caption) caption = UiText(UiId::InteractionActive, L"互动中");
		}
	}
	if (suiteOwner) {
		if (interaction_hud::DrawPersonal(g_hudSuites.active, true, sw, sh, frac, remain, caption, sample.prompt)) return;
		// A failed suite upload must not initialize or save the standalone HUD's position.
		if (!g_optInteractHud) {
			const int w = HudScalePx(168, 100);
			skfinish::Meter((sw - w) / 2, sh / 2 + HudScalePx(132, 100), w, HudScalePx(8, 100),
				frac, RGB(101, 229, 246));
			return;
		}
	} else if (theme != HudSuite::Off) {
		// Both modes share the local sheet. A failed suite draw must fall
		// through to the ordinary HUD, not evict the sheet twice per frame.
		if (interaction_hud::DrawPersonal(theme, false, sw, sh, frac, remain, caption)) return;
	}

	const int sc = g_interactHudScale;
	const int h = HudScalePx(9, sc);
	const int pad = HudScalePx(3, sc);
	const int fontPx = (std::max)(kSurfOwnedFontMinPx, HudScalePx(g_interactHudFont, sc));
	if (!g_interactHudFontId || g_interactHudFontPx != fontPx) {
		g_interactHudFontPx = fontPx;
		static SurfOwnedHudFont interactFont;
		g_interactHudFontId = SurfAcquireOwnedHudFont(interactFont, fontPx, 700,
			kFontFlagAntiAlias | kFontFlagDropShadow);
	}
	if (!g_interactHudFontId) return;

	wchar_t text[40]{};
	swprintf_s(text, 40, UiText(UiId::TextInteractHudLabel, L"互动进度  %.1fs"),
		remain > 0.f ? remain : 0.f);
	const int tw = SurfTextWFont(g_interactHudFontId, text);
	if (g_selfInteractionStyle == interaction_hud::kPrintStyle) {
		const int width = (std::max)(tw+pad*2,HudScalePx(210,sc));
		int x=0, y=0;
		HudFinalizePos(&g_optInteractHudAbs,&g_interactHudOffX,&g_interactHudOffY,
			g_optInteractHudAlign,sw,sh,width,fontPx+h+pad*3,&x,&y);
		SurfTextAt(g_interactHudFontId,x+(width-tw)/2,y,RGB(255,239,208),text);
		interaction_hud::DrawPrint(x+pad,y+fontPx+2*pad,width-pad*2,h,frac);
		return;
	}
	if (const auto skin = interaction_hud::Resolve(g_selfInteractionStyle)) {
		const int minimumW = HudScalePx(180, sc);
		const int textW = tw + tw / 4 + HudScalePx(16, sc);
		const int plateW = minimumW > textW ? minimumW : textW;
		const int plateH = interaction_hud::Height(skin, plateW);
		const bool labelInside = g_selfInteractionStyle == 2;
		const int labelAbove = labelInside ? 0 : fontPx + HudScalePx(3, sc);
		if (plateW <= sw && plateH + labelAbove <= sh) {
			int px = 0, py = 0;
			HudFinalizePos(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
				g_optInteractHudAlign, sw, sh, plateW, plateH + labelAbove, &px, &py);
			if (interaction_hud::Draw(skin, px, py + labelAbove, plateW, plateH, frac)) {
				const int labelY = labelInside ? py + (plateH * 61 / 100 - fontPx) / 2 : py;
				SurfTextAt(g_interactHudFontId, px + (plateW - tw) / 2, labelY,
					RGB(249, 245, 255), text);
				return;
			}
		}
	}
	const int inset = HudScalePx(11, sc);
	const int icon = HudScalePx(15, sc);
	const int labelH = (std::max)(fontPx, icon);
	const int group = icon + 2 * pad + tw;
	const int w = (std::max)(group, HudScalePx(142, sc));
	const int panelW = w + 2 * inset;
	const int panelH = labelH + h + pad * 6;
	int x = 0, y = 0;
	HudFinalizePos(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
		g_optInteractHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF ink = RGB(106, 230, 244);
	skfinish::Plate(x, y, panelW, panelH, ink, 104);
	const int ix = x + (panelW - group) / 2;
	const int iy = y + 2 * pad + (labelH - icon) / 2;
	const bool mark = skfinish::Icon(skfinish::Mark::Hourglass, ix, iy, icon, ink);
	const int tx = mark ? ix + icon + 2 * pad : x + (panelW - tw) / 2;
	SurfTextAt(g_interactHudFontId, tx, y + 2 * pad + (labelH - fontPx) / 2, RGB(243, 250, 246), text);
	skfinish::Meter(x + inset, y + labelH + pad * 4, w, h, frac, ink);
}
