"""Phase F-extra wave 9: netvars, listeners, hazard HUD, xhair overlay host from client_runtime."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"

NETVARS_H = CORE / "skeeto_netvars.h"
NETVARS_CPP = CORE / "skeeto_netvars.cpp"
NETVARS_EXTERN = CORE / "skeeto_netvars_bus_externs.h"

HAZ_H = CORE / "skeeto_haz_hud.h"
HAZ_CPP = CORE / "skeeto_haz_hud.cpp"
HAZ_EXTERN = CORE / "skeeto_haz_hud_bus_externs.h"

XHAIR_RT_H = CORE / "skeeto_xhair_runtime.h"
XHAIR_RT_CPP = CORE / "skeeto_xhair_runtime.cpp"
XHAIR_RT_EXTERN = CORE / "skeeto_xhair_runtime_bus_externs.h"

GAME_EVENTS_H = CORE / "skeeto_game_events.h"
GAME_EVENTS_CPP = CORE / "skeeto_game_events.cpp"
GAME_BUS_EXTERN = CORE / "skeeto_game_events_bus_externs.h"

LISTENER_START = "// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)"
LISTENER_END = "static bool CmdLineHasFlag(const char* flag) {"

XHAIR_START = "static std::atomic_bool g_xhairWantShown{ false };"
XHAIR_END = "static bool CiChannelOn();"

HAZ_STATE_START = "static unsigned long g_hazHudFontId = 0;"
HAZ_IMPL_START = "bool HazHudThrowNotifyWanted() {"
HAZ_IMPL_END = "const wchar_t* DirectorTempoName(int tempo) {"

NETVARS_FN = "static void ResolveNetvars() {"


def line_of(lines: list[str], needle: str, start: int = 1) -> int:
    for i in range(start - 1, len(lines)):
        if needle in lines[i]:
            return i + 1
    raise ValueError(f"marker not found: {needle!r}")


def extract_lines(lines: list[str], lo: int, hi: int) -> str:
    return "".join(lines[lo - 1 : hi])


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def netvars_offsets(body: str) -> str:
    seen: set[str] = set()
    for m in re.finditer(r"\bg_off[A-Za-z0-9_]+\b", body):
        seen.add(m.group(0))
    return "\n".join(f"extern int {name};" for name in sorted(seen))


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_game_events.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        text = text.replace(anchor, anchor + "\n" + line, 1)
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def patch_runtime(text: str) -> str:
    inserts = [
        ('#include "skeeto_bot_names.h"\n', '#include "skeeto_bot_names.h"\n#include "skeeto_netvars.h"\n'),
        ('#include "skeeto_netvars.h"\n', '#include "skeeto_netvars.h"\n#include "skeeto_haz_hud.h"\n'),
        ('#include "skeeto_haz_hud.h"\n', '#include "skeeto_haz_hud.h"\n#include "skeeto_xhair_runtime.h"\n'),
    ]
    for old, new in inserts:
        if old.strip() in text and new.strip().split("\n")[-1].strip() not in text:
            text = text.replace(old, new, 1)

    text = text.replace("ResolveNetvars();", "SkeetoResolveNetvars();")
    text = text.replace("static void EnsureListeners();", "")
    text = text.replace("EnsureListeners();", "GameEventsEnsureListeners();")

    for old, new in [
        ("static void HazHudPaint();", ""),
        ("static void XhairResetWindowOnBoundary();", ""),
        ("static void HudLayerTick();", ""),
        ("static void ReloadOverlayRefreshXhairSuppress();", ""),
        ("static bool g_listening = false;", "bool g_listening = false;"),
        ("static void* g_listenerManagerAtRegistration = nullptr;", "void* g_listenerManagerAtRegistration = nullptr;"),
        ("static void* g_events = nullptr;", "void* g_events = nullptr;"),
        ("static void HazHudNudgeScreen(int dx, int dy)", "void HazHudNudgeScreen(int dx, int dy)"),
    ]:
        text = text.replace(old, new)

    text = text.replace(
        "void ClampHazHud() { ClampHud6(&g_hazHudAlign, &g_hazHudOffX, &g_hazHudOffY, &g_hazHudFont, g_hazHudAbs); }",
        "",
    )
    return text


def append_game_events_listeners(listener_body: str) -> None:
    h = GAME_EVENTS_H.read_text(encoding="utf-8")
    if "GameEventsEnsureListeners" not in h:
        GAME_EVENTS_H.write_text(
            h.rstrip()
            + "\n\nvoid GameEventsEnsureListeners();\nbool GameEventsListening();\n",
            encoding="utf-8",
            newline="\n",
        )

    ge = GAME_EVENTS_CPP.read_text(encoding="utf-8")
    if "GameEventsEnsureListeners" in ge:
        return
    listener_body = listener_body.replace("static void EnsureListeners()", "void GameEventsEnsureListeners()")
    listener_body = listener_body.replace("static bool AddOne", "static bool GameEventsAddListener")
    listener_body = listener_body.replace("AddOne(", "GameEventsAddListener(")
    tail = (
        "\nbool GameEventsListening() { return g_listening; }\n"
    )
    ge = ge.rstrip() + "\n\n" + listener_body + tail
    GAME_EVENTS_CPP.write_text(ge, encoding="utf-8", newline="\n")

    bus = GAME_BUS_EXTERN.read_text(encoding="utf-8")
    extra = """
extern void* g_events;
extern bool g_listening;
extern void* g_listenerManagerAtRegistration;

using AddListenerFn = bool(__thiscall*)(void*, void*, const char*, bool);
using RemoveListenerFn = void(__thiscall*)(void*, void*);
"""
    if "extern void* g_events" not in bus:
        bus = bus.rstrip() + "\n" + extra
        GAME_BUS_EXTERN.write_text(bus, encoding="utf-8", newline="\n")


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)

    nv_lo = line_of(lines, NETVARS_FN)
    nv_hi = line_of(lines, "static constexpr int kAlarmCarCap = 16;", nv_lo) - 1
    nv_body = extract_lines(lines, nv_lo, nv_hi)
    nv_body = nv_body.replace("static void ResolveNetvars()", "void SkeetoResolveNetvars()")

    li_lo = line_of(lines, LISTENER_START)
    li_hi = line_of(lines, LISTENER_END, li_lo) - 1
    li_body = extract_lines(lines, li_lo, li_hi)

    haz_state_lo = line_of(lines, HAZ_STATE_START)
    haz_state_hi = line_of(lines, "static HazZoneSlot g_hazZones[kHazZoneMax]{};", haz_state_lo)
    haz_reset_lo = line_of(lines, "void HazHudResetPos() {")
    haz_reset_hi = line_of(lines, "// KillStreakHudResetPos", haz_reset_lo) - 1
    haz_nudge_lo = line_of(lines, "static void HazHudNudgeScreen(int dx, int dy) {")
    haz_nudge_hi = line_of(lines, "static void FinaleHudNudgeScreen(int dx, int dy) {", haz_nudge_lo) - 1
    haz_impl_lo = line_of(lines, HAZ_IMPL_START)
    haz_impl_hi = line_of(lines, HAZ_IMPL_END, haz_impl_lo) - 1
    haz_clamp_lo = line_of(lines, "void ClampHazHud() {")
    haz_clamp_hi = haz_clamp_lo

    xh_lo = line_of(lines, XHAIR_START)
    xh_hi = line_of(lines, XHAIR_END, xh_lo) - 1
    xh_body = extract_lines(lines, xh_lo, xh_hi)
    xh_body = xh_body.replace("static void HudLayerTick();", "")
    xh_body = xh_body.replace("static void HudLayerUiApply();", "")
    xh_body = xh_body.replace("static void XhairResetWindowOnBoundary();", "")
    xh_body = xh_body.replace(
        "static void XhairResetWindowOnBoundary()",
        "static void XhairResetWindowOnBoundary()",
    )

    remove = [
        (nv_lo, nv_hi),
        (li_lo, li_hi),
        (haz_state_lo, haz_state_hi),
        (haz_reset_lo, haz_reset_hi),
        (haz_nudge_lo, haz_nudge_hi),
        (haz_clamp_lo, haz_clamp_hi),
        (haz_impl_lo, haz_impl_hi),
        (xh_lo, xh_hi),
    ]
    new_runtime = patch_runtime("".join(remove_ranges(lines, remove)))

    NETVARS_H.write_text(
        "#pragma once\n\nvoid SkeetoResolveNetvars();\n",
        encoding="utf-8",
        newline="\n",
    )
    offset_decls = netvars_offsets(nv_body)
    NETVARS_EXTERN.write_text(
        "#pragma once\n\n"
        + offset_decls
        + "\n",
        encoding="utf-8",
        newline="\n",
    )
    NETVARS_CPP.write_text(
        '#include "skeeto_netvars.h"\n'
        '#include "skeeto_netvars_bus_externs.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_si_health.h"\n'
        '#include "skeeto_laser_round.h"\n'
        '#include "skeeto_throw_notice.h"\n'
        '#include "skeeto_stagger_hud.h"\n'
        "#include <cstring>\n\n"
        + nv_body,
        encoding="utf-8",
        newline="\n",
    )

    HAZ_H.write_text(
        """#pragma once

#include <Windows.h>

void HazHudPaint();
void HazHudResetPos();
void HazHudClearZones();
void HazHudClearKind(int kind);
void HazHudInvalidateFont();
void HazHudOnThrow(int kind, const float* land, float flightSec);
void HazHudOnSpitBurst();
void HazHudOnSpitterDeath(void* ev);
bool HazHudThrowNotifyWanted();
void ClampHazHud();
void HazHudNudgeScreen(int dx, int dy);
""",
        encoding="utf-8",
        newline="\n",
    )
    haz_state = extract_lines(lines, haz_state_lo, haz_state_hi)
    haz_reset = extract_lines(lines, haz_reset_lo, haz_reset_hi)
    haz_nudge = extract_lines(lines, haz_nudge_lo, haz_nudge_hi).replace("static void", "void")
    haz_clamp = extract_lines(lines, haz_clamp_lo, haz_clamp_hi)
    haz_impl = extract_lines(lines, haz_impl_lo, haz_impl_hi)
    haz_impl = haz_impl.replace("static void HazHudPaint()", "void HazHudPaint()")
    haz_impl = haz_impl.replace("static void HazHudPruneZones", "static void HazHudPruneZones")
    haz_impl = haz_impl.replace("static void HazHudEnsureFonts", "static void HazHudEnsureFonts")
    haz_impl = haz_impl.replace("static void HazHudDrawTagIcon", "static void HazHudDrawTagIcon")

    HAZ_EXTERN.write_text(
        """#pragma once

#include <Windows.h>

extern bool g_optHazMolotov;
extern bool g_optHazBileJar;
extern bool g_optHazSpitter;
extern int g_hazHudAlign;
extern bool g_hazHudAbs;
extern int g_hazHudOffX;
extern int g_hazHudOffY;
extern int g_hazHudFont;
extern int g_hazHudScale;
extern int g_hazHudLayoutFont;
#include <atomic>

extern std::atomic_bool g_run;

bool EvInt(void* ev, const char* key, int def = 0);
const char* EvStr(void* ev, const char* key, const char* def = "");
""",
        encoding="utf-8",
        newline="\n",
    )

    HAZ_CPP.write_text(
        '#include "skeeto_haz_hud.h"\n'
        '#include "skeeto_haz_hud_bus_externs.h"\n'
        '#include "skeeto_throw_land.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_ui_text.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        "#include <atomic>\n"
        "#include <cstring>\n\n"
        + haz_state
        + haz_reset
        + haz_nudge
        + haz_clamp
        + "\n"
        + haz_impl,
        encoding="utf-8",
        newline="\n",
    )

    XHAIR_RT_H.write_text(
        """#pragma once

#include <Windows.h>

void XhairTick();
void XhairHideNow();
void XhairNotifyChanged();
void OverlayUiApplyHostState();
void HudLayerTick();
bool HudOverlayGetAmmoArcConfig(int* offX, int* offY, int* scalePct, int* side, bool* preview);
bool HudOverlayGetReloadRingConfig(int* offX, int* offY, int* radius, bool* preview);
bool SkeetoXhairSuppressed();
void ReloadOverlayRefreshXhairSuppress();
""",
        encoding="utf-8",
        newline="\n",
    )

    XHAIR_RT_EXTERN.write_text(
        """#pragma once

#include "skeeto_xhair_style.h"
#include "skeeto_overlay_hud_settings.h"
#include <Windows.h>
#include <atomic>

extern HWND g_gameHwnd;
extern DWORD g_paintTid;
extern std::atomic_bool g_run;
extern std::atomic_bool g_paintInGame;
extern std::atomic_bool g_paintLoading;
extern std::atomic_bool g_paintGameUiVisible;
extern std::atomic_bool g_hudTransitionQuiet;
extern std::atomic_bool g_xhairHideScene;
extern DWORD g_xhairHideUntil;
extern std::atomic_int g_dbgLifeState;
extern std::atomic_int g_dbgLocalTeam;
extern std::atomic_int g_dbgObsMode;
extern bool g_hudPostMissionQuiet;
extern bool g_reloadOverlaySuppressXhair;
extern void* g_engine;

void Log(const char* fmt, ...);
void CrashMark(int bc);
HWND FindGameWindow();
bool SkeetoFeaturesOn();
bool HudCustomHidden();
bool HudMenuPage(int page);
bool MenuDiscoveryOwnsFocus(HWND fg);
bool IdleSwapDeferEntityHud(bool preview);
bool ReloadProgressSample(bool* reloading, float* frac, float* remain);
bool SurfGetScreenSize(int* w, int* h);
""",
        encoding="utf-8",
        newline="\n",
    )

    xhair_preamble = (
        '#include "skeeto_xhair_runtime.h"\n'
        '#include "skeeto_xhair_runtime_bus_externs.h"\n'
        '#include "skeeto_overlay_ui.h"\n'
        '#include "skeeto_overlay_frame.h"\n'
        '#include "skeeto_xhair_window.h"\n'
        '#include "skeeto_xhair_engine.h"\n'
        '#include "skeeto_xhair_surface.h"\n'
        '#include "skeeto_xhair_style.h"\n'
        '#include "skeeto_tps_aim.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_memread.h"\n'
        '#include "skeeto_client_perf_types.h"\n'
        "#include <atomic>\n\n"
    )
    XHAIR_RT_CPP.write_text(xhair_preamble + xh_body, encoding="utf-8", newline="\n")

    append_game_events_listeners(li_body)
    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")

    ensure_vcxproj([
        "skeeto_netvars.cpp",
        "skeeto_haz_hud.cpp",
        "skeeto_xhair_runtime.cpp",
    ])

    before = len(lines)
    after = len(new_runtime.splitlines())
    print(f"wave_f9_bus_extract: runtime {before} -> {after} lines (-{before - after})")


if __name__ == "__main__":
    main()