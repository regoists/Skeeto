#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_chapstats_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "panels/skeeto_panel_draw.h"

#include <cstdio>

ChapStatsSettings g_chapStatsSettings;

static void ChapStatsStyleLoad(const char* key, const char* value) {
	if (strncmp(key, "chapter_stats_style_", 20) != 0) return;
	char line[384];
	const int n = snprintf(line, sizeof(line), "%s=%s", key, value);
	if (n <= 0 || n >= (int)sizeof(line)) return;
	PanelStyleLoadLine(line, "chapter_stats_style_", &g_chapStatsSettings.style);
}

static void ChapStatsSettingsReset() {
	g_chapStatsSettings = {};
}

static const SkeetoSettingsField kChapStatsFields[] = {
	SkeetoField("chapter_stats", g_chapStatsSettings.enabled),
	SkeetoField("chapter_stats_rows", g_chapStatsSettings.maxRows).Normalize([](int v) -> int { return v <= 4 ? 4 : (v <= 8 ? 8 : (v <= 12 ? 12 : 16)); }),
	SkeetoField("chapter_stats_scale", g_chapStatsSettings.scale).Normalize([](int v) -> int { return HudClampScale(v); }),
	SkeetoField("chapter_stats_res_scale", g_chapStatsSettings.resScale),
	SkeetoField("chapter_stats_view", g_chapStatsSettings.view).Normalize([](int v) -> int { return (v <= 0) ? 0 : (v >= 2 ? 2 : 1); }),
	SkeetoField("chapter_stats_layout", g_chapStatsSettings.layout).Normalize([](int v) -> int { return (v >= 0 && v <= 4) ? v : 1; }),
	SkeetoField("chapter_stats_page_sec", g_chapStatsSettings.pageSec).Normalize([](int v) -> int { return (v <= 3) ? 3 : (v <= 4 ? 4 : (v <= 5 ? 5 : (v <= 6 ? 6 : 8))); }),
	SkeetoField("chapter_stats_score", g_chapStatsSettings.score),
	SkeetoField("chapter_stats_score_hud", g_chapStatsSettings.scoreHud),
	SkeetoField("chapter_stats_special", g_chapStatsSettings.special),
	SkeetoField("chapter_stats_alpha", g_chapStatsSettings.style.alpha).Clamp(60, 100),
	SkeetoField("chapter_stats_page_overview", g_chapStatsSettings.overview),
	SkeetoField("chapter_stats_page_kills", g_chapStatsSettings.kills),
	SkeetoField("chapter_stats_page_dmg", g_chapStatsSettings.damage),
	SkeetoField("chapter_stats_page_si", g_chapStatsSettings.specialInfected),
	SkeetoField("chapter_stats_page_team", g_chapStatsSettings.team),
	SkeetoField("chapter_stats_score_hud_abs", g_chapStatsSettings.scoreHudAbs),
	SkeetoField("chapter_stats_score_hud_offset_x", g_chapStatsSettings.scoreHudOffX),
	SkeetoField("chapter_stats_score_hud_offset_y", g_chapStatsSettings.scoreHudOffY),
	SkeetoField("chapter_stats_score_hud_scale", g_chapStatsSettings.scoreHudScale).Normalize([](int v) -> int { return HudClampScale(v); }),
	SkeetoCustomLines([](SkeetoSettingsSnapshot& out) { PanelStyleSave(out, "chapter_stats_style_", g_chapStatsSettings.style); }),
};

static void ChapStatsClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	PanelStyleVisitKeys("chapter_stats_style_", ctx, visit);
}

struct ChapStatsSettingsReg {
	ChapStatsSettingsReg() {
		SkeetoSettingsRegisterFields("chap_stats", kChapStatsFields, &ChapStatsStyleLoad, &ChapStatsSettingsReset, true, &ChapStatsClaims);
	}
};
static ChapStatsSettingsReg g_chapStatsSettingsReg;
