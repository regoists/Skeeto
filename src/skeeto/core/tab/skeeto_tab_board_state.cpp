#include "tab/skeeto_tab_board_state.h"

#include "bus/skeeto_host.h"
#include "settings/skeeto_settings_registry.h"
#include "tab/skeeto_tab_input.h"

#include <cstdio>

static constexpr TabBoardDisplaySettings kDisplayDefaults{
	100, true, true, 16, {0, 85, 0, 0, 1, true, 12, 15, 21, PanelTheme::Beat}
};
static TabBoardDisplaySettings g_display = kDisplayDefaults;
static bool g_tbCkptSubtractBase = false;

TabBoardDisplaySettings& TabBoardDisplay() { return g_display; }
const PanelStyle& TabBoardDefaultStyle() { return kDisplayDefaults.style; }

static void TabBoardEnabledSave(FILE* f) {
	fprintf(f, "tab_board=%d\n", TabBoardEnabled() ? 1 : 0);
}

static void TabBoardDoubleTapSave(FILE* f) {
	fprintf(f, "tab_board_double_ms=%d\n", TabBoardDoubleTapMs());
}

// Input bindings and the shared panel style keep their own parsers.
static void TabBoardCustomLoad(const char* key, const char* value) {
	if (strncmp(key, "tab_board", 9) != 0) return;
	char line[384];
	const int n = snprintf(line, sizeof(line), "%s=%s", key, value);
	if (n <= 0 || n >= (int)sizeof(line)) return;
	if (!TabBoardLoadInputSetting(line))
		PanelStyleLoadLine(line, "tab_board_style_", &g_display.style);
}

static void TabBoardSettingsReset() {
	TabBoardResetInputDefaults();
	g_display = kDisplayDefaults;
}

static const SkeetoSettingsField kTabBoardFields[] = {
	SkeetoCustomLines(&TabBoardEnabledSave),
	SkeetoField("tab_board_scale", g_display.scale).Normalize([](int v) -> int { return HudClampScale(v); }),
	SkeetoField("tab_board_res_scale", g_display.resolutionScale),
	SkeetoField("tab_board_alpha", g_display.style.alpha).Normalize([](int v) -> int { return v < 60 ? 60 : (v > 100 ? 100 : (v / 10) * 10); }),
	SkeetoCustomLines(&TabBoardDoubleTapSave),
	SkeetoField("tab_board_si_status", g_display.showSpecialStatus),
	SkeetoField("tab_board_max_rows", g_display.maxRows).Normalize([](int v) -> int { return v <= 8 ? 8 : (v <= 12 ? 12 : (v <= 16 ? 16 : (v <= 24 ? 24 : 32))); }),
	SkeetoCustomLines([](FILE* f) { PanelStyleSave(f, "tab_board_style_", g_display.style); }),
};

static void TabBoardClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	visit(ctx, "tab_board");
	visit(ctx, "tab_board_double_ms");
	PanelStyleVisitKeys("tab_board_style_", ctx, visit);
}

struct TabBoardSettingsReg {
	TabBoardSettingsReg() {
		SkeetoSettingsRegisterFields("tab_board", kTabBoardFields, &TabBoardCustomLoad, &TabBoardSettingsReset, true, &TabBoardClaims);
	}
};
static TabBoardSettingsReg g_tabBoardSettingsReg;
struct TabKillRec { int userid; int ci; int si; int sk; int ciBase; int siBase; bool ckptArmed; };
static TabKillRec g_tbKills[64];
static int g_tbKillN = 0;

void TabBoardKillsClear() { g_tbKillN = 0; }
// kind: 0 common, 1 special, 2 survivor (killed by an infected player)
void TabBoardRecordKill(int uid, int kind) {
	if (uid <= 0) return;
	int n = g_tbKillN;
	if (n < 0 || n > 64) n = 0;
	int i = 0;
	for (; i < n; ++i)
		if (g_tbKills[i].userid == uid) break;
	if (i == n) {
		if (n >= 64) return;
		g_tbKills[n] = TabKillRec{ uid, 0, 0, 0, 0, 0, false };
		g_tbKillN = n + 1;
	}
	if (kind == 1) ++g_tbKills[i].si;
	else if (kind == 2) ++g_tbKills[i].sk;
	else ++g_tbKills[i].ci;
}

void TabBoardUndoCommonKill(int uid) {
	if (uid <= 0) return;
	int n = g_tbKillN;
	if (n < 0 || n > 64) n = 0;
	for (int i = 0; i < n; ++i) {
		if (g_tbKills[i].userid != uid) continue;
		if (g_tbKills[i].ci > 0) --g_tbKills[i].ci;
		return;
	}
}

void TabBoardKillsFor(int uid, int* ci, int* si, int* sk) {
	*ci = 0;
	*si = 0;
	*sk = 0;
	int n = g_tbKillN;
	if (n < 0 || n > 64) n = 0;
	for (int i = 0; i < n; ++i) {
		if (g_tbKills[i].userid == uid) {
			*ci = g_tbKills[i].ci;
			*si = g_tbKills[i].si;
			*sk = g_tbKills[i].sk;
			return;
		}
	}
}

void TabBoardResetCheckpointKills(bool subtractBase) {
	TabBoardKillsClear();
	g_tbCkptSubtractBase = subtractBase;
}

void TabBoardSampleCheckpointKills(int uid, int ci, int si) {
	int n = g_tbKillN;
	if (n < 0 || n > 64) n = 0;
	int slot = -1;
	for (int j = 0; j < n; ++j) {
		if (g_tbKills[j].userid == uid) { slot = j; break; }
	}
	if (slot < 0) {
		if (n >= 64 || (ci <= 0 && si <= 0)) return;
		g_tbKills[n] = TabKillRec{ uid, 0, 0, 0, 0, 0, false };
		slot = n;
		g_tbKillN = n + 1;
	}
	TabKillRec& rec = g_tbKills[slot];
	if (!rec.ckptArmed) {
		if (g_tbCkptSubtractBase) {
			rec.ciBase = ci;
			rec.siBase = si;
		} else {
			rec.ciBase = 0;
			rec.siBase = 0;
		}
		rec.ckptArmed = true;
	} else if (ci < rec.ciBase || si < rec.siBase) {
		// Engine dropped leftover totals mid-attempt — rebase independently.
		if (ci < rec.ciBase) rec.ciBase = ci;
		if (si < rec.siBase) rec.siBase = si;
	}
	rec.ci = ci - rec.ciBase;
	rec.si = si - rec.siBase;
}
