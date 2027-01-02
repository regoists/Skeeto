"""Regression coverage for actual Paint-owned world exit and ready reset."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import block, compile_run, locate

PREFIX = r"""
#include <atomic>
#include <cassert>
#include <cstring>
using DWORD=unsigned;
static std::atomic_bool g_mapEnterGameThreadResetPending{false}, g_mapEnterCvarReapplyPending{false};
static std::atomic_bool g_paintLoading{false}, g_paintInGame{false};
static std::atomic<DWORD> g_levelInitResetRequestedAt{0};
static unsigned menuCloses=0, identityQueries=0, tick=50;
using LONG=int;
static DWORD GetTickCount(){return tick;}
static int g_localUserId=-1, user=42;
static DWORD g_lastLocalUidRefreshAt=0, g_idleSwapHudQuietUntil=0;
static std::atomic_bool g_listenHost{false};
static bool g_hudPostMissionQuiet=false;
struct PlayerInfo {int userid;char name[32];};
static int EngLocal(){return 2;}
static bool EngPlayerInfo(int, PlayerInfo* info){
    ++identityQueries;
    info->userid=user;
    return user>0;
}
static void (*closeMenu)();
static void MenuForceClose(){++menuCloses; if(closeMenu) closeMenu();}
static unsigned feedbackClears=0, teamClears=0, survivorClears=0, disconnects=0, healthClears=0;
static unsigned bindingRepairs=0, quietClears=0, catalogCancels=0, crosshairClears=0;
static bool g_feedbackCatalogRecoveryRunning=false, g_mapRoundStartSeen=true;
static int descriptor=0, g_feedbackCatalogReadAt=0, g_feedbackCatalogMountState=-1;
static void* g_listenerManagerAtRegistration=&descriptor, *g_events=&descriptor;
static void CfXhairBoundaryReset(){++crosshairClears;}
static unsigned networkClears=0, shotResets=0;
static void ClientUxResetShotCues(){++shotResets;}
static void NetGraphHudClearSample(){++networkClears;}
static unsigned streak=0, hides=0, offsets=0, elimClears=0;
static DWORD g_spawnQuietUntil=0;
static bool persistentKills=false;
static unsigned killBoundaries=0;
static void ElimPersistApplyLoaded(){}
static bool ElimPersistOnWorldBoundary(bool disconnected){
    ++killBoundaries;
    if(!disconnected || persistentKills) return false;
    ++elimClears;
    return true;
}
static std::atomic_bool g_overlayBoundaryClearPending{false};
static void HitFeedbackResetStyleStreaks(){streak=0;}
static void HitFeedbackClearOnMapBoundary(){++feedbackClears;HitFeedbackResetStyleStreaks();}
static void XhairHideNow(){++hides;}
static void LocalPlayInvalidateCharacterOffset(){++offsets;}
static void ElimRememberMap(const char* name){assert(!name);}
static void DamageKillHudOnDisconnect(){++disconnects;}
static unsigned idleKillResets=0;
static void ChapStatsResetIdleKills(){++idleKillResets;}
static void TeamHudResetSurvivorSetCache(){++survivorClears;}
static unsigned suiteClears=0;
static void HudSuitesReset(){++suiteClears;}
static void TeamHudResetRuntimeState(){++teamClears;}
static void SiHealthResetCombatCache(){++healthClears;}
static std::atomic_bool g_ready{true};
static int g_pod=0;
static bool allEvents=true, sawLast=false;
using RemoveListenerFn=void(*)(void*,void*);
static void Remove(void* manager,void* pod){
    assert(manager==g_events && pod==&g_pod); ++bindingRepairs;
}
static RemoveListenerFn VGet(void*,int index){assert(index==5);return Remove;}
static bool IsExec(void*){return true;}
static bool GameEventsAddListener(const char* name){
    if(!strcmp(name,"jockey_headshot")) sawLast=true;
    return allEvents || !strcmp(name,"melee_kill");
}
static void HudPostMissionQuietClear(const char*){++quietClears;}
static void DlcCatalogRecoveryCancel(){++catalogCancels;}
static void Log(const char*,...){}
"""

CASES = r"""
static void Frame(bool connected,bool playable,bool loading) {
    g_paintInGame=playable;
    g_paintLoading=loading;
    PumpClientWorldTransition(connected,playable,loading);
    PumpGameThreadMapEnterReset();
    assert(suiteClears==teamClears && shotResets==feedbackClears);
    assert(idleKillResets==disconnects);
}
static void Arm(){
    g_mapEnterGameThreadResetPending=true;
    g_mapEnterCvarReapplyPending=true;
    g_levelInitResetRequestedAt=42;
}
int main(){
    Frame(false,false,false); // Idle Paints do not clear repeatedly.
    g_levelInitResetRequestedAt=42; // short interruption after an already consumed arm
    streak=8;
    Frame(true,true,false);
    assert(feedbackClears==0 && disconnects==0 && menuCloses==1 && !streak);
    assert(g_spawnQuietUntil==tick+3000 && offsets==1 && !elimClears);
    IdleSwapHudOnSwapEvent("player_bot_replace",42,27);
    assert(IdleSwapHudQuietActive() && !IdleSwapDeferEntityHud(true));
    assert(identityQueries==1 && g_localUserId==42);
    tick+=150;
    IdleSwapHudOnSwapEvent("bot_player_replace",27,42); // the burst must not extend it
    tick+=250; assert(!IdleSwapHudQuietActive());
    IdleSwapHudOnSwapEvent("bot_player_replace",27,42);
    tick+=699; assert(IdleSwapHudQuietActive());
    user=101;
    Arm();
    Frame(false,false,true); // Missing connection flag while loading is not disconnect.
    Frame(false,false,true);
    assert(feedbackClears==1 && teamClears==1 && disconnects==0 && menuCloses==2);
    assert(g_mapEnterGameThreadResetPending && g_mapEnterCvarReapplyPending);
    assert(hides==1 && !elimClears && killBoundaries==1);
    tick+=12000; // A slow load must still coalesce into a single reset.
    g_feedbackCatalogRecoveryRunning=true;
    Frame(true,true,false);
    assert(feedbackClears==2 && teamClears==2 && healthClears==1 && quietClears==1);
    assert(catalogCancels==1 && bindingRepairs==0);
    assert(!g_mapEnterGameThreadResetPending && g_mapEnterCvarReapplyPending);
    Frame(true,true,false);
    assert(feedbackClears==2 && menuCloses==3 && !IdleSwapHudQuietActive());
    assert(g_localUserId==-1);
    RefreshLocalUserId(); RefreshLocalUserId();
    assert(g_localUserId==101 && identityQueries==2);
    IdleSwapHudOnSwapEvent("bot_player_replace",27,42);
    assert(!IdleSwapHudQuietActive());
    g_listenHost=true;
    IdleSwapHudOnSwapEvent("bot_player_replace",27,101);
    g_listenHost=false;
    assert(!IdleSwapHudQuietActive());
    Arm();
    Frame(true,true,false); // No loading Paint; new-map generation still resets.
    assert(networkClears==3 && feedbackClears==3 && teamClears==3 && healthClears==2);
    Arm();
    Frame(false,false,false); // Definitive disconnect cancels a stale ready reset.
    Frame(false,false,false);
    assert(networkClears==4 && disconnects==1 && feedbackClears==4 && teamClears==4 && survivorClears==4);
    assert(!g_mapEnterGameThreadResetPending && !g_mapEnterCvarReapplyPending && !g_levelInitResetRequestedAt);
    assert(bindingRepairs==0 && g_localUserId==-1 && elimClears==1 && hides==2);
    persistentKills=true; g_overlayBoundaryClearPending=false;
    Frame(true,true,false);
    // Missing LevelInit: first playable Paint performs the former delayed fallback.
    assert(feedbackClears==5 && disconnects==1 && crosshairClears==5 && menuCloses==5);
    assert(g_overlayBoundaryClearPending && g_mapEnterCvarReapplyPending && offsets==3);
    assert(killBoundaries==4);
    streak=3; tick+=12000; Frame(true,true,false);
    assert(streak==3 && feedbackClears==5 && killBoundaries==4);
    // A different manager invalidates the old binding. Optional-only success
    // still needs repair, and a regular success must not short-circuit the rest.
    int replacement=0;
    g_events=&replacement;
    allEvents=false;
    Arm(); Frame(true,true,false);
    assert(bindingRepairs==1 && !GameEventsListening() && sawLast);
    allEvents=true; sawLast=false;
    Arm(); Frame(true,true,false);
    assert(bindingRepairs==2 && GameEventsListening() && sawLast);
    Arm(); Frame(true,true,false);
    assert(bindingRepairs==2);
    g_mapRoundStartSeen=false;
    Arm(); Frame(true,true,false);
    assert(bindingRepairs==3);
    Frame(false,false,false);
    assert(elimClears==1 && killBoundaries==5 && !streak && hides==3);
}
"""


def production_source():
    src = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    hooks = "\n".join(block(src, rx) for rx in (
        r"^static void PumpClientWorldTransition\(",
        r"^void PumpGameThreadMapEnterReset\(",
    ))
    catalog = locate("skeeto_catalog_precache.cpp").read_text(encoding="utf-8-sig")
    hooks = block(catalog, r"^void FeedbackCatalogSuspendRecovery\(") + hooks
    preview = locate("skeeto_throw_land.cpp").read_text(encoding="utf-8-sig")
    hooks = block(preview, r"^void ThrowLandOnWorldEnter\(") + hooks
    engine = locate("skeeto_player_info.cpp").read_text(encoding="utf-8-sig")
    identity = block(engine, r"^void InvalidateLocalUserId\(") + block(engine, r"^void RefreshLocalUserId\(")
    swap = locate("skeeto_idle_swap_hud.cpp").read_text(encoding="utf-8-sig")
    hooks = identity + swap[swap.index("void IdleSwapHudClearQuiet("):] + hooks
    events = locate("skeeto_game_events.cpp").read_text(encoding="utf-8-sig")
    hooks = block(events, r"^bool GameEventsListening\(") + block(events, r"^void GameEventsEnsureListeners\(") + hooks
    return PREFIX + hooks


if __name__ == "__main__":
    src = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    paint = block(src, r"^static void __fastcall Hooked_EnginePaint\(")
    assert paint.index("PumpClientWorldTransition(") < paint.index("PumpGameThreadMapEnterReset();") < paint.index("CampaignOutlinePump();")
    assert paint.index("PumpGameThreadMapEnterReset();") < paint.index("SiHealthHitArmTick(") < paint.index("CampaignOutlinePump();")
    assert "g_hitDetectEnableAt" not in src, "the HP module owns hit arming and its deadline"
    assert paint.index("FastLoadGamePump();") < paint.index("ClientUxApplyMapStableCvars();")
    assert "if (playableWorld && !g_mapEnterGameThreadResetPending.load" in paint
    worker = block(src, r"^static DWORD WINAPI MainThread\(")
    assert not any(token in worker for token in ("g_localUserId", "RefreshLocalUserId(", "IdleSwapHudClearQuiet("))
    loop = worker[worker.index("while (g_run.load"):worker.index("XhairShutdown();")]
    for call in ("EngConnected(", "EngInGame(", "ListenPump(", "SiHealthSampleMeleeWindow(",
                 "XhairTick(", "XhairHideNow(", "TickPurePolicy(", "ElimResetCounts(",
                 "GameEventsEnsureListeners(", "HitFeedbackResetStyleStreaks(", "HitFeedbackClearOnMapBoundary(",
                 "g_mapEnterGameThreadResetPending.store", "SiHealthResetCombatCache("):
        assert call not in loop, call
    nav = locate("skeeto_navigation.cpp").read_text(encoding="utf-8-sig")
    nav_pump = block(nav, r"^void Pump\(bool inGame,")
    assert "if(!inSession||mapBoundary||now-lastMapCheck>=500)" in nav_pump
    assert "if(!inSession||mapBoundary||!Same(current,mapName))" in nav_pump
    with tempfile.TemporaryDirectory(prefix="skeeto-world-lifecycle-") as temp:
        compile_run(production_source() + CASES, Path(temp))
    print("PASS world lifecycle: loading, no-loading map entry, same-frame ordering, disconnect and idle")
