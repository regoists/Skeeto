"""Phase F-extra wave 11: sound/level-init/world names, paint boundary, crash guard, team leftovers."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"
TEAM_CPP = CORE / "skeeto_team_hud.cpp"
HOST_H = CORE / "skeeto_host.h"


def line_of(lines: list[str], needle: str, start: int = 1) -> int:
    for i in range(start - 1, len(lines)):
        if needle in lines[i]:
            return i + 1
    raise ValueError(f"marker not found: {needle!r}")


def find_block_end(lines: list[str], start_line: int) -> int:
    depth = 0
    started = False
    for i in range(start_line - 1, len(lines)):
        for ch in lines[i]:
            if ch == "{":
                depth += 1
                started = True
            elif ch == "}":
                depth -= 1
        if started and depth == 0:
            return i + 1
    raise ValueError(f"block end not found from line {start_line}")


def extract_lines(lines: list[str], lo: int, hi: int) -> str:
    return "".join(lines[lo - 1 : hi])


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_fire_gate_hud.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        if anchor in text:
            text = text.replace(anchor, anchor + "\n" + line, 1)
        else:
            anchor2 = '    <ClCompile Include="core\\skeeto_team_hud.cpp" />'
            text = text.replace(anchor2, anchor2 + "\n" + line, 1)
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def demote_static(body: str, names: list[str]) -> str:
    for name in names:
        body = body.replace(f"static void {name}(", f"void {name}(")
        body = body.replace(f"static bool {name}(", f"bool {name}(")
        body = body.replace(f"static int {name}(", f"int {name}(")
    return body


def patch_runtime(text: str) -> str:
    inserts = [
        (
            '#include "skeeto_fire_gate_hud.h"\n',
            '#include "skeeto_fire_gate_hud.h"\n'
            '#include "skeeto_catalog_precache.h"\n'
            '#include "skeeto_sound_volume_runtime.h"\n'
            '#include "skeeto_level_init_client.h"\n'
            '#include "skeeto_paint_boundary.h"\n'
            '#include "skeeto_crash_guard_runtime.h"\n'
            '#include "skeeto_reload_progress.h"\n',
        ),
    ]
    for old, new in inserts:
        if "skeeto_reload_progress.h" not in text and old in text:
            text = text.replace(old, new, 1)

    for old in [
        "static void FeedbackCatalogPump();",
        "static void PrecacheSelectedParticles(const char* reason);",
        "static void InstallSoundVolumeInternalHook();",
        "static void InstallSoundStartVolumeHook();",
        "static void InstallGunfireVolumeHook();",
        "static void InstallMenuKeyEatOnce();",
        "static void AudioMixerSyncFromConVars();",
        "static void WorldNamesStockPaintTick();",
        "static void CrashGuardGamePump();",
        "static void CrashGuardBootstrap();",
        "static void ShoveHudPaint();",
        "static bool ReloadProgressSample(bool* reloadOut, float* reloadFracOut, float* fireRemainOut);",
        "static void* LocalActiveWeaponEnt();",
    ]:
        text = text.replace(old, "")

    text = text.replace(
        "static void SurvivorGlowTick(bool force = false);",
        "",
    )
    text = text.replace(
        "static bool SurvivorGlowUnhook();",
        "",
    )
    return text


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)

    catalog_lo = line_of(lines, "static int ListenReadAirAccel() {")
    catalog_hi = line_of(lines, "bool VtProtectWrite(void** slot, void* neu, void** prevOut) {") - 1

    sound_lo = line_of(lines, "static bool SoundSampleContains(const char* sample, const char* needle) {")
    sound_hi = line_of(lines, "// Necola eats 0") - 1

    menu_key_lo = line_of(lines, "// Necola eats 0")
    menu_key_hi = line_of(lines, "static bool __fastcall Hooked_ServerLevelInit") - 1

    level_lo = line_of(lines, "// Do NOT hook LevelShutdown (exit dialog).")
    level_hi = find_block_end(lines, line_of(lines, "static void __fastcall Hooked_LevelInitPreEntity"))

    boundary_lo = line_of(lines, "// Hide stock HUD in pieces. Never set WEAPONSELECTION")
    boundary_hi = line_of(lines, "struct SurfFillBatchScope {") - 1

    team_lo = line_of(lines, "// TeamHud — teammate cards / gather / name cache.")
    team_hi = line_of(lines, "struct CrashGuardPatch {") - 1

    crash_lo = line_of(lines, "struct CrashGuardPatch {")
    crash_hi = find_block_end(lines, line_of(lines, "static void SkCmd_CrashGuardStatus(int*) {"))

    team2_lo = line_of(lines, "int g_teamHudSetCached = 0; // 0 unknown, 1 L4D1 vanilla, 2 L4D2")
    team2_hi = find_block_end(lines, line_of(lines, "static void SurvivorGlowTick(bool force) {"))

    reload_lo = line_of(lines, "static void* LocalActiveWeaponEnt() {")
    reload_hi = find_block_end(lines, line_of(lines, "static bool FireGateHudSample"))

    sound_install_lo = line_of(lines, "static void UninstallSoundVolumeInternalHook() {")
    sound_install_hi = find_block_end(
        lines, line_of(lines, "static void InstallSoundStartVolumeHook() {")
    )

    catalog_body = extract_lines(lines, catalog_lo, catalog_hi)
    catalog_body = demote_static(
        catalog_body,
        ["PrecacheSelectedParticles", "FeedbackCatalogPump", "PtWarmBuildSelected", "PtWarmEnqueue"],
    )

    sound_body = extract_lines(lines, sound_lo, sound_hi)
    sound_body += extract_lines(lines, menu_key_lo, menu_key_hi)
    sound_body = demote_static(
        sound_body,
        [
            "AudioMixerSyncFromConVars",
            "InstallGunfireVolumeHook",
            "InstallMenuKeyEatOnce",
            "UninstallGunfireVolumeHook",
        ],
    )

    level_body = extract_lines(lines, level_lo, level_hi)
    level_body = level_body.replace("static void __fastcall Hooked_LevelInitPreEntity", "void __fastcall Hooked_LevelInitPreEntity")
    level_body = level_body.replace("static bool __fastcall Hooked_ServerLevelInit", "bool __fastcall Hooked_ServerLevelInit")
    level_body = level_body.replace("static void __fastcall Hooked_ServerLevelShutdown", "void __fastcall Hooked_ServerLevelShutdown")

    boundary_body = extract_lines(lines, boundary_lo, boundary_hi)
    boundary_body = demote_static(
        boundary_body,
        [
            "WorldNamesStockPaintTick",
            "PaintCacheLocalPawn",
            "PumpGameThreadMapEnterReset",
            "PumpBoundaryOverlayClear",
            "ClientUxApplyMapStableCvars",
            "IdleSwapHudClearQuiet",
            "IdleSwapHudBeginQuiet",
            "HudPostMissionQuietClear",
        ],
    )

    crash_body = extract_lines(lines, crash_lo, crash_hi)
    crash_body = demote_static(
        crash_body,
        [
            "CrashGuardGamePump",
            "CrashGuardBootstrap",
            "CacheOffloadGamePump",
            "MemProbeGamePump",
        ],
    )

    team_body = extract_lines(lines, team_lo, team_hi)
    team_body += extract_lines(lines, team2_lo, team2_hi)
    team_body = team_body.replace("static void* EntFromHandleSlot", "static void* EntFromHandleSlot")
    team_body = team_body.replace("static void WeaponCapacityResolve()", "void WeaponCapacityResolve()")
    team_body = team_body.replace("static bool WeaponHasDualPistols", "static bool WeaponHasDualPistols")
    team_body = demote_static(team_body, ["SurvivorGlowTick", "SurvivorGlowUnhook", "SurvivorGlowEnsureHook"])

    reload_body = extract_lines(lines, reload_lo, reload_hi)
    reload_body = reload_body.replace("static void* LocalActiveWeaponEnt", "static void* LocalActiveWeaponEnt")
    reload_body = reload_body.replace("static bool FireGateHudSample", "static bool FireGateHudSample")

    sound_install = extract_lines(lines, sound_install_lo, sound_install_hi)
    sound_install = demote_static(
        sound_install,
        ["InstallSoundVolumeInternalHook", "InstallSoundStartVolumeHook", "UninstallSoundVolumeInternalHook", "UninstallSoundStartVolumeHook"],
    )

    remove = [
        (catalog_lo, catalog_hi),
        (sound_lo, menu_key_hi),
        (level_lo, level_hi),
        (boundary_lo, boundary_hi),
        (team_lo, team_hi),
        (team2_lo, team2_hi),
        (crash_lo, crash_hi),
        (reload_lo, reload_hi),
        (sound_install_lo, sound_install_hi),
    ]

    new_runtime = patch_runtime("".join(remove_ranges(lines, remove)))

    (CORE / "skeeto_catalog_precache.h").write_text(
        """#pragma once
void FeedbackCatalogPump();
void PrecacheSelectedParticles(const char* reason);
const char* NormSoundSample(const char* relativePath);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_catalog_precache_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern void* g_paintConnected;
extern void* g_paintInGame;
extern void* g_paintLoading;
extern char g_gameL4d2Dir[];
extern std::atomic_bool g_run;
extern bool g_menuVisible;
extern bool g_menuParked;
extern int g_menuPage;
extern bool g_feedbackCatalogRecoveryDone;
extern bool g_feedbackCatalogRecoveryRunning;
extern DWORD g_feedbackCatalogReadAt;
extern int g_feedbackCatalogMountState;
extern bool g_mapEnterGameThreadResetPending;

bool SkeetoFeaturesOn();
bool DlcEngineGlobTried();
bool DlcStyleLimitPending();
bool DlcEnsureCatalog(const char* root, bool menu);
bool DlcCatalogRecoveryBegin();
int DlcCatalogRecoveryPump();
void DlcCatalogRecoveryCancel();
void DlcAllowEngineGlobAgain();
bool DlcOpenSelectedStyleFiles();
bool DlcSelectedStyleMissing();
bool DlcEngineCatalogReady();
void DlcNoteGameSearchPath();
void* GetModuleHandleA(const char*);
void Log(const char* fmt, ...);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_catalog_precache.cpp").write_text(
        '#include "skeeto_catalog_precache.h"\n'
        '#include "skeeto_catalog_precache_externs.h"\n'
        '#include "skeeto_hit_feedback.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_memread.h"\n'
        "#include <cstring>\n\n"
        + catalog_body,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_sound_volume_runtime.h").write_text(
        """#pragma once
int* SoundVolumePercentPtr(int menuSelection);
void AudioMixerPushConVars();
void AudioMixerSyncFromConVars();
void InstallSoundVolumeInternalHook();
void InstallSoundStartVolumeHook();
void InstallGunfireVolumeHook();
void InstallMenuKeyEatOnce();
bool GunFeelCopyNoted(char* out, int cap, DWORD* atOut);
void GunFeelStop();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_sound_volume_bus_externs.h").write_text(
        """#pragma once
#include "skeeto_sound_volume_defs.h"
#include <Windows.h>
#include <atomic>

extern bool g_optClientSoundVolume;
extern bool g_optClientIdleFlashlight;
extern bool g_optGunFeel;
extern bool g_optForceMenuBind;
extern bool g_settingsDirty;
extern unsigned int g_settingsSaveAt;
extern int g_menuPage;
extern bool g_menuVisible;
extern bool g_menuParked;
extern void* g_engineSound;
extern void* g_baseClient;
extern void* g_engine;
extern std::atomic_bool g_run;
extern std::atomic_bool g_paintConnected;
extern std::atomic_bool g_soundStartHooked;
extern std::atomic_bool g_engineSoundInternalHooked;
extern DWORD g_paintTid;
extern std::atomic_uint32_t g_menuBracketPendingAt;

bool VtProtectWrite(void** slot, void* neu, void** prevOut);
bool SafeMusicHookWanted();
bool SafeMusicReplaceStockSample(const char* name);
int ConVarReadIntBounded(void* var, int lo, int hi);
void CvarPokeFloatValue(void* var, float value);
void BackgroundSyncVolumeFromConVar();
int* SafeMusicVolumePtr();
int* LastMusicVolumePtr();
void Log(const char* fmt, ...);
bool IsExec(void* p);
bool IsFlashlightSample(const char* sample);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_sound_volume_runtime.cpp").write_text(
        '#include "skeeto_sound_volume_runtime.h"\n'
        '#include "skeeto_sound_volume_bus_externs.h"\n'
        '#include "skeeto_safe_music.h"\n'
        '#include "skeeto_idle_flashlight.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        "#include <cstring>\n#include <cctype>\n\n"
        + sound_body
        + "\n"
        + sound_install,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_level_init_client.h").write_text(
        """#pragma once
void EnsureServerGameHooks();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_level_init_client.cpp").write_text(
        '#include "skeeto_level_init_client.h"\n'
        '#include "skeeto_game_events.h"\n'
        '#include "skeeto_fast_load.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstring>\n\n"
        + level_body,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_paint_boundary.h").write_text(
        """#pragma once
#include <Windows.h>

struct PaintRenderProbeScope {
	bool active = false;
	bool origOpen = false;
	LARGE_INTEGER start{};
	LARGE_INTEGER origStart{};
	LONGLONG origTicks = 0;
	PaintRenderProbeScope();
	void OrigBegin();
	void OrigEnd();
	~PaintRenderProbeScope();
};

void WorldNamesStockPaintTick();
void PaintCacheLocalPawn();
void PumpGameThreadMapEnterReset();
void PumpBoundaryOverlayClear();
void ClientUxApplyMapStableCvars();
bool IdleSwapHudQuietActive();
void IdleSwapHudOnSwapEvent(const char* evName, int playerUid, int botUid);
void HudPostMissionQuietBegin(const char* why);
void HudMapEnterStableArm(const char* why);
bool IdleSwapDeferEntityHud(bool menuPreview);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_crash_guard_runtime.h").write_text(
        """#pragma once
void CrashGuardGamePump();
void CrashGuardBootstrap();
void CrashGuardMenuFormatState(int state, bool protectionWarning, wchar_t* output, size_t capacity);
bool LocalListenMenuTeleportBug();
void LocalListenMenuPickCharacter(int digit);
void LocalListenMenuSetCharChange(bool enabled);
const char* ParrySoundMenuDisplayName();
const wchar_t* CacheOffloadMenuStateName(int status);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_reload_progress.h").write_text(
        "#pragma once\nbool ReloadProgressSample(bool* reloadOut, float* reloadFracOut, float* fireRemainOut = nullptr);\n",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_reload_progress.cpp").write_text(
        '#include "skeeto_reload_progress.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstring>\n\n"
        + reload_body.replace("static bool ReloadProgressSample", "bool ReloadProgressSample"),
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_paint_boundary.cpp").write_text(
        '#include "skeeto_paint_boundary.h"\n'
        '#include "skeeto_catalog_precache.h"\n'
        '#include "skeeto_team_hud.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstring>\n\n"
        + boundary_body,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_crash_guard_runtime.cpp").write_text(
        '#include "skeeto_crash_guard_runtime.h"\n'
        '#include "skeeto_cache_offload.h"\n'
        '#include "skeeto_ui_text.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_local_play.h"\n'
        "#include <cstring>\n\n"
        + crash_body,
        encoding="utf-8",
        newline="\n",
    )

    team_existing = TEAM_CPP.read_text(encoding="utf-8")
    if "// wave11 team bus leftovers" not in team_existing:
        TEAM_CPP.write_text(
            team_existing.rstrip()
            + "\n\n// wave11 team bus leftovers\n"
            + '#include "skeeto_memread.h"\n'
            + '#include "skeeto_engine_helpers.h"\n\n'
            + team_body,
            encoding="utf-8",
            newline="\n",
        )

    host = HOST_H.read_text(encoding="utf-8")
    if "bool VtProtectWrite" not in host:
        host = host.replace(
            "void* EntFromHandle(int h);\n",
            "void* EntFromHandle(int h);\nbool VtProtectWrite(void** slot, void* neu, void** prevOut);\n",
        )
        HOST_H.write_text(host, encoding="utf-8", newline="\n")

    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")

    ensure_vcxproj(
        [
            "skeeto_catalog_precache.cpp",
            "skeeto_sound_volume_runtime.cpp",
            "skeeto_level_init_client.cpp",
            "skeeto_paint_boundary.cpp",
            "skeeto_crash_guard_runtime.cpp",
            "skeeto_reload_progress.cpp",
        ]
    )

    before = len(lines)
    after = len(new_runtime.splitlines())
    print(f"wave_f11_bus_extract: runtime {before} -> {after} lines (-{before - after})")


if __name__ == "__main__":
    main()