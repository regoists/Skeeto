#include "hud/suites/skeeto_hud_suites.h"
#include "bus/helpers/skeeto_model_lookup.h"
#include "hud/team/skeeto_team_roster.h"
#include "hud/team/skeeto_survivor_gear.h"
#include "shared/skeeto_weapon_kind.h"
#include "bus/engine/skeeto_netvars.h"
#include "tab/skeeto_tab_board.h"
#include "tab/skeeto_tab_presentation.h"
#include "panels/skeeto_panel_type.h"
#include "panels/skeeto_panel_text_fit.h"
#include "killfeed/skeeto_killfeed_types.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "menu/shell/skeeto_menu_pages.h"

#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/skeeto_paint_boundary.h"
#include "hud/world/skeeto_map_hud.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "platform/skeeto_player_resource.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "tab/skeeto_tab_avatar.h"
#include "hud/skeeto_infected_portrait.h"
#include "tab/skeeto_tab_board_state.h"
#include "tab/skeeto_tab_input.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/statistics.generated.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cwchar>

// Skeeto TAB board: +skeeto_tab / -skeeto_tab (custom HUD page 5 [7], settings
// page kMenuPageTabBoard). Default off.
// Off (or HUD hidden / policy off / not in game): the commands forward to the
// vanilla +showscores / -showscores, nothing is sampled or drawn.
// Shown: player slots 1..32 at <= 10 Hz (TeamHud snapshot readers); the
// CTerrorPlayerResource index is cached per map after a bounded scan of 1..255
// (<= 64 per lookup). A separate Paint driver requests Steam avatars and
// shares textures with chapter statistics. Kill counts come from infected_death /
// player_death events keyed by userid (<= 64 rows, cleared at round/map boundaries).
// =============================================================================
static constexpr int kTabRowsMax = 32; // per group sample capacity (game player-slot limit)

struct TabBoardRow {
	int ent;
	int userid;
	uint32_t acct;
	int team;          // 2 survivors, 3 infected
	int ch;            // survivor character 0..7 (TeamHud order), -1 unknown
	int zc;            // infected class 1..8
	int hp, maxHp, tempHp;
	int revives;       // m_currentReviveCount, -1 unknown
	int cap;           // kTeamCap*
	int ping;          // -1 unknown
	int ci, si;
	int sk;            // survivors killed (infected rows)
	int wep, side, nade, kit, pills;
	int clip, ammo;    // primary magazine and reserve (-1 unknown)
	float revive;      // <0 none
	bool local, bot, dead, incap, hanging, third, ghost;
	char melee[24];
	wchar_t name[40];
	wchar_t display[48];
	wchar_t fit[48];
};
static TabBoardRow g_tbRows[kTabRowsMax];
static TabBoardRow g_tbTmpInf[kTabRowsMax];
static int g_tbRowN = 0;
static int g_tbSurvN = 0, g_tbInfN = 0, g_tbSpecN = 0, g_tbHumanN = 0, g_tbBotN = 0;
static bool g_tbLocalInfected = false;
static int g_tbLocalTeam = 0;
static int g_tbSurvMore = 0, g_tbInfMore = 0; // rows cut by the max-rows limit
static wchar_t g_tbSpec[200] = {};
static DWORD g_tbGatherAt = 0;
static int g_tbGatherGen = 0;
static int g_tbFitGen = -1;
void TabBoardRequestGather() { g_tbGatherAt = 0; }
void TabBoardClearCachedRows() { g_tbRowN = 0; }
// ---- sampling ----------------------------------------------------------------
static void TabBoardName(TabBoardRow& r, const PlayerInfo& pi, const wchar_t* fallback) {
	r.name[0] = 0;
	char tmp[33]{};
	memcpy(tmp, pi.name, 32);
	tmp[32] = 0;
	if (tmp[0] && MultiByteToWideChar(CP_UTF8, 0, tmp, -1, r.name, 40) <= 0)
		MultiByteToWideChar(CP_ACP, 0, tmp, -1, r.name, 40);
	r.name[39] = 0;
	if (!r.name[0] && fallback && fallback[0]) {
		wcsncpy(r.name, fallback, 39);
		r.name[39] = 0;
	}
}

static int TabBoardSurvivorName(TabBoardRow& r, const PlayerInfo& pi, const wchar_t* botName, int entIndex) {
	TabBoardName(r, pi, botName);
	if (!r.bot) return 0;
	if (botName[0]) {
		wcsncpy(r.name, botName, 23);
		r.name[23] = 0;
	}
	PlayerInfo human{};
	const int idleUid = TabPrIdleOwner(entIndex, pi.userid, &human);
	if (idleUid <= 0) return 0;

	TabBoardRow owner{};
	TabBoardName(owner, human, nullptr);
	swprintf_s(r.name, 40, UiText(UiId::Text_07846cc7, L"闲置：%.19s"), owner.name);
	memcpy(&r.acct, human.pad1 + 36, sizeof(r.acct));
	return idleUid;
}

// TAB rows are keyed by entity/userid, never by character. Keep duplicate
// display names readable by numbering later occurrences after the full gather.
static void TabBoardUniqueNames(TabBoardRow* rows, int n) {
	if (!rows || n <= 0) return;
	if (n > kTabRowsMax) n = kTabRowsMax;
	for (int i = 0; i < n; ++i) {
		const wchar_t* base = rows[i].name[0] ? rows[i].name : L"?";
		int occurrence = 0;
		for (int j = 0; j < i; ++j)
			if (!wcscmp(rows[j].name[0] ? rows[j].name : L"?", base)) ++occurrence;
		if (!occurrence) {
			wcsncpy(rows[i].display, base, 47);
			rows[i].display[47] = 0;
			continue;
		}
		int suffix = occurrence;
		for (;;) {
			swprintf_s(rows[i].display, 48, L"%s (%d)", base, suffix);
			bool collision = false;
			for (int j = 0; j < i; ++j)
				if (!wcscmp(rows[j].display, rows[i].display)) { collision = true; break; }
			if (!collision) {
				for (int j = i + 1; j < n; ++j)
					if (!wcscmp(rows[j].name[0] ? rows[j].name : L"?", rows[i].display)) { collision = true; break; }
			}
			if (!collision || suffix >= 99) break;
			++suffix;
		}
	}
}

static bool TabRowBefore(const TabBoardRow& a, const TabBoardRow& b) {
	if (a.local != b.local) return a.local;
	if (a.bot != b.bot) return !a.bot;
	return a.ent < b.ent;
}

static void TabRowSort(TabBoardRow* rows, int n) {
	for (int i = 1; i < n; ++i) {
		const TabBoardRow key = rows[i];
		int j = i;
		while (j > 0 && TabRowBefore(key, rows[j - 1])) {
			rows[j] = rows[j - 1];
			--j;
		}
		rows[j] = key;
	}
}

int TabBoardCreditUid(int uid) {
	if (uid <= 0) return uid;
	const int ent = EngPlayerForUserID(uid);
	const int humanUid = ent > 0 ? TabPrIdleOwner(ent, uid, nullptr, false) : 0;
	return humanUid > 0 ? humanUid : uid;
}

static int TabReadByte(void* e, int off, int dflt) {
	if (!e || off < 0 || off > 0x4000) return dflt;
	const uint8_t* p = (const uint8_t*)e + off;
	return PtrCommitted(p) ? *p : dflt;
}

static void TabBoardGather() {
	const DWORD now = GetTickCount();
	if (g_tbGatherAt && (now - g_tbGatherAt) < 100u) return;
	g_tbGatherAt = now;
	++g_tbGatherGen;
	g_tbRowN = 0;
	g_tbSurvN = g_tbInfN = g_tbSpecN = g_tbHumanN = g_tbBotN = 0;
	g_tbLocalInfected = false;
	g_tbLocalTeam = 0;
	g_tbSpec[0] = 0;
	if (!g_entlist) return;
	void* pr = TabPrFindResource();
	const int local = EngLocal();
	const bool en = g_uiEnglish.load(std::memory_order_relaxed);
	if (local > 0) {
		void* le = EntGet(local);
		if (le && EntReadable(le)) g_tbLocalTeam = HudReadEntityIntOr(le, g_offTeam, 0);
	}
	int specEnt[32];
	int nSpec = 0;
	int idleHumanUid[32];
	int nIdleHuman = 0;
	int nSurv = 0, nInf = 0, infHumans = 0;
	const auto& display = TabBoardDisplay();
	auto noteIdleHumanUid = [&](int uid) {
		if (uid <= 0 || nIdleHuman >= 32) return;
		for (int j = 0; j < nIdleHuman; ++j)
			if (idleHumanUid[j] == uid) return;
		idleHumanUid[nIdleHuman++] = uid;
	};
	auto idleHumanUidKnown = [&](int uid) -> bool {
		if (uid <= 0) return false;
		for (int j = 0; j < nIdleHuman; ++j)
			if (idleHumanUid[j] == uid) return true;
		return false;
	};
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!e || !EntReadable(e)) continue;
		PlayerInfo pi{};
		if (!EngPlayerInfo(i, &pi) || !pi.name[0]) continue;
		const int team = HudReadEntityIntOr(e, g_offTeam, 0);
		if (team != 2) ForgetSurvivorGear(i);
		const bool bot = PlayerInfoIsBot(pi);
		// Spectators are gathered after the survivor pass via PlayerResource.
		// Entity team==1 alone undercounts when the pawn is not readable (common for free specs).
		if (team == 1) continue;
		if (team != 2 && team != 3) continue;
		TabBoardRow r{};
		r.ent = i;
		r.userid = pi.userid;
		r.bot = bot;
		r.local = (i == local);
		r.team = team;
		r.ch = -1;
		r.revives = -1;
		r.ping = -1;
		r.revive = -1.f;
		memcpy(&r.acct, pi.pad1 + 36, sizeof(r.acct));
		if (bot) r.acct = 0;
		if (!bot && pr) {
			int ping = -1;
			if (TabPrRead(pr, TabPrField::Ping, i, &ping) && ping >= 0 && ping < 2000) r.ping = ping;
		}
		if (team == 2) {
			if (nSurv >= kTabRowsMax) continue;
			// The current team and PlayerInfo admit the row, including dead observers.
			// A previous infected class can persist after a player becomes a survivor.
			const int prop = TeamHudTabCharacter(e, pi);
			TeamHudSlot s;
			// TAB checks the idle owner against the current scoreboard roster.
			SampleSurvivorStatus(s, {e, i, prop, &pi}, r.local, SurvivorName::Player);
			int v = 0;
			const bool prDead = pr && TabPrRead(pr, TabPrField::Alive, i, &v) && v == 0;
			const bool dead = s.dead || prDead;
			if (dead) {
				ForgetSurvivorGear(i);
			} else {
				// Preserve the shorter local-suite interval without sampling gear twice.
				const bool localSuite = r.local && s.present && !LocalIsSpectating() && HudSuitesWanted();
				ReadSurvivorGear(e, i, pi.userid, s.gear, localSuite ? 100u : 250u);
			}
			r.ch = (prop >= 0 && prop < kTeamHudCharMax) ? prop : -1;
			r.hp = dead ? 0 : s.hp;
			r.maxHp = s.maxHp > 0 ? s.maxHp : 100;
			r.tempHp = dead ? 0 : s.tempHp;
			r.dead = dead;
			r.incap = !dead && s.incap;
			r.hanging = !dead && s.hanging;
			r.third = !dead && s.third;
			r.cap = dead ? kTeamCapNone : s.cap;
			r.revive = dead ? -1.f : s.revive;
			r.revives = HudReadEntityIntOr(e, g_offReviveCount, -1);
			if (r.revives < 0 || r.revives > 9) r.revives = -1;
			if (!dead) {
				r.wep = s.gear.wep;
				r.side = s.gear.side;
				r.clip = s.gear.clip;
				r.ammo = s.gear.ammo;
				r.nade = s.gear.nade;
				r.kit = s.gear.kit;
				r.pills = s.gear.pills;
				memcpy(r.melee, s.gear.melee, sizeof(r.melee));
			} else {
				r.wep = r.side = r.nade = r.kit = r.pills = TW_None;
				r.clip = r.ammo = -1;
			}
			const int idleUid = TabBoardSurvivorName(r, pi, s.name, i);
			noteIdleHumanUid(idleUid);
			TabBoardKillsFor(idleUid > 0 ? idleUid : pi.userid, &r.ci, &r.si, &r.sk);
			g_tbRows[nSurv++] = r;
			if (bot) ++g_tbBotN;
			else ++g_tbHumanN;
		} else {
			if (nInf >= kTabRowsMax) continue;
			int zc = HudReadEntityIntOr(e, g_offZombieClass, 0);
			int v = 0;
			if (pr && TabPrRead(pr, TabPrField::ZombieClass, i, &v) && v >= 1 && v <= 8) zc = v;
			if (zc < 1 || zc > 8) zc = 0;
			r.zc = zc;
			r.ghost = TabReadByte(e, g_offIsGhost, 0) != 0;
			if (pr && TabPrRead(pr, TabPrField::Ghost, i, &v)) r.ghost = v != 0;
			r.hp = HudReadEntityIntOr(e, g_offHealth, 0);
			r.maxHp = HudReadEntityIntOr(e, g_offMaxHealth, 0);
			if (pr && TabPrRead(pr, TabPrField::Health, i, &v) && v >= 0 && v <= 100000) r.hp = v;
			if (pr && TabPrRead(pr, TabPrField::MaxHealth, i, &v) && v > 0 && v <= 100000) r.maxHp = v;
			if (r.maxHp <= 0) r.maxHp = r.hp > 0 ? r.hp : 1;
			bool alive = TabReadByte(e, g_offLifeState, 1) == 0;
			if (pr && TabPrRead(pr, TabPrField::Alive, i, &v)) alive = v != 0;
			r.dead = !alive;
			if (r.dead) r.hp = 0;
			// AI SI: only while spawned and alive (dead/unspawned bot slots take no row);
			// with SI status off only human infected (versus) are listed.
			if (bot && (r.dead || !display.showSpecialStatus || zc == 0)) continue;
			TabBoardName(r, pi, nullptr);
			TabBoardKillsFor(TabBoardCreditUid(pi.userid), &r.ci, &r.si, &r.sk);
			g_tbTmpInf[nInf++] = r;
			if (r.local) g_tbLocalInfected = true;
			if (bot) ++g_tbBotN;
			else {
				++g_tbHumanN;
				++infHumans;
			}
		}
	}
	// Idle: the BOT row is already labeled「闲置：名字」. The leftover human
	// survivor/dead-observer slot must not appear as a second row (spectators
	// already skip via idleHumanUidKnown; survivor pass did not).
	{
		int kept = 0;
		for (int i = 0; i < nSurv; ++i) {
			TabBoardRow& r = g_tbRows[i];
			if (!r.bot && idleHumanUidKnown(r.userid)) {
				if (g_tbHumanN > 0) --g_tbHumanN;
				continue;
			}
			if (kept != i) g_tbRows[kept] = r;
			++kept;
		}
		nSurv = kept;
	}
	(void)infHumans;
	// Free spectators: prefer CTerrorPlayerResource (connected + team 1). Entity
	// m_iTeamNum alone misses specs whose pawn is not EntReadable. Idle humans
	// already labeled on a survivor BOT row are not counted again as 旁观.
	bool haveSpecSlot[33]{};
	auto addSpecSlot = [&](int slot) {
		if (slot < 1 || slot > 32 || nSpec >= 32 || haveSpecSlot[slot]) return;
		PlayerInfo pi{};
		if (!EngPlayerInfo(slot, &pi) || !pi.name[0] || PlayerInfoIsBot(pi)) return;
		if (idleHumanUidKnown(pi.userid)) return;
		haveSpecSlot[slot] = true;
		specEnt[nSpec++] = slot;
	};
	if (pr && TabPrHasField(TabPrField::Team) && TabPrHasField(TabPrField::Connected)) {
		for (int i = 1; i <= 32; ++i) {
			int connected = 0, team = 0;
			if (!TabPrRead(pr, TabPrField::Connected, i, &connected) || !connected) continue;
			if (!TabPrRead(pr, TabPrField::Team, i, &team) || team != 1) continue;
			addSpecSlot(i);
		}
	} else {
		for (int i = 1; i <= 32; ++i) {
			void* e = EntGet(i);
			if (!e || !EntReadable(e)) continue;
			if (HudReadEntityIntOr(e, g_offTeam, 0) != 1) continue;
			addSpecSlot(i);
		}
	}
	for (int k = 0; k < nSpec; ++k) {
		PlayerInfo pi{};
		if (!EngPlayerInfo(specEnt[k], &pi) || !pi.name[0]) continue;
		TabBoardRow tmp{};
		TabBoardName(tmp, pi, nullptr);
		if (!tmp.name[0]) continue;
		++g_tbSpecN;
		++g_tbHumanN;
		const size_t have = wcslen(g_tbSpec);
		if (have + wcslen(tmp.name) + 3 < 199) {
			if (have) wcscat(g_tbSpec, en ? L", " : L"\x3001");
			wcscat(g_tbSpec, tmp.name);
		}
	}
	TabRowSort(g_tbRows, nSurv);
	TabRowSort(g_tbTmpInf, nInf);
	// Max rows: survivors first, the local player always kept; cut counts shown per group.
	const int maxRows = display.maxRows < 8 ? 8 : (display.maxRows > 32 ? 32 : display.maxRows);
	int keepSurv = nSurv < maxRows ? nSurv : maxRows;
	int keepInf = nInf < maxRows - keepSurv ? nInf : maxRows - keepSurv;
	if (g_tbLocalInfected && nInf > 0 && keepInf < 1) {
		keepInf = 1; // sorted: local is the first infected row
		keepSurv = maxRows - 1;
	}
	g_tbSurvMore = nSurv - keepSurv;
	g_tbInfMore = nInf - keepInf;
	for (int i = 0; i < keepInf; ++i) g_tbRows[keepSurv + i] = g_tbTmpInf[i];
	nSurv = keepSurv;
	nInf = keepInf;
	g_tbSurvN = nSurv;
	g_tbInfN = nInf;
	g_tbRowN = nSurv + nInf;
	TabBoardUniqueNames(g_tbRows, g_tbRowN);
}

// ---- paint helpers -------------------------------------------------------------
static unsigned long g_tbFontTitle = 0, g_tbFontName = 0, g_tbFontNum = 0, g_tbFontSmall = 0;
static int g_tbPxTitle = 0, g_tbPxName = 0, g_tbPxSmall = 0;
static int g_tbFontEpoch = 0;

static void TabBoardEnsureFonts(int sc, const tab_ui::Design& design) {
	static const tab_ui::Design* fontDesign = nullptr;
	const int fontEpoch = SurfUiFontEpoch();
	const auto& display = TabBoardDisplay();
	const int floorPx = display.style.theme == PanelTheme::Classic ? 0 : kSurfOwnedFontMinPx;
	const int pxT = (std::max)(floorPx, HudScalePxPanel(design.titlePx, sc, display.resolutionScale));
	const int pxN = (std::max)(floorPx, HudScalePxPanel(16, sc, display.resolutionScale));
	const int pxS = (std::max)(floorPx, HudScalePxPanel(12, sc, display.resolutionScale));
	if (fontDesign == &design && g_tbFontTitle && g_tbFontName && g_tbFontNum && g_tbFontSmall
		&& g_tbPxTitle == pxT && g_tbPxName == pxN && g_tbPxSmall == pxS
		&& g_tbFontEpoch == fontEpoch)
		return;
	const int fl = kFontFlagAntiAlias | kFontFlagDropShadow;
	const auto& faces = panel_ui::Typeface(display.style.theme);
	static SurfOwnedHudFont titleFont;
	g_tbFontTitle = SurfAcquireOwnedHudFont(titleFont, pxT, 800, fl, faces.title);
	static SurfOwnedHudFont nameFont;
	g_tbFontName = SurfAcquireOwnedHudFont(nameFont, pxN, 600, fl);
	static SurfOwnedHudFont numberFont;
	g_tbFontNum = SurfAcquireOwnedHudFont(numberFont, pxN, 800, fl, faces.number);
	static SurfOwnedHudFont smallFont;
	g_tbFontSmall = SurfAcquireOwnedHudFont(smallFont, pxS, 700, fl);
	g_tbPxTitle = pxT;
	g_tbPxName = pxN;
	g_tbPxSmall = pxS;
	g_tbFontEpoch = fontEpoch;
	fontDesign = &design;
	g_tbFitGen = -1;
}

// Temp HP inside the pill track: warm amber body + \ slash hatch.
// Distinct from solid HP and from the old low-contrast grey wash.
static void TbPaintTempHpSeg(int x0, int y0, int x1, int y1) {
	if (x1 <= x0 || y1 <= y0) return;
	const int w = x1 - x0;
	const int h = y1 - y0;
	TbFill(x0, y0, x1, y1, 228, 148, 36, 205);
	if (h >= 4)
		TbFill(x0, y0, x1, y0 + 1, 255, 214, 120, 100);
	if (h >= 5)
		TbFill(x0, y1 - 1, x1, y1, 168, 96, 20, 90);
	const int pitch = h >= 7 ? 4 : 3;
	auto slash = [&](int r, int g, int b, int a, int shift) {
		SurfColor(r, g, b, a);
		for (int i = -h + shift; i < w; i += pitch) {
			int ax = x0 + i;
			int ay = y0;
			int bx = x0 + i + h - 1;
			int by = y1 - 1;
			if (bx < x0 || ax >= x1) continue;
			if (ax < x0) {
				const int d = x0 - ax;
				ax = x0;
				ay += d;
			}
			if (bx >= x1) {
				const int d = bx - (x1 - 1);
				bx = x1 - 1;
				by -= d;
			}
			if (ay < y0) {
				const int d = y0 - ay;
				ay = y0;
				ax += d;
			}
			if (by >= y1) {
				const int d = by - (y1 - 1);
				by = y1 - 1;
				bx -= d;
			}
			if (ax > bx || ay > by || ax < x0 || bx >= x1 || ay < y0 || by >= y1) continue;
			SurfLine(ax, ay, bx, by);
		}
	};
	slash(255, 232, 168, 230, 0);
	if (h >= 6) slash(255, 200, 96, 140, 1);
}

static const wchar_t* TabZcTag(int zc) {
	static const wchar_t* k[] = { L"?", L"Sm", L"Bo", L"Hu", L"Sp", L"Jo", L"Ch", L"Wi", L"Ta" };
	return (zc >= 0 && zc <= 8) ? k[zc] : L"?";
}

// Single Latin initial for the solid SI avatar tile (Hunter→H, etc.).
static wchar_t TabZcInitial(int zc) {
	static const wchar_t k[] = { L'?', L'S', L'B', L'H', L'S', L'J', L'C', L'W', L'T' };
	return (zc >= 0 && zc <= 8) ? k[zc] : L'?';
}

static COLORREF TabZcColor(int zc) {
	switch (zc) {
	case 1: return RGB(186, 128, 78);   // Smoker
	case 2: return RGB(150, 186, 72);   // Boomer
	case 3: return RGB(80, 150, 255);   // Hunter
	case 4: return RGB(96, 206, 150);   // Spitter
	case 5: return RGB(240, 170, 60);   // Jockey
	case 6: return RGB(196, 104, 206);  // Charger
	case 8: return RGB(232, 72, 72);    // Tank
	default: return RGB(150, 150, 160);
	}
}

static const wchar_t* TabCapLabel(int cap) {
	switch (cap) {
	case kTeamCapSmoker: return UiText(UiId::TabBoardCapSmoker, L"被舌头拉");
	case kTeamCapHunter: return UiText(UiId::TabBoardCapHunter, L"被猎人扑");
	case kTeamCapJockey: return UiText(UiId::TabBoardCapJockey, L"被猴子骑");
	case kTeamCapCharger: return UiText(UiId::TabBoardCapCharger, L"被牛带走");
	case kTeamCapChargerPummel: return UiText(UiId::TabBoardCapPummel, L"被牛锤地");
	default: return L"";
	}
}

static const wchar_t* TabModeLabel() {
	const char* m = ReadMpGamemode();
	if (!m || !m[0]) return nullptr;
	if (!_stricmp(m, "coop")) return UiText(UiId::TabBoardModeCoop, L"战役");
	if (!_stricmp(m, "realism")) return UiText(UiId::TabBoardModeRealism, L"写实");
	if (!_stricmp(m, "versus")) return UiText(UiId::TabBoardModeVersus, L"对抗");
	if (!_stricmp(m, "survival")) return UiText(UiId::TabBoardModeSurvival, L"生存");
	if (!_stricmp(m, "scavenge")) return UiText(UiId::TabBoardModeScavenge, L"清道夫");
	if (!_strnicmp(m, "mutation", 8)) return UiText(UiId::TabBoardModeMutation, L"突变");
	static wchar_t s_raw[32];
	MultiByteToWideChar(CP_ACP, 0, m, -1, s_raw, 32);
	s_raw[31] = 0;
	return s_raw;
}

static constexpr int kTbWBadge = 30, kTbWSec = 58;
static constexpr int kTbColH = 28, kTbGroupH = 36, kTbSpecH = 26, kTbMoreH = 20;

// z_difficulty only when the client really has it: registered here and
// FCVAR_REPLICATED (server value mirrored). Otherwise nothing is shown.
static const wchar_t* TabDifficultyLabel() {
	static void* s_var = nullptr;
	static DWORD s_findAt = 0;
	const DWORD now = GetTickCount();
	if (!s_var && (!s_findAt || now - s_findAt > 5000u)) {
		s_findAt = now;
		s_var = FindCvarVar("z_difficulty");
	}
	if (!s_var || (CvarFlagsOf(s_var) & 0x2000) == 0) return nullptr; // FCVAR_REPLICATED
	void* parent = CvarParent(s_var);
	if (!parent) parent = s_var;
	static const int kStrOff[] = { 0x24, 0x20, 0x28 };
	for (int j = 0; j < 3; ++j) {
		const uint8_t* slot = (const uint8_t*)parent + kStrOff[j];
		if (!PtrCommitted(slot)) continue;
		const char* s = *(const char* const*)slot;
		if (!s || !PtrCommitted(s)) continue;
		if (!_stricmp(s, "easy")) return UiText(UiId::TabBoardDiffEasy, L"简单");
		if (!_stricmp(s, "normal")) return UiText(UiId::TabBoardDiffNormal, L"普通");
		if (!_stricmp(s, "hard")) return UiText(UiId::TabBoardDiffHard, L"高级");
		if (!_stricmp(s, "impossible")) return UiText(UiId::TabBoardDiffExpert, L"专家");
	}
	return nullptr;
}

void TabBoardDraw(bool preview, bool quiet) {
	if (!preview && !TabBoardShowing()) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 320 || sh < 240) return;
	const bool icons = !quiet;
	TabBoardGather();
	// Steam polls live in ChapStatsAvatarPrefetch. While the board is drawn,
	// only finish uploading RGBA that is already in cache (no Steam here).
	if (icons) TabAvatarUploadTick(1);

	const int rows = g_tbRowN > 0 ? g_tbRowN : 1;
	const bool twoGroups = g_tbSurvN > 0 && g_tbInfN + g_tbInfMore > 0;
	const auto& display = TabBoardDisplay();
	PanelStyleColors ps{};
	PanelStyleResolve(display.style, &ps);
	const bool themed = ps.theme != PanelTheme::Classic;
	if (themed) {
		ps.quiet = quiet;
		panel_ui::Animate(ps, false, 0);
	}
	const auto& design = tab_ui::For(ps.theme);
	const auto d = design.WithWeapons(display.showPrimary, display.showSecondary);
	const int tier = rows > 16 ? 2 : (rows > 8 ? 1 : 0);
	const int rowD = d.rows[tier];
	const int moreLines = (g_tbSurvMore > 0 ? 1 : 0) + (g_tbInfMore > 0 ? 1 : 0);
	const int designH = d.head + kTbColH + rows * rowD + (twoGroups ? kTbGroupH : 0)
		+ moreLines * kTbMoreH + (g_tbSpec[0] ? kTbSpecH : 0) + 8;
	int sc = HudClampScale(display.scale);
	{
		const int maxW = sw * 94 / 100;
		const int maxH = sh * 92 / 100;
		// Below half size the 12px glyph floor would swallow entire columns.
		// Normalize only when automatic scaling would go below manual 50%.
		if (themed && display.resolutionScale) {
			const int raw = HudScalePxPanel(100, 100, true);
			const int step = raw * kHudScaleStep;
			sc = (std::max)(sc, ((kHudScaleMin * 100 + step - 1) / step) * kHudScaleStep);
		}
		const int wantW = HudScalePxPanel(d.width, sc, display.resolutionScale);
		if (wantW > maxW && wantW > 0) sc = sc * maxW / wantW;
		const int wantH = HudScalePxPanel(designH, sc, display.resolutionScale);
		if (wantH > maxH && wantH > 0) sc = sc * maxH / wantH;
		const int fit = sc;
		sc = HudClampScale(sc);
		// HudClampScale rounds to the step; never round up past the fitted size.
		if (sc > fit && sc - kHudScaleStep >= kHudScaleMin) sc -= kHudScaleStep;
	}
	auto U = [&](int n) { return HudScalePxPanel(n, sc, display.resolutionScale); };
	TabBoardEnsureFonts(sc, design);
	if (!g_tbFontName || !g_tbFontSmall) return;

	const int W = U(d.width);
	// Match the actual height of rounded rows; a one-pixel rounding error
	// per row would otherwise clip the last entry on full servers.
	const int rowH = themed ? (std::max)(U(rowD), g_tbPxName + 2) : U(rowD);
	const int headH = themed ? (std::max)(70, U(d.head)) : U(d.head);
	const int colH = themed ? (std::max)(g_tbPxSmall + 4, U(kTbColH)) : U(kTbColH);
	const int gapH = U(kTbGroupH) - U(kTbColH);
	const int H = themed ? headH + colH + rows * rowH + (twoGroups ? gapH + colH : 0)
		+ moreLines * U(kTbMoreH) + (g_tbSpec[0] ? U(kTbSpecH) : 0) + U(8) : U(designH);
	const int x0 = (sw - W) / 2;
	int y0 = (sh - H) * 2 / 5;
	if (y0 < U(12)) y0 = U(12);
	const int x1 = x0 + W;
	const int y1 = y0 + H;
	const int aIr = 236, aIg = 84, aIb = 96;
	const COLORREF cText = ps.text, cMuted = d.muted, cDim = d.dim;
	const COLORREF best = themed ? RGB(ps.hiR, ps.hiG, ps.hiB) : RGB(255, 200, 120);
	const tab_ui::Stage stage{ps, d, x0, y0, x1, headH, sc, display.resolutionScale,
		g_tbFontTitle ? g_tbFontTitle : g_tbFontName, g_tbFontSmall, g_tbPxTitle, g_tbPxSmall};

	PanelStyleDrawFrame(ps, x0, y0, x1, y1, U(8), y0 + headH);
	{
		tab_ui::Header header{};
		char stem[80]{};
		MapHudStem(g_elimLastMap, stem, 80);
		int camp = 0, chap = 0;
		MapHudParse(stem, &camp, &chap);
		const wchar_t* campName = MapHudCampaignName(camp);
		const wchar_t* readableName = campName ? campName : MapHudMissionName(stem, false);
		if (!readableName) readableName = MapHudMissionName(stem, true);
		wchar_t stemW[80]{};
		MultiByteToWideChar(CP_ACP, 0, stem, -1, stemW, 80);
		stemW[79] = 0;
		auto& title = header.title;
		wcsncpy(title, readableName ? readableName : (stemW[0] ? stemW : L"Left 4 Dead 2"), 127);
		auto& sub = header.detail;
		auto& chapW = header.chapter;
		int total = 0; MapHudChapterCounts(stem, &chap, &total);
		if (chap > 0 && total > 0)
			swprintf_s(chapW, 48, UiText(UiId::TabBoardChapterOf, L"第 %d/%d 关"), chap, total);
		else if (chap > 0)
			swprintf_s(chapW, 48, UiText(UiId::TabBoardChapter, L"第 %d 关"), chap);
		const wchar_t* mode = TabModeLabel();
		const wchar_t* diff = TabDifficultyLabel();
		const wchar_t* detail = campName ? stemW : MapHudMissionName(stem, true);
		if (!detail) detail = readableName ? L"" : stemW;
		else if (readableName && !wcscmp(detail, readableName)) detail = L"";
		// ASCII " / " only — Yahei via ISurface often lacks U+00B7 (·) and draws '?'.
		swprintf_s(sub, 192, L"%s%s%s%s%s", detail,
			detail[0] && mode ? L" / " : L"", mode ? mode : L"",
			diff && (detail[0] || mode) ? L" / " : L"", diff ? diff : L"");
		header.survivors = g_tbSurvN + g_tbSurvMore;
		header.infected = g_tbInfN + g_tbInfMore;
		header.spectators = g_tbSpecN;
		header.localInfected = g_tbLocalTeam == 3;
		d.header(stage, header);
	}

	// Name fitting only when a fresh sample or font arrived.
	static int fitWidth = 0;
	if (g_tbFitGen != g_tbGatherGen || fitWidth != U(d.nameWidth)) {
		fitWidth = U(d.nameWidth);
		g_tbFitGen = g_tbGatherGen;
		for (int i = 0; i < g_tbRowN; ++i)
			panel_text::Player(g_tbRows[i].fit, g_tbRows[i].name, g_tbRows[i].display, fitWidth, g_tbFontName);
	}

	const int avS = U(tier == 2 ? 18 : (tier == 1 ? 24 : 32));
	const int tagH = U(tier == 2 ? 16 : (tier == 1 ? 20 : 24));
	const int barH = U(d.barHeight[tier]);
	const int stH = U(tier == 2 ? 16 : (tier == 1 ? 18 : 20));
	const int stPad = U(tier == 2 ? 5 : 7);
	const int wepH = U(tier == 2 ? 17 : (tier == 1 ? 22 : 26));
	const int itemS = U(tier == 2 ? 16 : (tier == 1 ? 20 : 24));
	const bool siDetail = display.showSpecialStatus;
	int y = y0 + headH;
	auto columnHeader = [&](int team) {
		stage.Columns(y, colH, team == 3, team != 3 || siDetail);
		y += colH;
	};
	auto moreLine = [&](int n) {
		if (n <= 0) return;
		wchar_t t[48]{};
		swprintf_s(t, 48, UiText(UiId::TabBoardMore, L"还有 %d 人"), n);
		TbText(g_tbFontSmall, x0 + U(d.name), y + U(kTbMoreH) / 2, g_tbPxSmall, cDim, t);
		y += U(kTbMoreH);
	};
	bool specDrawn = false;
	auto spectatorLine = [&]() {
		if (specDrawn || !g_tbSpec[0]) return;
		specDrawn = true;
		const int fy0 = y + U(4);
		TbFill(x0 + U(12), fy0, x1 - U(12), fy0 + 1, 255, 255, 255, 22);
		const int cy = fy0 + U(kTbSpecH) / 2;
		wchar_t line[260]{};
		swprintf_s(line, 260, L"%s%s", UiText(UiId::TabBoardSpecPrefix, L"旁观："), g_tbSpec);
		const int maxW = W - U(40);
		panel_text::Fit(line, maxW, g_tbFontSmall);
		TbText(g_tbFontSmall, x0 + U(20), cy, g_tbPxSmall, cMuted, line);
		y += U(kTbSpecH);
	};

	if (g_tbRowN <= 0) {
		columnHeader(2);
		TbTextCenter(g_tbFontName, (x0 + x1) / 2, y + rowH / 2, g_tbPxName, cMuted,
			UiText(UiId::TabBoardNoData, L"暂无玩家数据"));
		y += rowH;
	}

	TeamHudSetIconAlpha(255);
	for (int i = 0; i < g_tbRowN; ++i) {
		TabBoardRow& r = g_tbRows[i];
		if (i == 0) {
			if (r.team == 3) spectatorLine();
			columnHeader(r.team);
		}
		else if (r.team != g_tbRows[i - 1].team) {
			moreLine(g_tbRows[i - 1].team == 2 ? g_tbSurvMore : g_tbInfMore);
			spectatorLine();
			y += gapH;
			columnHeader(r.team);
		}
		const int ry0 = y, ry1 = y + rowH, cy = y + rowH / 2;
		const bool inf = r.team == 3;
		const bool detail = !inf || siDetail;
		const auto& v = inf ? d.infected : d.survivors;
		if (r.local && !themed) {
			TbFill(x0 + U(8), ry0 + 1, x1 - U(8), ry1 - 1, ps.hiR, ps.hiG, ps.hiB, 34);
			TbFill(x0 + U(8), ry0 + 1, x0 + U(11), ry1 - 1, ps.hiR, ps.hiG, ps.hiB, 255);
		} else if (ps.zebra && (i & 1)) {
			TbFill(x0 + U(8), ry0 + 1, x1 - U(8), ry1 - 1, ps.rowR, ps.rowG, ps.rowB, ps.bgA);
		}
		if (d.row) d.row(stage, ry0 + 1, ry1 - 1, r.local, inf);
		const bool dim = r.dead;
		// Character / class tag (class hidden when SI status is off).
		{
			COLORREF tc = inf ? (detail ? TabZcColor(r.zc) : RGB(aIr, aIg, aIb)) : TeamHudCharColor(r.ch);
			int br = GetRValue(tc), bg = GetGValue(tc), bb = GetBValue(tc);
			if (dim && detail) { br = br / 3 + 30; bg = bg / 3 + 30; bb = bb / 3 + 34; }
			const int left = stage.X(d.tag), top = cy - tagH / 2, right = stage.X(d.tag + kTbWBadge);
			if (themed)
				panel_ui::Slab(ps, left, top, right, top + tagH, RGB(br, bg, bb), 229);
			else
				TbFillRound(left, top, right, top + tagH, U(5), br, bg, bb, 235);
			TbTextCenter(g_tbFontSmall, x0 + U(d.tag + kTbWBadge / 2), cy, g_tbPxSmall,
				RGB(255, 255, 255), inf ? (detail ? TabZcTag(r.zc) : L"SI") : TabCharTag(r.ch));
		}
		// Avatar: Steam first, then a game portrait, with a class tile if unavailable.
		{
			const int ax = x0 + U(d.avatar), ay = cy - avS / 2;
			TbFill(ax - 1, ay - 1, ax + avS + 1, ay + avS + 1, 255, 255, 255, 40);
			TbFill(ax, ay, ax + avS, ay + avS, 30, 36, 46, 255);
			int tex = r.acct ? TabAvatarTex(r.acct) : -1;
			if (tex < 0 && icons && !inf && r.ch >= 0)
				tex = TeamHudBindFace(r.ch, r.incap);
			if (tex < 0 && icons && inf) tex = HudBindInfectedPortrait(r.zc);
			if (tex >= 0) {
				SurfColor(255, 255, 255, 255);
				SurfDrawTextured(ax, ay, ax + avS, ay + avS, tex);
			} else if (inf) {
				const COLORREF zc = detail ? TabZcColor(r.zc) : RGB(aIr, aIg, aIb);
				TbFill(ax, ay, ax + avS, ay + avS, GetRValue(zc) / 2, GetGValue(zc) / 2, GetBValue(zc) / 2, 255);
				wchar_t letter[2] = { TabZcInitial(r.zc), 0 };
				TbTextCenter(g_tbFontName ? g_tbFontName : g_tbFontSmall, ax + avS / 2, cy,
					g_tbPxName > 0 ? g_tbPxName : g_tbPxSmall, RGB(255, 255, 255), letter);
			}
			if (dim && detail) TbFill(ax, ay, ax + avS, ay + avS, 0, 0, 0, 150);
		}
		// Name.
		{
			COLORREF nc = cText;
			if (r.local) nc = themed ? stage.accent() : RGB(255, 226, 168);
			else if (r.bot) nc = themed ? cMuted : RGB(186, 194, 208);
			if (dim && detail) nc = cDim;
			TbText(g_tbFontName, x0 + U(d.name), cy, g_tbPxName, nc, r.fit);
		}
		// Downs this life: one amber pip after the first down; none at 0 and none once
		// black-and-white (the B&W badge says it).
		const bool pip = tier < 2 && !inf && !r.dead && r.revives == 1 && !r.third;
		// Health bar + numbers.
		if (detail) {
			const int bx = stage.X(v.hp), bh = barH;
			const int by = cy - bh / 2 - (pip ? U(3) : 0);
			int fr = GetRValue(d.healthy), fg = GetGValue(d.healthy), fb = GetBValue(d.healthy);
			int cap = r.maxHp > 0 ? r.maxHp : 100;
			const int hp = r.hp > 0 ? r.hp : 0;
			if (inf) { fr = aIr; fg = aIg; fb = aIb; }
			else if (r.incap || r.hanging) { fr = 226; fg = 64; fb = 64; cap = 300; }
			else if (r.third) { fr = 226; fg = 228; fb = 232; }
			else {
				const int eff = r.hp + r.tempHp;
				if (eff < 25) { fr = 234; fg = 84; fb = 84; }
				else if (eff < 40) { fr = 238; fg = 192; fb = 72; }
			}
			if (cap < 1) cap = 1;
			const int tempHp = !inf && !r.dead && !r.incap && !r.hanging && r.tempHp > 0 ? r.tempHp : 0;
			wchar_t num[16]{};
			const long long total = (long long)hp + tempHp;
			if (!r.dead) swprintf_s(num, L"%lld", total);
			int bw = U(v.barWidth);
			if (themed && total > 999) {
				const int room = stage.X(v.status) - bx - U(14) - SurfTextWFont(g_tbFontNum, num);
				bw = (std::clamp)(room, U(10), bw);
			}
			TbFillRound(bx, by, bx + bw, by + bh, themed ? 0 : bh / 2, 255, 255, 255, 26);
			const int barHp = hp < cap ? hp : cap;
			const int barTempHp = tempHp < cap - barHp ? tempHp : cap - barHp;
			const int wHp = (int)((long long)bw * barHp / cap);
			const int wT = (int)((long long)bw * barTempHp / cap);
			if (!r.dead && wHp > 0) {
				TbFillRound(bx, by, bx + wHp, by + bh, themed ? 0 : bh / 2, fr, fg, fb, 255);
				// Square the right join when temp follows — rounded solid alone leaves a gap.
				if (!themed && wT > 0) {
					int rr = bh / 2;
					if (rr > 10) rr = 10;
					if (rr > wHp / 2) rr = wHp / 2;
					if (rr > 0) TbFill(bx + wHp - rr, by, bx + wHp, by + bh, fr, fg, fb, 255);
				}
			}
			if (wT > 0)
				TbPaintTempHpSeg(bx + wHp, by, bx + wHp + wT, by + bh);
			if (d.gauge) d.gauge(stage, bx, by, bw, bh, r.dead ? 0 : wHp, wT, RGB(fr, fg, fb));
			const int nx = bx + bw + U(10);
			const COLORREF numC = r.dead ? cDim : RGB(fr, fg, fb);
			if (r.dead) {
				TbText(g_tbFontNum, nx, cy, g_tbPxName, numC, L"\x2014");
			} else {
				TbText(g_tbFontNum, nx, cy, g_tbPxName, numC, num);
				if (tempHp > 0) {
					wchar_t left[20]{}, mid[12]{};
					swprintf_s(left, 20, L"(%d+", hp);
					swprintf_s(mid, 12, L"%d", tempHp);
					int x = nx + SurfTextWFont(g_tbFontNum, num) + U(3);
					const int leftW = SurfTextWFont(g_tbFontSmall, left);
					const int midW = SurfTextWFont(g_tbFontSmall, mid);
					const int rightW = SurfTextWFont(g_tbFontSmall, L")");
					if (x + leftW + midW + rightW <= stage.X(v.status - 4)) {
						TbText(g_tbFontSmall, x, cy, g_tbPxSmall, numC, left);
						TbText(g_tbFontSmall, x + leftW, cy, g_tbPxSmall, RGB(255, 198, 96), mid);
						TbText(g_tbFontSmall, x + leftW + midW, cy, g_tbPxSmall, numC, L")");
					}
				}
			}
			if (pip) {
				const int py = by + bh + U(4), ps = U(6);
				TbFill(bx, py, bx + ps, py + ps, 240, 196, 64, 255);
			}
		}
		// Up to three marks: one primary condition, a rescue and black-and-white.
		if (detail) {
			tab_ui::StateMark marks[3]{};
			int count = 0;
			if (r.dead) {
				marks[count++] = {inf ? UiText(UiId::TabBoardStRespawn, L"待重生") :
					UiText(UiId::TabBoardStDead, L"死亡"), RGB(70, 74, 86), 235, RGB(196, 202, 212)};
			} else if (inf) {
				if (r.ghost) marks[count++] = {UiText(UiId::TabBoardStGhost, L"灵魂"), RGB(104, 112, 200)};
				else marks[count++] = {UiText(UiId::TabBoardStAlive, L"存活"), RGB(aIr, aIg, aIb), 200};
			} else {
				if (r.cap) marks[count++] = {TabCapLabel(r.cap), TeamHudCapColor(r.cap)};
				else if (r.hanging) marks[count++] = {UiText(UiId::TabBoardStHang, L"挂边"), RGB(230, 140, 40)};
				else if (r.incap) marks[count++] = {UiText(UiId::TabBoardStDown, L"倒地"), RGB(206, 54, 54)};
				if ((r.incap || r.hanging) && r.revive >= 0.f && !r.cap)
					marks[count++] = {UiText(UiId::TabBoardStRevive, L"救援中"), RGB(56, 132, 220)};
				if (r.third)
					marks[count++] = {UiText(UiId::TabBoardStBw, L"黑白"), RGB(236, 236, 236), 245, RGB(18, 18, 22), true};
			}
			stage.States(v, cy, stH, stPad, marks, count);
		}
		if (!inf) {
			// Weapons (same letterbox icons as the teammate HUD) + items. During HUD
			// quiet no material icons are touched.
			if (!r.dead && icons) {
				if (d.HasPrimary() && r.wep != TW_None) {
					const int priX = x0 + U(d.primary);
					int iconW = U(d.primaryWidth - 6);
					wchar_t ammoText[12]{};
					int ammoX = 0;
					if (tier < 2 && r.clip >= 0 && WeaponUsesPrimaryOrSideSlot(r.wep)) {
						if (r.ammo >= 0)
							swprintf_s(ammoText, L"%d/%d", r.clip, r.ammo);
						else
							swprintf_s(ammoText, L"%d", r.clip);
						ammoX = x0 + U(d.primary + d.primaryWidth - 2) - SurfTextWFont(g_tbFontSmall, ammoText);
						const int budget = ammoX - priX - U(4);
						if (ammoX >= priX && budget < iconW) iconW = budget;
					}
					if (iconW > 0)
						TeamHudDrawWepIconLetterbox(priX, cy - wepH / 2, iconW, wepH, r.wep, nullptr);
					if (ammoText[0] && ammoX >= priX)
						TbText(g_tbFontSmall, ammoX, cy + U(1), g_tbPxSmall,
							r.clip == 0 ? RGB(234, 84, 84) : RGB(206, 212, 222), ammoText);
				} else if (d.HasPrimary()) {
					TbText(g_tbFontSmall, x0 + U(d.primary), cy, g_tbPxSmall, cDim, L"\x2014");
				}
				if (d.HasSecondary() && r.side != TW_None) {
					TeamHudDrawWepIconLetterbox(x0 + U(d.secondary), cy - wepH / 2, U(kTbWSec - 4), wepH, r.side,
						r.side == TW_Melee ? r.melee : nullptr);
				} else if (d.HasSecondary()) {
					TbText(g_tbFontSmall, x0 + U(d.secondary), cy, g_tbPxSmall, cDim, L"\x2014");
				}
				const int is = itemS, ig = U(5);
				const int kinds[3] = { r.nade, r.kit, r.pills };
				for (int k = 0; k < 3; ++k) {
					const int ix = x0 + U(d.items) + k * (is + ig);
					if (kinds[k] != TW_None) {
						TeamHudDrawIcon(ix, cy - is / 2, is, is, kinds[k], nullptr);
					} else {
						TbFill(ix + is / 2 - U(2), cy - U(2), ix + is / 2 + U(2), cy + U(2), 255, 255, 255, 34);
					}
				}
			}
			wchar_t n[16]{};
			swprintf_s(n, 16, L"%d", r.ci);
			TbTextRight(g_tbFontNum, x0 + U(d.ci), cy, g_tbPxName, dim ? cDim : cText, n);
			swprintf_s(n, 16, L"%d", r.si);
			TbTextRight(g_tbFontNum, x0 + U(d.si), cy, g_tbPxName, dim ? cDim : best, n);
		} else if (!r.bot) {
			wchar_t n[16]{};
			swprintf_s(n, 16, L"%d", r.sk);
			TbTextRight(g_tbFontNum, x0 + U(d.si), cy, g_tbPxName, best, n);
		}
		// Ping / BOT.
		if (r.bot) {
			const int w = SurfTextWFont(g_tbFontSmall, L"BOT") + stPad * 2;
			stage.Badge(stage.X(d.ping) - w, cy, stH, stPad, L"BOT", RGB(60, 68, 84), 235, RGB(176, 186, 202));
		} else if (r.ping >= 0) {
			wchar_t p[16]{};
			swprintf_s(p, 16, L"%d", r.ping);
			const COLORREF pc = r.ping < 70 ? d.healthy : (r.ping < 140 ? RGB(238, 192, 72) : RGB(234, 84, 84));
			const int right = stage.X(d.ping);
			const int unit = SurfTextWFont(g_tbFontSmall, L"ms") + U(3);
			const bool showUnit = !themed || unit + SurfTextWFont(g_tbFontNum, p) <= right - stage.X(d.si + 4);
			if (showUnit) TbText(g_tbFontSmall, right - unit + U(3), cy + U(1), g_tbPxSmall, cMuted, L"ms");
			TbTextRight(g_tbFontNum, right - (showUnit ? unit : 0), cy, g_tbPxName, pc, p);
		} else {
			TbTextRight(g_tbFontSmall, x0 + U(d.ping), cy, g_tbPxSmall, cDim, L"\x2014");
		}
		// Row divider.
		if (i + 1 < g_tbRowN && g_tbRows[i + 1].team == r.team)
			TbFill(x0 + U(16), ry1 - 1, x1 - U(16), ry1, 255, 255, 255, 14);
		y = ry1;
	}
	if (g_tbRowN > 0) {
		const bool lastSurv = g_tbRows[g_tbRowN - 1].team == 2;
		moreLine(lastSurv ? g_tbSurvMore : g_tbInfMore);
		if (lastSurv) spectatorLine();
		if (lastSurv && g_tbInfMore > 0) {
			// Every infected row was cut: keep the group header and its count.
			y += gapH;
			columnHeader(3);
			moreLine(g_tbInfMore);
		}
	}
	spectatorLine();
	TeamHudSetIconAlpha(255);
}

// Keep account order from the visible board before the live player-slot fallback.
int TabAvatarBoardAccounts(uint32_t* accounts, int capacity) {
	int count = 0;
	for (int i = 0; i < g_tbRowN && i < kTabRowsMax && count < capacity; ++i) {
		if (!g_tbRows[i].bot && g_tbRows[i].acct) accounts[count++] = g_tbRows[i].acct;
	}
	return count;
}

static void TabBoardCountKindKill(int uid, int kind) {
	if (!TabBoardEnabled() || uid <= 0) return;
	TabBoardRecordKill(TabBoardCreditUid(uid), kind);
}

void TabBoardCountKill(int uid, bool si) { TabBoardCountKindKill(uid, si ? 1 : 0); }

void TabBoardUncountCiKill(int uid) {
	if (uid <= 0) return;
	TabBoardUndoCommonKill(TabBoardCreditUid(uid));
}

void TabBoardOnPlayerDeath(void* ev) {
	if (!TabBoardEnabled() || !ev) return;
	const int atk = EvInt(ev, "attacker", 0);
	const int vic = EvInt(ev, "userid", 0);
	if (atk <= 0 || atk == vic) return;
	const int kind = KillFeedVicKind(EvStr(ev, "victimname"));
	if (kind >= kKfVicHunter && kind <= kKfVicTank) { // SI incl. Tank; no witch/commons
		const int credited = TabBoardCreditUid(atk);
		if (!CkptZombieKillsReady()) TabBoardRecordKill(credited, 1);
		else if (credited != atk) TabBoardIdleSpecialKill(credited, atk);
		return;
	}
	// Survivor player killed: credit an infected attacker (versus board column).
	const int ve = vic > 0 ? EngPlayerForUserID(vic) : 0;
	const int ae = EngPlayerForUserID(atk);
	void* vp = ve > 0 ? EntGet(ve) : nullptr;
	void* ap = ae > 0 ? EntGet(ae) : nullptr;
	if (!vp || !ap || !EntReadable(vp) || !EntReadable(ap) || g_offTeam < 0 || g_offTeam > 0x4000) return;
	const int* vt = (const int*)((const uint8_t*)vp + g_offTeam);
	const int* at = (const int*)((const uint8_t*)ap + g_offTeam);
	if (PtrCommitted(vt) && PtrCommitted(at) && *vt == 2 && *at == 3)
		TabBoardCountKindKill(atk, 2);
}

static bool TabBoardPreviewActive() {
	return HudMenuPage(kMenuPageTabBoard) || HudMenuPage(kMenuPageTabBoardStyle);
}

void TabBoardPaint(bool quiet) {
	TabBoardDraw(TabBoardPreviewActive(), quiet);
}
