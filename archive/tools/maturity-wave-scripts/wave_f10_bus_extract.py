"""Phase F-extra wave 10: listen director, silent SI, supply scan HUD, scan kinds, fire gate HUD."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"

LISTEN_DIR_H = CORE / "skeeto_listen_director.h"
LISTEN_DIR_CPP = CORE / "skeeto_listen_director.cpp"
LISTEN_DIR_EXTERN = CORE / "skeeto_listen_director_bus_externs.h"

SILENT_SI_H = CORE / "skeeto_silent_si.h"
SILENT_SI_CPP = CORE / "skeeto_silent_si.cpp"
SILENT_SI_EXTERN = CORE / "skeeto_silent_si_bus_externs.h"

SCAN_KINDS_CPP = CORE / "skeeto_clientux_scan_kinds.cpp"

SUPPLY_SCAN_HUD_H = CORE / "skeeto_supply_scan_hud.h"
SUPPLY_SCAN_HUD_CPP = CORE / "skeeto_supply_scan_hud.cpp"
SUPPLY_SCAN_HUD_EXTERN = CORE / "skeeto_supply_scan_hud_bus_externs.h"

FIRE_GATE_H = CORE / "skeeto_fire_gate_hud.h"
FIRE_GATE_CPP = CORE / "skeeto_fire_gate_hud.cpp"
FIRE_GATE_EXTERN = CORE / "skeeto_fire_gate_hud_bus_externs.h"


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


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_haz_hud.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        if anchor in text:
            text = text.replace(anchor, anchor + "\n" + line, 1)
        else:
            anchor2 = '    <ClCompile Include="core\\skeeto_director_phase_hud.cpp" />'
            text = text.replace(anchor2, anchor2 + "\n" + line, 1)
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def patch_runtime(text: str) -> str:
    inserts = [
        ('#include "skeeto_listen_local_externs.h"\n', '#include "skeeto_listen_local_externs.h"\n#include "skeeto_listen_director.h"\n'),
        ('#include "skeeto_listen_director.h"\n', '#include "skeeto_listen_director.h"\n#include "skeeto_silent_si.h"\n'),
        ('#include "skeeto_silent_si.h"\n', '#include "skeeto_silent_si.h"\n#include "skeeto_supply_scan_hud.h"\n'),
        ('#include "skeeto_supply_scan_hud.h"\n', '#include "skeeto_supply_scan_hud.h"\n#include "skeeto_fire_gate_hud.h"\n'),
    ]
    for old, new in inserts:
        if old.strip() in text and new.strip().split("\n")[-1].strip() not in text:
            text = text.replace(old, new, 1)

    for old, new in [
        ("static void ListenDirectorPanelPaint();", ""),
        ("const wchar_t* DirectorTempoName(int tempo);", ""),
        ("COLORREF DirectorTempoColor(int tempo);", ""),
        ("static void SilentSiTick();", ""),
        ("void SilentSiOnPlayerSpawn(void* ev);", ""),
        ("void SilentSiClear(bool suppressExisting = false);", ""),
        ("bool SilentSiPrepareSounds();", ""),
        ("static void SilentSiWarningHudPaint();", ""),
        ("static void SupplyScanHudPaint();", ""),
        ("static void FireGateHudPaint();", ""),
        ("static void LocalDirectorNudgeScreen(int dx, int dy) {", ""),
        ("static void SupplyScanHudNudgeScreen(int dx, int dy) {", ""),
        ("void LocalListenMenuResetDirectorFontId() { g_localDirectorFontId = 0; }", "void LocalListenMenuResetDirectorFontId();"),
        ("void SilentSiMenuInvalidatePrepared() { g_silentSiSoundsPreparedMode = -1; }", ""),
        ("void SilentSiMenuArmProximitySlots() {", ""),
        ("void SilentSiMenuScheduleTestIfInGame() {", ""),
    ]:
        text = text.replace(old, new)

    # Remove LocalDirectorNudgeScreen body (left by partial replace) — delete function block
    if "HudNudgeAbs(&g_localDirectorAbs" in text:
        start = text.find("HudNudgeAbs(&g_localDirectorAbs")
        if start > 0:
            fn_start = text.rfind("\n", 0, start - 5)
            fn_end = text.find("\n}\n", start)
            if fn_end > start:
                text = text[:fn_start] + text[fn_end + 2 :]

    # Remove orphaned SilentSi menu helper bodies if markers remain
    for marker in ["void SilentSiMenuArmProximitySlots()", "void SilentSiMenuScheduleTestIfInGame()"]:
        if marker in text:
            i = text.find(marker)
            j = text.find("\n}\n", i)
            if j > i:
                text = text[:i] + text[j + 3 :]

    return text


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)

    # --- listen director ---
    listen_lo = line_of(lines, "const wchar_t* DirectorTempoName(int tempo) {")
    listen_hi = line_of(lines, "// Menu layout contract", listen_lo) - 1
    listen_body = extract_lines(lines, listen_lo, listen_hi)

    font_lo = line_of(lines, "static int g_localDirectorFontId = 0;")
    font_hi = line_of(lines, "static int g_localDirectorFontTall = 0;")
    font_decls = extract_lines(lines, font_lo, font_hi)

    nudge_lo = line_of(lines, "static void LocalDirectorNudgeScreen(int dx, int dy) {")
    nudge_hi = nudge_lo
    depth = 0
    for i in range(nudge_lo - 1, len(lines)):
        if "{" in lines[i]:
            depth += lines[i].count("{")
        if "}" in lines[i]:
            depth -= lines[i].count("}")
        if depth == 0 and i >= nudge_lo - 1:
            nudge_hi = i + 1
            break
    nudge_body = extract_lines(lines, nudge_lo, nudge_hi).replace("static void", "void")

    menu_reset_lo = line_of(lines, "void LocalListenMenuResetDirectorFontId() { g_localDirectorFontId = 0; }")
    menu_reset_hi = menu_reset_lo

    # --- silent si ---
    si_lo = line_of(lines, "// Local-only fallback for the long-standing silent-SI edge case.")
    si_hi = line_of(lines, "static void PtWarmEnqueue(const char* name, bool /*worldSpace*/) {") - 1
    si_body = extract_lines(lines, si_lo, si_hi)
    si_body = si_body.replace("static void SilentSiTick()", "void SilentSiTick()")
    si_body = si_body.replace("static void SilentSiWarningHudPaint()", "void SilentSiWarningHudPaint()")
    si_body = si_body.replace("SilentSiWarningHudPaint();", "SilentSiWarningHudPaint();")

    si_menu_lo = line_of(lines, "void SilentSiMenuInvalidatePrepared() { g_silentSiSoundsPreparedMode = -1; }")
    si_menu_hi = line_of(lines, "int ThrowLandCycleRefreshHz(int currentHz) {") - 1
    si_menu_body = extract_lines(lines, si_menu_lo, si_menu_hi)

    # --- supply scan kinds table ---
    kinds_lo = line_of(lines, "const SupplyScanKindDef kSupplyScanKinds[kSupplyScanKindCount] = {")
    kinds_hi = line_of(lines, "static void SupplyScanHudPaint() {") - 1
    kinds_body = extract_lines(lines, kinds_lo, kinds_hi)

    # --- supply scan hud ---
    supply_reset_lo = line_of(lines, "void SupplyScanHudResetPos() {")
    supply_reset_hi = line_of(lines, "// ClampDirectorPhaseHud", supply_reset_lo) - 1
    supply_reset_body = extract_lines(lines, supply_reset_lo, supply_reset_hi)

    supply_paint_lo = line_of(lines, "static void SupplyScanHudPaint() {")
    supply_paint_hi = line_of(lines, "int ElimHudMenuPageCount();") - 1
    supply_paint_body = extract_lines(lines, supply_paint_lo, supply_paint_hi)
    supply_paint_body = supply_paint_body.replace("static void SupplyScanHudPaint()", "void SupplyScanHudPaint()")
    supply_paint_body = supply_paint_body.replace("static unsigned SupplyScanIconLabel", "static unsigned SupplyScanIconLabel")

    nudge_ss_lo = line_of(lines, "static void SupplyScanHudNudgeScreen(int dx, int dy) {")
    nudge_ss_hi = nudge_ss_lo
    depth = 0
    for i in range(nudge_ss_lo - 1, len(lines)):
        if "{" in lines[i]:
            depth += lines[i].count("{")
        if "}" in lines[i]:
            depth -= lines[i].count("}")
        if depth == 0 and i >= nudge_ss_lo - 1:
            nudge_ss_hi = i + 1
            break
    nudge_ss_body = extract_lines(lines, nudge_ss_lo, nudge_ss_hi).replace("static void", "void")

    # --- fire gate hud ---
    fg_lo = line_of(lines, "static float FireGateHudArcBiasRad() {")
    fg_hi = line_of(lines, "// =============================================================================", fg_lo)
    fg_hi = line_of(lines, "// Hazard tags HUD", fg_lo) - 1
    fg_body = extract_lines(lines, fg_lo, fg_hi)
    fg_body = fg_body.replace("static void FireGateHudPaint()", "void FireGateHudPaint()")

    remove = [
        (listen_lo, listen_hi),
        (font_lo, font_hi),
        (nudge_lo, nudge_hi),
        (menu_reset_lo, menu_reset_hi),
        (si_lo, si_hi),
        (si_menu_lo, si_menu_hi),
        (kinds_lo, kinds_hi),
        (supply_reset_lo, supply_reset_hi),
        (nudge_ss_lo, nudge_ss_hi),
        (supply_paint_lo, supply_paint_hi),
        (fg_lo, fg_hi),
    ]

    new_runtime = patch_runtime("".join(remove_ranges(lines, remove)))

    LISTEN_DIR_H.write_text(
        """#pragma once
#include <Windows.h>

const wchar_t* DirectorTempoName(int tempo);
COLORREF DirectorTempoColor(int tempo);
void ListenDirectorPanelPaint();
void LocalDirectorNudgeScreen(int dx, int dy);
void LocalListenMenuResetDirectorFontId();
""",
        encoding="utf-8",
        newline="\n",
    )

    LISTEN_DIR_EXTERN.write_text(
        """#pragma once
#include "skeeto_listen_local_settings.h"
#include "skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern std::atomic_bool g_run;
extern int g_menuPage;

bool SkeetoFeaturesOn();
bool MenuEnsureSurf();
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool HudCustomHidden();
bool HudWantsDraw(bool opt, int page);
bool ListenDetectHost();
const char* ReadMpGamemode();
void* FindCvarVar(const char* name);
void Log(const char* fmt, ...);
bool CvarReadPair(void* var, int* n, float* f);
bool PtrCommitted(const void* p);
uintptr_t FindPat(const char* mod, const char* pattern);
""",
        encoding="utf-8",
        newline="\n",
    )

    LISTEN_DIR_CPP.write_text(
        '#include "skeeto_listen_director.h"\n'
        '#include "skeeto_listen_director_bus_externs.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        '#include "skeeto_ui_text.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstring>\n\n"
        + font_decls.replace("static ", "")
        + "\n"
        + nudge_body
        + "\n"
        + listen_body
        + "\nvoid LocalListenMenuResetDirectorFontId() { g_localDirectorFontId = 0; }\n",
        encoding="utf-8",
        newline="\n",
    )

    SILENT_SI_H.write_text(
        """#pragma once
#include <Windows.h>

void SilentSiTick();
void SilentSiWarningHudPaint();
void SilentSiOnPlayerSpawn(void* ev);
void SilentSiClear(bool suppressExisting = false);
bool SilentSiPrepareSounds();
bool SilentSiPlayerSpanReadable(void* entity);
void SilentSiDrawWarningIcon(int zc, bool proximity, int cx, int cy, int scale, int alpha,
	COLORREF colorOverride = CLR_INVALID);

void SilentSiMenuInvalidatePrepared();
void SilentSiMenuArmProximitySlots();
void SilentSiMenuScheduleTestIfInGame();
""",
        encoding="utf-8",
        newline="\n",
    )

    SILENT_SI_EXTERN.write_text(
        """#pragma once
#include "skeeto_clientux_settings.h"
#include "skeeto_notice_hud_externs.h"
#include "skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern void* g_entlist;
extern void* g_engineSound;
extern std::atomic_bool g_run;
extern int g_offTeam;
extern int g_offLifeState;
extern int g_offZombieClass;
extern int g_offIsGhost;
extern int g_offOrigin;
extern int g_offModelIndex;
extern int g_offObserverMode;
extern unsigned long g_hudFont;
extern unsigned long g_hudLayoutFont;
extern int g_hudLayoutFontPx;

bool SkeetoFeaturesOn();
bool EngInGame();
bool MenuEnsureSurf();
void SurfEnsureHudFont();
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool PtrCommitted(const void* p);
int EngLocal();
int EngPlayerForUserID(int id);
void* EntGet(int i);
bool EvInt(void* ev, const char* key, int def = 0);
bool IfaceAlive(void* iface);
""",
        encoding="utf-8",
        newline="\n",
    )

    SILENT_SI_CPP.write_text(
        '#include "skeeto_silent_si.h"\n'
        '#include "skeeto_silent_si_bus_externs.h"\n'
        '#include "skeeto_memread.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstring>\n\n"
        + si_body
        + "\n"
        + si_menu_body,
        encoding="utf-8",
        newline="\n",
    )

    SCAN_KINDS_CPP.write_text(
        '#include "skeeto_clientux_scan_kinds.h"\n'
        '#include "skeeto_clientux_scan.h"\n'
        '#include <Windows.h>\n\n'
        "#include \"skeeto_nativeui_menu.h\"\n\n"
        + kinds_body,
        encoding="utf-8",
        newline="\n",
    )

    SUPPLY_SCAN_HUD_H.write_text(
        """#pragma once
void SupplyScanHudPaint();
void SupplyScanHudResetPos();
void ClampSupplyScanHud();
void SupplyScanHudNudgeScreen(int dx, int dy);
""",
        encoding="utf-8",
        newline="\n",
    )

    SUPPLY_SCAN_HUD_EXTERN.write_text(
        """#pragma once
#include "skeeto_scan_outline_settings.h"
#include "skeeto_clientux_scan_kinds.h"
#include <Windows.h>

extern bool g_supplyScanHudLive;
extern unsigned g_supplyScanHudKinds;
extern uint16_t g_supplyScanHudCount[];

bool MenuEnsureSurf();
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
""",
        encoding="utf-8",
        newline="\n",
    )

    SUPPLY_SCAN_HUD_CPP.write_text(
        '#include "skeeto_supply_scan_hud.h"\n'
        '#include "skeeto_supply_scan_hud_bus_externs.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        '#include "skeeto_ui_text.h"\n'
        "#include <cstring>\n\n"
        + supply_reset_body
        + "\n"
        + nudge_ss_body
        + "\n"
        + supply_paint_body,
        encoding="utf-8",
        newline="\n",
    )

    FIRE_GATE_H.write_text(
        "#pragma once\nvoid FireGateHudPaint();\n",
        encoding="utf-8",
        newline="\n",
    )

    FIRE_GATE_EXTERN.write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>

extern bool g_optFireGateHud;
extern bool g_fireGateHudReload;
extern bool g_fireGateHudFire;
extern bool g_fireGateHudAbs;
extern int g_fireGateHudOffX;
extern int g_fireGateHudOffY;
extern int g_fireGateHudSize;
extern int g_fireGateHudSide;
extern void* g_engine;
extern std::atomic_bool g_run;
extern bool g_settingsDirty;
extern unsigned int g_settingsSaveAt;

bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
bool IdleSwapDeferEntityHud(bool preview);
void ClampFireGateHud();
bool ReloadProgressSample(bool* reloading, float* reloadFrac, float* fireRemainOut = nullptr);
""",
        encoding="utf-8",
        newline="\n",
    )

    FIRE_GATE_CPP.write_text(
        '#include "skeeto_fire_gate_hud.h"\n'
        '#include "skeeto_fire_gate_hud_bus_externs.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        "#include <cmath>\n\n"
        + fg_body,
        encoding="utf-8",
        newline="\n",
    )

    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")

    ge = (CORE / "skeeto_game_events.cpp").read_text(encoding="utf-8")
    if "skeeto_silent_si.h" not in ge:
        ge = ge.replace(
            '#include "skeeto_checkpoint_stats.h"\n',
            '#include "skeeto_checkpoint_stats.h"\n#include "skeeto_silent_si.h"\n',
        )
        (CORE / "skeeto_game_events.cpp").write_text(ge, encoding="utf-8", newline="\n")

    ensure_vcxproj([
        "skeeto_listen_director.cpp",
        "skeeto_silent_si.cpp",
        "skeeto_clientux_scan_kinds.cpp",
        "skeeto_supply_scan_hud.cpp",
        "skeeto_fire_gate_hud.cpp",
    ])

    before = len(lines)
    after = len(new_runtime.splitlines())
    print(f"wave_f10_bus_extract: runtime {before} -> {after} lines (-{before - after})")


if __name__ == "__main__":
    main()