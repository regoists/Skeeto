#include "skeeto_client_runtime.h"
#include "skeeto_tab_input.h"
#include "skeeto_tab_board_state.h"
#include "skeeto_tab_board.h"
#include "skeeto_last_music.h"
#include "skeeto_safe_music.h"
#include "skeeto_fast_load_settings.h"
#include "skeeto_chapstats_settings.h"
#include "skeeto_chapstats_score_config.h"
#include "skeeto_load_chat.h"
#include "skeeto_chapstats_model.h"
#include "skeeto_chapstats_native.h"
#include "skeeto_chapstats_panel.h"
#include "skeeto_chapstats_panel_assets.h"
#include "skeeto_chapstats_paint.h"
#include "skeeto_chapstats_roster.h"
#include "skeeto_checkpoint_stats.h"
#include "skeeto_chapstats_lifecycle.h"
#include "skeeto_chapstats_lifecycle_host.h"
#include "skeeto_chapstats_display.h"
#include "skeeto_chapstats_event_state.h"
#include "skeeto_chapstats_events.h"
#include "skeeto_chapstats_score_hud.h"
#include "skeeto_chapstats_events_host.h"
#include "skeeto_idle_externs.h"
#include "skeeto_idle_flashlight.h"
#include "skeeto_acid_outline.h"
#include "skeeto_throw_land.h"
#include "skeeto_tank_predict.h"
#include "skeeto_no_corpse.h"
#include "skeeto_screenfade.h"
#include "skeeto_screenfade_externs.h"
#include "skeeto_script_extras.h"
#include "skeeto_tongue_cut.h"
#include "skeeto_tongue_cut_externs.h"
#include "skeeto_sound_volume_defs.h"
#include "skeeto_hold_to_fire.h"
#include "skeeto_hold_to_fire_externs.h"
#include "skeeto_tps_aim.h"
#include "skeeto_stagger_hud.h"
#include "skeeto_stagger_hud_externs.h"
#include "skeeto_throw_notice.h"
#include "skeeto_client_dmg_num.h"
#include "skeeto_freecam_fpb.h"
#include "skeeto_killfeed_mod.h"
#include "skeeto_mate_alert.h"
#include "skeeto_mate_alert_externs.h"
#include "skeeto_voice_hud.h"
#include "skeeto_voice_hud_externs.h"
#include "skeeto_memory_si_settings.h"
#include "skeeto_si_presence_hud.h"
#include "skeeto_memory_hud.h"
#include "skeeto_laser_round.h"
#include "skeeto_recv_proxy.h"
#include "skeeto_player_resource.h"
#include "skeeto_tab_avatar.h"
#include "skeeto_vgui_panel.h"
#include "skeeto_stock_hud.h"
#include "skeeto_tank_notice_hud.h"
#include "skeeto_route_progress_hud.h"
#include "skeeto_director_phase_hud.h"
#include "skeeto_killstreak_hud.h"
#include "skeeto_killstreak_hud_externs.h"
#include "skeeto_netgraph_hud.h"
#include "skeeto_clock_hud.h"
#include "skeeto_elim_hud.h"
#include "skeeto_killfeed_types.h"
#include "skeeto_killfeed_mod_externs.h"
#include "skeeto_no_corpse_externs.h"
#include "skeeto_tank_predict_externs.h"
#include "skeeto_throw_land_externs.h"
#include "skeeto_hub_menu_externs.h"
#include "skeeto_acid_externs.h"
// Former skeeto_proxy.cpp monolith (green packages baseline).
// Thin skeeto_proxy.cpp only forwards DllMain here.

// skeeto_proxy.cpp — Steam-loaded Skeeto core; legacy entry remains for released users
// Loaded by bin/wininet.dll; reuses recognized native Necola; MSVC event ABI.
// Does NOT MinHook or VMT-hook FireEventClientSide (that fights Necola and crashes on map load).
#ifdef _MSC_VER
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <psapi.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include "skeeto_overlay_window.h"
#include "skeeto_overlay_ui.h"
#include "skeeto_xhair_window.h"
#include "skeeto_xhair_style.h"
#include "skeeto_xhair_engine.h"
#include "skeeto_xhair_palette.h"
#include "skeeto_xhair_surface.h"
#include "skeeto_surf_helpers.h"
#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "kernel32.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "shell32.lib")
#endif
#include <cstdint>
#include <cstddef>
#include <cctype>
#include <cwchar>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <float.h>
#include <cstdlib>
#include <atomic>
#include <new>
#include "skeeto_style.h"
#include "skeeto_background.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_fast_load.h"
#include "skeeto_cache_offload.h"
#include "skeeto_elim_persist.h"
#include "skeeto_elim_hud_settings.h"
#include "skeeto_clientux_settings.h"
#include "skeeto_scan_outline_settings.h"
#include "skeeto_listen_local_settings.h"
#include "skeeto_listen_local.h"
#include "skeeto_listen_local_externs.h"
#include "skeeto_clientux_scan.h"
#include "skeeto_career.h"
#include "skeeto_workshop.h"
#include "skeeto_host.h"
#include "skeeto_dsp_lock.h"
#include "skeeto_settings_registry.h"
#include "skeeto_settings_file_read.h"
#include "skeeto_settings_file_save.h"
#include "skeeto_overlay_hud_settings.h"
#include "skeeto_overlay_render.h"
#include "skeeto_overlay_frame.h"
#include "skeeto_plugins.h"
#include "skeeto_hud.h"
#include "skeeto_cap_hud_settings.h"
#include "skeeto_team_world_hud_settings.h"
#include "skeeto_ammo_map_hud_settings.h"
#include "skeeto_satellite_hud_settings.h"
#include "skeeto_notice_hud_settings.h"
#include "skeeto_perf_guard_settings.h"
#include "skeeto_client_visual_settings.h"
#include "skeeto_glow_settings.h"
#include "skeeto_hud_gate_settings.h"
#include "skeeto_menu_shell_externs.h"
// hit_feedback_settings owns persisted style/settings; bus still owns live combat paint hooks via skeeto_hit_feedback_externs.
#include "skeeto_hit_feedback_externs.h"
#include "skeeto_navigation_settings.h"
#include "skeeto_hit_feedback_settings.h"
#include "skeeto_menu_page.h"
#include "skeeto_clock_hud.h"
#include "skeeto_memory_hud.h"
#include "skeeto_netgraph_hud.h"
#include "skeeto_hold_to_fire.h"
#include "skeeto_tps_aim.h"
#include "skeeto_freecam_fpb.h"
#include "skeeto_background_externs.h"
#include "skeeto_escmenu_settings.h"
#include "skeeto_cfg_override_externs.h"
#include "skeeto_perf_guard_externs.h"
#include "skeeto_satellite_hud_externs.h"
#include "skeeto_notice_hud_externs.h"
#include "skeeto_damage_events.h"
#include "skeeto_spotlight.h"
#include "skeeto_navigation.h"
#include "skeeto_version.generated.h"
#include "skeeto_ui_text.h"
#include "skeeto_freecam.h"
#include "skeeto_local_draw_gate.h"
#include "skeeto_fpb.h"
#include "skeeto_fpb_dynamic.h"
#include "skeeto_fpb_viewcompat.h"
#include "skeeto_mainui_services.h"
#include "skeeto_mainui_editor.h"
#include "skeeto_mainui_editor_host.h"
#include "skeeto_tex_xhair.h"
#include "skeeto_escui_editor.h"
#include "skeeto_escui_platform.h"
#include <ShlObj.h>
#include "skeeto_bootstrap_runtime.h"
#include "skeeto_bootstrap_common.h"
#include "skeeto_filesystem.h"
// Pure viewmodel math/profile storage. Rebuild only on edit/load; Apply does fixed
// matrix arithmetic, with no allocation, engine call, IO, or per-field probing.
#include "skeeto_skviewmodel.h"
#include "skeeto_viewmodel_settings.h"
#include "skeeto_viewmodel_io.h"
#include "skeeto_viewmodel_runtime.h"
static bool g_uiAutoEnglish = false;
static bool g_uiLanguageReady = false;
static bool CmdLineHasFlag(const char* flag);
int g_optCrashGuardCacheMb = 0;
int g_optCrashGuardIndexCount = 0;
bool g_optCacheOffload = false;
std::atomic_bool g_fastLoadLocalLevel{false};
static std::atomic_bool g_fastLoadLocalLevelEdge{false};
static std::atomic_bool g_fastLoadLocalTransitionEnabled{false};
static std::atomic_bool g_fastLoadLocalTransitionPending{false};
static std::atomic<int> g_fastLoadCommand{-1}, g_fastLoadDiagCommand{-1};
std::atomic_bool g_fastLoadReport{false}, g_fastLoadReset{false};
static void WModelScaleGamePump();
static void FastLoadGamePump();
static void FastLoadBeginLocalReady(bool background);
static const wchar_t* FastLoadStatusText();
static bool FastLoadAttachFailed();
static bool g_cacheOffloadLaunch = false;
// Independent screen HUD; user-requested default ON, gated by the master option.
// This HUD never starts a host or installs cache hooks.
bool g_optCacheOffloadHud = true;
int g_cacheHudFont = 16, g_cacheHudScale = 100, g_cacheHudAlign = 1;
bool g_cacheHudAbs = false;
bool g_cacheHudDirty = true;
int g_cacheHudOffX = 24, g_cacheHudOffY = 168;
static unsigned long g_cacheHudFontId = 0;
static int g_cacheHudFontTall = 0;
static bool CacheOffloadHudWanted();
static void CacheOffloadHudPaint();
std::atomic_bool g_cacheOffloadReportRequested{false};
static void CacheOffloadGamePump();
static void SkCmd_CacheStatus(int*);
static void SkCmd_CacheReclaim(int*);
static int CrashGuardNormalize(int value, bool cache);
static void CrashGuardBootstrap();
static void CrashGuardGamePump();
static void MemProbeGamePump();
static void SkCmd_MemProbe(int*);
static void CrashGuardRestoreIndexEntry();
static void SkCmd_CrashGuardStatus(int*);
// g_uiLang -> skeeto_menu_shell_settings.*
static void UiLanguagePump();
void MenuShellLanguagePublish();

using CreateInterfaceFn = void* (*)(const char*, int*);
using DispatchParticleFn = void(__cdecl*)(const char*, float*, float*, int, int, int);
using PrecacheParticleFn = int(__cdecl*)(const char*);
using FindParticleFn = int(__thiscall*)(void*, const char*);
using ParticleManifestFn = void(__cdecl*)(void*);
using ParticleManifestFileFn = void(__cdecl*)(void*, const char*);
using AddListenerFn = bool(__thiscall*)(void*, void*, const char*, bool);
using RemoveListenerFn = void(__thiscall*)(void*, void*);
using ClientCmdFn = void(__thiscall*)(void*, const char*);
using FindCmdBaseFn = void*(__thiscall*)(void*, const char*);
using RemoveFlagsFn = void(__thiscall*)(void*, int);
using AddFlagsFn = void(__thiscall*)(void*, int);
using GetFlagsFn = int(__thiscall*)(void*);

#include "skeeto_fcvar_bits.h"

// moved F2: uintptr_t FindPat(const char* module, const char* pattern);
int CountPat(const char* module, const char* pattern, uintptr_t* out, int maxOut);
static bool BackgroundPtrInModule(const void* p, HMODULE mod);

std::atomic_bool g_ready{false};
// Worker loop flag — cleared on process/DLL detach so we stop touching engine APIs during quit.
std::atomic_bool g_run{true};
// One process-lifetime stop event, created before installing any client hooks.
// Only UI/input threads wait on it; no engine calls, polling or per-frame work.
HANDLE g_clientUiStopEvent = nullptr;
std::atomic<unsigned> g_clientUiWaitFaults{0};
// Paint thread id (set on first EngineVGui::Paint). Worker must not call engine APIs after this.
DWORD g_paintTid = 0;
// One EngineVGui::Paint can ask ISurface for the same dimensions from many HUD
// modules. Cache only inside that Paint call; calls outside Paint remain direct.
// Last Skeeto subsystem before a crash (sticky). 0=idle.
enum : int {
	kBcIdle = 0, kBcPaint, kBcEvent, kBcHit, kBcLevelInit, kBcXhair, kBcWorker, kBcSettings, kBcMenu
};
static std::atomic<int> g_crashBc{kBcIdle};
static void CrashMark(int bc) { g_crashBc.store(bc, std::memory_order_relaxed); }
static DispatchParticleFn g_dispatch = nullptr;
static PrecacheParticleFn g_precache = nullptr;
static FindParticleFn g_findParticle = nullptr;
static void* g_particleMgr = nullptr;
// Optional extension of the engine particle manifest. The detour is
// deliberately absent unless it was enabled before process startup.
static ParticleManifestFn g_origSkeetoParticleManifest = nullptr;
static ParticleManifestFileFn g_loadSkeetoParticleManifestFile = nullptr;
static uint8_t* g_skeetoParticleManifestTarget = nullptr;
static uint8_t* g_skeetoParticleManifestTrampoline = nullptr;
static uint8_t* g_skeetoParticleManifestChainTarget = nullptr;
static uint8_t g_skeetoParticleManifestOriginal[6]{};
static bool g_skeetoParticleManifestHookInstalled = false;
static bool g_skeetoParticleManifestInstallRefused = false;
static bool g_skeetoParticleManifestBootEnabled = false;
static bool g_skeetoParticleManifestInjected = false;
void* g_engine = nullptr;
static void* g_events = nullptr;
void* g_entlist = nullptr;
void* g_trace = nullptr; // EngineTraceClient003 — CI gun hit TraceRay
void* g_engineSound = nullptr; // IEngineSoundClient003
void* g_cvar = nullptr;
// g_surf → skeeto_surf_helpers.cpp
DWORD g_localAirHitAt[65]{}; // local hit while Hunter/Jockey was airborne in its attack state
int g_offFlags = -1;
int g_offIsAttemptingToPounce = -1; // CTerrorPlayer::m_isAttemptingToPounce
int g_offCustomAbility = -1;         // CTerrorPlayer::m_customAbility handle
int g_offIsLunging = -1;             // CLunge::m_isLunging (Hunter)
int g_offTonguePotentialTarget = -1; // CTongue::m_potentialTarget（EHANDLE，DT_AbilityTongue 顶层属性）
int g_offTongueStateNv = -1;         // CTongue::m_tongueState
int g_offTongueTipPos = -1;          // CTongue::m_tipPosition（Vector）
int g_offTankLookAtPlayer = -1;             // CTerrorPlayer::m_lookatPlayer, client RecvTable
int g_offCheckpointDamageToTank = -1;  // CTerrorPlayer::m_checkpointDamageToTank (also read by BossDmgBoard)
int g_offCheckpointDamageToWitch = -1; // CTerrorPlayer::m_checkpointDamageToWitch
int g_offWitchRage = -1;               // Witch::m_rage (startle gauge, float)
int g_offWitchWanderRage = -1;         // Witch::m_wanderRage (float)
// Checkpoint kill ledger: [0]=CI [1..6]=SI [7]=Witch [8]=Tank (Danyria/community).
static int g_offCkptZombieKills = -1;         // m_checkpointZombieKills[0]
static int g_offCkptHeadshots = -1;
static int g_offCkptIncaps = -1;
static int g_offCkptDeaths = -1;
static int g_offCkptReviveOther = -1;
static int g_offCkptSurvivorDamage = -1;      // FF caused
int g_offNetGestureActivity = -1;    // CTerrorPlayer::m_NetGestureActivity[7]
int g_offNetGestureStartTime = -1;   // CTerrorPlayer::m_NetGestureStartTime[7]
int g_offNetGestureSequence = -1;    // CTerrorPlayer::m_NetGestureSequence[7] — punch gestures without AnimOverlay ABI
int g_offOrigin = -1;
int g_offOriginCommon = -1; // Infected/Witch may differ from player origin offset
int g_offTeam = -1;
int g_offHealth = -1;
int g_offHealthCommon = -1; // Infected/Witch m_iHealth
int g_offLifeState = -1;    // byte: 0=alive (players / SI)
int g_offLifeStateCommon = -1; // Infected/Witch only — do NOT reuse player offset
int g_offActiveWeapon = -1; // CTerrorPlayer::m_hActiveWeapon
int g_offViewOffset = -1;
int g_offAbsVelocity = -1; // CBaseEntity::m_vecVelocity[0] — throw inherits player vel
int g_offTankEyeAngles = -1;   // cold FindOffset m_angEyeAngles[0]
int g_offTankAngRotation = -1; // cold FindOffset m_angRotation (low confidence)
int g_offThrowCollisionGroup = -1; // CBaseEntity RecvTable; preview filter only
int g_offHideHUD = -1; // C_BasePlayer::m_iHideHUD (nested DT_Local)
int g_offZombieClass = -1; // CTerrorPlayer::m_zombieClass (8=Tank)
int g_offIsGhost = -1; // CTerrorPlayer::m_isGhost (exclude unspawned infected players)
int g_offIsIncapacitated = -1; // CTerrorPlayer::m_isIncapacitated (FF bleed false-positive gate)
int g_offObserverMode = -1;    // CBasePlayer::m_iObserverMode (idle-swap probe)
int g_offStaggerTimer = -1;    // CTerrorPlayer::m_staggerTimer (end timestamp at element 1 / +4)
int g_offStaggerStart = -1;    // CTerrorPlayer::m_staggerStart
int g_offStaggerDist = -1;     // CTerrorPlayer::m_staggerDist (+4 = queued stagger type)
int g_offAnimSequence = -1;    // CBaseAnimating::m_nSequence
int g_offAnimCycle = -1;       // CBaseAnimating::m_flCycle (normalized current animation progress)
static int g_lastHealth[65]{};
static bool g_healthInit[65]{};
static int g_hitDetectLogLeft = 80;
static DWORD g_hitDetectEnableAt = 0;
static std::atomic_bool g_hitDetectArmed{false};

static RecvVarProxyFn g_origHealthProxy = nullptr;
static int g_healthProxyHooks = 0;
static FILE* g_log = nullptr;
HMODULE g_self = nullptr;
static int g_deathLogLeft = 80;
static int g_evtLogLeft = 80;
static int g_skipLogLeft = 40;
static volatile LONG g_fireCalls = 0;
static float g_fxOrigin[3]{};
static float g_fxAngles[3]{0.f, 270.f, 0.f};
static bool g_listening = false;
static void* g_listenerManagerAtRegistration = nullptr;
static bool g_mapRoundStartSeen = false;
// Chapter edges are observed by the Sleep worker through Paint-owned atomics.
// The worker may only request a refresh; GAMEEVENTSMANAGER and recv-side state
// are touched later by EngineVGui::Paint on the game thread.
std::atomic_bool g_mapEnterGameThreadResetPending{false};
static std::atomic<DWORD> g_levelInitResetRequestedAt{0};
// LevelInit/round_start arm one game-thread cleanup. Engine loading state,
// rather than an arbitrary elapsed time, decides when it can run.
static std::atomic_bool g_mapEnterCvarReapplyPending{false};
// Mirrors the post-mission transition state for readers outside Paint. No
// elapsed-time HUD gate: LevelInit/round_start clears it immediately.
std::atomic_bool g_hudTransitionQuiet{false};
int g_localUserId = -1;
// Overlay clear delay (ms). Particles use PCF lifetime; r_screenoverlay has none — we clear manually.
// JSON may override per-event via optional overlay_ms (0 / omitted = these defaults).
static constexpr DWORD kOverlayClearMs = 240;
static constexpr DWORD kOverlayClearMsHit = 110; // hit marks feel sticky if too long
static constexpr DWORD kOverlayClearMsFx = 260;
static DWORD g_overlayClearAt = 0;
static char g_overlaySequence[kDlcMaxOverlaySequence][96]{};
static int g_overlaySequenceCount = 0;
static int g_overlaySequenceIndex = 0;
static DWORD g_overlaySequenceStartAt = 0;
static DWORD g_overlaySequenceStepMs = 0;
// Events only request the cleanup; the engine command runs later on Paint.
static std::atomic_bool g_overlayBoundaryClearPending{false};
static DWORD g_lastHitFeedbackAt = 0;
// Local survivor checkpoint damage totals (server-attributed). Paint samples deltas.
static int g_ckptDmgTankLast = -1;
static int g_ckptDmgWitchLast = -1;
static bool g_ckptDmgHaveSample = false;
// Last Witch entity for checkpoint dmg display. Never full-scan the entlist on Paint.
static int g_ckptWitchCachedId = 0;
static int g_ckptTankCachedId = 0;
static int g_elimCkptZk[kCkptZkN]{};
static bool g_elimCkptHaveSample = false;
static int g_feedbackLogLeft = 60;
// Common-hit (bullet_impact TraceRay) must not stomp kill/headshot sounds/overlays.
static DWORD g_suppressCommonHitUntil = 0;
static bool g_pendingCommonHit = false;
static DWORD g_pendingCommonHitAt = 0;
// Stamp from FireGameEvent; MASK_SHOT TraceRay + hit FX run on EngineVGui::Paint
// (not FireGameEvent, not FSN, not the Sleep worker — all three nested under or
// raced L4N's datacache walk; see reference/datacache崩溃排查.md).
static bool g_pendingCiImpactScan = false;
static float g_ciTracePos[3]{};
static DWORD g_lastCiTraceAt = 0;
DWORD g_lastLocalUidRefreshAt = 0;
static constexpr DWORD kCiTraceMinIntervalMs = 40;
// HP attribution uses a short melee/chainsaw attack window or a local gun impact.
// These are client-side estimates: the health netvar contains no attacker ID.
static std::atomic<DWORD> g_meleeAttackUntil{0};
static std::atomic<DWORD> g_lastLocalGunImpactAt{0};
static float g_lastImpactPos[3]{};
static bool g_haveImpactPos = false;
static int g_ciStreak = 0;
static int g_siStreak = 0;
// g_feedbackStreakWindowSec -> skeeto_hit_feedback_settings.*
static DWORD g_ciStreakLastKillAt = 0;
static DWORD g_siStreakLastKillAt = 0;
static int g_commonHitLogLeft = 40;

// Particle names needed by the currently selected feedback styles. Rebuilt at
// map load; never preload the entire DIY catalog merely because it was found.
static constexpr int kPtWarmCap = 256;
static char g_ptWarmName[kPtWarmCap][64]{};
static int g_ptWarmCount = 0;

bool g_reachAnimSuppress = false;
DWORD g_reachAnimHoldUntil = 0;
int g_reachLogLeft = 64;
bool SkeetoXhairSuppressed();
static void ReachAnimRefreshSuppress();
static void ReloadOverlayRefreshXhairSuppress();
using LevelInitPreFn = void(__fastcall*)(void*, void*, const char*);
using ServerLevelInitFn = bool(__fastcall*)(void*, void*, const char*, const char*, const char*, const char*, bool, bool);
using ServerLevelShutdownFn = void(__fastcall*)(void*, void*);
using EnginePaintFn = void(__fastcall*)(void*, void*, int);
static void* g_baseClient = nullptr;
void* g_engineVgui = nullptr;
void* HudVguiPaintInterface() { return g_engineVgui; }
static LevelInitPreFn g_origLevelInitPre = nullptr;
static void* g_hookLevelInitPre = nullptr;
static bool g_levelInitHookLogged = false;
static ServerLevelInitFn g_origServerLevelInit = nullptr;
static ServerLevelShutdownFn g_origServerLevelShutdown = nullptr;
static void* g_hookServerLevelInit = nullptr;
static void* g_hookServerLevelShutdown = nullptr;
static bool g_serverLevelHookLogged = false;
void EnsureServerGameHooks();
static EnginePaintFn g_origEnginePaint = nullptr;
static void* g_hookEnginePaint = nullptr;
static bool g_enginePaintHookLogged = false;
static bool g_backgroundEarlyPaintHooked = false;
// The startup background bridge may be wrapped by Necola before the rest of
// Skeeto is ready. Keep its downstream target immutable and promote the same
// hook in place; replacing the VMT entry later can otherwise create
// Necola -> early bridge -> Necola recursion depending on startup order.
static EnginePaintFn g_backgroundEarlyOrigPaint = nullptr;
static std::atomic_bool g_enginePaintFullReady{ false };
bool g_settingsDirty = false;
DWORD g_settingsSaveAt = 0;
static constexpr int kVmtEngineVGuiPaint = 14;
static constexpr int kPaintInGamePanels = (1 << 1);
static void RunDeferredCiTrace();
static void CheckpointDmgPaintPump();
static void CheckpointDmgReset();
static void ElimCkptPaintPump();
static void PumpGameThreadFeedback();
static void PumpFeedbackOverlaySequence(DWORD now);
static void DrainFxQueue();
static void DrainHpDropQueue();
static void DrainDamageEventQueue(bool allowChapterSettle = false);
static bool DamageEventQueuePending();
static void ClearFeedbackQueuesOnMapBoundary();
static void PauseSamplingEdgePump();
static void PumpBoundaryOverlayClear();
static void Sample();
void XhairTick();
static void HudLayerTick();
static bool HudOverlayFrameActive();
static void HudOverlayFireGatePaint();
static void HudOverlayFrameCommit(bool allowVisible);
static void XhairHideNow();
static void XhairResetWindowOnBoundary();
static void ResetHealthCache();
static void EnsureListeners();
static void ApplyDlcFx(const DlcFx* fx, bool throttle, float wx, float wy, float wz,
	DWORD defaultOverlayMs = kOverlayClearMs, bool isKill = false, bool overlayAndSound = true);
void FireFX(const char* name, float x, float y, float z);
bool LocalEyePos(float* outEye);
static HWND FindGameWindow();
static bool HwndIsGameOwned(HWND w);
static void HwndClassShort(HWND w, char* out, int cap);
static bool InputFocusSample(HWND* fg, HWND* focus, HWND* cap);
static void InputFocusTick();
static void EnsureDefaultMenuBind();
static void EnsureClientLevelHooks();
static bool InstallBackgroundEarlyPaintHook();
static void InstallSkeetoParticleManifestHook();
static bool BackgroundCoreWanted();
void ClampUpgradeAmmoHud();
static void MenuPaintEngine();
static void MainUiBeforePaint(int mode);
static void MainUiPaintStartup(int mode);
static void MainUiHubPump();
static void MainUiConfigStartupLoad();
static bool MainUiHubDispatch(int action);
void MainUiHubParameterized(int action,const char* parameter);
static void MainUiHubCaptureLive(int result);
static void MainUiHubServerSpawn(void* ev);
static void MainUiAfterPaint(int mode);
static void MainUiPrepareLayer();
static void MainUiPaintUnderlay();
static std::atomic_bool g_mainUiBackgroundOnly{false}; // Temporary display mode; never persisted.
static bool g_mainUiQuitting=false; // Paint-owned exit presentation.
static bool g_mainUiBackgroundEsc=false;
static std::atomic_bool g_mainUiUnderlay{false}; // Background lifecycle may read this owner.
void MainUiSetEnabled(bool enabled);
void MainUiUseNative();
static void FinaleRescueHudPaint();
bool VictimWasAirborne(int ve, bool jockey);
static void TabBoardPaint(bool quiet = false);
static void TabBoardCountKill(int uid, bool si);
static void TabBoardOnPlayerDeath(void* ev);
static void ChapStatsFreeze();
static void ChapStatsAvatarPrefetch();
static void SkCmd_ChapStatsDown(int* cmd);
static void SkCmd_ChapStatsUp(int* cmd);
static void SkCmd_ChapStatsScoreReload(int* cmd);
static void KbListSectionTick();
void PlayHitSound(const char* relativePath);
static void TankSpawnNoticeClear();
static void TankRockNoticePaint();
void TankRockNoticeClear();
static void TankRockNoticeClearUser(int userId);
static bool TankRockNoticeAnyLive();
static void TankRockNoticeOnAbilityUse(void* ev);
void FinaleRescueHudClear();
static void FinaleRescueHudStart(const char* eventName);
static void SurvivorGlowTick(bool force = false);
void SurvivorGlowConfigChanged();
static bool SurvivorGlowUnhook();
static void AdrenHudPaint();
static void AdrenHudOnLocalUsed();
static void ShoveHudPaint();
static void FireGateHudPaint();
static void HazHudPaint();
void HazHudOnThrow(int kind, const float* land, float flightSec);
static void HazHudOnSpitBurst();
static void HazHudOnSpitterDeath(void* ev);
bool HazHudThrowNotifyWanted();
static void HazHudClearZones();
static void SurfHudMatHealthTick();
static void HudPostMissionQuietBegin(const char* why);
static void HudPostMissionQuietClear(const char* why);
static void HudMapEnterStableArm(const char* why);
static void SupplyScanHudPaint();

static void BackgroundPaintBeforeOriginal(int mode);
static void BackgroundPaintAfterOriginal();
static void BackgroundRestoreOriginal();
static void BackgroundClearHoldPlaceholder();
static void BackgroundResetHoldBudget();
void BackgroundApplyConfig();
static void BackgroundSyncVolumeFromConVar();
static void AudioMixerSyncFromConVars();
void AudioMixerPushConVars();
int ConVarReadIntBounded(void* var, int lo, int hi);
bool CvarPokeFloatValue(void* var, float v);
// moved F2: uintptr_t FindPat(const char* module, const char* pattern);
bool DirectorTempoRead(int* outTempo);
static void ListenDirectorPanelPaint();
const wchar_t* DirectorTempoName(int tempo);
COLORREF DirectorTempoColor(int tempo);
static void SurfDrawTexXhair();
void SurfDrawHudXhair();
static void ClientUxBackItemsPump();
static void SilentSiTick();
static void SilentSiOnPlayerSpawn(void* ev);
void SilentSiClear(bool suppressExisting = false);
bool SilentSiPrepareSounds();
void ConEcho(const char* s);
static void RegisterSkeetoCvarCommands();
static void AlarmCarGlowPump();

static void BloodSplatNoteHit();
static void BloodSplatPaint();
static void WeaponCapacityResolve();
std::atomic<unsigned> g_campaignMapEpoch{1};
std::atomic_bool g_campaignRoundReset{false};
static void ClientUxApplyMapStableCvars();
void HudRefreshResolutionScale();
static void MenuAdjustLocalDebugFootsteps(int delta);
static void MenuOnVk(DWORD vk);
static void MenuProcessKey(int digit);
static void MenuPollPaintKeys();
static void InstallMenuKeyEatOnce();
static void BotNameRuntimePump();
static void BotNameRuntimeStop();
static void InstallGunfireVolumeHook();
static void InstallSoundVolumeInternalHook();
static void InstallSoundStartVolumeHook();
bool g_emitSoundOk = true; // IEngineSound::EmitSound (atten) usable
int g_emitSoundIdx = 5;    // first EmitSound overload (L4D2 hl2sdk)
using EngineSoundEmitFn = void(__thiscall*)(void*, void*, int, int, const char*,
	float, float, int, int, const float*, const float*, void*, bool, float, int);
static EngineSoundEmitFn g_origEngineSoundEmitLevel = nullptr;
static EngineSoundEmitFn g_origEngineSoundEmitAtten = nullptr;
static bool g_engineSoundHooked = false;
static EngineSoundEmitFn g_origEngineSoundEmitInternal = nullptr;
static std::atomic_bool g_engineSoundInternalHooked{false};
static bool g_soundVolumeInternalFailed = false;
static DWORD g_soundVolumeInternalRetryAt = 0;
static uint8_t* g_soundVolumeInternalTarget = nullptr;
static std::atomic_bool g_soundStartHooked{false};
static bool g_soundStartFailed = false;
static DWORD g_soundStartRetryAt = 0;
static uint8_t* g_soundStartTarget = nullptr;
static uint8_t* g_soundStartTrampoline = nullptr;
static constexpr int kVmtEngineSoundEmitLevel = 5;
static constexpr int kVmtEngineSoundEmitAtten = 6;

// =============================================================================
// Menu: IEngineVGui::Paint + ISurface (engine HUD draw). No Win32 menu HWND.
// Digits: Paint GetAsyncKeyState for UI; IN_KeyEvent chained once (Necola-style)
// eats 0–9/Esc/... while menu open so binds (slot*) do not fire. No heal loop.
// No SaveSettings/ClientCmd inside the detour. No slot1–10 ConCommand wrap.
// =============================================================================
// g_optSound -> skeeto_menu_shell_settings.*
static std::atomic<unsigned> g_bloodSplatDue{0};
static std::atomic<unsigned> g_bloodSplatCooldown{0};
// Debug log to game-root skeeto.log. Missing ini key = off (old and new users).
// g_optDebugLog -> skeeto_menu_shell_settings.*
bool g_debugLogLaunch = false; // -skeeto_debug only affects this process; never saved to ini.
bool DebugLogWanted() { return g_optDebugLog || g_debugLogLaunch; }
// Independent feedback SFX volume (0–100). Multiplies EmitAmbientSound only —
// does NOT touch engine volume / snd_musicvolume.
int g_optSfxVol = 100;
// g_optIcon / hit_mode / style channels -> skeeto_hit_feedback_settings.*
// g_optBossHitActiveOnly → skeeto_clientux_settings.*
bool g_optKillFx = false;
// skeeto_particle_* -> skeeto_hit_feedback_settings.*
// -1: no valid command-line override; 0/1: force this process only.
// The saved menu setting remains independent and is never rewritten here.
static int g_skeetoParticlePlatformCmdOverride = -1;

static bool SkeetoParticlePlatformEffectiveEnabled() {
	return g_skeetoParticlePlatformCmdOverride >= 0
		? g_skeetoParticlePlatformCmdOverride != 0
		: g_optSkeetoParticlePlatform;
}

static bool HitModeCiAllowed() { return g_optHitMode == 2; }
static bool HitModeSiAllowed() { return g_optHitMode != 0; }
// Any feature that needs local gun/melee attribution via HP proxy or impact stamp.
static bool NeedGunHitAttribution() {
	return HitModeSiAllowed() || HitModeCiAllowed() || WorldNoticeAirborneTrackingWanted();
}
static bool NeedHealthProxyWork() {
	return HitModeSiAllowed() || WorldNoticeAirborneTrackingWanted();
}
// Menu: 0 root, 1 hit-feedback, 2 unused (hitch page removed 2026-09-19), 3 crosshair hub, 4 menu style,
// 5 elim HUD, 6 elim lines, 7 other, 8 local-listen, 9 battle/visual assistance, 10 char pick,
// 11 custom HUD hub, 12 clock, 13 speed, 14 timer, 15 team, 16 hide vanilla,
// 17 director, 18 static xhair, 19 ring xhair, 20 tex xhair, 21 extra ammo HUD
static constexpr int kMenuPageRoot = 0;
static constexpr int kMenuPageHitFeedback = 1;
static constexpr int kMenuPageLegacyRedirect = 2;
static constexpr int kMenuPageCrosshairHub = 3;
static constexpr int kMenuPageMenuStyle = 4;
static constexpr int kMenuPageElimHud = 5;
static constexpr int kMenuPageElimLines = 6;
static constexpr int kMenuPageHelpDebug = 7;
static constexpr int kMenuPageLocalListen = 8;
static constexpr int kMenuPageCombatVisual = 9;
static constexpr int kMenuPageLocalCharacterHub = 10;
static constexpr int kMenuPageCustomHudHub = 11;
static constexpr int kMenuPageWorldClock = 12;
static constexpr int kMenuPageSpeed = 13;
static constexpr int kMenuPageRoundTimer = 14;
static constexpr int kMenuPageTeamHealth = 15;
static constexpr int kMenuPageHideVanillaHud = 16;
static constexpr int kMenuPageDirectorHud = 17;
static constexpr int kMenuPageStaticCrosshair = 18;
static constexpr int kMenuPageRingCrosshair = 19;
static constexpr int kMenuPageTextureCrosshair = 20;
static constexpr int kMenuPageExtraAmmoHud = 21;
static constexpr int kMenuPageMapProgressHud = 22;
static constexpr int kMenuPageControlHud = 23;
static constexpr int kMenuPageRescueProgressHud = 24;
static constexpr int kMenuPageEmsHud = 26;
static constexpr int kMenuPageAdrenalineHud = 27;
static constexpr int kMenuPageShoveHud = 28;
static constexpr int kMenuPageFireGateHud = 29;
static constexpr int kMenuPageHazardHud = 30;
static constexpr int kMenuPageFinaleHud = 32;
static constexpr int kMenuItemsPerPage = 9;
static constexpr int MenuPageCountForItems(int itemCount) {
	return itemCount > 0 ? (itemCount + kMenuItemsPerPage - 1) / kMenuItemsPerPage : 1;
}
int g_menuPage = 0;
int g_menuPagePrev = -1;
static constexpr int kMenuPageSkeetoScript = 31; // SkeetoScript（原 nut 视听四项）
static constexpr int kMenuPageTankSpawnNotice = 33;
static constexpr int kMenuPageKillStreakHud = 36;
static constexpr int kMenuPageSurvivorGlow = 37;
static constexpr int kMenuPageSpotlightVision = 38;
static constexpr int kMenuPageNetGraphHud = 39;
static constexpr int kMenuPageDirectorPhaseHud = 41;
static constexpr int kMenuPageBackgroundEngine = 42;
static constexpr int kMenuPageInfectedHp = 43;
static constexpr int kMenuPageThrowNoticeHud = 44;
static constexpr int kMenuPageForceCvar = 45;
static constexpr int kMenuPageColorCorrection = 46;
static constexpr int kMenuPageBotNames = 47;
static constexpr int kMenuPageBotNameEdit = 48;
static constexpr int kMenuPageMemoryHud = 49;
static constexpr int kMenuPageSiPresenceHud = 50;
static constexpr int kMenuPageStaggerHud = 51;
static constexpr int kMenuPageCareerArchive = 53;
static constexpr int kMenuPageTankRockNotice = 54;
static constexpr int kMenuPageLocalDebugCvars = 55;
static constexpr int kMenuPageSilentSi = 56;
static constexpr int kMenuPageDspLock = 57;
static constexpr int kMenuPageSiWarningHud = 58;
static constexpr int kMenuPageVoiceHud = 59;
	static constexpr int kMenuPageKillFeed = 61;
	static constexpr int kMenuPageCfgOverride = 62;
	static constexpr int kMenuPageMateLast = 63;
	static constexpr int kMenuPageMateLow = 64;
	static constexpr int kMenuPageMateSave = 65;
	static constexpr int kMenuPageInteractHud = 66;   // 40 is kMenuPageItemHud (skeeto_hud.h)
	static constexpr int kMenuPageHoldSemiSetup = 67; // 按住连发的子页（频率档位与风险提示）
	static constexpr int kMenuPageShotgunReload = 68; // 霰弹枪自动换弹子页（单喷/连喷各一个开关）
	static constexpr int kMenuPageXhairThirdPerson = 69; // 第三人称准星子页（样式/颜色/大小）
	static constexpr int kMenuPageSoundVolume = 70; // Skeeto Audio Mixer（主菜单）
	static constexpr int kMenuPageDissolveSetup = 71; // 尸体粒子消散设置（类型/时长）
static constexpr int kMenuPageAcidOutlineSetup = 77; // 口水酸液范围估算轮廓设置（开关/半径/线宽）; was 72 = kMenuPageAmmoGfxHud collision
static constexpr int kMenuPageClientDmgNum = 73; // damage-number subpage (toggle + crit thresh)
static constexpr int kMenuPageTongueCutHud = 79; // 砍舌提示 HUD 设置页（开关在 SkeetoScript 第 2 页 [3]）
static constexpr int kMenuPageTabBoard = 80; // TAB 计分面板 HUD 设置页（入口在自定义 HUD 第 5 页 [7]）
static constexpr int kMenuPageChapStats = 81; // 章节结算面板 HUD 设置页（入口在自定义 HUD 第 5 页 [8]）
static constexpr int kMenuPageTabBoardStyle = 82; // TAB 计分面板 · 面板样式（入口 kMenuPageTabBoard [3]）
static constexpr int kMenuPageChapStatsStyle = 83; // 章节结算面板 · 面板样式（入口 kMenuPageChapStats [5]）
static constexpr int kMenuPageLocalCharacterPick = 92; // 本地服人物切换子页（选择角色）
static constexpr int kMenuPageChapStatsScoreHud = 93; // 章节评分变化 HUD 设置与位置调整
static constexpr int kMenuPageChapStatsSize = 94; // 章节面板大小与分辨率自适应
static constexpr int kMenuPageChapStatsDisplay = 95; // 章节面板显示人数与过图显示
static constexpr int kMenuPageSafeMusic = 96;
static constexpr int kMenuPageSafeMusicList = 97;
static constexpr int kMenuPageLastMusic = 104;
static constexpr int kMenuPageNavigation = 84;
static constexpr int kMenuPageRouteProgressHud = 78;
static constexpr int kMenuPageNavDisplay = 85;
static constexpr int kMenuPageNavRoute = 86;
static constexpr int kMenuPageNavSupplies = 87;
static constexpr int kMenuPageNavWeapons = 88;
static constexpr int kMenuPageClientConvenience = 90; // 缺陷修复与功能便利
static constexpr int kMenuPageDisclaimer = 91; // 帮助与调试：免责说明（只读）
static constexpr int kMenuPageOverlayHud = 98; // 试验性透明叠加层 HUD 设置
static constexpr int kMenuPageOverlayAmmo = 99;
static constexpr int kMenuPageOverlayReload = 100;
static constexpr int kMenuPageOverlayFireGate = 101;
static constexpr int kMenuPageWorldNamesColor = 102;
static constexpr int kMenuPageMainMenuUi = 103;
static constexpr int kMenuPageEscMenuUi = 128;
static constexpr int kMenuPageGameUi = 129;
static constexpr int kMenuPageChatUi = 131;
static constexpr int kMenuPageConsoleUi = 132;
static constexpr int kMenuPageChatUiPosition = 133;
static constexpr int kMenuPagePluginPlatform = 134;
static constexpr int kMenuPagePluginPage = 135;
static constexpr int kMenuPageSearch = 136;
static constexpr int kMenuPageViewRollSetup = 139; // 视角倾斜设置（开关/角度/侧移阈值）
static constexpr int kMenuPageSupplyScan = 140; // 物资扫描（SkeetoScript）
static constexpr int kMenuPageSupplyScanFilter = 141; // 物资扫描品类过滤
static constexpr int kMenuPageLocalBug = 142; // 本地服 Bug 点工具
static constexpr int kMenuPageLocalDirector = 143; // 本地服完整导演面板
static constexpr int kMenuPageSupplyScanHud = 144; // 物资扫描结果 HUD
static constexpr int kMenuPageInteractScan = 145; // 可交互物品扫描（战斗增强）
static constexpr int kMenuPageAlarmCarGlow = 147; // 警报车武装描边（SkeetoScript）
static constexpr int kMenuPageClientPerf = 148; // 客户端性能预设（SkeetoScript）
// New menu pages take this value, then bump it. Do not hand-pick gaps.
static constexpr int kMenuPageClearDecals = 149; // 自动清理弹孔血迹设置（防闪退子页）
static constexpr int kMenuPageWModelScale = 150; // W模缩放设置（客户端便利子页）
static constexpr int kMenuPageWorldTankPredict = 151; // Tank 行为预测（世界 HUD）
static constexpr int kMenuPageFreeCam = 152; // 自由镜头（战斗增强与视听优化）
static constexpr int kMenuPageFpb = 153; // 更好的第一人称身体（SkeetoScript）
static constexpr int kMenuPageFpbDynamic = 154; // FPB 动态锚点 / MOD 校准
static constexpr int kMenuPageFpbPos = 155; // FPB 模型位置
static constexpr int kMenuPageFpbDiag = 156; // FPB 运行诊断
static constexpr int kMenuPageIdNext = 157;
static int MenuDiscoveryPageCount(int page);
static constexpr int kMenuPageCrashGuard = 113;
static constexpr int kMenuPageCacheOffload = 114;
static constexpr int kMenuPageFastLoad = 124;
static constexpr int kMenuPageFastLoadExperiments = 130;
static constexpr int kMenuPageCampaignOutline = 125;
static constexpr int kMenuPageParryFlash = 126;
static constexpr int kMenuPageGunFeel = 127;
static constexpr int kMenuPageTpsAim = 115;
static constexpr int kMenuPageSupplyRadar = 116;
static constexpr int kMenuPageSupplyRadarItems = 117;
static constexpr int kMenuPageSupplyRadarLayout = 118;
static constexpr int kMenuPageThrowLand = 119;
static constexpr int kMenuPageNecolaStartup = 120;
static constexpr int kMenuPageViewModel = 121;
static constexpr int kMenuPageBackItems = 122;
// Compile-time audit: every kMenuPage* id must be unique (2026-09-25: AcidOutline=72
// collided with AmmoGfxHud=72 and the ammo page won both paint and key dispatch).
// Add new kMenuPage* constants here when you create them.
static constexpr int kMenuPageIdAudit[] = {
	kMenuPageRoot,
	kMenuPageHitFeedback,
	kMenuPageLegacyRedirect,
	kMenuPageCrosshairHub,
	kMenuPageMenuStyle,
	kMenuPageElimHud,
	kMenuPageElimLines,
	kMenuPageHelpDebug,
	kMenuPageLocalListen,
	kMenuPageCombatVisual,
	kMenuPageLocalCharacterHub,
	kMenuPageCustomHudHub,
	kMenuPageWorldClock,
	kMenuPageSpeed,
	kMenuPageRoundTimer,
	kMenuPageTeamHealth,
	kMenuPageHideVanillaHud,
	kMenuPageDirectorHud,
	kMenuPageStaticCrosshair,
	kMenuPageRingCrosshair,
	kMenuPageTextureCrosshair,
	kMenuPageExtraAmmoHud,
	kMenuPageMapProgressHud,
	kMenuPageControlHud,
	kMenuPageRescueProgressHud,
	kMenuPageEmsHud,
	kMenuPageAdrenalineHud,
	kMenuPageShoveHud,
	kMenuPageFireGateHud,
	kMenuPageHazardHud,
	kMenuPageFinaleHud,
	kMenuPageSupplyRadar, kMenuPageSupplyRadarItems, kMenuPageSupplyRadarLayout,
	kMenuPageThrowLand,
	kMenuPageNecolaStartup, kMenuPageViewModel,
	kMenuPageTpsAim,
	kMenuPageCrashGuard,
	kMenuPageCacheOffload,
	kMenuPageClearDecals,
	kMenuPageWModelScale,
	kMenuPageFastLoad, kMenuPageFastLoadExperiments,
	kMenuPageSkeetoScript,
	kMenuPageBackItems,
	kMenuPageTankSpawnNotice,
	kMenuPageKillStreakHud,
	kMenuPageSurvivorGlow,
	kMenuPageSpotlightVision,
	kMenuPageNetGraphHud,
	kMenuPageDirectorPhaseHud,
	kMenuPageBackgroundEngine,
	kMenuPageInfectedHp,
	kMenuPageThrowNoticeHud,
	kMenuPageForceCvar,
	kMenuPageColorCorrection,
	kMenuPageBotNames,
	kMenuPageBotNameEdit,
	kMenuPageMemoryHud,
	kMenuPageSiPresenceHud,
	kMenuPageStaggerHud,
	kMenuPageCareerArchive,
	kMenuPageTankRockNotice,
	kMenuPageLocalDebugCvars,
	kMenuPageSilentSi,
	kMenuPageDspLock,
	kMenuPageSiWarningHud,
	kMenuPageVoiceHud,
	kMenuPageKillFeed,
	kMenuPageCfgOverride,
	kMenuPageMateLast,
	kMenuPageMateLow,
	kMenuPageMateSave,
	kMenuPageInteractHud,
	kMenuPageHoldSemiSetup,
	kMenuPageViewRollSetup,
	kMenuPageShotgunReload,
	kMenuPageXhairThirdPerson,
	kMenuPageSoundVolume,
	kMenuPageDissolveSetup,
	kMenuPageAcidOutlineSetup,
	kMenuPageClientDmgNum,
	kMenuPageDisclaimer,
	kMenuPageTongueCutHud,
	kMenuPageTabBoard,
	kMenuPageChapStats,
	kMenuPageTabBoardStyle,
	kMenuPageChapStatsStyle,
	kMenuPageLocalCharacterPick,
	kMenuPageChapStatsScoreHud,
	kMenuPageChapStatsSize,
	kMenuPageChapStatsDisplay,
	kMenuPageSafeMusic,
	kMenuPageSafeMusicList,
	kMenuPageLastMusic,
	kMenuPageNavigation,
	kMenuPageRouteProgressHud,
	kMenuPageNavDisplay,
	kMenuPageNavRoute,
	kMenuPageNavSupplies,
	kMenuPageNavWeapons,
	kMenuPageClientConvenience,
	kMenuPageItemHud,
	kMenuPageUpgradeAmmoHud,
	kMenuPageAmmoGfxHud,
	kMenuPageAmmoSegHud,
	kMenuPageBwSelfHud,
	kMenuPageWitchStartleHud,
	kMenuPageWorldHud,
	kMenuPageOverlayHud,
	kMenuPageOverlayAmmo,
	kMenuPageOverlayReload,
	kMenuPageOverlayFireGate,
	kMenuPageWorldNamesColor,
	kMenuPageMainMenuUi,
	kMenuPageEscMenuUi,
	kMenuPageGameUi,
	kMenuPageChatUi,
	kMenuPageConsoleUi,
	kMenuPageChatUiPosition,
	kMenuPagePluginPlatform,
	kMenuPagePluginPage,
	kMenuPageSearch,
	kMenuPageTankTargetHud,
	kMenuPageDamageSourceHud,
	kMenuPageFriendlyFireHud,
	kMenuPageSiAggroHud,
	kMenuPageWitchRageHud,
	kMenuPageBossDmgBoardHud,
	kMenuPageIgniteHud,
	kMenuPageWitchHpHud,
	kMenuPageLaserRoundNotice,
	kMenuPageCampaignOutline,
	kMenuPageParryFlash,
	kMenuPageGunFeel,
	kMenuPageSupplyScan,
	kMenuPageSupplyScanFilter,
	kMenuPageLocalBug,
	kMenuPageLocalDirector,
	kMenuPageSupplyScanHud,
	kMenuPageInteractScan,
	kMenuPageAlarmCarGlow,
	kMenuPageClientPerf,
	kMenuPageWorldTankPredict,
	kMenuPageFreeCam,
	kMenuPageFpb,
	kMenuPageFpbDynamic,
	kMenuPageFpbPos,
	kMenuPageFpbDiag,
};
static constexpr bool MenuPageIdsUnique() {
	for (int i = 0; i < (int)(sizeof(kMenuPageIdAudit) / sizeof(kMenuPageIdAudit[0])); ++i)
		for (int j = i + 1; j < (int)(sizeof(kMenuPageIdAudit) / sizeof(kMenuPageIdAudit[0])); ++j)
			if (kMenuPageIdAudit[i] == kMenuPageIdAudit[j]) return false;
	return true;
}
static_assert(MenuPageIdsUnique(), "duplicate kMenuPage* id");
static constexpr int MenuPageIdAuditMax() {
	int m = kMenuPageIdAudit[0];
	for (int i = 1; i < (int)(sizeof(kMenuPageIdAudit) / sizeof(kMenuPageIdAudit[0])); ++i)
		if (kMenuPageIdAudit[i] > m) m = kMenuPageIdAudit[i];
	return m;
}
static_assert(kMenuPageIdNext == MenuPageIdAuditMax() + 1, "kMenuPageIdNext must be max(kMenuPage*) + 1");

int g_menuSub = 0;          // 当前页的子页索引（>9 项的页才用；每页序号从 1 起）
static int g_staticXhairSel = 1;   // 静态准星 -/+ 当前项（描述表下标）
static int g_menuDiscoveryAnchor = -1;
struct MenuReturnFrame {
	int parentPage;
	int parentSub;
	int parentNavSelection;
	int childPage;
	int discoveryAnchor;
	wchar_t discoveryQuery[65];
};
static constexpr int kMenuReturnStackCapacity = 16;
static MenuReturnFrame g_menuReturnStack[kMenuReturnStackCapacity]{};
static int g_menuReturnDepth = 0;
static std::atomic_bool g_menuReturnResetPending{ false };
static void MenuReturnReset() {
	if (g_paintTid && GetCurrentThreadId() != g_paintTid) {
		g_menuReturnResetPending.store(true, std::memory_order_release);
		return;
	}
	g_menuReturnDepth = 0;
	g_menuDiscoveryAnchor = -1;
	g_menuReturnResetPending.store(false, std::memory_order_release);
}
static void MenuReturnApplyPending() {
	if (g_menuReturnResetPending.exchange(false, std::memory_order_acq_rel)) {
		g_menuReturnDepth = 0;g_menuDiscoveryAnchor = -1;
	}
}
bool g_menuVisible = false;
bool g_menuParked = false;
// Whether the physical `[` key is reserved for opening the Skeeto menu.
// Declared near menu input code so both Paint polling and IN_KeyEvent gating
// use the exact same switch.
// g_optForceMenuBind -> skeeto_menu_shell_settings.*
// When force-bind is disabled, a user may still bind `[` to skeeto_menu. The
// normal engine command path handles that binding; this timestamp is only a
// deferred fallback for builds where IN_KeyEvent reports the binding but the
// command callback is skipped by another input hook.
static std::atomic<DWORD> g_menuBracketPendingAt{ 0 };

bool HudMenuPage(int page) {
	return g_menuVisible && !g_menuParked && g_menuPage == page;
}

bool LastMusicMenuActive() { return HudMenuPage(kMenuPageLastMusic); }

// HUD position-preview rules (keep when adding new screen HUDs):
// 1) Own settings page: always draw with demo rows (HudMenuPage), even if the
//    option is currently off — so users can place it before enabling.
// 2) Peer layout preview: while ANY HudLayoutSubPage is open, every ENABLED
//    HUD in that list also draws (HudWantsDraw + opt). Those peers must fill
//    demo/fake rows via HudLayoutPeer(...), otherwise an empty live buffer
//    makes the panel invisible during position nudges.
// 3) Large panels (TAB 80/82, chapter stats 81/83/94/95) stay OUT of
//    HudLayoutSubPage so they do not auto-stack when adjusting other HUDs;
//    they only preview on their own pages (or held-key live view).
// 4) Chapter score toast HUD (93) is in the list; when that page is open the
//    Paint path may draw the big chapter/TAB panel underneath first.
bool HudLayoutSubPage() {
	if (!g_menuVisible || g_menuParked) return false;
	switch (g_menuPage) {
	case kMenuPageCacheOffload: return g_optCacheOffload;
	case kMenuPageRouteProgressHud: return true;
	case 5: case 12: case 13: case 14: case 15: case 17: case kMenuPageSiWarningHud:
	case 21: case 22: case 23: case 24: case 27: case 28: case 29: case 30: case 32: case 33: case 36: case 39: case 40: case 41: case kMenuPageMemoryHud: case kMenuPageSiPresenceHud: case kMenuPageWitchStartleHud: case kMenuPageTankRockNotice: case kMenuPageVoiceHud: case kMenuPageAmmoGfxHud: case kMenuPageAmmoSegHud: case kMenuPageBwSelfHud: case kMenuPageClientDmgNum: case kMenuPageUpgradeAmmoHud: case kMenuPageKillFeed: case kMenuPageMateLast: case kMenuPageMateLow: case kMenuPageMateSave: case kMenuPageInteractHud: case kMenuPageTongueCutHud: case kMenuPageChapStatsScoreHud: case kMenuPageTankTargetHud: case kMenuPageDamageSourceHud: case kMenuPageFriendlyFireHud: case kMenuPageSiAggroHud: case kMenuPageWitchRageHud: case kMenuPageBossDmgBoardHud: case kMenuPageIgniteHud: case kMenuPageWitchHpHud: 	case kMenuPageLaserRoundNotice:
	case kMenuPageLocalDirector:
	case kMenuPageSupplyScanHud:
		return true;
	default: return false;
	}
}

bool HudWantsDraw(bool opt, int page) {
	if (HudMenuPage(page)) return true;
	if (HudLayoutSubPage() && opt) return true;
	return opt;
}

bool HudLayoutPeer(bool opt, int page) {
	return HudLayoutSubPage() && opt && !HudMenuPage(page);
}

static bool CacheOffloadHudWanted() {
	return g_optCacheOffload && HudWantsDraw(g_optCacheOffloadHud, kMenuPageCacheOffload);
}

bool SkeetoFeaturesOn();
bool IdleSwapHudQuietActive();

HWND g_gameHwnd = nullptr;
static HWND g_menuHwnd = nullptr;
static DWORD g_menuWndTid = 0;
static int g_menuLastPx = INT_MIN, g_menuLastPy = INT_MIN, g_menuLastPw = 0, g_menuLastPh = 0;
static DWORD g_menuLastDrawAt = 0;
static bool g_menuPaintDirty = false;
HDC g_menuPaintDc = nullptr;
DWORD g_menuPaintTid = 0;
HFONT g_menuGdiFont = nullptr;
int g_menuGdiFontTall = 0;
static HDC g_menuMemDc = nullptr;
static HBITMAP g_menuMemBmp = nullptr;
static HGDIOBJ g_menuMemOld = nullptr;
static int g_menuMemW = 0, g_menuMemH = 0;
int g_menuGdiR = 255, g_menuGdiG = 255, g_menuGdiB = 255;
static const wchar_t* kMenuClass = L"SkeetoMenuWnd";
static bool g_dbgNecolaOrig = false;
static HMODULE g_necolaRuntime = nullptr;
// g_optNecolaAutoload → skeeto_listen_local_settings.*
static int g_necolaCmdOverride = -1; // -skeeto_necola 0/1 for this launch; -1 absent, -2 invalid
std::atomic<int> g_dbgLocalEnt{ 0 };
std::atomic<int> g_dbgLifeState{ -1 };
std::atomic<int> g_dbgLocalTeam{ -1 };
std::atomic<int> g_dbgObsMode{ -1 };
static std::atomic<int> g_dbgIncap{ -1 };
// Post-mission / transition: skip TeamHud + entity HUD that hit vgui surface hard while stats UI is up.
bool g_hudPostMissionQuiet = false;
int g_hudMatCreatesThisPaint = 0;
int g_hudMatCreateTotal = 0; // lifetime CreateNewTextureID (TeamHud / SurfHudMat)
bool g_hudMatTouchedThisPaint = false;
unsigned int g_surfTextureDrawFaults = 0;
unsigned int g_surfTextureQueryFaults = 0;
unsigned int g_surfTextureCreateFaults = 0;
int g_hudMatInvalidations = 0;
unsigned int g_texXhairInvalidations = 0;
std::atomic<DWORD> g_renderProbeUntil{0};
static unsigned int g_renderProbeFrames = 0;
static unsigned int g_renderProbeSlowFrames = 0;
static unsigned long long g_renderProbeMaxTotalUs = 0;
static unsigned long long g_renderProbeMaxOrigUs = 0;
static unsigned long long g_renderProbeMaxSkeetoUs = 0;
LONGLONG g_renderProbeQpcFreq = 0;
static constexpr int kHudMatCreateBudgetPerPaint = 2;
static constexpr int kHudMatCreateLifeMax = 64; // faces+sheets+few icon_* only; was unbounded
static constexpr unsigned int kHudMatSoftInvalidationLifeMax = 8;
std::atomic<bool> g_paintInGame{ false };
std::atomic<bool> g_paintConnected{ false };
std::atomic<bool> g_paintLoading{ false };
std::atomic<bool> g_paintGameUiVisible{ false };
static DWORD g_focusLeftAt = 0;
std::atomic_bool g_xhairHideScene{ false }; // set on game thread only
static DWORD g_xhairHideUntil = 0;
static bool g_sawGameWindow = false;
static void MenuShow(bool show);
void MenuForceClose();
static bool ListenIsHost() {
	return g_listenHost.load(std::memory_order_relaxed);
}

static void IdleSwapHudClearQuiet();
// Idle-flashlight module (client QoL). Defined far below; menu + Paint call in early.
static void SilentSiWarningHudPaint();
void SurfEnsureHudSubFont();
static void* EngNetChan();
static void MenuEnsureWindow();
static void MenuDestroyWindow();
static void MenuSyncWindowPos();
void MenuShellApplyLayeredAlpha();
static void MenuTick();
void MenuMarkDirty() { g_menuPaintDirty = true; }

void EscUiScheduleSettingsSave() {
    g_settingsDirty = true;
    g_settingsSaveAt = GetTickCount() + 400u;
    MenuMarkDirty();
}
static void MenuReleaseBackbuffer();
// Design size (logical). Scale fit uses this reference; painted panel height is content-driven.
static const int kMenuDesignW = 600;
static const int kMenuDesignH = 720; // scale reference only (not always the drawn height)
static const int kMenuMargin = 12;
static int g_menuW = kMenuDesignW;
static int g_menuH = kMenuDesignH;
float g_menuScale = 1.f;
static int g_menuFrameDesignH = kMenuDesignH; // this frame's panel height in design units
static int g_menuFrameDesignW = kMenuDesignW; // this frame's panel width in design units
static int g_menuClientCw = 0;
static int g_menuClientCh = 0;
static bool g_menuLayoutDry = false;
int g_menuContentBottom = 0;
static int g_menuContentRight = 0;
static constexpr int kSfxVolStep = 10;

// In-game menu layout / style -> skeeto_menu_shell_settings.*
// Kill-count HUD runtime (settings → skeeto_elim_hud_settings.*; persist → skeeto_elim_persist.*).
char g_elimLastMap[64] = {};
bool g_optHideAllCustomHud = false; // master visibility gate; vanilla HUD hiding stays independent
bool g_optHideAllWorldHud = false;  // master visibility gate; child switches remain unchanged
// Diagnostic pause: custom/world HUD drawing and their data sampling stop; menu, crosshair and
// driver modules stay. Edge actions live in PauseSamplingEdgePump (Paint thread).
bool g_optPauseSampling = false;
int g_hudResolutionScalePct = 100;
int g_hudResolutionScaleRawPct = 100; // always refreshed; panels may opt in without master
static constexpr int kElimFontStep = kHudFontStep;
// Local melee_kill stamp: cheaper/reliable melee-kill flag for death paths.
static DWORD g_meleeKillAt = 0;
static int g_meleeKillUid = 0;
static int g_meleeKillEnt = 0;
// Witch death: infected_death miscounts as CI; witch_killed undoes the same attacker.
static struct { int uid; bool elimCi, elimHsPool, elimHs, tabCi; bool valid; } g_ciKillUndo{};
struct ElimTankDedupSlot { int uid; DWORD at; };
static ElimTankDedupSlot g_elimTankDedup[4]{}; // overlapping multi-Tank deaths need more than one uid
static DWORD g_elimTankUnmatchedAt[2][4]{};    // id-less player_death / tank_killed pairing
// World-clock HUD (local wall clock). Independent of elim HUD.
bool g_optClock = false;
int g_clockAlign = 1;    // legacy; ignored once g_clockAbs
bool g_clockAbs = false;
int g_clockOffX = 16;
int g_clockOffY = 16;
int g_clockFont = 26;    // time px; date is derived
int g_clockScale = 100;
int g_clockLayoutFont = 26;
// Network statistics HUD. Samples engine-owned INetChannelInfo at 4 Hz; Paint only draws cache.
bool g_optNetGraphHud = false;
int g_netGraphHudDetail = 0; // 0 compact, 1 full (sv/var/in/out)
int g_netGraphHudAlign = 0;
bool g_netGraphHudAbs = false;
int g_netGraphHudOffX = 24;
int g_netGraphHudOffY = 72;
int g_netGraphHudFont = 18;
int g_netGraphHudScale = 100;
int g_netGraphHudLayoutFont = 18;
unsigned long g_netGraphHudFontId = 0;
int g_netGraphHudFontTall = 0;
unsigned long g_netGraphHudFontSmId = 0;
int g_netGraphHudFontSmTall = 0;
// NetGraph sample cache → skeeto_netgraph_hud.cpp
bool g_netGraphHudVanillaPinned = false;
bool g_netGraphHudVanillaHaveSnap = false;
int g_netGraphHudVanillaSnap = 0;
// Client UX auto datacache clear; pump and HUD runtime in skeeto_memory_hud.cpp
bool g_optClientAutoClearDatacache = false;
// Active SI counters. Only enabled metrics trigger a bounded 1..32 player-slot
// sample once per second; no general entity-table traversal is used.

// Extra HUD: speed / round timer settings → skeeto_elim_hud_settings.*.
// Workshop auto-update (ZIP disguised as .vpk under addons/workshop/). Default on.
bool g_optWorkshopUpdate = true;
// Steam published file id — only probe addons\workshop\<id>.vpk (no folder scan).
char g_workshopId[24] = "3787239937";
bool g_optMapHud = false;
bool g_optSupplyRadar = false;
int g_mapHudAlign = 4;
bool g_mapHudAbs = false;
int g_mapHudOffX = 0;
int g_mapHudOffY = 8;
int g_mapHudFont = 22;
int g_mapHudScale = 100;
int g_mapHudLayoutFont = 22;
unsigned long g_mapHudFontId = 0;
int g_mapHudFontTall = 0;
unsigned long g_mapHudFontSmId = 0;
int g_mapHudFontSmTall = 0;
bool g_optReviveHud = false;
bool g_optInteractHud = false;   // screen HUD: local player's own interaction progress
bool g_optTankTargetHud = false; // client-side Tank m_lookatPlayer target HUD
bool g_optDamageSourceHud = false;
bool g_optFriendlyFireHud = false;
bool g_optSiAggroHud = false;      // SI m_lookatPlayer == local player
bool g_optWitchRageHud = false;    // Witch m_rage / m_wanderRage
bool g_optWitchHpHud = false;      // Witch checkpoint damage estimate HUD
bool g_optBossDmgBoardHud = false; // post tank_killed / witch_killed damage ranking
bool g_optIgniteHud = false;       // zombie_ignited on Witch / Tank toast
int g_damageSourceHudMode = 0; // 0=teammates, 1=all sources
bool g_optWorldFriendlyFireDmgNum = false;
int g_revHudAlign = 4;
bool g_optInteractHudAbs = false;
int g_optInteractHudAlign = 4;
int g_interactHudOffX = 0;
int g_interactHudOffY = 168;
int g_interactHudFont = 14;
int g_interactHudScale = 100;
bool g_revHudAbs = false;
int g_revHudOffX = 0;
int g_revHudOffY = 168;
int g_revHudFont = 20;
int g_revHudScale = 100;
int g_revHudLayoutFont = 20;
unsigned long g_revHudFontId = 0;
int g_revHudFontTall = 0;
unsigned long g_revHudFontSmId = 0;
int g_revHudFontSmTall = 0;
// Adrenaline duration HUD — ampule + ECG (not glass-stripe panels).
bool g_optAdrenHud = false;
int g_adrenHudAlign = 5;
bool g_adrenHudAbs = false;
int g_adrenHudOffX = 0;
int g_adrenHudOffY = 140;
int g_adrenHudFont = 28;
int g_adrenHudScale = 100;
int g_adrenHudLayoutFont = 28;
static unsigned long g_adrenHudFontId = 0;
static int g_adrenHudFontTall = 0;
static unsigned long g_adrenHudFontSmId = 0;
static int g_adrenHudFontSmTall = 0;
int g_offAdrenalineActive = -1;
// Shove fatigue / cooldown HUD — punch dial (not glass / not adren ampule).
bool g_optShoveHud = false;
int g_shoveHudAlign = 5;
bool g_shoveHudAbs = false;
int g_shoveHudOffX = 0;
int g_shoveHudOffY = 220;
int g_shoveHudFont = 18;
int g_shoveHudScale = 100;
int g_shoveHudLayoutFont = 18;
static unsigned long g_shoveHudFontId = 0;
static int g_shoveHudFontTall = 0;
int g_offShovePenalty = -1;
int g_offNextShoveTime = -1;
// Reload / next-fire radial near crosshair — twin arc gate.
bool g_optFireGateHud = false;
bool g_fireGateHudReload=true,g_fireGateHudFire=true;
bool g_fireGateHudAbs = false;
int g_fireGateHudOffX = 0; // from screen center
int g_fireGateHudOffY = 0;
int g_fireGateHudSize = 56; // radius px at 1080p-ish; clamped
int g_fireGateHudSide = 0; // 0下 1上 2左 3右 — arc opens away from crosshair
bool g_reloadOverlaySuppressXhair = false; // Paint thread, refreshed before every crosshair dispatch
int g_offNextPrimaryAttack = -1;
int g_offNextSecondaryAttack = -1;
int g_offNextAttack = -1; // CBaseCombatCharacter::m_flNextAttack
int g_offPlaybackRate = -1; // CBaseAnimating::m_flPlaybackRate
int g_offInReload = -1;
// Hazard tags — ground molotov / bile jar / Spitter acid duration.
bool g_optHazMolotov = false;
bool g_optHazBileJar = false;
bool g_optHazSpitter = false;
int g_hazHudAlign = 3;
bool g_hazHudAbs = false;
int g_hazHudOffX = 0;
int g_hazHudOffY = 300;
int g_hazHudFont = 16;
int g_hazHudScale = 100;
int g_hazHudLayoutFont = 16;
static unsigned long g_hazHudFontId = 0;
static int g_hazHudFontTall = 0;
static constexpr int kHazZoneMax = 8;
// kHazMolotov / kHazBileGround / kHazSpitGround — see skeeto_throw_land.h
struct HazZoneSlot {
	int type = 0;
	float end = 0.f;
	float start = 0.f;
};
static HazZoneSlot g_hazZones[kHazZoneMax]{};
bool g_optTeamHud = false;
int g_teamWorldNamesColor = RGB(210, 235, 255);
int g_teamWorldNamesSize = 14;
unsigned long g_teamWorldNamesFont = 0;
int g_teamWorldNamesFontPx = 0;
bool g_optNativeWorldNames = false; // stock style, bounded team cache, realism disabled
bool g_optTeamWorldNames = false; // independent survivor nameplates, disabled in realism
bool g_optTeamWorldHud = false; // compact always-on HP tag above remote survivors
bool g_optWorldFriendlyFire = false;
bool g_optWorldWitchKill = false;
bool g_optWorldTankKill = false;
bool g_optWorldRescue = false;
bool g_optWorldMeleeSkeet = false;
bool g_optWorldLevel = false;
bool g_optWorldSkeet = false;
bool g_optWorldTongueCut = false;
bool g_optWorldMeleeCrown = false;
bool g_optWorldCrown = false;
bool g_optWorldActionProgress = false;
bool g_optWorldBileMark = false;
bool g_optWorldTankSlayer = false;
bool g_optWorldWitchStartle = false;
bool g_optWorldBlackWhite = false;  // teammate black-and-white badge above their world bar
bool g_worldHudRealism = false;
// Per-character survivor outline color. -1 means server/game default (no override).
// Character order matches Team HUD: Nick, Rochelle, Coach, Ellis, Bill, Zoey, Francis, Louis.
int g_survivorGlowSel = 0;
#include "skeeto_client_perf_types.h"
// -1 means the game/other mods retain ownership of the corresponding RGB Cvars.
int g_glowStateColor[kGlowStateCvarCount] = { -1, -1, -1, -1, -1 };
int g_glowStateSel = 0;
static DWORD g_survivorGlowNextAt = 0;
static constexpr int kSurvivorGetGlowColorVmt = 239; // MSVC SDK: vtable byte offset 0x3BC
using SurvivorGetGlowColorFn = void(__thiscall*)(void*, float*, float*, float*, float*);
static SurvivorGetGlowColorFn g_origSurvivorGetGlowColor = nullptr;
static void** g_survivorGlowVtable = nullptr;
static void* g_survivorGlowHookEnt[kTeamHudMax]{};
static int g_survivorGlowHookColor[kTeamHudMax]{};
DWORD g_chargerChargeUntil[65]{}; // event-driven Level window; no entity polling
int g_teamHudFont = 22;
int g_teamHudSel = kTeamHudSelSelf; // 默认先挪自己的固定血条
int g_teamHudStyle = 0; // 0经典 1竞技条 2极简 3战术格 4大数字 5角色色 6切角框
int g_teamHudScale = 100;
int g_teamHudShow = kTeamHudShowAll; // 0全队 1仅自己
int g_teamHudMaxOthers = kTeamHudCardMax; // 1..kTeamHudCardMax teammate cards when not self-only
int g_teamHudPxOverride = 0; // paint-only scale (self card); avoids mutating g_teamHudScale mid-frame
int g_teamHudX[kTeamHudCardMax] = { 16, 16, 16, 16, 392, 392, 392, 392 };
int g_teamHudY[kTeamHudCardMax] = { 16, 124, 232, 340, 16, 124, 232, 340 };
// 自己的血条：与角色栏位脱钩，位置固定，不随本局角色变化
bool g_dirHudAbs = false;
int g_dirHudX = 0;
int g_dirHudY = 14;
int g_dirHudScale = 100;
int g_dirHudFont = 24;
int g_dirHudLayoutFont = 24;
int g_offClip1 = -1;
int g_offUpgradeBitVec = -1;
int g_offUpgradedAmmo = -1;
int g_offHasDualWeapons = -1; // CTerrorGun::m_hasDualWeapons (dual pistols)
int g_offAmmoType = -1;
int g_offMyWeapons = -1;
int g_offAmmo = -1;
int g_offHanging = -1;
int g_offReviveCount = -1;
int g_offThirdStrike = -1;
int g_offHealthBuffer = -1;
int g_offHealthBufferTime = -1;
int g_offClientIntensity = -1;
int g_offTongueOwner = -1;
int g_offPounceAttacker = -1;
int g_offJockeyAttacker = -1;
int g_offCarryAttacker = -1;
int g_offPummelAttacker = -1;
int g_offHangingTongue = -1;
int g_offReviveOwner = -1;
int g_offProgStart = -1;
int g_offProgDur = -1;
bool g_optAmmoHud = false;
bool g_optAmmoHudClipOnly = false;
bool g_optAmmoHudSecClip = false; // show secondary (pistol/magnum/saw) magazine
int g_ammoGfxStyle = 0;     // 0 off / 1 segments / 3 straight bar; 2 is retired
int g_ammoGfxPos = 3;       // bar: 0 up / 1 down / 2 left / 3 right; default right
int g_ammoGfxScale = 100;   // 50-200 shared
bool g_ammoSegAbs = false;  // segment free XY
int g_ammoSegOffX = 0;
int g_ammoSegOffY = 0;
bool g_ammoHudAbs = false;
int g_ammoHudOffX = 0;
int g_ammoHudOffY = 0;
int g_ammoHudFont = 36;
int g_ammoHudScale = 100;
int g_ammoHudLayoutFont = 36;
unsigned long g_ammoFontId = 0;
int g_ammoFontTall = 0;
unsigned long g_ammoFontSmId = 0;
int g_ammoFontSmTall = 0;
bool g_optUpgradeAmmoHud = false;
bool g_upgradeAmmoHudAbs = false;
int g_upgradeAmmoHudAlign = 4;
int g_upgradeAmmoHudOffX = 0;
int g_upgradeAmmoHudOffY = 0;
int g_upgradeAmmoHudScale = 100;
bool g_optBwSelfHud = false;
bool g_bwSelfHudAbs = false;
int g_bwSelfHudAlign = 4;
int g_bwSelfHudOffX = 0;
int g_bwSelfHudOffY = 0;
int g_bwSelfHudScale = 100;
bool g_optItemHud = false;
int g_itemHudAlign = 4;
bool g_itemHudAbs = false;
int g_itemHudOffX = 150;
int g_itemHudOffY = 90;
int g_itemHudScale = 100;
int g_itemHudNade = 0;
int g_itemHudKit = 0;
int g_itemHudPills = 0;
DWORD g_itemHudSampleAt = 0;
// local_* INI / necola_autoload → skeeto_listen_local_settings.*
// Listen-host only: post-hook StartMeleeSwing so cooldown follows scripts/melee
// refire_delay instead of viewmodel sequence length. Default off; remote untouched.
// Dedicated-like: keep normal playback rate; allow the next swing to interrupt mid-anim.
// local_melee_script_timing / local_pausable → skeeto_listen_local_settings.*
static int g_localDirectorFontId = 0;
static int g_localDirectorFontTall = 0;
// local_director_* / local_debug_* → skeeto_listen_local_settings.*
bool g_localDebugHitboxesApplied = false;
// Client UX (works on listen + remote; pure client draw).
// Client-only survivor BOT display names. Empty entries follow the effective
// game/mod localization. No network player name or server state is changed.
const BotNameDef kBotNameDefs[kBotNameCount] = {
	{ "nick",     L"Nick",     "L4D360UI_Gambler" },
	{ "rochelle", L"Rochelle", "L4D360UI_Producer" },
	{ "coach",    L"Coach",    "L4D360UI_Coach" },
	{ "ellis",    L"Ellis",    "L4D360UI_Mechanic" },
	{ "bill",     L"Bill",     "L4D360UI_NamVet" },
	{ "zoey",     L"Zoey",     "L4D360UI_TeenGirl" },
	{ "francis",  L"Francis",  "L4D360UI_Biker" },
	{ "louis",    L"Louis",    "L4D360UI_Manager" },
};
bool g_optClientBotNames = false;
wchar_t g_clientBotNames[kBotNameCount][kBotNameMaxUnits + 1]{};
char g_clientBotNamesUtf8[kBotNameCount][96]{};
static std::atomic_uint32_t g_botNameLocalizeHitMask{0};
static uint32_t g_botNameReportedHitMask = 0;
static void** g_botNameLocalizeVtable = nullptr;
using BotNameLocalizeFindFn = wchar_t*(__thiscall*)(void*, const char*);
static BotNameLocalizeFindFn g_origBotNameLocalizeFind = nullptr;
static DWORD g_botNameHookRetryAt = 0;
static bool g_botNameRuntimeActive = false;
int g_botNameMenuRole = 0;
wchar_t g_botNameMenuStatus[128]{};
bool g_optClientThrowLand = false;    // throwable landing marker
bool g_throwLandOnAttack = true;     // preview only while holding LMB by default
int g_offThrowTime = -1;
int g_throwLandStyle = kThrowStyleBeam;
int g_throwLandHz = 0; // 0 keeps the existing adaptive 20 Hz / 150 ms cadence
static constexpr int kThrowRefreshRates[] = { 0, 10, 20, 30, 60 };
std::atomic_bool g_throwLandReset{false};
// Paint is the only producer. Explicit render diagnostics may read on the game
// thread; timing is collected only while the existing render probe is enabled.
ThrowPredictDiag g_throwPredictDiag{};
bool g_optStaggerHud = false;         // local-interaction SI stagger window (single world target)
int g_staggerHudStyle = 0;            // 0=yellow vertical strip (side), 1=hourglass above head
bool g_optWorldTankPredict = false;   // world HUD: Tank punch timer / facing / range / look-at
bool g_optWorldTankPredictTimer = true;
bool g_optWorldTankPredictFacing = true;
bool g_optWorldTankPredictRange = true;
bool g_optWorldTankPredictTarget = true;
bool g_optClientNoCorpseSi = false;   // zero SI/Tank ragdoll cvars; never hide pawn slots
// client_hide_back_* settings → skeeto_clientux_settings.* (menu table in skeeto_platform_menu.h)
static constexpr int kClientAddonBitsOffset = 0x1880;
static constexpr int kClientAddonWeaponsOffset = 0x1884;
static int g_offClientAddonBits = -1, g_offClientAddonWeapons = -1;
using ClientAddonUpdateFn = void(__thiscall*)(void*);
static ClientAddonUpdateFn g_origClientAddonUpdate = nullptr;
static uint8_t* g_clientAddonTarget = nullptr;
static uint8_t g_clientAddonPatch[6]{};
static bool g_clientAddonHooked = false;
bool g_clientAddonFailed = false;
static uint32_t g_clientAddonCalls = 0, g_clientAddonFiltered = 0;
static std::atomic_uint32_t g_clientAddonWrongThread{0};
bool g_optClientNoCorpseCi = false;   // zombie_death exact CI/Witch hide + maxcount cvars
bool g_optClientCorpseDissolve = false;   // SI/Tank particle dissolve (remote OK)
bool g_optClientCorpseDissolveCi = false; // Common + Witch particle dissolve (remote OK)
// Periodic cl_destroy_ragdolls. Standalone OK; also compatible with dissolve (unlike no-corpse
// cvar zeroing, does not fight particle parenting).
bool g_optClientDissolveRagClean = false;
DWORD g_dissRagCleanNextAt = 0;
// kDissRagCleanIntervalMs — see skeeto_render_effects.h
int g_optClientDissolveType = 2;        // 0 Normal / 1 Electrical / 2 Electrical Light / 3 Core
int g_optClientDissolveMs = 550;        // effect lifetime + timing scale basis
// campaign_*_outline* / interact_scan_* / client_alarm_car_glow_* → skeeto_scan_outline_settings.*
int g_interactScanSel = 0;
static bool g_alarmCarGlowRejected = false;       // glow native / resolve failed
static bool g_alarmCarGlowApproxArmed = false;    // client RecvTable lacks m_bDisabled; glass proxy
bool g_optClientPerf[kClientPerfGroupCount] = {}; // SkeetoScript Client Perf Presets; all default off
bool g_clientPerfDirty = false;
bool g_optClientAcidOutline = false;       // Skeetoscript spit acid range estimate (default off)
int g_optClientAcidOutlineRadius = 75;     // UNVERIFIED; cycle 60/75/90/105
int g_optClientAcidOutlineWidth = 3;       // outline stroke px 1..4 (default 3)
int g_optClientAcidOutlineColor = 0;       // 0 green (original)
#include "skeeto_render_effects.h"
// DissCiHurtNote — skeeto_no_corpse.h
// client_infected_hp / client_dmg_* / client_force_* / client_disable_* → skeeto_client_visual_settings.*
int g_clientFlashlightBrightnessQ = 1; // 0..12 quarter steps; applied only with force flashlight
bool g_optCrashGuardAutoClearDecals = false; // periodic r_cleardecals; default off
int g_optCrashGuardClearDecalsInterval = 60; // 30/60/90/120 seconds
DWORD g_crashGuardClearDecalsLastAt = 0;
bool g_crashGuardClearDecalsImmediate = false;
// client_silent_si* → skeeto_clientux_settings.*
bool g_optClientIdleFlashlight = false; // remember own flashlight state, undo the idle bot's change
bool g_optClientIdleViewRestore = false; // restore view after idle takeover
bool g_optClientIdlePersonRestore = false; // restore native first/third-person camera
// wmodel_scale* → skeeto_clientux_settings.*
int g_wmsMenuSel = 0; // 0 master, 1 si, 2 common
bool g_optClientIdleWepRestore = false; // restore weapon slot after idle takeover
bool g_optClientHoldSemiFire = false; // hold primary attack to keep a semi-auto firing
bool g_optClientHoldSemiAac = false; // optional conservative synthetic cadence
int g_offTpsMountedGun = -1, g_offTpsMountedWeapon = -1;
int g_offTpsMoveType = -1, g_offTpsWaterLevel = -1;
// Cadence step for that feature. Index -> base ms: 0=50, 1=90, 2=130, 3=160, 4=200, 5=250, each with the
// listed jitter span. Server macro policies vary; jitter alone does not bound detection risk.
// Optional AAC uses a slower press floor and a longer release without changing weapon logic.
static constexpr int kHoldSemiRateCount = 6;
static constexpr DWORD kHoldSemiRateBase[kHoldSemiRateCount] = { 50, 90, 130, 160, 200, 250 };
static constexpr DWORD kHoldSemiRateSpan[kHoldSemiRateCount] = { 10, 20, 40, 40, 60, 50 };
static constexpr int kHoldSemiRateDefault = 2;
int g_holdSemiRate = kHoldSemiRateDefault;
bool g_optShotgunReloadPump = false;  // auto reload while a pump shotgun is in hand
bool g_optShotgunReloadAuto = false;  // auto reload while an auto shotgun is in hand
bool g_optClientSiSpawnHud = false;
bool g_optClientSiProximityHud = false;
int g_siWarnStyle = 0; // 0=text, 1=transparent SI icon
bool g_siWarnAbs = false;
int g_siWarnAlign = 4; // 上中，与其它 HUD 的标准布局语义一致
int g_siWarnOffX = 0;
int g_siWarnOffY = 72;
int g_siWarnScale = 100;
static unsigned long g_siWarnIconFont = 0;
static int g_siWarnIconFontPx = 0;
// 砍舌提示 HUD（SkeetoScript 第 2 页 [3]，设置页 kMenuPageTongueCutHud）。默认关。
bool g_optClientTongueCutHud = false;
int g_tongueCutStyle = 0; // 0 文字 1 透明图标（同特感预警）
bool g_tongueCutAbs = false;
int g_tongueCutAlign = 4;
int g_tongueCutOffX = 0;
int g_tongueCutOffY = 300;
int g_tongueCutScale = 100;
bool g_tongueCutReady = true;
bool g_tongueCutResult = true;
bool g_tongueCutNetComp = true;
int g_tongueCutOffsetMs = 0;  // 正数 = 提前
int g_tongueCutFlashMs = 250;
int g_tongueCutAdjSel = 2;    // 菜单 -/+ 目标：0 偏移 1 时长 2 大小（不存 ini）
bool g_optClientDspLock = false; // 听声辨位: block dsp_volume writes so it stays 0
bool g_optClientDspOff = false;  // sub-option of it: also force dsp_off 1
// Idle-flashlight module state (all touched on the game/Paint thread only).
// g_idleFlashWantOn is the baseline; g_idleFlashArmed is what lets the pump act.
// They are separate on purpose: a captured baseline must NOT make the pump act
// while the bot still owns the pawn, and an unarmed 0 timestamp must never be
// treated as "due now".
// Last EF_DIMLIGHT while we were actually playing. Remote idle events often
// arrive after the bot already changed the pawn light — prefer this over the
// Mute flashlight click (EmitSound) for the idle/restore window, plus a short tail.
bool g_optClientLowAmmoSound = false; // low-ammo click on each shot below 20% mag
bool g_optClientLowHealthCue = false; // red screen fade at 39% HP (once until healed)
bool g_optClientHealFade = false;     // green screen fade on pills / adrenaline
bool g_optClientEmptyMagSound = false;// dry-fire cue when mag empty / last round
bool g_optClientShellImpact = false;  // shell casing impact (Shell Impact Sounds)
bool g_optClientClankReload = false;  // mag drop on reload (Clank!)
// client_*_volume matrix → skeeto_clientux_settings.*
int g_soundVolumeMenuSel = 0; // category index across the mixer pages
int g_soundVolumeAuxSel = -1; // hit / background / safe / last, or none
static constexpr int kAudioMixerConVarCount = 21; // master + 17 categories + hit + safe + last-man music
static void* g_audioMixerVars[kAudioMixerConVarCount]{};
static DWORD g_audioMixerSyncAt = 0;
bool g_optSpotlightVision = false;    // client-only keyed omni dlight
int g_spotlightBrightnessPct = 115;   // 20–200%; default brighter than v1
int g_spotlightRadius = 350;           // Source units, 250–1200; GPU cost scales sharply with lit area
int g_spotlightColorR = 235;
int g_spotlightColorG = 240;
int g_spotlightColorB = 230;
int g_spotlightMenuSel = 0;            // 0=brightness 1=radius 2/3/4=RGB
// g_optLocalViewRoll → skeeto_listen_local_settings.*
bool g_optParry = false;
bool g_optParryWhiteFlash = true;
int g_parryFlashDurationTenths = 2;
bool g_optParryHunter = true;
bool g_optParryJockey = true;
bool g_optParryLevel = true;
bool g_optParryRock = true;
bool g_optParryTongue = false;
bool g_optParryBoomer = false;
bool g_optParryWitch = false;
bool g_optParrySkeet = true;
bool g_optParryMeleeSkeet = true;
// supply_scan_* settings → skeeto_scan_outline_settings.*
char g_parrySoundSelected[96]{}; // empty = random; sound-relative skeeto/parry/name
static bool g_parrySoundScanned = false;
bool g_optIncapRoll = false;
bool g_optLadderStep = false;
bool g_optJockeyLeap = false;
bool g_optGunReverb = false;
bool g_optGunFeel = false;
int g_gunFeelPreset = 0;
int g_gunFeelGain = 55;
bool g_optScorch = false;
// local_view_roll_* → skeeto_listen_local_settings.*
int g_viewRollAdjSel = 0;             // setup page -/+: 0 angle, 1 threshold
bool g_optFinaleRescueHud = false;    // finale rescue countdown HUD
bool g_optThrowNoticeHud = false;     // actual networked projectiles; bounded recv queue
bool g_throwNoticeHudAbs = false;
int g_throwNoticeHudAlign = 4;
int g_throwNoticeHudOffX = 0;
int g_throwNoticeHudOffY = 108;
unsigned long g_voiceHudFontId = 0;
int g_voiceHudFontTall = 0;
// Skeeto TAB board (自定义 HUD 第 5 页 [7]，设置页 kMenuPageTabBoard)。默认关。
// Panel style shared by the TAB board and the chapter stats panel: one struct, one
// menu page body / digit handler, separate INI keys. Paint only reads the struct and
// the constant preset tables below. Defaults reproduce the pre-style look exactly.
static int PsClamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Style page [1]..[7]; custom RGB is set by console command, and [7] resets the
// style while retaining that RGB value.
static bool PanelStyleMenuDigit(PanelStyle* st, const PanelStyle& def, int digit) {
	switch (digit) {
	case 1: st->bg = (PsClamp(st->bg, 0, kPsBgCustom) + 1) % kPsBgN; return true;
	case 2: st->alpha = st->alpha >= 100 ? 60 : PsClamp((st->alpha / 10 + 1) * 10, 60, 100); return true;
	case 3: st->accent = (PsClamp(st->accent, 0, kPsAccentN - 1) + 1) % kPsAccentN; return true;
	case 4: st->text = (PsClamp(st->text, 0, kPsTextN - 1) + 1) % kPsTextN; return true;
	case 5: st->border = (PsClamp(st->border, 0, kPsBorderN - 1) + 1) % kPsBorderN; return true;
	case 6: st->zebra = !st->zebra; return true;
	case 7: {
		const int cr = st->cr, cg = st->cg, cb = st->cb;
		*st = def;
		st->cr = cr; st->cg = cg; st->cb = cb;
		return true;
	}
	default: return false;
	}
}

bool PanelStyleMenuDigitBridge(PanelStyle* st, const PanelStyle& def, int digit) {
	return PanelStyleMenuDigit(st, def, digit);
}

static const wchar_t* PanelStyleBgName(int i) {
	switch (i) {
	case 1: return UiText(UiId::PsBgBlack, L"纯黑");
	case 2: return UiText(UiId::PsBgBlue, L"深蓝");
	case 3: return UiText(UiId::PsBgPurple, L"深紫");
	case 4: return UiText(UiId::PsBgGreen, L"墨绿");
	case kPsBgCustom: return UiText(UiId::PsBgCustom, L"自定义");
	default: return UiText(UiId::PsBgDefault, L"深灰蓝（默认）");
	}
}

static const wchar_t* PanelStyleAccentName(int i) {
	switch (i) {
	case 1: return UiText(UiId::PsAccBlue, L"天蓝 + 金");
	case 2: return UiText(UiId::PsAccViolet, L"紫罗兰 + 粉");
	case 3: return UiText(UiId::PsAccOrange, L"橙红 + 明黄");
	case 4: return UiText(UiId::PsAccSilver, L"银白 + 青");
	default: return UiText(UiId::PsAccTeal, L"青绿 + 琥珀（默认）");
	}
}

static const wchar_t* PanelStyleTextName(int i) {
	switch (i) {
	case 1: return UiText(UiId::PsTextWhite, L"纯白");
	case 2: return UiText(UiId::PsTextWarm, L"暖白");
	case 3: return UiText(UiId::PsTextGray, L"浅灰");
	default: return UiText(UiId::PsTextCool, L"冷白（默认）");
	}
}

static const wchar_t* PanelStyleBorderName(int i) {
	switch (i) {
	case 0: return UiText(UiId::PsBorderNone, L"无");
	case 2: return UiText(UiId::PsBorderThick, L"粗");
	default: return UiText(UiId::PsBorderThin, L"细（默认）");
	}
}
int g_tbCmdDone = 0;           // menu [7]/[8]/[9] digit after a verified TAB bind
DWORD g_tbCmdDoneUntil = 0;
// Edit-keys list Skeeto section (菜单样式第 2 页 [3])。特例：默认开（INI 无此键即开）。
// g_optKbListSection -> skeeto_menu_shell_settings.*
bool g_optKillFeed = false; // kill list HUD; event ingest only
int g_optKillFeedStyle = 0; // 0 classic glass / 1 CS2 comic
bool g_killFeedAbs = false;
int g_killFeedAlign = 2;
int g_killFeedOffX = 0;
int g_killFeedOffY = 0;
int g_killFeedScale = 100;
int g_killFeedSiLang = 2; // 0=English, 1=Chinese, 2=follow UI.
int g_killFeedSide = 0; // 0 right, 1 left. Default matches the current right edge.
int g_killFeedIconStyle = 2; // 0=clear silhouette, 1=game/mod HUD icons, 2=game/mod mirrored (default; matches pre-3-way look)
bool g_killFeedIconModeLoaded = false; // INI had killfeed_icon_mode: ignore legacy killfeed_icon_style
bool g_optWitchStartleHud = false;     // witch_harasser_set screen banner
bool g_witchStartleHudAbs = false;
int g_witchStartleHudAlign = 4;
int g_witchStartleHudOffX = 0;
int g_witchStartleHudOffY = 90;
int g_witchStartleHudFont = 20;
int g_witchStartleHudScale = 100;
unsigned long g_witchStartleFontId = 0;
int g_witchStartleFontTall = 0;
DWORD g_witchStartleUntil = 0;
DWORD g_witchStartleT0 = 0;
wchar_t g_witchStartleName[24]{};
static bool g_finaleRescueActive = false;
static DWORD g_finaleRescueT0 = 0;
static bool g_finaleRescueVehicleReady = false;
static DWORD g_finaleRescueVehicleAt = 0;
static constexpr int kFinaleTankNodeMax = 8;
static int g_finaleTankNodeCount = 0;
// survivor_glow_* / glow_* → skeeto_glow_settings.*
int g_survivorGlowRenderSel = 0;       // 0=brightness, 1=blur
bool g_optTankRockNotice = false; // ability_use ability_throw ticket rail
static constexpr int kTankRockNoticeMax = 4;
struct TankRockNoticeSlot {
	int userId = 0;
	DWORD t0 = 0;
	DWORD until = 0;
	int kind = 0; // 0 unknown, 1 右键砖, 2 E砖, 3 R砖
};
static TankRockNoticeSlot g_tankRockNotice[kTankRockNoticeMax]{};
int g_tankRockNoticeMs = 2200; // visible window; ini-tunable
int g_tankRockNoticeHudAlign = 4;
bool g_tankRockNoticeHudAbs = false;
int g_tankRockNoticeHudOffX = 0;
int g_tankRockNoticeHudOffY = 56;
int g_tankRockNoticeHudFont = 18;
int g_tankRockNoticeHudScale = 100;
static unsigned long g_tankRockNoticeFontId = 0;
static int g_tankRockNoticeFontTall = 0;
bool g_optDirectorPhaseHud = false;
bool g_optRouteProgressHud = false;
int g_routeProgressMode = 0; // 0: threshold notices (default), 1: live percentage
// Event 只留下最近一次命令。1=查这一章，2=停止并收起提示。Paint 再消费。
bool g_routeProgressAbs = false;
int g_routeProgressX = 0, g_routeProgressY = 120;
int g_dirPhaseHudAlign = 4;
bool g_dirPhaseHudAbs = false;
int g_dirPhaseHudOffX = 0;
int g_dirPhaseHudOffY = 122;
int g_dirPhaseHudFont = 24;
int g_dirPhaseHudScale = 100;
int g_dirPhaseHudMode = 1;           // 1 = flash 5s on change, 2 = always on
unsigned long g_dirPhaseFontId = 0;
int g_dirPhaseFontTall = 0;
int g_finaleHudAlign = 4;             // legacy anchor; ignored after first draw
bool g_finaleHudAbs = false;
int g_finaleHudOffX = 0;
int g_finaleHudOffY = 34;
int g_finaleHudFont = 15;
int g_finaleHudScale = 100;
int g_finaleHudLayoutFont = 15;
static unsigned long g_finaleHudFontId = 0;
static int g_finaleHudFontTall = 0;
static unsigned long g_finaleHudFontSmId = 0;
static int g_finaleHudFontSmTall = 0;
bool g_optCustomDirectorHud = false;  // our 8-player intensity bars (no vanilla cvar)
// Main-menu-only Background Engine. Missing config key stays disabled.
// g_optBackgroundEngine -> skeeto_background_settings.*
bool g_optMainMenuUi = false;
// g_optSktCvarRemember -> skeeto_escmenu_settings.*
// g_optPluginPlatform -> skeeto_menu_shell_settings.*
static int g_pluginPlatformCmdOverride = -1; // -skeeto_plugin_platform 0/1 for this launch; -1 absent, -2 invalid
void PluginMenuPaintPump(int mode);
bool PluginMenuRefresh();

#include "skeeto_nativeui_settings.h"
static int g_mainUiQuickMode=0,g_mainUiQuickDifficulty=1;
static bool g_optMainUiRememberServers=false,g_optMainUiServerQuery=false,g_optMainUiBattleArchive=false;
static SRWLOCK g_mainUiServerLock=SRWLOCK_INIT;
static MainUiServerRecord g_mainUiCurrentServer{};

bool MainUiTryReadCurrentServer(MainUiServerRecord& out) {
    if (!TryAcquireSRWLockShared(&g_mainUiServerLock)) return false;
    out = g_mainUiCurrentServer;
    ReleaseSRWLockShared(&g_mainUiServerLock);
    return true;
}
static std::atomic_uint g_mainUiServerGeneration{0};
static bool g_mainUiConfigDirty=false;static DWORD g_mainUiConfigSaveAt=0;
static DWORD g_mainUiBattleStart=0;static bool g_mainUiBattleCaptured=false;
static bool g_mainUiBattlePending=false; // successful exit: capture after Paint refreshes presence
int g_mainUiAccent = 0;
static bool g_mainUiBackdropFollow=false;
static int g_mainUiBackdropRgb=0;
static int g_mainUiBackdrop = 0; // 0 = text-only; 100 = original panel opacity.
#include "skeeto_mainui_layout.h"
#include "skeeto_mainui_sliders.h"
#include "skeeto_mainui_shortcuts.h"
#include "skeeto_mainui_slot_paint.h"
#include "skeeto_mainui_home_view.h"
static int g_mainUiButtonLimit = 256;
std::atomic_bool g_mainUiMenuContext{false}; // Published by Paint; worker only reads.
static std::atomic_bool g_mainUiInputReady{false};
// background_* persisted keys -> skeeto_background_settings.*
void* g_backgroundVolumeVar = nullptr;
std::atomic_bool g_backgroundCoreInitialized{false};
std::atomic_bool g_backgroundShutdownPending{false};
static std::atomic_int g_backgroundPauseRequest{-1}; // console -> Paint: 0 resume, 1 pause, 2 toggle
static bool g_backgroundScanAttempted = false;
// Config Override: loose cfg/skeeto_*.cfg + vanilla exec each chapter. Default off.
enum {
	kCfgOvMaxPresets = 16,
	kCfgOvMaxLines = 64,
	kCfgOvLineMax = 240,
	kCfgOvIdMax = 48,
	kCfgOvMaxFileBytes = 64u * 1024u,
	kCfgOvMaxTracked = 96
};
// cfg_override persisted keys -> skeeto_cfg_override_settings.*
static_assert(kCfgOvIdMax == kCfgOverridePresetMax, "cfg preset id cap mismatch");
static char g_cfgOvPresets[kCfgOvMaxPresets][kCfgOvIdMax]{};
int g_cfgOvPresetCount = 0;
static int g_cfgOvPresetIdx = -1;
char g_cfgOvLines[kCfgOvMaxLines][kCfgOvLineMax]{};
int g_cfgOvLineCount = 0;
// g_cfgOvNeedScan / g_cfgOvLoaded -> skeeto_cfg_override_settings.*
static bool g_cfgOvApplying = false;
static int g_cfgOvApplyLogLeft = 8;
struct CfgOvTouch {
	char name[64];
	char baseline[48];
};
static CfgOvTouch g_cfgOvTouched[kCfgOvMaxTracked]{};
static int g_cfgOvTouchedCount = 0;
static void CfgOvScanPresets();
static bool CfgOvLoadCurrent();
static void CfgOvApply(bool chapterEdge);
static void CfgOvSelectPreset(const char* id);
static bool CfgOvCycle(int delta, bool applyNow);
static bool CfgOvSetById(const char* id, bool applyNow);
static void CfgOvRestoreTouched();

bool SurvivorGlowWanted() {
	if (g_optSurvivorGlowAlways) return true;
	for (int i = 0; i < kTeamHudCharMax; ++i)
		if (g_survivorGlowColor[i] >= 0) return true;
	return false;
}

// Fast gate: skip the whole custom HUD paint block when nothing is enabled (menu layout preview still runs).
bool NativeWorldNamesWanted() {
	return g_optNativeWorldNames && !g_worldHudRealism
		&& g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn();
}

bool TeamWorldNamesWanted() {
	return g_optTeamWorldNames && !g_optHideAllWorldHud && !g_worldHudRealism
		&& g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn();
}

bool HudAnyCustomPaintWanted() {
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return false;
	if (g_menuVisible && !g_menuParked) {
		if (HudLayoutSubPage()) return true;
		switch (g_menuPage) {
		case 5: case 12: case 13: case 14: case 15: case 17:
		case 21: case 22: case 23: case 24: case 27: case 28: case 29: case 30: case 32: case 33: case 35: case 36: case 39: case 40: case 41: case kMenuPageBwSelfHud: case 43: case kMenuPageMemoryHud: case kMenuPageSiPresenceHud: case kMenuPageWitchStartleHud: case kMenuPageThrowNoticeHud: case kMenuPageVoiceHud: case kMenuPageUpgradeAmmoHud: case kMenuPageKillFeed: case kMenuPageMateLast: case kMenuPageMateLow: case kMenuPageMateSave: case kMenuPageForceCvar: case kMenuPageColorCorrection: case kMenuPageBotNames: case kMenuPageBotNameEdit: case kMenuPageTankRockNotice: case kMenuPageSilentSi: case kMenuPageTabBoard: case kMenuPageChapStats:
		case kMenuPageTabBoardStyle: case kMenuPageChapStatsStyle: case kMenuPageChapStatsScoreHud:
		case kMenuPageOverlayAmmo: case kMenuPageOverlayReload: case kMenuPageOverlayFireGate:
	case kMenuPageOverlayHud:
		case kMenuPageChapStatsSize: case kMenuPageChapStatsDisplay:
		case kMenuPageRouteProgressHud:
		case kMenuPageDamageSourceHud:
		case kMenuPageFriendlyFireHud:
		case kMenuPageSiAggroHud:
		case kMenuPageWitchRageHud:
		case kMenuPageBossDmgBoardHud:
		case kMenuPageIgniteHud:
		case kMenuPageWitchHpHud:
		case kMenuPageLaserRoundNotice:
		case kMenuPageWorldTankPredict:
			return true;
		}
	}
	if (LastMusicNoticeWanted()) return true;
	if (CacheOffloadHudWanted()) return true;
	if (skeeto_nav::PresentationActive() || g_optSupplyRadar || g_optElim || g_optClock || g_optSpeed || g_optTimer || g_optMapHud || g_optNetGraphHud || g_optMemoryHud
		|| g_optSiPresenceTotal || g_optSiPresenceSmoker) return true;
	if (g_overlayHudSettings.AnyEnabled()) return true;
	if (NativeWorldNamesWanted() || TeamWorldNamesWanted() || g_optTeamHud || (!g_worldHudRealism && g_optTeamWorldHud)
		|| g_optWorldFriendlyFire || g_optWorldFriendlyFireDmgNum || g_capHudSettings.enabled || g_optReviveHud || g_optInteractHud
		|| g_optTankTargetHud || g_optDamageSourceHud || g_optFriendlyFireHud || g_optAdrenHud || g_optShoveHud
		|| g_optSiAggroHud || g_optWitchRageHud || g_optWitchHpHud || g_optBossDmgBoardHud || g_optIgniteHud
		|| (g_optFireGateHud && (g_fireGateHudReload || g_fireGateHudFire)) || g_optHazMolotov || g_optHazBileJar || g_optHazSpitter) return true;
	if (g_optAmmoHud || g_optAmmoHudSecClip || g_optItemHud) return true;
	if (g_ammoGfxStyle != 0) return true;
	if (g_optUpgradeAmmoHud) return true;
	if (g_optBwSelfHud) return true;
	if (g_optCustomDirectorHud || g_optDirectorPhaseHud) return true;
	if (g_optRouteProgressHud && (g_routeProgressMode == 1
		? skeeto_nav::ProgressPercent() >= 0 : skeeto_nav::ProgressNotice() != 0)) return true;
	if (LaserRoundNoticePending()) return true;
	if (g_optSupplyScanHud && g_supplyScanHudLive) return true;
	if (g_optClientLowAmmoSound || g_optClientEmptyMagSound) return true;
	if (g_optClientSilentSi) return true;
	if ((g_optClientSilentSi && (g_optClientSiSpawnHud || g_optClientSiProximityHud))
		|| HudMenuPage(kMenuPageSiWarningHud)) return true;
	if (g_optClientShellImpact || (g_optClientClankReload && ClientUxDelayedSfxPending())) return true;
	if (g_optClientLowHealthCue || ClientUxScreenFadePending()) return true;
	if (ScriptExtrasActive()) return true;
	if (g_optClientThrowLand) return true;
	if (g_optClientAcidOutline) return true;
	if (g_optClientTongueCutHud) return true;
	if (g_optClientNoCorpseSi || g_optClientNoCorpseCi) return true;
	if (g_optClientDmgNum || g_optClientInfectedHp || g_optStaggerHud) return true;
	if (g_optWorldTankPredict
		&& (g_optWorldTankPredictTimer || g_optWorldTankPredictFacing
			|| g_optWorldTankPredictRange || g_optWorldTankPredictTarget)
		&& !g_optHideAllWorldHud && !g_optPauseSampling) return true;
	if (SurvivorGlowWanted()) return true;
	if (g_optThrowNoticeHud) return true;
	if (g_optVoiceHud) return true;
	if (g_optKillFeed) return true;
	if (TabBoardShowing()) return true;
	if (g_chapStatsSettings.enabled || ChapStatsLiveWanted()) return true; // avatar prefetch + held/preview panel
	if (g_optMateLastLife || g_optMateSave || g_optMateLowHp) return true;
	const DWORD now = GetTickCount();
	if (g_optKillStreakHud && g_killStreakShowUntil > now) return true;
	if ((g_optWorldWitchKill && g_worldWitchNotice.until > now)
		|| (g_optWorldTankKill && g_worldTankNotice.until > now)
		|| (g_optWorldRescue && g_worldRescueNotice.until > now)
		|| (g_optWorldMeleeSkeet && g_worldMeleeSkeetNotice.until > now)
		|| (g_optWorldLevel && g_worldLevelNotice.until > now)
		|| (g_optWorldSkeet && g_worldSkeetNotice.until > now)
		|| (g_optWorldTongueCut && g_worldTongueCutNotice.until > now)
		|| ((g_optWorldMeleeCrown || g_optWorldCrown) && g_worldCrownNotice.until > now)
		|| (g_optWorldTankSlayer && g_worldTankSlayerNotice.until > now)
		|| g_optWorldActionProgress || (g_optWorldBileMark && g_worldBileAnyActive)
		|| g_optWorldBlackWhite
		|| (g_optWorldWitchStartle && g_worldWitchStartleAny)) return true;
	if (g_optFinaleRescueHud && g_finaleRescueActive) return true;
	if (TankNoticeFlashActive(now)) return true;
	if (ThrowNoticeHudFlashActive(now)) return true;
	if (g_optWitchStartleHud && g_witchStartleUntil && now < g_witchStartleUntil) return true;
	if (g_optDirectorPhaseHud && DirectorPhaseHudFlashActive()) return true;
	if (g_optTankRockNotice) {
		for (int i = 0; i < kTankRockNoticeMax; ++i) {
			if (g_tankRockNotice[i].until && now < g_tankRockNotice[i].until)
				return true;
		}
	}
	return false;
}


int g_offEffects = -1;               // CBaseEntity::m_fEffects
int g_offOwnerEntity = -1;           // CBaseEntity::m_hOwnerEntity
int g_offWeaponOwner = -1;           // CBaseCombatWeapon::m_hOwner
int g_offWeaponID = -1;              // CWeaponSpawn::m_weaponID
int g_offModelIndex = -1;            // CBaseEntity::m_nModelIndex
int g_offViewModel = -1;             // CBasePlayer::m_hViewModel[0]
int g_offModelScale = -1;            // CBaseAnimating::m_flModelScale (resolved, not hard-coded)
int g_offRenderMode = -1;            // m_nRenderMode
int g_offClrRender = -1;             // m_clrRender (color32)
// kEfNoDraw / kRenderNone — see skeeto_render_effects.h
unsigned long g_hudFont = 0;
int g_hudFontTall = 0;
int g_hudFontLang = -1;
unsigned long g_hudLayoutFont = 0;
int g_hudLayoutFontPx = 0;
static int g_hudLayoutFontTall = 0;
// clock fonts → skeeto_clock_hud.cpp
// speed/timer fonts → skeeto_elim_hud.cpp
unsigned long g_hudLayoutSubFont = 0;
int g_hudLayoutSubFontPx = 0;
unsigned long g_mapLayoutFontId = 0;
int g_mapLayoutFontPx = 0;
unsigned long g_mapLayoutFontSmId = 0;
int g_mapLayoutFontSmPx = 0;
static unsigned long g_adrenLayoutFontId = 0;
static int g_adrenLayoutFontPx = 0;
static unsigned long g_adrenLayoutFontSmId = 0;
static int g_adrenLayoutFontSmPx = 0;
char g_mapHudLayoutStem[80]{};
wchar_t g_mapHudLayoutLine1[80]{};
wchar_t g_mapHudLayoutLine2[80]{};
int g_mapHudLayoutW1 = 0, g_mapHudLayoutW2 = 0;
int g_mapHudLayoutH1 = 0, g_mapHudLayoutH2 = 0;
int g_mapHudLayoutInner = 0, g_mapHudLayoutPanelW = 0, g_mapHudLayoutPanelH = 0;
int g_mapHudLayoutChapPct = 0, g_mapHudLayoutGaugeSegs = 8;
int g_mapHudLayoutScale = -1;
int g_mapHudLayoutFontBase = -1;
unsigned long g_hudSubFont = 0;
int g_hudSubFontTall = 0;
unsigned long g_menuFont = 0;
int g_menuFontTall = 0;
int g_menuFontFlags = -1;
static const COLORREF kUiBgRgb[kUiBgCount] = {
	RGB(32, 32, 36), RGB(0, 0, 0), RGB(18, 38, 88),
	RGB(14, 56, 28), RGB(80, 20, 28), RGB(86, 86, 94)
};
static const COLORREF kUiTextRgb[kUiTextCount] = {
	RGB(220, 220, 220), RGB(255, 255, 255), RGB(255, 236, 210),
	RGB(180, 230, 255), RGB(255, 230, 140)
};
static const COLORREF kUiTitleRgb[kUiTitleCount] = {
	RGB(255, 220, 100), RGB(255, 255, 255), RGB(255, 160, 60),
	RGB(80, 220, 255), RGB(220, 220, 220)
};

static COLORREF ScaleRgb(COLORREF c, int pct) {
	if (pct < 0) pct = 0;
	if (pct > 100) pct = 100;
	return RGB(GetRValue(c) * pct / 100, GetGValue(c) * pct / 100, GetBValue(c) * pct / 100);
}
static COLORREF UiBgRgb() {
	int i = (g_uiBg >= 0 && g_uiBg < kUiBgCount) ? g_uiBg : 0;
	return kUiBgRgb[i];
}
static int UiBgA() {
	int a = g_uiBgAlpha * 255 / 100;
	if (a < 40) a = 40;
	if (a > 255) a = 255;
	return a;
}
static COLORREF UiTextRgb() {
	int i = (g_uiText >= 0 && g_uiText < kUiTextCount) ? g_uiText : 0;
	return kUiTextRgb[i];
}
static COLORREF UiTitleRgb() {
	if (g_uiTitle == 4) return UiTextRgb();
	int i = (g_uiTitle >= 0 && g_uiTitle < kUiTitleCount) ? g_uiTitle : 0;
	return kUiTitleRgb[i];
}
static COLORREF UiHintRgb() { return ScaleRgb(UiTextRgb(), 62); }
static COLORREF UiMutedRgb() { return ScaleRgb(UiTextRgb(), 52); }
static COLORREF UiSectionRgb() { return ScaleRgb(UiTitleRgb(), 82); }
static COLORREF UiAccentRgb() { return UiTitleRgb(); }

void MenuShellInvalidateFont() {
	g_menuFont = 0;
	g_menuFontTall = 0;
	g_menuFontFlags = -1;
}


// ClampElimHud / ClampSpeedHud / ClampTimerHud → skeeto_elim_hud_settings.cpp

// void ClampClockHud → skeeto_clock_hud.cpp

int HudClampScale(int s);
void HudClampFont(int* font);
static void ClampSiWarningHud();
// ClampNetGraphHud → skeeto_netgraph_hud.cpp

// NetGraphHudInvalidateFont → skeeto_netgraph_hud.cpp

// void ClockInvalidateFont → skeeto_clock_hud.cpp

static void SpeedResetPos() {
	g_speedAlign = 5;
	g_speedOffX = 0;
	g_speedOffY = 48;
	g_speedAbs = false;
}
static void TimerResetPos() {
	g_timerAlign = 4;
	g_timerOffX = 0;
	g_timerOffY = 10;
	g_timerAbs = false;
}
void AdrenHudResetPos() {
	g_adrenHudAlign = 5;
	g_adrenHudOffX = 0;
	g_adrenHudOffY = 140;
	g_adrenHudAbs = false;
}
void ShoveHudResetPos() {
	g_shoveHudAlign = 5;
	g_shoveHudOffX = 0;
	g_shoveHudOffY = 220;
	g_shoveHudAbs = false;
}
void FireGateHudResetPos() {
	g_fireGateHudOffX = 0;
	g_fireGateHudOffY = 0;
	g_fireGateHudAbs = true; // always absolute from center after first place
}

void HazHudResetPos() {
	g_hazHudAlign = 3;
	g_hazHudOffX = 0;
	g_hazHudOffY = 300;
	g_hazHudAbs = false;
}
void FinaleHudResetPos() {
	g_finaleHudAlign = 4;
	g_finaleHudOffX = 0;
	g_finaleHudOffY = 34;
	g_finaleHudAbs = false;
}

void TankRockNoticeHudResetPos() {
	g_tankRockNoticeHudAlign = 4;
	g_tankRockNoticeHudOffX = 0;
	g_tankRockNoticeHudOffY = 56;
	g_tankRockNoticeHudAbs = false;
}
void DirectorPhaseHudResetPos() {
	g_dirPhaseHudAlign = 4;
	g_dirPhaseHudOffX = 0;
	g_dirPhaseHudOffY = 122;
	g_dirPhaseHudAbs = false;
}
static void HazHudClearZones() {
	for (int i = 0; i < kHazZoneMax; ++i)
		g_hazZones[i] = {};
}
// KillStreakHudResetPos → skeeto_killstreak_hud.cpp
// KillStreakHudClear → skeeto_killstreak_hud.cpp

void HazHudClearKind(int kind) {
	for (int i = 0; i < kHazZoneMax; ++i) {
		if (g_hazZones[i].type == kind)
			g_hazZones[i] = {};
	}
}








void DirHudResetPos() {
	g_dirHudAbs = false;
	g_dirHudX = 0;
	g_dirHudY = 14;
}


void ClampAmmoHud() {
	ClampHudAbsCoord(g_ammoHudAbs, &g_ammoHudOffX, &g_ammoHudOffY, 0, 7680);
	if (g_ammoHudFont < kElimFontMin) g_ammoHudFont = kElimFontMin;
	if (g_ammoHudFont > kElimFontMax) g_ammoHudFont = kElimFontMax;
}

void ClampBwSelfHud() {
	if (g_bwSelfHudAlign < 0) g_bwSelfHudAlign = 0;
	if (g_bwSelfHudAlign > 5) g_bwSelfHudAlign = 5;
	ClampHudAbsCoord(g_bwSelfHudAbs, &g_bwSelfHudOffX, &g_bwSelfHudOffY, -400, 600);
	g_bwSelfHudScale = HudClampScale(g_bwSelfHudScale);
}



void HudNudgeAbs(bool* abs, int* ox, int* oy, int align, int dx, int dy) {
	if (!dx && !dy) return;
	if (abs && ox && oy && !*abs) {
		int sw = 0, sh = 0;
		if (SurfGetScreenSize(&sw, &sh)) {
			int x = 0, y = 0;
			HudPlacePanel(sw, sh, 240, 72, align, *ox, *oy, &x, &y);
			*ox = x;
			*oy = y;
			*abs = true;
		}
	}
	if (ox) *ox += dx;
	if (oy) *oy += dy;
	if (ox && *ox < 0) *ox = 0;
	if (oy && *oy < 0) *oy = 0;
	if (ox && *ox > 7680) *ox = 7680;
	if (oy && *oy > 4320) *oy = 4320;
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400;
}

static const wchar_t* HudAlignName6(int a) {
	static constexpr UiTextList<6> k = {{
		{UiId::Text_4a90093f, L"左上"},
		{UiId::Text_0ab9940d, L"右上"},
		{UiId::Text_538b387e, L"左下"},
		{UiId::Text_13a2a54c, L"右下"},
		{UiId::Text_c345c03e, L"上中"},
		{UiId::Text_fe25e98e, L"下中"}
	}};
	if (a < 0 || a > 5) return k[0];
	return k[a];
}

void ClampHud6(int* align, int* ox, int* oy, int* font, bool abs) {
	if (*align < 0) *align = 0;
	if (*align > 5) *align = 5;
	const bool mid = (*align == 4 || *align == 5);
	ClampHudAbsCoord(abs, ox, oy, mid ? -400 : 0, mid ? 400 : 600);
	if (*font < kElimFontMin) *font = kElimFontMin;
	if (*font > kElimFontMax) *font = kElimFontMax;
}

void ClampMapHud() { ClampHud6(&g_mapHudAlign, &g_mapHudOffX, &g_mapHudOffY, &g_mapHudFont, g_mapHudAbs); }
void ClampReviveHud() { ClampHud6(&g_revHudAlign, &g_revHudOffX, &g_revHudOffY, &g_revHudFont, g_revHudAbs); }
void ClampInteractHud() {
	ClampHud6(&g_optInteractHudAlign, &g_interactHudOffX, &g_interactHudOffY, &g_interactHudFont,
		g_optInteractHudAbs);
	g_interactHudScale = HudClampScale(g_interactHudScale);
}
void ClampAdrenHud() { ClampHud6(&g_adrenHudAlign, &g_adrenHudOffX, &g_adrenHudOffY, &g_adrenHudFont, g_adrenHudAbs); }
void ClampShoveHud() { ClampHud6(&g_shoveHudAlign, &g_shoveHudOffX, &g_shoveHudOffY, &g_shoveHudFont, g_shoveHudAbs); }
void ClampFireGateHud() {
	ClampHudAbsCoord(g_fireGateHudAbs, &g_fireGateHudOffX, &g_fireGateHudOffY, -2000, 2000);
	if (g_fireGateHudSize < 36) g_fireGateHudSize = 36;
	if (g_fireGateHudSize > 180) g_fireGateHudSize = 180;
	if (g_fireGateHudSide < 0) g_fireGateHudSide = 0;
	if (g_fireGateHudSide > 3) g_fireGateHudSide = 3;
}



int HudFontPx(int base) {
	const int autoPct = g_hudResolutionScalePct;
	int n = (base * autoPct + 50) / 100;
	return n < 1 ? 1 : n;
}

void HudClampFont(int* font) {
	if (!font) return;
	if (*font < kHudFontMin) *font = kHudFontMin;
	if (*font > kHudFontMax) *font = kHudFontMax;
}

// int ClockDateLayoutTall → skeeto_clock_hud.cpp

static bool MenuFontKeyHeld() {
	return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
}

static bool MenuShiftHeld() {
	return MenuFontKeyHeld();
}
static bool MenuCtrlHeld() {
	return (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
}
void ClampHazHud() { ClampHud6(&g_hazHudAlign, &g_hazHudOffX, &g_hazHudOffY, &g_hazHudFont, g_hazHudAbs); }
void ClampFinaleHud() { ClampHud6(&g_finaleHudAlign, &g_finaleHudOffX, &g_finaleHudOffY, &g_finaleHudFont, g_finaleHudAbs); }
void ClampTankRockNoticeHud() {
	ClampHud6(&g_tankRockNoticeHudAlign, &g_tankRockNoticeHudOffX, &g_tankRockNoticeHudOffY,
		&g_tankRockNoticeHudFont, g_tankRockNoticeHudAbs);
	g_tankRockNoticeHudScale = HudClampScale(g_tankRockNoticeHudScale);
	if (g_tankRockNoticeMs < 400) g_tankRockNoticeMs = 400;
	if (g_tankRockNoticeMs > 10000) g_tankRockNoticeMs = 10000;
}
void TankRockNoticeHudInvalidateFont() {
	g_tankRockNoticeFontId = 0;
	g_tankRockNoticeFontTall = 0;
}
void ClampWitchStartleHud() {
	ClampHud6(&g_witchStartleHudAlign, &g_witchStartleHudOffX, &g_witchStartleHudOffY,
		&g_witchStartleHudFont, g_witchStartleHudAbs);
	g_witchStartleHudScale = HudClampScale(g_witchStartleHudScale);
}
void SupplyScanHudResetPos() {
	g_supplyScanHudAbs = false;
	g_supplyScanHudAlign = 1;
	g_supplyScanHudOffX = 28;
	g_supplyScanHudOffY = 88;
}
void ClampSupplyScanHud() {
	ClampHud6(&g_supplyScanHudAlign, &g_supplyScanHudOffX, &g_supplyScanHudOffY,
		&g_supplyScanHudFont, g_supplyScanHudAbs);
	g_supplyScanHudScale = HudClampScale(g_supplyScanHudScale);
}
static void SupplyScanHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_supplyScanHudAbs, &g_supplyScanHudOffX, &g_supplyScanHudOffY,
		g_supplyScanHudAlign, dx, dy);
}
// ClampDirectorPhaseHud → skeeto_director_phase_hud.cpp

void FinaleHudInvalidateFont() {
	g_finaleHudFontId = 0;
	g_finaleHudFontTall = 0;
	g_finaleHudFontSmId = 0;
	g_finaleHudFontSmTall = 0;
}

static void HudPlacePanel(int sw, int sh, int pw, int ph, int align, int ox, int oy, int* x, int* y) {
	int px = ox, py = oy;
	if (align == 4 || align == 5)
		px = (sw - pw) / 2 + ox;
	else if (align == 1 || align == 3)
		px = sw - pw - ox;
	if (align == 2 || align == 3 || align == 5)
		py = sh - ph - oy;
	if (px < 0) px = 0;
	if (py < 0) py = 0;
	if (px + pw > sw) px = sw - pw;
	if (py + ph > sh) py = sh - ph;
	*x = px;
	*y = py;
}

static void HudNudge6(int align, int* ox, int* oy, int dx, int dy) {
	if (!dx && !dy) return;
	if (align == 1 || align == 3) dx = -dx;
	if (align == 2 || align == 3 || align == 5) dy = -dy;
	const bool mid = (align == 4 || align == 5);
	const int oxLo = mid ? -400 : 0;
	const int oxHi = mid ? 400 : 600;
	int nx = *ox + dx;
	int ny = *oy + dy;
	if (nx < oxLo) nx = oxLo;
	if (nx > oxHi) nx = oxHi;
	if (ny < 0) ny = 0;
	if (ny > 600) ny = 600;
	*ox = nx;
	*oy = ny;
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400;
}

static void ElimInvalidateFont() {
	g_hudFont = 0;
	g_hudFontTall = 0;
	g_hudFontLang = -1;
	ClientDmgNumInvalidateFonts();
}

void ElimTankDedupClear() {
	memset(g_elimTankDedup, 0, sizeof(g_elimTankDedup));
	memset(g_elimTankUnmatchedAt, 0, sizeof(g_elimTankUnmatchedAt));
}

void ElimHudMarkFontDirty() {
	ElimInvalidateFont();
}

static void ElimRememberMap(const char* mapName) {
	if (!mapName || !mapName[0]) {
		g_elimLastMap[0] = 0;
		return;
	}
	strncpy(g_elimLastMap, mapName, sizeof(g_elimLastMap) - 1);
	g_elimLastMap[sizeof(g_elimLastMap) - 1] = 0;
}

// Chapter load / same-map wipe reload. Mode 1 never clears here.
// Mode 0 skips a same-map LevelInit so campaign wipes do not look like a new chapter.
static void ElimOnChapterLoad(const char* mapName) {
	if (g_elimMode == 1 || g_elimMode == 3) {
		ElimRememberMap(mapName);
		return;
	}
	if (g_elimMode == 2) {
		ElimResetCounts();
		ElimRememberMap(mapName);
		return;
	}
	const bool sameMap = mapName && mapName[0] && g_elimLastMap[0]
		&& _stricmp(g_elimLastMap, mapName) == 0;
	if (!sameMap)
		ElimResetCounts();
	ElimRememberMap(mapName);
}

static void ElimOnMissionLost() {
	if (g_elimMode == 2)
		ElimResetCounts();
}

static void MenuStyleReset() {
	g_uiSizePct = 100;
	g_uiAlignX = 0;
	g_uiAlignY = 1;
	g_uiBgAlpha = 90;
	g_uiBg = 0;
	g_uiText = 0;
	g_uiTitle = 0;
	g_uiFont = 20;
	g_uiOutline = 1;
	MenuShellInvalidateFont();
}
char g_gameL4d2Dir[MAX_PATH]{}; // .../Left 4 Dead 2/left4dead2
// First-run: issue bind [ "skeeto_menu" once (existing ini never overwritten).
bool g_needDefaultMenuBind = false;
// g_menuDefaultBindDone -> skeeto_menu_shell_settings.*

void Log(const char* fmt, ...) {
	if (!DebugLogWanted() || !g_log) return;
	va_list ap; va_start(ap, fmt);
	vfprintf(g_log, fmt, ap);
	fputc('\n', g_log);
	// Always flush early boot lines so crashes leave a trail; later throttle.
	static int s_logLines = 0;
	++s_logLines;
	if (s_logLines <= 64 || (s_logLines & 15) == 0)
		fflush(g_log);
	va_end(ap);
}

static void BackgroundLogBridge(const char* text) {
	if (text && text[0]) Log("%s", text);
}

void ClampCacheOffloadHud() {
	if (g_cacheHudAlign < 0) g_cacheHudAlign = 0;
	if (g_cacheHudAlign > 3) g_cacheHudAlign = 3;
	ClampHudAbsCoord(g_cacheHudAbs, &g_cacheHudOffX, &g_cacheHudOffY, 0, 600);
	HudClampFont(&g_cacheHudFont);
	g_cacheHudScale = HudClampScale(g_cacheHudScale);
}

static void CacheOffloadHudInvalidateFont() {
	g_cacheHudFontId = 0;
	g_cacheHudFontTall = 0;
	g_cacheHudDirty = true;
}


void ClampKillFeed() {
	if (g_killFeedAlign < 0) g_killFeedAlign = 0;
	if (g_killFeedAlign > 5) g_killFeedAlign = 5;
	ClampHudAbsCoord(g_killFeedAbs, &g_killFeedOffX, &g_killFeedOffY, -400, 600);
	g_killFeedScale = HudClampScale(g_killFeedScale);
	g_killFeedSiLang = UiNormalizeHudLanguage(g_killFeedSiLang);
	g_killFeedSide = g_killFeedSide ? 1 : 0;
	if (g_optKillFeedStyle < 0) g_optKillFeedStyle = 0;
	if (g_optKillFeedStyle > 1) g_optKillFeedStyle = 1;
	if (g_killFeedIconStyle < 0) g_killFeedIconStyle = 0;
	if (g_killFeedIconStyle > 2) g_killFeedIconStyle = 2;
}


static bool BackgroundCoreWanted() {
	return g_optBackgroundEngine;
}

static bool BackgroundEnsureInitialized() {
	if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) return true;
	if (!BackgroundCoreWanted() || g_backgroundShutdownPending.load(std::memory_order_acquire))
		return false;
	SkeetoBackgroundInitialize(g_gameL4d2Dir, &BackgroundLogBridge);
	g_backgroundCoreInitialized.store(true, std::memory_order_release);
	return true;
}

static void BackgroundUseAssets() {
	if (!BackgroundEnsureInitialized()) return;
	if (!SkeetoBackgroundEnabled()) {
		SkeetoBackgroundSetRandomStart(g_optBackgroundRandomStart);
		SkeetoBackgroundSetMp4Advance(g_optBackgroundMp4Advance);
		SkeetoBackgroundSelect(g_backgroundId);
		SkeetoBackgroundSetFit(g_backgroundFit);
		SkeetoBackgroundSetVolume(g_backgroundVolume);
		SkeetoBackgroundSetEnabled(true);
	} else {
		SkeetoBackgroundSetMp4Advance(g_optBackgroundMp4Advance);
	}
}

void BackgroundApplyConfig() {
	BackgroundSyncVolumeFromConVar();
	if (!BackgroundCoreWanted()) {
		if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) {
			SkeetoBackgroundSetMenuActive(false);
			SkeetoBackgroundSetEnabled(false);
			SkeetoBackgroundSignalStop();
			g_backgroundShutdownPending.store(true, std::memory_order_release);
		}
		g_backgroundScanAttempted = false;
		BackgroundRestoreOriginal();
		return;
	}
	if (!BackgroundEnsureInitialized()) return;
	BackgroundUseAssets();
}

static void BackgroundSyncVolumeFromConVar() {
	if (!g_backgroundVolumeVar) return;
	int volume = ConVarReadIntBounded(g_backgroundVolumeVar, 0, 100);
	if (volume < 0 || volume > 100 || volume == g_backgroundVolume) return;
	g_backgroundVolume = volume;
	SkeetoBackgroundSetVolume(volume);
	// Persist the native ConVar change into the existing Skeeto settings too,
	// but coalesce disk I/O through the established deferred-save path.
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 800;
}

// Decoder teardown may wait for Media Foundation. Keep that wait off EngineVGui::Paint.
// Re-enable during the short handoff window is honored after the old worker has exited.
static void BackgroundLifecyclePump() {
	SkeetoSafeMusicLifecyclePump();
	SkeetoLastMusicLifecyclePump();
	if (!g_backgroundShutdownPending.exchange(false, std::memory_order_acq_rel)) return;
	if (g_backgroundCoreInitialized.exchange(false, std::memory_order_acq_rel)) {
		SkeetoBackgroundShutdown();
	}
	g_backgroundScanAttempted = false;
	if (!BackgroundCoreWanted()) return;
	BackgroundApplyConfig();
	if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) {
		if (g_optBackgroundEngine) SkeetoBackgroundPreloadLoose();
	}
}

void LogClose() {
	if (!g_log) return;
	fflush(g_log);
	fclose(g_log);
	g_log = nullptr;
}

void LogOpenIfEnabled() {
	if (!DebugLogWanted()) {
		LogClose();
		return;
	}
	if (g_log) return;
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	char logp[MAX_PATH]{};
	snprintf(logp, sizeof(logp), "%s\\skeeto.log", dir[0] ? dir : ".");
	g_log = fopen(logp, "a");
}

static void SettingsFilePath(char* out, size_t n) {
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	snprintf(out, n, "%s\\skeeto_setting.ini", dir[0] ? dir : ".");
}

static bool BotNameCopySanitized(const wchar_t* src, wchar_t* out, int outN, bool allowEmpty) {
	if (!src || !out || outN <= 1) return false;
	out[0] = 0;
	size_t n = wcslen(src);
	while (n > 0 && (src[n - 1] == L' ' || src[n - 1] == 0x3000)) --n;
	size_t first = 0;
	while (first < n && (src[first] == L' ' || src[first] == 0x3000)) ++first;
	n -= first;
	if (!n) return allowEmpty;
	if (n > kBotNameMaxUnits || n >= (size_t)outN) return false;
	for (size_t i = 0; i < n; ++i) {
		const wchar_t ch = src[first + i];
		if (ch < 0x20 || ch == 0x7F) return false;
	}
	// Never accept a truncated or unpaired UTF-16 surrogate.
	for (size_t i = 0; i < n; ++i) {
		const wchar_t ch = src[first + i];
		if (ch >= 0xD800 && ch <= 0xDBFF) {
			if (i + 1 >= n || src[first + i + 1] < 0xDC00 || src[first + i + 1] > 0xDFFF)
				return false;
			++i;
		} else if (ch >= 0xDC00 && ch <= 0xDFFF) return false;
	}
	wmemcpy(out, src + first, n);
	out[n] = 0;
	return true;
}

static bool BotNameRefreshUtf8(int role) {
	if (role < 0 || role >= kBotNameCount) return false;
	g_clientBotNamesUtf8[role][0] = 0;
	if (!g_clientBotNames[role][0]) return true;
	// 23 UTF-16 units require at most 92 UTF-8 bytes plus NUL. Conversion is
	// completed before publishing the value to any HUD/localization read path.
	return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
		g_clientBotNames[role], -1, g_clientBotNamesUtf8[role],
		(int)sizeof(g_clientBotNamesUtf8[role]), nullptr, nullptr) > 0;
}

static bool BotNameAssignWideValue(int role, const wchar_t* value) {
	if (role < 0 || role >= kBotNameCount || !value) return false;
	wchar_t clean[kBotNameMaxUnits + 1]{};
	if (!BotNameCopySanitized(value, clean, kBotNameMaxUnits + 1, false)) return false;
	char utf8[96]{};
	if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, clean, -1,
		utf8, (int)sizeof(utf8), nullptr, nullptr) <= 0) return false;
	wcscpy_s(g_clientBotNames[role], kBotNameMaxUnits + 1, clean);
	strcpy_s(g_clientBotNamesUtf8[role], sizeof(g_clientBotNamesUtf8[role]), utf8);
	return true;
}

static bool BotNameAssignUtf8Value(int role, const char* value) {
	if (role < 0 || role >= kBotNameCount || !value || !value[0]) return false;
	wchar_t wide[64]{};
	if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, -1,
		wide, (int)(sizeof(wide) / sizeof(wide[0]))) <= 0) return false;
	return BotNameAssignWideValue(role, wide);
}

void BotNameResetValue(int role) {
	if (role < 0 || role >= kBotNameCount) return;
	g_clientBotNames[role][0] = 0;
	g_clientBotNamesUtf8[role][0] = 0;
}

void BotNameLoadUtf8Value(int role, const char* value) {
	if (role < 0 || role >= kBotNameCount || !value) return;
	char utf8[128]{};
	size_t n = strcspn(value, "\r\n");
	if (n >= sizeof(utf8)) return;
	memcpy(utf8, value, n);
	utf8[n] = 0;
	if (!utf8[0]) {
		BotNameResetValue(role);
		return;
	}
	BotNameAssignUtf8Value(role, utf8);
}

void BotNameToUtf8(int role, char* out, int outN) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	if (role < 0 || role >= kBotNameCount || !g_clientBotNames[role][0]) return;
	if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, g_clientBotNames[role], -1,
		out, outN, nullptr, nullptr) <= 0)
		out[0] = 0;
}

static void ResolveGameDir() {
	g_gameL4d2Dir[0] = 0;
	char mod[MAX_PATH]{};
	SkeetoGameRoot(mod, sizeof(mod));
	if (!mod[0]) return;
	snprintf(g_gameL4d2Dir, sizeof(g_gameL4d2Dir), "%s\\left4dead2", mod);
}

// =============================================================================
// Settings IO — SaveSettings / LoadSettings / PumpDeferredSettings.
// Forbidden inside IN_KeyEvent / EnginePaint detours. Debounced save only.
// GetTickCount compare: (LONG)(now - deadline) (wrap-safe).
// =============================================================================
void SaveSettings() {
	CrashMark(kBcSettings);
	ClientVisualSettingsClampDmgCrit();
	ClampCacheOffloadHud();
	char path[MAX_PATH]{};
	SettingsFilePath(path, sizeof(path));
	SettingsFileSave save(path);
	FILE* f = save.Stream();
	if (!f) return;
	TexXhairRememberCurrent();
	const char* ci = DlcGetSelected("ci");
	const char* si = DlcGetSelected("si");
	const char* ff = DlcGetSelected("ff");
	const char* fx = DlcGetSelected("fx");
	// ui_lang / sound / debug_log / sfx_volume / icon / menu_* / kb_* / plugin_platform via SkeetoSettingsSaveAll (menu_shell)
	// hit_mode / ci_* / si_* / ff_* / fx_* / kill_fx / feedback_* / skeeto_particle_* via SkeetoSettingsSaveAll (hit_feedback)
	// workshop_* via SkeetoSettingsSaveAll (workshop)
	// local_* / necola_autoload via SkeetoSettingsSaveAll (listen_local)
	// client_infected_hp / client_dmg_* / client_force_* / client_spotlight_* / client_disable_* /
	// client_fullbright / client_no_* / client_bot_names via SkeetoSettingsSaveAll (client_visual)
	// finale_rescue_hud / tank_rock_* / throw_notice_hud_* / custom_director_hud via SkeetoSettingsSaveAll (notice_hud)
	// hud_hide_* / xhair_* via SkeetoSettingsSaveAll
	// feedback_* -> hit_feedback
	// client_flashlight_brightness_q / client_ux cluster via SkeetoSettingsSaveAll (client_ux)
	// local_debug_* via SkeetoSettingsSaveAll (listen_local)
	// client_silent_si* / wmodel_scale* / boss_hit_active_only via SkeetoSettingsSaveAll (client_ux)
	// client_idle_* via SkeetoSettingsSaveAll (idle_flashlight)
	// route_progress_* via SkeetoSettingsSaveAll (route_progress_hud)
	// laser_round_* via SkeetoSettingsSaveAll (laser_round)
	// hold_semiauto_* / shotgun_autoreload_* via SkeetoSettingsSaveAll (hold_to_fire)
	// client_freecam* / script_fpb* via SkeetoSettingsSaveAll (freecam_fpb)
	// client_corpse_dissolve* / no_corpse via SkeetoSettingsSaveAll (no_corpse)
	// client_acid_outline* via SkeetoSettingsSaveAll (acid_outline)
	// campaign_*_outline* / interact_scan_* / supply_scan_* / client_alarm_car_glow_* / laser_sight_outline via SkeetoSettingsSaveAll (scan_outline)
	// client_perf_* / crashguard_* / cache_offload_* / client_auto_clear_datacache via SkeetoSettingsSaveAll (perf_guard)
	// script_parry_* / ladder / jockey / gun_reverb via SkeetoSettingsSaveAll (script_extras)
	// script_incap_roll / script_scorch via SkeetoSettingsSaveAll (no_corpse)
	// gun_feel* via SkeetoSettingsSaveAll (screenfade); blood_splat via hit_feedback
	// client_hide_back_* via SkeetoSettingsSaveAll (client_ux)
	// client_throw_land* via SkeetoSettingsSaveAll (throw_land)
	// viewmodel_* via SkeetoSettingsSaveAll (viewmodel)
	// fast_load_* via SkeetoSettingsSaveAll (fast_load)
	// client_si_spawn_hud / si_warning_hud_* via SkeetoSettingsSaveAll (notice_hud)
	// client_tongue_cut_* / tab_board_* / chapter_stats_* via SkeetoSettingsSaveAll
	// kb_list_section -> menu_shell
	// client_dsp_* via SkeetoSettingsSaveAll (dsp_lock module)
	// staggerhud* via SkeetoSettingsSaveAll (stagger_hud)
	// world_tank_predict* via SkeetoSettingsSaveAll (tank_predict)
	// client_heal_fade / low_ammo / shell via SkeetoSettingsSaveAll (screenfade)
	// witch_startle_hud_* via SkeetoSettingsSaveAll (hud)
	// xhair_gun_debug_spread via SkeetoSettingsSaveAll (xhair)
	// memory_hud_* via SkeetoSettingsSaveAll (memory_si_settings)
	// si_presence_hud_* via SkeetoSettingsSaveAll (memory_si_settings)
	// voice_hud_* via SkeetoSettingsSaveAll (voice_hud)
	// Tank/horde and tanknoticehud layout keys via SkeetoSettingsSaveAll (tank_notice_hud)
	// upgradeammo_hud_* via SkeetoSettingsSaveAll (hud)
	// bwself_hud_* via SkeetoSettingsSaveAll (hud)
	// killfeed_* via SkeetoSettingsSaveAll (killfeed)
	// mate_alert_* via SkeetoSettingsSaveAll (mate_alert)
	// background_* via SkeetoSettingsSaveAll (background)
	// escmenu_* via SkeetoSettingsSaveAll (escmenu)
	// chat_ui_* / console_ui_* via SkeetoSettingsSaveAll (native_ui)
	// cfg_override_* via SkeetoSettingsSaveAll (cfg_override)
	// safe_music_* / last_music_* via SkeetoSettingsSaveAll
	// teamhud* / team_world_* / native_world_names / selfhud_* / dirhud_* / world_* notices via SkeetoSettingsSaveAll (team_world_hud)
	// ammohud* / ammo_gfx_* / maphud* via SkeetoSettingsSaveAll (ammo_map_hud)
	// caphud_* via SkeetoSettingsSaveAll (cap_hud)
	// revivehud* / interacthud* / adrenhud* / shovehud* / firegatehud* / haz_* / tank_target_hud* / damage_source_hud* / friendly_fire_hud* / si_aggro_hud* / witch_*_hud* / ignite_hud* / itemhud* / finalehud_* via SkeetoSettingsSaveAll (satellite_hud)
	// director_phase_hud_* via SkeetoSettingsSaveAll (director_phase_hud)
	// killstreakhud_* via SkeetoSettingsSaveAll (killstreak_hud)
	// netgraphhud_* via SkeetoSettingsSaveAll (netgraph_hud)
	// clock_* via SkeetoSettingsSaveAll (clock_hud)
	// survivor_glow_* / glow_* via SkeetoSettingsSaveAll (glow)
	// hud_resolution_scale / hud_hide_all_custom / hud_pause_sampling via SkeetoSettingsSaveAll (hud_gate)
	// xhair_hide_* via SkeetoSettingsSaveAll (xhair)
	// overlay_hud_* via SkeetoSettingsSaveAll (overlay_hud)
	// xhair_p* / xhair_tex_t* via SkeetoSettingsSaveAll (xhair)
	// skeeto_nav_* / supply_radar_* via SkeetoSettingsSaveAll (navigation)
	save.WritePreservedNotes();
	SkeetoSettingsSaveAll(f);
	if (!save.Commit()) return;
	Log("settings: saved ci=%s si=%s ff=%d/%s sound=%d sfxVol=%d icon=%d hitMode=%d siVis=%d siSnd=%d killFx=%d fx=%s xhair=%d ring=%d",
		(ci && ci[0]) ? ci : "off", (si && si[0]) ? si : "off",
		g_optFf ? 1 : 0, (ff && ff[0]) ? ff : "off",
		g_optSound ? 1 : 0, g_optSfxVol, g_optIcon ? 1 : 0, g_optHitMode,
		g_optSiVisual ? 1 : 0, g_optSiSound ? 1 : 0, g_optKillFx ? 1 : 0,
		(fx && fx[0]) ? fx : "off", g_xhairSettings.enabled ? 1 : 0, g_xhairSettings.ringEnabled ? 1 : 0);
}

static void PumpDeferredSettings() {
	if (!g_settingsDirty) return;
	if ((LONG)(GetTickCount() - g_settingsSaveAt) < 0) return;
	g_settingsDirty = false;
	SaveSettings();
}

void CycleSoundVolStep(int dir) {
	static const int kSteps[4] = { 1, 5, 10, 20 };
	int idx = 2;
	for (int i = 0; i < 4; ++i) {
		if (kSteps[i] == g_optClientSoundVolStep) { idx = i; break; }
	}
	idx = (idx + (dir >= 0 ? 1 : 3)) % 4;
	g_optClientSoundVolStep = kSteps[idx];
}

static int CycleWrap(int v, int lo, int hi) {
	int n = v + 1;
	if (n > hi) n = lo;
	return n;
}

static int CycleWrapDir(int v, int lo, int hi, int dir) {
	if (hi < lo) return lo;
	if (v < lo || v > hi) v = lo;
	if (dir < 0) return v <= lo ? hi : v - 1;
	return v >= hi ? lo : v + 1;
}

static int CycleStep(int v, int lo, int hi, int step) {
	int n = v + step;
	if (n > hi) n = lo;
	return n;
}

int CycleStepBridge(int v, int lo, int hi, int step) {
	return CycleStep(v, lo, hi, step);
}

int ClampAdd(int v, int d, int lo, int hi) {
	v += d;
	if (v < lo) v = lo;
	if (v > hi) v = hi;
	return v;
}

// dx/dy are screen-space (right/down positive).
static void ElimNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_elimAbs, &g_elimOffX, &g_elimOffY, g_elimAlign, dx, dy);
}

// void ClockNudgeScreen → skeeto_clock_hud.cpp

// NetGraphHudNudgeScreen → skeeto_netgraph_hud.cpp

static void SpeedNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_speedAbs, &g_speedOffX, &g_speedOffY, g_speedAlign, dx, dy);
}

static void TimerNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_timerAbs, &g_timerOffX, &g_timerOffY, g_timerAlign, dx, dy);
}

static const int kKillStreakWindows[] = { 3, 5, 8, 10, 20, 30, 60, 0 };
static constexpr int kKillStreakWindowCount = sizeof(kKillStreakWindows) / sizeof(kKillStreakWindows[0]);

static void ClampKillStreakWindow() {
	for (int i = 0; i < kKillStreakWindowCount; ++i)
		if (g_killStreakWindowSec == kKillStreakWindows[i]) return;
	g_killStreakWindowSec = 8;
}

static void CycleFeedbackStreakWindow() {
	HitFeedbackClampStreakWindow();
	for (int i = 0; i < kKillStreakWindowCount; ++i) {
		if (g_feedbackStreakWindowSec != kKillStreakWindows[i]) continue;
		g_feedbackStreakWindowSec = kKillStreakWindows[(i + 1) % kKillStreakWindowCount];
		g_ciStreak = 0;
		g_siStreak = 0;
		g_ciStreakLastKillAt = 0;
		g_siStreakLastKillAt = 0;
		return;
	}
}

// CycleKillStreakWindow → skeeto_killstreak_hud.cpp
// KillStreakHudNudgeScreen → skeeto_killstreak_hud.cpp

static void AdrenHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_adrenHudAbs, &g_adrenHudOffX, &g_adrenHudOffY, g_adrenHudAlign, dx, dy);
}
static void ShoveHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_shoveHudAbs, &g_shoveHudOffX, &g_shoveHudOffY, g_shoveHudAlign, dx, dy);
}
static void FireGateHudNudgeScreen(int dx, int dy) {
	if (!dx && !dy) return;
	g_fireGateHudAbs = true;
	g_fireGateHudOffX += dx;
	g_fireGateHudOffY += dy;
	ClampFireGateHud();
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 800;
}

static void HazHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_hazHudAbs, &g_hazHudOffX, &g_hazHudOffY, g_hazHudAlign, dx, dy);
}
static void FinaleHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_finaleHudAbs, &g_finaleHudOffX, &g_finaleHudOffY, g_finaleHudAlign, dx, dy);
}
static void TankRockNoticeHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_tankRockNoticeHudAbs, &g_tankRockNoticeHudOffX, &g_tankRockNoticeHudOffY,
		g_tankRockNoticeHudAlign, dx, dy);
}
// DirectorPhaseHudNudgeScreen → skeeto_director_phase_hud.cpp
static void LocalDirectorNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_localDirectorAbs, &g_localDirectorOffX, &g_localDirectorOffY,
		g_localDirectorAlign, dx, dy);
}


static void DirHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_dirHudAbs, &g_dirHudX, &g_dirHudY, 4, dx, dy);
}


static bool LoadSettingsClientUxLine(const char* line) {
	int v = 0;
	if (sscanf(line, "client_idle_view_restore_late=%d", &v) == 1)
		return true;
	if (!std::strncmp(line, "script_fpb_profile_", 18) || !std::strncmp(line, "script_fpb_profile_count=", 25))
		return true;
	if (_strnicmp(line, "client_dissolve_mat=", 20) == 0)
		return true;
	if (strncmp(line, "client_loot_beam=", 17) == 0) return true;
	if (sscanf(line, "client_tank_death_arc=%d", &v) == 1) return true;
	if (sscanf(line, "client_dissolve_fx=%d", &v) == 1) return true;
	if (sscanf(line, "client_laser_hint=%d", &v) == 1) return true;
	return false;
}


static void LoadSettings() {
	DlcSetStyleLimit(64);
	skeeto_nav::ResetDefaults();
	skeeto_nav::RadarResetDefaults();
	g_optSupplyRadar = false;
	g_uiLang = 0;
	// Switches: first-run / missing-key baseline only (never rewrite over a loaded ini key).
	g_optSound = false;
	g_bloodSplatDue.store(0, std::memory_order_relaxed);
	g_bloodSplatCooldown.store(0, std::memory_order_relaxed);
	g_optDebugLog = false;
	g_optSfxVol = 100;
	g_optIcon = false;
	g_optHitMode = 0; // 缺少 ini 键时关闭，已保存的值仍按文件恢复
	g_optBossHitActiveOnly = true;
	g_feedbackStreakWindowSec = 0;
	g_ciStreak = 0;
	g_siStreak = 0;
	g_ciStreakLastKillAt = 0;
	g_siStreakLastKillAt = 0;
	g_optSiVisual = false;
	g_optSiSound = false;
	g_optKillFx = false;
	g_optFeedbackWorkshopRecovery = false;
	g_optFf = false;
	g_optSkeetoParticlePlatform = false;
	g_skeetoParticleManifestLimit = 32;
	XhairResetSettingsDefaults();
	ElimHudSettingsResetDefaults();
	g_optHudResolutionScale = false;
	g_optHideAllCustomHud = false;
	g_optHideAllWorldHud = false;
	g_optPauseSampling = false;
	g_hudResolutionScalePct = 100;
	g_hudResolutionScaleRawPct = 100;
	g_optClock = false;
	g_clockAlign = 1;
	g_clockAbs = false;
	g_clockOffX = 16;
	g_clockOffY = 16;
	g_clockFont = 26;
	g_optNetGraphHud = false;
	g_netGraphHudDetail = 0;
	g_netGraphHudAlign = 0;
	g_netGraphHudAbs = false;
	g_netGraphHudOffX = 24;
	g_netGraphHudOffY = 72;
	g_netGraphHudFont = 18;
	g_netGraphHudScale = 100;
	NetGraphHudClearSample();
	g_optClientAutoClearDatacache = false;
	g_optCrashGuardCacheMb = 0;
	g_optCrashGuardIndexCount = 0;
	g_optCrashGuardAutoClearDecals = false;
	g_optCrashGuardClearDecalsInterval = 60;
	g_crashGuardClearDecalsLastAt = 0;
	g_crashGuardClearDecalsImmediate = false;
	g_optCacheOffload = false;
	FastLoadResetSettings();
	g_optCacheOffloadHud = true;
	g_cacheHudFont = 16; g_cacheHudScale = 100; g_cacheHudAlign = 1;
	g_cacheHudAbs = false; g_cacheHudOffX = 24; g_cacheHudOffY = 168;
	CacheOffloadHudInvalidateFont();
	MemoryHudSettingsResetDefaults();
	MemoryHudResetRuntime();
	SiPresenceHudSettingsResetDefaults();
	SiPresenceHudResetSample();
	HudHideResetSettings();
	g_optWorkshopUpdate = true;
	strncpy(g_workshopId, kSkeetoWorkshopIdDefault, sizeof(g_workshopId) - 1);
	g_workshopId[sizeof(g_workshopId) - 1] = 0;
	g_optKillStreakHud = false;
	g_killStreakWindowSec = 8;
	g_optKillStreakSound = false;
	g_killStreakSound[0] = 0;
	KillStreakHudResetPos();
	KillStreakHudClear();
	g_optMapHud = false;
	g_mapHudAlign = 4;
	g_mapHudAbs = false;
	g_mapHudOffX = 0;
	g_mapHudOffY = 8;
	g_mapHudFont = 22;
	CapHudResetSettingsForLoad();
	g_optReviveHud = false;
	g_optInteractHud = false;
	g_optTankTargetHud = false;
	g_optDamageSourceHud = false;
	g_optFriendlyFireHud = false;
	g_optWorldFriendlyFireDmgNum = false;
	g_damageSourceHudMode = 0;
	g_optInteractHudAbs = false;
	g_optInteractHudAlign = 4;
	g_interactHudOffX = 0;
	g_interactHudOffY = 168;
	g_interactHudFont = 14;
	g_interactHudScale = 100;
	ReviveHudResetPos();
	TankTargetHudResetPos();
	DamageSourceHudResetPos();
	DamageSourceHudClear();
	FriendlyFireHudResetPos();
	FriendlyFireHudClear();
	g_friendlyFireHudFont = 18;
	g_friendlyFireHudScale = 100;
	g_optSiAggroHud = false;
	g_optWitchRageHud = false;
	g_optWitchHpHud = false;
	g_optBossDmgBoardHud = false;
	g_optIgniteHud = false;
	g_witchRageHudWander = true;
	SiAggroHudResetPos();
	WitchRageHudResetPos();
	WitchHpHudResetPos();
	BossDmgBoardResetPos();
	IgniteHudResetPos();
	g_siAggroHudFont = 20;
	g_siAggroHudScale = 100;
	g_witchRageHudFont = 18;
	g_witchRageHudScale = 100;
	g_witchHpHudFont = 18;
	g_witchHpHudScale = 100;
	g_bossDmgBoardHudFont = 18;
	g_bossDmgBoardHudScale = 100;
	g_igniteHudFont = 18;
	g_igniteHudScale = 100;
	SiAggroHudClear();
	WitchRageHudClear();
	WitchHpHudClear();
	BossDmgBoardClear();
	IgniteHudClear();
	g_tankTargetHudFont = 20;
	g_tankTargetHudScale = 100;
	g_revHudFont = 20;
	g_optAdrenHud = false;
	AdrenHudResetPos();
	g_adrenHudFont = 28;
	g_optShoveHud = false;
	ShoveHudResetPos();
	g_shoveHudFont = 18;
	g_optFireGateHud = false;g_fireGateHudReload=g_fireGateHudFire=true;
	FireGateHudResetPos();
	g_fireGateHudSize = 56;
	g_fireGateHudSide = 0;
	OverlayHudResetSettings();
	g_optHazMolotov = false;
	g_optHazBileJar = false;
	g_optHazSpitter = false;
	HazHudResetPos();
	g_hazHudFont = 16;
	HazHudClearZones();
	g_optTeamHud = false;
	g_teamWorldNamesColor = RGB(210, 235, 255);
	g_teamWorldNamesSize = 14;
	g_optNativeWorldNames = false;
	g_optTeamWorldNames = false;
	g_optTeamWorldHud = false;
	g_optWorldWitchKill = false;
	g_optWorldTankKill = false;
	g_optWorldRescue = false;
	g_optWorldMeleeSkeet = false;
	g_optWorldLevel = false;
	g_optWorldSkeet = false;
	g_optWorldTongueCut = false;
	g_optWorldMeleeCrown = false;
	g_optWorldCrown = false;
	g_optWorldActionProgress = false;
	g_optWorldBileMark = false;
	g_optWorldTankSlayer = false;
	g_optWorldWitchStartle = false;
	g_optWorldBlackWhite = false;
	g_optThrowNoticeHud = false;
	ThrowNoticeHudClear();
	ThrowNoticeHudResetProjectiles();
	VoiceHudResetForSettingsLoad();
	g_optUpgradeAmmoHud = false;
	UpgradeAmmoHudResetPos();
	g_upgradeAmmoHudScale = 100;
	g_optBwSelfHud = false;
	BwSelfHudResetPos();
	g_bwSelfHudScale = 100;
	g_optKillFeed = false;
	g_optKillFeedStyle = 0;
	KillFeedClear();
	KillFeedResetPos();
	g_killFeedScale = 100;
	g_killFeedSiLang = 2;
	g_killFeedSide = 0;
	g_killFeedIconStyle = 2;
	g_optMateLastLife = false;
	g_optMateSave = false;
	g_optMateLowHp = false;
	MateAlertClear();
	MateAlertResetPos();
	g_optWitchStartleHud = false;
	WitchStartleHudClear();
	WitchStartleHudResetPos();
	g_witchStartleHudFont = 20;
	g_witchStartleHudScale = 100;
	for (int i = 0; i < kTeamHudCharMax; ++i) g_survivorGlowColor[i] = -1;
	for (int i = 0; i < kGlowStateCvarCount; ++i) g_glowStateColor[i] = -1;
	g_optSurvivorGlowAlways = false;
	g_survivorGlowSel = 0;
	g_glowStateSel = 0;
	g_survivorGlowBrightnessPct = 100;
	g_survivorGlowBlurPct = 100;
	g_survivorGlowRenderSel = 0;
	g_teamHudFont = 22;
	g_teamHudSel = kTeamHudSelSelf;
	g_teamHudStyle = 0;
	g_teamHudScale = 100;
	g_teamHudShow = kTeamHudShowAll;
	g_teamHudMaxOthers = kTeamHudCardMax;
	TeamHudResetPos();
	g_optAmmoHud = false;
	g_optItemHud = false;
	g_itemHudAlign = 4;
	g_itemHudAbs = false;
	g_itemHudOffX = 150;
	g_itemHudOffY = 90;
	g_itemHudScale = 100;
	g_itemHudNade = g_itemHudKit = g_itemHudPills = 0;
	g_itemHudSampleAt = 0;
	g_optAmmoHudClipOnly = false;
	g_optAmmoHudSecClip = false;
	g_ammoGfxStyle = 0;
	g_ammoGfxPos = 3;
	g_ammoGfxScale = 100;
	g_ammoSegAbs = false;
	g_ammoSegOffX = 0;
	g_ammoSegOffY = 0;
	g_ammoHudFont = 36;
	AmmoHudResetPos();
	g_optLocalTick = 0;
	g_optLocalNb = 0;
	g_optLocalAllow0Lerp = false;
	g_optLocalLerp = -1;
	g_optLocalIdleSolo = false;
	g_optLocalIdleNoDelay = false;
	g_optLocalAa = 10;
	g_optLocalCharChange = false;
	g_optLocalBug = false;
	g_optLocalBugBox = true;
	g_optLocalDirector = false;
	g_optLocalNoFall = false;
	g_optLocalMeleeScriptTiming = false;
	g_optLocalPausable = false;
	ListenLocalSettingsResetHooks();
	g_localDirectorFont = 18;
	g_localDirectorScale = 100;
	g_localDirectorFontId = 0;
	LocalDirectorResetPos();
	g_optLocalDebugNoise = false;
	g_optLocalDebugSpawnAreas = false;
	g_optLocalDebugHitboxes = false;
	g_optLocalDebugFootsteps = 0;
	g_optLocalDebugInferno = false;
	g_optLocalDebugChainsaw = false;
	g_optLocalDebugShowSwings = false;
	g_optLocalDebugExplosiveRadius = false;
	g_optLocalDebugTongue = false;
	g_optLocalDebugTankRock = false;
	g_optLocalDebugVomit = false;
	g_optClientBotNames = false;
	g_optClientSilentSi = false;
	g_optClientSilentSiProximity = true;
	g_optClientSilentSiSource = 0;
	g_optClientIdleFlashlight = false;
	g_optClientIdleViewRestore = false;
	g_optClientIdlePersonRestore = false;
	g_optClientIdleWepRestore = false;
	g_optClientHoldSemiFire = false;
	g_optClientHoldSemiAac = false;
	TpsAimSettingsResetDefaults();
	// freecam/fpb defaults owned by freecam_fpb TU
	g_fpb = {};
	g_holdSemiRate = kHoldSemiRateDefault;
	g_optShotgunReloadPump = false;
	g_optShotgunReloadAuto = false;
	g_optClientSiSpawnHud = false;
	g_optClientSiProximityHud = false;
	g_siWarnStyle = 0;
	g_siWarnAbs = false; g_siWarnAlign = 4;
	g_siWarnOffX = 0; g_siWarnOffY = 72; g_siWarnScale = 100;
	g_optClientTongueCutHud = false;
	TabBoardResetSettings();
	ChapStatsResetSettings();
	g_optKbListSection = true;
	g_tongueCutStyle = 0;
	g_tongueCutAbs = false; g_tongueCutAlign = 4;
	g_tongueCutOffX = 0; g_tongueCutOffY = 300; g_tongueCutScale = 100;
	g_tongueCutReady = true; g_tongueCutResult = true; g_tongueCutNetComp = true;
	g_tongueCutOffsetMs = 0; g_tongueCutFlashMs = 250;
	g_optClientDspLock = false;
	g_optClientDspOff = false;
	memset(g_clientBotNames, 0, sizeof(g_clientBotNames));
	memset(g_clientBotNamesUtf8, 0, sizeof(g_clientBotNamesUtf8));
	g_botNameLocalizeHitMask.store(0, std::memory_order_relaxed);
	g_botNameReportedHitMask = 0;
	g_optClientThrowLand = false;
	g_throwLandOnAttack = true;
	g_throwLandStyle = kThrowStyleBeam;
	g_throwLandHz = 0;
	g_optNecolaAutoload = true;
	g_throwLandReset.store(true, std::memory_order_relaxed);
	g_optClientInfectedHp = false;
	g_optClientInfectedHpCompact = false;
	g_optStaggerHud = false;
	g_staggerHudStyle = 0;
	g_optWorldTankPredict = false;
	g_optWorldTankPredictTimer = true;
	g_optWorldTankPredictFacing = true;
	g_optWorldTankPredictRange = true;
	g_optWorldTankPredictTarget = true;
	g_optClientNoCorpseSi = false;
	g_optClientNoCorpseCi = false;
	g_optClientCorpseDissolve = false;
	g_optClientCorpseDissolveCi = false;
	g_optClientDissolveRagClean = false;
	g_dissRagCleanNextAt = 0;
	g_optClientDissolveType = 2;
	g_optClientDissolveMs = 550;
	g_optClientAcidOutline = false;
	g_optAlarmCarGlow = false;
	g_optAlarmCarGlowRange = 2000;
	g_optAlarmCarGlowColor = 4;
	AlarmCarGlowClear(false);
	for (int i = 0; i < kClientPerfGroupCount; ++i) g_optClientPerf[i] = false;
	g_clientPerfDirty = true;
	g_optClientHideBackItems = false;
	for (int i = 0; i < (int)ClientBackItemCategory::Count; ++i) g_optClientBackItemHidden[i] = false;
	g_viewModelSettings = {};
	g_optClientAcidOutlineRadius = 75;
	g_optClientAcidOutlineWidth = 3;
	g_optClientAcidOutlineColor = 0;
	g_optClientDmgNum = false;
	g_optClientDmgNumSize = 24;
	g_optClientDmgCritThresh = 3;
	g_optClientDmgCritThresh2 = 2;
	g_optClientDirectorHud = false;
	g_optClientForceFog = false;
	g_optClientForceFarZ = false;
	g_optClientForceMeleeSwing = false;
	g_optClientForceFlashlight = false;
	g_clientFlashlightBrightnessQ = 1;
	g_optClientDisableWeather = false;
	g_optClientFullbright = false;
	g_optClientDisableFirstPersonTracers = false;
	g_optClientNoGroundCorpses = false;
	g_optClientNoModelDecals = false;
	g_optClientDisableColorCorrection = false;
	g_optClientDisableColorCorrectionEntities = false;
	g_optClientLowAmmoSound = false;
	g_optClientLowHealthCue = false;
	g_optClientHealFade = false;
	g_optClientEmptyMagSound = false;
	g_optClientShellImpact = false;
	g_optClientClankReload = false;
	g_optClientSoundVolume = false;
	g_optClientSoundVolStep = 1;
	LastMusicResetSettings();
	SafeMusicResetSettings();
	g_optClientGunfireVol = 100;
	g_optClientWeaponHandlingVol = 100;
	g_optClientMeleeVol = 100;
	g_optClientChainsawVol = 100;
	g_optClientFootstepVol = 100;
	g_optClientSurvivorVoiceVol = 100;
	g_optClientSpecialInfectedVol = 100;
	g_optClientCommonInfectedVol = 100;
	g_optClientTankVol = 100;
	g_optClientWitchVol = 100;
	g_optClientExplosionVol = 100;
	g_optClientThrowableVol = 100;
	g_optClientAmbientVol = 100;
	g_optClientUiVol = 100;
	g_optClientVehicleVol = 100;
	g_optClientItemVol = 100;
	g_optClientScriptCueVol = 100;
	g_soundVolumeMenuSel = 0;
	g_soundVolumeAuxSel = -1;
	g_optSpotlightVision = false;
	g_spotlightBrightnessPct = 115;
	g_spotlightRadius = 350;
	g_spotlightColorR = 235;
	g_spotlightColorG = 240;
	g_spotlightColorB = 230;
	g_spotlightMenuSel = 0;
	g_optLocalViewRoll = false;
	g_optLocalViewRollAngle = 4;
	g_optLocalViewRollSpeed = 200;
	g_viewRollAdjSel = 0;
	g_optParry = false;
	g_optParryWhiteFlash = true;
	g_parryFlashDurationTenths = 2;
	g_optParryHunter = true;
	g_optParryJockey = true;
	g_optParryLevel = true;
	g_optParryRock = true;
	g_optParryTongue = false;
	g_optParryBoomer = false;
	g_optParryWitch = false;
	g_optParrySkeet = true;
	g_optParryMeleeSkeet = true;
	g_parrySoundSelected[0] = 0;
	g_parrySoundScanned = false;
	g_optIncapRoll = false;
	g_optLadderStep = false;
	g_optJockeyLeap = false;
	g_optGunReverb = false;
	g_optGunFeel = false;
	g_gunFeelPreset = 0;
	g_gunFeelGain = 55;
	g_optScorch = false;
	g_optFinaleRescueHud = false;
	TankNoticeResetSettings();
	g_optTankRockNotice = false;
	g_tankRockNoticeMs = 2200;
	FinaleHudResetPos();
	TankRockNoticeHudResetPos();
	g_tankRockNoticeHudFont = 18;
	g_tankRockNoticeHudScale = 100;
	TankRockNoticeClear();
	TankRockNoticeHudInvalidateFont();
	DamageSourceHudInvalidateFont();
	FriendlyFireHudInvalidateFont();
	SiAggroHudInvalidateFont();
	WitchRageHudInvalidateFont();
	WitchHpHudInvalidateFont();
	BossDmgBoardInvalidateFont();
	IgniteHudInvalidateFont();
	g_finaleHudFont = 15;
	g_finaleRescueActive = false;
	g_finaleRescueT0 = 0;
	g_finaleRescueVehicleReady = false;
	g_finaleRescueVehicleAt = 0;
	g_finaleTankNodeCount = 0;
	TankNoticeResetFlashes();
	g_optCustomDirectorHud = false;
	g_optBackgroundEngine = false;
	g_optMainMenuUi = false;
	EscUiLoadEnabled(false);
	g_optSktCvarRemember=true;
	g_optPluginPlatform=false;
	NativeUiLoadDefaults();
	g_optMainUiRememberServers=g_optMainUiServerQuery=g_optMainUiBattleArchive=false;
	g_mainUiQuickMode=0;g_mainUiQuickDifficulty=1;
	g_mainUiAccent = 0;
	g_mainUiBackdrop = 0;
	MainUiLayoutReset();
	g_optBackgroundRandomStart = false;
	g_optBackgroundMp4Advance = SKEETO_BG_MP4_SEQUENTIAL;
	g_backgroundId[0] = 0;
	g_backgroundFit = -1;
	g_backgroundVolume = 100;
	g_optCfgOverride = false;
	g_optCfgOverrideRestore = false;
	g_cfgOverridePreset[0] = 0;
	g_cfgOvNeedScan = true;
	g_cfgOvLoaded = false;
	g_cfgOvLineCount = 0;
	g_cfgOvPresetCount = 0;
	g_cfgOvPresetIdx = -1;
	g_cfgOvTouchedCount = 0;
	g_optDirectorPhaseHud = false;
	g_optRouteProgressHud = false;
	g_routeProgressMode = 0;
	LaserRoundResetSettings();
	g_routeProgressAbs = false; g_routeProgressX = 0; g_routeProgressY = 120;
	g_dirPhaseHudMode = 1;
	DirectorPhaseHudResetPos();
	DirectorPhaseHudReset();
	DirHudResetPos();
	// Styles: no preset pack — empty = off. Never force ci_ow / si_valorant / etc.
	DlcSetSelected("ci", "off");
	DlcSetSelected("si", "off");
	DlcSetSelected("ff", "off");
	DlcSetSelected("fx", "off");

	char path[MAX_PATH]{};
	SettingsFilePath(path, sizeof(path));
	SettingsFileRead settings;
	bool migratedLegacySettings = false;
	// Migrate legacy Necola DLC / HSTM settings filename once.
	if (!settings.Open(path)) {
		char dir[MAX_PATH]{};
		SkeetoGameRoot(dir, sizeof(dir));
		char legacy[MAX_PATH]{};
		snprintf(legacy, sizeof(legacy), "%s\\hstm_killfeed_settings.ini", dir[0] ? dir : ".");
		if (settings.Open(legacy)) {
			migratedLegacySettings = true;
			Log("settings: migrating from %s", legacy);
		}
	}
	if (!settings.IsOpen()) {
		Log("settings: no file, styles off -> %s", path);
		g_needDefaultMenuBind = true;
		g_menuDefaultBindDone = false;
		g_optForceMenuBind = true;
		SaveSettings();
		if (g_chapStatsSettings.enabled && g_chapStatsSettings.score)
			ChapStatsScoreLoad();
		return;
	}
	HitFeedbackSettingsLoadBegin();
	NoCorpseSettingsLoadBegin();
	g_killFeedIconModeLoaded = false;
	HudHideSettingsLoadBegin();
	ElimHudSettingsLoadBegin();
	TeamWorldHudSettingsLoadBegin();
	SatelliteHudSettingsLoadBegin();
	NoticeHudSettingsLoadBegin();
	PerfGuardSettingsLoadBegin();
	ClientVisualSettingsLoadBegin();
	GlowSettingsLoadBegin();
	HudGateSettingsLoadBegin();
	g_clockHudSawLayoutFont = false;
	OverlayHudSettingsLoadBegin();
	AmmoMapHudSettingsLoadBegin();
	CapHudSettingsLoadBegin();
	XhairSettingsLoadBegin();
	while (char* line = settings.Next()) {
		const char* __sk_eq = strchr(line, '=');
		if (__sk_eq && __sk_eq > line) {
			char __sk_key[128];
			size_t __sk_n = (size_t)(__sk_eq - line);
			if (__sk_n >= sizeof(__sk_key)) __sk_n = sizeof(__sk_key) - 1;
			memcpy(__sk_key, line, __sk_n);
			__sk_key[__sk_n] = 0;
			SkeetoSettingsLoadDispatch(__sk_key, __sk_eq + 1);
		}
		// menu_shell / hit_feedback / navigation / workshop / background / escmenu / cfg_override via SkeetoSettingsLoadDispatch
		// xhair_* via SkeetoSettingsLoadDispatch (loaded before duplicate skip)
		// supply_radar_* / skeeto_nav_* via SkeetoSettingsLoadDispatch (navigation)
		if (settings.IsDuplicate()) continue;
		int v = 0;
		// staggerhud* / world_tank_predict* / feedback_* / menu_* / workshop_* / background_* / escmenu_* / cfg_override_* via SkeetoSettingsLoadDispatch
		// speed_* / timer_* via SkeetoSettingsLoadDispatch (elim_speed_timer_hud)
		// teamhud* / team_world_* / native_world_names / selfhud_* / dirhud_* / world_* notices via SkeetoSettingsLoadDispatch (team_world_hud)
		// ammohud* / ammo_gfx_* / maphud* via SkeetoSettingsLoadDispatch (ammo_map_hud)
		if (sscanf(line, "crash_dialog=%d", &v) == 1) {}
		// survivor_glow_* / glow_* via SkeetoSettingsLoadDispatch (glow)
		// local_* / necola_autoload via SkeetoSettingsLoadDispatch (listen_local)
		else if (LoadSettingsClientUxLine(line)) {}
	}
	settings.Close();
	if (OverlayHudSettingsLoadEnd()) {
		g_settingsDirty = true;
		g_settingsSaveAt = GetTickCount();
	}
	if (AmmoMapHudSettingsLoadEnd()) {
		g_settingsDirty = true;
		g_settingsSaveAt = GetTickCount();
	}
	HitFeedbackSettingsLoadEnd();
	NavigationSettingsLoadEnd();
	if (HitFeedbackConsumeLegacyPtDispMigration())
		migratedLegacySettings = true;
	XhairSettingsLoadEnd();
	MenuShellClampSfxVol();
	ClampXhair();
	MenuShellClampStyle();
	ClampListenOpts();
	ClampKillStreakWindow();
	HitFeedbackClampStreakWindow();
	ClampLaserRoundHud();
	ClampSupplyScanHud();
	TeamWorldHudSettingsLoadEnd();
	SatelliteHudSettingsLoadEnd();
	ElimHudSettingsLoadEnd();
	ClampClockHud();
	ClampNetGraphHud();
	ClampSiWarningHud();
	ClampTongueCutHud();
	ClampMemoryHud();
	ClampCacheOffloadHud();
	ClampSiPresenceHud();
	ClampVoiceHud();
	ClampMapHud();
	CapHudSettingsLoadEnd();
	ClampReviveHud();
	TankTargetHudClamp();
	DamageSourceHudClamp();
	FriendlyFireHudClamp();
	SiAggroHudClamp();
	WitchRageHudClamp();
	WitchHpHudClamp();
	BossDmgBoardClamp();
	IgniteHudClamp();
	ClampAdrenHud();
	ClampShoveHud();
	ClampFireGateHud();
	ClampHazHud();
	ClampFinaleHud();
	ClampTankNoticeHud();
	ClampTankRockNoticeHud();
	ClampWitchStartleHud();
	ClampDirectorPhaseHud();
	ClampLocalViewRollAngle();
	ClampLocalViewRollSpeed();
	if (g_survivorGlowBrightnessPct < 50) g_survivorGlowBrightnessPct = 50;
	if (g_survivorGlowBrightnessPct > 200) g_survivorGlowBrightnessPct = 200;
	if (g_survivorGlowBlurPct < 50) g_survivorGlowBlurPct = 50;
	if (g_survivorGlowBlurPct > 200) g_survivorGlowBlurPct = 200;
	g_clockScale = HudClampScale(g_clockScale);
	g_netGraphHudScale = HudClampScale(g_netGraphHudScale);
	g_memoryHudScale = HudClampScale(g_memoryHudScale);
	g_siPresenceHudScale = HudClampScale(g_siPresenceHudScale);
	g_ammoHudScale = HudClampScale(g_ammoHudScale);
	g_itemHudScale = HudClampScale(g_itemHudScale);
	if (g_itemHudAlign < 0) g_itemHudAlign = 0;
	if (g_itemHudAlign > 5) g_itemHudAlign = 5;
	ClampHudAbsCoord(g_itemHudAbs, &g_itemHudOffX, &g_itemHudOffY, -400, 600);
	g_mapHudScale = HudClampScale(g_mapHudScale);
	g_revHudScale = HudClampScale(g_revHudScale);
	g_adrenHudScale = HudClampScale(g_adrenHudScale);
	g_shoveHudScale = HudClampScale(g_shoveHudScale);
	g_hazHudScale = HudClampScale(g_hazHudScale);
	g_finaleHudScale = HudClampScale(g_finaleHudScale);
	g_dirHudScale = HudClampScale(g_dirHudScale);
	HudClampFont(&g_dirHudFont);
	if (!g_clockHudSawLayoutFont) g_clockLayoutFont = g_clockFont;
	g_netGraphHudLayoutFont = g_netGraphHudFont;
	g_memoryHudLayoutFont = g_memoryHudFont;
	g_siPresenceHudLayoutFont = g_siPresenceHudFont;
	TankNoticeSettingsLoadEnd();
	HudClampFont(&g_clockLayoutFont);
	HudClampFont(&g_netGraphHudLayoutFont);
	HudClampFont(&g_memoryHudLayoutFont);
	HudClampFont(&g_siPresenceHudLayoutFont);
	HudClampFont(&g_revHudLayoutFont);
	HudClampFont(&g_adrenHudLayoutFont);
	HudClampFont(&g_shoveHudLayoutFont);
	HudClampFont(&g_hazHudLayoutFont);
	HudClampFont(&g_finaleHudLayoutFont);
	HudClampFont(&g_dirHudLayoutFont);
	g_killStreakHudScale = HudClampScale(g_killStreakHudScale);
	HudClampFont(&g_killStreakHudFontTitle);
	HudClampFont(&g_killStreakHudFontCount);
	if (g_teamHudFont == 18) g_teamHudFont = 22;
	if (g_teamHudFont < kTeamHudFontMin) g_teamHudFont = kTeamHudFontMin;
	if (g_teamHudFont > kTeamHudFontMax) g_teamHudFont = kTeamHudFontMax;
	if (g_teamHudSel < 0) g_teamHudSel = 0;
	if (g_teamHudSel > kTeamHudSelSelf) g_teamHudSel = kTeamHudSelSelf;
	if (g_teamHudShow != kTeamHudShowSelf) g_teamHudShow = kTeamHudShowAll;
	if (g_teamHudShow == kTeamHudShowSelf) g_teamHudSel = kTeamHudSelSelf;
	if (g_teamHudMaxOthers < 1) g_teamHudMaxOthers = 1;
	if (g_teamHudMaxOthers > kTeamHudCardMax) g_teamHudMaxOthers = kTeamHudCardMax;
	if (g_staggerHudStyle < 0 || g_staggerHudStyle > 1) g_staggerHudStyle = 0;
	ClientVisualSettingsClampDmgCrit();
	TeamHudClampStyleScale();
	for (int i = 0; i < kTeamHudCardMax; ++i)
		ClampHudAbsCoord(true, &g_teamHudX[i], &g_teamHudY[i], 0, 7680);
	ClampHudAbsCoord(true, &g_selfHudX, &g_selfHudY, 0, 7680);
	ClampAmmoHud();
	ClampAmmoGfxHud();
	OverlayHudClampSettings();
	ClampUpgradeAmmoHud();
	ClampBwSelfHud();
	ClampKillFeed();
	ClampMateAlert();
	HudHideFinishSettings();
	if (!g_workshopId[0]) {
		strncpy(g_workshopId, kSkeetoWorkshopIdDefault, sizeof(g_workshopId) - 1);
		g_workshopId[sizeof(g_workshopId) - 1] = 0;
	}
	for (int i = 0; i < kBotNameCount; ++i)
		BotNameRefreshUtf8(i);
	// Old single toggle (dissolve=1, no ci key) → both SI and CI/Witch on.
	if (!NoCorpseHadDissolveCiKey() && g_optClientCorpseDissolve)
		g_optClientCorpseDissolveCi = true;
	// Pairwise mutex with no-corpse. Keep dissolve; leave file until user edits.
	if (g_optClientCorpseDissolve && g_optClientNoCorpseSi)
		g_optClientNoCorpseSi = false;
	if (g_optClientCorpseDissolveCi && g_optClientNoCorpseCi)
		g_optClientNoCorpseCi = false;
	if (g_optClientDspLock && g_optGunFeel)
		g_optGunFeel = false;
	if (migratedLegacySettings || ElimHudSettingsNeedsSaveRewrite() || settings.SkippedDuplicates())
		SaveSettings();
	if (g_chapStatsSettings.enabled && g_chapStatsSettings.score)
		ChapStatsScoreLoad();
	Log("settings: loaded ci=%s si=%s ff=%d sound=%d sfxVol=%d icon=%d hitMode=%d siVis=%d siSnd=%d killFx=%d fx=%s xhair=%d ring=%d",
		DlcGetSelected("ci")[0] ? DlcGetSelected("ci") : "off",
		DlcGetSelected("si")[0] ? DlcGetSelected("si") : "off",
		g_optFf ? 1 : 0, g_optSound ? 1 : 0, g_optSfxVol, g_optIcon ? 1 : 0, g_optHitMode,
		g_optSiVisual ? 1 : 0, g_optSiSound ? 1 : 0, g_optKillFx ? 1 : 0,
		DlcGetSelected("fx")[0] ? DlcGetSelected("fx") : "off",
		g_xhairSettings.enabled ? 1 : 0, g_xhairSettings.ringEnabled ? 1 : 0);
}

void* GetIface(const char* mod, const char* name) {
	HMODULE h = GetModuleHandleA(mod);
	if (!h) return nullptr;
	auto fn = (CreateInterfaceFn)GetProcAddress(h, "CreateInterface");
	return fn ? fn(name, nullptr) : nullptr;
}

void* VGet(void* inst, int idx) { return (*(void***)inst)[idx]; }

// Execute rights cannot be proven by reading: page query with a short per-page cache
// of positive answers (skmem::ExecutableAt), so repeated vtable-slot checks are free.
__declspec(noinline) bool IsExec(void* p) {
	return skmem::ExecutableAt(p, (uintptr_t)_ReturnAddress());
}

// Guarded one-byte read instead of VirtualQuery: same answer for the first byte
// (guard pages now fail), but cost no longer depends on the heap region size.
__declspec(noinline) bool PtrCommitted(const void* p) {
	return skmem::ProbeAt(p, (uintptr_t)_ReturnAddress());
}





static void* EvVt(void* ev, int idx) { return (*(void***)ev)[idx]; }

static const char* EvName(void* ev) {
	using Fn = const char*(__thiscall*)(void*);
	return ((Fn)EvVt(ev, 1))(ev);
}
int EvInt(void* ev, const char* k, int def) {
	using Fn = int(__thiscall*)(void*, const char*, int);
	return ((Fn)EvVt(ev, 6))(ev, k, def);
}
bool EvBool(void* ev, const char* k, bool def) {
	using Fn = bool(__thiscall*)(void*, const char*, bool);
	return ((Fn)EvVt(ev, 5))(ev, k, def);
}
float EvFloat(void* ev, const char* k, float def) {
	using Fn = float(__thiscall*)(void*, const char*, float);
	return ((Fn)EvVt(ev, 8))(ev, k, def);
}
const char* EvStr(void* ev, const char* k, const char* def) {
	using Fn = const char*(__thiscall*)(void*, const char*, const char*);
	return ((Fn)EvVt(ev, 9))(ev, k, def);
}







// Remote mod-ban: Left4DHooks l4d2_addons_eclipse is FCVAR_NOTIFY only — the client
// never has that ConVar. Engine copies SVC_ServerInfo+0x5D into server_spawn.vanilla.
// sv_pure whitelist is a second lock. Recheck on event / connect / LevelInit / map-enter.
static std::atomic_bool g_pureSuppress{ false };
static std::atomic<int> g_eclipseVanilla{ -1 }; // -1 unknown, 0 addons on, 1 vanilla
static std::atomic_bool g_policyDirty{ false };
static uint8_t** s_pureClientState = nullptr;
static uint32_t s_pureWlOff = 0;
static bool s_pureResolved = false;
static bool s_pureResolveOk = false;


static bool IsKnownMpGamemodeCstr(const char* s) {
	if (!s) return false;
	static const char* kModes[] = {
		"coop", "realism", "versus", "survival", "scavenge", "holdout", nullptr
	};
	for (int i = 0; kModes[i]; ++i) {
		if (_stricmp(s, kModes[i]) == 0) return true;
	}
	return false;
}

static bool IsReadableLowerName(const char* s, int maxLen) {
	char buf[32];
	if (!s || maxLen <= 0 || maxLen >= (int)sizeof(buf)) return false;
	// One guarded copy; a string that is not terminated within the buffer is rejected.
	if (!skmem::CopyCStr(buf, sizeof(buf), s)) return false;
	int len = 0;
	for (int i = 0; i < maxLen; ++i) {
		const char c = buf[i];
		if (!c) break;
		if (!((c >= 'a' && c <= 'z') || c == '_')) return false;
		++len;
	}
	return len >= 3 && len <= 16;
}

static const char* ConVarReadKnownGamemode(void* var) {
	if (!var) return nullptr;
	static const int kParentOff[] = { 0x1C, 0x18 };
	static const int kStrOff[] = { 0x24, 0x20, 0x28 };
	for (int i = 0; i < 2; ++i) {
		void* parent = *(void**)((uint8_t*)var + kParentOff[i]);
		if (!parent) parent = var;
		for (int j = 0; j < 3; ++j) {
			const char* s = nullptr;
			if (!skmem::Copy(&s, (uint8_t*)parent + kStrOff[j], sizeof(s))) continue;
			if (!IsReadableLowerName(s, 24)) continue;
			if (IsKnownMpGamemodeCstr(s)) return s;
		}
	}
	return nullptr;
}

void* FindCvarVar(const char* name) {
	if (!g_cvar || !name) return nullptr;
	using FindVarFn = void*(__thiscall*)(void*, const char*);
	static FindVarFn s_fn = nullptr;
	if (!s_fn) {
		s_fn = (FindVarFn)VGet(g_cvar, 12); // ICvar::FindVar; FindCommandBase is [10]
		if (!s_fn || !IsExec((void*)s_fn)) return nullptr;
	}
	return s_fn(g_cvar, name);
}

const char* ReadMpGamemode() {
	static void* s_var = nullptr;
	if (!s_var) s_var = FindCvarVar("mp_gamemode");
	if (!s_var) return nullptr;
	return ConVarReadKnownGamemode(s_var);
}

// engine.dll GetClientState: A1 [cl] / add eax,8 / ret. Whitelist at body+imm from
static char* FindModCString(const char* module, const char* needle) {
	HMODULE h = GetModuleHandleA(module);
	if (!h || !needle || !needle[0]) return nullptr;
	auto dos = (PIMAGE_DOS_HEADER)h;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	auto base = (uint8_t*)h;
	const size_t size = (size_t)nt->OptionalHeader.SizeOfImage;
	const size_t nlen = strlen(needle);
	if (nlen == 0 || nlen >= size) return nullptr;
	for (size_t i = 0; i + nlen < size; ++i) {
		if (base[i] != (uint8_t)needle[0]) continue;
		if (memcmp(base + i, needle, nlen) == 0)
			return (char*)(base + i);
	}
	return nullptr;
}

// the "The server is using sv_pure = 0 (no whitelist)" printer. Not FindVar.
static void ResolveEngineSvPure() {
	if (s_pureResolved) return;
	s_pureResolved = true;
	HMODULE h = GetModuleHandleA("engine.dll");
	if (!h) {
		Log("sv_pure policy: engine.dll not loaded");
		return;
	}
	char* str = FindModCString("engine.dll", "The server is using sv_pure = 0 (no whitelist)");
	if (!str) {
		Log("sv_pure policy: printer string missing — fail-open");
		return;
	}
	auto dos = (PIMAGE_DOS_HEADER)h;
	if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) return;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	if (!nt || nt->Signature != IMAGE_NT_SIGNATURE) return;
	uint8_t* code = (uint8_t*)h + nt->OptionalHeader.BaseOfCode;
	const size_t codeSize = (size_t)nt->OptionalHeader.SizeOfCode;
	if (!codeSize || codeSize > 16u * 1024u * 1024u) return;
	const uint32_t imm = (uint32_t)(uintptr_t)str;
	uint8_t* push = nullptr;
	for (size_t i = 0; i + 5 <= codeSize; ++i) {
		if (code[i] == 0x68 && *(uint32_t*)(code + i + 1) == imm) {
			push = code + i;
			break;
		}
	}
	if (!push) {
		Log("sv_pure policy: printer xref missing — fail-open");
		return;
	}
	for (int back = 12; back <= 96; ++back) {
		if (push < code + (size_t)back) break;
		uint8_t* p = push - back;
		if (p[0] != 0xE8 || p[5] != 0x83 || p[6] != 0xB8 || p[11] != 0x00)
			continue;
		const uint32_t off = *(uint32_t*)(p + 7);
		if (off < 0x1000 || off > 0x80000)
			continue;
		const int32_t rel = *(int32_t*)(p + 1);
		uint8_t* getCl = p + 5 + rel;
		if (!IsExec(getCl) || getCl[0] != 0xA1 || getCl[5] != 0x83
			|| getCl[6] != 0xC0 || getCl[7] != 0x08 || getCl[8] != 0xC3)
			continue;
		uint8_t** slot = *(uint8_t***)(getCl + 1);
		if (!slot || !PtrCommitted(slot))
			continue;
		s_pureClientState = slot;
		s_pureWlOff = off;
		s_pureResolveOk = true;
		Log("sv_pure policy: CClientState+0x%x via engine printer", off);
		return;
	}
	Log("sv_pure policy: printer decode failed — fail-open");
}

// -2 unread (fail-open), 0 no whitelist, 1 partial, 2 full. L4D2 NULL == sv_pure 0.
static int ReadClientSvPureMode() {
	ResolveEngineSvPure();
	if (!s_pureResolveOk || !s_pureClientState)
		return -2;
	if (!PtrCommitted(s_pureClientState))
		return -2;
	uint8_t* raw = *s_pureClientState;
	if (!raw || !PtrCommitted(raw + 8))
		return -2;
	uint8_t* cl = raw + 8;
	if (!PtrCommitted(cl + s_pureWlOff + sizeof(void*) - 1))
		return -2;
	void* wl = *(void**)(cl + s_pureWlOff);
	if (!wl)
		return 0;
	if (!PtrCommitted(wl))
		return -2;
	uint8_t* entire = (uint8_t*)wl + 0x88;
	if (PtrCommitted(entire) && *entire)
		return 2;
	return 1;
}

bool SkeetoFeaturesOn() {
	return !g_pureSuppress.load(std::memory_order_relaxed);
}

static void SktCvarSuspendLive();
static void SktCvarResumeLive();
static void SktCvarReapplyOnMapEnter();
static void SktCvarApplyLoaded();
static void SktCvarFlushPins(bool force);
void SktCvarEnsureLoaded();
void SktCvarClearPins();

static void PurePolicyApply(bool lock, int eclipse, int pureMode, const char* mode, const char* trigger) {
	const bool was = g_pureSuppress.exchange(lock);
	if (lock == was) return;
	if (lock) {
		MenuForceClose();
		NetGraphHudApplyVanilla(false);
		SktCvarSuspendLive();
		Log("eclipse=%d sv_pure=%d mp_gamemode=%s — Skeeto features off (mod-ban policy) [%s]",
			eclipse, pureMode, mode ? mode : "?", trigger);
	} else {
		SktCvarResumeLive();
		if (g_optNetGraphHud) NetGraphHudApplyVanilla(true);
		Log("server policy clear — Skeeto features on (eclipse=%d sv_pure=%d mp_gamemode=%s) [%s]",
			eclipse, pureMode, mode ? mode : "?", trigger);
	}
}

static void PurePolicyRecheck(const char* trigger) {
	const char* mode = ReadMpGamemode();
	g_worldHudRealism = mode && _stricmp(mode, "realism") == 0;
	const bool listen = ListenIsHost();
	const int eclipse = g_eclipseVanilla.load(std::memory_order_relaxed);
	const int pureMode = ReadClientSvPureMode();
	const bool lock = !listen && (eclipse == 1 || pureMode >= 1);
	Log("mod-ban probe: eclipse=%d sv_pure=%d lock=%d listen=%d gamemode=%s [%s]",
		eclipse, pureMode, lock ? 1 : 0, listen ? 1 : 0, mode ? mode : "?", trigger ? trigger : "?");
	PurePolicyApply(lock, eclipse, pureMode, mode, trigger);
}

// Edge-triggered on Paint. LevelInit also rechecks on the game thread.
static void TickPurePolicy(bool connected, bool ingame) {
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;

	static bool wasConnected = false;
	static bool wasInGame = false;

	if (!connected) {
		if (wasConnected) {
			g_eclipseVanilla.store(-1, std::memory_order_relaxed);
			g_policyDirty.store(false, std::memory_order_relaxed);
			if (g_pureSuppress.exchange(false)) {
				SktCvarResumeLive();
				Log("server policy: disconnected — Skeeto features re-enabled");
			}
			IdleSwapHudClearQuiet();
			FreeCamEndSession();
			FpbEndSession();
			// Drop menu black-hold so disconnect→homepage cannot open under a stuck cover.
			BackgroundResetHoldBudget();
			// L4D2 无 game_disconnect 事件；退服清理只靠已验证的 !connected 边沿。
			TpsAimRequestReset();
			LastMusicRequestReset();
			g_campaignMapEpoch.fetch_add(1, std::memory_order_relaxed);
			g_mainUiBattlePending = false;
			LaserRoundRequestClear();
			WorldTankPredictClear();
			EscUiSetServerMax(0);
			if (TryAcquireSRWLockExclusive(&g_mainUiServerLock)) {
				g_mainUiCurrentServer = MainUiServerRecord{};
				ReleaseSRWLockExclusive(&g_mainUiServerLock);
			}
		}
		wasConnected = false;
		wasInGame = false;
		g_worldHudRealism = false;
		return;
	}

	const bool connectEdge = !wasConnected;
	const bool mapEdge = ingame && !wasInGame;
	const bool eventEdge = g_policyDirty.exchange(false, std::memory_order_relaxed);
	wasConnected = true;
	wasInGame = ingame;

	if (connectEdge || eventEdge || mapEdge) {
		const char* why = connectEdge ? "connect" : (eventEdge ? "server_spawn" : "map_enter");
		PurePolicyRecheck(why);
	}
}


// Use ClientCmd (idx 7) only for general cmds. ClientCmd_Unrestricted bypasses
// FCVAR_CLIENTCMD_CAN_EXECUTE. L4D2 VEngineClient013 index is 107 (not 105).




// Same trick as the working SourceMod hit-feedback plugin:
// clear FCVAR_CHEAT on r_screenoverlay, and allow ClientCmd to run it.



bool CvarWriteValue(const char* name, const char* value);





// =============================================================================










// L4D2 ConVar (Necola CvarsB.h): m_fValue +0x2C, m_nValue +0x30.
// Do not scan nearby slots: 0.1f's bits look like a pointer, so a heuristic skip
// leaves GetFloat() stuck at the default (commons T-pose at high tick).


static bool SktCvarSetFromString(void* var,const char* name,const char* value);

// Shared write path for skt_cvar / most force-cvar pins.
// Cheat numeric ConVars: poke memory only. EngClientCmd races with flag restore —
// the queued command runs after FCVAR_CHEAT is put back, prints
// "Can't use cheat cvar..." and may refuse the change, while a successful poke
// sticks for the process lifetime (unlike L4N-style ClientCmd-only writes that
// the engine clears on chapter change).
// NOT for r_flashlightbrightness: that needs the renderer command callback —
// see IdleFlashlightBrightWrite / floatCommandPin.


bool TeamWorldNamesReady() {
	return TeamWorldNamesWanted() && g_teamWorldNamesFont && g_teamWorldNamesFontPx == g_teamWorldNamesSize && g_surf && g_entlist
		&& g_engine && EngInGame() && !EngDrawingLoading() && !EngGameUiVisible()
		&& !g_hudPostMissionQuiet && !IdleSwapHudQuietActive()
		&& g_offOrigin >= 0 && g_offOrigin <= 0x4000 && g_offTeam >= 0 && g_offTeam <= 0x4000
		&& g_teamHudGatherPaintAt && GetTickCount() - g_teamHudGatherPaintAt <= 300u;
}

static constexpr int kSktCvarMax = 64;
struct SktCvarSlot {
	char name[80];
	char original[64];
	char desired[192];
	bool haveOriginal;
};
static SktCvarSlot g_sktCvarSlots[kSktCvarMax]{};
static int g_sktCvarN = 0;
static bool g_sktCvarSuspended = false;
static bool g_sktCvarLoading = false;
bool g_sktCvarPinsLoaded = false;
DWORD g_sktCvarSaveAt = 0;
struct SktCvarPinJob { int n = 0; char name[kSktCvarMax][80]{}; char desired[kSktCvarMax][192]{}; };
static SktCvarPinJob g_sktCvarJob{};
static std::atomic_int g_sktCvarJobPending{0};

static SktCvarSlot* SktCvarFindSlot(const char* name, bool add) {
	if (!name || !name[0]) return nullptr;
	for (int i = 0; i < g_sktCvarN; ++i) {
		if (!_stricmp(g_sktCvarSlots[i].name, name))
			return &g_sktCvarSlots[i];
	}
	if (!add || g_sktCvarN >= kSktCvarMax) return nullptr;
	SktCvarSlot& s = g_sktCvarSlots[g_sktCvarN++];
	memset(&s, 0, sizeof(s));
	strncpy(s.name, name, sizeof(s.name) - 1);
	return &s;
}

static void SktCvarRemember(const char* name, const char* original, const char* desired) {
	SktCvarSlot* s = SktCvarFindSlot(name, true);
	if (!s) {
		Log("skt_cvar: track table full (%s)", name ? name : "?");
		return;
	}
	if (!s->haveOriginal && original) {
		strncpy(s->original, original, sizeof(s->original) - 1);
		s->haveOriginal = true;
	}
	if (desired)
		strncpy(s->desired, desired, sizeof(s->desired) - 1);
	if (!g_sktCvarLoading && g_optSktCvarRemember)
		g_sktCvarSaveAt = GetTickCount() + 400u;
}

// Table stays process-lifetime. Only the live ConVar is restored while addon-ban
// policy is on; leaving the server writes desired values back.
static void SktCvarSuspendLive() {
	if (g_sktCvarSuspended) return;
	g_sktCvarSuspended = true;
	int n = 0;
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.haveOriginal || !s.name[0]) continue;
		if(SktCvarSetFromString(nullptr,s.name,s.original))++n;
	}
	if (n)
		Log("skt_cvar: suspended %d poke(s) for mod-ban policy", n);
}

static void SktCvarResumeLive() {
	if (!g_sktCvarSuspended) return;
	g_sktCvarSuspended = false;
	int n = 0;
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.desired[0] || !s.name[0]) continue;
		if(SktCvarSetFromString(nullptr,s.name,s.desired))++n;
	}
	if (n)
		Log("skt_cvar: resumed %d poke(s)", n);
}

// The engine can reset client ConVars during map loading. Reapply values
// recorded by skt_cvar once on the first ready Paint, never from the worker
// or a per-frame path. Server policy remains the authority while suspended.
static void SktCvarReapplyOnMapEnter() {
	SktCvarApplyLoaded();
}

static bool CfgOvSafeIdChar(char c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
		|| (c >= '0' && c <= '9') || c == '_' || c == '-';
}

static bool CfgOvLooksLikeCfgName(const char* leaf) {
	if (!leaf || _strnicmp(leaf, "skeeto_", 7) != 0) return false;
	const size_t len = strlen(leaf);
	if (len <= 11 || len >= (size_t)kCfgOvIdMax + 4) return false;
	if (_stricmp(leaf + len - 4, ".cfg") != 0) return false;
	for (size_t i = 0; i + 4 < len; ++i) {
		if (!CfgOvSafeIdChar(leaf[i])) return false;
	}
	return true;
}

static void CfgOvAddPresetLeaf(const char* leaf) {
	if (g_cfgOvPresetCount >= kCfgOvMaxPresets) return;
	if (!CfgOvLooksLikeCfgName(leaf)) return;
	char id[kCfgOvIdMax]{};
	const size_t stemLen = strlen(leaf) - 4;
	if (stemLen == 0 || stemLen >= sizeof(id)) return;
	memcpy(id, leaf, stemLen);
	id[stemLen] = 0;
	for (int i = 0; i < g_cfgOvPresetCount; ++i) {
		if (!_stricmp(g_cfgOvPresets[i], id)) return;
	}
	strncpy(g_cfgOvPresets[g_cfgOvPresetCount], id, sizeof(g_cfgOvPresets[0]) - 1);
	g_cfgOvPresets[g_cfgOvPresetCount][sizeof(g_cfgOvPresets[0]) - 1] = 0;
	++g_cfgOvPresetCount;
}

static int CfgOvPresetIndexOf(const char* id) {
	if (!id || !id[0]) return -1;
	for (int i = 0; i < g_cfgOvPresetCount; ++i) {
		if (!_stricmp(g_cfgOvPresets[i], id)) return i;
	}
	return -1;
}

static void CfgOvSelectPreset(const char* id) {
	g_cfgOvLoaded = false;
	g_cfgOvLineCount = 0;
	if (!id || !id[0]) {
		g_cfgOverridePreset[0] = 0;
		g_cfgOvPresetIdx = -1;
		return;
	}
	strncpy(g_cfgOverridePreset, id, sizeof(g_cfgOverridePreset) - 1);
	g_cfgOverridePreset[sizeof(g_cfgOverridePreset) - 1] = 0;
	g_cfgOvPresetIdx = CfgOvPresetIndexOf(g_cfgOverridePreset);
}

static bool CfgOvDiskPath(char* out, size_t outN, const char* stem) {
	if (!out || outN < 8 || !stem || !stem[0] || !g_gameL4d2Dir[0]) return false;
	const int n = snprintf(out, outN, "%s\\cfg\\%s.cfg", g_gameL4d2Dir, stem);
	return n > 0 && (size_t)n < outN;
}

// Loose cfg/skeeto_*.cfg only — same path Host_Exec_f uses (exec <stem>).
static void CfgOvScanPresets() {
	g_cfgOvPresetCount = 0;
	g_cfgOvPresetIdx = -1;
	g_cfgOvNeedScan = false;
	if (g_gameL4d2Dir[0]) {
		char pat[MAX_PATH]{};
		snprintf(pat, sizeof(pat), "%s\\cfg\\skeeto_*.cfg", g_gameL4d2Dir);
		WIN32_FIND_DATAA fd{};
		HANDLE h = FindFirstFileA(pat, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
				CfgOvAddPresetLeaf(fd.cFileName);
			} while (FindNextFileA(h, &fd) && g_cfgOvPresetCount < kCfgOvMaxPresets);
			FindClose(h);
		}
	}
	for (int i = 0; i + 1 < g_cfgOvPresetCount; ++i) {
		for (int j = i + 1; j < g_cfgOvPresetCount; ++j) {
			if (_stricmp(g_cfgOvPresets[j], g_cfgOvPresets[i]) < 0) {
				char tmp[kCfgOvIdMax]{};
				strncpy(tmp, g_cfgOvPresets[i], sizeof(tmp) - 1);
				strncpy(g_cfgOvPresets[i], g_cfgOvPresets[j], sizeof(g_cfgOvPresets[i]) - 1);
				strncpy(g_cfgOvPresets[j], tmp, sizeof(g_cfgOvPresets[j]) - 1);
			}
		}
	}
	int idx = CfgOvPresetIndexOf(g_cfgOverridePreset);
	if (idx < 0 && g_cfgOvPresetCount > 0)
		CfgOvSelectPreset(g_cfgOvPresets[0]);
	else if (idx >= 0)
		g_cfgOvPresetIdx = idx;
	else {
		g_cfgOverridePreset[0] = 0;
		g_cfgOvPresetIdx = -1;
	}
	g_cfgOvLoaded = false;
	g_cfgOvLineCount = 0;
	Log("cfg_override: scanned %d preset(s), current=%s",
		g_cfgOvPresetCount, g_cfgOverridePreset[0] ? g_cfgOverridePreset : "(none)");
}

// Menu preview only — raw file lines, no format filtering.
// On any open/read failure still mark loaded so the menu Paint path does not
// fopen every frame; Scan/SelectPreset clear g_cfgOvLoaded to retry.
static bool CfgOvLoadCurrent() {
	g_cfgOvLineCount = 0;
	g_cfgOvLoaded = false;
	if (!g_cfgOverridePreset[0]) return false;
	char path[MAX_PATH]{};
	if (!CfgOvDiskPath(path, sizeof(path), g_cfgOverridePreset)) return false;
	FILE* f = fopen(path, "rb");
	if (!f) {
		g_cfgOvLoaded = true;
		Log("cfg_override: read failed %s", path);
		return false;
	}
	char* text = (char*)malloc(kCfgOvMaxFileBytes + 1);
	if (!text) {
		fclose(f);
		g_cfgOvLoaded = true;
		return false;
	}
	const size_t rd = fread(text, 1, kCfgOvMaxFileBytes, f);
	fclose(f);
	text[rd] = 0;
	char* body = text;
	int size = (int)rd;
	if (size >= 3 && (unsigned char)body[0] == 0xEF
		&& (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) {
		body += 3;
		size -= 3;
	}
	int cursor = 0;
	while (cursor < size && g_cfgOvLineCount < kCfgOvMaxLines) {
		int lineStart = cursor;
		while (cursor < size && body[cursor] != '\n' && body[cursor] != '\r') ++cursor;
		const int lineLen = cursor - lineStart;
		if (cursor < size && body[cursor] == '\r') ++cursor;
		if (cursor < size && body[cursor] == '\n') ++cursor;
		if (lineLen <= 0) continue;
		const int copy = lineLen < (kCfgOvLineMax - 1) ? lineLen : (kCfgOvLineMax - 1);
		memcpy(g_cfgOvLines[g_cfgOvLineCount], body + lineStart, (size_t)copy);
		g_cfgOvLines[g_cfgOvLineCount][copy] = 0;
		++g_cfgOvLineCount;
	}
	free(text);
	g_cfgOvLoaded = true;
	Log("cfg_override: preview %s lines=%d", g_cfgOverridePreset, g_cfgOvLineCount);
	return true;
}

static void CfgOvUnlockExec() {
	static bool s_done = false;
	if (s_done || !g_cvar) return;
	// ClientCmd (vtable 7) ignores commands without FCVAR_CLIENTCMD_CAN_EXECUTE.
	// Console typing bypasses that filter — that is why manual `exec` worked.
	s_done = UnlockConCommand("exec", 0, kFCvarClientCmdCanExecute);
}

// ClientCmd("exec x") still filters each line inside the cfg the same way.
// autoexec / console typing do not. Unlock every first token so official cfg
// lines (l4n_cvar, aliases, plain cvars, ...) match console behavior.
static void CfgOvUnlockCommandsInFile(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return;
	char* text = (char*)malloc(kCfgOvMaxFileBytes + 1);
	if (!text) {
		fclose(f);
		return;
	}
	const size_t rd = fread(text, 1, kCfgOvMaxFileBytes, f);
	fclose(f);
	text[rd] = 0;
	char* body = text;
	int size = (int)rd;
	if (size >= 3 && (unsigned char)body[0] == 0xEF
		&& (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) {
		body += 3;
		size -= 3;
	}
	int cursor = 0;
	while (cursor < size) {
		int lineStart = cursor;
		while (cursor < size && body[cursor] != '\n' && body[cursor] != '\r') ++cursor;
		const int lineLen = cursor - lineStart;
		if (cursor < size && body[cursor] == '\r') ++cursor;
		if (cursor < size && body[cursor] == '\n') ++cursor;
		if (lineLen <= 0 || lineLen >= 240) continue;
		char line[256]{};
		memcpy(line, body + lineStart, (size_t)lineLen);
		line[lineLen] = 0;
		char* p = line;
		while (*p == ' ' || *p == '\t') ++p;
		if (!*p || *p == '#' || (*p == '/' && p[1] == '/')) continue;
		char name[64]{};
		int ni = 0;
		while (*p && *p != ' ' && *p != '\t' && ni < (int)sizeof(name) - 1)
			name[ni++] = *p++;
		name[ni] = 0;
		if (name[0])
			UnlockConCommand(name, 0, kFCvarClientCmdCanExecute);
	}
	free(text);
}

static void CfgOvFormatBaseline(void* var, char* out, int outN) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	int n = 0;
	float f = 0.f;
	if (CvarReadPair(var, &n, &f)) {
		if (f == f && fabsf(f - (float)n) < 0.0001f)
			snprintf(out, outN, "%d", n);
		else
			snprintf(out, outN, "%g", (double)f);
	}
}

static void CfgOvRestoreTouched() {
	for (int i = 0; i < g_cfgOvTouchedCount; ++i)
		CvarWriteValue(g_cfgOvTouched[i].name, g_cfgOvTouched[i].baseline);
	if (g_cfgOvTouchedCount > 0) {
		if (g_cfgOvApplyLogLeft > 0) {
			--g_cfgOvApplyLogLeft;
			Log("cfg_override: restored %d touched cvar(s)", g_cfgOvTouchedCount);
		}
	}
	g_cfgOvTouchedCount = 0;
}

// Track ConVar writes inside a cfg so chapter-edge can undo leftovers the
// engine did not reset (same-chapter switching stays additive on purpose).
static bool CfgOvExtractCvarName(char* line, char* nameOut, size_t nameN) {
	if (!line || !nameOut || nameN < 2) return false;
	while (*line == ' ' || *line == '\t') ++line;
	if (!*line || *line == '#' || (*line == '/' && line[1] == '/')) return false;
	char* tok0 = line;
	char* sp = line;
	while (*sp && *sp != ' ' && *sp != '\t') ++sp;
	const bool hasMore = (*sp != 0);
	if (hasMore) *sp++ = 0;
	while (*sp == ' ' || *sp == '\t') ++sp;
	const char* name = tok0;
	if (!_stricmp(tok0, "skt_cvar") || !_stricmp(tok0, "skeeto_cvar")) {
		if (!*sp) return false;
		name = sp;
		char* end = sp;
		while (*end && *end != ' ' && *end != '\t') ++end;
		*end = 0;
	} else if (!hasMore) {
		return false;
	}
	if (!name[0] || strlen(name) >= nameN) return false;
	if (!CvarFind(name)) return false;
	strncpy(nameOut, name, nameN - 1);
	nameOut[nameN - 1] = 0;
	return true;
}

static void CfgOvNoteTouchesFromFile(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return;
	char* text = (char*)malloc(kCfgOvMaxFileBytes + 1);
	if (!text) {
		fclose(f);
		return;
	}
	const size_t rd = fread(text, 1, kCfgOvMaxFileBytes, f);
	fclose(f);
	text[rd] = 0;
	char* body = text;
	int size = (int)rd;
	if (size >= 3 && (unsigned char)body[0] == 0xEF
		&& (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) {
		body += 3;
		size -= 3;
	}
	int cursor = 0;
	while (cursor < size && g_cfgOvTouchedCount < kCfgOvMaxTracked) {
		int lineStart = cursor;
		while (cursor < size && body[cursor] != '\n' && body[cursor] != '\r') ++cursor;
		const int lineLen = cursor - lineStart;
		if (cursor < size && body[cursor] == '\r') ++cursor;
		if (cursor < size && body[cursor] == '\n') ++cursor;
		if (lineLen <= 0 || lineLen >= 240) continue;
		char line[256]{};
		memcpy(line, body + lineStart, (size_t)lineLen);
		line[lineLen] = 0;
		char name[64]{};
		if (!CfgOvExtractCvarName(line, name, sizeof(name))) continue;
		bool exists = false;
		for (int i = 0; i < g_cfgOvTouchedCount; ++i) {
			if (!_stricmp(g_cfgOvTouched[i].name, name)) {
				exists = true;
				break;
			}
		}
		if (exists) continue;
		void* var = CvarFind(name);
		if (!var) continue;
		CfgOvTouch& t = g_cfgOvTouched[g_cfgOvTouchedCount];
		strncpy(t.name, name, sizeof(t.name) - 1);
		t.name[sizeof(t.name) - 1] = 0;
		CfgOvFormatBaseline(var, t.baseline, (int)sizeof(t.baseline));
		if (!t.baseline[0]) strncpy(t.baseline, "0", sizeof(t.baseline) - 1);
		++g_cfgOvTouchedCount;
	}
	free(text);
}

static void CfgOvApply(bool chapterEdge) {
	if (!g_optCfgOverride || !SkeetoFeaturesOn()) return;
	if (g_cfgOvApplying) return;
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	if (!g_cfgOverridePreset[0]) return;
	char path[MAX_PATH]{};
	if (!CfgOvDiskPath(path, sizeof(path), g_cfgOverridePreset)) return;
	if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
		if (g_cfgOvApplyLogLeft > 0) {
			--g_cfgOvApplyLogLeft;
			Log("cfg_override: missing %s", path);
		}
		return;
	}
	// Optional: undo ConVars written by earlier presets this session before
	// chapter exec. Default off — cvars that naturally survive chapters stay.
	if (chapterEdge && g_optCfgOverrideRestore)
		CfgOvRestoreTouched();
	if (g_optCfgOverrideRestore)
		CfgOvNoteTouchesFromFile(path);
	CfgOvUnlockExec();
	CfgOvUnlockCommandsInFile(path);
	char cmd[96]{};
	snprintf(cmd, sizeof(cmd), "exec %s", g_cfgOverridePreset);
	g_cfgOvApplying = true;
	EngClientCmd(cmd);
	g_cfgOvApplying = false;
	if (g_cfgOvApplyLogLeft > 0) {
		--g_cfgOvApplyLogLeft;
		Log("cfg_override: %s chapter=%d restore=%d touched=%d",
			cmd, chapterEdge ? 1 : 0, g_optCfgOverrideRestore ? 1 : 0, g_cfgOvTouchedCount);
	}
}

static bool CfgOvCycle(int delta, bool applyNow) {
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	if (g_cfgOvPresetCount <= 0) return false;
	int idx = g_cfgOvPresetIdx;
	if (idx < 0) idx = 0;
	else {
		idx += (delta >= 0) ? 1 : -1;
		if (idx < 0) idx = g_cfgOvPresetCount - 1;
		if (idx >= g_cfgOvPresetCount) idx = 0;
	}
	CfgOvSelectPreset(g_cfgOvPresets[idx]);
	CfgOvLoadCurrent();
	if (applyNow) {
		g_optCfgOverride = true;
		CfgOvApply(false);
	}
	return true;
}

static bool CfgOvSetById(const char* id, bool applyNow) {
	if (!id || !id[0]) return false;
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	char stem[kCfgOvIdMax]{};
	strncpy(stem, id, sizeof(stem) - 1);
	stem[sizeof(stem) - 1] = 0;
	size_t n = strlen(stem);
	if (n > 4 && !_stricmp(stem + n - 4, ".cfg"))
		stem[n - 4] = 0;
	int idx = CfgOvPresetIndexOf(stem);
	if (idx < 0) return false;
	CfgOvSelectPreset(g_cfgOvPresets[idx]);
	CfgOvLoadCurrent();
	if (applyNow) {
		g_optCfgOverride = true;
		CfgOvApply(false);
	}
	return true;
}

static void MainUiConsumeExpertPending();
static void MainUiQuickTestLoadoutLevelInit(const char* mapName);
static void MainUiQuickTestLoadoutPump();

// =============================================================================
// Local play extras (listen-host only) — SI HP bar / survivor model swap
// =============================================================================
// RecvTable / ClientClass → skeeto_engine_helpers.h
// Matches Necola SDK player_info_t layout (L4D2)
int FindOffset(RecvTable* table, const char* propName);
bool EntReadable(void* e);
// moved F2: void SurfEnsureHudFont();
// moved F2: void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text);
// moved F2: void SurfColor(int r, int g, int b, int a);
// moved F2: void SurfFill(int x0, int y0, int x1, int y1);
// moved F2: void SurfLine(int x0, int y0, int x1, int y1);
// moved F2: void SurfOutline(int x0, int y0, int x1, int y1);
// moved F2: unsigned long SurfAcquireVguiFont(int tall, int weight, int flags);
// moved F2: int SurfTextWFont(unsigned long font, const wchar_t* text);
bool MenuEnsureSurf();
bool MenuGdiNow() {
	return g_menuPaintDc && GetCurrentThreadId() == g_menuPaintTid;
}
// moved F2: bool SurfGetScreenSize(int* sw, int* sh);
void* EntGet(int i);
int EntHighestIndex();
void* EntNetworkable(int i);
const char* EntNetClassName(int i);
bool ClientUxIsPlayerPawnClass(const char* name);
void RefreshLocalUserId();
// moved F2: bool EngPlayerInfo(int ent, PlayerInfo* out);
bool VtProtectWrite(void** slot, void* neu, void** prevOut);

static constexpr int kSpawnVmt = 24;        // CBaseEntity::Spawn
static constexpr int kSetModelVmt = 27;

int g_offMaxHealth = -1;
int g_offSurvivorCharacter = -1;
int g_offSurvCharServer = -1;
static constexpr int kGlobalsPEdictsOff = 0x58;
static constexpr int kEdictStride = 0x10;
static constexpr int kEntEdictOff = 0x28;
static constexpr int kEngPrecacheModel = 5;
static constexpr int kEngIsModelPrecached = 9;
static constexpr int kEngServerCommand = 37;
static constexpr int kEngServerExecute = 38;
static constexpr int kEngWorldToScreenMatrix = 37;

static constexpr int kSiHpLimit = 1000000;
static int g_hpMax[65]{};
static int g_hpZc[65]{};
// Paint owns entity snapshots. Event/recv only publish per-slot life state.
static void* g_hpEntity[65]{};
static std::atomic_int g_hpLifeUid[65]{};
static std::atomic_uint g_hpLifeSpawn[65]{};
static std::atomic_bool g_hpLifeDead[65]{};
static unsigned g_hpSeenSpawn[65]{};
static int g_witchId[8]{};
static float g_witchFxPos[8][3]{};
static bool g_witchFxPosValid[8]{};
static int g_witchCur = 0;

int g_hpTrackEnt = 0;
static int g_hpTrackUid = 0; // player_death userid match (index alone is unreliable on death)
static void* g_hpTrackEntity = nullptr;
static unsigned g_hpTrackSpawn = 0;
static int g_hpTrackNow = 0;
static int g_hpTrackMax = 1;
static int g_hpTrackZc = 0;
DWORD g_hpTrackUntil = 0;
static wchar_t g_hpTrackName[32]{};
// Short SI attribution window opened by a fresh HP-drop aim check.
static int g_hpLocalSiEnt = 0;
static void* g_hpLocalSiEntity = nullptr;
static unsigned g_hpLocalSiGeneration = 0;
static DWORD g_hpLocalSiUntil = 0;
static wchar_t g_hpTipLine[160]{};
static DWORD g_hpTipUntil = 0;
// Remember last menu pick so idle→takeover can re-apply (engine restores old character).
static int g_charWantProp = -1;
static char g_charWantModel[96]{};
static wchar_t g_charWantName[24]{};
static DWORD g_charReapplyAt = 0;
static DWORD g_charReapplyAt2 = 0;
static std::atomic_int g_charCommandPending{ -1 }; // -1=none, 0..7=character, 8=open picker

struct LocalPlayCharPick {
	int prop;
	const char* setting;
	const char* model;
	const wchar_t* name;
};

static const LocalPlayCharPick kLocalPlayChars[] = {
	{ 0, "nick",     "models/survivors/survivor_gambler.mdl",   L"Nick" },
	{ 1, "rochelle", "models/survivors/survivor_producer.mdl",  L"Rochelle" },
	{ 2, "coach",    "models/survivors/survivor_coach.mdl",     L"Coach" },
	{ 3, "ellis",    "models/survivors/survivor_mechanic.mdl",  L"Ellis" },
	{ 4, "bill",     "models/survivors/survivor_namvet.mdl",    L"Bill" },
	{ 5, "zoey",     "models/survivors/survivor_teenangst.mdl", L"Zoey" },
	{ 6, "francis",  "models/survivors/survivor_biker.mdl",     L"Francis" },
	{ 7, "louis",    "models/survivors/survivor_manager.mdl",   L"Louis" },
};

static bool LocalPlayOptsWanted() {
	return g_optLocalCharChange;
}

static void LocalPlayHpShow(const wchar_t* text);

static void LocalPlayResolveClientProps() {
	if (g_offMaxHealth >= 0 && g_offSurvivorCharacter >= 0)
		return;
	void* bc = GetIface("client.dll", "VClient016");
	if (!bc) return;
	using Fn = ClientClass*(__thiscall*)(void*);
	auto getCc = (Fn)VGet(bc, 7);
	if (!getCc || !IsExec((void*)getCc)) return;
	for (auto* cc = getCc(bc); cc; cc = cc->next) {
		if (!cc->name || !cc->table) continue;
		if (!strcmp(cc->name, "CTerrorPlayer")) {
			if (g_offMaxHealth < 0) g_offMaxHealth = FindOffset(cc->table, "m_iMaxHealth");
			if (g_offSurvivorCharacter < 0)
				g_offSurvivorCharacter = FindOffset(cc->table, "m_survivorCharacter");
		}
	}
	static bool s_logged = false;
	if (!s_logged) {
		s_logged = true;
		Log("localplay: props maxhp=%d zclass=%d hp=%d survChar=%d",
			g_offMaxHealth, g_offZombieClass, g_offHealth, g_offSurvivorCharacter);
	}
}

static bool BotNameHasCustomValue() {
	if (!g_optClientBotNames) return false;
	for (int i = 0; i < kBotNameCount; ++i)
		if (g_clientBotNamesUtf8[i][0]) return true;
	return false;
}

// L4D2 client.dll maps survivor characters to these localization tokens, then
// calls VGUI_Localize005::Find through vtable slot 2 for stock teammate panels.
// Intercepting the read is safer than mutating vgui2's owned localization table.
static constexpr int kBotNameLocalizeFindVmt = 2;

static int BotNameRoleFromLocalizeToken(const char* token) {
	if (!token || !token[0]) return -1;
	if (token[0] == '#') ++token;
	for (int i = 0; i < kBotNameCount; ++i)
		if (!_stricmp(token, kBotNameDefs[i].localizeToken)) return i;
	return -1;
}

static wchar_t* __fastcall Hooked_BotNameLocalizeFind(void* ecx, void*, const char* token) {
	wchar_t* original = g_origBotNameLocalizeFind
		? g_origBotNameLocalizeFind(ecx, token) : nullptr;
	if (!g_botNameRuntimeActive || !g_optClientBotNames) return original;
	const int role = BotNameRoleFromLocalizeToken(token);
	if (role < 0 || !g_clientBotNames[role][0]) return original;
	// client.dll itself only takes this localization-token branch for survivor
	// BOT names. Human teammate panels take the network player-name branch.
	g_botNameLocalizeHitMask.fetch_or(1u << role, std::memory_order_relaxed);
	return g_clientBotNames[role];
}

static bool BotNameEnsureLocalizeHook() {
	if (g_botNameLocalizeVtable && g_origBotNameLocalizeFind
		&& PtrCommitted(g_botNameLocalizeVtable))
		return true; // installed, or another compatible module chained after us
	const DWORD now = GetTickCount();
	if (g_botNameHookRetryAt && (LONG)(now - g_botNameHookRetryAt) < 0)
		return false;
	g_botNameHookRetryAt = now + 1000u;
	void* localize = GetIface("vgui2.dll", "VGUI_Localize005");
	if (!localize || !IfaceAlive(localize)) return false;
	void** vt = *(void***)localize;
	if (!vt || !PtrCommitted(&vt[kBotNameLocalizeFindVmt])) return false;
	if (g_botNameLocalizeVtable || g_origBotNameLocalizeFind) return false;
	void* original = vt[kBotNameLocalizeFindVmt];
	if (!original || !IsExec(original) || original == (void*)&Hooked_BotNameLocalizeFind)
		return false;
	void* previous = nullptr;
	if (!VtProtectWrite(&vt[kBotNameLocalizeFindVmt],
		(void*)&Hooked_BotNameLocalizeFind, &previous)) return false;
	if (!previous || !IsExec(previous) || previous == (void*)&Hooked_BotNameLocalizeFind) {
		VtProtectWrite(&vt[kBotNameLocalizeFindVmt], original, nullptr);
		return false;
	}
	g_botNameLocalizeVtable = vt;
	g_origBotNameLocalizeFind = (BotNameLocalizeFindFn)previous;
	g_botNameHookRetryAt = 0;
	Log("bot names: VGUI_Localize005::Find hook installed orig=%p slot=%d",
		previous, kBotNameLocalizeFindVmt);
	return true;
}

static void BotNameRuntimeStop() {
	g_botNameLocalizeHitMask.store(0, std::memory_order_relaxed);
	g_botNameReportedHitMask = 0;
	g_botNameHookRetryAt = 0;
	bool restored = false;
	if (g_botNameLocalizeVtable && g_origBotNameLocalizeFind) {
		void** slot = &g_botNameLocalizeVtable[kBotNameLocalizeFindVmt];
		if (PtrCommitted(slot) && *slot == (void*)&Hooked_BotNameLocalizeFind)
			restored = VtProtectWrite(slot, (void*)g_origBotNameLocalizeFind, nullptr);
	}
	// If another platform chained after us, its original still points at our
	// transparent callback. Keep the trampoline valid instead of breaking it.
	if (restored || !g_botNameLocalizeVtable || !PtrCommitted(g_botNameLocalizeVtable)) {
		g_botNameLocalizeVtable = nullptr;
		g_origBotNameLocalizeFind = nullptr;
	}
	Log("bot names: runtime stopped restored=%d chained=%d", restored ? 1 : 0,
		g_origBotNameLocalizeFind ? 1 : 0);
}

static void BotNameRuntimePump() {
	const bool wanted = BotNameHasCustomValue();
	if (!wanted) {
		if (g_botNameRuntimeActive) {
			g_botNameRuntimeActive = false;
			BotNameRuntimeStop();
		}
		return;
	}
	if (!g_botNameRuntimeActive) g_botNameRuntimeActive = true;
	if (!BotNameEnsureLocalizeHook()) return;
	const uint32_t hits = g_botNameLocalizeHitMask.load(std::memory_order_relaxed);
	if (hits != g_botNameReportedHitMask) {
		g_botNameReportedHitMask = hits;
		Log("bot names: stock localization replacement hit mask=0x%02X", hits);
	}
}

static void* LocalPlayGetGlobals() {
	void* pim = GetIface("server.dll", "PlayerInfoManager002");
	if (!pim || !IfaceAlive(pim)) return nullptr;
	using Fn = void*(__thiscall*)(void*);
	auto fn = (Fn)VGet(pim, 1);
	if (!fn || !IsExec((void*)fn)) return nullptr;
	return fn(pim);
}

static void* LocalPlayServerGameEnts() {
	void* sge = GetIface("server.dll", "ServerGameEnts001");
	return (sge && IfaceAlive(sge)) ? sge : nullptr;
}

static void* LocalPlayEdictToEntity(void* edict) {
	if (!edict || !PtrCommitted(edict)) return nullptr;
	void* sge = LocalPlayServerGameEnts();
	if (!sge) return nullptr;
	using Fn = void*(__thiscall*)(void*, void*);
	auto fn = (Fn)VGet(sge, 4); // EdictToBaseEntity
	if (!fn || !IsExec((void*)fn)) return nullptr;
	void* ent = fn(sge, edict);
	return (ent && PtrCommitted(ent)) ? ent : nullptr;
}

static void* LocalPlayEntityToEdict(void* ent) {
	if (!ent || !PtrCommitted(ent)) return nullptr;
	void* sge = LocalPlayServerGameEnts();
	if (!sge) return nullptr;
	using Fn = void*(__thiscall*)(void*, void*);
	auto fn = (Fn)VGet(sge, 3); // BaseEntityToEdict
	if (!fn || !IsExec((void*)fn)) return nullptr;
	void* ed = fn(sge, ent);
	return (ed && PtrCommitted(ed)) ? ed : nullptr;
}

// Listen-host server player only. Never guess stride/offset — that corrupted Charger AI.
static void* LocalPlayServerPlayer(int idx) {
	if (idx < 1 || idx > 64) return nullptr;
	uint8_t* g = (uint8_t*)LocalPlayGetGlobals();
	if (!g || !PtrCommitted(g + kGlobalsPEdictsOff + 4)) return nullptr;
	uint8_t* arr = *(uint8_t**)(g + kGlobalsPEdictsOff);
	if (!arr || !PtrCommitted(arr)) {
		static bool once = false;
		if (!once) { once = true; Log("localplay: pEdicts null @+0x%X", kGlobalsPEdictsOff); }
		return nullptr;
	}
	void* ed = arr + idx * kEdictStride;
	if (!PtrCommitted(ed)) return nullptr;
	void* ent = LocalPlayEdictToEntity(ed);
	if (!ent) return nullptr;
	// Cross-check: entity's edict pointer and BaseEntityToEdict must match.
	void* edFromEnt = nullptr;
	if (PtrCommitted((uint8_t*)ent + kEntEdictOff))
		edFromEnt = *(void**)((uint8_t*)ent + kEntEdictOff);
	void* edRound = LocalPlayEntityToEdict(ent);
	if (edFromEnt != ed && edRound != ed) {
		static int s_bad = 0;
		if (s_bad++ < 5)
			Log("localplay: server player reject idx=%d ed=%p ent=%p fromEnt=%p round=%p",
				idx, ed, ent, edFromEnt, edRound);
		return nullptr;
	}
	void** vt = *(void***)ent;
	if (!vt || !IsExec(vt[kSpawnVmt]) || !IsExec(vt[kSetModelVmt]))
		return nullptr;
	static bool s_ok = false;
	if (!s_ok) {
		s_ok = true;
		Log("localplay: server player ok idx=%d ent=%p pEdicts=%p stride=%d",
			idx, ent, (void*)arr, kEdictStride);
	}
	return ent;
}

static void* LocalPlayEngineServer() {
	void* es = GetIface("engine.dll", "VEngineServer022");
	if (!es) es = GetIface("engine.dll", "VEngineServer021");
	return (es && IfaceAlive(es)) ? es : nullptr;
}


static bool LocalPlayIsModelPrecached(const char* model) {
	if (!model || !model[0]) return false;
	void* es = LocalPlayEngineServer();
	if (!es) return false;
	using Fn = bool(__thiscall*)(void*, const char*);
	auto fn = (Fn)VGet(es, kEngIsModelPrecached);
	if (!fn || !IsExec((void*)fn)) return false;
	return fn(es, model);
}

static bool LocalPlayPrecacheModel(const char* model) {
	if (!model || !model[0]) return false;
	void* es = LocalPlayEngineServer();
	if (!es) return false;
	if (LocalPlayIsModelPrecached(model)) return true;
	using Fn = int(__thiscall*)(void*, const char*, bool);
	auto fn = (Fn)VGet(es, kEngPrecacheModel);
	if (!fn || !IsExec((void*)fn)) return false;
	const int idx = fn(es, model, false);
	Log("localplay: PrecacheModel '%s' -> %d", model, idx);
	return idx > 0 || LocalPlayIsModelPrecached(model);
}

void LocalPlayPrecacheAllSurvivors(const char* why) {
	if (!g_optLocalCharChange) return;
	static const char* kModels[] = {
		"models/survivors/survivor_gambler.mdl",
		"models/survivors/survivor_producer.mdl",
		"models/survivors/survivor_coach.mdl",
		"models/survivors/survivor_mechanic.mdl",
		"models/survivors/survivor_namvet.mdl",
		"models/survivors/survivor_teenangst.mdl",
		"models/survivors/survivor_biker.mdl",
		"models/survivors/survivor_manager.mdl",
	};
	static bool s_doneThisMap = false;
	static DWORD s_lastTry = 0;
	const DWORD now = GetTickCount();
	// Once per map is enough; IsModelPrecached still costs if we spam every Listen pump.
	if (s_doneThisMap && why && strcmp(why, "force") != 0 && strcmp(why, "char-menu") != 0)
		return;
	if (why && strcmp(why, "levelinit") == 0)
		s_doneThisMap = false;
	if (now - s_lastTry < 500 && why && strcmp(why, "force") != 0)
		return;
	s_lastTry = now;
	ListenLocalCvarWriteInt("precache_all_survivors", 1);
	int ok = 0, did = 0;
	for (int i = 0; i < 8; ++i) {
		if (LocalPlayIsModelPrecached(kModels[i])) { ++ok; continue; }
		if (LocalPlayPrecacheModel(kModels[i])) { ++ok; ++did; }
	}
	if (ok >= 8) s_doneThisMap = true;
	Log("localplay: survivor precache (%s) ok=%d/8 newly=%d", why ? why : "?", ok, did);
}

static void LocalPlayRememberChar(int prop, const char* model, const wchar_t* name) {
	g_charWantProp = prop;
	g_charWantModel[0] = 0;
	g_charWantName[0] = 0;
	if (model && model[0])
		strncpy_s(g_charWantModel, model, _TRUNCATE);
	if (name && name[0])
		wcsncpy_s(g_charWantName, name, _TRUNCATE);
}

static void LocalPlayScheduleCharReapply() {
	const DWORD now = GetTickCount();
	g_charReapplyAt = now + 80;
	g_charReapplyAt2 = now + 450;
}

// Apply to a survivor player index (local human or the idle bot that replaced them).
static bool LocalPlayChangeSurvivorAt(int idx, int prop, const char* model, const wchar_t* name, bool tip) {
	if (!ListenDetectHost()) return false;
	if (!g_optLocalCharChange) {
		if (tip) LocalPlayHpShow(UiText(UiId::Text_2823cc4e, L"换人物未开启（本地服页先打开开关）"));
		return false;
	}
	LocalPlayResolveClientProps();
	if (idx < 1) {
		Log("localplay: change survivor bad idx");
		return false;
	}
	void* ce = EntGet(idx);
	if (!EntReadable(ce) || g_offTeam < 0 || *(int*)((uint8_t*)ce + g_offTeam) != 2) {
		Log("localplay: change survivor needs survivor team idx=%d", idx);
		if (tip) LocalPlayHpShow(UiText(UiId::Text_eacb30f9, L"换人物失败：需要生还者"));
		return false;
	}
	// Windows: Zoey prop index crashes — use Rochelle prop with Zoey model (plugin default).
	int useProp = prop;
	if (prop == 5) useProp = 1; // ZOEY -> ROCHELLE prop

	void* se = LocalPlayServerPlayer(idx);
	if (!se) {
		Log("localplay: change survivor no server ent idx=%d", idx);
		if (tip) LocalPlayHpShow(UiText(UiId::Text_f934ffe3, L"换人物失败：找不到服务器实体"));
		return false;
	}

	// Client RecvProp offset works on CLIENT entity only (arms/icon prediction).
	if (g_offSurvivorCharacter >= 0 && g_offSurvivorCharacter <= 0x4000) {
		int* cslot = (int*)((uint8_t*)ce + g_offSurvivorCharacter);
		if (PtrCommitted(cslot)) {
			const int clientCur = *cslot;
			*cslot = useProp;
			// Find matching field on SERVER entity (same value 0–7).
			if (g_offSurvCharServer < 0 && clientCur >= 0 && clientCur <= 7) {
				int best = -1, bestDist = 0x7fffffff;
				for (int off = 0x800; off < 0x4800; off += 4) {
					int* p = (int*)((uint8_t*)se + off);
					if (!PtrCommitted(p)) continue;
					if (*p != clientCur) continue;
					int d = off - g_offSurvivorCharacter;
					if (d < 0) d = -d;
					if (d < bestDist) { bestDist = d; best = off; }
				}
				if (best >= 0) {
					g_offSurvCharServer = best;
					Log("localplay: server survChar off=%d (clientRecv=%d cur=%d)",
						best, g_offSurvivorCharacter, clientCur);
				} else {
					Log("localplay: server survChar scan miss clientCur=%d", clientCur);
				}
			}
		}
	}
	if (g_offSurvCharServer >= 0) {
		int* sslot = (int*)((uint8_t*)se + g_offSurvCharServer);
		if (PtrCommitted(sslot))
			*sslot = useProp;
	}

	if (model && model[0]) {
		if (!LocalPlayPrecacheModel(model)) {
			Log("localplay: model not precached '%s'", model);
			if (tip) LocalPlayHpShow(UiText(UiId::Text_9a80a557, L"换人物失败：模型未预缓存（关功能重进图后再开）"));
			return false;
		}
		using SetModelFn = void(__thiscall*)(void*, const char*);
		auto sm = (SetModelFn)VGet(se, kSetModelVmt);
		if (sm && IsExec((void*)sm))
			sm(se, model);
		else {
			Log("localplay: SetModel missing vmt=%d", kSetModelVmt);
			if (tip) LocalPlayHpShow(UiText(UiId::Text_93ccfd7d, L"换人物失败：SetModel不可用"));
			return false;
		}
	}
	Log("localplay: survivor idx=%d -> prop=%d/%d model=%s se=%p soff=%d",
		idx, prop, useProp, model ? model : "?", se, g_offSurvCharServer);
	if (tip && name && name[0]) {
		wchar_t tipBuf[96]{};
		swprintf_s(tipBuf, 96, UiText(UiId::Text_3f0ac02e, L"已切换人物：%s"), name);
		LocalPlayHpShow(tipBuf);
	}
	return true;
}

static void LocalPlayChangeSurvivor(int prop, const char* model, const wchar_t* name) {
	LocalPlayRememberChar(prop, model, name);
	LocalPlayChangeSurvivorAt(EngLocal(), prop, model, name, true);
}

static int LocalPlayCharacterFromToken(const char* token) {
	if (!token || !token[0]) return -1;
	for (int i = 0; i < (int)(sizeof(kLocalPlayChars) / sizeof(kLocalPlayChars[0])); ++i) {
		if (!_stricmp(token, kLocalPlayChars[i].setting)) return i;
	}
	if (!_stricmp(token, "n")) return 0;
	if (!_stricmp(token, "r")) return 1;
	if (!_stricmp(token, "c")) return 2;
	if (!_stricmp(token, "e")) return 3;
	if (!_stricmp(token, "b")) return 4;
	if (!_stricmp(token, "z")) return 5;
	if (!_stricmp(token, "f")) return 6;
	if (!_stricmp(token, "l")) return 7;
	return -1;
}

static void LocalPlayQueueCharacter(int character) {
	if (!g_optLocalCharChange || character < 0 || character > 8) return;
	g_charCommandPending.store(character, std::memory_order_release);
}

static void LocalPlayOnPlayerSay(void* ev) {
	if (!ev || !g_optLocalCharChange) return;
	const int userId = EvInt(ev, "userid", 0);
	if (userId <= 0 || g_localUserId <= 0 || userId != g_localUserId) return;
	const char* text = EvStr(ev, "text", "");
	if (!text || text[0] != '!') return;
	if (!_stricmp(text, "!csm")) {
		LocalPlayQueueCharacter(8);
		return;
	}
	if (text[1] && !text[2])
		LocalPlayQueueCharacter(LocalPlayCharacterFromToken(text + 1));
}

static void LocalPlayPumpCharacterCommand() {
	const int character = g_charCommandPending.exchange(-1, std::memory_order_acq_rel);
	if (character < 0) return;
	if (!g_optLocalCharChange || !ListenDetectHost() || !EngInGame()) return;
	if (character == 8) {
		MenuReturnReset();
		g_menuVisible = true;
		g_menuPage = kMenuPageLocalCharacterHub;
		g_menuSub = 0;
		MenuMarkDirty();
		EngClientCmd("play buttons/button14");
		return;
	}
	if (character >= (int)(sizeof(kLocalPlayChars) / sizeof(kLocalPlayChars[0]))) return;
	const LocalPlayCharPick& pick = kLocalPlayChars[character];
	LocalPlayChangeSurvivor(pick.prop, pick.model, pick.name);
}

static void LocalPlayTickCharPersist() {
	if (!g_optLocalCharChange || g_charWantProp < 0 || !g_charWantModel[0]) return;
	if (!g_listenHost.load(std::memory_order_relaxed) || !EngInGame()) return;
	const DWORD now = GetTickCount();
	auto fire = [&](DWORD* slot) {
		if (!*slot || now < *slot) return;
		*slot = 0;
		const int local = EngLocal();
		if (local < 1) return;
		void* ce = EntGet(local);
		// Don't touch while idle/spectating — avoids hitching go_afk / takeover.
		if (!EntReadable(ce) || g_offTeam < 0 || *(int*)((uint8_t*)ce + g_offTeam) != 2)
			return;
		LocalPlayChangeSurvivorAt(local, g_charWantProp, g_charWantModel, nullptr, false);
	};
	fire(&g_charReapplyAt);
	fire(&g_charReapplyAt2);
}

static void LocalPlayOnCharBotSwap(void* ev, bool playerTookBot) {
	if (!ev || !g_optLocalCharChange || g_charWantProp < 0 || !g_charWantModel[0]) return;
	if (!g_listenHost.load(std::memory_order_relaxed)) return;
	RefreshLocalUserId();
	const int playerUid = EvInt(ev, "player");
	if (g_localUserId > 0 && playerUid > 0 && playerUid != g_localUserId)
		return;
	// Idle (player_bot_replace): do NOT SetModel here — that hitch made go_afk feel sluggish.
	// Takeover (bot_player_replace): engine restores stock character — re-apply after settle.
	if (playerTookBot) {
		LocalPlayScheduleCharReapply();
		Log("localplay: bot_player_replace -> reapply char prop=%d", g_charWantProp);
	}
}

static void LocalPlayClearHpTrack();

void LocalPlayResetHpLives() {
	memset(g_hpMax, 0, sizeof(g_hpMax));
	memset(g_hpEntity, 0, sizeof(g_hpEntity));
	memset(g_hpSeenSpawn, 0, sizeof(g_hpSeenSpawn));
	for (int i = 1; i <= 64; ++i) {
		g_hpLifeUid[i].store(0, std::memory_order_relaxed);
		g_hpLifeSpawn[i].store(0, std::memory_order_relaxed);
		g_hpLifeDead[i].store(false, std::memory_order_relaxed);
	}
	memset(g_hpZc, 0, sizeof(g_hpZc));
	LocalPlayClearHpTrack();
	g_hpLocalSiEnt = 0;
	g_hpLocalSiEntity = nullptr;
	g_hpLocalSiGeneration = 0;
	g_hpLocalSiUntil = 0;
}

static void LocalPlayOnRoundBoundary(bool start) {
	if (start) {
		LocalPlayResetHpLives();
		memset(g_witchId, 0, sizeof(g_witchId));
		memset(g_witchFxPosValid, 0, sizeof(g_witchFxPosValid));
		g_witchCur = 0;
	}
	StaggerHudClear();
	WorldTankPredictClear();
}

static void LocalPlayHpShow(const wchar_t* text) {
	if (!text || !text[0]) return;
	wcsncpy(g_hpTipLine, text, 159);
	g_hpTipLine[159] = 0;
	g_hpTipUntil = GetTickCount() + 2200;
}

static void LocalPlayBuildGauge(int nowHp, int maxHp, const wchar_t* name) {
	if (maxHp < 1) maxHp = 1;
	if (nowHp < 0) nowHp = 0;
	g_hpTrackNow = nowHp;
	g_hpTrackMax = maxHp;
	g_hpTrackUntil = GetTickCount() + 3500;
	wcsncpy(g_hpTrackName, name ? name : UiText(UiId::Text_b1024cf3, L"特感"), 31);
	g_hpTrackName[31] = 0;
}

static void LocalPlayClearHpTrack() {
	g_hpTrackUntil = 0;
	g_hpTrackEnt = 0;
	g_hpTrackUid = 0;
	g_hpTrackEntity = nullptr;
	g_hpTrackSpawn = 0;
	g_hpTrackNow = 0;
}

static void LocalPlayMarkLocalSi(int ent, void* entity, unsigned generation) {
	if (ent <= 0) return;
	g_hpLocalSiEnt = ent;
	g_hpLocalSiEntity = entity;
	g_hpLocalSiGeneration = generation;
	g_hpLocalSiUntil = GetTickCount() + 400;
}

static void LocalPlayMarkSiDead(int uid, int ent) {
	if (ent < 1 || ent > 64) return;
	if (uid > 0 && g_hpLifeUid[ent].load(std::memory_order_relaxed) != uid) return;
	g_hpLifeDead[ent].store(true, std::memory_order_release);
	if (ent == g_hpTrackEnt) LocalPlayClearHpTrack();
}

static void LocalPlayOnHpLifeEvent(void* ev, bool spawn) {
	if (!g_optClientInfectedHp || !ev) return;
	const int uid = EvInt(ev, "userid");
	if (uid <= 0) return;
	// A first-hit kill may arrive before Paint has opened any bar for this slot.
	// Use the explicit death field only; never resolve an entity in this callback.
	if (!spawn) {
		const int ent = EvInt(ev, "entityid");
		if (ent >= 1 && ent <= 64) {
			int empty = 0;
			g_hpLifeUid[ent].compare_exchange_strong(empty, uid, std::memory_order_release);
		}
	}
	// At most 64 cached player slots, only on spawn/death; no engine lookup here.
	for (int i = 1; i <= 64; ++i) {
		if (g_hpLifeUid[i].load(std::memory_order_relaxed) != uid) continue;
		g_hpLifeDead[i].store(!spawn, std::memory_order_release);
		if (spawn) g_hpLifeSpawn[i].fetch_add(1, std::memory_order_release);
	}
}

bool LocalPlayEntIsDead(void* ent) {
	if (!ent) return true;
	if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
		// m_lifeState: 0=alive, 1=dying, 2=dead (byte on L4D2)
		if (*(uint8_t*)((uint8_t*)ent + g_offLifeState) != 0) return true;
	}
	if (g_offHealth >= 0 && g_offHealth <= 0x4000) {
		const int hp = *(int*)((uint8_t*)ent + g_offHealth);
		if (hp <= 0) return true;
	}
	return false;
}

static bool LocalPlayHpEntIsDead(void* ent) {
	if (LocalPlayEntIsDead(ent)) return true;
	// Tank's dying animation uses incapacitated HP before final player_death.
	return g_offZombieClass >= 0 && g_offZombieClass <= 0x4000
		&& *(int*)((uint8_t*)ent + g_offZombieClass) == 8
		&& g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000
		&& *(uint8_t*)((uint8_t*)ent + g_offIsIncapacitated) != 0;
}

float LocalPlayHeadLift(int zc) {
	switch (zc) {
	case 1: return 68.f;
	case 2: return 58.f;
	case 3: return 44.f;
	case 4: return 54.f;
	case 5: return 34.f;
	case 6: return 70.f;
	case 8: return 82.f;
	default: return 60.f;
	}
}


static void LocalPlayNotifySiHp(void* ent, int objectId, int newHp, int userid) {
	if (!g_optClientInfectedHp) return;
	if (!ent || objectId < 1 || objectId > 64) return;
	LocalPlayResolveClientProps();
	if (newHp < 0) newHp = 0;
	if (newHp > kSiHpLimit || userid <= 0) return;
	const int oldUid = g_hpLifeUid[objectId].load(std::memory_order_relaxed);
	if (oldUid != userid) {
		g_hpLifeDead[objectId].store(false, std::memory_order_relaxed);
		g_hpLifeUid[objectId].store(userid, std::memory_order_release);
	}
	const unsigned spawn = g_hpLifeSpawn[objectId].load(std::memory_order_acquire);
	if (oldUid != userid || g_hpEntity[objectId] != ent || g_hpSeenSpawn[objectId] != spawn) {
		g_hpEntity[objectId] = ent;
		g_hpSeenSpawn[objectId] = spawn;
		g_hpMax[objectId] = 0;
		g_hpZc[objectId] = 0;
		if (g_hpTrackEnt == objectId) LocalPlayClearHpTrack();
	}
	// A corpse health reset is not a new life. Only spawn/user identity clears death.
	if (g_hpLifeDead[objectId].load(std::memory_order_acquire)) return;
	if (newHp <= 0 || LocalPlayHpEntIsDead(ent)) {
		LocalPlayMarkSiDead(userid, objectId);
		return;
	}
	// Several queued drops may be older than this Paint's snapshot. Never let an
	// older, larger sample refill the gauge or falsely latch a living SI as dead.
	if (g_offHealth >= 0 && g_offHealth <= 0x4000) {
		const int currentHp = *(int*)((uint8_t*)ent + g_offHealth);
		if (currentHp > 0 && currentHp <= kSiHpLimit && currentHp < newHp) newHp = currentHp;
	}
	// Apply the refill guard before BuildGauge can overwrite the previous value.
	// A positive increase alone may be a server heal; it is not proof of death.
	if (g_hpTrackEnt == objectId && g_hpTrackNow > 0 && newHp > g_hpTrackNow) {
		LocalPlayClearHpTrack();
		return;
	}
	const int zc = (g_offZombieClass >= 0) ? *(int*)((uint8_t*)ent + g_offZombieClass) : 0;
	if (g_hpZc[objectId] != zc) {
		g_hpZc[objectId] = zc;
		g_hpMax[objectId] = 0;
	}
	int entMax = (g_offMaxHealth >= 0) ? *(int*)((uint8_t*)ent + g_offMaxHealth) : 0;
	if (entMax < 1 || entMax > kSiHpLimit) entMax = 0;
	if (entMax >= 1)
		g_hpMax[objectId] = entMax;
	else if (newHp > g_hpMax[objectId])
		g_hpMax[objectId] = newHp;
	if (g_hpMax[objectId] < 1)
		g_hpMax[objectId] = newHp > 0 ? newHp : 1;
	if (newHp > g_hpMax[objectId])
		g_hpMax[objectId] = newHp;
	static constexpr UiTextList<9> kZcName = {{
		{UiId::Text_b1024cf3, L"特感"},
		{UiId::Count, L"Smoker"},
		{UiId::Count, L"Boomer"},
		{UiId::Count, L"Hunter"},
		{UiId::Count, L"Spitter"},
		{UiId::Count, L"Jockey"},
		{UiId::Count, L"Charger"},
		{UiId::Count, L"Witch"},
		{UiId::Count, L"Tank"}
	}};
	const wchar_t* name = (zc >= 0 && zc <= 8) ? kZcName[zc] : UiText(UiId::Text_b1024cf3, L"特感");
	g_hpTrackEnt = objectId;
	g_hpTrackUid = userid;
	g_hpTrackEntity = ent;
	g_hpTrackSpawn = spawn;
	g_hpTrackZc = zc;
	LocalPlayBuildGauge(newHp, g_hpMax[objectId], name);
}

static bool WitchFxCacheOrigin(int slot, int id) {
	if (slot < 0 || slot >= 8 || id <= 0 || g_offOriginCommon < 0 || g_offOriginCommon > 0x4000)
		return false;
	void* e = EntGet(id);
	if (!EntReadable(e)) return false;
	float* o = (float*)((uint8_t*)e + g_offOriginCommon);
	if (!PtrCommitted(o) || !(o[0] == o[0]) || !(o[1] == o[1]) || !(o[2] == o[2])) return false;
	g_witchFxPos[slot][0] = o[0];
	g_witchFxPos[slot][1] = o[1];
	g_witchFxPos[slot][2] = o[2] + 40.f;
	g_witchFxPosValid[slot] = true;
	return true;
}

static int LocalPlayEnsureWitchSlot(int id) {
	if (id <= 0) return -1;
	for (int i = 0; i < 8; ++i) {
		if (g_witchId[i] == id)
			return i;
	}
	int slot = -1;
	for (int i = 0; i < 8; ++i) {
		if (g_witchId[i] <= 0) {
			slot = i;
			break;
		}
	}
	if (slot < 0) {
		slot = g_witchCur;
		g_witchCur = (g_witchCur + 1) % 8;
	}
	g_witchId[slot] = id;
	g_witchFxPosValid[slot] = false;
	WitchFxCacheOrigin(slot, id);
	return slot;
}

static void LocalPlayOnWitchSpawn(void* ev) {
	if (!g_optKillFx || !ev) return;
	int id = EvInt(ev, "witchid");
	if (id <= 0) id = EvInt(ev, "entityid");
	if (id <= 0) return;
	LocalPlayEnsureWitchSlot(id);
}


static void LocalPlayOnWitchKilled(void* ev) {
	if (!ev) return;
	const int id = EvInt(ev, "witchid");
	for (int i = 0; i < 8; ++i) {
		if (g_witchId[i] == id) {
			g_witchId[i] = 0;
			g_witchFxPosValid[i] = false;
		}
	}
}

static void LocalPlayPaint() {
	if (!g_optClientInfectedHp && !(g_hpTipUntil && g_hpTipLine[0])) return;
	if (g_menuVisible && !g_menuParked) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	SurfEnsureHudFont();
	if (!g_hudFont) return;

	int sw = 0, sh = 0;
	using SzFn = void(__thiscall*)(void*, int*, int*);
	static SzFn s_getSz = nullptr;
	if (!s_getSz) {
		s_getSz = (SzFn)VGet(g_surf, 35);
		if (!s_getSz || !IsExec((void*)s_getSz)) {
			s_getSz = nullptr;
			return;
		}
	}
	s_getSz(g_surf, &sw, &sh);
	if (sw < 80 || sh < 80) return;

	if (g_hpTipUntil && GetTickCount() <= g_hpTipUntil && g_hpTipLine[0]) {
		const int tw = SurfTextWFont(g_hudFont, g_hpTipLine);
		if (tw > 0 && tw < sw)
			SurfTextAt(g_hudFont, (sw - tw) / 2, 56, RGB(180, 255, 180), g_hpTipLine);
	}

	if (!g_optClientInfectedHp) return;
	if (!g_hpTrackUntil || GetTickCount() > g_hpTrackUntil) {
		if (g_hpTrackUntil && GetTickCount() > g_hpTrackUntil)
			LocalPlayClearHpTrack();
		return;
	}

	float world[3]{};
	bool have = false;
	if (g_hpTrackEnt >= 1 && g_hpTrackEnt <= 64 && g_offOrigin >= 0 && g_offOrigin <= 0x4000) {
		void* e = EntGet(g_hpTrackEnt);
		if (!EntReadable(e) || e != g_hpTrackEntity
			|| g_hpLifeUid[g_hpTrackEnt].load(std::memory_order_relaxed) != g_hpTrackUid
			|| g_hpLifeSpawn[g_hpTrackEnt].load(std::memory_order_acquire) != g_hpTrackSpawn) {
			LocalPlayClearHpTrack();
			return;
		}
		if (g_hpLifeDead[g_hpTrackEnt].load(std::memory_order_acquire)) {
			LocalPlayClearHpTrack();
			return;
		}
		PlayerInfo pi{};
		if (!EngPlayerInfo(g_hpTrackEnt, &pi) || pi.userid != g_hpTrackUid) {
			LocalPlayClearHpTrack();
			return;
		}
		if (g_offTeam >= 0 && *(int*)((uint8_t*)e + g_offTeam) != 3) {
			LocalPlayClearHpTrack();
			return;
		}
		if (LocalPlayHpEntIsDead(e)) {
			LocalPlayMarkSiDead(g_hpTrackUid, g_hpTrackEnt);
			return;
		}
		if (g_offHealth >= 0) {
			int hp = *(int*)((uint8_t*)e + g_offHealth);
			if (hp >= 0 && hp <= kSiHpLimit) {
				// Never refill this sample; only explicit death state latches the life.
				if (g_hpTrackNow > 0 && hp > g_hpTrackNow) {
					LocalPlayClearHpTrack();
					return;
				}
				g_hpTrackNow = hp;
			}
			if (hp <= 0) { LocalPlayMarkSiDead(g_hpTrackUid, g_hpTrackEnt); return; }
		}
		float* o = (float*)((uint8_t*)e + g_offOrigin);
		world[0] = o[0]; world[1] = o[1]; world[2] = o[2];
		float lift = LocalPlayHeadLift(g_hpTrackZc);
		if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
			float* vo = (float*)((uint8_t*)e + g_offViewOffset);
			if (vo[2] > 20.f && vo[2] < 120.f)
				lift = vo[2] + 2.f;
		}
		// Tank is much taller than the regular SI view offset suggests. Apply the
		// extra clearance only to this HP bar, without moving stagger/world notices.
		if (g_hpTrackZc == 8) lift += 18.f;
		else if (g_hpTrackZc == 6) lift += 8.f;
		world[2] += lift;
		have = true;
	}
	if (!have) return;

	float sx = 0.f, sy = 0.f;
	if (!LocalPlayWorldToScreen(world, &sx, &sy, sw, sh)) return;

	const int barW = 78;
	const int barH = 7;
	const int x0 = (int)(sx - barW * 0.5f);
	const int y0 = (int)(sy - 14.f);
	if (x0 < -40 || y0 < -40 || x0 > sw || y0 > sh) return;

	int maxHp = g_hpTrackMax > 0 ? g_hpTrackMax : 1;
	int nowHp = g_hpTrackNow;
	if (nowHp < 0) nowHp = 0;
	if (nowHp > maxHp) nowHp = maxHp;
	const float t = (float)nowHp / (float)maxHp;
	int fill = (int)(barW * t + 0.5f);
	if (fill < 0) fill = 0;
	if (fill > barW) fill = barW;

	int fr = 70, fg = 210, fb = 90;
	if (t <= 0.25f) { fr = 230; fg = 55; fb = 55; }
	else if (t <= 0.5f) { fr = 240; fg = 190; fb = 50; }

	SurfColor(0, 0, 0, 160);
	SurfFill(x0 - 2, y0 - 2, x0 + barW + 2, y0 + barH + 2);
	SurfColor(35, 35, 35, 220);
	SurfFill(x0, y0, x0 + barW, y0 + barH);
	if (fill > 0) {
		SurfColor(fr, fg, fb, 235);
		SurfFill(x0, y0, x0 + fill, y0 + barH);
	}
	SurfColor(255, 255, 255, 40);
	SurfFill(x0, y0, x0 + barW, y0 + 1);

	if (!g_optClientInfectedHpCompact) {
		wchar_t label[64]{};
		swprintf_s(label, 64, L"%s  %d/%d", g_hpTrackName, nowHp, maxHp);
		const int tw = SurfTextWFont(g_hudFont, label);
		const int tx = (int)(sx - tw * 0.5f);
		const int ty = y0 - (g_hudFontTall > 0 ? g_hudFontTall + 2 : 14);
		SurfTextAt(g_hudFont, tx, ty, RGB(255, 245, 220), label);
	}
}

using StaggerActivityFn = int(__thiscall*)(void*, int);
StaggerActivityFn g_staggerActivityFn = nullptr;
static bool g_staggerActivityTried = false;

void StaggerHudResolveActivityFn() {
	if (g_staggerActivityTried) return;
	g_staggerActivityTried = true;
	uintptr_t hits[2]{};
	const int n = CountPat("client.dll",
		"55 8B EC 56 57 8B 7D 08 8B F1 83 FF FF 75 09 5F 83 C8 FF 5E 5D C2 04 00",
		hits, 2);
	if (n == 1 && IsExec((void*)hits[0]))
		g_staggerActivityFn = (StaggerActivityFn)hits[0];
	Log("staggerhud sequence-activity resolver hits=%d fn=%p", n, (void*)g_staggerActivityFn);
}

// =============================================================================
// World HUD: Tank attack prediction (punch timer / facing / look-at).
// Surface + W2S only. No AnimOverlay ABI. Punch gestures use proven m_NetGesture* Recv.
// No Present/D3D, no rock-notice coupling.
// Client/world damage numbers → skeeto_client_dmg_num.cpp

void LocalPlayRestore(const char* why) {
	g_offSurvCharServer = -1;
	g_charCommandPending.store(-1, std::memory_order_release);
	// HP bar is client UX now — do not clear it when leaving listen-host localplay.
	g_hpTipUntil = 0;
	g_hpTipLine[0] = 0;
	if (why && why[0])
		Log("localplay: restored (%s)", why);
}

void LocalPlaySync(const char* why) {
	if (!ListenDetectHost()) {
		LocalPlayRestore(why ? why : "not-host");
		return;
	}
	if (!LocalPlayOptsWanted()) {
		LocalPlayRestore("opts-off");
		return;
	}
	LocalPlayResolveClientProps();
	Log("localplay: sync (%s) char=%d",
		why ? why : "?", g_optLocalCharChange ? 1 : 0);
}


static int ListenReadAirAccel() {
	void* var = CvarFind("sv_airaccelerate");
	if (!var) return -1;
	int n = 0;
	float f = 0.f;
	if (!CvarReadPair(var, &n, &f)) return -1;
	if (f > 0.5f && f < 100000.f) return (int)(f + 0.5f);
	if (n > 0 && n < 100000) return n;
	return -1;
}

static void ClearHitOverlay(); // defined later

static const char* NormSoundSample(const char* relativePath) {
	if (!relativePath || !relativePath[0]) return "";
	if (!_strnicmp(relativePath, "sound/", 6))
		return relativePath + 6;
	return relativePath;
}


// Local-only fallback for the long-standing silent-SI edge case. Event callbacks
// only enqueue userids; this bounded player-slot sampler and engine sound call run
// on the established Paint/game thread.
static constexpr DWORD kSilentSiScanMs = 100u;
static constexpr DWORD kSilentSiCooldownMs = 4000u;
static constexpr DWORD kSilentSiPendingMs = 1500u;
static constexpr float kSilentSiTriggerDistSq = 300.f * 300.f;
static constexpr float kSilentSiRearmDistSq = 400.f * 400.f;
static constexpr int kSilentSiPendingCap = 8;

struct SilentSiSlot {
	void* entity = nullptr; // identity tag only; never dereferenced after sampling
	int zombieClass = 0;
	bool wasEligible = false;
	bool spawnPending = false;
	bool spawnDone = false;
	bool proximityArmed = true;
	DWORD lastEmitAt = 0;
	DWORD hudUntil = 0;
	bool hudProximity = false;
};

struct SilentSiPendingSpawn {
	int userId = 0;
	DWORD queuedAt = 0;
};

static SilentSiSlot g_silentSiSlots[33]{};
static SilentSiPendingSpawn g_silentSiPending[kSilentSiPendingCap]{};
static int g_silentSiPendingCount = 0;
static DWORD g_silentSiScanAt = 0;
static DWORD g_silentSiPrepareRetryAt = 0;
static DWORD g_silentSiTestAt = 0;
static bool g_silentSiSuppressExistingOnce = false;
static bool g_silentSiSoundsPrepared = false;
static int g_silentSiSoundsPreparedMode = -1; // which source the precache above belongs to

static const char* const kSilentSiClassSound[7] = {
	nullptr,
	"player/smoker/voice/alert/smoker_alert_01.wav",
	"player/boomer/voice/alert/male_boomer_alert_04.wav",
	"player/hunter/voice/alert/hunter_alert_01.wav",
	"player/spitter/voice/alert/spitter_alert_01.wav",
	"player/jockey/voice/alert/jockey_02.wav",
	"player/charger/voice/alert/charger_alert_01.wav",
};
static const char* const kSilentSiFemaleBoomerSound =
	"player/boomer/voice/alert/female_boomer_alert_04.wav";
// Source option 1: vanilla spawn music. The "s" variants are the alternate stingers; the
// first file of each pair is the one used here (mono 44.1 kHz, same format as the alerts).
static const char* const kSilentSiMusicSound[7] = {
	nullptr,
	"music/bacteria/smokerbacteria.wav",
	"music/bacteria/boomerbacteria.wav",
	"music/bacteria/hunterbacteria.wav",
	"music/bacteria/spitterbacteria.wav",
	"music/bacteria/jockeybacteria.wav",
	"music/bacteria/chargerbacteria.wav",
};

static const char* SilentSiClassName(int zombieClass) {
	switch (zombieClass) {
	case 1: return "smoker";
	case 2: return "boomer";
	case 3: return "hunter";
	case 4: return "spitter";
	case 5: return "jockey";
	case 6: return "charger";
	default: return "unknown";
	}
}

static const char* SilentSiPickSound(int zombieClass, void* entity) {
	if (zombieClass < 1 || zombieClass > 6) return nullptr;
	if (g_optClientSilentSiSource == 1)
		return kSilentSiMusicSound[zombieClass];
	if (zombieClass == 2 && entity && g_offModelIndex >= 0 && g_offModelIndex <= 0x4000) {
		const int modelIndex = *(const int*)((const uint8_t*)entity + g_offModelIndex);
		const char* model = TeamHudModelNameInner(modelIndex, true);
		if (model && (strstr(model, "boomette") || strstr(model, "female_boomer")))
			return kSilentSiFemaleBoomerSound;
	}
	return kSilentSiClassSound[zombieClass];
}

bool SilentSiPrepareSounds() {
	if (g_silentSiSoundsPrepared && g_silentSiSoundsPreparedMode == g_optClientSilentSiSource)
		return true;
	if (!g_engineSound || !IfaceAlive(g_engineSound)) return false;
	using IsPrecachedFn = bool(__thiscall*)(void*, const char*);
	using PrecacheFn = bool(__thiscall*)(void*, const char*, bool, bool);
	auto isPrecached = (IsPrecachedFn)VGet(g_engineSound, 1);
	auto precache = (PrecacheFn)VGet(g_engineSound, 0);
	if (!isPrecached || !precache || !IsExec((void*)isPrecached) || !IsExec((void*)precache)) return false;
	bool ok = true;
	auto want = [&](const char* sample) {
		if (!sample || !sample[0]) return false;
		if (isPrecached(g_engineSound, sample)) return true;
		if (precache(g_engineSound, sample, false, false)) return true;
		ok = false;
		return false;
	};
	if (g_optClientSilentSiSource == 1) {
		for (int i = 1; i <= 6; ++i) {
			if (!want(kSilentSiMusicSound[i])) want(kSilentSiClassSound[i]);
		}
	} else {
		for (int i = 1; i <= 6; ++i) want(kSilentSiClassSound[i]);
		want(kSilentSiFemaleBoomerSound);
	}
	if (!ok) return false;
	g_silentSiSoundsPreparedMode = g_optClientSilentSiSource;
	g_silentSiSoundsPrepared = true;
	return true;
}

struct SkRcptFilter {
	virtual ~SkRcptFilter() {}
	virtual bool IsReliable() { return false; }
	virtual bool IsInitMessage() { return false; }
	virtual int GetRecipientCount() { return 1; }
	virtual int GetRecipientIndex(int) {
		const int local = g_engine ? EngLocal() : 1;
		return local > 0 ? local : 1;
	}
};

static int EngEmitLocalSpatialVoice(int entIndex, const char* sample, const float origin[3]) {
	if (!g_silentSiSoundsPrepared || !g_engineSound || !IfaceAlive(g_engineSound)
		|| !sample || !sample[0] || !origin) return -1;
	auto fn = (EngineSoundEmitFn)VGet(g_engineSound, kVmtEngineSoundEmitAtten);
	if (!fn || !IsExec((void*)fn)) return -1;
	SkRcptFilter filter;
	fn(g_engineSound, &filter,
		entIndex,
		6,     // CHAN_STATIC: dedicated channel; CHAN_AUTO can be replaced by entity voice
		sample,
		1.0f,
		0.8f,  // ATTN_NORM: spatial and distance-attenuated, never map-wide
		0,
		100,
		origin, nullptr, nullptr,
		true,
		0.0f,
		-1);
	using GetGuidFn = int(__thiscall*)(void*);
	auto getGuid = (GetGuidFn)VGet(g_engineSound, 14);
	return getGuid && IsExec((void*)getGuid) ? getGuid(g_engineSound) : -1;
}

void SilentSiClear(bool suppressExisting) {
	memset(g_silentSiSlots, 0, sizeof(g_silentSiSlots));
	memset(g_silentSiPending, 0, sizeof(g_silentSiPending));
	g_silentSiPendingCount = 0;
	g_silentSiScanAt = 0;
	g_silentSiTestAt = 0;
	g_silentSiSuppressExistingOnce = suppressExisting;
}

static void SilentSiOnPlayerSpawn(void* ev) {
	if (!ev || !g_optClientSilentSi || !SkeetoFeaturesOn()) return;
	const int userId = EvInt(ev, "userid", 0);
	if (userId <= 0) return;
	const DWORD now = GetTickCount();
	for (int i = 0; i < g_silentSiPendingCount; ++i) {
		if (g_silentSiPending[i].userId == userId) {
			g_silentSiPending[i].queuedAt = now;
			return;
		}
	}
	if (g_silentSiPendingCount >= kSilentSiPendingCap) {
		memmove(&g_silentSiPending[0], &g_silentSiPending[1],
			sizeof(g_silentSiPending[0]) * (kSilentSiPendingCap - 1));
		g_silentSiPendingCount = kSilentSiPendingCap - 1;
	}
	g_silentSiPending[g_silentSiPendingCount++] = { userId, now };
}

static void SilentSiRemovePending(int index) {
	if (index < 0 || index >= g_silentSiPendingCount) return;
	if (index + 1 < g_silentSiPendingCount) {
		memmove(&g_silentSiPending[index], &g_silentSiPending[index + 1],
			sizeof(g_silentSiPending[0]) * (g_silentSiPendingCount - index - 1));
	}
	--g_silentSiPendingCount;
}

static void SilentSiResolvePending(DWORD now) {
	int attempts = 0;
	for (int i = 0; i < g_silentSiPendingCount && attempts < 2;) {
		++attempts;
		const int entIndex = EngPlayerForUserID(g_silentSiPending[i].userId);
		if (entIndex > 0 && entIndex <= 32) {
			g_silentSiSlots[entIndex] = {};
			g_silentSiSlots[entIndex].spawnPending = true;
			g_silentSiSlots[entIndex].proximityArmed = true;
			SilentSiRemovePending(i);
			continue;
		}
		if ((DWORD)(now - g_silentSiPending[i].queuedAt) >= kSilentSiPendingMs) {
			SilentSiRemovePending(i);
			continue;
		}
		++i;
	}
}

bool SilentSiPlayerSpanReadable(void* entity) {
	if (!entity) return false;
	size_t need = (size_t)g_offOrigin + sizeof(float) * 3;
	auto include = [&](int offset, size_t bytes) {
		if (offset < 0) return;
		const size_t end = (size_t)offset + bytes;
		if (end > need) need = end;
	};
	include(g_offTeam, sizeof(int));
	include(g_offLifeState, sizeof(uint8_t));
	include(g_offZombieClass, sizeof(int));
	include(g_offIsGhost, sizeof(uint8_t));
	if (g_offModelIndex >= 0 && g_offModelIndex <= 0x4000)
		include(g_offModelIndex, sizeof(int));
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000)
		include(g_offObserverMode, sizeof(int));
	return skmem::SpanProbeAt(entity, need, (uintptr_t)_ReturnAddress());
}

static bool SilentSiLocalOrigin(float out[3]) {
	if (!out || !g_engine || !g_entlist || !EngInGame()) return false;
	if (g_offTeam < 0 || g_offTeam > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offOrigin < 0 || g_offOrigin > 0x4000) return false;
	const int local = EngLocal();
	if (local <= 0 || local > 32) return false;
	void* me = EntGet(local);
	if (!SilentSiPlayerSpanReadable(me)) return false;
	const int* team = (const int*)((const uint8_t*)me + g_offTeam);
	const uint8_t* life = (const uint8_t*)me + g_offLifeState;
	const float* origin = (const float*)((const uint8_t*)me + g_offOrigin);
	if (*team != 2 || *life != 0) return false;
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000) {
		const int* observer = (const int*)((const uint8_t*)me + g_offObserverMode);
		if (*observer != 0) return false;
	}
	out[0] = origin[0]; out[1] = origin[1]; out[2] = origin[2];
	return true;
}

static void SilentSiTick() {
	if (!g_optClientSilentSi || !SkeetoFeaturesOn()) return;
	const DWORD now = GetTickCount();
	// LevelInit can run before IEngineSound is ready. Retry preparation from the
	// game-thread tick so an enabled source does not remain permanently
	// silent after that one early failure.
	if (!g_silentSiSoundsPrepared && (!g_silentSiPrepareRetryAt
		|| (LONG)(now - g_silentSiPrepareRetryAt) >= 0)) {
		g_silentSiPrepareRetryAt = now + 1000u;
		(void)SilentSiPrepareSounds();
	}
	if (g_silentSiScanAt && (DWORD)(now - g_silentSiScanAt) < kSilentSiScanMs) return;
	g_silentSiScanAt = now;
	if (!g_engineSound || !g_entlist || !g_engine) return;
	if (g_offTeam < 0 || g_offTeam > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offZombieClass < 0 || g_offZombieClass > 0x4000
		|| g_offIsGhost < 0 || g_offIsGhost > 0x4000
		|| g_offOrigin < 0 || g_offOrigin > 0x4000) return;
	float localOrigin[3]{};
	if (!SilentSiLocalOrigin(localOrigin)) return;
	if (g_silentSiTestAt && (LONG)(now - g_silentSiTestAt) >= 0) {
		g_silentSiTestAt = 0;
		// Check tone for the smoker class, using whichever source is selected.
		const char* probe = SilentSiPickSound(1, nullptr);
		const int guid = EngEmitLocalSpatialVoice(EngLocal(), probe, localOrigin);
		Log("silent-si: toggle test smoker=%s guid=%d ok=%d",
			probe ? probe : "?", guid, guid >= 0 ? 1 : 0);
	}
	SilentSiResolvePending(now);

	const bool suppressExisting = g_silentSiSuppressExistingOnce;
	bool attemptedThisScan = false;
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!SilentSiPlayerSpanReadable(e)) {
			g_silentSiSlots[i] = {};
			continue;
		}
		const int* team = (const int*)((const uint8_t*)e + g_offTeam);
		const uint8_t* life = (const uint8_t*)e + g_offLifeState;
		const int* zombieClass = (const int*)((const uint8_t*)e + g_offZombieClass);
		const uint8_t* ghost = (const uint8_t*)e + g_offIsGhost;
		const float* origin = (const float*)((const uint8_t*)e + g_offOrigin);
		const int zc = *zombieClass;
		const bool eligible = *team == 3 && *life == 0 && *ghost == 0 && zc >= 1 && zc <= 6;
		SilentSiSlot& slot = g_silentSiSlots[i];
		if (slot.entity != e || slot.zombieClass != zc) {
			slot = {};
			slot.entity = e;
			slot.zombieClass = zc;
			slot.proximityArmed = true;
			if (eligible) slot.spawnPending = true;
		} else if (eligible && !slot.wasEligible) {
			slot.spawnPending = true;
			slot.spawnDone = false;
			slot.proximityArmed = true;
		}
		slot.wasEligible = eligible;
		if (!eligible) continue;

		float distSq = -1.f;
		if (g_optClientSilentSiProximity || g_optClientSiProximityHud) {
			const float dx = origin[0] - localOrigin[0];
			const float dy = origin[1] - localOrigin[1];
			const float dz = origin[2] - localOrigin[2];
			 distSq = dx * dx + dy * dy + dz * dz;
		}
		if (g_optClientSiProximityHud && distSq >= 0.f) {
			if (distSq <= kSilentSiTriggerDistSq) {
				slot.hudUntil = now + 220u;
				slot.hudProximity = true;
			} else if (slot.hudProximity && distSq >= kSilentSiRearmDistSq) {
				slot.hudUntil = 0;
				slot.hudProximity = false;
			}
		}
		if (suppressExisting) {
			slot.spawnPending = false;
			slot.spawnDone = true;
			slot.proximityArmed = !g_optClientSilentSiProximity
				|| distSq > kSilentSiTriggerDistSq;
			continue;
		}

		if (g_optClientSilentSiProximity && !slot.proximityArmed
			&& distSq >= kSilentSiRearmDistSq)
			slot.proximityArmed = true;
		if (attemptedThisScan) continue;

		bool shouldEmit = false;
		const char* reason = nullptr;
		if (slot.spawnPending && !slot.spawnDone) {
			shouldEmit = true;
			reason = "spawn";
			slot.spawnPending = false;
			slot.spawnDone = true;
		} else if (g_optClientSilentSiProximity && slot.proximityArmed
			&& distSq <= kSilentSiTriggerDistSq
			&& (!slot.lastEmitAt || (DWORD)(now - slot.lastEmitAt) >= kSilentSiCooldownMs)) {
			shouldEmit = true;
			reason = "proximity";
		}
		if (!shouldEmit) continue;

		attemptedThisScan = true;
		const char* sample = SilentSiPickSound(zc, e);
		const int guid = EngEmitLocalSpatialVoice(i, sample, origin);
		const bool emitted = guid >= 0;
		if ((strcmp(reason, "spawn") == 0 && g_optClientSiSpawnHud)
			|| (strcmp(reason, "proximity") == 0 && g_optClientSiProximityHud)) {
			slot.hudUntil = now + (strcmp(reason, "spawn") == 0 ? 2600u : 1800u);
			slot.hudProximity = strcmp(reason, "proximity") == 0;
		}
		if (!strcmp(reason, "proximity")
			|| (g_optClientSilentSiProximity && distSq <= kSilentSiTriggerDistSq))
			slot.lastEmitAt = now;
		if (g_optClientSilentSiProximity && distSq <= kSilentSiTriggerDistSq)
			slot.proximityArmed = false;
		Log("silent-si: %s %s ent=%d distance2=%.0f sample=%s guid=%d ok=%d",
			reason, SilentSiClassName(zc), i, distSq, sample ? sample : "-", guid, emitted ? 1 : 0);
	}
	g_silentSiSuppressExistingOnce = false;
}

static void SilentSiIconLine(int x0, int y0, int x1, int y1, int thickness) {
	if (thickness < 1) thickness = 1;
	for (int i = 0; i < thickness; ++i)
		SurfLine(x0, y0 + i, x1, y1 + i);
}

void SilentSiDrawWarningIcon(int zc, bool /*proximity*/, int cx, int cy, int scale, int alpha,
	COLORREF colorOverride) {
	if (zc < 1 || zc > 6) return;
	static const COLORREF kColors[7] = {
		0, RGB(188, 198, 112), RGB(255, 204, 48), RGB(66, 145, 215),
		RGB(132, 225, 34), RGB(224, 42, 145), RGB(242, 58, 42)
	};
	const int iconPx = HudScalePx(44, scale);
	const int t = iconPx >= 88 ? 4 : (iconPx >= 66 ? 3 : (iconPx >= 44 ? 2 : 1));
	const auto p = [iconPx](int v) { return (v * iconPx) / 44; };
	const auto fill = [&](int l, int top, int r, int bottom) {
		SurfFill(cx + p(l), cy + p(top), cx + p(r), cy + p(bottom));
	};
	const auto line = [&](int x0, int y0, int x1, int y1) {
		SilentSiIconLine(cx + p(x0), cy + p(y0), cx + p(x1), cy + p(y1), t);
	};
	const COLORREF iconColor = colorOverride != CLR_INVALID ? colorOverride : kColors[zc];
	SurfColor(GetRValue(iconColor), GetGValue(iconColor), GetBValue(iconColor), alpha);
	switch (zc) {
	case 1: // Smoker: a curled tongue / smoke trail.
		line(-15, -12, -6, -15); line(-6, -15, 5, -12); line(5, -12, 10, -6);
		line(10, -6, 9, 2); line(9, 2, 3, 8); line(3, 8, -7, 9);
		line(-7, 9, -13, 5); line(-13, 5, -10, 1); line(-10, 1, -3, 1);
		line(-3, 1, -5, 6); line(-5, 6, -1, 12);
		fill(-12, 13, -7, 16); fill(-10, 11, -6, 14);
		break;
	case 2: // Boomer: a compact acid splat with droplets.
		fill(-9, -6, 9, 6); fill(-6, -10, 6, 10); fill(-4, 6, 4, 12);
		fill(-14, -10, -11, -6); fill(11, -12, 14, -8); fill(14, 5, 17, 9);
		fill(-17, 5, -14, 9); fill(-2, -16, 2, -12); fill(6, 12, 9, 16);
		break;
	case 3: // Hunter: three separated claw slashes.
		line(-15, 12, -6, -13); line(-7, 15, 2, -14); line(1, 15, 11, -11);
		line(-12, 13, -4, -10); line(-4, 15, 5, -11); line(4, 15, 14, -8);
		break;
	case 4: // Spitter: falling droplets over an acid splash.
		fill(-2, -17, 2, -8); fill(-1, -6, 2, -2); fill(8, -12, 12, -5);
		fill(-13, 7, 13, 12); fill(-9, 3, 9, 14); fill(-15, 9, -10, 13);
		fill(10, 8, 16, 12); fill(-4, 13, 5, 16); fill(3, -1, 7, 3);
		break;
	case 5: // Jockey: a compact spiral with crown spikes.
		line(-13, -8, -5, -13); line(-5, -13, 7, -11); line(7, -11, 13, -4);
		line(13, -4, 10, 5); line(10, 5, 2, 10); line(2, 10, -7, 8);
		line(-7, 8, -10, 2); line(-10, 2, -5, -2); line(-5, -2, 3, -3);
		line(3, -3, 6, 1); line(6, 1, 2, 5); line(2, 5, -2, 4);
		line(-11, -15, -7, -21); line(-2, -14, 0, -22); line(6, -13, 11, -19);
		break;
	case 6: // Charger: forward arrow / impact mark.
		fill(-17, -3, 4, 3); fill(-13, -7, -4, 7);
		line(2, -13, 16, 0); line(16, 0, 2, 13); line(2, 13, 6, 4);
		line(2, -13, 6, -4); line(-18, -10, -11, -7); line(-18, 10, -11, 7);
		break;
	default:
		break;
	}
}

static void SilentSiDrawWarningBadge(int zc, bool proximity, int x, int y, int scale, int /*alpha*/) {
	if (g_siWarnStyle) {
		static const wchar_t* kNames[7] = { L"", L"SMOKER", L"BOOMER", L"HUNTER", L"SPITTER", L"JOCKEY", L"CHARGER" };
		static const COLORREF kColors[7] = {
			0, RGB(188, 198, 112), RGB(255, 204, 48), RGB(66, 145, 215),
			RGB(132, 225, 34), RGB(224, 42, 145), RGB(242, 58, 42)
		};
		const int centerX = x + HudScalePx(42, scale);
		SilentSiDrawWarningIcon(zc, proximity, centerX, y + HudScalePx(22, scale), scale, 255);
		if (g_siWarnIconFont) {
			wchar_t name[32]{};
			swprintf_s(name, 32, proximity ? L">>>%s<<<" : L"%s", kNames[zc]);
			const int nameW = SurfTextWFont(g_siWarnIconFont, name);
			SurfTextAt(g_siWarnIconFont, centerX - nameW / 2, y + HudScalePx(47, scale), kColors[zc], name);
		}
		return;
	}
	if (zc < 1 || zc > 6 || !g_hudFont) return;
	static const wchar_t* kNames[7] = { L"", L"SMOKER", L"BOOMER", L"HUNTER", L"SPITTER", L"JOCKEY", L"CHARGER" };
	static const COLORREF kColors[7] = { 0, RGB(235, 76, 76), RGB(185, 210, 80), RGB(92, 151, 255), RGB(90, 230, 90), RGB(255, 157, 62), RGB(170, 145, 190) };
	wchar_t label[24]{};
	swprintf_s(label, 24, proximity ? L">>>%s<<<" : L"%s", kNames[zc]);
	unsigned long font = HudAcquireLayoutFont(HudScalePx(22, scale), &g_hudLayoutFont, &g_hudLayoutFontPx, 800);
	if (!font) font = g_hudFont;
	SurfTextAt(font, x, y, kColors[zc], label);
}
static void ClampSiWarningHud() {
	if (g_siWarnStyle < 0) g_siWarnStyle = 0;
	if (g_siWarnStyle > 1) g_siWarnStyle = 1;
	if (g_siWarnAlign < 0) g_siWarnAlign = 0;
	if (g_siWarnAlign > 5) g_siWarnAlign = 5;
	ClampHudAbsCoord(g_siWarnAbs, &g_siWarnOffX, &g_siWarnOffY,
		(g_siWarnAlign == 4 || g_siWarnAlign == 5) ? -400 : 0,
		(g_siWarnAlign == 4 || g_siWarnAlign == 5) ? 400 : 600);
	g_siWarnScale = HudClampScale(g_siWarnScale);
}

static void SilentSiWarningHudPaint() {
	const bool preview = HudMenuPage(kMenuPageSiWarningHud);
	if ((!g_optClientSilentSi && !preview) || (!g_optClientSiSpawnHud && !g_optClientSiProximityHud && !preview)) return;
	if (!MenuEnsureSurf()) return;
	SurfEnsureHudFont();
	const DWORD now = GetTickCount();
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = HudClampScale(g_siWarnScale);
	unsigned long font = 0;
	if (!g_siWarnStyle) {
		if (!g_hudFont) return;
		font = HudAcquireLayoutFont(HudScalePx(22, sc), &g_hudLayoutFont, &g_hudLayoutFontPx, 800);
		if (!font) font = g_hudFont;
	} else {
		g_siWarnIconFont = HudAcquireLayoutFont(HudScalePx(14, sc),
			&g_siWarnIconFont, &g_siWarnIconFontPx, 800);
		if (!g_siWarnIconFont) return;
	}
	static const wchar_t* kNames[7] = { L"", L"SMOKER", L"BOOMER", L"HUNTER", L"SPITTER", L"JOCKEY", L"CHARGER" };
	int panelW = HudScalePx(84, sc);
	int panelH = HudScalePx(66, sc);
	if (!g_siWarnStyle) {
		panelW = 0;
		for (int zc = 1; zc <= 6; ++zc) {
			const int normalW = SurfTextWFont(font, kNames[zc]);
			wchar_t nearName[24]{};
			swprintf_s(nearName, 24, L">>>%s<<<", kNames[zc]);
			const int nearW = SurfTextWFont(font, nearName);
			if (normalW > panelW) panelW = normalW;
			if (nearW > panelW) panelW = nearW;
		}
		panelW += HudScalePx(8, sc);
		panelH = HudScalePx(30, sc);
	}
	int x = 0, y = 0;
	ClampSiWarningHud();
	HudFinalizePos(&g_siWarnAbs, &g_siWarnOffX, &g_siWarnOffY, g_siWarnAlign, sw, sh, panelW, panelH, &x, &y);
	int count = 0;
	for (int i = 1; i <= 32 && count < 6; ++i) {
		SilentSiSlot& slot = g_silentSiSlots[i];
		if (!slot.hudUntil || (LONG)(now - slot.hudUntil) >= 0) { slot.hudUntil = 0; continue; }
		if (slot.hudProximity ? !g_optClientSiProximityHud : !g_optClientSiSpawnHud) continue;
		if (slot.zombieClass < 1 || slot.zombieClass > 6) continue;
		SilentSiDrawWarningBadge(slot.zombieClass, slot.hudProximity, x, y, sc, 255);
		count = 1;
		break;
	}
	if (count > 0) return;
	if (!preview && !HudLayoutPeer(g_optClientSilentSi && (g_optClientSiSpawnHud || g_optClientSiProximityHud), kMenuPageSiWarningHud))
		return;
	const bool isNear = g_optClientSiProximityHud && !g_optClientSiSpawnHud;
	SilentSiDrawWarningBadge(1, isNear, x, y, sc, 190);
}
static void PtWarmEnqueue(const char* name, bool /*worldSpace*/) {
	if (!name || !name[0] || g_ptWarmCount >= kPtWarmCap) return;
	for (int i = 0; i < g_ptWarmCount; ++i) {
		if (!_stricmp(g_ptWarmName[i], name))
			return;
	}
	strncpy(g_ptWarmName[g_ptWarmCount], name, sizeof(g_ptWarmName[0]) - 1);
	g_ptWarmName[g_ptWarmCount][sizeof(g_ptWarmName[0]) - 1] = 0;
	++g_ptWarmCount;
}

static void PtWarmEnqueueFx(const DlcFx* fx) {
	if (!fx || !fx->used) return;
	if (fx->particle[0])
		PtWarmEnqueue(fx->particle, fx->worldSpace);
	for (int i = 0; i < fx->particleExtraCount; ++i) {
		if (fx->particleExtra[i][0])
			PtWarmEnqueue(fx->particleExtra[i], fx->worldSpace);
	}
}

static void PtWarmEnqueueStyle(const DlcStyle* st) {
	if (!st) return;
	PtWarmEnqueueFx(&st->hit);
	PtWarmEnqueueFx(&st->kill);
	PtWarmEnqueueFx(&st->headshot);
	PtWarmEnqueueFx(&st->melee);
	for (int i = 1; i <= 11; ++i) {
		if (st->streakSlot[i])
			PtWarmEnqueueFx(&st->streak[i]);
	}
	for (int i = 0; i < st->namedCount; ++i)
		PtWarmEnqueueFx(&st->named[i].fx);
}

static void PtWarmBuildSelected() {
	g_ptWarmCount = 0;
	static const char* kChannels[] = { "ci", "si", "ff", "fx" };
	for (int i = 0; i < 4; ++i) {
		const char* id = DlcGetSelected(kChannels[i]);
		if (id && id[0] && _stricmp(id, "off"))
			PtWarmEnqueueStyle(DlcFindStyle(id));
	}

	// These are the built-in fallbacks used by FireFX when the selected fx style
	// does not override a named event. Only the enabled feature can emit them.
	if (g_optKillFx) {
		static const char* kKillFx[] = {
			"skeet", "melee_skeet", "headshot_skeet",
			"crown", "perfect_crown", "melee_crown",
			"crit_text", "level", "tongue_cut",
			nullptr
		};
		for (int i = 0; kKillFx[i]; ++i)
			PtWarmEnqueue(kKillFx[i], true);
	}
}

// Current selections > PrecacheParticleSystem. Call only on the game thread.
// Preloading every discovered DIY style on every chapter was unnecessary map-edge
// resource work and could populate the engine with assets the user never selected.
static void PrecacheSelectedParticles(const char* reason) {
	if (!g_precache || !IsExec((void*)g_precache)) {
		Log("particle precache skip: PrecacheParticleSystem unavailable");
		return;
	}

	PtWarmBuildSelected();

	int done = 0;
	int known = 0;
	for (int i = 0; i < g_ptWarmCount; ++i) {
		const char* name = g_ptWarmName[i];
		if (!name[0]) continue;
		// FindParticleSystem != usable this map. Necola still calls
		// PrecacheParticleSystemOffset after a successful find; skipping it
		// made combat Dispatch a no-op (queued=N precached=0 already-in-mgr=N).
		if (g_findParticle && g_particleMgr && IsExec((void*)g_findParticle)
			&& g_findParticle(g_particleMgr, name))
			++known;
		g_precache(name);
		++done;
	}
	Log("particle precache (selected): reason=%s queued=%d precached=%d already-in-mgr=%d styles=%d",
		reason ? reason : "?", g_ptWarmCount, done, known, DlcGetCatalog()->count);
}

// Shared with the main-menu Addons indicator. Game/Paint thread only; callers
// own their cadence. Signature binding is process/module-once, then three small
// guarded reads with no page queries, enumeration, allocation or engine calls.
// Retail gameui.dll SHA256 321ec9b5... / timestamp 6A440E8A / x86:
// BasePanel queues update_addon_paths/mission_reload before setting +0x2D0.
// It may defer that work while connected; never force addon remounts in a map.
static int NativeAddonsLoadState() {
	static HMODULE checked = nullptr;
	static void** baseSlot = nullptr;
	static uintptr_t moduleEnd = 0;
	const HMODULE module = GetModuleHandleA("gameui.dll");
	if (!module) return -1;
	__try {
		if (module != checked) {
			checked = module;
			baseSlot = nullptr;
			auto dos = (PIMAGE_DOS_HEADER)module;
			auto nt = (PIMAGE_NT_HEADERS)((unsigned char*)module + dos->e_lfanew);
			if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386) return -1;
			moduleEnd = (uintptr_t)module + nt->OptionalHeader.SizeOfImage;
			uintptr_t hits[2]{};
			const char* pattern = "E8 ? ? ? ? 80 B8 D0 02 00 00 00 8B 8E F0 02 00 00 8B 11 8B 92 84 00 00 00 0F 94 C0 0F B6 C0 50 FF D2";
			if (CountPat("gameui.dll", pattern, hits, 2) != 1) {
				Log("addon completion state unavailable: unsupported GameUI signature");
				return -1;
			}
			int relative = 0;
			memcpy(&relative, (void*)(hits[0] + 1), 4);
			const uintptr_t getter = hits[0] + 5 + relative;
			if (!BackgroundPtrInModule((void*)getter, module)
				|| !BackgroundPtrInModule((void*)(getter + 5), module) || !IsExec((void*)getter)
				|| *(unsigned char*)getter != 0xA1 || *(unsigned char*)(getter + 5) != 0xC3) return -1;
			uintptr_t slot = 0;
			memcpy(&slot, (void*)(getter + 1), 4);
			if (!BackgroundPtrInModule((void*)slot, module)
				|| !BackgroundPtrInModule((void*)(slot + 3), module)) return -1;
			baseSlot = (void**)slot;
		}
		void* base = nullptr;
		void* vtable = nullptr;
		unsigned char complete = 0;
		if (!baseSlot || !skmem::Copy(&base, baseSlot, sizeof(base)) || !base) return -1;
		if (!skmem::Copy(&vtable, base, sizeof(vtable))
			|| (uintptr_t)vtable < (uintptr_t)module || (uintptr_t)vtable >= moduleEnd) return -1;
		if (!skmem::Copy(&complete, (const unsigned char*)base + 0x2D0, sizeof(complete)) || complete > 1) return -1;
		return complete ? 0 : 1;
	} __except (skmem::FaultFilter(GetExceptionCode(), GetExceptionInformation())) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		baseSlot = nullptr;
		return -1;
	}
}

static bool g_feedbackCatalogRecoveryDone = false;
static bool g_feedbackCatalogRecoveryRunning = false;
static DWORD g_feedbackCatalogReadAt = 0;
static int g_feedbackCatalogMountState = -1;

static void FeedbackCatalogPump() {
	const bool menu = g_engine && !g_paintConnected.load(std::memory_order_relaxed)
		&& !g_paintInGame.load(std::memory_order_relaxed) && !g_paintLoading.load(std::memory_order_relaxed);
	const bool ingameReady = g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_mapEnterGameThreadResetPending.load(std::memory_order_acquire);

	if (!SkeetoFeaturesOn()) {
		if (g_feedbackCatalogRecoveryRunning) DlcCatalogRecoveryCancel();
		g_feedbackCatalogRecoveryRunning = false;
		g_feedbackCatalogRecoveryDone = false;
		g_feedbackCatalogReadAt = 0;
		g_feedbackCatalogMountState = -1;
		// Features off: menu may still list loose or already-mounted styles.
		if (menu && (!DlcEngineGlobTried() || DlcGetCatalog()->count <= 0 || DlcStyleLimitPending())) {
			if (DlcEnsureCatalog(g_gameL4d2Dir, true))
				Log("catalog ready (Paint) styles=%d GAME=%d ms=%d", DlcGetCatalog()->count,
					DlcLastEngineJsonCount(), DlcLastReloadMs());
		} else if (!DlcEngineGlobTried() || DlcGetCatalog()->count <= 0) {
			DlcEnsureCatalog(g_gameL4d2Dir, false);
		}
		return;
	}

	DlcEnsureCatalog(g_gameL4d2Dir, false);
	if (g_paintLoading.load(std::memory_order_relaxed)
		|| g_mapEnterGameThreadResetPending.load(std::memory_order_acquire)
		|| (!menu && !ingameReady)
		|| (!menu && DlcStyleLimitPending())) {
		if (g_feedbackCatalogRecoveryRunning) DlcCatalogRecoveryCancel();
		g_feedbackCatalogRecoveryRunning = false;
		g_feedbackCatalogReadAt = 0;
		g_feedbackCatalogMountState = -1;
		return;
	}

	const DWORD now = GetTickCount();
	const bool sample = !g_feedbackCatalogReadAt || (LONG)(now - g_feedbackCatalogReadAt) >= 0;
	if (sample) {
		g_feedbackCatalogReadAt = now + 500u;
		DlcNoteGameSearchPath();
		if (g_optFeedbackWorkshopRecovery) {
			const int previous = g_feedbackCatalogMountState;
			g_feedbackCatalogMountState = NativeAddonsLoadState();
			// Extra workshop pass only. Local addons do not wait on IconAddons.
			// Completion queues update_addon_paths; wait one spaced sample so
			// this Paint cannot enumerate the pre-command search path.
			if (previous != 0 && g_feedbackCatalogMountState == 0) {
				if (g_feedbackCatalogRecoveryRunning) {
					DlcCatalogRecoveryCancel();
					g_feedbackCatalogRecoveryRunning = false;
				}
				DlcAllowEngineGlobAgain();
				return;
			}
		}
	}

	if (menu && !g_feedbackCatalogRecoveryRunning
		&& (!DlcEngineGlobTried() || DlcStyleLimitPending())) {
		if (DlcEnsureCatalog(g_gameL4d2Dir, true))
			Log("catalog ready (Paint) styles=%d GAME=%d ms=%d", DlcGetCatalog()->count,
				DlcLastEngineJsonCount(), DlcLastReloadMs());
	}

	const bool need = !DlcEngineGlobTried() || (menu && DlcStyleLimitPending());
	if (!need && !g_feedbackCatalogRecoveryRunning) {
		if (sample && DlcSelectedStyleMissing())
			DlcOpenSelectedStyleFiles();
		g_feedbackCatalogRecoveryDone = true;
		return;
	}

	if (!g_feedbackCatalogRecoveryRunning) {
		if (!sample) return;
		if (!DlcEngineCatalogReady()) return;
		if (!DlcCatalogRecoveryBegin()) {
			const int opened = DlcOpenSelectedStyleFiles();
			if (opened > 0 || DlcEngineGlobTried())
				g_feedbackCatalogRecoveryDone = true;
			if (opened > 0 && g_paintInGame.load(std::memory_order_relaxed))
				PrecacheSelectedParticles("catalog-game-open");
			Log("catalog GAME enumeration unavailable; open=%d styles=%d; selections retained",
				opened, DlcGetCatalog()->count);
			return;
		}
		g_feedbackCatalogRecoveryDone = false;
		g_feedbackCatalogRecoveryRunning = true;
		// Separate first enumeration and first JSON read into different Paints.
		return;
	}
	const int result = DlcCatalogRecoveryPump();
	if (result != 0) {
		g_feedbackCatalogRecoveryRunning = false;
		const int opened = (result == 1) ? DlcOpenSelectedStyleFiles() : 0;
		if (result == 1 && DlcGetCatalog()->count <= 0 && !DlcEngineGlobTried()) {
			g_feedbackCatalogReadAt = GetTickCount() + 500u;
			Log("catalog GAME recovery empty; retry after addon paths settle");
		} else {
			g_feedbackCatalogRecoveryDone = true;
			if (result == 1 && g_paintInGame.load(std::memory_order_relaxed)
				&& (DlcLastEngineJsonCount() > 0 || opened > 0))
				PrecacheSelectedParticles("catalog-game-recovery");
			Log("catalog GAME recovery result=%d styles=%d GAME=%d open=%d cpuMs=%d; selections retained",
				result, DlcGetCatalog()->count, DlcLastEngineJsonCount(), opened, DlcLastReloadMs());
		}
	}
}

bool VtProtectWrite(void** slot, void* neu, void** prevOut) {
	if (!slot) return false;
	DWORD old = 0;
	if (!VirtualProtect(slot, sizeof(void*), PAGE_EXECUTE_READWRITE, &old))
		return false;
	if (prevOut) *prevOut = *slot;
	*slot = neu;
	DWORD tmp = 0;
	VirtualProtect(slot, sizeof(void*), old, &tmp);
	return true;
}

static bool SoundSampleContains(const char* sample, const char* needle) {
	if (!sample || !needle || !needle[0]) return false;
	for (const char* p = sample; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
			++a;
			++b;
		}
		if (!*b) return true;
	}
	return false;
}

enum class SoundVolumeGroup : unsigned char {
	None,
	Gunfire,
	WeaponHandling,
	Melee,
	Chainsaw,
	Footsteps,
	SurvivorVoice,
	SpecialInfected,
	CommonInfected,
	Tank,
	Witch,
	Explosions,
	Throwables,
	Ambient,
	Ui,
	Vehicles,
	Items,
	ScriptCue,
};

static constexpr char SoundPathLower(char c) {
	return c >= 'A' && c <= 'Z' ? (char)(c + ('a' - 'A')) : (c == '\\' ? '/' : c);
}

static constexpr bool SoundPathStartsWith(const char* sample, const char* prefix) {
	if (!sample || !prefix) return false;
	while (*prefix) {
		if (!*sample || SoundPathLower(*sample) != SoundPathLower(*prefix)) return false;
		++sample;
		++prefix;
	}
	return true;
}

static constexpr bool SoundPathContains(const char* sample, const char* needle) {
	if (!sample || !needle || !*needle) return false;
	for (const char* p = sample; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b && SoundPathLower(*a) == SoundPathLower(*b)) {
			++a;
			++b;
		}
		if (!*b) return true;
	}
	return false;
}

static constexpr bool SoundSourceControlPrefix(char c) {
	return c == '*' || c == '#' || c == '!' || c == '@' || c == '>' || c == '<'
		|| c == '^' || c == ')' || c == '}' || c == '$' || c == '?' || c == ' ' || c == '\t';
}

static constexpr const char* NormalizeSoundSample(const char* sample) {
	if (!sample) return "";
	while (*sample && SoundSourceControlPrefix(*sample)) ++sample;
	return SoundPathStartsWith(sample, "sound/") ? sample + 6 : sample;
}

static constexpr bool IsKnownMeleeWeaponPath(const char* sample) {
	return SoundPathStartsWith(sample, "weapons/melee/")
		|| SoundPathStartsWith(sample, "weapons/axe/")
		|| SoundPathStartsWith(sample, "weapons/bat/")
		|| SoundPathStartsWith(sample, "weapons/baseball_bat/")
		|| SoundPathStartsWith(sample, "weapons/cricket_bat/")
		|| SoundPathStartsWith(sample, "weapons/cricketbat/")
		|| SoundPathStartsWith(sample, "weapons/crowbar/")
		|| SoundPathStartsWith(sample, "weapons/electric_guitar/")
		|| SoundPathStartsWith(sample, "weapons/fireaxe/")
		|| SoundPathStartsWith(sample, "weapons/frying_pan/")
		|| SoundPathStartsWith(sample, "weapons/golf_club/")
		|| SoundPathStartsWith(sample, "weapons/guitar/")
		|| SoundPathStartsWith(sample, "weapons/katana/")
		|| SoundPathStartsWith(sample, "weapons/knife/")
		|| SoundPathStartsWith(sample, "weapons/machete/")
		|| SoundPathStartsWith(sample, "weapons/pan/")
		|| SoundPathStartsWith(sample, "weapons/pitchfork/")
		|| SoundPathStartsWith(sample, "weapons/shovel/")
		|| SoundPathStartsWith(sample, "weapons/tonfa/");
}

static constexpr bool IsThrowableWeaponPath(const char* sample) {
	return SoundPathStartsWith(sample, "weapons/molotov/")
		|| SoundPathStartsWith(sample, "weapons/pipe_bomb/")
		|| SoundPathStartsWith(sample, "weapons/pipebomb/")
		|| SoundPathStartsWith(sample, "weapons/vomitjar/")
		|| SoundPathStartsWith(sample, "weapons/bile_jar/")
		|| SoundPathStartsWith(sample, "weapons/bilejar/");
}

static constexpr bool IsExplosionPath(const char* sample) {
	if (SoundPathStartsWith(sample, "weapons/explode/")
		|| SoundPathStartsWith(sample, "ambient/explosions/"))
		return true;
	if (SoundPathContains(sample, "explod") || SoundPathContains(sample, "/blast"))
		return true;
	return false;
}

static constexpr bool IsVehiclePath(const char* sample) {
	if (SoundPathStartsWith(sample, "vehicles/")
		|| SoundPathStartsWith(sample, "npc/vehicles/"))
		return true;
	// Parish finale uses a C130; its loops often say propeller/c130, not helicopter.
	return SoundPathContains(sample, "helicopter")
		|| SoundPathContains(sample, "chopper")
		|| SoundPathContains(sample, "c130")
		|| SoundPathContains(sample, "propeller")
		|| SoundPathContains(sample, "airplane")
		|| SoundPathContains(sample, "aircraft")
		|| SoundPathContains(sample, "rotor")
		|| SoundPathContains(sample, "/boat")
		|| SoundPathContains(sample, "ferry");
}

static constexpr bool IsSpecialInfectedPath(const char* sample) {
	return SoundPathStartsWith(sample, "player/hunter/")
		|| SoundPathStartsWith(sample, "player/smoker/")
		|| SoundPathStartsWith(sample, "player/boomer/")
		|| SoundPathStartsWith(sample, "player/charger/")
		|| SoundPathStartsWith(sample, "player/jockey/")
		|| SoundPathStartsWith(sample, "player/spitter/")
		|| SoundPathStartsWith(sample, "player/pz/");
}

static constexpr SoundVolumeGroup ClassifySoundVolumeSample(const char* rawSample) {
	const char* sample = NormalizeSoundSample(rawSample);
	if (SoundPathStartsWith(sample, "emsc/")
		|| SoundPathStartsWith(sample, "lasc/")
		|| SoundPathStartsWith(sample, "weapons/spent_mags/"))
		return SoundVolumeGroup::ScriptCue;
	if (SoundPathStartsWith(sample, "player/footsteps/"))
		return SoundVolumeGroup::Footsteps;
	if (SoundPathStartsWith(sample, "player/survivor/voice/"))
		return SoundVolumeGroup::SurvivorVoice;
	// swing = whoosh / miss; hit = shove + melee flesh/world impact (vanilla shove lives here).
	if (SoundPathStartsWith(sample, "player/survivor/swing/")
		|| SoundPathStartsWith(sample, "player/survivor/hit/"))
		return SoundVolumeGroup::Melee;
	if (SoundPathStartsWith(sample, "weapons/chainsaw/"))
		return SoundVolumeGroup::Chainsaw;
	if (IsKnownMeleeWeaponPath(sample))
		return SoundVolumeGroup::Melee;
	if (IsThrowableWeaponPath(sample))
		return SoundVolumeGroup::Throwables;
	if (SoundPathStartsWith(sample, "weapons/")
		&& (SoundPathContains(sample, "/gunfire/")
			|| (SoundPathContains(sample, "/grenadefire/")
				&& SoundPathContains(sample, "/grenade_launcher_fire"))
			|| SoundPathContains(sample, "/50cal_shoot")
			|| SoundPathContains(sample, "/minigun_shoot")))
		return SoundVolumeGroup::Gunfire;
	if (SoundPathStartsWith(sample, "weapons/")
		&& (SoundPathContains(sample, "/gunother/")
			|| SoundPathContains(sample, "/grenadeother/")
			|| SoundPathContains(sample, "/clipempty_")))
		return SoundVolumeGroup::WeaponHandling;
	if (IsExplosionPath(sample))
		return SoundVolumeGroup::Explosions;
	if (SoundPathStartsWith(sample, "player/tank/")
		|| SoundPathStartsWith(sample, "npc/tank/"))
		return SoundVolumeGroup::Tank;
	if (SoundPathStartsWith(sample, "npc/witch/"))
		return SoundVolumeGroup::Witch;
	if (IsSpecialInfectedPath(sample))
		return SoundVolumeGroup::SpecialInfected;
	if (SoundPathStartsWith(sample, "npc/infected/"))
		return SoundVolumeGroup::CommonInfected;
	if (IsVehiclePath(sample))
		return SoundVolumeGroup::Vehicles;
	if (SoundPathStartsWith(sample, "player/items/")
		|| SoundPathStartsWith(sample, "items/"))
		return SoundVolumeGroup::Items;
	if (SoundPathStartsWith(sample, "ui/")
		|| SoundPathStartsWith(sample, "buttons/"))
		return SoundVolumeGroup::Ui;
	if (SoundPathStartsWith(sample, "ambient/")
		|| SoundPathStartsWith(sample, "doors/")
		|| SoundPathStartsWith(sample, "physics/"))
		return SoundVolumeGroup::Ambient;
	return SoundVolumeGroup::None;
}

static_assert(ClassifySoundVolumeSample("weapons/rifle/gunfire/rifle_fire_1.wav") == SoundVolumeGroup::Gunfire,
	"rifle fire must use the gunfire slider");
static_assert(ClassifySoundVolumeSample("weapons/grenade_launcher/grenadefire/grenade_launcher_fire_1.wav") == SoundVolumeGroup::Gunfire,
	"grenade launcher firing must use the gunfire slider");
static_assert(ClassifySoundVolumeSample("weapons/grenade_launcher/grenadefire/grenade_launcher_explode_2.wav") == SoundVolumeGroup::Explosions,
	"grenade explosions must use the explosion slider");
static_assert(ClassifySoundVolumeSample("weapons/smg/gunother/smg_clipout_1.wav") == SoundVolumeGroup::WeaponHandling,
	"reload and handling samples must use the handling slider");
static_assert(ClassifySoundVolumeSample("weapons/melee/katana/katana_swing_miss1.wav") == SoundVolumeGroup::Melee,
	"melee samples must use the melee slider");
static_assert(ClassifySoundVolumeSample("weapons/chainsaw/chainsaw_start_1.wav") == SoundVolumeGroup::Chainsaw,
	"chainsaw must use its own slider");
static_assert(ClassifySoundVolumeSample("weapons/cricketbat/melee_cricket_bat_01.wav") == SoundVolumeGroup::Melee,
	"the shipped cricket-bat directory must use the melee slider");
static_assert(ClassifySoundVolumeSample("player/survivor/swing/Swish_WeaponSwing_Swipe6.wav") == SoundVolumeGroup::Melee,
	"shared survivor melee swings must use the melee slider");
static_assert(ClassifySoundVolumeSample("player/survivor/hit/rifle_swing_hit_infected1.wav") == SoundVolumeGroup::Melee,
	"vanilla shove / survivor hit samples must use the melee slider");
static_assert(ClassifySoundVolumeSample(")player/hunter/voice/attack/hunter_attackmix_01.wav") == SoundVolumeGroup::SpecialInfected,
	"special-infected paths must use the special slider");
static_assert(ClassifySoundVolumeSample("npc/witch/voice/attack/female_distantscream1.wav") == SoundVolumeGroup::Witch,
	"witch paths must use the witch slider");
static_assert(ClassifySoundVolumeSample("player/tank/voice/pain/tank_pain_01.wav") == SoundVolumeGroup::Tank,
	"tank paths must use the tank slider");
static_assert(ClassifySoundVolumeSample("npc/infected/action/rage/female/rage_68.wav") == SoundVolumeGroup::CommonInfected,
	"common-infected paths must use the common slider");
static_assert(ClassifySoundVolumeSample("player/survivor/voice/producer/thanks01.wav") == SoundVolumeGroup::SurvivorVoice,
	"survivor speech must use the voice slider");
static_assert(ClassifySoundVolumeSample("player/footsteps/concrete1.wav") == SoundVolumeGroup::Footsteps,
	"footsteps must use the movement slider");
static_assert(ClassifySoundVolumeSample("weapons/molotov/fire_loop_1.wav") == SoundVolumeGroup::Throwables,
	"molotov samples must use the throwable slider");
static_assert(ClassifySoundVolumeSample("weapons/pipe_bomb/beep.wav") == SoundVolumeGroup::Throwables,
	"pipe bomb samples must use the throwable slider");
static_assert(ClassifySoundVolumeSample("ambient/atmosphere/town_ambience.wav") == SoundVolumeGroup::Ambient,
	"ambient samples must use the ambient slider");
static_assert(ClassifySoundVolumeSample("ui/menu_click01.wav") == SoundVolumeGroup::Ui,
	"ui samples must use the ui slider");
static_assert(ClassifySoundVolumeSample("buttons/button14.wav") == SoundVolumeGroup::Ui,
	"button samples must use the ui slider");
static_assert(ClassifySoundVolumeSample("vehicles/helicopter_start.wav") == SoundVolumeGroup::Vehicles,
	"vehicle samples must use the vehicle slider");
static_assert(ClassifySoundVolumeSample("ambient/machines/c130_propeller_loop.wav") == SoundVolumeGroup::Vehicles,
	"parish C130-style propeller loops must use the vehicle slider");
static_assert(ClassifySoundVolumeSample("player/items/pain_pills/pills_deploy_1.wav") == SoundVolumeGroup::Items,
	"item samples must use the item slider");
static_assert(ClassifySoundVolumeSample("emsc/dryfire_rifle.mp3") == SoundVolumeGroup::ScriptCue,
	"dry-fire cues must use the ammo cue slider");
static_assert(ClassifySoundVolumeSample("lasc/click.mp3") == SoundVolumeGroup::ScriptCue,
	"low-ammo clicks must use the ammo cue slider");
static_assert(ClassifySoundVolumeSample("weapons/spent_mags/handguns/generic_mag1.wav") == SoundVolumeGroup::ScriptCue,
	"magazine drops must use the ammo cue slider");
static_assert(ClassifySoundVolumeSample("custom/server/alert.wav") == SoundVolumeGroup::None,
	"unknown custom sounds must remain unchanged");

int* SoundVolumePercentPtr(int menuSelection) {
	switch (menuSelection) {
	case 0: return &g_optClientGunfireVol;
	case 1: return &g_optClientWeaponHandlingVol;
	case 2: return &g_optClientMeleeVol;
	case 3: return &g_optClientChainsawVol;
	case 4: return &g_optClientFootstepVol;
	case 5: return &g_optClientSurvivorVoiceVol;
	case 6: return &g_optClientSpecialInfectedVol;
	case 7: return &g_optClientCommonInfectedVol;
	case 8: return &g_optClientTankVol;
	case 9: return &g_optClientWitchVol;
	case 10: return &g_optClientExplosionVol;
	case 11: return &g_optClientThrowableVol;
	case 12: return &g_optClientAmbientVol;
	case 13: return &g_optClientUiVol;
	case 14: return &g_optClientVehicleVol;
	case 15: return &g_optClientItemVol;
	case 16: return &g_optClientScriptCueVol;
	default: return nullptr;
	}
}

static int* AudioMixerPercentPtr(int index) {
	if (index >= 1 && index <= kSoundVolumeSliderCount)
		return SoundVolumePercentPtr(index - 1);
	if (index == kSoundVolumeSliderCount + 1)
		return &g_optSfxVol;
	if (index == kSoundVolumeSliderCount + 2)
		return SafeMusicVolumePtr();
	if (index == kSoundVolumeSliderCount + 3) return LastMusicVolumePtr();
	return nullptr;
}

void AudioMixerPushConVars() {
	if (g_audioMixerVars[0])
		CvarPokeFloatValue(g_audioMixerVars[0], g_optClientSoundVolume ? 1.f : 0.f);
	for (int i = 1; i < kAudioMixerConVarCount; ++i) {
		int* value = AudioMixerPercentPtr(i);
		if (value && g_audioMixerVars[i])
			CvarPokeFloatValue(g_audioMixerVars[i], (float)*value);
	}
}

static void AudioMixerSyncFromConVars() {
	const DWORD now = GetTickCount();
	if (g_audioMixerSyncAt && (LONG)(now - g_audioMixerSyncAt) < 0) return;
	g_audioMixerSyncAt = now + 100;
	BackgroundSyncVolumeFromConVar();
	bool changed = false;
	if (g_audioMixerVars[0]) {
		const int enabled = ConVarReadIntBounded(g_audioMixerVars[0], 0, 1);
		if (enabled >= 0 && (enabled != 0) != g_optClientSoundVolume) {
			g_optClientSoundVolume = enabled != 0;
			changed = true;
		}
	}
	for (int i = 1; i < kAudioMixerConVarCount; ++i) {
		int* value = AudioMixerPercentPtr(i);
		if (!value || !g_audioMixerVars[i]) continue;
		const int volume = ConVarReadIntBounded(g_audioMixerVars[i], 0, 100);
		if (volume >= 0 && volume != *value) {
			*value = volume;
			changed = true;
		}
	}
	if (changed) {
		g_settingsDirty = true;
		g_settingsSaveAt = now + 800;
	}
}

static bool SoundVolumesWanted() {
	// Master off, or every slider at 100%, is the no-hook state.
	if (!g_optClientSoundVolume) return false;
	for (int i = 0; i < kSoundVolumeSliderCount; ++i) {
		const int* value = SoundVolumePercentPtr(i);
		if (value && *value != 100) return true;
	}
	return false;
}

static int SoundVolumePercent(SoundVolumeGroup group) {
	switch (group) {
	case SoundVolumeGroup::Gunfire: return g_optClientGunfireVol;
	case SoundVolumeGroup::WeaponHandling: return g_optClientWeaponHandlingVol;
	case SoundVolumeGroup::Melee: return g_optClientMeleeVol;
	case SoundVolumeGroup::Chainsaw: return g_optClientChainsawVol;
	case SoundVolumeGroup::Footsteps: return g_optClientFootstepVol;
	case SoundVolumeGroup::SurvivorVoice: return g_optClientSurvivorVoiceVol;
	case SoundVolumeGroup::SpecialInfected: return g_optClientSpecialInfectedVol;
	case SoundVolumeGroup::CommonInfected: return g_optClientCommonInfectedVol;
	case SoundVolumeGroup::Tank: return g_optClientTankVol;
	case SoundVolumeGroup::Witch: return g_optClientWitchVol;
	case SoundVolumeGroup::Explosions: return g_optClientExplosionVol;
	case SoundVolumeGroup::Throwables: return g_optClientThrowableVol;
	case SoundVolumeGroup::Ambient: return g_optClientAmbientVol;
	case SoundVolumeGroup::Ui: return g_optClientUiVol;
	case SoundVolumeGroup::Vehicles: return g_optClientVehicleVol;
	case SoundVolumeGroup::Items: return g_optClientItemVol;
	case SoundVolumeGroup::ScriptCue: return g_optClientScriptCueVol;
	default: return 100;
	}
}

static float ScaleClassifiedSoundVolume(const char* sample, float volume) {
	// All sliders at 100% are the disabled state. The common sound path then
	// avoids touching the sample string entirely.
	if (!SoundVolumesWanted()) return volume;
	const int pct = SoundVolumePercent(ClassifySoundVolumeSample(sample));
	if (pct == 100) return volume;
	float out = volume * ((float)pct / 100.f);
	if (out < 0.f) out = 0.f;
	if (out > 1.f) out = 1.f;
	return out;
}

// Same IEngineSound EmitSound chain as gunfire volume. Idle-flashlight mute
// scales that click to 0 on this path; gunfire keeps its own sample filter.
static bool IdleFlashMuteActive() {
	if (g_idleFlashMuteUntil && (LONG)(GetTickCount() - g_idleFlashMuteUntil) < 0)
		return true;
	// Engine can play the click while applying possession, before bot_player_replace.
	return g_optClientIdleFlashlight && IdleFlashlightStateLive();
}

static bool IsFlashlightSample(const char* sample) {
	// update/ overrides Off to items/flashlight2.wav; base pak used flashlight1.wav.
	// Script names are Player.FlashlightOn/Off. One substring covers all of them.
	return SoundSampleContains(sample, "flashlight");
}

static float ScaleEmitSoundVolume(int channel, const char* sample, float volume) {
	(void)channel;
	if (IdleFlashMuteActive() && IsFlashlightSample(sample))
		return 0.f;
	// Client EmitSound continues into the shared start. Scaling in both places
	// would apply the slider twice. The start hook owns category volume once it
	// is installed; this path remains the fallback when that signature misses.
	if (g_soundStartHooked.load(std::memory_order_acquire))
		return volume;
	return ScaleClassifiedSoundVolume(sample, volume);
}

// CSfxTable::GetName is thiscall and returns with ret 8. A normal __thiscall
// pointer would pop those 8 bytes twice. Prologue check is cmp [ecx+4], 0xFFFF.
extern "C" void __declspec(naked) SkeetoCallSfxGetName(void* self, void* fn, char* buf, int len) {
	__asm {
		push ebp
		mov ebp, esp
		mov ecx, dword ptr [ebp + 8]
		mov eax, dword ptr [ebp + 12]
		push dword ptr [ebp + 20]
		push dword ptr [ebp + 16]
		call eax
		pop ebp
		ret
	}
}

static bool SfxObjectName(void* sfx, char* buf, int cap) {
	if (!sfx || !buf || cap < 2) return false;
	buf[0] = 0;
	__try {
		void** vt = *(void***)sfx;
		auto* code = (const uint8_t*)vt[0];
		if (code[0] != 0x55 || code[1] != 0x8B || code[2] != 0xEC
			|| code[3] != 0x81 || code[4] != 0x79 || code[5] != 0x04
			|| code[6] != 0xFF || code[7] != 0xFF || code[8] != 0x00 || code[9] != 0x00)
			return false;
		SkeetoCallSfxGetName(sfx, (void*)code, buf, cap);
		buf[cap - 1] = 0;
		return buf[0] != 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		buf[0] = 0;
		return false;
	}
}

// Latest gunfire path seen by S_StartSound. The hook only publishes the name.
// Paint emits the layer. Seqlock avoids a torn path.
static char g_gunFeelNoted[160]{};
static std::atomic<unsigned> g_gunFeelNoteSeq{0};
static std::atomic<DWORD> g_gunFeelNoteAt{0};
char g_gunFeelTail[160]{};
DWORD g_gunFeelTailAt = 0;
int g_gunFeelTailPitch = 100;
float g_gunFeelTailVol = 0.f;
DWORD g_gunFeelWaitUntil = 0;
DWORD g_gunFeelWaitSince = 0;

void GunFeelStop() {
	g_gunFeelWaitUntil = 0;
	g_gunFeelTailAt = 0;
	g_gunFeelTail[0] = 0;
}

static void GunFeelNoteGunfire(const char* name) {
	if (!g_optGunFeel || !name || !name[0]) return;
	const char* clean = NormalizeSoundSample(name);
	if (!clean[0] || !_strnicmp(clean, "skeeto/", 7)) return;
	if (ClassifySoundVolumeSample(clean) != SoundVolumeGroup::Gunfire) return;
	const unsigned seq = g_gunFeelNoteSeq.load(std::memory_order_relaxed);
	g_gunFeelNoteSeq.store(seq + 1, std::memory_order_release);
	strncpy(g_gunFeelNoted, clean, sizeof(g_gunFeelNoted) - 1);
	g_gunFeelNoted[sizeof(g_gunFeelNoted) - 1] = 0;
	g_gunFeelNoteAt.store(GetTickCount(), std::memory_order_relaxed);
	g_gunFeelNoteSeq.store(seq + 2, std::memory_order_release);
}

bool GunFeelCopyNoted(char* out, int cap, DWORD* atOut) {
	if (!out || cap < 2) return false;
	out[0] = 0;
	if (atOut) *atOut = 0;
	for (int attempt = 0; attempt < 2; ++attempt) {
		const unsigned a = g_gunFeelNoteSeq.load(std::memory_order_acquire);
		if (a & 1u) continue;
		const DWORD at = g_gunFeelNoteAt.load(std::memory_order_relaxed);
		strncpy(out, g_gunFeelNoted, cap - 1);
		out[cap - 1] = 0;
		const unsigned b = g_gunFeelNoteSeq.load(std::memory_order_acquire);
		if (a == b && out[0] && at) {
			if (atOut) *atOut = at;
			return true;
		}
	}
	return false;
}

// edi at S_StartSound entry is the channel params. +0x0C is CSfxTable*, +0x28 is volume.
extern "C" void __cdecl SkeetoScaleSoundStartVolume(void* params) {
	if (!params) return;
	if (!SoundVolumesWanted() && !IdleFlashMuteActive() && !SafeMusicHookWanted()
		&& !g_optGunFeel) return;
	__try {
		void* sfx = *(void**)((uint8_t*)params + 0x0C);
		char name[0x104];
		if (!SfxObjectName(sfx, name, (int)sizeof(name))) return;
		float* volume = (float*)((uint8_t*)params + 0x28);
		if (g_optGunFeel) GunFeelNoteGunfire(name);
		if (SafeMusicReplaceStockSample(name)) {
			*volume = 0.f;
			return;
		}
		if (IdleFlashMuteActive() && IsFlashlightSample(name)) {
			*volume = 0.f;
			return;
		}
		if (SoundVolumesWanted())
			*volume = ScaleClassifiedSoundVolume(name, *volume);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
	}
}

static void __fastcall Hooked_EngineSoundEmitLevel(void* ecx, void* edx, void* filter,
	int entIndex, int channel, const char* sample, float volume, float soundLevel,
	int flags, int pitch, const float* origin, const float* direction,
	void* origins, bool updatePositions, float soundTime, int speakerEntity) {
	(void)edx;
	const bool internal = g_engineSoundInternalHooked.load(std::memory_order_acquire);
	const float vol = internal ? volume : ScaleEmitSoundVolume(channel, sample, volume);
	if (vol <= 0.f && IdleFlashMuteActive() && IsFlashlightSample(sample))
		return;
	if (g_origEngineSoundEmitLevel && (void*)g_origEngineSoundEmitLevel != (void*)&Hooked_EngineSoundEmitLevel) {
		g_origEngineSoundEmitLevel(ecx, filter, entIndex, channel, sample,
			vol, soundLevel, flags, pitch,
			origin, direction, origins, updatePositions, soundTime, speakerEntity);
	}
}

static void __fastcall Hooked_EngineSoundEmitAtten(void* ecx, void* edx, void* filter,
	int entIndex, int channel, const char* sample, float volume, float attenuation,
	int flags, int pitch, const float* origin, const float* direction,
	void* origins, bool updatePositions, float soundTime, int speakerEntity) {
	(void)edx;
	const bool internal = g_engineSoundInternalHooked.load(std::memory_order_acquire);
	const float vol = internal ? volume : ScaleEmitSoundVolume(channel, sample, volume);
	if (vol <= 0.f && IdleFlashMuteActive() && IsFlashlightSample(sample))
		return;
	if (g_origEngineSoundEmitAtten && (void*)g_origEngineSoundEmitAtten != (void*)&Hooked_EngineSoundEmitAtten) {
		g_origEngineSoundEmitAtten(ecx, filter, entIndex, channel, sample,
			vol, attenuation, flags, pitch,
			origin, direction, origins, updatePositions, soundTime, speakerEntity);
	}
}

static void __fastcall Hooked_EngineSoundEmitInternal(void* ecx, void* edx, void* filter,
	int entIndex, int channel, const char* sample, float volume, float soundLevel,
	int flags, int pitch, const float* origin, const float* direction,
	void* origins, bool updatePositions, float soundTime, int speakerEntity) {
	(void)edx;
	const float vol = ScaleEmitSoundVolume(channel, sample, volume);
	if (vol <= 0.f && IdleFlashMuteActive() && IsFlashlightSample(sample))
		return;
	EngineSoundEmitFn original = g_origEngineSoundEmitInternal;
	if (original && (void*)original != (void*)&Hooked_EngineSoundEmitInternal) {
		original(ecx, filter, entIndex, channel, sample,
			vol, soundLevel, flags, pitch,
			origin, direction, origins, updatePositions, soundTime, speakerEntity);
	}
}

static void UninstallGunfireVolumeHook() {
	if (!g_engineSoundHooked || SoundVolumesWanted() || g_optClientIdleFlashlight)
		return;
	if (!g_engineSound || !g_paintTid || GetCurrentThreadId() != g_paintTid)
		return;
	void** vt = *(void***)g_engineSound;
	if (!vt) return;
	// Only restore slots that still point at us. Another hook installed later stays.
	if (vt[kVmtEngineSoundEmitLevel] == (void*)&Hooked_EngineSoundEmitLevel
		&& g_origEngineSoundEmitLevel)
		VtProtectWrite(&vt[kVmtEngineSoundEmitLevel], (void*)g_origEngineSoundEmitLevel, nullptr);
	if (vt[kVmtEngineSoundEmitAtten] == (void*)&Hooked_EngineSoundEmitAtten
		&& g_origEngineSoundEmitAtten)
		VtProtectWrite(&vt[kVmtEngineSoundEmitAtten], (void*)g_origEngineSoundEmitAtten, nullptr);
	g_engineSoundHooked = false;
}

static void InstallGunfireVolumeHook() {
	// This VMT hook is the conservative fallback for engine builds where the
	// validated EmitSoundInternal signature is unavailable.
	if (g_engineSoundInternalHooked.load(std::memory_order_acquire)) return;
	UninstallGunfireVolumeHook();
	if (!g_engineSoundHooked && !SoundVolumesWanted() && !g_optClientIdleFlashlight)
		return;
	if (g_engineSoundHooked)
		return;
	// Hook installation is not frame-critical. If the interface/vtable is not
	// ready yet, retry at a bounded cadence instead of repeating interface and
	// executable-page validation (and potentially logging) on every Paint.
	static DWORD s_retryAt = 0;
	const DWORD now = GetTickCount();
	if (s_retryAt && (LONG)(now - s_retryAt) < 0)
		return;
	auto retryLater = [&]() { s_retryAt = now + 1000u; };
	if (!g_engineSound || !g_paintTid || GetCurrentThreadId() != g_paintTid) {
		retryLater();
		return;
	}
	void** vt = *(void***)g_engineSound;
	if (!vt) {
		retryLater();
		return;
	}
	void* levelPrev = nullptr;
	void* attenPrev = nullptr;
	if (vt[kVmtEngineSoundEmitLevel] == (void*)&Hooked_EngineSoundEmitLevel) {
		g_engineSoundHooked = true;
		s_retryAt = 0;
		return;
	}
	if (!IsExec(vt[kVmtEngineSoundEmitLevel]) || !IsExec(vt[kVmtEngineSoundEmitAtten])) {
		Log("gunfire volume hook skipped: invalid EmitSound vtable level=%p atten=%p",
			vt[kVmtEngineSoundEmitLevel], vt[kVmtEngineSoundEmitAtten]);
		retryLater();
		return;
	}
	if (!VtProtectWrite(&vt[kVmtEngineSoundEmitLevel], (void*)&Hooked_EngineSoundEmitLevel, &levelPrev)) {
		retryLater();
		return;
	}
	if (!VtProtectWrite(&vt[kVmtEngineSoundEmitAtten], (void*)&Hooked_EngineSoundEmitAtten, &attenPrev)) {
		VtProtectWrite(&vt[kVmtEngineSoundEmitLevel], levelPrev, nullptr);
		retryLater();
		return;
	}
	if (!levelPrev || !attenPrev || levelPrev == (void*)&Hooked_EngineSoundEmitLevel
		|| attenPrev == (void*)&Hooked_EngineSoundEmitAtten) {
		Log("gunfire volume hook skipped: invalid original level=%p atten=%p", levelPrev, attenPrev);
		VtProtectWrite(&vt[kVmtEngineSoundEmitLevel], levelPrev, nullptr);
		VtProtectWrite(&vt[kVmtEngineSoundEmitAtten], attenPrev, nullptr);
		retryLater();
		return;
	}
	g_origEngineSoundEmitLevel = (EngineSoundEmitFn)levelPrev;
	g_origEngineSoundEmitAtten = (EngineSoundEmitFn)attenPrev;
	g_engineSoundHooked = true;
	s_retryAt = 0;
	Log("engine sound fallback hook installed: EmitSound VMT[%d,%d] volumeMix=%d idleFlashMute=%d",
		kVmtEngineSoundEmitLevel, kVmtEngineSoundEmitAtten, SoundVolumesWanted() ? 1 : 0,
		g_optClientIdleFlashlight ? 1 : 0);
}

// Necola eats 0–9 in IN_KeyEvent only while its menu is visible, then always
// calls Original. Same rule: chain VMT[19] once from Paint, never heal, never
// SaveSettings / ClientCmd inside the detour. Menu UI still uses Paint
// GetAsyncKeyState (physical keys > rebound slot binds stay correct).
using InKeyEventFn = int(__fastcall*)(void*, void*, int, int, const char*);
static InKeyEventFn g_origInKeyEvent = nullptr;
static void* g_hookInKeyEvent = nullptr;
static bool g_inKeyEventHooked = false;
static constexpr int kVmtInKeyEvent = 19;

static bool MenuEatsButtonCode(int keynum) {
	// Source ButtonCode_t (inputsystem): only menu-relevant keys. Never WASD.
	if(g_menuPage==kMenuPagePluginPage && keynum==28)return true; // R refresh owns this key only on the plugin page.
	if (keynum >= 1 && keynum <= 10) return true;   // KEY_0 .. KEY_9
	if (keynum >= 37 && keynum <= 46) return true;  // KEY_PAD_0 .. KEY_PAD_9
	if (keynum == 49 || keynum == 50) return true;  // pad minus / plus
	if (keynum == 62 || keynum == 63) return true;  // KEY_MINUS / KEY_EQUAL
	if (keynum == 70) return true;                  // KEY_ESCAPE
	if (keynum == 53 && g_optForceMenuBind) return true; // KEY_LBRACKET `[`
	if (keynum >= 88 && keynum <= 91) return true;  // arrows (page / HUD nudge)
	return false;
}

static int __fastcall Hooked_InKeyEvent(void* ecx, void* edx, int eventcode, int keynum,
	const char* pszCurrentBinding) {
	(void)eventcode;
	if (!g_optForceMenuBind && keynum == 53 && pszCurrentBinding
		&& _stricmp(pszCurrentBinding, "skeeto_menu") == 0)
		g_menuBracketPendingAt.store(GetTickCount(), std::memory_order_release);
	if (g_menuVisible && !g_menuParked && MenuEatsButtonCode(keynum))
		return 0;
	if (skeeto_nav::Editing() && ((keynum >= 88 && keynum <= 91)
		|| (!skeeto_nav::WorldHudEditing() && (keynum == 12 || keynum == 29))))
		return 0;
	if (skeeto_nav::RadarEditing() && ((keynum >= 88 && keynum <= 91)
		|| keynum == 49 || keynum == 50 || keynum == 62 || keynum == 63 || keynum == 64 || keynum == 70 || keynum == 67
		|| keynum == 28)) // arrows, size, Enter/Esc/Tab, R; no settings IO in the hook.
		return 0;
	if (g_origInKeyEvent && (void*)g_origInKeyEvent != g_hookInKeyEvent)
		return g_origInKeyEvent(ecx, edx, eventcode, keynum, pszCurrentBinding);
	// No valid orig: do not return 0 (that eats every key). Pass through.
	return 1;
}

static void InstallMenuKeyEatOnce() {
	if (g_inKeyEventHooked) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	// A rejected vtable write retries at 1 Hz. Interface-not-ready still returns
	// immediately so the first available client object is hooked on that Paint.
	static DWORD retryAt = 0;
	if (retryAt && (LONG)(GetTickCount() - retryAt) < 0) return;
	void* bc = g_baseClient ? g_baseClient : GetIface("client.dll", "VClient016");
	if (!bc) return;
	g_baseClient = bc;
	void** vt = *(void***)bc;
	if (!vt) return;
	if (!g_hookInKeyEvent)
		g_hookInKeyEvent = (void*)&Hooked_InKeyEvent;
	if (vt[kVmtInKeyEvent] == g_hookInKeyEvent) {
		g_inKeyEventHooked = true;
		return;
	}
	void* prev = nullptr;
	if (!VtProtectWrite(&vt[kVmtInKeyEvent], g_hookInKeyEvent, &prev)) {
		if (!retryAt) Log("IN_KeyEvent hook deferred: vtable protection failed");
		retryAt = GetTickCount() + 1000u;
		return;
	}
	retryAt = 0;
	if (!prev || prev == g_hookInKeyEvent || !IsExec(prev)) {
		g_origInKeyEvent = nullptr;
		g_inKeyEventHooked = true;
		Log("IN_KeyEvent skip orig=%p — unhandled keys return 1", prev);
		return;
	}
	g_origInKeyEvent = (InKeyEventFn)prev;
	g_inKeyEventHooked = true;
	Log("IN_KeyEvent chained once orig=%p", prev);
}

// Do NOT hook LevelShutdown (exit dialog). Catalog is loaded once on the game thread
// (Paint / first Ensure). LevelInit only registers particle *names* via
// PrecacheParticleSystem (same as Necola) — FindParticleSystem is not enough.
// Overlay / VTF: no warmup; r_screenoverlay at combat time is enough.
static bool __fastcall Hooked_ServerLevelInit(void* ecx, void* edx,
	const char* map, const char* ents, const char* oldLevel, const char* landmark,
	bool loadGame, bool background) {
	g_fastLoadLocalTransitionPending.store(false, std::memory_order_release);
	FastLoadBeginLocalReady(background);
	Log("listen: ServerGameDLL LevelInit map=%s (this process is host)", map ? map : "?");
	ListenLocalNotifyServerLevelInit();
	const bool loaded = !g_origServerLevelInit || g_origServerLevelInit(ecx, edx, map, ents, oldLevel, landmark, loadGame, background);
	if (!loaded) skload::EndLocalReadyDelay();
	g_fastLoadLocalLevel.store(loaded && !background, std::memory_order_relaxed);
	g_fastLoadLocalLevelEdge.store(true, std::memory_order_release);
	return loaded;
}

static void __fastcall Hooked_ServerLevelShutdown(void* ecx, void* edx) {
	g_fastLoadLocalLevel.store(false, std::memory_order_relaxed);
	g_fastLoadLocalLevelEdge.store(true, std::memory_order_release);
	g_fastLoadLocalTransitionPending.store(false, std::memory_order_release);
	if (g_run.load(std::memory_order_relaxed)
		&& GetCurrentThreadId()==skload::g_ownerThread.load(std::memory_order_relaxed)
		&& skvpkexp::g_controller.enabled)
		skvpkexp::g_controller.BeginLoad();
	// Restore before the next map's scripts can assign their own setting.
	// A foreign callback only publishes the edge for the established Paint thread.
	if (g_run.load(std::memory_order_relaxed) && GetCurrentThreadId()==skload::g_ownerThread.load(std::memory_order_relaxed)
		&& skload::g_localTransitionWait.owned)
		skload::g_localTransitionWait.End(GetModuleHandleA("server.dll"));
	if (g_run.load(std::memory_order_relaxed))
		ListenLocalNotifyServerLevelShutdown();
	if (g_origServerLevelShutdown)
		g_origServerLevelShutdown(ecx, edx);
	if (g_run.load(std::memory_order_relaxed)) skload::EndLocalReadyDelay();

}

void EnsureServerGameHooks() {
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!GetModuleHandleA("server.dll")) return;
	if (!g_hookServerLevelInit)
		g_hookServerLevelInit = (void*)&Hooked_ServerLevelInit;
	if (!g_hookServerLevelShutdown)
		g_hookServerLevelShutdown = (void*)&Hooked_ServerLevelShutdown;
	void* sg = GetIface("server.dll", "ServerGameDLL005");
	if (!sg || !IfaceAlive(sg)) return;
	void** vt = *(void***)sg;
	if (!vt) return;
	if (vt[2] != g_hookServerLevelInit) {
		void* prev = nullptr;
		if (VtProtectWrite(&vt[2], g_hookServerLevelInit, &prev)) {
			if (prev && prev != (void*)g_origServerLevelInit)
				g_origServerLevelInit = (ServerLevelInitFn)prev;
		}
	}
	if (vt[6] != g_hookServerLevelShutdown) {
		void* prev = nullptr;
		if (VtProtectWrite(&vt[6], g_hookServerLevelShutdown, &prev)) {
			if (prev && prev != (void*)g_origServerLevelShutdown)
				g_origServerLevelShutdown = (ServerLevelShutdownFn)prev;
		}
	}
	if (!g_serverLevelHookLogged && g_origServerLevelInit) {
		g_serverLevelHookLogged = true;
		Log("ServerGameDLL005 hooked LevelInit orig=%p LevelShutdown orig=%p",
			(void*)g_origServerLevelInit, (void*)g_origServerLevelShutdown);
	}
}

static void __fastcall Hooked_LevelInitPreEntity(void* ecx, void* edx, const char* mapName) {
	if((skvpkexp::g_controller.enabled&1u) && GetCurrentThreadId()==skload::g_ownerThread.load(std::memory_order_relaxed))
		skvpkexp::g_controller.SetMap(mapName);
	g_campaignMapEpoch.fetch_add(1, std::memory_order_relaxed);
	TpsAimRequestReset();
	// Drop the previous chapter's entity cache before the engine starts rebuilding
	// client entities. The hook itself is shared by the class vtable, but the
	// cached pawn pointers are chapter-local and must not survive address reuse.
	SurvivorGlowUnhook();
	if (g_origLevelInitPre)
		g_origLevelInitPre(ecx, edx, mapName);

	// Loading Paint and round_start may both be absent across a chapter load.
	// Retire the previous trigger edge on the next Paint even in that case.
	LastMusicOnLevelInit();

	if (!g_run.load(std::memory_order_relaxed) || !g_ready.load(std::memory_order_relaxed))
		return;
	ListenOnLevelInit();
	MainUiConsumeExpertPending();
	MainUiQuickTestLoadoutLevelInit(mapName);
	if (!GetModuleHandleA("client.dll") || !GetModuleHandleA("engine.dll"))
		return;

	CrashMark(kBcLevelInit);
	// round_start is not guaranteed across chapter loads; retire TAB's per-round counters here too.
	TabBoardResetCheckpointKills(false);
	// Coalesce all chapter-edge event-manager/recv resets onto the next Paint.
	// LevelInit is a game-thread hook, but the event manager can still rebuild
	// later in the transition; the Paint pump is the stable common boundary.
	HudMapEnterStableArm("LevelInit");
	g_overlayBoundaryClearPending.store(true, std::memory_order_release);
	ElimOnChapterLoad(mapName);

	PurePolicyRecheck("level_init");

	if (SkeetoFeaturesOn()) {
		const DWORD t0 = GetTickCount();
		// Process-lifetime loose catalog only. Optional workshop recovery is
		// owned by Paint and the native addon-completion signal, never this hook.
		DlcEnsureCatalog(g_gameL4d2Dir, false);
		PrecacheSelectedParticles("levelinit");
		Log("LevelInit catalog+precache dt=%ums styles=%d loose=%d GAME=%d catalogMs=%d",
			GetTickCount() - t0,
			DlcGetCatalog()->count,
			DlcLastLooseJsonCount(),
			DlcLastEngineJsonCount(),
			DlcLastReloadMs());
	}
	SpotlightVisionReset(); // renderer clears keyed dlights with the old world
	ClientUxClearNoCorpseTracks();
	ClientUxDissolveDrop();
	ClientUxAcidOutlineClear();
	// Corpse limits must be active before the first death in this map. Other
	// client/render Cvars are reapplied on the first non-loading game Paint.
	if (g_optClientNoCorpseSi || g_optClientNoCorpseCi)
		ClientUxApplyNoCorpseCvars(true);
	ClientUxDmgReset();
	ClientUxClearDelayedSfx();
	ClientUxClearScreenFadeKind(1);
	ClientUxClearScreenFadeKind(2);
	g_silentSiSoundsPrepared = false;
	SilentSiClear();
	TongueCutHudClear();
	if (g_optClientSilentSi)
		SilentSiPrepareSounds();
	WorldNoticeClear();
	TankRockNoticeClear();
	WorldTankPredictClear();
	HazHudClearZones();
	HudHideInvalidate();
	TeamHudResetSurvivorSetCache();
	TeamHudResetRuntimeState();
	TeamHudMatFlush();
	RoundTimerOnStart();
	FinaleRescueHudClear();
	DirectorPhaseHudReset();
	g_xhairHideUntil = GetTickCount() + 400;
	g_xhairHideScene.store(true, std::memory_order_relaxed);
}

// Hide stock HUD in pieces. Never set WEAPONSELECTION / NEEDSUIT / PLAYERDEAD /
// INVEHICLE / HIDEHUD_ALL — those make slot1–5 stop working.
// Never poke HIDEHUD_MISCSTATUS — that also hides CHudMenu (SourceMod Admin Menu
// and other numbered server menus). Team / weapon / pickup: VGUI named panels only.
static constexpr int kHideHudMask =
	(1 << 3);   // HEALTH (legacy; no longer pinned — kept for restore of old sessions)
// Remote-server only: defer vgui walks + entity HUD while pawn/observer settle after idle-swap.
static void IdleSwapHudClearQuiet() {
	g_idleSwapHudQuietUntil = 0;
}

bool IdleSwapHudQuietActive() {
	if (ListenIsHost()) return false;
	const DWORD until = g_idleSwapHudQuietUntil;
	if (!until) return false;
	const DWORD now = GetTickCount();
	if ((LONG)(now - until) >= 0) {
		IdleSwapHudClearQuiet();
		return false;
	}
	// Do not end early on one observer/team sample: remote idle/takeover snapshots can
	// flip several times while VGUI destroys and recreates survivor panels.
	return true;
}

static void IdleSwapHudBeginQuiet(const char* why, DWORD ms) {
	if (!why || !ms || ListenIsHost()) return;
	const DWORD now = GetTickCount();
	const bool alreadyQuiet = g_idleSwapHudQuietUntil
		&& (LONG)(now - g_idleSwapHudQuietUntil) < 0;
	// Remote servers can emit a burst of alternating replace events for one
	// transition. Coalesce the burst; synchronous logging here caused visible hitches.
	if (alreadyQuiet) return;
	g_idleSwapHudQuietUntil = now + ms;
	Log("idle-swap hud quiet max=%lums [%s] listen=0", (unsigned long)ms, why);
}

static void IdleSwapHudOnSwapEvent(const char* evName, int playerUid, int botUid) {
	if (ListenIsHost()) return; // remote server idle/takeover only
	if (!evName || (playerUid <= 0 && botUid <= 0)) return;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	if (g_localUserId <= 0 || (playerUid != g_localUserId && botUid != g_localUserId))
		return;
	const bool takeover = (evName[0] == 'b'); // bot_player_replace
	const DWORD ms = takeover ? 700u : 400u;
	IdleSwapHudBeginQuiet(evName, ms);
}

static void HudPostMissionQuietBegin(const char* why) {
	SiPresenceHudRequestReset();
	g_hudTransitionQuiet.store(true, std::memory_order_relaxed);
	if (g_hudPostMissionQuiet) return;
	g_hudPostMissionQuiet = true;
	// The static crosshair is an ownerless topmost layered window.  Do not carry
	// that HWND across renderer/map transitions: its UI thread will release it
	// now, and XhairTick recreates it when the new map is no longer loading.
	XhairResetWindowOnBoundary();
	Log("hud post-mission quiet on [%s]", why ? why : "?");
}

static void HudPostMissionQuietClear(const char* why) {
	g_hudTransitionQuiet.store(false, std::memory_order_relaxed);
	if (!g_hudPostMissionQuiet) return;
	g_hudPostMissionQuiet = false;
	Log("hud post-mission quiet off [%s]", why ? why : "?");
}

static void HudMapEnterStableArm(const char* why) {
	g_localDebugHitboxesApplied = false;
	SiPresenceHudRequestReset();
	if (LaserRoundNoticeEnabled()) LaserRoundRequestArm(); // LevelInit also covers loads with no loading Paint.
	if (why && !strcmp(why, "LevelInit"))
		g_mapRoundStartSeen = false;
	else if (why && !strcmp(why, "round_start"))
		g_mapRoundStartSeen = true;
	g_levelInitResetRequestedAt.store(GetTickCount(), std::memory_order_relaxed);
	g_mapEnterGameThreadResetPending.store(true, std::memory_order_release);
	g_mapEnterCvarReapplyPending.store(true, std::memory_order_release);
	// Drop free-cam flight / FPB decorate before the first new-map view; Paint may lag one frame.
	if (GetCurrentThreadId() == g_paintTid || !g_paintTid) {
		FreeCamEndSession();
		FpbEndSession();
	}
	HudPostMissionQuietClear(why);
}

bool IdleSwapDeferEntityHud(bool menuPreview) {
	if (menuPreview) return false;
	if (g_hudPostMissionQuiet) return true;
	return IdleSwapHudQuietActive();
}

// In-game vgui apply (SetVisible hide/show). Must not use g_paintInGame — HudHideTick runs before PaintCacheLocalPawn updates it.
static void PaintCacheLocalPawn() {
	const bool connected = g_engine && EngConnected();
	const bool ingame = g_engine && EngInGame();
	const bool loading = EngDrawingLoading();
	g_paintConnected.store(connected, std::memory_order_relaxed);
	g_paintLoading.store(loading, std::memory_order_relaxed);
	g_paintInGame.store(ingame && !loading, std::memory_order_relaxed);
	LoadChatTimePump(loading, ingame, connected);
	if (!ingame) {
		g_dbgLocalEnt.store(0, std::memory_order_relaxed);
		g_dbgLifeState.store(-1, std::memory_order_relaxed);
		g_dbgLocalTeam.store(-1, std::memory_order_relaxed);
		g_dbgObsMode.store(-1, std::memory_order_relaxed);
		g_dbgIncap.store(-1, std::memory_order_relaxed);
		return;
	}
	const int local = EngLocal();
	g_dbgLocalEnt.store(local, std::memory_order_relaxed);
	int life = -1, team = -1, obs = -1, incap = -1;
	if (local > 0) {
		void* e = EntGet(local);
		uint8_t byte = 0;
		int value = 0;
		// Guarded copies: a pawn can disappear between a probe and a bare field read.
		if (EntRead(e, g_offLifeState, &byte)) life = (int)byte;
		if (EntRead(e, g_offTeam, &value)) team = value;
		if (EntRead(e, g_offObserverMode, &value)) obs = value;
		if (EntRead(e, g_offIsIncapacitated, &byte)) incap = (int)byte;
	}
	g_dbgLifeState.store(life, std::memory_order_relaxed);
	g_dbgLocalTeam.store(team, std::memory_order_relaxed);
	g_dbgObsMode.store(obs, std::memory_order_relaxed);
	g_dbgIncap.store(incap, std::memory_order_relaxed);
}

static void PumpGameThreadMapEnterReset() {
	const bool resetPending = g_mapEnterGameThreadResetPending.load(std::memory_order_acquire);
	const bool cvarPending = g_mapEnterCvarReapplyPending.load(std::memory_order_acquire);
	if (!resetPending && !cvarPending)
		return;
	if (!g_paintInGame.load(std::memory_order_relaxed)
		|| g_paintLoading.load(std::memory_order_relaxed)) {
		return;
	}
	if (resetPending
		&& g_mapEnterGameThreadResetPending.exchange(false, std::memory_order_acq_rel)) {
		// This Paint consumes pending before FeedbackCatalogPump can see it.
		// Cancel unfinished work even when no loading Paint preceded this map.
		if (g_feedbackCatalogRecoveryRunning) DlcCatalogRecoveryCancel();
		g_feedbackCatalogRecoveryRunning = false;
		g_feedbackCatalogReadAt = 0;
		g_feedbackCatalogMountState = -1;
		ClearFeedbackQueuesOnMapBoundary();
		ResetHealthCache();
		// Receiving round_start proves that this listener pod survived the map
		// boundary. Avoid removing and re-adding the whole event set on the same
		// Paint that releases HUDs; only repair a genuinely missing/stale binding.
		if (!g_listening || g_listenerManagerAtRegistration != g_events || !g_mapRoundStartSeen)
			EnsureListeners();
		HudPostMissionQuietClear("map-enter-paint");
		Log("map enter: feedback/listener reset on first ready Paint");
	}
	// Cvar/cfg apply can stay pending after the HUD reset. Early view makes
	// the first visible Paint happen while the team is still frozen.
	ClientUxApplyMapStableCvars();
	SktCvarFlushPins(false);
}

static void PumpBoundaryOverlayClear() {
	if (!g_overlayBoundaryClearPending.load(std::memory_order_acquire))
		return;
	// LevelInit/round_start may request this while the renderer is rebuilding.
	// Keep the request pending until the first non-loading game Paint.
	if (g_paintLoading.load(std::memory_order_relaxed)
		|| g_mapEnterGameThreadResetPending.load(std::memory_order_acquire))
		return;
	if (!g_overlayBoundaryClearPending.exchange(false, std::memory_order_acq_rel))
		return;
	// Only clear an overlay owned by Skeeto. Never disturb a server/mod overlay
	// when this module has no active clear deadline.
	if (g_overlayClearAt)
		ClearHitOverlay();
}

static void ClientUxApplyMapStableCvars() {
	if (!g_mapEnterCvarReapplyPending.load(std::memory_order_acquire))
		return;
	// Without early view, IsDrawingLoadingImage stays up until this freeze
	// clears, so the chapter exec lands at the real start. Early view hides
	// that plaque first; consuming the one-shot exec then lets the later
	// start overwrite it. Chapter changes usually are not frozen here.
	if (skload::g_earlyGameView.HoldsFrozenPreview())
		return;
	if (!g_mapEnterCvarReapplyPending.exchange(false, std::memory_order_acq_rel))
		return;
	SktCvarReapplyOnMapEnter();
	ClientUxApplyForceCvars(true);
	g_clientPerfDirty = true;
	ClientPerfPump();
	ClientUxApplyDirectorHud(true);
	NetGraphHudApplyVanilla(g_optNetGraphHud && SkeetoFeaturesOn());
	ClientUxApplyViewRoll(true);
	// Chapter edge: restore earlier preset leftovers, then exec current only.
	CfgOvApply(true);
	// A map may reset the engine circle Cvars. Re-arm only when the ring owns
	// them; a completely disabled crosshair must have zero chapter-edge writes.
	if (g_xhairSettings.enabled || g_xhairSettings.ringEnabled || g_xhairSettings.textureEnabled || XhairEngineHasOverride())
		XhairEngineInvalidate();
}

struct PaintRenderProbeScope {
	bool active = false;
	bool origOpen = false;
	LARGE_INTEGER start{};
	LARGE_INTEGER origStart{};
	LONGLONG origTicks = 0;

	PaintRenderProbeScope() {
		const DWORD until = g_renderProbeUntil.load(std::memory_order_relaxed);
		if (!until) return;
		const DWORD now = GetTickCount();
		if ((LONG)(now - until) >= 0) {
			DWORD expected = until;
			g_renderProbeUntil.compare_exchange_strong(expected, 0,
				std::memory_order_relaxed, std::memory_order_relaxed);
			return;
		}
		active = QueryPerformanceCounter(&start) != 0;
	}

	void OrigBegin() {
		if (!active) return;
		origOpen = QueryPerformanceCounter(&origStart) != 0;
	}

	void OrigEnd() {
		if (!active || !origOpen) return;
		LARGE_INTEGER end{};
		if (QueryPerformanceCounter(&end))
			origTicks += end.QuadPart - origStart.QuadPart;
		origOpen = false;
	}

	~PaintRenderProbeScope() {
		if (!active) return;
		OrigEnd();
		LARGE_INTEGER end{};
		if (!QueryPerformanceCounter(&end) || g_renderProbeQpcFreq <= 0)
			return;
		const LONGLONG totalTicks = end.QuadPart - start.QuadPart;
		const unsigned long long totalUs = (unsigned long long)
			(totalTicks * 1000000LL / g_renderProbeQpcFreq);
		const unsigned long long origUs = (unsigned long long)
			(origTicks * 1000000LL / g_renderProbeQpcFreq);
		const unsigned long long skeetoUs = totalUs > origUs ? totalUs - origUs : 0;
		++g_renderProbeFrames;
		if (totalUs >= 25000u) ++g_renderProbeSlowFrames;
		if (totalUs > g_renderProbeMaxTotalUs) g_renderProbeMaxTotalUs = totalUs;
		if (origUs > g_renderProbeMaxOrigUs) g_renderProbeMaxOrigUs = origUs;
		if (skeetoUs > g_renderProbeMaxSkeetoUs) g_renderProbeMaxSkeetoUs = skeetoUs;
	}
};

// Paint thread only. Defined with SurfFill. Destructor submits any open batch
// on every return from this hook, including the early in-game-panel return.
// moved F2: // moved F2: void SurfFillFlush();
// moved F2: void SurfDrawColorInvalidate();
static void SktUiWatchScreen();
static void SktUiPumpReload();
static void SktUiReloadNoticePaint();
// CPlayerLabel draws stock overhead IDs independently of CTargetID. Never park
// its transient player labels: intercept only the validated class Paint slot.
using WorldNamesStockPaintFn = void(__thiscall*)(void*);
using WorldNamesStockDrawFn = void(__thiscall*)(void*,void*,int,int);
static WorldNamesStockDrawFn g_worldNamesStockDraw = nullptr;
static bool g_worldNamesStockForce = false;
static WorldNamesStockPaintFn g_worldNamesStockPaint = nullptr;
static void** g_worldNamesStockSlot = nullptr;
static bool g_worldNamesStockResolved = false;
static bool g_worldNamesStockSuppress = false;
// Called only from the native class Paint on the established game/Paint thread.
// Reuse the at-most-eight survivor slots; keep native team checks and styling.
static void WorldNamesStockDrawTeam(void* self) {
	const int local = EngLocal();
	for (int i = 0; i < kTeamHudMax; ++i) {
		const auto& player = g_teamHudSlots[i];
		if (!player.present || player.isLocal || player.dead || player.ent <= 0 || player.ent > 64 || player.ent == local) continue;
		void* pawn = EntGet(player.ent);
		if (!pawn || pawn != player.sampledPawn || !EntReadable(pawn) || !EntNetworkable(player.ent)) continue;
		g_worldNamesStockDraw(self,pawn,255,0);
	}
}
static void __fastcall Hooked_WorldNamesStockPaint(void* self, void*) {
	if (GetCurrentThreadId() == g_paintTid && g_worldNamesStockSuppress
		&& g_run.load(std::memory_order_relaxed)) { return; }
	if (GetCurrentThreadId() == g_paintTid && g_worldNamesStockForce
		&& g_run.load(std::memory_order_relaxed)) { WorldNamesStockDrawTeam(self); return; }
	if (g_worldNamesStockPaint) g_worldNamesStockPaint(self);
}
static void WorldNamesStockPaintTick() {
	g_worldNamesStockSuppress = false;
	g_worldNamesStockForce = false;
	const bool wanted = TeamWorldNamesWanted() || NativeWorldNamesWanted();
	if (wanted && !g_worldNamesStockResolved) {
		const auto base = (const uint8_t*)GetModuleHandleA("client.dll");
		if (!base) return;
		g_worldNamesStockResolved = true;
		// Verified x86 retail client after 2026-11-25: SHA256 4d01ed9f...c835d52d.
		// Fail open on other builds or patched Paint implementations. No signature
		// scan, entity pointer retention, inline detour or guess at a new ABI.
		const auto dos = (const IMAGE_DOS_HEADER*)base;
		if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 4096) return;
		const auto pe = (const IMAGE_NT_HEADERS32*)(base + dos->e_lfanew);
		if (pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.Machine != IMAGE_FILE_MACHINE_I386
			|| pe->FileHeader.TimeDateStamp != 0x6AFCCCABu || pe->OptionalHeader.SizeOfImage != 0x963000u) return;
		static const uint8_t paintHead[] = {0x55,0x8B,0xEC,0x83,0xEC,0x64,0x53,0x56,0x57,0x83,0xCE,0xFF,0x56,0x89,0x4D,0xF8};
		const auto slot = (void**)(base + 0x5D3374);
		const auto col = *(const uint8_t* const*)(base + 0x5D3170);
		if (col != base + 0x6A2C0C || *(const uint32_t*)col != 0) return;
		const auto type = *(const uint8_t* const*)(col + 12);
		static const char playerLabelType[] = ".?AVCPlayerLabel@@";
		if (type < base || type > base + 0x962F00
			|| memcmp((const char*)type + 8, playerLabelType, sizeof(playerLabelType))) return;
		if (*slot != base + 0x2C75B0 || memcmp(*slot,paintHead,sizeof(paintHead))) return;
		g_worldNamesStockSlot = slot;
		g_worldNamesStockPaint = (WorldNamesStockPaintFn)*slot;
		// DrawPlayerLabel(self, pawn, alpha, allowOtherTeam): ret 12, verified
		// by the retail Paint call sites. Do not relax its friendly-team gate.
		static const uint8_t drawHead[] = {0x55,0x8B,0xEC,0x81,0xEC,0x8C,0x03,0x00,0x00};
		static const uint8_t drawRet[] = {0xC2,0x0C,0x00};
		if (!memcmp(base+0x2C5EA0,drawHead,sizeof(drawHead))
			&& !memcmp(base+0x2C6843,drawRet,sizeof(drawRet)))
			g_worldNamesStockDraw = (WorldNamesStockDrawFn)(base+0x2C5EA0);
	}
	if (!g_worldNamesStockSlot) return;
	if (wanted && *g_worldNamesStockSlot == (void*)g_worldNamesStockPaint)
		VtProtectWrite(g_worldNamesStockSlot,(void*)&Hooked_WorldNamesStockPaint,nullptr);
	else if (!wanted && *g_worldNamesStockSlot == (void*)&Hooked_WorldNamesStockPaint)
		VtProtectWrite(g_worldNamesStockSlot,(void*)g_worldNamesStockPaint,nullptr);
	const bool hookInstalled = *g_worldNamesStockSlot == (void*)&Hooked_WorldNamesStockPaint;
	g_worldNamesStockSuppress = hookInstalled && wanted && TeamWorldNamesReady();
	const int localTeam = g_dbgLocalTeam.load(std::memory_order_relaxed);
	g_worldNamesStockForce = hookInstalled && !g_worldNamesStockSuppress && NativeWorldNamesWanted() && g_worldNamesStockDraw
		&& (localTeam == 2 || localTeam == 1)
		&& g_engine && g_entlist && EngInGame() && !EngDrawingLoading() && !EngGameUiVisible()
		&& !g_hudPostMissionQuiet && !IdleSwapHudQuietActive()
		&& g_teamHudGatherPaintAt && GetTickCount() - g_teamHudGatherPaintAt <= 300u;
}

struct SurfFillBatchScope {
	~SurfFillBatchScope() { SurfFillFlush(); }
};
static thread_local bool g_skeetoPaintActive = false;
struct SkeetoPaintActiveScope {
	SkeetoPaintActiveScope() { g_skeetoPaintActive = true; }
	~SkeetoPaintActiveScope() { g_skeetoPaintActive = false; }
};
struct SktUiReloadNoticeScope {
	~SktUiReloadNoticeScope() { SktUiReloadNoticePaint(); }
};
bool g_sktUiReloadRequest = false;
bool g_sktUiVideoRequest = false;

// =============================================================================
// Hooked_EnginePaint — engine HUD draw hot path.
// O(1) Wanted() gates only. No Steam, disk, MessageBox, ClientCmd, SaveSettings.
// New HUD must join HudAnyCustomPaintWanted. Closed modules stay O(1) passthrough.
// =============================================================================
static void __fastcall Hooked_EnginePaint(void* ecx, void* edx, int mode) {
	// Display-mode/menu commands can synchronously re-enter Paint. Let the engine
	// paint, but do not consume Skeeto queues/reload phases or recursively draw.
	if (g_skeetoPaintActive) {
		SurfPaintDrawingScope* scope = g_surfPaintDrawingScope;
		const bool resume = scope && scope->active;
		if (scope) { scope->Suspend(); scope->active = false; }
		SurfFillFlush();
		SurfDrawColorInvalidate();
		if (g_origEnginePaint) g_origEnginePaint(ecx, edx, mode);
		SurfDrawColorInvalidate();
		if (scope) scope->active = resume;
		return;
	}
	SkeetoPaintActiveScope paintActive;
	PaintRenderProbeScope renderProbe;
	// Outlives both final rect submission and the reload notice destructor.
	SurfPaintDrawingScope surfDrawing;
	SurfFillBatchScope surfFillBatch;
	SktUiReloadNoticeScope sktUiReloadNotice;
	SurfDrawColorInvalidate();
	if (ecx) g_engineVgui = ecx;
	g_paintTid = GetCurrentThreadId();
	// Startup driver / explicit diagnostic: finishes even on the disconnected homepage.
	// Stable state is O(1); no per-frame module scanning or cache interface calls.
	CrashGuardGamePump();
	MemProbeGamePump();
	CacheOffloadGamePump(); // Disabled: no host, cache hooks, scans or engine queries.
	UiLanguagePump(); // Bounded startup detection; ready state is one bool check.
	AudioMixerSyncFromConVars(); // Fixed 20-entry table, throttled to 100 ms on the game thread.
	// Driver-only module must run before the in-game panel early return (chapter loading audio).
	const bool safeMusicMenu = g_menuVisible && !g_menuParked
		&& (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList);
	SafeMusicPaintPump(safeMusicMenu, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
	SurfScreenPaintCacheScope screenSizeCacheScope;
	InstallMenuKeyEatOnce();
	InstallSoundVolumeInternalHook();
	InstallSoundStartVolumeHook();
	InstallGunfireVolumeHook();
	ClientUxBackItemsPump(); // Game-thread hook lifecycle, including UI-only Paint; off path is O(1).
	ClientUxHoldSemiPump();
	{
		static DWORD s_prevPaintAt = 0;
		const DWORD nowPaint = GetTickCount();
		const DWORD dt = s_prevPaintAt ? (nowPaint - s_prevPaintAt) : 0;
		s_prevPaintAt = nowPaint;
		g_paintLastDtMs.store(dt, std::memory_order_relaxed);
	}
	HudHideTick();
	WorldNamesStockPaintTick();
	// Chapter stats: park the stock transition-stats body before the original paint.
	ChapStatsNativeTick(ChapStatsQuietWanted());
	// MainUi owns only the disconnected homepage. Closed path is O(1); all
	// panel discovery / visibility writes stay on this known Paint thread.
	NativeUiPaintPump(mode, g_levelInitResetRequestedAt);
	PluginMenuPaintPump(mode); // Optional host: one idle atomic check, no background callbacks.
	MainUiBeforePaint(mode);
	EscUiBeforePaint(mode); // Independent in-game GameUI consumer; O(1) when disabled.
	MainUiHubPump(); // Driver: O(1) off; worker jobs contain copied data only.

	if (g_run.load(std::memory_order_relaxed))
		BotNameRuntimePump();
	else if (g_botNameRuntimeActive) {
		g_botNameRuntimeActive = false;
		BotNameRuntimeStop();
	}
	// Main-menu background pass is absent from the disabled hot path. The original
	// BIK-only panel is only hooked while the feature is actually enabled.
	const bool backgroundPaint = g_optBackgroundEngine
		&& g_backgroundCoreInitialized.load(std::memory_order_acquire)
		&& !g_backgroundShutdownPending.load(std::memory_order_acquire);
	if (backgroundPaint)
		BackgroundPaintBeforeOriginal(mode);
	MainUiPrepareLayer(); // After background preparation: both owners share its verified layer.
	int originalPaintMode = mode;
	const bool suppressStockTeamDuringIdleSwap = g_run.load(std::memory_order_relaxed)
		&& SkeetoFeaturesOn() && g_optTeamHud && HudHideOptions().team
		&& IdleSwapHudQuietActive()
		&& g_engine && EngInGame() && !EngDrawingLoading() && !EngGameUiVisible();
	if (suppressStockTeamDuringIdleSwap)
		originalPaintMode &= ~(kPaintUiPanels | kPaintInGamePanels);
	// Never mask the engine's entire HUD on chapter boundaries.
	// Submit Skeeto rects queued before the engine paint, then drop the color
	// cache: EngineVGui::Paint replaces the surface color.
	SurfFillFlush();
	SurfDrawColorInvalidate();
	if (g_run.load(std::memory_order_relaxed)) {
		ListenLocalMeleeScriptTimingPump(); // Listen-host melee script cooldown; closed path is O(1).
	}
	renderProbe.OrigBegin();
	if (g_origEnginePaint)
		g_origEnginePaint(ecx, edx, originalPaintMode);
	renderProbe.OrigEnd();
	SurfDrawColorInvalidate();
	surfDrawing.active = true;
	if (backgroundPaint)
		BackgroundPaintAfterOriginal();
	if (!g_run.load(std::memory_order_relaxed)) {
		return;
	}
	CrashMark(kBcPaint);
	PumpDeferredSettings();
	PaintCacheLocalPawn();
	CampaignOutlinePump(); // Native state owner: also release on UI-only/loading Paint.
	InteractScanPump();
	SupplyScanPump(); // Same thread. Off and idle are O(1); outlines share the campaign owner.
	AlarmCarGlowPump(); // SkeetoScript armed alarm-car outlines; closed path is O(1).
	ClientPerfPump(); // SkeetoScript client perf preset ConVars; throttled pin/restore.
	ListenLocalNoFallSync();
	MapHudMissionPump((g_optMapHud || TabBoardEnabled() || g_chapStatsSettings.enabled || EscUiWantsMapInfo()) && SkeetoFeaturesOn() && g_paintInGame.load(std::memory_order_relaxed) ? ReadMpGamemode() : nullptr);
	FastLoadGamePump(); // Main/Paint-only configuration; closed path is O(1).
	SiPresenceHudPumpReset();
	ThrowNoticeHudPump();
	MainUiQuickTestLoadoutPump();
	ViewModelGamePump();
	WModelScaleGamePump();
	LastMusicPaintPump(); // Driver-only: bounded roster sampling, no HUD or sound hook.
	const bool gameUiVisibleNow = EngGameUiVisible();
	g_paintGameUiVisible.store(gameUiVisibleNow, std::memory_order_relaxed);
	PumpBoundaryOverlayClear();
	PumpGameThreadMapEnterReset();
	PauseSamplingEdgePump();
	// Navigation owns no hook or timer; its closed path is one settings check.
	skeeto_nav::SetProgressEnabled(g_optRouteProgressHud && SkeetoFeaturesOn());
	skeeto_nav::SetBugScan(g_optLocalBug && ListenDetectHost() && SkeetoFeaturesOn() && !g_optPauseSampling,
		g_optLocalBugBox);
	if (skeeto_nav::Active() || g_optSupplyRadar) {
		skeeto_nav::SetPaused(g_optPauseSampling);
		skeeto_nav::Pump(g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn()
			&& g_paintInGame.load(std::memory_order_relaxed)
			&& !g_mapEnterGameThreadResetPending.load(std::memory_order_acquire),
			gameUiVisibleNow, g_menuVisible && !g_menuParked);
		if (skeeto_nav::ConsumeSettingsChanged()) {
			g_settingsDirty = true;
			g_settingsSaveAt = GetTickCount() + 400u;
		}
		// The native Survival.team_record alias maps to this shipped UI wave.
		// Consume once after the shared progress sample on the game/Paint thread.
		if (skeeto_nav::TakeProgressSound()
			&& !EngEmitLocalSfxBus("UI/Survival_TeamRec.wav", 1.f, SfxEmitBus::ClientUx))
			Log("campaign completion: local notification sound unavailable");
	}
	ListenPump();
	// Client QoL, own module: internal Wanted/gate keeps the disabled path O(1).
	IdleFlashlightPump();
	IdleViewRestorePump();
	IdlePersonRestorePump();
	TpsAimPaintPump(); // Owns its optional command hook; disabled path performs no engine work.
	FreeCamPaintPump(); // Wanted() owns enable; off path is teardown-only.
	FpbPaintPump(); // Wanted() owns enable; off path is teardown-only.
	// Idle weapon-slot restore: no HUD, no scan. Must run before the in-game
	// panel early-out so close/leave-game can drop the snapshot. Closed path
	// is a few bool/atomic compares.
	IdleWepRestorePump();
	// 听声辨位：本模块既不画 HUD 也不扫描，但必须在关闭开关 / 策略关闭时还原引擎 cvar，
	// 所以挂不进 HudAnyCustomPaintWanted，按驱动型模块在 Paint 里无条件调用。稳态开销：
	// 关闭时几次比较；开启时每帧一次指针比较 + 每 250ms 一次读回自检（见 DspLockVerify）。
	DspLockPump();
	// Client view roll can be overwritten by FCVAR_REPLICATED updates after a
	// remote connection. Keep the disabled path O(1); while enabled, verify at
	// 1 Hz and write only when the client-side value actually changed.
	ClientUxViewRollPump();
	// Infected corpse dissolve creates client entities and must release them when
	// the switch closes or the player leaves the map. It is not a HUD, so it
	// cannot join HudAnyCustomPaintWanted. Closed path is a few bool checks.
	// Pump runs after PumpGameThreadFeedback so death-armed CI Trace can
	// DissCiHurtNote before matching (one-shot kills otherwise miss).
	if (g_needDefaultMenuBind)
		EnsureDefaultMenuBind();
	InputFocusTick();
	FeedbackCatalogPump();
	ReachAnimRefreshSuppress();
	ReloadOverlayRefreshXhairSuppress();
	XhairTick();
	// Let XhairTick perform any existing synchronous UI-thread initialization
	// before the overlay-only path starts that shared thread asynchronously.
	HudLayerTick();
	const bool hudOverlayFrame = HudOverlayFrameActive();
	// Must run even when custom HUD Wanted() is false: closing killfeed / leaving a
	// map has to restore HudPZDamageRecord and the death-record cvars.
	KillFeedRecordTick();
	// Both O(1) when off; the kb-list pump must also run on the main menu.
	KbListSectionTick();
	TabBoardTick();
	// O(1) when off; keeps the snapshot across the not-in-game level change.
	ChapStatsTick();
	// Driver: auto monitoring must also work with the memory HUD hidden.
	MemoryHudTick();
	TickPurePolicy(g_paintConnected.load(std::memory_order_relaxed),
		g_paintInGame.load(std::memory_order_relaxed));
	if (SpotlightVisionNeedsTick())
		SpotlightVisionTick();
	// L4D2 may pass combined bits (UI|INGAME). Exact `==` would skip HUD/xhair.
	// Menu paints take this return. The reload pump and the screen-size watcher
	// both stay in front of it: a display-mode reset has to be queued here, and
	// a real resolution change still has to rebuild fonts before the next HUD paint.
	SktUiPumpReload();
	SktUiWatchScreen();
	MainUiAfterPaint(mode); // Also handles UI-only Paint with its own Surface context.
	EscUiAfterPaint(mode);
	// Chapter stats snapshot: must also draw in UI-only paints of the level change.
	ChapStatsTransitionPaint((mode & kPaintUiPanels) != 0, (mode & kPaintInGamePanels) != 0);
	// UI-only Paint calls can be interleaved with game-panel paints. Keep the
	// last overlay snapshot on those calls instead of publishing a blank frame.
	if ((mode & kPaintInGamePanels) == 0) return;
	if (hudOverlayFrame) {
		HudLayerBeginFrame(HudMenuPage(kMenuPageOverlayAmmo),
			HudMenuPage(kMenuPageOverlayReload), HudMenuPage(kMenuPageOverlayFireGate));
	}
	HudRefreshResolutionScale();
	if (!g_optPauseSampling) Sample();
	RefreshLocalUserId();
	// Same game-thread Surface path as the menu. Do NOT hook PaintTraverseEx
	// (that VMT slot crashed on MinGW before the first paint log flushed).
	const bool gameUiVisible = g_paintGameUiVisible.load(std::memory_order_relaxed);
	if (!g_hudPostMissionQuiet && !gameUiVisible && !g_xhairSettings.hideAll && !SkeetoXhairSuppressed()) {
		SurfDrawTexXhair();
		SurfDrawTpsAimCenter();
		SurfDrawThirdPersonAimMarker();
	}
	// Static xhair is Win32 layered overlay (UI thread), not HUD bake. During a
	// chapter transition the overlay is also suppressed by XhairTick below.
	if (!g_hudPostMissionQuiet && !gameUiVisible && HudAnyCustomPaintWanted()) {
		g_hudMatCreatesThisPaint = 0;
		g_hudMatTouchedThisPaint = false;
		if (!g_optPauseSampling && TeamHudEntityPaintWanted())
			TeamHudGather();
		// Keep module isolation explicit in the shared Paint block. Each module
		// still owns its defensive checks; these outer gates avoid invoking every
		// disabled HUD merely because one unrelated feature needs Paint work.
		if (SurvivorGlowWanted() || g_survivorGlowVtable || g_origSurvivorGetGlowColor)
			SurvivorGlowTick();
		const bool customHudVisible = !HudCustomHidden();
		const bool worldHudVisible = !g_optHideAllWorldHud && !g_optPauseSampling;
		const bool scoreHudLayoutPreview = HudMenuPage(kMenuPageChapStatsScoreHud);
		const bool tabBoardVisible = customHudVisible && (TabBoardShowing()
			|| HudMenuPage(kMenuPageTabBoard) || HudMenuPage(kMenuPageTabBoardStyle));
		// The large chapter/TAB panels otherwise cover smaller HUD previews while
		// adjusting the score HUD. Put those panels behind their peers only on this
		// settings page; normal gameplay keeps its existing draw order.
		if (scoreHudLayoutPreview && customHudVisible) {
			if (ChapStatsLiveWanted()) ChapStatsPaint(false);
			if (tabBoardVisible) TabBoardPaint();
		}
		if ((customHudVisible || worldHudVisible || skeeto_nav::Editing() || skeeto_nav::RadarEditing())
			&& skeeto_nav::PresentationActive() && MenuEnsureSurf()) {
			SurfFillFlush();
			SurfDrawColorInvalidate();
			skeeto_nav::Paint(customHudVisible || skeeto_nav::MinimapEditing(), worldHudVisible,
				customHudVisible && g_optSupplyRadar);
			SurfDrawColorInvalidate();
		}
		if (customHudVisible && HudWantsDraw(g_optElim, 5)) ElimPaintHud();
		if (customHudVisible && HudWantsDraw(g_optClock, kMenuPageWorldClock)) ClockPaintHud();
		if (customHudVisible && HudWantsDraw(g_optNetGraphHud, kMenuPageNetGraphHud)) NetGraphHudPaint();
		if (customHudVisible && HudWantsDraw(g_optMemoryHud, kMenuPageMemoryHud)) MemoryHudPaint();
		if (customHudVisible && CacheOffloadHudWanted()) CacheOffloadHudPaint();
		if (customHudVisible && HudWantsDraw(g_optSiPresenceTotal || g_optSiPresenceSmoker, kMenuPageSiPresenceHud)) SiPresenceHudPaint(kMenuPageSiPresenceHud);
		if (customHudVisible && HudWantsDraw(g_optSpeed, 13)) SpeedPaintHud();
		if (customHudVisible && HudWantsDraw(g_optTimer, 14)) TimerPaintHud();
		if (customHudVisible && (HudWantsDraw(g_optFinaleRescueHud, 32) || g_finaleRescueActive)) FinaleRescueHudPaint();
		if (customHudVisible && HudWantsDraw(TankNoticeTankEnabled() || TankNoticeHordeEnabled(), kMenuPageTankSpawnNotice))
			TankSpawnNoticePaint();
		if (customHudVisible && (HudMenuPage(kMenuPageTankRockNotice)
			|| HudLayoutPeer(g_optTankRockNotice, kMenuPageTankRockNotice)
			|| (g_optTankRockNotice && TankRockNoticeAnyLive())))
			TankRockNoticePaint();
		if (customHudVisible && (g_optThrowNoticeHud || (g_menuVisible && g_menuPage == kMenuPageThrowNoticeHud)))
			ThrowNoticeHudPaint();
		if (customHudVisible && HudWantsDraw(g_optVoiceHud, kMenuPageVoiceHud))
			VoiceHudPaint();
		if (customHudVisible && HudWantsDraw(g_optUpgradeAmmoHud, kMenuPageUpgradeAmmoHud))
			UpgradeAmmoHudPaint();
		if (customHudVisible && HudWantsDraw(g_optBwSelfHud, kMenuPageBwSelfHud))
			BwSelfHudPaint();
		if (customHudVisible && HudWantsDraw(g_optKillFeed, kMenuPageKillFeed))
			KillFeedPaint();
		if (customHudVisible && (HudWantsDraw(g_optMateLastLife, kMenuPageMateLast)
			|| HudWantsDraw(g_optMateLowHp, kMenuPageMateLow)
			|| HudWantsDraw(g_optMateSave, kMenuPageMateSave)))
			MateAlertPaint();
		if (customHudVisible && (HudWantsDraw(g_optWitchStartleHud, kMenuPageWitchStartleHud)
			|| (g_optWitchStartleHud && g_witchStartleUntil)))
			WitchStartleHudPaint();
		if (customHudVisible && HudWantsDraw(LaserRoundNoticeEnabled(), kMenuPageLaserRoundNotice))
			LaserRoundNoticePaint(kMenuPageLaserRoundNotice);
		if (customHudVisible && HudWantsDraw(g_optSupplyScanHud, kMenuPageSupplyScanHud))
			SupplyScanHudPaint();
		if (customHudVisible && HudWantsDraw(g_optDirectorPhaseHud, kMenuPageDirectorPhaseHud)) DirectorPhaseHudPaint();
		if (customHudVisible && HudWantsDraw(g_optRouteProgressHud, kMenuPageRouteProgressHud)) RouteProgressHudPaint();
		if (customHudVisible && (g_optKillStreakHud || g_killStreakShowUntil || HudMenuPage(kMenuPageKillStreakHud)))
			KillStreakHudPaint();
		if (customHudVisible && HudWantsDraw(g_optMapHud, 22)) MapHudPaintHud();
		if (customHudVisible && HudWantsDraw(g_optTeamHud, 15)) TeamHudPaintHud();
		if (worldHudVisible && !g_worldHudRealism
			&& (HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud) || TeamWorldNamesWanted()))
			TeamWorldHudPaint();
		if (worldHudVisible) WorldNoticePaint();
		if (customHudVisible && HudWantsDraw(g_capHudSettings.enabled, 23)) CapHudPaint();
		if (customHudVisible && HudWantsDraw(g_optReviveHud, 24)) ReviveHudPaint();
		if (customHudVisible && HudWantsDraw(g_optTankTargetHud, kMenuPageTankTargetHud)) TankTargetHudPaint();
		if (customHudVisible && HudWantsDraw(g_optDamageSourceHud, kMenuPageDamageSourceHud)) DamageSourceHudPaint();
		if (customHudVisible && HudWantsDraw(g_optFriendlyFireHud, kMenuPageFriendlyFireHud)) FriendlyFireHudPaint();
		if (customHudVisible && HudWantsDraw(g_optSiAggroHud, kMenuPageSiAggroHud)) SiAggroHudPaint();
		if (customHudVisible && HudWantsDraw(g_optWitchRageHud, kMenuPageWitchRageHud)) WitchRageHudPaint();
		if (customHudVisible && HudWantsDraw(g_optWitchHpHud, kMenuPageWitchHpHud)) WitchHpHudPaint();
		if (customHudVisible && HudWantsDraw(g_optBossDmgBoardHud, kMenuPageBossDmgBoardHud)) BossDmgBoardPaint();
		if (customHudVisible && HudWantsDraw(g_optIgniteHud, kMenuPageIgniteHud)) IgniteHudPaint();
		if (customHudVisible && HudWantsDraw(g_optInteractHud, kMenuPageInteractHud)) InteractHudPaint();
		if (customHudVisible && HudWantsDraw(g_optAdrenHud, 27)) AdrenHudPaint();
		if (customHudVisible && HudWantsDraw(g_optShoveHud, 28)) ShoveHudPaint();
		if (customHudVisible && HudWantsDraw(g_optFireGateHud, 29)) FireGateHudPaint();
		if (customHudVisible && HudWantsDraw(g_optHazMolotov || g_optHazBileJar || g_optHazSpitter, 30)) HazHudPaint();
		if (customHudVisible && (g_optAmmoHud || g_optAmmoHudSecClip || HudMenuPage(21)
			|| (HudLayoutSubPage() && (g_optAmmoHud || g_optAmmoHudSecClip))))
			AmmoHudPaintHud();
		if (customHudVisible && (g_ammoGfxStyle != 0 || HudMenuPage(kMenuPageAmmoGfxHud)))
			AmmoGfxHudPaint();
		if (customHudVisible && hudOverlayFrame) {
			HudOverlayAmmoArcPaint();
			HudOverlayReloadRingPaint();
			HudOverlayFireGatePaint();
		}
		if (customHudVisible && HudWantsDraw(g_optItemHud, kMenuPageItemHud)) ItemHudPaint();
	if (g_optClientSilentSi) SilentSiTick();
	if (customHudVisible && ((g_optClientSilentSi && (g_optClientSiSpawnHud || g_optClientSiProximityHud))
		|| HudMenuPage(kMenuPageSiWarningHud)))
		SilentSiWarningHudPaint();
		if (customHudVisible && (g_optClientTongueCutHud || HudMenuPage(kMenuPageTongueCutHud)))
			TongueCutHudPaint();
		if (g_optClientLowAmmoSound || g_optClientEmptyMagSound || g_optClientShellImpact || g_optGunReverb || g_optGunFeel)
			ClientUxLowAmmoPaintTick();
		if (ClientUxDelayedSfxPending()) ClientUxPumpDelayedSfx();
		if (g_optClientLowHealthCue) ClientUxHealthCuePaintTick();
		if (ScriptExtrasActive()) ScriptExtrasPaint();
		if (g_optBloodSplat || g_bloodSplatDue.load(std::memory_order_relaxed)) BloodSplatPaint();
		if (ClientUxScreenFadePending()) ClientUxPaintScreenFade();
		if (customHudVisible && HudWantsDraw(g_optCustomDirectorHud, 17)) DirectorHudPaint();
		if (customHudVisible && HudWantsDraw(g_optLocalDirector, kMenuPageLocalDirector))
			ListenDirectorPanelPaint();
		if (skeeto_nav::BugBoxesWanted() && !g_optPauseSampling && MenuEnsureSurf()) {
			SurfFillFlush();
			SurfDrawColorInvalidate();
			skeeto_nav::PaintBug();
			SurfDrawColorInvalidate();
		}
		// Throw-landing prediction (Trace) and the acid scan are paused with the HUDs.
		if (g_optClientThrowLand && !g_optPauseSampling && (worldHudVisible || HazHudThrowNotifyWanted()))
			ClientUxPaintThrowLand();
		if (AcidOutlineWanted() && !g_optPauseSampling) ClientUxAcidOutlineScanTick();
		if (worldHudVisible && AcidOutlineWanted()) ClientUxAcidOutlinePaint();
		// Dissolve reuses the no-corpse hide list/pulse; early-out inside is O(1).
		if (g_optClientNoCorpseSi || g_optClientNoCorpseCi || DissAnyWanted())
			ClientUxPaintNoCorpse();
		if (g_optLocalCharChange) {
			LocalPlayPumpCharacterCommand();
			LocalPlayTickCharPersist();
		}
		if (worldHudVisible && (g_optClientInfectedHp || (g_hpTipUntil && g_hpTipLine[0]))) LocalPlayPaint();
		if (worldHudVisible && (g_optStaggerHud || StaggerHudHasTarget())) StaggerHudPaint();
		if (worldHudVisible && g_optWorldTankPredict) WorldTankPredictPaint();
		else if (g_wtpSlotCount > 0) WorldTankPredictClear();
		if (worldHudVisible && (g_optClientDmgNum || g_optWorldFriendlyFireDmgNum || ClientDmgNumHasActiveSlots()))
			ClientUxPaintDmgNums();
		// Text-only and unrelated HUD modules must not inherit material-cache work.
		// Validate only after this Paint actually requested a cached material.
		// Chapter stats (held key / settings preview), then the TAB board on top.
		if (customHudVisible && (g_chapStatsSettings.enabled || TabBoardEnabled()))
			ChapStatsAvatarPrefetch();
		if (customHudVisible && ChapStatsLiveWanted() && !scoreHudLayoutPreview)
			ChapStatsPaint(false);
		// TAB board last so it sits above every other Skeeto HUD while held.
		if (tabBoardVisible && !scoreHudLayoutPreview)
			TabBoardPaint();
		// Keep the score HUD above its peers on the layout page so its moving
		// preview remains visible even when another HUD uses the same screen area.
		if (scoreHudLayoutPreview || g_chapStatsSettings.scoreHud) ChapStatsScoreHudPaint();
		if (g_hudMatTouchedThisPaint)
			SurfHudMatHealthTick();
	} else if (g_hudPostMissionQuiet && !gameUiVisible && !HudCustomHidden()
		&& TabBoardShowing()) {
		// Round end / finale / map-enter settle: the moment players want the board.
		// Text, fills and cached Steam avatars only; no HUD material icons here.
		// (The chapter stats snapshot already drew in ChapStatsTransitionPaint.)
		TabBoardPaint(true);
	}
	// Rainie can start on mission_lost, which intentionally silences other HUDs.
	// This short text notice owns its gate and must also draw during that quiet.
	if (!gameUiVisible && !HudCustomHidden() && LastMusicNoticeWanted()) LastMusicNoticePaint();
	MenuPollPaintKeys();
	MenuTick();
	MenuPaintEngine();
	// After HUD paint: FSN (and L4N's datacache walk) has already returned this frame.
	if (!g_hudPostMissionQuiet) {
		// Paused: the pump itself drops queued work and lets a live overlay expire.
		PumpGameThreadFeedback();
		if (!g_optPauseSampling) {
			// Own Tank/Witch damage from local checkpoint fields (Paint thread, O(1) closed).
			CheckpointDmgPaintPump();
			ElimCkptPaintPump();
			ChapStatsCkptPaintPump();
		}
	}
	// After CI Trace notes: dissolve match uses DissCiHurtNote from this Paint.
	ClientUxDissolvePump();
	// Driver: not a Wanted() HUD — must run while option is on (and clear on leave).
	// Closed path is a few bool/tick compares. Throttled cl_destroy_ragdolls only.
	ClientUxDissolveRagCleanPump();
	// NoCorpse death-armed destroy: same Unrestricted fire, finite pulses only.
	ClientUxNoCorpseDestroyPump();
	// 红点局：扫描独立于绘制门控，只开这一项时也会检查；关闭时不进入。
	// Event 只发布命令；Paint 做有预算的检查。绘制走下方 customHudVisible + HudWantsDraw。
	LaserRoundNoticeTick(); // O(1) closed gate; cleans chapter state on disconnect/off.
	// One deferred cleanup after the original game/L4N paint and our HUD batches.
	// Only the enabled automatic monitor or an explicit manual request can run it.
	SurfFillFlush();
	if (hudOverlayFrame) {
		const bool allowOverlay = g_run.load(std::memory_order_relaxed)
			&& SkeetoFeaturesOn() && !g_hudPostMissionQuiet
			&& !HudCustomHidden()
			&& g_paintInGame.load(std::memory_order_relaxed)
			&& !g_paintGameUiVisible.load(std::memory_order_relaxed);
		HudOverlayFrameCommit(allowOverlay);
	}
	MemoryDatacachePump();
}

static void __fastcall Hooked_BackgroundEarlyEnginePaint(void* ecx, void* edx, int mode) {
	// Existing startup bridge: background and display-only homepage consumers.
	// Other features and homepage input still wait for full initialization.
	if (g_enginePaintFullReady.load(std::memory_order_acquire)) {
		Hooked_EnginePaint(ecx, edx, mode);
		return;
	}
	if (ecx) g_engineVgui = ecx;
	g_paintTid = GetCurrentThreadId();
	const bool backgroundPaint = g_optBackgroundEngine
		&& g_backgroundCoreInitialized.load(std::memory_order_acquire)
		&& !g_backgroundShutdownPending.load(std::memory_order_acquire);
	NativeUiPaintPump(mode, g_levelInitResetRequestedAt);
	const bool homepagePaint=g_optMainMenuUi||g_mainUiBackgroundOnly.load(std::memory_order_relaxed);
	if(homepagePaint){MainUiBeforePaint(mode);g_mainUiInputReady.store(false,std::memory_order_release);}
	if (backgroundPaint||homepagePaint)
		BackgroundPaintBeforeOriginal(mode);
	if(homepagePaint)MainUiPrepareLayer();
	if (g_backgroundEarlyOrigPaint)
		g_backgroundEarlyOrigPaint(ecx, edx, mode);
	if (backgroundPaint)
		BackgroundPaintAfterOriginal();
	if(homepagePaint)MainUiPaintStartup(mode);
}

static void EnsureClientLevelHooks() {
	if (!g_run.load(std::memory_order_relaxed)) return;
	EnsureServerGameHooks();
	if (!g_hookLevelInitPre)
		g_hookLevelInitPre = (void*)&Hooked_LevelInitPreEntity;
	if (!g_hookEnginePaint)
		g_hookEnginePaint = (void*)&Hooked_EnginePaint;

	void* bc = GetIface("client.dll", "VClient016");
	if (!bc) return;
	g_baseClient = bc;
	void** vt = *(void***)bc;
	if (!vt) return;

	if (vt[4] != g_hookLevelInitPre) {
		void* prev = nullptr;
		if (VtProtectWrite(&vt[4], g_hookLevelInitPre, &prev)) {
			if (prev != (void*)g_origLevelInitPre)
				g_origLevelInitPre = (LevelInitPreFn)prev;
			if (!g_levelInitHookLogged) {
				g_levelInitHookLogged = true;
				Log("LevelInitPreEntity hooked (VMT[4]) orig=%p", (void*)g_origLevelInitPre);
			}
		}
	}

	if (!g_engineVgui)
		g_engineVgui = GetIface("engine.dll", "VEngineVGui001");
	if (g_engineVgui && IfaceAlive(g_engineVgui)) {
		void** evt = *(void***)g_engineVgui;
		if (g_backgroundEarlyPaintHooked) {
			// Do not replace the early bridge. Necola may already wrap it and keep
			// it as its original Paint target; promoting the bridge in place keeps
			// both hooks in a stable chain regardless of which worker initialized
			// first.
			g_origEnginePaint = g_backgroundEarlyOrigPaint;
			g_enginePaintFullReady.store(true, std::memory_order_release);
			if (!g_enginePaintHookLogged) {
				g_enginePaintHookLogged = true;
				Log("EngineVGui::Paint early bridge promoted in place current=%p orig=%p",
					evt ? evt[kVmtEngineVGuiPaint] : nullptr,
					(void*)g_backgroundEarlyOrigPaint);
			}
			return;
		}
		if (evt && evt[kVmtEngineVGuiPaint] != g_hookEnginePaint) {
			void* prev = nullptr;
			if (VtProtectWrite(&evt[kVmtEngineVGuiPaint], g_hookEnginePaint, &prev)) {
				if (prev != (void*)g_origEnginePaint)
					g_origEnginePaint = (EnginePaintFn)prev;
				g_enginePaintFullReady.store(true, std::memory_order_release);
				if (!g_enginePaintHookLogged) {
					g_enginePaintHookLogged = true;
					Log("EngineVGui::Paint hooked (VMT[%d]) orig=%p", kVmtEngineVGuiPaint, (void*)g_origEnginePaint);
				}
			}
		}
	}
}

static bool InstallBackgroundEarlyPaintHook() {
	if ((!g_optBackgroundEngine&&!g_optMainMenuUi&&!g_mainUiBackgroundOnly.load(std::memory_order_relaxed)) || g_enginePaintHookLogged) return false;
	if (!g_engineVgui)
		g_engineVgui = GetIface("engine.dll", "VEngineVGui001");
	if (!g_engineVgui || !IfaceAlive(g_engineVgui)) return false;
	void** vt = *(void***)g_engineVgui;
	if (!vt) return false;
	if (vt[kVmtEngineVGuiPaint] == (void*)&Hooked_BackgroundEarlyEnginePaint) {
		g_backgroundEarlyPaintHooked = true;
		return true;
	}
	if (vt[kVmtEngineVGuiPaint] == (void*)&Hooked_EnginePaint) return true;
	void* prev = nullptr;
	if (!VtProtectWrite(&vt[kVmtEngineVGuiPaint],
		(void*)&Hooked_BackgroundEarlyEnginePaint, &prev))
		return false;
	g_backgroundEarlyOrigPaint = (EnginePaintFn)prev;
	g_origEnginePaint = g_backgroundEarlyOrigPaint;
	g_backgroundEarlyPaintHooked = true;
	Log("background: early EngineVGui::Paint bridge installed orig=%p", prev);
	return true;
}


static int g_menuOx = 10;
static int g_menuOy = 10;

static HWND FindGameWindow() {
	HWND w = FindWindowA("Valve001", nullptr);
	if (w && IsWindow(w))
		return w;
	return nullptr;
}

static bool HwndIsGameOwned(HWND w) {
	if (!w || !g_gameHwnd || !IsWindow(g_gameHwnd))
		return false;
	if (w == g_gameHwnd)
		return true;
	return IsChild(g_gameHwnd, w) != FALSE;
}

static void HwndClassShort(HWND w, char* out, int cap) {
	if (!out || cap < 5)
		return;
	out[0] = 0;
	if (!w) {
		strncpy(out, "null", cap - 1);
		out[cap - 1] = 0;
		return;
	}
	if (!GetClassNameA(w, out, cap) || !out[0])
		strncpy(out, "?", cap - 1);
	out[cap - 1] = 0;
}

static bool InputFocusSample(HWND* fg, HWND* focus, HWND* cap) {
	if (fg) *fg = GetForegroundWindow();
	if (focus) *focus = nullptr;
	if (cap) *cap = nullptr;
	HWND game = g_gameHwnd;
	if (!game)
		game = FindGameWindow();
	if (!game)
		return false;
	DWORD tid = GetWindowThreadProcessId(game, nullptr);
	if (!tid)
		return false;
	GUITHREADINFO gi{};
	gi.cbSize = sizeof(gi);
	if (!GetGUIThreadInfo(tid, &gi))
		return false;
	if (focus) *focus = gi.hwndFocus;
	if (cap) *cap = gi.hwndCapture;
	return true;
}

// Focus restore: do not ClientCmd +/-attack or +/-forward here to "unstick" keys.
// That races the real key stream (historical match for alive-LMB-dead / spec-LMB-live).
// Not a project-wide ban on ClientCmd(+/-attack): other features may use it with
// explicit reset + real-machine checks. Keyboard/mouse glitches were fixed; do not
// treat that history as a hard veto on unrelated input work.
static void InputFocusTick() {
	static DWORD s_last = 0;
	const DWORD now = GetTickCount();
	if (s_last && now - s_last < 100)
		return;
	s_last = now;
	if (!g_gameHwnd)
		g_gameHwnd = FindGameWindow();
	HWND fg = nullptr, focus = nullptr, cap = nullptr;
	const bool gotGui = InputFocusSample(&fg, &focus, &cap);
	const bool fgGame = HwndIsGameOwned(fg);
	const bool focusGame = HwndIsGameOwned(focus);
	// Foreground == Valve001 is not enough: an invisible MessageBox can steal
	// hwndFocus while GetForegroundWindow still returns the game.
	const bool ours = fgGame && (!gotGui || !focus || focusGame);

	static bool s_init = false;
	static bool s_ours = true;
	if (!s_init) {
		s_init = true;
		s_ours = ours;
		return;
	}
	if (ours == s_ours)
		return;
	char fgc[64]{}, foc[64]{}, capc[64]{};
	HwndClassShort(fg, fgc, 64);
	HwndClassShort(focus, foc, 64);
	HwndClassShort(cap, capc, 64);
	if (!ours) {
		g_focusLeftAt = GetTickCount();
		s_ours = false;
		Log("input-focus left fg=%s focus=%s cap=%s", fgc, foc, capc);
		return;
	}
	s_ours = true;
	const DWORD leftMs = g_focusLeftAt ? (GetTickCount() - g_focusLeftAt) : 0;
	const bool ingame = g_paintInGame.load(std::memory_order_relaxed);
	if (!ingame) {
		Log("input-focus restore fg=%s focus=%s cap=%s (not in-game)", fgc, foc, capc);
		return;
	}
	if (leftMs < 200) {
		Log("input-focus restore skip (left %lums < 200) fg=%s focus=%s",
			(unsigned long)leftMs, fgc, foc);
		return;
	}
	Log("input-focus restore fg=%s focus=%s cap=%s left=%lums (no unstick)",
		fgc, foc, capc, (unsigned long)leftMs);
}



static void SurfColorSwatch(int x, int y, int w, int h, COLORREF fill) {
	if (w < 4 || h < 4) return;
	SurfColor(220, 220, 220, 255);
	SurfFill(x - 1, y - 1, x + w + 1, y + h + 1);
	SurfColor(GetRValue(fill), GetGValue(fill), GetBValue(fill), 255);
	SurfFill(x, y, x + w, y + h);
}

// Parry cues. Loose files plus mounted GAME/VPK. Scan on the menu key and, for
// random mode, once before the first play. Not on every parry.
static constexpr int kParrySoundMax = 64;
static char g_parrySoundList[kParrySoundMax][96]{};
static int g_parrySoundCount = 0;

static void ParrySoundAddFile(const char* filename, void*) {
	if (!filename || !filename[0] || g_parrySoundCount >= kParrySoundMax) return;
	const char* base = filename;
	for (const char* p = filename; *p; ++p)
		if (*p == '/' || *p == '\\') base = p + 1;
	const size_t n = strlen(base);
	if (n < 5 || n > 80 || strpbrk(base, "\";\r\n")) return;
	if (_stricmp(base + n - 4, ".wav") != 0 && _stricmp(base + n - 4, ".mp3") != 0) return;
	char path[96]{};
	snprintf(path, sizeof(path), "skeeto/parry/%s", base);
	for (int i = 0; i < g_parrySoundCount; ++i)
		if (!_stricmp(g_parrySoundList[i], path)) return;
	strncpy(g_parrySoundList[g_parrySoundCount], path, 95);
	g_parrySoundList[g_parrySoundCount][95] = 0;
	++g_parrySoundCount;
}

static void ParrySoundScanGlob(const char* pattern) {
	if (!g_gameL4d2Dir[0] || !pattern) return;
	char pat[MAX_PATH]{};
	snprintf(pat, sizeof(pat), "%s\\%s", g_gameL4d2Dir, pattern);
	for (char* p = pat; *p; ++p)
		if (*p == '/') *p = '\\';
	WIN32_FIND_DATAA fd{};
	HANDLE h = FindFirstFileA(pat, &fd);
	if (h == INVALID_HANDLE_VALUE) return;
	do {
		if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			ParrySoundAddFile(fd.cFileName, nullptr);
	} while (FindNextFileA(h, &fd));
	FindClose(h);
}

void ParrySoundRefreshList() {
	g_parrySoundCount = 0;
	g_parrySoundScanned = true;
	ParrySoundScanGlob("sound\\skeeto\\parry\\*.wav");
	ParrySoundScanGlob("sound\\skeeto\\parry\\*.mp3");
	DlcForEachGameGlob("sound/skeeto/parry/*.wav", &ParrySoundAddFile, nullptr);
	DlcForEachGameGlob("sound/skeeto/parry/*.mp3", &ParrySoundAddFile, nullptr);
	Log("parry sound list n=%d", g_parrySoundCount);
}

static const char* ParrySoundDisplayName() {
	const char* p = strrchr(g_parrySoundSelected, '/');
	return (p && p[1]) ? p + 1 : g_parrySoundSelected;
}

void ParrySoundCycle() {
	ParrySoundRefreshList();
	if (g_parrySoundCount <= 0) {
		g_parrySoundSelected[0] = 0;
		return;
	}
	if (!g_parrySoundSelected[0]) {
		strncpy(g_parrySoundSelected, g_parrySoundList[0], sizeof(g_parrySoundSelected) - 1);
		g_parrySoundSelected[sizeof(g_parrySoundSelected) - 1] = 0;
		return;
	}
	int idx = -1;
	for (int i = 0; i < g_parrySoundCount; ++i)
		if (!_stricmp(g_parrySoundList[i], g_parrySoundSelected)) { idx = i; break; }
	if (idx < 0 || idx + 1 >= g_parrySoundCount) {
		g_parrySoundSelected[0] = 0;
		return;
	}
	strncpy(g_parrySoundSelected, g_parrySoundList[idx + 1], sizeof(g_parrySoundSelected) - 1);
	g_parrySoundSelected[sizeof(g_parrySoundSelected) - 1] = 0;
}

const char* ParrySoundSample() {
	if (g_parrySoundSelected[0]) return g_parrySoundSelected;
	if (!g_parrySoundScanned) ParrySoundRefreshList();
	if (g_parrySoundCount <= 0) return nullptr;
	static unsigned s_rng = 0x27BB2EE6u;
	static int s_last = -1;
	s_rng = s_rng * 1664525u + 1013904223u;
	int pick = (int)((s_rng >> 16) % (unsigned)g_parrySoundCount);
	if (g_parrySoundCount > 1 && pick == s_last) pick = (pick + 1) % g_parrySoundCount;
	s_last = pick;
	return g_parrySoundList[pick];
}

// Engine HUD texture crosshair. Does not touch itempickup.res / r_screenoverlay.
char g_texXhairList[kTexXhairMax][80];
int g_texXhairCount = 0;
int g_texXhairId = -1;
char g_texXhairBound[80]{};
int g_texXhairW = 0;
int g_texXhairH = 0;
int g_texXhairProbeMisses = 0;
DWORD g_texXhairProbeAt = 0;
int g_texXhairRecoveryCount = 0;
char g_texXhairRecoveryBlockedMat[80]{};
DWORD g_texXhairCreateRetryAt = 0;
int g_texXhairCreateFailures = 0;
static constexpr int kTexXhairRecoveryMax = 4;
static constexpr int kTexXhairCreateFailureMax = 6;


static void TexXhairAdd(const char* mat) {
	if (!mat || !mat[0] || TexXhairIsVanillaTest(mat)) return;
	if (g_texXhairCount >= kTexXhairMax) {
		static bool s_cap = false;
		if (!s_cap) {
			s_cap = true;
			Log("xhairTex list capped at %d", kTexXhairMax);
		}
		return;
	}
	for (int i = 0; i < g_texXhairCount; ++i) {
		if (_stricmp(g_texXhairList[i], mat) == 0)
			return;
	}
	strncpy(g_texXhairList[g_texXhairCount], mat, 79);
	g_texXhairList[g_texXhairCount][79] = 0;
	++g_texXhairCount;
}

static void TexXhairAddVmtFile(const char* filename, void*) {
	if (!filename || !filename[0]) return;
	const size_t n = strlen(filename);
	if (n < 5 || _stricmp(filename + n - 4, ".vmt") != 0) return;
	char stem[64]{};
	const size_t stemLen = n - 4;
	if (stemLen >= sizeof(stem)) return;
	memcpy(stem, filename, stemLen);
	stem[stemLen] = 0;
	char mat[80]{};
	snprintf(mat, sizeof(mat), "skeeto/xhair/%s", stem);
	TexXhairAdd(mat);
}

// Empty list / missing VMT must not FindFirst the GAME path on every Paint.
// Menu refresh clears the latch. A failed material retries at this interval.
static bool g_texXhairListScanned = false;
static DWORD g_texXhairMissingUntil = 0;
static char g_texXhairMissingMat[80]{};

static bool TexXhairMissingLatched(const char* mat) {
	if (!mat || !mat[0] || !g_texXhairMissingMat[0] || !g_texXhairMissingUntil)
		return false;
	if (_stricmp(g_texXhairMissingMat, mat)) return false;
	return (LONG)(GetTickCount() - g_texXhairMissingUntil) < 0;
}

static void TexXhairRememberMissing(const char* mat) {
	const bool same = mat && g_texXhairMissingMat[0] && !_stricmp(g_texXhairMissingMat, mat);
	if (!same && mat && mat[0]) {
		strncpy(g_texXhairMissingMat, mat, sizeof(g_texXhairMissingMat) - 1);
		g_texXhairMissingMat[sizeof(g_texXhairMissingMat) - 1] = 0;
		Log("xhairTex no GAME vmt for %s", g_texXhairMissingMat);
	}
	g_texXhairMissingUntil = GetTickCount() + 30000u;
}

void TexXhairRefreshList() {
	g_texXhairListScanned = true;
	g_texXhairMissingUntil = 0;
	g_texXhairMissingMat[0] = 0;
	g_texXhairCount = 0;
	if (g_gameL4d2Dir[0]) {
		char pat[MAX_PATH]{};
		snprintf(pat, sizeof(pat), "%s\\materials\\skeeto\\xhair\\*.vmt", g_gameL4d2Dir);
		WIN32_FIND_DATAA fd{};
		HANDLE h = FindFirstFileA(pat, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
				TexXhairAddVmtFile(fd.cFileName, nullptr);
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
	}
	// Addon VPK is invisible to Win32; list via engine GAME (menu key / first pick only).
	DlcForEachGameGlob("materials/skeeto/xhair/*.vmt", &TexXhairAddVmtFile, nullptr);
	static const char* kWorkshop[] = {
		"vgui/crosshair",
		"vgui/hud/crosshair",
	};
	for (const char* m : kWorkshop) {
		char vmt[96]{};
		snprintf(vmt, sizeof(vmt), "materials/%s.vmt", m);
		if (DlcGameFileExists(vmt))
			TexXhairAdd(m);
	}
	Log("xhairTex list n=%d", g_texXhairCount);
}

int TexXhairIndexOf(const char* mat) {
	if (!mat || !mat[0]) return -1;
	for (int i = 0; i < g_texXhairCount; ++i) {
		if (_stricmp(g_texXhairList[i], mat) == 0)
			return i;
	}
	return -1;
}

const char* TexXhairPickCurrent() {
	// RefreshList is menu-driven. Paint may scan once; an empty result stays empty.
	if (g_texXhairCount <= 0 && !g_texXhairListScanned)
		TexXhairRefreshList();
	if (g_texXhairCount <= 0) return nullptr;
	int idx = TexXhairIndexOf(g_xhairSettings.textureMaterial);
	if (idx < 0) idx = 0;
	strncpy(g_xhairSettings.textureMaterial, g_texXhairList[idx], sizeof(g_xhairSettings.textureMaterial) - 1);
	g_xhairSettings.textureMaterial[sizeof(g_xhairSettings.textureMaterial) - 1] = 0;
	TexXhairApplyCurrent();
	return g_xhairSettings.textureMaterial;
}

static bool SurfEnsureTexXhair() {
	if (!MenuEnsureSurf()) return false;
	const char* mat = g_xhairSettings.textureMaterial[0] ? g_xhairSettings.textureMaterial : TexXhairPickCurrent();
	if (mat && TexXhairIsVanillaTest(mat)) {
		g_xhairSettings.textureMaterial[0] = 0;
		mat = TexXhairPickCurrent();
	}
	if (!mat || !mat[0]) {
		mat = TexXhairPickCurrent();
		if (!mat) return false;
	}
	if (g_texXhairBound[0] && _stricmp(g_texXhairBound, mat))
		g_texXhairRecoveryCount = 0;
	if (g_texXhairRecoveryBlockedMat[0]) {
		if (!_stricmp(g_texXhairRecoveryBlockedMat, mat))
			return false;
		g_texXhairRecoveryBlockedMat[0] = 0;
		g_texXhairRecoveryCount = 0;
	}
	if (g_texXhairId >= 0 && _stricmp(g_texXhairBound, mat) == 0) {
		const DWORD now = GetTickCount();
		if (g_texXhairProbeAt && (LONG)(now - g_texXhairProbeAt) < 0)
			return true;
		g_texXhairProbeAt = now + 1000u;
		int tw = 0, th = 0;
		const bool healthy = SurfTryTextureSize(g_texXhairId, &tw, &th)
			&& (g_texXhairW <= 0 || g_texXhairH <= 0
				|| (tw == g_texXhairW && th == g_texXhairH));
		if (healthy) {
			g_texXhairProbeMisses = 0;
			if (g_texXhairW <= 0 || g_texXhairH <= 0) {
				g_texXhairW = tw;
				g_texXhairH = th;
			}
			return true;
		}
		if (++g_texXhairProbeMisses < 2)
			return true;
		if (g_texXhairRecoveryCount >= kTexXhairRecoveryMax) {
			// Repeated query-only failures are not sufficient reason to leak texture
			// IDs forever. Keep drawing the last ID and disable this soft canary;
			// an actual draw exception still takes the fail-closed path below.
			g_texXhairW = g_texXhairH = 0;
			g_texXhairProbeMisses = 0;
			g_texXhairProbeAt = 0;
			return true;
		}
		SurfTextureFaulted(g_texXhairId);
	}
	const DWORD createNow = GetTickCount();
	if (g_texXhairCreateRetryAt && (LONG)(createNow - g_texXhairCreateRetryAt) < 0)
		return false;
	if (TexXhairMissingLatched(mat))
		return false;

	using CreateIdFn = int(__thiscall*)(void*, bool);
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	using GetSizeFn = void(__thiscall*)(void*, int, int*, int*);
	auto createId = (CreateIdFn)VGet(g_surf, kVmtSurfCreateNewTextureID);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	auto getSize = (GetSizeFn)VGet(g_surf, kVmtSurfDrawGetTextureSize);
	if (!createId || !setFile || !IsExec((void*)createId) || !IsExec((void*)setFile)) {
		Log("xhairTex missing CreateNewTextureID/DrawSetTextureFile");
		return false;
	}

	char vmt[96]{};
	snprintf(vmt, sizeof(vmt), "materials/%s.vmt", mat);
	if (!DlcGameFileExists(vmt)) {
		const char* picked = TexXhairPickCurrent();
		if (picked && _stricmp(picked, mat)) {
			mat = picked;
			if (TexXhairMissingLatched(mat))
				return false;
			snprintf(vmt, sizeof(vmt), "materials/%s.vmt", mat);
			if (!DlcGameFileExists(vmt)) {
				TexXhairRememberMissing(mat);
				return false;
			}
		} else {
			TexXhairRememberMissing(mat);
			return false;
		}
	}

	int id = -1;
	__try {
		id = createId(g_surf, false);
		if (id >= 0)
			setFile(g_surf, id, mat, 0, false);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureCreateFaults;
		id = -1;
	}
	if (id < 0) {
		++g_texXhairCreateFailures;
		if (g_texXhairCreateFailures >= kTexXhairCreateFailureMax) {
			strncpy(g_texXhairRecoveryBlockedMat, mat,
				sizeof(g_texXhairRecoveryBlockedMat) - 1);
			g_texXhairRecoveryBlockedMat[sizeof(g_texXhairRecoveryBlockedMat) - 1] = 0;
		}
		const DWORD retryGap = g_texXhairCreateFailures <= 1 ? 1000u
			: (g_texXhairCreateFailures <= 3 ? 5000u : 30000u);
		g_texXhairCreateRetryAt = createNow + retryGap;
		Log("xhairTex CreateNewTextureID=%d", id);
		return false;
	}

	int tw = 0, th = 0;
	if (getSize && IsExec((void*)getSize))
		SurfTryTextureSize(id, &tw, &th);

	g_texXhairId = id;
	g_texXhairW = tw;
	g_texXhairH = th;
	g_texXhairProbeMisses = 0;
	g_texXhairProbeAt = GetTickCount() + 1000u;
	g_texXhairCreateRetryAt = 0;
	g_texXhairCreateFailures = 0;
	strncpy(g_texXhairBound, mat, sizeof(g_texXhairBound) - 1);
	g_texXhairBound[sizeof(g_texXhairBound) - 1] = 0;
	if (_stricmp(g_xhairSettings.textureMaterial, mat) != 0) {
		strncpy(g_xhairSettings.textureMaterial, mat, sizeof(g_xhairSettings.textureMaterial) - 1);
		g_xhairSettings.textureMaterial[sizeof(g_xhairSettings.textureMaterial) - 1] = 0;
	}
	Log("xhairTex id=%d mat=%s vtf=%dx%d draw=%d", id, mat, tw, th, g_xhairSettings.textureSize);
	return true;
}


// -----------------------------------------------------------------------------
// Skeeto Background Engine render bridge
// Source filesystem/decode live in skeeto_background.cpp. This bridge is the
// only code touching VGUI/Surface and therefore stays on EngineVGui::Paint.
// -----------------------------------------------------------------------------
static bool g_backgroundWasMenuActive = false;
static int g_backgroundTextureId = -1;
static int g_backgroundTextureW = 0;
static int g_backgroundTextureH = 0;
static unsigned int g_backgroundTextureSerial = 0;
using BackgroundGameUiPaintFn = void(__thiscall*)(void*);
static BackgroundGameUiPaintFn g_backgroundOrigGameUiPaint = nullptr;
static void** g_backgroundGameUiPaintSlot = nullptr;
static HMODULE g_backgroundGameUiModule = nullptr;
static bool g_backgroundGameUiHooked = false;
static DWORD g_backgroundGameUiRetryAt = 0;
static bool g_backgroundReplaceArmed = false;
static bool g_backgroundReplacedThisPaint = false;
static bool g_backgroundReplaceLogged = false;
static bool g_backgroundMissLogged = false;
static int g_backgroundScreenW = 0, g_backgroundScreenH = 0;
static int g_backgroundScreenX = 0, g_backgroundScreenY = 0;
static int g_backgroundDrawX0 = 0, g_backgroundDrawY0 = 0;
static int g_backgroundDrawX1 = 0, g_backgroundDrawY1 = 0;
static float g_backgroundDrawU0 = 0.f, g_backgroundDrawV0 = 0.f;
static float g_backgroundDrawU1 = 1.f, g_backgroundDrawV1 = 1.f;
static bool g_backgroundDrawBlack = false;
// L4D2's shipped VBik001 uses CUtlLinkedList's 16-bit material handle.  Keep
// this exact ABI: a failed CreateMaterial returns 0xFFFF, not 0xFFFFFFFF.
using BackgroundBikHandle = uint16_t;
static constexpr BackgroundBikHandle kBackgroundBikInvalid = UINT16_MAX;
static constexpr int kBackgroundBikLoop = 0x1;
// VBik flags: bit 0 loops, bit 1 disables the embedded audio track.
static void* g_backgroundBik = nullptr;
static BackgroundBikHandle g_backgroundBikHandle = kBackgroundBikInvalid;
static void* g_backgroundBikMaterial = nullptr;
static unsigned int g_backgroundBikGeneration = 0;
static int g_backgroundBikTextureId = -1;
static int g_backgroundBikW = 0, g_backgroundBikH = 0;
static float g_backgroundBikU = 1.f, g_backgroundBikV = 1.f;
static float g_backgroundContentU = 1.f, g_backgroundContentV = 1.f;
static bool g_backgroundHoldBlack = false;
// HoldStock paints a full-screen black while media is not ready. Bound it so a
// slow/failed decode after disconnect→menu cannot cover the stock UI forever.
static DWORD g_backgroundHoldBlackSince = 0;
static bool g_backgroundHoldBlackExhausted = false;
static constexpr DWORD kBackgroundHoldBlackMaxMs = 750u;
static bool g_backgroundUsingBik = false;
static bool g_backgroundBikLogged = false;
static unsigned int g_backgroundBikFailedGeneration = 0;
static DWORD g_backgroundBikRetryAt = 0;
// Last backend that actually replaced the stock background. Keep this across
// the intentional in-map teardown. 0=none, 1=Source Surface, 3=native BIK.
static int g_backgroundLastBackend = 0;
static unsigned char* g_backgroundSurfaceRgba = nullptr;
static size_t g_backgroundSurfaceRgbaBytes = 0;

static bool BackgroundModuleSpan(HMODULE mod, uintptr_t* begin, uintptr_t* end) {
	if (!mod || !begin || !end) return false;
	auto dos = (PIMAGE_DOS_HEADER)mod;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)mod + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE || !nt->OptionalHeader.SizeOfImage) return false;
	*begin = (uintptr_t)mod;
	*end = *begin + nt->OptionalHeader.SizeOfImage;
	return *end > *begin;
}

static bool BackgroundPtrInModule(const void* p, HMODULE mod) {
	uintptr_t begin = 0, end = 0;
	return p && BackgroundModuleSpan(mod, &begin, &end)
		&& (uintptr_t)p >= begin && (uintptr_t)p < end;
}

static bool BackgroundSurfaceBindMaterial(int textureId, void* material) {
	SurfFillFlush();
	if (!g_surf || textureId < 0) return false;
	using Fn = void(__thiscall*)(void*, int, void*);
	void* raw = VGet(g_surf, kVmtSurfDrawSetTextureMaterial);
	if (!raw || !IsExec(raw)) return false;
	__try { ((Fn)raw)(g_surf, textureId, material); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	return true;
}

static void BackgroundBikRelease() {
	g_backgroundUsingBik = false;
	if (g_backgroundBikTextureId >= 0 && g_backgroundBikMaterial && g_surf && IfaceAlive(g_surf))
		BackgroundSurfaceBindMaterial(g_backgroundBikTextureId, nullptr);
	if (g_backgroundBik && g_backgroundBikHandle != kBackgroundBikInvalid
		&& IfaceAlive(g_backgroundBik)) {
		using DestroyFn = void(__thiscall*)(void*, BackgroundBikHandle);
		void* raw = VGet(g_backgroundBik, 6);
		if (raw && IsExec(raw)) {
			__try { ((DestroyFn)raw)(g_backgroundBik, g_backgroundBikHandle); }
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}
	}
	g_backgroundBikHandle = kBackgroundBikInvalid;
	g_backgroundBikMaterial = nullptr;
	g_backgroundBikGeneration = 0;
	g_backgroundBikW = g_backgroundBikH = 0;
	g_backgroundBikU = g_backgroundBikV = 1.f;
	// VBik001 is owned by valve_avi.dll; never Release or unload the interface.
	g_backgroundBik = nullptr;
}

static bool BackgroundEnsureBik(const SkeetoBackgroundNativeVideo& native) {
	if (!native.path[0]) return false;
	if (g_backgroundBikGeneration != native.generation
		|| g_backgroundBikHandle == kBackgroundBikInvalid) {
		const DWORD now = GetTickCount();
		if (g_backgroundBikFailedGeneration == native.generation
			&& (LONG)(now - g_backgroundBikRetryAt) < 0)
			return false;
		g_backgroundBikFailedGeneration = native.generation;
		g_backgroundBikRetryAt = now + 2000u;
		BackgroundBikRelease();
		if (!MenuEnsureSurf()) return false;
		g_backgroundBik = GetIface("valve_avi.dll", "VBik001");
		if (!g_backgroundBik || !IfaceAlive(g_backgroundBik)) return false;
		for (int slot = 5; slot <= 12; ++slot)
			if (!IsExec(VGet(g_backgroundBik, slot))) {
				g_backgroundBik = nullptr;
				return false;
			}
		using CreateFn = BackgroundBikHandle(__thiscall*)(void*, const char*, const char*, const char*, int);
		char materialName[64]{};
		snprintf(materialName, sizeof(materialName), "skeeto_background_%08X", native.generation);
		// This L4D2 build has the later four-argument CreateMaterial overload and
		// ReadyForSwap slot, while retaining 16-bit handles.  The flags match the
		// shipped Valve implementation verified in valve_avi.dll.
		// Preserve the BIK's embedded audio. VBik001 exposes no verified
		// per-handle volume control, so the MP4 volume slider does not apply.
		const int flags = kBackgroundBikLoop;
		BackgroundBikHandle handle = kBackgroundBikInvalid;
		__try {
			handle = ((CreateFn)VGet(g_backgroundBik, 5))(g_backgroundBik,
				materialName, native.path, nullptr, flags);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			handle = kBackgroundBikInvalid;
		}
		if (handle == kBackgroundBikInvalid) {
			Log("background: VBik001 rejected %s; stock BIK kept", native.path);
			BackgroundBikRelease();
			return false;
		}
		g_backgroundBikHandle = handle;
		g_backgroundBikGeneration = native.generation;
		using GetMaterialFn = void*(__thiscall*)(void*, BackgroundBikHandle);
		using GetTexCoordFn = void(__thiscall*)(void*, BackgroundBikHandle, float*, float*);
		using GetFrameSizeFn = void(__thiscall*)(void*, BackgroundBikHandle, int*, int*);
		__try {
			g_backgroundBikMaterial = ((GetMaterialFn)VGet(g_backgroundBik, 9))(
				g_backgroundBik, g_backgroundBikHandle);
			((GetTexCoordFn)VGet(g_backgroundBik, 10))(g_backgroundBik,
				g_backgroundBikHandle, &g_backgroundBikU, &g_backgroundBikV);
			((GetFrameSizeFn)VGet(g_backgroundBik, 11))(g_backgroundBik,
				g_backgroundBikHandle, &g_backgroundBikW, &g_backgroundBikH);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			BackgroundBikRelease();
			return false;
		}
		if (!g_backgroundBikMaterial || g_backgroundBikW <= 0 || g_backgroundBikH <= 0
			|| g_backgroundBikU <= 0.f || g_backgroundBikV <= 0.f) {
			BackgroundBikRelease();
			return false;
		}
		if (g_backgroundBikTextureId < 0) {
			using CreateIdFn = int(__thiscall*)(void*, bool);
			void* raw = VGet(g_surf, kVmtSurfCreateNewTextureID);
			if (!raw || !IsExec(raw)) { BackgroundBikRelease(); return false; }
			g_backgroundBikTextureId = ((CreateIdFn)raw)(g_surf, false);
		}
		if (g_backgroundBikTextureId < 0
			|| !BackgroundSurfaceBindMaterial(g_backgroundBikTextureId, g_backgroundBikMaterial)) {
			BackgroundBikRelease();
			return false;
		}
		Log("background: native BIK opened %dx%d texcoord=%.4f,%.4f path=%s",
			g_backgroundBikW, g_backgroundBikH, g_backgroundBikU, g_backgroundBikV, native.path);
		g_backgroundBikFailedGeneration = 0;
		g_backgroundBikRetryAt = 0;
	}
	using ReadyFn = bool(__thiscall*)(void*, BackgroundBikHandle);
	using UpdateFn = bool(__thiscall*)(void*, BackgroundBikHandle);
	bool ready = false;
	__try {
		ready = ((ReadyFn)VGet(g_backgroundBik, 8))(g_backgroundBik, g_backgroundBikHandle);
		if (ready) ((UpdateFn)VGet(g_backgroundBik, 7))(g_backgroundBik, g_backgroundBikHandle);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		BackgroundBikRelease();
		return false;
	}
	g_backgroundUsingBik = true;
	return true;
}

bool BackgroundConsoleOpen() {
	if (!g_engine || !IfaceAlive(g_engine)) return false;
	using ConVisFn = bool(__thiscall*)(void*);
	auto conVis = (ConVisFn)VGet(g_engine, 11); // IVEngineClient::Con_IsVisible
	return conVis && IsExec((void*)conVis) && conVis(g_engine);
}

static bool BackgroundInstallGameUiHook();
static int BackgroundPow2Ceil(int n) {
	if (n <= 1) return 1;
	int p = 1;
	while (p < n) {
		if (p >= 8192) return n;
		p <<= 1;
	}
	return p;
}

// VGUI procedural textures often pad to power-of-two. Sampling U/V=1 then pulls in
// empty padding and looks like a wrong aspect. GetTextureSize can also fail or
// briefly return the previous upload's size after a resize — never snap to 1,1 on
// those frames, and reject obviously stale oversized results.
static void BackgroundNoteContentUv(int frameW, int frameH) {
	if (frameW <= 0 || frameH <= 0) return;
	const int expectW = BackgroundPow2Ceil(frameW);
	const int expectH = BackgroundPow2Ceil(frameH);
	int potW = 0, potH = 0;
	const bool sized = SurfTryTextureSize(g_backgroundTextureId, &potW, &potH);
	if (!sized || potW < frameW || potH < frameH || potW > expectW || potH > expectH) {
		potW = expectW;
		potH = expectH;
	}
	g_backgroundContentU = potW > frameW ? (float)frameW / (float)potW : 1.f;
	g_backgroundContentV = potH > frameH ? (float)frameH / (float)potH : 1.f;
}

static void BackgroundClearHoldPlaceholder() {
	g_backgroundHoldBlack = false;
	g_backgroundHoldBlackSince = 0;
}

static void BackgroundResetHoldBudget() {
	BackgroundClearHoldPlaceholder();
	g_backgroundHoldBlackExhausted = false;
}

static bool BackgroundHoldStock() {
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw <= 0 || sh <= 0) return false;
	if (g_backgroundHoldBlackExhausted) return false;
	const DWORD now = GetTickCount();
	if (!g_backgroundHoldBlackSince) g_backgroundHoldBlackSince = now;
	if ((LONG)(now - g_backgroundHoldBlackSince) >= (LONG)kBackgroundHoldBlackMaxMs) {
		g_backgroundHoldBlackExhausted = true;
		BackgroundClearHoldPlaceholder();
		return false;
	}
	if (!BackgroundInstallGameUiHook()) return false;
	g_backgroundScreenX = 0;
	g_backgroundScreenY = 0;
	g_backgroundScreenW = sw;
	g_backgroundScreenH = sh;
	g_backgroundHoldBlack = true;
	g_backgroundReplaceArmed = true;
	return true;
}

static bool BackgroundDrawReplacement() {
	if (g_backgroundScreenW <= 0 || g_backgroundScreenH <= 0)
		return false;
	if (g_backgroundHoldBlack) {
		SurfColor(0, 0, 0, 255);
		SurfFill(0, 0, g_backgroundScreenW, g_backgroundScreenH);
		g_backgroundReplaceArmed = false;
		g_backgroundReplacedThisPaint = true;
		return true;
	}
	if (g_backgroundUsingBik) {
		if (g_backgroundBikTextureId < 0) return false;
		if (g_backgroundDrawBlack) {
			SurfColor(0, 0, 0, 255);
			SurfFill(g_backgroundScreenX, g_backgroundScreenY,
				g_backgroundScreenX + g_backgroundScreenW,
				g_backgroundScreenY + g_backgroundScreenH);
		}
		SurfColor(255, 255, 255, 255);
		if (!SurfDrawTexturedUv(g_backgroundDrawX0, g_backgroundDrawY0,
			g_backgroundDrawX1, g_backgroundDrawY1, g_backgroundBikTextureId,
			g_backgroundDrawU0, g_backgroundDrawV0, g_backgroundDrawU1, g_backgroundDrawV1))
			return false;
		g_backgroundReplaceArmed = false;
		g_backgroundReplacedThisPaint = true;
		g_backgroundLastBackend = 3;
		if (!g_backgroundBikLogged) {
			g_backgroundBikLogged = true;
			Log("background: replaced stock BIK via independent VBik001 material");
		}
		return true;
	}

	if (g_backgroundTextureId < 0) return false;
	if (g_backgroundDrawBlack) {
		SurfColor(0, 0, 0, 255);
		SurfFill(0, 0, g_backgroundScreenW, g_backgroundScreenH);
	}
	SurfColor(255, 255, 255, 255);
	if (!SurfDrawTexturedUv(g_backgroundDrawX0, g_backgroundDrawY0,
		g_backgroundDrawX1, g_backgroundDrawY1, g_backgroundTextureId,
		g_backgroundDrawU0, g_backgroundDrawV0, g_backgroundDrawU1, g_backgroundDrawV1))
		return false;
	g_backgroundReplaceArmed = false;
	g_backgroundReplacedThisPaint = true;
	g_backgroundLastBackend = 1;
	if (!g_backgroundReplaceLogged) {
		g_backgroundReplaceLogged = true;
		Log("background: replaced stock BIK in CL4DBasePanel::PaintBackground custom=%d",
			g_backgroundTextureId);
	}
	return true;
}

static void __fastcall Hooked_BackgroundGameUiPaint(void* ecx, void*);

bool BackgroundIsGameUiPaintHook(const void* address) {
    return address == (void*)&Hooked_BackgroundGameUiPaint;
}

static void __fastcall Hooked_BackgroundGameUiPaint(void* ecx, void*) {
	// This is CL4DBasePanel::PaintBackground itself.  Drawing here keeps the
	// custom frame below all original menu children and avoids a global D3D hook.
	const bool replaced = g_backgroundReplaceArmed && BackgroundDrawReplacement();
	if (!replaced && g_backgroundOrigGameUiPaint)
		g_backgroundOrigGameUiPaint(ecx);
	MainUiPaintUnderlay(); // Still below native children/popups; never poll homepage input here.
}

bool BackgroundLocateGameUiPaint(HMODULE mod,void*** outSlot,uintptr_t* outPaint) {
    static HMODULE cachedModule=nullptr;static DWORD cachedStamp=0,cachedSize=0;
    static void** cachedSlot=nullptr;static uintptr_t cachedPaint=0;
    if(!mod||!outSlot||!outPaint)return false;
    const auto imageDos=(PIMAGE_DOS_HEADER)mod;
    const auto imageNt=(PIMAGE_NT_HEADERS)((uint8_t*)mod+imageDos->e_lfanew);
    if(cachedModule==mod&&cachedStamp==imageNt->FileHeader.TimeDateStamp&&cachedSize==imageNt->OptionalHeader.SizeOfImage&&cachedSlot) {
        // Fast reacquisition after our own removal; preserve another owner's slot.
        if(!PtrCommitted(cachedSlot)||*cachedSlot!=(void*)cachedPaint||!IsExec((void*)cachedPaint))return false;
        *outSlot=cachedSlot;*outPaint=cachedPaint;return true;
    }
	// L4D2 CL4DBasePanel::PaintBackground.  Resolve by code shape, then locate
	// its unique vtable entry; a game update that changes either simply disables
	// replacement and leaves the stock BIK untouched.
	const uintptr_t paint = FindPat("gameui.dll",
		"55 8B EC 83 EC 14 56 8B F1 80 BE 78 02 00 00 00 0F 85 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B C8");
	if (!paint) {
		Log("background: CL4DBasePanel::PaintBackground pattern missing; stock BIK kept");
		return false;
	}
	auto dos = (PIMAGE_DOS_HEADER)mod;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)mod + dos->e_lfanew);
	const uintptr_t base = (uintptr_t)mod;
	void** found = nullptr;
	int hits = 0;
	auto sec = IMAGE_FIRST_SECTION(nt);
	for (WORD si = 0; si < nt->FileHeader.NumberOfSections; ++si) {
		if (!(sec[si].Characteristics & IMAGE_SCN_MEM_READ)
			|| (sec[si].Characteristics & IMAGE_SCN_MEM_EXECUTE))
			continue;
		DWORD span = sec[si].Misc.VirtualSize;
		if (sec[si].SizeOfRawData > span) span = sec[si].SizeOfRawData;
		const uintptr_t begin = base + sec[si].VirtualAddress;
		const uintptr_t end = begin + span;
		for (uintptr_t p = begin + 128 * sizeof(void*); p + sizeof(void*) <= end; p += sizeof(void*)) {
			void** slot = (void**)p;
			if ((uintptr_t)*slot != paint) continue;
			// PaintBackground is vtable slot 127 in this branch.  Validate the vtable
			// boundary and neighbours before touching read-only gameui memory.
			if (!IsExec(slot[-127]) || IsExec(slot[-128]) || !IsExec(slot[-1]) || !IsExec(slot[1]))
				continue;
			found = slot;
			++hits;
		}
	}
	if (hits != 1 || !found) {
		Log("background: CL4DBasePanel paint vtable candidates=%d; stock BIK kept", hits);
		return false;
	}
    cachedModule=mod;cachedStamp=imageNt->FileHeader.TimeDateStamp;cachedSize=imageNt->OptionalHeader.SizeOfImage;
    cachedSlot=found;cachedPaint=paint;*outSlot=found;*outPaint=paint;return true;
}

static bool BackgroundInstallGameUiHook() {
	if (g_backgroundGameUiHooked) return true;
	const DWORD now = GetTickCount();
	if (g_backgroundGameUiRetryAt && (LONG)(now - g_backgroundGameUiRetryAt) < 0)
		return false;
	g_backgroundGameUiRetryAt = now + 2000u;
	HMODULE mod = GetModuleHandleA("gameui.dll");
	if (!mod) return false;
	uintptr_t paint=0;void** found=nullptr;
	if(!BackgroundLocateGameUiPaint(mod,&found,&paint))return false;
	void* prev = nullptr;
	if (!VtProtectWrite(found, (void*)&Hooked_BackgroundGameUiPaint, &prev)
		|| prev != (void*)paint) {
		if (prev && *found == (void*)&Hooked_BackgroundGameUiPaint)
			VtProtectWrite(found, prev, nullptr);
		Log("background: CL4DBasePanel paint hook install failed; stock BIK kept");
		return false;
	}
	g_backgroundOrigGameUiPaint = (BackgroundGameUiPaintFn)prev;
	g_backgroundGameUiPaintSlot = found;
	g_backgroundGameUiModule = mod;
	g_backgroundGameUiHooked = true;
	g_backgroundGameUiRetryAt = 0;
	Log("background: CL4DBasePanel paint hook installed slot=%p orig=%p", found, prev);
	return true;
}

static void BackgroundRemoveGameUiHook() {
	g_backgroundReplaceArmed = false;
	if (!g_backgroundGameUiHooked) return;
	if (g_backgroundGameUiModule && GetModuleHandleA("gameui.dll") == g_backgroundGameUiModule
		&& g_backgroundGameUiPaintSlot && PtrCommitted(g_backgroundGameUiPaintSlot)
		&& *g_backgroundGameUiPaintSlot == (void*)&Hooked_BackgroundGameUiPaint) {
		VtProtectWrite(g_backgroundGameUiPaintSlot, (void*)g_backgroundOrigGameUiPaint, nullptr);
	}
	g_backgroundGameUiHooked = false;
	g_backgroundGameUiPaintSlot = nullptr;
	g_backgroundGameUiModule = nullptr;
	Log("background: CL4DBasePanel paint hook removed");
}

static void BackgroundRestoreOriginal() {
	BackgroundResetHoldBudget();
	g_backgroundReplaceArmed = false;
	if (!g_mainUiUnderlay.load(std::memory_order_acquire)) BackgroundRemoveGameUiHook();
	BackgroundBikRelease();
	g_backgroundTextureSerial = 0;
	if (g_backgroundSurfaceRgba) {
		free(g_backgroundSurfaceRgba);
		g_backgroundSurfaceRgba = nullptr;
		g_backgroundSurfaceRgbaBytes = 0;
	}
}

static bool BackgroundEnsureTexture(const SkeetoBackgroundFrame& frame) {
	if (!MenuEnsureSurf() || !frame.bgra || frame.width <= 0 || frame.height <= 0) return false;
	if (g_backgroundTextureId < 0) {
		using CreateIdFn = int(__thiscall*)(void*, bool);
		auto create = (CreateIdFn)VGet(g_surf, kVmtSurfCreateNewTextureID);
		if (!create || !IsExec((void*)create)) return false;
		g_backgroundTextureId = create(g_surf, true);
		if (g_backgroundTextureId < 0) return false;
	}
	if (g_backgroundTextureSerial != frame.serial
		|| g_backgroundTextureW != frame.width || g_backgroundTextureH != frame.height) {
		if (!SurfSetTextureBGRX(g_backgroundTextureId, frame.bgra, frame.width, frame.height)) {
			const size_t need = (size_t)frame.width * frame.height * 4u;
			if (need > g_backgroundSurfaceRgbaBytes) {
				void* next = realloc(g_backgroundSurfaceRgba, need);
				if (!next) return false;
				g_backgroundSurfaceRgba = (unsigned char*)next;
				g_backgroundSurfaceRgbaBytes = need;
			}
			for (size_t i = 0; i < need; i += 4) {
				g_backgroundSurfaceRgba[i + 0] = frame.bgra[i + 2];
				g_backgroundSurfaceRgba[i + 1] = frame.bgra[i + 1];
				g_backgroundSurfaceRgba[i + 2] = frame.bgra[i + 0];
				g_backgroundSurfaceRgba[i + 3] = 255;
			}
			SurfSetTextureRGBA(g_backgroundTextureId, g_backgroundSurfaceRgba,
				frame.width, frame.height, 1);
		}
		g_backgroundTextureSerial = frame.serial;
		g_backgroundTextureW = frame.width;
		g_backgroundTextureH = frame.height;
		BackgroundNoteContentUv(frame.width, frame.height);
	}
	return true;
}

static bool BackgroundPrepareDrawDimensions(int width, int height, int fit,
	float texU, float texV) {
	if (width <= 0 || height <= 0 || texU <= 0.f || texV <= 0.f) return false;
	int sx = 0, sy = 0, sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh))
		return false;
	if (sw <= 0 || sh <= 0) return false;
	int x0 = sx, y0 = sy, x1 = sx + sw, y1 = sy + sh;
	float u0 = 0.f, v0 = 0.f, u1 = 1.f, v1 = 1.f;
	bool black = false;
	if (fit == SKEETO_BG_CONTAIN) {
		const double src = (double)width / (double)height;
		const double dst = (double)sw / (double)sh;
		if (src > dst) {
			const int h = (int)(sw / src + 0.5);
			y0 = sy + (sh - h) / 2; y1 = y0 + h;
		} else {
			const int w = (int)(sh * src + 0.5);
			x0 = sx + (sw - w) / 2; x1 = x0 + w;
		}
		black = true;
	} else if (fit == SKEETO_BG_COVER) {
		const double src = (double)width / (double)height;
		const double dst = (double)sw / (double)sh;
		if (src > dst) {
			const float visible = (float)(dst / src);
			u0 = (1.f - visible) * 0.5f * texU;
			u1 = texU - u0;
		} else if (src < dst) {
			const float visible = (float)(src / dst);
			v0 = (1.f - visible) * 0.5f * texV;
			v1 = texV - v0;
		}
	}
	if (fit != SKEETO_BG_COVER || (u0 == 0.f && u1 == 1.f)) u1 = texU;
	if (fit != SKEETO_BG_COVER || (v0 == 0.f && v1 == 1.f)) v1 = texV;
	g_backgroundScreenX = sx;
	g_backgroundScreenY = sy;
	g_backgroundScreenW = sw;
	g_backgroundScreenH = sh;
	g_backgroundDrawX0 = x0;
	g_backgroundDrawY0 = y0;
	g_backgroundDrawX1 = x1;
	g_backgroundDrawY1 = y1;
	g_backgroundDrawU0 = u0;
	g_backgroundDrawV0 = v0;
	g_backgroundDrawU1 = u1;
	g_backgroundDrawV1 = v1;
	g_backgroundDrawBlack = black;
	return true;
}

static bool BackgroundPrepareDraw(const SkeetoBackgroundFrame& frame) {
	if (g_backgroundTextureId >= 0)
		BackgroundNoteContentUv(frame.width, frame.height);
	return BackgroundPrepareDrawDimensions(frame.width, frame.height, frame.fit,
		g_backgroundContentU, g_backgroundContentV);
}

static void BackgroundPaintBeforeOriginal(int mode) {
	const int pauseRequest=g_backgroundPauseRequest.exchange(-1,std::memory_order_acq_rel);
	BackgroundSyncVolumeFromConVar();
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn() || !g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		if (g_backgroundWasMenuActive) {
			SkeetoBackgroundSetMenuActive(false);
			BackgroundRestoreOriginal();
			g_backgroundWasMenuActive = false;
		}
		return;
	}
	const bool mainMenu = g_engine && !EngConnected() && !EngInGame() && !EngDrawingLoading()
		&& (mode & kPaintUiPanels) != 0;
	SkeetoBackgroundSetMenuActive(mainMenu);
	if(pauseRequest>=0&&mainMenu){const auto state=SkeetoBackgroundGetPlayback();SkeetoBackgroundSetPaused(pauseRequest==2?!state.paused:pauseRequest==1);}
	if (!mainMenu) {
		if (g_backgroundWasMenuActive) BackgroundRestoreOriginal();
		else BackgroundResetHoldBudget();
		g_backgroundWasMenuActive = false;
		return;
	}
	g_backgroundWasMenuActive = true;
	if (SkeetoBackgroundPumpMp4Advance()) {
		const char* id = SkeetoBackgroundCurrentId();
		if (id && id[0]) {
			strncpy(g_backgroundId, id, sizeof(g_backgroundId) - 1);
			g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
			g_settingsDirty = true;
			g_settingsSaveAt = GetTickCount() + 800;
		}
	}
	if (!g_backgroundScanAttempted) {
		g_backgroundScanAttempted = true;
		SkeetoBackgroundScan();
		const char* id = SkeetoBackgroundCurrentId();
		if (id && id[0]) {
			strncpy(g_backgroundId, id, sizeof(g_backgroundId) - 1);
			g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
		}
	}
	if (SkeetoBackgroundCurrentType() == SKEETO_BG_VIDEO_BIK) {
		SkeetoBackgroundNativeVideo native{};
		if (!SkeetoBackgroundAcquireNativeVideo(&native)) {
			if (SkeetoBackgroundLoadFailed()) {
				BackgroundRestoreOriginal();
				return;
			}
			if (g_backgroundUsingBik && g_backgroundBikTextureId >= 0) {
				BackgroundResetHoldBudget();
				if (BackgroundInstallGameUiHook()) g_backgroundReplaceArmed = true;
				return;
			}
			// Budget exhausted → leave stock PaintBackground visible (no black cover).
			if (!BackgroundHoldStock()) g_backgroundReplaceArmed = false;
			return;
		}
		if (!g_backgroundUsingBik) {
			if (g_backgroundSurfaceRgba) {
				free(g_backgroundSurfaceRgba);
				g_backgroundSurfaceRgba = nullptr;
				g_backgroundSurfaceRgbaBytes = 0;
			}
		}
		if (!BackgroundEnsureBik(native)
			|| !BackgroundPrepareDrawDimensions(g_backgroundBikW, g_backgroundBikH,
				native.fit, g_backgroundBikU, g_backgroundBikV)) {
			if (SkeetoBackgroundLoadFailed() || !BackgroundHoldStock())
				BackgroundRestoreOriginal();
			return;
		}
		// Hook discovery may be temporarily unavailable while gameui is still
		// settling. Keep the valid native material alive and let the stock panel
		// draw this Paint instead of recreating the BIK decoder every frame.
		if (!BackgroundInstallGameUiHook()) return;
		BackgroundResetHoldBudget();
		g_backgroundReplacedThisPaint = false;
		g_backgroundReplaceArmed = true;
		return;
	}
	if (g_backgroundUsingBik || g_backgroundBikHandle != kBackgroundBikInvalid)
		BackgroundBikRelease();
	SkeetoBackgroundFrame frame{};
	if (!SkeetoBackgroundAcquireFrame(&frame) || !BackgroundEnsureTexture(frame)) {
		if (SkeetoBackgroundLoadFailed()) {
			BackgroundRestoreOriginal();
			return;
		}
		if (g_backgroundTextureId >= 0 && g_backgroundTextureW > 0 && g_backgroundTextureH > 0
			&& BackgroundPrepareDrawDimensions(g_backgroundTextureW, g_backgroundTextureH,
				SkeetoBackgroundFitMode(), g_backgroundContentU, g_backgroundContentV)
			&& BackgroundInstallGameUiHook()) {
			BackgroundResetHoldBudget();
			g_backgroundReplaceArmed = true;
			return;
		}
		if (!BackgroundHoldStock()) g_backgroundReplaceArmed = false;
		return;
	}
	BackgroundResetHoldBudget();
	// Arm only after a valid custom frame and texture exist.  The gameui hook
	// replaces CL4DBasePanel's stock BIK at its exact background layer.
	if (!BackgroundPrepareDraw(frame) || !BackgroundInstallGameUiHook()) return;
	g_backgroundReplacedThisPaint = false;
	g_backgroundReplaceArmed = true;
}

static void BackgroundPaintAfterOriginal() {
	if (!g_backgroundReplaceArmed) return;
	g_backgroundReplaceArmed = false;
	if (!g_backgroundReplacedThisPaint && !g_backgroundMissLogged) {
		g_backgroundMissLogged = true;
		Log("background: CL4DBasePanel background draw not observed in EngineVGui::Paint");
	}
}

static void SurfDrawTexXhair() {
	if (!g_xhairSettings.textureEnabled) return;
	if (SkeetoXhairSuppressed()) return;
	// In third person the texture crosshair sits at the screen centre, which is no longer the aim point:
	// the third-person marker owns that role, so only one aim point is ever on screen.
	if (g_xhairSettings.thirdPersonEnabled && XhairThirdPersonActive()) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!g_engine || !EngInGame()) return;
	if (g_xhairHideScene.load(std::memory_order_relaxed)) return;
	if (EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	if (!SurfEnsureTexXhair()) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	if (g_xhairSettings.textureFullscreen) {
		SurfColor(255, 255, 255, 255);
		SurfDrawTextured(0, 0, sw, sh, g_texXhairId);
		return;
	}
	int box = g_xhairSettings.textureSize;
	if (box < kTexXhairSizeMin) box = kTexXhairSizeMin;
	if (box > kTexXhairSizeMax) box = kTexXhairSizeMax;
	const int cap = (sw < sh) ? sw : sh;
	if (box > cap) box = cap;
	const int x0 = sw / 2 - box / 2;
	const int y0 = sh / 2 - box / 2;
	SurfColor(255, 255, 255, 255);
	SurfDrawTextured(x0, y0, x0 + box, y0 + box, g_texXhairId);
}


static int MenuSx(int x) { return g_menuOx + (int)(x * g_menuScale + 0.5f); }
static int MenuSy(int y) { return g_menuOy + (int)(y * g_menuScale + 0.5f); }

// Design-space row height that tracks menu font size.
static int MenuDesignLineH() {
	const float s = g_menuScale > 0.01f ? g_menuScale : 1.f;
	const int px = g_menuFontTall > 0 ? g_menuFontTall : g_uiFont;
	int h = (int)(px / s + 0.5f) + 4;
	if (h < 18) h = 18;
	if (h > 42) h = 42;
	return h;
}
static int MenuHintGap() {
	return (g_uiFont >= 24) ? 4 : 8;
}
static int MenuBlockGap() {
	return (g_uiFont >= 24) ? 8 : 14;
}
static int MenuFooterReserve() {
	// Extra pad so last line / footer never sits on the outline.
	return MenuDesignLineH() + 24;
}
void MenuNoteBottom(int designY) {
	if (designY > g_menuContentBottom)
		g_menuContentBottom = designY;
}

static int MenuFrameDesignW() {
	return g_menuFrameDesignW > 0 ? g_menuFrameDesignW : kMenuDesignW;
}

static int MenuTextDesignW(const wchar_t* text) {
	if (!text || !text[0]) return 0;
	const float s = g_menuScale > 0.01f ? g_menuScale : 1.f;
	return (int)(SurfTextW(text) / s + 0.5f);
}

static void MenuNoteTextDesign(int designX, const wchar_t* text) {
	if (!text || !text[0]) return;
	const int r = designX + MenuTextDesignW(text);
	if (r > g_menuContentRight)
		g_menuContentRight = r;
}

static void MenuCommitWidthFromContent() {
	const int rightPad = g_uiOutline ? 26 : 22;
	int w = g_menuContentRight + rightPad;
	if (g_menuContentRight < 80)
		w = kMenuDesignW;
	if (w < kMenuDesignW)
		w = kMenuDesignW;
	int maxW = kMenuDesignW;
	if (g_menuClientCw > 40 && g_menuScale > 0.01f) {
		maxW = (int)((g_menuClientCw - 2 * kMenuMargin) / g_menuScale);
		if (maxW < kMenuDesignW)
			maxW = kMenuDesignW;
	}
	if (w > maxW)
		w = maxW;
	g_menuFrameDesignW = w;
}

int SurfWrapDesign(int designY, COLORREF rgb, const wchar_t* text, int afterPad) {
	if (!text || !text[0]) return designY;
	if (g_uiFont >= 24 && afterPad > 4) afterPad = 4;
	const int x0 = MenuSx(14);
	const int rightPad = g_uiOutline ? 26 : 22;
	int maxW = MenuSx(MenuFrameDesignW() - rightPad) - x0;
	if (maxW < 80) maxW = 80;
	int indentN = 0;
	while (text[indentN] == L' ' && indentN < 8)
		++indentN;
	int y = MenuSy(designY);
	const int lineH = (g_menuFontTall > 0 ? g_menuFontTall : 18) + 4;
	const int track = SurfMenuTrackPx();
	int spaceW = SurfGlyphAdvance(g_menuFont, L' ');
	if (spaceW < 1) spaceW = 8;
	const int indentW = indentN * spaceW;
	wchar_t line[256]{};
	int n = 0;
	int curW = 0;
	auto emit = [&]() {
		if (n <= 0) return;
		line[n] = 0;
		if (g_menuLayoutDry)
			MenuNoteTextDesign(14, line);
		else
			SurfText(x0, y, rgb, line);
		y += lineH;
		n = 0;
		curW = 0;
	};
	auto startCont = [&]() {
		n = 0;
		curW = 0;
		if (indentN <= 0) return;
		for (int i = 0; i < indentN && i < 250; ++i)
			line[n++] = L' ';
		curW = indentW;
	};
	for (const wchar_t* p = text; *p; ++p) {
		if (n >= 250) {
			emit();
			startCont();
		}
		const int glyph = SurfGlyphAdvance(g_menuFont, *p);
		const int extra = (n > 0) ? track : 0;
		if (n > indentN && curW + extra + glyph > maxW) {
			emit();
			startCont();
		}
		const int extra2 = (n > 0) ? track : 0;
		line[n++] = *p;
		curW += extra2 + glyph;
	}
	emit();
	if (afterPad < 0) afterPad = 0;
	const int outY = (int)((y - g_menuOy) / (g_menuScale > 0.01f ? g_menuScale : 1.f) + 0.5f) + afterPad;
	MenuNoteBottom(outY);
	return outY;
}

static void MenuPlacePanelXY() {
	if (g_menuClientCw < 80 || g_menuClientCh < 80) {
		g_menuOx = 10;
		g_menuOy = 10;
		return;
	}
	if (g_uiAlignX <= 0) g_menuOx = kMenuMargin;
	else if (g_uiAlignX >= 2) g_menuOx = g_menuClientCw - g_menuW - kMenuMargin;
	else g_menuOx = (g_menuClientCw - g_menuW) / 2;
	if (g_uiAlignY <= 0) g_menuOy = kMenuMargin;
	else if (g_uiAlignY >= 2) g_menuOy = g_menuClientCh - g_menuH - kMenuMargin;
	else g_menuOy = (g_menuClientCh - g_menuH) / 2;
	if (g_menuOx < kMenuMargin) g_menuOx = kMenuMargin;
	if (g_menuOy < kMenuMargin) g_menuOy = kMenuMargin;
}

static void MenuCommitContentLayout() {
	const int reserve = MenuFooterReserve();
	int h = g_menuContentBottom + reserve;
	// Measure failed / empty > keep full reference height (never shrink to a stub panel).
	if (g_menuContentBottom < 48)
		h = kMenuDesignH;
	constexpr int kMinH = 220;
	if (h < kMinH) h = kMinH;
	int maxH = kMenuDesignH;
	if (g_menuClientCh > 40 && g_menuScale > 0.01f) {
		maxH = (int)((g_menuClientCh - 2 * kMenuMargin) / g_menuScale);
		if (maxH < kMinH) maxH = kMinH;
	}
	// Prefer fitting content; only clamp to screen so we never draw taller than the client.
	if (h > maxH) h = maxH;
	g_menuFrameDesignH = h;
	g_menuH = (int)(h * g_menuScale + 0.5f);
	if (g_menuClientCh > 40 && g_menuH > g_menuClientCh - 2 * kMenuMargin)
		g_menuH = g_menuClientCh - 2 * kMenuMargin;
	if (g_menuH < 120) g_menuH = 120;
	const int w = MenuFrameDesignW();
	g_menuW = (int)(w * g_menuScale + 0.5f);
	if (g_menuClientCw > 40 && g_menuW > g_menuClientCw - 2 * kMenuMargin)
		g_menuW = g_menuClientCw - 2 * kMenuMargin;
	if (g_menuW < 200) g_menuW = 200;
	MenuPlacePanelXY();
}

// Resolution-aware menu scale. 100% means the established 1080p size; higher
// resolutions grow proportionally, while the design fit remains a hard cap for
// small/windowed clients.
static void MenuUpdateScale() {
	int cw = 0, ch = 0;
	g_gameHwnd = FindGameWindow();
	RECT crc{};
	if (g_gameHwnd && GetClientRect(g_gameHwnd, &crc)) {
		cw = crc.right - crc.left;
		ch = crc.bottom - crc.top;
	}
	if (cw < 80 || ch < 80) {
		if (MenuEnsureSurf())
			SurfGetScreenSize(&cw, &ch);
	}
	g_menuClientCw = cw;
	g_menuClientCh = ch;
	if (cw < 80 || ch < 80) {
		g_menuScale = 1.f;
		g_menuW = MenuFrameDesignW();
		g_menuH = (int)(g_menuFrameDesignH * g_menuScale + 0.5f);
		if (g_menuH < 160) g_menuH = 160;
		g_menuOx = 10;
		g_menuOy = 10;
		return;
	}
	const float sx = (float)(cw - 2 * kMenuMargin) / (float)kMenuDesignW;
	const float sy = (float)(ch - 2 * kMenuMargin) / (float)kMenuDesignH;
	const float fit = (sx < sy) ? sx : sy;
	float s = (float)ch / 1080.f;
	if (s > fit) s = fit;
	if (s > 2.f) s = 2.f;
	if (s < 0.50f) s = 0.50f;
	s *= (float)g_uiSizePct / 100.f;
	if (s < 0.40f) s = 0.40f;
	g_menuScale = s;
	g_menuW = (int)(MenuFrameDesignW() * s + 0.5f);
	if (g_menuW > cw - 2 * kMenuMargin) g_menuW = cw - 2 * kMenuMargin;
	if (g_menuW < 200) g_menuW = 200;
	g_menuH = (int)(g_menuFrameDesignH * s + 0.5f);
	if (g_menuH > ch - 2 * kMenuMargin) g_menuH = ch - 2 * kMenuMargin;
	if (g_menuH < 160) g_menuH = 160;
	MenuPlacePanelXY();
}


// SurfEnsureSpeedTimerFonts → skeeto_elim_hud.cpp
// SurfEnsureDmg* → skeeto_client_dmg_num.cpp

void HudPanelShadow(int x, int y, int w, int h) {
	SurfColor(0, 0, 0, 52);
	SurfFill(x + 3, y + 3, x + w + 3, y + h + 3);
}

void HudGlassBody(int x, int y, int w, int h) {
	SurfColor(8, 10, 16, 96);
	SurfFill(x, y, x + w, y + h);
	SurfColor(255, 255, 255, 18);
	SurfFill(x + 1, y + 1, x + w - 1, y + 2);
}

void HudCornerBrackets(int x, int y, int w, int h, int len, COLORREF c, int alpha) {
	const int ar = GetRValue(c), ag = GetGValue(c), ab = GetBValue(c);
	SurfColor(ar, ag, ab, alpha);
	SurfFill(x, y, x + len, y + 1);
	SurfFill(x, y, x + 1, y + len);
	SurfFill(x + w - len, y, x + w, y + 1);
	SurfFill(x + w - 1, y, x + w, y + len);
	SurfFill(x, y + h - 1, x + len, y + h);
	SurfFill(x, y + h - len, x + 1, y + h);
	SurfFill(x + w - len, y + h - 1, x + w, y + h);
	SurfFill(x + w - 1, y + h - len, x + w, y + h);
}

void HudTopAccent(int x, int y, int w, COLORREF c, int h) {
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), 230);
	SurfFill(x, y, x + w, y + h);
	SurfColor(255, 255, 255, 50);
	SurfFill(x, y + h, x + w, y + h + 1);
}

void HudSideAccent(int x, int y, int h, COLORREF c, int w) {
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), 230);
	SurfFill(x, y, x + w, y + h);
	SurfColor(255, 255, 255, 60);
	SurfFill(x + w, y, x + w + 1, y + h);
}

void HudTagPill(int x, int y, unsigned long font, const wchar_t* text, COLORREF fg, COLORREF bg) {
	if (!font || !text || !text[0]) return;
	const int tw = SurfTextWFont(font, text);
	const int pad = 4;
	SurfColor(GetRValue(bg), GetGValue(bg), GetBValue(bg), 180);
	SurfFill(x, y, x + tw + pad * 2, y + 14);
	SurfTextAt(font, x + pad, y, fg, text);
}

void HudSegGauge(int x, int y, int w, int h, int pct, COLORREF fg, int segs) {
	if (segs < 2) segs = 2;
	if (pct < 0) pct = 0;
	if (pct > 100) pct = 100;
	const int gap = 2;
	const int segW = (w - gap * (segs - 1)) / segs;
	for (int i = 0; i < segs; ++i) {
		const int sx = x + i * (segW + gap);
		SurfColor(255, 255, 255, 22);
		SurfFill(sx, y, sx + segW, y + h);
		const int thresh = (i + 1) * 100 / segs;
		if (pct >= thresh) {
			SurfColor(GetRValue(fg), GetGValue(fg), GetBValue(fg), 220);
			SurfFill(sx, y, sx + segW, y + h);
		}
	}
}

void HudIntensityColor(int iv, int* r, int* g, int* b) {
	if (!r || !g || !b) return;
	*r = 80; *g = 220; *b = 120;
	if (iv >= 85) { *r = 255; *g = 72; *b = 72; }
	else if (iv >= 50) { *r = 255; *g = 186; *b = 64; }
}

static void HudGlassPanel(int x, int y, int w, int h, int stripe, COLORREF accent, bool preview, int headerH = 22) {
	if (headerH < 18) headerH = 18;
	if (headerH > h - 4) headerH = h - 4;
	HudPanelShadow(x, y, w, h);
	HudGlassBody(x, y, w, h);
	HudSideAccent(x, y, h, accent, stripe > 0 ? stripe : 3);
	SurfColor(255, 255, 255, 40);
	SurfFill(x + stripe, y, x + w, y + 1);
	SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 36);
	SurfFill(x + stripe, y + 1, x + w - 1, y + headerH);
	if (preview) {
		SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 180);
		SurfOutline(x, y, x + w, y + h);
	}
}

// ElimPaintHud / SpeedPaintHud / TimerPaintHud / RoundElapsedMs → skeeto_elim_hud.cpp

// void ClockPaintHud → skeeto_clock_hud.cpp


// INetChannelInfo::GetRemoteFramerate after GetTotalPackets in L4D2 HL2SDK layout.
// Stock L4D2 net_graph prints sv as 1/frameTime (Hz), Var as stdev*1000 (msec).
// NetGraphHudRemoteFramerate → skeeto_netgraph_hud.cpp

// Engine lerp: max(cl_interp, cl_interp_ratio / cl_updaterate) when ratio > 0.
// Takes ConVar pointers so callers that sample repeatedly can cache the lookups.
// NetGraphHudLerpMsFrom → skeeto_netgraph_hud.cpp

// NetGraphHudClientLerpMs → skeeto_netgraph_hud.cpp

// NetGraphHudSample → skeeto_netgraph_hud.cpp




// Official chapter counts (c1..c14). Dark Carnival=5, Cold Stream=4, etc.


// Custom map prefix before "_mN" (e.g. uf_m2_xxx -> "uf"). Empty if none.



// Bound scan of loose maps/*.bsp once per stem; also track session max for VPK-only packs.



unsigned long g_teamFont = 0;
int g_teamFontPx = 0;
unsigned long g_teamFontSm = 0;
int g_teamFontSmPx = 0;
unsigned long g_teamFontLg = 0;
int g_teamFontLgPx = 0;
unsigned long g_dirFont = 0;
int g_dirFontPx = 0;
static constexpr int kDirHudFontPx = 24;
unsigned long g_teamWorldFont = 0;

// =============================================================================
// TeamHud — teammate cards / gather / name cache.
// Game-thread gather. Paint reads slots. Closed: TeamHudEntityPaintWanted + total gate.
// PlayerInfo cache is gather-local; never persist across map/entity lifetimes.
// =============================================================================


TeamHudSlot g_teamHudSlots[kTeamHudMax]{};
TeamHudSlot g_teamHudLocal{};


TeamHudNameCacheEntry g_teamHudNameCache[16]{};
int g_teamHudNameCacheN = 0;

// TeamHudGather already queries PlayerInfo while qualifying each survivor.
// Reuse that snapshot for UID/name fill in the same gather pass instead of
// calling the engine interface again for the same entity.  This cache is
// game-thread owned, valid only for the current gather, and never persists
// across map/entity lifetimes.
PlayerInfo g_teamHudPlayerInfoCache[33]{};
bool g_teamHudPlayerInfoValid[33]{};







// L4D2: NUM_ENT_ENTRY_BITS=12 > mask 0xFFF, but only idx < MAX_EDICTS(2048) are networkable.
// A handle is index | serial << 12. The index alone can name a different entity after
// the slot is reused, so once IClientEntityList slot 4 (GetClientEntityFromHandle, one
// by-value handle argument) is proven against a live handle, lookups also check the
// serial. Until proven, or if it cannot be proven, the index-only behavior is kept.
// Proof and serial lookup run only on the game/Paint thread; every other thread keeps the
// index-only lookup and never touches this state. Unproven (0) retries every 250 ms;
// rejected (-1) is final until g_entlist changes.
int g_handleLookupState = 0; // 0 not yet proven, 1 proven, -1 rejected
static DWORD g_handleLookupTryAt = 0;
static void* g_handleLookupList = nullptr;
static bool HandleLookupOnPaintThread() { return g_paintTid && GetCurrentThreadId() == g_paintTid; }

static void* EntFromHandleSlot(int h) {
	using Fn = void*(__thiscall*)(void*, int);
	return ((Fn)VGet(g_entlist, 4))(g_entlist, h);
}

// Game/Paint thread only. Needs a live local player for a real handle with a serial.
static void HandleLookupProve() {
	if (!g_entlist || !g_engine) return;
	const DWORD now = GetTickCount();
	if (g_handleLookupTryAt && now - g_handleLookupTryAt < 250u) return;
	g_handleLookupTryAt = now;
	if (!IfaceAlive(g_entlist) || !EngInGame() || EngDrawingLoading()) return;
	const int local = EngLocal();
	if (local <= 0 || local >= 2048) return;
	void* e = EntGet(local);
	if (!e || !EntReadable(e)) return;
	using GetRef = const unsigned long*(__thiscall*)(void*);
	auto getRef = (GetRef)VGet(e, 2); // IHandleEntity::GetRefEHandle
	if (!getRef || !IsExec((void*)getRef)) return;
	const unsigned long* ph = getRef(e);
	int h = 0;
	if (!ph || !EntRead(ph, 0, &h)) return;
	if (h == 0 || h == -1 || (h & 0xFFF) != local || ((unsigned)h >> 12) == 0) return;
	void* slot = VGet(g_entlist, 4);
	if (!slot || !IsExec(slot)) { g_handleLookupState = -1; return; }
	const bool ok = EntFromHandleSlot(h) == e
		&& EntFromHandleSlot(h ^ 0x1000) == nullptr
		&& EntFromHandleSlot(-1) == nullptr;
	g_handleLookupState = ok ? 1 : -1;
	Log("handle lookup: IClientEntityList slot 4 %s (local=%d handle=0x%X)",
		ok ? "verified, serial check on" : "rejected, index-only kept", local, (unsigned)h);
}

// True when the serial-checked slot may be used on this call.
bool HandleLookupUsable() {
	if (!HandleLookupOnPaintThread()) return false;
	if (g_handleLookupList != g_entlist) {
		g_handleLookupList = g_entlist;
		g_handleLookupState = 0;
		g_handleLookupTryAt = 0;
	}
	if (g_handleLookupState == 0) HandleLookupProve();
	return g_handleLookupState == 1;
}

void* EntFromHandle(int h) {
	if (h == 0 || h == -1) return nullptr;
	const int idx = h & 0xFFF;
	if (idx <= 0 || idx >= 2048) return nullptr;
	if (HandleLookupUsable()) return EntFromHandleSlot(h);
	return EntGet(idx);
}

int EntIndexFromHandle(int h) {
	if (h == 0 || h == -1) return 0;
	const int idx = h & 0xFFF;
	if (idx <= 0 || idx >= 2048) return 0;
	if (HandleLookupUsable() && !EntFromHandleSlot(h)) return 0;
	return idx;
}









bool WeaponEntIsHuntRifle(int wepIdx);



using WeaponInfoFn = void*(__cdecl*)(unsigned short);
static WeaponInfoFn g_weaponInfoFn = nullptr;

static void WeaponCapacityResolve() {
	// Cold startup only. Current x86 client c0a8e1e...af1f: the native
	// GetWeaponData entry may be detoured by other plugins. Its sibling getter
	// still proves handle +9da and calls the same cdecl FileWeaponInfo lookup.
	// Parse confirms clip_size at +160; never guess a GetMaxClip1 vtable slot.
	uintptr_t getter[2]{}, parser[2]{};
	const int g = CountPat("client.dll", "0F B7 81 DA 09 00 00 50 E8 ?? ?? ?? ?? 83 C4 04 05 A6 00 00 00 C2 04 00", getter, 2);
	const int p = CountPat("client.dll", "68 ?? ?? ?? ?? 8B CF E8 ?? ?? ?? ?? 6A FF 68 ?? ?? ?? ?? 8B CF 89 86 60 01 00 00 E8 ?? ?? ?? ?? 89 86 64 01 00 00", parser, 2);
	const char* key = nullptr; char text[16]{}; int relative = 0;
	if (g == 1 && p == 1 && skmem::Copy(&key, (void*)(parser[0] + 1), sizeof(key))
		&& skmem::CopyCStr(text, sizeof(text), key) && !strcmp(text, "clip_size")
		&& skmem::Copy(&relative, (void*)(getter[0] + 9), sizeof(relative))) {
		const uintptr_t lookup = getter[0] + 13 + relative;
		const unsigned char expected[] = {0x55,0x8b,0xec,0x66,0x8b,0x45,0x08};
		unsigned char body[sizeof(expected)]{};
		if (skmem::Copy(body, (void*)lookup, sizeof(body)) && !memcmp(body, expected, sizeof(body)))
			g_weaponInfoFn = (WeaponInfoFn)lookup;
	}
	Log("weapon capacity: native script lookup=%p; missing/invalid data uses vanilla fallback", (void*)g_weaponInfoFn);
}

// Weapon clip capacity sampling begin
static bool WeaponHasDualPistols(void* weapon) {
	uint8_t dual = 0;
	return g_offHasDualWeapons >= 0 && EntRead(weapon, g_offHasDualWeapons, &dual) && dual != 0;
}

int WeaponClipCapacity(void* weapon, int kind) {
	// Paint/CreateMove game thread, O(1): native table lookup + bounded reads.
	// No IO, allocation, scan or per-entity cache; UI workers only see snapshots.
	int capacity = 0;
	// Existing ListenPump publishes host status independently of local options.
	// Remote servers do not replicate script clip_size: preserve vanilla limits.
	if (g_weaponInfoFn && g_listenHost.load(std::memory_order_relaxed)) {
		void* info = nullptr; unsigned short handle = 0xffff;
		if (!EntRead(weapon, 0x9da, &handle)) return TeamHudGunMaxClipKind(kind);
		__try { info = g_weaponInfoFn(handle); }
		__except (EXCEPTION_EXECUTE_HANDLER) {
			g_weaponInfoFn = nullptr;
			Log("weapon capacity: native lookup fault; disabled, using vanilla fallback");
		}
		if (!EntRead(info, 0x160, &capacity) || capacity < 1 || capacity > 65535) capacity = 0;
	}
	if (!capacity) capacity = TeamHudGunMaxClipKind(kind);
	if (kind == TW_Pistol && WeaponHasDualPistols(weapon)) capacity *= 2;
	return capacity;
}
// Weapon clip capacity sampling end

bool WeaponEntHasDualPistols(int index) {
	if (index <= 0 || index >= 2048) return false;
	return WeaponHasDualPistols(EntGet(index));
}

int WepClipCapResolve(int wepIdx, int /*clip*/) {
	if (wepIdx <= 0 || wepIdx >= 2048) return 0;
	void* weapon = EntGet(wepIdx);
	if (!EntReadable(weapon)) return 0;
	const int kind = TeamHudWepKindCorrected(wepIdx, EntNetClassName(wepIdx));
	return WeaponClipCapacity(weapon, kind);
}



// moved F2: int SurfHudMat(const char* mat);
// moved F2: bool SurfHudMatSize(int id, int* tw, int* th);

// Prefer standalone vgui/hud/icon_* (weapon mods replace these).
// If a material's $basetexture is the full iconsheet (512²), crop with mod_textures UV
// — drawing UV 0–1 on a sheet is what caused the big+small "ghost" icons.






// Contain-fit one icon into the cell. Never crop UV. Never use this on a full iconsheet.

// Fit sprite tile into cell (contain). UV always vs vanilla 512 sheet grid — never trust GetTextureSize.






// Never wipe+recreate when full: that leaked CreateNewTextureID calls in Paint and
// matched "teamhud on > multiplayer play a while > crash" (solo sees fewer unique mats).
HudMatCache g_hudMat[kHudMatMax]{};
int g_hudMatN = 0;
DWORD g_hudMatHealthAt = 0;
int g_hudMatHealthCursor = 0;
// SurfHudMat/SurfHudMatSize are called many times per rendered TeamHud frame.
// A plain linear lookup therefore became progressively more expensive as new
// weapon/mod materials accumulated across chapters. These direct-mapped hints
// keep the common path O(1); collisions safely fall back to the bounded table.
int g_hudMatNameHot[kHudMatMax]{}; // cache index + 1
int g_hudMatIdHot[kHudMatMax]{};   // cache index + 1

static unsigned HudMatNameHash(const char* s) {
	unsigned h = 2166136261u;
	for (; s && *s; ++s) {
		unsigned char c = (unsigned char)*s;
		if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
		h = (h ^ c) * 16777619u;
	}
	return h;
}

static void HudMatIndexOne(int i) {
	if (i < 0 || i >= g_hudMatN) return;
	g_hudMatNameHot[HudMatNameHash(g_hudMat[i].name) & (kHudMatMax - 1)] = i + 1;
	if (g_hudMat[i].id >= 0)
		g_hudMatIdHot[(unsigned)g_hudMat[i].id & (kHudMatMax - 1)] = i + 1;
}

void HudMatRebuildHot() {
	memset(g_hudMatNameHot, 0, sizeof(g_hudMatNameHot));
	memset(g_hudMatIdHot, 0, sizeof(g_hudMatIdHot));
	for (int i = 0; i < g_hudMatN; ++i) HudMatIndexOne(i);
}

// Crashguard: verified x86 startup patches, immutable launch choices, explicit diagnostics.
// Binary constants stay valid without this DLL. The temporary index-init detour removes
// itself on its first native call; never resize a live GPU buffer or patch from Event/recv.
struct CrashGuardPatch {
	void* address;
	unsigned char before[8], after[8];
	size_t length;
	DWORD protection;
	bool writable;
};
struct CrashGuardCommitResult { bool committed; bool protectionWarning; };
static bool CrashGuardReadable(const void* address, size_t length) {
	if (!address || !length) return false;
	MEMORY_BASIC_INFORMATION info{};
	if (!skmem::Query(address, &info, (uintptr_t)_ReturnAddress()) || info.State != MEM_COMMIT
		|| (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
	const uintptr_t start = reinterpret_cast<uintptr_t>(address);
	const uintptr_t region = reinterpret_cast<uintptr_t>(info.BaseAddress);
	return start >= region && start - region <= info.RegionSize
		&& length <= info.RegionSize - (start - region);
}
static void CrashGuardChange(CrashGuardPatch& change, void* address, unsigned before, unsigned after, size_t length) {
	change = {};
	change.address = address;
	change.length = length <= sizeof(unsigned) ? length : 0;
	memcpy(change.before, &before, change.length);
	memcpy(change.after, &after, change.length);
}
static CrashGuardCommitResult CrashGuardCommit(CrashGuardPatch* changes, int count) {
	if (!changes || count < 1 || count > 12) return {};
	bool ok = false;
	bool protectionsRestored = true;
	int written = 0;
	__try {
		for (int i = 0; i < count; ++i) {
			auto& c = changes[i];
			c.writable = false;
			if (!c.length || c.length > sizeof(c.before) || !CrashGuardReadable(c.address, c.length)
				|| memcmp(c.address, c.before, c.length)) return {};
		}
		bool protectedAll = true;
		for (int i = 0; i < count; ++i) {
			auto& c = changes[i];
			if (!memcmp(c.before, c.after, c.length)) continue;
			if (!VirtualProtect(c.address, c.length, PAGE_EXECUTE_READWRITE, &c.protection)) {
				protectedAll = false; break;
			}
			c.writable = true;
		}
		if (protectedAll) {
			for (int i = 0; i < count; ++i)
				if (memcmp(changes[i].address, changes[i].before, changes[i].length)) protectedAll = false;
		}
		if (protectedAll) {
			for (int i = 0; i < count; ++i) {
				if (changes[i].writable) memcpy(changes[i].address, changes[i].after, changes[i].length);
				written = i + 1;
			}
			ok = true;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		for (int i = written - 1; i >= 0; --i) {
			auto& c = changes[i];
			if (c.writable && CrashGuardReadable(c.address, c.length)
				&& !memcmp(c.address, c.after, c.length)) memcpy(c.address, c.before, c.length);
		}
	}
	// Reverse order also restores the original protection when several changes share a page.
	SYSTEM_INFO systemInfo{};
	GetSystemInfo(&systemInfo);
	const uintptr_t pageSize = systemInfo.dwPageSize ? systemInfo.dwPageSize : 4096u;
	const uintptr_t pageMask = ~(pageSize - 1u);
	for (int i = count - 1; i >= 0; --i) {
		auto& c = changes[i];
		if (!c.writable) continue;
		const uintptr_t page = reinterpret_cast<uintptr_t>(c.address) & pageMask;
		bool hasEarlierChangeOnPage = false;
		for (int j = 0; j < i; ++j) {
			if (changes[j].writable && (reinterpret_cast<uintptr_t>(changes[j].address) & pageMask) == page) {
				hasEarlierChangeOnPage = true;
				break;
			}
		}
		if (hasEarlierChangeOnPage) { c.writable = false; continue; }
		FlushInstructionCache(GetCurrentProcess(), c.address, c.length);
		DWORD unused = 0;
		if (!VirtualProtect(c.address, c.length, c.protection, &unused)
			&& !VirtualProtect(c.address, c.length, c.protection, &unused)) protectionsRestored = false;
		for (int j = 0; j < count; ++j)
			if ((reinterpret_cast<uintptr_t>(changes[j].address) & pageMask) == page) changes[j].writable = false;
	}
	return {ok, !protectionsRestored};
}
static int CrashGuardNormalize(int value, bool cache) {
	if (cache) return value == 512 || value == 1024 || value == 2048 ? value : 0;
	return value == 32768 || value == 65535 || value == 131072 ? value : 0;
}
enum CrashGuardState {
	kCrashGuardNoChange, kCrashGuardPending, kCrashGuardArmed, kCrashGuardApplied,
	kCrashGuardUnsupported, kCrashGuardConflict, kCrashGuardLate, kCrashGuardFailed
};
std::atomic<int> g_crashGuardCacheState{kCrashGuardNoChange}, g_crashGuardIndexState{kCrashGuardNoChange};
std::atomic_bool g_crashGuardCacheProtectionWarning{false}, g_crashGuardIndexProtectionWarning{false};
static int g_crashGuardLaunchCacheMb = 0, g_crashGuardLaunchIndexCount = 0;
static DWORD g_crashGuardStartedAt = 0, g_crashGuardCacheTryAt = 0;
static std::atomic_bool g_crashGuardStatusRequested{false};
static HMODULE g_crashGuardShader = nullptr;
using CrashGuardIndexInitFn = void(__thiscall*)(void*);
static CrashGuardIndexInitFn g_crashGuardIndexInit = nullptr;
static CrashGuardPatch g_crashGuardIndexEntry{};
static std::atomic_bool g_crashGuardIndexEntryOwned{false};
static bool CrashGuardModule(HMODULE module, DWORD timestamp, DWORD imageSize) {
	if (!CrashGuardReadable(module, sizeof(IMAGE_DOS_HEADER))) return false;
	__try {
		const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
		if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 4096) return false;
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(reinterpret_cast<const unsigned char*>(module) + dos->e_lfanew);
		return CrashGuardReadable(nt, sizeof(*nt)) && nt->Signature == IMAGE_NT_SIGNATURE
			&& nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386
			&& nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC
			&& nt->FileHeader.TimeDateStamp == timestamp && nt->OptionalHeader.SizeOfImage == imageSize;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static int CrashGuardShaderDelta(HMODULE module) {
	if (CrashGuardModule(module, 0x6A440E0A, 0xFF000)) return 0;
	if (CrashGuardModule(module, 0x6A440DF3, 0xFF000)) return -32;
	return 1; // Unsupported; never treat a failed check as the DX9 offsets.
}
static bool CrashGuardBytes(const void* address, const unsigned char* bytes, size_t length) {
	return CrashGuardReadable(address, length) && memcmp(address, bytes, length) == 0;
}
static bool CrashGuardIndexLayout(HMODULE module, int delta) {
	if (delta == 1) return false;
	auto* base = reinterpret_cast<unsigned char*>(module);
	static const unsigned char ctor[] = {0x53,0x56,0x8B,0xF1,0x57,0x8D,0x4E,0x04,0xC7,0x06};
	static const unsigned char call[] = {0x0F,0xB6,0xC0,0x50,0x68};
	static const unsigned char count[] = {0xC7,0x86,0xC8,0x03,0,0};
	static const unsigned char bytes[] = {0xC7,0x86,0xCC,0x03,0,0};
	return CrashGuardBytes(base + 0xD9F0 + delta, ctor, sizeof(ctor))
		&& CrashGuardBytes(base + 0xCCD1 + delta, call, sizeof(call))
		&& CrashGuardBytes(base + 0xDB24 + delta, count, sizeof(count))
		&& CrashGuardBytes(base + 0xDB1A + delta, bytes, sizeof(bytes))
		&& base[0x8D70 + delta] == 0xB8 && base[0x8D75 + delta] == 0xC3
		&& *reinterpret_cast<uintptr_t*>(base + 0xCE488) == *reinterpret_cast<uintptr_t*>(base + 0xD9FA + delta);
}
static void CrashGuardRestoreIndexEntry() {
	if (!g_crashGuardIndexEntryOwned.load(std::memory_order_acquire)) return;
	CrashGuardPatch restore = g_crashGuardIndexEntry;
	memcpy(restore.before, g_crashGuardIndexEntry.after, restore.length);
	memcpy(restore.after, g_crashGuardIndexEntry.before, restore.length);
	const auto result = CrashGuardCommit(&restore, 1);
	if (result.protectionWarning) g_crashGuardIndexProtectionWarning.store(true, std::memory_order_release);
	if (result.committed) g_crashGuardIndexEntryOwned.store(false, std::memory_order_release);
}
static void __fastcall CrashGuardIndexInitHook(void* object, void*) {
	// Runs in the game's native renderer initialization, before original Init allocates buffers.
	// CAS handles device-reset/reentrant calls even if restoring the prologue is refused.
	int armed = kCrashGuardArmed;
	if (g_crashGuardIndexState.compare_exchange_strong(armed, kCrashGuardPending, std::memory_order_acq_rel)) {
		int state = kCrashGuardConflict;
		__try {
			auto* base = reinterpret_cast<unsigned char*>(g_crashGuardShader);
			const int d = CrashGuardShaderDelta(g_crashGuardShader);
			if (CrashGuardIndexLayout(g_crashGuardShader, d) && object == base + 0xCE488) {
				auto* mesh = static_cast<unsigned char*>(object);
				if (*reinterpret_cast<void**>(mesh + 0x1EC) || *reinterpret_cast<void**>(mesh + 0x3C0)
					|| *reinterpret_cast<void**>(mesh + 0x3C4)) state = kCrashGuardLate;
				else {
					const unsigned count = (static_cast<unsigned>(g_crashGuardLaunchIndexCount) + 1u) & ~1u;
					CrashGuardPatch changes[6]{};
					CrashGuardChange(changes[0], base + 0x8D71 + d, 32768, count, 4);
					CrashGuardChange(changes[1], base + 0xCCD6 + d, 32768, count, 4);
					CrashGuardChange(changes[2], base + 0xDB2A + d, 32768, count, 4);
					CrashGuardChange(changes[3], base + 0xDB20 + d, 65536, count * 2u, 4);
					// The embedded object was already constructed by the DLL's CRT; no GPU/CPU buffer exists yet.
					CrashGuardChange(changes[4], mesh + 0x3C8, 32768, count, 4);
					CrashGuardChange(changes[5], mesh + 0x3CC, 65536, count * 2u, 4);
					const auto result = CrashGuardCommit(changes, 6);
					if (result.protectionWarning) g_crashGuardIndexProtectionWarning.store(true, std::memory_order_release);
					state = result.committed ? kCrashGuardApplied : kCrashGuardFailed;
				}
			}
		} __except (EXCEPTION_EXECUTE_HANDLER) { state = kCrashGuardFailed; }
		g_crashGuardIndexState.store(state, std::memory_order_release);
	}
	CrashGuardRestoreIndexEntry();
	if (g_crashGuardIndexInit) g_crashGuardIndexInit(object);
}
static void CrashGuardBootstrap() {
	g_crashGuardLaunchCacheMb = g_optCrashGuardCacheMb;
	g_crashGuardLaunchIndexCount = g_optCrashGuardIndexCount;
	g_crashGuardStartedAt = GetTickCount();
	if (g_crashGuardLaunchCacheMb) g_crashGuardCacheState.store(kCrashGuardPending, std::memory_order_release);
	if (!g_crashGuardLaunchIndexCount) return; // No loading, scanning, patching or Hook at "No change".
	g_crashGuardIndexState.store(kCrashGuardUnsupported, std::memory_order_release);
	const char* name = CmdLineHasFlag("-vulkan") ? "shaderapivk.dll" : "shaderapidx9.dll";
	g_crashGuardShader = GetModuleHandleA(name);
	// Never load a renderer on this worker: CShaderDeviceBase's CRT constructor records
	// the loading thread as device owner. Preloading here makes native main-thread events
	// requeue indefinitely (confirmed in the two 2026-10-07 startup OOM dumps).
	// Wait only for the game's normal loader. No Source interfaces, extra thread or IO.
	const DWORD waitStarted = GetTickCount();
	while (!g_crashGuardShader && g_run.load(std::memory_order_relaxed)
		&& GetTickCount() - waitStarted < 15000u) {
		Sleep(1);
		g_crashGuardShader = GetModuleHandleA(name);
	}
	Log("crashguard: native backend=%s module=%p wait=%lu ms worker=%lu requested=%d",
		name, g_crashGuardShader, GetTickCount() - waitStarted, GetCurrentThreadId(), g_crashGuardLaunchIndexCount);
	const int d = CrashGuardShaderDelta(g_crashGuardShader);
	if (d == 1) return;
	g_crashGuardIndexState.store(kCrashGuardConflict, std::memory_order_release);
	__try {
		auto* base = reinterpret_cast<unsigned char*>(g_crashGuardShader);
		auto* mesh = base + 0xCE488;
		// GetModuleHandle may see the image before its CRT has constructed CMeshMgr.
		// A zero vtable is still loading, not evidence of another platform's patch.
		// Wait for the original constructor; never patch a half-constructed instance.
		while (!*reinterpret_cast<volatile uintptr_t*>(mesh) && g_run.load(std::memory_order_relaxed)
			&& GetTickCount() - waitStarted < 15000u) Sleep(1);
		if (!CrashGuardIndexLayout(g_crashGuardShader, d)) {
			Log("crashguard: index layout refused live-vtable=%p ctor-vtable=%p wait=%lu ms",
				*reinterpret_cast<void**>(mesh), *reinterpret_cast<void**>(base + 0xD9FA + d), GetTickCount() - waitStarted);
			return;
		}
		if (*reinterpret_cast<void**>(mesh + 0x1EC) || *reinterpret_cast<void**>(mesh + 0x3C0)
			|| *reinterpret_cast<void**>(mesh + 0x3C4)) {
			g_crashGuardIndexState.store(kCrashGuardLate, std::memory_order_release); return;
		}
		static const unsigned char prologue[] = {0x56,0x8B,0xF1,0x57,0x6A,0x24};
		auto* entry = base + 0xCC90 + d;
		if (!CrashGuardBytes(entry, prologue, sizeof(prologue))) {
			Log("crashguard: index Init entry differs from original; skip"); return;
		}
		auto* trampoline = static_cast<unsigned char*>(VirtualAlloc(nullptr, 11, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
		if (!trampoline) { g_crashGuardIndexState.store(kCrashGuardFailed, std::memory_order_release); return; }
		memcpy(trampoline, prologue, 6);
		trampoline[6] = 0xE9;
		const uintptr_t returnJump = reinterpret_cast<uintptr_t>(entry + 6) - reinterpret_cast<uintptr_t>(trampoline + 11);
		memcpy(trampoline + 7, &returnJump, 4);
		DWORD previous = 0;
		if (!VirtualProtect(trampoline, 11, PAGE_EXECUTE_READ, &previous)) {
			VirtualFree(trampoline, 0, MEM_RELEASE);
			g_crashGuardIndexState.store(kCrashGuardFailed, std::memory_order_release); return;
		}
		FlushInstructionCache(GetCurrentProcess(), trampoline, 11);
		g_crashGuardIndexInit = reinterpret_cast<CrashGuardIndexInitFn>(trampoline);
		g_crashGuardIndexEntry = {};
		g_crashGuardIndexEntry.address = entry;
		g_crashGuardIndexEntry.length = 6;
		memcpy(g_crashGuardIndexEntry.before, prologue, 6);
		g_crashGuardIndexEntry.after[0] = 0xE9;
		const uintptr_t detourJump = reinterpret_cast<uintptr_t>(&CrashGuardIndexInitHook) - reinterpret_cast<uintptr_t>(entry + 5);
		memcpy(g_crashGuardIndexEntry.after + 1, &detourJump, 4);
		g_crashGuardIndexEntry.after[5] = 0x90;
		g_crashGuardIndexEntryOwned.store(true, std::memory_order_release);
		g_crashGuardIndexState.store(kCrashGuardArmed, std::memory_order_release);
		CrashGuardPatch install = g_crashGuardIndexEntry; // Keep the published entry bytes immutable for the native caller.
		const auto installResult = CrashGuardCommit(&install, 1);
		if (installResult.protectionWarning) g_crashGuardIndexProtectionWarning.store(true, std::memory_order_release);
		if (!installResult.committed) {
			// A protection-restore failure may still have installed our bytes; retain the valid trampoline.
			CrashGuardRestoreIndexEntry();
			g_crashGuardIndexState.store(kCrashGuardFailed, std::memory_order_release);
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) { g_crashGuardIndexState.store(kCrashGuardFailed, std::memory_order_release); }
	Log("crashguard: index startup state=%d", g_crashGuardIndexState.load(std::memory_order_acquire));
}
static int CrashGuardApplyCache() {
	if (!g_cvar) return kCrashGuardPending;
	const HMODULE module = GetModuleHandleA("datacache.dll");
	if (!module) return kCrashGuardPending;
	if (!CrashGuardModule(module, 0x6A440DAD, 0x49000)) return kCrashGuardUnsupported;
	unsigned used = 0, limit = 0;
	if (!MemoryHudReadDc(&used, &limit)) return kCrashGuardPending;
	__try {
		auto* base = reinterpret_cast<unsigned char*>(module);
		void* root = CvarParent(CvarFind("datacachesize"));
		static const unsigned char arithmetic[] = {0x99,0x81,0xE2,0xFF,0xFF,0x0F,0,0x03,0xC2,0xC1,0xF8,0x14};
		static const unsigned char setter[] = {0x55,0x8B,0xEC,0x56,0x57,0x8B,0x7D,0x08,0x8D,0x71,0x08};
		static const unsigned char callback[] = {0x55,0x8B,0xEC,0x83,0xEC,0x08,0x8B,0x45,0x08,0x50,0x8D,0x4D,0xF8};
		if (root != base + 0x3D858 || !CrashGuardReadable(root, 0x48)
			|| *reinterpret_cast<void**>(base + 0x3D89C) != base + 0x18E0
			|| !CrashGuardBytes(base + 0x1402, arithmetic, sizeof(arithmetic))
			|| !CrashGuardBytes(base + 0x1924, arithmetic, sizeof(arithmetic))
			|| !CrashGuardBytes(base + 0x13E0, setter, sizeof(setter))
			|| !CrashGuardBytes(base + 0x18E0, callback, sizeof(callback))) return kCrashGuardConflict;
		void* cache = GetIface("datacache.dll", "VDataCache003");
		if (!IfaceAlive(cache) || VGet(cache, 5) != base + 0x13E0) return kCrashGuardConflict;
		CrashGuardPatch changes[4]{};
		const float wanted = static_cast<float>(g_crashGuardLaunchCacheMb);
		unsigned newMax = 0; memcpy(&newMax, &wanted, 4);
		CrashGuardChange(changes[0], base + 0x2A7FC, 0x44000000u, newMax, 4); // 512.0f
		CrashGuardChange(changes[1], base + 0x3D898, 0x44000000u, newMax, 4); // ConVar maximum
		const unsigned shift = g_crashGuardLaunchCacheMb == 2048 ? 0xE8u : 0xF8u;
		// Preserve native rounding and -1 sentinel; use logical SHR for unsigned 2GiB budgets.
		CrashGuardChange(changes[2], base + 0x140C, 0xF8, shift, 1);
		CrashGuardChange(changes[3], base + 0x192E, 0xF8, shift, 1);
		const auto result = CrashGuardCommit(changes, 4);
		if (result.protectionWarning) g_crashGuardCacheProtectionWarning.store(true, std::memory_order_release);
		if (!result.committed) return kCrashGuardFailed;
		const unsigned bytes = static_cast<unsigned>(g_crashGuardLaunchCacheMb) << 20;
		int signedBytes = 0; memcpy(&signedBytes, &bytes, sizeof(bytes));
		using SetSizeFn = void(__thiscall*)(void*, int);
		reinterpret_cast<SetSizeFn>(base + 0x13E0)(cache, signedBytes);
		// Native SetSize also updates the ConVar string/value via its own callback, once.
		return MemoryHudReadDc(&used, &limit) && limit == bytes
			&& *reinterpret_cast<int*>(base + 0x3D888) == g_crashGuardLaunchCacheMb
			? kCrashGuardApplied : kCrashGuardFailed;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return kCrashGuardFailed; }
}
static const wchar_t* CrashGuardStateName(int state) {
	switch (state) {
	case kCrashGuardNoChange: return UiText(UiId::CrashGuardNoChange, L"不改");
	case kCrashGuardPending: return UiText(UiId::CrashGuardPending, L"等待启动应用");
	case kCrashGuardArmed: return UiText(UiId::CrashGuardArmed, L"等待原生初始化");
	case kCrashGuardApplied: return UiText(UiId::CrashGuardApplied, L"已应用");
	case kCrashGuardUnsupported: return UiText(UiId::CrashGuardUnsupported, L"游戏 DLL 版本不匹配，未修改");
	case kCrashGuardConflict: return UiText(UiId::CrashGuardConflict, L"原始状态不匹配，已跳过");
	case kCrashGuardLate: return UiText(UiId::CrashGuardLate, L"缓冲区已初始化，已跳过");
	default: return UiText(UiId::CrashGuardFailed, L"应用或核验失败");
	}
}

static void CrashGuardFormatState(int state, bool protectionWarning, wchar_t* output, size_t capacity);
static bool LocalBugTeleport();
static void LocalPlaySetCharChangeEnabled(bool enabled, const char* why);
static const wchar_t* CacheOffloadStateName(skeeto_cache::Status status);
void CrashGuardMenuFormatState(int state, bool protectionWarning, wchar_t* output, size_t capacity) {
	CrashGuardFormatState(state, protectionWarning, output, capacity);
}
bool LocalListenMenuTeleportBug() { return LocalBugTeleport(); }
void LocalListenMenuPickCharacter(int digit) {
	if (digit < 1 || digit > 8) return;
	const LocalPlayCharPick& c = kLocalPlayChars[digit - 1];
	LocalPlayChangeSurvivor(c.prop, c.model, c.name);
}
void LocalListenMenuSetCharChange(bool enabled) { LocalPlaySetCharChangeEnabled(enabled, "char-menu"); }
const char* ParrySoundMenuDisplayName() { return ParrySoundDisplayName(); }
const wchar_t* CacheOffloadMenuStateName(skeeto_cache::Status status) { return CacheOffloadStateName(status); }
static void CrashGuardFormatState(int state, bool protectionWarning, wchar_t* output, size_t capacity) {
	const wchar_t* name = CrashGuardStateName(state);
	if (protectionWarning)
		swprintf_s(output, capacity, UiText(UiId::CrashGuardProtectionWarningFormat,
			L"%s（恢复内存页原权限失败，请检查并重启游戏）"), name);
	else wcscpy_s(output, capacity, name);
}
static void CrashGuardEcho(const wchar_t* text) {
	char utf8[1536]{};
	if (WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8, sizeof(utf8), nullptr, nullptr)) ConEcho(utf8);
}
static const wchar_t* CacheOffloadStateName(skeeto_cache::Status status) {
	switch(status) {
	case skeeto_cache::Status::Off: return UiText(UiId::CacheOffloadOff,L"未启用");
	case skeeto_cache::Status::Starting: return UiText(UiId::CacheOffloadStarting,L"等待缓存接口");
	case skeeto_cache::Status::Ready: return UiText(UiId::CacheOffloadReady,L"已启用");
	case skeeto_cache::Status::Unsupported: return UiText(UiId::CacheOffloadUnsupported,L"游戏 DLL 版本不匹配，未启用");
	case skeeto_cache::Status::Conflict: return UiText(UiId::CacheOffloadConflict,L"检测到缓存接口改动，已停止搬运");
	case skeeto_cache::Status::HostFailed: return UiText(UiId::CacheOffloadHostFailed,L"辅助进程不可用，已停止搬运");
	default: return UiText(UiId::CacheOffloadFailed,L"初始化失败，未启用");
	}
}
static void CacheOffloadReport() {
	const auto s=skeeto_cache::ReadSnapshot();
	wchar_t text[384]{};
	swprintf_s(text,UiText(UiId::CacheOffloadReportLaunch,L"缓存搬运: 保存=%d, 本次启动=%d, 状态=%s"),
		g_optCacheOffload?1:0,g_cacheOffloadLaunch?1:0,CacheOffloadStateName(s.status));
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportBytes,L"当前外置=%u 项 / %.2f MB; 模型=%.2f MB, 动画=%.2f MB, 声音=%.2f MB"),
		s.coldItems,(s.meshBytes+s.animationBytes+s.audioBytes)/1048576.0,s.meshBytes/1048576.0,s.animationBytes/1048576.0,s.audioBytes/1048576.0);
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportHost,L"辅助进程 PID=%u, 实际映射=%.1f MB, 正在搬运=%u 项 / %.1f MB"),s.hostPid,s.hostBytes/1048576.0,s.pendingItems,s.pendingBytes/1048576.0);
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportCounts,L"取回=%u 次, 失败=%u 次, 保护不足保留=%u 项, 累计回收=%.2f MB"),s.restores,s.failures,s.unsafeItems,s.reclaimedBytes/1048576.0);
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportHistory,L"本次启动: 累计搬出=%.2f MB / %u 次, 外置峰值=%.2f MB"),s.movedBytes/1048576.0,s.moves,s.peakColdBytes/1048576.0);
	CrashGuardEcho(text);
	const wchar_t* names[3]{UiText(UiId::CacheOffloadModel,L"模型"),UiText(UiId::CacheOffloadAnimation,L"动画"),UiText(UiId::CacheOffloadSound,L"声音")};
	for(int i=0;i<3;++i){
		swprintf_s(text,UiText(UiId::CacheOffloadReportSource,L"%s: 接入=%d, 源缓存=%.2f MB, 锁定采样=%.2f MB / %u 项, 跟踪=%u 项, 保护不足保留=%u 项"),
			names[i],(s.boundMask&(1u<<i))?1:0,s.residentBytes[i]/1048576.0,s.lockedBytes[i]/1048576.0,s.lockedItems[i],s.trackedItems[i],s.unsafePerKind[i]);
		CrashGuardEcho(text);
		swprintf_s(text,UiText(UiId::CacheOffloadReportRetained,L"%s: 近期访问=%.2f MB, 保护不足保留=%.2f MB, 旧动画池=%.2f MB; 原生锁定累计字段=%u 字节 / %u 项"),
			names[i],s.idleBytes[i]/1048576.0,s.unsafeBytes[i]/1048576.0,s.slabBytes[i]/1048576.0,s.rawLockedBytes[i],s.rawLockedItems[i]);
		CrashGuardEcho(text);
	}
	swprintf_s(text,UiText(UiId::CacheOffloadReportAudio,L"声音 DLL 核验=%d, 声音接入=%d, 动画可释放页分配=%d; 当前闲置门槛=%u 秒，仅允许释放已核验的模型自身缓存锁"),
		s.audioVerified?1:0,(s.boundMask&(1u<<2))?1:0,s.independentAnimations?1:0,s.idleMs/1000u);
	CrashGuardEcho(text);
	CrashGuardEcho(UiText(UiId::CacheOffloadReportSchedule,L"搬运调度: 最多 16 项在途，每次维护总复制 512 KB、预算 0.5 ms（单次系统操作可能超出）；进图前 30 秒按闲置 3 秒挑选，之后恢复 10 秒。进图加速、在途搬运和主动回收逐 Paint 推进，其余巡检最多 20 Hz；辅助进程按事件唤醒。"));
	swprintf_s(text,UiText(UiId::CacheOffloadReportAudioHistory,L"声音 WaveData: 外置峰值=%.2f MB, 累计搬出=%.2f MB, 累计取回=%.2f MB, 状态查询=%u 次（外置时=%u 次）；只统计本分区，不代表全部声音内存。"),s.audioPeakBytes/1048576.0,s.audioMovedBytes/1048576.0,s.audioRestoredBytes/1048576.0,s.audioMetadataChecks,s.audioColdMetadataChecks);
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportVa,L"独立缓冲占用 VA=%.2f MB, 搬出累计实际释放 VA=%.2f MB, 分配/释放失败=%u; 累计释放可重复，不是 AV 净增量，也不包含原生堆释放。"),
		s.bufferVaBytes/1048576.0,s.moveReleasedVaBytes/1048576.0,s.bufferFailures);
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportMeshPin,L"模型自身缓存锁释放=%u 次, 帧结束提交=%u 次, 帧结束提交峰值=%.3f ms; 其他锁和裸指针仍保留。"),
		s.meshPinReleases,s.meshDeferredCommits,s.meshCommitPeakMs);
	CrashGuardEcho(text);
	swprintf_s(text,UiText(UiId::CacheOffloadReportInventory,L"锁定采样有效=%d, 巡检周期=%u ms（跨帧，不是 CPU 耗时）；逐条采样，非同时快照。保护不足含裸指针和接入前未知条目；保留原因可以重叠。"),s.inventoryReady?1:0,s.inventoryCycleMs);
	CrashGuardEcho(text);
	if(s.timing){
		swprintf_s(text,UiText(UiId::CacheOffloadReportTiming,L"HUD 计时: 最近窗口维护均值/峰值=%.3f/%.3f ms, 本次启动观测取回峰值=%.3f ms"),s.maintenanceAvgMs,s.maintenancePeakMs,s.restorePeakMs);
		CrashGuardEcho(text);
	}
	CrashGuardEcho(UiText(UiId::CacheOffloadTimingHint,L"维护计时只含本模块 Paint 工作；取回计时含映射、分配和复制，不含完整帧或其他 Hook/宿主开销。HUD 关闭或隐藏时停止计时。"));
	CrashGuardEcho(UiText(UiId::CacheOffloadMeasureHint,L"当前外置是此刻未取回的数据；VA释放累计只统计搬出时实际归还的独立页，允许重复，不等于 AV 净节省。回收是主动丢弃外置项，另行计数。其他锁、裸指针、旧动画池和不支持的资源仍留在游戏。"));
}
static void CacheOffloadGamePump() {
	if(!g_run.load(std::memory_order_relaxed)||!g_ready.load(std::memory_order_acquire))return;
	if(g_cacheOffloadLaunch){
		const bool playing=EngInGame(),loading=EngDrawingLoading();
		skeeto_cache::SetTimingEnabled(g_optCacheOffload && g_optCacheOffloadHud && SkeetoFeaturesOn()
			&& !HudCustomHidden() && !g_hudPostMissionQuiet && playing && !loading
			&& !g_paintGameUiVisible.load(std::memory_order_relaxed));
		skeeto_cache::Pump(playing,loading);
	}
	if(g_cacheOffloadReportRequested.exchange(false,std::memory_order_acq_rel))CacheOffloadReport();
}
static void SkCmd_CacheStatus(int*) { g_cacheOffloadReportRequested.store(true,std::memory_order_release); }
static void SkCmd_CacheReclaim(int*) { if(g_cacheOffloadLaunch)skeeto_cache::RequestReclaim(); }
static void CrashGuardReport() {
	wchar_t line[384]{};
	wchar_t cacheState[160]{}, indexState[160]{};
	CrashGuardFormatState(g_crashGuardCacheState.load(std::memory_order_acquire),
		g_crashGuardCacheProtectionWarning.load(std::memory_order_acquire), cacheState, _countof(cacheState));
	CrashGuardFormatState(g_crashGuardIndexState.load(std::memory_order_acquire),
		g_crashGuardIndexProtectionWarning.load(std::memory_order_acquire), indexState, _countof(indexState));
	swprintf_s(line, UiText(UiId::CrashGuardReportCache, L"Datacache: 保存=%d MB, 本次启动=%d MB, 状态=%s (0=不改)"),
		g_optCrashGuardCacheMb, g_crashGuardLaunchCacheMb, cacheState);
	CrashGuardEcho(line);
	unsigned used = 0, limit = 0;
	if (MemoryHudReadDc(&used, &limit)) {
		swprintf_s(line, UiText(UiId::CrashGuardReportCacheLive, L"Datacache 实际用量=%.1f MB, 实际上限=%.1f MB"), used / 1048576.0, limit / 1048576.0);
		CrashGuardEcho(line);
	} else CrashGuardEcho(UiText(UiId::CrashGuardCacheUnavailable, L"Datacache: 当前接口不可用，无法核验实际上限。"));
	swprintf_s(line, UiText(UiId::CrashGuardReportIndex, L"index_buffer_size: 保存=%d, 本次启动=%d, 状态=%s (0=不改)"),
		g_optCrashGuardIndexCount, g_crashGuardLaunchIndexCount, indexState);
	CrashGuardEcho(line);
	const char* name = CmdLineHasFlag("-vulkan") ? "shaderapivk.dll" : "shaderapidx9.dll";
	const HMODULE module = GetModuleHandleA(name); // Diagnostic is read-only; never load a backend.
	const int d = CrashGuardShaderDelta(module);
	if (d == 1) {
		CrashGuardEcho(UiText(UiId::CrashGuardIndexUnavailable, L"索引缓冲: 当前模块缺失或版本不匹配，无法核验。")); return;
	}
	__try {
		auto* base = reinterpret_cast<unsigned char*>(module);
		if (!CrashGuardIndexLayout(module, d)) {
			CrashGuardEcho(UiText(UiId::CrashGuardIndexUnavailable, L"索引缓冲: 当前模块缺失或版本不匹配，无法核验。")); return;
		}
		auto* buffer = *reinterpret_cast<unsigned char**>(base + 0xCE488 + 0x1EC);
		unsigned live = 0;
		if (buffer && CrashGuardReadable(buffer, 0x24)) live = *reinterpret_cast<unsigned*>(buffer + 4);
		const unsigned embedded = *reinterpret_cast<unsigned*>(base + 0xCE488 + 0x3C8);
		const unsigned maximum = *reinterpret_cast<unsigned*>(base + 0x8D71 + d);
		swprintf_s(line, UiText(UiId::CrashGuardReportIndexLive, L"索引缓冲实际容量=%u, 内置缓冲容量=%u, 渲染查询上限=%u (0=尚未创建)"), live, embedded, maximum);
		CrashGuardEcho(line);
		if (g_crashGuardLaunchIndexCount) {
			const unsigned expected = (static_cast<unsigned>(g_crashGuardLaunchIndexCount) + 1u) & ~1u;
			if (!live) CrashGuardEcho(UiText(UiId::CrashGuardIndexVerifyPending, L"索引容量核验: 运行时缓冲尚未创建，暂不能确认。"));
			else if (live == expected && embedded == expected && maximum == expected)
				CrashGuardEcho(UiText(UiId::CrashGuardIndexVerifyPass, L"索引容量核验: 三处运行时容量均与本次启动档位一致。"));
			else CrashGuardEcho(UiText(UiId::CrashGuardIndexVerifyMismatch, L"索引容量核验: 运行时容量与本次启动档位不一致，请检查上述状态。"));
		}
		CrashGuardEcho(UiText(UiId::CrashGuardReportIndexExplain, L"65535 档按引擎偶数对齐为 65536；上述容量来自运行时对象，不是 ini 数字，也不代表所有闪退已解决。"));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		CrashGuardEcho(UiText(UiId::CrashGuardIndexUnavailable, L"索引缓冲: 当前模块缺失或版本不匹配，无法核验。"));
	}
}
static void CrashGuardClearDecalsPump() {
	if (!g_optCrashGuardAutoClearDecals || !g_run.load(std::memory_order_relaxed)
		|| !SkeetoFeaturesOn() || !g_engine || !EngInGame() || EngDrawingLoading()) {
		if (!g_optCrashGuardAutoClearDecals) g_crashGuardClearDecalsImmediate = false;
		return;
	}
	const DWORD now = GetTickCount();
	const DWORD intervalMs = (DWORD)g_optCrashGuardClearDecalsInterval * 1000u;
	const bool due = g_crashGuardClearDecalsImmediate
		|| !g_crashGuardClearDecalsLastAt
		|| now - g_crashGuardClearDecalsLastAt >= intervalMs;
	if (!due) return;
	g_crashGuardClearDecalsImmediate = false;
	g_crashGuardClearDecalsLastAt = now;
	UnlockConCommand("r_cleardecals", 0, kFCvarClientCmdCanExecute);
	EngClientCmdUnrestricted("r_cleardecals");
	static DWORD s_loggedAt = 0;
	if (!s_loggedAt || now - s_loggedAt > 60000u) {
		s_loggedAt = now;
		Log("crashguard: r_cleardecals interval=%ds", g_optCrashGuardClearDecalsInterval);
	}
}

static void CrashGuardGamePump() {
	if (!g_run.load(std::memory_order_relaxed) || !g_ready.load(std::memory_order_acquire)) return;
	// A full Paint proves renderer initialization has passed. If its one-shot hook never
	// ran, disarm now instead of applying a surprise patch during a later device reset.
	int armed = kCrashGuardArmed;
	if (g_crashGuardIndexState.compare_exchange_strong(armed, kCrashGuardLate, std::memory_order_acq_rel))
		CrashGuardRestoreIndexEntry();
	const bool report = g_crashGuardStatusRequested.exchange(false, std::memory_order_acq_rel);
	if (g_crashGuardCacheState.load(std::memory_order_acquire) == kCrashGuardPending) {
		const DWORD now = GetTickCount();
		if (now - g_crashGuardStartedAt > 60000u) g_crashGuardCacheState.store(kCrashGuardFailed, std::memory_order_release);
		else if ((!g_crashGuardCacheTryAt || now - g_crashGuardCacheTryAt >= 250u) && !EngDrawingLoading()) {
			g_crashGuardCacheTryAt = now;
			// Reject late injection during a map; budget reductions may evict resources.
			g_crashGuardCacheState.store(EngInGame() ? kCrashGuardLate : CrashGuardApplyCache(), std::memory_order_release);
		}
	}
	if (report) CrashGuardReport();
	CrashGuardClearDecalsPump();
}

static void SkCmd_CrashGuardStatus(int*) {
	// Console callback only publishes; validated interface reads run on the known Paint thread.
	g_crashGuardStatusRequested.store(true, std::memory_order_release);
}

// skeeto_memprobe: page-query and guarded-read fault counters since the previous
// report. Sites are Skeeto RVAs; map them with skeeto.pdb of the same build.
static std::atomic_bool g_memProbeRequested{false};
static uint32_t g_memProbeFrames = 0;
static void MemProbeReport() {
	const DWORD now = GetTickCount();
	const DWORD started = skmem::g_windowStart.load(std::memory_order_relaxed);
	const double secs = started ? (double)(now - started) / 1000.0 : 0.0;
	const uint32_t queries = skmem::g_queries.load(std::memory_order_relaxed);
	const uint32_t faults = skmem::g_faults.load(std::memory_order_relaxed);
	LARGE_INTEGER freq{};
	QueryPerformanceFrequency(&freq);
	const double tickUs = freq.QuadPart > 0 ? 1e6 / (double)freq.QuadPart : 0.0;
	char line[256];
	sprintf_s(line, "[memprobe] window %.1fs, %u paint frames, VirtualQuery %u (%.1f/frame), exec-cache hits %u, guarded faults %u, guard rearm %u, slot overflow %u",
		secs, g_memProbeFrames, queries, g_memProbeFrames ? (double)queries / g_memProbeFrames : 0.0,
		skmem::g_execCacheHits.exchange(0, std::memory_order_relaxed),
		faults, skmem::g_guardRearmed.load(std::memory_order_relaxed),
		skmem::g_slotOverflow.load(std::memory_order_relaxed));
	ConEcho(line);
	Log("%s", line);
	if (!started) ConEcho("[memprobe] first call opens the window; run it again after playing a while.");
	sprintf_s(line, "[back items] enabled=%d hook=%d failed=%d calls=%u filtered=%u wrong-thread=%u (process totals)",
		g_optClientHideBackItems ? 1 : 0, g_clientAddonHooked ? 1 : 0, g_clientAddonFailed ? 1 : 0,
		g_clientAddonCalls, g_clientAddonFiltered, g_clientAddonWrongThread.load(std::memory_order_relaxed));
	ConEcho(line);
	constexpr int kTop = 24;
    ViewModelFormatProcessStats(line, sizeof(line));
    ConEcho(line);
    ViewModelFormatMirrorStats(line, sizeof(line));
    ConEcho(line);
    ViewModelFormatScaleStats(line, sizeof(line));
    ConEcho(line);
	int top[kTop];
	uint64_t topCost[kTop];
	int topCount = 0;
	for (int i = 0; i < skmem::kProbeSlots; ++i) {
		const skmem::ProbeSlot& s = skmem::g_slots[i];
		if (!s.site.load(std::memory_order_relaxed)) continue;
		const uint32_t q = s.queries.load(std::memory_order_relaxed);
		const uint32_t f = s.faults.load(std::memory_order_relaxed);
		if (!q && !f) continue;
		const uint64_t cost = s.ticks.load(std::memory_order_relaxed) + (uint64_t)f * 1000000u;
		int at = topCount < kTop ? topCount++ : kTop;
		if (at == kTop) {
			if (cost <= topCost[kTop - 1]) continue;
			at = kTop - 1;
		}
		while (at > 0 && topCost[at - 1] < cost) {
			top[at] = top[at - 1];
			topCost[at] = topCost[at - 1];
			--at;
		}
		top[at] = i;
		topCost[at] = cost;
	}
	const uintptr_t base = (uintptr_t)g_self;
	for (int k = 0; k < topCount; ++k) {
		const skmem::ProbeSlot& s = skmem::g_slots[top[k]];
		const uintptr_t site = s.site.load(std::memory_order_relaxed);
		const uint32_t q = s.queries.load(std::memory_order_relaxed);
		const double totalUs = (double)s.ticks.load(std::memory_order_relaxed) * tickUs;
		sprintf_s(line, "[memprobe]  site %s%08X  queries %u  total %.0fus  avg %.2fus  faults %u",
			site >= base && site - base < 0x01000000u ? "skeeto+" : "abs ", (unsigned)(site >= base && site - base < 0x01000000u ? site - base : site),
			q, totalUs, q ? totalUs / q : 0.0, s.faults.load(std::memory_order_relaxed));
		ConEcho(line);
		Log("%s", line);
	}
	skmem::ResetCounters();
	g_memProbeFrames = 0;
}
static void MemProbeGamePump() {
	++g_memProbeFrames;
	if (g_memProbeRequested.exchange(false, std::memory_order_acq_rel)) MemProbeReport();
}
static void SkCmd_MemProbe(int*) {
	g_memProbeRequested.store(true, std::memory_order_release);
}


// Layout/text and AV are sampled only while this HUD is visible, at most 1 Hz.
// Paint uses cached extents; no VA-region scan, engine cache enumeration or I/O.
struct CacheOffloadHudLayout {
	bool valid = false, english = false, demo = false;
	DWORD at = 0;
	int sw = 0, sh = 0, requestedPx = 0, scale = 0;
	int px = 0, pad = 0, rowH = 0, titleH = 0, width = 0, height = 0, tagWidth = 0;
	unsigned long font = 0;
	const wchar_t* title = nullptr;
	const wchar_t* tag = nullptr;
	const wchar_t* labels[7]{};
	wchar_t values[7][112]{};
	int valueWidths[7]{};
	COLORREF accent = RGB(103, 212, 193);
};
static const wchar_t* CacheOffloadHudState(const skeeto_cache::Snapshot& s, bool demo) {
	if (demo) return UiText(UiId::CacheHudDemo, L"示例");
	if (!g_cacheOffloadLaunch) return UiText(UiId::CacheHudRestart, L"待重启");
	if (s.reclaiming) return UiText(UiId::CacheHudReclaiming, L"回收中");
	switch (s.status) {
	case skeeto_cache::Status::Ready: return UiText(UiId::CacheHudRunning, L"运行中");
	case skeeto_cache::Status::Starting: return UiText(UiId::CacheHudWaiting, L"等待接口");
	case skeeto_cache::Status::Unsupported: return UiText(UiId::CacheHudUnsupported, L"版本不符");
	case skeeto_cache::Status::Conflict: return UiText(UiId::CacheHudConflict, L"接口改动");
	case skeeto_cache::Status::HostFailed: return UiText(UiId::CacheHudHostFailed, L"宿主离线");
	default: return UiText(UiId::CacheHudUnavailable, L"未就绪");
	}
}
static void CacheOffloadHudRefresh(CacheOffloadHudLayout& c, int sw, int sh, bool demo, DWORD now) {
	c.valid = false; g_cacheHudDirty = false; c.at = now; c.sw = sw; c.sh = sh; c.demo = demo;
	c.english = g_uiEnglish.load(std::memory_order_relaxed);
	c.scale = HudClampScale(g_cacheHudScale);
	c.requestedPx = HudScalePx(g_cacheHudFont, c.scale);
	c.title = UiText(UiId::CacheOffloadTitle, L"缓存搬运");
	const auto s = skeeto_cache::ReadSnapshot();
	c.tag = CacheOffloadHudState(s, demo);
	c.accent = demo || s.status == skeeto_cache::Status::Ready ? RGB(103, 212, 193) : RGB(245, 183, 79);
	c.labels[0] = UiText(UiId::CacheHudCurrent, L"当前外置");
	c.labels[1] = UiText(UiId::CacheHudPeakMoved, L"峰值 / 累计");
	c.labels[2] = UiText(UiId::CacheHudKinds, L"模型 / 动画 / 声音");
	c.labels[3] = UiText(UiId::CacheHudSourceLocked, L"源缓存 / 锁定采样");
	c.labels[4] = UiText(UiId::CacheHudCounts, L"取回 / 失败 / 保留");
	c.labels[5] = UiText(UiId::CacheHudAvReclaimed, L"AV剩余 / VA释放累计");
	c.labels[6] = UiText(UiId::CacheHudTiming, L"维护均 / 峰 / 取回峰");
	const double mb = 1048576.0;
	swprintf_s(c.values[0], UiText(UiId::CacheHudCurrentValue, L"%.2f MB / %u项"),
		demo ? 24.25 : (s.meshBytes + s.animationBytes + s.audioBytes) / mb, demo ? 68u : s.coldItems);
	swprintf_s(c.values[1], L"%.2f / %.2f MB", demo ? 32.50 : s.peakColdBytes / mb, demo ? 45.25 : s.movedBytes / mb);
	swprintf_s(c.values[2], L"%.2f / %.2f / %.2f MB", demo ? 12.50 : s.meshBytes / mb,
		demo ? 8.25 : s.animationBytes / mb, demo ? 3.50 : s.audioBytes / mb);
	const uint64_t resident = uint64_t(s.residentBytes[0]) + s.residentBytes[1] + s.residentBytes[2];
	const uint64_t locked = uint64_t(s.lockedBytes[0]) + s.lockedBytes[1] + s.lockedBytes[2];
	if (demo || (s.boundMask && s.inventoryReady)) swprintf_s(c.values[3], L"%.1f / %.1f MB", demo ? 192.0 : resident / mb, demo ? 96.0 : locked / mb);
	else if(s.boundMask)swprintf_s(c.values[3], L"%.1f / -- MB",resident/mb);
	else wcscpy_s(c.values[3], L"-- / -- MB");
	swprintf_s(c.values[4], L"%u / %u / %u", demo ? 20u : s.restores, demo ? 0u : s.failures, demo ? 12u : s.unsafeItems);
	MEMORYSTATUSEX memory{}; memory.dwLength = sizeof(memory);
	const bool haveAv = !demo && GlobalMemoryStatusEx(&memory) != FALSE;
	if (demo || haveAv) swprintf_s(c.values[5], L"%.0f / %.2f MB", demo ? 960.0 : memory.ullAvailVirtual / mb, demo ? 24.0 : s.moveReleasedVaBytes / mb);
	else swprintf_s(c.values[5], L"-- / %.2f MB", s.moveReleasedVaBytes / mb);
	if (demo || s.timing) swprintf_s(c.values[6], L"%.3f / %.3f / %.3f ms", demo ? 0.015 : s.maintenanceAvgMs,
		demo ? 0.120 : s.maintenancePeakMs, demo ? 0.180 : s.restorePeakMs);
	else wcscpy_s(c.values[6], L"-- / -- / -- ms");
	// Measure with the actual Surface font. A bounded fallback keeps large font
	// settings on screen without recreating fonts on every Paint.
	c.px = c.requestedPx;
	for (int attempt = 0; attempt < 3; ++attempt) {
		c.font = HudAcquireLayoutFont(c.px, &g_cacheHudFontId, &g_cacheHudFontTall, 700);
		if (!c.font) return;
		c.pad = HudScalePx(8, c.scale);
		c.rowH = (g_cacheHudFontTall > c.px ? g_cacheHudFontTall : c.px) + HudScalePx(4, c.scale);
		c.titleH = c.rowH + HudScalePx(6, c.scale);
		int labelW = 0, valueW = SurfTextWFont(c.font, L"1024.00 / 8192.00 MB");
		for (int i = 0; i < 7; ++i) {
			const int lw = SurfTextWFont(c.font, c.labels[i]);
			c.valueWidths[i] = SurfTextWFont(c.font, c.values[i]);
			if (lw > labelW) labelW = lw;
			if (c.valueWidths[i] > valueW) valueW = c.valueWidths[i];
		}
		c.tagWidth = SurfTextWFont(c.font, c.tag);
		c.width = labelW + valueW + c.pad * 3;
		const int titleWidth = SurfTextWFont(c.font, c.title) + c.tagWidth + c.pad * 4;
		if (titleWidth > c.width) c.width = titleWidth;
		c.height = c.pad * 2 + c.titleH + c.rowH * 7;
		const int maxW = sw > 32 ? sw - 32 : sw, maxH = sh > 32 ? sh - 32 : sh;
		if (c.width <= maxW && c.height <= maxH) { c.valid = true; break; }
		if (c.px <= 10) break;
		const float ratioW = float(maxW) / c.width, ratioH = float(maxH) / c.height;
		int next = int(c.px * (ratioW < ratioH ? ratioW : ratioH) * 0.94f);
		if (next >= c.px) next = c.px - 1;
		c.px = next < 10 ? 10 : next;
	}
	g_cacheHudDirty = false;
}
static void CacheOffloadHudPaint() {
	if (!CacheOffloadHudWanted() || !g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw <= 0 || sh <= 0) return;
	const bool demo = HudMenuPage(kMenuPageCacheOffload) || HudLayoutPeer(g_optCacheOffloadHud, kMenuPageCacheOffload);
	const DWORD now = GetTickCount();
	static CacheOffloadHudLayout c;
	if (g_cacheHudDirty || !c.at || c.sw != sw || c.sh != sh || c.demo != demo
		|| c.english != g_uiEnglish.load(std::memory_order_relaxed)
		|| c.scale != HudClampScale(g_cacheHudScale) || c.requestedPx != HudScalePx(g_cacheHudFont, c.scale)
		|| now - c.at >= 1000u) CacheOffloadHudRefresh(c, sw, sh, demo, now);
	if (!c.valid) return;
	int x = 0, y = 0;
	HudFinalizePos(&g_cacheHudAbs, &g_cacheHudOffX, &g_cacheHudOffY, g_cacheHudAlign,
		sw, sh, c.width, c.height, &x, &y);
	HudPanelShadow(x, y, c.width, c.height);
	HudGlassBody(x, y, c.width, c.height);
	HudSideAccent(x, y, c.height, c.accent, HudScalePx(3, c.scale));
	SurfTextAt(c.font, x + c.pad, y + c.pad, RGB(184, 222, 232), c.title);
	SurfTextAt(c.font, x + c.width - c.pad - c.tagWidth, y + c.pad, c.accent, c.tag);
	for (int i = 0; i < 7; ++i) {
		const int ty = y + c.pad + c.titleH + c.rowH * i;
		SurfTextAt(c.font, x + c.pad, ty, RGB(180, 196, 201), c.labels[i]);
		SurfTextAt(c.font, x + c.width - c.pad - c.valueWidths[i], ty,
			i == 0 ? RGB(119, 228, 208) : RGB(229, 234, 236), c.values[i]);
	}
}
static void HudMatDropAt(int at) {
	if (at < 0 || at >= g_hudMatN) return;
	for (int i = at; i + 1 < g_hudMatN; ++i)
		g_hudMat[i] = g_hudMat[i + 1];
	--g_hudMatN;
	if (g_hudMatN >= 0)
		g_hudMat[g_hudMatN] = {};
	if (g_hudMatHealthCursor > g_hudMatN)
		g_hudMatHealthCursor = 0;
	HudMatRebuildHot();
}

static void HudMatInvalidateAt(int at, bool allowRetry = true) {
	if (at < 0 || at >= g_hudMatN || g_hudMat[at].id < 0) return;
	g_hudMat[at].id = -1;
	g_hudMat[at].tw = 0;
	g_hudMat[at].th = 0;
	g_hudMat[at].probeMisses = 0;
	g_hudMat[at].rebind = false;
	g_hudMat[at].retry = allowRetry
		&& g_hudMatCreateTotal < kHudMatCreateLifeMax
		&& g_hudMatInvalidations < kHudMatSoftInvalidationLifeMax;
	++g_hudMatInvalidations;
	HudMatRebuildHot();
}

void HudMatOnLevelInit() {
	// Renew soft-invalidation budget each map. Stale IDs after materialsystem rebuild
	// must re-DrawSetTextureFile; never keep a known-suspect handle for Paint.
	g_hudMatInvalidations = 0;
	int w = 0;
	for (int r = 0; r < g_hudMatN; ++r) {
		HudMatCache& e = g_hudMat[r];
		if (e.id < 0) {
			if (!e.retry) continue; // permanent miss — drop
		} else {
			e.rebind = true;
			e.tw = 0;
			e.th = 0;
			e.probeMisses = 0;
		}
		if (w != r) g_hudMat[w] = e;
		++w;
	}
	g_hudMatN = w;
	HudMatRebuildHot();
}



static void SurfHudMatHealthTick() {
	if (!g_surf || g_hudMatN <= 0) return;
	const DWORD now = GetTickCount();
	if (g_hudMatHealthAt && (LONG)(now - g_hudMatHealthAt) < 0)
		return;
	g_hudMatHealthAt = now + 250u;
	for (int checked = 0; checked < g_hudMatN; ++checked) {
		if (g_hudMatHealthCursor >= g_hudMatN)
			g_hudMatHealthCursor = 0;
		const int at = g_hudMatHealthCursor++;
		HudMatCache& c = g_hudMat[at];
		if (c.id < 0 || c.tw <= 0 || c.th <= 0 || c.probeMisses == 0xFFu) continue;
		int tw = 0, th = 0;
		if (SurfTryTextureSize(c.id, &tw, &th) && tw == c.tw && th == c.th) {
			c.probeMisses = 0;
			return;
		}
		if (++c.probeMisses < 2)
			return;
		if (g_hudMatCreateTotal >= kHudMatCreateLifeMax
			|| g_hudMatInvalidations >= kHudMatSoftInvalidationLifeMax) {
			// Fail closed: never keep a known-suspect id for Paint. Crashpad may kill
			// on first-chance AV before SurfDrawTexturedUv's __try can retire it.
			const int staleId = c.id;
			char staleName[72]{};
			strncpy(staleName, c.name, sizeof(staleName) - 1);
			c.id = -1;
			c.tw = 0;
			c.th = 0;
			c.probeMisses = 0xFFu;
			c.retry = false;
			c.rebind = false;
			HudMatRebuildHot();
			Log("hud texture retired id=%d mat=%s (soft-cap)", staleId, staleName);
			return;
		}
		const int staleId = c.id;
		char staleName[72]{};
		strncpy(staleName, c.name, sizeof(staleName) - 1);
		HudMatInvalidateAt(at);
		Log("hud texture soft-invalidated id=%d mat=%s", staleId, staleName);
		return;
	}
}

// Mod VTFs often pack "big icon + small icon" side-by-side. Drawing UV 0–1 = ghost duplicate.
// Return UV width (s1) to use from the left; 1.f = full texture.


// Vanilla HUD weapon panel uses vgui/hud/icon_* (weapon TextureData), not iconsheet equip tiles.
// L4D1 sheet names are traps: equip_rifle = hunting rifle, equip_machinegun = M16.
// Prefer icon_* FIRST so weapon/HUD mods that replace those materials show correctly;
// fall back to iconsheet UV, then text. Do not sheet-first (breaks mod icons).

// vanillaOnly unused for primary (see TeamHudDrawPrimaryIcon). Kept for secondary/items.


// Character HUD slots: 0 Nick / 1 Rochelle / 2 Coach / 3 Ellis / 4 Bill / 5 Zoey / 6 Francis / 7 Louis.
// Layout positions use player order (ent index), not character — faces still use m_survivorCharacter.
int g_teamHudSetCached = 0; // 0 unknown, 1 L4D1 vanilla, 2 L4D2
char g_teamHudSetMap[64]{};
bool g_teamHudSetLogged = false;
bool g_teamHudNameVoted = false;
ModelNameCacheEntry g_modelNameCache[32]{};
int g_modelNameCacheN = 0;





















const char* WeaponEntModelNameDirect(int wepIdx) {
	if (wepIdx <= 0 || wepIdx >= 2048 || g_offModelIndex < 0 || g_offModelIndex > 0x4000) return nullptr;
	void* wep = EntGet(wepIdx);
	if (!EntReadable(wep)) return nullptr;
	int* pm = (int*)((uint8_t*)wep + g_offModelIndex);
	if (!PtrCommitted(pm) || *pm <= 0) return nullptr;
	return TeamHudModelNameInner(*pm, true);
}

bool ModelPathIsHuntRifle(const char* model) {
	if (!model || !model[0]) return false;
	return TeamHudCnIHas(model, "huntingrifle")
		|| TeamHudCnIHas(model, "hunting_rifle")
		|| TeamHudCnIHas(model, "sniper_hunting")
		|| TeamHudCnIHas(model, "mini14")
		|| TeamHudCnIHas(model, "w_sniper_mini");
}

static bool LocalViewModelIsHuntRifle(void* me) {
	if (!me || !EntReadable(me) || g_offViewModel < 0 || g_offViewModel > 0x4000) return false;
	int* ph = (int*)((uint8_t*)me + g_offViewModel);
	if (!PtrCommitted(ph)) return false;
	const int idx = EntIndexFromHandle(*ph);
	if (idx <= 0 || idx >= 2048) return false;
	return ModelPathIsHuntRifle(WeaponEntModelNameDirect(idx));
}

bool WeaponEntIsHuntRifle(int wepIdx) {
	if (wepIdx <= 0 || wepIdx >= 2048) return false;
	if (TeamHudLocalIsSpectating()) return false;
	const char* cn = EntNetClassName(wepIdx);
	if (TeamHudIsHuntRifle(cn)) return true;
	if (ModelPathIsHuntRifle(WeaponEntModelNameDirect(wepIdx))) return true;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me) || g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000) return false;
	int* ph = (int*)((uint8_t*)me + g_offActiveWeapon);
	if (!PtrCommitted(ph)) return false;
	const int h = *ph;
	const int active = EntIndexFromHandle(h);
	if (active != wepIdx) return false;
	return LocalViewModelIsHuntRifle(me);
}






DWORD g_teamHudGatherPaintAt = 0;

TeamHudGearCache g_teamHudGearCache[33]{};














static void __fastcall Hooked_SurvivorGetGlowColor(void* ecx, void*,
	float* r, float* g, float* b, float* a) {
	if (g_origSurvivorGetGlowColor)
		g_origSurvivorGetGlowColor(ecx, r, g, b, a);
	if (!ecx || !r || !g || !b || !a || g_worldHudRealism || !SkeetoFeaturesOn()) return;
	for (int i = 0; i < kTeamHudMax; ++i) {
		if (g_survivorGlowHookEnt[i] != ecx) continue;
		const int color = g_survivorGlowHookColor[i];
		if (color >= 0) {
			*r = (float)(color & 0xFF) / 255.f;
			*g = (float)((color >> 8) & 0xFF) / 255.f;
			*b = (float)((color >> 16) & 0xFF) / 255.f;
		}
		// The stock function keeps each survivor glow registered and expresses its
		// LOS/distance/state fade through alpha. Reusing this existing callback is
		// constant work and avoids entity writes or rebuilding CGlowProperty.
		if (g_optSurvivorGlowAlways)
			*a = 1.f;
		return;
	}
}

static bool SurvivorGlowUnhook() {
	memset(g_survivorGlowHookEnt, 0, sizeof(g_survivorGlowHookEnt));
	memset(g_survivorGlowHookColor, 0, sizeof(g_survivorGlowHookColor));
	bool restored = false;
	if (g_survivorGlowVtable && g_origSurvivorGetGlowColor) {
		void** slot = &g_survivorGlowVtable[kSurvivorGetGlowColorVmt];
		if (PtrCommitted(slot) && *slot == (void*)&Hooked_SurvivorGetGlowColor)
			restored = VtProtectWrite(slot, (void*)g_origSurvivorGetGlowColor, nullptr);
	}
	// If another module chained after us, keep the trampoline alive; our empty
	// cache makes the callback a transparent pass-through until that chain leaves.
	if (restored || !g_survivorGlowVtable || !PtrCommitted(g_survivorGlowVtable)) {
		g_survivorGlowVtable = nullptr;
		g_origSurvivorGetGlowColor = nullptr;
		return true;
	}
	return false;
}

static bool SurvivorGlowEnsureHook(void* e) {
	if (!e || !EntReadable(e)) return false;
	void** vt = *(void***)e;
	if (!vt || !PtrCommitted(&vt[kSurvivorGetGlowColorVmt])) return false;
	if (g_survivorGlowVtable == vt && g_origSurvivorGetGlowColor) return true;
	if (!SurvivorGlowUnhook()) return false;
	void* original = vt[kSurvivorGetGlowColorVmt];
	if (!original || !IsExec(original)) return false;
	void* prev = nullptr;
	if (!VtProtectWrite(&vt[kSurvivorGetGlowColorVmt], (void*)&Hooked_SurvivorGetGlowColor, &prev))
		return false;
	if (!prev || !IsExec(prev) || prev == (void*)&Hooked_SurvivorGetGlowColor) {
		VtProtectWrite(&vt[kSurvivorGetGlowColorVmt], original, nullptr);
		return false;
	}
	g_survivorGlowVtable = vt;
	g_origSurvivorGetGlowColor = (SurvivorGetGlowColorFn)prev;
	Log("survivor glow color hook installed vt=%p orig=%p slot=%d", vt, prev, kSurvivorGetGlowColorVmt);
	return true;
}

void SurvivorGlowConfigChanged() {
	g_survivorGlowNextAt = 0;
	if (!SurvivorGlowWanted()) SurvivorGlowUnhook();
	// Renderer Cvars are owned only while Skeeto is actively providing survivor
	// glow behavior. Dropping the last custom color/always-on option restores the
	// exact values captured before Skeeto touched them.
	ClientUxApplyForceCvars(true);
}

static void SurvivorGlowTick(bool force) {
	static bool hookFailLogged = false;
	// Other custom HUDs can enter the shared Paint block while survivor glow is
	// untouched. With no requested colors and no installed hook, there is no
	// state to clear or restore.
	const bool wanted = SurvivorGlowWanted();
	if (!wanted && !g_survivorGlowVtable && !g_origSurvivorGetGlowColor)
		return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame() || EngDrawingLoading() || g_worldHudRealism
		|| !wanted) {
		SurvivorGlowUnhook();
		return;
	}
	const DWORD now = GetTickCount();
	if (!force && g_survivorGlowNextAt && (LONG)(now - g_survivorGlowNextAt) < 0) return;
	g_survivorGlowNextAt = now + 250;
	void* first = nullptr;
	for (int i = 0; i < kTeamHudMax; ++i) {
		const TeamHudSlot& s = g_teamHudSlots[i];
		if (!s.present || s.isLocal || s.dead || s.ent <= 0 || s.ent > 32
			|| s.character < 0 || s.character >= kTeamHudCharMax) continue;
		if (g_survivorGlowColor[s.character] < 0 && !g_optSurvivorGlowAlways) continue;
		void* e = EntGet(s.ent);
		if (!e || !EntReadable(e)) continue;
		first = e;
		break;
	}
	if (!first) {
		SurvivorGlowUnhook();
		hookFailLogged = false;
		return;
	}
	if (!SurvivorGlowEnsureHook(first)) {
		memset(g_survivorGlowHookEnt, 0, sizeof(g_survivorGlowHookEnt));
		if (!hookFailLogged) {
			hookFailLogged = true;
			Log("WARN: survivor glow color hook install failed");
		}
		return;
	}
	hookFailLogged = false;
	memset(g_survivorGlowHookEnt, 0, sizeof(g_survivorGlowHookEnt));
	memset(g_survivorGlowHookColor, 0, sizeof(g_survivorGlowHookColor));
	int out = 0;
	for (int i = 0; i < kTeamHudMax && out < kTeamHudMax; ++i) {
		const TeamHudSlot& s = g_teamHudSlots[i];
		if (!s.present || s.isLocal || s.dead || s.ent <= 0 || s.ent > 32
			|| s.character < 0 || s.character >= kTeamHudCharMax) continue;
		const int color = g_survivorGlowColor[s.character];
		if (color < 0 && !g_optSurvivorGlowAlways) continue;
		void* e = EntGet(s.ent);
		if (!e || !EntReadable(e)) continue;
		g_survivorGlowHookEnt[out] = e;
		g_survivorGlowHookColor[out] = color;
		++out;
	}
}





















// Cheap local-only control edge tracker. Five handle reads at most every 50 ms,
// only while the rescue notice option is enabled; no player/entity scan.














// Close-range kill emblems need to read clearly even at 1080p. The optional
// global resolution scale still applies on top for 1440p/4K users.




















void StatusHudNameId(wchar_t* out, int outN, const wchar_t* name, int uid, bool showUid) {
	if (!out || outN <= 0) return;
	const wchar_t* n = (name && name[0]) ? name : L"?";
	if (showUid && uid > 0) swprintf_s(out, outN, L"%s（%d）", n, uid);
	else swprintf_s(out, outN, L"%s", n);
}




static void FinaleHudEnsureFonts() {
	ClampFinaleHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int subFlags = kFontFlagAntiAlias | kFontFlagDropShadow;
	int sm = g_finaleHudFont * 11 / 20;
	if (sm < 12) sm = 12;
	const int mainWant = HudFontPx(g_finaleHudFont), smWant = HudFontPx(sm);
	if (!g_finaleHudFontId || g_finaleHudFontTall != mainWant) {
		unsigned long f = SurfMakeYahei(mainWant, 800, flags);
		if (f) { g_finaleHudFontId = f; g_finaleHudFontTall = mainWant; }
	}
	if (!g_finaleHudFontSmId || g_finaleHudFontSmTall != smWant) {
		unsigned long f = SurfMakeYahei(smWant, 650, subFlags);
		if (f) { g_finaleHudFontSmId = f; g_finaleHudFontSmTall = smWant; }
	}
}



static float AdrenDurationCvar() {
	void* var = CvarFind("adrenaline_duration");
	if (!var) return 15.f;
	void* parent = CvarParent(var);
	if (!parent || !PtrCommitted(parent)) return 15.f;
	uint8_t* p = (uint8_t*)parent;
	if (!PtrCommitted(p + 0x2C)) return 15.f;
	const float f = *(float*)(p + 0x2C);
	if (f >= 1.f && f <= 120.f) return f;
	return 15.f;
}

void AdrenHudInvalidateFont() {
	g_adrenHudFontId = 0;
	g_adrenHudFontTall = 0;
	g_adrenHudFontSmId = 0;
	g_adrenHudFontSmTall = 0;
}

static void AdrenHudEnsureFonts() {
	ClampAdrenHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	int sm = g_adrenHudFont * 11 / 20;
	if (sm < 14) sm = 14;
	const int mainWant = HudFontPx(g_adrenHudFont), smWant = HudFontPx(sm);
	if (!g_adrenHudFontId || g_adrenHudFontTall != mainWant) {
		unsigned long f = SurfMakeYahei(mainWant, 800, flags);
		if (f) { g_adrenHudFontId = f; g_adrenHudFontTall = mainWant; }
	}
	if (!g_adrenHudFontSmId || g_adrenHudFontSmTall != smWant) {
		unsigned long f = SurfMakeYahei(smWant, 650, flags);
		if (f) { g_adrenHudFontSmId = f; g_adrenHudFontSmTall = smWant; }
	}
}

// Local estimate — stock L4D2 does not replicate an adrenaline CountdownTimer.
static bool g_adrenWas = false;
static bool g_adrenRefresh = false; // set on local adrenaline_used (re-inject while active)
static float g_adrenEndLocal = 0.f;
static float g_adrenDurLocal = 15.f;

// Event thread / HandleEvent only. Paint consumes via AdrenHudSample.
static void AdrenHudOnLocalUsed() {
	g_adrenRefresh = true;
}

// Local player only — no entity-table scan.
// Stock L4D2 only replicates m_bAdrenalineActive (no CountdownTimer recvprop).
// Duration is always local: adrenaline_duration cvar + adrenaline_used refresh.
static bool AdrenHudSample(float* remainOut, float* durOut) {
	if (!remainOut || !durOut) return false;
	*remainOut = 0.f;
	*durOut = AdrenDurationCvar();
	if (!g_entlist || g_offAdrenalineActive < 0 || g_offAdrenalineActive > 0x4000)
		return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	const uint8_t* base = (const uint8_t*)me;
	if (!PtrCommitted((void*)(base + g_offAdrenalineActive))) return false;
	const bool active = (*(const unsigned char*)(base + g_offAdrenalineActive) != 0);
	const float now = EngClientCurTime();

	if (active) {
		float rem = 0.f;
		float dur = AdrenDurationCvar();
		if (!g_adrenWas || g_adrenRefresh) {
			// Fresh inject, or re-inject while still active (bool stays true).
			g_adrenDurLocal = dur;
			g_adrenEndLocal = now + dur;
			g_adrenRefresh = false;
			rem = dur;
		} else {
			rem = g_adrenEndLocal - now;
			dur = g_adrenDurLocal;
		}
		g_adrenWas = true;
		if (rem < 0.f) rem = 0.f;
		if (dur < 0.5f) dur = AdrenDurationCvar();
		*remainOut = rem;
		*durOut = dur;
		return rem > 0.02f;
	}
	g_adrenWas = false;
	g_adrenRefresh = false;
	g_adrenEndLocal = 0.f;
	return false;
}

static void AdrenHudPaint() {
	const bool preview = HudMenuPage(27);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optAdrenHud, 27)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	AdrenHudEnsureFonts();
	if (!g_adrenHudFontId) return;

	float remain = 0.f, dur = 15.f;
	bool on = AdrenHudSample(&remain, &dur);
	if ((preview || HudLayoutPeer(g_optAdrenHud, 27)) && !on) {
		on = true;
		remain = 9.4f;
		dur = 15.f;
	}
	if (!on) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_adrenHudScale;

	float frac = (dur > 0.01f) ? (remain / dur) : 0.f;
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	const bool urgent = remain < 4.f;
	const DWORD tick = GetTickCount();
	const float pulse = 0.55f + 0.45f * (0.5f + 0.5f * sinf((float)tick * 0.011f));

	const int padX = HudScalePx(10, sc);
	const int padY = HudScalePx(8, sc);
	const int ampW = 18;
	const int ampH = 52;
	const int layoutMainPx = HudScalePx(g_adrenHudLayoutFont, sc);
	const int layoutSmPx = HudScalePx(HudSmLayoutBase(g_adrenHudLayoutFont), sc);
	unsigned long layoutMainFont = HudAcquireLayoutFont(layoutMainPx, &g_adrenLayoutFontId, &g_adrenLayoutFontPx, 800);
	unsigned long layoutSmFont = HudAcquireLayoutFont(layoutSmPx, &g_adrenLayoutFontSmId, &g_adrenLayoutFontSmPx, 650);
	const int h1 = layoutMainPx + 2;
	const int h2 = layoutSmPx + 2;
	const int ecgH = 14;
	const int gap = 12;
	wchar_t timeBuf[24]{};
	if (remain >= 10.f)
		swprintf_s(timeBuf, 24, L"%.0f", remain);
	else
		swprintf_s(timeBuf, 24, L"%.1f", remain);
	const int timeW = layoutMainFont ? SurfTextWFont(layoutMainFont, timeBuf) : 0;
	const int labW = layoutSmFont ? SurfTextWFont(layoutSmFont, UiText(UiId::Text_d8df1ca7, L"肾上腺素")) : 64;
	const int rightW = (timeW > labW ? timeW : labW) + 8;
	const int panelW = padX * 2 + ampW + gap + rightW;
	const int panelH = padY * 2 + (ampH > (h2 + 4 + h1 + 4 + ecgH) ? ampH : (h2 + 4 + h1 + 4 + ecgH));

	int x = 0, y = 0;
	HudFinalizePos(&g_adrenHudAbs, &g_adrenHudOffX, &g_adrenHudOffY, g_adrenHudAlign, sw, sh, panelW, panelH, &x, &y);

	const int ar = urgent ? 255 : 255;
	const int ag = urgent ? (int)(72 + 40 * pulse) : 196;
	const int ab = urgent ? (int)(140 + 40 * pulse) : 64;
	const int aGlow = (int)(70 + 50 * pulse);

	// Soft dark plate — not HudGlassPanel / left-stripe family.
	SurfColor(6, 10, 16, 150);
	SurfFill(x, y, x + panelW, y + panelH);
	SurfColor(ar, ag, ab, aGlow);
	SurfOutline(x, y, x + panelW, y + panelH);
	SurfColor(ar, ag, ab, 28);
	SurfFill(x + 1, y + 1, x + panelW - 1, y + 3);

	// Ampoule body (vertical serum).
	const int ax0 = x + padX;
	const int ay0 = y + (panelH - ampH) / 2;
	const int ax1 = ax0 + ampW;
	const int ay1 = ay0 + ampH;
	SurfColor(255, 255, 255, 28);
	SurfFill(ax0 + 2, ay0, ax1 - 2, ay0 + 4); // cap
	SurfColor(ar, ag, ab, 200);
	SurfOutline(ax0, ay0 + 4, ax1, ay1);
	SurfColor(12, 18, 26, 210);
	SurfFill(ax0 + 2, ay0 + 6, ax1 - 2, ay1 - 2);
	const int liquidH = (int)((ampH - 12) * frac + 0.5f);
	if (liquidH > 0) {
		const int ly1 = ay1 - 2;
		const int ly0 = ly1 - liquidH;
		SurfColor(urgent ? 255 : 64, urgent ? 90 : 220, urgent ? 160 : 255, 210);
		SurfFill(ax0 + 3, ly0, ax1 - 3, ly1);
		SurfColor(255, 255, 255, 70);
		SurfFill(ax0 + 4, ly0, ax0 + 7, ly1); // highlight
	}
	// Needle tip
	SurfColor(ar, ag, ab, 220);
	SurfLine(ax0 + ampW / 2, ay1, ax0 + ampW / 2, ay1 + 4);

	const int tx = ax1 + gap;
	int ty = y + padY;
	if (g_adrenHudFontSmId)
		SurfTextAt(g_adrenHudFontSmId, tx, ty, RGB(ar, ag, ab), UiText(UiId::Text_d8df1ca7, L"肾上腺素"));
	ty += h2 + 2;
	SurfTextAt(g_adrenHudFontId, tx, ty, RGB(255, 244, 220), timeBuf);
	if (g_adrenHudFontSmId) {
		const int secW = SurfTextWFont(g_adrenHudFontSmId, UiText(UiId::Text_73d18cc8, L"秒"));
		SurfTextAt(g_adrenHudFontSmId, tx + timeW + 4, ty + (h1 - h2) / 2, RGB(200, 210, 220), UiText(UiId::Text_73d18cc8, L"秒"));
		(void)secW;
	}
	ty += h1 + 2;

	// ECG trace — short polyline under the clock.
	const int ecgW = rightW;
	const int ey = ty + ecgH / 2;
	const int ex0 = tx;
	const int phase = (int)(tick / 28) % (ecgW > 8 ? ecgW : 8);
	SurfColor(ar, ag, ab, 90);
	SurfFill(ex0, ey, ex0 + ecgW, ey + 1);
	SurfColor(ar, ag, ab, 230);
	int px = ex0;
	int py = ey;
	for (int i = 0; i < ecgW; i += 3) {
		const int t = (i + phase) % 36;
		int ny = ey;
		if (t == 10) ny = ey - 7;
		else if (t == 13) ny = ey + 5;
		else if (t == 16) ny = ey - 2;
		else if (t == 18) ny = ey;
		const int nx = ex0 + i;
		SurfLine(px, py, nx, ny);
		px = nx;
		py = ny;
	}

	if (preview) {
		SurfColor(ar, ag, ab, 160);
		SurfOutline(x - 1, y - 1, x + panelW + 1, y + panelH + 1);
	}
}

// Cheap arc (≤32 segments). Local HUD only — no entity scans.

// Shove fatigue ConVars split into coop vs versus families. Known modes win over
// any sticky helper flag; realism uses the vs pair (community-verified).
static bool ShoveUseVsPenaltyCvars() {
	const char* mode = ReadMpGamemode();
	if (mode && mode[0]) {
		if (!_stricmp(mode, "coop") || !_stricmp(mode, "survival")
			|| !_stricmp(mode, "holdout"))
			return false;
		if (!_stricmp(mode, "versus") || !_stricmp(mode, "scavenge")
			|| !_stricmp(mode, "realism"))
			return true;
	}
	// Mutations / unknown mode: engine flag when readable.
	return ConVarReadIntBounded(CvarFind("playercontrolledzombies"), 0, 1) == 1;
}

static int ShoveMaxPenaltyCvar() {
	static int s_cached = 8;
	static DWORD s_at = 0;
	static bool s_vs = false;
	const DWORD now = GetTickCount();
	const bool vs = ShoveUseVsPenaltyCvars();
	if (s_at && (now - s_at) < 500u && s_vs == vs) return s_cached;
	const char* primary = vs ? "z_gun_swing_vs_max_penalty" : "z_gun_swing_coop_max_penalty";
	const int def = vs ? 6 : 8;
	// Diamond row stays bounded; servers may raise the ConVar far above paint budget.
	// Do not fall across coop/vs families — a failed coop read must not become vs 6.
	const int n = CvarGetIntRange(primary, 2, 16, def);
	s_cached = n;
	s_vs = vs;
	s_at = now;
	return s_cached;
}

static float ShoveIntervalCvar() {
	void* var = CvarFind("z_gun_swing_interval");
	int n = 0;
	float f = 0.7f;
	if (var && CvarReadPair(var, &n, &f) && f == f && f > 0.15f && f < 4.f)
		return f;
	return 0.7f;
}

void ShoveHudInvalidateFont() {
	g_shoveHudFontId = 0;
	g_shoveHudFontTall = 0;
}
static void ShoveHudEnsureFonts() {
	ClampShoveHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_shoveHudFont);
	if (!g_shoveHudFontId || g_shoveHudFontTall != want) {
		unsigned long f = SurfMakeYahei(want, 700, flags);
		if (f) { g_shoveHudFontId = f; g_shoveHudFontTall = want; }
	}
}

// Local player only.
// m_iShovePenalty often stays sticky on the client until the next shove, even
// though the game already lets you shove again after idle / fatigue CD ends.
// Mirror that with a light local decay while next-shove CD is clear; once we
// decay, ignore sticky high raw until the next shove pulse.
static bool ShoveHudSample(int* penOut, int* maxOut, float* cdOut) {
	if (!penOut || !maxOut || !cdOut) return false;
	*penOut = 0;
	*maxOut = ShoveMaxPenaltyCvar();
	*cdOut = 0.f;
	if (!g_entlist || g_offShovePenalty < 0 || g_offShovePenalty > 0x4000) return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	const uint8_t* base = (const uint8_t*)me;
	if (!PtrCommitted((void*)(base + g_offShovePenalty))) return false;

	int raw = *(const int*)(base + g_offShovePenalty);
	if (raw < 0 || raw > 16)
		raw = (int)(*(const unsigned char*)(base + g_offShovePenalty));
	if (raw < 0) raw = 0;
	if (raw > *maxOut) raw = *maxOut;

	float nextTs = 0.f;
	const float now = EngClientCurTime();
	if (g_offNextShoveTime >= 0 && g_offNextShoveTime <= 0x4000
		&& PtrCommitted((void*)(base + g_offNextShoveTime))) {
		nextTs = *(const float*)(base + g_offNextShoveTime);
		if (nextTs > now && nextTs - now < 8.f)
			*cdOut = nextTs - now;
	}

	static int s_disp = 0;
	static float s_lastNext = 0.f;
	static float s_idle = 0.f;
	static float s_lastNow = 0.f;
	static int s_lastLocal = 0;
	static bool s_ignoreSticky = false;
	if (local != s_lastLocal) {
		s_lastLocal = local;
		s_disp = raw;
		s_lastNext = nextTs;
		s_idle = 0.f;
		s_lastNow = now;
		s_ignoreSticky = false;
	}

	const bool shovePulse = (nextTs > s_lastNext + 0.05f);
	s_lastNext = nextTs;
	if (shovePulse) {
		s_disp = raw;
		s_ignoreSticky = false;
		s_idle = 0.f;
	} else if (!s_ignoreSticky) {
		if (raw != s_disp) s_disp = raw;
	} else if (raw < s_disp) {
		s_disp = raw;
		if (raw <= 0) s_ignoreSticky = false;
	}

	const float dt = (s_lastNow > 0.f && now >= s_lastNow) ? (now - s_lastNow) : 0.f;
	s_lastNow = now;
	if (dt > 0.f && dt < 0.5f) {
		if (*cdOut > 0.02f) {
			s_idle = 0.f;
		} else if (s_disp > 0) {
			if (s_disp >= *maxOut) {
				// Fatigue lockout finished — clear HUD without waiting for another shove.
				s_disp = 0;
				s_ignoreSticky = true;
				s_idle = 0.f;
			} else {
				s_idle += dt;
				const float step = ShoveIntervalCvar();
				while (s_idle >= step && s_disp > 0) {
					s_idle -= step;
					--s_disp;
					s_ignoreSticky = true;
				}
			}
		}
	}

	*penOut = s_disp;
	return s_disp > 0 || *cdOut > 0.02f;
}

static void ShoveHudPaint() {
	const bool preview = HudMenuPage(28);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optShoveHud, 28)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	ShoveHudEnsureFonts();
	if (!g_shoveHudFontId) return;

	int pen = 0, maxP = 6;
	float cd = 0.f;
	bool on = ShoveHudSample(&pen, &maxP, &cd);
	if ((preview || HudLayoutPeer(g_optShoveHud, 28)) && !on) {
		on = true;
		pen = 3;
		maxP = 6;
		cd = 0.55f;
	}
	if (!on) return;
	if (maxP < 2) maxP = 6;
	if (pen > maxP) pen = maxP;
	const int left = maxP - pen; // shoves until full fatigue

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_shoveHudScale;

	const int slot = HudScalePx(14, sc);
	const int gap = HudScalePx(4, sc);
	const int rowW = maxP * slot + (maxP - 1) * gap;
	const int h1 = HudScalePx(g_shoveHudLayoutFont, sc) + 2;
	const int padX = HudScalePx(10, sc), padY = HudScalePx(8, sc);
	const int panelW = padX * 2 + (rowW > 120 ? rowW : 120);
	const int panelH = padY * 2 + h1 + 6 + slot + 10 + 6;
	int x = 0, y = 0;
	HudFinalizePos(&g_shoveHudAbs, &g_shoveHudOffX, &g_shoveHudOffY, g_shoveHudAlign, sw, sh, panelW, panelH, &x, &y);

	const bool fat = (pen >= maxP);
	const int cr = fat ? 255 : 120;
	const int cg = fat ? 90 : 190;
	const int cb = fat ? 70 : 220;

	// Punch-dial plate — diagonal cut corners, not glass stripe.
	SurfColor(8, 12, 20, 155);
	SurfFill(x + 4, y, x + panelW - 4, y + panelH);
	SurfColor(cr, cg, cb, 200);
	SurfLine(x + 4, y, x + panelW - 4, y);
	SurfLine(x + panelW - 4, y, x + panelW, y + 4);
	SurfLine(x + panelW, y + 4, x + panelW, y + panelH - 4);
	SurfLine(x + panelW, y + panelH - 4, x + panelW - 4, y + panelH);
	SurfLine(x + panelW - 4, y + panelH, x + 4, y + panelH);
	SurfLine(x + 4, y + panelH, x, y + panelH - 4);
	SurfLine(x, y + panelH - 4, x, y + 4);
	SurfLine(x, y + 4, x + 4, y);

	wchar_t title[40]{};
	if (fat)
		wcsncpy(title, UiText(UiId::Text_90346e5e, L"推击疲劳"), 39);
	else
		swprintf_s(title, 40, UiText(UiId::Text_b0719d80, L"还可推 %d"), left);
	SurfTextAt(g_shoveHudFontId, x + padX, y + padY, RGB(cr, cg, cb), title);

	const int sx0 = x + (panelW - rowW) / 2;
	const int sy0 = y + padY + h1 + 6;
	for (int i = 0; i < maxP; ++i) {
		const int sx = sx0 + i * (slot + gap);
		const bool filled = (i < pen);
		// Diamond tick
		const int mx = sx + slot / 2;
		const int my = sy0 + slot / 2;
		const int d = slot / 2 - 1;
		if (filled) {
			SurfColor(cr, cg, cb, 220);
			SurfFill(mx - 1, my - d, mx + 2, my + d);
			SurfFill(mx - d, my - 1, mx + d, my + 2);
		} else {
			SurfColor(80, 100, 130, 120);
			SurfLine(mx, my - d, mx + d, my);
			SurfLine(mx + d, my, mx, my + d);
			SurfLine(mx, my + d, mx - d, my);
			SurfLine(mx - d, my, mx, my - d);
		}
	}

	// Cooldown wick under diamonds
	const int barY = sy0 + slot + 4;
	const int barW = rowW;
	SurfColor(255, 255, 255, 24);
	SurfFill(sx0, barY, sx0 + barW, barY + 4);
	if (cd > 0.02f) {
		float frac = cd / 1.2f;
		if (frac > 1.f) frac = 1.f;
		const int fw = (int)(barW * frac + 0.5f);
		SurfColor(200, 220, 255, 210);
		if (fw > 0)
			SurfFill(sx0, barY, sx0 + fw, barY + 4);
	}

	if (preview) {
		SurfColor(cr, cg, cb, 150);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}

static void* LocalActiveWeaponEnt() {
	if (g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000) return nullptr;
	const int local = EngLocal();
	if (local <= 0) return nullptr;
	void* me = EntGet(local);
	if (!EntReadable(me)) return nullptr;
	const int h = *(int*)((uint8_t*)me + g_offActiveWeapon);
	if (h == -1 || h == 0) return nullptr;
	const int idx = EntIndexFromHandle(h);
	if (idx <= 0) return nullptr;
	void* wep = EntGet(idx);
	return EntReadable(wep) ? wep : nullptr;
}

bool ReloadProgressSample(bool* reloadOut, float* reloadFracOut, float* fireRemainOut) {
	if (!reloadOut || !reloadFracOut) return false;
	*reloadOut = false;
	*reloadFracOut = 0.f;
	if (fireRemainOut) *fireRemainOut = 0.f;
	if (g_offNextPrimaryAttack < 0 || g_offNextPrimaryAttack > 0x4000) return false;
	void* wep = LocalActiveWeaponEnt();
	if (!wep) return false;
	uint8_t* b = (uint8_t*)wep;
	if (!PtrCommitted(b + g_offNextPrimaryAttack)) return false;
	const float next = *(float*)(b + g_offNextPrimaryAttack);
	const float now = EngClientCurTime();
	float rem = next - now;
	if (rem < 0.f) rem = 0.f;
	if (rem > 5.f) rem = 5.f;
	if (fireRemainOut) *fireRemainOut = rem;

	bool reloading = false;
	if (g_offInReload >= 0 && g_offInReload <= 0x4000 && PtrCommitted(b + g_offInReload))
		reloading = (*(unsigned char*)(b + g_offInReload) != 0);
	*reloadOut = reloading;

	static bool s_wasReload = false;
	static float s_reloadPeak = 0.f;
	if (reloading) {
		if (!s_wasReload || rem > s_reloadPeak)
			s_reloadPeak = rem > 0.05f ? rem : 0.05f;
		s_wasReload = true;
		*reloadFracOut = 1.f - (rem / s_reloadPeak);
		if (*reloadFracOut < 0.f) *reloadFracOut = 0.f;
		if (*reloadFracOut > 1.f) *reloadFracOut = 1.f;
	} else {
		s_wasReload = false;
		s_reloadPeak = 0.f;
	}
	// Skip tiny auto-fire gaps so spray doesn't keep the ring lit every frame.
	return reloading || rem > 0.18f;
}

static bool FireGateHudSample(bool* reloadOut, float* fireRemainOut, float* reloadFracOut) {
	return ReloadProgressSample(reloadOut, reloadFracOut, fireRemainOut);
}

static float FireGateHudArcBiasRad() {
	// Bottom arc: 0.15π..0.85π (bulge down). Rotate for top/left/right.
	const float pi = 3.14159265f;
	switch (g_fireGateHudSide) {
	case 1: return pi;           // top — bulge up
	case 2: return pi * 0.5f;    // left
	case 3: return -pi * 0.5f;   // right
	default: return 0.f;         // bottom (default)
	}
}



static void FireGateHudPaint() {
	if(!g_fireGateHudReload && !g_fireGateHudFire)return;
	const bool preview = HudMenuPage(29);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optFireGateHud, 29)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;

	bool reloading = false;
	float fireRem = 0.f, reloadFrac = 0.f;
	bool on = FireGateHudSample(&reloading, &fireRem, &reloadFrac);
	reloading = reloading && g_fireGateHudReload; if(!g_fireGateHudFire)fireRem=0.f;
	on=on && (reloading || fireRem>.04f);
	if ((preview || HudLayoutPeer(g_optFireGateHud, 29)) && !on) {
		on = true;
		reloading = g_fireGateHudReload;
		reloadFrac = 0.62f;
		fireRem = g_fireGateHudFire ? 0.35f : 0.f;
	}
	if (!on) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	ClampFireGateHud();

	// Centered radial — nudge offsets from screen center (not glass panel).
	if (!g_fireGateHudAbs) {
		g_fireGateHudOffX = 0;
		g_fireGateHudOffY = 0;
		g_fireGateHudAbs = true;
		g_settingsDirty = true;
		g_settingsSaveAt = GetTickCount() + 800;
	}
	const int cx = sw / 2 + g_fireGateHudOffX;
	const int cy = sh / 2 + g_fireGateHudOffY;
	const int R = g_fireGateHudSize;
	const float pi = 3.14159265f;
	const float bias = FireGateHudArcBiasRad();
	const float aStart = pi * 0.15f + bias;
	const float aEnd = pi * 0.85f + bias;

	// Track (idle rail)
	if(g_fireGateHudReload)SurfDrawArc(cx, cy, R, aStart, aEnd, 24, 40, 50, 70, 90);
	if(g_fireGateHudFire)SurfDrawArc(cx, cy, R - 6, aStart, aEnd, 20, 30, 40, 55, 70);

	// This is the only in-game reload arc; the separate reload-ring overlay has its own switch.
	if (reloading) {
		const float aFill = aStart + (aEnd - aStart) * reloadFrac;
		SurfDrawArc(cx, cy, R, aStart, aFill, 28, 180, 90, 255, 230);
		SurfDrawArc(cx, cy, R - 1, aStart, aFill, 28, 220, 160, 255, 120);
		// Tick marks at ends
		const int tx0 = cx + (int)(cosf(aStart) * (R + 4));
		const int ty0 = cy + (int)(sinf(aStart) * (R + 4));
		const int tx1 = cx + (int)(cosf(aFill) * (R + 4));
		const int ty1 = cy + (int)(sinf(aFill) * (R + 4));
		SurfColor(200, 140, 255, 255);
		SurfFill(tx0 - 1, ty0 - 1, tx0 + 2, ty0 + 2);
		SurfFill(tx1 - 1, ty1 - 1, tx1 + 2, ty1 + 2);
	}

	if (fireRem > 0.04f) {
		float f = fireRem / 0.85f;
		if (f > 1.f) f = 1.f;
		const float aFill = aStart + (aEnd - aStart) * (1.f - f);
		SurfDrawArc(cx, cy, R - 7, aFill, aEnd, 22, 80, 230, 180, 220);
	}

	if (preview) {
		SurfColor(180, 120, 255, 140);
		SurfOutline(cx - R - 8, cy - 8, cx + R + 8, cy + R + 8);
	}
}

// =============================================================================
// Hazard tags HUD — ground molotov / bile jar (throw-timed).
// Throw path hooks ClientUx only when ground timers enabled.
// =============================================================================
bool HazHudThrowNotifyWanted() {
	return g_optHazMolotov || g_optHazBileJar;
}

static float HazMolotovLifetimeCvar() {
	void* var = CvarFind("inferno_flame_lifetime");
	int n = 0;
	float f = 15.f;
	if (var && CvarReadPair(var, &n, &f) && f == f && f >= 3.f && f <= 60.f)
		return f;
	return 15.f;
}

static float HazBileJarLifetimeCvar() {
	// Ground lure ≈ 20s; no dedicated replicated cvar — use infected-bot duration as hint.
	int n = CvarGetIntRange("vomitjar_duration_infected_bot", 5, 60, 20);
	if (n < 5) n = 20;
	return (float)n;
}

void HazHudOnThrow(int kind, const float* land, float flightSec) {
	(void)land;
	if (!HazHudThrowNotifyWanted()) return;
	if (kind != kHazMolotov && kind != kHazBileGround) return;
	if (kind == kHazMolotov && !g_optHazMolotov) return;
	if (kind == kHazBileGround && !g_optHazBileJar) return;
	if (flightSec < 0.f) flightSec = 0.f;
	if (flightSec > 8.f) flightSec = 8.f;
	const float now = EngClientCurTime();
	const float life = (kind == kHazMolotov) ? HazMolotovLifetimeCvar() : HazBileJarLifetimeCvar();
	if (life < 1.f) return;
	const float start = now + flightSec;
	// Shift FIFO when full.
	for (int i = kHazZoneMax - 1; i > 0; --i)
		g_hazZones[i] = g_hazZones[i - 1];
	g_hazZones[0].type = kind;
	g_hazZones[0].start = start;
	g_hazZones[0].end = start + life;
}

static void HazHudOnSpitBurst() {
	// spit_burst is emitted when the projectile becomes a ground acid pool.
	// Keep this event path constant-time: no entity lookup, scan, Trace or pointer retention.
	if (!g_optHazSpitter) return;
	static constexpr float kDefaultSpitDuration = 8.f;
	const float now = EngClientCurTime();
	if (!(now == now)) return;
	for (int i = kHazZoneMax - 1; i > 0; --i)
		g_hazZones[i] = g_hazZones[i - 1];
	g_hazZones[0].type = kHazSpitGround;
	g_hazZones[0].start = now;
	g_hazZones[0].end = now + kDefaultSpitDuration;
}

static void HazHudOnSpitterDeath(void* ev) {
	if (!g_optHazSpitter || !ev) return;
	bool spitter = false;
	const int uid = EvInt(ev, "userid");
	const int entIndex = uid > 0 ? EngPlayerForUserID(uid) : 0;
	if (entIndex > 0 && entIndex <= 32 && g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
		void* ent = EntGet(entIndex);
		if (EntReadable(ent)) {
			const int* zc = (const int*)((const uint8_t*)ent + g_offZombieClass);
			spitter = PtrCommitted(zc) && *zc == 4;
		}
	}
	// player_death normally still exposes the victim entity. Keep the event's
	// stable internal English class name as a fallback for late entity teardown.
	if (!spitter) {
		const char* victim = EvStr(ev, "victimname");
		spitter = victim && !_stricmp(victim, "Spitter");
	}
	if (spitter) HazHudOnSpitBurst();
}

static void HazHudPruneZones(float now) {
	for (int i = 0; i < kHazZoneMax; ++i) {
		if (g_hazZones[i].type && g_hazZones[i].end <= now)
			g_hazZones[i] = {};
	}
}

void HazHudInvalidateFont() {
	g_hazHudFontId = 0;
	g_hazHudFontTall = 0;
}
static void HazHudEnsureFonts() {
	ClampHazHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_hazHudFont);
	if (!g_hazHudFontId || g_hazHudFontTall != want) {
		unsigned long f = SurfMakeYahei(want, 600, flags);
		if (f) { g_hazHudFontId = f; g_hazHudFontTall = want; }
	}
}

static void HazHudDrawTagIcon(int x, int y, int kind, float frac) {
	const int s = 18;
	if (kind == kHazMolotov) {
		// Ember seal — hex-ish with inner spark.
		const int cr = 255, cg = 140, cb = 40;
		SurfColor(20, 10, 4, 200);
		SurfFill(x, y + 4, x + s, y + s - 2);
		SurfColor(cr, cg, cb, 220);
		SurfLine(x + s / 2, y + 2, x + s - 2, y + s / 2);
		SurfLine(x + s - 2, y + s / 2, x + s / 2, y + s - 2);
		SurfLine(x + s / 2, y + s - 2, x + 2, y + s / 2);
		SurfLine(x + 2, y + s / 2, x + s / 2, y + 2);
		const int fy = y + s - 3 - (int)((s - 6) * frac + 0.5f);
		SurfColor(255, 220, 120, 240);
		SurfFill(x + 4, fy, x + s - 4, fy + 2);
	} else if (kind == kHazBileGround) {
		const int cr = 120, cg = 230, cb = 70;
		SurfColor(8, 18, 6, 200);
		SurfFill(x + 3, y + 2, x + s - 3, y + s - 4);
		SurfColor(cr, cg, cb, 220);
		SurfLine(x + 3, y + 2, x + s - 3, y + 2);
		SurfLine(x + s - 3, y + 2, x + s - 3, y + s - 4);
		SurfLine(x + s - 3, y + s - 4, x + 3, y + s - 4);
		SurfLine(x + 3, y + s - 4, x + 3, y + 2);
		const int fillH = (int)((s - 8) * frac + 0.5f);
		if (fillH > 0)
			SurfFill(x + 5, y + s - 5 - fillH, x + s - 5, y + s - 5);
		SurfColor(cr, cg, cb, 200);
		SurfFill(x + s / 2 - 1, y + s - 3, x + s / 2 + 2, y + s);
	} else if (kind == kHazSpitGround) {
		// Acid vial: angular cyan-green frame with a draining core.
		const int cr = 78, cg = 238, cb = 190;
		SurfColor(3, 20, 17, 210);
		SurfFill(x + 2, y + 3, x + s - 2, y + s - 2);
		SurfColor(cr, cg, cb, 225);
		SurfLine(x + 5, y + 1, x + s - 5, y + 1);
		SurfLine(x + 2, y + 4, x + 5, y + 1);
		SurfLine(x + s - 5, y + 1, x + s - 2, y + 4);
		SurfLine(x + 2, y + 4, x + 2, y + s - 3);
		SurfLine(x + s - 2, y + 4, x + s - 2, y + s - 3);
		const int fillH = (int)((s - 8) * frac + 0.5f);
		if (fillH > 0) {
			SurfColor(cr, cg, cb, 210);
			SurfFill(x + 5, y + s - 4 - fillH, x + s - 5, y + s - 4);
		}
		SurfColor(205, 255, 238, 230);
		SurfFill(x + s / 2 - 1, y + 5, x + s / 2 + 1, y + 7);
	}
}

static void HazHudPaint() {
	const bool hazOn = g_optHazMolotov || g_optHazBileJar || g_optHazSpitter;
	const bool preview = HudMenuPage(30);
	const bool layoutPeer = HudLayoutPeer(hazOn, 30);
	if (!preview && !HudWantsDraw(hazOn, 30)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	HazHudEnsureFonts();
	if (!g_hazHudFontId) return;

	const float now = EngClientCurTime();
	HazHudPruneZones(now);

	struct Row { int kind; float rem; float dur; wchar_t label[16]; };
	Row rows[kHazZoneMax]{};
	int rowN = 0;

	if (g_optHazMolotov || preview || layoutPeer) {
		for (int i = 0; i < kHazZoneMax && rowN < kHazZoneMax; ++i) {
			if (g_hazZones[i].type != kHazMolotov) continue;
			if (now < g_hazZones[i].start) continue;
			float rem = g_hazZones[i].end - now;
			if (rem <= 0.03f) continue;
			float dur = g_hazZones[i].end - g_hazZones[i].start;
			if (dur < 0.5f) dur = HazMolotovLifetimeCvar();
			rows[rowN].kind = kHazMolotov;
			rows[rowN].rem = rem;
			rows[rowN].dur = dur;
			wcsncpy(rows[rowN].label, UiText(UiId::Text_46733245, L"地面燃烧"), 15);
			++rowN;
		}
		if ((preview || layoutPeer) && rowN < kHazZoneMax && !g_hazZones[0].type) {
			rows[rowN].kind = kHazMolotov;
			rows[rowN].rem = 9.5f;
			rows[rowN].dur = 15.f;
			wcsncpy(rows[rowN].label, UiText(UiId::Text_46733245, L"地面燃烧"), 15);
			++rowN;
		}
	}
	if (g_optHazBileJar || preview || layoutPeer) {
		for (int i = 0; i < kHazZoneMax && rowN < kHazZoneMax; ++i) {
			if (g_hazZones[i].type != kHazBileGround) continue;
			if (now < g_hazZones[i].start) continue;
			float rem = g_hazZones[i].end - now;
			if (rem <= 0.03f) continue;
			float dur = g_hazZones[i].end - g_hazZones[i].start;
			if (dur < 0.5f) dur = HazBileJarLifetimeCvar();
			rows[rowN].kind = kHazBileGround;
			rows[rowN].rem = rem;
			rows[rowN].dur = dur;
			wcsncpy(rows[rowN].label, UiText(UiId::Text_bfc75a75, L"地面胆汁"), 15);
			++rowN;
		}
		if ((preview || layoutPeer) && rowN < kHazZoneMax) {
			bool have = false;
			for (int j = 0; j < rowN; ++j)
				if (rows[j].kind == kHazBileGround) have = true;
			if (!have) {
				rows[rowN].kind = kHazBileGround;
				rows[rowN].rem = 14.f;
				rows[rowN].dur = 20.f;
				wcsncpy(rows[rowN].label, UiText(UiId::Text_bfc75a75, L"地面胆汁"), 15);
				++rowN;
			}
		}
	}
	if (g_optHazSpitter || preview || layoutPeer) {
		for (int i = 0; i < kHazZoneMax && rowN < kHazZoneMax; ++i) {
			if (g_hazZones[i].type != kHazSpitGround) continue;
			if (now < g_hazZones[i].start) continue;
			const float rem = g_hazZones[i].end - now;
			if (rem <= 0.03f) continue;
			rows[rowN].kind = kHazSpitGround;
			rows[rowN].rem = rem;
			rows[rowN].dur = 8.f;
			wcsncpy(rows[rowN].label, UiText(UiId::Text_95651b7a, L"酸液残留"), 15);
			++rowN;
		}
		if ((preview || layoutPeer) && rowN < kHazZoneMax) {
			bool have = false;
			for (int j = 0; j < rowN; ++j)
				if (rows[j].kind == kHazSpitGround) have = true;
			if (!have) {
				rows[rowN].kind = kHazSpitGround;
				rows[rowN].rem = 5.6f;
				rows[rowN].dur = 8.f;
				wcsncpy(rows[rowN].label, UiText(UiId::Text_95651b7a, L"酸液残留"), 15);
				++rowN;
			}
		}
	}
	if (!rowN) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_hazHudScale;

	const int rowH = HudScalePx(30, sc);
	const int padX = HudScalePx(10, sc), padY = HudScalePx(8, sc);
	const int iconW = 22;
	const int barW = 88;
	const int panelW = padX * 2 + iconW + 8 + 72 + 8 + barW;
	const int panelH = padY * 2 + rowN * rowH + (rowN > 1 ? (rowN - 1) * 4 : 0);
	int x = 0, y = 0;
	HudFinalizePos(&g_hazHudAbs, &g_hazHudOffX, &g_hazHudOffY, g_hazHudAlign, sw, sh, panelW, panelH, &x, &y);

	// Ticket rail — colored spine, not glass stripe.
	SurfColor(6, 10, 14, 170);
	SurfFill(x + 3, y, x + panelW - 3, y + panelH);
	int ry = y + padY;
	for (int r = 0; r < rowN; ++r) {
		int cr = 200, cg = 200, cb = 200;
		if (rows[r].kind == kHazMolotov) { cr = 255; cg = 150; cb = 50; }
		else if (rows[r].kind == kHazBileGround) { cr = 140; cg = 230; cb = 80; }
		else if (rows[r].kind == kHazSpitGround) { cr = 78; cg = 238; cb = 190; }
		else { cr = 180; cg = 255; cb = 100; }
		SurfColor(cr, cg, cb, 200);
		SurfFill(x, ry, x + 4, ry + rowH - 2);
		float frac = (rows[r].dur > 0.01f) ? (rows[r].rem / rows[r].dur) : 0.f;
		if (frac < 0.f) frac = 0.f;
		if (frac > 1.f) frac = 1.f;
		HazHudDrawTagIcon(x + padX, ry + 4, rows[r].kind, frac);
		wchar_t sec[12]{};
		swprintf_s(sec, 12, L"%.1f", rows[r].rem);
		SurfTextAt(g_hazHudFontId, x + padX + iconW + 4, ry + 4, RGB(cr, cg, cb), rows[r].label);
		if (g_hazHudFontTall > 0)
			SurfTextAt(g_hazHudFontId, x + padX + iconW + 4, ry + 4 + g_hazHudFontTall - 2, RGB(200, 210, 220), sec);
		const int bx = x + panelW - padX - barW;
		const int by = ry + rowH / 2;
		SurfColor(255, 255, 255, 28);
		SurfFill(bx, by, bx + barW, by + 3);
		const int fw = (int)(barW * frac + 0.5f);
		if (fw > 0)
			SurfFill(bx, by, bx + fw, by + 3);
		ry += rowH + 4;
	}
	if (preview) {
		SurfColor(200, 220, 255, 120);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}





const wchar_t* DirectorTempoName(int tempo) {
	switch (tempo) {
	case 0: return L"BUILD_UP";
	case 1: return L"SUSTAIN_PEAK";
	case 2: return L"PEAK_FADE";
	case 3: return L"RELAX";
	default: return L"";
	}
}

struct ListenDirectorInfo {
	int tempo = 0;
	bool haveRemain = false;
	int remainSec = 0;
	bool haveLock = false;
	bool locked = false;
	bool haveFlow = false;
	int flow = 0;
};

static bool ListenFloatOk(float v, float lo, float hi) {
	return v == v && v >= lo && v <= hi;
}

// Listen-host server.dll only. Client tempo at director+0x10EC is a different object.
// This server.dll (x86, SHA-256 a93ec916a8f26fbea85688c321d2ba8dd346d435fab09a0b926dd950c2e1ea12):
// CDirector+0x194 is the 0..3 tempo, +0x1A0 is the phase-timer timestamp.
// RELAX stores the lead flow at +0x1A4 and leaves for BUILD_UP once that lead passes
// +0x1A4 + RelaxMaxFlowTravel. +0x24C is the lead's current flow, not the map length.
static bool ListenDirectorSample(ListenDirectorInfo* out) {
	static bool tried = false;
	static void** dirSlot = nullptr;
	static void** globalsSlot = nullptr;
	if (!tried) {
		tried = true;
		const uintptr_t music = FindPat("server.dll",
			"55 8B EC 83 EC ?? 56 57 8B F9 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 0F");
		if (music && PtrCommitted((void*)(music + 16))) {
			const uintptr_t slot = *(uint32_t*)(music + 12);
			if (slot && PtrCommitted((void*)slot)) dirSlot = (void**)slot;
		}
		const uintptr_t nowFn = FindPat("server.dll", "A1 ?? ?? ?? ?? D9 40 0C C3");
		if (nowFn && PtrCommitted((void*)(nowFn + 5))) {
			const uintptr_t slot = *(uint32_t*)(nowFn + 1);
			if (slot && PtrCommitted((void*)slot)) globalsSlot = (void**)slot;
		}
		Log("listen director: dir=%p time=%p", dirSlot, globalsSlot);
	}
	if (!out || !dirSlot || !PtrCommitted(dirSlot)) return false;
	void* dir = *dirSlot;
	if (!dir || !PtrCommitted(dir)) return false;
	auto* base = (uint8_t*)dir;
	if (!PtrCommitted(base + 0x194)) return false;
	const int tempo = *(int*)(base + 0x194);
	if (tempo < 0 || tempo > 3) return false;
	*out = {};
	out->tempo = tempo;
	if (globalsSlot && PtrCommitted(globalsSlot) && PtrCommitted(base + 0x1A0)) {
		void* globals = *globalsSlot;
		if (globals && PtrCommitted((uint8_t*)globals + 0xC)) {
			const float now = *(float*)((uint8_t*)globals + 0xC);
			const float stamp = *(float*)(base + 0x1A0);
			const float left = stamp - now;
			if (ListenFloatOk(now, 0.f, 1000000.f) && ListenFloatOk(stamp, 0.f, 1000000.f)
				&& left > 0.f && left <= 600.f) {
				out->haveRemain = true;
				out->remainSec = (int)(left + 0.5f);
			}
		}
	}
	void* mode = nullptr;
	void* flag = nullptr;
	void* pace = nullptr;
	if (PtrCommitted(base + 0x648)) {
		mode = *(void**)(base + 0x638);
		flag = *(void**)(base + 0x640);
		pace = *(void**)(base + 0x644);
	}
	if (mode && flag && pace && PtrCommitted(mode) && PtrCommitted((uint8_t*)mode + 0x111)
		&& PtrCommitted(flag) && PtrCommitted((uint8_t*)pace + 8)) {
		const char* gameMode = ReadMpGamemode();
		out->haveLock = true;
		out->locked = (gameMode && !_stricmp(gameMode, "versus"))
			|| *(int*)mode != 5
			|| *(uint8_t*)flag != 0
			|| *(uint8_t*)((uint8_t*)mode + 0x111) != 0
			|| *(uint8_t*)((uint8_t*)pace + 8) != 0;
	}
	if (out->tempo == 3 && PtrCommitted(base + 0x1A4) && PtrCommitted(base + 0x24C)) {
		const float anchor = *(float*)(base + 0x1A4);
		const float lead = *(float*)(base + 0x24C);
		int limitN = 0;
		float limit = 0.f;
		static void* travel = nullptr;
		if (!travel) travel = FindCvarVar("director_relax_max_flow_travel");
		if (travel && CvarReadPair(travel, &limitN, &limit)
			&& ListenFloatOk(anchor, 0.f, 1000000.f) && ListenFloatOk(lead, 0.f, 1000000.f)
			&& ListenFloatOk(limit, 0.f, 100000.f)) {
			float left = anchor + limit - lead;
			if (left < 0.f) left = 0.f;
			out->haveFlow = true;
			out->flow = (int)(left + 0.5f);
		}
	}
	return true;
}

static void ListenDirectorPanelPaint() {
	const bool preview = HudMenuPage(kMenuPageLocalDirector);
	const bool peer = HudLayoutPeer(g_optLocalDirector, kMenuPageLocalDirector);
	if (!preview && !ListenDetectHost()) return;
	if (peer && !ListenDetectHost()) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || HudCustomHidden()) return;
	if (!MenuEnsureSurf()) return;
	ListenDirectorInfo info{};
	const bool live = ListenDetectHost() && ListenDirectorSample(&info);
	const wchar_t* livePhase = live ? DirectorTempoName(info.tempo) : L"";
	if ((!livePhase || !livePhase[0]) && !preview && !peer) return;
	wchar_t rows[4][96]{};
	int rowN = 0;
	int accentTempo = 0;
	if (livePhase && livePhase[0]) {
		accentTempo = info.tempo;
		swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorPhase, L"阶段  %s"), livePhase);
		if (info.tempo == 3 && info.haveRemain && (!info.haveFlow || info.flow > 0))
			swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorCountdown, L"倒计时  %d 秒"), info.remainSec);
		if (info.haveLock)
			swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorLock, L"锁定  %s"),
				info.locked ? UiText(UiId::LocalDirectorLockOn, L"是") : UiText(UiId::LocalDirectorLockOff, L"否"));
		if (info.haveFlow)
			swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorFlow, L"路程  %d 码"), info.flow);
	} else {
		swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorPhase, L"阶段  %s"), L"BUILD_UP");
		swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorCountdown, L"倒计时  %d 秒"), 12);
		swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorLock, L"锁定  %s"), UiText(UiId::LocalDirectorLockOff, L"否"));
		swprintf_s(rows[rowN++], UiText(UiId::LocalDirectorFlow, L"路程  %d 码"), 3000);
	}
	ClampLocalDirectorHud();
	const int want = HudFontPx(g_localDirectorFont);
	if (!g_localDirectorFontId || g_localDirectorFontTall != want) {
		g_localDirectorFontId = SurfMakeYahei(want, 700, kFontFlagAntiAlias | kFontFlagDropShadow);
		g_localDirectorFontTall = want;
	}
	if (!g_localDirectorFontId) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 640 || sh < 400) return;
	int textW = 0;
	for (int i = 0; i < rowN; ++i) {
		const int w = SurfTextWFont(g_localDirectorFontId, rows[i]);
		if (w > textW) textW = w;
	}
	const int sc = g_localDirectorScale;
	const int lineH = g_localDirectorFontTall + HudScalePx(4, sc);
	const int pad = HudScalePx(10, sc);
	const int bar = HudScalePx(3, sc);
	const int panelW = textW + pad * 2 + bar + HudScalePx(6, sc);
	const int panelH = lineH * rowN + pad * 2;
	int x = 0, y = 0;
	HudFinalizePos(&g_localDirectorAbs, &g_localDirectorOffX, &g_localDirectorOffY,
		g_localDirectorAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = DirectorTempoColor(accentTempo);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	HudTopAccent(x, y, panelW, accent, 2);
	HudCornerBrackets(x, y, panelW, panelH, HudScalePx(8, sc), accent, 150);
	SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 200);
	SurfFill(x, y + 2, x + bar, y + panelH - 2);
	for (int i = 0; i < rowN; ++i) {
		const int rowY = y + pad + lineH * i;
		if (i > 0) {
			SurfColor(255, 255, 255, 22);
			SurfFill(x + pad + bar, rowY - HudScalePx(2, sc), x + panelW - pad, rowY - HudScalePx(1, sc));
		}
		SurfTextAt(g_localDirectorFontId, x + pad + bar + HudScalePx(4, sc), rowY,
			i == 0 ? accent : RGB(236, 242, 246), rows[i]);
	}
}

COLORREF DirectorTempoColor(int tempo) {
	switch (tempo) {
	case 0: return RGB(242, 76, 92);    // BUILD_UP
	case 1: return RGB(255, 178, 58);   // SUSTAIN_PEAK
	case 2: return RGB(80, 164, 236);    // PEAK_FADE
	case 3: return RGB(72, 214, 132);    // RELAX
	default: return RGB(72, 214, 132);
	}
}


// Menu layout contract (also docs/agent-guides/menu-and-settings.md):
// - Max 9 numbered options per subpage, starting at [1].
// - Paginate only when total > 9. Earlier subpages MUST be full (9) before a
//   later subpage exists — e.g. 14 items => 9+5, never 8+6. After deletes,
//   backfill from later pages into earlier empty slots.
// - Toggle rows: col() green/red. Enter-settings / multi-choice / one-shot /
//   inert rows: white cText (cMuted when locked). Never leave enter-settings green.
// - A value adjusted with -/+ must show "- / + 调节" beside that value, in
//   cAdjust yellow/orange; a footer-only hint is too easy to miss.
// - Main-menu root options stay concise and do not carry an entry suffix in either
//   language; their page position already signals navigation. Inside feature pages,
//   clickable setup pages say "【进入设置】" and read-only pages say "【进入说明】"
//   on the entry row (localized equivalents in English).
// - Multi-page row order and page count should come from the same descriptor or setting range.
// - UI strings: skeeto_ui_text.h / skeeto_ui_en.inc (CN default + EN fallback).
#include "skeeto_nativeui_menu.h"

static const wchar_t* ThrowLandStyleName() {
	switch (g_throwLandStyle) {
	case kThrowStyleBeam: return UiText(UiId::ThrowLandStyleBeam, L"光束");
	case kThrowStyleHelix: return UiText(UiId::ThrowLandStyleHelix, L"螺旋轨道");
	case kThrowStyleTunnel: return UiText(UiId::ThrowLandStyleTunnel, L"全息通道");
	default: return UiText(UiId::ThrowLandStyleClassic, L"原版线条");
	}
}
static const wchar_t* ThrowLandStyleHint() {
	switch (g_throwLandStyle) {
	case kThrowStyleBeam: return UiText(UiId::ThrowLandBeamHint, L"    冰蓝软边包住白色亮芯，形成连续光束。");
	case kThrowStyleHelix: return UiText(UiId::ThrowLandHelixHint, L"    青紫双色绕预测中心线盘旋，形成动态螺旋轨道。");
	case kThrowStyleTunnel: return UiText(UiId::ThrowLandTunnelHint, L"    绿色截面环与边轨组成全息通道，中心线指示实际弹道。");
	default: return UiText(UiId::ThrowLandClassicHint, L"    保留原来的细线与落点标记，画面最简洁。");
	}
}

#include "skeeto_clientux_scan_kinds.h"
const SupplyScanKindDef kSupplyScanKinds[kSupplyScanKindCount] = {
	{12, "CFirstAidKit", nullptr, 0, 0, UiId::RadarItem1, L"医疗包"},
	{24, "CItemDefibrillator", nullptr, 0, 0, UiId::RadarItem2, L"电击器"},
	{15, "CPainPills", nullptr, 0, 0, UiId::RadarItem3, L"止痛药"},
	{23, "CItem_Adrenaline", nullptr, 0, 0, UiId::RadarItem4, L"肾上腺素"},
	{13, "CMolotov", nullptr, 2, 1, UiId::RadarItem5, L"燃烧瓶"},
	{14, "CPipeBomb", nullptr, 2, 1, UiId::RadarItem6, L"土制炸弹"},
	{25, "CItem_VomitJar", nullptr, 2, 1, UiId::RadarItem7, L"胆汁"},
	{26, "CRifle_AK47", nullptr, 3, 2, UiId::RadarItem11, L"AK47"},
	{5, "CAssaultRifle", nullptr, 3, 2, UiId::RadarItem12, L"M16"},
	{10, "CSniper_Military", nullptr, 3, 2, UiId::RadarItem13, L"军用狙击枪"},
	{6, "CSniperRifle", nullptr, 3, 2, UiId::RadarItem14, L"猎枪"},
	{7, "CSMG_Silenced", nullptr, 3, 2, UiId::RadarItem15, L"消音冲锋枪"},
	{2, "CSubMachinegun", nullptr, 3, 2, UiId::RadarItem16, L"UZI"},
	{35, "CSniper_AWP", nullptr, 3, 2, UiId::RadarItem17, L"AWP"},
	{36, "CSniper_Scout", nullptr, 3, 2, UiId::RadarItem18, L"Scout"},
	{9, "CRifle_Desert", nullptr, 3, 2, UiId::RadarItem19, L"SCAR"},
	{21, "CGrenadeLauncher", nullptr, 3, 2, UiId::RadarItem20, L"榴弹发射器"},
	{37, "CRifle_M60", nullptr, 3, 2, UiId::RadarItem21, L"M60"},
	{1, "CPistol", nullptr, 3, 2, UiId::RadarItem22, L"手枪"},
	{32, "CMagnumPistol", nullptr, 3, 2, UiId::RadarItem23, L"沙鹰"},
	{3, "CPumpShotgun", nullptr, 3, 2, UiId::RadarItem24, L"木喷"},
	{8, "CShotgun_Chrome", nullptr, 3, 2, UiId::RadarItem25, L"铁喷"},
	{4, "CAutoShotgun", nullptr, 3, 2, UiId::RadarItem26, L"连喷"},
	{11, "CShotgun_SPAS", nullptr, 3, 2, UiId::RadarItem27, L"SPAS"},
	{33, "CSMG_MP5", nullptr, 3, 2, UiId::RadarItem28, L"MP5"},
	{34, "CRifle_SG552", nullptr, 3, 2, UiId::RadarItem29, L"SG552"},
	{19, "CTerrorMeleeWeapon", nullptr, 3, 3, UiId::Text_fafa9a64, L"武士刀", "katana"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_66adca8d, L"斧头", "fireaxe"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_13f55e5f, L"砍刀", "machete"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_93928d5b, L"撬棍", "crowbar"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_f6a21fa3, L"板球拍", "cricket_bat"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_447c643c, L"棒球棍", "baseball_bat"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_f7996760, L"吉他", "electric_guitar"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_ccef4908, L"平底锅", "frying_pan"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_f6bd8e60, L"球杆", "golfclub"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_f354c80f, L"叉子", "pitchfork"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_9611e90c, L"铲子", "shovel"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_7c315bdf, L"警棍", "tonfa"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_fd7c1e8d, L"小刀", "knife"},
	{0, nullptr, nullptr, 3, 3, UiId::Text_9cb786d7, L"盾牌", "riotshield"},
	{20, "CChainsaw", nullptr, 3, 3, UiId::RadarItem31, L"电锯"},
	{22, "CWeaponAmmoSpawn", "CItemAmmoPack", 1, 4, UiId::RadarItem8, L"弹药堆"},
	{28, "CColaBottles", nullptr, 1, 4, UiId::RadarItem35, L"可乐"},
	{27, "CGnome", nullptr, 1, 4, UiId::RadarItem36, L"侏儒"},
	{31, "CItemUpgradePackExplosive", nullptr, 1, 4, UiId::RadarItem37, L"高爆弹"},
	{30, "CItemUpgradePackIncendiary", nullptr, 1, 4, UiId::RadarItem38, L"燃烧弹"},
	// Laser sights are not discoverable by the world-item scan path; do not keep a
	// filter row that can never light up.
};
static_assert((int)_countof(kSupplyScanKinds) == kSupplyScanKindCount, "supply scan kind table");
static unsigned SupplyScanIconLabel(int kind) {
	static const uint8_t map[kSupplyScanKindCount] = {
		1, 2, 3, 4, 5, 6, 7,
		11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
		31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
		32, 8, 35, 36, 37, 38
	};
	static_assert(sizeof(map) == kSupplyScanKindCount, "supply scan icon map");
	return kind >= 0 && kind < kSupplyScanKindCount ? map[kind] : 0;
}
int ElimHudMenuPageCount();
int HitFeedbackMenuPageCount();
int KillFeedMenuPageCount();
int UpgradeAmmoHudMenuPageCount();
int MateAlertMenuPageCount();
int InteractHudMenuPageCount();
int TeamHealthMenuPageCount();
int ExtraAmmoHudMenuPageCount();
int AdrenalineHudMenuPageCount();
int ShoveHudMenuPageCount();
int HazardHudMenuPageCount();
int DirectorHudMenuPageCount();
int DirectorPhaseHudMenuPageCount();
int VoiceHudMenuPageCount();
int BwSelfHudMenuPageCount();
int WitchStartleHudMenuPageCount();
int TankSpawnNoticeMenuPageCount();
int TankRockNoticeMenuPageCount();
int SiPresenceHudMenuPageCount();
int TankTargetHudMenuPageCount();
int DamageSourceHudMenuPageCount();
int FriendlyFireHudMenuPageCount();
int SiAggroHudMenuPageCount();
int WitchRageHudMenuPageCount();
int BossDmgBoardHudMenuPageCount();
int IgniteHudMenuPageCount();
int WitchHpHudMenuPageCount();
int TongueCutHudMenuPageCount();
int LaserRoundNoticeMenuPageCount();
int ClientDmgNumMenuPageCount();
int ThrowNoticeHudMenuPageCount();
int FireGateHudMenuPageCount();
void ClampUpgradeAmmoHud();

#define SKEETO_CLIENT_RUNTIME_MENU_IDS 1
#include "skeeto_combat_visual_menu.h"
#include "skeeto_menu_shell_pages.h"
#include "skeeto_xhair_menu.h"
#undef SKEETO_CLIENT_RUNTIME_MENU_IDS

#define SKEETO_CLIENT_RUNTIME_MENU_IDS 1
#include "skeeto_custom_hud_hub_menu.h"
#include "skeeto_fastload_menu.h"
#include "skeeto_navigation_menu.h"
#include "skeeto_nativeui_game_menu.h"
#include "skeeto_ui_main_menu.h"
#include "skeeto_ui_esc_menu.h"
#include "skeeto_supply_radar_menu.h"
#include "skeeto_background_menu.h"
#include "skeeto_help_debug_menu.h"
#include "skeeto_skeeto_script_menu.h"
#include "skeeto_sound_volume_menu.h"
#include "skeeto_career_archive_menu.h"
#include "skeeto_cfg_override_menu.h"
#include "skeeto_last_music_menu.h"
#include "skeeto_safe_music_menu.h"
#include "skeeto_client_convenience_menu.h"
#include "skeeto_local_listen_menu.h"
#include "skeeto_crash_guard_menu.h"
#include "skeeto_interact_scan_menu.h"
#include "skeeto_supply_scan_menu.h"
#include "skeeto_audio_client_menu.h"
#include "skeeto_visual_client_menu.h"
#include "skeeto_stock_hud_menu.h"
#include "skeeto_platform_menu.h"
#include "skeeto_client_feature_menu.h"
#include "skeeto_si_warning_hud_menu.h"
#include "skeeto_world_names_menu.h"
#include "skeeto_survivor_glow_menu.h"
#include "skeeto_survivor_glow_palette.h"
#include "skeeto_tab_board_menu.h"
#include "skeeto_overlay_hud_menu.h"
#include "skeeto_plugins_menu.h"
#undef SKEETO_CLIENT_RUNTIME_MENU_IDS

static int MenuPageSubCount(int page) {
	switch (page) {
	case kMenuPageSearch: return MenuDiscoveryPageCount(page);
	case kMenuPagePluginPlatform: case kMenuPagePluginPage:return PluginMenuPageCount(page);
	case kMenuPageChatUi: case kMenuPageConsoleUi: return MenuPageCountForItems(NativeUiMenuCount(NativeUiMenuTarget(page)));
	case kMenuPageViewModel: return ViewModelMenuPageCount();
	case kMenuPageFastLoad: case kMenuPageFastLoadExperiments: return FastLoadMenuPageCount(page);
	case kMenuPageRoot: return MenuShellRootPageCount();
	case kMenuPageNavigation: return MenuPageCountForItems(NavCategoryItemCount());
	case kMenuPageNavDisplay: return NavMenuPageCount(page);
	case kMenuPageNavRoute: return MenuPageCountForItems(NavMenuPageRows(page, 0));
	case kMenuPageCombatVisual: return CombatVisualMenuPageCount();
	case kMenuPageSupplyRadar: return RadarMainMenuPageCount();
	case kMenuPageSupplyRadarItems: return MenuPageCountForItems(RadarMenuItemCount(false));
	case kMenuPageSupplyRadarLayout: return MenuPageCountForItems(RadarMenuItemCount(true));
	case kMenuPageOverlayHud: return MenuPageCountForItems(OverlayHudRootMenuItemCount());
	case kMenuPageOverlayAmmo: case kMenuPageOverlayReload: case kMenuPageOverlayFireGate:
		return MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page));
	case kMenuPageHitFeedback: return HitFeedbackMenuPageCount(); // 由命中反馈顺序表推导 9+3
	case kMenuPageMenuStyle: return MenuShellStylePageCount();
	case kMenuPageSafeMusicList: return MenuPageCountForItems(SafeMusicCatalog().count);
	case kMenuPageLastMusic: return MenuPageCountForItems(SinglePageMenuItemCount(kLastMusicMenuItems));
	case kMenuPageSafeMusic: return MenuPageCountForItems(SinglePageMenuItemCount(kSafeMusicMenuItems));
	case kMenuPageSiWarningHud: return MenuPageCountForItems(SinglePageMenuItemCount(kSiWarningMenuItems));
	case kMenuPageWorldNamesColor: return MenuPageCountForItems(SinglePageMenuItemCount(kWorldNamesMenuItems));
	case kMenuPageChapStats: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsMenuItems));
	case kMenuPageChapStatsSize: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsSizeMenuItems));
	case kMenuPageChapStatsDisplay: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsDisplayMenuItems));
	case kMenuPageChapStatsScoreHud: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsScoreHudMenuItems));
	case kMenuPageElimHud: return ElimHudMenuPageCount();
	case kMenuPageTeamHealth: return TeamHealthMenuPageCount();
	case kMenuPageKillFeed: return KillFeedMenuPageCount();
	case kMenuPageNetGraphHud: return NetGraphHudMenuPageCount();
	case kMenuPageMemoryHud: return MemoryHudMenuPageCount();
	case kMenuPageAdrenalineHud: return AdrenalineHudMenuPageCount();
	case kMenuPageVoiceHud: return VoiceHudMenuPageCount();
	case kMenuPageUpgradeAmmoHud: return UpgradeAmmoHudMenuPageCount();
	case kMenuPageBwSelfHud: return BwSelfHudMenuPageCount();
	case kMenuPageMateLast: case kMenuPageMateLow: case kMenuPageMateSave:
		return MateAlertMenuPageCount();
	case kMenuPageWitchStartleHud: return WitchStartleHudMenuPageCount();
	case kMenuPageLaserRoundNotice: return LaserRoundNoticeMenuPageCount();
	case kMenuPageTankSpawnNotice: return TankSpawnNoticeMenuPageCount();
	case kMenuPageTankRockNotice: return TankRockNoticeMenuPageCount();
	case kMenuPageRouteProgressHud: return MenuPageCountForItems(SinglePageMenuItemCount(kRouteProgressHudMenuItems));
	case kMenuPageDirectorPhaseHud: return DirectorPhaseHudMenuPageCount();
	case kMenuPageKillStreakHud: return MenuPageCountForItems(SinglePageMenuItemCount(kKillStreakHudMenuItems));
	case kMenuPageSiPresenceHud: return SiPresenceHudMenuPageCount();
	case kMenuPageTankTargetHud: return TankTargetHudMenuPageCount();
	case kMenuPageDamageSourceHud: return DamageSourceHudMenuPageCount();
	case kMenuPageFriendlyFireHud: return FriendlyFireHudMenuPageCount();
	case kMenuPageSiAggroHud: return SiAggroHudMenuPageCount();
	case kMenuPageWitchRageHud: return WitchRageHudMenuPageCount();
	case kMenuPageBossDmgBoardHud: return BossDmgBoardHudMenuPageCount();
	case kMenuPageIgniteHud: return IgniteHudMenuPageCount();
	case kMenuPageWitchHpHud: return WitchHpHudMenuPageCount();
	case kMenuPageInteractHud: return InteractHudMenuPageCount();
	case kMenuPageDirectorHud: return DirectorHudMenuPageCount();
	case kMenuPageExtraAmmoHud: return ExtraAmmoHudMenuPageCount();
	case kMenuPageHazardHud: return HazardHudMenuPageCount();
	case kMenuPageShoveHud: return ShoveHudMenuPageCount();
	case kMenuPageTongueCutHud: return TongueCutHudMenuPageCount();
	case kMenuPageTabBoard: return MenuPageCountForItems(SinglePageMenuItemCount(kTabBoardMenuItems));
	case kMenuPageClientConvenience: return MenuPageCountForItems(ClientConvenienceMenuItemCount());
	case kMenuPageLocalListen: return MenuPageCountForItems(LocalListenMenuItemCount());
	case kMenuPageLocalBug: return MenuPageCountForItems((int)_countof(kLocalBugMenuItems));
	case kMenuPageLocalDirector: return MenuPageCountForItems((int)_countof(kLocalDirectorMenuItems));
	case kMenuPageSupplyScanHud: return MenuPageCountForItems(SinglePageMenuItemCount(kSupplyScanHudMenuItems));
	case kMenuPageForceCvar: return MenuPageCountForItems(ForceCvarMenuItemCount());
	case kMenuPageCrashGuard: return MenuPageCountForItems(CrashGuardMenuItemCount());
	case kMenuPageClearDecals: return MenuPageCountForItems(ClearDecalsMenuItemCount());
	case kMenuPageWModelScale: return MenuPageCountForItems(WModelScaleMenuItemCount());
	case kMenuPageSoundVolume: return SoundVolumeMenuPageCount();
	case kMenuPageLocalDebugCvars: return LocalDebugMenuPageCount(); // 由 9+3 描述表推导
	case kMenuPageSkeetoScript: return SkeetoScriptMenuPageCount();
	case kMenuPageParryFlash: return ParryFlashMenuPageCount();
	case kMenuPageSupplyScan: return SupplyScanMenuPageCount();
	case kMenuPageEscMenuUi: return MenuPageCountForItems((int)_countof(kEscUiSetupItems));
	case kMenuPageSupplyScanFilter: return SupplyScanFilterPageCount();
	case kMenuPageBackItems: return MenuPageCountForItems(ClientBackItemMenuItemCount());
	case kMenuPageCustomHudHub: return CustomHudMenuPageCount(); // 自定义 HUD 页数由顺序描述表推导
	case kMenuPageWorldHud: return WorldHudMenuPageCount(); // 世界 HUD 顺序、目标与分页共用 kWorldHudMenu
	case kMenuPageThrowLand: return MenuPageCountForItems(SinglePageMenuItemCount(kThrowLandMenuItems));
	case kMenuPageWorldTankPredict: return MenuPageCountForItems(SinglePageMenuItemCount(kWorldTankPredictMenuItems));
	case kMenuPageNecolaStartup: return MenuPageCountForItems(SinglePageMenuItemCount(kNecolaStartupMenuItems));
	case kMenuPageSurvivorGlow: return SurvivorGlowMenuPageCount(); // 人物与渲染项共用 9+9 描述表
	case kMenuPageCareerArchive: return CareerArchiveSectionCount();
	case kMenuPageStaticCrosshair: return MenuPageCountForItems((int)_countof(kStaticCrosshairMenuItems));
	case kMenuPageNavSupplies: case kMenuPageNavWeapons: return NavMenuPageCount(page);
	case kMenuPageAlarmCarGlow: return MenuPageCountForItems(AlarmCarGlowMenuCount());
	case kMenuPageClientPerf: return MenuPageCountForItems(ClientPerfMenuCount());
	case kMenuPageFreeCam: return MenuPageCountForItems((int)_countof(kFreeCamMenuItems));
	case kMenuPageFpb: return FpbMenuPageCount(kMenuPageFpb);
	case kMenuPageFpbDynamic: return FpbMenuPageCount(kMenuPageFpbDynamic);
	case kMenuPageFpbPos: return FpbMenuPageCount(kMenuPageFpbPos);
	default: return 1;   // 其余页都 ≤9（含 FPB 诊断页）
	}
}
void MenuSubSync() {
	if (g_menuPage != g_menuPagePrev) {
		g_menuPagePrev = g_menuPage;
		g_menuSub = 0;
		g_navMenuSel = NavMenuPageFirstSetting(g_menuPage, 0);
		g_radarMenuSel = RadarMenuSettingIndex(g_menuPage, 0, 0);
		if (g_menuPage == kMenuPageViewModel) ViewModelMenuSyncSubPage(g_menuSub);
	}
}
// </> 翻页：仅多子页页生效（HUD 编辑页方向键留给挪 HUD，不会进这里）
static void MenuSubTurn(int delta) {
	const int n = MenuPageSubCount(g_menuPage);
	if (n <= 1) return;
	g_menuSub = (g_menuSub + delta + n) % n;
	g_navMenuSel = NavMenuPageFirstSetting(g_menuPage, g_menuSub);
	g_radarMenuSel = RadarMenuSettingIndex(g_menuPage, g_menuSub, 0);
	if (g_menuPage == kMenuPageViewModel) ViewModelMenuSyncSubPage(g_menuSub);
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	Log("menu: page=%d sub=%d/%d", g_menuPage, g_menuSub, n);
}

#include "skeeto_menu_discovery_host.h"
#include "skeeto_menu_shell_pages.h"

bool MenuShellDiscoveryRequest(bool newSearch) {
	return MenuDiscoveryRequest(newSearch);
}

static const wchar_t* BackgroundFitNameW(int fit) {
	switch (fit) {
	case -1: return UiText(UiId::Text_bb6be715, L"资源默认");
	case SKEETO_BG_CONTAIN: return UiText(UiId::Text_12ccf86c, L"Contain（完整显示）");
	case SKEETO_BG_STRETCH: return UiText(UiId::Text_d3515d48, L"Stretch（拉伸）");
	default: return UiText(UiId::Text_75d26a4f, L"Cover（填满裁剪）");
	}
}

static void BackgroundCurrentNameW(wchar_t* out, int cap) {
	if (!out || cap <= 0) return;
	out[0] = 0;
	const char* name = SkeetoBackgroundCurrentName();
	if (!name || !name[0] || SkeetoBackgroundCount() == 0) {
		wcsncpy_s(out, cap, UiText(UiId::NoBackground, L"未发现背景"), _TRUNCATE);
		return;
	}
	int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, out, cap);
	if (n <= 0) MultiByteToWideChar(CP_ACP, 0, name, -1, out, cap);
	out[cap - 1] = 0;
}

#define SKEETO_CLIENT_RUNTIME_MENU_IDS 1
#include "skeeto_netgraph_hud_menu.h"
#include "skeeto_memory_hud_menu.h"
#include "skeeto_clock_hud_menu.h"
#include "skeeto_hold_to_fire_menu.h"
#include "skeeto_tps_aim_menu.h"
#include "skeeto_viewmodel_menu.h"
#include "skeeto_fpb_menu.h"
#include "skeeto_hit_feedback_menu.h"
#include "skeeto_elim_menu.h"
#include "skeeto_map_hud_menu.h"
#include "skeeto_hud_nest_menu.h"
#include "skeeto_satellite_menu.h"
#include "skeeto_world_notice_menu.h"
#include "skeeto_ammo_menu.h"
#include "skeeto_killfeed_menu.h"
#include "skeeto_mate_menu.h"
#include "skeeto_voice_menu.h"
#include "skeeto_team_hud_menu.h"
#include "skeeto_throw_notice_menu.h"
#include "skeeto_laser_round_menu.h"
#include "skeeto_client_dmg_num_menu.h"
#include "skeeto_tongue_cut_menu.h"
#include "skeeto_combat_visual_menu.h"
#undef SKEETO_CLIENT_RUNTIME_MENU_IDS

static void MenuPaintEngine() {
	MenuDiscoveryPump();
	if (!g_menuVisible || g_menuParked) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!MenuEnsureSurf()) return;
	MenuSubSync();
	CrashMark(kBcMenu);

	MenuUpdateScale();
	SurfEnsureFont((int)(g_uiFont * g_menuScale + 0.5f));

	const COLORREF cTitle = UiTitleRgb();
	const COLORREF cText = UiTextRgb();
	const COLORREF cHint = UiHintRgb();
	const COLORREF cMuted = UiMutedRgb();
	const COLORREF cAccent = UiAccentRgb();
	const COLORREF cSection = UiSectionRgb();
	const COLORREF cHudOff = RGB(255, 152, 48);
	const COLORREF cAdjust = RGB(255, 190, 70);

	auto line = [&](int y, COLORREF color, const wchar_t* text) {
		if (y == 10) {
			text = MenuDiscoveryHeading(text);
			if ((g_menuPage == kMenuPageRoot || MenuDiscoveryPage(g_menuPage)) && g_menuDiscoveryNoticeUntil
				&& static_cast<int>(g_menuDiscoveryNoticeUntil - GetTickCount()) > 0)
				text = g_menuDiscoveryFailed ? UiText(UiId::FindInputFailed,L"输入窗口打开或读取失败，请重试。")
					: UiText(UiId::FindInputBusy,L"文字输入服务正忙，请先完成其他输入窗口。");
		}
		MenuNoteBottom(y + MenuDesignLineH());
		if (text && text[0])
			MenuNoteTextDesign(14, text);
		if (g_menuLayoutDry) return;
		SurfText(MenuSx(14), MenuSy(y), color, text);
	};
	auto linePicked = [&](int y, COLORREF body, const wchar_t* text, bool picked) {
		const wchar_t* mark = (picked && text) ? wcsstr(text, L"  - / +") : nullptr;
		if (!mark || mark == text) {
			line(y, body, text);
			return;
		}
		wchar_t head[192];
		const size_t n = (size_t)(mark - text);
		if (n >= _countof(head)) {
			line(y, body, text);
			return;
		}
		memcpy(head, text, n * sizeof(wchar_t));
		head[n] = 0;
		MenuNoteBottom(y + MenuDesignLineH());
		MenuNoteTextDesign(14, text);
		if (g_menuLayoutDry) return;
		SurfText(MenuSx(14), MenuSy(y), body, head);
		SurfText(MenuSx(14) + SurfTextW(head), MenuSy(y), cAdjust, mark);
	};
	auto rule = [&]() {
		if (g_menuLayoutDry) return;
		SurfColor(GetRValue(cText), GetGValue(cText), GetBValue(cText), 180);
		SurfLine(MenuSx(10), MenuSy(36), MenuSx(MenuFrameDesignW() - 10), MenuSy(36));
	};
	auto footerNav = [&]() {
		// Measure: footer sits in the reserved band below content (added in Commit).
		if (g_menuLayoutDry) {
			MenuNoteTextDesign(14, UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭"));
			return;
		}
		const int fy = g_menuFrameDesignH - MenuFooterReserve() + 6;
		SurfText(MenuSx(14), MenuSy(fy), cAccent, UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭"));
	};
	// 新增多页功能必须绘制独立的红色描边翻页提示，不能只写进灰色说明。
	// 同时参加测量预留高度；复用 epoch 字体，禁止在逐帧路径反复创建字体。
	auto pageNav = [&](int pages) {
		if (pages <= 1) return;
		MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
		if (g_menuLayoutDry) return;
		const wchar_t* tip = g_menuSub <= 0 ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
			: g_menuSub >= pages - 1 ? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
			: UiText(UiId::Text_bf89c110, L"← 上一页（←键）   → 下一页（→键）");
		static unsigned long tipFont = 0;
		static int tipFontEpoch = 0;
		const unsigned long useFont = MenuOutlineTipFont(&tipFont, &tipFontEpoch);
		const int left = MenuSx(14), right = MenuSx(MenuFrameDesignW() - 14);
		const int width = SurfTextWFont(useFont, tip);
		int x = left;
		if (x + width > right) x = right - width;
		if (x < left) x = left;
		const int y = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		SurfTextAt(useFont, x, y, RGB(255, 56, 56), tip);
	};
	// Menu row colors:
	// - binary on/off > col() green/red
	// - enter-settings / multi-value cycle / one-shot action / non-interactive > cText
	//   (cMuted when locked/unavailable)
	// - rows that must preview a real color (outline, title swatch, etc.) > that color
	auto onoff = [](bool v) { return v ? UiText(UiId::Text_10ffed01, L"【开】") : UiText(UiId::Text_d50b7932, L"【关】"); };
	auto col = [](bool v) { return v ? RGB(50, 255, 50) : RGB(255, 50, 50); };
	wchar_t buf[192]{};

	// Pass 0 = measure content (no draw). Pass 1 = fill panel, draw.
	// Width: two measure passes so wrap height tracks the widened panel.
	// CRITICAL: never Commit after wiping contentBottom — that shrunk every page to a stub.
	for (int pass = 0; pass < 2; ++pass) {
		const int measureIters = (pass == 0) ? 2 : 1;
		for (int mi = 0; mi < measureIters; ++mi) {
		g_menuLayoutDry = (pass == 0);
		if (pass == 0) {
			g_menuContentBottom = 0;
			g_menuContentRight = 0;
			if (mi == 0)
				g_menuFrameDesignW = kMenuDesignW;
		}
		if (pass == 1 && mi > 0)
			break;
		if (pass == 1) {
			const COLORREF bg = UiBgRgb();
			SurfColor(GetRValue(bg), GetGValue(bg), GetBValue(bg), UiBgA());
			SurfFill(g_menuOx, g_menuOy, g_menuOx + g_menuW, g_menuOy + g_menuH);
			static bool s_fillOk = false;
			if (!s_fillOk) {
				s_fillOk = true;
				Log("menu: engine fill ok %dx%d at %d,%d scale=%.2f designH=%d",
					g_menuW, g_menuH, g_menuOx, g_menuOy, g_menuScale, g_menuFrameDesignH);
			}
			SurfColor(GetRValue(cText), GetGValue(cText), GetBValue(cText), 150);
			SurfOutline(g_menuOx, g_menuOy, g_menuOx + g_menuW, g_menuOy + g_menuH);
		}

	// HitFeedback is painted outside the Pages A/B else-if ladders: its body is already
	// deep, and nesting it under Pages B retriggers MSVC C1061.
	auto hitOutlinePageTip = [&](const wchar_t* tip) {
		MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
		if (!g_menuLayoutDry) {
			static unsigned long s_hitPageTipFont = 0;
			static int s_hitPageTipFontEpoch = 0;
			const unsigned long useFont = MenuOutlineTipFont(&s_hitPageTipFont, &s_hitPageTipFontEpoch);
			const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
			const int tipX = MenuSx(14);
			const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
			int drawX = tipX;
			const int tipW = SurfTextWFont(useFont, tip);
			if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
			if (drawX < tipX) drawX = tipX;
			SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
		}
	};
	auto menuPaintHitFeedback = [&]() -> bool {
		return HitFeedbackMenuPaint(line, rule, footerNav, hitOutlinePageTip,
			cTitle, cText, cHint, cMuted, cSection, cAdjust);
	};
	// Pages A: discovery through panel-style pages (short else-if ladder).
	auto menuPaintPagesA = [&]() {
		if (MenuDiscoveryPage(g_menuPage)) {
			MenuDiscoveryPaint(line,rule,footerNav,pageNav,cTitle,cText,cHint,cAccent);
		} else if (g_menuPage == kMenuPageRoot) {
			MenuShellRootPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAccent);
		} else if (g_menuPage == kMenuPageCrashGuard) {
			CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageClearDecals) {
			CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCacheOffload) {
			CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageGameUi) {
			GameUiHubMenuPaint(line, rule, footerNav, cTitle, cText);
	    } else if(g_menuPage==kMenuPagePluginPlatform || g_menuPage==kMenuPagePluginPage){
			PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust);
	    } else if (g_menuPage==kMenuPageChatUiPosition) {
			NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust);
	    } else if (g_menuPage == kMenuPageEscMenuUi) {
			EscUiSetupMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageMainMenuUi) {
			MainUiSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col);
		} else if (RadarMenuPage(g_menuPage)) {
			SupplyRadarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay
			|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies
			|| g_menuPage == kMenuPageNavWeapons) {
			NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageBackgroundEngine) {
			BackgroundEngineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageCareerArchive) {
			CareerArchiveMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection);
		} else if (g_menuPage == kMenuPageCfgOverride) {
			CfgOverrideMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cSection, onoff, col);
		} else if (g_menuPage == kMenuPageHelpDebug) {
			HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageDisclaimer) {
			DisclaimerMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted);
		} else if (g_menuPage == kMenuPageTpsAim) {
			TpsAimMenuPaint(line, rule, footerNav, cTitle, cHint);
		} else if (g_menuPage == kMenuPageBackItems) {
			BackItemsMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageGunFeel) {
			GunFeelMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageParryFlash) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageSkeetoScript) {
			SkeetoScriptHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCombatVisual) {
			CombatVisualMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col);
		} else if (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) {
			FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageViewModel) {
			ViewModelMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust);
		} else if (g_menuPage == kMenuPageNecolaStartup) {
			NecolaStartupMenuPaint(line, rule, footerNav, cTitle, onoff, col);
		} else if (g_menuPage == kMenuPageThrowLand) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLastMusic) {
			LastMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);
		} else if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList) {
			SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);
		} else if (g_menuPage == kMenuPageClientConvenience) {
			ClientConvenienceMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col, cHint);
		} else if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage)) {
			OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);
		} else if (g_menuPage == kMenuPageSoundVolume) {
			SoundVolumeMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageSilentSi) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageBotNames) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageForceCvar) {
			ForceCvarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageDspLock) {
			DspLockMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageColorCorrection) {
			ColorCorrectionMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col);
		} else if (g_menuPage == kMenuPageLocalListen) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalBug) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalDirector) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalDebugCvars) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalCharacterHub) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalCharacterPick) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCrosshairHub) {
			XhairHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageStaticCrosshair) {
			XhairStaticMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, linePicked);
		} else if (g_menuPage == kMenuPageRingCrosshair) {
			XhairRingMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, linePicked);
		} else if (g_menuPage == kMenuPageTextureCrosshair) {
			XhairTextureMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageMenuStyle) {
			MenuShellStylePaint(line, rule, footerNav, cTitle, cText, cHint, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageElimHud) {
			ElimHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		} else if (g_menuPage == kMenuPageElimLines) {
			ElimHudLinesMenuPaint(line, rule, footerNav, cTitle, cText, cHint);
		} else if (g_menuPage == kMenuPageCustomHudHub) {
			CustomHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, onoff, col);
		} else if (g_menuPage == kMenuPageSiWarningHud) {
			SiWarningHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageTabBoard) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStats) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStatsSize) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStatsDisplay) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStatsScoreHud) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		}

	};
	auto menuPaintPagesB = [&]() {
		SupplyScanMenuPaintBundle(line, linePicked, rule, footerNav, pageNav,
			cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		ClientPerfMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		ClientUxScanMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		FreeCamMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		WorldHudPagesMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		RouteProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		KillStreakHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		SpotlightVisionMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col);
		HideVanillaHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		EmsHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, onoff, col);
		FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		// Pages B: sibling if-bundles only; per-page guards live in *MenuPaint bodies.
		// Phase E exit = shared shell + module-forward dispatch (ladders need not be one-liners).
		// HitFeedback stays outside both ladders (see paint start).
		SurvivorGlowMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		ClockHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, cAdjust);
		SpeedHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		RoundTimerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		MapProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ItemHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ControlHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		RescueProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		InteractHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		FinaleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		AmmoGfxHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		UpgradeAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust);
		KillFeedMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust);
		TeamHealthMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ExtraAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		AdrenalineHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ShoveHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		HazardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DirectorHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DirectorPhaseHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		VoiceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		BwSelfHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		WitchStartleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TankSpawnNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TankRockNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		SiPresenceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TankTargetHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DamageSourceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		FriendlyFireHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		SiAggroHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		WitchRageHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		BossDmgBoardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		IgniteHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		WitchHpHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TongueCutHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		FireGateHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ClientDmgNumMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		NetGraphHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		XhairTpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, linePicked);
		HoldSemiMenuPaint(line, rule, footerNav, cTitle, cText, cHint);
		WModelScaleMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
	};
	// Each paint region is its own callable so MSVC C1061 nesting resets per region.
	// Add new pages to Pages B (sibling ifs) or a new callable — do not lengthen Pages A.
	if (!menuPaintHitFeedback()) {
		menuPaintPagesA();
		menuPaintPagesB();
	}

		if (pass == 0) {
			MenuCommitWidthFromContent();
			if (mi + 1 >= measureIters)
				MenuCommitContentLayout();
		}
		} // measureIters
	} // two-pass: measure then draw
}

void MenuToggle();
static void MenuProcessKey(int digit);
static void MenuAdjustSfxVol(int delta);
void MenuAdjustSoundVolume(int delta);
void MenuAdjustAudioMixerAux(int delta);
static void MenuAdjustFlashlightBrightness(int delta);
static void MenuAdjustUiBgAlpha(int delta);
static void MenuAdjustElimOffset(int delta);
static void MenuAdjustElimFont(int delta);
static void MenuAdjustClockFont(int delta);
static void MenuAdjustSpeedFont(int delta);
static void MenuAdjustTimerFont(int delta);
void XhairTick();
void XhairNotifyChanged();
static void XhairShutdown();

static DWORD g_menuIgnoreOpenUntil = 0;
static DWORD g_menuCmdStamp = 0;

static void MenuBumpHudScale(int* scale, int delta) {
	if (!scale) return;
	*scale = ClampAdd(*scale, delta, kHudScaleMin, kHudScaleMax);
	*scale = HudClampScale(*scale);
	SaveSettings();
}

void MenuBumpHudScaleBridge(int* scale, int delta) {
	MenuBumpHudScale(scale, delta);
}

bool MenuShiftHeldBridge() { return MenuShiftHeld(); }
bool MenuCtrlHeldBridge() { return MenuCtrlHeld(); }
int CycleWrapBridge(int v, int lo, int hi) { return CycleWrap(v, lo, hi); }
void LocalListenMenuResetDirectorFontId() { g_localDirectorFontId = 0; }

void SilentSiMenuInvalidatePrepared() { g_silentSiSoundsPreparedMode = -1; }
void SilentSiMenuArmProximitySlots() {
	for (int i = 1; i <= 32; ++i) {
		g_silentSiSlots[i].proximityArmed = true;
		g_silentSiSlots[i].lastEmitAt = 0;
	}
}
void SilentSiMenuScheduleTestIfInGame() {
	if (EngInGame()) g_silentSiTestAt = GetTickCount() + 450u;
}
int ThrowLandCycleRefreshHz(int currentHz) {
	int next = 0;
	for (const int rate : kThrowRefreshRates) {
		if (rate > currentHz) {
			next = rate;
			break;
		}
	}
	return next;
}

static void MenuAdjustCurrentPage(int dir) {
	if (WModelScaleMenuAdjust(dir)) return;
	if (PluginHubMenuAdjust(dir)) return;
	if (NativeUiMenuTarget(g_menuPage)>=0) {NativeUiMenuAdjust(NativeUiMenuTarget(g_menuPage),dir);return;}
	if (g_menuPage == kMenuPageViewModel) { ViewModelMenuAdjust(dir); return; }
	if (NetGraphHudMenuAdjust(dir)) return;
	if (MemoryHudMenuAdjust(dir)) return;
	if (ClockHudMenuAdjust(dir)) return;
	if (FpbMenuAdjust(dir)) return;
	if (RadarMenuAdjust(dir)) return;
	if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay
		|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies
		|| g_menuPage == kMenuPageNavWeapons) { NavMenuAdjust(dir); return; }
	if (WorldNamesMenuAdjust(dir)) return;
	if (g_menuPage == kMenuPageSpotlightVision) { SpotlightVisionAdjustSelected(dir); return; }
	if (SurvivorGlowMenuAdjust(dir)) return;
	if (ForceCvarMenuAdjust(dir)) return;
	if (SoundVolumeMenuAdjust(dir)) return;
	if (g_menuPage == kMenuPageLastMusic) { LastMusicMenuAdjust(dir); return; }
	if (SafeMusicMenuAdjust(dir)) return;

	if (InteractScanMenuAdjust(dir)) return;
	if (SupplyScanMenuAdjust(dir)) return;
	if (XhairMenuAdjust(dir)) return;
	if (g_menuPage == kMenuPageMenuStyle) { MenuShellStyleAdjustAlpha(dir * kSfxVolStep); return; }
	if (OverlayHudHubMenuAdjust(dir)) return;
	if (ElimHudMenuAdjust(dir)) return;
	if (SpeedHudMenuAdjust(dir)) return;
	if (RoundTimerHudMenuAdjust(dir)) return;
	if (MapProgressHudMenuAdjust(dir)) return;
	if (ItemHudMenuAdjust(dir)) return;
	if (FinaleHudMenuAdjust(dir)) return;
	if (AmmoHudMenuAdjust(dir)) return;
	if (KillFeedHudMenuAdjust(dir)) return;
	if (MateAlertHudMenuAdjust(dir)) return;
	if (TeamHudMenuAdjust(dir)) return;
	if (SatelliteHudMenuAdjust(dir)) return;
	if (WorldNoticeHudMenuAdjust(dir)) return;
	if (VoiceHudMenuAdjust(dir)) return;
	if (TongueCutHudMenuAdjust(dir)) return;
	if (ClientDmgNumMenuAdjust(dir)) return;
	if (LaserRoundNoticeMenuAdjust(dir)) return;
	if (LocalListenHubMenuAdjust(dir)) return;

	if (KillStreakHudMenuAdjust(dir)) return;
	if (SiWarningHudMenuAdjust(dir)) return;
	if (TabBoardHubMenuAdjust(dir)) return;
	if (ClientUxScanMenuAdjust(dir)) return;
	if (AudioClientMenuAdjust(dir)) return;
	if (g_menuPage == kMenuPageParryFlash) return;
	if (FreeCamMenuAdjust(dir)) return;
	if (LocalListenHubMenuAdjust(dir)) return;
	MenuAdjustSfxVol(dir * kSfxVolStep);
}

static void MenuOnVk(DWORD vk) {
	if (!g_menuVisible || g_menuParked) return;
	if(vk=='R' && g_menuPage==kMenuPagePluginPage){PluginMenuRefresh();return;}
	MenuMarkDirty();
	if (vk == VK_ESCAPE) {
		MenuToggle();
		return;
	}
	if (vk == VK_OEM_4) {
		if (!g_optForceMenuBind) return;
		if (GetTickCount() < g_menuIgnoreOpenUntil) return;
		MenuToggle();
		return;
	}
	if (vk == VK_OEM_MINUS || vk == VK_SUBTRACT) {
		MenuAdjustCurrentPage(-1);
		return;
	}
	if (vk == VK_OEM_PLUS || vk == VK_ADD) {
		MenuAdjustCurrentPage(1);
		return;
	}
	if (vk >= '0' && vk <= '9')
		MenuProcessKey((int)(vk - '0'));
	else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
		MenuProcessKey((int)(vk - VK_NUMPAD0));
}

static void MenuReleaseBackbuffer() {
	if (g_menuMemDc) {
		if (g_menuMemOld)
			SelectObject(g_menuMemDc, g_menuMemOld);
		g_menuMemOld = nullptr;
		if (g_menuMemBmp)
			DeleteObject(g_menuMemBmp);
		g_menuMemBmp = nullptr;
		DeleteDC(g_menuMemDc);
		g_menuMemDc = nullptr;
		g_menuMemW = 0;
		g_menuMemH = 0;
	}
}

static bool MenuEnsureBackbuffer(int w, int h) {
	if (w < 8 || h < 8)
		return false;
	if (g_menuMemDc && g_menuMemBmp && g_menuMemW == w && g_menuMemH == h)
		return true;
	MenuReleaseBackbuffer();
	BITMAPINFO bi{};
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = -h;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	g_menuMemDc = CreateCompatibleDC(nullptr);
	if (!g_menuMemDc)
		return false;
	void* bits = nullptr;
	g_menuMemBmp = CreateDIBSection(g_menuMemDc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!g_menuMemBmp) {
		DeleteDC(g_menuMemDc);
		g_menuMemDc = nullptr;
		return false;
	}
	g_menuMemOld = SelectObject(g_menuMemDc, g_menuMemBmp);
	g_menuMemW = w;
	g_menuMemH = h;
	return true;
}

static void MenuPaintGdi(HWND hwnd) {
	PAINTSTRUCT ps{};
	HDC hdc = BeginPaint(hwnd, &ps);
	RECT rc{};
	GetClientRect(hwnd, &rc);
	const int w = rc.right - rc.left;
	const int h = rc.bottom - rc.top;
	HDC mem = nullptr;
	if (MenuEnsureBackbuffer(w, h))
		mem = g_menuMemDc;

	g_menuPaintTid = GetCurrentThreadId();
	g_menuPaintDc = mem ? mem : hdc;
	MenuPaintEngine();
	g_menuPaintDc = nullptr;
	g_menuPaintTid = 0;

	if (mem)
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
	EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK MenuWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_PAINT:
		MenuPaintGdi(hwnd);
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_NCHITTEST:
		return HTTRANSPARENT;
	case WM_MOUSEACTIVATE:
		return MA_NOACTIVATE;
	case WM_ACTIVATE:
	case WM_SETFOCUS:
	case WM_NCACTIVATE:
		return TRUE;
	case WM_DESTROY:
		if (hwnd == g_menuHwnd) {
			g_menuHwnd = nullptr;
			g_menuWndTid = 0;
			g_menuLastPx = INT_MIN;
		}
		return 0;
	default:
		return DefWindowProcW(hwnd, msg, wp, lp);
	}
}

void MenuShellApplyLayeredAlpha() {
	if (!g_menuHwnd) return;
	int a = UiBgA();
	if (a < 140) a = 140;
	if (a > 245) a = 245;
	static HWND s_hwnd = nullptr;
	static int s_a = -1;
	if (s_hwnd == g_menuHwnd && s_a == a) return;
	s_hwnd = g_menuHwnd;
	s_a = a;
	SetLayeredWindowAttributes(g_menuHwnd, 0, (BYTE)a, LWA_ALPHA);
}

static void MenuSyncWindowPos() {
	if (!g_menuHwnd) return;
	MenuUpdateScale();
	g_gameHwnd = FindGameWindow();
	if (!g_gameHwnd) return;
	POINT pt{ g_menuOx, g_menuOy };
	ClientToScreen(g_gameHwnd, &pt);
	if (pt.x == g_menuLastPx && pt.y == g_menuLastPy
		&& g_menuW == g_menuLastPw && g_menuH == g_menuLastPh)
		return;
	g_menuLastPx = pt.x;
	g_menuLastPy = pt.y;
	g_menuLastPw = g_menuW;
	g_menuLastPh = g_menuH;
	SetWindowPos(g_menuHwnd, HWND_TOPMOST, pt.x, pt.y, g_menuW, g_menuH,
		SWP_NOACTIVATE | SWP_NOOWNERZORDER);
	MenuMarkDirty();
}

static void MenuEnsureWindow() {
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	if (g_menuHwnd && IsWindow(g_menuHwnd)) return;

	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = MenuWndProc;
	wc.hInstance = g_self ? g_self : GetModuleHandleW(nullptr);
	wc.lpszClassName = kMenuClass;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	RegisterClassExW(&wc);

	MenuUpdateScale();
	g_gameHwnd = FindGameWindow();
	g_menuHwnd = CreateWindowExW(
		WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
		kMenuClass, L"",
		WS_POPUP,
		40, 120, g_menuW, g_menuH,
		nullptr, nullptr, wc.hInstance, nullptr);
	if (!g_menuHwnd) {
		Log("menu ERROR: CreateWindowEx failed err=%lu", GetLastError());
		return;
	}
	g_menuWndTid = GetCurrentThreadId();
	g_menuLastPx = INT_MIN;
	MenuShellApplyLayeredAlpha();
	ShowWindow(g_menuHwnd, SW_HIDE);
	Log("menu Win32 window hwnd=%p game=%p scale=%.2f %dx%d tid=%lu",
		(void*)g_menuHwnd, (void*)g_gameHwnd, g_menuScale, g_menuW, g_menuH,
		(unsigned long)g_menuWndTid);
}

static void MenuDestroyWindow() {
	HWND h = g_menuHwnd;
	if (h) {
		if (g_menuWndTid && GetCurrentThreadId() != g_menuWndTid) {
			PostMessageW(h, WM_CLOSE, 0, 0);
			g_menuHwnd = nullptr;
			g_menuWndTid = 0;
			g_menuLastPx = INT_MIN;
		} else {
			g_menuHwnd = nullptr;
			g_menuWndTid = 0;
			g_menuLastPx = INT_MIN;
			DestroyWindow(h);
		}
	}
	MenuReleaseBackbuffer();
	if (g_menuGdiFont) {
		DeleteObject(g_menuGdiFont);
		g_menuGdiFont = nullptr;
		g_menuGdiFontTall = 0;
	}
}

static void MenuPumpMessages() {
	if (!g_menuHwnd) return;
	if (g_menuWndTid && GetCurrentThreadId() != g_menuWndTid) return;
	MSG msg{};
	int n = 0;
	while (n < 8 && PeekMessageW(&msg, g_menuHwnd, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
		++n;
	}
}

static void MenuShow(bool show) {
	g_menuParked = false;
	if (show)
		Log("menu Win32 overlay on");
}

void MenuForceClose() {
	MenuDiscoveryCancelInput();
	MenuReturnReset();
	if (!g_menuVisible && !g_menuParked) {
		if (g_menuHwnd) MenuDestroyWindow();
		return;
	}
	g_menuVisible = false;
	g_menuParked = false;
	g_menuPage = 0;
	g_menuIgnoreOpenUntil = GetTickCount() + 300;
	MenuShow(false);
	if (g_menuHwnd) MenuDestroyWindow();
	Log("necola-dlc menu force-close (left game / main menu)");
}

void MenuToggle() {
	MenuDiscoveryCancelInput();
	g_menuCmdStamp = GetTickCount();
	if (g_menuVisible) {
		MenuReturnReset();
		g_menuVisible = false;
		g_menuIgnoreOpenUntil = GetTickCount() + 300;
		Log("necola-dlc menu close page=%d", g_menuPage);
		if (g_engine && EngInGame())
			EngClientCmd("play buttons/button11");
		MenuShow(false);
		return;
	}
	if (!g_engine || (!(EngConnected() && EngInGame())
		&& !g_mainUiInputReady.load(std::memory_order_acquire))) return;
	if (!SkeetoFeaturesOn()) return;
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	MenuReturnReset();
	g_menuVisible = true;
	g_menuPage = 0;
	g_menuSub = 0;
	g_menuPagePrev = -1;
	g_menuIgnoreOpenUntil = GetTickCount() + 200; // ignore still-held [
	MenuMarkDirty();
	Log("necola-dlc menu open page=%d", g_menuPage);
	EngClientCmd("play buttons/button14");
	MenuShow(true);
}

// Engine ConCommand callback (same ABI Necola uses for necola_menu).
static void* g_skeetoMenuCmd = nullptr;
static uintptr_t g_conCmdCtor = 0;

int CmdArgC(const int* cmd) {
	if (!cmd) return 0;
	int n = cmd[0];
	if (n < 0 || n > 64) return 0;
	return n;
}
const char* CmdArg(const int* cmd, int i) {
	if (!cmd || i < 0 || i >= CmdArgC(cmd)) return "";
	const char** argv = (const char**)((const char*)cmd + 8 + 512 + 512);
	return argv[i] ? argv[i] : "";
}
// Console print for ConCommand callbacks. Do not ClientCmd("echo ..."): echo lacks
// FCVAR_CLIENTCMD_CAN_EXECUTE, so every skt_* reply becomes
// "FCVAR_CLIENTCMD_CAN_EXECUTE prevented running command: echo".
void ConEcho(const char* s) {
	if (!s || !s[0]) return;
	using MsgFn = void(__cdecl*)(const char*, ...);
	static MsgFn s_msg = nullptr;
	static bool s_tried = false;
	if (!s_tried) {
		s_tried = true;
		HMODULE tier0 = GetModuleHandleA("tier0.dll");
		if (tier0) {
			s_msg = (MsgFn)GetProcAddress(tier0, "Msg");
			if (!s_msg)
				s_msg = (MsgFn)GetProcAddress(tier0, "?ConMsg@@YAXPBDZZ");
		}
	}
	if (s_msg && IsExec((void*)s_msg)) {
		s_msg("%s\n", s);
		return;
	}
	Log("con: %s", s);
}

static void* RegisterEngineCommand(const char* name, void* cb, const char* help) {
	if (!g_cvar || !name || !cb) return nullptr;
	using FindCmdBaseFn = void*(__thiscall*)(void*, const char*);
	auto findFn = (FindCmdBaseFn)VGet(g_cvar, 10);
	if (findFn && IsExec((void*)findFn)) {
		void* existing = findFn(g_cvar, name);
		if (existing) {
			Log("cmd '%s' already registered %p", name, existing);
			return existing;
		}
	}
	if (!g_conCmdCtor) {
		const char* ctorPat =
			"55 8B EC 8B 45 0C 53 33 DB 56 8B F1 8B 4D 18 80 4E 20 02 89 46 18 8A 46";
		g_conCmdCtor = FindPat("client.dll", ctorPat);
	}
	if (!g_conCmdCtor || !IsExec((void*)g_conCmdCtor)) {
		Log("WARN: ConCommand ctor not found — '%s' skipped", name);
		return nullptr;
	}
	void* mem = malloc(96);
	if (!mem) return nullptr;
	memset(mem, 0, 96);
	using CtorFn = void(__thiscall*)(void*, const char*, void*, const char*, int, int);
	((CtorFn)g_conCmdCtor)(mem, name, cb, help, kFCvarClientCmdCanExecute, 0);
	Log("cmd '%s' registered ctor=%p cmd=%p", name, (void*)g_conCmdCtor, mem);
	return mem;
}

static void SktCvarConPrint(const char* line) {
	if (!line || !line[0]) return;
	char safe[280]{};
	int o = 0;
	for (const char* p = line; *p && o < 268; ++p) {
		const char c = *p;
		safe[o++] = (c == '"' || c == ';' || c == '\n' || c == '\r') ? ' ' : c;
	}
	ConEcho(safe);
}

static bool SktCvarNameOk(const char* s) {
	if (!s || !s[0]) return false;
	int n = 0;
	for (; s[n]; ++n) {
		if (n >= 128) return false;
		const unsigned char c = (unsigned char)s[n];
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
			|| (c >= '0' && c <= '9') || c == '_'))
			return false;
	}
	return n >= 1;
}

static const char* SktCvarReadCString(void* var) {
	void* parent = CvarParent(var);
	if (!parent) return nullptr;
	const char* str = *(const char**)((uint8_t*)parent + 0x24);
	const int slen = *(int*)((uint8_t*)parent + 0x28);
	if (!str || !PtrCommitted(str) || slen < 0 || slen > 1024) return nullptr;
	return str;
}

void MenuShellLanguagePublish() {
	const bool english = g_uiLang == 2 || (g_uiLang == 0 && g_uiAutoEnglish);
	if (g_uiEnglish.exchange(english, std::memory_order_relaxed) != english) {
		g_mapHudLayoutStem[0] = 0;
		g_botNameMenuStatus[0] = 0;
		MenuMarkDirty();
	}
}

static bool UiReadGameLanguage(char (&language)[32]) {
	// Paint thread only. Use the existing ConVar layout; never retain engine strings.
	__try {
		const char* value = SktCvarReadCString(CvarFind("cl_language"));
		if (!value || !value[0]) return false;
		for (size_t i = 0; i < sizeof(language); ++i) {
			language[i] = value[i];
			if (!language[i]) return true;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {}
	language[0] = 0;
	return false;
}

static void UiLanguagePump() {
	if (g_uiLanguageReady || !g_run.load(std::memory_order_relaxed)) return;
	static DWORD nextAttempt = 0;
	static unsigned attempts = 0;
	const DWORD now = GetTickCount();
	if (nextAttempt && (LONG)(now - nextAttempt) < 0) return;
	nextAttempt = now + 500;
	char language[32]{};
	const bool found = g_cvar && UiReadGameLanguage(language);
	if (found || ++attempts >= 20) {
		g_uiAutoEnglish = found && UiResolveEnglish(0, language);
		g_uiLanguageReady = true;
		MenuShellLanguagePublish();
	}
}

// Numeric fields are source of truth. m_pszString may stay stale when the buffer is
// shorter than the new digits (fog_end 99999 still showing "1").
static void SktCvarFormatValue(void* var, char* out, int outN) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	int n = 0;
	float f = 0.f;
	if (CvarReadPair(var, &n, &f)) {
		if (f == f && fabsf(f - (float)n) < 0.0001f)
			snprintf(out, outN, "%d", n);
		else
			snprintf(out, outN, "%g", (double)f);
		return;
	}
	const char* str = SktCvarReadCString(var);
	snprintf(out, outN, "%s", (str && str[0]) ? str : "?");
}

// L4N/skt_cvar write path lives in CvarWriteValue.
static bool SktCvarSetFromString(void* var, const char* name, const char* value) {
    (void)var;
    if(!_stricmp(name,"r_flashlightbrightness")){
        char* end=nullptr;float number=strtof(value,&end);
        if(end==value||*end||!_finite(number)||!CvarFind(name))return false;
        IdleFlashlightBrightWrite(number);return true;
    }
    return CvarWriteValue(name,value);
}

static void SktCvarPrintValue(const char* name, void* var) {
	char cur[64]{};
	SktCvarFormatValue(var, cur, (int)sizeof(cur));
	char line[280]{};
	snprintf(line, sizeof(line), "%s: %s", name, cur);
	SktCvarConPrint(line);
}

// Paint action edge only. Reuse skt_cvar policy and the same bounded
// session table; unlike the console command, a dragged value produces no log IO.
int SktCvarMenuWrite(const char* name,float value){
    void* var=CvarFind(name);if(!var)return 0;
    auto* slot=SktCvarFindSlot(name,false);if(!slot&&g_sktCvarN>=kSktCvarMax)return 0;
    char original[64]{},desired[48]{};
    if(!slot)SktCvarFormatValue(var,original,(int)sizeof(original));
    snprintf(desired,sizeof(desired),"%.9g",double(value));
    if(g_pureSuppress.load(std::memory_order_relaxed)){
        SktCvarRemember(name,slot?nullptr:original,desired);return 2;
    }
    if(!SktCvarSetFromString(var,name,desired))return 0;
    SktCvarRemember(name,slot?nullptr:original,desired);return 1;
}

static void SkCmd_Cvar(int* cmd) {
	if (CmdArgC(cmd) < 2) {
		SktCvarConPrint("[Skeeto] skt_cvar <name> [value]");
		return;
	}
	const char* name = CmdArg(cmd, 1);
	if (!SktCvarNameOk(name)) {
		SktCvarConPrint("[Skeeto] skt_cvar: bad ConVar name");
		return;
	}
	void* var = CvarFind(name);
	if (!var) {
		char line[280]{};
		snprintf(line, sizeof(line), "[Skeeto] skt_cvar: ConVar not found: %s", name);
		SktCvarConPrint(line);
		return;
	}
	if (CmdArgC(cmd) < 3) {
		SktCvarPrintValue(name, var);
		return;
	}
	char value[192]{};
	int o = 0;
	for (int i = 2; i < CmdArgC(cmd); ++i) {
		const char* a = CmdArg(cmd, i);
		if (!a || !a[0]) continue;
		if (o && o < (int)sizeof(value) - 1)
			value[o++] = ' ';
		for (const char* p = a; *p && o < (int)sizeof(value) - 1; ++p)
			value[o++] = *p;
	}
	value[o] = 0;
	if (!value[0]) {
		SktCvarPrintValue(name, var);
		return;
	}
	char oldVal[64]{};
	SktCvarFormatValue(var, oldVal, (int)sizeof(oldVal));
	if (g_pureSuppress.load(std::memory_order_relaxed)) {
		SktCvarRemember(name, oldVal, value);
		char line[280]{};
		snprintf(line, sizeof(line), "%s: recorded %s (inactive on addon-ban server)", name, value);
		SktCvarConPrint(line);
		Log("skt_cvar %s: recorded %s (policy lock)", name, value);
		return;
	}
	if (!SktCvarSetFromString(var, name, value)) {
		SktCvarConPrint("skt_cvar: set failed");
		return;
	}
	SktCvarRemember(name, oldVal, value);
	char newVal[64]{};
	SktCvarFormatValue(var, newVal, (int)sizeof(newVal));
	char line[280]{};
	snprintf(line, sizeof(line), "%s: %s -> %s", name, oldVal, newVal);
	SktCvarConPrint(line);
	Log("skt_cvar %s: %s -> %s", name, oldVal, newVal);
}

// autoexec.cfg can run before the normal Skeeto bootstrap reaches its final
// interface setup. Register only the lightweight cvar commands as soon as the
// client and ICvar are available; the full command set remains registered later.
static bool g_skeetoCvarCommandsReady = false;
static void RegisterSkeetoCvarCommands() {
	if (g_skeetoCvarCommandsReady || !g_cvar) return;
	void* primary = RegisterEngineCommand("skt_cvar", (void*)&SkCmd_Cvar,
		"Get or set a ConVar without sv_cheats: skt_cvar <name> [value]");
	if (!primary) return;
	RegisterEngineCommand("skeeto_cvar", (void*)&SkCmd_Cvar, "Alias of skt_cvar");
	g_skeetoCvarCommandsReady = true;
}


void CfgOvMenuScanPresets() { CfgOvScanPresets(); }
bool CfgOvMenuLoadCurrent() { return CfgOvLoadCurrent(); }
void CfgOvMenuApply(bool chapterEdge) { CfgOvApply(chapterEdge); }
bool CfgOvMenuCycle(int delta, bool applyNow) { return CfgOvCycle(delta, applyNow); }
void CfgOvMenuRestoreTouched() { CfgOvRestoreTouched(); }
static void SkCmd_CfgStatus() {
	char line[280]{};
	snprintf(line, sizeof(line),
		"[Skeeto] Config Override: %s  preset=%s  files=%d  restore=%s",
		g_optCfgOverride ? "ON" : "OFF",
		g_cfgOverridePreset[0] ? g_cfgOverridePreset : "(none)",
		g_cfgOvPresetCount,
		g_optCfgOverrideRestore ? "ON" : "OFF");
	ConEcho(line);
}

static void SkCmd_Cfg(int* cmd) {
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	const int argc = CmdArgC(cmd);
	if (argc < 2) {
		SkCmd_CfgStatus();
		ConEcho("[Skeeto] skt_cfg on|off|list|next|prev|apply|reload|set <name>");
		ConEcho("[Skeeto] bind helpers: skt_cfg_next / skt_cfg_prev / skt_cfg_apply");
		return;
	}
	const char* a = CmdArg(cmd, 1);
	if (!_stricmp(a, "on") || !_stricmp(a, "1")) {
		g_optCfgOverride = true;
		CfgOvLoadCurrent();
		CfgOvApply(false);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "off") || !_stricmp(a, "0")) {
		g_optCfgOverride = false;
		if (g_optCfgOverrideRestore)
			CfgOvRestoreTouched();
		else
			g_cfgOvTouchedCount = 0;
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "list")) {
		if (g_cfgOvPresetCount <= 0) {
			ConEcho("[Skeeto] no left4dead2/cfg/skeeto_*.cfg found");
			return;
		}
		for (int i = 0; i < g_cfgOvPresetCount; ++i) {
			char line[160]{};
			snprintf(line, sizeof(line), "  %s%s",
				g_cfgOvPresets[i],
				(i == g_cfgOvPresetIdx) ? "  <--" : "");
			ConEcho(line);
		}
		return;
	}
	if (!_stricmp(a, "next")) {
		if (!CfgOvCycle(1, true)) {
			ConEcho("[Skeeto] skt_cfg next: no presets");
			return;
		}
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "prev")) {
		if (!CfgOvCycle(-1, true)) {
			ConEcho("[Skeeto] skt_cfg prev: no presets");
			return;
		}
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "apply") || !_stricmp(a, "exec")) {
		if (!g_cfgOverridePreset[0]) {
			ConEcho("[Skeeto] skt_cfg apply: no preset");
			return;
		}
		g_optCfgOverride = true;
		CfgOvApply(false);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "reload")) {
		g_cfgOvNeedScan = true;
		CfgOvScanPresets();
		CfgOvLoadCurrent();
		if (g_optCfgOverride) CfgOvApply(false);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "set") && argc >= 3) {
		if (!CfgOvSetById(CmdArg(cmd, 2), true)) {
			ConEcho("[Skeeto] skt_cfg set: preset not found");
			return;
		}
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	ConEcho("[Skeeto] skt_cfg on|off|list|next|prev|apply|reload|set <name>");
}

static void SkCmd_CfgNext(int*) {
	if (!CfgOvCycle(1, true)) {
		ConEcho("[Skeeto] skt_cfg_next: no presets");
		return;
	}
	SaveSettings();
	SkCmd_CfgStatus();
}

static void SkCmd_CfgPrev(int*) {
	if (!CfgOvCycle(-1, true)) {
		ConEcho("[Skeeto] skt_cfg_prev: no presets");
		return;
	}
	SaveSettings();
	SkCmd_CfgStatus();
}

static void SkCmd_CfgApply(int*) {
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	if (!g_cfgOverridePreset[0]) {
		ConEcho("[Skeeto] skt_cfg_apply: no preset");
		return;
	}
	g_optCfgOverride = true;
	CfgOvApply(false);
	SaveSettings();
	SkCmd_CfgStatus();
}

static void SkCmd_SkeetoMenu(int*) {
	// A real command callback wins over the deferred bracket fallback, avoiding
	// a second toggle on the following Paint.
	g_menuBracketPendingAt.store(0, std::memory_order_release);
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	g_menuCmdStamp = GetTickCount();
	MenuToggle();
}

// MainUi — opt-in disconnected homepage, on the existing game/Paint thread.
// No new hook/window/worker. Discovery is capped and throttled; input is an
// explicit user-edge path, like MenuPollPaintKeys, never a repeating action.
static unsigned int g_mainUiHome = 0, g_mainUiParent = 0;
static uint32_t g_mainUiIdentity = 0;
static bool g_mainUiOwned = false, g_mainUiDraw = false, g_mainUiNative = false;
static bool g_mainUiFault = false, g_mainUiModal = false;
static DWORD g_mainUiSearchAt = 0, g_mainUiPopupAt = 0;
static char g_mainUiModalName[64]{}, g_mainUiModalClass[64]{};
static bool g_mainUiModalKeyboard = false, g_mainUiModalMouse = false;
static int g_mainUiModalChildren = 0;
static int g_mainUiPopupTotal = 0, g_mainUiPopupChecked = 0;
static const char* g_mainUiGate = "not-painted";
static const char* g_mainUiLastGate = "not-painted";
static unsigned g_mainUiPaintCount = 0, g_mainUiHideCount = 0, g_mainUiDrawCount = 0;
static int g_mainUiPaintMode = 0, g_mainUiSearchVisited = 0, g_mainUiSearchHits = 0;
static bool g_mainUiConnected = false, g_mainUiInGame = false, g_mainUiLoading = false;
static unsigned int g_mainUiSearchRoot = 0;
static void MainUiGate(const char* reason) {
	g_mainUiGate = reason;
	// Console/focus transitions must not erase the actual last display blocker.
	if (strcmp(reason,"console") && strcmp(reason,"focus")) g_mainUiLastGate = reason;
}
std::atomic_int g_mainUiRequest{0}; // 1 resume, 2 original; applied only by Paint.
static unsigned long g_mainUiFonts[4]{};
static int g_mainUiFontPx[4]{}, g_mainUiFontEpoch = 0;
static int g_mainUiSw = 0, g_mainUiSh = 0, g_mainUiFocus = 0;
static int g_mainUiPressed = -1;
static bool g_mainUiInputSeed = true, g_mainUiKeys[9]{};
static int g_mainUiPanel=0, g_mainUiFlyout=-1, g_mainUiFlyAnchor=100, g_mainUiVolumePage=0;
static int g_mainUiNotice=0;
static DWORD g_mainUiCareerReadAt=0, g_mainUiBgReadAt=0;
static wchar_t g_mainUiBgName[112]{};
static unsigned g_mainUiTextRevision=0;
static char g_mainUiLastCommand[64]{};
static bool g_mainUiResolving=false;
static int g_mainUiCustomMenu=-1,g_mainUiCustomPage=0;
void MainUiDispatch(int action);
static bool g_mainUiMouseMode = true;
static int g_mainUiMouseX = -1, g_mainUiMouseY = -1;
bool g_mainUiHotkeySeed = true;
static bool g_mainUiF8 = false, g_mainUiF9 = false;
void MainUiSettingsChanged();
COLORREF MainUiSlotColor(int);
static void MainUiConfigPersistPump();
// Fixed F3/F4/F5 defaults never mutate engine binds; optional custom binds remain available.
static bool g_mainUiShowHints=true,g_mainUiShowVersion=true,g_mainUiShowGameName=true,g_mainUiShowLogo=true,g_mainUiShowAccentLine=true;
static bool g_mainUiTextAutoScale=true;
static DWORD g_mainUiShortcutStamp=0;
static bool g_mainUiEditorKeyDown=false;
static int g_mainUiSettingsPage=0,g_mainUiCareerPage=0;
static bool g_mainUiEditorRequested=false;
static void MainUiShortcutRequest(int which){
 if(!g_engine||!SkeetoFeaturesOn()||EngConnected()||EngInGame()||EngDrawingLoading()||g_mainUiShortcuts.capture>=0||MainUiEditorTextActive())return;
 DWORD now=GetTickCount();if(g_mainUiShortcutStamp&&(DWORD)(now-g_mainUiShortcutStamp)<80u)return;g_mainUiShortcutStamp=now;
 if(which==0)g_mainUiRequest.store(2,std::memory_order_release);
 else {if(!g_optMainMenuUi)MainUiSetEnabled(true);g_mainUiRequest.store(which==2?(MainUiEditorActive()?5:3):1,std::memory_order_release);}
}
static void MainUiShortcutsPump(){
 if(!g_ready.load(std::memory_order_relaxed))return;
 if(MainUiRefreshBindings()){g_mainUiHotkeySeed=true;g_mainUiInputSeed=true;++g_mainUiTextRevision;}
}
void MainUiSound(bool select){static DWORD last=0;DWORD now=GetTickCount();if(!select && last && (DWORD)(now-last)<80u)return;last=now;EngClientCmd(select?"play UI/menu_accept.wav":"play UI/menu_focus.wav");}

static MainUiButton g_mainUiButtons[kMainUiHitMax]{};
static int g_mainUiButtonCount = 0;
struct MainUiCampaign { const char* map; UiTextEntry name; };
static const MainUiCampaign kMainUiCampaigns[] = {
	{"c1m1_hotel", {UiId::MainUiMap0, L"死亡中心"}},
	{"c2m1_highway", {UiId::MainUiMap1, L"黑色狂欢节"}},
	{"c3m1_plankcountry", {UiId::MainUiMap2, L"沼泽激战"}},
	{"c4m1_milltown_a", {UiId::MainUiMap3, L"暴风骤雨"}},
	{"c5m1_waterfront", {UiId::MainUiMap4, L"教区"}},
	{"c6m1_riverbank", {UiId::MainUiMap5, L"短暂时刻"}},
	{"c7m1_docks", {UiId::MainUiMap6, L"牺牲"}},
	{"c8m1_apartment", {UiId::MainUiMap7, L"毫不留情"}},
	{"c9m1_alleys", {UiId::MainUiMap8, L"坠机险途"}},
	{"c10m1_caves", {UiId::MainUiMap9, L"死亡丧钟"}},
	{"c11m1_greenhouse", {UiId::MainUiMap10, L"静寂时分"}},
	{"c12m1_hilltop", {UiId::MainUiMap11, L"血腥收获"}},
	{"c13m1_alpinecreek", {UiId::MainUiMap12, L"刺骨寒溪"}},
	{"c14m1_junkyard", {UiId::MainUiMap13, L"临死一搏"}},
};
static_assert(sizeof(kMainUiCampaigns) / sizeof(kMainUiCampaigns[0]) == 14, "mainmenu campaign tiers");


void MainUiSettingsChanged() {
 g_mainUiConfigDirty=true;g_mainUiConfigSaveAt=GetTickCount()+400u;
}
static void MainUiSharedSettingsChanged(){g_settingsDirty=true;g_settingsSaveAt=GetTickCount()+400u;}
void MainUiSetEnabled(bool enabled) {
	g_optMainMenuUi = enabled;
	g_mainUiRequest.store(enabled ? 1 : 2, std::memory_order_release);
	MainUiSettingsChanged();
}
void MainUiUseNative() {
	g_mainUiRequest.store(2, std::memory_order_release);
}
static bool MainUiHomeMatches() {
	return g_mainUiHome && !g_hvPanelFaulted
		&& HudVguiPanelIdentity(g_mainUiHome) == g_mainUiIdentity
		&& HudVguiParent(g_mainUiHome) == g_mainUiParent && !g_hvPanelFaulted;
}
static void MainUiFriendsStop();
static int g_mainUiAddonsState=-1; // -1 unknown, 0 complete, 1 loading.
static DWORD g_mainUiAddonsReadAt=0;
static void MainUiAddonsStop(){g_mainUiAddonsState=-1;g_mainUiAddonsReadAt=0;}
void MainUiRestore() {
 MainUiFriendsStop();
 MainUiAddonsStop();
	if (!g_mainUiQuitting && g_mainUiOwned && MainUiHomeMatches()) {
		if (!HudVguiIsVisible(g_mainUiHome) && !g_hvPanelFaulted)
			HudVguiSetVisible(g_mainUiHome, true);
	}
	g_mainUiOwned = false;
	g_mainUiDraw = false;g_mainUiShortcuts.capture=-1;
	g_mainUiUnderlay.store(false, std::memory_order_release);
	g_mainUiInputReady.store(false, std::memory_order_release);
	if (g_menuVisible && g_mainUiMenuContext.load(std::memory_order_relaxed) && !MenuDiscoveryOwnsFocus(GetForegroundWindow())) g_menuParked = true;
	g_mainUiInputSeed = true;
	g_mainUiPressed = -1;
	MainUiEditorSuspendInput();
}
static void MainUiFindHome(unsigned int p, int depth, int* budget, unsigned int* found, int* hits) {
	if (!p || !budget || *budget <= 0 || g_hvPanelFaulted) return;
	if (depth > 6) return; // A deep unrelated branch does not invalidate a found homepage.
	--*budget;
	if (!HudVguiIsVisible(p) || g_hvPanelFaulted) return;
	// L4D360UI::MainMenu resource fieldName and retail RTTI verified. Never
	// match InGameMainMenu / BasePanel or hide the whole GameUI root.
	if (!_stricmp(HudVguiName(p), "MainMenu")) {
		*found = p;
		++*hits;
		return;
	}
	const int n = HudVguiChildCount(p);
	if (n < 0 || n > 256) { *budget = 0; return; }
	if (depth == 6) return; // Search scope is the top six visible levels, not widget internals.
	for (int i = 0; i < n && *budget > 0 && !g_hvPanelFaulted; ++i)
		MainUiFindHome(HudVguiChild(p, i), depth + 1, budget, found, hits);
}
static bool MainUiEffectiveVisible(unsigned int p) {
	for (int i = 0; i < 12 && p; ++i) {
		if (!HudVguiIsVisible(p) || g_hvPanelFaulted) return false;
		p = HudVguiParent(p);
	}
	return !g_hvPanelFaulted; // Remaining ancestors exceeded budget: treat as visible.
}
static bool MainUiIsHomeAncestor(unsigned int p) {
	unsigned int cur = g_mainUiHome;
	for (int i = 0; i < 12 && cur && !g_hvPanelFaulted; ++i) {
		if (cur == p) return true;
		cur = HudVguiParent(cur);
	}
	return false;
}
static bool MainUiIsHomeDescendant(unsigned int p) {
	// Popup children of the owned homepage disappear with their parent. They
	// are not independent dialogs that should block replacement of that home.
	for (int i = 0; i < 12 && p && !g_hvPanelFaulted; ++i) {
		if (p == g_mainUiHome) return true;
		p = HudVguiParent(p);
	}
	return false;
}
static bool MainUiScanPopups() {
	using CountFn = int(__thiscall*)(void*);
	using GetFn = unsigned int(__thiscall*)(void*, int);
	using VisibleFn = bool(__thiscall*)(void*, unsigned int);
	using ChildrenFn = int(__thiscall*)(void*, unsigned int);
	auto count = (CountFn)VGet(g_surf, 76); // Retail VGUI_Surface031 popup vector count.
	auto get = (GetFn)VGet(g_surf, 77);
	auto visible = (VisibleFn)VGet(g_ipanel, kIPanelIsVisible);
	// Retail VGUI_Panel009: getters 33/34 read keyboard/mouse flag bits
	// 0x10/0x08. Engine's FocusOverlayPanel constructor disables both.
	auto keyboard = (VisibleFn)VGet(g_ipanel, kIPanelIsKeyboardInputEnabled);
	auto mouse = (VisibleFn)VGet(g_ipanel, kIPanelIsMouseInputEnabled);
	auto children = (ChildrenFn)VGet(g_ipanel, kIPanelGetChildCount);
	if (!count || !get || !visible || !keyboard || !mouse || !children
		|| !IsExec((void*)count) || !IsExec((void*)get) || !IsExec((void*)visible)
		|| !IsExec((void*)keyboard) || !IsExec((void*)mouse) || !IsExec((void*)children)) return false;
	g_mainUiModal = false;
	g_mainUiModalName[0] = g_mainUiModalClass[0] = 0;
	g_mainUiModalKeyboard = g_mainUiModalMouse = false;
	g_mainUiModalChildren = 0;
	g_mainUiPopupChecked = 0;
	__try {
		const int total = count(g_surf);
		g_mainUiPopupTotal = total;
		// The list includes dormant dialogs; its size is not evidence of a modal.
		// Same sanity ceiling as the existing background probe. Every registered
		// entry gets a cheap visibility test; only visible ones need parent/name
		// checks. Cache validated methods once, not VirtualQuery per hidden entry.
		if (total < 0 || total > 4096) {
			strcpy_s(g_mainUiModalName, "invalid popup count");
			return false;
		}
		for (int i = total - 1; i >= 0 && !g_hvPanelFaulted; --i) {
			const unsigned int p = get(g_surf, i);
			++g_mainUiPopupChecked;
			if (!p || !visible(g_ipanel,p)) continue;
			if (MainUiIsHomeAncestor(p) || MainUiIsHomeDescendant(p)) continue;
			if (!MainUiEffectiveVisible(p)) continue;
			const bool hasKeyboard = keyboard(g_ipanel,p), hasMouse = mouse(g_ipanel,p);
			const int childCount = children(g_ipanel,p);
			if (childCount < 0 || childCount > 1024) return false;
			// Noninteractive leaf overlays do not own a dialog. Keep unknown
			// containers blocking: their descendants may still receive input.
			if (!hasKeyboard && !hasMouse && childCount == 0) continue;
			const char* name = HudVguiName(p);
			const char* cls = HudVguiClass(p);
			if (g_hvPanelFaulted) return false;
			if (strstr(name, "Tooltip") || strstr(name, "ToolTip")
				|| strstr(cls, "Tooltip") || strstr(cls, "ToolTip")) continue;
			g_mainUiModal = true;
			strncpy_s(g_mainUiModalName, name[0] ? name : cls, _TRUNCATE);
			strncpy_s(g_mainUiModalClass, cls, _TRUNCATE);
			g_mainUiModalKeyboard = hasKeyboard; g_mainUiModalMouse = hasMouse;
			g_mainUiModalChildren = childCount;
			break;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	return !g_hvPanelFaulted;
}
// Paint-owned four HFonts, re-glyphed in place on size/epoch changes. This
// avoids the shared in-game font pool's 44px / nearest-size ceiling without
// allocating a font for every resolution or changing other HUDs' budgets.
static bool g_mainUiFontValid[4]{},g_mainUiFontTried[4]{};
static bool MainUiResizeFont(int i,int tall) {
 const int weight=i==2?500:700, flags=kFontFlagAntiAlias|kFontFlagDropShadow;
 if(!g_mainUiFontTried[i]){g_mainUiFontTried[i]=true;g_mainUiFonts[i]=SurfMakeGameFontRaw(tall,weight,flags);return g_mainUiFonts[i]!=0;}
 if(!g_mainUiFonts[i])return false;
 using GlyphFn=bool(__thiscall*)(void*,unsigned long,const char*,int,int,int,int,int,int,int);
 auto glyph=(GlyphFn)VGet(g_surf,kVmtSurfSetFontGlyphSet);
 if(!glyph||!IsExec((void*)glyph))return false;
 __try{return SurfApplyGlyphFace(g_surf,glyph,g_mainUiFonts[i],tall,weight,flags);}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool MainUiEnsureFonts() {
 if(!g_surf||g_sktUiFontsHold)return false;
 const bool epochChanged=g_mainUiFontEpoch!=g_sktFontEpoch;
 const float a=(g_mainUiSw-48.f)/1040.f,b=(g_mainUiSh-48.f)/600.f;
 const float scale=g_mainUiTextAutoScale?(a<b?a:b):1.f;
 static const int px[]={44,22,14,30};bool ok=true,changed=false;
 for(int i=0;i<4;++i){int tall=(int)(px[i]*scale+.5f);tall=tall<12?12:tall>192?192:tall;tall=(tall+1)&~1;
  if(epochChanged||g_mainUiFontPx[i]!=tall){g_mainUiFontValid[i]=MainUiResizeFont(i,tall);g_mainUiFontPx[i]=tall;changed=true;}
  ok=ok&&g_mainUiFontValid[i];
 }
 g_mainUiFontEpoch=g_sktFontEpoch;if(changed)++g_mainUiTextRevision;
 return ok;
}
static void MainUiBeforePaint(int mode) {
	MenuDiscoveryPump();
	g_mainUiDraw = false;
	const bool wasContext = g_mainUiMenuContext.load(std::memory_order_relaxed);
	if (!g_optMainMenuUi && !g_mainUiBackgroundOnly.load(std::memory_order_relaxed) && !wasContext && !g_mainUiOwned) return;
	g_mainUiUnderlay.store(false, std::memory_order_release);
	++g_mainUiPaintCount; g_mainUiPaintMode = mode;
	g_mainUiConnected = g_engine && EngConnected();
	g_mainUiInGame = g_engine && EngInGame();
	g_mainUiLoading = g_engine && EngDrawingLoading();
	const bool context = (g_optMainMenuUi || g_mainUiBackgroundOnly.load(std::memory_order_relaxed)) && g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn()
		&& g_engine && !g_mainUiConnected && !g_mainUiInGame && !g_mainUiLoading;
	g_mainUiMenuContext.store(context, std::memory_order_release);
	if (!context) {
        g_mainUiBackgroundOnly.store(false,std::memory_order_relaxed);
		if(MainUiEditorActive()) MainUiEditorAbort();
		MainUiRestore();
		g_mainUiHome = 0; g_mainUiIdentity = 0; g_mainUiParent = 0;
		g_mainUiSearchAt = 0; g_mainUiPopupAt = 0;
		g_mainUiPanel=0; g_mainUiFlyout=-1; g_mainUiPressed=-1; g_mainUiNotice=0;
		g_mainUiHotkeySeed = true;
		if (wasContext) { g_mainUiNative = false; g_mainUiFault = false; MenuForceClose(); }
		g_mainUiEditorRequested=false;g_mainUiShortcuts.capture=-1;
		MainUiGate(!g_optMainMenuUi ? "disabled" : !SkeetoFeaturesOn() ? "policy" : !g_engine ? "engine" : g_mainUiLoading ? "loading" : "connected-or-in-game");
		return;
	}
	if (!(mode & kPaintUiPanels)) { MainUiGate("paint-mode"); return; }
	g_mainUiInputReady.store(false, std::memory_order_release);
    if(g_mainUiQuitting){g_mainUiDraw=g_mainUiOwned;MainUiGate("quitting");return;}
	if (!g_gameHwnd || !IsWindow(g_gameHwnd)) g_gameHwnd = FindGameWindow();
	const bool foreground = g_gameHwnd && GetForegroundWindow() == g_gameHwnd;
	if (!foreground) { g_mainUiHotkeySeed=true;g_mainUiInputSeed=true;g_mainUiPressed=-1;MainUiEditorSuspendInput(); }
	if(foreground)MainUiShortcutsPump();
	const bool f8 = foreground && g_mainUiShortcuts.capture<0 && !MainUiEditorTextActive() && g_mainUiShortcuts.nativeKey && (GetAsyncKeyState(g_mainUiShortcuts.nativeKey) & 0x8000) != 0;
	const bool f9 = foreground && g_mainUiShortcuts.capture<0 && !MainUiEditorTextActive() && g_mainUiShortcuts.homeKey && (GetAsyncKeyState(g_mainUiShortcuts.homeKey) & 0x8000) != 0;
	const bool editKey=foreground&&g_mainUiShortcuts.capture<0&&!MainUiEditorTextActive()&&g_mainUiShortcuts.editorKey&&(GetAsyncKeyState(g_mainUiShortcuts.editorKey)&0x8000)!=0;
	const bool console = BackgroundConsoleOpen();
    if(g_mainUiBackgroundOnly.load(std::memory_order_relaxed)&&foreground&&!console){
        const bool esc=(GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0;
        if(esc&&!g_mainUiBackgroundEsc){g_mainUiBackgroundOnly.store(false,std::memory_order_relaxed);g_mainUiRequest.store(1,std::memory_order_release);EngClientCmdUnrestricted("gameui_activate");}
        g_mainUiBackgroundEsc=esc;
    }

	if (!g_mainUiHotkeySeed) {
		if (f8 && !g_mainUiF8 && !console) MainUiShortcutRequest(0);
		if (f9 && !g_mainUiF9 && !console) MainUiShortcutRequest(1);
        if(editKey&&!g_mainUiEditorKeyDown&&!console)MainUiShortcutRequest(2);
	}
	g_mainUiHotkeySeed = !foreground; g_mainUiF8 = f8; g_mainUiF9 = f9;g_mainUiEditorKeyDown=editKey;
	// Suspend before the standard Steam overlay chord can produce click-through
	// user actions. Remain suspended until explicitly resumed by a configured key or command.
	if (foreground && !MainUiEditorActive() && !MainUiEditorTextActive() && (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState(VK_TAB) & 0x8000)) MainUiUseNative();
	const int request = foreground ? g_mainUiRequest.exchange(0, std::memory_order_acq_rel) : 0;
	if (request) {
		g_mainUiNative = request == 2;
        if(request==2)g_mainUiBackgroundOnly.store(false,std::memory_order_relaxed);
        if(request==4){if(MainUiEditorActive())MainUiEditorAbort();MenuForceClose();g_mainUiBackgroundEsc=(GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0;}
		g_mainUiFlyout=-1; g_mainUiPressed=-1; g_mainUiInputSeed = true;
		if (request == 2) { if(MainUiEditorActive())MainUiEditorAbort(); MenuForceClose(); }
		if(request==3)g_mainUiEditorRequested=true;
        if(request==5&&MainUiEditorActive())MainUiEditorBack();
		if (request == 1 || request==3) { g_mainUiFault = false; g_mainUiSearchAt = 0; g_mainUiPopupAt = 0; }
	}
	if ((!g_mainUiBackgroundOnly.load(std::memory_order_relaxed)&&g_mainUiNative) || (!EngGameUiVisible()&&(foreground||!g_mainUiOwned))) {
		MainUiGate(g_mainUiNative ? "native" : "gameui-hidden"); MainUiRestore(); return;
	}
	if (g_mainUiFault || g_hvPanelFaulted) { MainUiGate("panel-fault"); MainUiRestore(); return; }
	if (!MenuEnsureSurf() || !HudVguiReady()) { MainUiGate("surface-or-ipanel"); MainUiRestore(); return; }
	if (!SurfEnsureDrawingFns()) { MainUiGate("drawing-api"); MainUiRestore(); return; }
	const DWORD now = GetTickCount();
	if (g_mainUiHome && !MainUiHomeMatches()) {
		g_mainUiOwned = false; g_mainUiHome = 0; g_mainUiSearchAt = 0;
	}
	if (!g_mainUiHome) {
		if (g_mainUiSearchAt && (LONG)(now - g_mainUiSearchAt) < 0) return;
		static DWORD firstDiscoveryAt=0;if(!firstDiscoveryAt)firstDiscoveryAt=now;g_mainUiSearchAt=now+((DWORD)(now-firstDiscoveryAt)<2000u?100u:500u);
		int budget = 192, hits = 0;
		unsigned int found = 0;
		g_mainUiSearchRoot = HudVguiEnginePanel(1);
		MainUiFindHome(g_mainUiSearchRoot, 0, &budget, &found, &hits);
		g_mainUiSearchVisited = 192 - budget; g_mainUiSearchHits = hits;
		if (hits != 1 || !found || !budget || g_hvPanelFaulted) {
			MainUiGate(g_hvPanelFaulted ? "panel-fault" : !g_mainUiSearchRoot ? "no-gameui-root" : !budget ? "search-budget" : hits > 1 ? "ambiguous-home" : "home-not-found"); return;
		}
		g_mainUiHome = found;
		g_mainUiIdentity = HudVguiPanelIdentity(found);
		g_mainUiParent = HudVguiParent(found);
		if (!g_mainUiIdentity || g_hvPanelFaulted) { g_mainUiHome = 0; MainUiGate("home-identity"); return; }
		void** layerSlot=nullptr;uintptr_t layerPaint=0;
		BackgroundLocateGameUiPaint(GetModuleHandleA("gameui.dll"),&layerSlot,&layerPaint);
	}
	if (!g_mainUiPopupAt || (LONG)(now - g_mainUiPopupAt) >= 0) {
		g_mainUiPopupAt = now + 100u;
		if (!MainUiScanPopups()) { g_mainUiFault = true; MainUiGate("popup-api"); MainUiRestore(); return; }
	}
	const bool blocked = console || g_mainUiModal || !foreground;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 640 || sh < 360) { MainUiGate("screen-size"); MainUiRestore(); return; }
	if (sw != g_mainUiSw || sh != g_mainUiSh) {
		g_mainUiInputSeed = true; g_mainUiPressed = -1;
		g_mainUiSw = sw; g_mainUiSh = sh;
	}
	if (!MainUiEnsureFonts()) { MainUiGate("fonts"); MainUiRestore(); return; }
	const bool visible = HudVguiIsVisible(g_mainUiHome);
	if (g_hvPanelFaulted) { g_mainUiFault = true; MainUiRestore(); return; }
	if (!visible && !g_mainUiOwned) { MainUiGate("home-hidden"); return; } // Native manager has not opened home yet.
	if (visible) {
		HudVguiSetVisible(g_mainUiHome, false);
		const bool stillVisible = HudVguiIsVisible(g_mainUiHome);
		if (g_hvPanelFaulted) { g_mainUiFault = true; MainUiRestore(); return; }
		if (stillVisible) { MainUiGate("home-hide-rejected"); MainUiRestore(); return; }
		g_mainUiOwned = true;
		++g_mainUiHideCount;
	}
	g_mainUiDraw = g_mainUiOwned;
	g_mainUiUnderlay.store(g_mainUiDraw && (console || g_mainUiModal), std::memory_order_release);
	if (blocked) { g_mainUiInputSeed=true; g_mainUiPressed=-1; MainUiEditorSuspendInput(); }
	MainUiGate(!foreground ? "focus-input-paused" : g_mainUiUnderlay ? (console ? "console-underlay" : "popup-underlay") : g_mainUiDraw ? "ready" : "home-not-owned");
	g_mainUiInputReady.store(g_mainUiDraw && !blocked, std::memory_order_release);
    if(g_mainUiEditorRequested && g_mainUiDraw && !blocked){g_mainUiEditorRequested=false;MainUiEditorBegin();}
}
COLORREF MainUiAccentColor() {
	static const COLORREF colors[] = {RGB(255,199,86),RGB(105,222,235),RGB(137,224,175),RGB(223,164,245),RGB(255,153,125),RGB(238,240,245)};
	return colors[g_mainUiAccent >= 0 && g_mainUiAccent < 6 ? g_mainUiAccent : 0];
}
COLORREF MainUiBackdropColor(COLORREF accent){return g_mainUiBackdropFollow?RGB(GetRValue(accent)/4,GetGValue(accent)/4,GetBValue(accent)/4):(COLORREF)g_mainUiBackdropRgb;}
static void MainUiOpenSettings(int page) {
	if (!g_menuVisible) MenuToggle();
	if (!g_menuVisible) return;
	g_menuPage = page; g_menuSub = 0; g_menuPagePrev = -1;
	MenuMarkDirty();
	g_mainUiInputSeed = true;
}
struct MainUiMode { const char* id; UiTextEntry title; bool solo; const char* team; };
static const MainUiMode kMainUiModes[] = {
	{"coop",{UiId::MainUiModeCoop,L"战役"},true,nullptr},
	{"realism",{UiId::MainUiModeRealism,L"写实"},true,nullptr},
	{"versus",{UiId::MainUiModeVersus,L"对抗"},false,"teamversus"},
	{"mutation12",{UiId::MainUiModeRealismVersus,L"写实对抗"},false,"teammutation12"},
	{"survival",{UiId::MainUiModeSurvival,L"生存"},true,nullptr},
	{"mutation15",{UiId::MainUiModeSurvivalVersus,L"生存对抗"},false,"teammutation15"},
	{"scavenge",{UiId::MainUiModeScavenge,L"清道夫"},false,"teamscavenge"},
	{nullptr,{UiId::MainUiModeMutation,L"突变"},false,nullptr},
};
static bool MainUiFriendHitAllowed(int);
static void MainUiFriendsNext(int);
struct MainUiFlyItem { UiTextEntry title; const char* command; const char* mode; bool console = false; int quickLoadoutMapId = 0; };
static int MainUiFlyoutItems(MainUiFlyItem* items) {

	if (!items) return 0;
    if(g_mainUiFlyout==14){
        for(int i=0;i<14;++i)items[i]={kMainUiCampaigns[i].name,kMainUiCampaigns[i].map,nullptr,true};
        return 14;
    }
	if (g_mainUiFlyout >= 0 && g_mainUiFlyout < 7) {
		const auto& mode = kMainUiModes[g_mainUiFlyout];
		items[0]={{UiId::MainUiQuickMatch,L"快速匹配"},"QuickMatch_",mode.id};
		items[1]={{UiId::MainUiCustomMatch,L"联机游戏"},"CustomMatch_",mode.id};
		items[2]={{UiId::MainUiFriendsMatch,L"与好友游戏"},"FriendsMatch_",mode.id};
		items[3]={{UiId::MainUiGroupServer,L"Steam 组服务器"},"GroupServer_",mode.id};
		int n=4;
		if (mode.solo) items[n++]={{UiId::MainUiSoloMode,L"单人游戏"},"SoloPlay_",mode.id};
		if (mode.team) items[n++]={{UiId::MainUiTeamMatch,L"团队游戏"},"FriendsMatch_",mode.team};
		if (g_mainUiFlyout == 4) items[n++]={{UiId::MainUiLeaderboards,L"生还者榜单"},"Leaderboards_survival",nullptr};
		return n;
	}
	static const MainUiFlyItem mutation[] = {
		{{UiId::MainUiChooseMutation,L"选择突变模式"},"ChooseChallengeMode",nullptr},
		{{UiId::MainUiCurrentMutation,L"游玩当前突变"},nullptr,nullptr},
		{{UiId::MainUiMutationSpecialDelivery,L"特感速递"},"SoloPlay_community1",nullptr},
		{{UiId::MainUiMutationHardEight,L"绝境求生"},"SoloPlay_mutation4",nullptr},
		{{UiId::MainUiMutationLoneGunman,L"孤胆枪手"},"SoloPlay_mutation17",nullptr},
	};
	static const MainUiFlyItem options[] = {
		{{UiId::MainUiVideo,L"视频设置"},"Video",nullptr},
		{{UiId::MainUiAudio,L"音频设置"},"Audio",nullptr},
		{{UiId::MainUiKeyboardMouse,L"键盘 / 鼠标"},"KeyboardMouse",nullptr},
		{{UiId::MainUiMultiplayer,L"多人游戏设置"},"MultiplayerSettings",nullptr},
		{{UiId::MainUiSteamController,L"Steam 控制器"},"SteamController",nullptr},
		{{UiId::MainUiCloud,L"Steam 云同步"},"CloudSettings",nullptr},
	};
	static const MainUiFlyItem extras[] = {
		{{UiId::MainUiCommentary,L"开发者解说"},"DeveloperCommentary",nullptr},
		{{UiId::MainUiCredits,L"制作人员"},"Credits",nullptr},
	};
	static const MainUiFlyItem tests[] = {
		{{UiId::MainUiTumtara,L"TUMTARA"},"z_difficulty Impossible; map tumtara",nullptr,true,1},
		{{UiId::MainUiTumtaraL4d1,L"TUMTARA (L4D1)"},"z_difficulty Impossible; map tumtara_l4d1",nullptr,true,2},
		{{UiId::MainUiRange,L"Gun Range"},"z_difficulty Impossible; map range_whitaker",nullptr,true,3},
		{{UiId::MainUiRangeL4d1,L"Gun Range (L4D1)"},"z_difficulty Impossible; map range_whitaker_l4d1",nullptr,true,4},
		{{UiId::MainUiCodmRange,L"CODM Range"},"z_difficulty Impossible; map range",nullptr,true,5},
		{{UiId::MainUiTrainingDay,L"终极特感训练（白天）"},"z_difficulty Impossible; map tgxl",nullptr,true,6},
		{{UiId::MainUiTrainingNight,L"终极特感训练（夜晚）"},"z_difficulty Impossible; map tgxl_night",nullptr,true,7},
		{{UiId::MainUiHstm,L"HSTM"},"z_difficulty Impossible; map tankskeeting",nullptr,true,8},
		{{UiId::MainUiMaldives,L"马尔代夫 >"},nullptr,nullptr,true},
	};
	static const MainUiFlyItem maldives[] = {
		{{UiId::MainUiSeaSunset,L"海  黄昏"},"z_difficulty Impossible; map 0resort_sea_sunset",nullptr,true,9},
		{{UiId::MainUiSeaNight,L"海  夜晚"},"z_difficulty Impossible; map 0resort_sea_night",nullptr,true,10},
		{{UiId::MainUiSeaDay,L"海  白天"},"z_difficulty Impossible; map 0resort_sea_day",nullptr,true,11},
		{{UiId::MainUiBeachDay,L"沙滩  白天"},"z_difficulty Impossible; map 0resort_beach_day",nullptr,true,12},
		{{UiId::MainUiBeachNight,L"沙滩  夜晚"},"z_difficulty Impossible; map 0resort_beach_night",nullptr,true,13},
		{{UiId::MainUiBeachSunset,L"沙滩  黄昏"},"z_difficulty Impossible; map 0resort_beach_sunset",nullptr,true,14},
		{{UiId::MainUiBackTests,L"< 返回测试图"},nullptr,nullptr,true},
	};
	if (g_mainUiFlyout==10 || g_mainUiFlyout==11) {
		const auto* source=g_mainUiFlyout==10 ? tests : maldives;
		const int n=g_mainUiFlyout==10 ? 9 : 7;
		for (int i=0;i<n;++i) items[i]=source[i];
		return n;
	}
	const MainUiFlyItem* source = g_mainUiFlyout==7 ? mutation : g_mainUiFlyout==8 ? options : g_mainUiFlyout==9 ? extras : nullptr;
	const int n = g_mainUiFlyout==7 ? 5 : g_mainUiFlyout==8 ? 6 : g_mainUiFlyout==9 ? 2 : 0;
	for (int i=0;i<n;++i) items[i]=source[i];
	return n;
}
bool MainUiOpenNative(const char* command) {
	// Click/Enter edge on Paint thread, never a per-frame command or a worker call.
	// VGUI_Panel009::GetPanel(55) checks the module and returns the primary Panel.
	// Retail MainMenu::OnCommand is primary-vtable slot 96 (thiscall, ret 4).
	using GetPanelFn = void*(__thiscall*)(void*,unsigned int,const char*);
	using CommandFn = void(__thiscall*)(void*,const char*);
	static HMODULE checkedModule = nullptr;
	static uintptr_t expectedCommand = 0;
	HMODULE module = GetModuleHandleA("gameui.dll");
	if (!module || !command || !command[0] || !MainUiHomeMatches()) { g_mainUiNotice=1; return false; }
	if (module != checkedModule) {
		checkedModule=module;
		// Unique retail command dispatcher, verified against the current x86 DLL.
		expectedCommand=FindPat("gameui.dll", "55 8B EC 81 EC CC 01 00 00 A1 ? ? ? ? 33 C5 89 45 FC 53 8B 5D 08 56 57 8B F1 89 9D 68 FE FF FF");
	}
	auto getPanel=(GetPanelFn)VGet(g_ipanel,55);
	if (!expectedCommand || !getPanel || !IsExec((void*)getPanel)) { g_mainUiNotice=1; return false; }
	__try {
		void* panel=getPanel(g_ipanel,g_mainUiHome,"GameUI");
		auto onCommand=panel ? (CommandFn)VGet(panel,96) : nullptr;
		if (!onCommand || (uintptr_t)onCommand!=expectedCommand || !IsExec((void*)onCommand)) {
			g_mainUiNotice=1; return false;
		}
		// Restore the parent for native dialog close/focus handling. This is a
		// temporary handoff, not F8/native mode: the custom home resumes itself.
		MainUiRestore();
		g_mainUiNative=false; g_mainUiFlyout=-1;
		strncpy_s(g_mainUiLastCommand,command,_TRUNCATE);
		onCommand(panel,command);
		// This action opens Steam's binding overlay rather than a VGUI dialog.
		// Its active state is not exposed by our current input gate.
		if (!_stricmp(command,"SteamController")) g_mainUiNative=true;
		g_mainUiPopupAt=0; g_mainUiInputSeed=true; g_mainUiNotice=0;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_mainUiFault=true; g_mainUiNotice=1; MainUiGate("native-command-fault"); MainUiRestore(); return false;
	}
}

// One explicit click on Paint; names narrow the search, exact dispatcher
// identity is required before calling the retail FoundGames Panel slot 96.
static void MainUiFindLobbySource(unsigned int p,int depth,int* budget,unsigned int* found,int* hits){
 if(!p||*budget<=0||depth>6||g_hvPanelFaulted)return;--*budget;
 if(!HudVguiIsVisible(p)||g_hvPanelFaulted)return;
 const char* name=HudVguiName(p);
 if(!_stricmp(name,"FoundGames")){*found=p;++*hits;return;}
 if(!_stricmp(name,"MainMenu"))return;
 int n=HudVguiChildCount(p);if(n<0||n>256){*budget=0;return;}
 for(int i=0;i<n&&*budget>0&&!g_hvPanelFaulted;++i)MainUiFindLobbySource(HudVguiChild(p,i),depth+1,budget,found,hits);
}
static bool MainUiOpenLobby(const char* mode="coop"){
 static HMODULE checked=nullptr;static uintptr_t expected=0;
 HMODULE module=GetModuleHandleA("gameui.dll");
 if(!module){g_mainUiNotice=1;return false;}
 if(module!=checked){checked=module;expected=FindPat("gameui.dll","55 8B EC 83 EC 4C A1 ? ? ? ? 33 C5 89 45 FC 53 8B 5D 08 56 57 68 ? ? ? ? 53 8B F1 E8 ? ? ? ? 83 C4 08 85 C0");}
 if(!expected){g_mainUiNotice=1;return false;}
 char open[80]{};snprintf(open,sizeof(open),"FriendsMatch_%s",mode);
 if(!MainUiOpenNative(open))return false;
 int budget=192,hits=0;unsigned int found=0;
 MainUiFindLobbySource(HudVguiEnginePanel(1),0,&budget,&found,&hits);
 if(!found||hits!=1||!budget||g_hvPanelFaulted){g_mainUiNotice=1;return false;}
 using GetPanelFn=void*(__thiscall*)(void*,unsigned int,const char*);
 using CommandFn=void(__thiscall*)(void*,const char*);
 auto getPanel=(GetPanelFn)VGet(g_ipanel,55);
 if(!getPanel||!IsExec((void*)getPanel)){g_mainUiNotice=1;return false;}
 __try{void* panel=getPanel(g_ipanel,found,"GameUI");auto command=panel?(CommandFn)VGet(panel,96):nullptr;
  if(!command||(uintptr_t)command!=expected||!IsExec((void*)command)){g_mainUiNotice=1;return false;}
  command(panel,"CreateGame");snprintf(g_mainUiLastCommand,sizeof(g_mainUiLastCommand),"FriendsMatch_%s / CreateGame",mode);g_mainUiPopupAt=0;g_mainUiInputSeed=true;return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){g_mainUiFault=true;g_mainUiNotice=1;MainUiRestore();return false;}
}
#include "skeeto_mainui_native.h"
// Match UI keeps its own difficulty dropdown; z_difficulty before Open is often
// overwritten when the player confirms. Reapply for a local listen-host start.
static int g_mainUiExpertPending = 0;
void MainUiPushExpertDifficulty() {
	EngClientCmdUnrestricted("z_difficulty Impossible");
	CvarWriteValue("z_difficulty", "Impossible");
	g_mainUiExpertPending = 2;
}
void MainUiClearExpertPending() {
	g_mainUiExpertPending = 0;
}
static void MainUiConsumeExpertPending() {
	if (g_mainUiExpertPending <= 0) return;
	if (!ListenIsHost()) {
		g_mainUiExpertPending = 0;
		return;
	}
	EngClientCmdUnrestricted("z_difficulty Impossible");
	CvarWriteValue("z_difficulty", "Impossible");
	--g_mainUiExpertPending;
}
static std::atomic<int> g_mainUiQuickTestLoadoutState{ 0 };
static std::atomic<DWORD> g_mainUiQuickTestLoadoutArmedAt{ 0 };
static const char* MainUiQuickTestMapName(int id) {
	switch (id) {
	case 1: return "tumtara";
	case 2: return "tumtara_l4d1";
	case 3: return "range_whitaker";
	case 4: return "range_whitaker_l4d1";
	case 5: return "range";
	case 6: return "tgxl_day";
	case 7: return "tgxl_night";
	case 8: return "tankskeeting";
	case 9: return "0resort_sea_sunset";
	case 10: return "0resort_sea_night";
	case 11: return "0resort_sea_day";
	case 12: return "0resort_beach_day";
	case 13: return "0resort_beach_night";
	case 14: return "0resort_beach_sunset";
	default: return nullptr;
	}
}
static void MainUiQuickTestLoadoutArm(int mapId) {
	if (!MainUiQuickTestMapName(mapId)) return;
	g_mainUiQuickTestLoadoutArmedAt.store(GetTickCount(), std::memory_order_relaxed);
	g_mainUiQuickTestLoadoutState.store(mapId, std::memory_order_release);
}
static void MainUiQuickTestLoadoutLevelInit(const char* mapName) {
	int state = g_mainUiQuickTestLoadoutState.load(std::memory_order_acquire);
	if (!state) return;
	const int mapId = state < 0 ? -state : state;
	const char* expected = MainUiQuickTestMapName(mapId);
	if (!ListenIsHost() || !mapName || !expected || _stricmp(mapName, expected) != 0) {
		g_mainUiQuickTestLoadoutState.compare_exchange_strong(state, 0, std::memory_order_acq_rel);
		return;
	}
	if (state > 0)
		g_mainUiQuickTestLoadoutState.compare_exchange_strong(state, -state, std::memory_order_acq_rel);
}
static void MainUiQuickTestLoadoutPump() {
	int state = g_mainUiQuickTestLoadoutState.load(std::memory_order_acquire);
	if (!state) return;
	if ((DWORD)(GetTickCount() - g_mainUiQuickTestLoadoutArmedAt.load(std::memory_order_relaxed)) >= 300000u) {
		g_mainUiQuickTestLoadoutState.compare_exchange_strong(state, 0, std::memory_order_acq_rel);
		return;
	}
	if (state > 0) return; // Wait for LevelInit to confirm the selected test map.
	if (!ListenIsHost()) {
		g_mainUiQuickTestLoadoutState.compare_exchange_strong(state, 0, std::memory_order_acq_rel);
		return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)
		|| g_dbgLifeState.load(std::memory_order_relaxed) != 0
		|| g_dbgLocalTeam.load(std::memory_order_relaxed) != 2
		|| g_dbgObsMode.load(std::memory_order_relaxed) != 0)
		return;
	if (!g_mainUiQuickTestLoadoutState.compare_exchange_strong(state, 0, std::memory_order_acq_rel))
		return;
	// The local test-map host gets one kit; laser attaches to the SMG.
	EngClientCmdUnrestricted("sv_cheats 1; give knife; give smg_silenced; slot1; upgrade_add LASER_SIGHT; give first_aid_kit; give pain_pills; give molotov");
}
static void MainUiPlayCurrentMutation(){
 // Retail PlayChallenge reads this archived ConVar. Copy on click only.
 char mode[48]{};bool valid=false;
 __try{const char* value=SktCvarReadCString(CvarFind("ui_mainmenu_challenge"));if(value){size_t n=strnlen_s(value,sizeof(mode));valid=n>0&&n<sizeof(mode);for(size_t i=0;i<n&&valid;++i)valid=(value[i]>='a'&&value[i]<='z')||(value[i]>='A'&&value[i]<='Z')||(value[i]>='0'&&value[i]<='9')||value[i]=='_';if(valid)memcpy(mode,value,n);}}
 __except(EXCEPTION_EXECUTE_HANDLER){valid=false;}
 if(!valid){MainUiOpenNative("ChooseChallengeMode");return;}
 char command[64]{};snprintf(command,sizeof(command),"SoloPlay_%s",mode);
	MainUiClearExpertPending();MainUiOpenNative(command);
}
struct MainUiNativeVolumeState {int percent=0,sent=-1;DWORD readAt=0,sendAt=0;bool available=false;};
static MainUiNativeVolumeState g_mainUiNativeVolumes[2]{};
static int* MainUiNativeVolumeValue(int action) {
 if(action<584||action>585)return nullptr;auto& state=g_mainUiNativeVolumes[action-584];DWORD now=GetTickCount();
 if(!state.readAt||(DWORD)(now-state.readAt)>=250u){state.readAt=now;float v=0;void* var=CvarFind(action==584?"volume":"snd_musicvolume");state.available=var&&CvarReadPair(var,nullptr,&v)&&_finite(v);if(state.available){if(v<0)v=0;if(v>1)v=1;state.percent=(int)(v*100.f+.5f);state.sent=state.percent;}}
 return state.available?&state.percent:nullptr;
}
static void MainUiNativeVolumeSet(int action,int percent,bool force=false) {
 if(!MainUiNativeVolumeValue(action))return;auto& state=g_mainUiNativeVolumes[action-584];if(percent<0)percent=0;if(percent>100)percent=100;state.percent=percent;DWORD now=GetTickCount();state.readAt=now;
 if(state.sent==percent||(!force&&state.sendAt&&(DWORD)(now-state.sendAt)<50u))return;
 char cmd[96]{};snprintf(cmd,sizeof(cmd),"%s %.2f",action==584?"volume":"snd_musicvolume",percent/100.0);EngClientCmd(cmd);state.sent=percent;state.sendAt=now;
}
static int* MainUiSliderValue(int action) {
	if(action==584||action==585)return MainUiNativeVolumeValue(action);
	if (action==500) return &g_backgroundVolume;
	if (action>=501 && action<=516) return SoundVolumePercentPtr(action-501);
	if (action==517) return &g_optSfxVol;
	if (action==518) return SafeMusicVolumePtr();
	if (action==519) return &g_mainUiBackdrop;
	return nullptr;
}
static int MainUiSliderStep(int action) {
	if (action == 519) return 5; // panel backdrop opacity, not volume
	if (MainUiSliderValue(action)) return g_optClientSoundVolStep; // Main UI volumes default 1%
	return 5;
}
static void MainUiSetSlider(int action,int percent) {
 if(action==584||action==585){MainUiNativeVolumeSet(action,percent);return;}
	int* value=MainUiSliderValue(action);
	if (!value) return;
	if (percent<0) percent=0;
	if (percent>100) percent=100;
	if (*value==percent) return;
	*value=percent;
	if (action==500) {
		SkeetoBackgroundSetVolume(percent);
		if (g_backgroundVolumeVar) CvarPokeFloatValue(g_backgroundVolumeVar,(float)percent);
	} else if (action!=519) AudioMixerPushConVars();
	if(action==519)MainUiSettingsChanged();else MainUiSharedSettingsChanged();
}
static void MainUiDragSlider(int action,int x,bool final=false) {
	for (int i=0;i<g_mainUiButtonCount;++i) {
		const auto& b=g_mainUiButtons[i];
		if (b.action!=action || b.x1<=b.x0) continue;
		int percent=MulDiv(x-b.x0,100,b.x1-b.x0);
		const int step=MainUiSliderStep(action);
		if (step>0) percent=((percent+step/2)/step)*step;
		if(action==584||action==585)MainUiNativeVolumeSet(action,percent,final);else MainUiSetSlider(action,percent);
		return;
	}
}
static void MainUiSelectPanel(int panel) {
	g_mainUiPanel=panel;g_mainUiShortcuts.capture=-1;g_mainUiFlyout=-1;
	g_mainUiPressed=-1; g_mainUiFocus=panel ? 13 : 100;
	if (panel==3) {
		// Same bounded Steam-stat refresh as the existing explicit menu action.
		// No periodic refresh or file work in the homepage's Paint loop.
		if (!g_mainUiCareerReadAt || (LONG)(GetTickCount()-g_mainUiCareerReadAt)>=2000) {
			CareerArchiveRefresh(); g_mainUiCareerReadAt=GetTickCount();
		}
	}
}
void MainUiDispatch(int action) {
	if (!g_mainUiDraw || !g_mainUiInputReady.load(std::memory_order_relaxed)) return;
	if(MainUiEditorActive()){MainUiEditorAction(action);return;}
 if(action>=10000&&action<50000&&MainUiFriendHitAllowed(action)){int row=(action-10000)%32;if(row==31){MainUiFriendsNext((action-10000)/32);g_mainUiPressed=-1;}else MainUiOpenNative("FriendsMatch_");return;}

	if(g_mainUiFlyout==12&&!g_mainUiResolving&&MainUiCustomDispatch(action))return;
	if(!g_mainUiResolving && MainUiLayoutDispatch(action))return;
	if(action==208){MainUiEditorBegin();return;}
	if(MainUiHubDispatch(action))return;
	if (action>=100 && action<108) {
		const int fly=action-100;
		g_mainUiFlyout=g_mainUiFlyout==fly ? -1 : fly;
		g_mainUiFlyAnchor=action; g_mainUiPressed=-1; g_mainUiFocus=g_mainUiFlyout<0 ? action : 300; return;
	}
	if (action>=300 && action<316) {
		MainUiFlyItem items[16]{};
		const int n=MainUiFlyoutItems(items),index=action-300;
		if (index>=n) return;
        if(g_mainUiFlyout==7&&index==1){MainUiPlayCurrentMutation();return;}
		if(g_mainUiFlyout==14){
			// Official quick entry: Expert + coop.
            char command[128]{};snprintf(command,sizeof(command),"z_difficulty Impossible; map %s coop",items[index].command);
            MainUiRestore();g_mainUiFlyout=-1;EngClientCmdUnrestricted(command);return;
        }
        if (items[index].console) {
			if (!items[index].command) {
				g_mainUiFlyout=g_mainUiFlyout==10 ? 11 : 10;
				g_mainUiPressed=-1; g_mainUiFocus=300; return;
			}
			if (items[index].quickLoadoutMapId)
				MainUiQuickTestLoadoutArm(items[index].quickLoadoutMapId);
			MainUiRestore(); g_mainUiFlyout=-1;
			EngClientCmdUnrestricted(items[index].command); return;
		}
		char command[64]{};
		snprintf(command,sizeof(command),"%s%s",items[index].command,items[index].mode ? items[index].mode : "");
		// Match entries push Expert. SoloPlay keeps the native difficulty selection.
		if (items[index].command && !_strnicmp(items[index].command, "SoloPlay", 8))
			MainUiClearExpertPending();
		else if (items[index].command && (!_strnicmp(items[index].command, "FriendsMatch", 12)
			|| !_strnicmp(items[index].command, "CustomMatch", 11)
			|| !_strnicmp(items[index].command, "QuickMatch", 10)))
			MainUiPushExpertDifficulty();
		MainUiOpenNative(command); return;
	}
	switch (action) {
	case 220:g_mainUiFlyout=g_mainUiFlyout==14?-1:14;g_mainUiFlyAnchor=action;g_mainUiPressed=-1;g_mainUiFocus=g_mainUiFlyout<0?action:300;break;
	case 0: MainUiOpenLobbyPreset("coop - - Impossible friends listen");break;
	case 1: MainUiOpenNative("OpenServerBrowser"); break;
	case 2: g_mainUiFlyout=-1; MainUiOpenSettings(0); break;
	case 3: MainUiSelectPanel(1); break;
	case 4: MainUiRestore(); g_mainUiNative=true; g_mainUiFlyout=-1; break;
	case 5:
        if(g_mainUiConfigDirty){g_mainUiConfigSaveAt=GetTickCount();MainUiConfigPersistPump();}
        g_mainUiQuitting=true;g_mainUiInputReady.store(false,std::memory_order_release);g_mainUiPressed=-1; EngClientCmdUnrestricted("quit"); break;
	case 8: MainUiSelectPanel(4); break;
	case 11: MainUiSelectPanel(2); break;
	case 12: MainUiSelectPanel(3); break;
	case 13: g_mainUiFlyout=-1;MainUiSelectPanel(0); break;
	case 14: EngClientCmdUnrestricted("skeeto_background_toggle"); break;
	case 15: EngClientCmdUnrestricted("skeeto_background_next"); break;
	case 16: g_backgroundFit=CycleWrap(g_backgroundFit,-1,SKEETO_BG_STRETCH); SkeetoBackgroundSetFit(g_backgroundFit); MainUiSharedSettingsChanged(); break;
	case 17:
		g_optBackgroundRandomStart=!g_optBackgroundRandomStart;
		if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) SkeetoBackgroundSetRandomStart(g_optBackgroundRandomStart);
		MainUiSharedSettingsChanged(); break;
	case 18:
		g_optBackgroundMp4Advance=CycleWrap(g_optBackgroundMp4Advance,SKEETO_BG_MP4_LOOP,SKEETO_BG_MP4_RANDOM);
		if (g_backgroundCoreInitialized.load(std::memory_order_acquire))
			SkeetoBackgroundSetMp4Advance(g_optBackgroundMp4Advance);
		MainUiSharedSettingsChanged(); break;
	case 19: g_optClientSoundVolume=!g_optClientSoundVolume; AudioMixerPushConVars(); MainUiSharedSettingsChanged(); break;
	case 20: g_mainUiPressed=-1; g_mainUiVolumePage=(g_mainUiVolumePage+2)%3; break;
	case 21: g_mainUiPressed=-1; g_mainUiVolumePage=(g_mainUiVolumePage+1)%3; break;
	case 23: g_mainUiAccent=(g_mainUiAccent+1)%6; MainUiSettingsChanged(); break;
    case 588:g_mainUiShortcuts.fixed=!g_mainUiShortcuts.fixed;MainUiInvalidateBindings();g_mainUiHotkeySeed=true;MainUiSettingsChanged();break;
    case 586:g_mainUiBackdropFollow=!g_mainUiBackdropFollow;MainUiSettingsChanged();break;
    case 587:{int at=-1;for(int i=0;i<12;++i)if(g_mainUiBackdropRgb==(int)MainUiSlotColor(i))at=i;g_mainUiBackdropRgb=at==11?0:(int)MainUiSlotColor(at+1);MainUiSettingsChanged();break;}
	case 540:case 541:case 542:g_mainUiSettingsPage=action-540;g_mainUiShortcuts.capture=-1;break;
    case 530:g_mainUiShowHints=!g_mainUiShowHints;MainUiSettingsChanged();break;
    case 531:g_mainUiShowVersion=!g_mainUiShowVersion;MainUiSettingsChanged();break;
    case 532:g_mainUiShowGameName=!g_mainUiShowGameName;MainUiSettingsChanged();break;
    case 533:case 534:case 535:if(!g_mainUiShortcuts.fixed)MainUiStartKeyCapture(action-533, g_mainUiInputSeed, g_mainUiPressed);break;
    case 580:g_mainUiTextAutoScale=!g_mainUiTextAutoScale;MainUiSettingsChanged();break;
    case 581:g_mainUiShowLogo=!g_mainUiShowLogo;MainUiSettingsChanged();break;
    case 582:g_mainUiShowAccentLine=!g_mainUiShowAccentLine;MainUiSettingsChanged();break;
    case 583:g_mainUiAppliedLayout.hideDecor=!g_mainUiAppliedLayout.hideDecor;MainUiSettingsChanged();break;
    case 537:g_mainUiCareerPage=(g_mainUiCareerPage+4)%5;++g_mainUiTextRevision;break;
    case 538:g_mainUiCareerPage=(g_mainUiCareerPage+1)%5;++g_mainUiTextRevision;break;
    case 539:CareerArchiveRefresh();g_mainUiCareerReadAt=GetTickCount();++g_mainUiTextRevision;break;
    case 528: {const int next=g_mainUiButtonLimit==256?512:256;if(g_mainUiAppliedLayout.count<=next){g_mainUiButtonLimit=next;MainUiSettingsChanged();}break;}
	case 27: g_mainUiBackgroundOnly.store(true,std::memory_order_relaxed);g_mainUiRequest.store(4,std::memory_order_release);break;
	case 928: {const auto state=SkeetoBackgroundGetPlayback();if(state.available)SkeetoBackgroundSetPaused(!state.paused);break;}
	case 929: break;
	case 24: EngClientCmdUnrestricted("skeeto_background_reload"); break;
	case 26: CycleSoundVolStep(1); MainUiSharedSettingsChanged(); break;
	case 108: MainUiClearExpertPending(); MainUiOpenNative("SoloPlay"); break;
	case 200: case 204:
		g_mainUiFlyout=g_mainUiFlyout==(action==200 ? 8 : 9) ? -1 : action==200 ? 8 : 9;
		g_mainUiFlyAnchor=action; g_mainUiPressed=-1; g_mainUiFocus=g_mainUiFlyout<0 ? action : 300; break;
	case 205: MainUiOpenNative("GroupServer_coop"); break;
	case 206:
		g_mainUiFlyout=g_mainUiFlyout==10 || g_mainUiFlyout==11 ? -1 : 10;
		g_mainUiFlyAnchor=206; g_mainUiPressed=-1; g_mainUiFocus=g_mainUiFlyout<0 ? 206 : 300; break;
	case 207: EngClientCmdUnrestricted("snd_rebuildaudiocache"); break;
	case 201: MainUiOpenNative("Addons"); break;
	case 202: MainUiOpenNative("StatsAndAchievements"); break;
	case 203: MainUiOpenNative("Leaderboards_survival"); break;
	}
}
static int g_mainUiFriendVisibleRows=0;
static bool MainUiFriendHitAllowed(int);
static void MainUiFriendsStop();
static bool MainUiActionAllowed(int action,bool keyboard) {
 if(action>=10000&&action<50000)return !MainUiEditorActive()&&MainUiFriendHitAllowed(action);
	if (MainUiEditorActive()) return MainUiEditorHitAllowed(action);
	if(action==208)return true;
	if(action==528&&g_mainUiButtonLimit==512&&g_mainUiAppliedLayout.count>256)return false;
	if(g_mainUiFlyout==12)return (action>=330&&action<352)||action==318||action==319||action==320||action==321||(!keyboard&&action==g_mainUiCustomMenu);
	if(g_mainUiPanel==0 && g_mainUiFlyout>=0){auto* b=MainUiLayoutFind(action);if(b)action=b->action;}
	if ((action==15 || action==24) && (!g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire))) return false;
	if(g_mainUiPanel==1&&(action==928||action==929)){const auto state=SkeetoBackgroundGetPlayback();if(!state.available||(action==929&&!state.seekable))return false;}
	if (g_mainUiFlyout>=0) return (action>=300 && action<316)
		|| (!keyboard && ((action>=100 && action<108) || action==200 || action==204 || action==206));
	if (g_mainUiPanel!=0 && ((action>=100 && action<=108) || action==1 || action==4 || action==5 || action==8 || action==208))
		return false;
	return true;
}
int MainUiFocusStep(int dir) {
	int eligible[kMainUiHitMax]{},n=0,selected=-1;
	for (int i=0;i<g_mainUiButtonCount && i<kMainUiHitMax;++i) {
		const int action=g_mainUiButtons[i].action;
		if (!MainUiActionAllowed(action,true)) continue;
		if (action==g_mainUiFocus) selected=n;
		eligible[n++]=action;
	}
	if (!n) return -1;
	if (selected<0) return eligible[dir<0 ? n-1 : 0];
	return eligible[(selected+(dir<0 ? n-1 : dir>0 ? 1 : 0))%n];
}
int MainUiHit(int x,int y) {
	for (int i=g_mainUiButtonCount-1;i>=0;--i) {
		const auto& b=g_mainUiButtons[i];
		if (!MainUiActionAllowed(b.action,false)) continue;
		if (x>=b.x0 && y>=b.y0 && x<b.x1 && y<b.y1) return b.action;
	}
	return -1;
}

bool MainUiMouse(int* mx, int* my) {
	POINT p{}; RECT rect{};
	if (!g_gameHwnd || !GetCursorPos(&p) || !ScreenToClient(g_gameHwnd, &p)
		|| !GetClientRect(g_gameHwnd, &rect) || rect.right <= 0 || rect.bottom <= 0) return false;
	*mx = MulDiv(p.x, g_mainUiSw, rect.right);
	*my = MulDiv(p.y, g_mainUiSh, rect.bottom);
	return *mx >= 0 && *my >= 0 && *mx < g_mainUiSw && *my < g_mainUiSh;
}
static void MainUiPollInput() {
	if(MainUiCaptureInput(g_mainUiInputSeed, g_mainUiHotkeySeed, g_mainUiTextRevision, MainUiSettingsChanged))return;
	const int keys[] = {VK_LBUTTON,VK_UP,VK_DOWN,VK_TAB,VK_RETURN,VK_ESCAPE,VK_LEFT,VK_RIGHT,0};
	bool down[9]{};
	for (int i=0;i<9;++i) down[i]=keys[i] && (GetAsyncKeyState(keys[i])&0x8000)!=0;
	if (g_mainUiInputSeed) {
		memcpy(g_mainUiKeys,down,sizeof(down)); g_mainUiInputSeed=false; return;
	}
	int mx=0,my=0;
	const bool mouse=MainUiMouse(&mx,&my);
	const int hit=mouse ? MainUiHit(mx,my) : -1;
    const int oldFocus=g_mainUiFocus;
	if (mouse && (mx!=g_mainUiMouseX || my!=g_mainUiMouseY)) g_mainUiMouseMode=true;
	g_mainUiMouseX=mx; g_mainUiMouseY=my;
	if (down[0] && !g_mainUiKeys[0]) {
		g_mainUiMouseMode=true; g_mainUiPressed=hit;
		if (MainUiSliderValue(hit)||MainUiCustomSlider(hit)||MainUiPlaybackSlider(hit)){g_mainUiFocus=hit;MainUiSound(true);}
	}
	if (down[0] && mouse && MainUiActionAllowed(g_mainUiPressed,false) && (MainUiSliderValue(g_mainUiPressed)||MainUiCustomSlider(g_mainUiPressed))) {if(MainUiCustomSlider(g_mainUiPressed))MainUiCustomSliderDrag(g_mainUiPressed,mx,false);else MainUiDragSlider(g_mainUiPressed,mx);}
	int action=-1;
	if(down[0]&&mouse&&MainUiActionAllowed(g_mainUiPressed,false)&&MainUiPlaybackSlider(g_mainUiPressed))MainUiPlaybackDrag(g_mainUiButtons,g_mainUiButtonCount,g_mainUiPressed,mx,false);
	if (!down[0] && g_mainUiKeys[0]) {
        if(mouse&&MainUiActionAllowed(g_mainUiPressed,false)&&MainUiPlaybackSlider(g_mainUiPressed))MainUiPlaybackDrag(g_mainUiButtons,g_mainUiButtonCount,g_mainUiPressed,mx,true);
        MainUiPlaybackCancelDrag();
        if(mouse&&(g_mainUiPressed==584||g_mainUiPressed==585))MainUiDragSlider(g_mainUiPressed,mx,true);
        if(mouse&&MainUiActionAllowed(g_mainUiPressed,false)&&MainUiCustomSlider(g_mainUiPressed))MainUiCustomSliderDrag(g_mainUiPressed,mx,true);
		if (hit>=0 && hit==g_mainUiPressed && !MainUiSliderValue(hit) && !MainUiCustomSlider(hit) && !MainUiPlaybackSlider(hit)) action=hit;
		else if (hit<0 && g_mainUiFlyout>=0) { g_mainUiFlyout=-1; g_mainUiFocus=g_mainUiFlyAnchor; }
		g_mainUiPressed=-1;
	}
	if ((down[1]&&!g_mainUiKeys[1]) || (down[2]&&!g_mainUiKeys[2]) || (down[3]&&!g_mainUiKeys[3])) {
		g_mainUiMouseMode=false;
		const int dir=down[1] || (down[3]&&(GetAsyncKeyState(VK_SHIFT)&0x8000)) ? -1 : 1;
		g_mainUiFocus=MainUiFocusStep(dir);
	}
	if ((down[6]&&!g_mainUiKeys[6]) || (down[7]&&!g_mainUiKeys[7])) {
		g_mainUiMouseMode=false;
		int* value=MainUiSliderValue(g_mainUiFocus);
		if(MainUiPlaybackSlider(g_mainUiFocus))MainUiPlaybackStep(g_mainUiFocus,down[6]?-1:1);
		else if(MainUiCustomSlider(g_mainUiFocus))MainUiCustomSliderSet(g_mainUiFocus,0,down[6]?-1:1,false,false);
		else if (value) {int next=*value+(down[6] ? -1 : 1)*MainUiSliderStep(g_mainUiFocus);if(g_mainUiFocus==584||g_mainUiFocus==585)MainUiNativeVolumeSet(g_mainUiFocus,next,true);else MainUiSetSlider(g_mainUiFocus,next);}
		else if (down[6] && g_mainUiFlyout>=0) { if(g_mainUiFlyout==12)MainUiCustomBack();else {g_mainUiFlyout=g_mainUiFlyout==11 ? 10 : -1; g_mainUiFocus=g_mainUiFlyout<0 ? g_mainUiFlyAnchor : 300;} }
		else if (down[7] && ((g_mainUiFocus>=100 && g_mainUiFocus<108) || g_mainUiFocus==200 || g_mainUiFocus==204 || g_mainUiFocus==206)) action=g_mainUiFocus;
	}
	if (down[4]&&!g_mainUiKeys[4]) {
		action=g_mainUiMouseMode && hit>=0 ? hit : g_mainUiFocus;
		g_mainUiMouseMode=false;
	}
	if (down[5]&&!g_mainUiKeys[5]) {
		if (g_mainUiFlyout>=0) { if(g_mainUiFlyout==12)MainUiCustomBack();else {g_mainUiFlyout=g_mainUiFlyout==11 ? 10 : -1; g_mainUiFocus=g_mainUiFlyout<0 ? g_mainUiFlyAnchor : 300;} action=-1; }
		else action=g_mainUiPanel ? 13 : 4;
	}

	memcpy(g_mainUiKeys,down,sizeof(down));
	if(g_mainUiFocus!=oldFocus && !g_mainUiMouseMode)MainUiSound(false);
	static int lastHover=-1;if(hit>=0 && hit!=lastHover && g_mainUiMouseMode)MainUiSound(false);lastHover=hit;
	if (action>=0){MainUiSound(true);MainUiDispatch(action);}
}

// Localized labels and versioned editor values, fitted once per content change.
// Fixed cache, bounded binary search, no allocation or recurring measurement.
void MainUiText(unsigned long font, int x, int y, COLORREF color, const wchar_t* text, int width, unsigned contentVersion, int* drawnWidth) {
	if(drawnWidth)*drawnWidth=0;
	if (!text || !text[0] || width <= 0) return;
	struct Fit { const wchar_t* source; unsigned long font; int width,drawnWidth; unsigned contentVersion; wchar_t text[192]; };
	static Fit cache[kMainUiLayoutMax*3]{};
	static unsigned next = 0;
	static int epoch = 0;
	static unsigned revision=0;static bool english=false;const bool language=g_uiEnglish.load(std::memory_order_relaxed);
	if (epoch != g_sktFontEpoch || revision != g_mainUiTextRevision || english!=language) {
		memset(cache,0,sizeof(cache)); epoch=g_sktFontEpoch; revision=g_mainUiTextRevision;english=language;next=0;
	}
	Fit* changed=nullptr;
	// Fixed open-addressed lookup; no allocations, the same cache capacity and
	// invalidation rules. Warm draws no longer walk every preceding text label.
	unsigned hash=(unsigned)(uintptr_t)text ^ (unsigned)font*0x9e3779b9u ^ (unsigned)width*0x85ebca6bu;
	hash^=hash>>16;hash*=0x7feb352du;hash^=hash>>15;
	const unsigned start=hash%(kMainUiLayoutMax*3);
	for(unsigned probe=0;probe<kMainUiLayoutMax*3;++probe){
		auto& item=cache[(start+probe)%(kMainUiLayoutMax*3)];
		if(!item.source){changed=&item;break;}
		if (item.source == text && item.font == font && item.width == width) {
			if(item.contentVersion==contentVersion){if(drawnWidth)*drawnWidth=item.drawnWidth;SurfTextAt(font,x,y,color,item.text); return;}
			changed=&item;break;
		}
	}
	auto& item = changed?*changed:cache[next++ % (kMainUiLayoutMax*3)];
	item.source = text; item.font = font; item.width = width; item.contentVersion=contentVersion;
	wcsncpy_s(item.text,text,_TRUNCATE);
	item.drawnWidth=SurfTextWFont(font,item.text);
	if (item.drawnWidth > width) {
		int lo = 0, hi = (int)wcslen(item.text);
		wchar_t trial[192]{};
		// Reserve one position for the ellipsis and one for the terminator.
		if (hi > 190) hi = 190;
		while (lo < hi) {
			const int n = (lo + hi + 1) / 2;
			wmemcpy(trial,item.text,n); trial[n] = 0x2026; trial[n+1] = 0;
			if (SurfTextWFont(font,trial) <= width) lo = n; else hi = n - 1;
		}
		item.text[lo] = 0x2026; item.text[lo+1] = 0;
		item.drawnWidth=SurfTextWFont(font,item.text);
		if (item.drawnWidth > width) {item.text[0] = 0;item.drawnWidth=0;}
	}
	if(drawnWidth)*drawnWidth=item.drawnWidth;
	SurfTextAt(font,x,y,color,item.text);
}
#include "skeeto_mainui_widgets.h"
const MainUiHomeState g_mainUiHomeState{
	g_mainUiFonts, g_mainUiFontPx, g_mainUiButtons, g_mainUiButtonCount,
	g_mainUiSw, g_mainUiSh, g_mainUiBackdrop, g_mainUiUnderlay, g_mainUiMouseMode,
	g_mainUiPanel, g_mainUiFocus, g_mainUiPressed, g_mainUiFlyout, g_mainUiFlyAnchor,
	g_mainUiCustomMenu, g_mainUiCustomPage, g_mainUiInputSeed, g_mainUiNotice,
	g_mainUiPopupAt, g_mainUiResolving, g_mainUiTextRevision, g_optMainUiServerQuery,
};

bool MainUiEditorCopyLayout(MainUiLayoutSlot (&draft)[kMainUiLayoutMax], int& count, bool& decor) {
    if (!g_mainUiInputReady.load(std::memory_order_relaxed)) return false;
    memcpy(draft, g_mainUiAppliedLayout.slots, sizeof(draft));
    count = g_mainUiAppliedLayout.count;
    decor = !g_mainUiAppliedLayout.hideDecor;
    return true;
}

void MainUiEditorApplyLayout(const MainUiLayoutSlot (&draft)[kMainUiLayoutMax], int count, bool decor, bool resetBackdrop) {
    memcpy(g_mainUiAppliedLayout.slots, draft, sizeof(g_mainUiAppliedLayout.slots));
    g_mainUiAppliedLayout.count = count;
    g_mainUiAppliedLayout.hideDecor = !decor;
    if (resetBackdrop) g_mainUiBackdrop = 0;
}

void MainUiEditorEnterHome() {
    g_mainUiPanel = 0;
    g_mainUiFlyout = -1;
    g_mainUiFocus = kMainUiEditorHitBase;
    ++g_mainUiTextRevision;
}

void MainUiEditorLeaveHome() {
    g_mainUiInputSeed = true;
    g_mainUiPressed = -1;
    g_mainUiFocus = -1;
    g_mainUiPanel = 0;
    g_mainUiFlyout = -1;
    ++g_mainUiTextRevision;
}

void MainUiEditorInvalidateText() { ++g_mainUiTextRevision; }
int MainUiEditorButtonLimit() { return g_mainUiButtonLimit; }
int MainUiEditorBackdrop() { return g_mainUiBackdrop; }
bool MainUiEditorUnderlay() { return g_mainUiUnderlay.load(std::memory_order_relaxed); }
int MainUiEditorFocus() { return g_mainUiFocus; }
void MainUiEditorSetFocus(int action) { g_mainUiFocus = action; }

MainUiEditorView MainUiEditorGetView() {
    return {g_mainUiSw, g_mainUiSh, g_mainUiFonts[2],
        {g_mainUiFontPx[0], g_mainUiFontPx[1], g_mainUiFontPx[2], g_mainUiFontPx[3]}};
}

void MainUiEditorClearHits() { g_mainUiButtonCount = 0; }

void MainUiEditorAddHit(int x0, int y0, int x1, int y1, int action) {
    if (g_mainUiButtonCount < kMainUiHitMax)
        g_mainUiButtons[g_mainUiButtonCount++] = {x0, y0, x1, y1, action};
}

bool MainUiEditorResizeHit(int action, int x, int y) {
    for (int i = 0; i < g_mainUiButtonCount; ++i) {
        const auto& r = g_mainUiButtons[i];
        if (r.action == action && x >= r.x1 - 12 && y >= r.y1 - 12) return true;
    }
    return false;
}

#include "skeeto_mainui_config.h"
#include "skeeto_mainui_hub.h"

static void MainUiDrawHome(bool registerButtons) {
	if(MainUiEditorActive()){MainUiDrawEditor(registerButtons);return;}
	const float a=(g_mainUiSw-48.f)/1040.f,b=(g_mainUiSh-48.f)/600.f;
	const float s=a<b ? a : b;
	auto U=[=](int v){return (int)(v*s+.5f);};
	const int ox=(g_mainUiSw-U(1040))/2,oy=(g_mainUiSh-U(600))/2;
	const bool hubWide=(g_mainUiPanel>=5&&g_mainUiPanel<=7);
	const int rx=ox+U(hubWide?16:312),rw=U(hubWide?1008:728);
	const COLORREF accent=MainUiAccentColor(),white=RGB(244,245,246),muted=RGB(180,188,197);
	auto fill=[](int x,int y,int w,int h,COLORREF color,int alpha) {
		if (alpha<=0 || w<=0 || h<=0) return;
		SurfColor(GetRValue(color),GetGValue(color),GetBValue(color),alpha); SurfFill(x,y,x+w,y+h);
	};
	auto text=[&](int font,int x,int y,COLORREF color,const wchar_t* value,int width) {
		if (!registerButtons) MainUiText(g_mainUiFonts[font],x,y,color,value,width);
	};
	auto label=[](const UiTextEntry& value){return UiText(value.id,value.chinese);};
	int mx=0,my=0; const bool mouse=MainUiMouse(&mx,&my);
	const int hover=mouse && g_mainUiMouseMode && !g_mainUiInputSeed && !g_mainUiUnderlay.load(std::memory_order_relaxed) ? MainUiHit(mx,my) : -1;
	if (registerButtons) g_mainUiButtonCount=0;
	else if (g_mainUiPanel==1) {
		// Invalidate fitted text before any labels are drawn, not mid-frame.
		const DWORD now=GetTickCount();
		if (!g_mainUiBgReadAt || (LONG)(now-g_mainUiBgReadAt)>=500) {
			wchar_t name[112]{}; BackgroundCurrentNameW(name,112);
			if (wcscmp(name,g_mainUiBgName)) { wcscpy_s(g_mainUiBgName,name); ++g_mainUiTextRevision; }
			g_mainUiBgReadAt=now;
		}
	}
	auto region=[&](int x,int y,int w,int h,int id) {
		if (registerButtons && g_mainUiButtonCount<kMainUiHitMax) g_mainUiButtons[g_mainUiButtonCount++]={x,y,x+w,y+h,id};
	};
	auto button=[&](int x,int y,int w,int h,int id,const wchar_t* title,bool arrow=false) {
		region(x,y,w,h,id);
		if (registerButtons) return;
		const bool available=MainUiActionAllowed(id,false);
		const bool hot=available && ((g_mainUiPanel==4 && id>=540 && id<=542 && g_mainUiSettingsPage==id-540) || (hover>=0 ? hover==id : g_mainUiFocus==id));
		COLORREF titleColor=available ? (hot ? accent : white) : muted;
		if (id==14 || id==17 || id==19) {
			const bool on=id==14 ? g_optBackgroundEngine : id==17 ? g_optBackgroundRandomStart : g_optClientSoundVolume;
			titleColor=on ? RGB(137,224,175) : RGB(255,130,120);
		}
		fill(x,y,w,h,MainUiBackdropColor(titleColor),MulDiv(hot ? 244 : 216,g_mainUiBackdrop,100));
		if(hot)fill(x,y,U(3),h,accent,255);
		text(1,x+U(15),y+(h-g_mainUiFontPx[1])/2,titleColor,title,w-U(arrow ? 40 : 28));
		if (arrow) {
			const int px=x+w-U(16),py=y+h/2;
			SurfColor(GetRValue(accent),GetGValue(accent),GetBValue(accent),hot ? 255 : 130);
			SurfLine(px-U(4),py-U(4),px,py); SurfLine(px,py,px-U(4),py+U(4));
		}
	};
	auto slider=[&](int y,int action,const wchar_t* title) {
		const int x=rx+U(250),width=U(358);
		region(x,y-U(4),width,U(30),action);
		if (registerButtons) return;
		int* value=MainUiSliderValue(action);
		const int percent=value ? *value : 0;
		text(2,rx+U(28),y,white,title,U(208));
		fill(x,y+U(9),width,U(4),RGB(67,77,89),255);
		fill(x,y+U(9),MulDiv(width,percent,100),U(4),accent,255);
		fill(x+MulDiv(width,percent,100)-U(3),y+U(4),U(6),U(14),white,255);
		wchar_t number[16]{}; if(value)swprintf_s(number,L"%d%%",percent);else wcscpy_s(number,L"--");
		SurfTextAt(g_mainUiFonts[2],rx+U(632),y,hover==action || g_mainUiFocus==action ? accent : white,number);
	};
	// Accent line is a layout element (action 938), edited like version / logo.
	if(g_mainUiPanel==0) MainUiDrawLayout(registerButtons);
	else {
		if (!registerButtons) fill(rx,oy+U(hubWide?kMainUiHubPanelY:122),rw,U(hubWide?kMainUiHubPanelH:438),MainUiBackdropColor(accent),MulDiv(232,g_mainUiBackdrop,100));
		static const UiTextEntry titles[]={{UiId::MainUiBackground,L"主菜单背景"},{UiId::MainUiVolumes,L"分类音量"},{UiId::MainUiCareer,L"生涯档案"},{UiId::MainUiPersonalize,L"主菜单设置"},{UiId::MainUiServerCenter,L"服务器中心"},{UiId::MainUiBattleHistory,L"近期战报"},{UiId::MainUiHudProfiles,L"主菜单方案"},{UiId::MainUiHomeServices,L"主菜单服务"}};
		text(3,rx+U(28),oy+U(hubWide?kMainUiHubTitleY:143),white,label(titles[g_mainUiPanel-1]),U(485));
		button(rx+rw-U(164),oy+U(hubWide?kMainUiHubBackY:141),U(136),U(38),13,UiText(UiId::MainUiBackHome,L"返回主菜单"));
		if(g_mainUiPanel>=5) {MainUiHubDraw(registerButtons);}
		else if (g_mainUiPanel==1) {
			text(2,rx+U(28),oy+U(207),muted,UiText(UiId::MainUiBackgroundEngine,L"背景引擎"),U(300));
			button(rx+U(458),oy+U(196),U(242),U(38),14,UiText(g_optBackgroundEngine ? UiId::MainUiOn : UiId::MainUiOff,g_optBackgroundEngine ? L"已开启" : L"已关闭"));
			text(1,rx+U(28),oy+U(244),white,g_mainUiBgName,rw-U(56));
			button(rx+U(28),oy+U(278),U(326),U(36),15,UiText(UiId::MainUiNextBackground,L"下一个背景"));
			button(rx+U(374),oy+U(278),U(326),U(36),24,UiText(UiId::MainUiReloadBackground,L"重新扫描"));
			// Playback is a permanent row of the background page, independent of
			// serialized homepage layouts. Reuse the editor widget and input path.
			MainUiLayoutSlot playback=MainUiLayoutBlank();playback.id=playback.action=928;playback.font=0;playback.color=7;
			MainUiDrawSlot(playback,rx+U(28),oy+U(324),U(136),U(44),registerButtons,hover);
			playback.id=playback.action=929;
			const int progressY = U(320);
			const int progressHeight = MainUiSlotHeight(playback.action, U(48), g_mainUiFontPx[2]);
			MainUiDrawSlot(playback, rx+U(184), oy+progressY, U(516), progressHeight, registerButtons, hover);
			// Reserve the actual slider height, including its pixel-based font minimum.
			const int fitY = std::max(U(374), progressY + progressHeight + U(6));
			const int rowShift = fitY - U(374);
			text(2,rx+U(28),oy+U(386)+rowShift,muted,UiText(UiId::MainUiFit,L"显示方式"),U(300));
			button(rx+U(458),oy+fitY,U(242),U(36),16,BackgroundFitNameW(g_backgroundFit));
			text(2,rx+U(28),oy+U(428)+rowShift,muted,UiText(UiId::MainUiRandomBackground,L"每次启动随机选择"),U(400));
			button(rx+U(458),oy+U(416)+rowShift,U(242),U(36),17,UiText(g_optBackgroundRandomStart ? UiId::MainUiOn : UiId::MainUiOff,g_optBackgroundRandomStart ? L"已开启" : L"已关闭"));
			{
				const wchar_t* adv = UiText(UiId::BackgroundMp4AdvanceLoop, L"循环本片");
				if (g_optBackgroundMp4Advance == SKEETO_BG_MP4_SEQUENTIAL)
					adv = UiText(UiId::BackgroundMp4AdvanceSeq, L"顺序下一支");
				else if (g_optBackgroundMp4Advance == SKEETO_BG_MP4_RANDOM)
					adv = UiText(UiId::BackgroundMp4AdvanceRandom, L"随机下一支");
				text(2,rx+U(28),oy+U(470)+rowShift,muted,UiText(UiId::MainUiMp4Advance,L"MP4 播完后"),U(300));
				button(rx+U(458),oy+U(458)+rowShift,U(242),U(36),18,adv);
			}
			slider(oy+U(500)+rowShift,500,UiText(UiId::MainUiBackgroundVolume,L"背景音量"));
			button(rx+U(28),oy+U(528)+rowShift,U(326),U(32),27,UiText(UiId::MainUiBackgroundView,L"欣赏背景（Esc 返回）"));
			text(2,rx+U(370),oy+U(534)+rowShift,muted,UiText(UiId::MainUiBackgroundVolumeHint,L"MP4 独立音量；静态图片无声音。"),rw-U(398));
		} else if (g_mainUiPanel==2) {
			text(2,rx+U(28),oy+U(204),muted,UiText(UiId::MainUiVolumeMaster,L"分类音量总开关"),U(300));
			button(rx+U(458),oy+U(193),U(242),U(36),19,UiText(g_optClientSoundVolume ? UiId::MainUiOn : UiId::MainUiOff,g_optClientSoundVolume ? L"已开启" : L"已关闭"));
			static const UiTextEntry names[]={
				{UiId::MainUiVolumeGunfire,L"开火"},{UiId::MainUiVolumeHandling,L"武器操作"},
				{UiId::MainUiVolumeMelee,L"近战"},{UiId::MainUiVolumeChainsaw,L"电锯"},
				{UiId::MainUiVolumeFootstep,L"脚步"},{UiId::MainUiVolumeVoice,L"生还者语音"},
				{UiId::MainUiVolumeSpecial,L"特殊感染者"},{UiId::MainUiVolumeCommon,L"普通感染者"},
				{UiId::MainUiVolumeTank,L"Tank"},{UiId::MainUiVolumeWitch,L"Witch"},
				{UiId::MainUiVolumeExplosion,L"爆炸"},{UiId::MainUiVolumeThrowable,L"投掷物"},
				{UiId::MainUiVolumeAmbient,L"环境与场景"},{UiId::MainUiVolumeUi,L"界面 / 菜单"},
				{UiId::MainUiVolumeVehicle,L"载具 / 救援"},{UiId::MainUiVolumeItem,L"物品"},
				{UiId::MainUiVolumeHit,L"命中反馈"},{UiId::MainUiVolumeSafe,L"安全屋音乐"},
				{UiId::MainUiBackgroundVolume,L"背景音量"}};
			const int first=g_mainUiVolumePage*8,n=first==16 ? 5 : g_mainUiVolumePage==0?6:8;
            if(g_mainUiVolumePage==0){slider(oy+U(241),584,UiText(UiId::MainUiGameVolume,L"游戏音量"));slider(oy+U(275),585,UiText(UiId::MainUiMusicVolume,L"音乐音量"));}
			for(int i=0;i<n;++i){int entry=first+i-(g_mainUiVolumePage>0?2:0);if(entry<0||entry>18)continue;slider(oy+U((g_mainUiVolumePage==0?309:241)+i*34),entry==18?500:501+entry,label(names[entry]));}
			if (g_mainUiVolumePage==2) text(2,rx+U(28),oy+U(440),muted,UiText(UiId::MainUiAuxVolumeHint,L"最后三项为独立音量，不受分类音量总开关控制。"),rw-U(56));
			button(rx+U(28),oy+U(523),U(64),U(30),20,L"<");
			button(rx+rw-U(92),oy+U(523),U(64),U(30),21,L">");
			button(rx+U(108),oy+U(523),rw-U(216),U(30),26,UiText(UiId::MainUiSliderStep,L"切换调节步进"));
		} else if (g_mainUiPanel==3) {
			text(2,rx+U(28),oy+U(198),muted,UiText(UiId::MainUiCareerHint,L"读取 Steam 已有统计，缺失项目显示 --。"),rw-U(56));
            static const UiTextEntry tabs[]={{UiId::MainUiCareerOverview,L"概览"},{UiId::MainUiCareerTeam,L"协作"},{UiId::MainUiCareerWeapons,L"武器"},{UiId::MainUiCareerSurvivors,L"角色"},{UiId::MainUiCareerModes,L"模式"}};
            button(rx+U(28),oy+U(224),U(48),U(30),537,L"<");button(rx+rw-U(76),oy+U(224),U(48),U(30),538,L">");
            text(1,rx+U(96),oy+U(225),accent,label(tabs[g_mainUiCareerPage]),rw-U(192));
            if(!registerButtons){
                static wchar_t values[7][96]{},names[7][96]{};static DWORD snapshot=0;static int page=-1;static unsigned revision=0,cacheVersion=0;static int count=0;static bool english=false;const bool language=g_uiEnglish.load(std::memory_order_relaxed);
                if(english!=language||page!=g_mainUiCareerPage||snapshot!=g_careerArchive.refreshedAt||revision!=g_mainUiTextRevision){
                    page=g_mainUiCareerPage;snapshot=g_careerArchive.refreshedAt;revision=g_mainUiTextRevision;english=language;++cacheVersion;count=0;
                    auto add=[&](const UiTextEntry& entry,const CareerStatValue& stat){wcscpy_s(names[count],UiText(entry.id,entry.chinese));CareerFormatNumber(stat,values[count],96);++count;};
                    if(page==0){
                        add({UiId::MainUiCareerTime,L"游玩时间"},g_careerArchive.playTimeSec);CareerFormatDuration(g_careerArchive.playTimeSec,values[0],96);
                        add({UiId::MainUiCareerKills,L"感染者击杀"},g_careerArchive.infectedKills);add({UiId::MainUiCareerGames,L"参与战役"},g_careerArchive.gamesPlayed);add({UiId::MainUiCareerFinales,L"完成终局"},g_careerArchive.finalesFinished);
                        wcscpy_s(names[count],UiText(UiId::Text_a8994e5a,L"战役生还率"));CareerFormatRatio(g_careerArchive.finalesFinished,g_careerArchive.gamesPlayed,values[count++],96);
                        wcscpy_s(names[count],UiText(UiId::Text_d0b9efbe,L"平均每小时击杀"));CareerFormatKillsPerHour(g_careerArchive.infectedKills,g_careerArchive.playTimeSec,values[count++],96);
                    }else if(page==1){
                        add({UiId::MainUiCareerRevives,L"扶起队友"},g_careerArchive.teamRevived);add({UiId::MainUiCareerProtected,L"保护队友"},g_careerArchive.teamProtected);
                        add({UiId::Text_53c28fef,L"急救包  使用 / 分享"},g_careerArchive.kitsUsed);CareerFormatPair(g_careerArchive.kitsUsed,g_careerArchive.kitsShared,values[count-1],96);
                        add({UiId::Text_e7605f38,L"止痛药  使用 / 分享"},g_careerArchive.pillsUsed);CareerFormatPair(g_careerArchive.pillsUsed,g_careerArchive.pillsShared,values[count-1],96);
                        add({UiId::Text_2d71d977,L"肾上腺素  使用 / 分享"},g_careerArchive.adrenalineUsed);CareerFormatPair(g_careerArchive.adrenalineUsed,g_careerArchive.adrenalineShared,values[count-1],96);
                        add({UiId::Text_3459630b,L"使用电击器"},g_careerArchive.defibrillatorsUsed);add({UiId::Text_fedfea10,L"被电击器救活"},g_careerArchive.defibrillated);
                    }else if(page==2){
                        for(int i=0;i<g_careerArchive.topWeaponCount&&i<6;++i){const auto& rank=g_careerArchive.topWeapons[i];swprintf_s(names[count],L"TOP %d  %s",i+1,CareerWeaponName(rank.source));CareerFormatNumber(CareerStatValue{true,rank.value},values[count++],96);}
                        if(!count){wcscpy_s(names[0],UiText(UiId::Text_1e183ad5,L"暂无可用的武器击杀记录"));wcscpy_s(values[0],L"--");count=1;}
                    }else if(page==3){
                        const UiTextEntry titles[]={{UiId::Text_1843e21d,L"Nick 使用场次"},{UiId::Text_5a93760f,L"Coach 使用场次"},{UiId::Text_515280f1,L"Ellis 使用场次"},{UiId::Text_c5fefc7f,L"Rochelle 使用场次"}};
                        for(int i=0;i<4;++i)add(titles[i],g_careerArchive.survivorGames[i]);
                    }else{
                        const UiTextEntry titles[]={{UiId::Text_92c3fc1d,L"写实战役"},{UiId::Text_6adcbc5d,L"对抗对局"},{UiId::Text_6778b36e,L"对抗胜场"},{UiId::Text_2a71013b,L"生还者回合"},{UiId::Text_254062f7,L"清道夫对局"}};
                        for(int i=0;i<5;++i)add(titles[i],g_careerArchive.modeGames[i]);
                    }
                }
                for(int i=0;i<count;++i){int x=rx+U(28+i%2*346),y=oy+U(270+i/2*54);fill(x,y,U(326),U(48),MainUiBackdropColor(accent),MulDiv(255,g_mainUiBackdrop,100));MainUiText(g_mainUiFonts[2],x+U(12),y+U(3),muted,names[i],U(302),cacheVersion);MainUiText(g_mainUiFonts[1],x+U(12),y+U(21),white,values[i],U(302),cacheVersion);}
            }
            text(2,rx+U(28),oy+U(493),muted,UiText(UiId::MainUiCareerSourceHint,L"与游戏内生涯页使用同一份 Steam 数据；不推测缺失项。"),rw-U(56));
            button(rx+U(28),oy+U(517),U(326),U(36),539,UiText(UiId::MainUiCareerRefresh,L"刷新生涯数据"));button(rx+U(374),oy+U(517),U(326),U(36),202,UiText(UiId::MainUiAchievements,L"成就"));
		} else {
            button(rx+U(28),oy+U(191),U(218),U(30),540,UiText(UiId::MainUiSettingsAppearance,L"外观与布局"));button(rx+U(270),oy+U(191),U(206),U(30),541,UiText(UiId::MainUiSettingsDisplay,L"显示信息"));button(rx+U(500),oy+U(191),U(200),U(30),542,UiText(UiId::MainUiSettingsKeys,L"快捷键"));
            if(g_mainUiSettingsPage==1){
                button(rx+U(28),oy+U(240),rw-U(56),U(36),530,UiText(g_mainUiShowHints?UiId::MainUiHintsOn:UiId::MainUiHintsOff,g_mainUiShowHints?L"底部操作提示：显示":L"底部操作提示：隐藏"));
                button(rx+U(28),oy+U(284),rw-U(56),U(36),531,UiText(g_mainUiShowVersion?UiId::MainUiVersionOn:UiId::MainUiVersionOff,g_mainUiShowVersion?L"Skeeto 版本号：显示":L"Skeeto 版本号：隐藏"));
                button(rx+U(28),oy+U(328),rw-U(56),U(36),532,UiText(g_mainUiShowGameName?UiId::MainUiGameNameOn:UiId::MainUiGameNameOff,g_mainUiShowGameName?L"署名标识：显示":L"署名标识：隐藏"));
                            button(rx+U(28),oy+U(372),rw-U(56),U(36),581,UiText(g_mainUiShowLogo?UiId::MainUiLogoOn:UiId::MainUiLogoOff,g_mainUiShowLogo?L"左上角 Skeeto 标识：显示":L"左上角 Skeeto 标识：隐藏"));
                button(rx+U(28),oy+U(416),rw-U(56),U(36),582,UiText(g_mainUiShowAccentLine?UiId::MainUiAccentLineOn:UiId::MainUiAccentLineOff,g_mainUiShowAccentLine?L"标识下方色条：显示":L"标识下方色条：隐藏"));
                button(rx+U(28),oy+U(460),rw-U(56),U(36),583,UiText(!g_mainUiAppliedLayout.hideDecor?UiId::MainUiEditorDecorOn:UiId::MainUiEditorDecorOff,!g_mainUiAppliedLayout.hideDecor?L"主菜单欢迎文字：开":L"主菜单欢迎文字：关"));
            }else if(g_mainUiSettingsPage==2){
                const UiTextEntry labels[]={{UiId::MainUiBindNative,L"原版主菜单：%s"},{UiId::MainUiBindHome,L"Skeeto 主菜单：%s"},{UiId::MainUiBindEditor,L"编辑模式：%s"}};
                const int keys[]={g_mainUiShortcuts.nativeKey,g_mainUiShortcuts.homeKey,g_mainUiShortcuts.editorKey};static wchar_t keyText[3][96]{};
                button(rx+U(28),oy+U(228),rw-U(56),U(36),588,UiText(g_mainUiShortcuts.fixed?UiId::MainUiFixedOn:UiId::MainUiFixedOff,g_mainUiShortcuts.fixed?L"固定 F3/F4/F5 快捷键：开":L"固定 F3/F4/F5 快捷键：关"));
                for(int i=0;i<3;++i){if(!registerButtons)swprintf_s(keyText[i],UiText(labels[i].id,labels[i].chinese),MainUiKeyLabel(keys[i]));button(rx+U(28),oy+U(278+i*52),rw-U(56),U(44),533+i,keyText[i]);}
                text(2,rx+U(28),oy+U(462),accent,UiText(g_mainUiShortcuts.capture>=0?UiId::MainUiBindCapture:UiId::MainUiBindHint,g_mainUiShortcuts.capture>=0?L"按下要绑定的键；Backspace / Delete 解绑，Esc 取消。":L"固定键开启时不可改绑；关闭后可点击改绑或使用 bind / unbind。"),rw-U(56));
            }else{
			text(2,rx+U(28),oy+U(229),muted,UiText(UiId::MainUiAccentLabel,L"强调色（循环切换）"),rw-U(56));
			button(rx+U(28),oy+U(254),U(326),U(42),23,UiText(UiId::MainUiChangeAccent,L"切换强调色"));
			slider(oy+U(312),519,UiText(UiId::MainUiBackdrop,L"面板背景不透明度"));
			text(2,rx+U(28),oy+U(351),muted,UiText(UiId::MainUiBackdropHint,L"0% 全透明，仅显示文字；步进 5%。"),rw-U(56));
            button(rx+U(28),oy+U(378),U(340),U(36),586,UiText(g_mainUiBackdropFollow?UiId::MainUiBackdropFollow:UiId::MainUiBackdropUniform,g_mainUiBackdropFollow?L"面板颜色：跟随按钮":L"面板颜色：统一颜色"));
            static wchar_t backdropLabel[96]{};if(!registerButtons)swprintf_s(backdropLabel,UiText(UiId::MainUiBackdropColor,L"统一颜色：%d %d %d（切换）"),GetRValue(g_mainUiBackdropRgb),GetGValue(g_mainUiBackdropRgb),GetBValue(g_mainUiBackdropRgb));
            button(rx+U(382),oy+U(378),U(346),U(36),587,backdropLabel);
			button(rx+U(28),oy+U(429),rw-U(56),U(36),528,g_mainUiButtonLimit==256?UiText(UiId::MainUiLimit256,L"按钮上限：256（点击切换）"):UiText(UiId::MainUiLimit512,L"按钮上限：512（点击切换）"));
			text(2,rx+U(28),oy+U(477),muted,UiText(UiId::MainUiLimitHint,L"包含子项和隐藏项；超过256项时不能降档，不会删按钮。"),rw-U(56));
            button(rx+U(28),oy+U(504),rw-U(56),U(36),580,UiText(g_mainUiTextAutoScale?UiId::MainUiTextScaleOn:UiId::MainUiTextScaleOff,g_mainUiTextAutoScale?L"文字分辨率自适应：开":L"文字分辨率自适应：关"));
            }
		}
	}
	if(g_mainUiFlyout==12)MainUiDrawCustomFlyout(registerButtons);
	if (g_mainUiFlyout>=0&&g_mainUiFlyout!=12&&g_mainUiFlyout!=13&&g_mainUiFlyout!=14) {
		MainUiFlyItem items[16]{}; const int n=MainUiFlyoutItems(items);
		const bool mode=g_mainUiFlyout<8;
		const int x=mode ? ox+U(274) : rx,y=oy+U(mode ? 122+g_mainUiFlyout*40 : g_mainUiFlyout==8 ? 128 : 282);
		const int h=U(52+n*44),maxY=oy+U(558),top=y+h>maxY ? maxY-h : y;
		if (!registerButtons) {
			fill(x-U(4),top-U(4),U(360),h+U(8),MainUiBackdropColor(accent),MulDiv(255,g_mainUiBackdrop,100));
			fill(x,top,U(352),h,MainUiBackdropColor(accent),MulDiv(255,g_mainUiBackdrop,100));
			fill(x,top,U(3),h,accent,255);
		}
		const wchar_t* title=mode ? label(kMainUiModes[g_mainUiFlyout].title) : g_mainUiFlyout==8 ? UiText(UiId::MainUiGameOptions,L"游戏设置") : g_mainUiFlyout==9 ? UiText(UiId::MainUiExtras,L"更多内容") : g_mainUiFlyout==10 ? UiText(UiId::MainUiTestMaps,L"快速测试图") : UiText(UiId::MainUiMaldivesTitle,L"马尔代夫");
		text(2,x+U(18),top+U(15),accent,title,U(316));
		for (int i=0;i<n;++i) button(x+U(12),top+U(44+i*44),U(328),U(38),300+i,label(items[i].title));
	}
    if(g_mainUiFlyout==14){
        const int x=rx,y=oy+U(182),w=U(728),h=U(358);
        if(!registerButtons){fill(x,y,w,h,MainUiBackdropColor(accent),MulDiv(255,g_mainUiBackdrop,100));fill(x,y,U(3),h,accent,255);}
        text(2,x+U(18),y+U(14),accent,UiText(UiId::MainUiOfficialMaps,L"官图快速入口"),w-U(36));
        for(int i=0;i<14;++i)button(x+U(12+(i/7)*356),y+U(44+(i%7)*44),U(340),U(38),300+i,label(kMainUiCampaigns[i].name));
    }
	const int hintAction=hover>=0 ? hover : g_mainUiFocus;
	if (!g_mainUiNotice && (g_mainUiFlyout==10||g_mainUiFlyout==11)) text(2,rx,oy+U(568),muted,UiText(UiId::MainUiTestMapsHint,L"需安装对应地图；马尔代夫包含海景与沙滩场景。"),rw);
	else if (!g_mainUiNotice && hintAction==207) text(2,rx,oy+U(568),muted,UiText(UiId::MainUiRebuildAudioHint,L"执行游戏音频缓存重建；请等待处理完成。"),rw);
	else if (g_mainUiPanel!=0&&g_mainUiNotice) text(2,rx,oy+U(568),RGB(255,199,86),g_mainUiNotice==5?UiText(UiId::MainUiHubIoError,L"文件读取、写入或打开失败；请检查路径、文件与权限。"):g_mainUiNotice==3?UiText(UiId::MainUiHubBusy,L"任务队列忙；请稍后重试。"):g_mainUiNotice==4?UiText(UiId::MainUiProfileApplied,L"主菜单方案已应用。"):g_mainUiNotice==2 ? UiText(UiId::MainUiEditorInvalid,L"内容无效或超长；请检查动作参数或主菜单方案格式。") : UiText(UiId::MainUiNativeUnavailable,L"原生入口未通过兼容核验；可从原版主菜单入口操作。"),rw);
	else if (g_mainUiPanel==2 && !registerButtons) {
		wchar_t number[64]{}; swprintf_s(number,UiText(UiId::MainUiVolumePageState,L"第 %d / 3 页    调节步进 %d%%"),g_mainUiVolumePage+1,g_optClientSoundVolStep);
		SurfTextAt(g_mainUiFonts[2],rx,oy+U(568),muted,number);
	}
	const int footerY=oy+U(594),footerLimit=g_mainUiSh-g_mainUiFontPx[2]-4;
	if(g_mainUiPanel!=0&&g_mainUiShowHints&&MainUiLayoutHasNavigationHint())text(2,ox,footerY<footerLimit?footerY:footerLimit,muted,UiText(UiId::MainUiNavigationHint,L"鼠标 / ↑↓ / Tab / Enter    ←→ 调节滑块    Esc 返回；快捷键在主菜单设置中自定义。"),U(1040));
	if (!registerButtons && mouse && !g_mainUiUnderlay) {
		SurfColor(0,0,0,255); SurfLine(mx+1,my+1,mx+1,my+U(17)); SurfLine(mx+1,my+1,mx+U(12),my+U(12));
		SurfColor(255,255,255,255); SurfLine(mx,my,mx,my+U(16)); SurfLine(mx,my,mx+U(11),my+U(11));
		SurfLine(mx,my+U(16),mx+U(4),my+U(11)); SurfLine(mx+U(4),my+U(11),mx+U(11),my+U(11));
	}
}

static void MainUiPrepareLayer() {
	if (g_mainUiUnderlay) {
		if (!BackgroundInstallGameUiHook()) {
			MainUiRestore(); MainUiGate("underlay-unavailable");
		}
	} else if (!g_backgroundWasMenuActive || !g_optBackgroundEngine || !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		BackgroundRemoveGameUiHook();
	}
}
static void MainUiPaintUnderlay() {
	if (g_mainUiBackgroundOnly.load(std::memory_order_relaxed) || !g_mainUiUnderlay || !g_mainUiDraw || !g_run.load(std::memory_order_relaxed)
		|| !SkeetoFeaturesOn() || !g_optMainMenuUi) return;
	// Native PaintBackground already owns the Surface context. Do not begin/end
	// another one or poll input; foreground native controls retain their input.
	SurfFillFlush(); SurfDrawColorInvalidate();
	MainUiDrawHome(false); ++g_mainUiDrawCount;
	SurfFillFlush(); SurfDrawColorInvalidate();
}
static void MainUiPaintStartup(int mode){
 if(g_mainUiBackgroundOnly.load(std::memory_order_relaxed)||!g_mainUiDraw||g_mainUiUnderlay||!(mode&kPaintUiPanels))return;
 SurfFillFlush();SurfDrawingLease drawing;if(!drawing.ready)return;SurfDrawColorInvalidate();MainUiDrawHome(false);++g_mainUiDrawCount;
 SurfFillFlush();SurfDrawColorInvalidate();
}
static void MainUiAfterPaint(int mode) {
    if(g_mainUiBackgroundOnly.load(std::memory_order_relaxed))return;
	if (g_mainUiUnderlay) return; // Drawn beneath native panels, never over them.
	if (!g_mainUiDraw || !(mode & kPaintUiPanels)) return;
	if (g_mainUiFontEpoch != g_sktFontEpoch && !MainUiEnsureFonts()) { MainUiRestore(); return; }
	SurfFillFlush();
	SurfDrawingLease drawing;
	if (!drawing.ready) return;
	SurfDrawColorInvalidate();
	if(!g_mainUiInputReady.load(std::memory_order_acquire)){if(g_menuVisible&&!g_menuParked)MenuPaintEngine();else MainUiDrawHome(false);++g_mainUiDrawCount;SurfFillFlush();SurfDrawColorInvalidate();return;}
	MenuPollPaintKeys(); MenuTick();
	if (g_menuVisible && !g_menuParked) {
		g_mainUiInputSeed = true; g_mainUiPressed = -1;
		MenuPaintEngine();
		++g_mainUiDrawCount;
	} else if (g_mainUiDraw) {
		MainUiDrawHome(true); // Hit regions only; no dry-pass drawing/measurement.
		if(!MainUiEditorActive())g_mainUiFocus=MainUiFocusStep(0);
		if(MainUiEditorActive())MainUiEditorPoll();else MainUiPollInput();
		if (g_mainUiDraw && !g_menuVisible) { MainUiDrawHome(false); ++g_mainUiDrawCount; }
		else if (g_menuVisible) { MenuPaintEngine(); ++g_mainUiDrawCount; }
	}
	SurfFillFlush();
	SurfDrawColorInvalidate();
}
// ESC UI: all panel access, visibility writes and native commands stay on Paint.
// Only a visible GameUI opening discovers panels (192 nodes / 6 levels).
// Native ownership lives in skeeto_escui_native.h; no Paint file IO/entity work.
static void SktCvarPinPath(wchar_t* out, int cap) {
	if (!out || cap < 8) return;
	out[0] = 0;
	const wchar_t* directory = EscUiConfigDirectory();
	if (!directory[0]) return;
	swprintf_s(out, cap, L"%s\\skt_cvar_pins.txt", directory);
}

void SktCvarEnsureLoaded() {
	if (g_sktCvarPinsLoaded || !g_optSktCvarRemember || !EscUiConfigDirectory()[0]) return;
	g_sktCvarPinsLoaded = true;
	wchar_t path[SKT_PATH_CAP]{};
	SktCvarPinPath(path, SKT_PATH_CAP);
	if (!path[0]) return;
	FILE* f = _wfopen(path, L"rb");
	if (!f) return;
	g_sktCvarLoading = true;
	char line[320]{};
	while (fgets(line, (int)sizeof(line), f)) {
		char* eq = strchr(line, '=');
		if (!eq || eq == line) continue;
		*eq = 0;
		char* val = eq + 1;
		val[strcspn(val, "\r\n")] = 0;
		if (!SktCvarNameOk(line) || strlen(line) >= 80 || strlen(val) >= 192 || !val[0]) continue;
		SktCvarRemember(line, nullptr, val);
	}
	fclose(f);
	g_sktCvarLoading = false;
	g_sktCvarSaveAt = 0;
}

static void SktCvarApplyLoaded() {
	SktCvarEnsureLoaded();
	if (g_sktCvarSuspended || !SkeetoFeaturesOn()) return;
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.name[0] || !s.desired[0]) continue;
		void* var = CvarFind(s.name);
		if (!var) {
			Log("skt_cvar: remembered pin skipped, ConVar missing (%s)", s.name);
			continue;
		}
		if (!s.haveOriginal) {
			char original[64]{};
			SktCvarFormatValue(var, original, (int)sizeof(original));
			if (original[0]) {
				strncpy(s.original, original, sizeof(s.original) - 1);
				s.haveOriginal = true;
			}
		}
		SktCvarSetFromString(var, s.name, s.desired);
	}
}

static void SktCvarFlushPins(bool force) {
	if (!EscUiConfigDirectory()[0]) return;
	if (!force) {
		if (!g_sktCvarSaveAt || (LONG)(GetTickCount() - g_sktCvarSaveAt) < 0) return;
	} else if (!g_sktCvarSaveAt && !g_sktCvarJobPending.load(std::memory_order_acquire)) {
		return;
	}
	if (g_sktCvarJobPending.load(std::memory_order_acquire)) return;
	g_sktCvarSaveAt = 0;
	if (!g_optSktCvarRemember) return;
	SktCvarPinJob job{};
	job.n = 0;
	for (int i = 0; i < g_sktCvarN && job.n < kSktCvarMax; ++i) {
		const SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.name[0] || !s.desired[0] || !SktCvarNameOk(s.name)) continue;
		strncpy(job.name[job.n], s.name, 79);
		strncpy(job.desired[job.n], s.desired, 191);
		++job.n;
	}
	g_sktCvarJob = job;
	g_sktCvarJobPending.store(1, std::memory_order_release);
}

void SktCvarClearPins() {
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (s.haveOriginal && s.name[0])
			SktCvarSetFromString(nullptr, s.name, s.original);
	}
	g_sktCvarN = 0;
	memset(g_sktCvarSlots, 0, sizeof(g_sktCvarSlots));
	g_sktCvarSaveAt = 0;
	g_sktCvarPinsLoaded = true;
	if (g_sktCvarJobPending.load(std::memory_order_acquire)) return;
	g_sktCvarJob = {};
	g_sktCvarJob.n = -1;
	g_sktCvarJobPending.store(1, std::memory_order_release);
}

void SktCvarWritePinJob() {
	if (!g_sktCvarJobPending.exchange(0, std::memory_order_acq_rel)) return;
	wchar_t path[SKT_PATH_CAP]{};
	SktCvarPinPath(path, SKT_PATH_CAP);
	if (!path[0]) return;
	if (g_sktCvarJob.n < 0) {
		DeleteFileW(path);
		return;
	}
	wchar_t directory[SKT_PATH_CAP]{};
	wcscpy_s(directory, EscUiConfigDirectory());
	const int made = SHCreateDirectoryExW(nullptr, directory, nullptr);
	if (made != ERROR_SUCCESS && made != ERROR_ALREADY_EXISTS && made != ERROR_FILE_EXISTS) {
		Log("skt_cvar: pin directory unavailable");
		return;
	}
	wchar_t temporary[SKT_PATH_CAP + 8]{};
	swprintf_s(temporary, L"%s.tmp", path);
	FILE* f = _wfopen(temporary, L"wb");
	if (!f) {
		Log("skt_cvar: pin file not written");
		return;
	}
	for (int i = 0; i < g_sktCvarJob.n; ++i)
		fprintf(f, "%s=%s\n", g_sktCvarJob.name[i], g_sktCvarJob.desired[i]);
	fclose(f);
	if (!MoveFileExW(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		DeleteFileW(temporary);
		Log("skt_cvar: pin file not replaced");
	}
}

static void SkCmd_MainMenuUi(int* cmd) {
	const char* arg = CmdArg(cmd,1);
	if (arg && !_stricmp(arg,"status")) {
		char line[384]{};
		snprintf(line,sizeof(line),"mainmenu: enabled=%d context=%d homepage=%u owned=%d native=%d modal=%d fault=%d popup=%s",
			g_optMainMenuUi ? 1 : 0,g_mainUiMenuContext.load() ? 1 : 0,g_mainUiHome,g_mainUiOwned ? 1 : 0,
			g_mainUiNative ? 1 : 0,g_mainUiModal ? 1 : 0,g_mainUiFault ? 1 : 0,g_mainUiModalName);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: gate=%s last=%s paints=%u mode=%d connected=%d ingame=%d loading=%d root=%u visited=%d hits=%d popups=%d checked=%d",
			g_mainUiGate,g_mainUiLastGate,g_mainUiPaintCount,g_mainUiPaintMode,g_mainUiConnected?1:0,g_mainUiInGame?1:0,g_mainUiLoading?1:0,
			g_mainUiSearchRoot,g_mainUiSearchVisited,g_mainUiSearchHits,g_mainUiPopupTotal,g_mainUiPopupChecked);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: popupclass=%s keyboard=%d mouse=%d children=%d bg-enabled=%d bg-active=%d hides=%u draws=%u",
			g_mainUiModalClass,g_mainUiModalKeyboard?1:0,g_mainUiModalMouse?1:0,g_mainUiModalChildren,
			g_optBackgroundEngine?1:0,g_backgroundWasMenuActive?1:0,g_mainUiHideCount,g_mainUiDrawCount);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: panel=%d flyout=%d native-command=%s notice=%d underlay=%d layer-hook=%d backdrop=%d",g_mainUiPanel,g_mainUiFlyout,g_mainUiLastCommand,g_mainUiNotice,g_mainUiUnderlay?1:0,g_backgroundGameUiHooked?1:0,g_mainUiBackdrop);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: addon-load=%s (native GameUI completion state; sampled only beside a visible Addons button)",g_mainUiAddonsState<0?"unknown":g_mainUiAddonsState?"loading":"complete");
		ConEcho(line); return;
	}
	if(arg && !_stricmp(arg,"edit")){MainUiSetEnabled(true);g_mainUiRequest.store(3,std::memory_order_release);ConEcho("Close console to edit the homepage.");return;}
	if (arg && !_stricmp(arg,"native")) { MainUiUseNative(); return; }
	if (arg && (!_stricmp(arg,"1") || !_stricmp(arg,"home"))) MainUiSetEnabled(true);
	else if (arg && !_stricmp(arg,"0")) MainUiSetEnabled(false);
	else if (CmdArgC(cmd)<=1) MainUiSetEnabled(!g_optMainMenuUi);
	else { ConEcho("Usage: skeeto_mainmenu [0|1|home|native|edit|status]"); return; }
	ConEcho(g_optMainMenuUi ? "Skeeto homepage enabled. Close console to show it. Shortcuts: Homepage settings." : "Skeeto homepage disabled; stock UI restored on next Paint.");
}

static void SkCmd_MainMenuNative(int*){MainUiShortcutRequest(0);}
static void SkCmd_MainMenuHome(int*){MainUiShortcutRequest(1);}
static void SkCmd_MainMenuEdit(int*){MainUiShortcutRequest(2);}
static void SkCmd_MainMenuBgRgb(int* cmd){
 if(CmdArgC(cmd)==2&&!_stricmp(CmdArg(cmd,1),"reset")){g_mainUiBackdropRgb=0;MainUiSettingsChanged();return;}
 int rgb[3]{};bool ok=CmdArgC(cmd)==4;
 for(int i=0;i<3&&ok;++i){const char* arg=CmdArg(cmd,i+1);char* end=nullptr;long v=strtol(arg,&end,10);if(end==arg||*end||v<0||v>255)ok=false;else rgb[i]=(int)v;}
 if(!ok){ConEcho("Usage: skeeto_mainmenu_bg_rgb R G B (0-255) | reset");return;}
 g_mainUiBackdropRgb=(int)RGB(rgb[0],rgb[1],rgb[2]);MainUiSettingsChanged();
}
static void SkCmd_MainMenuBackground(int* cmd){
 const char* arg=CmdArg(cmd,1);if(CmdArgC(cmd)>1&&strcmp(arg,"0")&&strcmp(arg,"1")){ConEcho("Usage: skeeto_mainmenu_background [0|1]; Esc restores menus");return;}
 if(CmdArgC(cmd)>1&&!strcmp(arg,"0")){g_mainUiBackgroundOnly.store(false,std::memory_order_relaxed);g_mainUiRequest.store(1,std::memory_order_release);return;}
 g_mainUiBackgroundOnly.store(true,std::memory_order_relaxed);g_mainUiRequest.store(4,std::memory_order_release);
 ConEcho("Background view requested. Close console; Esc restores menus.");
}

static bool SurvivorGlowParseHex(const char* s, int* out) {
	if (!s || !out) return false;
	if (*s == '#') ++s;
	else if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
	if (strlen(s) != 6) return false;
	for (int i = 0; i < 6; ++i) if (!isxdigit((unsigned char)s[i])) return false;
	const unsigned rgb = strtoul(s, nullptr, 16);
	*out = RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
	return true;
}

static void SkCmd_SurvivorGlow(int* cmd, int character, const char* commandName) {
	if (character < 0 || character >= kTeamHudCharMax) return;
	bool changed = false;
	if (CmdArgC(cmd) >= 2) {
		const char* a = CmdArg(cmd, 1);
		int color = -1;
		if (!_stricmp(a, "default") || !_stricmp(a, "server") || !_stricmp(a, "off") || !strcmp(a, "-1")) {
			color = -1;
			changed = true;
		} else if (!_stricmp(a, "preset") || !_stricmp(a, "skt")) {
			color = kSurvivorGlowPreset[character];
			changed = true;
		} else if (CmdArgC(cmd) >= 4) {
			const int r = atoi(CmdArg(cmd, 1));
			const int g = atoi(CmdArg(cmd, 2));
			const int b = atoi(CmdArg(cmd, 3));
			if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
				color = RGB(r, g, b);
				changed = true;
			}
		} else if (SurvivorGlowParseHex(a, &color)) {
			changed = true;
		}
		if (changed) {
			g_survivorGlowColor[character] = color;
			SurvivorGlowConfigChanged();
			SaveSettings();
		}
	}
	const int color = g_survivorGlowColor[character];
	char b[192]{};
	if (color < 0)
		snprintf(b, sizeof(b), "%s default  (RGB: %s R G B | preset | default)", commandName, commandName);
	else
		snprintf(b, sizeof(b), "%s %d %d %d  (#%02X%02X%02X)", commandName,
			color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF,
			color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF);
	ConEcho(b);
}


bool WorldNamesParseInt(const char* text,int lo,int hi,int* out) {
 if(!text||!*text||!out) return false;
 char* end=nullptr;const long value=strtol(text,&end,10);
 if(!end||*end||value<lo||value>hi) return false;
 *out=(int)value;return true;
}
#include "skeeto_nativeui_commands.h"
static void SkCmd_Plugins(int* cmd) {
    const int argc=CmdArgC(cmd);const char* action=CmdArg(cmd,1);
    if(argc==2 && !_stricmp(action,"status")){
        const auto c=skplugins::Stats();char text[320]{};
        snprintf(text,sizeof(text),"[Skeeto plugins] next_start=%d started=%d loading=%d count=%u limit=%d loads=%u init=%u builds=%u actions=%u pending=%d",
            g_optPluginPlatform?1:0,skplugins::Started()?1:0,skplugins::Loading()?1:0,skplugins::Count(),skplugins::Limited()?1:0,
            c.loads,c.inits,c.builds,c.actions,skplugins::Pending()?1:0);ConEcho(text);
        for(unsigned i=0;i<skplugins::Count();++i){const auto* p=skplugins::At(i);
            snprintf(text,sizeof(text),"[Skeeto plugins] slot=%u id=%s state=%u error=%u menu=%d",i+1,p->id,(unsigned)p->state,p->error,p->hasMenu?1:0);ConEcho(text);}
        return;
    }
    if(argc==2 && (!_stricmp(action,"on") || !_stricmp(action,"off"))){
        g_optPluginPlatform=!_stricmp(action,"on");g_settingsDirty=true;g_settingsSaveAt=GetTickCount()+400;MenuMarkDirty();
        ConEcho("[Skeeto plugins] Startup setting changed; takes effect after a full game restart.");return;
    }
    if(argc==2 && !_stricmp(action,"refresh")){PluginMenuRefresh();return;}
    if(argc==1 || (argc==2 && !_stricmp(action,"open"))){
        if(!g_menuVisible)MenuToggle();
        if(g_menuVisible){MenuReturnReset();g_menuPage=kMenuPagePluginPlatform;g_menuSub=0;MenuMarkDirty();}
        return;
    }
    ConEcho("skeeto_plugins: open | status | on | off | refresh (on/off apply next process)");
}

static void SkCmd_WorldNamesColor(int* cmd) {
 const int argc=CmdArgC(cmd);
 if(argc==2&&!_stricmp(CmdArg(cmd,1),"default")) g_teamWorldNamesColor=RGB(210,235,255);
 else if(argc==4) {
  int r=0,g=0,b=0;
  if(!WorldNamesParseInt(CmdArg(cmd,1),0,255,&r)||!WorldNamesParseInt(CmdArg(cmd,2),0,255,&g)||!WorldNamesParseInt(CmdArg(cmd,3),0,255,&b)) {ConEcho("[Skeeto] Usage: skeeto_world_names_color R G B (0..255) | default");return;}
  g_teamWorldNamesColor=RGB(r,g,b);
 } else if(argc!=1) {ConEcho("[Skeeto] Usage: skeeto_world_names_color R G B | default");return;}
 if(argc!=1) SaveSettings();
 char out[128]{};snprintf(out,sizeof(out),"skeeto_world_names_color %d %d %d",GetRValue(g_teamWorldNamesColor),GetGValue(g_teamWorldNamesColor),GetBValue(g_teamWorldNamesColor));ConEcho(out);
}
static void SkCmd_WorldNamesSize(int* cmd) {
 if(CmdArgC(cmd)==2) {
  int value=0;
  if(!_stricmp(CmdArg(cmd,1),"default")) value=14;
  else if(!WorldNamesParseInt(CmdArg(cmd,1),12,22,&value)) {ConEcho("[Skeeto] Usage: skeeto_world_names_size 12..22 | default");return;}
  g_teamWorldNamesSize=(value+1)&~1;SaveSettings();
 } else if(CmdArgC(cmd)!=1) {ConEcho("[Skeeto] Usage: skeeto_world_names_size 12..22 | default");return;}
 char out[96]{};snprintf(out,sizeof(out),"skeeto_world_names_size %d",g_teamWorldNamesSize);ConEcho(out);
}

static void SkCmd_GlowNick(int* c)     { SkCmd_SurvivorGlow(c, 0, "skeeto_glow_nick"); }
static void SkCmd_GlowRochelle(int* c) { SkCmd_SurvivorGlow(c, 1, "skeeto_glow_rochelle"); }
static void SkCmd_GlowCoach(int* c)    { SkCmd_SurvivorGlow(c, 2, "skeeto_glow_coach"); }
static void SkCmd_GlowEllis(int* c)    { SkCmd_SurvivorGlow(c, 3, "skeeto_glow_ellis"); }
static void SkCmd_GlowBill(int* c)     { SkCmd_SurvivorGlow(c, 4, "skeeto_glow_bill"); }
static void SkCmd_GlowZoey(int* c)     { SkCmd_SurvivorGlow(c, 5, "skeeto_glow_zoey"); }
static void SkCmd_GlowFrancis(int* c)  { SkCmd_SurvivorGlow(c, 6, "skeeto_glow_francis"); }
static void SkCmd_GlowLouis(int* c)    { SkCmd_SurvivorGlow(c, 7, "skeeto_glow_louis"); }

static void SkCmd_Spotlight(int*) {
	SpotlightVisionSetEnabled(!g_optSpotlightVision, true);
	ConEcho(g_optSpotlightVision
		? "[Skeeto] Spotlight Vision: ON"
		: "[Skeeto] Spotlight Vision: OFF");
}

static void* RegisterSkeetoIntConVar(const char* name, const char* help,
	int initial, int defaultValue, int lo, int hi) {
	if (!g_cvar || !name || !name[0]) return nullptr;
	if (void* existing = CvarFind(name)) return existing;
	// L4D2 ConVar layout is confirmed elsewhere in this module by its parent and
	// value offsets. Reuse the engine-owned ConVar vtables and register fixed,
	// process-lifetime objects with buffers large enough for every legal value.
	void* prototype = CvarFind("volume");
	if (!prototype || !PtrCommitted(prototype)) {
		Log("WARN: ConVar prototype unavailable for '%s'", name);
		return nullptr;
	}
	uint8_t* mem = (uint8_t*)malloc(96);
	char* value = (char*)malloc(16);
	char* defaultText = (char*)malloc(16);
	if (!mem || !value || !defaultText) {
		if (mem) free(mem);
		if (value) free(value);
		if (defaultText) free(defaultText);
		return nullptr;
	}
	memset(mem, 0, 96);
	snprintf(value, 16, "%d", initial);
	snprintf(defaultText, 16, "%d", defaultValue);
	*(void**)(mem + 0x00) = *(void**)((uint8_t*)prototype + 0x00);
	*(const char**)(mem + 0x0C) = name;
	*(const char**)(mem + 0x10) = help;
	*(int*)(mem + 0x14) = kFCvarArchive;
	*(void**)(mem + 0x18) = *(void**)((uint8_t*)prototype + 0x18);
	*(void**)(mem + 0x1C) = mem;
	*(const char**)(mem + 0x20) = defaultText;
	*(char**)(mem + 0x24) = value;
	*(int*)(mem + 0x28) = 16;
	*(float*)(mem + 0x2C) = (float)initial;
	*(int*)(mem + 0x30) = initial;
	*(bool*)(mem + 0x34) = true;
	*(float*)(mem + 0x38) = (float)lo;
	*(bool*)(mem + 0x3C) = true;
	*(float*)(mem + 0x40) = (float)hi;
	using RegisterFn = void(__thiscall*)(void*, void*);
	auto registerFn = (RegisterFn)VGet(g_cvar, 6);
	if (!registerFn || !IsExec((void*)registerFn)) {
		Log("WARN: ConVar register entry unavailable for '%s'", name);
		free(defaultText);
		free(value);
		free(mem);
		return nullptr;
	}
	registerFn(g_cvar, mem);
	void* var = CvarFind(name);
	if (!var) {
		Log("WARN: ConVar registration failed for '%s'", name);
		return nullptr;
	}
	Log("cvar '%s' registered value=%d range=%d..%d", name, initial, lo, hi);
	return var;
}

static void RegisterSkeetoBackgroundVolumeConVar() {
	if (g_backgroundVolumeVar) return;
	g_backgroundVolumeVar = RegisterSkeetoIntConVar("skeeto_background_volume",
		"Global Skeeto MP4 background volume (0-100)", g_backgroundVolume, 100, 0, 100);
}

static void RegisterSkeetoAudioMixerConVars() {
	static const char* const names[kAudioMixerConVarCount] = {
		"skeeto_audio_mixer_enabled",
		"skeeto_audio_gunfire_volume", "skeeto_audio_weapon_handling_volume",
		"skeeto_audio_melee_volume", "skeeto_audio_chainsaw_volume",
		"skeeto_audio_footstep_volume", "skeeto_audio_survivor_voice_volume",
		"skeeto_audio_special_infected_volume", "skeeto_audio_common_infected_volume",
		"skeeto_audio_tank_volume", "skeeto_audio_witch_volume",
		"skeeto_audio_explosion_volume", "skeeto_audio_throwable_volume",
		"skeeto_audio_ambient_volume", "skeeto_audio_ui_volume",
		"skeeto_audio_vehicle_volume", "skeeto_audio_item_volume",
		"skeeto_audio_script_cue_volume",
		"skeeto_audio_hit_sfx_volume",
		"skeeto_safe_music_volume",
		"skeeto_last_music_volume",
	};
	static const char* const help[kAudioMixerConVarCount] = {
		"Enable Skeeto Audio Mixer category processing (0-1)",
		"Skeeto gunfire volume (0-100)", "Skeeto weapon handling volume (0-100)",
		"Skeeto melee volume (0-100)", "Skeeto chainsaw volume (0-100)",
		"Skeeto footstep volume (0-100)", "Skeeto survivor voice volume (0-100)",
		"Skeeto special infected volume (0-100)", "Skeeto common infected volume (0-100)",
		"Skeeto Tank volume (0-100)", "Skeeto Witch volume (0-100)",
		"Skeeto explosion volume (0-100)", "Skeeto throwable volume (0-100)",
		"Skeeto ambient volume (0-100)", "Skeeto UI volume (0-100)",
		"Skeeto vehicle volume (0-100)", "Skeeto item volume (0-100)",
		"Skeeto ammo cue volume for dry fire, low ammo and magazine drops (0-100)",
		"Skeeto hit feedback SFX volume (0-100)",
		"Skeeto custom safe-room completion music volume (0-100)",
		"Skeeto last-survivor Rainie Love music volume (0-100)",
	};
	g_audioMixerVars[0] = RegisterSkeetoIntConVar(names[0], help[0],
		g_optClientSoundVolume ? 1 : 0, 0, 0, 1);
	for (int i = 1; i < kAudioMixerConVarCount; ++i) {
		int* value = AudioMixerPercentPtr(i);
		g_audioMixerVars[i] = RegisterSkeetoIntConVar(names[i], help[i],
			value ? *value : 100, 100, 0, 100);
	}
}

static bool FastLoadAsyncRead(const char* name,int* n,float* f) {
	void* var=CvarFind(name);
	return var && CvarReadPair(var,n,f);
}
static bool FastLoadAsyncWrite(const char* name,int n,float f) {
	// The retail loaders poll numeric fields directly. One write per switch that
	// was off, at each load edge. No callback/string edits and no writes during play.
	void* var=CvarFind(name);
	if(!var || !CvarPokePair(var,n,f))return false;
	int actualInt=0;float actualFloat=0;
	return CvarReadPair(var,&actualInt,&actualFloat) && actualInt==n && actualFloat==f;
}
// Both helpers run only at loading metadata edges on the admitted owner thread.
static void FastLoadVpkTarget() {
	using Fn=const char*(__thiscall*)(void*);
	auto* module=(uint8_t*)GetModuleHandleA("engine.dll");
	void* fn=g_engine?VGet(g_engine,52):nullptr;
	// Retail VEngineClient013 slot52 returns clientstate+0xe0 once state>=2.
	uint8_t expected[]={0x80,0x3d,0,0,0,0,0,0x74,0x06,0xb8,0,0,0,0,0xc3,0xe8,0xcc,0x3a,0x02,0,0x83,0x78,0x68,0x02,0x7d,0x06,0xb8,0,0,0,0,0xc3,0xe8,0xbb,0x3a,0x02,0,0x05,0xe0,0,0,0,0xc3};
	if(!module||fn!=module+0x5f1c0){++skvpkexp::g_controller.stats.failures;return;}
	uintptr_t p=uintptr_t(module+0x645680);memcpy(expected+2,&p,4);
	p=uintptr_t(module+0x35a658);memcpy(expected+10,&p,4);
	p=uintptr_t(module+0x3504a0);memcpy(expected+27,&p,4);uint8_t actual[sizeof(expected)]{};
	if(!skmem::Copy(actual,fn,sizeof(actual))||memcmp(actual,expected,sizeof(actual))){++skvpkexp::g_controller.stats.failures;return;}
	skvpkexp::g_controller.SetMap(((Fn)fn)(g_engine));
}
static int FastLoadVpkMission(const char* name,const char* map,skvpkexp::MapSet& campaign) {
	if(strchr(name,'/')||strchr(name,'\\')||strstr(name,".."))return -1;
	char path[100]{};snprintf(path,sizeof(path),"missions/%s.txt",name);void* data=nullptr;int size=0;
	// GAME reads recurse into the existing splitter. Preserve its outer one-key
	// cache only for these <=128 cold metadata reads, never on ordinary queries.
	const auto saved=skload::g_pathCache;
	const bool read=DlcReadGameBinaryLimited(nullptr,path,&data,&size,65536);
	skload::g_pathCache=saved;
	if(!read)return -1;
	const int result=skvpkexp::MissionContains((const char*)data,size,map,campaign);free(data);return result;
}
static void FastLoadAsyncEdge(bool loading) {
	if(loading) {
		// Drop the previous map here. Do not SetMap from VEngineClient slot 52:
		// that path can still return the last chapter while the loading image is
		// already up, and "skip other map packs" would classify this load against
		// the old campaign. The current map is set by LevelInitPreEntity or
		// ObserveBsp once the new chapter is actually known.
		if(skvpkexp::g_controller.enabled) skvpkexp::g_controller.BeginLoad();
		if(EngDrawingLoading()) {
			skload::g_nativePreload.Begin();
			const unsigned experiments=(skload::g_mode.load(std::memory_order_relaxed)>>8)&7u;
			if(experiments) {
				auto& lease=skload::g_loadingExperiments;
				lease.read=FastLoadAsyncRead;lease.write=FastLoadAsyncWrite;lease.Begin(experiments);
			}
		}
	} else {
		const bool asyncDone=skload::g_nativePreload.Complete();
		const bool experimentsDone=skload::g_loadingExperiments.Complete();
		if(!asyncDone || !experimentsDone)skload::g_status=skload::Status::PatchFailed;
	}
}
static void FastLoadBindNativeAsync() {
	static bool checked=false;
	if(checked)return;
	checked=true;
	auto* module=reinterpret_cast<uint8_t*>(GetModuleHandleW(L"datacache.dll"));
	void* object=GetIface("datacache.dll","MDLCache004");
	uintptr_t table=0;
	if(!module || !object || !skmem::Copy(&table,object,4) || table!=uintptr_t(module+0x2ad14))return;
	// Retail x86 SHA256 520aa669...25a4b9: MDLCache004 slot 29,
	// void __thiscall FinishPendingLoads(void*), RVA f3a0; REA ev_1b86b4f3.
	uint8_t wanted[]{0x55,0x8b,0xec,0x51,0x53,0x8b,0xd9,0xff,0x15,0x0c,0xa1,0x02,0x10,0x84,0xc0,0x74};
	const uintptr_t relocated=uintptr_t(module+0x2a10c);
	memcpy(wanted+9,&relocated,4);
	uint8_t actual[sizeof(wanted)]{};uintptr_t target=0;
	if(!skmem::Copy(&target,reinterpret_cast<void*>(table+29*4),4) || target!=uintptr_t(module+0xf3a0)
		|| !skmem::Copy(actual,module+0xf3a0,sizeof(actual)) || memcmp(actual,wanted,sizeof(actual)))return;
	HMODULE engine=GetModuleHandleA("engine.dll"),client=GetModuleHandleA("client.dll");MODULEINFO engineInfo{},clientInfo{};
	if(!engine || !client || !GetModuleInformation(GetCurrentProcess(),engine,&engineInfo,sizeof(engineInfo))
		|| !GetModuleInformation(GetCurrentProcess(),client,&clientInfo,sizeof(clientInfo))
		|| !skload::g_staticPropGroups.Bind(static_cast<uint8_t*>(engineInfo.lpBaseOfDll),engineInfo.SizeOfImage,
			static_cast<uint8_t*>(clientInfo.lpBaseOfDll),clientInfo.SizeOfImage))return;
	auto& native=skload::g_nativePreload;
	native.object=object;native.read=FastLoadAsyncRead;native.write=FastLoadAsyncWrite;
	native.finish=reinterpret_cast<decltype(native.finish)>(module+0xf3a0);
}
static void FastLoadBeginLocalReady(bool background) {
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (GetCurrentThreadId()!=skload::g_ownerThread.load(std::memory_order_relaxed)) {
		if (!background && (skload::g_mode.load(std::memory_order_relaxed)&64u))
			skload::g_localReadyForeignThread.fetch_add(1,std::memory_order_relaxed);
		return;
	}
	if (skload::g_localReadyEndPending.exchange(false,std::memory_order_acq_rel)) skload::EndLocalReadyDelay();
	if (background || !(skload::g_mode.load(std::memory_order_relaxed)&64u)) return;
	MODULEINFO info{};
	HMODULE module=GetModuleHandleA("server.dll");
	if (!module || !GetModuleInformation(GetCurrentProcess(),module,&info,sizeof(info))) {
		++skload::g_localReadyDelay.failures;skload::g_localReadyDelay.status=skload::Status::Unsupported;return;
	}
	skload::g_localReadyDelay.Begin(static_cast<uint8_t*>(info.lpBaseOfDll),info.SizeOfImage);
}
static void FastLoadGamePump() {
	static bool transitionWanted = false;
	if (!g_fastLoadSettings.enabled
		&& !transitionWanted && !skload::g_localTransitionWait.owned
		&& !g_fastLoadLocalLevelEdge.load(std::memory_order_acquire)
		&& !g_fastLoadLocalTransitionPending.load(std::memory_order_acquire)
		&& !skload::g_installed && !skload::g_pathInstalled && !skload::g_waitSuppressed && !skload::g_finishedInstalled && !skload::g_readInstalled
		&& g_fastLoadCommand.load(std::memory_order_acquire) < 0
		&& g_fastLoadDiagCommand.load(std::memory_order_acquire) < 0
		&& !g_fastLoadReport.load(std::memory_order_acquire) && !g_fastLoadReset.load(std::memory_order_acquire)) return;
	// Native redraw synchronously invokes Paint. Leave all requests queued until
	// outside that call, before changing options or the cached configure edge.
	if(skload::g_inside)return;
	// A foreign shutdown requests one owner-thread close. Connection/host flags
	// can be false during early loading and are not shutdown evidence.
	if(skload::g_localReadyEndPending.load(std::memory_order_relaxed)
		&& skload::g_localReadyEndPending.exchange(false,std::memory_order_acq_rel)) skload::EndLocalReadyDelay();
	const int command = g_fastLoadCommand.exchange(-1, std::memory_order_acq_rel);
	const int diag = g_fastLoadDiagCommand.exchange(-1, std::memory_order_acq_rel);
	if(command>=0) {
		g_fastLoadSettings.enabled=(command&1)!=0;g_fastLoadSettings.pathReuse=(command&2)!=0;
		g_fastLoadSettings.vpkSkip=(command&4)!=0;
		g_fastLoadSettings.asyncMesh=g_fastLoadSettings.asyncCollide=(command&8)!=0;
		g_fastLoadSettings.asyncAnims=(command&256)!=0;
		g_fastLoadSettings.wait=(command&16)!=0;g_fastLoadSettings.localReady=(command&32)!=0;
		g_fastLoadSettings.earlyView=(command&64)!=0;skload::g_requestedMode=~0u;
		g_fastLoadSettings.localTransition=(command&128)!=0;
		g_fastLoadSettings.lessModelData=(command&512)!=0;g_fastLoadSettings.lessTouch=(command&1024)!=0;g_fastLoadSettings.lessPreload=(command&2048)!=0;
		g_fastLoadSettings.mapPacks=(command&4096)!=0;g_fastLoadSettings.fileFilter=(command&8192)!=0;
		g_fastLoadSettings.lessTextureWarmup=(command&16384)!=0;
	}
	if(diag>=0)g_fastLoadSettings.diag=diag!=0;
	const bool wantTransition=SkeetoFeaturesOn() && g_fastLoadSettings.enabled && g_fastLoadSettings.localTransition;
	const bool levelEdge=g_fastLoadLocalLevelEdge.exchange(false,std::memory_order_acq_rel);
	const bool transitionPending=g_fastLoadLocalTransitionPending.exchange(false,std::memory_order_acq_rel);
	if(levelEdge || transitionPending || wantTransition!=transitionWanted) {
		if(wantTransition!=transitionWanted) {
			transitionWanted=wantTransition;
			g_fastLoadLocalTransitionEnabled.store(wantTransition,std::memory_order_release);
		}
		auto& local=skload::g_localTransitionWait;
		void* module=GetModuleHandleA("server.dll");
		local.read=FastLoadAsyncRead;local.write=FastLoadAsyncWrite;
		const bool localLevel=g_fastLoadLocalLevel.load(std::memory_order_relaxed);
		if(!wantTransition || !localLevel) local.End(module);
		else {
			// A foreign shutdown can be followed by the next LevelInit before
			// Paint sees the false level edge; close the previous lease here.
			if(levelEdge && local.owned) local.End(module);
			if(transitionPending) local.Begin(module);
		}
	}
	const unsigned vpkWant=SkeetoFeaturesOn()&&g_fastLoadSettings.enabled?((g_fastLoadSettings.mapPacks?1u:0u)|(g_fastLoadSettings.fileFilter?2u:0u)):0u;
	skvpkexp::g_controller.Configure(vpkWant);skvpkexp::g_controller.mission=FastLoadVpkMission;
	const unsigned asyncWant=(g_fastLoadSettings.asyncMesh?1u:0u)|(g_fastLoadSettings.asyncCollide?2u:0u)|(g_fastLoadSettings.asyncAnims?4u:0u);
	skload::g_nativeAsyncWant.store(asyncWant,std::memory_order_relaxed);
	const unsigned mode=SkeetoFeaturesOn()?skload::ConfiguredMode(g_fastLoadSettings.enabled,g_fastLoadSettings.pathReuse,
		g_fastLoadSettings.vpkSkip||vpkWant!=0,asyncWant!=0,g_fastLoadSettings.wait,g_fastLoadSettings.localReady,g_fastLoadSettings.earlyView,g_fastLoadSettings.diag,
		(g_fastLoadSettings.lessModelData?1u:0u)|(g_fastLoadSettings.lessTouch?2u:0u)|(g_fastLoadSettings.lessPreload?4u:0u)|(g_fastLoadSettings.lessTextureWarmup?8u:0u),vpkWant):0u;
	if(mode&32u)FastLoadBindNativeAsync();
	skload::g_loadingEdge=FastLoadAsyncEdge;
	skload::Configure(mode, g_engineVgui);
	if (g_fastLoadReset.exchange(false, std::memory_order_acq_rel)) skload::ClearStats();
	if (mode) skload::Observe(g_paintLoading.load(std::memory_order_relaxed),
		g_paintInGame.load(std::memory_order_relaxed), GetTickCount());
	if (!g_fastLoadReport.exchange(false, std::memory_order_acq_rel)) return;
	const auto& s = skload::g_stats;
	char text[384]{};
	const auto& x=skvpkexp::g_controller;const auto& xs=x.stats;
	snprintf(text,sizeof(text),"[Skeeto VPK Experiments] wanted=%u active=%u map=%s builds=%llu names=%llu map_skipped=%llu file_queries=%llu file_rejected=%llu mission_reads=%llu unknown=%llu failures=%llu",
		x.requested,x.enabled,x.map,(unsigned long long)xs.builds,(unsigned long long)xs.names,(unsigned long long)xs.mapSkipped,
		(unsigned long long)xs.fileQueries,(unsigned long long)xs.fileRejected,(unsigned long long)xs.missionReads,(unsigned long long)xs.unknown,(unsigned long long)xs.failures);ConEcho(text);
	snprintf(text,sizeof(text),"[Skeeto VPK File] native_checks=%llu memo_hits=%llu",
		(unsigned long long)xs.fileChecks,(unsigned long long)xs.fileHits);ConEcho(text);
	const auto& texture=sktexturewarm::g_controller;
	snprintf(text,sizeof(text),"[Skeeto Load Texture] active=%d status=%d skipped=%llu failures=%u",texture.installed?1:0,int(texture.status),(unsigned long long)texture.skipped,texture.failures);ConEcho(text);
	const auto& e=skload::g_loadingExperiments;
	snprintf(text,sizeof(text),"[Skeeto Load Experiments] data=%d touch=%d preload=%d owned=%d writes=%u restores=%u conflicts=%u failures=%u",
		g_fastLoadSettings.lessModelData?1:0,g_fastLoadSettings.lessTouch?1:0,g_fastLoadSettings.lessPreload?1:0,e.active?1:0,e.writes,e.restores,e.conflicts,e.failures);ConEcho(text);
	snprintf(text,sizeof(text),"[Skeeto Load Options] master=%d paths=%d vpk=%d mesh=%d collide=%d anim=%d background=%d local_start=%d early_view=%d local_transition=%d diagnostics=%d",
		g_fastLoadSettings.enabled?1:0,g_fastLoadSettings.pathReuse?1:0,g_fastLoadSettings.vpkSkip?1:0,
		g_fastLoadSettings.asyncMesh?1:0,g_fastLoadSettings.asyncCollide?1:0,g_fastLoadSettings.asyncAnims?1:0,
		g_fastLoadSettings.wait?1:0,g_fastLoadSettings.localReady?1:0,g_fastLoadSettings.earlyView?1:0,g_fastLoadSettings.localTransition?1:0,g_fastLoadSettings.diag?1:0);
	ConEcho(text);
	const auto& transition=skload::g_localTransitionWait;
	snprintf(text,sizeof(text),"[Skeeto Load Transition] active=%d status=%d writes=%u restores=%u failures=%u conflicts=%u local_level=%d",
		transition.owned?1:0,int(transition.status),transition.writes,transition.restores,transition.failures,transition.conflicts,
		g_fastLoadLocalLevel.load(std::memory_order_relaxed)?1:0);
	ConEcho(text);
	snprintf(text, sizeof(text), "[Skeeto Load] requested=%u active=%u status=%d calls=%llu drawn=%llu redraw_ms=%.3f",
		mode, skload::g_mode.load(std::memory_order_relaxed), int(skload::g_status),
		(unsigned long long)s.calls, (unsigned long long)s.drawn, skload::DrawMilliseconds());
	ConEcho(text);
	snprintf(text, sizeof(text), "[Skeeto Load] progress_to_ingame_paint_ms=%u complete=%d reentries=%u (proxy interval; not full local load or server wait)",
		s.progressToPaintMs, s.completed ? 1 : 0, s.reentries);
	ConEcho(text);
	snprintf(text, sizeof(text), "[Skeeto Load Paths] calls=%llu repeated=%llu hits=%llu bypass=%llu native_calls=%llu samples=%llu sampled_native_ms=%.3f path_status=%d path_active=%d wait_status=%d wait_active=%d wait_edges=%u finish_status=%d finish_calls=%u finish_thread=%lu owner_thread=%lu",
		(unsigned long long)s.pathCalls, (unsigned long long)s.pathCandidates, (unsigned long long)s.pathHits,
		(unsigned long long)s.pathBypasses, (unsigned long long)s.pathNativeCalls, (unsigned long long)s.pathSamples,
		skload::PathMilliseconds(), int(skload::g_pathStatus),
		skload::g_pathInstalled ? 1 : 0, int(skload::g_waitStatus), skload::g_waitSuppressed ? 1 : 0, s.waitEdges,
		int(skload::g_finishedStatus), s.finishedCalls, skload::g_finishedThread.load(std::memory_order_relaxed), skload::g_ownerThread.load(std::memory_order_relaxed));
	ConEcho(text);
	snprintf(text, sizeof(text), "[Skeeto Load IO] vpk_reads=%llu bytes=%llu small_le_4k=%llu failures=%llu samples=%llu sampled_read_ms=%.3f read_status=%d read_active=%d (main-thread API reads; includes OS cache)",
		(unsigned long long)s.readCalls, (unsigned long long)s.readBytes, (unsigned long long)s.readSmall,
		(unsigned long long)s.readFailures, (unsigned long long)s.readSamples, skload::ReadMilliseconds(),
		int(skload::g_readStatus), skload::g_readInstalled ? 1 : 0);
	ConEcho(text);
	snprintf(text, sizeof(text), "[Skeeto Load Index] active=%d status=%d queries=%llu rejected=%llu builds=%llu nodes=%llu build_ms=%.3f bypass=%llu verified=%llu mismatches=%llu mutations=%u mutation_thread=%lu",
		skload::g_pathInstalled && skload::g_pathUsesCandidate ? 1 : 0,int(skload::g_candidateStatus),
		(unsigned long long)s.indexQueries,(unsigned long long)s.indexRejected,(unsigned long long)s.indexBuilds,
		(unsigned long long)s.indexNodes,skload::g_frequency.QuadPart ? 1000.0 * double(s.indexTicks) / double(skload::g_frequency.QuadPart) : 0.0,
		(unsigned long long)s.indexBypasses,(unsigned long long)s.indexVerified,(unsigned long long)s.indexMismatches,
		skload::g_candidateMutations.load(),skload::g_candidateMutationThread.load());
	ConEcho(text);
	snprintf(text, sizeof(text), "[Skeeto Load Loops] lists=%llu rejected_calls=%llu avoided_calls=%llu",
		(unsigned long long)s.candidateLists,(unsigned long long)s.loopRejected,(unsigned long long)s.loopSkipped);
	ConEcho(text);
	snprintf(text,sizeof(text),"[Skeeto Load Async] bound=%d active=%d begins=%llu writes=%llu restores=%llu failures=%llu conflicts=%llu finish_ms=%.3f group_failures=%u",
		skload::g_nativePreload.object?1:0,skload::g_nativePreload.active?1:0,
		(unsigned long long)s.asyncBegins,(unsigned long long)s.asyncWrites,(unsigned long long)s.asyncRestores,
		(unsigned long long)s.asyncFailures,(unsigned long long)s.asyncConflicts,
		skload::g_frequency.QuadPart ? 1000.0*double(s.asyncFinishTicks)/double(skload::g_frequency.QuadPart):0.0,
		skload::g_staticPropGroups.failures);
	ConEcho(text);
	const auto& local=skload::g_localReadyDelay;
	snprintf(text,sizeof(text),"[Skeeto Load Local] active=%d status=%d begins=%u restores=%u failures=%u conflicts=%u begin_thread=%lu end_thread=%lu foreign_thread=%u",
		local.owned?1:0,int(local.status),local.begins,local.restores,local.failures,local.conflicts,
		local.beginThread,local.endThread,skload::g_localReadyForeignThread.load(std::memory_order_relaxed));
	ConEcho(text);
	const auto& view=skload::g_earlyGameView;
	snprintf(text,sizeof(text),"[Skeeto Load View] active=%d status=%d writes=%u restores=%u failures=%u conflicts=%u",
		view.owned?1:0,int(view.status),view.writes,view.restores,view.failures,view.conflicts);
	ConEcho(text);
}
static bool SkCmdParseBoundedAt(const int* cmd, int index, int lo, int hi, int* out);
static void SkCmd_FastLoad(int* cmd) {
	int mask=0;
	if(CmdArgC(cmd)!=2 || !SkCmdParseBoundedAt(cmd,1,0,32767,&mask)) {
		ConEcho("usage: skeeto_fast_load mask (1=master, 2=paths, 4=VPK, 8=mesh and collision async, 16=background, 32=local start wait, 64=early game view, 128=local transition wait, 256=animation async, 512=reduce forced model caching, 1024=reduce model warm-up, 2048=reduce forced preloading, 4096=skip other map packs, 8192=file filter, 16384=reduce forced texture warm-up; combine; session only)");return;
	}
	g_fastLoadCommand.store(mask, std::memory_order_release);
	// Main-menu/minimized Paint can stop. Apply on the established Paint thread
	// when the engine invokes the command there; other callers only queue it.
	if (GetCurrentThreadId() == skload::g_ownerThread && !skload::g_inside) FastLoadGamePump();
}
static void SkCmd_LoadProbe(int* cmd) {
	const char* arg = CmdArgC(cmd) == 2 ? CmdArg(cmd, 1) : "status";
	if (CmdArgC(cmd) > 2) { ConEcho("usage: skeeto_load_probe [0|1|reset|status]"); return; }
	if (!strcmp(arg, "0") || !strcmp(arg, "1")) g_fastLoadDiagCommand.store(arg[0] == '1' ? 1 : 0, std::memory_order_release);
	else if (!strcmp(arg, "reset")) g_fastLoadReset.store(true, std::memory_order_release);
	else if (!strcmp(arg, "status")) g_fastLoadReport.store(true, std::memory_order_release);
	else ConEcho("usage: skeeto_load_probe [0|1|reset|status]");
	if (GetCurrentThreadId() == skload::g_ownerThread && !skload::g_inside) FastLoadGamePump();
}

static void SkCmd_BackgroundPause(int* cmd) {
	int value=2;
	if(CmdArgC(cmd)>2||(CmdArgC(cmd)>1&&!SkCmdParseBoundedAt(cmd,1,0,1,&value))){ConEcho("[Skeeto] Usage: skeeto_background_pause [0|1] (no argument: toggle)");return;}
	g_backgroundPauseRequest.store(value,std::memory_order_release);
}

static void SkCmd_BackgroundToggle(int*) {
	g_optBackgroundEngine = !g_optBackgroundEngine;
	BackgroundApplyConfig();
	if (g_optBackgroundEngine
		&& g_backgroundCoreInitialized.load(std::memory_order_acquire)
		&& !g_backgroundShutdownPending.load(std::memory_order_acquire)
		&& SkeetoBackgroundCount() <= 0)
		SkeetoBackgroundScan();
	SaveSettings();
	ConEcho(g_optBackgroundEngine
		? "[Skeeto] Background Engine: ON"
		: "[Skeeto] Background Engine: OFF");
}

static void SkCmd_BackgroundReload(int*) {
	if (!g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		ConEcho("[Skeeto] Background Engine is OFF. Enable it before scanning.");
		return;
	}
	const bool ok = SkeetoBackgroundReload();
	const char* current = SkeetoBackgroundCurrentId();
	strncpy(g_backgroundId, current ? current : "", sizeof(g_backgroundId) - 1);
	g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
	SaveSettings();
	char out[128]{};
	snprintf(out, sizeof(out), "[Skeeto] Background scan: %d asset(s)%s",
		SkeetoBackgroundCount(), ok ? "" : " (none)");
	ConEcho(out);
}

static void SkCmd_BackgroundNext(int*) {
	if (!g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		ConEcho("[Skeeto] Background Engine is OFF. Enable it before selecting assets.");
		return;
	}
	if (!SkeetoBackgroundNext()) {
		ConEcho("[Skeeto] No background assets found. Use skeeto_background_reload after installing one.");
		return;
	}
	const char* current = SkeetoBackgroundCurrentId();
	strncpy(g_backgroundId, current ? current : "", sizeof(g_backgroundId) - 1);
	g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
	SaveSettings();
	char out[192]{};
	snprintf(out, sizeof(out), "[Skeeto] Background: %s", SkeetoBackgroundCurrentName());
	ConEcho(out);
}

static bool SkCmdParseBoundedAt(const int* cmd, int index, int lo, int hi, int* out) {
	if (!out || CmdArgC(cmd) <= index) return false;
	const char* s = CmdArg(cmd, index);
	if (!s || !s[0]) return false;
	char* end = nullptr;
	const long v = strtol(s, &end, 10);
	if (!end || *end != 0 || v < lo || v > hi) return false;
	*out = (int)v;
	return true;
}

static void SkCmd_SpotlightBrightness(int* cmd) {
	if (CmdArgC(cmd) >= 2) {
		int v = 0;
		if (!SkCmdParseBoundedAt(cmd, 1, kSpotlightBrightnessMin, kSpotlightBrightnessMax, &v)) {
			ConEcho("usage: skeeto_spotlight_brightness 20-200");
			return;
		}
		g_spotlightBrightnessPct = v;
		SaveSettings();
	}
	char b[96]{};
	snprintf(b, sizeof(b), "[Skeeto] Spotlight brightness: %d%%", g_spotlightBrightnessPct);
	ConEcho(b);
}

static void SkCmd_SpotlightRadius(int* cmd) {
	if (CmdArgC(cmd) >= 2) {
		int v = 0;
		if (!SkCmdParseBoundedAt(cmd, 1, kSpotlightRadiusMin, kSpotlightRadiusMax, &v)) {
			ConEcho("usage: skeeto_spotlight_radius 250-1200");
			return;
		}
		g_spotlightRadius = v;
		SaveSettings();
	}
	char b[96]{};
	snprintf(b, sizeof(b), "[Skeeto] Spotlight radius: %d", g_spotlightRadius);
	ConEcho(b);
}

static void SkCmd_SpotlightColor(int* cmd) {
	if (CmdArgC(cmd) >= 2) {
		int r = 0, g = 0, b = 0;
		if (CmdArgC(cmd) != 4
			|| !SkCmdParseBoundedAt(cmd, 1, 0, 255, &r)
			|| !SkCmdParseBoundedAt(cmd, 2, 0, 255, &g)
			|| !SkCmdParseBoundedAt(cmd, 3, 0, 255, &b)) {
			ConEcho("usage: skeeto_spotlight_color R G B  (0-255)");
			return;
		}
		g_spotlightColorR = r;
		g_spotlightColorG = g;
		g_spotlightColorB = b;
		SaveSettings();
	}
	char out[112]{};
	snprintf(out, sizeof(out), "[Skeeto] Spotlight color: %d %d %d",
		g_spotlightColorR, g_spotlightColorG, g_spotlightColorB);
	ConEcho(out);
}

static void SkCmdPanelBgRgb(int* cmd, PanelStyle* style, const char* command) {
	if (!style || !command) return;
	if (CmdArgC(cmd) == 1) {
		char out[128]{};
		snprintf(out, sizeof(out), "[Skeeto] %s: %d %d %d", command, style->cr, style->cg, style->cb);
		ConEcho(out);
		return;
	}
	int r = 0, g = 0, b = 0;
	if (CmdArgC(cmd) != 4
		|| !SkCmdParseBoundedAt(cmd, 1, 0, 255, &r)
		|| !SkCmdParseBoundedAt(cmd, 2, 0, 255, &g)
		|| !SkCmdParseBoundedAt(cmd, 3, 0, 255, &b)) {
		char usage[128]{};
		snprintf(usage, sizeof(usage), "usage: %s R G B  (0-255)", command);
		ConEcho(usage);
		return;
	}
	style->cr = r;
	style->cg = g;
	style->cb = b;
	style->bg = kPsBgCustom;
	SaveSettings();
	MenuMarkDirty();
	char out[128]{};
	snprintf(out, sizeof(out), "[Skeeto] %s: %d %d %d", command, r, g, b);
	ConEcho(out);
}

static void SkCmd_TabBoardBgRgb(int* cmd) {
	SkCmdPanelBgRgb(cmd, &TabBoardDisplay().style, "skeeto_tab_board_bg_rgb");
}

static void SkCmd_ChapterStatsBgRgb(int* cmd) {
	SkCmdPanelBgRgb(cmd, &g_chapStatsSettings.style, "skeeto_chapter_stats_bg_rgb");
}

static void SkCmd_RenderProbe(int* cmd) {
	if (CmdArgC(cmd) >= 2 && !_stricmp(CmdArg(cmd, 1), "off")) {
		g_renderProbeUntil.store(0, std::memory_order_relaxed);
		ConEcho("[Skeeto] Render probe: OFF");
		return;
	}
	LARGE_INTEGER freq{};
	if (!QueryPerformanceFrequency(&freq) || freq.QuadPart <= 0) {
		g_renderProbeUntil.store(0, std::memory_order_relaxed);
		ConEcho("[Skeeto] Render probe unavailable: QPC frequency query failed");
		return;
	}
	g_renderProbeQpcFreq = freq.QuadPart;
	g_renderProbeFrames = 0;
	g_renderProbeSlowFrames = 0;
	g_renderProbeMaxTotalUs = 0;
	g_renderProbeMaxOrigUs = 0;
	g_renderProbeMaxSkeetoUs = 0;
	g_throwPredictDiag.probeMaxUs.store(0, std::memory_order_relaxed);
	g_renderProbeUntil.store(GetTickCount() + 10000u, std::memory_order_relaxed);
	ConEcho("[Skeeto] Render probe: sampling 10 seconds; run skeeto_dump_render_state afterwards");
}

static void SkCmd_DumpRenderState(int*) {
	char out[300]{};
	const DWORD now = GetTickCount();
	const DWORD until = g_renderProbeUntil.load(std::memory_order_relaxed);
	const DWORD remain = (until && (LONG)(until - now) > 0) ? (until - now) : 0;
	snprintf(out, sizeof(out),
		"[Skeeto] map ingame=%d loading=%d quiet=%d resetPending=%d cvarPending=%d paintDt=%lums",
		g_paintInGame.load(std::memory_order_relaxed) ? 1 : 0,
		g_paintLoading.load(std::memory_order_relaxed) ? 1 : 0,
		g_hudPostMissionQuiet ? 1 : 0,
		g_mapEnterGameThreadResetPending.load(std::memory_order_relaxed) ? 1 : 0,
		g_mapEnterCvarReapplyPending.load(std::memory_order_relaxed) ? 1 : 0,
		(unsigned long)g_paintLastDtMs.load(std::memory_order_relaxed));
	ConEcho(out);
	snprintf(out, sizeof(out),
		"[Skeeto] textures cache=%d creates=%d drawFaults=%u queryFaults=%u createFaults=%u invalid=%u xhairInvalid=%u",
		g_hudMatN, g_hudMatCreateTotal, g_surfTextureDrawFaults,
		g_surfTextureQueryFaults, g_surfTextureCreateFaults,
		g_hudMatInvalidations, g_texXhairInvalidations);
	ConEcho(out);
	const auto hudHide = HudHideDiagnostics();
	snprintf(out, sizeof(out),
		"[Skeeto] vgui bags=%d/%d/%d/%d/%d/%d searches=%u faults=%u visibleWrites=%u staleDrops=%u overlayOwned=%d",
		hudHide.team, hudHide.weapon, hudHide.pickup, hudHide.script, hudHide.progress, hudHide.tips,
		hudHide.searches, hudHide.faults, hudHide.bags.visibleCalls,
		hudHide.bags.totalIdentityDrops, g_overlayClearAt ? 1 : 0);
	ConEcho(out);
	snprintf(out, sizeof(out),
		"[Skeeto] probe frames=%u slow25ms=%u maxTotal=%.3fms maxOrig=%.3fms maxSkeeto=%.3fms remaining=%lums",
		g_renderProbeFrames, g_renderProbeSlowFrames,
		(double)g_renderProbeMaxTotalUs / 1000.0,
		(double)g_renderProbeMaxOrigUs / 1000.0,
		(double)g_renderProbeMaxSkeetoUs / 1000.0,
		(unsigned long)remain);
	ConEcho(out);
	snprintf(out, sizeof(out),
		"[Skeeto] throw preview simulations=%u tracesLast=%u tracesMax=%u candidatesLast=%u limited=%u probeMax=%.3fms onAttack=%d throwTimeOffset=%d handleLookup=%d",
		g_throwPredictDiag.simulations.load(std::memory_order_relaxed),
		g_throwPredictDiag.lastTraces.load(std::memory_order_relaxed),
		g_throwPredictDiag.maxTraces.load(std::memory_order_relaxed),
		g_throwPredictDiag.lastCandidates.load(std::memory_order_relaxed),
		g_throwPredictDiag.limited.load(std::memory_order_relaxed),
		(double)g_throwPredictDiag.probeMaxUs.load(std::memory_order_relaxed) / 1000.0,
		g_throwLandOnAttack ? 1 : 0, g_offThrowTime, g_handleLookupState);
	ConEcho(out);
	snprintf(out, sizeof(out), "[Skeeto] client threads: waitFaults=%u overlayShutdownWait=%lu inputAlive=%d",
		g_clientUiWaitFaults.load(), OverlayUiLastShutdownWait(), g_holdSemiHookAlive.load() ? 1 : 0);
	ConEcho(out);
}

static void SkCmd_BotNamesToggle(int* cmd) {
	if (CmdArgC(cmd) >= 2) {
		const char* value = CmdArg(cmd, 1);
		if (!strcmp(value, "1") || !_stricmp(value, "on"))
			g_optClientBotNames = true;
		else if (!strcmp(value, "0") || !_stricmp(value, "off"))
			g_optClientBotNames = false;
		else {
			ConEcho("usage: skeeto_bot_names 1|0");
			return;
		}
		SaveSettings();
		MenuMarkDirty();
	}
	ConEcho(g_optClientBotNames
		? "[Skeeto] Custom BOT names: ON"
		: "[Skeeto] Custom BOT names: OFF");
}

static void SkCmd_BotName(int* cmd, int role, const char* commandName) {
	if (role < 0 || role >= kBotNameCount || !commandName) return;
	if (CmdArgC(cmd) != 2) {
		char usage[192]{};
		snprintf(usage, sizeof(usage), "usage: %s \"name\"  |  %s reset",
			commandName, commandName);
		ConEcho(usage);
		return;
	}
	const char* value = CmdArg(cmd, 1);
	if (!_stricmp(value, "reset")) {
		BotNameResetValue(role);
		SaveSettings();
		MenuMarkDirty();
		ConEcho("[Skeeto] BOT name reset; game/mod localization will be used.");
		Log("bot names: console reset role=%s", kBotNameDefs[role].setting);
		return;
	}
	if (!BotNameAssignUtf8Value(role, value)) {
		ConEcho("[Skeeto] Invalid BOT name: use valid UTF-8 text, 1-23 characters, no line breaks.");
		return;
	}
	SaveSettings();
	MenuMarkDirty();
	ConEcho(g_optClientBotNames
		? "[Skeeto] BOT name saved and active."
		: "[Skeeto] BOT name saved; enable with skeeto_bot_names 1.");
	Log("bot names: console applied role=%s enabled=%d", kBotNameDefs[role].setting,
		g_optClientBotNames ? 1 : 0);
}

static void SkCmd_BotNameNick(int* c)     { SkCmd_BotName(c, 0, "skeeto_bot_name_nick"); }
static void SkCmd_BotNameRochelle(int* c) { SkCmd_BotName(c, 1, "skeeto_bot_name_rochelle"); }
static void SkCmd_BotNameCoach(int* c)    { SkCmd_BotName(c, 2, "skeeto_bot_name_coach"); }
static void SkCmd_BotNameEllis(int* c)    { SkCmd_BotName(c, 3, "skeeto_bot_name_ellis"); }
static void SkCmd_BotNameBill(int* c)     { SkCmd_BotName(c, 4, "skeeto_bot_name_bill"); }
static void SkCmd_BotNameZoey(int* c)     { SkCmd_BotName(c, 5, "skeeto_bot_name_zoey"); }
static void SkCmd_BotNameFrancis(int* c)  { SkCmd_BotName(c, 6, "skeeto_bot_name_francis"); }
static void SkCmd_BotNameLouis(int* c)    { SkCmd_BotName(c, 7, "skeeto_bot_name_louis"); }

static bool SkCmdToggleOrSet(int* cmd, bool current, bool* value) {
	if (!value) return false;
	if (CmdArgC(cmd) < 2) {
		*value = !current;
		return true;
	}
	const char* arg = CmdArg(cmd, 1);
	if (!strcmp(arg, "1") || !_stricmp(arg, "on")) {
		*value = true;
		return true;
	}
	if (!strcmp(arg, "0") || !_stricmp(arg, "off")) {
		*value = false;
		return true;
	}
	return false;
}

static void SkCmd_HudToggle(int* cmd) {
	bool value = false;
	if (!SkCmdToggleOrSet(cmd, g_optHideAllCustomHud, &value)) {
		ConEcho("usage: skeeto_hud_toggle [0|1]");
		return;
	}
	g_optHideAllCustomHud = value;
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400u;
	MenuMarkDirty();
	ConEcho(value ? "[Skeeto] Custom HUD: HIDDEN" : "[Skeeto] Custom HUD: SHOWN");
}

static void SkCmd_HudPause(int* cmd) {
    bool value=false;if(!SkCmdToggleOrSet(cmd,g_optPauseSampling,&value)){ConEcho("usage: skeeto_hud_pause [0|1]");return;}
    g_optPauseSampling=value;g_settingsDirty=true;g_settingsSaveAt=GetTickCount()+400u;MenuMarkDirty();
}
static void SkCmd_Navigation(int* cmd) {
	bool enabled = false;
	if (!SkCmdToggleOrSet(cmd, skeeto_nav::Enabled(), &enabled)) {
		ConEcho("usage: skeeto_nav [0|1]");
		return;
	}
	skeeto_nav::Set(0, enabled ? 1 : 0);
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400u;
	MenuMarkDirty();
	ConEcho(enabled ? "[Skeeto] Minimap: ON" : "[Skeeto] Minimap: OFF");
}

static void SkCmd_SupplyRadar(int* cmd) {
	if (CmdArgC(cmd) == 2 && !_stricmp(CmdArg(cmd, 1), "status")) { RadarConsoleStatus(); return; }
	bool enabled = false;
	if (!SkCmdToggleOrSet(cmd, g_optSupplyRadar, &enabled)) {
		ConEcho("usage: skeeto_supply_radar [0|1|status]"); return;
	}
	skeeto_nav::RadarSet(0, enabled ? 1 : 0);
	RadarMenuChanged(); RadarConsoleStatus();
}
static void SkCmd_SupplyRadarEdit(int* cmd) {
	if (CmdArgC(cmd) != 2) { ConEcho("usage: skeeto_supply_radar_edit <label 1..34>"); return; }
	const char* argument = CmdArg(cmd, 1);
	char* tail = nullptr;
	const long label = strtol(argument, &tail, 10);
	if (!argument[0] || !tail || *tail || label < 1 || label >= skeeto_nav::kRadarLabelCount
		|| !g_optSupplyRadar || !RadarMenuItemEnabled((unsigned)label)) {
		ConEcho("Supply radar edit requires the radar, category and a supported item to be enabled"); return;
	}
	g_radarEditRequest.store((int)label, std::memory_order_release);
	ConEcho("Close the console to edit the supply radar layout; changes apply and save instantly, Enter/Esc exits");
}
static void SkCmd_NavigationReload(int*) {
	if (!skeeto_nav::Active()) {
		ConEcho("[Skeeto] Minimap and world-route guidance are disabled");
		return;
	}
	skeeto_nav::Reload();
	ConEcho("[Skeeto] Navigation NAV reload requested");
}

static bool SkCmdParseNavigationGoal(const char* token, int* value) {
	if (!token || !token[0] || !value) return false;
	if (!_stricmp(token, "auto") || !strcmp(token, "0")) {
		*value = 0;
		return true;
	}
	int parsed = 0;
	for (const char* p = token; *p; ++p) {
		if (*p < '0' || *p > '9') return false;
		parsed = parsed * 10 + (*p - '0');
		if (parsed > 16) return false;
	}
	if (parsed < 1) return false;
	*value = parsed;
	return true;
}

static void SkCmd_NavigationGoal(int* cmd) {
	const unsigned count = skeeto_nav::GoalCount();
	const int argc = CmdArgC(cmd);
	int value = 0;
	if (argc == 1) {
		if (!count) {
			ConEcho("[Skeeto] No safehouse candidates are loaded");
			return;
		}
		const int current = skeeto_nav::Get(9);
		value = current >= (int)count ? 0 : current + 1;
	} else if (argc != 2 || !SkCmdParseNavigationGoal(CmdArg(cmd, 1), &value)) {
		ConEcho("usage: skeeto_nav_goal [auto|1..N] (no argument cycles candidates)");
		return;
	}
	if (value > 0 && (unsigned)value > count) {
		ConEcho("[Skeeto] Candidate is not available on this map");
		return;
	}
	skeeto_nav::Set(9, value);
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400u;
	MenuMarkDirty();
	if (value == 0)
		ConEcho("[Skeeto] Safehouse selection: Auto");
	else {
		char status[96]{};
		snprintf(status, sizeof(status), "[Skeeto] Safehouse candidate: %d/%u", value, count);
		ConEcho(status);
	}
}

static void SkCmd_UiReload(int*) {
	g_sktUiReloadRequest = true;
}

static void SkCmd_UiVideomodeReload(int*) {
	g_sktUiVideoRequest = true;
}

static void SkCmd_SupplyScan(int*) {
	if (!g_optSupplyScan) return;
	g_supplyScanArm = true;
}

static bool LocalBugTeleport() {
	if (!ListenDetectHost() || !g_optLocalBug) return false;
	float x = 0.f, y = 0.f, z = 0.f;
	if (!skeeto_nav::BugNearestPoint(&x, &y, &z)) return false;
	auto dot = [](char* out, int cap, float v) {
		if (cap < 2) return;
		const bool neg = v < 0.f;
		if (neg) v = -v;
		int whole = (int)v;
		int frac = (int)((v - (float)whole) * 100.f + 0.5f);
		if (frac >= 100) { frac -= 100; ++whole; }
		snprintf(out, (size_t)cap, "%s%d.%02d", neg ? "-" : "", whole, frac);
	};
	char xs[24]{}, ys[24]{}, zs[24]{}, cmd[384]{};
	dot(xs, (int)sizeof xs, x);
	dot(ys, (int)sizeof ys, y);
	dot(zs, (int)sizeof zs, z);
	int cheatN = 0;
	float cheatF = 0.f;
	void* cheat = CvarFind("sv_cheats");
	const bool cheatsOn = cheat && CvarReadPair(cheat, &cheatN, &cheatF) && cheatF >= 0.5f;
	if (cheatsOn)
		snprintf(cmd, sizeof cmd,
			"setpos %s %s %s; script GetListenServerHost().SetVelocity(Vector(0,0,0))",
			xs, ys, zs);
	else
		snprintf(cmd, sizeof cmd,
			"sv_cheats 1; setpos %s %s %s; script GetListenServerHost().SetVelocity(Vector(0,0,0)); sv_cheats 0",
			xs, ys, zs);
	EngClientCmdUnrestricted(cmd);
	return true;
}

static void SkCmd_BugTeleport(int*) {
	if (!ListenDetectHost()) {
		ConEcho("[Skeeto] skeeto_bug_teleport only works on your own listen server.");
		return;
	}
	if (!g_optLocalBug) {
		ConEcho("[Skeeto] Turn on invincible bug spots first.");
		return;
	}
	if (!LocalBugTeleport())
		ConEcho("[Skeeto] No invincible bug spot yet.");
}

static void SkCmd_AcidOutlineToggle(int* cmd) {
	if (CmdArgC(cmd) > 2) {
		ConEcho("usage: skeeto_acid_outline_toggle [0|1]");
		return;
	}
	bool value = false;
	if (!SkCmdToggleOrSet(cmd, g_optClientAcidOutline, &value)) {
		ConEcho("usage: skeeto_acid_outline_toggle [0|1]");
		return;
	}
	if (value != g_optClientAcidOutline) {
		g_optClientAcidOutline = value;
		ClientUxAcidOutlineClear();
		g_settingsDirty = true;
		g_settingsSaveAt = GetTickCount() + 400u;
		MenuMarkDirty();
	}
	ConEcho(value
		? "[Skeeto] Acid outline estimate: ON"
		: "[Skeeto] Acid outline estimate: OFF");
}

static void SkCmd_CampaignOutlineToggle(int* cmd, bool* option, const char* name) {
	bool value = false;
	if (CmdArgC(cmd) > 2 || !SkCmdToggleOrSet(cmd, *option, &value)) {
		char text[128]{}; snprintf(text, sizeof(text), "usage: %s [0|1]", name); ConEcho(text); return;
	}
	*option = value;
	g_settingsDirty = true; g_settingsSaveAt = GetTickCount() + 400u;
	MenuMarkDirty();
	char text[128]{}; snprintf(text, sizeof(text), "[Skeeto] %s: %s", name, value ? "ON" : "OFF"); ConEcho(text);
}
static void SkCmd_TankPropOutline(int* cmd) { SkCmd_CampaignOutlineToggle(cmd, &g_optCampaignTankPropOutline, "skeeto_tank_prop_outline"); }
static void SkCmd_TankBodyOutline(int* cmd) { SkCmd_CampaignOutlineToggle(cmd, &g_optCampaignTankBodyOutline, "skeeto_tank_outline"); }
static void SkCmd_WitchOutline(int* cmd) { SkCmd_CampaignOutlineToggle(cmd, &g_optCampaignWitchOutline, "skeeto_witch_outline"); }
static void SkCmd_LaserOutline(int* cmd) { SkCmd_CampaignOutlineToggle(cmd, &g_optLaserSightOutline, "skeeto_laser_outline"); }
static void SkCmd_InteractScan(int*) {
	if (!g_optInteractScan) return;
	g_interactScanArm = true;
}

static void SkCmd_WorldHudToggle(int* cmd) {
	bool value = false;
	if (!SkCmdToggleOrSet(cmd, g_optHideAllWorldHud, &value)) {
		ConEcho("usage: skeeto_world_hud_toggle [0|1]");
		return;
	}
	g_optHideAllWorldHud = value;
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400u;
	MenuMarkDirty();
	ConEcho(value ? "[Skeeto] World HUD: HIDDEN" : "[Skeeto] World HUD: SHOWN");
}

static void SkCmd_XhairToggle(int* cmd) {
	bool value = false;
	if (!SkCmdToggleOrSet(cmd, g_xhairSettings.hideAll, &value)) {
		ConEcho("usage: skeeto_xhair_toggle [0|1]");
		return;
	}
	g_xhairSettings.hideAll = value;
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400u;
	XhairNotifyChanged();
	XhairTick();
	MenuMarkDirty();
	ConEcho(value ? "[Skeeto] Crosshairs: HIDDEN" : "[Skeeto] Crosshairs: SHOWN");
}

static void LocalPlaySetCharChangeEnabled(bool enabled, const char* why) {
	g_optLocalCharChange = enabled;
	if (enabled) {
		if (EngInGame() && ListenDetectHost())
			LocalPlayPrecacheAllSurvivors(why ? why : "char-enable");
		return;
	}
	static const char* kPrecache[] = { "precache_all_survivors", nullptr };
	static const char* kPrecacheOff[] = { "precache_all_survivors", nullptr };
	ListenLocalRestoreNamed(kPrecacheOff);
	ListenLocalSnapForget("precache_all_survivors");
	g_charCommandPending.store(-1, std::memory_order_release);
	g_charWantProp = -1;
	g_charWantModel[0] = 0;
	g_charWantName[0] = 0;
	g_charReapplyAt = 0;
	g_charReapplyAt2 = 0;
}

static void SkCmd_CharacterChangeToggle(int* cmd) {
	bool value = false;
	if (!SkCmdToggleOrSet(cmd, g_optLocalCharChange, &value)) {
		ConEcho("usage: skeeto_character_change [0|1]");
		return;
	}
	LocalPlaySetCharChangeEnabled(value, "char-console");
	g_settingsDirty = true;
	g_settingsSaveAt = GetTickCount() + 400u;
	MenuMarkDirty();
	ConEcho(value
		? "[Skeeto] Local character change: ON"
		: "[Skeeto] Local character change: OFF");
}

static void SkCmd_Character(int* cmd) {
	if (!g_optLocalCharChange) {
		ConEcho("[Skeeto] Character change is OFF. Enable skeeto_character_change first.");
		return;
	}
	if (!ListenDetectHost() || !EngInGame()) {
		ConEcho("[Skeeto] Character change is only available in a local listen server.");
		return;
	}
	if (CmdArgC(cmd) != 2) {
		ConEcho("usage: skeeto_character <nick|rochelle|coach|ellis|bill|zoey|francis|louis>");
		return;
	}
	const int character = LocalPlayCharacterFromToken(CmdArg(cmd, 1));
	if (character < 0) {
		ConEcho("[Skeeto] Unknown character. Names and one-letter aliases n/r/c/e/b/z/f/l are supported.");
		return;
	}
	LocalPlayQueueCharacter(character);
}

static void SkCmd_HoldSemi(int* cmd) {
	const char* arg=CmdArg(cmd,1);
	if (CmdArgC(cmd)>2 || (arg[0] && strcmp(arg,"0") && strcmp(arg,"1") && _stricmp(arg,"status"))) {
		ConEcho("[Skeeto] skeeto_hold_semiauto 0|1|status"); return;
	}
	if (!strcmp(arg,"0") || !strcmp(arg,"1")) {
		g_optClientHoldSemiFire=arg[0]=='1';
		g_settingsDirty=true; g_settingsSaveAt=GetTickCount()+400u; MenuMarkDirty();
	}
	char line[256];
	snprintf(line,sizeof(line),"[Skeeto hold semi] enabled=%d aac=%d rate_step=%d press_ms=%u-%u release_ms=%u pulses=%u failures=%u",
		g_optClientHoldSemiFire?1:0,g_optClientHoldSemiAac?1:0,g_holdSemiRate+1,
		(unsigned)HoldSemiCycleBaseMs(),(unsigned)(HoldSemiCycleBaseMs()+HoldSemiCycleSpanMs()),
		(unsigned)HoldSemiReleaseMs(),HoldSemiClickCount(),HoldSemiClickFailCount());
	ConEcho(line);
}
static void SkCmd_ViewModelMirror(int* cmd) { ViewModelConsoleMirror(cmd); }

static void RegisterSkeetoMenuCommand() {
	if (g_skeetoMenuCmd) return;
	if (!g_cvar) {
		Log("skeeto_menu: skip (no ICvar)");
		return;
	}
	g_skeetoMenuCmd = RegisterEngineCommand("skeeto_menu", (void*)&SkCmd_SkeetoMenu,
		"Toggle Skeeto menu (bind <key> skeeto_menu)");
    RegisterEngineCommand("skeeto_viewmodel_mirror", (void*)&SkCmd_ViewModelMirror, "Control global full-viewmodel mirroring: 0|1|toggle selects global mode; bind supported");
	RegisterEngineCommand("skeeto_freecam", (void*)&SkCmd_FreeCam,
		"Free camera flight toggle; 0|1|toggle|status (bindable)");
	RegisterEngineCommand("skeeto_tps_aim", (void*)&SkCmd_TpsAim,
		"Centered third-person aim: 0|1|status; no argument reports status");
	RegisterEngineCommand("skeeto_hold_semiauto", (void*)&SkCmd_HoldSemi,
		"Hold primary attack for semi-auto weapons: 0|1|status; no argument reports status");
	RegisterEngineCommand("skeeto_mainmenu_native",(void*)&SkCmd_MainMenuNative,"Show stock main menu; bind/unbind supported");
	RegisterEngineCommand("skeeto_escmenu",(void*)&SkCmd_EscMenuUi,"Custom in-game ESC menu: 0|1|home|native|edit|status");
    RegisterEngineCommand("skeeto_escmenu_native",(void*)&SkCmd_EscMenuNative,"Open native ESC menu; bindable");
    RegisterEngineCommand("skeeto_escmenu_home",(void*)&SkCmd_EscMenuHome,"Open Skeeto ESC menu; bindable");
    RegisterEngineCommand("skeeto_escmenu_edit",(void*)&SkCmd_EscMenuEdit,"Open ESC layout editor; bindable");
    RegisterEngineCommand("skeeto_mainmenu_home",(void*)&SkCmd_MainMenuHome,"Show Skeeto main menu; bind/unbind supported");
    RegisterEngineCommand("skeeto_mainmenu_edit",(void*)&SkCmd_MainMenuEdit,"Toggle main-menu editor; bind/unbind supported");
    RegisterEngineCommand("skeeto_mainmenu_bg_rgb",(void*)&SkCmd_MainMenuBgRgb,"Set uniform panel color: R G B (0-255) | reset");
	RegisterEngineCommand("skeeto_mainmenu_background", (void*)&SkCmd_MainMenuBackground, "Hide both homepages temporarily; 0|1, Esc restores menus");
	RegisterEngineCommand("skeeto_mainmenu", (void*)&SkCmd_MainMenuUi,
		"Experimental homepage: 0|1|home|native|edit|status; customize shortcuts in Homepage settings");
	RegisterEngineCommand("skeeto_acid_outline_toggle", (void*)&SkCmd_AcidOutlineToggle,
		"Toggle client-side spit acid outline estimate; optional 0|1 (bindable)");
	RegisterEngineCommand("skeeto_bug_teleport", (void*)&SkCmd_BugTeleport,
		"Teleport to the nearest invincible bug spot. Listen host only; turn the spots on first.");
	RegisterEngineCommand("skeeto_supply_scan", (void*)&SkCmd_SupplyScan,
		"Pulse a supply scan around you; bindable, no arguments");
	RegisterEngineCommand("skeeto_hud_pause",(void*)&SkCmd_HudPause,"Pause/resume HUD drawing and sampling; optional 0|1");
	RegisterEngineCommand("skeeto_hud_toggle", (void*)&SkCmd_HudToggle,
		"Toggle all Skeeto custom HUD visibility; optional 0|1 means show|hide");
	RegisterEngineCommand("skeeto_nav", (void*)&SkCmd_Navigation,
		"Toggle Skeeto navigation and supplies; optional 0|1");
	RegisterEngineCommand("skeeto_supply_radar", (void*)&SkCmd_SupplyRadar,
		"Toggle independent supply radar; optional 0|1|status");
	RegisterEngineCommand("skeeto_supply_radar_edit", (void*)&SkCmd_SupplyRadarEdit,
		"Edit one enabled radar item layout: label 1..34; edits apply live, Enter/Esc exits");
	RegisterEngineCommand("skeeto_nav_reload", (void*)&SkCmd_NavigationReload,
		"Reload current map NAV for Skeeto navigation");
	RegisterEngineCommand("skeeto_nav_goal", (void*)&SkCmd_NavigationGoal,
		"Cycle safehouse candidates; optional auto|1..N (bindable)");
	RegisterEngineCommand("skeeto_ui_reload", (void*)&SkCmd_UiReload,
		"Rebuild Skeeto fonts and UI texture binds once (no display-mode bounce)");
	RegisterEngineCommand("skeeto_ui_videomode_reload", (void*)&SkCmd_UiVideomodeReload,
		"Bounce display mode once, then rebuild Skeeto fonts after settle");
	RegisterEngineCommand("skeeto_world_hud_toggle", (void*)&SkCmd_WorldHudToggle,
		"Toggle all Skeeto world HUD visibility; optional 0|1 means show|hide");
	RegisterEngineCommand("skeeto_tank_prop_outline", (void*)&SkCmd_TankPropOutline, "Toggle coop Tank hittable outlines while a Tank is alive; optional 0|1");
	RegisterEngineCommand("skeeto_tank_outline", (void*)&SkCmd_TankBodyOutline, "Toggle coop living Tank outlines; optional 0|1");
	RegisterEngineCommand("skeeto_witch_outline", (void*)&SkCmd_WitchOutline, "Toggle coop living Witch outlines; optional 0|1");
	RegisterEngineCommand("skeeto_laser_outline", (void*)&SkCmd_LaserOutline, "Toggle persistent outlines on pickable laser sights; optional 0|1");
	RegisterEngineCommand("skeeto_interact_scan", (void*)&SkCmd_InteractScan, "Pulse interactable outlines around you; enable in menu first");
	RegisterEngineCommand("skeeto_xhair_toggle", (void*)&SkCmd_XhairToggle,
		"Toggle all Skeeto crosshair visibility; optional 0|1 means show|hide");
	RegisterEngineCommand("skeeto_character_change", (void*)&SkCmd_CharacterChangeToggle,
		"Toggle local listen-server character changing; optional 0|1");
	RegisterEngineCommand("skeeto_character", (void*)&SkCmd_Character,
		"Change local character: nick|rochelle|coach|ellis|bill|zoey|francis|louis");
	RegisterEngineCommand("skeeto_glow_nick", (void*)&SkCmd_GlowNick, "Nick glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_glow_rochelle", (void*)&SkCmd_GlowRochelle, "Rochelle glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_glow_coach", (void*)&SkCmd_GlowCoach, "Coach glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_glow_ellis", (void*)&SkCmd_GlowEllis, "Ellis glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_plugins",(void*)&SkCmd_Plugins,"Optional DLL platform: open|status|on|off|refresh; startup setting requires restart");
	RegisterEngineCommand("skeeto_chat_ui",(void*)&SkCmd_ChatUi,"Native chat style: on|off|reset|set <key> <integer>|color <target> R G B");
	RegisterEngineCommand("skeeto_console_ui",(void*)&SkCmd_ConsoleUi,"Native console style: on|off|reset|set <key> <integer>|color <target> R G B");
	RegisterEngineCommand("skeeto_world_names_color",(void*)&SkCmd_WorldNamesColor,"Survivor name color: R G B (0..255) | default");
	RegisterEngineCommand("skeeto_world_names_size",(void*)&SkCmd_WorldNamesSize,"Survivor name size: 12..22 | default");
	RegisterEngineCommand("skeeto_glow_bill", (void*)&SkCmd_GlowBill, "Bill glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_glow_zoey", (void*)&SkCmd_GlowZoey, "Zoey glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_glow_francis", (void*)&SkCmd_GlowFrancis, "Francis glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_glow_louis", (void*)&SkCmd_GlowLouis, "Louis glow: R G B | preset | default");
	RegisterEngineCommand("skeeto_bot_names", (void*)&SkCmd_BotNamesToggle,
		"Enable or disable custom survivor BOT names: 1|0");
	RegisterEngineCommand("skeeto_bot_name_nick", (void*)&SkCmd_BotNameNick, "Set Nick BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_rochelle", (void*)&SkCmd_BotNameRochelle, "Set Rochelle BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_coach", (void*)&SkCmd_BotNameCoach, "Set Coach BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_ellis", (void*)&SkCmd_BotNameEllis, "Set Ellis BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_bill", (void*)&SkCmd_BotNameBill, "Set Bill BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_zoey", (void*)&SkCmd_BotNameZoey, "Set Zoey BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_francis", (void*)&SkCmd_BotNameFrancis, "Set Francis BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_bot_name_louis", (void*)&SkCmd_BotNameLouis, "Set Louis BOT name: \"name\" | reset");
	RegisterEngineCommand("skeeto_spotlight", (void*)&SkCmd_Spotlight,
		"Toggle client-only Spotlight Vision (bind <key> skeeto_spotlight)");
	RegisterEngineCommand("skeeto_spotlight_brightness", (void*)&SkCmd_SpotlightBrightness,
		"Spotlight brightness percent (20-200)");
	RegisterEngineCommand("skeeto_spotlight_radius", (void*)&SkCmd_SpotlightRadius,
		"Spotlight radius in Source units (250-1200)");
	RegisterEngineCommand("skeeto_spotlight_color", (void*)&SkCmd_SpotlightColor,
		"Spotlight color: R G B (0-255)");
	RegisterEngineCommand("skeeto_tab_board_bg_rgb", (void*)&SkCmd_TabBoardBgRgb,
		"Set TAB board panel custom background RGB: R G B (0-255)");
	RegisterEngineCommand("skeeto_chapter_stats_bg_rgb", (void*)&SkCmd_ChapterStatsBgRgb,
		"Set chapter stats panel custom background RGB: R G B (0-255)");
	RegisterEngineCommand("skeeto_background_toggle", (void*)&SkCmd_BackgroundToggle,
		"Toggle Skeeto main-menu Background Engine");
	RegisterEngineCommand("skeeto_background_reload", (void*)&SkCmd_BackgroundReload,
		"Rescan skeeto/backgrounds from GAME/VPK search paths");
	RegisterEngineCommand("skeeto_background_next", (void*)&SkCmd_BackgroundNext,
		"Switch to the next discovered Skeeto background");
	RegisterEngineCommand("skeeto_background_pause", (void*)&SkCmd_BackgroundPause,
		"Pause/resume main-menu MP4: no argument toggles, 1 pauses, 0 resumes");
	RegisterEngineCommand("skeeto_render_probe", (void*)&SkCmd_RenderProbe,
		"Sample EnginePaint vs Skeeto paint time for 10 seconds (or: off)");
	RegisterEngineCommand("skeeto_dump_render_state", (void*)&SkCmd_DumpRenderState,
		"Dump bounded Skeeto render/VGUI/map-transition diagnostics");
	RegisterEngineCommand("skt_cvar", (void*)&SkCmd_Cvar,
		"Get or set a ConVar without sv_cheats: skt_cvar <name> [value]");
	RegisterEngineCommand("skeeto_cvar", (void*)&SkCmd_Cvar,
		"Alias of skt_cvar");
	RegisterEngineCommand("skt_cfg", (void*)&SkCmd_Cfg,
		"Skeeto Config Override: on|off|list|next|prev|apply|reload|set <name>");
	RegisterEngineCommand("skeeto_cfg", (void*)&SkCmd_Cfg,
		"Alias of skt_cfg");
	RegisterEngineCommand("skt_cfg_next", (void*)&SkCmd_CfgNext,
		"Next Config Override preset and exec (bindable)");
	RegisterEngineCommand("skt_cfg_prev", (void*)&SkCmd_CfgPrev,
		"Previous Config Override preset and exec (bindable)");
	RegisterEngineCommand("skt_cfg_apply", (void*)&SkCmd_CfgApply,
		"Exec current Config Override preset (bindable)");
	RegisterEngineCommand("+skeeto_tab", (void*)&SkCmd_TabDown,
		"Skeeto-first TAB board; double tap shows vanilla scoreboard (bind TAB +skeeto_tab)");
	RegisterEngineCommand("-skeeto_tab", (void*)&SkCmd_TabUp,
		"Release for +skeeto_tab");
	RegisterEngineCommand("+skeeto_tab_vanilla", (void*)&SkCmd_TabVanillaDown,
		"Vanilla-first TAB scoreboard; double tap shows Skeeto board (bind TAB +skeeto_tab_vanilla)");
	RegisterEngineCommand("-skeeto_tab_vanilla", (void*)&SkCmd_TabVanillaUp,
		"Release for +skeeto_tab_vanilla");
	RegisterEngineCommand("+skeeto_chapterstats", (void*)&SkCmd_ChapStatsDown,
		"Hold to show this chapter's Skeeto stats panel (needs the chapter stats option)");
	RegisterEngineCommand("-skeeto_chapterstats", (void*)&SkCmd_ChapStatsUp,
		"Release for +skeeto_chapterstats");
	RegisterEngineCommand("skeeto_clear_datacache", (void*)&MemoryHudCmdClearDatacache,
		"Clear unlocked game datacache on the game thread (may hitch). No L4N required.");
	RegisterEngineCommand("skeeto_crashguard_status", (void*)&SkCmd_CrashGuardStatus,
		"Read-only report of crashguard launch choices, patch state and live datacache/index-buffer capacity.");
	RegisterEngineCommand("skeeto_memprobe", (void*)&SkCmd_MemProbe,
		"Report Skeeto VirtualQuery count/cost and guarded-read faults per call site since the last report, then reset.");
	RegisterEngineCommand("skeeto_fast_load", (void*)&SkCmd_FastLoad,
		"Session mask: 1 master, 2 paths, 4 VPK, 8 async, 16 background, 32 local start wait, 64 early game view, 128 local transition wait; combine (255 all). No immediate settings save.");
	RegisterEngineCommand("skeeto_load_probe", (void*)&SkCmd_LoadProbe,
		"Loading/path diagnostics: 0|1|reset|status; in-memory counters, session-only toggles.");
	RegisterEngineCommand("skeeto_cache_status", (void*)&SkCmd_CacheStatus,
		"Report cache offload launch state, live cold bytes, host mapping and restore/reclaim counters.");
	RegisterEngineCommand("skeeto_cache_reclaim", (void*)&SkCmd_CacheReclaim,
		"Request bounded reclamation of Skeeto's cold offloaded cache; other caches remain unchanged.");
	RegisterEngineCommand("skeeto_chapstats_score_reload", (void*)&SkCmd_ChapStatsScoreReload,
		"Reload chapter-stats score weights from skeeto_chapstats_score.ini");
}

static void EnsureDefaultMenuBind() {
	if (!g_optForceMenuBind) return;
	if (!g_needDefaultMenuBind || g_menuDefaultBindDone) return;
	if (!g_engine) return;
	EngClientCmd("bind [ \"skeeto_menu\"");
	g_menuDefaultBindDone = true;
	g_needDefaultMenuBind = false;
	SaveSettings();
	Log("menu: first-run bind [ \"skeeto_menu\"");
}

bool BotNameApplyClipboard(int role) {
	if (role < 0 || role >= kBotNameCount) return false;
	g_botNameMenuStatus[0] = 0;
	if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
		wcscpy_s(g_botNameMenuStatus, 128, UiText(UiId::Text_65749871, L"应用失败：剪贴板里没有 Unicode 文本。"));
		return false;
	}
	if (!OpenClipboard(g_gameHwnd && IsWindow(g_gameHwnd) ? g_gameHwnd : nullptr)) {
		wcscpy_s(g_botNameMenuStatus, 128, UiText(UiId::Text_b8a3b333, L"应用失败：剪贴板正被其它程序占用，请稍后重试。"));
		return false;
	}
	bool ok = false;
	HANDLE data = GetClipboardData(CF_UNICODETEXT);
	if (data) {
		const SIZE_T bytes = GlobalSize(data);
		const wchar_t* src = (const wchar_t*)GlobalLock(data);
		if (src && bytes >= sizeof(wchar_t)) {
			const size_t maxUnits = bytes / sizeof(wchar_t);
			size_t n = 0;
			while (n < maxUnits && src[n]) ++n;
			if (n < maxUnits && n < 64) {
				wchar_t temp[64]{};
				wmemcpy(temp, src, n);
				temp[n] = 0;
				ok = BotNameAssignWideValue(role, temp);
			}
		}
		if (src) GlobalUnlock(data);
	}
	CloseClipboard();
	if (!ok) {
		wcscpy_s(g_botNameMenuStatus, 128,
			UiText(UiId::Text_05083e40, L"应用失败：名字不能为空或换行，且不能超过 23 个字符。"));
		return false;
	}
	SaveSettings();
	if (g_optClientBotNames)
		swprintf_s(g_botNameMenuStatus, 128, UiText(UiId::Text_e4cd9534, L"已保存并启用：%s"), g_clientBotNames[role]);
	else
		swprintf_s(g_botNameMenuStatus, 128, UiText(UiId::Text_7756922c, L"已保存：%s。总开关关闭，当前不会替换。"), g_clientBotNames[role]);
	Log("bot names: clipboard applied role=%s enabled=%d", kBotNameDefs[role].setting,
		g_optClientBotNames ? 1 : 0);
	return true;
}

static void MenuProcessKeyImpl(int digit) {
	if (!g_menuVisible) return;
	MenuSubSync();
	if (MenuDiscoveryPage(g_menuPage)) { MenuDiscoveryKey(digit); return; }
	if (FastLoadMenuKey(digit)) return;
	if (CustomHudHubMenuKey(digit)) return;
	if (g_menuPage == kMenuPageViewModel) { ViewModelMenuKey(digit); return; }
	if (NetGraphHudMenuKey(digit)) return;
	if (MemoryHudMenuKey(digit)) return;
	if (ClockHudMenuKey(digit)) return;
	if (HoldSemiMenuKey(digit)) return;
	if (TpsAimMenuKey(digit)) return;
	if (FpbMenuKey(digit)) return;
	if (ElimHudMenuKey(digit)) return;
	if (ElimHudLinesMenuKey(digit)) return;
	if (SpeedHudMenuKey(digit)) return;
	if (RoundTimerHudMenuKey(digit)) return;
	if (HitFeedbackMenuKey(digit)) return;
	if (CombatVisualMenuKey(digit)) return;
	if (NavigationMenuKey(digit)) return;
	if (GameUiHubMenuKey(digit)) return;
	if (EscUiSetupMenuKey(digit)) return;
	if (MainUiSetupMenuKey(digit)) return;
	if (SupplyRadarMenuKey(digit)) return;
	if (BackgroundEngineMenuKey(digit)) return;
	if (SkeetoScriptHubMenuKey(digit)) return;
	if (SoundVolumeMenuKey(digit)) return;
	if (HelpDebugMenuKey(digit)) return;
	if (CrashGuardHubMenuKey(digit)) return;
	if (LocalListenHubMenuKey(digit)) return;
	if (InteractScanMenuKey(digit)) return;
	if (ForceCvarMenuKey(digit)) return;
	if (WModelScaleMenuKey(digit)) return;
	if (ClientFeatureHubMenuKey(digit)) return;
	if (SiWarningHudMenuKey(digit)) return;
	if (WorldNamesMenuKey(digit)) return;
	if (SurvivorGlowMenuKey(digit)) return;
	if (TabBoardHubMenuKey(digit)) return;
	if (DisclaimerMenuKey(digit)) return;
	if (CareerArchiveMenuKey(digit)) return;
	if (CfgOverrideMenuKey(digit)) return;
	if (LastMusicMenuKey(digit)) return;
	if (SafeMusicMenuKey(digit)) return;
	if (ClientConvenienceMenuKey(digit)) return;
	if (OverlayHudHubMenuKey(digit)) return;
	if (PluginHubMenuKey(digit)) return;
	if (NativeUiPagesMenuKey(digit)) return;
	if (MenuShellRootKey(digit)) return;
	if (XhairMenuKey(digit)) return;
	if (MenuShellStyleKey(digit)) return;
	if (MapProgressHudMenuKey(digit)) return;
	if (ItemHudMenuKey(digit)) return;
	if (ControlHudMenuKey(digit)) return;
	if (RescueProgressHudMenuKey(digit)) return;
	if (InteractHudMenuKey(digit)) return;
	if (FinaleHudMenuKey(digit)) return;
	if (AmmoHudMenuKey(digit)) return;
	if (KillFeedHudMenuKey(digit)) return;
	if (MateAlertHudMenuKey(digit)) return;
	if (TeamHudMenuKey(digit)) return;
	if (AdrenalineHudMenuKey(digit)) return;
	if (ShoveHudMenuKey(digit)) return;
	if (HazardHudMenuKey(digit)) return;
	if (WorldNoticeHudMenuKey(digit)) return;
	if (VoiceHudMenuKey(digit)) return;
	if (TongueCutHudMenuKey(digit)) return;
	if (FireGateHudMenuKey(digit)) return;
	if (ClientDmgNumMenuKey(digit)) return;
	if (LaserRoundNoticeMenuKey(digit)) return;
	if (ThrowNoticeHudMenuKey(digit)) return;
	if (SupplyScanMenuKey(digit)) return;
	if (AudioClientMenuKey(digit)) return;
	if (VisualClientMenuKey(digit)) return;
	if (StockHudMenuKey(digit)) return;
	if (ClientUxScanMenuKey(digit)) return;
	if (FreeCamMenuKey(digit)) return;
	if (WorldHudPagesMenuKey(digit)) return;
	if (RouteProgressHudMenuKey(digit)) return;
	if (KillStreakHudMenuKey(digit)) return;
	if (PlatformMenuKey(digit)) return;
	// 翻页用 </>（在 MenuPollPaintKeys 处理），这里只处理数字选项
}
static void MenuProcessKey(int digit) {
	MenuReturnApplyPending();
	if (!g_menuVisible) {
		MenuReturnReset();
		return;
	}
	if (g_menuParked) return;
	const int parentPage = g_menuPage;
	const int parentSub = g_menuSub;
	const int parentNavSelection = g_navMenuSel;
	const int parentAnchor = g_menuDiscoveryAnchor;
	// Discovery targets include root actions and paged settings whose native [0]
	// first changes a subpage. A discovery visit returns directly to its list.
	if (digit == 0 && g_menuReturnDepth > 0) {
		const auto& frame = g_menuReturnStack[g_menuReturnDepth - 1];
		if (frame.childPage == parentPage && frame.parentPage == kMenuPageSearch)
			g_menuPage = frame.parentPage;
		else MenuProcessKeyImpl(digit);
	} else MenuProcessKeyImpl(digit);
	MenuReturnApplyPending();
	if (!g_menuVisible || g_menuParked) {
		MenuReturnReset();
		return;
	}
	const int childPage = g_menuPage;
	if (childPage == parentPage) return;
	if (digit == 0) {
		if (g_menuReturnDepth == 0 && childPage == kMenuPageRoot) {
			const int sub = MenuShellRootSubForTargetPage(parentPage);
			if (sub >= 0) { g_menuSub = sub; g_menuPagePrev = kMenuPageRoot; }
		}
		if (g_menuReturnDepth > 0) {
			const MenuReturnFrame frame = g_menuReturnStack[g_menuReturnDepth - 1];
			if (frame.childPage == parentPage) {
				--g_menuReturnDepth;
				g_menuPage = frame.parentPage;
				g_menuSub = frame.parentSub;
				g_menuPagePrev = frame.parentPage;
				g_navMenuSel = frame.parentNavSelection;
				MenuDiscoveryRestore(frame);
				MenuMarkDirty();
			} else {
				MenuReturnReset();
			}
		}
		return;
	}
	if (g_menuReturnDepth < kMenuReturnStackCapacity) {
		auto& frame = g_menuReturnStack[g_menuReturnDepth++];
		frame = {parentPage, parentSub, parentNavSelection, childPage, parentAnchor, {}};
		if (parentPage == kMenuPageSearch) wcsncpy_s(frame.discoveryQuery,g_menuSearch.query,_TRUNCATE);
	} else {
		// The menu graph is shallow; if an unexpected cycle fills the bounded stack,
		// discard stale history and let the existing page-specific return path work.
		MenuReturnReset();
	}
}

static void MenuAdjustSfxVol(int delta) { HitFeedbackMenuAdjustSfxVol(delta); }

// Finale HUD is deliberately event-driven: no entity scan, no cvar writes,
// and no persistent per-frame state work beyond timestamps and Surface drawing.
void FinaleRescueHudClear() {
	g_finaleRescueActive = false;
	g_finaleRescueT0 = 0;
	g_finaleRescueVehicleReady = false;
	g_finaleRescueVehicleAt = 0;
	g_finaleTankNodeCount = 0;
}

static void TankSpawnNoticeClear() {
	TankNoticeResetFlashes();
}

void TankRockNoticeClear() {
	for (int i = 0; i < kTankRockNoticeMax; ++i)
		g_tankRockNotice[i] = {};
}

void NoticeHudOnTankRockDisabled() {
	if (!g_optTankRockNotice) TankRockNoticeClear();
}

void NoticeHudClampTankRockNoticeMs() {
	ClampTankRockNoticeHud();
}

static void TankRockNoticeClearUser(int userId) {
	if (userId <= 0) return;
	for (int i = 0; i < kTankRockNoticeMax; ++i) {
		if (g_tankRockNotice[i].userId == userId)
			g_tankRockNotice[i] = {};
	}
}

static bool TankRockNoticeAnyLive() {
	const DWORD now = GetTickCount();
	bool any = false;
	for (int i = 0; i < kTankRockNoticeMax; ++i) {
		if (!g_tankRockNotice[i].until) continue;
		if (now >= g_tankRockNotice[i].until) {
			g_tankRockNotice[i] = {};
			continue;
		}
		any = true;
	}
	return any;
}

static int TankRockNoticeLiveCount() {
	const DWORD now = GetTickCount();
	int n = 0;
	for (int i = 0; i < kTankRockNoticeMax; ++i) {
		if (g_tankRockNotice[i].until && now < g_tankRockNotice[i].until)
			++n;
		else if (g_tankRockNotice[i].until)
			g_tankRockNotice[i] = {};
	}
	return n;
}

// L4D2 SelectTankAttack throw sequences (left4dhooks / competitive plugins):
// 49 one-hand overhand = 右键砖, 50 underhand = E砖, 51 two-hand overhand = R砖.
static int g_tankRockActByKind[4]{};
static int g_tankRockKindLogLeft = 8;

static const wchar_t* TankRockKindLabel(int kind) {
	switch (kind) {
	case 1: return UiText(UiId::Text_1f610c18, L"右键砖");
	case 2: return UiText(UiId::Text_a41bfbee, L"E砖");
	case 3: return UiText(UiId::Text_76dbb07c, L"R砖");
	default: return L"Rock!";
	}
}

static int TankRockKindFromSeq(int seq) {
	if (seq == 49) return 1;
	if (seq == 50) return 2;
	if (seq == 51) return 3;
	return 0;
}

static int TankRockNoticeActivityOf(void* animating, int seq) {
	if (!g_staggerActivityFn || !animating || seq < 0 || seq > 4096) return 0;
	int activity = 0;
	__try {
		activity = g_staggerActivityFn(animating, seq);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_staggerActivityFn = nullptr;
		return 0;
	}
	return activity > 0 ? activity : 0;
}

static int TankRockNoticeKindFromAnim(void* ent, int seq) {
	const int fromSeq = TankRockKindFromSeq(seq);
	if (fromSeq) {
		const int act = TankRockNoticeActivityOf(ent, seq);
		if (act)
			g_tankRockActByKind[fromSeq] = act;
		return fromSeq;
	}
	if (!g_tankRockActByKind[1] && !g_tankRockActByKind[2] && !g_tankRockActByKind[3])
		return 0;
	const int act = TankRockNoticeActivityOf(ent, seq);
	if (!act) return 0;
	for (int k = 1; k <= 3; ++k) {
		if (g_tankRockActByKind[k] && g_tankRockActByKind[k] == act)
			return k;
	}
	return 0;
}

static void TankRockNoticeFill(TankRockNoticeSlot& s, int userId, DWORD now, DWORD until) {
	s.userId = userId;
	s.t0 = now;
	s.until = until;
	s.kind = 0;
}

static void TankRockNoticeSampleKinds() {
	if (g_offAnimSequence < 0 || g_offAnimSequence > 0x3FF0) return;
	StaggerHudResolveActivityFn();
	const DWORD now = GetTickCount();
	for (int i = 0; i < kTankRockNoticeMax; ++i) {
		TankRockNoticeSlot& s = g_tankRockNotice[i];
		if (!s.until || now >= s.until || s.kind) continue;
		const int ent = EngPlayerForUserID(s.userId);
		void* e = ent > 0 ? EntGet(ent) : nullptr;
		if (!EntReadable(e)) continue;
		if (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
			const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
			if (!PtrCommitted(zc) || *zc != 8) continue;
		}
		const int* seqP = (const int*)((const uint8_t*)e + g_offAnimSequence);
		if (!PtrCommitted(seqP)) continue;
		const int seq = *seqP;
		const int kind = TankRockNoticeKindFromAnim(e, seq);
		if (!kind) continue;
		s.kind = kind;
		if (g_tankRockKindLogLeft > 0) {
			--g_tankRockKindLogLeft;
			Log("tank-rock: userid=%d seq=%d kind=%d", s.userId, seq, kind);
		}
	}
}

static void TankRockNoticeArmUser(int userId) {
	if (!g_optTankRockNotice || !SkeetoFeaturesOn() || userId <= 0) return;
	const DWORD now = GetTickCount();
	int ms = g_tankRockNoticeMs;
	if (ms < 400) ms = 400;
	if (ms > 10000) ms = 10000;
	const DWORD until = now + (DWORD)ms;
	for (int i = 0; i < kTankRockNoticeMax; ++i) {
		if (g_tankRockNotice[i].userId == userId && g_tankRockNotice[i].until) {
			TankRockNoticeFill(g_tankRockNotice[i], userId, now, until);
			return;
		}
	}
	for (int i = 0; i < kTankRockNoticeMax; ++i) {
		if (!g_tankRockNotice[i].until || now >= g_tankRockNotice[i].until) {
			TankRockNoticeFill(g_tankRockNotice[i], userId, now, until);
			return;
		}
	}
	int oldest = 0;
	for (int i = 1; i < kTankRockNoticeMax; ++i) {
		if (g_tankRockNotice[i].t0 < g_tankRockNotice[oldest].t0)
			oldest = i;
	}
	TankRockNoticeFill(g_tankRockNotice[oldest], userId, now, until);
}

static void TankRockNoticeOnAbilityUse(void* ev) {
	if (!g_optTankRockNotice || !ev) return;
	const char* ability = EvStr(ev, "ability");
	if (!ability || strcmp(ability, "ability_throw") != 0) return;
	TankRockNoticeArmUser(EvInt(ev, "userid"));
}


static void TankRockNoticeOnRockKilled() {
	if (!g_optTankRockNotice) return;
	if (TankRockNoticeLiveCount() == 1)
		TankRockNoticeClear();
}

static void TankRockNoticeHudEnsureFonts() {
	ClampTankRockNoticeHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_tankRockNoticeHudFont);
	if (!g_tankRockNoticeFontId || g_tankRockNoticeFontTall != want) {
		unsigned long f = SurfMakeYahei(want, 700, flags);
		if (f) { g_tankRockNoticeFontId = f; g_tankRockNoticeFontTall = want; }
	}
}

static void TankRockNoticePaint() {
	const bool preview = HudMenuPage(kMenuPageTankRockNotice);
	if (!preview && !g_optTankRockNotice) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;

	struct Row {
		float rem;
		float dur;
		int kind;
	};
	Row rows[kTankRockNoticeMax]{};
	int rowN = 0;
	const DWORD now = GetTickCount();
	if (preview) {
		const float dur = (float)(g_tankRockNoticeMs < 400 ? 400 : g_tankRockNoticeMs) / 1000.f;
		rows[0] = { 1.6f, dur, 2 };
		rows[1] = { 1.1f, dur, 1 };
		rows[2] = { 0.7f, dur, 3 };
		rowN = 3;
	} else {
		TankRockNoticeSampleKinds();
		for (int i = 0; i < kTankRockNoticeMax; ++i) {
			if (!g_tankRockNotice[i].until) continue;
			if (now >= g_tankRockNotice[i].until) {
				g_tankRockNotice[i] = {};
				continue;
			}
			const DWORD durMs = g_tankRockNotice[i].until > g_tankRockNotice[i].t0
				? (g_tankRockNotice[i].until - g_tankRockNotice[i].t0) : 1;
			const DWORD remMs = g_tankRockNotice[i].until - now;
			rows[rowN].dur = (float)durMs / 1000.f;
			rows[rowN].rem = (float)remMs / 1000.f;
			rows[rowN].kind = g_tankRockNotice[i].kind;
			++rowN;
		}
	}
	if (!rowN && HudLayoutPeer(g_optTankRockNotice, kMenuPageTankRockNotice)) {
		const float dur = (float)(g_tankRockNoticeMs < 400 ? 400 : g_tankRockNoticeMs) / 1000.f;
		rows[0] = { 1.6f, dur, 2 };
		rows[1] = { 1.1f, dur, 1 };
		rows[2] = { 0.7f, dur, 3 };
		rowN = 3;
	}
	if (!rowN) return;
	if (!MenuEnsureSurf()) return;
	TankRockNoticeHudEnsureFonts();
	if (!g_tankRockNoticeFontId) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = g_tankRockNoticeHudScale;
	const int rowH = HudScalePx(30, sc);
	const int padX = HudScalePx(10, sc), padY = HudScalePx(8, sc);
	const int barW = 88;
	const int gap = HudScalePx(8, sc);
	int textCol = 0;
	for (int r = 0; r < rowN; ++r) {
		wchar_t sec[12]{};
		swprintf_s(sec, 12, L"%.1f", rows[r].rem);
		const int w = SurfTextWFont(g_tankRockNoticeFontId, TankRockKindLabel(rows[r].kind))
			+ gap + SurfTextWFont(g_tankRockNoticeFontId, sec);
		if (w > textCol) textCol = w;
	}
	const int panelW = padX * 2 + textCol + gap + barW;
	const int panelH = padY * 2 + rowN * rowH + (rowN > 1 ? (rowN - 1) * 4 : 0);
	int x = 0, y = 0;
	HudFinalizePos(&g_tankRockNoticeHudAbs, &g_tankRockNoticeHudOffX, &g_tankRockNoticeHudOffY,
		g_tankRockNoticeHudAlign, sw, sh, panelW, panelH, &x, &y);

	const int cr = 255, cg = 72, cb = 64;
	SurfColor(6, 10, 14, 170);
	SurfFill(x + 3, y, x + panelW - 3, y + panelH);
	int ry = y + padY;
	for (int r = 0; r < rowN; ++r) {
		SurfColor(cr, cg, cb, 200);
		SurfFill(x, ry, x + 4, ry + rowH - 2);
		float frac = (rows[r].dur > 0.01f) ? (rows[r].rem / rows[r].dur) : 0.f;
		if (frac < 0.f) frac = 0.f;
		if (frac > 1.f) frac = 1.f;
		wchar_t sec[12]{};
		swprintf_s(sec, 12, L"%.1f", rows[r].rem);
		const wchar_t* label = TankRockKindLabel(rows[r].kind);
		const int labelWpx = SurfTextWFont(g_tankRockNoticeFontId, label);
		const int textY = ry + (rowH - 2 - (g_tankRockNoticeFontTall > 0 ? g_tankRockNoticeFontTall : 16)) / 2;
		SurfTextAt(g_tankRockNoticeFontId, x + padX, textY, RGB(cr, cg, cb), label);
		SurfTextAt(g_tankRockNoticeFontId, x + padX + labelWpx + gap, textY,
			RGB(220, 210, 205), sec);
		const int bx = x + panelW - padX - barW;
		const int by = ry + rowH / 2;
		SurfColor(255, 255, 255, 28);
		SurfFill(bx, by, bx + barW, by + 3);
		const int fw = (int)(barW * frac + 0.5f);
		if (fw > 0) {
			SurfColor(cr, cg, cb, 220);
			SurfFill(bx, by, bx + fw, by + 3);
		}
		ry += rowH + 4;
	}
	if (preview) {
		SurfColor(cr, cg, cb, 120);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}



// VoiceHud runtime → skeeto_voice_hud.cpp

// KillFeed runtime → skeeto_killfeed_mod.cpp

// MateAlert state → skeeto_mate_alert.cpp

// Paint thread only.
// Soft reload = drop cached HFont/texture binds and let Ensure CreateFont again
// ("re-acquire font pointers"). L4N keeps scheme fonts that survive videomode;
// Skeeto/Necola build private HFonts, so they go blank until SoftReload.
// Videomode bounce = mat_setvideomode other→current (same reset that clears the
// stutter), then SoftReload after settle. Hold blocks CreateFont during settle.
// Never per-frame CreateFont storms.
static DWORD g_sktUiReloadAt = 0;
static DWORD g_sktUiWatchQuietUntil = 0;
static int g_sktUiVideoPhase = 0;
static int g_sktUiVideoW = 0;
static int g_sktUiVideoH = 0;
static int g_sktUiVideoWindowed = 1;
static DWORD g_sktUiVideoAt = 0;
static int g_sktUiVideoSoftLeft = 0;
static DWORD g_sktUiVideoSoftAt = 0;
static bool CmdLineHasFlag(const char* flag);

// =============================================================================
uint8_t* FindRecvProp(RecvTable* table, const char* propName);

int HudReadEntityIntOr(void* e, int off, int dflt) {
	if (!e || off < 0 || off > 0x4000) return dflt;
	const int* p = (const int*)((const uint8_t*)e + off);
	return PtrCommitted(p) ? *p : dflt;
}

static void TabBoardCountKindKill(int uid, int kind) {
	if (!TabBoardEnabled() || uid <= 0) return;
	TabBoardRecordKill(TabBoardCreditUid(uid), kind);
}

static void TabBoardCountKill(int uid, bool si) { TabBoardCountKindKill(uid, si ? 1 : 0); }

static void TabBoardUncountCiKill(int uid) {
	if (uid <= 0) return;
	TabBoardUndoCommonKill(TabBoardCreditUid(uid));
}

static void TabBoardOnPlayerDeath(void* ev) {
	if (!TabBoardEnabled() || !ev) return;
	const int atk = EvInt(ev, "attacker", 0);
	const int vic = EvInt(ev, "userid", 0);
	if (atk <= 0 || atk == vic) return;
	const int kind = KillFeedVicKind(EvStr(ev, "victimname"));
	if (kind >= kKfVicHunter && kind <= kKfVicTank) { // SI incl. Tank; no witch/commons
		if (!CkptZombieKillsReady())
			TabBoardCountKindKill(atk, 1);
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

static void TabBoardPaint(bool quiet) {
	TabBoardDraw(TabBoardPreviewActive(), quiet);
}

// =============================================================================
// Skeeto chapter stats panel (章节结算面板): custom HUD page 5 [8], settings page
// kMenuPageChapStats. Default off. Off = HandleEvent skips it, nothing is drawn,
// and a parked stock transition-stats body is put back.
// Data: networked client events only (checked against the local modevents.res):
//   infected_death / player_death (kills + headshot), witch_killed, tank_killed,
//   choke_start / lunge_pounce / jockey_ride / charger_pummel_start (pinned;
//   initial tongue contact and Charger carry alone do not incur a pin penalty),
//   player_incapacitated, player_death (survivor deaths), revive_success,
//   defibrillator_used, heal_success (teammates only), tongue_pull_stopped /
//   pounce_stopped / jockey_ride_end / charger_pummel_end (rescues).
//   Optional special ops (default off): melee SI, skeet / melee skeet, local
//   melee Witch kill, tongue cut (release_type 4), charger level.
//   player_hurt / infected_hurt are "local" (never networked). Survivor FF damage
//   uses the distinct networked player_hurt_concise event through the bounded Paint queue.
// Records: fixed 32 slots keyed by userid (friendsID re-checked); no allocation in
// Event or Paint. map_transition (safe-room chapter exit) requests a freeze for
// the transition HUD. Finale / rescue escapes do not open that settle panel, but
// the battle archive still records them via finale_win / finale_vehicle_leaving.
// Paint executes the freeze next frame with one bounded 1..32 player scan and
// copies live -> snapshot. The snapshot is drawn from the door closing, through
// the not-in-game level change, until the next chapter is visually live; meanwhile
// the stock SurvivorHighlightStatsPanel (child of the client viewport panel
// transition_stats) is parked.
// Score: optional overview page (default on) ranks by total points; weights live
// in skeeto_chapstats_score.ini next to skeeto_setting.ini (reload command below).
// =============================================================================
bool VictimWasAirborne(int ve, bool jockey);

bool ChapStatsSpecialTrackWanted() {
	return g_chapStatsSettings.enabled && g_chapStatsSettings.special;
}

// Battle archive capture. Runs once after the successful exit roster refresh,
// copies at most kMainUiBattleMates survivor rows out of the live ledger (<= 32 rows, one bounded scan, no
// Source calls, no IO) and posts a fixed record to the services worker. Failures (mission_lost,
// disconnect) are never archived. Cost: ~8 mates * ~250 bytes per record, 10 records kept (~25 KB),
// written once per chapter by the worker thread.
static void MainUiHubCaptureLive(int result) {
 if(result!=0)return;
 if(!g_optMainUiBattleArchive || !g_optMainMenuUi || !g_chapStatsSettings.enabled || !SkeetoFeaturesOn() || g_mainUiBattleCaptured)return;
 if(g_localUserId<=0)return;
 const ChapStatsSet& liveRecords = ChapStatsLiveRecords();
 const ChapStatsRec* own=nullptr;for(int i=0;i<liveRecords.n && i<kCsRecMax;++i)if(liveRecords.rec[i].userid==g_localUserId&&!liveRecords.rec[i].bot){own=&liveRecords.rec[i];break;}
 if(!own)return;ChapStatsRec personal=*own;
 if(own->acct)for(int i=0;i<liveRecords.n&&i<kCsRecMax;++i){const auto& r=liveRecords.rec[i];if(&r==own||r.bot||r.acct!=own->acct)continue;for(int k=0;k<kCsStatN;++k)personal.st[k]+=r.st[k];for(int k=0;k<=kCsWitch;++k)personal.hsKill[k]+=r.hsKill[k];}
 const int localUid=own->userid;own=&personal;MainUiBattleRecord row{};row.result=0;row.seconds=g_mainUiBattleStart?(int)((GetTickCount()-g_mainUiBattleStart)/1000):0;
 row.scoreEnabled=g_chapStatsSettings.score?1:0;row.score=row.scoreEnabled?ChapStatsScoreTotal(*own):0;
 row.pageMask=(g_chapStatsSettings.kills?1:0)|(g_chapStatsSettings.specialInfected?2:0)|(g_chapStatsSettings.team?4:0)|(g_chapStatsSettings.special?8:0)|(g_chapStatsSettings.damage?16:0);
	static_assert(kCsStatN<=32);row.statCount=kCsStatN;
 memcpy(row.stats,own->st,sizeof(own->st));memcpy(row.headshots,own->hsKill,sizeof(own->hsKill));
	const auto& score = ChapStatsScoreWeights();
	const int weights[]={score.ci,score.smoker,score.boomer,score.hunter,score.spitter,score.jockey,score.charger,score.tank,score.witch,score.hsMul,score.pinned,score.incap,score.death,score.revive,score.defib,score.heal,score.rescue,score.meleeSi,score.skeet,score.meleeSkeet,score.crownMelee,score.tongueCut,score.chargerLevel,score.ffDmgMul,-1,score.tankDmgPer100,score.witchDmgPer100};
 static_assert(_countof(weights)==kCsStatN);memcpy(row.weights,weights,sizeof(weights));
 // Squad rows: every present survivor (bots included), sorted by MVP key (score when scoring is on,
 // else CI+SI+Tank+Witch kills; ties: kills, then local player, then slot order). Top row is the MVP.
 struct Key{int idx,primary,kills,local;};Key keys[kCsRecMax];int keyN=0;
 for(int i=0;i<liveRecords.n&&i<kCsRecMax;++i){const ChapStatsRec& r=liveRecords.rec[i];if(!r.survivor||!r.present)continue;
  const int kills=ChapStatsKills(r)+r.st[kCsWitch];keys[keyN++]={i,row.scoreEnabled?ChapStatsScoreTotal(r):kills,kills,r.userid==localUid&&!r.bot};}
 for(int i=1;i<keyN;++i){const Key k=keys[i];int j=i;while(j>0){const Key& o=keys[j-1];const bool better=k.primary!=o.primary?k.primary>o.primary:k.kills!=o.kills?k.kills>o.kills:(k.local&&!o.local);if(!better)break;keys[j]=keys[j-1];--j;}keys[j]=k;}
 row.mateCount=keyN<kMainUiBattleMates?keyN:kMainUiBattleMates;
 for(int m=0;m<row.mateCount;++m){const ChapStatsRec& r=liveRecords.rec[keys[m].idx];MainUiBattleMate& out=row.mates[m];
  const wchar_t* name=r.display[0]?r.display:r.name;WideCharToMultiByte(CP_UTF8,0,name,-1,out.name,sizeof(out.name),nullptr,nullptr);out.name[sizeof(out.name)-1]=0;
  out.userid=r.userid;out.bot=r.bot?1:0;out.local=(r.userid==localUid&&!r.bot)?1:0;out.score=row.scoreEnabled?keys[m].primary:0;
  memcpy(out.stats,r.st,sizeof(r.st));memcpy(out.headshots,r.hsKill,sizeof(r.hsKill));}
 if(row.mateCount&&keys[0].primary>0)row.mates[0].mvp=1; // nothing scored: no MVP badge
 strncpy_s(row.map,g_elimLastMap,_TRUNCATE);strncpy_s(row.version,SKEETO_VERSION,_TRUNCATE);
 WideCharToMultiByte(CP_UTF8,0,own->name,-1,row.player,sizeof(row.player),nullptr,nullptr);
 wchar_t campaign[64]{},chapter[64]{};MapHudCopyDisplayNames(row.map,campaign,64,chapter,64);
 WideCharToMultiByte(CP_UTF8,0,campaign,-1,row.campaign,sizeof(row.campaign),nullptr,nullptr);
 WideCharToMultiByte(CP_UTF8,0,chapter,-1,row.chapter,sizeof(row.chapter),nullptr,nullptr);
 if(TryAcquireSRWLockShared(&g_mainUiServerLock)){strcpy_s(row.server,g_mainUiCurrentServer.address);strcpy_s(row.serverName,g_mainUiCurrentServer.name);ReleaseSRWLockShared(&g_mainUiServerLock);}
 if(MainUiServicesBattle(row))g_mainUiBattleCaptured=true;
}
bool ChapStatsScoreHudCaptureWanted(int uid) {
	return g_chapStatsSettings.enabled && g_chapStatsSettings.score && g_chapStatsSettings.scoreHud
		&& !HudCustomHidden() && uid > 0 && uid == g_localUserId;
}

bool ChapStatsCheckpointHasStat(int stat) {
	if (!CkptZombieKillsReady()) return false;
	switch (stat) {
	case kCsDeath: return g_offCkptDeaths >= 0;
	case kCsIncap: return g_offCkptIncaps >= 0;
	case kCsRevive: return g_offCkptReviveOther >= 0;
	}
	return false;
}

void ChapStatsCancelBattleCapture() {
	g_mainUiBattlePending = false;
}

void ChapStatsCapturePendingBattle(bool refreshPlayers) {
	if (!g_mainUiBattlePending) return;
	if (refreshPlayers) ChapStatsRefreshPlayers();
	MainUiHubCaptureLive(0);
	g_mainUiBattlePending = false;
}

void ChapStatsDrainPendingDamage() {
	if (DamageEventQueuePending()) DrainDamageEventQueue(true);
}

void ChapStatsWarmPanel() {
	ChapStatsWarmAfterFreeze(g_hudResolutionScaleRawPct);
}

bool ChapStatsGameUiVisible() {
	return g_paintGameUiVisible.load(std::memory_order_relaxed);
}

static void SkCmd_ChapStatsDown(int*) {
	if (!g_chapStatsSettings.enabled || !g_engine || !EngInGame()) return;
	ChapStatsBeginHold();
}

static void SkCmd_ChapStatsUp(int*) {
	ChapStatsEndHold();
}

static void SkCmd_ChapStatsScoreReload(int*) {
	if (ChapStatsScoreLoad())
		ConEcho("chapstats: score weights reloaded from skeeto_chapstats_score.ini");
	else
		ConEcho("chapstats: score reload failed (see log)");
}

static void ChapStatsAvatarPrefetch() {
	if (!TabAvatarPrefetch(TabBoardEnabled() || g_chapStatsSettings.enabled, TabAvatarBoardAccounts)) return;
	if (g_chapStatsSettings.enabled) ChapStatsPrefetchFaces();
}

static ChapStatsScoreParts ChapStatsScoreOf(const ChapStatsRec& r) {
	return ChapStatsComputeScore(r, ChapStatsScoreWeights(),
		{ g_chapStatsSettings.kills, g_chapStatsSettings.specialInfected, g_chapStatsSettings.damage, g_chapStatsSettings.team, g_chapStatsSettings.special });
}

int ChapStatsScoreTotal(const ChapStatsRec& r) {
	return ChapStatsScoreOf(r).total;
}


// =============================================================================
// Edit-keys list Skeeto section (menu style page 2 [3]). Default ON (special case).
// A generated scripts/kb_act.lst (Skeeto section + the current list) in
// <game root>\skeeto_kbact sits at the head of the GAME search path (runtime only,
// no hook). Left 4 Neko's ReadFile detour still prepends its own section, so the
// final order is L4N > Skeeto > stock.
// Threads: engine filesystem calls (read original, add/remove/check search path)
// stay on the game thread and only run on state edges; the worker thread does the
// Win32 file write/delete only (KbActFile*), so Paint never touches the disk.
// =============================================================================
static bool g_kbSecApplied = false;   // our path mounted with a written file
static bool g_kbSecFileReady = false; // mount retries never rewrite a ready file
static bool g_kbSecWaiting = false;   // worker write in flight
static bool g_kbSecGaveUp = false;
static bool g_kbSecCleanPosted = false;
static constexpr int kKbListSectionRev = 2; // bump when Skeeto kb_act rows change
static int g_kbSecSig = -1;
static int g_kbSecFails = 0;
static int g_kbSecReaddLog = 4;
static DWORD g_kbSecNextAt = 0;
static std::atomic<int> g_kbSecReq{ 0 };    // game thread -> worker: 1 write, 2 delete
static std::atomic<int> g_kbSecResult{ 0 }; // worker -> game thread: 1 ok, -1 failed
static char g_kbSecJobDir[MAX_PATH];
static char g_kbSecJobData[65536];
static int g_kbSecJobLen = 0;

static void KbListSectionDir(char* out, size_t n) {
	SkeetoGameRoot(out, n);
	if (!out[0]) return;
	const size_t len = strlen(out);
	if (len + 16 >= n) {
		out[0] = 0;
		return;
	}
	strcat(out, "\\skeeto_kbact");
}

// Worker thread (existing MainThread loop): Win32 file IO only, no engine/VGUI.
static void KbListSectionWorkerPump() {
	const int req = g_kbSecReq.load(std::memory_order_acquire);
	if (req == 1) {
		const int r = KbActFileSync(g_kbSecJobDir, g_kbSecJobData, g_kbSecJobLen);
		g_kbSecResult.store(r > 0 ? 1 : -1, std::memory_order_relaxed);
		if (r == 1) Log("kb list: file written (%d bytes)", g_kbSecJobLen);
		g_kbSecReq.store(0, std::memory_order_release);
	} else if (req == 2) {
		if (KbActFileExists(g_kbSecJobDir)) {
			KbActFileDelete(g_kbSecJobDir);
			Log("kb list: Skeeto section files removed");
		}
		g_kbSecResult.store(1, std::memory_order_relaxed);
		g_kbSecReq.store(0, std::memory_order_release);
	}
}

static void KbListSectionBuild(char* out, int cap) {
	struct Item { const char* cmd; UiId id; const wchar_t* zh; };
	const Item items[] = {
		{ "skeeto_menu", UiId::KbSecMenu, L"打开 / 关闭 Skeeto 菜单" },
		{ "skeeto_nav", UiId::KbSecNav, L"小地图导航与物资显示 开 / 关" },
		{ "skeeto_nav_goal", UiId::KbSecNavGoal, L"切换导航安全屋候选；控制台可输入 auto 或编号" },
		{ "+skeeto_tab", UiId::KbSecTabSkeeto,
			L"TAB 单击显示 Skeeto 面板；双击显示原版计分板" },
		{ "+skeeto_tab_vanilla", UiId::KbSecTabVanilla,
			L"TAB 单击显示原版计分板；双击显示 Skeeto 面板" },
		{ "+skeeto_chapterstats", UiId::KbSecChapStats, L"按住查看本章统计（章节结算面板）" },
		{ "skeeto_spotlight", UiId::KbSecSpotlight, L"聚光灯夜视仪 开 / 关" },
		{ "skeeto_hud_toggle", UiId::KbSecHud, L"隐藏 / 显示 Skeeto 自定义 HUD" },
		{ "skeeto_world_hud_toggle", UiId::KbSecWorldHud, L"隐藏 / 显示 Skeeto 世界 HUD" },
		{ "skeeto_xhair_toggle", UiId::KbSecXhair, L"隐藏 / 显示 Skeeto 准星" },
		{ "skeeto_viewmodel_mirror", UiId::KbSecViewModelMirror, L"全局镜像反转 开 / 关" },
		{ "skeeto_acid_outline_toggle", UiId::KbSecAcid, L"口水范围轮廓 开 / 关" },
		{ "skeeto_supply_scan", UiId::KbSecSupplyScan, L"物资扫描，即Survivor Sense" },
		{ "skeeto_interact_scan", UiId::KbSecInteractScan, L"可交互物品扫描" },
		{ "skeeto_freecam", UiId::KbSecFreeCam, L"自由镜头切换飞行" },
		{ "skeeto_bug_teleport", UiId::KbSecBugTeleport, L"传送到最近无敌Bug点（仅本地服）" },
		{ "skt_cfg_next", UiId::KbSecCfgNext, L"下一个 Config Override 预设" },
		{ "skt_cfg_prev", UiId::KbSecCfgPrev, L"上一个 Config Override 预设" },
		{ "skeeto_background_toggle", UiId::KbSecBgToggle, L"主菜单背景引擎 开 / 关" },
		{ "skeeto_background_next", UiId::KbSecBgNext, L"切换下一个主菜单背景" },
		{ "skeeto_background_pause", UiId::KbSecBgPause, L"暂停 / 继续 MP4 主菜单背景" },
		{ "skeeto_ui_reload", UiId::KbSecUiReload, L"重载 Skeeto UI（字体 / 贴图）" },
		{ "skeeto_clear_datacache", UiId::KbSecClearCache, L"清理未锁定的 datacache 缓存" },
	};
	int o = snprintf(out, cap,
		"\"blank\"\t\t\"==========================\"\r\n"
		"\"blank\"\t\t\"Skeeto\"\r\n"
		"\"blank\"\t\t\"==========================\"\r\n");
	for (const Item& it : items) {
		if (o <= 0 || o >= cap - 8) break;
		char label[192]{};
		if (WideCharToMultiByte(CP_UTF8, 0, UiText(it.id, it.zh), -1, label, (int)sizeof(label), nullptr, nullptr) <= 0)
			strcpy(label, it.cmd);
		for (char* p = label; *p; ++p)
			if (*p == '"' || *p == '\r' || *p == '\n') *p = ' ';
		const int n = snprintf(out + o, (size_t)(cap - o), "\"%s\"\t\t\"%s\"\r\n", it.cmd, label);
		if (n <= 0 || n >= cap - o) break;
		o += n;
	}
}

static void KbListSectionTick() {
	const DWORD now = GetTickCount();
	if (!g_optKbListSection) {
		if (!g_kbSecApplied && !g_kbSecWaiting && g_kbSecCleanPosted) return;
		if (g_kbSecReq.load(std::memory_order_acquire) != 0) return; // job in flight
		char dir[MAX_PATH]{};
		KbListSectionDir(dir, sizeof(dir));
		if (dir[0] && g_kbSecApplied) FsKbActRemovePath(dir);
		g_kbSecApplied = false;
		g_kbSecFileReady = false;
		g_kbSecWaiting = false;
		g_kbSecSig = -1;
		g_kbSecFails = 0;
		g_kbSecGaveUp = false;
		g_kbSecNextAt = 0;
		if (dir[0]) {
			strcpy_s(g_kbSecJobDir, dir);
			g_kbSecReq.store(2, std::memory_order_release); // worker deletes if present
		}
		g_kbSecCleanPosted = true;
		return;
	}
	g_kbSecCleanPosted = false;
	if (g_kbSecGaveUp) return;
	if (g_kbSecWaiting) {
		if (g_kbSecReq.load(std::memory_order_acquire) != 0) return;
		g_kbSecWaiting = false;
		if (g_kbSecResult.load(std::memory_order_relaxed) != 1) {
			if (++g_kbSecFails >= 30) {
				g_kbSecGaveUp = true;
				Log("kb list: Skeeto section give up (write failed %d)", g_kbSecFails);
			}
			g_kbSecNextAt = now + 2000u;
			return;
		}
		g_kbSecFileReady = true;
		g_kbSecApplied = false;
		g_kbSecFails = 0;
		g_kbSecNextAt = 0;
	}
	if (g_kbSecNextAt && (LONG)(now - g_kbSecNextAt) < 0) return;
	if (g_paintLoading.load(std::memory_order_relaxed)) {
		g_kbSecNextAt = now + 1000u;
		return;
	}
	g_kbSecNextAt = now + 5000u;
	char dir[MAX_PATH]{};
	KbListSectionDir(dir, sizeof(dir));
	if (!dir[0]) {
		g_kbSecGaveUp = true;
		return;
	}
	const int sig = (g_uiEnglish.load(std::memory_order_relaxed) ? 1 : 0) | (kKbListSectionRev << 1);
	if (!g_kbSecFileReady || sig != g_kbSecSig) {
		if (g_kbSecReq.load(std::memory_order_acquire) != 0) {
			g_kbSecNextAt = now + 500u;
			return;
		}
		// State edge (startup / enable / language): read the current list
		// through the engine filesystem (our path removed first), compose, post write.
		char* orig = nullptr;
		int origLen = 0;
		const int r = FsKbActReadOriginal(dir, &orig, &origLen);
		g_kbSecApplied = false;
		g_kbSecFileReady = false;
		if (r < 0 || (r == 0 && ++g_kbSecFails >= 30)) {
			g_kbSecGaveUp = true;
			Log("kb list: Skeeto section give up r=%d fails=%d", r, g_kbSecFails);
			return;
		}
		if (r == 0) {
			g_kbSecNextAt = now + 2000u;
			return;
		}
		const unsigned char* ub = (const unsigned char*)orig;
		const bool bom = origLen >= 3 && ub[0] == 0xEF && ub[1] == 0xBB && ub[2] == 0xBF;
		int o = 0;
		const int cap = (int)sizeof(g_kbSecJobData);
		if (bom) {
			memcpy(g_kbSecJobData, ub, 3);
			o = 3;
		}
		KbListSectionBuild(g_kbSecJobData + o, cap - o);
		o += (int)strlen(g_kbSecJobData + o);
		const char* body = bom ? orig + 3 : orig;
		const int bodyLen = bom ? origLen - 3 : origLen;
		const bool fits = o + bodyLen <= cap;
		if (fits) {
			memcpy(g_kbSecJobData + o, body, (size_t)bodyLen);
			o += bodyLen;
		}
		free(orig);
		if (!fits) {
			g_kbSecGaveUp = true;
			Log("kb list: list too large (%d), give up", o + bodyLen);
			return;
		}
		strcpy_s(g_kbSecJobDir, dir);
		g_kbSecJobLen = o;
		g_kbSecSig = sig;
		g_kbSecResult.store(0, std::memory_order_relaxed);
		g_kbSecReq.store(1, std::memory_order_release);
		g_kbSecWaiting = true;
		return;
	}
	if (!g_kbSecApplied) {
		FsKbActAddPath(dir);
		g_kbSecApplied = FsKbActVerify(g_kbSecJobData, g_kbSecJobLen);
		if (!g_kbSecApplied) {
			FsKbActRemovePath(dir);
			g_kbSecGaveUp = true;
			return;
		}
		g_kbSecFails = 0;
		Log("kb list: Skeeto section mounted sig=%d", g_kbSecSig);
	}
	// Do not fight later addon mounts or repeatedly rebuild another mod's list.

}

static void SktUiRebindHudMats() {
	if (!g_surf || g_hudMatN <= 0) return;
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	if (!setFile || !IsExec((void*)setFile)) return;
	for (int i = 0; i < g_hudMatN; ++i) {
		HudMatCache& c = g_hudMat[i];
		if (c.id < 0 || !c.name[0]) continue;
		__try {
			setFile(g_surf, c.id, c.name, 0, false);
			c.rebind = false;
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			c.probeMisses = 0;
			c.retry = true;
			c.rebind = false;
			c.id = -1;
			c.tw = 0;
			c.th = 0;
		}
	}
	HudMatRebuildHot();
}

static void SktUiRebindTexXhair() {
	if (!g_surf || g_texXhairId < 0 || !g_texXhairBound[0]) return;
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	if (!setFile || !IsExec((void*)setFile)) return;
	__try {
		setFile(g_surf, g_texXhairId, g_texXhairBound, 0, false);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_texXhairId = -1;
		g_texXhairBound[0] = 0;
		g_texXhairW = g_texXhairH = 0;
	}
	g_texXhairMissingUntil = 0;
	g_texXhairProbeMisses = 0;
	g_texXhairProbeAt = 0;
}

// 0 fullscreen, 1 windowed, 2 borderless.
static int SktUiWindowedFlag() {
	HWND hwnd = (g_gameHwnd && IsWindow(g_gameHwnd)) ? g_gameHwnd : FindGameWindow();
	if (hwnd) {
		const LONG style = GetWindowLong(hwnd, GWL_STYLE);
		if (style & (WS_CAPTION | WS_THICKFRAME))
			return 1;
	}
	if (CmdLineHasFlag("-window") || CmdLineHasFlag("-sw"))
		return 1;
	if (CmdLineHasFlag("-noborder"))
		return 2;
	char root[MAX_PATH]{};
	SkeetoGameRoot(root, sizeof(root));
	if (!root[0]) return 0;
	char path[MAX_PATH]{};
	snprintf(path, sizeof(path), "%s\\left4dead2\\cfg\\video.txt", root);
	FILE* f = fopen(path, "rb");
	if (!f) {
		snprintf(path, sizeof(path), "%s\\cfg\\video.txt", root);
		f = fopen(path, "rb");
	}
	if (!f) return 0;
	char buf[2048]{};
	const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n < sizeof(buf) ? n : sizeof(buf) - 1] = 0;
	auto readQuoted01 = [](const char* key, const char* bufIn) -> int {
		const char* p = strstr(bufIn, key);
		if (!p) return -1;
		const char* end = p + 80;
		for (const char* s = p; s < end && *s; ++s) {
			if (s[0] == '"' && s[2] == '"' && (s[1] == '0' || s[1] == '1'))
				return s[1] - '0';
		}
		return -1;
	};
	const int fs = readQuoted01("setting.fullscreen", buf);
	const int nb = readQuoted01("setting.nowindowborder", buf);
	if (fs == 1) return 0;
	if (nb == 1) return 2;
	if (fs == 0) return 1;
	return 0;
}

static void SktUiIssueVideoMode(int windowed) {
	char cmd[96]{};
	snprintf(cmd, sizeof(cmd), "mat_setvideomode %d %d %d",
		g_sktUiVideoW, g_sktUiVideoH, windowed);
	EngClientCmdUnrestricted(cmd);
}

static void SktUiDropAllFonts() {
	++g_sktFontEpoch;
	// Navigation owns ISurface font-size state outside the shared HUD cache.
	skeeto_nav::InvalidateFonts();
	SurfFillFlush();
	SurfDrawColorInvalidate();
	SurfFontCachePurge();
	if (g_menuGdiFont) {
		DeleteObject(g_menuGdiFont);
		g_menuGdiFont = nullptr;
	}
	g_menuGdiFontTall = 0;
	g_menuFont = 0;
	g_menuFontTall = 0;
	g_hudFont = 0;
	ClientDmgNumInvalidateFonts();
	MenuShellInvalidateFont();
	ElimInvalidateFont();
	ClockInvalidateFont();
	ElimHudInvalidateSpeedTimerFonts();
	NetGraphHudInvalidateFont();
	MemoryHudInvalidateFont();
	CacheOffloadHudInvalidateFont();
	SiPresenceHudInvalidateFont();
	VoiceHudInvalidateFont();
	FinaleHudInvalidateFont();
	LastMusicInvalidateFont();
	TankNoticeHudInvalidateFont();
	TankRockNoticeHudInvalidateFont();
	DamageSourceHudInvalidateFont();
	FriendlyFireHudInvalidateFont();
	SiAggroHudInvalidateFont();
	WitchRageHudInvalidateFont();
	WitchHpHudInvalidateFont();
	BossDmgBoardInvalidateFont();
	IgniteHudInvalidateFont();
	AdrenHudInvalidateFont();
	ShoveHudInvalidateFont();
	HazHudInvalidateFont();
	AmmoHudInvalidateFont();
	MapHudInvalidateFont();
	CapHudInvalidateFont();
	ReviveHudInvalidateFont();
	WitchStartleHudInvalidateFont();
	InteractHudDropFont();
	KillStreakHudInvalidateFont();
	g_siWarnIconFont = 0;
	g_dirPhaseFontId = 0;
	g_hudLayoutFont = 0;
	// clock layout fonts cleared in ClockInvalidateFont
	ElimHudInvalidateLayoutFonts();
	g_hudLayoutSubFont = 0;
	g_mapLayoutFontId = 0;
	g_mapLayoutFontSmId = 0;
	g_adrenLayoutFontId = 0;
	g_adrenLayoutFontSmId = 0;
	g_hudSubFont = 0;
	StaggerHudInvalidateFont();
	g_teamFont = 0;
	g_teamFontSm = 0;
	g_teamFontLg = 0;
	g_dirFont = 0;
	g_teamWorldNamesFont = 0;
	g_teamWorldNamesFontPx = 0;
	g_teamWorldFont = 0;
	g_worldKillFont = 0;
	KillFeedInvalidateFont();
	MateAlertInvalidateFont();
	MenuMarkDirty();
}

static bool SktUiSoftReload(bool force) {
	const DWORD now = GetTickCount();
	if (!force && g_sktUiReloadAt && (LONG)(now - g_sktUiReloadAt) < 1500) {
		ConEcho("[Skeeto] UI reload skipped; wait a moment");
		return false;
	}
	g_sktUiReloadAt = now;
	g_sktUiReloadNoticeUntil = now + 2500u;
	g_sktUiFontsHold = false;
	SurfWorldNamesFontRefresh();
	SktUiDropAllFonts();
	SktUiRebindHudMats();
	SktUiRebindTexXhair();
	ConEcho("[Skeeto] SKT UI fonts/textures rebuilt");
	Log("ui soft reload epoch=%d", g_sktFontEpoch);
	return true;
}

static void SktUiPumpReload() {
	const DWORD now = GetTickCount();
	if (g_sktUiReloadRequest) {
		g_sktUiReloadRequest = false;
		SktUiSoftReload(false);
	}
	if (g_sktUiVideoRequest) {
		g_sktUiVideoRequest = false;
		if (g_sktUiVideoPhase != 0) {
			ConEcho("[Skeeto] display reset already running");
		} else if (g_sktUiVideoAt && (LONG)(now - g_sktUiVideoAt) < 10000) {
			ConEcho("[Skeeto] display reset skipped; wait a moment");
		} else {
			g_sktUiVideoAt = now;
			g_sktUiVideoPhase = 1;
		}
	}
	if (g_sktUiVideoPhase == 1) {
		int sw = 0, sh = 0;
		if (!SurfGetScreenSize(&sw, &sh) || sw < 640 || sh < 480) {
			ConEcho("[Skeeto] display reset could not read the screen size");
			g_sktUiFontsHold = false;
			g_sktUiVideoPhase = 0;
			return;
		}
		g_sktUiVideoW = sw;
		g_sktUiVideoH = sh;
		g_sktUiVideoWindowed = SktUiWindowedFlag();
		g_sktUiWatchQuietUntil = now + 10000u;
		g_sktUiFontsHold = true;
		SktUiDropAllFonts();
		const int other = (g_sktUiVideoWindowed == 0) ? 1 : 0;
		g_sktUiVideoPhase = 2; // Publish before commands that may re-enter Paint.
		SktUiIssueVideoMode(other);
		ConEcho("[Skeeto] bouncing display mode; fonts rebuild after settle");
		return;
	}
	if (g_sktUiVideoPhase == 2) {
		g_sktUiVideoAt = now;
		g_sktUiVideoPhase = 3;
		SktUiIssueVideoMode(g_sktUiVideoWindowed);
		return;
	}
	if (g_sktUiVideoPhase == 3) {
		// Wait until the mode bounce has finished — same window where a manual
		// skeeto_ui_reload already restores text. Bounded: one wait, then at most
		// two SoftReload passes (not an unbounded heal loop).
		if ((LONG)(now - g_sktUiVideoAt) < 3000) return;
		g_sktUiVideoSoftLeft = 2;
		g_sktUiVideoSoftAt = now;
		g_sktUiVideoPhase = 4;
	}
	if (g_sktUiVideoPhase == 4) {
		if ((LONG)(now - g_sktUiVideoSoftAt) < 0) return;
		SktUiSoftReload(true);
		--g_sktUiVideoSoftLeft;
		if (g_sktUiVideoSoftLeft <= 0) {
			g_sktUiVideoPhase = 0;
			return;
		}
		g_sktUiVideoSoftAt = now + 1500u;
	}
}

static void SktUiReloadNoticePaint() {
	if (!g_sktUiReloadNoticeUntil) return;
	const DWORD now = GetTickCount();
	if ((LONG)(now - g_sktUiReloadNoticeUntil) >= 0) {
		g_sktUiReloadNoticeUntil = 0;
		return;
	}
	if (!g_surf || !MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 80) return;
	if (!g_menuFont)
		SurfEnsureFont(g_uiFont > 0 ? g_uiFont : 18);
	if (!g_menuFont) return;
	const wchar_t* text = UiText(UiId::SktUiReloadDone, L"SKT UI 已重载");
	const int tw = SurfTextWFont(g_menuFont, text);
	const int th = g_menuFontTall > 0 ? g_menuFontTall : 18;
	const int pad = 12;
	const int w = tw + pad * 2;
	const int h = th + 14;
	int x = sw / 2 - w / 2;
	if (x < 8) x = 8;
	const int y = 36;
	SurfColor(6, 18, 12, 220);
	SurfFill(x, y, x + w, y + h);
	SurfColor(90, 220, 130, 240);
	SurfFill(x, y, x + w, y + 3);
	SurfTextAt(g_menuFont, x + pad, y + 6, RGB(190, 255, 200), text);
}

static void SktUiWatchScreen() {
	if (g_sktUiVideoPhase != 0) return;
	if (g_sktUiWatchQuietUntil && (LONG)(GetTickCount() - g_sktUiWatchQuietUntil) < 0) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	static int s_w = 0, s_h = 0, s_pendW = 0, s_pendH = 0;
	static DWORD s_pendAt = 0;
	if (!s_w) {
		s_w = sw;
		s_h = sh;
		return;
	}
	if (sw == s_w && sh == s_h) {
		s_pendAt = 0;
		return;
	}
	const DWORD now = GetTickCount();
	if (!s_pendAt || sw != s_pendW || sh != s_pendH) {
		s_pendW = sw;
		s_pendH = sh;
		s_pendAt = now;
		return;
	}
	if ((LONG)(now - s_pendAt) < 500) return;
	s_w = sw;
	s_h = sh;
	s_pendAt = 0;
	g_sktUiWatchQuietUntil = now + 2000u;
	SktUiSoftReload(true);
}

// MateAlert runtime → skeeto_mate_alert.cpp

// TankSpawn/Horde notice → skeeto_tank_notice_hud.cpp

static void FinaleRescueHudStart(const char* eventName) {
	if (!g_optFinaleRescueHud || !SkeetoFeaturesOn()) return;
	if (g_finaleRescueActive) return;
	g_finaleRescueActive = true;
	g_finaleRescueT0 = GetTickCount();
	g_finaleRescueVehicleReady = false;
	g_finaleRescueVehicleAt = 0;
	g_finaleTankNodeCount = 0;
	Log("finale rescue HUD start event=%s", eventName ? eventName : "?");
}

static void FinaleRescueHudOnTankSpawn() {
	if (!g_finaleRescueActive || g_finaleRescueVehicleReady) return;
	const DWORD now = GetTickCount();
	if (g_finaleTankNodeCount < kFinaleTankNodeMax)
		++g_finaleTankNodeCount;
	Log("finale rescue tank node=%d elapsed=%lus", g_finaleTankNodeCount,
		(unsigned long)((now >= g_finaleRescueT0) ? (now - g_finaleRescueT0) / 1000 : 0));
}

static void FinaleRescueHudOnVehicleReady() {
	if (!g_finaleRescueActive) return;
	g_finaleRescueVehicleReady = true;
	g_finaleRescueVehicleAt = GetTickCount();
	Log("finale rescue vehicle_ready elapsed=%lus",
		(unsigned long)((g_finaleRescueVehicleAt >= g_finaleRescueT0)
			? (g_finaleRescueVehicleAt - g_finaleRescueT0) / 1000 : 0));
}



// DirectorPhaseHudReset/Sample → skeeto_director_phase_hud.cpp


// RouteProgressHudPaint → skeeto_route_progress_hud.cpp

// DirectorPhaseHudPaint → skeeto_director_phase_hud.cpp

// KillStreakHudEnsureFonts → skeeto_killstreak_hud.cpp

// KillStreakHudPaint → skeeto_killstreak_hud.cpp

static void FinaleRescueHudPaint() {
	const bool preview = HudMenuPage(32);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optFinaleRescueHud, 32)) return;
	const bool live = g_finaleRescueActive;
	const bool fake = (preview || HudLayoutPeer(g_optFinaleRescueHud, 32)) && !live;
	if (!live && !fake) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	FinaleHudEnsureFonts();
	if (!g_finaleHudFontId || !g_finaleHudFontSmId) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_finaleHudScale;

	const DWORD now = GetTickCount();
	DWORD elapsedMs = 0;
	bool vehicleReady = false;
	int tankNodeCount = 0;
	if (fake) {
		elapsedMs = 155000;
		vehicleReady = false;
		tankNodeCount = 2;
	} else {
		elapsedMs = now >= g_finaleRescueT0 ? now - g_finaleRescueT0 : 0;
		vehicleReady = g_finaleRescueVehicleReady;
		tankNodeCount = g_finaleTankNodeCount;
	}

	const int elapsedSec = (int)(elapsedMs / 1000);
	wchar_t num[16]{};
	swprintf_s(num, 16, L"%02d:%02d", elapsedSec / 60, elapsedSec % 60);

	wchar_t status[48]{};
	swprintf_s(status, 48, tankNodeCount >= kFinaleTankNodeMax
		? UiText(UiId::Text_97534a94, L"%s / 坦克事件 %d+")
		: UiText(UiId::Text_f725d4ab, L"%s / 坦克事件 %d"),
		vehicleReady ? UiText(UiId::Text_4d42322d, L"救援车已到") : UiText(UiId::Text_5c760429, L"等待救援车"), tankNodeCount);
	const wchar_t* title = UiText(UiId::Text_3f855867, L"终局救援");
	const int titleW = SurfTextWFont(g_finaleHudFontSmId, title);
	const int numW = SurfTextWFont(g_finaleHudFontId, num);
	const int statusW = SurfTextWFont(g_finaleHudFontSmId, status);
	const int titleGap = HudScalePx(16, sc);
	int inner = titleW + titleGap + numW;
	if (statusW > inner) inner = statusW;
	if (inner < HudScalePx(112, sc)) inner = HudScalePx(112, sc);

	const int numH = g_finaleHudFontTall > 0 ? g_finaleHudFontTall + 2 : 16;
	const int smH = g_finaleHudFontSmTall > 0 ? g_finaleHudFontSmTall + 2 : 12;
	const int topH = numH > smH ? numH : smH;
	const int padX = HudScalePx(10, sc);
	const int padY = HudScalePx(6, sc);
	const int barH = HudScalePx(4, sc);
	const int panelW = padX * 2 + inner;
	const int panelH = padY * 2 + topH + HudScalePx(5, sc) + barH
		+ HudScalePx(5, sc) + smH;

	int x = 0, y = 0;
	HudFinalizePos(&g_finaleHudAbs, &g_finaleHudOffX, &g_finaleHudOffY,
		g_finaleHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = vehicleReady ? RGB(88, 220, 168) : RGB(255, 108, 56);

	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	HudTopAccent(x, y, panelW, accent, 2);
	HudCornerBrackets(x, y, panelW, panelH, 7, accent, preview ? 170 : 110);

	const int tx = x + padX;
	int ty = y + padY;
	SurfTextAt(g_finaleHudFontSmId, tx, ty + (topH - smH) / 2,
		RGB(180, 198, 214), title);
	const int nx = x + panelW - padX - numW;
	SurfTextAt(g_finaleHudFontId, nx, ty, RGB(240, 248, 255), num);
	ty += topH + HudScalePx(5, sc);

	const int gaugePct = tankNodeCount * 100 / kFinaleTankNodeMax;
	HudSegGauge(tx, ty, inner, barH, gaugePct, accent, kFinaleTankNodeMax);
	ty += barH + HudScalePx(5, sc);
	const COLORREF statusColor = vehicleReady ? RGB(150, 230, 200) : RGB(170, 182, 198);
	SurfTextAt(g_finaleHudFontSmId, x + (panelW - statusW) / 2, ty, statusColor, status);
	if (preview) {
		SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 150);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}

void MenuAdjustSoundVolume(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageSoundVolume) return;
	if (!SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel)) return;
	int* value = SoundVolumePercentPtr(g_soundVolumeMenuSel);
	if (!value) return;
	*value += delta;
	ClientUxSettingsClampVolumes();
	AudioMixerPushConVars();
	SaveSettings();
	Log("menu: classifiedSoundVolume selection=%d value=%d", g_soundVolumeMenuSel, *value);
	EngClientCmd("play buttons/button14");
}

void MenuAdjustAudioMixerAux(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageSoundVolume) return;
	if (!SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel)) return;
	const SoundVolumeAuxMenuItem* item = SoundVolumeAuxItemForSelection(g_soundVolumeAuxSel);
	if (!item || item->action == SoundVolumeAuxAction::OpenDspLock) return;
	const SoundVolumeAuxAction action = item->action;
	if (action == SoundVolumeAuxAction::AdjustHitFeedback) {
		g_optSfxVol += delta;
		MenuShellClampSfxVol();
		AudioMixerPushConVars();
	} else if (action == SoundVolumeAuxAction::AdjustLastMusic) {
		LastMusicAdjustVolume(delta);
	} else if (action == SoundVolumeAuxAction::AdjustSafeMusic) {
		SafeMusicAdjustVolume(delta);
	} else {
		g_backgroundVolume += delta;
		if (g_backgroundVolume < 0) g_backgroundVolume = 0;
		if (g_backgroundVolume > 100) g_backgroundVolume = 100;
		SkeetoBackgroundSetVolume(g_backgroundVolume);
		if (g_backgroundVolumeVar)
			CvarPokeFloatValue(g_backgroundVolumeVar, (float)g_backgroundVolume);
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustFlashlightBrightness(int delta);

void MenuAdjustFlashlightBrightnessForMenu(int delta) {
	MenuAdjustFlashlightBrightness(delta);
}

static void MenuAdjustFlashlightBrightness(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageForceCvar || g_menuSub != 0) return;
	g_clientFlashlightBrightnessQ += delta;
	if (g_clientFlashlightBrightnessQ < 0) g_clientFlashlightBrightnessQ = 0;
	if (g_clientFlashlightBrightnessQ > 12) g_clientFlashlightBrightnessQ = 12;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	Log("menu: flashlightBrightness=%.2f", (double)g_clientFlashlightBrightnessQ * 0.25);
	EngClientCmd("play buttons/button14");
}

void MenuAdjustViewRoll(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageViewRollSetup) return;
	if (g_viewRollAdjSel == 1) {
		g_optLocalViewRollSpeed += delta * 10;
		ClampLocalViewRollSpeed();
		Log("menu: localViewRollSpeed=%d on=%d", g_optLocalViewRollSpeed, g_optLocalViewRoll ? 1 : 0);
	} else {
		g_optLocalViewRollAngle += delta;
		ClampLocalViewRollAngle();
		Log("menu: localViewRollAngle=%d on=%d", g_optLocalViewRollAngle, g_optLocalViewRoll ? 1 : 0);
	}
	ClientUxApplyViewRoll(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

void MenuAdjustDissolveMs(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageDissolveSetup) return;
	int v = g_optClientDissolveMs + delta;
	if (v < kDissMsMin) v = kDissMsMin;
	if (v > kDissMsMax) v = kDissMsMax;
	if (v == g_optClientDissolveMs) return;
	g_optClientDissolveMs = v;
	SaveSettings();
	Log("menu: clientDissolveMs=%d", g_optClientDissolveMs);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustLocalDebugFootsteps(int delta) {
	if (!ListenDetectHost()) return;
	int level = g_optLocalDebugFootsteps;
	if (level < 1 || level > 3) level = 1;
	else level = 1 + ((level - 1 + (delta < 0 ? 2 : 1)) % 3);
	g_optLocalDebugFootsteps = level;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustUiBgAlpha(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageMenuStyle) return;
	g_uiBgAlpha += delta;
	MenuShellClampStyle();
	SaveSettings();
	Log("menu: uiBgAlpha=%d", g_uiBgAlpha);
	MenuShellApplyLayeredAlpha();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustElimOffset(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageElimHud) return;
	g_elimOffX += delta;
	ClampElimHud();
	SaveSettings();
	Log("menu: elimOffX=%d", g_elimOffX);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustElimFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageElimHud) return;
	g_elimFont += delta;
	ClampElimHud();
	ElimInvalidateFont();
	SaveSettings();
	Log("menu: elimFont=%d", g_elimFont);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustClockFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageWorldClock) return;
	g_clockFont += delta;
	ClampClockHud();
	ClockInvalidateFont();
	SaveSettings();
	Log("menu: clockFont=%d", g_clockFont);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustSpeedFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageSpeed) return;
	g_speedFont += delta;
	ClampSpeedHud();
	ElimHudInvalidateSpeedTimerFonts();
	SaveSettings();
	Log("menu: speedFont=%d", g_speedFont);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustTimerFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageRoundTimer) return;
	g_timerFont += delta;
	ClampTimerHud();
	ElimHudInvalidateSpeedTimerFonts();
	SaveSettings();
	Log("menu: timerFont=%d", g_timerFont);
	EngClientCmd("play buttons/button14");
}

static bool MenuKeyEdge(int vk, bool* prev) {
	const bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
	const bool fire = down && !*prev;
	*prev = down;
	return fire;
}

// Menu keys: Paint GetAsyncKeyState edges for UI (physical 0–9 / numpad / Esc / -/=).
// IN_KeyEvent (chained once) only *eats* those ButtonCodes while menu is open so
// slot* binds do not fire — does not replace this poll. GASK cost is tiny vs HUD draw.
// Direction keys nudge HUD; do not touch WASD.
static void MenuPollPaintKeys() {
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) {
		g_radarEditRequest.store(-1, std::memory_order_release); return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)) g_radarEditRequest.store(-1, std::memory_order_release);
	if (!g_paintInGame.load(std::memory_order_relaxed)
		&& !g_mainUiInputReady.load(std::memory_order_acquire)) return;
	if (!g_gameHwnd || !IsWindow(g_gameHwnd))
		g_gameHwnd = FindGameWindow();
	HWND fg = GetForegroundWindow();
	if (!fg || !g_gameHwnd || fg != g_gameHwnd) {
		g_radarEditRequest.store(-1, std::memory_order_release);
		if (skeeto_nav::RadarEditing()) skeeto_nav::RadarEndEdit();
		if (skeeto_nav::Editing()) {
			skeeto_nav::EndEdit();
			g_settingsDirty = true;
			g_settingsSaveAt = GetTickCount() + 400u;
		}
		return;
	}

	const int radarRequest = g_radarEditRequest.load(std::memory_order_acquire);
	if (radarRequest >= 0 && (!g_optSupplyRadar || !g_paintInGame.load(std::memory_order_relaxed)
		|| g_menuVisible || HudCustomHidden() || !RadarMenuItemEnabled((unsigned)radarRequest)))
		g_radarEditRequest.store(-1, std::memory_order_release);
	else if (radarRequest >= 0 && !g_paintGameUiVisible.load(std::memory_order_relaxed) && !BackgroundConsoleOpen()) {
		g_radarEditRequest.store(-1, std::memory_order_release);
		skeeto_nav::RadarBeginEdit((unsigned)radarRequest);
	}
	static bool radarWasEditing = false;
	static bool confirm = false, cancel = false, chat = false, teamChat = false, console = false, bracket = false;
	if (skeeto_nav::RadarEditing()) {
		if (!radarWasEditing) {
			confirm = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
			cancel = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
			chat = (GetAsyncKeyState('Y') & 0x8000) != 0;
			teamChat = (GetAsyncKeyState('U') & 0x8000) != 0;
			console = (GetAsyncKeyState(VK_OEM_3) & 0x8000) != 0;
			bracket = (GetAsyncKeyState(VK_OEM_4) & 0x8000) != 0;
			radarWasEditing = true;
		}
		if (g_menuVisible || g_paintGameUiVisible.load(std::memory_order_relaxed)
			|| HudCustomHidden() || !g_paintInGame.load(std::memory_order_relaxed)) {
			skeeto_nav::RadarEndEdit(); return;
		}
		static const unsigned editKeys[] = {VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_SHIFT,VK_OEM_MINUS,VK_OEM_PLUS,VK_SUBTRACT,VK_ADD,'R',VK_TAB};
		for (unsigned key : editKeys)
			skeeto_nav::RadarEditKey(key, (GetAsyncKeyState((int)key) & 0x8000) != 0);
		// Edits apply live and persist through the debounced settings save; every exit key only leaves edit mode.
		const bool confirmEdge = MenuKeyEdge(VK_RETURN, &confirm);
		if (MenuKeyEdge(VK_ESCAPE, &cancel) || MenuKeyEdge('Y', &chat)
			|| MenuKeyEdge('U', &teamChat) || MenuKeyEdge(VK_OEM_3, &console)
			|| (g_optForceMenuBind && MenuKeyEdge(VK_OEM_4, &bracket)) || confirmEdge) {
			skeeto_nav::RadarEndEdit(); RadarMenuChanged();
		}
		return;
	}
	radarWasEditing = false;
	if (skeeto_nav::Editing()) {
		static const unsigned editKeys[] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 'B', 'S'};
		for (unsigned key : editKeys)
			skeeto_nav::EditKey(key, (GetAsyncKeyState((int)key) & 0x8000) != 0);
		static bool exitEnter = false, exitEsc = false, exitTwo = false;
		static bool exitY = false, exitU = false, exitConsole = false;
		if (MenuKeyEdge(VK_RETURN, &exitEnter) || MenuKeyEdge(VK_ESCAPE, &exitEsc)
			|| MenuKeyEdge('2', &exitTwo) || MenuKeyEdge('Y', &exitY)
			|| MenuKeyEdge('U', &exitU) || MenuKeyEdge(VK_OEM_3, &exitConsole)) {
			skeeto_nav::EndEdit();
			g_settingsDirty = true;
			g_settingsSaveAt = GetTickCount() + 400u;
		}
		return;
	}

	static bool pOem4 = false, pEsc = false;
	static bool pDigit[10]{}, pNum[10]{};
	static bool pMinus = false, pPlus = false, pSub = false, pAdd = false;
	static bool pLeft = false, pRight = false;

	const bool bracketPressed = MenuKeyEdge(VK_OEM_4, &pOem4);
	if (g_optForceMenuBind && bracketPressed && GetTickCount() >= g_menuIgnoreOpenUntil) {
		if (GetTickCount() - g_menuCmdStamp >= 120)
			MenuToggle();
	}
	if (!g_optForceMenuBind) {
		const DWORD pendingAt = g_menuBracketPendingAt.load(std::memory_order_acquire);
		const DWORD now = GetTickCount();
		DWORD expected = pendingAt;
		if (pendingAt && now - pendingAt >= 80u
			&& g_menuBracketPendingAt.compare_exchange_strong(
				expected, 0u, std::memory_order_acq_rel)) {
			if (now - g_menuCmdStamp >= 120u)
				MenuToggle();
		}
	} else {
		g_menuBracketPendingAt.store(0, std::memory_order_release);
	}
	if (!g_menuVisible || g_menuParked)
		return;

	if (MenuKeyEdge(VK_ESCAPE, &pEsc)) MenuOnVk(VK_ESCAPE);
	static bool pluginRefreshKey=false;
	if(g_menuPage==kMenuPagePluginPage){if(MenuKeyEdge('R',&pluginRefreshKey))MenuOnVk('R');}
	else pluginRefreshKey=false;
	ViewModelHeldEditPump();
	const bool vmHeld = g_menuPage == kMenuPageViewModel;
	if (MenuKeyEdge(VK_OEM_MINUS, &pMinus) && !vmHeld) MenuOnVk(VK_OEM_MINUS);
	if (MenuKeyEdge(VK_OEM_PLUS, &pPlus) && !vmHeld) MenuOnVk(VK_OEM_PLUS);
	if (MenuKeyEdge(VK_SUBTRACT, &pSub) && !vmHeld) MenuOnVk(VK_SUBTRACT);
	if (MenuKeyEdge(VK_ADD, &pAdd) && !vmHeld) MenuOnVk(VK_ADD);
	// </> 翻页：仅多子页页生效。HUD 编辑页方向键留给挪 HUD。
	if (MenuPageSubCount(g_menuPage) > 1) {
		if (MenuKeyEdge(VK_LEFT, &pLeft))  MenuSubTurn(-1);
		if (MenuKeyEdge(VK_RIGHT, &pRight)) MenuSubTurn(+1);
	} else {
		MenuKeyEdge(VK_LEFT, &pLeft);
		MenuKeyEdge(VK_RIGHT, &pRight);
	}
	for (int d = 0; d < 10; ++d) {
		if (MenuKeyEdge('0' + d, &pDigit[d])) MenuOnVk((DWORD)('0' + d));
		if (MenuKeyEdge(VK_NUMPAD0 + d, &pNum[d])) MenuOnVk((DWORD)(VK_NUMPAD0 + d));
	}
}

static void MenuTickElimNudge() {
	static DWORD start = 0;
	static DWORD last = 0;
	const bool elim = g_menuPage == kMenuPageElimHud;
	const bool clock = g_menuPage == kMenuPageWorldClock;
	const bool chatPosition = g_menuPage == kMenuPageChatUiPosition;
	const bool speed = g_menuPage == kMenuPageSpeed;
	const bool timer = g_menuPage == kMenuPageRoundTimer;
	const bool team = g_menuPage == kMenuPageTeamHealth;
	const bool dirhud = g_menuPage == kMenuPageDirectorHud;
	const bool ammo = g_menuPage == kMenuPageExtraAmmoHud;
	const bool itemhud = g_menuPage == kMenuPageItemHud;
	const bool maphud = g_menuPage == kMenuPageMapProgressHud;
	const bool caphud = g_menuPage == kMenuPageControlHud;
	const bool revhud = g_menuPage == kMenuPageRescueProgressHud;
	const bool tanktargethud = g_menuPage == kMenuPageTankTargetHud;
	const bool damageSourceHud = g_menuPage == kMenuPageDamageSourceHud;
	const bool friendlyFireHud = g_menuPage == kMenuPageFriendlyFireHud;
	const bool siAggroHud = g_menuPage == kMenuPageSiAggroHud;
	const bool witchRageHud = g_menuPage == kMenuPageWitchRageHud;
	const bool bossDmgBoardHud = g_menuPage == kMenuPageBossDmgBoardHud;
	const bool igniteHud = g_menuPage == kMenuPageIgniteHud;
	const bool witchHpHud = g_menuPage == kMenuPageWitchHpHud;
	const bool interacthud = g_menuPage == kMenuPageInteractHud;
	const bool ammoseg = g_menuPage == kMenuPageAmmoGfxHud && g_ammoGfxStyle == 1;
	const bool adrenhud = g_menuPage == kMenuPageAdrenalineHud;
	const bool shovehud = g_menuPage == kMenuPageShoveHud;
	const bool firegate = g_menuPage == kMenuPageFireGateHud;
	const bool hazhud = g_menuPage == kMenuPageHazardHud;
	const bool finale = g_menuPage == kMenuPageFinaleHud;
	const bool lastnotice = g_menuPage == kMenuPageLastMusic && LastMusicMenuOptions().adjustSelection==2;
	const bool tanknotice = g_menuPage == kMenuPageTankSpawnNotice;
	const bool dirphase = g_menuPage == kMenuPageDirectorPhaseHud;
	const bool routeprogress = g_menuPage == kMenuPageRouteProgressHud;
	const bool killstreak = g_menuPage == kMenuPageKillStreakHud;
	const bool netgraphhud = g_menuPage == kMenuPageNetGraphHud;
	const bool memoryhud = g_menuPage == kMenuPageMemoryHud;
	const bool cachehud = g_optCacheOffload && g_menuPage == kMenuPageCacheOffload;
	const bool sipresencehud = g_menuPage == kMenuPageSiPresenceHud;
	const bool throwhud = g_menuPage == kMenuPageThrowNoticeHud;
	const bool voicehud = g_menuPage == kMenuPageVoiceHud;
	const bool upgradeammohud = g_menuPage == kMenuPageUpgradeAmmoHud;
	const bool bwselfhud = g_menuPage == kMenuPageBwSelfHud;
	const bool killfeed = g_menuPage == kMenuPageKillFeed;
	const bool matealert = g_menuPage == kMenuPageMateLast || g_menuPage == kMenuPageMateLow || g_menuPage == kMenuPageMateSave;
	const bool witchstartle = g_menuPage == kMenuPageWitchStartleHud;
	const bool laserround = g_menuPage == kMenuPageLaserRoundNotice;
	const bool supplyhud = g_menuPage == kMenuPageSupplyScanHud;
	const bool localdirector = g_menuPage == kMenuPageLocalDirector;
	const bool tankrock = g_menuPage == kMenuPageTankRockNotice;
	const bool siwarn = g_menuPage == kMenuPageSiWarningHud;
	const bool tonguecut = g_menuPage == kMenuPageTongueCutHud;
	const bool scorehud = g_menuPage == kMenuPageChapStatsScoreHud;
	const auto* overlayhud = OverlayHudRootMenuItemForPage(g_menuPage);
	if (!g_menuVisible || g_menuParked || (!elim && !clock && !chatPosition && !speed && !timer && !team && !dirhud && !ammo && !itemhud && !maphud && !caphud && !revhud && !tanktargethud && !damageSourceHud && !friendlyFireHud && !siAggroHud && !witchRageHud && !bossDmgBoardHud && !igniteHud && !witchHpHud && !adrenhud && !shovehud && !firegate && !hazhud && !finale && !tanknotice && !lastnotice && !dirphase && !routeprogress && !killstreak && !netgraphhud && !memoryhud && !cachehud && !sipresencehud && !throwhud && !voicehud && !upgradeammohud && !bwselfhud && !killfeed && !matealert && !witchstartle && !laserround && !supplyhud && !tankrock && !siwarn && !tonguecut && !interacthud && !ammoseg && !scorehud && !overlayhud && !localdirector)) {
		start = 0;
		return;
	}
	int dx = 0, dy = 0;
	if (GetAsyncKeyState(VK_UP) & 0x8000) dy -= 1;
	if (GetAsyncKeyState(VK_DOWN) & 0x8000) dy += 1;
	if (GetAsyncKeyState(VK_LEFT) & 0x8000) dx -= 1;
	if (GetAsyncKeyState(VK_RIGHT) & 0x8000) dx += 1;
	if (!dx && !dy) {
		start = 0;
		return;
	}
	const int step = (GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 32 : 8;
	const DWORD now = GetTickCount();
	auto apply = [&]() {
		if (chatPosition) NativeUiMenuNudge(dx,dy,step==32);
		else if (clock) ClockNudgeScreen(dx * step, dy * step);
		else if (speed) SpeedNudgeScreen(dx * step, dy * step);
		else if (timer) TimerNudgeScreen(dx * step, dy * step);
		else if (team) TeamHudNudgeScreen(dx * step, dy * step);
		else if (dirhud) DirHudNudgeScreen(dx * step, dy * step);
		else if (ammo) AmmoHudNudgeScreen(dx * step, dy * step);
		else if (itemhud) ItemHudNudgeScreen(dx * step, dy * step);
		else if (maphud) MapHudNudgeScreen(dx * step, dy * step);
		else if (caphud) CapHudNudgeScreen(dx * step, dy * step);
		else if (revhud) ReviveHudNudgeScreen(dx * step, dy * step);
		else if (tanktargethud) TankTargetHudNudgeScreen(dx * step, dy * step);
		else if (damageSourceHud) DamageSourceHudNudgeScreen(dx * step, dy * step);
		else if (friendlyFireHud) FriendlyFireHudNudgeScreen(dx * step, dy * step);
		else if (siAggroHud) SiAggroHudNudgeScreen(dx * step, dy * step);
		else if (witchRageHud) WitchRageHudNudgeScreen(dx * step, dy * step);
		else if (bossDmgBoardHud) BossDmgBoardNudgeScreen(dx * step, dy * step);
		else if (igniteHud) IgniteHudNudgeScreen(dx * step, dy * step);
		else if (witchHpHud) WitchHpHudNudgeScreen(dx * step, dy * step);
		else if (interacthud) InteractHudNudgeScreen(dx * step, dy * step);
		else if (ammoseg) { AmmoSegHudNudgeScreen(dx * step, dy * step); ClampAmmoSegHud(); SaveSettings(); }
		else if (overlayhud) {
			const auto& placement = overlayhud->placement;
			placement.offsetX = ClampAdd(placement.offsetX, dx * step, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
			placement.offsetY = ClampAdd(placement.offsetY, dy * step, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
			SaveSettings();
		}
		else if (adrenhud) AdrenHudNudgeScreen(dx * step, dy * step);
		else if (shovehud) ShoveHudNudgeScreen(dx * step, dy * step);
		else if (firegate) FireGateHudNudgeScreen(dx * step, dy * step);
		else if (hazhud) HazHudNudgeScreen(dx * step, dy * step);
		else if (finale) FinaleHudNudgeScreen(dx * step, dy * step);
		else if (tanknotice) TankNoticeHudNudgeScreen(dx * step, dy * step);
		else if (lastnotice) LastMusicNudgeNotice(dx * step, dy * step);
		else if (dirphase) DirectorPhaseHudNudgeScreen(dx * step, dy * step);
		else if (localdirector) LocalDirectorNudgeScreen(dx * step, dy * step);
		else if (routeprogress) HudNudgeAbs(&g_routeProgressAbs, &g_routeProgressX, &g_routeProgressY, 4, dx * step, dy * step);
		else if (killstreak) KillStreakHudNudgeScreen(dx * step, dy * step);
		else if (netgraphhud) NetGraphHudNudgeScreen(dx * step, dy * step);
		else if (memoryhud) MemoryHudNudgeScreen(dx * step, dy * step);
		else if (cachehud) HudNudgeAbs(&g_cacheHudAbs, &g_cacheHudOffX, &g_cacheHudOffY,
			g_cacheHudAlign, dx * step, dy * step);
		else if (sipresencehud) SiPresenceHudNudgeScreen(dx * step, dy * step);
		else if (throwhud) ThrowNoticeHudNudgeScreen(dx * step, dy * step);
		else if (voicehud) VoiceHudNudgeScreen(dx * step, dy * step);
		else if (upgradeammohud) UpgradeAmmoHudNudgeScreen(dx * step, dy * step);
		else if (bwselfhud) BwSelfHudNudgeScreen(dx * step, dy * step);
		else if (killfeed) KillFeedNudgeScreen(dx * step, dy * step);
		else if (matealert) {
			const int kind = g_menuPage == kMenuPageMateLast ? 0 : (g_menuPage == kMenuPageMateLow ? 1 : 2);
			MateAlertNudgeScreen(kind, dx * step, dy * step);
		}
		else if (witchstartle) WitchStartleHudNudgeScreen(dx * step, dy * step);
		else if (laserround) LaserRoundHudNudgeScreen(dx * step, dy * step);
		else if (supplyhud) SupplyScanHudNudgeScreen(dx * step, dy * step);
		else if (tankrock) TankRockNoticeHudNudgeScreen(dx * step, dy * step);
		else if (siwarn) { HudNudgeAbs(&g_siWarnAbs, &g_siWarnOffX, &g_siWarnOffY, g_siWarnAlign, dx * step, dy * step); ClampSiWarningHud(); SaveSettings(); }
		else if (tonguecut) { HudNudgeAbs(&g_tongueCutAbs, &g_tongueCutOffX, &g_tongueCutOffY, g_tongueCutAlign, dx * step, dy * step); ClampTongueCutHud(); SaveSettings(); }
		else if (scorehud) {
			if (ChapStatsScoreHudNudgeScreen(dx * step, dy * step)) {
				g_settingsDirty = true;
				g_settingsSaveAt = GetTickCount() + 400u;
			}
		}
		else ElimNudgeScreen(dx * step, dy * step);
	};
	if (!start) {
		start = now;
		last = now;
		apply();
		return;
	}
	if (now - start < 220) return;
	if (now - last < 40) return;
	last = now;
	apply();
}

static void MenuTick() {
	if (!g_run.load(std::memory_order_relaxed)) {
		MenuForceClose();
		return;
	}
	// Worker may park via Win32 focus only. When g_paintTid is set, never EngInGame().
	const bool ingame = g_paintTid
		? g_paintInGame.load(std::memory_order_relaxed)
		: (g_engine && EngInGame());
	if (!g_engine || (!ingame && !g_mainUiMenuContext.load(std::memory_order_acquire))) {
		MenuForceClose();
		return;
	}
	if (!SkeetoFeaturesOn()) {
		MenuForceClose();
		return;
	}
	if (!g_menuVisible)
		return;
	// While stock dialogs/console own the main menu, park our settings too.
	// Worker reads only Paint-published flags and cannot unpark over a dialog.
	if (!ingame && g_mainUiMenuContext.load(std::memory_order_acquire)
		&& !g_mainUiInputReady.load(std::memory_order_acquire) && !MenuDiscoveryOwnsFocus(GetForegroundWindow())) {
		g_menuParked = true; return;
	}

	if (!g_gameHwnd || !IsWindow(g_gameHwnd))
		g_gameHwnd = FindGameWindow();
	HWND fg = GetForegroundWindow();
	const bool otherApp = (!fg || !g_gameHwnd || fg != g_gameHwnd) && !MenuDiscoveryOwnsFocus(fg);
	if (otherApp) {
		if (!g_menuParked) {
			g_menuParked = true;
			Log("menu parked (other app focused)");
		}
	} else if (g_menuParked) {
		g_menuParked = false;
		Log("menu unparked");
	}
	if (g_menuVisible && !g_menuParked)
		MenuTickElimNudge();
	// Destroy any leftover 1.4.5 Win32 menu HWND (engine draw needs none).
	if (g_menuHwnd)
		MenuDestroyWindow();
}

// =============================================================================
// Xhair — layered Win32 overlay on its own UI thread. HUD bake is unused fallback.
// XhairTick is not a place to add Paint work. No SetForegroundWindow from workers.
// =============================================================================
static std::atomic_bool g_xhairWantShown{ false };
static std::atomic_bool g_xhairRedraw{ false };
static std::atomic_bool g_xhairBoundaryReset{ false };

static std::atomic_bool g_hudLayerWantShown{ false };
static DWORD g_hudLayerRetryAt = 0; // Paint thread only; failed thread start backoff

static void HudLayerTick();
static void HudLayerUiApply();

static void HudLayerTryStartUiThread(DWORD now) {
	if (g_hudLayerRetryAt && static_cast<LONG>(now - g_hudLayerRetryAt) < 0) return;
	g_hudLayerRetryAt = OverlayUiStart() ? 0 : now + 5000u;
}

bool HudOverlayGetAmmoArcConfig(int* offX, int* offY, int* scalePct, int* side, bool* preview) {
	const bool showPreview = HudMenuPage(kMenuPageOverlayAmmo);
	if (offX) *offX = ClampAdd(g_overlayHudSettings.ammo.offsetX, 0, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	if (offY) *offY = ClampAdd(g_overlayHudSettings.ammo.offsetY, 0, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	if (scalePct) *scalePct = ClampAdd(g_overlayHudSettings.ammo.scale, 0, kOverlayHudAmmoSize.minimum, kOverlayHudAmmoSize.maximum);
	if (side) *side = ClampAdd(g_overlayHudSettings.ammo.side, 0, 0, kOverlayHudSideCount - 1);
	if (preview) *preview = showPreview;
	return (g_overlayHudSettings.ammo.enabled || showPreview)
		&& g_hudLayerWantShown.load(std::memory_order_acquire)
		&& OverlayUiCanDraw();
}

bool HudOverlayGetReloadRingConfig(int* offX, int* offY, int* radius, bool* preview) {
	const bool showPreview = HudMenuPage(kMenuPageOverlayReload);
	if (offX) *offX = ClampAdd(g_overlayHudSettings.reload.offsetX, 0, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	if (offY) *offY = ClampAdd(g_overlayHudSettings.reload.offsetY, 0, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	if (radius) *radius = ClampAdd(g_overlayHudSettings.reload.size, 0, kOverlayHudRingSize.minimum, kOverlayHudRingSize.maximum);
	if (preview) *preview = showPreview;
	return (g_overlayHudSettings.reload.enabled || showPreview)
		&& g_hudLayerWantShown.load(std::memory_order_acquire)
		&& OverlayUiCanDraw();
}

static void ReloadOverlayRefreshXhairSuppress() {
    g_reloadOverlaySuppressXhair = false;
    if (!g_overlayHudSettings.reload.enabled || !g_overlayHudSettings.reload.hideCrosshair || HudCustomHidden() || !SkeetoFeaturesOn()
        || !g_run.load(std::memory_order_relaxed) || !g_paintInGame.load(std::memory_order_relaxed)
        || g_paintLoading.load(std::memory_order_relaxed) || g_paintGameUiVisible.load(std::memory_order_relaxed)
        || g_hudPostMissionQuiet || !OverlayUiCanDraw()
        || IdleSwapDeferEntityHud(false)) return;
    bool reloading = false; float frac = 0.f;
    ReloadProgressSample(&reloading, &frac, nullptr);
    g_reloadOverlaySuppressXhair = reloading;
}

static bool HudLayerCandidate() {
	const bool overlayPreview = g_menuVisible && !g_menuParked && OverlayHudEditPage(g_menuPage);
	return g_overlayHudSettings.AnyEnabled() || overlayPreview;
}

static bool HudOverlayFrameActive() {
	return HudLayerCandidate() || HudLayerUiActive(std::memory_order_relaxed);
}

static void HudOverlayFireGatePaint() {
    if (!g_overlayHudSettings.fire.HasChannels()) return;
    if (!HudLayerFireRouted() || !g_hudLayerWantShown.load(std::memory_order_acquire)
        || !OverlayUiCanDraw()) return;
    bool reloading = false;
    float frac = 0.f, remain = 0.f;
    const bool preview = HudMenuPage(kMenuPageOverlayFireGate);
    if (IdleSwapDeferEntityHud(preview)) return;
    bool show = ReloadProgressSample(&reloading, &frac, &remain);
    reloading=reloading && g_overlayHudSettings.fire.showReload;if(!g_overlayHudSettings.fire.showFire)remain=0.f;
    show=show && (reloading || remain>.04f);
    if (preview && !show) { show = true; reloading = g_overlayHudSettings.fire.showReload; frac = .62f; remain = g_overlayHudSettings.fire.showFire ? .35f : 0.f; }
    if (!show || (!preview && !reloading && remain <= .04f)) return;
    int sw = 0, sh = 0;
    if (!SurfGetScreenSize(&sw, &sh)) return;
    HudLayerSetFireGate(sw, sh, preview, reloading, frac, remain);
}

static void HudOverlayFrameCommit(bool allowVisible) {
	const auto sync = HudLayerPublishFrame(allowVisible, g_hudLayerWantShown);
	if (!sync) return;
	const DWORD now = sync->tick;
	if (sync->show && !OverlayUiHasThread())
		HudLayerTryStartUiThread(now);
	OverlayUiPostHudSync();
}

void SurfDrawHudXhair() {
	if (!g_xhairSettings.enabled) return;
	if (SkeetoXhairSuppressed()) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (g_xhairHideScene.load(std::memory_order_relaxed)) return;
	if (EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 80 || sh < 80) return;
	XhairSurfacePaint(sw, sh);
}

static void XhairSyncEngineHud(bool wantRing, bool wantCustom) {
	if (!g_run.load(std::memory_order_relaxed) || !g_engine)
		return;
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	CrashMark(kBcXhair);
	XhairEngineSync(g_engine, wantRing, wantCustom);
}

static bool XhairPushLayer(bool force) {
	if (!XhairWindowHandle() || !XhairGdiplusReady()) return false;
	g_gameHwnd = FindGameWindow();
	if (!g_gameHwnd) return false;
	RECT crc{};
	if (!GetClientRect(g_gameHwnd, &crc)) return false;
	const int cw = crc.right - crc.left;
	const int ch = crc.bottom - crc.top;
	if (cw < 80 || ch < 80) return false;

	const int win = XhairWantWin();
	int x = (cw - win) / 2;
	int y = (ch - win) / 2;
	POINT pt{ x, y };
	ClientToScreen(g_gameHwnd, &pt);
	return XhairWindowPresent(win, pt, XhairStyleSig(), force, XhairDrawAll);
}

static void HudLayerUiApply() {
	if (!OverlayUiRunning()) return;
	const HudLayerSnapshot frame = HudLayerReadFrame();
	if (!frame.HasRoutes()) {
		OverlayUiDestroyHud();
		return;
	}
	OverlayUiPresentHud(frame, g_gameHwnd, FindGameWindow, g_hudLayerWantShown);
}

static void XhairUiApplyCrosshair() {
	if (!g_xhairSettings.enabled) {
		XhairUiDestroyWindow("overlay off");
		return;
	}

	HWND fg = GetForegroundWindow();
	const HWND xhairWindow = XhairWindowHandle();
	if (xhairWindow && fg == xhairWindow) {
		static DWORD s_lastSteal = 0;
		const DWORD now = GetTickCount();
		if (now - s_lastSteal > 400) {
			s_lastSteal = now;
			Log("xhair stole focus hwnd=%p game=%p — hiding",
				(void*)xhairWindow, (void*)g_gameHwnd);
			XhairLogFocus("stole");
		}
		// NOACTIVATE normally makes this impossible.  If a driver/window-manager
		// edge still promotes us, drop the HWND instead of carrying a suspicious
		// topmost window into the next frame.
		XhairUiDestroyWindow("unexpected foreground");
		g_xhairRedraw.store(true, std::memory_order_release);
		return;
	}

	const bool want = g_xhairWantShown.load(std::memory_order_relaxed);
	if (!want) {
		XhairUiHide();
		return;
	}
	const bool force = g_xhairRedraw.exchange(false, std::memory_order_acq_rel);

	XhairEnsureWindow(XhairWantWin, FindGameWindow);
	if (!XhairPushLayer(force))
		return;
	XhairWindowShow();
}

void OverlayUiApplyHostState() {
	if (!g_run.load(std::memory_order_acquire) || !OverlayUiRunning()) return;
	if (g_xhairBoundaryReset.exchange(false, std::memory_order_acq_rel)) {
		XhairUiDestroyWindow("map boundary");
		OverlayUiDestroyHud();
		g_xhairRedraw.store(true, std::memory_order_release);
	}
	XhairUiApplyCrosshair();
	HudLayerUiApply();
}

static void XhairResetWindowOnBoundary() {
	// Boundary callbacks may run outside Paint and the overlay thread.  Publish
	// atomics and wake the owner thread; only that thread calls DestroyWindow.
	g_xhairWantShown.store(false, std::memory_order_release);
	g_hudLayerWantShown.store(false, std::memory_order_release);
	HudLayerClearPublishedFrame();
	g_xhairBoundaryReset.store(true, std::memory_order_release);
	g_xhairRedraw.store(true, std::memory_order_release);
	// Paint can stop during a map transition. Do not leave the old topmost HWND
	// alive until the next Paint; XhairTick remains the fallback if posting fails.
	OverlayUiPostSync();
}

void XhairNotifyChanged() {
	XhairSurfaceInvalidate();
	g_xhairRedraw.store(true, std::memory_order_relaxed);
	OverlayUiPostSync();
}

static void XhairHideNow() {
	g_xhairHideScene.store(true, std::memory_order_relaxed);
	XhairResetWindowOnBoundary();
	const DWORD until = GetTickCount() + 2800;
	if (until > g_xhairHideUntil)
		g_xhairHideUntil = until;
}

static void XhairKeepHiddenWhileLoading() {
	g_xhairHideScene.store(true, std::memory_order_relaxed);
	const DWORD until = GetTickCount() + 500;
	if (until > g_xhairHideUntil)
		g_xhairHideUntil = until;
}

static void HudLayerTick() {
	const bool candidate = HudLayerCandidate();
	const bool uiThreadWasRunning = OverlayUiHasThread();
	const bool previouslyRouted = HudLayerUiActive(std::memory_order_acquire);
	bool want = candidate && g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn()
		&& g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_paintGameUiVisible.load(std::memory_order_relaxed)
		&& !g_hudPostMissionQuiet && !HudCustomHidden();
	if (want) {
		if (!g_gameHwnd || !IsWindow(g_gameHwnd)) g_gameHwnd = FindGameWindow();
		want = g_gameHwnd && GetForegroundWindow() == g_gameHwnd;
	}
	const bool changed = g_hudLayerWantShown.exchange(want, std::memory_order_acq_rel) != want;
	static RECT s_lastWr{};
	static bool s_haveWr = false;
	bool moved = false;
	if (candidate && want && uiThreadWasRunning && OverlayUiHasThread()) {
		RECT wr{};
		if (GetWindowRect(g_gameHwnd, &wr)) {
			moved = !s_haveWr || wr.left != s_lastWr.left || wr.top != s_lastWr.top
				|| wr.right != s_lastWr.right || wr.bottom != s_lastWr.bottom;
			s_lastWr = wr;
			s_haveWr = true;
		}
	} else if (!want) s_haveWr = false;
	if (want && !OverlayUiHasThread())
		HudLayerTryStartUiThread(GetTickCount());
	// A newly enabled overlay publishes its first complete frame at the end of
	// this Paint. Do not wake the UI thread early with the previous empty frame.
	if (((changed && (!want || previouslyRouted)) || moved) && OverlayUiHasThread())
		OverlayUiPostHudSync();
}


// Reach / helping-hand viewmodel anim -> optional Skeeto crosshair suppress (name based).
// Evidence (skeeto.log 2026-09-25): VM m_nSequence only ever read 0/1/2 (= look_poses /
// idle_raw / idle); visible reach uses m_nLayerSequence / m_flLayerStartTime.
// Scope: engine auto reach only (ACT_VM_ITEMPICKUP_* / ACT_VM_HELPINGHAND_*).
// Necola/L4N active inspect abandoned — InspectInitiative plays via SendViewModelAnim /
// SendWeaponAnim(FIDGET/custom INSPECT) with no shared flag; studio act/label/ID often stay idle.
//   C_BaseAnimating::m_pStudioHdr offset = imm32 at GetSequenceActivity+0x18;
//   CStudioHdr {studiohdr_t* +0, virtualmodel_t* +4}; seqdesc stride 0xD4.
// Cached per (studiohdr, checksum, seq). Option OFF => no VM read. Paint thread only.
static bool g_reachResolveTried = false;
static int g_reachHdrOff = -1;
static const uint8_t* (__thiscall* g_reachSeqdescFn)(void*, int) = nullptr;
static int g_offVmLayerSeq = -1;
static int g_offVmLayerStart = -1;
static int g_reachLastMainSeq = -2;
static int g_reachLastLayerSeq = -2;
static int g_reachLastHit = -1;
static int g_reachLastLayerKey = 0;
static DWORD g_reachLayerChangeTick = 0;
static DWORD g_reachMainChangeTick = 0;

struct ReachSeqInfo {
	const void* studio;
	int checksum;
	int seq;
	int phase; // 0 none, 1 extend, 2 loop, 3 retract, 4 other reach
	float dur;
	char act[48];
	char label[48];
};
static constexpr int kReachCacheCap = 48;
static ReachSeqInfo g_reachCache[kReachCacheCap];
static int g_reachCacheN = 0;
static int g_reachCacheNext = 0;

static void ReachCopyName(char* dst, int cap, const char* src) {
	if (!dst || cap <= 0) return;
	dst[0] = 0;
	if (!src || !PtrCommitted(src)) return;
	__try {
		int i = 0;
		for (; i < cap - 1 && src[i]; ++i) {
			const char c = src[i];
			dst[i] = (c >= 32 && c < 127) ? c : '?';
		}
		dst[i] = 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		dst[0] = 0;
	}
}

static int ReachAnimPhaseFromAct(const char* act) {
	if (!act || !act[0]) return 0;
	if (_strnicmp(act, "ACT_VM_ITEMPICKUP", 17) != 0 && _strnicmp(act, "ACT_VM_HELPINGHAND", 18) != 0)
		return 0;
	char up[48];
	int i = 0;
	for (; i < 47 && act[i]; ++i) up[i] = (act[i] >= 'a' && act[i] <= 'z') ? (char)(act[i] - 32) : act[i];
	up[i] = 0;
	if (strstr(up, "_EXTEND")) return 1;
	if (strstr(up, "_LOOP")) return 2;
	if (strstr(up, "_RETRACT")) return 3;
	return 4;
}

// Label backup for retail/mod seqs that keep a useful name but odd act string.
static int ReachAnimPhaseFromLabel(const char* label) {
	if (!label || !label[0]) return 0;
	char up[48];
	int i = 0;
	for (; i < 47 && label[i]; ++i) up[i] = (label[i] >= 'a' && label[i] <= 'z') ? (char)(label[i] - 32) : label[i];
	up[i] = 0;
	if (strstr(up, "ITEMPICKUP") || strstr(up, "ITEM_PICKUP") || strstr(up, "ITEM PICKUP")) return 4;
	if (strstr(up, "HELPINGHAND") || strstr(up, "HELPING_HAND") || strstr(up, "HELPING HAND")) return 4;
	return 0;
}

// Engine auto-reach activity IDs (Necola const.h enum order, ACT_RESET=0).
static int ReachAnimPhaseFromActId(int act) {
	if (act >= 820 && act <= 939) {
		const int r = (act - 820) % 6;
		if (r <= 1) return 1;
		if (r <= 3) return 2;
		return 3;
	}
	if (act >= 1284 && act <= 1295) {
		const int r = (act - 1284) % 6;
		if (r <= 1) return 1;
		if (r <= 3) return 2;
		return 3;
	}
	return 0;
}

static int ReachAnimActivityOf(void* animating, int seq) {
	if (!g_staggerActivityFn || !animating || seq < 0 || seq > 4096) return 0;
	int activity = 0;
	__try {
		activity = g_staggerActivityFn(animating, seq);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_staggerActivityFn = nullptr;
		return 0;
	}
	return activity;
}

int SktAnimatingStudioHdrOff() {
	static int off = -2;
	if (off != -2) return off;
	off = -1;
	StaggerHudResolveActivityFn();
	const uint8_t* f = (const uint8_t*)g_staggerActivityFn;
	if (f && PtrCommitted(f) && PtrCommitted(f + 0x1E)) {
		// 83 BE imm32 00 : cmp dword ptr [esi+m_pStudioHdr], 0
		unsigned char op[7]{};
		if (skmem::Copy(op, f + 0x18, sizeof(op)) && op[0] == 0x83 && op[1] == 0xBE && op[6] == 0x00) {
			const int v = *(const int*)(op + 2);
			if (v >= 0x100 && v <= 0x3000) off = v;
		}
	}
	return off;
}

static void ReachAnimResolve() {
	if (g_reachResolveTried) return;
	g_reachResolveTried = true;
	g_reachHdrOff = SktAnimatingStudioHdrOff();
	const uint8_t* f = (const uint8_t*)g_staggerActivityFn;
	if (f && PtrCommitted(f) && PtrCommitted(f + 0x50)) {
		if (f[0x4A] == 0xE8) {
			const uint8_t* gsa = f + 0x4F + *(const int32_t*)(f + 0x4B);
			static const uint8_t kGsa[] = { 0x55, 0x8B, 0xEC, 0x57, 0x8B, 0x7D, 0x08, 0x85, 0xFF, 0x74 };
			if (IsExec((void*)gsa) && PtrCommitted(gsa + 0x32) && !memcmp(gsa, kGsa, sizeof(kGsa)) && gsa[0x2D] == 0xE8) {
				const uint8_t* sd = gsa + 0x32 + *(const int32_t*)(gsa + 0x2E);
				static const uint8_t kSd[] = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x56, 0x8B, 0xF1, 0x85, 0xC0, 0x78 };
				if (IsExec((void*)sd) && PtrCommitted(sd + 12) && !memcmp(sd, kSd, sizeof(kSd)))
					g_reachSeqdescFn = (const uint8_t* (__thiscall*)(void*, int))sd;
			}
		}
	}
	void* bc = GetIface("client.dll", "VClient016");
	if (bc) {
		using Fn = ClientClass*(__thiscall*)(void*);
		auto getCc = (Fn)VGet(bc, 7);
		if (getCc && IsExec((void*)getCc)) {
			for (ClientClass* cc = getCc(bc); cc; cc = cc->next) {
				if (!cc->name || !cc->table) continue;
				if (strcmp(cc->name, "CTerrorViewModel") != 0 && strcmp(cc->name, "CBaseViewModel") != 0) continue;
				const int ls = FindOffset(cc->table, "m_nLayerSequence");
				const int lt = FindOffset(cc->table, "m_flLayerStartTime");
				if (ls > 0 && ls <= 0x3FF0 && lt > 0 && lt <= 0x3FF0) {
					g_offVmLayerSeq = ls;
					g_offVmLayerStart = lt;
					break;
				}
			}
		}
	}
	if (DebugLogWanted())
		Log("[ReachAnim]: resolve hdrOff=0x%X seqdescFn=%p layerSeqOff=%d layerStartOff=%d",
			g_reachHdrOff, (void*)g_reachSeqdescFn, g_offVmLayerSeq, g_offVmLayerStart);
}

static bool ReachAnimFillSeqInfo(void* hdrObj, const uint8_t* studio, void* vmodel, int seq, ReachSeqInfo* info) {
	__try {
		const uint8_t* sd = nullptr;
		if (!vmodel) {
			const int n = *(const int*)(studio + 0xBC);
			if (n <= 0 || n > 4096 || seq >= n) return false;
			sd = studio + *(const int*)(studio + 0xC0) + seq * 0xD4;
		} else {
			if (!g_reachSeqdescFn || !PtrCommitted((const uint8_t*)vmodel + 0x18)) return false;
			const int n = *(const int*)((const uint8_t*)vmodel + 0x14);
			if (n <= 0 || n > 8192 || seq >= n) return false;
			sd = g_reachSeqdescFn(hdrObj, seq);
		}
		if (!sd || !PtrCommitted(sd) || !PtrCommitted(sd + 0xD4)) return false;
		const int basep = *(const int*)sd;
		const uint8_t* group = sd + basep;
		if (basep >= 0 || !PtrCommitted(group) || !PtrCommitted(group + 0xC4)
			|| *(const int*)group != 0x54534449) return false;
		ReachCopyName(info->label, (int)sizeof(info->label), (const char*)(sd + *(const int*)(sd + 4)));
		ReachCopyName(info->act, (int)sizeof(info->act), (const char*)(sd + *(const int*)(sd + 8)));
		const int nAnim = *(const int*)(group + 180);
		const int animIdx = *(const int*)(group + 184);
		const short* a0p = (const short*)(sd + *(const int*)(sd + 60));
		if (PtrCommitted(a0p)) {
			const int a0 = *a0p;
			if (a0 >= 0 && a0 < nAnim) {
				const uint8_t* ad = group + animIdx + a0 * 100;
				if (PtrCommitted(ad) && PtrCommitted(ad + 20)) {
					const float fps = *(const float*)(ad + 8);
					const int nf = *(const int*)(ad + 16);
					if (fps > 0.1f && fps < 1000.f && nf > 1 && nf < 10000)
						info->dur = (float)(nf - 1) / fps;
				}
			}
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	info->phase = ReachAnimPhaseFromAct(info->act);
	if (!info->phase)
		info->phase = ReachAnimPhaseFromLabel(info->label);
	return true;
}

// Copies the classification into *out (cache slots may be recycled by the next lookup).
static bool ReachAnimSeqInfo(void* vm, int seq, ReachSeqInfo* out) {
	if (!vm || !out || seq < 0 || seq > 4096 || g_reachHdrOff < 0) return false;
	void* const* hp = (void* const*)((const uint8_t*)vm + g_reachHdrOff);
	if (!PtrCommitted(hp)) return false;
	uint8_t* hdrObj = (uint8_t*)*hp;
	if (!hdrObj || !PtrCommitted(hdrObj) || !PtrCommitted(hdrObj + 8)) return false;
	const uint8_t* studio = *(const uint8_t* const*)hdrObj;
	void* vmodel = *(void* const*)(hdrObj + 4);
	if (!studio || !PtrCommitted(studio) || !PtrCommitted(studio + 0x158)) return false;
	if (*(const int*)studio != 0x54534449) return false; // "IDST"
	const int ver = *(const int*)(studio + 4);
	if (ver < 44 || ver > 49) return false;
	const int checksum = *(const int*)(studio + 8);
	for (int i = 0; i < g_reachCacheN; ++i) {
		const ReachSeqInfo& c = g_reachCache[i];
		if (c.studio == studio && c.checksum == checksum && c.seq == seq) {
			*out = c;
			return true;
		}
	}
	ReachSeqInfo info{};
	info.studio = studio;
	info.checksum = checksum;
	info.seq = seq;
	ReachAnimFillSeqInfo(hdrObj, studio, vmodel, seq, &info); // failures cache as phase 0
	// Auto-reach backup when seqdesc act string is empty/odd.
	if (!info.phase) {
		const int actId = ReachAnimActivityOf(vm, seq);
		info.phase = ReachAnimPhaseFromActId(actId);
		if (info.phase && !info.act[0] && actId > 0)
			snprintf(info.act, sizeof(info.act), "id:%d", actId);
	}
	const int slot = g_reachCacheN < kReachCacheCap ? g_reachCacheN++ : g_reachCacheNext;
	if (g_reachCacheN >= kReachCacheCap) g_reachCacheNext = (slot + 1) % kReachCacheCap;
	g_reachCache[slot] = info;
	*out = info;
	return true;
}

bool SkeetoXhairSuppressed() {
	return g_reachAnimSuppress || g_reloadOverlaySuppressXhair;
}

static void ReachAnimRefreshSuppress() {
	g_reachAnimSuppress = false;
	if (!g_xhairSettings.hideOnReach) {
		g_reachAnimHoldUntil = 0;
		g_reachLastMainSeq = -2;
		g_reachLastLayerSeq = -2;
		g_reachLastHit = -1;
		return;
	}
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn())
		return;
	if (!g_engine || !EngInGame())
		return;
	const DWORD now = GetTickCount();
	const bool holding = g_reachAnimHoldUntil != 0 && (LONG)(g_reachAnimHoldUntil - now) > 0;

	ReachAnimResolve();
	bool hit = false;
	ReachSeqInfo mi{}, li{};
	int mainSeq = -1, layerSeq = -1;
	float layerStart = 0.f, cur = 0.f, el = -1.f;
	do {
		if (g_reachHdrOff < 0) break;
		if (g_offViewModel < 0 || g_offViewModel > 0x4000) break;
		const int local = EngLocal();
		if (local <= 0 || local >= 64) break;
		void* me = EntGet(local);
		if (!me || !EntReadable(me)) break;
		if (g_offTeam >= 0 && g_offTeam <= 0x4000) {
			const int* team = (const int*)((const uint8_t*)me + g_offTeam);
			if (!PtrCommitted(team) || *team != 2) break;
		}
		if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
			const uint8_t* life = (const uint8_t*)me + g_offLifeState;
			if (!PtrCommitted(life) || *life != 0) break;
		}
		if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000) {
			const int* obs = (const int*)((const uint8_t*)me + g_offObserverMode);
			if (PtrCommitted(obs) && *obs != 0) break;
		}
		const int* ph = (const int*)((const uint8_t*)me + g_offViewModel);
		if (!PtrCommitted(ph)) break;
		const int vmIdx = EntIndexFromHandle(*ph);
		if (vmIdx <= 0 || vmIdx >= 2048) break;
		void* vm = EntGet(vmIdx);
		if (!vm || !EntReadable(vm)) break;

		if (g_offAnimSequence >= 0 && g_offAnimSequence <= 0x3FF0) {
			const int* p = (const int*)((const uint8_t*)vm + g_offAnimSequence);
			if (PtrCommitted(p)) mainSeq = *p;
		}
		if (g_offVmLayerSeq > 0 && g_offVmLayerStart > 0) {
			const int* ps = (const int*)((const uint8_t*)vm + g_offVmLayerSeq);
			const float* pt = (const float*)((const uint8_t*)vm + g_offVmLayerStart);
			if (PtrCommitted(ps) && PtrCommitted(pt)) {
				layerSeq = *ps;
				layerStart = *pt;
				if (!(layerStart == layerStart)) layerStart = 0.f;
			}
		}
		if (mainSeq >= 0 && ReachAnimSeqInfo(vm, mainSeq, &mi) && mi.phase) {
			float cycle = 0.f;
			if (g_offAnimCycle >= 0 && g_offAnimCycle <= 0x3FF0) {
				const float* pc = (const float*)((const uint8_t*)vm + g_offAnimCycle);
				if (PtrCommitted(pc)) cycle = *pc;
			}
			if (mainSeq != g_reachLastMainSeq) g_reachMainChangeTick = now;
			const bool loopFresh = (LONG)(now - g_reachMainChangeTick) < 30000; // same 30 s cap as the layer loop
			if ((mi.phase == 2 && loopFresh) || (cycle == cycle && cycle >= 0.f && cycle < 0.98f)) hit = true;
		}
		if (layerSeq >= 0 && ReachAnimSeqInfo(vm, layerSeq, &li) && li.phase) {
			const int key = layerSeq * 131071 + (int)(layerStart * 20.f);
			if (key != g_reachLastLayerKey) {
				g_reachLastLayerKey = key;
				g_reachLayerChangeTick = now;
			}
			cur = EngClientCurTime();
			if (cur > 0.f && layerStart > 0.f && cur - layerStart > -1.f && cur - layerStart < 120.f)
				el = cur - layerStart;
			else
				el = (float)(now - g_reachLayerChangeTick) / 1000.f;
			const float dur = li.dur > 0.05f ? li.dur : 1.0f;
			if (li.phase == 2) {
				if (el < 30.f) hit = true; // loop layer: held while it stays the layer; 30 s safety cap
			} else if (el < dur + 0.05f) {
				hit = true;
			}
		}
	} while (0);

	if (DebugLogWanted() && g_reachLogLeft > 0
		&& (mainSeq != g_reachLastMainSeq || layerSeq != g_reachLastLayerSeq || (int)hit != g_reachLastHit)) {
		--g_reachLogLeft;
		Log("[ReachAnim]: main seq=%d act=%s label=%s ph=%d | layer seq=%d act=%s label=%s ph=%d start=%.2f cur=%.2f el=%.2f dur=%.2f | hit=%d",
			mainSeq, mi.act[0] ? mi.act : "-", mi.label[0] ? mi.label : "-", mi.phase,
			layerSeq, li.act[0] ? li.act : "-", li.label[0] ? li.label : "-", li.phase,
			layerStart, cur, el, li.dur, hit ? 1 : 0);
	}
	g_reachLastMainSeq = mainSeq;
	g_reachLastLayerSeq = layerSeq;
	g_reachLastHit = hit ? 1 : 0;

	if (hit) {
		g_reachAnimSuppress = true;
		g_reachAnimHoldUntil = now + 100;
	} else if (holding) {
		g_reachAnimSuppress = true;
	} else {
		g_reachAnimHoldUntil = 0;
	}
}

void XhairTick() {
	if (!g_run.load(std::memory_order_relaxed)) return;
	// fable5/1.4.6: XhairTick may ClientCmd/cvar — Paint thread only after hook is up.
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	if (g_xhairBoundaryReset.load(std::memory_order_acquire))
		OverlayUiPostSync();
	ReachAnimRefreshSuppress();
	const bool reachHidesXhair = SkeetoXhairSuppressed();
	static bool s_allOffPosted = false;
	if (g_xhairSettings.hideAll || (!g_xhairSettings.enabled && !g_xhairSettings.ringEnabled && !g_xhairSettings.textureEnabled && !g_xhairSettings.thirdPersonEnabled && !g_optClientTpsAim)) {
		g_xhairWantShown.store(false, std::memory_order_relaxed);
		if (OverlayUiHasThread() && !s_allOffPosted) {
			s_allOffPosted = true;
			OverlayUiPostSync();
		}
		// Restore once if any Skeeto crosshair previously owned engine Cvars. A
		// never-enabled, fully disabled crosshair does not touch Cvars here.
		if (XhairEngineHasOverride())
			XhairSyncEngineHud(false, false);
		else
			XhairEngineNoteDisabled();
		return;
	}
	s_allOffPosted = false;
	if (!g_gameHwnd || !IsWindow(g_gameHwnd))
		g_gameHwnd = FindGameWindow();
	static bool s_noWndPosted = false;
	if (!g_gameHwnd) {
		g_xhairWantShown.store(false, std::memory_order_relaxed);
		if (OverlayUiHasThread() && !s_noWndPosted) {
			s_noWndPosted = true;
			OverlayUiPostSync();
		}
		return;
	}
	s_noWndPosted = false;
	const bool paintOwns = g_paintTid && GetCurrentThreadId() == g_paintTid;
	const bool loading = paintOwns
		? g_paintLoading.load(std::memory_order_relaxed)
		: (g_engine && EngDrawingLoading());
	const DWORD now = GetTickCount();
	if (loading) {
		XhairKeepHiddenWhileLoading();
	} else if (g_xhairHideUntil && now < g_xhairHideUntil) {
		g_xhairHideScene.store(true, std::memory_order_relaxed);
	} else {
		g_xhairHideUntil = 0;
		g_xhairHideScene.store(false, std::memory_order_relaxed);
	}
	const bool ingame = paintOwns
		? g_paintInGame.load(std::memory_order_relaxed)
		: (g_engine && EngInGame());
	const bool feat = SkeetoFeaturesOn();
	const bool hideScene = g_xhairHideScene.load(std::memory_order_relaxed);
	const bool transitionQuiet = g_hudTransitionQuiet.load(std::memory_order_relaxed);
	const bool gameUiVisible = g_paintGameUiVisible.load(std::memory_order_relaxed);
	const bool localAlive = g_dbgLifeState.load(std::memory_order_relaxed) == 0
		&& g_dbgLocalTeam.load(std::memory_order_relaxed) == 2
		&& g_dbgObsMode.load(std::memory_order_relaxed) == 0;
	const bool thirdFix = g_xhairSettings.thirdPersonEnabled && XhairThirdPersonActive();
	const bool tpsCenter=TpsAimCenterOverlayActive();
	const bool wantOverlay = feat && g_xhairSettings.enabled && ingame && !hideScene && !loading
		&& !transitionQuiet && !gameUiVisible && localAlive && !thirdFix
		&& !reachHidesXhair && !tpsCenter; // TPS uses the same static style on the game Surface.
	const bool wantRing = feat && g_xhairSettings.ringEnabled && ingame && !hideScene && !loading
		&& !transitionQuiet && !gameUiVisible && !thirdFix
		&& !reachHidesXhair;
	// The dynamic ring owns the stock crosshair continuously. The third-person marker owns it only
	// while third person is active; first person restores the user's normal crosshair state.
	const bool wantCustom = feat && ingame && !hideScene && !loading
		&& !transitionQuiet && !gameUiVisible && (g_xhairSettings.ringEnabled || thirdFix || tpsCenter)
		&& !reachHidesXhair;

	HWND fg = GetForegroundWindow();
	const HWND xhairWindow = XhairWindowHandle();
	// Do not SetForegroundWindow(Valve001) from a worker.
	if (xhairWindow && fg == xhairWindow)
		g_xhairWantShown.store(false, std::memory_order_relaxed);
	const bool gameFg = (fg && fg == g_gameHwnd);
	static DWORD s_otherSince = 0;
	if (!gameFg && fg != xhairWindow) {
		if (!s_otherSince) s_otherSince = now;
	} else {
		s_otherSince = 0;
	}
	const bool lingerOther = s_otherSince && (now - s_otherSince >= 500);
	const bool wantShown = wantOverlay && !lingerOther && !(xhairWindow && fg == xhairWindow);
	if (!wantOverlay) {
		g_xhairWantShown.store(false, std::memory_order_relaxed);
		XhairWindowSetParked(false);
	} else if (lingerOther) {
		g_xhairWantShown.store(false, std::memory_order_relaxed);
		if (!XhairWindowParked()) {
			XhairWindowSetParked(true);
			Log("xhair parked (other app focused)");
			XhairLogFocus("park");
		}
	} else {
		if (XhairWindowParked()) {
			XhairWindowSetParked(false);
			Log("xhair unparked");
			XhairLogFocus("unpark");
		}
		g_xhairWantShown.store(true, std::memory_order_relaxed);
	}

	if (g_xhairSettings.enabled || OverlayUiHasThread()) {
		static bool s_postedWant = false;
		static bool s_postedPark = false;
		static bool s_postedOpt = false;
		static RECT s_postedWr{};
		static bool s_postedWrOk = false;
		RECT wr{};
		const bool wrOk = GetWindowRect(g_gameHwnd, &wr) != 0;
		const bool moved = wrOk && (!s_postedWrOk
			|| wr.left != s_postedWr.left || wr.top != s_postedWr.top
			|| wr.right != s_postedWr.right || wr.bottom != s_postedWr.bottom);
		const bool force = g_xhairRedraw.load(std::memory_order_relaxed);
		const bool need = force
			|| wantShown != s_postedWant
			|| XhairWindowParked() != s_postedPark
			|| g_xhairSettings.enabled != s_postedOpt
			|| moved
			|| (g_xhairSettings.enabled && !OverlayUiHasThread());
		if (need) {
			s_postedWant = wantShown;
			s_postedPark = XhairWindowParked();
			s_postedOpt = g_xhairSettings.enabled;
			s_postedWr = wr;
			s_postedWrOk = wrOk;
			if (g_xhairSettings.enabled)
				OverlayUiStartAndWait();
			OverlayUiPostSync();
		}
	}
	XhairSyncEngineHud(wantRing, wantCustom);
}

static void XhairShutdown() {
	XhairEngineInvalidate();
	g_xhairWantShown.store(false, std::memory_order_relaxed);
	g_hudLayerWantShown.store(false, std::memory_order_release);
	OverlayUiShutdown();
}
static bool EngEmitLocalSfx(const char* sample, float vol) {
	return EngEmitLocalSfxBus(sample, vol, SfxEmitBus::KillFeedback);
}

void PlayHitSound(const char* relativePath) {
	if (!SkeetoFeaturesOn()) return;
	if (!g_optSound) return;
	if (g_optSfxVol <= 0) return;
	if (!relativePath || !relativePath[0]) return;

	const char* sample = NormSoundSample(relativePath);
	if (!sample[0]) return;

	const float vol = (float)g_optSfxVol / 100.f;

	// EmitSound (SFX bus, ATTN_NONE) ≈ old console "play" loudness + volume knob.
	// (EmitAmbientSound was ducked/quiet in L4D2 combat.)
	if (EngEmitLocalSfx(sample, vol))
		return;

	UnlockOverlayCommand();
	char cmd[176]{};
	snprintf(cmd, sizeof(cmd), "playvol %s %.2f", sample, vol);
	EngClientCmd(cmd);
}




// Forward decls — defined later
// moved F2: uintptr_t FindPat(const char* module, const char* pattern);
static void FeedbackAdvanceStreak(const char* channel, int* streak, DWORD* lastKillAt);
static void FeedbackCi(const char* kind, bool throttle, bool meleeKill, bool ignoreHitModeGate = false,
	float wx = 0.f, float wy = 0.f, float wz = 0.f);
static void FeedbackSiHit(float wx = 0.f, float wy = 0.f, float wz = 0.f);
static void FeedbackFf(int dmg, float wx = 0.f, float wy = 0.f, float wz = 0.f);
static void ClearHitOverlay();
static bool CiChannelOn();
bool EntReadable(void* e);
const char* EntNetClassName(int i);
bool IsCommonInfectedClass(const char* name);
bool LocalEyePos(float* outEye);
void AngleVectors(float pitch, float yaw, float* forward);


uintptr_t FindPat(const char* module, const char* pattern) {
	HMODULE h = GetModuleHandleA(module);
	if (!h) return 0;
	auto dos = (PIMAGE_DOS_HEADER)h;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	auto base = (uintptr_t)h + nt->OptionalHeader.BaseOfCode;
	auto size = nt->OptionalHeader.SizeOfCode;

	uint8_t bytes[128]; bool wild[128]; int n = 0;
	for (const char* p = pattern; *p && n < 128; ) {
		while (*p == ' ') ++p;
		if (!*p) break;
		if (*p == '?') { bytes[n] = 0; wild[n] = true; p += (p[1] == '?' ? 2 : 1); }
		else { unsigned v = 0; sscanf(p, "%02x", &v); bytes[n] = (uint8_t)v; wild[n] = false; p += 2; }
		++n;
	}
	for (size_t i = 0; i + (size_t)n <= size; ++i) {
		bool ok = true;
		for (int j = 0; j < n; ++j)
			if (!wild[j] && *(uint8_t*)(base + i + j) != bytes[j]) { ok = false; break; }
		if (ok) return base + i;
	}
	return 0;
}

// Same client director object + tempo field that CHudIntensityGraph uses for
// BUILD_UP / SUSTAIN_PEAK / PEAK_FADE / RELAX. Pattern-scan once; never guess from intensity.
// g_dirTempoSlot → skeeto_director_phase_hud.cpp
// DirectorTempoRead → skeeto_director_phase_hud.cpp

int CountPat(const char* module, const char* pattern, uintptr_t* out, int maxOut) {
	HMODULE h = GetModuleHandleA(module);
	if (!h) return 0;
	auto dos = (PIMAGE_DOS_HEADER)h;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	auto base = (uintptr_t)h + nt->OptionalHeader.BaseOfCode;
	auto size = nt->OptionalHeader.SizeOfCode;
	uint8_t bytes[128]; bool wild[128]; int n = 0;
	for (const char* p = pattern; *p && n < 128; ) {
		while (*p == ' ') ++p;
		if (!*p) break;
		if (*p == '?') { bytes[n] = 0; wild[n] = true; p += (p[1] == '?' ? 2 : 1); }
		else { unsigned v = 0; sscanf(p, "%02x", &v); bytes[n] = (uint8_t)v; wild[n] = false; p += 2; }
		++n;
	}
	int hits = 0;
	for (size_t i = 0; i + (size_t)n <= size; ++i) {
		bool ok = true;
		for (int j = 0; j < n; ++j)
			if (!wild[j] && *(uint8_t*)(base + i + j) != bytes[j]) { ok = false; break; }
		if (!ok) continue;
		if (hits < maxOut) out[hits] = base + i;
		++hits;
	}
	return hits;
}

// Retail x86 client.dll C0A8E1E8...EEB4AF1F:
// UpdateAddonModels RVA 0x2266D0 (__thiscall, no stack arguments), called from
// ClientThink and teardown; CreateAddonModel RVA 0x226300 handles eight slots.
// Weapon ID/name table RVA 0x6E3968 confirms the consumable IDs below. Slots
// 5/6/7 are tongue / defib without paddles / carried dieselcan respectively.
static int ClientUxBackItemCategory(int weaponId) {
	using Category = ClientBackItemCategory;
	switch (weaponId) {
	case 15: case 23: return (int)Category::Medicine;
	case 12: case 24: return (int)Category::Medical;
	case 13: case 14: case 25: return (int)Category::Throwables;
	default: return -1; // Unknown items keep the original display.
	}
}

static unsigned ClientUxFilterAddonBits(unsigned bits, const int* weaponIds) {
	if (g_optClientBackItemHidden[(int)ClientBackItemCategory::Tongue]) bits &= ~(1u << 5);
	if (g_optClientBackItemHidden[(int)ClientBackItemCategory::Medical]) bits &= ~(1u << 6);
	for (int slot = 0; slot < 5; ++slot) {
		if (!(bits & (1u << slot))) continue;
		const int category = ClientUxBackItemCategory(weaponIds[slot]);
		if (category >= 0 && g_optClientBackItemHidden[category]) bits &= ~(1u << slot);
	}
	return bits;
}

static void __fastcall Hooked_ClientUxUpdateAddons(void* self, void*) {
	// The engine owns self for this call. Never retain it across frames/maps.
	// Other threads bypass before reading game-thread-owned options or counters.
	if (GetCurrentThreadId() != g_paintTid) {
		g_clientAddonWrongThread.fetch_add(1, std::memory_order_relaxed);
		g_origClientAddonUpdate(self);
		return;
	}
	++g_clientAddonCalls;
	if (!g_run.load(std::memory_order_relaxed) || !g_optClientHideBackItems
		|| g_clientAddonFailed || !SkeetoFeaturesOn()) {
		g_origClientAddonUpdate(self);
		return;
	}
	int team;
	struct AddonInput { unsigned bits; int weapons[5]; } input;
	// One team read and one 24-byte input read; guarded faults go to memprobe.
	if (!EntRead(self, g_offTeam, &team) || (team != 2 && team != 3)
		|| !EntReadBlock(self, kClientAddonBitsOffset, &input, sizeof(input))) {
		g_origClientAddonUpdate(self);
		return;
	}
	const unsigned filtered = team == 2 ? ClientUxFilterAddonBits(input.bits, input.weapons)
		: (g_optClientBackItemHidden[(int)ClientBackItemCategory::Tongue] ? input.bits & ~(1u << 5) : input.bits);
	if (filtered == input.bits || !EntWrite(self, kClientAddonBitsOffset, filtered)) {
		g_origClientAddonUpdate(self);
		return;
	}
	++g_clientAddonFiltered;
	// Native update deletes unwanted addons and creates only wanted ones. Restore
	// the received mask even if upstream raises; do not swallow its exception.
	__try {
		g_origClientAddonUpdate(self);
	} __finally {
		if (!EntWrite(self, kClientAddonBitsOffset, input.bits)) g_clientAddonFailed = true;
	}
}

static void ClientUxBackItemsPump() {
	// Paint/game thread only. One scan on first enable; never scan entities.
	// One reusable 16-byte trampoline lives until process exit (DLL pinned).
	if (g_clientAddonFailed) return;
	const bool wanted = g_optClientHideBackItems && g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn();
	if (wanted == g_clientAddonHooked) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	if (g_offTeam < 0 || g_offClientAddonBits < 0 || g_offClientAddonWeapons < 0) return;
	if (!g_clientAddonTarget) {
		uintptr_t hits[2]{};
		const int count = CountPat("client.dll", "55 8B EC 83 EC 10 53 56 57 8B F9 8B 0D ? ? ? ? 8B 01 8B 50 68", hits, 2);
		uint8_t code[0x187]{};
		static const uint8_t maskRead[] = {0x8B, 0x97, 0x80, 0x18, 0, 0};
		static const uint8_t idsRead[] = {0x8B, 0x94, 0x8F, 0x84, 0x18, 0, 0};
		if (count != 1 || g_offClientAddonBits != kClientAddonBitsOffset
			|| g_offClientAddonWeapons != kClientAddonWeaponsOffset
			|| !skmem::Copy(code, (void*)hits[0], sizeof(code))
			|| memcmp(code + 0xFB, maskRead, sizeof(maskRead))
			|| memcmp(code + 0x180, idsRead, sizeof(idsRead))) {
			g_clientAddonFailed = true;
			Log("back items: incompatible addon update interface (signature matches=%d)", count);
			return;
		}
		auto* target = (uint8_t*)hits[0];
		auto* tramp = (uint8_t*)VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
		if (!tramp) {
			g_clientAddonFailed = true;
			Log("back items: trampoline allocation failed");
			return;
		}
		// Six complete instructions bytes: push ebp; mov ebp,esp; sub esp,0x10.
		memcpy(tramp, code, 6);
		tramp[6] = 0xE9;
		const uint32_t back = (uint32_t)((uintptr_t)(target + 6) - (uintptr_t)(tramp + 11));
		memcpy(tramp + 7, &back, sizeof(back));
		FlushInstructionCache(GetCurrentProcess(), tramp, 11);
		HMODULE pinned = nullptr;
		if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
			(LPCSTR)&Hooked_ClientUxUpdateAddons, &pinned)) {
			VirtualFree(tramp, 0, MEM_RELEASE);
			g_clientAddonFailed = true;
			Log("back items: unable to keep detour code resident");
			return;
		}
		g_origClientAddonUpdate = (ClientAddonUpdateFn)tramp;
		g_clientAddonTarget = target;
		g_clientAddonPatch[0] = 0xE9;
		const uint32_t jump = (uint32_t)((uintptr_t)&Hooked_ClientUxUpdateAddons - (uintptr_t)(target + 5));
		memcpy(g_clientAddonPatch + 1, &jump, sizeof(jump));
		g_clientAddonPatch[5] = 0x90;
	}
	const auto* orig = (const uint8_t*)g_origClientAddonUpdate;
	// Preserve any later third-party detour; never overwrite an unknown entry.
	if (memcmp(g_clientAddonTarget, g_clientAddonHooked ? g_clientAddonPatch : orig, 6)) {
		g_clientAddonFailed = true;
		Log("back items: addon update entry changed by another hook");
		return;
	}
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(g_clientAddonTarget, 6, PAGE_EXECUTE_READWRITE, &old)) {
		g_clientAddonFailed = true;
		Log("back items: addon update entry protection failed");
		return;
	}
	memcpy(g_clientAddonTarget, wanted ? g_clientAddonPatch : orig, 6);
	FlushInstructionCache(GetCurrentProcess(), g_clientAddonTarget, 6);
	VirtualProtect(g_clientAddonTarget, 6, old, &tmp);
	g_clientAddonHooked = wanted;
}

static void UninstallSoundVolumeInternalHook() {
	if (!g_engineSoundInternalHooked.load(std::memory_order_acquire)) return;
	if (SoundVolumesWanted() || g_optClientIdleFlashlight) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	if (g_soundVolumeInternalRetryAt && (LONG)(GetTickCount() - g_soundVolumeInternalRetryAt) < 0) return;
	auto* target = g_soundVolumeInternalTarget;
	auto* tramp = (uint8_t*)g_origEngineSoundEmitInternal;
	uint8_t patch[9]{0xE9};
	const int32_t rel = (int32_t)((intptr_t)&Hooked_EngineSoundEmitInternal - (intptr_t)(target + 5));
	memcpy(patch + 1, &rel, sizeof(rel)); memset(patch + 5, 0x90, 4);
	if (memcmp(target, patch, sizeof(patch))) {
		g_soundVolumeInternalFailed = true;
		Log("sound volume internal hook lost entry ownership; foreign patch preserved");
		return;
	}
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(target, 9, PAGE_EXECUTE_READWRITE, &old)) {
		if (!g_soundVolumeInternalRetryAt) Log("sound volume internal hook restore deferred: target protection failed");
		g_soundVolumeInternalRetryAt = GetTickCount() + 1000u;
		return;
	}
	memcpy(target, tramp, 9);
	FlushInstructionCache(GetCurrentProcess(), target, 9);
	VirtualProtect(target, 9, old, &tmp);
	// Keep this single process-lifetime trampoline for in-flight calls and re-enable.
	g_engineSoundInternalHooked.store(false, std::memory_order_release);
	g_soundVolumeInternalRetryAt = 0;
}

static void InstallSoundVolumeInternalHook() {
	// Paint owns install/restore. Resolve once; retain one trampoline per target.
	// Successful toggles do not scan or allocate. Transient failures retry at 1 Hz.
	if (g_soundVolumeInternalFailed) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	if (g_engineSoundInternalHooked.load(std::memory_order_acquire)) {
		UninstallSoundVolumeInternalHook();
		return;
	}
	if (!(SoundVolumesWanted() || g_optClientIdleFlashlight)) return;
	if (g_soundVolumeInternalRetryAt && (LONG)(GetTickCount() - g_soundVolumeInternalRetryAt) < 0) return;
	auto* target = g_soundVolumeInternalTarget;
	if (!target) {
		uintptr_t hits[2]{};
		const int count = CountPat("engine.dll", "55 8B EC 81 EC ? ? ? ? 6A 00", hits, 2);
		if (count != 1 || !hits[0]) {
			g_soundVolumeInternalFailed = true;
			Log("sound volume internal hook unavailable: signature matches=%d", count);
			return;
		}
		target = g_soundVolumeInternalTarget = (uint8_t*)hits[0];
	}
	static constexpr int kPatchBytes = 9;
	auto* tramp = (uint8_t*)g_origEngineSoundEmitInternal;
	if (!PtrCommitted(target) || target[0] != 0x55 || target[1] != 0x8B
		|| target[2] != 0xEC || target[3] != 0x81 || target[4] != 0xEC
		|| target[9] != 0x6A || target[10] != 0x00
		|| (tramp && memcmp(target, tramp, kPatchBytes))) {
		g_soundVolumeInternalFailed = true;
		Log("sound volume internal hook unavailable: original entry changed at %p", target);
		return;
	}
	const intptr_t hookRel = (intptr_t)&Hooked_EngineSoundEmitInternal - (intptr_t)(target + 5);
	const int32_t hookRel32 = (int32_t)hookRel;
	if (!tramp) {
		tramp = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
		if (!tramp) {
			if (!g_soundVolumeInternalRetryAt) Log("sound volume internal hook deferred: trampoline allocation failed");
			g_soundVolumeInternalRetryAt = GetTickCount() + 1000u;
			return;
		}
		memcpy(tramp, target, kPatchBytes);
		tramp[kPatchBytes] = 0xE9;
		const intptr_t backRel = (intptr_t)(target + kPatchBytes) - (intptr_t)(tramp + kPatchBytes + 5);
		const int32_t backRel32 = (int32_t)backRel;
		if ((intptr_t)backRel32 != backRel || (intptr_t)hookRel32 != hookRel) {
			VirtualFree(tramp, 0, MEM_RELEASE);
			g_soundVolumeInternalFailed = true;
			Log("sound volume internal hook unavailable: detour out of range");
			return;
		}
		memcpy(tramp + kPatchBytes + 1, &backRel32, sizeof(backRel32));
		FlushInstructionCache(GetCurrentProcess(), tramp, kPatchBytes + 5);
		g_origEngineSoundEmitInternal = (EngineSoundEmitFn)tramp;
	}
	uint8_t patch[kPatchBytes]{0xE9};
	memcpy(patch + 1, &hookRel32, sizeof(hookRel32));
	memset(patch + 5, 0x90, kPatchBytes - 5);
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(target, kPatchBytes, PAGE_EXECUTE_READWRITE, &old)) {
		if (!g_soundVolumeInternalRetryAt) Log("sound volume internal hook deferred: target protection failed");
		g_soundVolumeInternalRetryAt = GetTickCount() + 1000u;
		return;
	}
	// Publish before the jump; the VMT fallback must not scale the same call twice.
	g_engineSoundInternalHooked.store(true, std::memory_order_release);
	memcpy(target, patch, sizeof(patch));
	FlushInstructionCache(GetCurrentProcess(), target, sizeof(patch));
	VirtualProtect(target, kPatchBytes, old, &tmp);
	g_soundVolumeInternalRetryAt = 0;
	Log("sound volume internal hook installed: engine=%p trampoline=%p", target, tramp);
}

// Server voices, infected, witch, tank and chainsaw loops never enter EmitSound.
// They do enter this function, which already has the sample name's CSfxTable in edi.
// Client EmitSound also arrives here, so that hook must not scale again.
extern "C" void __declspec(naked) SkeetoHookedSoundStart() {
	__asm {
		pushad
		push edi
		call SkeetoScaleSoundStartVolume
		add esp, 4
		popad
		mov eax, dword ptr [g_soundStartTrampoline]
		jmp eax
	}
}

static void UninstallSoundStartVolumeHook() {
	if (!g_soundStartHooked.load(std::memory_order_acquire)) return;
	if (SoundVolumesWanted() || g_optGunFeel || SafeMusicHookWanted()) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	if (g_soundStartRetryAt && (LONG)(GetTickCount() - g_soundStartRetryAt) < 0) return;
	auto* target = g_soundStartTarget;
	auto* tramp = (uint8_t*)g_soundStartTrampoline;
	uint8_t patch[9]{0xE9};
	const int32_t rel = (int32_t)((intptr_t)&SkeetoHookedSoundStart - (intptr_t)(target + 5));
	memcpy(patch + 1, &rel, sizeof(rel)); memset(patch + 5, 0x90, 4);
	if (memcmp(target, patch, sizeof(patch))) {
		g_soundStartFailed = true;
		Log("sound start volume hook lost entry ownership; foreign patch preserved");
		return;
	}
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(target, 9, PAGE_EXECUTE_READWRITE, &old)) {
		if (!g_soundStartRetryAt) Log("sound start volume hook restore deferred: target protection failed");
		g_soundStartRetryAt = GetTickCount() + 1000u;
		return;
	}
	memcpy(target, tramp, 9);
	FlushInstructionCache(GetCurrentProcess(), target, 9);
	VirtualProtect(target, 9, old, &tmp);
	// Keep this single process-lifetime trampoline for in-flight calls and re-enable.
	g_soundStartHooked.store(false, std::memory_order_release);
	g_soundStartRetryAt = 0;
}

static void InstallSoundStartVolumeHook() {
	// Paint owns install/restore. Resolve once; retain one trampoline per target.
	// Successful toggles do not scan or allocate. Transient failures retry at 1 Hz.
	if (g_soundStartFailed) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	if (g_soundStartHooked.load(std::memory_order_acquire)) {
		UninstallSoundStartVolumeHook();
		return;
	}
	if (!(SoundVolumesWanted() || g_optGunFeel || SafeMusicHookWanted())) return;
	if (g_soundStartRetryAt && (LONG)(GetTickCount() - g_soundStartRetryAt) < 0) return;
	auto* target = g_soundStartTarget;
	if (!target) {
		uintptr_t hits[2]{};
		const int count = CountPat("engine.dll", "55 8B EC 81 EC 10 03 00 00 A1 ? ? ? ? 33 C5 89 45 FC 8B 0D ? ? ? ? 85 C9 0F 84 ? ? ? ? 8B 01 8B 50 04 FF D2 84 C0 0F 84 ? ? ? ? 8B 4F 44", hits, 2);
		if (count != 1 || !hits[0]) {
			g_soundStartFailed = true;
			Log("sound start volume hook unavailable: signature matches=%d", count);
			return;
		}
		target = g_soundStartTarget = (uint8_t*)hits[0];
	}
	static constexpr int kPatchBytes = 9;
	auto* tramp = (uint8_t*)g_soundStartTrampoline;
	if (!PtrCommitted(target) || target[0] != 0x55 || target[1] != 0x8B
		|| target[2] != 0xEC || target[3] != 0x81 || target[4] != 0xEC
		|| target[5] != 0x10 || target[6] != 0x03 || target[7] != 0x00 || target[8] != 0x00
		|| target[0x30] != 0x8B || target[0x31] != 0x4F || target[0x32] != 0x44
		|| (tramp && memcmp(target, tramp, kPatchBytes))) {
		g_soundStartFailed = true;
		Log("sound start volume hook unavailable: original entry changed at %p", target);
		return;
	}
	const intptr_t hookRel = (intptr_t)&SkeetoHookedSoundStart - (intptr_t)(target + 5);
	const int32_t hookRel32 = (int32_t)hookRel;
	if (!tramp) {
		tramp = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
		if (!tramp) {
			if (!g_soundStartRetryAt) Log("sound start volume hook deferred: trampoline allocation failed");
			g_soundStartRetryAt = GetTickCount() + 1000u;
			return;
		}
		memcpy(tramp, target, kPatchBytes);
		tramp[kPatchBytes] = 0xE9;
		const intptr_t backRel = (intptr_t)(target + kPatchBytes) - (intptr_t)(tramp + kPatchBytes + 5);
		const int32_t backRel32 = (int32_t)backRel;
		if ((intptr_t)backRel32 != backRel || (intptr_t)hookRel32 != hookRel) {
			VirtualFree(tramp, 0, MEM_RELEASE);
			g_soundStartFailed = true;
			Log("sound start volume hook unavailable: detour out of range");
			return;
		}
		memcpy(tramp + kPatchBytes + 1, &backRel32, sizeof(backRel32));
		FlushInstructionCache(GetCurrentProcess(), tramp, kPatchBytes + 5);
		g_soundStartTrampoline = tramp;
	}
	uint8_t patch[kPatchBytes]{0xE9};
	memcpy(patch + 1, &hookRel32, sizeof(hookRel32));
	memset(patch + 5, 0x90, kPatchBytes - 5);
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(target, kPatchBytes, PAGE_EXECUTE_READWRITE, &old)) {
		if (!g_soundStartRetryAt) Log("sound start volume hook deferred: target protection failed");
		g_soundStartRetryAt = GetTickCount() + 1000u;
		return;
	}
	// Publish before the jump; the VMT fallback must not scale the same call twice.
	g_soundStartHooked.store(true, std::memory_order_release);
	memcpy(target, patch, sizeof(patch));
	FlushInstructionCache(GetCurrentProcess(), target, sizeof(patch));
	VirtualProtect(target, kPatchBytes, old, &tmp);
	g_soundStartRetryAt = 0;
	Log("sound start volume hook installed: engine=%p trampoline=%p", target, tramp);
}

// Skeeto particle manifest extension. Let the engine build its normal manifest
// first, then ask its own internal parser to append one Skeeto-owned manifest to
// that same list. It never replaces particles/particles_manifest.txt and never
// enumerates arbitrary PCFs. On the Necola track we chain its already-installed
// detour, so both platforms load the same Skeeto manifest without two hooks
// competing for the original client function.
static constexpr int kSkeetoParticleManifestPatchBytes = 6; // whole x86 instructions
static constexpr const char* kSkeetoParticleManifestGlob = "particles/skeeto_*.txt";

static bool SkeetoParticleManifestWrite(uint8_t* dst, const uint8_t* src, int n) {
	if (!dst || !src || n <= 0 || n > kSkeetoParticleManifestPatchBytes || !PtrCommitted(dst))
		return false;
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(dst, (SIZE_T)n, PAGE_EXECUTE_READWRITE, &old)) return false;
	memcpy(dst, src, (size_t)n);
	FlushInstructionCache(GetCurrentProcess(), dst, (SIZE_T)n);
	VirtualProtect(dst, (SIZE_T)n, old, &tmp);
	return true;
}

static bool SkeetoParticleManifestBuildTrampoline() {
	if (g_skeetoParticleManifestTrampoline) return true;
	if (!g_skeetoParticleManifestTarget) return false;
	uint8_t* tramp = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE,
		PAGE_EXECUTE_READWRITE);
	if (!tramp) return false;
	if (g_skeetoParticleManifestChainTarget) {
		// Necola's original entry has already become "jmp NecolaDetour". Rebuild
		// that one jump for the trampoline. Calling this trampoline therefore
		// executes Necola in full and returns to our detour, without decoding or
		// patching any instruction in Necola itself.
		const intptr_t chainRel = (intptr_t)g_skeetoParticleManifestChainTarget
			- (intptr_t)(tramp + 5);
		const int32_t chainRel32 = (int32_t)chainRel;
		if ((intptr_t)chainRel32 != chainRel) {
			VirtualFree(tramp, 0, MEM_RELEASE);
			return false;
		}
		tramp[0] = 0xE9;
		memcpy(tramp + 1, &chainRel32, sizeof(chainRel32));
		FlushInstructionCache(GetCurrentProcess(), tramp, 5);
		g_skeetoParticleManifestTrampoline = tramp;
		g_origSkeetoParticleManifest = (ParticleManifestFn)tramp;
		return true;
	}
	memcpy(tramp, g_skeetoParticleManifestOriginal, kSkeetoParticleManifestPatchBytes);
	tramp[kSkeetoParticleManifestPatchBytes] = 0xE9;
	// Resume after the six complete instructions bytes copied above. Jumping to
	// the patched entry would re-enter our detour and recurse until stack overflow.
	const intptr_t rel = (intptr_t)(g_skeetoParticleManifestTarget
		+ kSkeetoParticleManifestPatchBytes)
		- (intptr_t)(tramp + kSkeetoParticleManifestPatchBytes + 5);
	const int32_t rel32 = (int32_t)rel;
	if ((intptr_t)rel32 != rel) {
		VirtualFree(tramp, 0, MEM_RELEASE);
		return false;
	}
	memcpy(tramp + kSkeetoParticleManifestPatchBytes + 1, &rel32, sizeof(rel32));
	FlushInstructionCache(GetCurrentProcess(), tramp, kSkeetoParticleManifestPatchBytes + 5);
	g_skeetoParticleManifestTrampoline = tramp;
	g_origSkeetoParticleManifest = (ParticleManifestFn)tramp;
	return true;
}

static void __cdecl Hooked_SkeetoParticleManifest(void* list) {
	ParticleManifestFn original = g_origSkeetoParticleManifest;
	if (original) original(list);

	// This flag is latched only while the process boots. Toggling the menu later
	// changes the next launch, because Source has no safe unregister operation
	// for already parsed PCF libraries.
	if (!g_skeetoParticleManifestBootEnabled || !list || !g_loadSkeetoParticleManifestFile)
		return;
	// This is the exact client-side parser call Necola uses after GetParticleManifest.
	// It executes on the engine's manifest-building thread, not on Paint/worker.
	struct AppendCtx {
		void* list;
		ParticleManifestFileFn parser;
		int appended;
	};
	AppendCtx ctx{ list, g_loadSkeetoParticleManifestFile, 0 };
	auto appendOne = [](const char* filename, void* opaque) {
		auto* c = (AppendCtx*)opaque;
		if (!c || !c->list || !c->parser || !filename || !filename[0]) return;
		char path[260]{};
		snprintf(path, sizeof(path), "particles/%s", filename);
		c->parser(c->list, path);
		++c->appended;
	};
	const int found = DlcForEachGameGlobLimited(kSkeetoParticleManifestGlob,
		g_skeetoParticleManifestLimit, appendOne, &ctx);
	if (found <= 0) {
		if (!g_skeetoParticleManifestInjected)
			Log("particle platform: no manifest matching %s", kSkeetoParticleManifestGlob);
		g_skeetoParticleManifestInjected = true;
		return;
	}
	Log("particle platform: appended %d manifest(s) matching %s", ctx.appended,
		kSkeetoParticleManifestGlob);
	g_skeetoParticleManifestInjected = true;
}

static bool SkeetoParticleManifestPointerInModule(const void* p, HMODULE module) {
	if (!p || !module) return false;
	auto* dos = (const IMAGE_DOS_HEADER*)module;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto* nt = (const IMAGE_NT_HEADERS*)((const uint8_t*)module + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.SizeOfImage == 0) return false;
	const uintptr_t base = (uintptr_t)module;
	const uintptr_t addr = (uintptr_t)p;
	return addr >= base && addr < base + (uintptr_t)nt->OptionalHeader.SizeOfImage;
}

static void InstallSkeetoParticleManifestHook() {
	if (!SkeetoParticlePlatformEffectiveEnabled() || g_skeetoParticleManifestHookInstalled
		|| g_skeetoParticleManifestInstallRefused) return;
	if (!GetModuleHandleA("client.dll")) return;

	static const char* kManifestPat =
		"55 8B EC 8B 45 08 68 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 83 C4 08 5D C3";
	// The first five bytes are replaced by Necola's E9 detour. The rest remains
	// original, so this is still a unique, version-specific way to recover the
	// exact client entry without scanning Necola code.
	static const char* kManifestTailPat =
		"?? ?? ?? ?? ?? 08 68 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 83 C4 08 5D C3";
	static const char* kManifestFilePat =
		"55 8B EC 83 EC 14 6A 2C E8 ?? ?? ?? ?? 83 C4 04 85 C0 74 14 8B 4D 0C 6A";
	uintptr_t manifestHits[2]{};
	uintptr_t fileHits[2]{};
	const int manifestCount = CountPat("client.dll",
		g_dbgNecolaOrig ? kManifestTailPat : kManifestPat, manifestHits, 2);
	const int fileCount = CountPat("client.dll", kManifestFilePat, fileHits, 2);
	if (manifestCount != 1 || fileCount != 1) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: signature refused manifest=%d parser=%d", manifestCount, fileCount);
		return;
	}
	uint8_t* target = (uint8_t*)manifestHits[0];
	if (!IsExec((void*)fileHits[0])) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: manifest parser is not executable; skip hook");
		return;
	}
	if (!target || !IsExec(target)) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: manifest entry is not executable; skip hook");
		return;
	}

	g_skeetoParticleManifestChainTarget = nullptr;
	if (g_dbgNecolaOrig) {
		// Wait for Necola's own startup worker to finish its supported hook. It is
		// intentionally not patched until that E9 exists.
		if (target[0] != 0xE9) return;
		int32_t existingRel = 0;
		memcpy(&existingRel, target + 1, sizeof(existingRel));
		uint8_t* necolaDetour = target + 5 + existingRel;
		HMODULE necola = g_necolaRuntime;
		if (!IsExec(necolaDetour) || !SkeetoParticleManifestPointerInModule(necolaDetour, necola)) {
			g_skeetoParticleManifestInstallRefused = true;
			Log("particle platform: existing manifest detour is not Necola; skip chain");
			return;
		}
		g_skeetoParticleManifestChainTarget = necolaDetour;
	} else if (target[0] != 0x55 || target[1] != 0x8B || target[2] != 0xEC
		|| target[3] != 0x8B || target[4] != 0x45 || target[5] != 0x08) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: manifest prologue changed; skip hook");
		return;
	}

	g_skeetoParticleManifestTarget = target;
	memcpy(g_skeetoParticleManifestOriginal, target, kSkeetoParticleManifestPatchBytes);
	if (!SkeetoParticleManifestBuildTrampoline()) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: trampoline allocation/range failed");
		return;
	}
	const intptr_t rel = (intptr_t)&Hooked_SkeetoParticleManifest - (intptr_t)(target + 5);
	const int32_t rel32 = (int32_t)rel;
	if ((intptr_t)rel32 != rel) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: detour target out of range");
		return;
	}
	uint8_t patch[kSkeetoParticleManifestPatchBytes] = { 0xE9, 0, 0, 0, 0, 0x90 };
	memcpy(patch + 1, &rel32, sizeof(rel32));
	// The target may run as soon as the jump becomes visible.  Publish all state
	// it needs first, so that first invocation cannot fall through without
	// appending the Skeeto manifest.
	g_loadSkeetoParticleManifestFile = (ParticleManifestFileFn)fileHits[0];
	g_skeetoParticleManifestBootEnabled = true;
	if (!SkeetoParticleManifestWrite(target, patch, kSkeetoParticleManifestPatchBytes)) {
		g_skeetoParticleManifestBootEnabled = false;
		g_loadSkeetoParticleManifestFile = nullptr;
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: failed to write manifest detour");
		return;
	}
	g_skeetoParticleManifestHookInstalled = true;
	Log("particle platform: %s hook installed manifest=%p parser=%p",
		g_skeetoParticleManifestChainTarget ? "Necola chain" : "standalone",
		(void*)target, (void*)fileHits[0]);
}

int FindOffset(RecvTable* table, const char* propName) {
	if (!table || !table->props) return -1;
	auto* props = (uint8_t*)table->props;
	for (int i = 0; i < table->nProps; ++i) {
		uint8_t* prop = props + i * 0x3C;
		const char* vn = *(const char**)prop;
		RecvTable* child = *(RecvTable**)(prop + 0x28);
		int off = *(int*)(prop + 0x2C);
		if (vn && !strcmp(vn, propName)) return off;
		if (child) {
			int c = FindOffset(child, propName);
			if (c >= 0) return off + c;
		}
	}
	return -1;
}

// RecvProp layout (MSVC, size 0x3C): m_pVarName@0, m_pDataTable@0x28, m_Offset@0x2C, m_ProxyFn@0x20
uint8_t* FindRecvProp(RecvTable* table, const char* propName) {
	if (!table || !table->props) return nullptr;
	auto* props = (uint8_t*)table->props;
	for (int i = 0; i < table->nProps; ++i) {
		uint8_t* prop = props + i * 0x3C;
		const char* vn = *(const char**)prop;
		RecvTable* child = *(RecvTable**)(prop + 0x28);
		if (vn && !strcmp(vn, propName)) return prop;
		if (child) {
			uint8_t* c = FindRecvProp(child, propName);
			if (c) return c;
		}
	}
	return nullptr;
}

// Paint-local view snapshot, lazily sampled once for a detached HP batch.
struct HpAimCache {
	bool attempted = false;
	bool valid = false;
	float eye[3]{};
	float forward[3]{};
};
static void OnSiHealthDecreased(void* ent, int objectId, int oldHp, int newHp, bool gun, HpAimCache& aim);

enum { kHpDropMax = 32 };
struct HpDropJob {
	int objectId;
	void* entity;
	int localEnt;
	unsigned epoch;
	unsigned generation;
	unsigned hpSpawn;
	DWORD sampledAt;
	int oldHp;
	int newHp;
	int team;
	uint8_t gun;
};
static HpDropJob g_hpDrops[kHpDropMax];
static int g_hpDropN = 0;
static std::atomic_bool g_hpDropsPending{false};
static std::atomic<unsigned> g_feedbackQueueEpoch{0};
// A health reset/heal invalidates older drop work, including common same-address
// respawns. This is an observed HP generation, not an engine handle serial.
static std::atomic<unsigned> g_hpEntityGeneration[65]{};
unsigned SiDamageGeneration(int ent) { return g_hpEntityGeneration[ent].load(std::memory_order_relaxed); }
unsigned SiDamageEpoch() { return g_feedbackQueueEpoch.load(std::memory_order_relaxed); }
// Recv only reads the Paint snapshot; no engine calls on the producer path.
static bool FeedbackLocalSurvivorActive() {
	return g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& g_dbgLocalEnt.load(std::memory_order_relaxed) > 0
		&& g_dbgLifeState.load(std::memory_order_relaxed) == 0
		&& g_dbgLocalTeam.load(std::memory_order_relaxed) == 2
		&& g_dbgObsMode.load(std::memory_order_relaxed) == 0;
}
// Recv proxy / game events may enqueue; Paint drains. Keep enqueue/drain atomic.
static CRITICAL_SECTION g_fxHpCs;
static bool g_fxHpCsInit = false;
static void FxHpCsEnsure() {
	if (g_fxHpCsInit) return;
	InitializeCriticalSection(&g_fxHpCs);
	g_fxHpCsInit = true;
}

enum { kDamageEventQueueMax = 64 };
struct DamageEventRecord { DWORD sampledAt; unsigned epoch; int victimUserId; int attackerEntId; int damage; bool siDeath = false; };
static DamageEventRecord g_damageEvents[kDamageEventQueueMax]{};
static int g_damageEventCount=0;
static std::atomic_bool g_damageEventsPending{false};
static bool FeedbackFriendlyDamageEventAllowed(int localEnt,int localTeam,int victimEnt,int victimTeam,int attackerEnt,int damage){
 return localTeam==2&&attackerEnt==localEnt&&skeeto_damage::IsFriendlyFireDamage(victimEnt,victimTeam,attackerEnt,localTeam,damage);
}
static bool DamageEventQueueWanted(){return g_optFf||g_optWorldFriendlyFire||g_optWorldFriendlyFireDmgNum||g_optDamageSourceHud||g_optFriendlyFireHud||g_chapStatsSettings.enabled;}
static bool DamageEventQueuePending(){return g_damageEventsPending.load(std::memory_order_acquire);}
static void EnqueueDamageEvent(void* ev, bool siDeath = false){
 if(g_optPauseSampling||(siDeath ? !g_optClientDmgNum : !DamageEventQueueWanted())||!ev)return;DamageEventRecord r{};r.sampledAt=GetTickCount();
 r.victimUserId=EvInt(ev,"userid",0);r.attackerEntId=EvInt(ev,"attackerentid",0);r.damage=EvInt(ev,"dmg_health",0);
 r.siDeath=siDeath;
 if(r.victimUserId<=0||(!siDeath&&(r.attackerEntId<0||r.attackerEntId>=2048||r.damage<=0)))return;
 FxHpCsEnsure();EnterCriticalSection(&g_fxHpCs);
 if(g_damageEventCount<kDamageEventQueueMax){r.epoch=g_feedbackQueueEpoch.load(std::memory_order_relaxed);g_damageEvents[g_damageEventCount++]=r;g_damageEventsPending.store(true,std::memory_order_release);}
 LeaveCriticalSection(&g_fxHpCs);
}

static void EnqueueHpDrop(const HpDropJob& job) {
	if (g_optPauseSampling) return;
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	if (job.epoch == g_feedbackQueueEpoch.load(std::memory_order_relaxed) && g_hpDropN < kHpDropMax) {
		g_hpDrops[g_hpDropN++] = job;
		g_hpDropsPending.store(true, std::memory_order_release);
	}
	LeaveCriticalSection(&g_fxHpCs);
}

static void HookedHealthProxy(const void* pData, void* pStruct, void* pOut) {
	const unsigned epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	// Read old HP without VirtualQuery — this runs on every networked HP update.
	int oldHp = 0;
	if (pStruct && g_offHealth >= 0 && g_offHealth <= 0x4000)
		oldHp = *(int*)((uint8_t*)pStruct + g_offHealth);

	if (g_origHealthProxy)
		g_origHealthProxy(pData, pStruct, pOut);
	else if (pOut && pData)
		*(int*)pOut = ((const RecvProxyDataPod*)pData)->valueInt;

	if (!SkeetoFeaturesOn()) return;

	if (!pData || !pStruct) return;
	if (!g_ready.load()) return;
	if (!NeedHealthProxyWork() && !g_optClientInfectedHp && !g_optClientDmgNum) return;
	const int newHp = ((const RecvProxyDataPod*)pData)->valueInt;
	const int objectId = ((const RecvProxyDataPod*)pData)->objectId;
	if (objectId <= 0 || objectId > 64 || newHp > kSiHpLimit || oldHp > kSiHpLimit) return;
	// Publish even between Paints and without a local shot: zero HP must survive
	// a later corpse HP reset. No engine calls or HUD mutation in recv.
	if (g_optClientInfectedHp && newHp <= 0
		&& g_hpLifeUid[objectId].load(std::memory_order_relaxed) > 0
		&& g_offTeam >= 0 && g_offTeam <= 0x4000
		&& *(int*)((uint8_t*)pStruct + g_offTeam) == 3)
		g_hpLifeDead[objectId].store(true, std::memory_order_release);
	if (newHp < 0) return;
	if (newHp >= oldHp || oldHp <= 0) {
		if (newHp > oldHp)
			g_hpEntityGeneration[objectId].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (!FeedbackLocalSurvivorActive()) return;
	if (!g_hitDetectArmed.load() && !g_optClientInfectedHp && !g_optClientDmgNum) return;

	DWORD now = GetTickCount();
	const DWORD gunAt = g_lastLocalGunImpactAt.load(std::memory_order_relaxed);
	const bool recentGun = gunAt && (now - gunAt < 180);
	const DWORD meleeUntil = g_meleeAttackUntil.load(std::memory_order_relaxed);
	const bool recentMelee = meleeUntil && (LONG)(meleeUntil - now) >= 0;
	if (!recentGun && !recentMelee) return;

	const int team = (g_offTeam >= 0 && g_offTeam <= 0x4000)
		? *(int*)((uint8_t*)pStruct + g_offTeam) : -1;


	HpDropJob job{};
	job.objectId = objectId;
	job.entity = pStruct;
	job.localEnt = g_dbgLocalEnt.load(std::memory_order_relaxed);
	job.epoch = epoch;
	job.generation = g_hpEntityGeneration[objectId].load(std::memory_order_relaxed);
	job.hpSpawn = g_hpLifeSpawn[objectId].load(std::memory_order_acquire);
	job.sampledAt = now;
	job.oldHp = oldHp;
	job.newHp = newHp;
	job.team = team;
	job.gun = recentGun ? 1 : 0;
	if (team == 3 && (HitModeSiAllowed() || g_optClientInfectedHp || g_optClientDmgNum || WorldNoticeAirborneTrackingWanted())) {
		EnqueueHpDrop(job);
	}
}

static bool HookHealthProp(RecvTable* table, const char* className) {
	uint8_t* prop = FindRecvProp(table, "m_iHealth");
	if (!prop) return false;
	auto* pProxy = (RecvVarProxyFn*)(prop + 0x20);
	if (!IsExec((void*)*pProxy)) return false;
	if (*pProxy == &HookedHealthProxy) return true;
	if (!g_origHealthProxy)
		g_origHealthProxy = *pProxy;
	*pProxy = &HookedHealthProxy;
	++g_healthProxyHooks;
	Log("hooked m_iHealth proxy on %s", className ? className : "?");
	return true;
}

static void ResolveNetvars() {
	void* bc = GetIface("client.dll", "VClient016");
	if (!bc) return;
	using Fn = ClientClass*(__thiscall*)(void*);
	g_healthProxyHooks = 0;
	g_origHealthProxy = nullptr;
	for (auto* cc = ((Fn)VGet(bc, 7))(bc); cc; cc = cc->next) {
		if (!cc->name || !cc->table) continue;
		if (!strcmp(cc->name, "CBaseUpgradeItem")) LaserRoundSetUpgradeClass(cc);
		if (!strcmp(cc->name, "CBaseEntity")) {
			g_offThrowCollisionGroup = FindOffset(cc->table, "m_CollisionGroup");
			LaserRoundResolveModelProxy(cc->table);
		}
		ThrowNoticeOnClientClass(cc);
		if (g_offThrowTime < 0 && (!strcmp(cc->name, "CMolotov")
			|| !strcmp(cc->name, "CPipeBomb") || !strcmp(cc->name, "CVomitJar"))) {
			const int offset = FindOffset(cc->table, "m_fThrowTime");
			if (offset >= 0 && offset <= 0x4000) g_offThrowTime = offset;
		}
		if (g_offClip1 < 0) {
			int c = FindOffset(cc->table, "m_iClip1");
			if (c >= 0 && c <= 0x1000) g_offClip1 = c;
		}
		if (g_offUpgradeBitVec < 0) {
			int o = FindOffset(cc->table, "m_upgradeBitVec");
			if (o >= 0 && o <= 0x4000) g_offUpgradeBitVec = o;
		}
		if (g_offUpgradedAmmo < 0) {
			int o = FindOffset(cc->table, "m_nUpgradedPrimaryAmmoLoaded");
			if (o >= 0 && o <= 0x4000) g_offUpgradedAmmo = o;
		}
		if (g_offHasDualWeapons < 0) {
			int o = FindOffset(cc->table, "m_hasDualWeapons");
			if (o >= 0 && o <= 0x4000) g_offHasDualWeapons = o;
		}
		if (g_offAmmoType < 0) {
			int c = FindOffset(cc->table, "m_iPrimaryAmmoType");
			if (c >= 0 && c <= 0x1000) g_offAmmoType = c;
		}
		if (!strcmp(cc->name, "CBasePlayer") || !strcmp(cc->name, "CTerrorPlayer")) {
			if (g_offFlags < 0) g_offFlags = FindOffset(cc->table, "m_fFlags");
			if (g_offOrigin < 0) g_offOrigin = FindOffset(cc->table, "m_vecOrigin");
			if (g_offViewOffset < 0) g_offViewOffset = FindOffset(cc->table, "m_vecViewOffset[0]");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offZombieClass < 0)
				g_offZombieClass = FindOffset(cc->table, "m_zombieClass");
			if (!strcmp(cc->name, "CTerrorPlayer")) {
				if (g_offTankLookAtPlayer < 0)
					g_offTankLookAtPlayer = FindOffset(cc->table, "m_lookatPlayer");
				if (g_offTankEyeAngles < 0) {
					g_offTankEyeAngles = FindOffset(cc->table, "m_angEyeAngles[0]");
					if (g_offTankEyeAngles < 0)
						g_offTankEyeAngles = FindOffset(cc->table, "m_angEyeAngles");
				}
				if (g_offTankAngRotation < 0)
					g_offTankAngRotation = FindOffset(cc->table, "m_angRotation");
				if (g_offCheckpointDamageToTank < 0)
					g_offCheckpointDamageToTank = FindOffset(cc->table, "m_checkpointDamageToTank");
				if (g_offCheckpointDamageToWitch < 0)
					g_offCheckpointDamageToWitch = FindOffset(cc->table, "m_checkpointDamageToWitch");
				if (g_offCkptZombieKills < 0) {
					g_offCkptZombieKills = FindOffset(cc->table, "m_checkpointZombieKills[0]");
					if (g_offCkptZombieKills < 0)
						g_offCkptZombieKills = FindOffset(cc->table, "m_checkpointZombieKills");
				}
				if (g_offCkptHeadshots < 0)
					g_offCkptHeadshots = FindOffset(cc->table, "m_checkpointHeadshots");
				if (g_offCkptIncaps < 0)
					g_offCkptIncaps = FindOffset(cc->table, "m_checkpointIncaps");
				if (g_offCkptDeaths < 0)
					g_offCkptDeaths = FindOffset(cc->table, "m_checkpointDeaths");
				if (g_offCkptReviveOther < 0)
					g_offCkptReviveOther = FindOffset(cc->table, "m_checkpointReviveOtherCount");
				if (g_offCkptSurvivorDamage < 0)
					g_offCkptSurvivorDamage = FindOffset(cc->table, "m_checkpointSurvivorDamage");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offIsGhost < 0)
				g_offIsGhost = FindOffset(cc->table, "m_isGhost");
			if (!strcmp(cc->name, "CTerrorPlayer")) {
				g_offClientAddonBits = FindOffset(cc->table, "m_iAddonBits");
				g_offClientAddonWeapons = FindOffset(cc->table, "m_AddonModelWeaponIDs");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offIsAttemptingToPounce < 0)
				g_offIsAttemptingToPounce = FindOffset(cc->table, "m_isAttemptingToPounce");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offCustomAbility < 0)
				g_offCustomAbility = FindOffset(cc->table, "m_customAbility");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNetGestureActivity < 0) {
				g_offNetGestureActivity = FindOffset(cc->table, "m_NetGestureActivity");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNetGestureStartTime < 0) {
				g_offNetGestureStartTime = FindOffset(cc->table, "m_NetGestureStartTime");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNetGestureSequence < 0) {
				g_offNetGestureSequence = FindOffset(cc->table, "m_NetGestureSequence");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offIsIncapacitated < 0)
				g_offIsIncapacitated = FindOffset(cc->table, "m_isIncapacitated");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offActiveWeapon < 0)
				g_offActiveWeapon = FindOffset(cc->table, "m_hActiveWeapon");
			if (!strcmp(cc->name,"CTerrorPlayer")) {
				if (g_offTpsMountedGun<0) g_offTpsMountedGun=FindOffset(cc->table,"m_usingMountedGun");
				if (g_offTpsMountedWeapon<0) g_offTpsMountedWeapon=FindOffset(cc->table,"m_usingMountedWeapon");
				if (g_offTpsWaterLevel<0) g_offTpsWaterLevel=FindOffset(cc->table,"m_nWaterLevel");
			}
			if (g_offViewModel < 0) {
				g_offViewModel = FindOffset(cc->table, "m_hViewModel[0]");
				if (g_offViewModel < 0)
					g_offViewModel = FindOffset(cc->table, "m_hViewModel");
			}
			if (g_offAbsVelocity < 0)
				g_offAbsVelocity = FindOffset(cc->table, "m_vecVelocity[0]");
			if (g_offHideHUD < 0)
				g_offHideHUD = FindOffset(cc->table, "m_iHideHUD");
			if (g_offSurvivorCharacter < 0)
				g_offSurvivorCharacter = FindOffset(cc->table, "m_survivorCharacter");
			if (g_offMaxHealth < 0)
				g_offMaxHealth = FindOffset(cc->table, "m_iMaxHealth");
			if (g_offMyWeapons < 0) {
				g_offMyWeapons = FindOffset(cc->table, "m_hMyWeapons[0]");
				if (g_offMyWeapons < 0)
					g_offMyWeapons = FindOffset(cc->table, "m_hMyWeapons");
			}
			if (g_offAmmo < 0) {
				g_offAmmo = FindOffset(cc->table, "m_iAmmo[0]");
				if (g_offAmmo < 0)
					g_offAmmo = FindOffset(cc->table, "m_iAmmo");
			}
			if (g_offHanging < 0)
				g_offHanging = FindOffset(cc->table, "m_isHangingFromLedge");
			if (g_offReviveCount < 0)
				g_offReviveCount = FindOffset(cc->table, "m_currentReviveCount");
			if (g_offThirdStrike < 0)
				g_offThirdStrike = FindOffset(cc->table, "m_bIsOnThirdStrike");
			if (g_offHoldSemiButtons < 0)
				g_offHoldSemiButtons = FindOffset(cc->table, "m_nButtons");
			if (g_offTongueOwner < 0)
				g_offTongueOwner = FindOffset(cc->table, "m_tongueOwner");
			if (g_offPounceAttacker < 0)
				g_offPounceAttacker = FindOffset(cc->table, "m_pounceAttacker");
			if (g_offJockeyAttacker < 0)
				g_offJockeyAttacker = FindOffset(cc->table, "m_jockeyAttacker");
			if (g_offCarryAttacker < 0)
				g_offCarryAttacker = FindOffset(cc->table, "m_carryAttacker");
			if (g_offPummelAttacker < 0)
				g_offPummelAttacker = FindOffset(cc->table, "m_pummelAttacker");
			if (g_offHangingTongue < 0)
				g_offHangingTongue = FindOffset(cc->table, "m_isHangingFromTongue");
			if (g_offReviveOwner < 0)
				g_offReviveOwner = FindOffset(cc->table, "m_reviveOwner");
			if (g_offProgStart < 0)
				g_offProgStart = FindOffset(cc->table, "m_flProgressBarStartTime");
			if (g_offProgDur < 0)
				g_offProgDur = FindOffset(cc->table, "m_flProgressBarDuration");
			if (g_offHealthBuffer < 0)
				g_offHealthBuffer = FindOffset(cc->table, "m_healthBuffer");
			if (g_offHealthBufferTime < 0)
				g_offHealthBufferTime = FindOffset(cc->table, "m_healthBufferTime");
			if (g_offClientIntensity < 0)
				g_offClientIntensity = FindOffset(cc->table, "m_clientIntensity");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offAdrenalineActive < 0)
				g_offAdrenalineActive = FindOffset(cc->table, "m_bAdrenalineActive");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offShovePenalty < 0)
				g_offShovePenalty = FindOffset(cc->table, "m_iShovePenalty");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNextShoveTime < 0)
				g_offNextShoveTime = FindOffset(cc->table, "m_flNextShoveTime");
			if (g_offNextAttack < 0
				&& (!strcmp(cc->name, "CTerrorPlayer") || !strcmp(cc->name, "CBaseCombatCharacter")
					|| !strcmp(cc->name, "CBasePlayer"))) {
				int o = FindOffset(cc->table, "m_flNextAttack");
				if (o >= 0 && o <= 0x4000) g_offNextAttack = o;
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offStaggerTimer < 0)
				g_offStaggerTimer = FindOffset(cc->table, "m_staggerTimer");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offStaggerStart < 0)
				g_offStaggerStart = FindOffset(cc->table, "m_staggerStart");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offStaggerDist < 0)
				g_offStaggerDist = FindOffset(cc->table, "m_staggerDist");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offAnimSequence < 0)
				g_offAnimSequence = FindOffset(cc->table, "m_nSequence");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offAnimCycle < 0)
				g_offAnimCycle = FindOffset(cc->table, "m_flCycle");
			// ONLY hook player HP — never Infected/Witch (shotgun would storm this proxy).
			HookHealthProp(cc->table, cc->name);
			if (g_offHealth < 0) g_offHealth = FindOffset(cc->table, "m_iHealth");
			if (g_offLifeState < 0) g_offLifeState = FindOffset(cc->table, "m_lifeState");
			if (g_offObserverMode < 0) g_offObserverMode = FindOffset(cc->table, "m_iObserverMode");
		}
		if (!strcmp(cc->name, "CBaseEntity") || !strcmp(cc->name, "CBasePlayer") || !strcmp(cc->name, "CTerrorPlayer")) {
			if (g_offTeam < 0) g_offTeam = FindOffset(cc->table, "m_iTeamNum");
			if (g_offHealth < 0) g_offHealth = FindOffset(cc->table, "m_iHealth");
			if (g_offLifeState < 0) g_offLifeState = FindOffset(cc->table, "m_lifeState");
			if (g_offAbsVelocity < 0) g_offAbsVelocity = FindOffset(cc->table, "m_vecVelocity[0]");
			if (g_offEffects < 0) g_offEffects = FindOffset(cc->table, "m_fEffects");
			if (g_offRenderMode < 0) g_offRenderMode = FindOffset(cc->table, "m_nRenderMode");
			if (g_offClrRender < 0) g_offClrRender = FindOffset(cc->table, "m_clrRender");
			if (g_offOwnerEntity < 0) g_offOwnerEntity = FindOffset(cc->table, "m_hOwnerEntity");
			if (g_offModelIndex < 0) g_offModelIndex = FindOffset(cc->table, "m_nModelIndex");
		}
		if (!strcmp(cc->name, "CTerrorWeapon") || !strcmp(cc->name, "CBaseCombatWeapon")
			|| !strcmp(cc->name, "CWeaponCSBase") || !strcmp(cc->name, "CPistol")) {
			if (g_offWeaponOwner < 0) g_offWeaponOwner = FindOffset(cc->table, "m_hOwner");
			if (g_offClip1 < 0) g_offClip1 = FindOffset(cc->table, "m_iClip1");
			if (g_offAmmoType < 0) g_offAmmoType = FindOffset(cc->table, "m_iPrimaryAmmoType");
			if (g_offNextPrimaryAttack < 0) {
				int o = FindOffset(cc->table, "m_flNextPrimaryAttack");
				if (o >= 0 && o <= 0x2000) g_offNextPrimaryAttack = o;
			}
			if (g_offNextSecondaryAttack < 0) {
				int o = FindOffset(cc->table, "m_flNextSecondaryAttack");
				if (o >= 0 && o <= 0x2000) g_offNextSecondaryAttack = o;
			}
			if (g_offPlaybackRate < 0) {
				int o = FindOffset(cc->table, "m_flPlaybackRate");
				if (o >= 0 && o <= 0x2000) g_offPlaybackRate = o;
			}
			if (g_offInReload < 0) {
				int o = FindOffset(cc->table, "m_bInReload");
				if (o < 0) o = FindOffset(cc->table, "m_fInReload");
				if (o >= 0 && o <= 0x2000) g_offInReload = o;
			}
		}
		if (!strcmp(cc->name, "CWeaponSpawn")) {
			if (g_offWeaponID < 0) g_offWeaponID = FindOffset(cc->table, "m_weaponID");
		}
		if (!strcmp(cc->name, "CLunge") && g_offIsLunging < 0)
			g_offIsLunging = FindOffset(cc->table, "m_isLunging");
		// 砍舌提示 HUD：CTongue（DT_AbilityTongue）三属性；m_potentialTarget 是表顶层 EHANDLE，不在 local 子表。
		if (g_offTonguePotentialTarget < 0 && (!strcmp(cc->name, "CTongue")
			|| (cc->table->name && !strcmp(cc->table->name, "DT_AbilityTongue")))) {
			g_offTonguePotentialTarget = FindOffset(cc->table, "m_potentialTarget");
			g_offTongueStateNv = FindOffset(cc->table, "m_tongueState");
			g_offTongueTipPos = FindOffset(cc->table, "m_tipPosition");
		}
		if (!strcmp(cc->name, "CPredictedViewModel") || !strcmp(cc->name, "CBaseViewModel")
			|| !strcmp(cc->name, "CTerrorViewModel") || !strcmp(cc->name, "CBaseAnimating")) {
			if (g_offAnimSequence < 0)
				g_offAnimSequence = FindOffset(cc->table, "m_nSequence");
			if (g_offAnimCycle < 0)
				g_offAnimCycle = FindOffset(cc->table, "m_flCycle");
			if (g_offPlaybackRate < 0) {
				int o = FindOffset(cc->table, "m_flPlaybackRate");
				if (o >= 0 && o <= 0x2000) g_offPlaybackRate = o;
			}
			if (g_offModelScale < 0) {
				int o = FindOffset(cc->table, "m_flModelScale");
				if (o >= 0 && o <= 0x2000) g_offModelScale = o;
			}
		}
		if (!strcmp(cc->name, "Infected") || !strcmp(cc->name, "Witch")) {
			int hpOff = FindOffset(cc->table, "m_iHealth");
			int orgOff = FindOffset(cc->table, "m_vecOrigin");
			int lifeOff = FindOffset(cc->table, "m_lifeState");
			Log("class %s m_iHealth off=%d m_vecOrigin off=%d m_lifeState off=%d hasProxyProp=%d",
				cc->name, hpOff, orgOff, lifeOff, FindRecvProp(cc->table, "m_iHealth") ? 1 : 0);
			if (orgOff >= 0 && orgOff <= 0x4000 && g_offOriginCommon < 0)
				g_offOriginCommon = orgOff;
			if (hpOff >= 0 && hpOff <= 0x4000 && g_offHealthCommon < 0)
				g_offHealthCommon = hpOff;
			// Always prefer Infected's own lifeState — player offset is wrong on CI and blocked all hits.
			if (lifeOff >= 0 && lifeOff <= 0x4000)
				g_offLifeStateCommon = lifeOff;
			if (!strcmp(cc->name, "Witch")) {
				if (g_offWitchRage < 0) {
					const int o = FindOffset(cc->table, "m_rage");
					if (o >= 0 && o <= 0x4000) g_offWitchRage = o;
				}
				if (g_offWitchWanderRage < 0) {
					const int o = FindOffset(cc->table, "m_wanderRage");
					if (o >= 0 && o <= 0x4000) g_offWitchWanderRage = o;
				}
			}
		}
	}
	Log("throw preview collision-group netvar=%d", g_offThrowCollisionGroup);
	Log("health proxy hooks total=%d lifeState=%d lifeStateCI=%d hpCommon=%d",
		g_healthProxyHooks, g_offLifeState, g_offLifeStateCommon, g_offHealthCommon);
	Log("ckpt-dmg tank=%d witch=%d", g_offCheckpointDamageToTank, g_offCheckpointDamageToWitch);
	Log("witch netvars rage=%d wander=%d", g_offWitchRage, g_offWitchWanderRage);
	Log("ckpt-ledger zk=%d hs=%d incap=%d death=%d revive=%d ff=%d",
		g_offCkptZombieKills, g_offCkptHeadshots, g_offCkptIncaps, g_offCkptDeaths,
		g_offCkptReviveOther, g_offCkptSurvivorDamage);
	Log("skeet action netvars customAbility=%d hunterPounce=%d lunge=%d",
		g_offCustomAbility, g_offIsAttemptingToPounce, g_offIsLunging);
	Log("teamhud cap tongue=%d pounce=%d jockey=%d carry=%d pummel=%d hangT=%d revive=%d prog=%d/%d adrenActive=%d",
		g_offTongueOwner, g_offPounceAttacker, g_offJockeyAttacker, g_offCarryAttacker,
		g_offPummelAttacker, g_offHangingTongue, g_offReviveOwner, g_offProgStart, g_offProgDur,
		g_offAdrenalineActive);
	StaggerHudResolveActivityFn();
	Log("staggerhud netvars timer=%d start=%d dist=%d sequence=%d cycle=%d",
		g_offStaggerTimer, g_offStaggerStart, g_offStaggerDist, g_offAnimSequence, g_offAnimCycle);
}



// Corpse filter for gun-hit. Never apply player m_lifeState to Infected (wrong offset > no CI hits).
__declspec(noinline) bool EntReadable(void* e) {
	return skmem::ProbeAt(e, (uintptr_t)_ReturnAddress());
}

const char* EntNetClassName(int i) {
	if (i <= 0 || i >= 2048) return nullptr;
	void* net = EntNetworkable(i);
	if (!net || !IfaceAlive(net)) return nullptr;
	using Fn = ClientClass*(__thiscall*)(void*);
	auto fn = (Fn)VGet(net, 1);
	if (!fn || !IsExec((void*)fn)) return nullptr;
	__try {
		ClientClass* cc = fn(net);
		return (cc && PtrCommitted(cc) && cc->name && PtrCommitted(cc->name)) ? cc->name : nullptr;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		// The class method itself faulted: count it (skeeto_memprobe "guarded faults") so it is
		// distinguishable from "not the class we want".
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return nullptr;
	}
}

bool IsCommonInfectedClass(const char* name) {
	if (!name || !name[0]) return false;
	if (!_stricmp(name, "Infected") || !_stricmp(name, "Witch"))
		return true;
	if (!_stricmp(name, "C_Infected") || !_stricmp(name, "C_Witch"))
		return true;
	return false;
}

bool IsWitchClass(const char* name) {
	if (!name || !name[0]) return false;
	return !_stricmp(name, "Witch") || !_stricmp(name, "C_Witch");
}

enum class WModelScaleKind : unsigned char { None, Si, Common };

static bool WModelScaleIsDedicatedSiClass(const char* name) {
	if (!name || !name[0]) return false;
	static const char* kNames[] = {
		"Tank", "Boomer", "Hunter", "Smoker", "Jockey", "Charger", "Spitter",
		"C_Tank", "C_Boomer", "C_Hunter", "C_Smoker", "C_Jockey", "C_Charger", "C_Spitter",
		"CTank", "CBoomer", "CHunter", "CSmoker", "CJockey", "CCharger", "CSpitter",
	};
	for (const char* n : kNames) {
		if (!_stricmp(name, n)) return true;
	}
	return false;
}

// AI SI / commons / witch: bone Build path. Never TerrorPlayer / ViewModel.
static bool WModelScaleIsBoneClass(const char* cn) {
	if (!cn || !cn[0] || strstr(cn, "ViewModel")) return false;
	if (strstr(cn, "TerrorPlayer") || strstr(cn, "CSPlayer")) return false;
	if (IsWitchClass(cn) || IsCommonInfectedClass(cn)) return true;
	return WModelScaleIsDedicatedSiClass(cn);
}

static WModelScaleKind WModelScaleClassify(int idx, void* ent) {
	const char* cn = EntNetClassName(idx);
	if (!cn || !cn[0]) return WModelScaleKind::None;
	if (strstr(cn, "ViewModel")) return WModelScaleKind::None;
	if (IsWitchClass(cn)) return WModelScaleKind::Si;
	if (IsCommonInfectedClass(cn)) return WModelScaleKind::Common;
	if (WModelScaleIsDedicatedSiClass(cn)) return WModelScaleKind::Si;
	// Player SI only (team 3). Survivors are intentionally unsupported.
	if (!ClientUxIsPlayerPawnClass(cn)) return WModelScaleKind::None;
	if (g_offTeam < 0 || g_offTeam > 0x4000) return WModelScaleKind::None;
	int team = 0;
	if (!EntRead(ent, g_offTeam, &team)) return WModelScaleKind::None;
	if (team == 3) return WModelScaleKind::Si;
	return WModelScaleKind::None;
}

static float WModelScaleForKind(WModelScaleKind kind) {
	switch (kind) {
	case WModelScaleKind::Si: return g_optWModelScaleSi;
	case WModelScaleKind::Common: return g_optWModelScaleCommon;
	default: return 1.f;
	}
}

// SI/common only. No survivor scale, no collision writes.
 // - AI SI / commons / witch: BuildTransformations bone scale, field forced to 1
 //   (avoids custom-model field stretch; never hooks TerrorPlayer/ViewModel).
 // - Player SI (TerrorPlayer team 3): field + RecvProxy only.
static constexpr int kWmsMaxProps = 12;
static constexpr int kWmsBuildVmt = 175;
static constexpr int kWmsMaxBuildHooks = 16;
using WModelBuildFn = void(__thiscall*)(void*, void*, void*, void*, const float*, int, void*);

struct WmsScaleProp {
	uint8_t* prop = nullptr;
	RecvVarProxyFn original = nullptr;
};
struct WmsBuildHook {
	void** slot = nullptr;
	WModelBuildFn original = nullptr;
};
static WmsScaleProp g_wmsProps[kWmsMaxProps];
static int g_wmsPropN = 0;
static bool g_wmsProxyFailed = false;
static bool g_wmsProxyArmed = false;
static WmsBuildHook g_wmsBuildHooks[kWmsMaxBuildHooks];
static int g_wmsBuildHookN = 0;
static bool g_wmsBuildFailed = false;
static bool g_wmsWasActive = false;
static bool g_wmsHadNonDefault = false;
static bool g_wmsNeedCommonRestore = false;
static int g_wmsCommonCursor = 1;
static bool g_wmsLoggedOnce = false;
static float g_wmsDesiredScale[2048];
static uint8_t g_wmsManaged[2048]; // 0 none, 1 field (player SI), 2 bone (AI SI/common)

static void WModelScaleClearManaged() {
	memset(g_wmsManaged, 0, sizeof(g_wmsManaged));
	for (int i = 0; i < 2048; ++i) g_wmsDesiredScale[i] = 1.f;
}

static void HookedModelScaleProxy(const void* data, void* entity, void* out) {
	const auto* value = static_cast<const RecvProxyDataPod*>(data);
	RecvVarProxyFn original = nullptr;
	for (int i = 0; i < g_wmsPropN; ++i) {
		if (g_wmsProps[i].prop == value->recvProp) {
			original = g_wmsProps[i].original;
			break;
		}
	}
	if (!original) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return;
	}
	original(data, entity, out);
	if (!g_wmsProxyArmed || !g_optWModelScale) return;
	const int id = value->objectId;
	if (id < 1 || id >= 2048 || !g_wmsManaged[id]) return;
	if (g_wmsManaged[id] == 2) {
		*static_cast<float*>(out) = 1.f;
		return;
	}
	const float want = g_wmsDesiredScale[id];
	if (!(want == want)) return;
	*static_cast<float*>(out) = want;
}

static bool WModelScaleHookProp(uint8_t* prop) {
	if (!prop || g_wmsPropN >= kWmsMaxProps) return false;
	for (int i = 0; i < g_wmsPropN; ++i)
		if (g_wmsProps[i].prop == prop) return true;
	auto* slot = reinterpret_cast<RecvVarProxyFn*>(prop + 0x20);
	if (!IsExec((void*)*slot)) return false;
	if (*slot == &HookedModelScaleProxy) return true;
	g_wmsProps[g_wmsPropN].prop = prop;
	g_wmsProps[g_wmsPropN].original = *slot;
	*slot = &HookedModelScaleProxy;
	++g_wmsPropN;
	return true;
}

static void WModelScaleEnsureProxies() {
	if (g_wmsProxyFailed || g_wmsPropN > 0) return;
	void* bc = GetIface("client.dll", "VClient016");
	if (!bc) { g_wmsProxyFailed = true; return; }
	using Fn = ClientClass*(__thiscall*)(void*);
	auto getList = (Fn)VGet(bc, 7);
	if (!getList || !IsExec((void*)getList)) { g_wmsProxyFailed = true; return; }
	int hooked = 0;
	for (auto* cc = getList(bc); cc; cc = cc->next) {
		if (!cc->name || !cc->table) continue;
		if (strstr(cc->name, "ViewModel")) continue;
		const bool want = !strcmp(cc->name, "CTerrorPlayer") || !strcmp(cc->name, "C_TerrorPlayer")
			|| !strcmp(cc->name, "Infected") || !strcmp(cc->name, "C_Infected")
			|| !strcmp(cc->name, "Witch") || !strcmp(cc->name, "C_Witch")
			|| WModelScaleIsDedicatedSiClass(cc->name);
		if (!want) continue;
		uint8_t* prop = FindRecvProp(cc->table, "m_flModelScale");
		if (!prop) continue;
		if (WModelScaleHookProp(prop)) ++hooked;
	}
	if (!hooked) g_wmsProxyFailed = true;
	else Log("wmodel_scale: hooked m_flModelScale recv on %d props", g_wmsPropN);
}

static void WModelScaleRemoveProxies() {
	g_wmsProxyArmed = false;
	for (int i = 0; i < g_wmsPropN; ++i) {
		auto* slot = reinterpret_cast<RecvVarProxyFn*>(g_wmsProps[i].prop + 0x20);
		if (*slot == &HookedModelScaleProxy)
			*slot = g_wmsProps[i].original;
		g_wmsProps[i] = {};
	}
	g_wmsPropN = 0;
}

static void __fastcall Hooked_WModelBuild(void* self, void* edx, void* header,
	void* positions, void* rotations, const float* root, int mask, void* computed);

static WModelBuildFn WModelScaleFindBuildOriginal(void* self) {
	void** table = nullptr;
	if (self && EntRead(self, 0, &table) && table) {
		void** slot = table + kWmsBuildVmt;
		for (int i = 0; i < g_wmsBuildHookN; ++i) {
			if (g_wmsBuildHooks[i].slot == slot && g_wmsBuildHooks[i].original)
				return g_wmsBuildHooks[i].original;
		}
	}
	// Slot list drift: only reuse an upstream that still has our hook installed.
	for (int i = 0; i < g_wmsBuildHookN; ++i) {
		if (!g_wmsBuildHooks[i].slot || !g_wmsBuildHooks[i].original) continue;
		void* cur = nullptr;
		if (skmem::Copy(&cur, g_wmsBuildHooks[i].slot, sizeof(cur))
			&& cur == (void*)&Hooked_WModelBuild)
			return g_wmsBuildHooks[i].original;
	}
	// Last resort only when every installed original is the same function.
	if (g_wmsBuildHookN > 0 && g_wmsBuildHooks[0].original) {
		WModelBuildFn shared = g_wmsBuildHooks[0].original;
		for (int i = 1; i < g_wmsBuildHookN; ++i) {
			if (g_wmsBuildHooks[i].original != shared)
				return nullptr;
		}
		return shared;
	}
	return nullptr;
}

// Build hot path: resolve index without IsExec/VirtualQuery. Entity already entered
// BuildTransformations, so trust vtable[2] GetRefEHandle and confirm via EntGet.
static int WModelScaleIndexOf(void* ent) {
	if (!ent) return -1;
	void** vt = nullptr;
	if (!EntRead(ent, 0, &vt) || !vt) return -1;
	using Fn = const unsigned long*(__thiscall*)(void*);
	auto fn = (Fn)vt[2];
	if (!fn) return -1;
	const unsigned long* ph = nullptr;
	__try { ph = fn(ent); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
	if (!ph) return -1;
	unsigned long handle = 0;
	if (!skmem::Copy(&handle, ph, sizeof(handle))) return -1;
	const int idx = (int)(handle & 0xFFF);
	if (idx >= 1 && idx < 2048 && EntGet(idx) == ent)
		return idx;
	return -1;
}

static void __fastcall Hooked_WModelBuild(void* self, void*, void* header,
	void* positions, void* rotations, const float* root, int mask, void* computed) {
	WModelBuildFn original = WModelScaleFindBuildOriginal(self);
	if (!original) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return;
	}
	const bool featureOn = g_optWModelScale && g_wmsWasActive;
	const int idx = featureOn ? WModelScaleIndexOf(self) : -1;
	float want = 1.f;
	bool bone = false;
	if (idx >= 1 && idx < 2048 && g_wmsManaged[idx] == 2) {
		want = g_wmsDesiredScale[idx];
		bone = std::fabs(want - 1.f) > 0.0001f && (want == want);
	}
	// Keep field at 1 so engine Build does not stack with our post-build bone scale.
	if (bone && g_offModelScale >= 0 && g_offModelScale <= 0x2000)
		EntWrite(self, g_offModelScale, 1.f);
	original(self, header, positions, rotations, root, mask, computed);
	if (!bone) return;

	void* raw = nullptr;
	float (*matrices)[3][4] = nullptr;
	unsigned* flags = nullptr;
	int count = 0;
	if (!EntRead(header, 0, &raw) || !EntRead(raw, 0x9c, &count) || count <= 0 || count > 128
		|| !EntRead(header, 0x2c, &flags) || !EntRead(self, 0x6c0, &matrices))
		return;
	float bones[128][3][4];
	unsigned boneFlags[128];
	if (!skmem::Copy(bones, matrices, count * sizeof(bones[0]))
		|| !skmem::Copy(boneFlags, flags, count * sizeof(boneFlags[0])))
		return;
	float origin[3]{};
	const char* cn = EntNetClassName(idx);
	const bool useCommonOrigin = cn && (IsWitchClass(cn) || IsCommonInfectedClass(cn))
		&& g_offOriginCommon >= 0 && g_offOriginCommon <= 0x4000;
	const int useOff = useCommonOrigin ? g_offOriginCommon : g_offOrigin;
	if (useOff < 0 || useOff > 0x4000 || !EntReadBlock(self, useOff, origin, sizeof(origin)))
		return;
	skviewmodel::Vec pivot{origin[0], origin[1], origin[2]};
	ViewModelScaleBones(bones, boneFlags, count, mask, pivot, want);
	skmem::Copy(matrices, bones, count * sizeof(bones[0]));
}

static bool WModelScaleInstallBuildForEntity(void* ent, const char* cn) {
	if (!ent || g_wmsBuildFailed || !WModelScaleIsBoneClass(cn)) return false;
	void** table = nullptr;
	if (!EntRead(ent, 0, &table) || !table) return false;
	void** slot = table + kWmsBuildVmt;
	if (ViewModelConflictsWithBuildSlot(slot, kWmsBuildVmt)) return false;
	for (int i = 0; i < g_wmsBuildHookN; ++i)
		if (g_wmsBuildHooks[i].slot == slot) return true;
	if (g_wmsBuildHookN >= kWmsMaxBuildHooks) {
		g_wmsBuildFailed = true;
		return false;
	}
	void* upstream = nullptr;
	if (!skmem::Copy(&upstream, slot, sizeof(upstream)) || !IsExec(upstream)) return false;
	if (ViewModelUpstreamIsBuildHook(upstream)) return false;
	if (!VtProtectWrite(slot, (void*)&Hooked_WModelBuild, nullptr)) {
		g_wmsBuildFailed = true;
		return false;
	}
	g_wmsBuildHooks[g_wmsBuildHookN].slot = slot;
	g_wmsBuildHooks[g_wmsBuildHookN].original = (WModelBuildFn)upstream;
	++g_wmsBuildHookN;
	Log("wmodel_scale: hooked Build slot=%d hooks=%d class=%s", kWmsBuildVmt, g_wmsBuildHookN, cn);
	return true;
}

static void WModelScaleRemoveBuildHooks() {
	for (int i = 0; i < g_wmsBuildHookN; ++i) {
		void** slot = g_wmsBuildHooks[i].slot;
		if (!slot) continue;
		void* current = nullptr;
		if (skmem::Copy(&current, slot, sizeof(current)) && current == (void*)&Hooked_WModelBuild)
			VtProtectWrite(slot, (void*)g_wmsBuildHooks[i].original, nullptr);
		g_wmsBuildHooks[i] = {};
	}
	g_wmsBuildHookN = 0;
	g_wmsBuildFailed = false;
}

static void WModelScaleWriteClientScale(void* ent, float scale) {
	if (!ent || g_offModelScale < 0 || g_offModelScale > 0x2000) return;
	float cur = 0.f;
	if (EntRead(ent, g_offModelScale, &cur) && std::fabs(cur - scale) < 0.0001f) return;
	EntWrite(ent, g_offModelScale, scale);
}

static void WModelScaleClearSlot(int idx) {
	if (idx < 1 || idx >= 2048 || !g_wmsManaged[idx]) return;
	void* ent = EntGet(idx);
	if (ent && EntReadable(ent))
		WModelScaleWriteClientScale(ent, 1.f);
	g_wmsManaged[idx] = 0;
	g_wmsDesiredScale[idx] = 1.f;
}

static void WModelScaleApplyOne(int idx, bool restore) {
	void* ent = EntGet(idx);
	if (!ent || !EntReadable(ent)) {
		if (idx > 0 && idx < 2048) {
			g_wmsManaged[idx] = 0;
			g_wmsDesiredScale[idx] = 1.f;
		}
		return;
	}
	const char* cn = EntNetClassName(idx);
	const WModelScaleKind kind = WModelScaleClassify(idx, ent);
	if (kind == WModelScaleKind::None) {
		// Slot reused as survivor/other: force field back so sticky SI scale cannot linger.
		WModelScaleClearSlot(idx);
		return;
	}
	const float scale = restore ? 1.f : WModelScaleClamp(WModelScaleForKind(kind));
	if (!restore && std::fabs(scale - 1.f) < 0.0001f && kind == WModelScaleKind::Common && !g_wmsNeedCommonRestore)
		return;

	const bool bones = WModelScaleIsBoneClass(cn);
	if (idx > 0 && idx < 2048) {
		g_wmsDesiredScale[idx] = scale;
		g_wmsManaged[idx] = restore ? 0 : (bones ? 2 : 1);
	}
	if (bones) {
		WModelScaleWriteClientScale(ent, 1.f);
		if (!restore && std::fabs(scale - 1.f) > 0.0001f)
			WModelScaleInstallBuildForEntity(ent, cn);
	} else {
		WModelScaleWriteClientScale(ent, scale);
	}
}

static void WModelScaleRestorePass() {
	// Restore by historical managed slots first — Classify may already be survivor/None.
	for (int i = 1; i < 2048; ++i)
		WModelScaleClearSlot(i);
	g_wmsCommonCursor = 1;
	g_wmsNeedCommonRestore = false;
	WModelScaleClearManaged();
	WModelScaleRemoveBuildHooks();
}

static void WModelScaleGamePump() {
	if (g_paintTid && GetCurrentThreadId() != g_paintTid) return;
	const bool features = g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn();
	const bool inGame = g_paintInGame.load(std::memory_order_relaxed);
	const bool wanted = g_optWModelScale && features && inGame;

	if (!wanted) {
		if (g_wmsWasActive) {
			g_wmsProxyArmed = false;
			WModelScaleRestorePass();
			g_wmsWasActive = false;
			g_wmsHadNonDefault = false;
		}
		return;
	}
	if (g_offModelScale < 0 || g_offModelScale > 0x2000) return;

	WModelScaleEnsureProxies();
	g_wmsProxyArmed = (g_wmsPropN > 0);
	g_wmsWasActive = true;

	if (!g_wmsLoggedOnce) {
		g_wmsLoggedOnce = true;
		Log("wmodel_scale: si/common bone+field props=%d builds=%d si=%.2f common=%.2f",
			g_wmsPropN, g_wmsBuildHookN, g_optWModelScaleSi, g_optWModelScaleCommon);
	}

	const bool siActive = std::fabs(g_optWModelScaleSi - 1.f) > 0.0001f;
	const bool commonActive = std::fabs(g_optWModelScaleCommon - 1.f) > 0.0001f;
	if (!siActive && !commonActive) {
		if (g_wmsHadNonDefault || g_wmsNeedCommonRestore) {
			WModelScaleRestorePass();
			g_wmsHadNonDefault = false;
		}
		return;
	}
	g_wmsHadNonDefault = true;

	// Player SI occupy 1..64; AI SI / commons are usually higher.
	if (siActive) {
		for (int i = 1; i <= 64; ++i)
			WModelScaleApplyOne(i, false);
	} else {
		for (int i = 1; i <= 64; ++i)
			WModelScaleClearSlot(i);
	}

	const bool scanHigh = commonActive || g_wmsNeedCommonRestore || siActive;
	if (scanHigh) {
		const int highest = EntHighestIndex();
		const int maxIdx = (highest > 64 && highest < 2048) ? highest : 64;
		constexpr int kBudget = 256;
		int scanned = 0;
		int i = g_wmsCommonCursor;
		if (i < 65) i = 65;
		while (scanned < kBudget && maxIdx >= 65) {
			if (i > maxIdx) i = 65;
			WModelScaleApplyOne(i, false);
			++i;
			++scanned;
			if (i > maxIdx) {
				i = 65;
				if (g_wmsNeedCommonRestore && !commonActive)
					g_wmsNeedCommonRestore = false;
				break;
			}
		}
		g_wmsCommonCursor = i;
	}
	if (commonActive) g_wmsNeedCommonRestore = true;
}

bool LocalEyePos(float* outEye) {
	if (!outEye || !g_entlist) return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	float origin[3], view[3]{0.f, 0.f, 62.f};
	if (!EntReadBlock(me, g_offOrigin, origin, sizeof(origin))) return false;
	if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000
		&& !EntReadBlock(me, g_offViewOffset, view, sizeof(view))) return false;
	// Publish only a complete sample. A failed field read already records its fault.
	for (int i = 0; i < 3; ++i) outEye[i] = origin[i] + view[i];
	return true;
}

// SpotlightVision nest lives in skeeto_spotlight.cpp

// Gun hit:
//   SI > m_iHealth proxy (recv thread; still a residual datacache risk — see tracker).
//   CI > local bullet_impact stamp > EngineVGui::Paint: one MASK_SHOT TraceRay then FX.
// Do not TraceRay/Dispatch from FireGameEvent, FSN, or the Sleep worker.
static void QueueHitFeedback() {
	DWORD now = GetTickCount();
	if (now < g_suppressCommonHitUntil)
		return;
	g_pendingCommonHit = true;
	g_pendingCommonHitAt = now + 45;
}

static void FlushPendingCommonHit() {
	if (!g_pendingCommonHit) return;
	DWORD now = GetTickCount();
	if (now < g_pendingCommonHitAt) return;
	g_pendingCommonHit = false;
	if (now < g_suppressCommonHitUntil) return;
	if (!HitModeCiAllowed()) return;
	if (g_haveImpactPos)
		FeedbackCi("hit", true, false, false, g_lastImpactPos[0], g_lastImpactPos[1], g_lastImpactPos[2]);
	else
		FeedbackCi("hit", true, false);
}


#include "skeeto_trace_types.h"

struct TraceFilterSkip2 {
	virtual bool ShouldHitEntity(void* ent, int) {
		return ent && ent != skip0 && ent != skip1;
	}
	virtual int GetTraceType() const {
		return 0;
	}
	void* skip0;
	void* skip1;
};

struct TraceFilterWorldOnly {
	virtual bool ShouldHitEntity(void*, int) {
		return false;
	}
	virtual int GetTraceType() const {
		return 1; // TRACE_WORLD_ONLY
	}
};

bool SkeetoNavTraceLine(const float* from,const float* to,unsigned mask,void* skip,void* out,unsigned outBytes) {
	if (!out || outBytes != sizeof(TraceResultPod)) return false;
	TraceResultPod result{};
	if (!EngTraceLine(from, to, mask, skip, &result)) return false;
	memcpy(out, &result, sizeof(result));
	return true;
}

static bool EngTraceLineSkip2(const float* start, const float* end, unsigned mask,
	void* skip0, void* skip1, TraceResultPod* out) {
	if (!g_trace || !start || !end || !out) return false;
	TraceRayPod ray{};
	ray.delta.x = end[0] - start[0];
	ray.delta.y = end[1] - start[1];
	ray.delta.z = end[2] - start[2];
	ray.delta.w = 0.f;
	ray.startOffset.x = ray.startOffset.y = ray.startOffset.z = ray.startOffset.w = 0.f;
	ray.extents.x = ray.extents.y = ray.extents.z = ray.extents.w = 0.f;
	ray.isSwept = (ray.delta.x || ray.delta.y || ray.delta.z);
	ray.isRay = true;
	ray.worldAxisTransform = nullptr;
	ray.start.x = start[0]; ray.start.y = start[1]; ray.start.z = start[2]; ray.start.w = 0.f;
	TraceFilterSkip2 filter{};
	filter.skip0 = skip0;
	filter.skip1 = skip1;
	using TraceFn = void(__thiscall*)(void*, const TraceRayPod*, unsigned int, TraceFilterSkip2*, void*);
	auto fn = (TraceFn)VGet(g_trace, 5);
	if (!fn || !IsExec((void*)fn)) return false;
	alignas(16) unsigned char raw[512]{};
	fn(g_trace, &ray, mask, &filter, raw);
	memcpy(out, raw, sizeof(*out));
	return true;
}

static bool EngTraceLineWorld(const float* start, const float* end, unsigned mask, TraceResultPod* out) {
	if (!g_trace || !start || !end || !out) return false;
	TraceRayPod ray{};
	ray.delta.x = end[0] - start[0];
	ray.delta.y = end[1] - start[1];
	ray.delta.z = end[2] - start[2];
	ray.delta.w = 0.f;
	ray.startOffset.x = ray.startOffset.y = ray.startOffset.z = ray.startOffset.w = 0.f;
	ray.extents.x = ray.extents.y = ray.extents.z = ray.extents.w = 0.f;
	ray.isSwept = (ray.delta.x || ray.delta.y || ray.delta.z);
	ray.isRay = true;
	ray.worldAxisTransform = nullptr;
	ray.start.x = start[0]; ray.start.y = start[1]; ray.start.z = start[2]; ray.start.w = 0.f;
	TraceFilterWorldOnly filter{};
	using TraceFn = void(__thiscall*)(void*, const TraceRayPod*, unsigned int, TraceFilterWorldOnly*, void*);
	auto fn = (TraceFn)VGet(g_trace, 5);
	if (!fn || !IsExec((void*)fn)) return false;
	alignas(16) unsigned char raw[512]{};
	fn(g_trace, &ray, mask, &filter, raw);
	memcpy(out, raw, sizeof(*out));
	return true;
}

// Keep the omni-light origin below low ceilings. A dlight origin embedded in a
// solid is culled as a whole. World-only trace, at most four times per second.
float SpotlightClampedOffset(const float* eye) {
	static DWORD s_nextProbeAt = 0;
	static float s_lastEye[3] = {};
	static float s_offset = kSpotlightVisionCfg.verticalOffset;
	static bool s_deepLogged = false;
	if (!eye) return s_offset;
	const DWORD now = GetTickCount();
	float dx = eye[0] - s_lastEye[0]; if (dx < 0.f) dx = -dx;
	float dy = eye[1] - s_lastEye[1]; if (dy < 0.f) dy = -dy;
	float dz = eye[2] - s_lastEye[2]; if (dz < 0.f) dz = -dz;
	const bool moved = dx > 24.f || dy > 24.f || dz > 24.f;
	if (s_nextProbeAt && !moved && (LONG)(now - s_nextProbeAt) < 0) return s_offset;
	s_nextProbeAt = now + 250;
	s_lastEye[0] = eye[0]; s_lastEye[1] = eye[1]; s_lastEye[2] = eye[2];
	float end[3] = { eye[0], eye[1], eye[2] + kSpotlightVisionCfg.verticalOffset + 16.f };
	TraceResultPod tr{};
	if (!EngTraceLineWorld(eye, end, kMaskShot, &tr)) return s_offset;
	float next = kSpotlightVisionCfg.verticalOffset;
	if (tr.fraction < 1.f) {
		next = tr.endpos[2] - 10.f - eye[2];
		if (next < 12.f) next = 12.f;
	}
	const bool deep = next <= 40.f;
	if (deep != s_deepLogged) {
		s_deepLogged = deep;
		if (deep) Log("Spotlight origin clamped under low ceiling (%.0f units above eye)", next);
		else if (next < kSpotlightVisionCfg.verticalOffset) Log("Spotlight origin back to full height (%.0f units above eye)", next);
		else Log("Spotlight origin back to full height");
	}
	s_offset = next;
	return s_offset;
}

static int EntIndexOf(void* ent) {
	if (!ent || !g_entlist) return -1;
	// IHandleEntity: [0] dtor [1] SetRefEHandle [2] GetRefEHandle. L4D2 entry mask is 0xFFF.
	using Fn = const unsigned long*(__thiscall*)(void*);
	auto fn = (Fn)VGet(ent, 2);
	if (fn && IsExec((void*)fn)) {
		const unsigned long* ph = fn(ent);
		if (ph && PtrCommitted(ph)) {
			const int idx = (int)(*ph & 0xFFF);
			if (idx > 0 && idx <= 2048 && EntGet(idx) == ent)
				return idx;
		}
	}
	for (int i = 1; i <= 64; ++i) {
		if (EntGet(i) == ent) return i;
	}
	return -1;
}


// SkeetoScript armed alarm-car glow. prop_car_alarm shares CPhysicsProp with ordinary
// physics props; identify via props_vehicles glass child → moveparent. Client RecvTable
// has no m_bDisabled (server-only Save field); armed ≈ glass still parented and drawable.
static constexpr int kAlarmCarCap = 16;
static constexpr int kAlarmCarKind = 8;
static CampaignOutlineSlot g_alarmCarSlots[kAlarmCarCap];
static int g_alarmCarGlassHandle[kAlarmCarCap]{}; // paired glass; used when m_bDisabled is absent
static int g_alarmCarOwned = 0;
static ClientClass* g_alarmCarDynClass = nullptr;
static int g_alarmCarDisabledOff = -1;
static int g_alarmCarMoveParentOff = -1;
static bool g_alarmCarResolved = false;
static DWORD g_alarmCarNextAt = 0;
static int g_alarmCarCursor = 33;
static unsigned g_alarmCarSeenEpoch = 0;

void AlarmCarGlowClear(bool restore) {
	for (int i = 0; i < kAlarmCarCap; ++i) {
		auto& slot = g_alarmCarSlots[i];
		if (!slot.handle) { g_alarmCarGlassHandle[i] = 0; continue; }
		if (restore) CampaignOutlineRestore(slot);
		else { CampaignOutlineForgetSlot(slot); }
		g_alarmCarGlassHandle[i] = 0;
	}
	g_alarmCarOwned = 0;
}

static bool AlarmCarGlowPathHas(const char* path, const char* needle) {
	if (!path || !needle || !needle[0]) return false;
	for (const char* p = path; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b) {
			char ca = *a, cb = *b;
			if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
			if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
			if (ca != cb) break;
			++a; ++b;
		}
		if (!*b) return true;
	}
	return false;
}

// Valve ships a dedicated glass model for armed prop_car_alarm only:
// models/props_vehicles/cara_95sedan_glass_alarm.mdl (ordinary cars use *_glass.mdl).
// After the alarm fires the glass returns to the non-alarm model — same cue the
// workshop "glow glass" material replace relies on.
static bool AlarmCarGlowIsAlarmGlass(const char* path) {
	return AlarmCarGlowPathHas(path, "glass_alarm");
}

static bool AlarmCarGlowResolve() {
	if (g_alarmCarResolved) return !g_alarmCarGlowRejected;
	g_alarmCarResolved = true;
	if (!CampaignOutlineResolve()) {
		g_alarmCarGlowRejected = true;
		return false;
	}
	void* client = GetIface("client.dll", "VClient016");
	if (!client) { g_alarmCarGlowRejected = true; return false; }
	using GetClasses = ClientClass*(__thiscall*)(void*);
	auto fn = (GetClasses)VGet(client, 7);
	if (!fn || !IsExec((void*)fn)) { g_alarmCarGlowRejected = true; return false; }
	for (auto* cc = fn(client); cc; cc = cc->next) {
		if (!cc->name || !cc->table) continue;
		if (!g_alarmCarDynClass && !strcmp(cc->name, "CDynamicProp"))
			g_alarmCarDynClass = cc;
		if (!strcmp(cc->name, "CPhysicsProp")) {
			g_alarmCarDisabledOff = FindOffset(cc->table, "m_bDisabled");
		}
		if (!strcmp(cc->name, "CBaseEntity") && g_alarmCarMoveParentOff < 0)
			g_alarmCarMoveParentOff = FindOffset(cc->table, "moveparent");
	}
	g_alarmCarGlowApproxArmed = g_alarmCarDisabledOff < 0;
	if (!g_alarmCarDynClass || g_alarmCarMoveParentOff < 0 || !CampaignOutlineCarClass()) {
		g_alarmCarGlowRejected = true;
		Log("alarm car glow: reject dyn=%p moveparent=%d phys=%p",
			g_alarmCarDynClass, g_alarmCarMoveParentOff, CampaignOutlineCarClass());
		return false;
	}
	Log("alarm car glow: ready disabledOff=%d approx=%d",
		g_alarmCarDisabledOff, g_alarmCarGlowApproxArmed ? 1 : 0);
	return true;
}

// Stock prop_car_alarm.vmf: OnCarAlarmStart disables glass_alarm and enables the
// ordinary *_glass sibling. Client RecvTable has no car m_bDisabled; treat as
// armed only while glass_alarm is still drawable, and clear as soon as the
// ordinary glass sibling is shown (same cue the workshop glow-glass mod uses).
static bool AlarmCarGlowGlassDrawable(void* glass) {
	if (!glass) return false;
	if (g_offEffects >= 0) {
		int effects = 0;
		if (!EntRead(glass, g_offEffects, &effects)) return false;
		if (effects & kEfNoDraw) return false;
	}
	if (g_offRenderMode >= 0) {
		unsigned char mode = 0;
		if (EntRead(glass, g_offRenderMode, &mode) && mode == (unsigned char)kRenderNone)
			return false;
	}
	if (g_offClrRender >= 0) {
		unsigned int rgba = 0;
		if (EntRead(glass, g_offClrRender, &rgba) && ((rgba >> 24) & 0xff) == 0)
			return false;
	}
	return true;
}

static bool AlarmCarGlowIsOrdinaryCarGlass(const char* path) {
	return AlarmCarGlowPathHas(path, "props_vehicles")
		&& AlarmCarGlowPathHas(path, "glass")
		&& !AlarmCarGlowIsAlarmGlass(path);
}

static bool AlarmCarGlowGlassStillArmed(int glassHandle, int carHandle) {
	if (!glassHandle) return false;
	void* glass = EntFromHandle(glassHandle);
	if (!AlarmCarGlowGlassDrawable(glass)) return false;
	int parentHandle = 0;
	if (!EntRead(glass, g_alarmCarMoveParentOff, &parentHandle) || parentHandle != carHandle)
		return false;
	short model = 0;
	if (g_offModelIndex < 0 || !EntRead(glass, g_offModelIndex, &model)) return false;
	return AlarmCarGlowIsAlarmGlass(TeamHudModelNameInner(model & 0xffff, true));
}

static int AlarmCarGlowOwnedSlotForCar(int carHandle) {
	if (!carHandle) return -1;
	for (int i = 0; i < kAlarmCarCap; ++i)
		if (g_alarmCarSlots[i].handle == carHandle) return i;
	return -1;
}

static void AlarmCarGlowDropSlot(int idx) {
	if (idx < 0 || idx >= kAlarmCarCap || !g_alarmCarSlots[idx].handle) return;
	CampaignOutlineRestore(g_alarmCarSlots[idx]);
	g_alarmCarGlassHandle[idx] = 0;
	if (g_alarmCarOwned > 0) --g_alarmCarOwned;
}

static void AlarmCarGlowPump() {
	if (!g_optAlarmCarGlow) {
		if (g_alarmCarOwned) AlarmCarGlowClear(true);
		return;
	}
	const unsigned epoch = g_campaignMapEpoch.load(std::memory_order_relaxed);
	if (g_alarmCarSeenEpoch != epoch) {
		AlarmCarGlowClear(false);
		g_alarmCarSeenEpoch = epoch;
		g_alarmCarCursor = 33;
		g_alarmCarNextAt = 0;
	}
	if (!g_engine || !EngInGame()) {
		if (g_alarmCarOwned) AlarmCarGlowClear(false);
		return;
	}
	const DWORD now = GetTickCount();
	if (g_alarmCarNextAt && (LONG)(now - g_alarmCarNextAt) < 0) return;
	g_alarmCarNextAt = now + 200;
	if (!HandleLookupUsable()) return;
	void* local = EntGet(EngLocal());
	int team = 0;
	uint8_t life = 1;
	const bool loading = EngDrawingLoading();
	const bool playing = SkeetoFeaturesOn() && !loading && !g_hudPostMissionQuiet
		&& !g_optPauseSampling
		&& EntRead(local, g_offTeam, &team) && team == 2
		&& EntRead(local, g_offLifeState, &life) && life == 0;
	if (!playing) {
		if (g_alarmCarOwned) AlarmCarGlowClear(!loading);
		return;
	}
	if (!AlarmCarGlowResolve()) return;
	const int color = (int)AcidOutlineColorRgb(g_optAlarmCarGlowColor);
	const int range = AlarmCarGlowNormRange(g_optAlarmCarGlowRange);
	g_alarmCarGlowApproxArmed = true; // car m_bDisabled is not on the client RecvTable
	for (int i = 0; i < kAlarmCarCap; ++i) {
		auto& slot = g_alarmCarSlots[i];
		if (!slot.handle) continue;
		void* entity = EntFromHandle(slot.handle);
		int current[4]{};
		bool keep = false;
		if (entity && EntReadBlock(entity, CampaignOutlineGlowTypeOffset(), current, sizeof(current))) {
			const bool stillOurs = current[3] == slot.written[3] || current[0] == slot.written[0];
			const bool released = current[0] == slot.before[0] && current[3] == slot.before[3];
			if ((stillOurs || released)
				&& AlarmCarGlowGlassStillArmed(g_alarmCarGlassHandle[i], slot.handle)) {
				keep = true;
				if (current[1] != range)
					EntWrite(entity, CampaignOutlineGlowTypeOffset() + 4, range);
				if (current[2] != 0)
					EntWrite(entity, CampaignOutlineGlowTypeOffset() + 8, 0);
				if (current[3] != color)
					CampaignOutlineWriteColor(entity, color);
				if (current[0] != 3)
					CampaignOutlineInvokeSetGlowType((uint8_t*)entity + CampaignOutlineGlowOffset(), 3);
				slot.written[0] = 3;
				slot.written[1] = range;
				slot.written[2] = 0;
				slot.written[3] = color;
			}
		}
		if (!keep) AlarmCarGlowDropSlot(i);
	}
	const int highest = EntHighestIndex();
	const int hi = highest < 2047 ? highest : 2047;
	for (int n = 0; n < 128 && hi >= 33; ++n) {
		if (g_alarmCarCursor > hi) g_alarmCarCursor = 33;
		const int index = g_alarmCarCursor++;
		if (EntClientClass(index) != g_alarmCarDynClass) continue;
		void* glass = EntGet(index);
		if (!glass || !AlarmCarGlowGlassDrawable(glass)) continue;
		short model = 0;
		if (g_offModelIndex < 0 || !EntRead(glass, g_offModelIndex, &model)) continue;
		const char* path = TeamHudModelNameInner(model & 0xffff, true);
		int parentHandle = 0;
		if (!EntRead(glass, g_alarmCarMoveParentOff, &parentHandle) || !parentHandle) continue;
		// Official instance enables ordinary glass the moment the alarm starts.
		if (AlarmCarGlowIsOrdinaryCarGlass(path)) {
			void* parentCar = EntFromHandle(parentHandle);
			const int carHandle = parentCar ? CampaignOutlineHandle(parentCar) : 0;
			const int owned = AlarmCarGlowOwnedSlotForCar(carHandle ? carHandle : parentHandle);
			if (owned >= 0) AlarmCarGlowDropSlot(owned);
			continue;
		}
		if (!AlarmCarGlowIsAlarmGlass(path)) continue;
		void* car = EntFromHandle(parentHandle);
		const int carIdx = EntIndexFromHandle(parentHandle);
		if (!car || carIdx <= 0 || EntClientClass(carIdx) != CampaignOutlineCarClass()) continue;
		const int handle = CampaignOutlineHandle(car);
		if (!handle) continue;
		const int glassHandle = CampaignOutlineHandle(glass);
		int freeIdx = -1;
		bool owned = false;
		for (int i = 0; i < kAlarmCarCap; ++i) {
			if (g_alarmCarSlots[i].handle == handle) { owned = true; break; }
			if (!g_alarmCarSlots[i].handle && freeIdx < 0) freeIdx = i;
		}
		if (owned || freeIdx < 0) continue;
		if (!CampaignOutlineAcquire(g_alarmCarSlots[freeIdx], car, handle, kAlarmCarKind, color, range))
			continue;
		g_alarmCarGlassHandle[freeIdx] = glassHandle;
		++g_alarmCarOwned;
	}
}


static void SupplyScanHudPaint() {
	const bool preview = HudMenuPage(kMenuPageSupplyScanHud)
		|| HudLayoutPeer(g_optSupplyScanHud, kMenuPageSupplyScanHud);
	const bool live = g_supplyScanHudLive;
	if (!preview && !live) return;
	if (!MenuEnsureSurf()) return;
	ClampSupplyScanHud();
	constexpr int kSupplyScanHudMaxRows = 12;
	struct Row { int kind; int count; };
	Row rows[kSupplyScanHudMaxRows]{};
	int shown = 0;
	int hidden = 0;
	int total = 0;
	if (live) {
		for (int kind = 0; kind < kSupplyScanKindCount; ++kind) total += g_supplyScanHudCount[kind];
		for (int kind = 0; kind < kSupplyScanKindCount && shown < kSupplyScanHudMaxRows; ++kind) {
			if (!g_supplyScanHudCount[kind]) continue;
			rows[shown++] = { kind, (int)g_supplyScanHudCount[kind] };
		}
		hidden = g_supplyScanHudKinds - shown;
	} else {
		rows[0] = { 0, 2 };
		rows[1] = { 7, 1 };
		rows[2] = { 2, 4 };
		shown = 3;
		total = 7;
	}
	if (shown <= 0) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 640 || sh < 400) return;
	const int sc = g_supplyScanHudScale;
	const int tall = HudScalePx(g_supplyScanHudFont, sc);
	const unsigned long font = SurfAcquireVguiFont(tall, 700, kFontFlagAntiAlias | kFontFlagDropShadow);
	if (!font) return;
	wchar_t header[64]{};
	swprintf_s(header, UiText(UiId::SupplyScanHudHeader, L"本次扫描  %d"), total);
	struct IconGeom { unsigned label; int w; int h; };
	IconGeom icons[kSupplyScanHudMaxRows]{};
	int iconColW = 0;
	int iconMaxH = 0;
	for (int i = 0; i < shown; ++i) {
		icons[i].label = SupplyScanIconLabel(rows[i].kind);
		if (!icons[i].label
			|| !skeeto_nav::SupplyIconSize(icons[i].label, sw, sh, (float)sc, &icons[i].w, &icons[i].h)) {
			icons[i].w = HudScalePx(18, sc);
			icons[i].h = HudScalePx(12, sc);
		}
		if (icons[i].w < 1) icons[i].w = 1;
		if (icons[i].h < 1) icons[i].h = 1;
		if (icons[i].w > iconColW) iconColW = icons[i].w;
		if (icons[i].h > iconMaxH) iconMaxH = icons[i].h;
	}
	const int gap = HudScalePx(10, sc);
	const int rowH = (iconMaxH > tall ? iconMaxH : tall) + HudScalePx(6, sc);
	int nameW = SurfTextWFont(font, header);
	wchar_t counts[kSupplyScanHudMaxRows][8]{};
	for (int i = 0; i < shown; ++i) {
		const wchar_t* name = UiText(kSupplyScanKinds[rows[i].kind].nameId, kSupplyScanKinds[rows[i].kind].name);
		const int w = SurfTextWFont(font, name);
		if (w > nameW) nameW = w;
		swprintf_s(counts[i], L"%d", rows[i].count);
		const int cw = SurfTextWFont(font, counts[i]);
		if (cw + HudScalePx(36, sc) > nameW) nameW = cw + HudScalePx(36, sc);
	}
	wchar_t more[32]{};
	if (hidden > 0) {
		swprintf_s(more, UiText(UiId::SupplyScanHudMore, L"还有 %d 种"), hidden);
		const int w = SurfTextWFont(font, more);
		if (w > nameW) nameW = w;
	}
	const int pad = HudScalePx(12, sc);
	const int textX = pad + iconColW + gap;
	int panelW = pad + textX + nameW + HudScalePx(28, sc);
	int panelH = pad * 2 + tall + HudScalePx(8, sc) + rowH * shown + (hidden > 0 ? tall + HudScalePx(4, sc) : 0);
	if (panelW < 64) panelW = 64;
	if (panelH < 32) panelH = 32;
	if (panelW > sw) panelW = sw;
	if (panelH > sh) panelH = sh;
	int x = 0, y = 0;
	HudFinalizePos(&g_supplyScanHudAbs, &g_supplyScanHudOffX, &g_supplyScanHudOffY,
		g_supplyScanHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(126, 214, 228);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	HudTopAccent(x, y, panelW, accent, 2);
	HudCornerBrackets(x, y, panelW, panelH, HudScalePx(9, sc), accent, 170);
	SurfColor(126, 214, 228, 210);
	SurfFill(x, y + 2, x + HudScalePx(3, sc), y + panelH - 2);
	SurfTextAt(font, x + pad, y + pad, accent, header);
	int rowY = y + pad + tall + HudScalePx(6, sc);
	for (int i = 0; i < shown; ++i) {
		SurfColor(255, 255, 255, 16);
		SurfFill(x + pad, rowY, x + panelW - pad, rowY + rowH - HudScalePx(4, sc));
		rowY += rowH;
	}
	SurfFillFlush();
	SurfDrawColorInvalidate();
	rowY = y + pad + tall + HudScalePx(6, sc);
	for (int i = 0; i < shown; ++i) {
		const int ix = x + pad + (iconColW - icons[i].w) / 2;
		const int iy = rowY + (rowH - icons[i].h) / 2;
		if (!icons[i].label
			|| !skeeto_nav::DrawSupplyIcon(icons[i].label, ix, iy, icons[i].w, icons[i].h)) {
			SurfColor(126, 214, 228, 80);
			SurfFill(ix, iy, ix + icons[i].w, iy + icons[i].h);
		}
		rowY += rowH;
	}
	SurfFillFlush();
	SurfClearTexture();
	SurfDrawColorInvalidate();
	rowY = y + pad + tall + HudScalePx(6, sc);
	const int nameColX = x + textX;
	for (int i = 0; i < shown; ++i) {
		const wchar_t* name = UiText(kSupplyScanKinds[rows[i].kind].nameId, kSupplyScanKinds[rows[i].kind].name);
		const int textY = rowY + (rowH - tall) / 2;
		SurfTextAt(font, nameColX, textY, RGB(236, 244, 246), name);
		const int cw = SurfTextWFont(font, counts[i]);
		SurfTextAt(font, x + panelW - pad - cw, textY, accent, counts[i]);
		rowY += rowH;
	}
	if (hidden > 0)
		SurfTextAt(font, x + pad, rowY, RGB(180, 198, 206), more);
}

static bool TryCiHitTrace(const float* impact) {
	if (!impact || !g_trace || !g_entlist || !g_engine || !EngInGame())
		return false;
	// Dissolve reuses the same MASK_SHOT eye→impact path as CI hit feedback.
	// Do not require HitModeCi — dissolve must work with hit-feedback off.
	const bool wantHit = HitModeCiAllowed();
	const bool wantDiss = DissCiWanted();
	if (!wantHit && !wantDiss)
		return false;

	DWORD now = GetTickCount();
	if (now - g_lastCiTraceAt < kCiTraceMinIntervalMs)
		return false;
	g_lastCiTraceAt = now;

	float eye[3]{};
	if (!LocalEyePos(eye)) return false;

	float dx = impact[0] - eye[0], dy = impact[1] - eye[1], dz = impact[2] - eye[2];
	float len2 = dx * dx + dy * dy + dz * dz;
	if (len2 < 1.f) return false;
	float inv = 2.f / sqrtf(len2);
	float endx = impact[0] + dx * inv, endy = impact[1] + dy * inv, endz = impact[2] + dz * inv;

	float end[3] = { endx, endy, endz };
	int local = EngLocal();
	void* skip = (local > 0) ? EntGet(local) : nullptr;
	TraceResultPod tr{};
	if (!EngTraceLine(eye, end, kMaskShot, skip, &tr))
		return false;

	if (!tr.ent) return false;
	int idx = EntIndexOf(tr.ent);
	if (idx <= 0) return false;

	const char* cn = EntNetClassName(idx);
	if (!IsCommonInfectedClass(cn))
		return false;

	if (wantDiss)
		DissCiHurtNote(idx, tr.ent);

	// Witch hit+dmg owned by checkpoint damage when the field resolved.
	const bool isWitch = IsWitchClass(cn);
	if (isWitch)
		g_ckptWitchCachedId = idx;
	const bool fireHit = wantHit && !(isWitch && g_offCheckpointDamageToWitch >= 0);

	if (fireHit && g_commonHitLogLeft > 0) {
		--g_commonHitLogLeft;
		Log("common-hit ent=%d hg=%d (trace)", idx, tr.hitgroup);
	}
	return fireHit; // false when dissolve-only / witch-ckpt: caller skips QueueHitFeedback
}

static void RunDeferredCiTrace() {
	if (!g_pendingCiImpactScan) return;
	g_pendingCiImpactScan = false;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn())
		return;
	const bool wantHit = g_hitDetectArmed.load() && HitModeCiAllowed();
	const bool wantDiss = DissCiWanted();
	if (!wantHit && !wantDiss)
		return;
	// Kill feedback suppresses hit FX for 400ms. Dissolve still needs the kill-shot Trace
	// so a one-pellet headshot can DissCiHurtNote the corpse.
	const bool suppressed = GetTickCount() < g_suppressCommonHitUntil;
	if (suppressed && !wantDiss)
		return;
	if (!TryCiHitTrace(g_ciTracePos))
		return;
	if (wantHit && !suppressed)
		QueueHitFeedback();
}

enum { kFxJobMax = 24 };
struct FxJob {
	uint8_t kind; // 1 = ApplyDlcFx, 2 = FireFX
	bool throttle;
	bool isKill; // FF heavy-hit style is not a kill.
	unsigned epoch;
	DWORD overlayMs;
	float x, y, z;
	DlcFx fx;
	char fireName[48];
};
// Producer fills one fixed buffer while Paint owns the other. No large stack
// array or whole-batch memcpy; the existing CS only protects publication.
static FxJob g_fxJobs[2][kFxJobMax];
static int g_fxWriteBuffer = 0;
static int g_fxJobN = 0;
static std::atomic_bool g_fxJobsPending{false};
static thread_local bool g_inFxPump = false;

static void ClearFeedbackQueuesOnMapBoundary() {
	// Jobs contain old-map entity indices/origins. Drop them atomically instead of
	// letting the first Paint of the new chapter dispatch stale FX or damage work.
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	g_feedbackQueueEpoch.fetch_add(1, std::memory_order_relaxed);
	g_lastLocalGunImpactAt = 0;
	g_fxJobN = 0;
	g_hpDropN = 0;
	g_damageEventCount = 0;
	g_fxJobsPending.store(false, std::memory_order_release);
	g_hpDropsPending.store(false, std::memory_order_release);
	g_damageEventsPending.store(false, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
	LocalPlayResetHpLives();
	g_pendingCiImpactScan = false;
	g_pendingCommonHit = false;
	g_pendingCommonHitAt = 0;
	CheckpointDmgReset();
	g_ckptWitchCachedId = 0;
	g_ckptTankCachedId = 0;
	g_elimCkptHaveSample = false;
	DamageSourceHudClear();
	FriendlyFireHudClear();
	SiAggroHudClear();
	WitchRageHudClear();
	WitchHpHudClear();
	BossDmgBoardClear();
	IgniteHudClear();
	if (g_overlayClearAt)
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
}

// Pause toggle edge (Paint thread). Both directions drop queued work so stale hit/damage
// jobs never replay after the switch. Elimination baseline (g_elimCkptHaveSample) is kept.
// Drops queued hit/damage feedback and any live screen overlay. Paint thread only.
static void DiscardFeedbackWork() {
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	g_feedbackQueueEpoch.fetch_add(1, std::memory_order_relaxed);
	g_fxJobN = 0;
	g_hpDropN = 0;
	g_damageEventCount = 0;
	g_fxJobsPending.store(false, std::memory_order_release);
	g_hpDropsPending.store(false, std::memory_order_release);
	g_damageEventsPending.store(false, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
	g_pendingCiImpactScan = false;
	g_pendingCommonHit = false;
	g_pendingCommonHitAt = 0;
	if (g_overlayClearAt) ClearHitOverlay();
}

static void PauseSamplingEdgePump() {
	static bool s_applied = false;
	if (s_applied == g_optPauseSampling) return;
	s_applied = g_optPauseSampling;
	DiscardFeedbackWork();
	CheckpointDmgReset();
	DamageSourceHudClear();
	FriendlyFireHudClear();
	SiAggroHudClear();
	WitchRageHudClear();
	WitchHpHudClear();
	BossDmgBoardClear();
	IgniteHudClear();
	TeamHudResetRuntimeState();
	Log("hud pause sampling: %s", s_applied ? "paused" : "resumed");
}

static void EnqueueFxJob(const FxJob& job) {
	if (g_optPauseSampling) return;
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	if (job.epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed) || g_fxJobN >= kFxJobMax) {
		LeaveCriticalSection(&g_fxHpCs);
		return;
	}
	g_fxJobs[g_fxWriteBuffer][g_fxJobN++] = job;
	g_fxJobsPending.store(true, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
}

static void DrainFxQueue() {
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	int n = g_fxJobN;
	if (n <= 0) {
		g_fxJobsPending.store(false, std::memory_order_release);
		LeaveCriticalSection(&g_fxHpCs);
		return;
	}
	if (n > kFxJobMax)
		n = kFxJobMax;
	const FxJob* tmp = g_fxJobs[g_fxWriteBuffer];
	g_fxWriteBuffer ^= 1;
	g_fxJobN = 0;
	g_fxJobsPending.store(false, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
	int bestKill = -1;
	for (int i = 0; i < n; ++i) {
		if (tmp[i].kind == 1 && tmp[i].isKill
			&& (bestKill < 0 || tmp[i].fx.priority >= tmp[bestKill].fx.priority))
			bestKill = i;
	}
	for (int i = 0; i < n; ++i) {
		if (tmp[i].epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) break;
		if (tmp[i].kind == 1)
			ApplyDlcFx(&tmp[i].fx, tmp[i].throttle, tmp[i].x, tmp[i].y, tmp[i].z,
				tmp[i].overlayMs, tmp[i].isKill, !tmp[i].isKill || i == bestKill);
		else if (tmp[i].kind == 2)
			FireFX(tmp[i].fireName, tmp[i].x, tmp[i].y, tmp[i].z);
	}
}

// Game-thread pump: CI TraceRay + delayed hit FX + overlay clear.
// Called from EngineVGui::Paint AFTER the original engine Paint.
// Never call this from the Sleep worker.
static void PumpGameThreadFeedback() {
	if (g_inFxPump) return; // Engine commands may reenter; never recycle an active batch.
	if (!g_run.load(std::memory_order_relaxed))
		return;
	if (g_optPauseSampling) {
		if (g_fxJobsPending.load(std::memory_order_acquire) || g_hpDropsPending.load(std::memory_order_acquire)
			|| DamageEventQueuePending() || g_pendingCiImpactScan || g_pendingCommonHit || g_overlayClearAt)
			DiscardFeedbackWork();
		return;
	}
	const bool fxPending = g_fxJobsPending.load(std::memory_order_acquire);
	const bool hpPending = g_hpDropsPending.load(std::memory_order_acquire);
	const bool damageEventPending = DamageEventQueuePending();
	if (!fxPending && !hpPending && !damageEventPending && !g_pendingCiImpactScan && !g_pendingCommonHit
		&& !g_overlayClearAt)
		return;
	CrashMark(kBcHit);
	static bool s_pumpLogged = false;
	if (!s_pumpLogged) {
		s_pumpLogged = true;
		Log("ci-fx pump on EngineVGui::Paint (not worker/FSN)");
	}
	if (!SkeetoFeaturesOn()) {
		// Global disable must not leave queued work making this pump hot forever.
		if (fxPending) DrainFxQueue();
		if (hpPending) DrainHpDropQueue();
		if (damageEventPending) DrainDamageEventQueue();
		g_pendingCiImpactScan = false;
		g_pendingCommonHit = false;
		g_pendingCommonHitAt = 0;
		if (g_overlayClearAt) ClearHitOverlay();
		return;
	}
	{
		struct PumpScope {
			PumpScope() { g_inFxPump = true; }
			~PumpScope() { g_inFxPump = false; }
		} scope;
		if (fxPending) DrainFxQueue();
		if (hpPending) DrainHpDropQueue();
		if (damageEventPending) DrainDamageEventQueue();
		RunDeferredCiTrace();
		FlushPendingCommonHit();
	}
	DWORD now = GetTickCount();
	PumpFeedbackOverlaySequence(now);
	if (g_overlayClearAt && (LONG)(now - g_overlayClearAt) >= 0)
		ClearHitOverlay();
}

void AngleVectors(float pitch, float yaw, float* forward) {
	const float deg = 0.01745329251f;
	float p = pitch * deg, y = yaw * deg;
	float cp = cosf(p), sp = sinf(p), cy = cosf(y), sy = sinf(y);
	forward[0] = cp * cy;
	forward[1] = cp * sy;
	forward[2] = -sp;
}

// No Trace: only test the damaged object's direction against the Paint view.
// All HP candidates share one eye/angle sample; gun and melee keep their ranges.
static bool HpAimHitConfirm(void* ent, float maxDist, float minDot, HpAimCache& cache) {
	if (!cache.attempted) {
		cache.attempted = true;
		if (!LocalEyePos(cache.eye)) return false;
		float angles[3]{};
		EngGetViewAngles(angles);
		AngleVectors(angles[0], angles[1], cache.forward);
		cache.valid = true;
	}
	if (!cache.valid) return false;
	const float* o = (const float*)((const uint8_t*)ent + g_offOrigin);
	const float dx = o[0] - cache.eye[0], dy = o[1] - cache.eye[1], dz = o[2] + 40.f - cache.eye[2];
	const float len = sqrtf(dx * dx + dy * dy + dz * dz);
	if (!std::isfinite(len) || len < 1.f || len > maxDist) return false;
	const float dot = (dx * cache.forward[0] + dy * cache.forward[1] + dz * cache.forward[2]) / len;
	return std::isfinite(dot) && dot >= minDot;
}

bool CkptZombieKillsReady() {
	return g_offCkptZombieKills >= 0 && g_offCkptZombieKills <= 0x4000;
}

static bool CkptReadIntField(void* e, int off, int* out) {
	if (!e || !out || off < 0 || off > 0x4000) return false;
	int* p = (int*)((uint8_t*)e + off);
	if (!PtrCommitted(p)) return false;
	*out = *p;
	return *out >= 0 && *out <= 1000000;
}

bool CkptReadZombieKills(void* e, int out[kCkptZkN]) {
	if (!CkptZombieKillsReady() || !e || !out) return false;
	for (int i = 0; i < kCkptZkN; ++i) {
		int* p = (int*)((uint8_t*)e + g_offCkptZombieKills + i * 4);
		if (!PtrCommitted(p)) return false;
		out[i] = *p;
		if (out[i] < 0 || out[i] > 1000000) return false;
	}
	return true;
}

void ChapStatsApplyCheckpointFields(ChapStatsRec& record, void* e) {
	int v = 0;
	// Headshot count: take max(event, field). Field alone is often 0 mid-chapter.
	if (CkptReadIntField(e, g_offCkptHeadshots, &v) && v > record.st[kCsHs])
		record.st[kCsHs] = v;
	if (CkptReadIntField(e, g_offCkptIncaps, &v)) record.st[kCsIncap] = v;
	if (CkptReadIntField(e, g_offCkptDeaths, &v)) record.st[kCsDeath] = v;
	if (CkptReadIntField(e, g_offCkptReviveOther, &v)) record.st[kCsRevive] = v;
	// Accuracy RecvProps resolve but stay 0 client-side for the whole chapter.
	if (CkptReadIntField(e, g_offCheckpointDamageToTank, &v)) record.st[kCsTankDmg] = v;
	if (CkptReadIntField(e, g_offCheckpointDamageToWitch, &v)) record.st[kCsWitchDmg] = v;
}

// Paint: local m_checkpointZombieKills deltas drive elim CI/SI/Witch/Tank counts.
static void ElimCkptPaintPump() {
	if (!g_optElim || !CkptZombieKillsReady()) {
		g_elimCkptHaveSample = false;
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !FeedbackLocalSurvivorActive() || !g_engine || !EngInGame()) {
		g_elimCkptHaveSample = false;
		return;
	}
	const int local = g_dbgLocalEnt.load(std::memory_order_relaxed);
	if (local <= 0) { g_elimCkptHaveSample = false; return; }
	void* me = EntGet(local);
	if (!EntReadable(me)) { g_elimCkptHaveSample = false; return; }
	int zk[kCkptZkN]{};
	if (!CkptReadZombieKills(me, zk)) return;
	if (!g_elimCkptHaveSample) {
		memcpy(g_elimCkptZk, zk, sizeof(zk));
		g_elimCkptHaveSample = true;
		return;
	}
	bool changed = false;
	for (int i = 0; i < kCkptZkN; ++i) {
		if (zk[i] < g_elimCkptZk[i]) {
			// Chapter/checkpoint reset: resync without crediting.
			memcpy(g_elimCkptZk, zk, sizeof(zk));
			return;
		}
		if (zk[i] == g_elimCkptZk[i]) continue;
		const int d = zk[i] - g_elimCkptZk[i];
		g_elimCkptZk[i] = zk[i];
		changed = true;
		if (i == 0) g_elimCi.fetch_add(d, std::memory_order_relaxed);
		else if (i >= 1 && i <= 6) g_elimSi.fetch_add(d, std::memory_order_relaxed);
		else if (i == 7) {
			g_elimWitch.fetch_add(d, std::memory_order_relaxed);
			g_elimSi.fetch_add(d, std::memory_order_relaxed);
		} else if (i == 8) g_elimTank.fetch_add(d, std::memory_order_relaxed);
	}
	if (changed) ElimPersistMarkChanged();
}

static void CheckpointDmgReset() {
	g_ckptDmgTankLast = -1;
	g_ckptDmgWitchLast = -1;
	g_ckptDmgHaveSample = false;
}

static bool CheckpointDmgWanted() {
	if (g_offCheckpointDamageToTank < 0 && g_offCheckpointDamageToWitch < 0)
		return false;
	return HitModeSiAllowed() || HitModeCiAllowed() || g_optClientDmgNum;
}

static bool CheckpointTankReadPos(int id, void** outEnt, float* outPos) {
	if (id <= 0 || id > 32) return false;
	if (!g_entlist || g_offTeam < 0 || g_offZombieClass < 0 || g_offLifeState < 0
		|| g_offOrigin < 0 || g_offOrigin > 0x4000)
		return false;
	void* e = EntGet(id);
	if (!EntReadable(e) || !EntNetworkable(id)) return false;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
	const uint8_t* life = (const uint8_t*)e + g_offLifeState;
	if (!PtrCommitted(team) || !PtrCommitted(zc) || !PtrCommitted(life)) return false;
	if (*team != 3 || *zc != 8 || *life != 0) return false;
	const float* o = (const float*)((const uint8_t*)e + g_offOrigin);
	if (!PtrCommitted(o)) return false;
	if (outEnt) *outEnt = e;
	if (outPos) { outPos[0] = o[0]; outPos[1] = o[1]; outPos[2] = o[2]; }
	return true;
}

// Checkpoint totals do not name which Tank was hit. With several alive: HP-bar
// lock → recent nearby impact → aim cone (min score) → prior cache. Never the
// lowest entity index just because it appears first.
static int CheckpointFindAliveTank(void** outEnt, float* outPos) {
	if (outEnt) *outEnt = nullptr;
	int ids[8]{};
	void* ents[8]{};
	float poss[8][3]{};
	int n = 0;
	for (int i = 1; i <= 32 && n < 8; ++i) {
		if (!CheckpointTankReadPos(i, &ents[n], poss[n])) continue;
		ids[n++] = i;
	}
	if (n <= 0) {
		g_ckptTankCachedId = 0;
		return 0;
	}
	int pick = 0;
	if (n > 1) {
		bool chose = false;
		auto tryId = [&](int want) {
			if (want <= 0 || chose) return;
			for (int i = 0; i < n; ++i) {
				if (ids[i] != want) continue;
				pick = i;
				chose = true;
				return;
			}
		};
		// Visible SI HP bar first (what the player is watching), then combat lock.
		if (g_hpTrackEnt > 0 && g_hpTrackZc == 8 && g_hpTrackUntil
			&& (LONG)(GetTickCount() - g_hpTrackUntil) < 0)
			tryId(g_hpTrackEnt);
		tryId(g_hpLocalSiEnt);
		if (!chose && g_haveImpactPos) {
			const DWORD gunAt = g_lastLocalGunImpactAt.load(std::memory_order_relaxed);
			const DWORD nowImp = GetTickCount();
			if (gunAt && nowImp - gunAt < 500u) {
				constexpr float kMaxDist2 = 180.f * 180.f;
				float best = kMaxDist2;
				for (int i = 0; i < n; ++i) {
					const float dx = poss[i][0] - g_lastImpactPos[0];
					const float dy = poss[i][1] - g_lastImpactPos[1];
					const float dz = poss[i][2] + 40.f - g_lastImpactPos[2];
					const float d2 = dx * dx + dy * dy + dz * dz;
					if (d2 < best) { best = d2; pick = i; chose = true; }
				}
			}
		}
		if (!chose) {
			float eye[3]{};
			float forward[3]{};
			// ~35° cone — do not force-pick a Tank behind / beside the crosshair.
			float bestScore = 0.82f;
			if (LocalEyePos(eye)) {
				float angles[3]{};
				EngGetViewAngles(angles);
				AngleVectors(angles[0], angles[1], forward);
				for (int i = 0; i < n; ++i) {
					const float dx = poss[i][0] - eye[0];
					const float dy = poss[i][1] - eye[1];
					const float dz = poss[i][2] + 40.f - eye[2];
					const float len = sqrtf(dx * dx + dy * dy + dz * dz);
					if (len <= 1.f) continue;
					const float score = (dx * forward[0] + dy * forward[1] + dz * forward[2]) / len;
					if (score > bestScore) {
						bestScore = score;
						pick = i;
						chose = true;
					}
				}
			}
		}
		if (!chose)
			tryId(g_ckptTankCachedId);
		if (!chose) pick = 0;
	}
	g_ckptTankCachedId = ids[pick];
	if (outEnt) *outEnt = ents[pick];
	if (outPos) {
		outPos[0] = poss[pick][0];
		outPos[1] = poss[pick][1];
		outPos[2] = poss[pick][2];
	}
	return ids[pick];
}

// O(1)/O(8): cached Trace id, then g_witchId slots. Never scan EntHighestIndex here.
static bool CheckpointWitchReadPos(int id, void** outEnt, float* outPos) {
	if (id <= 0 || id >= 2048) return false;
	if (!IsWitchClass(EntNetClassName(id))) return false;
	void* e = EntGet(id);
	if (!EntReadable(e)) return false;
	if (g_offLifeStateCommon >= 0 && g_offLifeStateCommon <= 0x4000) {
		const uint8_t* life = (const uint8_t*)e + g_offLifeStateCommon;
		if (!PtrCommitted(life) || *life != 0) return false;
	}
	const int orgOff = (g_offOriginCommon >= 0 && g_offOriginCommon <= 0x4000)
		? g_offOriginCommon : g_offOrigin;
	if (orgOff < 0 || orgOff > 0x4000) return false;
	const float* o = (const float*)((const uint8_t*)e + orgOff);
	if (!PtrCommitted(o)) return false;
	if (outEnt) *outEnt = e;
	if (outPos) { outPos[0] = o[0]; outPos[1] = o[1]; outPos[2] = o[2]; }
	return true;
}

static int CheckpointFindWitchTarget(void** outEnt, float* outPos) {
	if (outEnt) *outEnt = nullptr;
	if (!g_entlist) return 0;

	if (CheckpointWitchReadPos(g_ckptWitchCachedId, outEnt, outPos))
		return g_ckptWitchCachedId;

	float eye[3]{};
	float forward[3]{};
	const bool haveAim = LocalEyePos(eye);
	if (haveAim) {
		float angles[3]{};
		EngGetViewAngles(angles);
		AngleVectors(angles[0], angles[1], forward);
	}

	int bestId = 0;
	void* bestE = nullptr;
	float bestPos[3]{};
	float bestScore = -1e30f;
	for (int i = 0; i < 8; ++i) {
		const int id = g_witchId[i];
		void* e = nullptr;
		float pos[3]{};
		if (!CheckpointWitchReadPos(id, &e, pos)) continue;
		float score = 0.f;
		if (haveAim) {
			const float dx = pos[0] - eye[0], dy = pos[1] - eye[1], dz = pos[2] + 40.f - eye[2];
			const float len = sqrtf(dx * dx + dy * dy + dz * dz);
			if (len > 1.f)
				score = (dx * forward[0] + dy * forward[1] + dz * forward[2]) / len;
		}
		if (!bestId || score > bestScore) {
			bestId = id;
			bestE = e;
			bestPos[0] = pos[0]; bestPos[1] = pos[1]; bestPos[2] = pos[2];
			bestScore = score;
		}
	}
	if (!bestId) {
		g_ckptWitchCachedId = 0;
		return 0;
	}
	g_ckptWitchCachedId = bestId;
	if (outEnt) *outEnt = bestE;
	if (outPos) { outPos[0] = bestPos[0]; outPos[1] = bestPos[1]; outPos[2] = bestPos[2]; }
	return bestId;
}

// Paint / game thread. O(1) when options off; two int reads on local survivor when on.
// Positive local deltas drive Tank/Witch hit FX and damage numbers (own hits only).
static void CheckpointDmgPaintPump() {
	if (!CheckpointDmgWanted()) {
		if (g_ckptDmgHaveSample) CheckpointDmgReset();
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !FeedbackLocalSurvivorActive() || !g_engine || !EngInGame()) {
		if (g_ckptDmgHaveSample) CheckpointDmgReset();
		return;
	}
	const int local = g_dbgLocalEnt.load(std::memory_order_relaxed);
	if (local <= 0) { CheckpointDmgReset(); return; }
	void* me = EntGet(local);
	if (!EntReadable(me)) { CheckpointDmgReset(); return; }

	int tankDmg = -1, witchDmg = -1;
	if (g_offCheckpointDamageToTank >= 0 && g_offCheckpointDamageToTank <= 0x4000) {
		int* p = (int*)((uint8_t*)me + g_offCheckpointDamageToTank);
		if (!PtrCommitted(p)) return;
		tankDmg = *p;
		if (tankDmg < 0 || tankDmg > 1000000) return;
	}
	if (g_offCheckpointDamageToWitch >= 0 && g_offCheckpointDamageToWitch <= 0x4000) {
		int* p = (int*)((uint8_t*)me + g_offCheckpointDamageToWitch);
		if (!PtrCommitted(p)) return;
		witchDmg = *p;
		if (witchDmg < 0 || witchDmg > 1000000) return;
	}

	if (!g_ckptDmgHaveSample) {
		g_ckptDmgTankLast = tankDmg;
		g_ckptDmgWitchLast = witchDmg;
		g_ckptDmgHaveSample = true;
		return;
	}
	// Reuse the HP-attribution timestamps: bullet_impact and melee/chainsaw
	// sampling, never weapon_fire. Only gate Hit FX; always advance totals below.
	bool bossHitAllowed = true;
	if (g_optBossHitActiveOnly && (HitModeSiAllowed() || HitModeCiAllowed())) {
		const DWORD now = GetTickCount();
		const DWORD gunAt = g_lastLocalGunImpactAt.load(std::memory_order_relaxed);
		const DWORD meleeUntil = g_meleeAttackUntil.load(std::memory_order_relaxed);
		bossHitAllowed = (gunAt && now - gunAt < 180u)
			|| (meleeUntil && (LONG)(meleeUntil - now) >= 0);
	}

	if (tankDmg >= 0 && g_ckptDmgTankLast >= 0 && tankDmg > g_ckptDmgTankLast) {
		const int delta = tankDmg - g_ckptDmgTankLast;
		void* tankEnt = nullptr;
		float pos[3]{};
		const int tankId = CheckpointFindAliveTank(&tankEnt, pos);
		if (tankId > 0) {
			if (g_optClientDmgNum)
				ClientUxDmgOnSi(tankEnt, tankId, delta);
			if (bossHitAllowed && (HitModeSiAllowed() || HitModeCiAllowed()))
				FeedbackSiHit(pos[0], pos[1], pos[2] + 40.f);
			if (g_hitDetectLogLeft > 0) {
				--g_hitDetectLogLeft;
				Log("ckpt-tank dmg=%d id=%d total=%d hit_allowed=%d active_only=%d",
					delta, tankId, tankDmg, bossHitAllowed ? 1 : 0, g_optBossHitActiveOnly ? 1 : 0);
			}
		}
	}
	if (witchDmg >= 0 && g_ckptDmgWitchLast >= 0 && witchDmg > g_ckptDmgWitchLast) {
		const int delta = witchDmg - g_ckptDmgWitchLast;
		void* witchEnt = nullptr;
		float pos[3]{};
		const int witchId = CheckpointFindWitchTarget(&witchEnt, pos);
		if (witchId > 0) {
			ClientUxDmgOnWitchEnt(witchId, pos, delta);
			if (bossHitAllowed && (HitModeSiAllowed() || HitModeCiAllowed()))
				FeedbackCi("hit", true, false, true, pos[0], pos[1], pos[2] + 40.f);
			if (g_hitDetectLogLeft > 0) {
				--g_hitDetectLogLeft;
				Log("ckpt-witch dmg=%d id=%d total=%d hit_allowed=%d active_only=%d",
					delta, witchId, witchDmg, bossHitAllowed ? 1 : 0, g_optBossHitActiveOnly ? 1 : 0);
			}
		} else {
			// No cached Witch id: place FX at recent local impact or eye. Never scan entlist.
			float posFb[3]{};
			bool havePos = false;
			if (g_haveImpactPos) {
				posFb[0] = g_lastImpactPos[0];
				posFb[1] = g_lastImpactPos[1];
				posFb[2] = g_lastImpactPos[2];
				havePos = true;
			} else if (LocalEyePos(posFb)) {
				posFb[2] += 8.f;
				havePos = true;
			}
			if (havePos) {
				ClientUxDmgOnWitchEnt(0, posFb, delta);
				if (bossHitAllowed && (HitModeSiAllowed() || HitModeCiAllowed()))
					FeedbackCi("hit", true, false, true, posFb[0], posFb[1], posFb[2] + 40.f);
			}
		}
	}

	// Chapter/reset can drop totals; resync without firing.
	if (tankDmg >= 0) g_ckptDmgTankLast = tankDmg;
	if (witchDmg >= 0) g_ckptDmgWitchLast = witchDmg;
}

// SI hit, world HP bar and damage numbers share this attributed HP update.
static void OnSiHealthDecreased(void* ent, int objectId, int oldHp, int newHp, bool gun, HpAimCache& aim) {
	if (objectId <= 0 || objectId > 64) return;
	if (!EntReadable(ent) || g_offOrigin < 0 || g_offOrigin > 0x4000) return;
	if (!PtrCommitted((uint8_t*)ent + g_offOrigin)) return;
	// Gun follow-ups still require the cheap cone; a bar lock is not ownership.
	if (gun && !HpAimHitConfirm(ent, 5000.f, 0.93f, aim)) return;
	const DWORD now = GetTickCount();
	const int dmgAmt = oldHp - newHp;
	auto showBar = [&]() {
		if (!g_optClientInfectedHp) return;
		PlayerInfo pi{};
		const int uid = EngPlayerInfo(objectId, &pi) && pi.userid > 0 ? pi.userid : 0;
		LocalPlayNotifySiHp(ent, objectId, newHp, uid);
	};
	const bool locked = g_hpLocalSiEnt == objectId && g_hpLocalSiEntity == ent
		&& g_hpLocalSiGeneration == g_hpEntityGeneration[objectId].load(std::memory_order_relaxed)
		&& g_hpLocalSiUntil && (LONG)(g_hpLocalSiUntil - now) >= 0;
	if (!locked) {
		if (now - g_lastHitFeedbackAt < 70 && !g_optClientDmgNum) return;
		if (!gun && !HpAimHitConfirm(ent, 110.f, 0.90f, aim)) return;
		if (g_optClientInfectedHp)
			LocalPlayMarkLocalSi(objectId, ent, g_hpEntityGeneration[objectId].load(std::memory_order_relaxed));
	}
	WorldNoticeTrackAirborneEntity(ent, objectId);
	showBar(); // Notification alone never renews the lock.
	int zc = 0;
	if (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
		const int* pzc = (const int*)((const uint8_t*)ent + g_offZombieClass);
		if (PtrCommitted(pzc)) zc = *pzc;
	}
	// Tank hit+dmg owned by local m_checkpointDamageToTank when available.
	const bool tankCkpt = (zc == 8 && g_offCheckpointDamageToTank >= 0);
	if (!tankCkpt) {
		ClientUxDmgOnSi(ent, objectId, dmgAmt, newHp);
		if (HitModeSiAllowed()) {
			const float* o = (const float*)((const uint8_t*)ent + g_offOrigin);
			FeedbackSiHit(o[0], o[1], o[2] + 40.f);
		}
	}
	if (g_hitDetectLogLeft > 0) {
		--g_hitDetectLogLeft;
		Log("si-hit hp id=%d gun=%d locked=%d tankCkpt=%d", objectId, gun ? 1 : 0, locked ? 1 : 0,
			tankCkpt ? 1 : 0);
	}
}

static void DrainHpDropQueue() {
	HpDropJob tmp[kHpDropMax];
	HpAimCache aim{};
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	int n = g_hpDropN;
	if (n <= 0) {
		g_hpDropsPending.store(false, std::memory_order_release);
		LeaveCriticalSection(&g_fxHpCs);
		return;
	}
	if (n > kHpDropMax)
		n = kHpDropMax;
	memcpy(tmp, g_hpDrops, sizeof(HpDropJob) * (size_t)n);
	g_hpDropN = 0;
	g_hpDropsPending.store(false, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
	if (!g_engine || !EngInGame() || !SkeetoFeaturesOn() || !FeedbackLocalSurvivorActive())
		return;
	for (int i = 0; i < n; ++i) {
		const HpDropJob& j = tmp[i];
		if (j.epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) break;
		if ((DWORD)(GetTickCount() - j.sampledAt) > 400u) continue;
		if (j.localEnt != g_dbgLocalEnt.load(std::memory_order_relaxed)) continue;
		if (j.generation != g_hpEntityGeneration[j.objectId].load(std::memory_order_relaxed)) continue;
		if (j.hpSpawn != g_hpLifeSpawn[j.objectId].load(std::memory_order_acquire)) continue;
		void* e = EntGet(j.objectId);
		// Compare with the recv object captured at enqueue, not a second identical
		// lookup at drain. Pointer equality alone cannot prove a spawn serial.
		if (e != j.entity || !EntReadable(e)) continue;
		if (j.team >= 0 && g_offTeam >= 0 && g_offTeam <= 0x4000) {
			int* pt = (int*)((uint8_t*)e + g_offTeam);
			if (!PtrCommitted(pt) || *pt != j.team) continue;
		}
		if (HitModeSiAllowed() || g_optClientInfectedHp || g_optClientDmgNum || WorldNoticeAirborneTrackingWanted())
			OnSiHealthDecreased(e, j.objectId, j.oldHp, j.newHp, j.gun != 0, aim);
	}
}

static bool DamageEventReadTeam(int ent, int* team) {
	if (!team || ent <= 0 || ent > 64 || g_offTeam < 0 || g_offTeam > 0x4000) return false;
	void* player = EntGet(ent);
	if (!EntReadable(player)) return false;
	int* field = (int*)((uint8_t*)player + g_offTeam);
	if (!PtrCommitted(field)) return false;
	*team = *field;
	return true;
}

static void DrainDamageEventQueue(bool allowChapterSettle) {
	if (!allowChapterSettle && g_engine && SkeetoFeaturesOn()
		&& (!EngInGame() || EngDrawingLoading())) return;
	DamageEventRecord events[kDamageEventQueueMax]{};
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	int count = g_damageEventCount;
	if (count > kDamageEventQueueMax) count = kDamageEventQueueMax;
	if (count > 0)
		memcpy(events, g_damageEvents, sizeof(DamageEventRecord) * (size_t)count);
	g_damageEventCount = 0;
	g_damageEventsPending.store(false, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
	if (count <= 0 || !g_engine || !SkeetoFeaturesOn()) return;

	const DWORD now = GetTickCount();
	const int localEnt = EngLocal();
	int localTeam = -1;
	DamageEventReadTeam(localEnt, &localTeam);
	for (int i = 0; i < count; ++i) {
		const DamageEventRecord& event = events[i];
		if (event.epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) continue;
		if ((DWORD)(now - event.sampledAt) > 5000u) continue;
		const int victimEnt = EngPlayerForUserID(event.victimUserId);
		if (victimEnt <= 0 || victimEnt > 64) continue;
		PlayerInfo victimInfo{};
		if (!EngPlayerInfo(victimEnt, &victimInfo) || victimInfo.userid != event.victimUserId) continue;
		int victimTeam = -1;
        if (event.siDeath) {
            if (g_optClientDmgNum) ClientUxDmgConfirmDeath(victimEnt);
            continue;
        }
		DamageEventReadTeam(victimEnt, &victimTeam);

		const int attackerEnt = event.attackerEntId;
		int attackerTeam = -1, attackerUserId = 0;
		PlayerInfo attackerInfo{};
		if (attackerEnt > 0 && attackerEnt <= 64
			&& EngPlayerInfo(attackerEnt, &attackerInfo) && attackerInfo.userid > 0) {
			attackerUserId = attackerInfo.userid;
			DamageEventReadTeam(attackerEnt, &attackerTeam);
		}

		const bool friendlyFire = skeeto_damage::IsFriendlyFireDamage(
			victimEnt, victimTeam, attackerEnt, attackerTeam, event.damage);
		if (friendlyFire && g_chapStatsSettings.enabled) {
			if (attackerUserId > 0) ChapStatsBumpDamage(attackerUserId, event.damage);
			if (victimInfo.userid > 0) ChapStatsBumpTakenDamage(victimInfo.userid, event.damage);
		}
		if (friendlyFire && g_optWorldFriendlyFire && victimEnt == localEnt)
			WorldNoticeSetFriendlyFire(attackerEnt);
		if (friendlyFire && g_optFf && attackerEnt == localEnt
			&& FeedbackLocalSurvivorActive()
			&& FeedbackFriendlyDamageEventAllowed(localEnt, localTeam, victimEnt,
				victimTeam, attackerEnt, event.damage)) {
			float wx = 0.f, wy = 0.f, wz = 0.f;
			void* victim = EntGet(victimEnt);
			if (EntReadable(victim) && g_offOrigin >= 0 && g_offOrigin <= 0x4000
				&& PtrCommitted((uint8_t*)victim + g_offOrigin)) {
				const float* origin = (const float*)((uint8_t*)victim + g_offOrigin);
				if (std::isfinite(origin[0]) && std::isfinite(origin[1]) && std::isfinite(origin[2])) {
					wx = origin[0]; wy = origin[1]; wz = origin[2] + 40.f;
				}
			}
			FeedbackFf(event.damage, wx, wy, wz);
			if (g_hitDetectLogLeft > 0) {
				--g_hitDetectLogLeft;
				Log("ff-event attacker=%d victim=%d/%d damage=%d",
					localEnt, event.victimUserId, victimEnt, event.damage);
			}
		}
		if (g_optDamageSourceHud && skeeto_damage::DamageSourceHudAccepts(
			g_damageSourceHudMode, localEnt, localTeam, victimEnt, victimTeam,
			attackerEnt, attackerTeam, event.damage))
			DamageSourceHudOnEvent(attackerEnt, event.damage);
		if (skeeto_damage::IsLocalFriendlyFireDamage(localEnt, victimEnt, victimTeam,
			attackerEnt, attackerTeam, event.damage) && FeedbackLocalSurvivorActive()) {
			if (g_optWorldFriendlyFireDmgNum) ClientUxDmgOnFriendlyFire(victimEnt, event.damage);
			if (g_optFriendlyFireHud) FriendlyFireHudOnEvent(victimEnt, event.damage);
		}
	}
}

struct FeedbackMeleeSample {
	int localEnt = 0;
	int weaponHandle = 0;
	int weaponKind = TW_None;
	bool prevLmb = false;
};
static FeedbackMeleeSample g_feedbackMeleeSample;

// Only an active survivor's melee swing / held chainsaw opens the window.
// Classify on full weapon-handle changes (including serial), never scan slots.
static void Sample() {
	// fable5/1.4.6: entity Sample must not run on the Sleep worker.
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	const bool needMeleeWindow = NeedHealthProxyWork() || g_optClientInfectedHp || g_optClientDmgNum;
	if (!needMeleeWindow || !SkeetoFeaturesOn() || !FeedbackLocalSurvivorActive()) {
		if (g_feedbackMeleeSample.localEnt || g_hpLocalSiEnt || g_meleeAttackUntil.load(std::memory_order_relaxed)) {
			g_meleeAttackUntil = 0;
			g_hpLocalSiEnt = 0;
			g_hpLocalSiEntity = nullptr;
			g_hpLocalSiUntil = 0;
			g_feedbackMeleeSample = FeedbackMeleeSample{};
		}
		return;
	}
	const bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	const DWORD meleeUntil = g_meleeAttackUntil.load(std::memory_order_relaxed);
	if (meleeUntil && (LONG)(GetTickCount() - meleeUntil) > 0) g_meleeAttackUntil = 0;
	if (!lmb && !g_meleeAttackUntil.load(std::memory_order_relaxed)) {
		g_feedbackMeleeSample.prevLmb = false;
		return; // Idle input needs no entity or weapon query.
	}
	const int local = g_dbgLocalEnt.load(std::memory_order_relaxed);
	int handle = 0;
	EntRead(EntGet(local), g_offActiveWeapon, &handle);
	if (local != g_feedbackMeleeSample.localEnt || handle != g_feedbackMeleeSample.weaponHandle) {
		g_meleeAttackUntil = 0;
		g_feedbackMeleeSample.localEnt = local;
		g_feedbackMeleeSample.weaponHandle = handle;
		const int weapon = EntIndexFromHandle(handle);
		g_feedbackMeleeSample.weaponKind = weapon > 0
			? TeamHudWepKind(EntNetClassName(weapon)) : TW_None;
	}
	const int kind = g_feedbackMeleeSample.weaponKind;
	if (g_paintGameUiVisible.load(std::memory_order_relaxed) || (g_menuVisible && !g_menuParked)) {
		g_meleeAttackUntil = 0;
	} else if (lmb && (kind == TW_Saw || (kind == TW_Melee && !g_feedbackMeleeSample.prevLmb))) {
		g_meleeAttackUntil = GetTickCount() + 400;
	}
	g_feedbackMeleeSample.prevLmb = lmb;
}

static void ResetHealthCache() {
	g_meleeAttackUntil = 0;
	g_lastLocalGunImpactAt = 0;
	g_hpLocalSiEnt = 0;
	g_hpLocalSiEntity = nullptr;
	g_hpLocalSiUntil = 0;
	g_feedbackMeleeSample = FeedbackMeleeSample{};
	memset(g_lastHealth, 0, sizeof(g_lastHealth));
	memset(g_healthInit, 0, sizeof(g_healthInit));
	memset(g_localAirHitAt, 0, sizeof(g_localAirHitAt));
	g_hitDetectArmed = false;
	g_hitDetectEnableAt = GetTickCount() + 4000;
	g_suppressCommonHitUntil = 0;
	g_pendingCommonHit = false;
	g_pendingCommonHitAt = 0;
	g_pendingCiImpactScan = false;
	g_ciStreak = 0;
	g_siStreak = 0;
	g_ciStreakLastKillAt = 0;
	g_siStreakLastKillAt = 0;
	Log("recv-hit arm in 4s (hooks=%d orig=%p)", g_healthProxyHooks, (void*)g_origHealthProxy);
}

static void FireParticle(const char* effectName, float x, float y, float z, bool worldSpace) {
	if (!SkeetoFeaturesOn()) return;
	if (!effectName || !effectName[0]) return;
	// JSON permits one primary plus up to eight extra particles. At the 70 ms hit
	// cadence a pathological pack could otherwise submit 100+ systems/s and make
	// long-lived effects accumulate. Normal one/two-particle presets stay below
	// this guard; only excess combat dispatches are dropped.
	static DWORD s_budgetAt = 0;
	static int s_budgetN = 0;
	const DWORD now = GetTickCount();
	if (!s_budgetAt || now - s_budgetAt >= 1000u) {
		s_budgetAt = now;
		s_budgetN = 0;
	}
	if (s_budgetN >= 32) return;
	++s_budgetN;
	if (!g_dispatch || !IsExec((void*)g_dispatch)) {
		if (g_feedbackLogLeft > 0) {
			--g_feedbackLogLeft;
			Log("particle SKIP dispatch=null name=%s", effectName);
		}
		return;
	}
	// Combat Dispatch: do not PrecacheParticleSystem here (MDL/datacache). Names were
	// precached at connect/loading.
	if (worldSpace) {
		g_fxOrigin[0] = x; g_fxOrigin[1] = y; g_fxOrigin[2] = z;
		g_fxAngles[0] = 0.f; g_fxAngles[1] = 270.f; g_fxAngles[2] = 0.f;
	} else {
		g_fxOrigin[0] = 0.f; g_fxOrigin[1] = 0.f; g_fxOrigin[2] = 0.f;
		g_fxAngles[0] = 0.f; g_fxAngles[1] = 0.f; g_fxAngles[2] = 0.f;
	}
	g_dispatch(effectName, g_fxOrigin, g_fxAngles, 2, 0, 0);
	if (g_feedbackLogLeft > 0) {
		--g_feedbackLogLeft;
		Log("particle '%s' world=%d at %.0f %.0f %.0f", effectName, worldSpace ? 1 : 0, x, y, z);
	}
}

static bool StartFeedbackOverlay(const DlcFx* fx, DWORD defaultOverlayMs, DWORD now) {
	if (!g_optIcon || !fx) return false;
	if (!fx->overlay[0] && fx->overlaySequenceCount <= 0) return false;

	g_overlaySequenceCount = 0;
	g_overlaySequenceIndex = 0;
	g_overlaySequenceStartAt = 0;
	g_overlaySequenceStepMs = 0;

	const char* first = fx->overlay;
	DWORD stepMs = 0;
	if (fx->overlaySequenceCount > 0) {
		g_overlaySequenceCount = fx->overlaySequenceCount;
		if (g_overlaySequenceCount > kDlcMaxOverlaySequence)
			g_overlaySequenceCount = kDlcMaxOverlaySequence;
		for (int i = 0; i < g_overlaySequenceCount; ++i) {
			strncpy(g_overlaySequence[i], fx->overlaySequence[i], sizeof(g_overlaySequence[i]) - 1);
			g_overlaySequence[i][sizeof(g_overlaySequence[i]) - 1] = 0;
		}
		first = g_overlaySequence[0];
		stepMs = fx->overlayStepMs > 0 ? (DWORD)fx->overlayStepMs : 40u;
		if (stepMs < 16u) stepMs = 16u;
		if (stepMs > 1000u) stepMs = 1000u;
		// The overlay owner has a hard five-second lifetime. Keep every accepted
		// sequence playable within that same bound instead of silently clearing
		// a long-step sequence before it reaches its final entry.
		const DWORD maxStepMs = 5000u / (DWORD)g_overlaySequenceCount;
		if (stepMs > maxStepMs) stepMs = maxStepMs;
		g_overlaySequenceStartAt = now;
		g_overlaySequenceStepMs = stepMs;
	}
	if (!first || !first[0]) {
		g_overlaySequenceCount = 0;
		return false;
	}

	UnlockOverlayCommand();
	char cmd[160]{};
	snprintf(cmd, sizeof(cmd), "r_screenoverlay %s", first);
	EngClientCmd(cmd);

	DWORD clearMs = (fx->overlayMs > 0) ? (DWORD)fx->overlayMs : defaultOverlayMs;
	if (g_overlaySequenceCount > 0) {
		const DWORD sequenceMs = stepMs * (DWORD)g_overlaySequenceCount;
		if (clearMs < sequenceMs) clearMs = sequenceMs;
	}
	if (clearMs < 40u) clearMs = 40u;
	if (clearMs > 5000u) clearMs = 5000u;
	g_overlayClearAt = now + clearMs;
	return true;
}

static void PumpFeedbackOverlaySequence(DWORD now) {
	if (g_overlaySequenceCount <= 1 || !g_overlaySequenceStartAt || !g_overlaySequenceStepMs)
		return;
	DWORD elapsed = now - g_overlaySequenceStartAt;
	int target = (int)(elapsed / g_overlaySequenceStepMs);
	if (target >= g_overlaySequenceCount) target = g_overlaySequenceCount - 1;
	if (target <= g_overlaySequenceIndex) return;
	// Low FPS skips directly to the correct frame instead of issuing a burst of
	// stale commands. At most one engine command is sent per Paint.
	g_overlaySequenceIndex = target;
	UnlockOverlayCommand();
	char cmd[160]{};
	snprintf(cmd, sizeof(cmd), "r_screenoverlay %s", g_overlaySequence[target]);
	EngClientCmd(cmd);
}

static void ApplyDlcFx(const DlcFx* fx, bool throttle, float wx, float wy, float wz,
	DWORD defaultOverlayMs, bool isKill, bool overlayAndSound) {
	if (!SkeetoFeaturesOn()) return;
	if (!fx || !fx->used) return;
	if (!g_optSound && !g_optIcon) return;
	if (!g_inFxPump) {
		FxJob job{};
		job.kind = 1;
		job.throttle = throttle;
		job.isKill = isKill;
		job.epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
		job.overlayMs = defaultOverlayMs;
		job.x = wx; job.y = wy; job.z = wz;
		job.fx = *fx;
		EnqueueFxJob(job);
		return;
	}
	DWORD now = GetTickCount();
	if (throttle && now - g_lastHitFeedbackAt < 70)
		return;
	g_lastHitFeedbackAt = now;

	// overlay is always fullscreen (r_screenoverlay). world:true only affects particle
	// spawn coords — do NOT gate overlay on worldSpace (SI hit can have both).
	if (overlayAndSound) StartFeedbackOverlay(fx, defaultOverlayMs, now);
	if (g_optIcon && fx->particle[0])
		FireParticle(fx->particle, wx, wy, wz, fx->worldSpace);
	if (g_optIcon) {
		for (int i = 0; i < fx->particleExtraCount; ++i) {
			if (fx->particleExtra[i][0])
				FireParticle(fx->particleExtra[i], wx, wy, wz, fx->worldSpace);
		}
	}
	char snd[96]{};
	const bool haveSnd = overlayAndSound && g_optSound && DlcPickSound(fx, snd, sizeof(snd));
	if (haveSnd)
		PlayHitSound(snd);

	if (g_feedbackLogLeft > 0) {
		--g_feedbackLogLeft;
		Log("dlc-fx ov=%s ovSeq=%d pt=%s extras=%d snd=%s sndPool=%d pri=%d world=%d ovMs=%d",
			fx->overlay, fx->overlaySequenceCount, fx->particle, fx->particleExtraCount,
			haveSnd ? snd : "-", fx->soundExtraCount, fx->priority,
			fx->worldSpace ? 1 : 0,
			fx->overlayMs > 0 ? fx->overlayMs : (int)defaultOverlayMs);
	}
}

static void ClearHitOverlay() {
	UnlockOverlayCommand();
	EngClientCmd("r_screenoverlay \"\"");
	g_overlayClearAt = 0;
	g_overlaySequenceCount = 0;
	g_overlaySequenceIndex = 0;
	g_overlaySequenceStartAt = 0;
	g_overlaySequenceStepMs = 0;
}

static bool IsMeleeWeaponName(const char* w) {
	if (!w || !w[0]) return false;
	if (!_stricmp(w, "melee") || !_stricmp(w, "weapon_melee") || !_stricmp(w, "chainsaw")
		|| !_stricmp(w, "weapon_chainsaw"))
		return true;
	if (strstr(w, "melee") || strstr(w, "Melee")) return true;
	static const char* kMelee[] = {
		"katana", "fireaxe", "machete", "crowbar", "cricket_bat", "baseball_bat",
		"electric_guitar", "frying_pan", "golfclub", "pitchfork", "shovel",
		"tonfa", "knife", "riotshield", "guitar", "pan", "bat",
		nullptr
	};
	for (int i = 0; kMelee[i]; ++i) {
		if (!_stricmp(w, kMelee[i]))
			return true;
	}
	return false;
}

static bool WeaponIsMelee(const char* wpn) {
	return wpn && wpn[0] && IsMeleeWeaponName(wpn);
}

// Prefer networked melee_kill stamp; infected_death often lacks a usable weapon string.
bool EventWeaponIsMelee(void* ev) {
	const DWORD nowMk = GetTickCount();
	if (g_meleeKillAt && (nowMk - g_meleeKillAt) < 250u && g_meleeKillUid > 0) {
		int atk = EvInt(ev, "attacker", 0);
		if (atk <= 0) atk = EvInt(ev, "userid", 0);
		if (atk > 0 && atk == g_meleeKillUid)
			return true;
	}
	const char* wpn = EvStr(ev, "weapon");
	if (WeaponIsMelee(wpn))
		return true;
	if (wpn && wpn[0]) {
		// Named firearm / explosive — trust the event.
		if (!_stricmp(wpn, "world") || !_stricmp(wpn, "player") || !_stricmp(wpn, "entityflame")
			|| !_stricmp(wpn, "inferno") || !_stricmp(wpn, "prop_minigun") || !_stricmp(wpn, "prop_mounted_machine_gun"))
			return false;
		// Non-empty non-melee string (smg, rifle, ...) > not melee.
		if (!IsMeleeWeaponName(wpn))
			return false;
	}
	if (g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000)
		return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	int* ph = (int*)((uint8_t*)me + g_offActiveWeapon);
	if (!PtrCommitted(ph)) return false;
	const int idx = EntIndexFromHandle(*ph);
	if (idx <= 0) return false;
	const int k = TeamHudWepKind(EntNetClassName(idx));
	return k == TW_Melee || k == TW_Saw;
}

bool VictimWasAirborne(int ve, bool jockey) {
	if (ve <= 0 || ve >= 65) return false;
	const DWORD now = GetTickCount();
	const bool recentAttackAirHit = g_localAirHitAt[ve] != 0
		&& (now - g_localAirHitAt[ve] <= 250u);
	void* victim = EntGet(ve);
	if (!EntReadable(victim) || g_offLifeState < 0 || g_offLifeState > 0x4000)
		return recentAttackAirHit;
	if (jockey) {
		// Replicated base sequences are not yet a verified Jockey attack signal.
		if (g_offFlags < 0 || g_offFlags > 0x4000) return recentAttackAirHit;
		const int* flags = (const int*)((const uint8_t*)victim + g_offFlags);
		return (PtrCommitted(flags) && ((*flags & 1) == 0)) || recentAttackAirHit;
	}
	const unsigned char* lifeState = (const unsigned char*)victim + g_offLifeState;
	if (!PtrCommitted(lifeState) || *lifeState != 0)
		// Hunter death can clear live flags before player_death reaches us; prefer
		// its ability state or the preceding qualified hurt snapshot.
		return WorldNoticeReadAttackLeap(victim, 3) || recentAttackAirHit;
	if (g_offFlags < 0 || g_offFlags > 0x4000)
		return recentAttackAirHit;
	const int* flags = (const int*)((const uint8_t*)victim + g_offFlags);
	if (!PtrCommitted(flags)) return recentAttackAirHit;
	// A confirmed live ground contact cancels a preceding sample.  While still
	// airborne, accept the live attack state or the very recent hurt snapshot in
	// case the death transition already cleared that state before player_death.
	if ((*flags & 1) != 0) return false;
	return WorldNoticeReadAttackLeap(victim, 3) || recentAttackAirHit;
}

void FireFX(const char* name, float x, float y, float z) {
	if (!SkeetoFeaturesOn()) return;
	// Special SI kill FX: DIY dual channel.
	// - particle > always world-space (victim origin)
	// - overlay > screen overlay only if JSON sets a real overlay path
	//   (leave empty when material is SpriteCard particle sheet)
	if (!g_optKillFx) return;
	if (!name || !name[0]) return;
	if (!g_inFxPump) {
		FxJob job{};
		job.kind = 2;
		job.epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
		job.x = x; job.y = y; job.z = z;
		strncpy(job.fireName, name, sizeof(job.fireName) - 1);
		EnqueueFxJob(job);
		return;
	}

	DlcFx fx{};
	const char* effect = name;
	char snd[96]{};
	bool haveSnd = false;
	if (DlcResolveNamed("fx", name, &fx)) {
		if (fx.particle[0])
			effect = fx.particle;
		else
			effect = nullptr; // JSON explicitly disabled particle
		haveSnd = g_optSound && DlcPickSound(&fx, snd, sizeof(snd));
	}

	if (effect && effect[0])
		FireParticle(effect, x, y, z, true);
	// Optional extras from JSON "particles" (same world origin as primary).
	for (int i = 0; i < fx.particleExtraCount; ++i) {
		if (fx.particleExtra[i][0])
			FireParticle(fx.particleExtra[i], x, y, z, true);
	}

	StartFeedbackOverlay(&fx, kOverlayClearMsFx, GetTickCount());

	if (haveSnd)
		PlayHitSound(snd);

	if (g_feedbackLogLeft > 0) {
		--g_feedbackLogLeft;
		Log("FireFX name=%s pt=%s ov=%s ovSeq=%d", name, effect ? effect : "",
			fx.overlay, fx.overlaySequenceCount);
	}
}

bool IsLocalAttacker(void* ev) {
	if (!ev) return false;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	int local = EngLocal();
	int atkUid = EvInt(ev, "attacker");
	int atkEntId = EvInt(ev, "attackerentid");

	if (atkUid > 0 && g_localUserId > 0 && atkUid == g_localUserId)
		return true;
	if (local > 0 && atkUid > 0 && EngPlayerForUserID(atkUid) == local)
		return true;
	if (local > 0 && atkEntId > 0 && atkEntId == local)
		return true;
	return false;
}

static bool CiChannelOn() {
	const char* id = DlcGetSelected("ci");
	return id && id[0] && _stricmp(id, "off") != 0;
}

static bool SiChannelOn() {
	const char* id = DlcGetSelected("si");
	return id && id[0] && _stricmp(id, "off") != 0;
}

// SI entry points require an enabled SI channel. Sources are explicit, never
// substituted merely because the chosen event/pack has no corresponding media.
static void AssembleSiFx(const DlcFx* si, bool haveSi, const DlcFx* ci, bool haveCi, DlcFx* out) {
	memset(out, 0, sizeof(*out));
	const DlcFx* visual = g_optSiVisual ? (haveSi ? si : nullptr) : (haveCi ? ci : nullptr);
	const DlcFx* sound = g_optSiSound ? (haveSi ? si : nullptr) : (haveCi ? ci : nullptr);
	if (visual) *out = *visual;
	else if (!sound) return;
	const bool hasVisual = out->overlay[0] || out->overlaySequenceCount > 0
		|| out->particle[0] || out->particleExtraCount > 0;
	if (!hasVisual && sound) out->priority = sound->priority;

	out->sound[0] = 0;
	out->soundExtraCount = 0;
	if (sound) {
		memcpy(out->sound, sound->sound, sizeof(out->sound));
		memcpy(out->soundExtra, sound->soundExtra, sizeof(out->soundExtra));
		out->soundExtraCount = sound->soundExtraCount;
	}
	out->sound[sizeof(out->sound) - 1] = 0;
	out->used = hasVisual || out->sound[0] || out->soundExtraCount > 0;
}

static void BloodSplatNoteHit() {
	if (!g_optBloodSplat || !g_optSound || !SkeetoFeaturesOn()) return;
	const DWORD now = GetTickCount();
	const unsigned due = g_bloodSplatDue.load(std::memory_order_acquire);
	if (due && (LONG)(due - now) > 0) return;
	const unsigned cooldown = g_bloodSplatCooldown.load(std::memory_order_acquire);
	if (cooldown && (LONG)(cooldown - now) > 0) return;
	g_bloodSplatDue.store(now + 200u + (now & 127u), std::memory_order_release);
	g_bloodSplatCooldown.store(now + 250u, std::memory_order_release);
}

static void BloodSplatPaint() {
	const unsigned due = g_bloodSplatDue.load(std::memory_order_acquire);
	if (!due) return;
	const DWORD now = GetTickCount();
	if ((LONG)(now - due) < 0) return;
	g_bloodSplatDue.store(0, std::memory_order_release);
	if (!g_optBloodSplat || !g_optSound || !SkeetoFeaturesOn() || !EngInGame() || EngDrawingLoading())
		return;
	static const char* kSplat[] = {
		"player/survivor/splat/zombie_blood_spray_01.wav",
		"player/survivor/splat/zombie_blood_spray_02.wav",
		"player/survivor/splat/zombie_blood_spray_03.wav",
		"player/survivor/splat/zombie_blood_spray_04.wav",
		"player/survivor/splat/zombie_blood_spray_05.wav",
		"player/survivor/splat/zombie_blood_spray_06.wav",
	};
	static unsigned s_rng = 0x6C078965u;
	static int s_last = -1;
	s_rng = s_rng * 1664525u + 1013904223u;
	int pick = (int)((s_rng >> 16) % 6);
	if (pick == s_last) pick = (pick + 1) % 6;
	s_last = pick;
	EngEmitLocalSfxBus(kSplat[pick], 0.5f, SfxEmitBus::ClientUx);
}

static void FeedbackCi(const char* kind, bool throttle, bool meleeKill, bool ignoreHitModeGate,
	float wx, float wy, float wz) {
	if (!kind || !kind[0] || !g_engine || !EngInGame()) return;
	if (!CiChannelOn()) return;
	if (!g_optSound && !g_optIcon) return;

	const bool isHit = !_stricmp(kind, "hit");
	if (isHit && !ignoreHitModeGate && !HitModeCiAllowed()) return;
	// Shotgun pellet storms: skip resolve work when hit FX already played.
	if (throttle && isHit) {
		DWORD now = GetTickCount();
		if (now - g_lastHitFeedbackAt < 70)
			return;
	}
	const bool isHs = !_stricmp(kind, "headshot");
	if (!isHit)
		FeedbackAdvanceStreak("ci", &g_ciStreak, &g_ciStreakLastKillAt);
	DlcFx fx{};
	BloodSplatNoteHit();
	if (!DlcResolve("ci", isHit ? "hit" : "kill", isHs, meleeKill && !isHit && !isHs,
		isHit ? 0 : g_ciStreak, &fx))
		return;
	ApplyDlcFx(&fx, throttle, wx, wy, wz, isHit ? kOverlayClearMsHit : kOverlayClearMs, !isHit);
}

static void FeedbackFf(int dmg, float wx, float wy, float wz) {
	if (!g_optFf || !g_engine || !EngInGame()) return;
	if (!g_optSound && !g_optIcon) return;
	DlcFx fx{};
	if (!DlcResolve("ff", dmg >= 15 ? "kill" : "hit", false, false, 0, &fx))
		return;
	const bool isHit = (dmg < 15);
	ApplyDlcFx(&fx, true, wx, wy, wz, isHit ? kOverlayClearMsHit : kOverlayClearMs);
}

static void FeedbackSiHit(float wx, float wy, float wz) {
	if (!HitModeSiAllowed() || !SiChannelOn()) return;
	// Coalesce hit feedback before resolving its style.
	DWORD now = GetTickCount();
	if (now - g_lastHitFeedbackAt < 70)
		return;
	BloodSplatNoteHit();

	DlcFx si{}, ci{};
	const bool haveSi = (g_optSiVisual || g_optSiSound) && DlcResolve("si", "hit", false, false, 0, &si);
	const bool needCi = !g_optSiVisual || !g_optSiSound;
	const bool haveCi = needCi && CiChannelOn() && DlcResolve("ci", "hit", false, false, 0, &ci);
	if (!haveSi && !haveCi) return;

	DlcFx out{};
	AssembleSiFx(&si, haveSi, &ci, haveCi, &out);
	if (!out.used) return;
	ApplyDlcFx(&out, true, wx, wy, wz, kOverlayClearMsHit);
	if (g_feedbackLogLeft > 0) {
		--g_feedbackLogLeft;
		Log("si-hit siVis=%d siSnd=%d ov=%s pt=%s snd=%s",
			g_optSiVisual ? 1 : 0, g_optSiSound ? 1 : 0,
			out.overlay[0] ? out.overlay : "-",
			out.particle[0] ? out.particle : "-",
			out.sound[0] ? out.sound : "-");
	}
}

static int FeedbackStreakMax(const char* channel) {
	const DlcStyle* st = DlcFindStyle(DlcGetSelected(channel));
	if (!st || !st->streakEnabled) return 0;
	int limit = 10;
	if (st->streakWrap > 0 && st->streakWrap < limit)
		limit = st->streakWrap;
	for (int i = limit; i >= 1; --i)
		if (st->streakSlot[i]) return i;
	return 0;
}

static void FeedbackAdvanceStreak(const char* channel, int* streak, DWORD* lastKillAt) {
	if (!streak || !lastKillAt) return;
	if (g_feedbackStreakWindowSec <= 0) {
		++*streak;
		*lastKillAt = 0;
		return;
	}
	const int maxStreak = FeedbackStreakMax(channel);
	if (maxStreak <= 0) {
		*streak = 0;
		*lastKillAt = 0;
		return;
	}
	const DWORD now = GetTickCount();
	const DWORD windowMs = (DWORD)g_feedbackStreakWindowSec * 1000u;
	const bool inWindow = *lastKillAt && (DWORD)(now - *lastKillAt) < windowMs;
	if (!inWindow)
		*streak = 1;
	else if (*streak < maxStreak)
		++*streak;
	else
		*streak = maxStreak;
	*lastKillAt = now;
}

static void FeedbackSiKill(void* ev) {
	if (!g_engine || !EngInGame() || !ev || !SiChannelOn()) return;
	if (!g_optSound && !g_optIcon) return;
	BloodSplatNoteHit();
	g_suppressCommonHitUntil = GetTickCount() + 400;

	bool hs = EvBool(ev, "headshot") || EvInt(ev, "hitgroup", 0) == 1;
	bool melee = EventWeaponIsMelee(ev);
	FeedbackAdvanceStreak("si", &g_siStreak, &g_siStreakLastKillAt);

	DlcFx si{}, ci{};
	const bool haveSi = (g_optSiVisual || g_optSiSound) && DlcResolve("si", "kill", hs, melee, g_siStreak, &si);
	const bool needCi = !g_optSiVisual || !g_optSiSound;
	const bool haveCi = needCi && CiChannelOn() && DlcResolve("ci", "kill", hs, melee && !hs, 0, &ci);
	if (!haveSi && !haveCi) {
		Log("si-kill: no si/ci resolve (si=%s ci=%s)",
			DlcGetSelected("si")[0] ? DlcGetSelected("si") : "off",
			DlcGetSelected("ci")[0] ? DlcGetSelected("ci") : "off");
		return;
	}

	float wx = EvFloat(ev, "victim_x"), wy = EvFloat(ev, "victim_y"), wz = EvFloat(ev, "victim_z");
	if (wx == 0.f && wy == 0.f && wz == 0.f && g_haveImpactPos) {
		wx = g_lastImpactPos[0]; wy = g_lastImpactPos[1]; wz = g_lastImpactPos[2];
	}

	DlcFx out{};
	AssembleSiFx(&si, haveSi, &ci, haveCi, &out);
	if (!out.used) return;
	ApplyDlcFx(&out, false, wx, wy, wz, kOverlayClearMs, true);
	Log("feedback si kill streak=%d window=%d hs=%d melee=%d siVis=%d siSnd=%d ov=%s pt=%s snd=%s",
		g_siStreak, g_feedbackStreakWindowSec, hs ? 1 : 0, melee ? 1 : 0,
		g_optSiVisual ? 1 : 0, g_optSiSound ? 1 : 0,
		out.overlay[0] ? out.overlay : "-",
		out.particle[0] ? out.particle : "-",
		out.sound[0] ? out.sound : "-");
}

static void OnBulletImpact(void* ev) {
	const unsigned epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	// Local gun impacts: stamp coords. CI TraceRay is deferred to EngineVGui::Paint
	// (same MASK_SHOT eye→impact as before — not run inside FireGameEvent / FSN).
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	int uid = EvInt(ev, "userid");
	if (uid <= 0 || g_localUserId <= 0 || uid != g_localUserId)
		return;
	if (!NeedGunHitAttribution() && !g_optClientInfectedHp && !g_optClientDmgNum
		&& !DissCiWanted())
		return;

	DWORD now = GetTickCount();
	const float point[3] = { EvFloat(ev, "x"), EvFloat(ev, "y"), EvFloat(ev, "z") };
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	if (epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) {
		LeaveCriticalSection(&g_fxHpCs);
		return;
	}
	memcpy(g_lastImpactPos, point, sizeof(point));
	g_haveImpactPos = true;
	g_lastLocalGunImpactAt.store(now, std::memory_order_relaxed);
	LeaveCriticalSection(&g_fxHpCs);

	// One-shot / headshot: arm dissolve Trace even when hit-FX is off or suppressed.
	// Paint runs Trace before dissolve pump so DissCiHurtNote lands the kill entity.
	if (DissCiWanted() && !g_pendingCiImpactScan) {
		g_ciTracePos[0] = g_lastImpactPos[0];
		g_ciTracePos[1] = g_lastImpactPos[1];
		g_ciTracePos[2] = g_lastImpactPos[2];
		g_pendingCiImpactScan = true;
	}

	if (!HitModeCiAllowed())
		return;
	if (!g_hitDetectArmed.load())
		return;
	if (now < g_suppressCommonHitUntil)
		return;
	if (g_pendingCommonHit)
		return;
	// First pellet of a burst keeps the trace origin (shotgun storm).
	if (g_pendingCiImpactScan)
		return;
	g_ciTracePos[0] = g_lastImpactPos[0];
	g_ciTracePos[1] = g_lastImpactPos[1];
	g_ciTracePos[2] = g_lastImpactPos[2];
	g_pendingCiImpactScan = true;
}


static void OnKillFeedback(void* ev, bool specialInfected) {
	if (!IsLocalAttacker(ev)) return;
	g_pendingCommonHit = false;
	g_pendingCommonHitAt = 0;
	// Keep the last bullet Trace armed for dissolve. One-shot CI kills otherwise lose
	// the only DissCiHurtNote chance when this clears before Paint runs the Trace.
	if (!DissCiWanted())
		g_pendingCiImpactScan = false;
	g_suppressCommonHitUntil = GetTickCount() + 400;
	if (specialInfected)
		FeedbackSiKill(ev);
	else {
		if (!CiChannelOn())
			return;
		bool hs = EvBool(ev, "headshot");
		bool melee = EventWeaponIsMelee(ev);
		float wx = 0.f, wy = 0.f, wz = 0.f;
		if (g_haveImpactPos) {
			wx = g_lastImpactPos[0]; wy = g_lastImpactPos[1]; wz = g_lastImpactPos[2];
		}
		if (hs)
			FeedbackCi("headshot", false, false, false, wx, wy, wz);
		else
			FeedbackCi("kill", false, melee, false, wx, wy, wz);
	}
}

// KillStreakIsSpecialName → skeeto_killstreak_hud.cpp

// KillStreakHudOnSpecialDeath → skeeto_killstreak_hud.cpp

static bool IsLocalWitchKiller(void* ev) {
	if (!ev) return false;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	const int uid = EvInt(ev, "userid");
	if (uid <= 0) return false;
	if (g_localUserId > 0 && uid == g_localUserId) return true;
	const int local = EngLocal();
	return local > 0 && EngPlayerForUserID(uid) == local;
}

static void ElimCreditWitch(void* ev, bool localKill) {
	if (!g_optElim || !ev || !localKill) return;
	const bool ckptElim = CkptZombieKillsReady();
	if (!ckptElim) {
		g_elimWitch.fetch_add(1, std::memory_order_relaxed);
		g_elimSi.fetch_add(1, std::memory_order_relaxed);
	}
	const bool melee = EventWeaponIsMelee(ev);
	if (melee) {
		g_elimSiMelee.fetch_add(1, std::memory_order_relaxed);
	} else {
		// witch_killed has no headshot; keep non-melee HS-pool denominator only.
		g_elimHsPool.fetch_add(1, std::memory_order_relaxed);
	}
	ElimPersistMarkChanged();
}

static bool ElimTankEventIsDup(int uid, int source) {
	const DWORD now = GetTickCount();
	if (uid > 0) {
		int put = 0;
		for (int i = 0; i < 4; ++i) {
			if (g_elimTankDedup[i].at && now - g_elimTankDedup[i].at <= 3000u
				&& g_elimTankDedup[i].uid == uid)
				return true;
			if (!g_elimTankDedup[i].at || now - g_elimTankDedup[i].at > 3000u
				|| g_elimTankDedup[i].at < g_elimTankDedup[put].at)
				put = i;
		}
		g_elimTankDedup[put] = {uid, now};
		return false;
	}
	// Without an id, only pair opposite event sources. Repeated same-source events
	// can be distinct Tanks on multi-Tank servers and must each remain countable.
	source = source == 1 ? 1 : 0;
	const int other = source ^ 1;
	for (int i = 0; i < 4; ++i) {
		if (g_elimTankUnmatchedAt[other][i]
			&& now - g_elimTankUnmatchedAt[other][i] <= 3000u) {
			g_elimTankUnmatchedAt[other][i] = 0;
			return true;
		}
	}
	int put = 0;
	for (int i = 0; i < 4; ++i) {
		if (!g_elimTankUnmatchedAt[source][i]
			|| now - g_elimTankUnmatchedAt[source][i] > 3000u
			|| g_elimTankUnmatchedAt[source][i] < g_elimTankUnmatchedAt[source][put])
			put = i;
	}
	g_elimTankUnmatchedAt[source][put] = now;
	return false;
}

static void OnWitchKillFx(void* ev) {
	if ((!g_optKillFx && !g_optWorldMeleeCrown && !g_optWorldCrown) || !IsLocalWitchKiller(ev)) return;

	const bool melee = EventWeaponIsMelee(ev);
	const int witch = EvInt(ev, "witchid");
	float x = 0.f, y = 0.f, z = 0.f;
	bool havePos = false;
	if (witch > 0 && g_offOriginCommon >= 0 && g_offOriginCommon <= 0x4000) {
		void* e = EntGet(witch);
		if (EntReadable(e)) {
			float* o = (float*)((uint8_t*)e + g_offOriginCommon);
			if (PtrCommitted(o) && o[0] == o[0] && o[1] == o[1] && o[2] == o[2]) {
				x = o[0]; y = o[1]; z = o[2] + 40.f;
				havePos = true;
			}
		}
	}
	if (!havePos) {
		for (int i = 0; i < 8; ++i) {
			if (g_witchId[i] == witch && g_witchFxPosValid[i]) {
				x = g_witchFxPos[i][0]; y = g_witchFxPos[i][1]; z = g_witchFxPos[i][2];
				havePos = true;
				break;
			}
		}
	}
	if (!havePos) return;

	const bool perfect = !melee && EvBool(ev, "oneshot");
	if ((melee && g_optWorldMeleeCrown) || (!melee && g_optWorldCrown)) {
		g_worldCrownNotice.world[0] = x;
		g_worldCrownNotice.world[1] = y;
		// x/y/z already carries a +40 body lift. Keep the badge around upper torso
		// rather than another 34 units above it, which disappeared at crown range.
		g_worldCrownNotice.world[2] = z + 12.f;
		const DWORD now = GetTickCount();
		g_worldCrownNotice.born = now;
		g_worldCrownNotice.until = now + 2200u;
		g_worldCrownKind = melee ? 1 : (perfect ? 3 : 2);
	}
	if (g_optKillFx) {
		if (melee)
			FireFX("melee_crown", x, y, z);
		else
			FireFX(perfect ? "perfect_crown" : "crown", x, y, z);
	}
}

void SkeetoOnLocalShotReverb() {
	ScriptExtrasOnLocalShot();
}

static bool FpbLocalOnLadder() {
	return ScriptExtrasLocalOnLadder();
}

static void OnDeath(void* ev) {
	RefreshLocalUserId();
	const char* vn = EvStr(ev, "victimname");
	int atk = EvInt(ev, "attacker");
	int atkEntId = EvInt(ev, "attackerentid");
	int local = EngLocal();
	int atkEnt = atk > 0 ? EngPlayerForUserID(atk) : -1;

	if (g_deathLogLeft > 0) {
		--g_deathLogLeft;
		Log("player_death vn=%s atkUid=%d atkEnt=%d local=%d localUid=%d atkEntId=%d hs=%d wpn=%s",
			vn ? vn : "?", atk, atkEnt, local, g_localUserId, atkEntId,
			EvBool(ev, "headshot") ? 1 : 0,
			EvStr(ev, "weapon"));
	}

	if (!vn || !vn[0] || !strcmp(vn, "Infected")) return;
	WorldNoticeOnPinKill(ev);

	const bool localKill = IsLocalAttacker(ev);
	// Count the Tank death before the local-killer gate when the user selected the
	// all-deaths mode. Both event paths share the same userid/time de-dup state.
	// Checkpoint ledger owns Tank kills when ready (local path); all-deaths mode
	// still needs the event for non-local Tank credits.
	if (g_optElim && !strcmp(vn, "Tank") && (g_elimTankMode == 1 || localKill)
		&& !ElimTankEventIsDup(EvInt(ev, "userid"), 0)) {
		if (!(CkptZombieKillsReady() && localKill)) {
			g_elimTank.fetch_add(1, std::memory_order_relaxed);
			if (!localKill) ElimPersistMarkChanged();
		}
	}

	if (!localKill) {
		if (g_skipLogLeft > 0 && vn[0]) {
			--g_skipLogLeft;
			Log("skip not-local vn=%s atkUid=%d localUid=%d atkEnt=%d local=%d atkEntId=%d",
				vn, atk, g_localUserId, atkEnt, local, atkEntId);
		}
		return;
	}

    if (g_optClientDmgNum && (!strcmp(vn, "Hunter") || !strcmp(vn, "Jockey")
        || !strcmp(vn, "Smoker") || !strcmp(vn, "Boomer") || !strcmp(vn, "Spitter")
        || !strcmp(vn, "Charger") || !strcmp(vn, "Tank"))) EnqueueDamageEvent(ev, true);
	const bool elimWanted = g_optElim;
	const bool ckptElim = CkptZombieKillsReady();
	if (elimWanted && !ckptElim)
		g_elimSi.fetch_add(1, std::memory_order_relaxed);
	KillStreakHudOnSpecialDeath(vn);

	const bool melee = EventWeaponIsMelee(ev);
	const bool hs = EvBool(ev, "headshot") || EvInt(ev, "hitgroup", 0) == 1;
	// HS% denominator excludes melee kills (guns/explosives/etc. only).
	if (elimWanted && !melee) {
		g_elimHsPool.fetch_add(1, std::memory_order_relaxed);
		if (hs)
			g_elimHs.fetch_add(1, std::memory_order_relaxed);
	}

	if (elimWanted && melee)
		g_elimSiMelee.fetch_add(1, std::memory_order_relaxed);

	const bool hunterOrJockey = !strcmp(vn, "Hunter") || !strcmp(vn, "Jockey");
	int ve = 0;
	bool airborne = false;
	if (hunterOrJockey && WorldNoticeAirborneTrackingWanted()) {
		ve = EngPlayerForUserID(EvInt(ev, "userid"));
		airborne = VictimWasAirborne(ve, !strcmp(vn, "Jockey"));
		if (ve > 0 && ve < 65) g_localAirHitAt[ve] = 0;
	}
	bool chargerLevel = false;
	if (!strcmp(vn, "Charger") && melee && WorldNoticeChargerTrackingWanted()) {
		if (ve <= 0) ve = EngPlayerForUserID(EvInt(ev, "userid"));
		chargerLevel = WorldNoticeWasCharging(ve);
	}
	if (elimWanted && hunterOrJockey && airborne) {
		if (melee)
			g_elimMeleeSkeet.fetch_add(1, std::memory_order_relaxed);
		else
			g_elimSkeet.fetch_add(1, std::memory_order_relaxed);
	}
	if (elimWanted)
		ElimPersistMarkChanged();
	const float victimX = EvFloat(ev, "victim_x");
	const float victimY = EvFloat(ev, "victim_y");
	const float victimZ = EvFloat(ev, "victim_z");
	if (hunterOrJockey && airborne && melee && g_optWorldMeleeSkeet) {
		if (WorldNoticeSnapshotInfected(&g_worldMeleeSkeetNotice, ve, victimX, victimY, victimZ))
			g_worldMeleeSkeetNotice.world[2] -= 22.f;
	}
	if (hunterOrJockey && airborne && !melee && g_optWorldSkeet)
		WorldNoticeSnapshotInfected(&g_worldSkeetNotice, ve, victimX, victimY, victimZ);
	if (chargerLevel && g_optWorldLevel) {
		if (WorldNoticeSnapshotInfected(&g_worldLevelNotice, ve, victimX, victimY, victimZ))
			g_worldLevelNotice.world[2] -= 18.f;
	}

	OnKillFeedback(ev, true); // special infected — HUD kill/headshot (ci/si)
	if (g_optParry) {
		bool parryAir = airborne;
		bool parryLevel = chargerLevel;
		if (!parryAir && hunterOrJockey && (g_optParrySkeet || g_optParryMeleeSkeet)) {
			if (ve <= 0) ve = EngPlayerForUserID(EvInt(ev, "userid"));
			parryAir = VictimWasAirborne(ve, !strcmp(vn, "Jockey"));
		}
		if (!parryLevel && !strcmp(vn, "Charger") && melee && g_optParryLevel) {
			if (ve <= 0) ve = EngPlayerForUserID(EvInt(ev, "userid"));
			parryLevel = WorldNoticeChargeWindow(ve);
		}
		ScriptExtrasOnLocalKill(vn, melee, parryAir, parryLevel, hunterOrJockey);
	}
	if (!g_optKillFx) return;

	float x = EvFloat(ev, "victim_x"), y = EvFloat(ev, "victim_y"), z = EvFloat(ev, "victim_z");

	if (!strcmp(vn, "Charger")) {
		if (chargerLevel) FireFX("level", x, y, z);
		else if (hs) FireFX("crit_text", x, y, z);
		return;
	}
	if (hunterOrJockey) {
		// Only skeet / melee_skeet when actually airborne — ground melee must NOT count.
		if (airborne) {
			if (melee) FireFX(hs ? "headshot_skeet" : "melee_skeet", x, y, z);
			else if (hs) FireFX("headshot_skeet", x, y, z);
			else FireFX("skeet", x, y, z);
		} else if (hs) {
			FireFX("crit_text", x, y, z);
		}
		return;
	}
	if (hs) FireFX("crit_text", x, y, z);
}

static void OnInfectedDeath(void* ev) {
	// Witch also arrives as infected_death; CI elim prefers checkpoint ledger when ready.
	g_ciKillUndo = {};
	const bool ckptElim = CkptZombieKillsReady();
	if (g_optElim && IsLocalAttacker(ev)) {
		g_ciKillUndo.uid = EvInt(ev, "attacker", 0);
		g_ciKillUndo.valid = true;
		if (!ckptElim) {
			g_elimCi.fetch_add(1, std::memory_order_relaxed);
			g_ciKillUndo.elimCi = true;
		}
		const bool melee = EventWeaponIsMelee(ev);
		const bool hs = EvBool(ev, "headshot");
		if (!melee) {
			g_elimHsPool.fetch_add(1, std::memory_order_relaxed);
			g_ciKillUndo.elimHsPool = true;
			if (hs) {
				g_elimHs.fetch_add(1, std::memory_order_relaxed);
				g_ciKillUndo.elimHs = true;
			}
		}
		if (!ckptElim || g_ciKillUndo.elimHsPool || g_ciKillUndo.elimHs)
			ElimPersistMarkChanged();
	}
	OnKillFeedback(ev, false); // common infected — keep fullscreen kill/headshot overlays
}

static void ElimUndoCiForWitch(int uid) {
	if (!g_ciKillUndo.valid) return;
	if (g_ciKillUndo.uid != uid) {
		Log("witch-ci-undo miss uid=%d slot=%d valid=%d", uid, g_ciKillUndo.uid,
			g_ciKillUndo.valid ? 1 : 0);
		g_ciKillUndo = {};
		return;
	}
	if (g_ciKillUndo.elimCi && g_elimCi.load(std::memory_order_relaxed) > 0)
		g_elimCi.fetch_sub(1, std::memory_order_relaxed);
	if (g_ciKillUndo.elimHsPool && g_elimHsPool.load(std::memory_order_relaxed) > 0)
		g_elimHsPool.fetch_sub(1, std::memory_order_relaxed);
	if (g_ciKillUndo.elimHs && g_elimHs.load(std::memory_order_relaxed) > 0)
		g_elimHs.fetch_sub(1, std::memory_order_relaxed);
	if (g_ciKillUndo.tabCi)
		TabBoardUncountCiKill(uid);
	if (g_ciKillUndo.elimCi || g_ciKillUndo.elimHsPool || g_ciKillUndo.elimHs)
		ElimPersistMarkChanged();
	Log("witch-ci-undo uid=%d elim=%d/%d/%d tab=%d", uid,
		g_ciKillUndo.elimCi ? 1 : 0, g_ciKillUndo.elimHsPool ? 1 : 0,
		g_ciKillUndo.elimHs ? 1 : 0, g_ciKillUndo.tabCi ? 1 : 0);
	g_ciKillUndo = {};
}

static void OnMeleeKill(void* ev) {
	if (!ev) return;
	RefreshLocalUserId();
	const int uid = EvInt(ev, "userid", 0);
	if (uid <= 0) return;
	bool local = false;
	if (g_localUserId > 0 && uid == g_localUserId) local = true;
	else if (EngPlayerForUserID(uid) == EngLocal()) local = true;
	// Stamp every networked melee_kill (teammate too) for EventWeaponIsMelee.
	g_meleeKillAt = GetTickCount();
	g_meleeKillUid = uid;
	g_meleeKillEnt = EvInt(ev, "entityid", 0);
	(void)local;
}

static void OnTongue(void* ev) {
	TongueCutHudOnPullStopped(ev); // 先判自身开关；不受击杀特效/世界提示开关影响
	const bool wantTongueFx = g_optKillFx || g_optWorldTongueCut;
	const bool wantParry = g_optParry && g_optParryTongue;
	if (!wantTongueFx && !wantParry) return;
	RefreshLocalUserId();
	if (EvInt(ev, "release_type") != 4) return;
	if (EvInt(ev, "userid") != EvInt(ev, "victim")) return;
	int cutUid = EvInt(ev, "userid");
	if (g_localUserId > 0) {
		if (cutUid != g_localUserId) return;
	} else if (EngPlayerForUserID(cutUid) != EngLocal()) {
		return;
	}
	if (wantParry) ScriptExtrasOnTongueCut();
	if (!wantTongueFx) return;
	int se = EngPlayerForUserID(EvInt(ev, "smoker"));
	void* e = (se > 0) ? EntGet(se) : nullptr;
	if (!EntReadable(e) || g_offOrigin < 0 || g_offOrigin > 0x4000) return;
	float* o = (float*)((uint8_t*)e + g_offOrigin);
	if (!PtrCommitted(o)) return;
	if (g_optWorldTongueCut
		&& WorldNoticeSnapshotInfected(&g_worldTongueCutNotice, se, o[0], o[1], o[2]))
		g_worldTongueCutNotice.world[2] += 28.f;
	if (g_optKillFx)
		FireFX("tongue_cut", o[0], o[1], o[2] + 64.f);
}

// =============================================================================
// HandleEvent — game event callback.
// Record state or push a bounded queue. No Trace, particles, disk, or engine draw.
// =============================================================================
static void MainUiHubServerSpawn(void* ev) {
 EscUiSetServerMax(std::max(0,std::min(64,EvInt(ev,"maxplayers",0))));
 MainUiServerRecord row{};
 if((g_optMainMenuUi||EscUiEnabled()) && SkeetoFeaturesOn()){
 const char* address=EvStr(ev,"address","");const char* name=EvStr(ev,"hostname","");
 if(address&&address[0]){int port=EvInt(ev,"port",27015);if(port<1||port>65535)port=27015;
  if(strchr(address,':'))strncpy_s(row.address,address,_TRUNCATE);else snprintf(row.address,sizeof(row.address),"%s:%d",address,port);
 }
 if(name)strncpy_s(row.name,name,_TRUNCATE);
 }
 if(TryAcquireSRWLockExclusive(&g_mainUiServerLock)){g_mainUiCurrentServer=row;g_mainUiServerGeneration.fetch_add(1,std::memory_order_release);ReleaseSRWLockExclusive(&g_mainUiServerLock);}
}
static void HandleEvent(void* ev) {
	if (!ev || !g_ready.load() || !g_run.load(std::memory_order_relaxed)) return;
	const char* n = EvName(ev);
	if (n && (!strcmp(n,"round_start") || !strcmp(n,"round_end")
		|| !strcmp(n,"game_newmap") || !strcmp(n,"map_transition") || !strcmp(n,"mission_lost")))
		TpsAimRequestReset(); // No engine access on Event thread.
	else if (n && (!strcmp(n,"player_spawn") || !strcmp(n,"player_death") || !strcmp(n,"player_team"))) {
		TpsAimOnPlayerLifecycle(EvInt(ev, "userid", 0));
	}
	if (n && !strcmp(n, "player_hurt_concise") && SkeetoFeaturesOn())
		EnqueueDamageEvent(ev); // Event thread: bounded field copy; Paint resolves and dispatches consumers.

	LastMusicOnEvent(n);
	if (n && (!strcmp(n, "round_start") || !strcmp(n, "game_newmap")))
		SafeMusicResetChapter();
	else if (n && !strcmp(n, "map_transition"))
		SafeMusicRequestTransition();
	if (n && !strcmp(n, "game_newmap"))
		g_campaignMapEpoch.fetch_add(1, std::memory_order_relaxed);
	if (n && !strcmp(n, "round_start")) g_campaignRoundReset.store(true, std::memory_order_release);
	if (n && !strcmp(n, "server_spawn")) {
		MainUiHubServerSpawn(ev);
		// Event thread: store only. Paint/LevelInit apply the lock.
		const bool vanilla = EvBool(ev, "vanilla", false);
		g_eclipseVanilla.store(vanilla ? 1 : 0, std::memory_order_relaxed);
		g_policyDirty.store(true, std::memory_order_relaxed);
		Log("server_spawn vanilla=%d (addons %s)", vanilla ? 1 : 0, vanilla ? "off" : "on");
	}
	// Life tracking must still cancel an in-flight dissolve while global Skeeto
	// features are being switched off; this only records the userid/epoch pair.
	if (n && !strcmp(n, "player_spawn"))
		ClientUxDissolveOnPlayerSpawn(ev);
	// Preserve cached HP life boundaries through a global off/on transition too.
	if (n && !strcmp(n, "player_spawn")) LocalPlayOnHpLifeEvent(ev, true);
	else if (n && !strcmp(n, "player_death")) LocalPlayOnHpLifeEvent(ev, false);
	if (!SkeetoFeaturesOn()) return;
	CrashMark(kBcEvent);
	if (!n) return;
	if (!strcmp(n, "map_transition") && g_fastLoadLocalTransitionEnabled.load(std::memory_order_acquire)
		&& g_fastLoadLocalLevel.load(std::memory_order_relaxed))
		g_fastLoadLocalTransitionPending.store(true, std::memory_order_release);
	InterlockedIncrement(&g_fireCalls);
	if (g_evtLogLeft > 0) {
		--g_evtLogLeft;
		Log("evt #%ld '%s'", (long)g_fireCalls, n);
	}
	if(g_optMainMenuUi && g_optMainUiBattleArchive && g_chapStatsSettings.enabled
		&& (!strcmp(n,"map_transition") || !strcmp(n,"finale_win")
			|| !strcmp(n,"finale_vehicle_leaving")))
		g_mainUiBattlePending = true;
	// Rescue/finale escapes often leave the session before the next Paint; capture
	// on the game thread once so the battle archive still gets the rescue chapter.
	if(g_mainUiBattlePending && g_chapStatsSettings.enabled
		&& (!strcmp(n,"finale_win") || !strcmp(n,"finale_vehicle_leaving"))) {
		ChapStatsRefreshPlayers();
		MainUiHubCaptureLive(0);
		if(g_mainUiBattleCaptured) g_mainUiBattlePending = false;
	}
	if (!strcmp(n, "mission_lost"))
		g_mainUiBattlePending = false;
	if (n && (!strcmp(n, "mission_lost")
		|| !strcmp(n, "map_transition") || !strcmp(n, "round_end")))
		LaserRoundRequestClear();
	if (g_chapStatsSettings.enabled) ChapStatsOnEvent(n, ev); // counters only; returns at once when off
	// A pending old-chapter freeze must precede timing reset on round_start.
	if(!strcmp(n,"round_start") || !strcmp(n,"game_newmap")) {
		g_mainUiBattlePending = false;
		if(g_optMainMenuUi && g_optMainUiBattleArchive && g_chapStatsSettings.enabled) {
			g_mainUiBattleStart=GetTickCount();g_mainUiBattleCaptured=false;
		}
	}
	// Pellet bursts use the attribution branch directly after shared bookkeeping.
	if (!strcmp(n, "bullet_impact")) {
		OnBulletImpact(ev);
		return;
	}
	if (!strcmp(n, "player_say")) {
		LocalPlayOnPlayerSay(ev);
	}
	else if (!strcmp(n, "player_spawn")) {
		SilentSiOnPlayerSpawn(ev);
	}
	else if (!strcmp(n, "player_death")) {
		HazHudOnSpitterDeath(ev);
		WorldNoticeOnTankKilled(ev);
		WorldNoticeOnTankSlayer(ev);
		StaggerHudOnPlayerDeath(ev);
		// KillFeed before OnDeath so VictimWasAirborne still sees g_localAirHitAt.
		KillFeedOnPlayerDeath(ev);
		OnDeath(ev);
		TabBoardOnPlayerDeath(ev);
	}
	else if (!strcmp(n, "charger_killed") || !strcmp(n, "hunter_headshot") || !strcmp(n, "jockey_headshot")) {
		KillFeedOnGoldEvent(ev, n);
	}
	else if (!strcmp(n, "infected_death")) {
		OnInfectedDeath(ev);
		if (TabBoardEnabled()) {
			const int atk = EvInt(ev, "attacker", 0);
			if (!CkptZombieKillsReady()) {
				TabBoardCountKill(atk, false);
				if (g_ciKillUndo.valid && g_ciKillUndo.uid == atk)
					g_ciKillUndo.tabCi = true;
			}
		}
	}
	else if (!strcmp(n, "melee_kill")) {
		OnMeleeKill(ev);
	}
	else if (!strcmp(n, "zombie_death")) {
		ClientUxOnZombieDeath(ev);
	}
	else if (!strcmp(n, "player_shoved")) {
		WorldNoticeOnPinShove(ev);
		StaggerHudOnPlayerShoved(ev);
		ScriptExtrasOnShove(ev);
	}
	else if (!strcmp(n, "tongue_grab")) {
		WorldNoticeOnControlStarted(ev, kWorldPinTongue);
		TongueCutHudOnGrab(ev);
	}
	else if (!strcmp(n, "lunge_pounce"))
		WorldNoticeOnControlStarted(ev, kWorldPinPounce);
	else if (!strcmp(n, "jockey_ride"))
		WorldNoticeOnControlStarted(ev, kWorldPinJockey);
	else if (!strcmp(n, "charger_carry_start")) {
		WorldNoticeOnControlStarted(ev, kWorldPinCharger);
		WorldNoticeOnChargerCharge(ev, false);
	}
	else if (!strcmp(n, "charger_pummel_start"))
		WorldNoticeOnControlStarted(ev, kWorldPinCharger);
	else if (!strcmp(n, "spit_burst")) HazHudOnSpitBurst();
	else if (!strcmp(n, "tongue_pull_stopped")) {
		WorldNoticeOnPinEnd(ev, "userid");
		OnTongue(ev);
	}
	else if (!strcmp(n, "pounce_stopped"))
		WorldNoticeOnPinEnd(ev, "userid");
	else if (!strcmp(n, "jockey_ride_end"))
		WorldNoticeOnPinEnd(ev, "rescuer");
	else if (!strcmp(n, "charger_pummel_end"))
		WorldNoticeOnPinEnd(ev, "rescuer");
	else if (!strcmp(n, "charger_carry_end"))
		WorldNoticeOnPinEnd(ev, nullptr);
	else if (!strcmp(n, "revive_success")) WorldNoticeOnReviveSuccess(ev);
	else if (!strcmp(n, "defibrillator_used")) WorldNoticeOnDefibSuccess(ev);
	else if (!strcmp(n, "player_now_it")) WorldNoticeOnBile(ev, true);
	else if (!strcmp(n, "player_no_longer_it")) WorldNoticeOnBile(ev, false);
	else if (!strcmp(n, "charger_charge_start")) WorldNoticeOnChargerCharge(ev, true);
	else if (!strcmp(n, "charger_charge_end"))
		WorldNoticeOnChargerCharge(ev, false);
	else if (!strcmp(n, "witch_spawn")) {
		LocalPlayOnWitchSpawn(ev);
		int wid = EvInt(ev, "witchid");
		if (wid <= 0) wid = EvInt(ev, "entityid");
		if (wid > 0) g_ckptWitchCachedId = wid;
		WitchRageHudNoteSpawn(wid); // atomic hint only; returns at once when the HUD is off
		WitchHpHudNoteSpawn(wid);
	}
	else if (!strcmp(n, "zombie_ignited")) {
		IgniteHudOnEvent(ev); // bounded ring write; Paint resolves names
	}
	else if (!strcmp(n, "witch_harasser_set")) {
		WitchStartleOnEvent(ev);
		const int wid = EvInt(ev, "witchid");
		if (wid > 0) g_ckptWitchCachedId = wid;
	}
	else if (!strcmp(n, "witch_killed")) {
		ElimUndoCiForWitch(EvInt(ev, "userid", 0));
		const bool localWitch = IsLocalWitchKiller(ev);
		ElimCreditWitch(ev, localWitch);
		ScriptExtrasOnWitch(localWitch);
		OnWitchKillFx(ev);
		WorldNoticeOnWitchKilled(ev);
		LocalPlayOnWitchKilled(ev);
		WitchHpHudNoteKilled();
		KillFeedOnWitchKilled(ev);
		BossDmgBoardOnWitchKilled(); // atomic stamp; Paint reads checkpoint totals
		g_ckptWitchCachedId = 0;
	}
	else if (!strcmp(n, "round_start")) {
		SilentSiClear();
		TongueCutHudClear();
		HudMapEnterStableArm("round_start");
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		ClientUxClearNoCorpseTracks();
		WorldNoticeClear();
		KillStreakHudClear();
		ClientUxClearScreenFade();
		ClientUxClearDelayedSfx();
		LocalPlayOnRoundBoundary(true);
		ClientUxDmgReset();
		ClientUxResetHealthCueArms();
		if (g_optClientNoCorpseSi || g_optClientNoCorpseCi)
			ClientUxApplyNoCorpseCvars(true);
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		RoundTimerOnStart();
		FinaleRescueHudClear();
		TankSpawnNoticeClear();
		TankRockNoticeClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		TabBoardResetCheckpointKills(true); // first ckpt sample may still hold the previous attempt
		MateAlertClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		BossDmgBoardOnRoundStart(); // Paint re-baselines checkpoint totals after entities settle
		IdleFlashlightResetState("round_start");
		IdleViewRestoreReset("round_start");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(false);
		IdleWepRestoreReset("round_start");

	}
	else if (!strcmp(n, "round_end")) {
		TabBoardResetCheckpointKills(false); // keep absolute ckpt values if the board is still painted
		SilentSiClear();
		TongueCutHudClear();
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		WorldNoticeClear();
		TankRockNoticeClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		MateAlertClear();
		KillStreakHudClear();
		LocalPlayOnRoundBoundary(false);
		XhairHideNow();
		RoundTimerOnEnd();
		FinaleRescueHudClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		IdleFlashlightResetState("round_end");
		IdleViewRestoreReset("round_end");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(true);
		IdleWepRestoreReset("round_end");
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		HudPostMissionQuietBegin("round_end");
	}
	else if (!strcmp(n, "map_transition")) {
		TabBoardResetCheckpointKills(false);
		SilentSiClear();
		TongueCutHudClear();
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		WorldNoticeClear();
		TankRockNoticeClear();
		WorldTankPredictClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		MateAlertClear();
		KillStreakHudClear();
		XhairHideNow();
		FinaleRescueHudClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		IdleFlashlightResetState("map_transition");
		IdleViewRestoreReset("map_transition");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(true);
		IdleWepRestoreReset("map_transition");
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		HudPostMissionQuietBegin("map_transition");
	}
	else if (!strcmp(n, "mission_lost")) {
		TabBoardResetCheckpointKills(true); // next attempt's first sample is the leftover base
		SilentSiClear();
		TongueCutHudClear();
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		WorldNoticeClear();
		TankRockNoticeClear();
		WorldTankPredictClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		MateAlertClear();
		KillStreakHudClear();
		ElimOnMissionLost();
		FinaleRescueHudClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		IdleFlashlightResetState("mission_lost");
		IdleViewRestoreReset("mission_lost");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(true);
		IdleWepRestoreReset("mission_lost");
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		HudPostMissionQuietBegin("mission_lost");
	}
	else if (!strcmp(n, "finale_start") || !strcmp(n, "finale_radio_start"))
		FinaleRescueHudStart(n);
	else if (!strcmp(n, "finale_radio_end") || !strcmp(n, "finale_failed"))
		FinaleRescueHudClear();
	else if (!strcmp(n, "tank_spawn")) {
		const int tid = EvInt(ev, "userid", 0);
		const int tent = tid > 0 ? EngPlayerForUserID(tid) : 0;
		if (tent > 0) g_ckptTankCachedId = tent;
		if (TankNoticeTankEnabled())
			TankSpawnNoticeTrigger();
		if (g_optFinaleRescueHud)
			FinaleRescueHudOnTankSpawn();
	}
	else if (!strcmp(n, "ability_use")) {
		TankRockNoticeOnAbilityUse(ev);
	}
	else if (!strcmp(n, "tank_rock_killed")) {
		TankRockNoticeOnRockKilled();
		ScriptExtrasOnRock(ev);
	}
	else if (!strcmp(n, "tank_killed")) {
		TankRockNoticeClearUser(EvInt(ev, "userid"));
		BossDmgBoardOnTankKilled(); // atomic stamp; Paint reads checkpoint totals
		// AI Tank often fires both player_death(Tank) and tank_killed. Credit once
		// per userid in a 3s window; do not wait 1s in Paint.
		if (g_optElim && (g_elimTankMode == 1 || IsLocalAttacker(ev))
			&& !ElimTankEventIsDup(EvInt(ev, "userid"), 1)) {
			const bool localKill = IsLocalAttacker(ev);
			if (!(CkptZombieKillsReady() && localKill)) {
				g_elimTank.fetch_add(1, std::memory_order_relaxed);
				ElimPersistMarkChanged();
			}
		}
	}
	else if (!strcmp(n, "tank_frustrated")) {
		TankRockNoticeClearUser(EvInt(ev, "userid"));
	}
	else if (!strcmp(n, "create_panic_event")) {
		if (TankNoticeHordeEnabled())
			HordeNoticeTrigger();
	}
	else if (!strcmp(n, "finale_vehicle_ready"))
		FinaleRescueHudOnVehicleReady();
	else if (!strcmp(n, "finale_vehicle_leaving") || !strcmp(n, "finale_win")) {
		FinaleRescueHudClear();
		HudPostMissionQuietBegin(n);
	}
	else if (!strcmp(n, "bot_player_replace") || !strcmp(n, "player_bot_replace")) {
		const int playerUid = EvInt(ev, "player");
		const int botUid = EvInt(ev, "bot");
		LocalPlayOnCharBotSwap(ev, n[0] == 'b');
		TeamHudOnBotSwap(n, playerUid, botUid);
		IdleSwapHudOnSwapEvent(n, playerUid, botUid);
		IdleFlashlightOnSwap(n, playerUid, botUid);
		IdleViewRestoreOnSwap(n, playerUid, botUid);
		IdlePersonRestoreOnSwap(n, playerUid, botUid);
		IdleWepRestoreOnSwap(n, playerUid, botUid);
		if (g_localUserId > 0 && (playerUid == g_localUserId || botUid == g_localUserId))
			ClientUxHealthCueOnIdleSwap();
	}
	else if (!strcmp(n, "weapon_reload")) {
		ClientUxOnWeaponReloadClank(ev);
	}
	else if (!strcmp(n, "pills_used")) {
		ClientUxOnHealFadeEvent(ev);
	}
	else if (!strcmp(n, "adrenaline_used")) {
		ClientUxOnHealFadeEvent(ev);
		const int uid = EvInt(ev, "userid");
		bool localUse = false;
		if (uid > 0 && g_localUserId > 0 && uid == g_localUserId)
			localUse = true;
		else if (uid > 0) {
			const int ent = EngPlayerForUserID(uid);
			if (ent > 0 && ent == EngLocal())
				localUse = true;
		}
		if (localUse)
			AdrenHudOnLocalUsed();
	}
}

// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)
struct SkeetoEventListener {
	virtual ~SkeetoEventListener() {}
	virtual void FireGameEvent(void* ev) { HandleEvent(ev); }
	virtual int GetEventDebugID() { return 42; }
};
static SkeetoEventListener g_pod;

static bool AddOne(const char* name) {
	if (!g_events) return false;
	auto fn = (AddListenerFn)VGet(g_events, 3);
	if (!fn || !IsExec((void*)fn)) {
		Log("AddListener fn invalid");
		return false;
	}
	bool ok = fn(g_events, &g_pod, name, false);
	if (!ok) Log("AddListener('%s') failed", name);
	return ok;
}

static void EnsureListeners() {
	if (!g_events || !g_ready.load()) return;
	// Map change may reset the manager; remove our pod first so re-register
	// does not stack duplicate handlers or repeat their FX.
	auto removeFn = (RemoveListenerFn)VGet(g_events, 5);
	if (removeFn && IsExec((void*)removeFn))
		removeFn(g_events, &g_pod);
	bool spawnEvt = AddOne("player_spawn");
	bool serverSpawnEvt = AddOne("server_spawn");
	bool sayEvt = AddOne("player_say");
	bool a = AddOne("player_death");
	bool b = AddOne("tongue_pull_stopped");
	bool e = AddOne("infected_death");
	bool meleeKillEvt = AddOne("melee_kill");
	(void)meleeKillEvt;
	bool f = AddOne("bullet_impact"); // local impact stamp + deferred CI TraceRay
	bool g = false;
	bool h = AddOne("witch_spawn");
	bool i = AddOne("witch_killed");
	bool j = AddOne("round_start");
	AddOne("game_newmap");
	bool k = AddOne("round_end");
	bool l = AddOne("bot_player_replace");
	bool m = AddOne("player_bot_replace");
	bool nReload = AddOne("weapon_reload");
	bool oEvt = AddOne("map_transition");
	bool pEvt = AddOne("mission_lost");
	bool qEvt = AddOne("pills_used");
	bool rEvt = AddOne("adrenaline_used");
	bool sEvt = AddOne("finale_start");
	bool tEvt = AddOne("finale_radio_start");
	bool uEvt = AddOne("finale_radio_end");
	bool uFailEvt = AddOne("finale_failed");
	bool vEvt = AddOne("finale_vehicle_ready");
	bool wEvt = AddOne("finale_win");
	bool xEvt = AddOne("finale_vehicle_leaving");
	bool yEvt = AddOne("tank_spawn");
	bool hordeEvt = AddOne("create_panic_event");
	bool zEvt = AddOne("player_shoved");
	bool rescueA = AddOne("revive_success");
	bool rescueB = AddOne("pounce_stopped");
	bool rescueC = AddOne("jockey_ride_end");
	bool rescueD = AddOne("charger_carry_end");
	bool rescueE = AddOne("charger_pummel_end");
	bool levelA = AddOne("charger_charge_start");
	bool levelB = AddOne("charger_charge_end");
	bool levelC = AddOne("charger_carry_start");
	bool defibEvt = AddOne("defibrillator_used");
	bool bileA = AddOne("player_now_it");
	bool bileB = AddOne("player_no_longer_it");
	bool controlA = AddOne("tongue_grab");
	bool smokerChokeEvt = AddOne("choke_start"); // chapter pin penalty, not initial tongue contact
	bool controlB = AddOne("lunge_pounce");
	bool controlC = AddOne("jockey_ride");
	bool controlD = AddOne("charger_pummel_start");
	bool witchHarass = AddOne("witch_harasser_set");
	bool spitEvt = AddOne("spit_burst");
	bool abilityUse = AddOne("ability_use");
	bool tankRockKilled = AddOne("tank_rock_killed");
	bool tankKilled = AddOne("tank_killed");
	bool tankFrustrated = AddOne("tank_frustrated");
	const bool igniteEvt = AddOne("zombie_ignited"); // IgniteHud; handler returns at once when off
	bool healEvt = AddOne("heal_success");         // chapter stats (networked, see modevents.res)
	bool incapEvt = AddOne("player_incapacitated"); // chapter stats
	const bool friendlyDamageEvt = AddOne("player_hurt_concise");
	// zombie_death: verified functional dissolve source.
	const bool zdEvt = AddOne("zombie_death");
	// CS2 kill-feed gold rows: may be absent on remote servers; handlers no-op when unused.
	AddOne("charger_killed");
	AddOne("hunter_headshot");
	AddOne("jockey_headshot");
	g_listening = spawnEvt || serverSpawnEvt || sayEvt || a || b || e || f || g || h || i || j || k || l || m || nReload || oEvt || pEvt || qEvt || rEvt || sEvt || tEvt || uEvt || uFailEvt || vEvt || wEvt || xEvt || yEvt || hordeEvt || zEvt || rescueA || rescueB || rescueC || rescueD || rescueE || levelA || levelB || levelC || defibEvt || bileA || bileB || controlA || controlB || controlC || controlD || witchHarass || spitEvt || abilityUse || tankRockKilled || tankKilled || tankFrustrated || igniteEvt || healEvt || incapEvt || friendlyDamageEvt || zdEvt || smokerChokeEvt;
	g_listenerManagerAtRegistration = g_listening ? g_events : nullptr;
}

static bool CmdLineHasFlag(const char* flag) {
	if (!flag || !flag[0]) return false;
	const char* cmd = GetCommandLineA();
	if (!cmd || !cmd[0]) return false;
	const size_t n = strlen(flag);
	for (const char* p = cmd; *p; ++p) {
		if (_strnicmp(p, flag, n) != 0) continue;
		const char next = p[n];
		const bool boundary =
			 next == 0 || next == ' ' || next == '\t' || next == '\r' || next == '\n';
		if (!boundary) continue;
		if (p > cmd) {
			const char prev = p[-1];
			if (prev != ' ' && prev != '\t' && prev != '"')
				continue;
		}
		return true;
	}
	return false;
}

static void UiLanguageInit() {
	// Startup worker, before hooks. Win32 arguments only; no engine interfaces.
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (argv) {
		for (int i = 1; i + 1 < argc; ++i) {
			if (_wcsicmp(argv[i], L"-language") != 0) continue;
			g_uiAutoEnglish = _wcsicmp(argv[i + 1], L"english") == 0;
			g_uiLanguageReady = true;
			break;
		}
		LocalFree(argv);
	}
	MenuShellLanguagePublish();
}

static int CmdLineOverride01(const wchar_t* flag) {
	if (!flag || !flag[0]) return -1;
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (!argv) return -1;
	int value = -1;
	for (int i = 1; i < argc; ++i) {
		if (_wcsicmp(argv[i], flag) != 0) continue;
		if (i + 1 < argc && !wcscmp(argv[i + 1], L"1")) value = 1;
		else if (i + 1 < argc && !wcscmp(argv[i + 1], L"0")) value = 0;
		else value = -2; // present but invalid: fall back to the saved menu setting
		break;
	}
	LocalFree(argv);
	return value;
}

static int CmdLineParticlePlatformOverride() {
	return CmdLineOverride01(L"-skeeto_particle_platform");
}

static bool LaunchOverrideEnabled(int overrideValue, bool saved) {
	return overrideValue >= 0 ? overrideValue != 0 : saved;
}

static LPTOP_LEVEL_EXCEPTION_FILTER g_prevCrashFilter = nullptr;

static bool PtrInModule(void* addr, HMODULE mod) {
	if (!addr || !mod) return false;
	const auto base = (uintptr_t)mod;
	auto dos = (IMAGE_DOS_HEADER*)base;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto nt = (IMAGE_NT_HEADERS*)(base + (DWORD)dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
	const auto p = (uintptr_t)addr;
	return p >= base && p < base + nt->OptionalHeader.SizeOfImage;
}

static bool CrashLooksLikeOurs(EXCEPTION_POINTERS* ep) {
	if (!ep || !ep->ExceptionRecord || !g_self) return false;
	if (PtrInModule(ep->ExceptionRecord->ExceptionAddress, g_self))
		return true;
	CONTEXT* ctx = ep->ContextRecord;
	if (!ctx) return false;
	if (PtrInModule((void*)(uintptr_t)ctx->Eip, g_self))
		return true;
	uintptr_t ebp = (uintptr_t)ctx->Ebp;
	for (int i = 0; i < 32; ++i) {
		if (ebp < 0x10000 || (ebp & 3)) break;
		MEMORY_BASIC_INFORMATION mbi{};
		if (!VirtualQuery((void*)ebp, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
			break;
		uintptr_t ret = *(uintptr_t*)(ebp + 4);
		if (PtrInModule((void*)ret, g_self))
			return true;
		uintptr_t next = *(uintptr_t*)ebp;
		if (next <= ebp) break;
		ebp = next;
	}
	return false;
}

static const char* CrashBcName(int bc) {
	switch (bc) {
	case kBcPaint: return "HUD paint";
	case kBcEvent: return "game event";
	case kBcHit: return "hit feedback";
	case kBcLevelInit: return "map load";
	case kBcXhair: return "crosshair";
	case kBcWorker: return "worker tick";
	case kBcSettings: return "settings";
	case kBcMenu: return "menu";
	default: return "idle";
	}
}

static LONG WINAPI SkeetoCrashFilter(EXCEPTION_POINTERS* ep) {
	static volatile LONG s_in = 0;
	if (InterlockedCompareExchange(&s_in, 1, 0) != 0)
		return EXCEPTION_CONTINUE_SEARCH;
	const DWORD code = (ep && ep->ExceptionRecord) ? ep->ExceptionRecord->ExceptionCode : 0;
	const bool skip = (code == EXCEPTION_BREAKPOINT || code == EXCEPTION_SINGLE_STEP
		|| code == 0x40010006UL || code == 0x406D1388UL);
	const bool ours = !skip && CrashLooksLikeOurs(ep);
	// A crash outside Skeeto gets at most three extra lines (faulting module and offset), only
	// while logging is on and never on a stack overflow. The EBP walk inside CrashLooksLikeOurs
	// (at most 32 frames, one VirtualQuery each) still runs for every crash, stack overflow
	// included: it is the same bounded walk the pre-P0 code used. Only the old unbounded
	// stack-word scan was removed.
	static volatile LONG s_foreignLogged = 0;
	const bool foreign = !skip && !ours && g_log && code != 0xC00000FDu
		&& InterlockedIncrement(&s_foreignLogged) <= 3;
	if (ours || foreign) {
		void* at = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionAddress : nullptr;
		const uintptr_t base = (uintptr_t)g_self;
		const uintptr_t rva = (at && base && (uintptr_t)at >= base) ? ((uintptr_t)at - base) : 0;
		const DWORD tid = GetCurrentThreadId();
		char tail[96];
		tail[0] = 0;
		if (foreign && at) {
			char mod[48] = "?";
			uintptr_t modOff = 0;
			HMODULE hm = nullptr;
			if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
					(LPCSTR)at, &hm) && hm) {
				char path[MAX_PATH];
				path[0] = 0;
				const DWORD n = GetModuleFileNameA(hm, path, MAX_PATH);
				path[MAX_PATH - 1] = 0;
				if (n) {
					const char* leaf = strrchr(path, '\\');
					strncpy_s(mod, leaf ? leaf + 1 : path, _TRUNCATE);
				}
				modOff = (uintptr_t)at - (uintptr_t)hm;
			}
			sprintf_s(tail, " foreign=%s+0x%X", mod, (unsigned)modOff);
		}
		Log("crash filter code=0x%08X tid=%lu paintTid=%lu gameThread=%d at=%p rva=+0x%X bc=%s%s",
			code, (unsigned long)tid, (unsigned long)g_paintTid,
			(g_paintTid && tid == g_paintTid) ? 1 : 0,
			at, (unsigned)rva, CrashBcName(g_crashBc.load(std::memory_order_relaxed)),
			tail);
		if (g_log) fflush(g_log);
	}
	if (g_prevCrashFilter)
		return g_prevCrashFilter(ep);
	return EXCEPTION_CONTINUE_SEARCH;
}

static void CrashInstallFilter() {
	static bool s_done = false;
	if (s_done) return;
	s_done = true;
	g_prevCrashFilter = SetUnhandledExceptionFilter(&SkeetoCrashFilter);
	Log("crash filter installed prev=%p", (void*)g_prevCrashFilter);
}

void SkeetoGameRoot(char* out, size_t n) {
	out[0] = 0;
	if (!g_self || n < 8) return;
	wchar_t root[SKT_PATH_CAP]{};
	if (SktModuleRoot(g_self, false, root))
		WideCharToMultiByte(CP_ACP, 0, root, -1, out, (int)n, nullptr, nullptr);
}

static DWORD WINAPI MainThread(LPVOID) {
	if (!SktBootstrapPinOwner()) { g_run = false; SktBootstrapAbandon(); return 0; }
	g_clientUiStopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	if (!g_clientUiStopEvent) ++g_clientUiWaitFaults; // No UI/input threads start without a wakeable stop.
	SktBootstrapMark(SKT_BOOT_WORKER);
	wchar_t bootRoot[SKT_PATH_CAP]{};
	if (!SktModuleRoot(g_self, false, bootRoot)) { g_run = false; SktBootstrapMark(SKT_BOOT_FAILED); return 0; }
	SktProbe(bootRoot, "core", "worker-start");
	ViewModelIoSetRoot(bootRoot);
	SktJoinPath(bootRoot, L"left4dead2\\skeeto\\fpb\\profiles.ini", g_fpbPath);
	EscUiConfigStartupLoad(bootRoot); // Win32-only, before ready; missing document creates no directory.
	ResolveGameDir();
	LoadSettings(); // Read the saved startup policy before native Necola can run.
	FpbLoadProfiles(); // Per-MOD body calibration; independent of skeeto_setting.ini.
	g_necolaCmdOverride = CmdLineOverride01(L"-skeeto_necola");
	g_pluginPlatformCmdOverride = CmdLineOverride01(L"-skeeto_plugin_platform");
	const bool necolaAtLaunch = LaunchOverrideEnabled(g_necolaCmdOverride, g_optNecolaAutoload);
	const bool pluginPlatformAtLaunch = LaunchOverrideEnabled(g_pluginPlatformCmdOverride, g_optPluginPlatform);
	HMODULE hOrig = SktFindNativeNecola(bootRoot, necolaAtLaunch);
	g_necolaRuntime = hOrig;
	g_dbgNecolaOrig = (hOrig != nullptr);
	SktProbe(bootRoot, "core", hOrig ? "native-necola-present"
		: necolaAtLaunch ? "native-necola-absent" : "native-necola-autoload-disabled");

	const bool hideSkeeto = CmdLineHasFlag("-hide_skeeto");
	if (hideSkeeto) {
		SktBootstrapMark(SKT_BOOT_HIDDEN);
		SktProbe(bootRoot, "core", "hidden");
		return 0;
	}

	memset(g_localAirHitAt, 0, sizeof(g_localAirHitAt));
	g_debugLogLaunch = CmdLineHasFlag("-skeeto_debug");
	LogOpenIfEnabled();
	if (g_necolaCmdOverride == -2)
		Log("necola autoload: invalid -skeeto_necola value; using saved=%d", g_optNecolaAutoload ? 1 : 0);
	else if (g_necolaCmdOverride >= 0)
		Log("necola autoload: command-line override=%d saved=%d", g_necolaCmdOverride, g_optNecolaAutoload ? 1 : 0);
	if (g_pluginPlatformCmdOverride == -2)
		Log("plugin platform: invalid -skeeto_plugin_platform value; using saved=%d", g_optPluginPlatform ? 1 : 0);
	else if (g_pluginPlatformCmdOverride >= 0)
		Log("plugin platform: command-line override=%d saved=%d", g_pluginPlatformCmdOverride, g_optPluginPlatform ? 1 : 0);
	CrashGuardBootstrap();
	g_cacheOffloadLaunch=g_optCacheOffload;
	if(g_cacheOffloadLaunch){
		skeeto_cache::StartWorker(true,bootRoot);
	}
	UiLanguageInit();
	MainUiLayoutReset(); // Generate defaults after ini/launch language initialization.
	{char root[MAX_PATH]{};SkeetoGameRoot(root,sizeof(root));MainUiServicesInit(root);MainUiConfigStartupLoad();}
	g_elimPersistActive.store(g_optElim && g_elimMode == 3, std::memory_order_release);
	ElimPersistLoad();
	g_skeetoParticlePlatformCmdOverride = CmdLineParticlePlatformOverride();
	if (g_skeetoParticlePlatformCmdOverride >= 0)
		Log("particle platform: command-line override=%d saved=%d",
			g_skeetoParticlePlatformCmdOverride, g_optSkeetoParticlePlatform ? 1 : 0);
	else if (g_skeetoParticlePlatformCmdOverride == -2)
		Log("particle platform: invalid -skeeto_particle_platform value; using saved=%d",
			g_optSkeetoParticlePlatform ? 1 : 0);
	BackgroundApplyConfig();
	if (g_optBackgroundEngine
		&& g_backgroundCoreInitialized.load(std::memory_order_acquire))
		SkeetoBackgroundPreloadLoose();
	Log("==== Skeeto proxy boot (DIY styles) ====");
	if (hOrig)
		Log("native Necola reused/loaded (Steam-compatible coexistence)");
	else if (g_optNecolaAutoload)
		Log("native Necola not present/recognized — Skeeto-only");
	else
		Log("native Necola auto-loading disabled — Skeeto-only");
	SkeetoBootstrapMigrationNoticeOnce();
	CrashInstallFilter();
	Log("gameDir=%s (catalog waits for IFileSystem GAME / LevelInit)", g_gameL4d2Dir);

	DWORD particleChainDeadline = 0;
	for (int i = 0; i < 180; ++i) {
		// ICvar/ConCommand must be ready before the game's autoexec is consumed;
		// the normal bootstrap below intentionally waits longer for other systems.
		if (!g_engine && GetModuleHandleA("engine.dll"))
			g_engine = GetIface("engine.dll", "VEngineClient013");
		if (!g_cvar && GetModuleHandleA("vstdlib.dll"))
			g_cvar = GetIface("vstdlib.dll", "VEngineCvar007");
		if (g_cvar && GetModuleHandleA("client.dll")) {
			RegisterSkeetoCvarCommands();
			RegisterSkeetoBackgroundVolumeConVar();
			RegisterSkeetoAudioMixerConVars();
		}
		// Must be armed before client.dll builds its first particle manifest. The
		// installer is a no-op unless the user enabled this option before launch.
		InstallSkeetoParticleManifestHook();
		if ((g_optBackgroundEngine||g_optMainMenuUi||g_nativeUiWanted.load(std::memory_order_relaxed)||g_mainUiBackgroundOnly.load(std::memory_order_relaxed)) && !g_backgroundEarlyPaintHooked && GetModuleHandleA("engine.dll")
			&& GetModuleHandleA("gameui.dll") && GetModuleHandleA("vguimatsurface.dll")) {
			if (!g_engine)
				g_engine = GetIface("engine.dll", "VEngineClient013");
			InstallBackgroundEarlyPaintHook();
		}
		if (GetModuleHandleA("serverbrowser.dll") && GetModuleHandleA("client.dll") && GetModuleHandleA("engine.dll")) {
			// Necola's supported manifest hook is installed by its own startup worker
			// once serverbrowser is ready. Give that one bounded 1.5s window to
			// appear, then chain it; no game interfaces or filesystem APIs are used
			// while waiting.
			if (SkeetoParticlePlatformEffectiveEnabled() && g_dbgNecolaOrig
				&& !g_skeetoParticleManifestHookInstalled
				&& !g_skeetoParticleManifestInstallRefused) {
				const DWORD now = GetTickCount();
				if (!particleChainDeadline) particleChainDeadline = now + 1500;
				if ((int32_t)(particleChainDeadline - now) > 0) {
					Sleep(25);
					continue;
				}
			}
			break;
		}
		Sleep(500);
	}
	if ((g_optBackgroundEngine||g_optMainMenuUi||g_nativeUiWanted.load(std::memory_order_relaxed)||g_mainUiBackgroundOnly.load(std::memory_order_relaxed)) && !g_backgroundEarlyPaintHooked && GetModuleHandleA("gameui.dll")) {
		if (!g_engine)
			g_engine = GetIface("engine.dll", "VEngineClient013");
		InstallBackgroundEarlyPaintHook();
	}
	Sleep(2500);
	// A final no-op-safe attempt covers late Necola initialization without
	// extending the regular Skeeto bootstrap beyond its existing delay.
	InstallSkeetoParticleManifestHook();

	// A marker left by the startup updater may be opened immediately. Workshop
	// download monitoring itself runs later on this worker, never in Paint.
	SkeetoWorkshopTryOpenChangelog();

	g_engine = GetIface("engine.dll", "VEngineClient013");
	g_events = GetIface("engine.dll", "GAMEEVENTSMANAGER002");
	g_entlist = GetIface("client.dll", "VClientEntityList003");
	g_trace = GetIface("engine.dll", "EngineTraceClient003");
	g_engineSound = GetIface("engine.dll", "IEngineSoundClient003");
	g_cvar = GetIface("vstdlib.dll", "VEngineCvar007");
	Log("engine=%p events=%p entlist=%p trace=%p engSound=%p cvar=%p",
		g_engine, g_events, g_entlist, g_trace, g_engineSound, g_cvar);

	// A missing required interface must not publish ready or install entity consumers.
	// Optional interfaces retain their existing per-feature fallback paths.
	if (!g_engine || !g_entlist) {
		Log("core startup stopped: required engine/entity interface missing");
		SktBootstrapMark(SKT_BOOT_FAILED);
	} else {
		UnlockOverlayCommand();
		XhairEngineUnlockCvars();
		RegisterSkeetoBackgroundVolumeConVar();
		RegisterSkeetoAudioMixerConVars();
		RegisterSkeetoMenuCommand();
		ListenLocalCsEnsure();
		FxHpCsEnsure();
		Log("menu: Win32 overlay (GDI); [ key or: bind <key> skeeto_menu");

		const char* dispPat =
			"55 8B EC 8B 45 08 50 E8 ?? ?? ?? ?? 8B 4D 1C 8B 55 18 51 8B 4D 14 52 8B";
		uintptr_t dispHits[8]{};
		int dispCount = CountPat("client.dll", dispPat, dispHits, 8);
		Log("DispatchParticleEffect pattern hits=%d", dispCount);
		for (int i = 0; i < dispCount && i < 8; ++i)
			Log("  hit[%d]=%p", i, (void*)dispHits[i]);
		// Ambiguous match > refuse (historically hits=1). Wrong first-hit would crash on first FX.
		uintptr_t disp = (dispCount == 1) ? dispHits[0] : 0;
		if (disp && IsExec((void*)disp)) {
			g_dispatch = (DispatchParticleFn)disp;
			Log("DispatchParticleEffect=%p", (void*)disp);
		} else {
			Log("ERROR: DispatchParticleEffect not found (need exactly 1 hit, got %d)", dispCount);
		}

		uintptr_t prec = FindPat("client.dll",
			"55 8B EC 8B 0D ?? ?? ?? ?? 85 C9 75 07 B8");
		if (prec && IsExec((void*)prec)) {
			g_precache = (PrecacheParticleFn)prec;
			Log("PrecacheParticleSystem=%p", (void*)prec);
		} else {
			Log("ERROR: PrecacheParticleSystem not found");
		}

		uintptr_t findPs = FindPat("client.dll",
			"55 8B EC 51 53 8B 5D 08 56 8B B1 8C");
		if (findPs && IsExec((void*)findPs)) {
			g_findParticle = (FindParticleFn)findPs;
			Log("FindParticleSystem=%p", (void*)findPs);
		} else {
			Log("WARN: FindParticleSystem not found");
		}

		// mov ecx, [CParticleSystemMgr]; from Necola Offsets.cpp
		uintptr_t mgrRef = FindPat("client.dll", "0C 8B 0D ?? ?? ?? ?? 52 50 E8");
		if (mgrRef) {
			uint32_t absPtr = *(uint32_t*)(mgrRef + 3);
			if (absPtr) {
				g_particleMgr = *(void**)absPtr;
				Log("ParticleSystemMgr=%p (via %p)", g_particleMgr, (void*)(uintptr_t)absPtr);
			}
		} else {
			Log("WARN: ParticleSystemMgr pointer not found");
		}

		ResolveNetvars();
		WeaponCapacityResolve();
		Log("m_fFlags=%d m_vecOrigin=%d m_vecOriginCommon=%d m_iTeamNum=%d m_iHealth=%d m_lifeState=%d m_vecViewOffset=%d m_isIncapacitated=%d m_iObserverMode=%d owner=%d wepOwner=%d wepId=%d modelIdx=%d",
			g_offFlags, g_offOrigin, g_offOriginCommon, g_offTeam, g_offHealth, g_offLifeState, g_offViewOffset,
			g_offIsIncapacitated, g_offObserverMode, g_offOwnerEntity, g_offWeaponOwner, g_offWeaponID, g_offModelIndex);

		g_ready = true;
		SktBootstrapMark(SKT_BOOT_READY);
		SktProbe(bootRoot, "core", "ready");
		EnsureListeners();
		EnsureClientLevelHooks();
		Log("ready listening=%d (worker: no engine APIs after Paint owns thread)", g_listening ? 1 : 0);
		skplugins::Start(bootRoot,pluginPlatformAtLaunch); // One-shot, off before filesystem work; core is already ready.

		bool wasInGame = false;
		bool wasConnected = false;
		int tick = 0;
		while (g_run.load(std::memory_order_relaxed)) {
			CrashMark(kBcWorker);
			BackgroundLifecyclePump();
			// Filesystem-only workshop monitor. No engine API / cvar / ClientCmd here.
			SkeetoWorkshopUpdatePump();
			// Edit-keys list file sync (Win32 only; jobs posted by KbListSectionTick).
			KbListSectionWorkerPump();
			ViewModelWorkerPump();
			EscUiWorkerPump(); // One bounded DLL-owned configuration snapshot, no Source calls.
			MainUiServicesWorkerPump(); // bounded Win32/UDP jobs; never Source APIs
			MemoryHudWorkerPump(); // bounded Windows-only address-space scan
			if (g_elimPersistLoadPending.exchange(false, std::memory_order_acq_rel))
				ElimPersistLoad();
			if (g_elimPersistSavePending.exchange(false, std::memory_order_acq_rel))
				ElimPersistSaveWorker();
			// Quitting / module teardown: stop touching engine interfaces (L4N otherwise
			// reports a "crash" dialog on intentional exit).
			if (!GetModuleHandleA("engine.dll") || !GetModuleHandleA("client.dll"))
				break;
			{
				HWND gw = (g_gameHwnd && IsWindow(g_gameHwnd)) ? g_gameHwnd : FindGameWindow();
				if (gw) {
					g_gameHwnd = gw;
					g_sawGameWindow = true;
				} else if (g_sawGameWindow)
					break; // Valve001 gone = Host_Shutdown; GetModuleHandle still succeeds
			}
			if (g_engine && !IfaceAlive(g_engine))
				break;

			// §21/§26 working shape: after Paint owns the game thread, worker must not
			// call Eng*/ListenPump/Sample/XhairTick (ClientCmd/cvar/entity). Keep light
			// Win32 park + session edges on atomics here — do NOT dump that onto Paint.
			const bool paintOwns = g_paintTid != 0;
			bool connected = false;
			bool ingame = false;
			if (paintOwns) {
				connected = g_paintConnected.load(std::memory_order_relaxed);
				ingame = g_paintInGame.load(std::memory_order_relaxed);
			} else {
				connected = g_engine && EngConnected();
				ingame = g_engine && EngInGame();
				TickPurePolicy(connected, ingame);
				ListenPump();
			}

			if (ingame && !wasInGame) {
				if (g_elimPersistActive.load(std::memory_order_acquire))
					ElimPersistSaveWorker();
				IdleSwapHudClearQuiet();
				g_localUserId = -1;
				MenuForceClose();
				g_ciStreak = 0;
				g_siStreak = 0;
				g_ciStreakLastKillAt = 0;
				g_siStreakLastKillAt = 0;
				if (!paintOwns)
					RefreshLocalUserId();
				if (paintOwns) {
					// LevelInit normally queued the same reset already. Only provide a
					// fallback when that hook was unavailable/missed; do not refresh the
					// event listener twice on every ordinary chapter.
					const DWORD levelAt = g_levelInitResetRequestedAt.load(std::memory_order_relaxed);
					const DWORD now = GetTickCount();
					if (!levelAt || now - levelAt > 10000u) {
						g_mapEnterGameThreadResetPending.store(true, std::memory_order_release);
						g_mapEnterCvarReapplyPending.store(true, std::memory_order_release);
						g_overlayBoundaryClearPending.store(true, std::memory_order_release);
					}
				}
				else {
					// Before EngineVGui::Paint owns the game thread this is the legacy
					// startup path; there is no concurrent Paint/event-manager mutation.
					ClearFeedbackQueuesOnMapBoundary();
					ResetHealthCache();
					EnsureListeners();
				}
				g_spawnQuietUntil.store(GetTickCount() + 3000, std::memory_order_relaxed);
				g_offSurvCharServer = -1;
				Log("map enter observed: reset=%s styles=%d ci=%s si=%s localUid=%d",
					paintOwns ? "paint-pending/coalesced" : "startup-direct",
					DlcGetCatalog()->count,
					DlcGetSelected("ci")[0] ? DlcGetSelected("ci") : "off",
					DlcGetSelected("si")[0] ? DlcGetSelected("si") : "off",
					g_localUserId);
			}
			if (!ingame && wasInGame) {
				g_hitDetectArmed = false;
				g_hitDetectEnableAt = 0;
				g_ciStreak = 0;
				g_siStreak = 0;
				g_ciStreakLastKillAt = 0;
				g_siStreakLastKillAt = 0;
				MenuForceClose();
				XhairHideNow();
			}
			if (!connected && wasConnected) {
				if (g_elimPersistActive.load(std::memory_order_acquire)) {
					ElimPersistSaveWorker();
				} else {
					ElimResetCounts();
					g_elimLastMap[0] = 0;
				}
			}
			wasInGame = ingame;
			wasConnected = connected;
			// Win32 park / nudge only (atomics when paintOwns). Paint also MenuTick for draw path.
			MenuTick();
			if (!paintOwns)
				XhairTick();
			if (ingame && SkeetoFeaturesOn()) {
				if (g_hitDetectEnableAt && (LONG)(GetTickCount() - g_hitDetectEnableAt) >= 0 && !g_hitDetectArmed.load()) {
					g_hitDetectArmed = true;
					g_hitDetectEnableAt = 0;
					Log("recv-hit ARMED");
				}
				if (!paintOwns)
					Sample();
				++tick;
				if (!paintOwns && (tick % 40) == 0)
					RefreshLocalUserId();
				if ((tick % 200) == 0) {
					HWND hFg = nullptr, hFocus = nullptr, hCap = nullptr;
					InputFocusSample(&hFg, &hFocus, &hCap);
					char fgc[64]{}, foc[64]{}, capc[64]{};
					HwndClassShort(hFg, fgc, 64);
					HwndClassShort(hFocus, foc, 64);
					HwndClassShort(hCap, capc, 64);
					Log("heartbeat calls=%ld local=%d life=%d team=%d obs=%d incap=%d localUid=%d hitArmed=%d streak=%d ci=%s si=%s v=%s pureOff=%d listen=%d tick=%d menu=%d park=%d fg=%s focus=%s cap=%s",
						(long)g_fireCalls,
						g_dbgLocalEnt.load(std::memory_order_relaxed),
						g_dbgLifeState.load(std::memory_order_relaxed),
						g_dbgLocalTeam.load(std::memory_order_relaxed),
						g_dbgObsMode.load(std::memory_order_relaxed),
						g_dbgIncap.load(std::memory_order_relaxed),
						g_localUserId, g_hitDetectArmed.load() ? 1 : 0,
						g_siStreak,
						DlcGetSelected("ci")[0] ? DlcGetSelected("ci") : "off",
						DlcGetSelected("si")[0] ? DlcGetSelected("si") : "off",
						SKEETO_VERSION, SkeetoFeaturesOn() ? 0 : 1,
						ListenIsHost() ? 1 : 0, g_optLocalTick,
						g_menuVisible ? 1 : 0, g_menuParked ? 1 : 0,
						fgc, foc, capc);
				}
			} else {
				++tick;
				if (!g_paintTid && (!g_enginePaintHookLogged || !g_levelInitHookLogged))
					EnsureClientLevelHooks();
			}
			Sleep(50);
		}
	}

	// Stop owned desktop/input activity before any IO or foreign-module teardown.
	g_run.store(false, std::memory_order_release);
	g_ready.store(false, std::memory_order_release);
	if (g_clientUiStopEvent) SetEvent(g_clientUiStopEvent);
	HoldSemiRequestStop();
	HoldSemiReleaseOwnedInput();
	XhairShutdown();
	skeeto_cache::StopWorker();
	ViewModelWorkerPump(); // Finish a posted profile snapshot; no game-owned state reads.
	SktCvarFlushPins(true);
	EscUiWorkerPump(); // Finish a posted ESC document; never restore game-owned panels here.
	if (g_elimPersistLoadPending.exchange(false, std::memory_order_acq_rel))
		ElimPersistLoad();
	if (g_elimPersistSavePending.exchange(false, std::memory_order_acq_rel)
		|| g_elimPersistActive.load(std::memory_order_acquire))
		ElimPersistSaveWorker();
	MainUiServicesShutdown();
	SkeetoWorkshopUpdateShutdown();
	// RecvProps, renderer slots and cvar vtables belong to game DLLs, which may
	// already be gone here. Runtime option edges retain their live-thread cleanup.
	// Loading patches restore only at live game-thread option edges. The worker
	// can reach here after engine/filesystem unload; never write those addresses.
	g_ready = false;
	if (g_backgroundCoreInitialized.load(std::memory_order_acquire))
		SkeetoBackgroundSignalStop();
	MenuForceClose();
	MenuDestroyWindow();
	SkeetoSafeMusicShutdown();
	SkeetoLastMusicShutdown();
	if (g_backgroundCoreInitialized.exchange(false, std::memory_order_acq_rel))
		SkeetoBackgroundShutdown();
	Log("worker exit (clean shutdown)");
	LogClose();
	return 0;
}


bool HitFeedbackMenuParticlePlatformEffective() { return SkeetoParticlePlatformEffectiveEnabled(); }
int HitFeedbackMenuParticlePlatformCmdOverride() { return g_skeetoParticlePlatformCmdOverride; }
bool HitFeedbackMenuCatalogRecoveryDone() { return g_feedbackCatalogRecoveryDone; }
void HitFeedbackMenuCycleStreakWindow() { CycleFeedbackStreakWindow(); }
void HitFeedbackMenuPrecache(const char* reason) {
	if (g_engine && EngInGame() && !EngDrawingLoading())
		PrecacheSelectedParticles(reason);
}
void HitFeedbackMenuOnKillFxEnabled() {
	if (g_engine && EngInGame() && !EngDrawingLoading())
		PrecacheSelectedParticles("menu-selection");
}
void HitFeedbackMenuOnIconDisabled() {
	if (g_overlayClearAt)
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
}
void HitFeedbackMenuOnBloodSplatDisabled() {
	g_bloodSplatDue.store(0, std::memory_order_release);
}
void HitFeedbackMenuResetStyleStreaks() {
	g_ciStreak = 0;
	g_siStreak = 0;
	g_ciStreakLastKillAt = 0;
	g_siStreakLastKillAt = 0;
}
void HitFeedbackMenuNoteBottom(int designY) { MenuNoteBottom(designY); }

BOOL APIENTRY ClientRuntimeDllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
	if (reason == DLL_PROCESS_ATTACH) {
		// Reject a second physical copy before any worker or hook is started.
		// The loader unmaps this rejected image instead of retaining a dummy DLL.
		if (!SktBootstrapClaim(hModule)) return FALSE;
		g_self = hModule;
		DisableThreadLibraryCalls(hModule);
		g_run = true;
		if (HANDLE t = CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr))
			CloseHandle(t);
		else { g_run = false; SktBootstrapAbandon(); }
	} else if (reason == DLL_PROCESS_DETACH) {
		if (!SktBootstrapOwnsRuntime()) return TRUE;
		if (!lpReserved) {
			LaserRoundRestoreProxy(); ThrowNoticeRestoreProxy(); CrashGuardRestoreIndexEntry();
		}
		// Stop worker before CRT/engine teardown. Do not Wait here (DllMain deadlock risk).
		g_run = false;
		g_ready = false;
		if (g_clientUiStopEvent) SetEvent(g_clientUiStopEvent);
		if (g_backgroundCoreInitialized.load(std::memory_order_acquire))
			SkeetoBackgroundSignalStop();
		(void)lpReserved;
	}
	return TRUE;
}

extern "C" __declspec(dllexport) void necola_export() {}
extern "C" __declspec(dllexport) const SktBootstrapIdentity* __cdecl SkeetoBootstrapQuery() {
	return &sktBootstrapIdentity;
}
