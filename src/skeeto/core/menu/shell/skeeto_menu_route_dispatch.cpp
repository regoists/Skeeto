#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "hud/team/skeeto_mate_alert.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "hud/satellite/skeeto_item_hud.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "hud/world/skeeto_route_progress_hud.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_input_bus_externs.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/world/skeeto_map_hud.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "clientux/system/skeeto_spotlight.h"
#include "clientux/system/skeeto_laser_round.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_memory_hud.h"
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

#define SKEETO_MENU_IMPORT_PAGES
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_IMPORT_PAGES

// Page routing expanded from skeeto_menu_routes.inl. Feature behavior stays in the owner pages.
namespace {
void MenuIgnoreInput(int) {}
void MenuNoPaint(MenuPagePaint&) {}

// True for routes whose page count comes straight from a row table (MenuRowPages).
static constexpr bool MenuRouteUsesRowPages(const char* pages) {
	for (const char* prefix = "MenuRowPages("; *prefix; ++prefix, ++pages)
		if (*pages != *prefix) return false;
	return true;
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

void MenuRoutePaint(MenuPagePaint& painter) {
	const int page = g_menuPage;
	int rowPages = 1;
	painter.pageNavDrawn = false;
	switch (page) {
#define SKEETO_MENU_ROUTE(id, rows, key, adjust, pages, move, preview, menuPaint, paintFn) \
	case id: paintFn(painter); if constexpr (MenuRouteUsesRowPages(#pages)) rowPages = pages; break;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
	// Row tables page by size. Painters without their own tip still get one.
	if (!painter.pageNavDrawn && !MenuPositionEditing()) painter.PageNav(rowPages);
}

// One route per event: an unhandled digit is ignored and never reaches another page.
void MenuRouteKey(int digit) {
	const MenuActionSave save;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, paintFn) case page: key(digit); break;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
}

void MenuRouteAdjust(int dir) {
	const MenuActionSave save;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, paintFn) case page: adjust(dir); break;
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
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, paintFn) case page: op = move; break;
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
#define SKEETO_MENU_ROUTE(id, rows, key, adjust, pages, move, preview, menuPaint, paintFn) case id: return pages;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
	}
	return 1;
}

// Layout preview: see the HUD visibility contract in skeeto_client_runtime.cpp.
bool HudMenuPage(int page) {
	return g_menuVisible && !g_menuParked && g_menuPage == page;
}

bool HudWantsDraw(bool enabled, int page) {
	return enabled || HudMenuPage(page);
}

bool HudLayoutPeer(bool enabled, int page) {
	return enabled && HudLayoutSubPage() && !HudMenuPage(page);
}

// Large TAB and chapter panels only preview on their own pages. The route
// table opts smaller HUDs into showing demo content while peers are moved.
bool HudLayoutSubPage() {
	if (!g_menuVisible || g_menuParked) return false;
	switch (g_menuPage) {
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, paintFn) case page: return preview;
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
#define SKEETO_MENU_ROUTE(page, rows, key, adjust, pages, move, preview, menuPaint, paintFn) case page: return menuPaint;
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
	RadarMenuEnter();
	if (page == kMenuPageSupplyScanFilter && previous != page)
		SupplyScanFilterFreshEntry();
	if (MenuPositionEditing()) MenuSetPositionEditing(false);
	MenuClearChoice();
	if (anchor != kMenuAnchorKeep) MenuDiscoverySetAnchor(anchor);
}
