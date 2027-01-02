#include "tab/skeeto_tab_board_state.h"

#include "bus/skeeto_host.h"
#include "hud/shared/skeeto_hud_layout.h"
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

static void TabBoardEnabledSave(SkeetoSettingsSnapshot& out) {
	out.Print("tab_board=%d\n", TabBoardEnabled() ? 1 : 0);
}

static void TabBoardDoubleTapSave(SkeetoSettingsSnapshot& out) {
	out.Print("tab_board_double_ms=%d\n", TabBoardDoubleTapMs());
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
	// Steps of ten start at 85 after reset and at 60/100 after hitting a bound.
	SkeetoField("tab_board_alpha", g_display.style.alpha).Clamp(60, 100).Normalize([](int v) { return v / 5 * 5; }),
	SkeetoCustomLines(&TabBoardDoubleTapSave),
	SkeetoField("tab_board_si_status", g_display.showSpecialStatus),
	SkeetoField("tab_board_primary", g_display.showPrimary),
	SkeetoField("tab_board_secondary", g_display.showSecondary),
	// The local 2.3.8 installer used these names. Save only the dev keys.
	SkeetoField("tab_board_show_primary", g_display.showPrimary).Alias(),
	SkeetoField("tab_board_show_secondary", g_display.showSecondary).Alias(),
	SkeetoField("tab_board_max_rows", g_display.maxRows).Normalize([](int v) -> int { return v <= 8 ? 8 : (v <= 12 ? 12 : (v <= 16 ? 16 : (v <= 24 ? 24 : 32))); }),
	SkeetoCustomLines([](SkeetoSettingsSnapshot& out) { PanelStyleSave(out, "tab_board_style_", g_display.style); }),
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
// The human and SurvivorBot own separate checkpoint counters. Carry only
// progress made while this bot was confirmed as the human's idle replacement.
struct TabKillCounter {
	int personal = 0, base = 0, carried = 0;
	int idleStart = 0, lastBot = -1, gained = 0, events = 0;

	int Total() const {
		// A server can mirror the same kills on the human while idle or at takeover.
		const int idleTotal = idleStart + (events > gained ? events : gained);
		return carried + (personal > idleTotal ? personal : idleTotal);
	}

	void ChangeBot(bool idle) {
		carried = Total() - personal;
		idleStart = idle ? personal : 0;
		lastBot = -1;
		gained = events = 0;
	}

	void Sample(int raw, bool first) {
		if ((first && g_tbCkptSubtractBase) || raw < base) base = raw;
		personal = raw - base;
		if (personal < idleStart) idleStart = personal;
	}

	void ObserveBot(int raw, bool useTotals) {
		// Event delivery and replication can arrive in either order. Neither
		// the event count nor a counter reset establishes a previous raw value.
		if (lastBot < 0) lastBot = useTotals ? 0 : raw;
		if (raw > lastBot) gained += raw - lastBot;
		lastBot = raw;
	}
};

struct TabKillRec {
	int userid, sk, idleBot;
	bool ckptArmed;
	TabKillCounter ci, si;

	void ChangeBot(int bot) {
		if (idleBot == bot) return;
		ci.ChangeBot(bot != 0);
		si.ChangeBot(bot != 0);
		idleBot = bot;
	}
};
static TabKillRec g_tbKills[64];
static int g_tbKillN = 0;

void TabBoardKillsClear() { g_tbKillN = 0; }

static TabKillRec* TabKills(int uid, bool create) {
	if (uid <= 0) return nullptr;
	for (int i = 0; i < g_tbKillN; ++i)
		if (g_tbKills[i].userid == uid) return &g_tbKills[i];
	if (!create) return nullptr;
	int slot = g_tbKillN;
	if (slot == 64) {
		// Zero samples arm the wipe baseline, but should never crowd out kills.
		for (slot = 0; slot < 64; ++slot) {
			const auto& old = g_tbKills[slot];
			if (!old.idleBot && !old.sk && !old.ci.Total() && !old.si.Total()) break;
		}
		if (slot == 64) return nullptr;
	} else ++g_tbKillN;
	auto& rec = g_tbKills[slot];
	rec = {};
	rec.userid = uid;
	return &rec;
}

// Event-only fallback when the checkpoint fields are unavailable.
void TabBoardRecordKill(int uid, int kind) {
	auto* rec = TabKills(uid, true);
	if (!rec) return;
	if (kind == 1) ++rec->si.personal;
	else if (kind == 2) ++rec->sk;
	else ++rec->ci.personal;
}

void TabBoardIdleSpecialKill(int owner, int bot) {
	if (auto* rec = TabKills(owner, true)) {
		rec->ChangeBot(bot);
		++rec->si.events;
	}
}

void TabBoardUndoCommonKill(int uid) {
	auto* rec = TabKills(uid, false);
	if (rec && rec->ci.personal > 0) --rec->ci.personal;
}

void TabBoardKillsFor(int uid, int* ci, int* si, int* sk) {
	const auto* rec = TabKills(uid, false);
	*ci = rec ? rec->ci.Total() : 0;
	*si = rec ? rec->si.Total() : 0;
	*sk = rec ? rec->sk : 0;
}

void TabBoardResetCheckpointKills(bool subtractBase) {
	TabBoardKillsClear();
	g_tbCkptSubtractBase = subtractBase;
}

void TabBoardSampleCheckpointKills(int uid, int ci, int si, int bot, int botCi, int botSi) {
	auto* rec = TabKills(uid, true);
	if (!rec) return;
	const bool first = !rec->ckptArmed;
	rec->ckptArmed = true;
	rec->ci.Sample(ci, first);
	rec->si.Sample(si, first);
	rec->ChangeBot(bot);
	if (!bot) return;
	// An event can create the idle record before we have seen its owner.
	if (first) {
		rec->ci.idleStart = rec->ci.personal;
		rec->si.idleStart = rec->si.personal;
	}
	const bool useTotals = !(first && g_tbCkptSubtractBase) && ci == 0 && si == 0
		&& !rec->ci.carried && !rec->si.carried;
	rec->ci.ObserveBot(botCi, useTotals);
	rec->si.ObserveBot(botSi, useTotals);
}
