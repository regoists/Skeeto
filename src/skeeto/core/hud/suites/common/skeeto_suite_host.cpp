#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_world_state.h"
#include "bus/engine/skeeto_netvars.h"
#include "hud/suites/skeeto_hud_suites.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "hud/suites/common/skeeto_suite_paint.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/skeeto_paint_pawn.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_animation_clock.h"

// Suite lifecycle: gating, per-frame setup, stock-HUD takeover and reset.
using namespace hud_suite;
namespace {
bool presented = false;
}

bool HudSuitesWanted() {
	return HudSuiteEnabled() && !HudCustomHidden() && !g_hudPostMissionQuiet
		&& !HudLayoutSubPage()
		&& (g_paintPawn.team.load(std::memory_order_relaxed) == 1
			|| (g_paintPawn.team.load(std::memory_order_relaxed) == 2
				&& (g_paintPawn.lifeState.load(std::memory_order_relaxed) > 0 || !LocalIsSpectating())));
}

bool HudSuitesNeedKillFeed() {
	return (HudSuitePartEnabled(HudPartFeed) || HudSuitePartEnabled(HudPartAnnouncement)) && HudSuitesReplacingStock();
}

bool HudSuitesReplacingStock(const TeamHudSlot** survivor) {
	const Suite* suite = FindSuite(g_hudSuites.active);
	const bool active = presented && suite && ui.atlas && ui.atlas->art == &suite->art() && HudSuitesWanted();
	if (survivor) *survivor = active ? ui.self : nullptr;
	return active;
}

bool HudSuitesReplacingWeapon() {
	return ui.self && HudSuitesReplacingStock();
}

void HudSuitesReset() {
	presented = false;
	level = {};
	ui.self = nullptr;
	trails = {};
}

bool HudSuitesBegin() {
	const bool continuing = presented && ui.suite && ui.suite->id == g_hudSuites.active;
	presented = false;
	const Suite* suite = FindSuite(g_hudSuites.active);
	if (!suite || !HudSuitesWanted() || IdleSwapHudQuietActive() || failedEpoch[int(suite->id)] == SurfUiFontEpoch()) return false;
	ui.self = &g_teamHudLocal;
	const int team = g_paintPawn.team.load(std::memory_order_relaxed);
	// Death camera can remove the local slot from the roster entirely.
	if (team == 2 && g_paintPawn.lifeState.load(std::memory_order_relaxed) > 0) {
		ui.self = nullptr;
	} else if (team == 1) {
		ui.self = TeamHudIdleBody(g_localUserId);
		if (!ui.self) return false;
	} else if (ui.self->ent != EngLocal()) return false;
	if (ui.self) {
		const auto& me = *ui.self;
		if (!me.present || me.dead || !me.sampledPawn || me.sampledPawn != EntGet(me.ent)
			|| !me.gear.nadeValid || g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000) return false;
	}
	if (!MenuEnsureSurf() || SurfUiFontsHeld()) return false;
	int sw,sh;
	if (!SurfGetScreenSize(&sw,&sh) || sw <= 0 || sh <= 0) return false;
	ui.scale = std::clamp((std::min)(sw/1500.f,sh/1024.f),suite->minScale,2.25f);
	ui.centerX = sw/2;
	ui.centerY = sh/2;
	ui.w = int(sw/ui.scale+.5f);
	ui.h = int(sh/ui.scale+.5f);
	if (ui.w<suite->minWidth || ui.h<suite->minHeight) return false;
	ui.now = SkeetoAnimationMs();
	ui.suite = suite;
	if (suite->prepare) suite->prepare(continuing);
	colors = suite->palette;
	// Right-anchored equipment is snapped to the final canvas before baking.
	const hud_suite::Size canvas = suite->prepare ? hud_suite::Size{ui.w,ui.h} : hud_suite::Size{};
	ui.atlas = Acquire(ui.scale,suite->art(),HudSuitePartEnabled(HudPartReticle),canvas);
	if (!ui.atlas) return false;
	constexpr int flags = kFontFlagAntiAlias | kFontFlagDropShadow;
	const int italic = suite->italicHeadlines ? flags | 0x001 : flags; // vgui::ISurface::FONTFLAG_ITALIC
	if (!SurfAcquireOwnedHudFont(ui.name,ui.px(24),800,italic)
		|| !SurfAcquireOwnedHudFont(ui.caption,ui.px(18),700,flags)
		|| !SurfAcquireOwnedHudFont(ui.micro,ui.px(15),700,flags)
		|| !SurfAcquireOwnedHudFont(ui.title,ui.px(36),900,italic))
		return false;
	return true;
}

const TeamHudSlot* HudSuitesPaint(DirectorHudBounds* bounds) {
	PaintFrame(bounds);
	presented = ui.atlas != nullptr;
	return presented ? ui.self : nullptr;
}
