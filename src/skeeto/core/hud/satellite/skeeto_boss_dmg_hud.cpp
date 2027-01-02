#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_hud_text_fit.h"
#include "bus/helpers/skeeto_memread.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/world/skeeto_world_notice.h"
#include "bus/engine/skeeto_netvars.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_satellite_hud_entity.h"
#include "hud/satellite/skeeto_satellite_hud_paint.h"
#include "hud/satellite/skeeto_satellite_hud_shared.h"
#include "hud/world/skeeto_world_notice_boss.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/hud_status.generated.h"
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <climits>
#include <cstdio>
#include <cstring>
#include <cwchar>

bool g_optBossDmgBoardHud = false; // post tank_killed / witch_killed damage ranking

// Boss damage board: owns Tank/Witch damage baselines, listen-host
// contributions, the board rows, its layout state and Paint.

static SurfOwnedHudFont bossDmgBoardFontSlot;

// ---- BossDmgBoard: survivors' damage to the Tank/Witch that just died ---------
bool g_bossDmgBoardHudAbs = false;
int g_bossDmgBoardHudAlign = 1;
int g_bossDmgBoardHudOffX = 20;
int g_bossDmgBoardHudOffY = 180;
int g_bossDmgBoardHudFont = 18;
int g_bossDmgBoardHudScale = 100;
struct BossDmgSlot {
	int userid;
	int tank;
	int witch;
};
struct BossDmgRow {
	wchar_t name[32];
	int ent;
	int damage;
	bool local;
};
static constexpr int kBossDmgBoardMaxRows = 8;
static constexpr DWORD kBossDmgBoardShowMs = 10000u;
static constexpr DWORD kBossDmgBoardSettleMs = 300u; // let the last hit's netvar land
static BossDmgSlot g_bossDmgPrev[33]{};
static bool g_bossDmgBaseValid = false;
static DWORD g_bossDmgBaseRetryAt = 0;
static DWORD g_bossDmgBaseNotBefore = 0;
static BossDmgRow g_bossDmgRows[kBossDmgBoardMaxRows]{};
static int g_bossDmgRowCount = 0;
static bool g_bossDmgRowsTank = true;
static DWORD g_bossDmgRowsUntil = 0;
static std::atomic<DWORD> g_bossDmgTankKillAt{0};
static std::atomic<DWORD> g_bossDmgWitchKillAt{0};
static std::atomic<DWORD> g_bossDmgRoundStartAt{0};
static std::atomic<int> g_listenBossKilled[2]{};
struct ListenBossDmg {
	int boss;
	bool tank;
	unsigned epoch;
	bool complete;
	struct Contribution { int userId; int damage; } rows[32];
};
static ListenBossDmg g_listenBossDmg[8]{}; // Paint only

static ListenBossDmg* FindListenBoss(bool tank, int boss) {
	if (boss <= 0) return nullptr;
	const unsigned epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	for (auto& record : g_listenBossDmg) {
		if (record.epoch == epoch && record.boss == boss && record.tank == tank) return &record;
	}
	return nullptr;
}

void BossDmgBoardListenInvalidate() {
	for (auto& record : g_listenBossDmg) record = {};
}

void BossDmgBoardListenSpawn(bool tank, int boss) {
	if (!BossDmgBoardListenWanted()) return;
	if (auto* record = FindListenBoss(tank, boss)) {
		*record = {boss, tank, record->epoch, true, {}};
		return;
	}
	const unsigned epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	for (auto& record : g_listenBossDmg) {
		if (!record.boss || record.epoch != epoch) {
			record = {boss, tank, epoch, true, {}};
			return;
		}
	}
}

void BossDmgBoardListenDamage(bool tank, int boss, int attacker, int attackerUserId, int damage) {
	auto* record = FindListenBoss(tank, boss);
	if (!record || !record->complete) return;
	int team = 0;
	if (attacker <= 0 || !EntRead(EntGet(attacker), g_offTeam, &team)) {
		record->complete = false;
		return;
	}
	if (team != 2) return;
	for (auto& row : record->rows) {
		if (!row.userId || row.userId == attackerUserId) {
			row.userId = attackerUserId;
			row.damage += (std::min)(damage, INT_MAX - row.damage);
			return;
		}
	}
	record->complete = false;
}

void BossDmgBoardResetPos() {
	g_bossDmgBoardHudAlign = 1;
	g_bossDmgBoardHudOffX = 20;
	g_bossDmgBoardHudOffY = 180;
	g_bossDmgBoardHudAbs = false;
}

void BossDmgBoardNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_bossDmgBoardHudAbs, &g_bossDmgBoardHudOffX, &g_bossDmgBoardHudOffY,
		g_bossDmgBoardHudAlign, dx, dy);
}

void BossDmgBoardClamp() {
	NewHudClampLayout(g_bossDmgBoardHudAbs, &g_bossDmgBoardHudAlign, &g_bossDmgBoardHudOffX,
		&g_bossDmgBoardHudOffY, &g_bossDmgBoardHudFont, &g_bossDmgBoardHudScale);
}

void BossDmgBoardClear() {
	memset(g_bossDmgPrev, 0, sizeof(g_bossDmgPrev));
	memset(g_bossDmgRows, 0, sizeof(g_bossDmgRows));
	g_bossDmgBaseValid = false;
	g_bossDmgBaseRetryAt = 0;
	g_bossDmgBaseNotBefore = 0;
	g_bossDmgRowCount = 0;
	g_bossDmgRowsUntil = 0;
	g_bossDmgTankKillAt.store(0, std::memory_order_relaxed);
	g_bossDmgWitchKillAt.store(0, std::memory_order_relaxed);
	g_bossDmgRoundStartAt.store(0, std::memory_order_relaxed);
	for (auto& token : g_listenBossKilled) token.store(0, std::memory_order_relaxed);
	BossDmgBoardListenInvalidate();
}

static DWORD BossDmgStamp() {
	const DWORD now = GetTickCount();
	return now ? now : 1u;
}

static bool BossDmgTrackingWanted() {
	return g_optBossDmgBoardHud || g_optWorldTankKill || g_optWorldWitchKill;
}

bool BossDmgBoardListenWanted() { return BossDmgTrackingWanted(); }

void BossDmgBoardOnTankKilled(int userId) {
	if (g_optBossDmgBoardHud || g_optWorldTankKill) {
		if (userId > 0 && ListenIsHost()) g_listenBossKilled[0].store(userId, std::memory_order_relaxed);
		g_bossDmgTankKillAt.store(BossDmgStamp(), std::memory_order_relaxed);
	}
}

void BossDmgBoardOnWitchKilled(int entity) {
	if (g_optBossDmgBoardHud || g_optWorldWitchKill) {
		if (entity > 0 && ListenIsHost()) g_listenBossKilled[1].store(entity, std::memory_order_relaxed);
		g_bossDmgWitchKillAt.store(BossDmgStamp(), std::memory_order_relaxed);
	}
}

void BossDmgBoardOnRoundStart() {
	if (BossDmgTrackingWanted())
		g_bossDmgRoundStartAt.store(BossDmgStamp(), std::memory_order_relaxed);
}

// Reads one survivor's checkpoint totals. Returns false when the slot is not a
// readable survivor with a valid userid.
static bool BossDmgReadSurvivor(int ent, int* userid, int* tankDmg, int* witchDmg) {
	void* e = EntGet(ent);
	int team = 0;
	if (!TankTargetHudReadInt(e, g_offTeam, &team) || team != 2) return false;
	PlayerInfo pi{};
	if (!EngPlayerInfo(ent, &pi) || pi.userid <= 0) return false;
	int tank = 0, witch = 0;
	if (g_offCheckpointDamageToTank >= 0 && !TankTargetHudReadInt(e, g_offCheckpointDamageToTank, &tank))
		return false;
	if (g_offCheckpointDamageToWitch >= 0 && !TankTargetHudReadInt(e, g_offCheckpointDamageToWitch, &witch))
		return false;
	if (tank < 0 || tank > 1000000) tank = 0;
	if (witch < 0 || witch > 1000000) witch = 0;
	*userid = pi.userid;
	*tankDmg = tank;
	*witchDmg = witch;
	return true;
}

static void BossDmgCaptureBaseline() {
	BossDmgSlot next[33]{};
	for (int ent = 1; ent <= 32; ++ent) {
		int uid = 0, tank = 0, witch = 0;
		if (!BossDmgReadSurvivor(ent, &uid, &tank, &witch)) continue;
		next[ent] = { uid, tank, witch };
	}
	memcpy(g_bossDmgPrev, next, sizeof(next));
	g_bossDmgBaseValid = true;
}

// Deltas since the last baseline for the boss that just died, then prev = current.
// Returns the highest-damage survivor ent (0 if none); optionally fills the board HUD.
static int BossDmgBuildBoard(bool tank, DWORD now, bool fillBoard, ListenBossDmg* server) {
	BossDmgRow all[32]{};
	int total = 0;
	const int local = EngLocal();
	for (int ent = 1; ent <= 32; ++ent) {
		int uid = 0, tankDmg = 0, witchDmg = 0;
		if (!BossDmgReadSurvivor(ent, &uid, &tankDmg, &witchDmg)) continue;
		BossDmgSlot& prev = g_bossDmgPrev[ent];
		const bool known = g_bossDmgBaseValid && prev.userid == uid;
		const int cur = tank ? tankDmg : witchDmg;
		const int before = known ? (tank ? prev.tank : prev.witch) : 0;
		const int delta = cur - before;
		if (!known) { // new or replaced slot: track the other boss type from now on
			prev.userid = uid;
			if (tank) prev.witch = witchDmg; else prev.tank = tankDmg;
		}
		if (tank) prev.tank = cur; else prev.witch = cur;
		int damage = delta;
		if (server && server->complete) {
			damage = 0;
			for (const auto& item : server->rows) {
				if (item.userId == uid) { damage = item.damage; break; }
			}
		}
		if (damage <= 0) continue;
		BossDmgRow& row = all[total++];
		row.ent = ent;
		NewHudPlayerName(ent, row.name, (int)_countof(row.name));
		if (!row.name[0])
			wcsncpy_s(row.name, UiText(UiId::TankTargetHudFallbackName, L"队友"), _TRUNCATE);
		row.damage = damage;
		row.local = ent == local;
	}
	g_bossDmgBaseValid = true;
	// Top 8 by damage (insertion sort over <= 32 rows).
	for (int i = 1; i < total; ++i) {
		BossDmgRow key = all[i];
		int j = i - 1;
		for (; j >= 0 && all[j].damage < key.damage; --j) all[j + 1] = all[j];
		all[j + 1] = key;
	}
	// World trophy only on the true damage leader. Local #1 → no trophy (do not
	// promote #2). Killer fallback is suppressed by returning -1 in that case.
	int topEnt = 0;
	if (total > 0) {
		if (all[0].local || all[0].ent == local)
			topEnt = -1;
		else if (WorldNoticeSurvivorEnt(all[0].ent))
			topEnt = all[0].ent;
	}
	if (fillBoard) {
		int boardN = total;
		if (boardN > kBossDmgBoardMaxRows) boardN = kBossDmgBoardMaxRows;
		if (boardN > 0) {
			memset(g_bossDmgRows, 0, sizeof(g_bossDmgRows));
			memcpy(g_bossDmgRows, all, sizeof(BossDmgRow) * boardN);
			g_bossDmgRowCount = boardN;
			g_bossDmgRowsTank = tank;
			g_bossDmgRowsUntil = now + kBossDmgBoardShowMs;
		}
	}
	return topEnt;
}

void BossDmgBoardPump(DWORD now) {
	if (!BossDmgTrackingWanted() || !g_engine || !EngInGame() || EngDrawingLoading()) {
		if (g_bossDmgBaseValid || g_bossDmgRowCount) BossDmgBoardClear();
		return;
	}
	if (g_offTeam < 0 || (!ListenIsHost() && g_offCheckpointDamageToTank < 0 && g_offCheckpointDamageToWitch < 0)) return;
	if (g_bossDmgRoundStartAt.exchange(0, std::memory_order_relaxed)) {
		// round_start: totals restart; wait briefly for the new round's entities.
		g_bossDmgBaseValid = false;
		g_bossDmgRowCount = 0;
		g_bossDmgRowsUntil = 0;
		g_bossDmgTankKillAt.store(0, std::memory_order_relaxed);
		g_bossDmgWitchKillAt.store(0, std::memory_order_relaxed);
		WorldNoticeBossDmgClearTrophyState();
		g_bossDmgBaseNotBefore = now + 1500u;
	}
	if (!g_bossDmgBaseValid) {
		if (g_bossDmgBaseNotBefore && (LONG)(now - g_bossDmgBaseNotBefore) < 0) return;
		if (g_bossDmgBaseRetryAt && (LONG)(now - g_bossDmgBaseRetryAt) < 0) return;
		g_bossDmgBaseRetryAt = now + 250u;
		if (EngLocal() > 0 && EntReadable(EntGet(EngLocal())))
			BossDmgCaptureBaseline();
		return;
	}
	for (int pass = 0; pass < 2; ++pass) {
		const bool tank = pass == 0;
		std::atomic<DWORD>& stamp = tank ? g_bossDmgTankKillAt : g_bossDmgWitchKillAt;
		const DWORD at = stamp.load(std::memory_order_relaxed);
		if (!at) continue;
		const LONG age = (LONG)(now - at);
		if (age < (LONG)kBossDmgBoardSettleMs) continue;
		stamp.store(0, std::memory_order_relaxed);
		if (age > 5000) continue; // Paint was hidden for a while; skip stale kills
		const bool wantBoard = g_optBossDmgBoardHud;
		const bool wantTrophy = tank ? g_optWorldTankKill : g_optWorldWitchKill;
		if (!wantBoard && !wantTrophy) continue;
		const int token = g_listenBossKilled[pass].exchange(0, std::memory_order_relaxed);
		auto* exact = ListenIsHost() ? FindListenBoss(tank, token) : nullptr;
		const bool haveDamage = exact && exact->complete && exact->rows[0].userId;
		const int topEnt = BossDmgBuildBoard(tank, now, wantBoard, haveDamage ? exact : nullptr);
		if (exact) *exact = {};
		if (wantTrophy) {
			if (topEnt >= 0)
				WorldNoticeBossDmgApplyTrophy(tank, topEnt);
			else
				WorldNoticeBossDmgClearTrophyState();
		}
	}
}

void BossDmgBoardPaint() {
	const bool preview = HudMenuPage(kMenuPageBossDmgBoardHud)
		|| HudLayoutPeer(g_optBossDmgBoardHud, kMenuPageBossDmgBoardHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optBossDmgBoardHud, kMenuPageBossDmgBoardHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		BossDmgBoardClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	BossDmgBoardClamp();
	const DWORD now = GetTickCount();
	BossDmgRow previewRows[4]{};
	const BossDmgRow* rows = g_bossDmgRows;
	int count = 0;
	bool tank = true;
	if (preview) {
		static const int kDemoDmg[4] = { 1520, 980, 640, 210 };
		static const wchar_t* const kDemoName[4] = { L"Coach", L"Nick", L"Ellis", L"Rochelle" };
		for (int i = 0; i < 4; ++i) {
			wcsncpy_s(previewRows[i].name, kDemoName[i], _TRUNCATE);
			previewRows[i].damage = kDemoDmg[i];
			previewRows[i].local = i == 1;
		}
		rows = previewRows;
		count = 4;
	} else {
		BossDmgBoardPump(now);
		if (g_bossDmgRowCount > 0 && (LONG)(now - g_bossDmgRowsUntil) >= 0) {
			memset(g_bossDmgRows, 0, sizeof(g_bossDmgRows));
			g_bossDmgRowCount = 0;
		}
		count = g_bossDmgRowCount;
		tank = g_bossDmgRowsTank;
	}
	if (count <= 0) return;

	const int sc = g_bossDmgBoardHudScale;
	const unsigned long font = HudAcquireLayoutFont(HudScalePx(g_bossDmgBoardHudFont, sc), bossDmgBoardFontSlot, 750);
	if (!font) return;
	const int fontPx = bossDmgBoardFontSlot.linePx;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int padX = HudScalePx(12, sc), padY = HudScalePx(8, sc);
	const int textW = (std::max)(HudScalePx(280, sc), 12 * fontPx);
	const int titleH = fontPx + HudScalePx(5, sc);
	const int rowH = fontPx + HudScalePx(12, sc);
	const int barH = HudScalePx(3, sc);
	const int panelW = padX * 2 + textW;
	const int panelH = padY * 2 + titleH + HudScalePx(4, sc) + count * rowH;
	int x = 0, y = 0;
	HudFinalizePos(&g_bossDmgBoardHudAbs, &g_bossDmgBoardHudOffX, &g_bossDmgBoardHudOffY,
		g_bossDmgBoardHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = tank ? RGB(255, 158, 72) : RGB(255, 120, 190);
	skfinish::Plate(x, y, panelW, panelH, accent, 106);
	const int tx = x + padX;
	int ty = y + padY;
	SurfTextAt(font, tx, ty, tank ? RGB(255, 207, 151) : RGB(255, 170, 214),
		tank ? UiText(UiId::BossDmgBoardTitleTank, L"Tank 伤害榜")
			: UiText(UiId::BossDmgBoardTitleWitch, L"Witch 伤害榜"));
	ty += titleH + HudScalePx(4, sc);
	const int topDmg = rows[0].damage > 0 ? rows[0].damage : 1;
	const int lane = (std::max)(skfinish::DigitsWidth(fontPx, L"88"), SurfTextWFont(font, L"88")) + HudScalePx(8, sc);
	for (int i = 0; i < count; ++i) {
		wchar_t dmg[16]{};
		swprintf_s(dmg, _countof(dmg), L"%d", rows[i].damage);
		const int digitW = skfinish::DigitsWidth(fontPx, dmg);
		const int dmgW = (std::max)(digitW, SurfTextWFont(font, dmg));
		wchar_t rank[8]{}, name[32]{};
		swprintf_s(rank, L"%02d", i + 1);
		wcsncpy_s(name, rows[i].name, _TRUNCATE);
		const int budget = textW - lane - dmgW - HudScalePx(10, sc);
		hud_text::FitText(name, budget, [font](const wchar_t* text) { return SurfTextWFont(font, text); });
		const COLORREF ink = rows[i].local ? RGB(255, 222, 133) : RGB(243, 242, 234);
		const COLORREF bar = rows[i].local ? RGB(255, 193, 84) : RGB(93, 211, 222);
		const COLORREF place = i == 0 ? accent : RGB(167, 188, 203);
		if (!skfinish::Digits(tx, ty, fontPx, place, rank))
			SurfTextAt(font, tx, ty, place, rank);
		SurfTextAt(font, tx + lane, ty, ink, name);
		if (!skfinish::Digits(tx + textW - digitW, ty, fontPx, ink, dmg))
			SurfTextAt(font, tx + textW - SurfTextWFont(font, dmg), ty, ink, dmg);
		const int barY = ty + fontPx + HudScalePx(3, sc);
		skfinish::Meter(tx + lane, barY, textW - lane, barH, float(rows[i].damage) / topDmg, bar);
		ty += rowH;
	}
}
