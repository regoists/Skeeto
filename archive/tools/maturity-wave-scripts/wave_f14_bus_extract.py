"""Phase F-extra wave 14: SkCmd groups + kb_act section in small green slices."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"

SKCMD_CFG = [
    "SkCmd_CfgStatus",
    "SkCmd_Cfg",
    "SkCmd_CfgNext",
    "SkCmd_CfgPrev",
    "SkCmd_CfgApply",
]
SKCMD_MENU = ["SkCmd_SkeetoMenu"]
SKCMD_VISUAL = [
    "SurvivorGlowParseHex",
    "SkCmd_SurvivorGlow",
    "SkCmd_Plugins",
    "SkCmd_WorldNamesColor",
    "SkCmd_WorldNamesSize",
    "SkCmd_GlowNick",
    "SkCmd_GlowRochelle",
    "SkCmd_GlowCoach",
    "SkCmd_GlowEllis",
    "SkCmd_GlowBill",
    "SkCmd_GlowZoey",
    "SkCmd_GlowFrancis",
    "SkCmd_GlowLouis",
    "SkCmd_Spotlight",
    "SkCmd_SpotlightBrightness",
    "SkCmd_SpotlightRadius",
    "SkCmd_SpotlightColor",
    "SkCmdPanelBgRgb",
    "SkCmd_TabBoardBgRgb",
    "SkCmd_ChapterStatsBgRgb",
    "SkCmd_BotNamesToggle",
    "SkCmd_BotName",
    "SkCmd_BotNameNick",
    "SkCmd_BotNameRochelle",
    "SkCmd_BotNameCoach",
    "SkCmd_BotNameEllis",
    "SkCmd_BotNameBill",
    "SkCmd_BotNameZoey",
    "SkCmd_BotNameFrancis",
    "SkCmd_BotNameLouis",
]
SKCMD_BACKGROUND = [
    "SkCmd_FastLoad",
    "SkCmd_LoadProbe",
    "SkCmd_BackgroundPause",
    "SkCmd_BackgroundToggle",
    "SkCmd_BackgroundReload",
    "SkCmd_BackgroundNext",
]
SKCMD_DIAG = ["SkCmd_RenderProbe", "SkCmd_DumpRenderState"]
SKCMD_NAV = [
    "SkCmd_Navigation",
    "SkCmd_SupplyRadar",
    "SkCmd_SupplyRadarEdit",
    "SkCmd_NavigationReload",
    "SkCmdParseNavigationGoal",
    "SkCmd_NavigationGoal",
    "SkCmd_UiReload",
    "SkCmd_UiVideomodeReload",
    "SkCmd_SupplyScan",
]
SKCMD_CLIENT = [
    "SkCmd_HudToggle",
    "SkCmd_HudPause",
    "SkCmd_BugTeleport",
    "SkCmd_AcidOutlineToggle",
    "SkCmd_CampaignOutlineToggle",
    "SkCmd_TankPropOutline",
    "SkCmd_TankBodyOutline",
    "SkCmd_WitchOutline",
    "SkCmd_LaserOutline",
    "SkCmd_InteractScan",
    "SkCmd_WorldHudToggle",
    "SkCmd_XhairToggle",
    "SkCmd_CharacterChangeToggle",
    "SkCmd_Character",
]
SKCMD_CHAP = [
    "SkCmd_ChapStatsDown",
    "SkCmd_ChapStatsUp",
    "SkCmd_ChapStatsScoreReload",
]

HELPERS_SRC = """#pragma once
#include <cstdlib>
#include <cstring>

inline int SkCmdArgC(const int* cmd);
inline const char* SkCmdArg(const int* cmd, int i);

inline bool SkCmdParseBoundedAt(const int* cmd, int index, int lo, int hi, int* out) {
    if (!out || SkCmdArgC(cmd) <= index) return false;
    const char* s = SkCmdArg(cmd, index);
    if (!s || !s[0]) return false;
    char* end = nullptr;
    const long v = strtol(s, &end, 10);
    if (!end || *end != 0 || v < lo || v > hi) return false;
    *out = (int)v;
    return true;
}

inline bool SkCmdToggleOrSet(int* cmd, bool current, bool* value) {
    if (!value) return false;
    if (SkCmdArgC(cmd) < 2) {
        *value = !current;
        return true;
    }
    const char* arg = SkCmdArg(cmd, 1);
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
"""

PUBLIC_DECLS = []
for name in (
    SKCMD_MENU
    + SKCMD_CFG
    + SKCMD_VISUAL
    + SKCMD_BACKGROUND
    + SKCMD_DIAG
    + SKCMD_NAV
    + SKCMD_CLIENT
    + SKCMD_CHAP
):
    if name in ("SkCmd_CfgStatus", "SurvivorGlowParseHex", "SkCmd_SurvivorGlow", "SkCmd_BotName",
                "SkCmdPanelBgRgb", "SkCmd_CampaignOutlineToggle", "SkCmdParseNavigationGoal"):
        continue
    PUBLIC_DECLS.append(f"void {name}(int* cmd);")
# one-arg no cmd duplicates fixed below
PUBLIC_DECLS = [
    "void SkCmd_SkeetoMenu(int* cmd);",
    "void SkCmd_Cfg(int* cmd);",
    "void SkCmd_CfgNext(int* cmd);",
    "void SkCmd_CfgPrev(int* cmd);",
    "void SkCmd_CfgApply(int* cmd);",
    "void SkCmd_Plugins(int* cmd);",
    "void SkCmd_WorldNamesColor(int* cmd);",
    "void SkCmd_WorldNamesSize(int* cmd);",
    "void SkCmd_GlowNick(int* cmd);",
    "void SkCmd_GlowRochelle(int* cmd);",
    "void SkCmd_GlowCoach(int* cmd);",
    "void SkCmd_GlowEllis(int* cmd);",
    "void SkCmd_GlowBill(int* cmd);",
    "void SkCmd_GlowZoey(int* cmd);",
    "void SkCmd_GlowFrancis(int* cmd);",
    "void SkCmd_GlowLouis(int* cmd);",
    "void SkCmd_Spotlight(int* cmd);",
    "void SkCmd_SpotlightBrightness(int* cmd);",
    "void SkCmd_SpotlightRadius(int* cmd);",
    "void SkCmd_SpotlightColor(int* cmd);",
    "void SkCmd_TabBoardBgRgb(int* cmd);",
    "void SkCmd_ChapterStatsBgRgb(int* cmd);",
    "void SkCmd_BotNamesToggle(int* cmd);",
    "void SkCmd_BotNameNick(int* cmd);",
    "void SkCmd_BotNameRochelle(int* cmd);",
    "void SkCmd_BotNameCoach(int* cmd);",
    "void SkCmd_BotNameEllis(int* cmd);",
    "void SkCmd_BotNameBill(int* cmd);",
    "void SkCmd_BotNameZoey(int* cmd);",
    "void SkCmd_BotNameFrancis(int* cmd);",
    "void SkCmd_BotNameLouis(int* cmd);",
    "void SkCmd_FastLoad(int* cmd);",
    "void SkCmd_LoadProbe(int* cmd);",
    "void SkCmd_BackgroundPause(int* cmd);",
    "void SkCmd_BackgroundToggle(int* cmd);",
    "void SkCmd_BackgroundReload(int* cmd);",
    "void SkCmd_BackgroundNext(int* cmd);",
    "void SkCmd_RenderProbe(int* cmd);",
    "void SkCmd_DumpRenderState(int* cmd);",
    "void SkCmd_Navigation(int* cmd);",
    "void SkCmd_SupplyRadar(int* cmd);",
    "void SkCmd_SupplyRadarEdit(int* cmd);",
    "void SkCmd_NavigationReload(int* cmd);",
    "void SkCmd_NavigationGoal(int* cmd);",
    "void SkCmd_UiReload(int* cmd);",
    "void SkCmd_UiVideomodeReload(int* cmd);",
    "void SkCmd_SupplyScan(int* cmd);",
    "void SkCmd_HudToggle(int* cmd);",
    "void SkCmd_HudPause(int* cmd);",
    "void SkCmd_BugTeleport(int* cmd);",
    "void SkCmd_AcidOutlineToggle(int* cmd);",
    "void SkCmd_TankPropOutline(int* cmd);",
    "void SkCmd_TankBodyOutline(int* cmd);",
    "void SkCmd_WitchOutline(int* cmd);",
    "void SkCmd_LaserOutline(int* cmd);",
    "void SkCmd_InteractScan(int* cmd);",
    "void SkCmd_WorldHudToggle(int* cmd);",
    "void SkCmd_XhairToggle(int* cmd);",
    "void SkCmd_CharacterChangeToggle(int* cmd);",
    "void SkCmd_Character(int* cmd);",
    "void SkCmd_ChapStatsDown(int* cmd);",
    "void SkCmd_ChapStatsUp(int* cmd);",
    "void SkCmd_ChapStatsScoreReload(int* cmd);",
]


def line_of(lines: list[str], needle: str, start: int = 1) -> int:
    for i in range(start - 1, len(lines)):
        if needle in lines[i]:
            return i + 1
    raise ValueError(f"marker not found: {needle!r}")


def line_of_def(lines: list[str], name: str) -> int:
    pat = re.compile(
        rf"^(?:static\s+)?(?:inline\s+)?[\w:<>\s]+\s+{re.escape(name)}\s*\([^;]*\{{\s*$"
    )
    pat2 = re.compile(
        rf"^(?:static\s+)?(?:inline\s+)?[\w:<>\s]+\s+{re.escape(name)}\s*\([^;]*\)\s*\{{\s*$"
    )
    for i in range(len(lines) - 1, -1, -1):
        s = lines[i].rstrip()
        if s.lstrip().startswith("//"):
            continue
        if pat.match(s) or pat2.match(s):
            return i + 1
    raise ValueError(f"definition not found: {name!r}")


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


def body_from_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> str:
    parts = [extract_lines(lines, lo, hi) for lo, hi in sorted(ranges)]
    return "".join(parts)


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_finale_rescue_hud.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        if anchor in text:
            text = text.replace(anchor, anchor + "\n" + line, 1)
            anchor = line
        else:
            raise RuntimeError("vcxproj anchor missing")
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def demote_functions(body: str, names: list[str]) -> str:
    for name in names:
        body = re.sub(rf"\bstatic void {re.escape(name)}\(", f"void {name}(", body)
        body = re.sub(rf"\bstatic bool {re.escape(name)}\(", f"bool {name}(", body)
    return body


def line_of_skcmd(lines: list[str], name: str) -> int:
    needle = f" {name}("
    for i in range(len(lines) - 1, -1, -1):
        s = lines[i]
        if needle not in s:
            continue
        if "static void" in s or s.lstrip().startswith("void") or s.lstrip().startswith("static void"):
            return i + 1
    return line_of_def(lines, name)


def collect_ranges(lines: list[str], names: list[str]) -> list[tuple[int, int]]:
    ranges: list[tuple[int, int]] = []
    for name in names:
        lo = line_of_skcmd(lines, name)
        line = lines[lo - 1]
        if "{" in line and "}" in line:
            hi = lo
        else:
            hi = find_block_end(lines, lo)
        ranges.append((lo, hi))
    return ranges


def patch_cfg_body(body: str) -> str:
    repl = {
        "CfgOvScanPresets()": "CfgOvMenuScanPresets()",
        "CfgOvLoadCurrent()": "CfgOvMenuLoadCurrent()",
        "CfgOvApply(": "CfgOvMenuApply(",
        "CfgOvCycle(": "CfgOvMenuCycle(",
        "CfgOvRestoreTouched()": "CfgOvMenuRestoreTouched()",
        "CfgOvSetById(": "CfgOvMenuSetById(",
    }
    for old, new in repl.items():
        body = body.replace(old, new)
    return body


def patch_runtime(text: str) -> str:
    old_inc = '#include "skeeto_finale_rescue_hud.h"\n'
    new_inc = (
        '#include "skeeto_finale_rescue_hud.h"\n'
        '#include "skeeto_skcmd_decls.h"\n'
        '#include "skeeto_kb_list_section.h"\n'
    )
    if "skeeto_skcmd_decls.h" not in text and old_inc in text:
        text = text.replace(old_inc, new_inc, 1)

    for line in [
        "static void SkCmd_ChapStatsDown(int* cmd);\n",
        "static void SkCmd_ChapStatsUp(int* cmd);\n",
        "static void SkCmd_ChapStatsScoreReload(int* cmd);\n",
        "static void KbListSectionTick();\n",
        "static bool SkCmdParseBoundedAt(const int* cmd, int index, int lo, int hi, int* out);\n",
    ]:
        text = text.replace(line, "")

    marker = "void CfgOvMenuRestoreTouched() { CfgOvRestoreTouched(); }\n"
    insert = (
        marker
        + "bool CfgOvMenuSetById(const char* id, bool applyNow) { return CfgOvSetById(id, applyNow); }\n"
    )
    if "CfgOvMenuSetById" not in text and marker in text:
        text = text.replace(marker, insert, 1)

    # Drop orphan forward after fast-load report block if still present
    text = re.sub(
        r"static bool SkCmdParseBoundedAt\(const int\* cmd, int index, int lo, int hi, int\* out\);\n",
        "",
        text,
    )
    return text


def write_tu(
    cpp_name: str,
    body: str,
    includes: str,
    demote: list[str],
) -> None:
    body = demote_functions(body, demote)
    (CORE / cpp_name).write_text(includes + body, encoding="utf-8", newline="\n")


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)
    all_ranges: list[tuple[int, int]] = []

    (CORE / "skeeto_skcmd_helpers.h").write_text(HELPERS_SRC, encoding="utf-8", newline="\n")
    (CORE / "skeeto_skcmd_decls.h").write_text(
        "#pragma once\n\n" + "\n".join(PUBLIC_DECLS) + "\n", encoding="utf-8", newline="\n"
    )

    cfg_inc = (
        '#include "skeeto_skcmd_helpers.h"\n'
        '#include "skeeto_skcmd_cfg_bus_externs.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_settings_file_save.h"\n'
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }\n"
        "inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }\n\n"
    )
    cfg_ranges = collect_ranges(lines, SKCMD_CFG)
    all_ranges += cfg_ranges
    cfg_body = patch_cfg_body(body_from_ranges(lines, cfg_ranges))
    write_tu("skeeto_skcmd_cfg.cpp", cfg_body, cfg_inc, SKCMD_CFG)

    menu_ranges = collect_ranges(lines, SKCMD_MENU)
    all_ranges += menu_ranges
    menu_inc = (
        '#include "skeeto_skcmd_menu_bus_externs.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n\n"
    )
    write_tu(
        "skeeto_skcmd_menu.cpp",
        body_from_ranges(lines, menu_ranges),
        menu_inc,
        SKCMD_MENU,
    )

    vis_ranges = collect_ranges(lines, SKCMD_VISUAL)
    all_ranges += vis_ranges
    # Remove mid-file include from extracted body; add at top
    vis_body = body_from_ranges(lines, vis_ranges)
    vis_body = vis_body.replace('#include "skeeto_nativeui_commands.h"\n', "")
    vis_inc = (
        '#include "skeeto_skcmd_helpers.h"\n'
        '#include "skeeto_skcmd_visual_bus_externs.h"\n'
        '#include "skeeto_nativeui_commands.h"\n'
        '#include "skeeto_plugin_platform.h"\n'
        '#include "skeeto_spotlight.h"\n'
        '#include "skeeto_spotlight_vision.h"\n'
        '#include "skeeto_tab_board.h"\n'
        '#include "skeeto_chapstats_settings.h"\n'
        '#include "skeeto_survivor_glow_bus.h"\n'
        '#include "skeeto_team_hud.h"\n'
        '#include "skeeto_settings_file_save.h"\n'
        '#include "skeeto_client_feature_menu_externs.h"\n'
        '#include "skeeto_client_visual_settings.h"\n'
        '#include "skeeto_menu_pages.h"\n'
        '#include "skeeto_panel_draw.h"\n'
        "#include <Windows.h>\n"
        "#include <cctype>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }\n"
        "inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }\n\n"
        "bool WorldNamesParseInt(const char* text, int lo, int hi, int* out);\n\n"
    )
    write_tu("skeeto_skcmd_visual.cpp", vis_body, vis_inc, SKCMD_VISUAL)

    bg_names = SKCMD_BACKGROUND + ["SkCmdParseBoundedAt"]
    bg_ranges = collect_ranges(lines, bg_names)
    all_ranges += bg_ranges
    bg_inc = (
        '#include "skeeto_skcmd_helpers.h"\n'
        '#include "skeeto_skcmd_background_bus_externs.h"\n'
        '#include "skeeto_fast_load_settings.h"\n'
        '#include "skeeto_background_engine.h"\n'
        '#include "skeeto_settings_file_save.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstring>\n\n"
        "inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }\n"
        "inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }\n\n"
        "namespace skload { extern DWORD g_ownerThread; extern bool g_inside; }\n"
        "void FastLoadGamePump();\n\n"
    )
    bg_body = body_from_ranges(lines, bg_ranges)
    write_tu("skeeto_skcmd_background.cpp", bg_body, bg_inc, bg_names)

    diag_ranges = collect_ranges(lines, SKCMD_DIAG)
    all_ranges += diag_ranges
    diag_inc = (
        '#include "skeeto_skcmd_diag_bus_externs.h"\n'
        '#include "skeeto_stock_hud.h"\n'
        '#include "skeeto_overlay_ui.h"\n'
        '#include "skeeto_throw_land_externs.h"\n'
        '#include "skeeto_host.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n\n"
        "inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }\n"
        "inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }\n\n"
    )
    write_tu(
        "skeeto_skcmd_diag.cpp",
        body_from_ranges(lines, diag_ranges),
        diag_inc,
        SKCMD_DIAG,
    )

    nav_names = SKCMD_NAV
    nav_ranges = collect_ranges(lines, nav_names)
    all_ranges += nav_ranges
    nav_inc = (
        '#include "skeeto_skcmd_helpers.h"\n'
        '#include "skeeto_skcmd_nav_bus_externs.h"\n'
        '#include "skeeto_navigation.h"\n'
        '#include "skeeto_supply_radar_menu.h"\n'
        "#include <Windows.h>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }\n"
        "inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }\n\n"
    )
    nav_body = body_from_ranges(lines, nav_ranges)
    nav_body = nav_body.replace("SkCmdToggleOrSet", "SkCmdToggleOrSet")  # kept static in TU
    write_tu("skeeto_skcmd_nav.cpp", nav_body, nav_inc, SKCMD_NAV)

    client_names = SKCMD_CLIENT + ["SkCmdToggleOrSet"]
    client_ranges = collect_ranges(lines, client_names)
    all_ranges += client_ranges
    client_inc = (
        '#include "skeeto_skcmd_helpers.h"\n'
        '#include "skeeto_skcmd_client_bus_externs.h"\n'
        '#include "skeeto_acid_outline.h"\n'
        '#include "skeeto_xhair_runtime.h"\n'
        '#include "skeeto_local_play_bus_externs.h"\n'
        "#include <Windows.h>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }\n"
        "inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }\n\n"
        "bool LocalBugTeleport();\n"
    )
    client_body = body_from_ranges(lines, client_ranges)
    write_tu("skeeto_skcmd_client.cpp", client_body, client_inc, SKCMD_CLIENT + ["SkCmdToggleOrSet"])

    chap_ranges = collect_ranges(lines, SKCMD_CHAP)
    all_ranges += chap_ranges
    chap_inc = (
        '#include "skeeto_skcmd_chap_bus_externs.h"\n'
        '#include "skeeto_chapstats_panel.h"\n'
        '#include "skeeto_chapstats_score_config.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstdio>\n\n"
    )
    write_tu(
        "skeeto_skcmd_chapstats.cpp",
        body_from_ranges(lines, chap_ranges),
        chap_inc,
        SKCMD_CHAP,
    )

    kb_lo = line_of(lines, "// Edit-keys list Skeeto section (menu style page 2 [3])")
    kb_hi = find_block_end(lines, line_of_def(lines, "KbListSectionTick"))
    all_ranges.append((kb_lo, kb_hi))
    kb_body = extract_lines(lines, kb_lo, kb_hi)
    kb_body = kb_body.replace("static void KbListSectionTick()", "void KbListSectionTick()")
    kb_body = kb_body.replace("static void KbListSectionWorkerPump()", "void KbListSectionWorkerPump()")

    (CORE / "skeeto_kb_list_section.h").write_text(
        "#pragma once\nvoid KbListSectionTick();\nvoid KbListSectionWorkerPump();\n",
        encoding="utf-8",
        newline="\n",
    )
    kb_inc = (
        '#include "skeeto_kb_list_section.h"\n'
        '#include "skeeto_kb_list_bus_externs.h"\n'
        '#include "skeeto_style.h"\n'
        '#include "skeeto_ui_text.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
    )
    (CORE / "skeeto_kb_list_section.cpp").write_text(kb_inc + kb_body, encoding="utf-8", newline="\n")

    new_runtime = patch_runtime("".join(remove_ranges(lines, all_ranges)))
    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")

    bus_extern_files = [
        "skeeto_skcmd_cfg_bus_externs.h",
        "skeeto_skcmd_menu_bus_externs.h",
        "skeeto_skcmd_visual_bus_externs.h",
        "skeeto_skcmd_background_bus_externs.h",
        "skeeto_skcmd_diag_bus_externs.h",
        "skeeto_skcmd_nav_bus_externs.h",
        "skeeto_skcmd_client_bus_externs.h",
        "skeeto_skcmd_chap_bus_externs.h",
        "skeeto_kb_list_bus_externs.h",
    ]
    # Write minimal extern headers if missing (build will refine).
    write_bus_externs()
    ensure_vcxproj(
        [
            "skeeto_skcmd_cfg.cpp",
            "skeeto_skcmd_menu.cpp",
            "skeeto_skcmd_visual.cpp",
            "skeeto_skcmd_background.cpp",
            "skeeto_skcmd_diag.cpp",
            "skeeto_skcmd_nav.cpp",
            "skeeto_skcmd_client.cpp",
            "skeeto_skcmd_chapstats.cpp",
            "skeeto_kb_list_section.cpp",
        ]
    )
    print("wave_f14 extract OK", len(all_ranges), "ranges")


def write_bus_externs() -> None:
    (CORE / "skeeto_skcmd_cfg_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void SaveSettings();

extern bool g_optCfgOverride;
extern bool g_optCfgOverrideRestore;
extern char g_cfgOverridePreset[64];
extern int g_cfgOvPresetCount;
extern int g_cfgOvPresetIdx;
extern bool g_cfgOvNeedScan;
extern char g_cfgOvPresets[32][64];
extern int g_cfgOvTouchedCount;

void CfgOvMenuScanPresets();
bool CfgOvMenuLoadCurrent();
void CfgOvMenuApply(bool chapterEdge);
bool CfgOvMenuCycle(int delta, bool applyNow);
void CfgOvMenuRestoreTouched();
bool CfgOvMenuSetById(const char* id, bool applyNow);
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_menu_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>
#include <cstdint>

void MenuToggle();
extern std::atomic_uint32_t g_menuBracketPendingAt;
extern uint32_t g_menuIgnoreOpenUntil;
extern uint32_t g_menuCmdStamp;
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_visual_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void Log(const char* fmt, ...);
void SaveSettings();
void MenuMarkDirty();
void MenuToggle();
void MenuReturnReset();
void MenuMarkDirty();
void PluginMenuRefresh();

extern bool g_settingsDirty;
extern uint32_t g_settingsSaveAt;
extern bool g_optPluginPlatform;
extern bool g_optClientBotNames;
extern bool g_optSpotlightVision;
extern int g_spotlightBrightnessPct;
extern int g_spotlightRadius;
extern int g_spotlightColorR;
extern int g_spotlightColorG;
extern int g_spotlightColorB;
extern int g_teamWorldNamesColor;
extern int g_teamWorldNamesSize;
extern int g_survivorGlowColor[8];
extern constexpr int kTeamHudCharMax = 8;
extern const int kSurvivorGlowPreset[8];
extern bool g_menuVisible;
extern int g_menuPage;
extern int g_menuSub;

void SurvivorGlowConfigChanged();
void BotNameResetValue(int role);
bool BotNameAssignUtf8Value(int role, const char* value);
void SpotlightVisionSetEnabled(bool on, bool user);
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_background_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void SaveSettings();
bool SkeetoFeaturesOn();

void BackgroundApplyConfig();
bool SkeetoBackgroundReload();
bool SkeetoBackgroundNext();
int SkeetoBackgroundCount();
const char* SkeetoBackgroundCurrentId();
const char* SkeetoBackgroundCurrentName();

extern bool g_optBackgroundEngine;
extern char g_backgroundId[64];
extern std::atomic_int g_fastLoadCommand;
extern std::atomic_int g_fastLoadDiagCommand;
extern std::atomic_bool g_fastLoadReport;
extern std::atomic_bool g_fastLoadReset;
extern std::atomic_int g_backgroundPauseRequest;
extern std::atomic_bool g_backgroundCoreInitialized;
extern std::atomic_bool g_backgroundShutdownPending;
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_diag_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);

extern std::atomic_uint32_t g_renderProbeUntil;
extern int64_t g_renderProbeQpcFreq;
extern uint32_t g_renderProbeFrames;
extern uint32_t g_renderProbeSlowFrames;
extern uint32_t g_renderProbeMaxTotalUs;
extern uint32_t g_renderProbeMaxOrigUs;
extern uint32_t g_renderProbeMaxSkeetoUs;
extern std::atomic_bool g_paintInGame;
extern std::atomic_bool g_paintLoading;
extern bool g_hudPostMissionQuiet;
extern std::atomic_bool g_mapEnterGameThreadResetPending;
extern std::atomic_bool g_mapEnterCvarReapplyPending;
extern std::atomic_uint32_t g_paintLastDtMs;
extern int g_hudMatN;
extern int g_hudMatCreateTotal;
extern unsigned g_surfTextureDrawFaults;
extern unsigned g_surfTextureQueryFaults;
extern unsigned g_surfTextureCreateFaults;
extern unsigned g_hudMatInvalidations;
extern unsigned g_texXhairInvalidations;
extern uint32_t g_overlayClearAt;
extern bool g_throwLandOnAttack;
extern int g_offThrowTime;
extern int g_handleLookupState;
extern std::atomic_uint32_t g_clientUiWaitFaults;
extern std::atomic_bool g_holdSemiHookAlive;
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_nav_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void MenuMarkDirty();

extern bool g_settingsDirty;
extern uint32_t g_settingsSaveAt;
extern bool g_optSupplyRadar;
extern bool g_optSupplyScan;
extern bool g_supplyScanArm;
extern bool g_sktUiReloadRequest;
extern bool g_sktUiVideoRequest;

void RadarMenuChanged();
void RadarConsoleStatus();
bool RadarMenuItemEnabled(unsigned label);
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_client_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void MenuMarkDirty();
bool ListenDetectHost();
bool EngInGame();

extern bool g_settingsDirty;
extern uint32_t g_settingsSaveAt;
extern bool g_optHideAllCustomHud;
extern bool g_optPauseSampling;
extern bool g_optLocalBug;
extern bool g_optClientAcidOutline;
extern bool g_optCampaignTankPropOutline;
extern bool g_optCampaignTankBodyOutline;
extern bool g_optCampaignWitchOutline;
extern bool g_optLaserSightOutline;
extern bool g_optInteractScan;
extern bool g_optHideAllWorldHud;
extern bool g_interactScanArm;
extern bool g_optLocalCharChange;

void ClientUxAcidOutlineClear();
struct XhairSettings { bool hideAll; };
extern XhairSettings g_xhairSettings;
void XhairNotifyChanged();
void XhairTick();
void LocalPlaySetCharChangeEnabled(bool on, const char* reason);
int LocalPlayCharacterFromToken(const char* token);
void LocalPlayQueueCharacter(int character);
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skcmd_chap_bus_externs.h").write_text(
        """#pragma once

void ConEcho(const char* s);
void ChapStatsBeginHold();
void ChapStatsEndHold();
bool ChapStatsScoreLoad();
bool EngInGame();
extern void* g_engine;
#include "skeeto_chapstats_settings.h"
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_kb_list_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>

void Log(const char* fmt, ...);
void SkeetoGameRoot(char* out, size_t n);
extern bool g_optKbListSection;
extern std::atomic_bool g_paintLoading;
extern std::atomic_bool g_uiEnglish;
""",
        encoding="utf-8",
        newline="\n",
    )


if __name__ == "__main__":
    main()