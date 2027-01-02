#include "hud/satellite/skeeto_item_hud.h"
#include "hud/team/skeeto_survivor_gear.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_pawn.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "shared/skeeto_runtime.h"
#include <algorithm>
#include <optional>

ItemHudSettings g_itemHudSettings{};

namespace {
struct ItemSample {
	std::optional<DWORD> at;
	int local = 0;
	int userid = -1;
	int team = -1;
	int nade = TW_None;
	int kit = TW_None;
	int pills = TW_None;
};

ItemSample s_sample;
} // namespace

void ItemHudClearSample() {
	s_sample = {};
}

void ItemHudToggle() {
	g_itemHudSettings.enabled = !g_itemHudSettings.enabled;
	if (!g_itemHudSettings.enabled) ItemHudClearSample();
}

void ClampItemHud() {
	auto& layout = g_itemHudSettings;
	layout.scale = HudClampScale(layout.scale);
	layout.align = std::clamp(layout.align, 0, 5);
	ClampHudAbsCoord(layout.absolute, &layout.offsetX, &layout.offsetY, -400, 600);
}

void ItemHudResetPos() {
	constexpr ItemHudSettings defaults{};
	g_itemHudSettings.align = defaults.align;
	g_itemHudSettings.absolute = defaults.absolute;
	g_itemHudSettings.offsetX = defaults.offsetX;
	g_itemHudSettings.offsetY = defaults.offsetY;
}

void ItemHudNudgeScreen(int dx, int dy) {
	auto& layout = g_itemHudSettings;
	HudNudgeAbs(&layout.absolute, &layout.offsetX, &layout.offsetY, layout.align, dx, dy);
}

static void ItemHudSample() {
	constexpr DWORD interval = 100u;
	const DWORD now = GetTickCount();
	if (s_sample.at && now - *s_sample.at < interval) {
		// Retire stale icons immediately without polling the inventory early.
		if (s_sample.local && (s_sample.local != g_paintPawn.index.load(std::memory_order_relaxed)
			|| s_sample.userid != g_localUserId
			|| s_sample.team != g_paintPawn.team.load(std::memory_order_relaxed)
			|| LocalIsSpectating()))
			s_sample = {s_sample.at};
		return;
	}
	s_sample = {now};
	const int local = EngLocal();
	if (local <= 0) return;
	void* me = EntGet(local);
	if (!EntReadable(me) || LocalIsSpectating()) return;
	SurvivorGear gear;
	s_sample.local = local;
	s_sample.userid = g_localUserId;
	s_sample.team = g_paintPawn.team.load(std::memory_order_relaxed);
	ReadSurvivorGear(me, local, s_sample.userid, gear, interval);
	s_sample.nade = gear.nade;
	s_sample.kit = gear.kit;
	s_sample.pills = gear.pills;
}

void ItemHudPaint() {
	const bool preview = HudMenuPage(kMenuPageItemHud);
	if (!preview && IdleSwapHudQuietActive()) return;
	if (!HudWantsDraw(g_itemHudSettings.enabled, kMenuPageItemHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf()) return;
	ItemHudSample();
	int items[3] = { s_sample.nade, s_sample.kit, s_sample.pills };
	if (preview) {
		if (!items[0]) items[0] = TW_Molly;
		if (!items[1]) items[1] = TW_Kit;
		if (!items[2]) items[2] = TW_Pills;
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = HudClampScale(g_itemHudSettings.scale);
	const int pad = HudScalePx(6, sc);
	const int cell = HudScalePx(42, sc);
	const int gap = HudScalePx(4, sc);
	const int icon = HudScalePx(30, sc);
	const int panelW = pad * 2 + cell;
	const int panelH = pad * 2 + cell * 3 + gap * 2;
	int x = 0, y = 0;
	auto& layout = g_itemHudSettings;
	HudFinalizePos(&layout.absolute, &layout.offsetX, &layout.offsetY, layout.align,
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
