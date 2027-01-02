#include "clientux/system/skeeto_bot_names.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/team/skeeto_team_hud_fonts.h"
#include "hud/team/skeeto_team_card_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/combat/skeeto_checkpoint_damage.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/shared/skeeto_boss_skin.h"
#include "hud/shared/skeeto_hud_text_fit.h"
#include "hud/skeeto_infected_portrait.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "hud/satellite/skeeto_hud.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include <algorithm>
#include <climits>
#include "settings/skeeto_cap_hud_settings.h"
#include "hud/satellite/skeeto_satellite_hud_entity.h"
#include "hud/satellite/skeeto_satellite_hud_paint.h"
#include "hud/satellite/skeeto_satellite_hud_shared.h"
#include "bus/helpers/skeeto_memread.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/skeeto_runtime.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include <cstdio>

static SurfOwnedHudFont damageSourceHudFontSlot;
static SurfOwnedHudFont friendlyFireHudFontSlot;
static SurfOwnedHudFont tankTargetHudFontSlot;
static SurfOwnedHudFont siAggroHudFontSlot;
static SurfOwnedHudFont witchRageHudFontSlot;
static SurfOwnedHudFont witchHpHudFontSlot;
static SurfOwnedHudFont igniteHudFontSlot;

// Screen satellite HUDs (default off).

bool g_optTankTargetHud = false; // client-side Tank m_lookatPlayer target HUD
bool g_optDamageSourceHud = false;
bool g_optFriendlyFireHud = false;
bool g_optSiAggroHud = false;      // SI m_lookatPlayer == local player
bool g_optWitchRageHud = false;    // Witch m_rage / m_wanderRage
bool g_optWitchHpHud = false;      // Witch checkpoint damage estimate HUD
bool g_optIgniteHud = false;       // zombie_ignited on Witch / Tank toast
int g_damageSourceHudMode = 0; // 0=teammates, 1=all sources
int g_tankTargetHudAlign = 4;
int g_tankTargetHudOffX = 0;
int g_tankTargetHudOffY = 48;
int g_tankTargetHudFont = 20;
int g_tankTargetHudScale = 100;
bool g_tankTargetHudAbs = false;
struct TankTargetHudRow {
	wchar_t targetName[24];
	bool localTarget;
};
static constexpr int kTankTargetHudMaxRows = 4;
static TankTargetHudRow g_tankTargetHudRows[kTankTargetHudMaxRows]{};
static int g_tankTargetHudRowCount = 0;
static DWORD g_tankTargetHudNextSampleAt = 0;
bool g_damageSourceHudAbs = false;
int g_damageSourceHudAlign = 1;
int g_damageSourceHudOffX = 20;
int g_damageSourceHudOffY = 64;
int g_damageSourceHudFont = 18;
int g_damageSourceHudScale = 100;
static constexpr int kDamageSourceHudMaxRows = 5;
struct DamageSourceHudRow {
	int attackerEnt;
	int damage;
	DWORD until;
	wchar_t name[32];
};
static DamageSourceHudRow g_damageSourceHudRows[kDamageSourceHudMaxRows]{};
bool g_friendlyFireHudAll = false;
bool g_optFriendlyFireReverseCompat = false;
bool g_friendlyFireHudAbs = false;
int g_friendlyFireHudAlign = 1;
int g_friendlyFireHudOffX = 20;
int g_friendlyFireHudOffY = 96;
int g_friendlyFireHudFont = 18;
int g_friendlyFireHudScale = 100;
static constexpr int kFriendlyFireHudMaxRows = 4;
struct FriendlyFireHudRow {
	int attackerId, victimId;
	int damage;
	DWORD lastHit;
	wchar_t attacker[32], victim[32];
};
static FriendlyFireHudRow g_friendlyFireHudRows[kFriendlyFireHudMaxRows]{};

void StatusHudNameId(wchar_t* out, int outN, const wchar_t* name, int uid, bool showUid) {
	if (!out || outN <= 0) return;
	const wchar_t* n = (name && name[0]) ? name : L"?";
	if (showUid && uid > 0) swprintf_s(out, outN, L"%s（%d）", n, uid);
	else swprintf_s(out, outN, L"%s", n);
}

void TankTargetHudResetPos() {
	g_tankTargetHudAlign = 4;
	g_tankTargetHudOffX = 0;
	g_tankTargetHudOffY = 48;
	g_tankTargetHudAbs = false;
}

void DamageSourceHudResetPos() {
	g_damageSourceHudAlign = 1;
	g_damageSourceHudOffX = 20;
	g_damageSourceHudOffY = 64;
	g_damageSourceHudAbs = false;
}

void DamageSourceHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_damageSourceHudAbs, &g_damageSourceHudOffX,
		&g_damageSourceHudOffY, g_damageSourceHudAlign, dx, dy);
}

void DamageSourceHudClamp() {
	if (g_damageSourceHudMode != 0 && g_damageSourceHudMode != 1) g_damageSourceHudMode = 0;
	if (g_damageSourceHudAlign < 0 || g_damageSourceHudAlign > 5) g_damageSourceHudAlign = 1;
	g_damageSourceHudScale = HudClampScale(g_damageSourceHudScale);
	HudClampFont(&g_damageSourceHudFont);
	if (g_damageSourceHudAbs) {
		if (g_damageSourceHudOffX < 0) g_damageSourceHudOffX = 0;
		if (g_damageSourceHudOffX > 7680) g_damageSourceHudOffX = 7680;
		if (g_damageSourceHudOffY < 0) g_damageSourceHudOffY = 0;
		if (g_damageSourceHudOffY > 4320) g_damageSourceHudOffY = 4320;
	} else {
		if (g_damageSourceHudOffX < -400) g_damageSourceHudOffX = -400;
		if (g_damageSourceHudOffX > 600) g_damageSourceHudOffX = 600;
		if (g_damageSourceHudOffY < -400) g_damageSourceHudOffY = -400;
		if (g_damageSourceHudOffY > 600) g_damageSourceHudOffY = 600;
	}
}

void DamageSourceHudClear() {
	memset(g_damageSourceHudRows, 0, sizeof(g_damageSourceHudRows));
}

static void DamageSourceHudResolveName(int attackerEnt, wchar_t* out, size_t cap) {
	if (!out || cap <= 0) return;
	NewHudPlayerName(attackerEnt, out, (int)cap);
	if (out[0]) return;
	const char* className = attackerEnt > 0 && attackerEnt < 2048
		? EntNetClassName(attackerEnt) : nullptr;
	const wchar_t* fallback = UiText(UiId::DamageSourceHudEnvironment, L"环境 / 未知来源");
	if (className && (!_stricmp(className, "Infected") || !_stricmp(className, "C_Infected")))
		fallback = UiText(UiId::DamageSourceHudCommon, L"普通感染者");
	else if (attackerEnt > 0 && attackerEnt <= 64 && g_offTeam >= 0 && g_offZombieClass >= 0) {
		void* attacker = EntGet(attackerEnt);
		int team = 0, zombieClass = 0;
		if (TankTargetHudReadInt(attacker, g_offTeam, &team) && team == 3
			&& TankTargetHudReadInt(attacker, g_offZombieClass, &zombieClass)) {
			switch (zombieClass) {
			case 1: fallback = UiText(UiId::TabBoardZcSmoker, L"Smoker"); break;
			case 2: fallback = UiText(UiId::TabBoardZcBoomer, L"Boomer"); break;
			case 3: fallback = UiText(UiId::TabBoardZcHunter, L"Hunter"); break;
			case 4: fallback = UiText(UiId::TabBoardZcSpitter, L"Spitter"); break;
			case 5: fallback = UiText(UiId::TabBoardZcJockey, L"Jockey"); break;
			case 6: fallback = UiText(UiId::TabBoardZcCharger, L"Charger"); break;
			case 8: fallback = L"Tank"; break;
			}
		}
	}
	else if (className && (!_stricmp(className, "Witch") || !_stricmp(className, "C_Witch")))
		fallback = L"Witch";
	else if (className && (!_stricmp(className, "Tank") || !_stricmp(className, "CTank")))
		fallback = L"Tank";
	wcsncpy_s(out, cap, fallback, _TRUNCATE);
}

void DamageSourceHudOnEvent(int attackerEnt, int damage) {
	if (!g_optDamageSourceHud || damage <= 0) return;
	const DWORD now = GetTickCount();
	wchar_t name[32]{};
	DamageSourceHudResolveName(attackerEnt, name, _countof(name));
	int slot = -1;
	for (int i = 0; i < kDamageSourceHudMaxRows; ++i) {
		DamageSourceHudRow& row = g_damageSourceHudRows[i];
		if (row.until > now && row.attackerEnt == attackerEnt && !wcscmp(row.name, name)) {
			slot = i;
			break;
		}
		if (slot < 0 && row.until <= now) slot = i;
	}
	if (slot < 0) {
		slot = 0;
		for (int i = 1; i < kDamageSourceHudMaxRows; ++i)
			if (g_damageSourceHudRows[i].until < g_damageSourceHudRows[slot].until) slot = i;
	}
	DamageSourceHudRow& row = g_damageSourceHudRows[slot];
	if (row.attackerEnt != attackerEnt || wcscmp(row.name, name) || row.until <= now) {
		row = {};
		row.attackerEnt = attackerEnt;
		wcsncpy_s(row.name, name, _TRUNCATE);
	}
	if (damage > 0x7fffffff - row.damage) row.damage = 0x7fffffff;
	else row.damage += damage;
	row.until = now + 3000u;
}

static void FitCombatLabel(unsigned long font, wchar_t* name, int budget);

void DamageSourceHudPaint() {
	// Demo rows for own page AND peer layout preview (see HudLayoutSubPage rules).
	const bool preview = HudMenuPage(kMenuPageDamageSourceHud)
		|| HudLayoutPeer(g_optDamageSourceHud, kMenuPageDamageSourceHud);
	if (!HudWantsDraw(g_optDamageSourceHud, kMenuPageDamageSourceHud)) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		DamageSourceHudClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	DamageSourceHudClamp();
	const int sc = g_damageSourceHudScale;
	const unsigned long font = HudAcquireLayoutFont(HudScalePx(g_damageSourceHudFont, sc), damageSourceHudFontSlot, 750);
	if (!font) return;
	const int fontPx = damageSourceHudFontSlot.linePx;
	const DWORD now = GetTickCount();
	DamageSourceHudRow previewRow{};
	if (preview) {
		previewRow.attackerEnt = 2;
		previewRow.damage = 12;
		previewRow.until = now + 1;
		wcsncpy_s(previewRow.name, UiText(UiId::DamageSourceHudPreviewName, L"Coach"), _TRUNCATE);
	}
	const DamageSourceHudRow* rows = preview ? &previewRow : g_damageSourceHudRows;
	int count = preview ? 1 : 0;
	if (!preview) {
		for (int i = 0; i < kDamageSourceHudMaxRows; ++i) {
			if (rows[i].until && now >= rows[i].until) g_damageSourceHudRows[i] = {};
			else if (rows[i].until) ++count;
		}
	}
	if (count <= 0) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int padX = HudScalePx(12, sc), padY = HudScalePx(8, sc);
	const int textW = (std::max)(HudScalePx(260, sc), 10 * fontPx);
	const int titleH = fontPx + HudScalePx(5, sc), rowH = fontPx + HudScalePx(6, sc);
	const int panelW = padX * 2 + textW, panelH = padY * 2 + titleH + 4 + count * rowH;
	int x = 0, y = 0;
	HudFinalizePos(&g_damageSourceHudAbs, &g_damageSourceHudOffX, &g_damageSourceHudOffY,
		g_damageSourceHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 76, 66);
	skfinish::Plate(x, y, panelW, panelH, accent, 105);
	const int tx = x + padX;
	int ty = y + padY;
	SurfTextAt(font, tx, ty, RGB(255, 145, 132), UiText(UiId::DamageSourceHudTitle, L"伤害来源"));
	ty += titleH + 4;
	for (int i = 0; i < (preview ? 1 : kDamageSourceHudMaxRows); ++i) {
		const DamageSourceHudRow& row = rows[i];
		if (!row.until) continue;
		wchar_t name[32]{}, damage[40]{};
		wcsncpy_s(name, row.name, _TRUNCATE);
		swprintf_s(damage, UiText(UiId::DamageSourceHudRow, L"%s  -%d HP"), L"", row.damage);
		const int rightX = tx + textW - SurfTextWFont(font, damage);
		FitCombatLabel(font, name, rightX - tx);
		SurfTextAt(font, tx, ty, RGB(242, 244, 248), name);
		SurfTextAt(font, rightX, ty, RGB(255, 132, 111), damage);
		ty += rowH;
	}
}

void FriendlyFireHudResetPos() {
	g_friendlyFireHudAlign = 1;
	g_friendlyFireHudOffX = 20;
	g_friendlyFireHudOffY = 96;
	g_friendlyFireHudAbs = false;
}

void FriendlyFireHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_friendlyFireHudAbs, &g_friendlyFireHudOffX,
		&g_friendlyFireHudOffY, g_friendlyFireHudAlign, dx, dy);
}

void FriendlyFireHudClamp() {
	if (g_friendlyFireHudAlign < 0 || g_friendlyFireHudAlign > 5) g_friendlyFireHudAlign = 1;
	g_friendlyFireHudScale = HudClampScale(g_friendlyFireHudScale);
	HudClampFont(&g_friendlyFireHudFont);
	if (g_friendlyFireHudAbs) {
		if (g_friendlyFireHudOffX < 0) g_friendlyFireHudOffX = 0;
		if (g_friendlyFireHudOffX > 7680) g_friendlyFireHudOffX = 7680;
		if (g_friendlyFireHudOffY < 0) g_friendlyFireHudOffY = 0;
		if (g_friendlyFireHudOffY > 4320) g_friendlyFireHudOffY = 4320;
	} else {
		if (g_friendlyFireHudOffX < -400) g_friendlyFireHudOffX = -400;
		if (g_friendlyFireHudOffX > 600) g_friendlyFireHudOffX = 600;
		if (g_friendlyFireHudOffY < -400) g_friendlyFireHudOffY = -400;
		if (g_friendlyFireHudOffY > 600) g_friendlyFireHudOffY = 600;
	}
}

void FriendlyFireHudClear() {
	memset(g_friendlyFireHudRows, 0, sizeof(g_friendlyFireHudRows));
}

static bool FriendlyFireName(const PlayerInfo& player, wchar_t (&name)[32]) {
	if (PlayerInfoIsBot(player) && BotNameCopyDisplayForUser(player.userid, name, _countof(name))) return true;
	const int length = (int)strnlen_s(player.name, sizeof(player.name));
	return length > 0 && length < 32 && MultiByteToWideChar(CP_UTF8, 0, player.name, length, name, 31) > 0;
}

void FriendlyFireHudOnEvent(const PlayerInfo& attacker, const PlayerInfo& victim, bool localAttacker, int damage) {
	const DWORD now = GetTickCount();
	FriendlyFireHudRow* slot = &g_friendlyFireHudRows[0];
	for (auto& row : g_friendlyFireHudRows) {
		if (row.attackerId == attacker.userid && row.victimId == victim.userid) {
			if (now - row.lastHit < 450u) {
				row.damage = damage > INT_MAX - row.damage ? INT_MAX : row.damage + damage;
				row.lastHit = now;
				return;
			}
			slot = &row;
			break;
		}
		if (slot->damage && (!row.damage || now - row.lastHit > now - slot->lastHit))
			slot = &row;
	}
	FriendlyFireHudRow hit{};
	if (!FriendlyFireName(victim, hit.victim) || (!localAttacker && !FriendlyFireName(attacker, hit.attacker))) return;
	hit.attackerId = attacker.userid;
	hit.victimId = victim.userid;
	hit.lastHit = now;
	hit.damage = damage;
	*slot = hit;
}

// Reserve the damage suffix and verb first. Short names donate their unused
// space to the other player. Never cut a UTF-16 surrogate pair in half.
static void FitCombatLabel(unsigned long font, wchar_t* name, int budget) {
	if (SurfTextWFont(font, name) <= budget) return;
	int low = 0, high = (int)wcslen(name);
	while (low < high) {
		const int mid = (low + high + 1) / 2;
		const wchar_t saved = name[mid];
		name[mid] = 0;
		const int width = SurfTextWFont(font, name);
		name[mid] = saved;
		if (width <= budget) low = mid;
		else high = mid - 1;
	}
	if (low && IS_HIGH_SURROGATE(name[low - 1])) --low;
	name[low] = 0;
}

static void FriendlyFireFormatRow(const FriendlyFireHudRow& row, unsigned long font, int width, wchar_t (&line)[96]) {
	const bool peer = row.attacker[0] != 0;
	const wchar_t* format = peer ? UiText(UiId::FriendlyFireHudTeamRow, L"%s 黑了 %s  %d HP")
		: UiText(UiId::FriendlyFireHudRow, L"你黑了 %s  %d HP");
	auto formatLine = [&](const wchar_t* attacker, const wchar_t* victim) {
		if (peer) swprintf_s(line, _countof(line), format, attacker, victim, row.damage);
		else swprintf_s(line, _countof(line), format, victim, row.damage);
	};
	formatLine(row.attacker, row.victim);
	if (SurfTextWFont(font, line) <= width) return;
	formatLine(L"", L"");
	const int available = width - SurfTextWFont(font, line);
	wchar_t attacker[32], victim[32];
	wcscpy_s(attacker, row.attacker);
	wcscpy_s(victim, row.victim);
	int victimBudget = available;
	if (peer) {
		const int victimWidth = SurfTextWFont(font, victim);
		const int attackerBudget = available - (victimWidth < available / 2 ? victimWidth : available / 2);
		FitCombatLabel(font, attacker, attackerBudget);
		victimBudget -= SurfTextWFont(font, attacker);
	}
	FitCombatLabel(font, victim, victimBudget);
	formatLine(attacker, victim);
}

void FriendlyFireHudPaint() {
	// Demo rows for own page AND peer layout preview (see HudLayoutSubPage rules).
	const bool preview = HudMenuPage(kMenuPageFriendlyFireHud)
		|| HudLayoutPeer(g_optFriendlyFireHud, kMenuPageFriendlyFireHud);
	if (!HudWantsDraw(g_optFriendlyFireHud, kMenuPageFriendlyFireHud)) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		FriendlyFireHudClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	FriendlyFireHudClamp();
	const int sc = g_friendlyFireHudScale;
	const unsigned long font = HudAcquireLayoutFont(HudScalePx(g_friendlyFireHudFont, sc), friendlyFireHudFontSlot, 750);
	if (!font) return;
	const int fontPx = friendlyFireHudFontSlot.linePx;
	const DWORD now = GetTickCount();
	FriendlyFireHudRow previewRow{};
	if (preview) {
		previewRow.damage = 12;
		if (g_friendlyFireHudAll) wcscpy_s(previewRow.attacker, L"Nick");
		wcsncpy_s(previewRow.victim, UiText(UiId::FriendlyFireHudPreviewName, L"Coach"), _TRUNCATE);
	}
	const FriendlyFireHudRow* rows = preview ? &previewRow : g_friendlyFireHudRows;
	int count = preview ? 1 : 0;
	if (!preview) {
		for (int i = 0; i < kFriendlyFireHudMaxRows; ++i) {
			if (!rows[i].damage) continue;
			if (now - rows[i].lastHit >= 2200u) g_friendlyFireHudRows[i] = {};
			else ++count;
		}
	}
	if (count <= 0) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int padX = HudScalePx(12, sc), padY = HudScalePx(8, sc);
	const int preferred = (std::max)(HudScalePx(g_friendlyFireHudAll ? 390 : 300, sc), 15 * fontPx);
	const int textW = preferred < sw - padX * 2 ? preferred : sw - padX * 2;
	const int titleH = fontPx + HudScalePx(5, sc), rowH = fontPx + HudScalePx(6, sc);
	const int panelW = padX * 2 + textW, panelH = padY * 2 + titleH + 4 + count * rowH;
	int x = 0, y = 0;
	HudFinalizePos(&g_friendlyFireHudAbs, &g_friendlyFireHudOffX, &g_friendlyFireHudOffY,
		g_friendlyFireHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 190, 48);
	skfinish::Plate(x, y, panelW, panelH, accent, 105);
	const int tx = x + padX;
	int ty = y + padY;
	SurfTextAt(font, tx, ty, RGB(255, 205, 88), UiText(UiId::FriendlyFireHudTitle, L"黑枪伤害提示"));
	ty += titleH + 4;
	for (int i = 0; i < (preview ? 1 : kFriendlyFireHudMaxRows); ++i) {
		const FriendlyFireHudRow& row = rows[i];
		if (!row.damage) continue;
		wchar_t line[96]{};
		FriendlyFireFormatRow(row, font, textW - HudScalePx(4, sc), line);
		SurfTextAt(font, tx, ty, RGB(255, 239, 205), line);
		ty += rowH;
	}
}

static unsigned long g_capHudFontId = 0;
static int g_capHudFontTall = 0;
static unsigned long g_capHudFontSmId = 0;
static int g_capHudFontSmTall = 0;

void CapHudInvalidateFont() {
	g_capHudFontId = 0;
	g_capHudFontTall = 0;
	g_capHudFontSmId = 0;
	g_capHudFontSmTall = 0;
}

void CapHudEnsureFonts() {
	ClampCapHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	int sm = g_capHudSettings.font * 3 / 4;
	if (sm < 15) sm = 15;
	const int mainWant = HudFontPx(g_capHudSettings.font), smWant = HudFontPx(sm);
	if (!g_capHudFontId || g_capHudFontTall != mainWant) {
		static SurfOwnedHudFont captureFont;
		unsigned long f = SurfAcquireOwnedHudFont(captureFont, mainWant, 800, flags);
		if (f) { g_capHudFontId = f; g_capHudFontTall = mainWant; }
	}
	if (!g_capHudFontSmId || g_capHudFontSmTall != smWant) {
		static SurfOwnedHudFont captureSmallFont;
		unsigned long f = SurfAcquireOwnedHudFont(captureSmallFont, smWant, 650, kFontFlagAntiAlias | kFontFlagDropShadow);
		if (f) { g_capHudFontSmId = f; g_capHudFontSmTall = smWant; }
	}
}

static void AggressorPortrait(int x, int y, int size, int zombieClass) {
	const int id = HudBindInfectedPortrait(zombieClass);
	if (id >= 0) {
		SurfColor(255, 233, 215, 250);
		SurfDrawTextured(x, y, x + size, y + size, id);
	} else skfinish::Icon(skfinish::Mark::Focus, x, y, size, RGB(255, 151, 118));
}

void CapHudPaint() {
	const bool preview = HudMenuPage(23);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_capHudSettings.enabled, 23)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	CapHudEnsureFonts();
	if (!g_capHudFontId) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_capHudSettings.scale;

	struct Row { const TeamHudSlot* s; const wchar_t* verb; };
	Row rows[kTeamHudMax + 1]{};
	int n = 0;
	auto pushRow = [&](const TeamHudSlot& sl) {
		if (!sl.present || sl.dead || !sl.cap) return;
		if (n < kTeamHudMax + 1) rows[n++].s = &sl;
	};
	pushRow(g_teamHudLocal);
	for (int i = 0; i < kTeamHudMax; ++i)
		pushRow(g_teamHudSlots[i]);
	const bool fake = (preview || HudLayoutPeer(g_capHudSettings.enabled, 23)) && n == 0;
	const int shown = fake ? 4 : n;
	if (shown <= 0) return;
	TeamHudEnsurePortraitFont();

	const int padX = HudScalePx(12, sc);
	const int padY = HudScalePx(8, sc);
	const int icon = HudScalePx(36, sc);
	const int h1 = (std::max)(HudScalePx(g_capHudSettings.layoutFont, sc), g_capHudFontTall) + 2;
	const int h2 = (std::max)(HudScalePx(HudSmLayoutBase(g_capHudSettings.layoutFont), sc), g_capHudFontSmTall) + 2;
	const int rowH = (std::max)(icon, h1 + h2 + HudScalePx(4, sc));
	static constexpr int kPreviewCaps[] = {
		kTeamCapHunter, kTeamCapJockey, kTeamCapSmoker, kTeamCapChargerPummel
	};
	const int iconSpan = icon + padX;
	int verbW = 0;
	for (int r = 0; r < shown; ++r) {
		const TeamHudSlot* s = rows[r].s;
		rows[r].verb = fake ? TeamHudCapVerb(kPreviewCaps[r], false) : TeamHudCapVerb(s->cap, s->hanging);
		if (g_capHudFontSmId) verbW = (std::max)(verbW, SurfTextWFont(g_capHudFontSmId, rows[r].verb));
	}
	// The survivor and the exact pin always take precedence over the extra portrait.
	const int innerW = (std::max)(HudScalePx(360, sc), iconSpan + verbW);
	const bool showAttacker = innerW >= 2 * iconSpan + verbW;
	const int panelW = padX * 2 + innerW;
	const int rowBoxH = rowH + padY * 2;
	const int panelH = shown * rowBoxH + (shown - 1) * HudScalePx(8, sc);

	int x = 0, y = 0;
	HudFinalizePos(&g_capHudSettings.absolute, &g_capHudSettings.offsetX, &g_capHudSettings.offsetY, g_capHudSettings.align, sw, sh, panelW, panelH, &x, &y);
	const int tx = x + padX;
	int ty = y + padY;

	for (int r = 0; r < shown; ++r) {
		int cap = kTeamCapHunter;
		wchar_t who[40]{};
		if (fake) {
			static const wchar_t* kPreviewNames[4] = { L"Ellis", L"Rochelle", L"Nick", L"Coach" };
			cap = kPreviewCaps[r];
			swprintf_s(who, 40, L"%s", kPreviewNames[r]);
		} else {
			const TeamHudSlot& s = *rows[r].s;
			cap = s.cap;
			StatusHudNameId(who, 40, s.name, s.userid, false);
		}
		const COLORREF cc = CapHudColor(cap);
		skfinish::Plate(x, ty - padY, panelW, rowBoxH, cc, 108);
		const int iconX = tx;
		const int iconY = ty + (rowH - icon) / 2;
		TeamHudSlot faceSl{};
		if (fake) {
			static constexpr int characters[4] = {3, 1, 0, 2}; // Ellis, Rochelle, Nick, Coach
			faceSl.character = characters[r];
			faceSl.cap = cap;
		} else {
			faceSl = *rows[r].s;
		}
		TeamHudPaintFaceAt(faceSl, 0, iconX, iconY, icon, false, g_teamCards.Layout());
		const int textX = tx + iconSpan;
		if (showAttacker) {
			const int enemy = cap == kTeamCapHunter ? 3 : cap == kTeamCapJockey ? 5 : cap == kTeamCapSmoker ? 1 : 6;
			AggressorPortrait(tx + innerW - icon, iconY, icon, enemy);
		}
		FitCombatLabel(g_capHudFontId, who, innerW - iconSpan * (showAttacker ? 2 : 1));
		SurfTextAt(g_capHudFontId, textX, ty, RGB(255, 236, 228), who);
		if (g_capHudFontSmId)
			SurfTextAt(g_capHudFontSmId, textX, ty + h1, cc, rows[r].verb);
		ty += rowBoxH + HudScalePx(8, sc);
	}
}

void CapHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_capHudSettings.absolute, &g_capHudSettings.offsetX, &g_capHudSettings.offsetY, g_capHudSettings.align, dx, dy);
}

void TankTargetHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_tankTargetHudAbs, &g_tankTargetHudOffX, &g_tankTargetHudOffY,
		g_tankTargetHudAlign, dx, dy);
}

void TankTargetHudClamp() {
	if (g_tankTargetHudAlign < 0 || g_tankTargetHudAlign > 5) g_tankTargetHudAlign = 4;
	g_tankTargetHudScale = HudClampScale(g_tankTargetHudScale);
	HudClampFont(&g_tankTargetHudFont);
	TankTargetHudClampOffsets(g_tankTargetHudAbs, &g_tankTargetHudOffX, &g_tankTargetHudOffY);
}

static void TankTargetHudSample(DWORD now) {
	if (!g_optTankTargetHud || !g_engine || !EngInGame() || EngDrawingLoading()) {
		g_tankTargetHudRowCount = 0;
		memset(g_tankTargetHudRows, 0, sizeof(g_tankTargetHudRows));
		g_tankTargetHudNextSampleAt = 0;
		return;
	}
	if (g_tankTargetHudNextSampleAt && (LONG)(now - g_tankTargetHudNextSampleAt) < 0) return;
	g_tankTargetHudNextSampleAt = now + 250u;
	if (g_offTeam < 0 || g_offZombieClass < 0 || g_offTankLookAtPlayer < 0) {
		g_tankTargetHudRowCount = 0;
		return;
	}

	TankTargetHudRow next[kTankTargetHudMaxRows]{};
	int count = 0;
	// Player entities are bounded to slots 1..32. This scan runs at most 4 Hz
	// and only while this HUD is enabled; menu preview uses a fixed sample row.
	for (int tankEnt = 1; tankEnt <= 32 && count < kTankTargetHudMaxRows; ++tankEnt) {
		void* tank = EntGet(tankEnt);
		int team = 0, zombieClass = 0;
		if (!TankTargetHudReadInt(tank, g_offTeam, &team) || team != 3
			|| !TankTargetHudReadInt(tank, g_offZombieClass, &zombieClass) || zombieClass != 8)
			continue;
		uint8_t lifeState = 0;
		if (!TankTargetHudReadByte(tank, g_offLifeState, &lifeState) || lifeState != 0) continue;
		int rawHandle = 0;
		if (!TankTargetHudReadInt(tank, g_offTankLookAtPlayer, &rawHandle)) continue;
		const int targetEnt = TankTargetHudTargetIndex(rawHandle);
		if (!targetEnt) continue;
		void* target = EntGet(targetEnt);
		int targetTeam = 0;
		if (!TankTargetHudReadInt(target, g_offTeam, &targetTeam) || targetTeam != 2) continue;
		uint8_t targetLifeState = 0;
		if (!TankTargetHudReadByte(target, g_offLifeState, &targetLifeState)
			|| targetLifeState != 0) continue;
		PlayerInfo pi{};
		if (!EngPlayerInfo(targetEnt, &pi) || pi.userid <= 0) continue;

		TankTargetHudRow& row = next[count];
		row.localTarget = targetEnt == EngLocal();
		if (!BotNameCopyDisplay(targetEnt, pi, row.targetName, _countof(row.targetName)) && pi.name[0])
			MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, row.targetName,
				(int)(sizeof(row.targetName) / sizeof(row.targetName[0])));
		if (!row.targetName[0])
			wcsncpy_s(row.targetName, UiText(UiId::TankTargetHudFallbackName, L"队友"), _TRUNCATE);
		++count;
	}
	memcpy(g_tankTargetHudRows, next, sizeof(next));
	g_tankTargetHudRowCount = count;
}

void TankTargetHudPaint(const RECT& notice) {
	// Demo row for own page AND peer layout preview (see HudLayoutSubPage rules).
	const bool preview = HudMenuPage(kMenuPageTankTargetHud)
		|| HudLayoutPeer(g_optTankTargetHud, kMenuPageTankTargetHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optTankTargetHud, kMenuPageTankTargetHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		g_tankTargetHudRowCount = 0;
		return;
	}
	if (!MenuEnsureSurf()) return;
	TankTargetHudClamp();
	const int sc = g_tankTargetHudScale;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int size = (std::min)(HudScalePx(g_tankTargetHudFont, sc), sw / 9);
	const unsigned long font = HudAcquireLayoutFont(size, tankTargetHudFontSlot, 800);
	if (!font) return;
	const int fontPx = tankTargetHudFontSlot.linePx;

	TankTargetHudRow previewRow{};
	const TankTargetHudRow* rows = g_tankTargetHudRows;
	int count = 0;
	if (preview) {
		wcsncpy_s(previewRow.targetName, UiText(UiId::TankTargetHudPreviewName, L"Nick"), _TRUNCATE);
		rows = &previewRow;
		count = 1;
	} else {
		TankTargetHudSample(GetTickCount());
		count = g_tankTargetHudRowCount;
	}
	if (count <= 0) return;

	const int pad = HudScalePx(10, sc), gap = HudScalePx(8, sc);
	const wchar_t* title = UiText(UiId::TankTargetHudTitle, L"Tank 仇恨目标");
	const int titleW = SurfTextWFont(font, title);
	const int icon = fontPx + HudScalePx(6, sc);
	const int rowH = icon + gap;
	const int panelW = (std::min)(sw, (std::max)(HudScalePx(288, sc), 2 * pad + icon + titleW + 2 * gap + 5 * fontPx));
	const int panelH = rowH * count;
	int x = 0, y = 0;
	HudFinalizePos(&g_tankTargetHudAbs, &g_tankTargetHudOffX, &g_tankTargetHudOffY,
		g_tankTargetHudAlign, sw, sh, panelW, panelH, &x, &y);
	if (!HudMenuPage(kMenuPageTankTargetHud))
		y = boss_hud::ClearPeer(x, y, panelW, panelH, notice, gap, sh);
	const int nameW = panelW - 2 * pad - icon - titleW - 2 * gap;
	for (int i = 0; i < count; ++i) {
		const int top = y + i * rowH, cy = top + rowH / 2;
		const COLORREF accent = rows[i].localTarget ? RGB(255, 99, 92) : RGB(255, 185, 96);
		boss_hud::Backing(x, top, panelW, rowH - (i + 1 < count ? 1 : 0));
		skfinish::BossIcon(skfinish::BossMark::Lock, x + pad, cy - icon / 2, icon, accent);
		const int tx = x + pad + icon + gap;
		const bool full = nameW >= fontPx * 2;
		if (full) SurfTextAt(font, tx, cy - fontPx / 2, RGB(243, 222, 193), title);
		wchar_t name[24]{};
		wcsncpy_s(name, rows[i].targetName, _TRUNCATE);
		hud_text::FitText(name, full ? nameW : x + panelW - pad - tx,
			[font](const wchar_t* str) { return SurfTextWFont(font, str); });
		SurfTextAt(font, x + panelW - pad - SurfTextWFont(font, name), cy - fontPx / 2,
			rows[i].localTarget ? accent : boss_hud::ivory, name);
	}
}
// =============================================================================
// SiAggro / WitchRage / WitchHp / Ignite HUDs (all default off).
// Entity reads and sampling run only from Paint, at most 4 Hz, only while the
// module is on. Events stamp atomics or write a bounded ring; Paint resolves.
// =============================================================================

static bool NewHudReadFloat(void* ent, int offset, float* out) {
	if (!out || !EntReadable(ent) || offset < 0 || offset > 0x4000) return false;
	float* field = (float*)((uint8_t*)ent + offset);
	if (!PtrCommitted(field)) return false;
	*out = *field;
	return true;
}

static float NewHudClamp01(float v) {
	if (!(v > 0.f)) return 0.f;
	return v > 1.f ? 1.f : v;
}

// ---- SiAggro: special infected whose m_lookatPlayer is the local player ------
bool g_siAggroHudAbs = false;
int g_siAggroHudAlign = 4;
int g_siAggroHudOffX = 0;
int g_siAggroHudOffY = 112;
int g_siAggroHudFont = 20;
int g_siAggroHudScale = 100;
struct SiAggroHudRow {
	int zombieClass;
	wchar_t label[32];
};
static constexpr int kSiAggroHudMaxRows = 6;
static SiAggroHudRow g_siAggroHudRows[kSiAggroHudMaxRows]{};
static int g_siAggroHudRowCount = 0;
static DWORD g_siAggroHudNextSampleAt = 0;

void SiAggroHudResetPos() {
	g_siAggroHudAlign = 4;
	g_siAggroHudOffX = 0;
	g_siAggroHudOffY = 112;
	g_siAggroHudAbs = false;
}

void SiAggroHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_siAggroHudAbs, &g_siAggroHudOffX, &g_siAggroHudOffY,
		g_siAggroHudAlign, dx, dy);
}

void SiAggroHudClamp() {
	NewHudClampLayout(g_siAggroHudAbs, &g_siAggroHudAlign, &g_siAggroHudOffX,
		&g_siAggroHudOffY, &g_siAggroHudFont, &g_siAggroHudScale);
}

void SiAggroHudClear() {
	memset(g_siAggroHudRows, 0, sizeof(g_siAggroHudRows));
	g_siAggroHudRowCount = 0;
	g_siAggroHudNextSampleAt = 0;
}

static const wchar_t* SiAggroClassName(int zombieClass) {
	switch (zombieClass) {
	case 1: return UiText(UiId::TabBoardZcSmoker, L"Smoker");
	case 2: return UiText(UiId::TabBoardZcBoomer, L"Boomer");
	case 3: return UiText(UiId::TabBoardZcHunter, L"Hunter");
	case 4: return UiText(UiId::TabBoardZcSpitter, L"Spitter");
	case 5: return UiText(UiId::TabBoardZcJockey, L"Jockey");
	case 6: return UiText(UiId::TabBoardZcCharger, L"Charger");
	}
	return L"SI";
}

static void SiAggroHudSample(DWORD now) {
	if (!g_optSiAggroHud || !g_engine || !EngInGame() || EngDrawingLoading()) {
		SiAggroHudClear();
		return;
	}
	if (g_siAggroHudNextSampleAt && (LONG)(now - g_siAggroHudNextSampleAt) < 0) return;
	g_siAggroHudNextSampleAt = now + 250u;
	g_siAggroHudRowCount = 0;
	if (g_offTeam < 0 || g_offZombieClass < 0 || g_offTankLookAtPlayer < 0
		|| g_offLifeState < 0) return;
	const int local = EngLocal();
	if (local <= 0 || local > 32) return;
	void* me = EntGet(local);
	int myTeam = 0;
	uint8_t myLife = 0;
	if (!TankTargetHudReadInt(me, g_offTeam, &myTeam) || myTeam != 2
		|| !TankTargetHudReadByte(me, g_offLifeState, &myLife) || myLife != 0)
		return;

	SiAggroHudRow next[kSiAggroHudMaxRows]{};
	int count = 0;
	// Player slots 1..32 only, <= 4 Hz, only while this HUD is enabled.
	for (int ent = 1; ent <= 32 && count < kSiAggroHudMaxRows; ++ent) {
		if (ent == local) continue;
		void* si = EntGet(ent);
		int team = 0, zombieClass = 0;
		if (!TankTargetHudReadInt(si, g_offTeam, &team) || team != 3
			|| !TankTargetHudReadInt(si, g_offZombieClass, &zombieClass)
			|| zombieClass < 1 || zombieClass > 6)
			continue;
		uint8_t life = 0;
		if (!TankTargetHudReadByte(si, g_offLifeState, &life) || life != 0) continue;
		int rawHandle = 0;
		if (!TankTargetHudReadInt(si, g_offTankLookAtPlayer, &rawHandle)) continue;
		if (TankTargetHudTargetIndex(rawHandle) != local) continue;
		SiAggroHudRow& row = next[count++];
		row.zombieClass = zombieClass;
		wchar_t name[32]{};
		NewHudPlayerName(ent, name, (int)_countof(name));
		// Bots are named after their class; only show a label that adds information.
		if (name[0] && _wcsicmp(name, SiAggroClassName(zombieClass)) != 0)
			wcsncpy_s(row.label, name, _TRUNCATE);
	}
	memcpy(g_siAggroHudRows, next, sizeof(next));
	g_siAggroHudRowCount = count;
}

void SiAggroHudPaint() {
	const bool preview = HudMenuPage(kMenuPageSiAggroHud)
		|| HudLayoutPeer(g_optSiAggroHud, kMenuPageSiAggroHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optSiAggroHud, kMenuPageSiAggroHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		SiAggroHudClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	SiAggroHudClamp();
	const int sc = g_siAggroHudScale;
	const unsigned long font = HudAcquireLayoutFont(HudScalePx(g_siAggroHudFont, sc), siAggroHudFontSlot, 800);
	if (!font) return;
	const int fontPx = siAggroHudFontSlot.linePx;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	SiAggroHudRow previewRow{};
	const SiAggroHudRow* rows = g_siAggroHudRows;
	int count = 0;
	if (preview) {
		previewRow.zombieClass = 3;
		wcsncpy_s(previewRow.label, UiText(UiId::SiAggroHudPreviewLabel, L"Nick"), _TRUNCATE);
		rows = &previewRow;
		count = 1;
	} else {
		SiAggroHudSample(GetTickCount());
		count = g_siAggroHudRowCount;
	}
	if (count <= 0) return;

	const int padX = HudScalePx(12, sc);
	const int padY = HudScalePx(8, sc);
	const int textW = (std::max)(HudScalePx(250, sc), 10 * fontPx);
	const int titleH = fontPx + HudScalePx(5, sc);
	const int rowH = fontPx + HudScalePx(6, sc);
	const int panelW = padX * 2 + textW;
	const int panelH = padY * 2 + titleH + HudScalePx(4, sc) + count * rowH;
	int x = 0, y = 0;
	HudFinalizePos(&g_siAggroHudAbs, &g_siAggroHudOffX, &g_siAggroHudOffY,
		g_siAggroHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 64, 56);
	skfinish::Plate(x, y, panelW, panelH, accent, 105);
	const int tx = x + padX;
	int ty = y + padY;
	SurfTextAt(font, tx, ty, RGB(255, 150, 140),
		UiText(UiId::SiAggroHudTitle, L"特感仇恨"));
	ty += titleH + HudScalePx(4, sc);
	for (int i = 0; i < count; ++i) {
		wchar_t label[32]{};
		wcsncpy_s(label, rows[i].label, _TRUNCATE);
		const int offset = rowH + HudScalePx(5, sc);
		AggressorPortrait(tx, ty, fontPx, rows[i].zombieClass);
		const wchar_t* kind = SiAggroClassName(rows[i].zombieClass);
		SurfTextAt(font, tx + offset, ty, RGB(255, 148, 128), kind);
		if (label[0]) {
			wchar_t detail[64]{};
			const wchar_t* format = UiText(UiId::SiAggroHudRowLabel, L"%s  (%s)");
			swprintf_s(detail, format, L"", L"");
			FitCombatLabel(font, label, textW - offset - SurfTextWFont(font, kind) - SurfTextWFont(font, detail));
			if (label[0]) {
				swprintf_s(detail, format, L"", label);
				SurfTextAt(font, tx + textW - SurfTextWFont(font, detail), ty, RGB(230, 236, 237), detail);
			}
		}
		ty += rowH;
	}
}

// ---- WitchRage: Witch m_rage (startle) with optional m_wanderRage bar ---------
bool g_witchRageHudAbs = false;
int g_witchRageHudAlign = 4;
int g_witchRageHudOffX = 0;
int g_witchRageHudOffY = 196;
int g_witchRageHudFont = 18;
int g_witchRageHudScale = 100;
bool g_witchRageHudWander = true;
struct WitchRageTrack {
	int ent;          // 0 = free slot
	float rage;
	float wander;
	DWORD lastActiveAt; // 0 = never active; hidden ~2 s after the last activity
};
static constexpr int kWitchRageMaxTrack = 8;
static constexpr int kWitchRageMaxRows = 3;
static constexpr int kWitchRageScanPerTick = 48;
static constexpr DWORD kWitchRageIdleMs = 2000u;
static WitchRageTrack g_witchRageTrack[kWitchRageMaxTrack]{};
static int g_witchRageScanCursor = 33;
static DWORD g_witchRageNextSampleAt = 0;
static std::atomic<int> g_witchRageHint[4]{};
static std::atomic<unsigned> g_witchRageHintSeq{0};

void WitchRageHudResetPos() {
	g_witchRageHudAlign = 4;
	g_witchRageHudOffX = 0;
	g_witchRageHudOffY = 196;
	g_witchRageHudAbs = false;
}

void WitchRageHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_witchRageHudAbs, &g_witchRageHudOffX, &g_witchRageHudOffY,
		g_witchRageHudAlign, dx, dy);
}

void WitchRageHudClamp() {
	NewHudClampLayout(g_witchRageHudAbs, &g_witchRageHudAlign, &g_witchRageHudOffX,
		&g_witchRageHudOffY, &g_witchRageHudFont, &g_witchRageHudScale);
}

void WitchRageHudClear() {
	memset(g_witchRageTrack, 0, sizeof(g_witchRageTrack));
	g_witchRageScanCursor = 33;
	g_witchRageNextSampleAt = 0;
	for (auto& hint : g_witchRageHint) hint.store(0, std::memory_order_relaxed);
}

// witch_spawn: remember the entity so Paint does not wait for the slow scan.
void WitchRageHudNoteSpawn(int ent) {
	if (!g_optWitchRageHud || ent <= 32 || ent >= 2048) return;
	const unsigned i = g_witchRageHintSeq.fetch_add(1, std::memory_order_relaxed) & 3u;
	g_witchRageHint[i].store(ent, std::memory_order_relaxed);
}

static bool WitchRageIsWitchClass(int ent) {
	const char* cn = EntNetClassName(ent);
	return cn && (!_stricmp(cn, "Witch") || !_stricmp(cn, "C_Witch"));
}

static void WitchRageTrackAdd(int ent, DWORD now) {
	WitchRageTrack* freeSlot = nullptr;
	for (WitchRageTrack& t : g_witchRageTrack) {
		if (t.ent == ent) return;
		if (!t.ent && !freeSlot) freeSlot = &t;
	}
	if (!freeSlot) return;
	float rage = 0.f;
	if (!NewHudReadFloat(EntGet(ent), g_offWitchRage, &rage) || !(rage >= 0.f)) return;
	freeSlot->ent = ent;
	freeSlot->rage = NewHudClamp01(rage);
	freeSlot->wander = 0.f;
	freeSlot->lastActiveAt = rage > 0.01f ? now : 0;
}

static void WitchRageHudSample(DWORD now) {
	if (!g_optWitchRageHud || !g_engine || !g_entlist || !EngInGame() || EngDrawingLoading()) {
		WitchRageHudClear();
		return;
	}
	if (g_witchRageNextSampleAt && (LONG)(now - g_witchRageNextSampleAt) < 0) return;
	g_witchRageNextSampleAt = now + 250u;
	if (g_offWitchRage < 0) return;

	// Tracked Witches: at most 8, cheap class + float reads.
	for (WitchRageTrack& t : g_witchRageTrack) {
		if (!t.ent) continue;
		float rage = 0.f;
		if (!WitchRageIsWitchClass(t.ent)
			|| !NewHudReadFloat(EntGet(t.ent), g_offWitchRage, &rage) || !(rage >= 0.f)) {
			t = {};
			continue;
		}
		rage = NewHudClamp01(rage);
		float wander = 0.f;
		if (g_witchRageHudWander && g_offWitchWanderRage >= 0
			&& !NewHudReadFloat(EntGet(t.ent), g_offWitchWanderRage, &wander))
			wander = 0.f;
		if (rage > 0.01f || fabsf(rage - t.rage) > 0.004f) t.lastActiveAt = now;
		t.rage = rage;
		t.wander = NewHudClamp01(wander);
	}

	for (auto& hint : g_witchRageHint) {
		const int ent = hint.exchange(0, std::memory_order_relaxed);
		if (ent > 32 && ent < 2048 && WitchRageIsWitchClass(ent)) WitchRageTrackAdd(ent, now);
	}

	// Rotating discovery scan, <= 48 entities per tick (4 Hz) over non-player slots.
	int hi = EntHighestIndex();
	if (hi > 2047) hi = 2047;
	if (hi >= 33) {
		int n = hi - 32;
		if (n > kWitchRageScanPerTick) n = kWitchRageScanPerTick;
		int cur = g_witchRageScanCursor;
		if (cur < 33 || cur > hi) cur = 33;
		for (int i = 0; i < n; ++i) {
			if (WitchRageIsWitchClass(cur)) WitchRageTrackAdd(cur, now);
			if (++cur > hi) cur = 33;
		}
		g_witchRageScanCursor = cur;
	}
}

void WitchRageHudPaint(RECT& occupied) {
	const bool preview = HudMenuPage(kMenuPageWitchRageHud)
		|| HudLayoutPeer(g_optWitchRageHud, kMenuPageWitchRageHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optWitchRageHud, kMenuPageWitchRageHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		WitchRageHudClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	WitchRageHudClamp();
	const int sc = g_witchRageHudScale;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int size = (std::min)(HudScalePx(g_witchRageHudFont, sc), sw / 10);
	const unsigned long font = HudAcquireLayoutFont(size, witchRageHudFontSlot, 800);
	if (!font) return;
	const int fontPx = witchRageHudFontSlot.linePx;

	WitchRageTrack previewRows[2]{};
	const WitchRageTrack* shown[kWitchRageMaxRows]{};
	int count = 0;
	if (preview) {
		previewRows[0].rage = 0.62f;
		previewRows[0].wander = 0.35f;
		previewRows[1].rage = 0.18f;
		previewRows[1].wander = 0.f;
		shown[count++] = &previewRows[0];
		shown[count++] = &previewRows[1];
	} else {
		const DWORD now = GetTickCount();
		WitchRageHudSample(now);
		// Visible rows only; keep the highest rage first (<= 3 rows).
		for (const WitchRageTrack& t : g_witchRageTrack) {
			if (!t.ent || !t.lastActiveAt || (LONG)(now - t.lastActiveAt) >= (LONG)kWitchRageIdleMs)
				continue;
			int at = count < kWitchRageMaxRows ? count : kWitchRageMaxRows - 1;
			if (count >= kWitchRageMaxRows && shown[at]->rage >= t.rage) continue;
			if (count < kWitchRageMaxRows) ++count;
			shown[at] = &t;
			for (; at > 0 && shown[at - 1]->rage < shown[at]->rage; --at) {
				const WitchRageTrack* tmp = shown[at];
				shown[at] = shown[at - 1];
				shown[at - 1] = tmp;
			}
		}
	}
	if (count <= 0) return;

	const bool wander = g_witchRageHudWander && (preview || g_offWitchWanderRage >= 0);
	const wchar_t* title = UiText(UiId::WitchRageHudTitle, L"坐妹惊扰度");
	const int pad = HudScalePx(13, sc), gap = HudScalePx(6, sc);
	const int eye = fontPx + gap, thin = HudScalePx(2, sc);
	const int barH = (std::max)(6, HudScalePx(11, sc));
	const int numW = boss_hud::NumberWidth(font, fontPx, L"100%");
	const int head = eye + gap;
	const int rowH = (std::max)(fontPx, barH + (wander ? 2 * thin : 0)) + gap;
	const int panelW = (std::min)(sw, (std::max)({HudScalePx(264, sc),
		2 * pad + eye + gap + SurfTextWFont(font, title), 2 * pad + numW + 7 * fontPx}));
	const int panelH = 2 * gap + head + count * rowH;
	int x = 0, y = 0;
	HudFinalizePos(&g_witchRageHudAbs, &g_witchRageHudOffX, &g_witchRageHudOffY,
		g_witchRageHudAlign, sw, sh, panelW, panelH, &x, &y);
	occupied = {x, y, x + panelW, y + panelH};
	skfinish::WitchFrame(x, y, panelW, panelH, pad);
	const int tx = x + pad, right = x + panelW - pad;
	skfinish::BossIcon(skfinish::BossMark::Eye, tx, y + gap, eye, boss_hud::rose);
	SurfTextAt(font, tx + eye + gap, y + gap + (eye - fontPx) / 2, boss_hud::ivory, title);
	const int meterW = right - tx - numW - gap;
	for (int i = 0; i < count; ++i) {
		const WitchRageTrack& t = *shown[i];
		const int cy = y + head + i * rowH + rowH / 2;
		const int top = cy - (barH + (wander ? 2 * thin : 0)) / 2;
		const COLORREF heat = RGB(255, 204 - int(t.rage * 124.f), 89);
		boss_hud::Startle(tx, top, meterW, barH, t.rage, heat, thin);
		if (wander) {
			const int blue = int(meterW * t.wander + .5f);
			boss_hud::Fill(tx, top + barH + thin, blue, thin, RGB(102, 205, 255));
			boss_hud::Fill(tx + blue, top + barH + thin, meterW - blue, thin, RGB(95, 164, 216), 78);
		}
		wchar_t value[8]{};
		swprintf_s(value, L"%d%%", int(t.rage * 100.f + .5f));
		boss_hud::Number(font, right, cy, fontPx, fontPx, heat, value);
	}
}

// ---- WitchHp: remaining HP from listen-host server health, else checkpoint ----
// Client DT_Witch has no networked m_iHealth, and z_witch_health is not on the
// client. Remote remaining HP uses the official default 1000 minus the summed
// survivor checkpoint damage since the fight baseline.
bool g_witchHpHudAbs = false;
int g_witchHpHudAlign = 4;
int g_witchHpHudOffX = 0;
int g_witchHpHudOffY = 248;
int g_witchHpHudFont = 18;
int g_witchHpHudScale = 100;
static constexpr DWORD kWitchHpIdleMs = 2000u;
static constexpr int kWitchHpDefaultMax = 1000;
static DWORD g_witchHpNextSampleAt = 0;
static bool g_witchHpBaseValid = false;
static int g_witchHpBaseSum = 0;
static int g_witchHpLastDmg = 0;
static int g_witchHpRemain = 0;
static int g_witchHpMax = kWitchHpDefaultMax;
static DWORD g_witchHpLastActiveAt = 0;
static std::atomic_bool g_witchHpSpawnPending{false};
static std::atomic_bool g_witchHpKillPending{false};

void WitchHpHudResetPos() {
	g_witchHpHudAlign = 4;
	g_witchHpHudOffX = 0;
	g_witchHpHudOffY = 248;
	g_witchHpHudAbs = false;
}

void WitchHpHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_witchHpHudAbs, &g_witchHpHudOffX, &g_witchHpHudOffY,
		g_witchHpHudAlign, dx, dy);
}

void WitchHpHudClamp() {
	NewHudClampLayout(g_witchHpHudAbs, &g_witchHpHudAlign, &g_witchHpHudOffX,
		&g_witchHpHudOffY, &g_witchHpHudFont, &g_witchHpHudScale);
}

void WitchHpHudClear() {
	g_witchHpNextSampleAt = 0;
	g_witchHpBaseValid = false;
	g_witchHpBaseSum = 0;
	g_witchHpLastDmg = 0;
	g_witchHpRemain = 0;
	g_witchHpMax = kWitchHpDefaultMax;
	g_witchHpLastActiveAt = 0;
	g_witchHpSpawnPending.store(false, std::memory_order_relaxed);
	g_witchHpKillPending.store(false, std::memory_order_relaxed);
}

static bool WitchHpEstimateWanted() {
	return g_optWitchHpHud || (DamageKillHudWanted() && g_damageKillHud.rings);
}

void WitchHpHudNoteSpawn(int ent) {
	if (!WitchHpEstimateWanted()) return;
	(void)ent;
	g_witchHpSpawnPending.store(true, std::memory_order_relaxed);
}

void WitchHpHudNoteKilled() {
	if (!WitchHpEstimateWanted()) return;
	g_witchHpKillPending.store(true, std::memory_order_relaxed);
}

void WitchHpReleaseIfUnused() {
	if (!WitchHpEstimateWanted()) WitchHpHudClear();
}

static int WitchHpMaxHp() {
	// Listen hosts can still see the server cheat cvar in-process. Remote clients
	// cannot, so the official default is the only max available off the host.
	if (ListenIsHost())
		return CvarGetIntRange("z_witch_health", 1, 100000, kWitchHpDefaultMax);
	return kWitchHpDefaultMax;
}

static int WitchHpSumCheckpointDmg() {
	if (g_offCheckpointDamageToWitch < 0 || g_offTeam < 0) return -1;
	int sum = 0;
	for (int ent = 1; ent <= 32; ++ent) {
		void* e = EntGet(ent);
		int team = 0;
		if (!TankTargetHudReadInt(e, g_offTeam, &team) || team != 2) continue;
		int dmg = 0;
		if (!TankTargetHudReadInt(e, g_offCheckpointDamageToWitch, &dmg)) continue;
		if (dmg < 0 || dmg > 1000000) continue;
		sum += dmg;
	}
	return sum;
}

static void WitchHpCaptureBaseline() {
	const int sum = WitchHpSumCheckpointDmg();
	if (sum < 0) return;
	g_witchHpBaseSum = sum;
	g_witchHpLastDmg = 0;
	g_witchHpRemain = WitchHpMaxHp();
	g_witchHpMax = g_witchHpRemain;
	g_witchHpBaseValid = true;
	g_witchHpLastActiveAt = 0;
}

static bool WitchHpRefreshEstimate(DWORD now) {
	if (!g_engine || !g_entlist || !EngInGame() || EngDrawingLoading()) return false;
	if (g_witchHpSpawnPending.exchange(false, std::memory_order_relaxed))
		WitchHpCaptureBaseline();
	if (g_witchHpKillPending.exchange(false, std::memory_order_relaxed)) {
		g_witchHpRemain = 0;
		g_witchHpLastDmg = g_witchHpMax;
		if (g_optWitchHpHud) g_witchHpLastActiveAt = now;
		g_witchHpBaseValid = false; // next fight re-baselines on spawn or first sample
		return true;
	}
	int health = 0, maximum = 0;
	if (CheckpointReadHostWitchHealth(&health, &maximum)) {
		const bool changed = health < maximum && (health != g_witchHpRemain || maximum != g_witchHpMax);
		g_witchHpRemain = health;
		g_witchHpMax = maximum;
		if (g_optWitchHpHud && changed) g_witchHpLastActiveAt = now;
		return true;
	}
	if (g_offCheckpointDamageToWitch < 0) return false;
	if (!g_witchHpBaseValid) WitchHpCaptureBaseline();
	if (!g_witchHpBaseValid) return false;

	const int sum = WitchHpSumCheckpointDmg();
	if (sum < 0) return false;
	if (sum < g_witchHpBaseSum) {
		WitchHpCaptureBaseline();
		return g_witchHpBaseValid;
	}
	const int dmg = sum - g_witchHpBaseSum;
	g_witchHpMax = WitchHpMaxHp();
	int remain = g_witchHpMax - dmg;
	if (remain < 0) remain = 0;
	if (dmg != g_witchHpLastDmg) {
		g_witchHpLastDmg = dmg;
		g_witchHpRemain = remain;
		if (g_optWitchHpHud && dmg > 0) g_witchHpLastActiveAt = now;
	} else {
		g_witchHpRemain = remain;
	}
	return g_witchHpMax > 0;
}

void WitchHpApplyPending() {
	if (!WitchHpEstimateWanted()) return;
	if (!g_engine || !g_entlist || !EngInGame() || EngDrawingLoading()) return;
	if (g_witchHpSpawnPending.exchange(false, std::memory_order_relaxed))
		WitchHpCaptureBaseline();
	if (g_witchHpKillPending.exchange(false, std::memory_order_relaxed)) {
		g_witchHpRemain = 0;
		g_witchHpLastDmg = g_witchHpMax;
		if (g_optWitchHpHud) g_witchHpLastActiveAt = GetTickCount();
		g_witchHpBaseValid = false;
	}
}

bool WitchHpReadHealth(int ent, int* health, int* maximum) {
	if (!health || !maximum) return false;
	if (ent > 0 && ListenReadWitchHealth(ent, health, maximum)) return true;
	if (!WitchHpEstimateWanted()) return false;
	if (!WitchHpRefreshEstimate(GetTickCount())) return false;
	if (g_witchHpMax <= 0) return false;
	*health = g_witchHpRemain;
	*maximum = g_witchHpMax;
	return true;
}

static void WitchHpHudSample(DWORD now) {
	if (!g_optWitchHpHud || !g_engine || !g_entlist || !EngInGame() || EngDrawingLoading()) {
		if (!g_optWitchHpHud) return;
		WitchHpHudClear();
		return;
	}
	if (g_witchHpNextSampleAt && (LONG)(now - g_witchHpNextSampleAt) < 0) return;
	g_witchHpNextSampleAt = now + 250u;
	WitchHpRefreshEstimate(now);
}

void WitchHpHudPaint(const RECT& rage) {
	const bool preview = HudMenuPage(kMenuPageWitchHpHud)
		|| HudLayoutPeer(g_optWitchHpHud, kMenuPageWitchHpHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optWitchHpHud, kMenuPageWitchHpHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		WitchHpHudClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	WitchHpHudClamp();
	const int sc = g_witchHpHudScale;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int size = (std::min)(HudScalePx(g_witchHpHudFont, sc), sw / 14);
	const unsigned long font = HudAcquireLayoutFont(size, witchHpHudFontSlot, 800);
	if (!font) return;
	const int fontPx = witchHpHudFontSlot.linePx;

	int nowHp = 0, maxHp = kWitchHpDefaultMax;
	bool show = false;
	if (preview) {
		nowHp = 720;
		maxHp = 1000;
		show = true;
	} else {
		const DWORD now = GetTickCount();
		WitchHpHudSample(now);
		if (g_witchHpLastActiveAt && (LONG)(now - g_witchHpLastActiveAt) < (LONG)kWitchHpIdleMs) {
			nowHp = g_witchHpRemain;
			maxHp = g_witchHpMax > 0 ? g_witchHpMax : kWitchHpDefaultMax;
			show = true;
		}
	}
	if (!show) return;
	if (nowHp < 0) nowHp = 0;
	if (nowHp > maxHp) nowHp = maxHp;
	const float ratio = (float)nowHp / (float)(maxHp > 0 ? maxHp : 1);

	const int pad = HudScalePx(11, sc), gap = HudScalePx(7, sc);
	const int barH = (std::max)(3, HudScalePx(6, sc));
	const int heart = fontPx + gap;
	const wchar_t* title = UiText(UiId::WitchHpHudTitle, L"Witch 血量");
	wchar_t hp[16]{}, cap[16]{};
	swprintf_s(hp, L"%d", nowHp);
	swprintf_s(cap, L"/%d", maxHp);
	const int capH = (std::max)(12, fontPx * 4 / 5);
	const int capW = boss_hud::NumberWidth(font, capH, cap);
	const int valueW = boss_hud::NumberWidth(font, fontPx, cap + 1) + capW + gap;
	const int textW = SurfTextWFont(font, title);
	const int panelW = (std::min)(sw, (std::max)(HudScalePx(264, sc), 2 * pad + heart + 2 * gap + textW + valueW));
	const int panelH = gap * 3 + heart + barH;
	int x = 0, y = 0;
	HudFinalizePos(&g_witchHpHudAbs, &g_witchHpHudOffX, &g_witchHpHudOffY,
		g_witchHpHudAlign, sw, sh, panelW, panelH, &x, &y);
	if (!HudMenuPage(kMenuPageWitchHpHud))
		y = boss_hud::ClearPeer(x, y, panelW, panelH, rage, gap, sh);
	const COLORREF accent = ratio <= .25f ? RGB(255, 101, 95) : ratio <= .5f ? RGB(255, 191, 81) : RGB(100, 232, 166);
	boss_hud::Backing(x, y, panelW, panelH);
	const int tx = x + pad, cy = y + gap + heart / 2, right = x + panelW - pad;
	skfinish::BossIcon(skfinish::BossMark::Heart, tx, y + gap, heart, accent);
	if (tx + heart + gap + textW <= right - valueW - gap)
		SurfTextAt(font, tx + heart + gap, cy - fontPx / 2, boss_hud::ivory, title);
	const int capLeft = boss_hud::Number(font, right, cy, capH, fontPx, RGB(207, 217, 226), cap);
	boss_hud::Number(font, capLeft - gap / 2, cy, fontPx, fontPx, accent, hp);
	boss_hud::Health(tx, y + panelH - gap - barH, panelW - pad * 2, barH, ratio, accent, HudScalePx(2, sc));
}

// ---- IgniteHud: zombie_ignited on a Witch or Tank -----------------------------
bool g_igniteHudAbs = false;
int g_igniteHudAlign = 4;
int g_igniteHudOffX = 0;
int g_igniteHudOffY = 300;
int g_igniteHudFont = 18;
int g_igniteHudScale = 100;
struct IgniteEvt {
	int userid;
	int entityid;
	int kind; // 0 unresolved, 1 Witch, 2 Tank
};
struct IgniteHudRow {
	int entityid;
	int kind;
	bool local;
	DWORD until;
	wchar_t igniter[32];
};
static constexpr int kIgniteHudQueue = 16; // power of two
static constexpr int kIgniteHudMaxRows = 3;
static constexpr DWORD kIgniteHudShowMs = 3000u;
static IgniteEvt g_igniteQ[kIgniteHudQueue]{};
static std::atomic<unsigned> g_igniteHead{0};
static std::atomic<unsigned> g_igniteTail{0};
static IgniteHudRow g_igniteRows[kIgniteHudMaxRows]{};

void IgniteHudResetPos() {
	g_igniteHudAlign = 4;
	g_igniteHudOffX = 0;
	g_igniteHudOffY = 300;
	g_igniteHudAbs = false;
}

void IgniteHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_igniteHudAbs, &g_igniteHudOffX, &g_igniteHudOffY,
		g_igniteHudAlign, dx, dy);
}

void IgniteHudClamp() {
	NewHudClampLayout(g_igniteHudAbs, &g_igniteHudAlign, &g_igniteHudOffX,
		&g_igniteHudOffY, &g_igniteHudFont, &g_igniteHudScale);
}

void IgniteHudClear() {
	memset(g_igniteRows, 0, sizeof(g_igniteRows));
	g_igniteTail.store(g_igniteHead.load(std::memory_order_acquire), std::memory_order_relaxed);
}

static int IgniteVictimKind(const char* victimName) {
	if (!victimName || !victimName[0]) return 0;
	if (!_stricmp(victimName, "Witch")) return 1;
	if (!_stricmp(victimName, "Tank")) return 2;
	return -1; // some other infected: ignore
}

void IgniteHudOnEvent(void* ev) {
	if (!g_optIgniteHud || !ev) return;
	const int kind = IgniteVictimKind(EvStr(ev, "victimname", ""));
	if (kind < 0) return;
	IgniteEvt rec{};
	rec.userid = EvInt(ev, "userid", 0);
	rec.entityid = EvInt(ev, "entityid", 0);
	rec.kind = kind;
	if (kind == 0 && (rec.entityid <= 0 || rec.entityid >= 2048)) return;
	const unsigned head = g_igniteHead.load(std::memory_order_relaxed);
	const unsigned tail = g_igniteTail.load(std::memory_order_acquire);
	// Unresolved records are low priority; never let them crowd out named ones.
	if (head - tail >= (unsigned)(kind == 0 ? kIgniteHudQueue / 2 : kIgniteHudQueue)) return;
	g_igniteQ[head & (kIgniteHudQueue - 1)] = rec;
	g_igniteHead.store(head + 1, std::memory_order_release);
}

// Paint thread: resolves unresolved victims and igniter names, then updates rows.
static void IgniteHudDrain(DWORD now) {
	unsigned tail = g_igniteTail.load(std::memory_order_relaxed);
	const unsigned head = g_igniteHead.load(std::memory_order_acquire);
	int budget = kIgniteHudQueue;
	while (tail != head && budget-- > 0) {
		const IgniteEvt rec = g_igniteQ[tail & (kIgniteHudQueue - 1)];
		++tail;
		int kind = rec.kind;
		if (kind == 0) {
			const char* cn = EntNetClassName(rec.entityid);
			if (cn && (!_stricmp(cn, "Witch") || !_stricmp(cn, "C_Witch"))) kind = 1;
			else if (rec.entityid <= 32 && g_offTeam >= 0 && g_offZombieClass >= 0) {
				void* e = EntGet(rec.entityid);
				int team = 0, zombieClass = 0;
				if (TankTargetHudReadInt(e, g_offTeam, &team) && team == 3
					&& TankTargetHudReadInt(e, g_offZombieClass, &zombieClass) && zombieClass == 8)
					kind = 2;
			}
			if (kind == 0) continue;
		}
		int slot = -1;
		for (int i = 0; i < kIgniteHudMaxRows; ++i) {
			const IgniteHudRow& r = g_igniteRows[i];
			if (r.until && (LONG)(r.until - now) > 0 && r.entityid == rec.entityid && r.kind == kind) {
				slot = i;
				break;
			}
			if (slot < 0 && (!r.until || (LONG)(r.until - now) <= 0)) slot = i;
		}
		if (slot < 0) {
			slot = 0;
			for (int i = 1; i < kIgniteHudMaxRows; ++i)
				if ((LONG)(g_igniteRows[i].until - g_igniteRows[slot].until) < 0) slot = i;
		}
		IgniteHudRow& row = g_igniteRows[slot];
		row = {};
		row.entityid = rec.entityid;
		row.kind = kind;
		row.until = now + kIgniteHudShowMs;
		const int igniterEnt = rec.userid > 0 ? EngPlayerForUserID(rec.userid) : 0;
		NewHudPlayerName(igniterEnt, row.igniter, (int)_countof(row.igniter));
		row.local = igniterEnt > 0 && igniterEnt == EngLocal();
		if (!row.igniter[0])
			wcsncpy_s(row.igniter, UiText(UiId::IgniteHudUnknownSource, L"火焰"), _TRUNCATE);
	}
	g_igniteTail.store(tail, std::memory_order_relaxed);
}

void IgniteHudPaint() {
	const bool preview = HudMenuPage(kMenuPageIgniteHud)
		|| HudLayoutPeer(g_optIgniteHud, kMenuPageIgniteHud);
	if (!HudWantsDraw(g_optIgniteHud, kMenuPageIgniteHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!preview && (!g_engine || !EngInGame() || EngDrawingLoading())) {
		IgniteHudClear();
		return;
	}
	if (!MenuEnsureSurf()) return;
	IgniteHudClamp();
	const DWORD now = GetTickCount();
	IgniteHudRow previewRow{};
	const IgniteHudRow* rows = g_igniteRows;
	int count = 0;
	if (preview) {
		previewRow.kind = 1;
		previewRow.until = now + 1u;
		wcsncpy_s(previewRow.igniter, UiText(UiId::IgniteHudPreviewName, L"Nick"), _TRUNCATE);
		rows = &previewRow;
		count = 1;
	} else {
		IgniteHudDrain(now);
		for (int i = 0; i < kIgniteHudMaxRows; ++i) {
			if (!g_igniteRows[i].until) continue;
			if ((LONG)(g_igniteRows[i].until - now) <= 0) g_igniteRows[i] = {};
			else ++count;
		}
	}
	if (count <= 0) return;

	const int sc = g_igniteHudScale;
	const unsigned long font = HudAcquireLayoutFont(HudScalePx(g_igniteHudFont, sc), igniteHudFontSlot, 800);
	if (!font) return;
	const int fontPx = igniteHudFontSlot.linePx;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int padX = HudScalePx(12, sc), padY = HudScalePx(7, sc);
	const int textW = (std::max)(HudScalePx(260, sc), 10 * fontPx);
	const int rowH = fontPx + HudScalePx(6, sc);
	const int panelW = padX * 2 + textW;
	const int panelH = padY * 2 + count * rowH - HudScalePx(2, sc);
	int x = 0, y = 0;
	HudFinalizePos(&g_igniteHudAbs, &g_igniteHudOffX, &g_igniteHudOffY,
		g_igniteHudAlign, sw, sh, panelW, panelH, &x, &y);
	skfinish::Plate(x, y, panelW, panelH, RGB(255, 132, 48));
	const int tx = x + padX;
	int ty = y + padY;
	const wchar_t* verb = UiText(UiId::IgniteHudVerb, L"点燃了");
	const COLORREF cName = RGB(255, 255, 255);
	const COLORREF cVerb = RGB(255, 214, 96);
	for (int i = 0; i < (preview ? 1 : kIgniteHudMaxRows); ++i) {
		const IgniteHudRow& row = rows[i];
		if (!row.until) continue;
		wchar_t igniter[32]{};
		wcsncpy_s(igniter, row.igniter, _TRUNCATE);
		const wchar_t* target = row.kind == 2 ? L"Tank" : L"Witch";
		const int gap = HudScalePx(5, sc);
		const int nameX = tx + fontPx + gap;
		const int targetX = tx + textW - SurfTextWFont(font, target);
		const int verbX = targetX - gap - SurfTextWFont(font, verb);
		FitCombatLabel(font, igniter, verbX - gap - nameX);
		skfinish::Icon(skfinish::Mark::Fire, tx, ty, fontPx, RGB(255, 162, 80));
		SurfTextAt(font, nameX, ty, cName, igniter);
		SurfTextAt(font, verbX, ty, cVerb, verb);
		SurfTextAt(font, targetX, ty, row.kind == 2 ? RGB(255, 150, 89) : RGB(255, 156, 193), target);
		ty += rowH;
	}
}
