"""Expand game_events bus externs and export bus-owned symbols."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUS_EXTERN = ROOT / "src/skeeto/core/skeeto_game_events_bus_externs.h"
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
GAME_EVENTS = ROOT / "src/skeeto/core/skeeto_game_events.cpp"

BUS_EXTERN_BODY = r'''#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "skeeto_mainui_services.h"
#include <Windows.h>
#include <atomic>

extern std::atomic<bool> g_ready;
extern std::atomic_bool g_run;
extern volatile LONG g_fireCalls;
extern int g_evtLogLeft;
extern int g_localUserId;
extern std::atomic_int g_campaignMapEpoch;
extern std::atomic_bool g_campaignRoundReset;
extern std::atomic<int> g_eclipseVanilla;
extern std::atomic_bool g_policyDirty;
extern std::atomic_bool g_fastLoadLocalTransitionEnabled;
extern std::atomic_bool g_fastLoadLocalLevel;
extern std::atomic_bool g_fastLoadLocalTransitionPending;
extern bool g_optMainMenuUi;
extern bool g_optMainUiBattleArchive;
extern bool g_mainUiBattlePending;
extern bool g_mainUiBattleCaptured;
extern DWORD g_mainUiBattleStart;

extern int g_offOriginCommon;
extern int g_offOrigin;
extern int g_deathLogLeft;
extern int g_skipLogLeft;
extern int g_meleeKillEnt;
extern DWORD g_meleeKillAt;
extern int g_meleeKillUid;

struct GameEventsCiKillUndo {
	int uid = 0;
	bool elimCi = false;
	bool elimHsPool = false;
	bool elimHs = false;
	bool tabCi = false;
	bool valid = false;
};
extern GameEventsCiKillUndo g_ciKillUndo;

struct ElimTankDedupSlot { int uid; DWORD at; };
extern ElimTankDedupSlot g_elimTankDedup[4];
extern DWORD g_elimTankUnmatchedAt[2][4];

extern SRWLOCK g_mainUiServerLock;
extern MainUiServerRecord g_mainUiCurrentServer;
extern std::atomic_uint g_mainUiServerGeneration;

enum : int {
	kBcIdle = 0,
	kBcPaint,
	kBcEvent,
	kBcHit,
	kBcLevelInit,
	kBcXhair,
	kBcWorker,
	kBcSettings,
	kBcMenu
};

void RefreshLocalUserId();
void Log(const char* fmt, ...);
const char* EvName(void* ev);
void CrashMark(int bc);

void MainUiHubCaptureLive(int result);
void HudMapEnterStableArm(const char* why);
void HudPostMissionQuietBegin(const char* why);
void XhairHideNow();

bool TabBoardEnabled();
void TabBoardOnPlayerDeath(void* ev);
void TabBoardCountKill(int uid, bool si);
void TabBoardUncountCiKill(int uid);

void HazHudOnSpitterDeath(void* ev);
void HazHudOnSpitBurst();
void HazHudClearZones();
void SilentSiOnPlayerSpawn(void* ev);
void SilentSiClear(bool suppressExisting = false);
void FinaleRescueHudStart(const char* eventName);
void FinaleRescueHudClear();
void FinaleRescueHudOnTankSpawn();
void FinaleRescueHudOnVehicleReady();
void TankRockNoticeOnAbilityUse(void* ev);
void TankRockNoticeOnRockKilled();
void TankRockNoticeClearUser(int userId);
void TankRockNoticeClear();
void AdrenHudOnLocalUsed();
'''

INCLUDE_INSERT = (
    '#include "skeeto_script_extras.h"\n',
    '#include "skeeto_script_extras.h"\n#include "skeeto_script_extras_externs.h"\n'
    '#include "skeeto_elim_hud_settings.h"\n'
    '#include "skeeto_client_dmg_num_externs.h"\n'
    '#include "skeeto_no_corpse_externs.h"\n'
    '#include "skeeto_stagger_hud.h"\n'
    '#include "skeeto_screenfade.h"\n'
    '#include "skeeto_acid_outline.h"\n'
    '#include "skeeto_escui_editor.h"\n'
    '#include "skeeto_chapstats_roster.h"\n'
    '#include "skeeto_tab_input.h"\n'
    '#include "skeeto_tab_board_state.h"\n',
)

BUS_REPLACES = [
    ("static int g_deathLogLeft", "int g_deathLogLeft"),
    ("static int g_skipLogLeft", "int g_skipLogLeft"),
    ("static int g_meleeKillEnt", "int g_meleeKillEnt"),
    (
        "static struct { int uid; bool elimCi, elimHsPool, elimHs, tabCi; bool valid; } g_ciKillUndo{};",
        "GameEventsCiKillUndo g_ciKillUndo{};",
    ),
    ("static ElimTankDedupSlot g_elimTankDedup", "ElimTankDedupSlot g_elimTankDedup"),
    ("static DWORD g_elimTankUnmatchedAt", "DWORD g_elimTankUnmatchedAt"),
    ("static SRWLOCK g_mainUiServerLock", "SRWLOCK g_mainUiServerLock"),
    ("static MainUiServerRecord g_mainUiCurrentServer", "MainUiServerRecord g_mainUiCurrentServer"),
    ("static std::atomic_uint g_mainUiServerGeneration", "std::atomic_uint g_mainUiServerGeneration"),
    ("static bool g_optMainUiBattleArchive", "bool g_optMainUiBattleArchive"),
    ("static DWORD g_mainUiBattleStart", "DWORD g_mainUiBattleStart"),
    ("static bool g_mainUiBattleCaptured", "bool g_mainUiBattleCaptured"),
    ("static bool g_mainUiBattlePending", "bool g_mainUiBattlePending"),
    ("static void CrashMark(int bc)", "void CrashMark(int bc)"),
    ("static const char* EvName(void* ev)", "const char* EvName(void* ev)"),
    ("static void MainUiHubCaptureLive(int result)", "void MainUiHubCaptureLive(int result)"),
    ("static void HudMapEnterStableArm(const char* why)", "void HudMapEnterStableArm(const char* why)"),
    ("static void HudPostMissionQuietBegin(const char* why)", "void HudPostMissionQuietBegin(const char* why)"),
    ("static void XhairHideNow()", "void XhairHideNow()"),
    ("static void TabBoardOnPlayerDeath(void* ev)", "void TabBoardOnPlayerDeath(void* ev)"),
    ("static void TabBoardCountKill(int uid, bool si)", "void TabBoardCountKill(int uid, bool si)"),
    ("static void TabBoardUncountCiKill(int uid)", "void TabBoardUncountCiKill(int uid)"),
    ("static void HazHudOnSpitBurst()", "void HazHudOnSpitBurst()"),
    ("static void HazHudClearZones()", "void HazHudClearZones()"),
]

BUS_PREAMBLE = '#include "skeeto_game_events_bus_externs.h"\n'


def main() -> None:
    BUS_EXTERN.write_text(BUS_EXTERN_BODY, encoding="utf-8", newline="\n")

    rt = RUNTIME.read_text(encoding="utf-8", errors="replace")
    if BUS_PREAMBLE.strip() not in rt:
        rt = rt.replace(
            '#include "skeeto_game_events.h"\n',
            '#include "skeeto_game_events.h"\n' + BUS_PREAMBLE,
            1,
        )
    for old, new in BUS_REPLACES:
        rt = rt.replace(old, new)
    RUNTIME.write_text(rt, encoding="utf-8", newline="\n")

    ge = GAME_EVENTS.read_text(encoding="utf-8", errors="replace")
    old, new = INCLUDE_INSERT
    if new.strip() not in ge:
        ge = ge.replace(old, new, 1)
    GAME_EVENTS.write_text(ge, encoding="utf-8", newline="\n")
    print("wave_f8_bus_externs: ok")


if __name__ == "__main__":
    main()