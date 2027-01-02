#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_input_bus_externs.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "menu/pages/skeeto_client_feature_menu_externs.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "shared/skeeto_render_effects.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "settings/skeeto_nativeui_settings.h"
#include "nativeui/skeeto_nativeui_game_menu.h"
#include "ui_main/skeeto_ui_main_menu.h"
#include "ui_esc/skeeto_ui_esc_menu.h"
#include "navigation/skeeto_navigation.h"
#include "view/skeeto_viewmodel_runtime.h"
#include "view/skeeto_xhair_runtime_state.h"
#include "clientux/system/skeeto_spotlight.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/satellite/skeeto_voice_hud.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_haz_hud.h"
#include "hud/satellite/skeeto_supply_scan_hud.h"
#include "hud/satellite/skeeto_chapstats_score_hud.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "hud/world/skeeto_tank_notice_hud.h"
#include "hud/world/skeeto_tank_rock_notice.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "clientux/listen/skeeto_listen_director.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/pages/skeeto_xhair_menu.h"
#include "menu/pages/skeeto_cf_xhair_menu.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/pages/skeeto_cf_feedback_menu.h"
#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "menu/pages/skeeto_fastload_menu.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/pages/skeeto_background_menu.h"
#include "menu/pages/skeeto_help_debug_menu.h"
#include "menu/pages/skeeto_philosophy_menu.h"
#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "menu/pages/skeeto_career_archive_menu.h"
#include "menu/pages/skeeto_cfg_override_menu.h"
#include "menu/pages/skeeto_last_music_menu.h"
#include "menu/pages/skeeto_safe_music_menu.h"
#include "menu/pages/skeeto_client_convenience_menu.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/pages/skeeto_crash_guard_menu.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/pages/skeeto_supply_scan_menu.h"
#include "menu/pages/skeeto_audio_client_menu.h"
#include "menu/pages/skeeto_visual_client_menu.h"
#include "menu/pages/skeeto_stock_hud_menu.h"
#include "menu/pages/skeeto_platform_menu.h"
#include "menu/pages/skeeto_client_feature_menu.h"
#include "menu/pages/skeeto_si_warning_hud_menu.h"
#include "menu/pages/skeeto_world_names_menu.h"
#include "menu/pages/skeeto_survivor_glow_menu.h"
#include "menu/pages/skeeto_tab_board_menu.h"
#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "menu/pages/skeeto_plugins_menu.h"
#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include "menu/pages/skeeto_memory_hud_menu.h"
#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "menu/pages/skeeto_macro_menu.h"
#include "menu/pages/skeeto_tps_aim_menu.h"
#include "menu/pages/skeeto_viewmodel_menu.h"
#include "menu/pages/skeeto_fpb_menu.h"
#include "menu/pages/skeeto_hit_feedback_menu.h"
#include "menu/pages/skeeto_elim_menu.h"
#include "menu/pages/skeeto_map_hud_menu.h"
#include "menu/pages/skeeto_hud_nest_menu.h"
#include "menu/pages/skeeto_satellite_menu.h"
#include "menu/pages/skeeto_world_notice_menu.h"
#include "menu/pages/skeeto_ammo_menu.h"
#include "menu/pages/skeeto_killfeed_menu.h"
#include "menu/pages/skeeto_mate_menu.h"
#include "menu/pages/skeeto_voice_menu.h"
#include "menu/pages/skeeto_team_hud_menu.h"
#include "menu/pages/skeeto_throw_notice_menu.h"
#include "menu/pages/skeeto_laser_round_menu.h"
#include "clientux/system/skeeto_laser_round.h"
#include "menu/pages/skeeto_client_dmg_num_menu.h"
#include "menu/pages/skeeto_damage_kill_hud_menu.h"
#include "menu/pages/skeeto_tongue_cut_menu.h"


// Page routing expanded from skeeto_menu_routes.inl. Feature behavior stays in the owner pages.
namespace {
void MenuIgnoreInput(int) {}

void NativeUiRouteAdjust(int dir) {
	NativeUiMenuAdjust(NativeUiMenuTarget(g_menuPage), dir);
}

// Movement operations take an arrow direction; each applies the pixel step exactly once.
template <void (*Nudge)(int, int)>
void MenuMovePx(int dx, int dy, bool fast) {
	const int step = HudPositionStep(fast);
	Nudge(dx * step, dy * step);
}

void MenuNudgePanel(int dx, int dy, bool fast) {
	const int step = fast ? 10 : 1;
	if (MenuMovePanelBy(dx * step, dy * step))
		RequestDeferredSettingsSave(GetTickCount() + 400u);
}

void MenuMoveChatPosition(int dx, int dy, bool fast) {
	NativeUiMenuNudge(dx, dy, fast);
}

void MenuNudgeAmmoSeg(int dx, int dy) {
	AmmoSegHudNudgeScreen(dx, dy);
	ClampAmmoSegHud();
}

void MenuNudgeOverlayHud(int dx, int dy) {
	const auto* page = OverlayHudRootMenuItemForPage(g_menuPage);
	if (!page) return;
	const auto& placement = page->placement;
	placement.offsetX = ClampAdd(placement.offsetX, dx, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	placement.offsetY = ClampAdd(placement.offsetY, dy, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}

void MenuNudgeRouteProgress(int dx, int dy) {
	HudNudgeAbs(&g_routeProgressAbs, &g_routeProgressX, &g_routeProgressY, 4, dx, dy);
}

void MenuNudgeCacheHud(int dx, int dy) {
	HudNudgeAbs(&g_cacheHudAbs, &g_cacheHudOffX, &g_cacheHudOffY, g_cacheHudAlign, dx, dy);
}

template <int Kind>
void MenuNudgeMateAlert(int dx, int dy) {
	MateAlertNudgeScreen(Kind, dx, dy);
}

void MenuNudgeSiWarning(int dx, int dy) {
	HudNudgeAbs(&g_siWarnAbs, &g_siWarnOffX, &g_siWarnOffY, g_siWarnAlign, dx, dy);
	ClampSiWarningHud();
}

void MenuNudgeTongueCut(int dx, int dy) {
	HudNudgeAbs(&g_tongueCutAbs, &g_tongueCutOffX, &g_tongueCutOffY, g_tongueCutAlign, dx, dy);
	ClampTongueCutHud();
}

void MenuNudgeScoreHud(int dx, int dy) {
	if (ChapStatsScoreHudNudgeScreen(dx, dy))
		RequestDeferredSettingsSave(GetTickCount() + 400u);
}
} // namespace

MenuActionSave::MenuActionSave() { BeginSettingsSaveHold(); }
MenuActionSave::~MenuActionSave() { if (EndSettingsSaveHold()) SaveSettings(); }

// One route per event: an unhandled digit is ignored and never reaches another page.
void MenuRouteKey(int digit) {
	const MenuActionSave save;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, ...) case page: key(digit); break;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
}

void MenuRouteAdjust(int dir) {
	const MenuActionSave save;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, ...) case page: adjust(dir); break;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
}

// Multi-page HUDs temporarily give the paging keys to the position editor.
static bool g_menuPositionEditing = false;

bool MenuPositionEditing() { return g_menuPositionEditing; }

void MenuSetPositionEditing(bool active) {
	MenuCancelHudHold();
	g_menuPositionEditing = active;
}

MenuMoveOp MenuRouteMove(int routePage) {
	MenuMoveOp op = nullptr;
	switch (routePage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, ...) case page: op = move; break;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
	// A multi-page movable page keeps Left/Right for paging until position edit.
	if (op && MenuPageSubCount(routePage) > 1 && !MenuPositionEditing())
		return nullptr;
	return op;
}

int MenuPageSubCount(int page) {
	switch (page) {
#define SKEETO_MENU_ROUTE(id, rows, key, adjust, pages, move, preview, menuPaint, ...) case id: return pages;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
	return 1;
}

// Layout preview: see the HUD visibility contract in skeeto_client_runtime.cpp.
bool HudLayoutSubPage() {
	if (!g_menuVisible || g_menuParked) return false;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, ...) case page: return preview;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
	return false;
}

// Menu-only custom paint demand. Layout preview stays a separate route flag so
// large TAB and chapter panels do not join peer layout.
bool HudMenuCustomPaintPage() {
	if (!g_menuVisible || g_menuParked) return false;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, ...) case page: return menuPaint;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
	return false;
}

int g_menuPage{kMenuPageRoot};
int g_menuSub{};

// The only writer of g_menuPage / g_menuSub (tools/tests/test_menu_navigation_owner.py).
void MenuNavigate(int page, int sub, int navSelection, int anchor) {
	const int previous = g_menuPage;
	g_menuPage = page;
	g_menuSub = sub;
	g_navMenuSel = navSelection >= 0 ? navSelection : NavMenuPageFirstSetting(page, sub);
	g_radarMenuSel = RadarMenuSettingIndex(page, sub, 0);
	if (page == kMenuPageSupplyScanFilter && previous != page)
		SupplyScanFilterFreshEntry();
	if (MenuPositionEditing()) MenuSetPositionEditing(false);
	MenuClearChoice();
	if (anchor != kMenuAnchorKeep) MenuDiscoverySetAnchor(anchor);
}
