"""Phase F-extra wave 13: SkCmd bodies + Finale rescue HUD from client_runtime."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"

SKCMD_HEADER_FUNCS = [
    "SkCmd_Cfg",
    "SkCmd_CfgNext",
    "SkCmd_CfgPrev",
    "SkCmd_CfgApply",
    "SkCmd_SkeetoMenu",
    "SkCmd_MainMenuUi",
    "SkCmd_MainMenuNative",
    "SkCmd_MainMenuHome",
    "SkCmd_MainMenuEdit",
    "SkCmd_MainMenuBgRgb",
    "SkCmd_MainMenuBackground",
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
    "SkCmd_FastLoad",
    "SkCmd_LoadProbe",
    "SkCmd_BackgroundPause",
    "SkCmd_BackgroundToggle",
    "SkCmd_BackgroundReload",
    "SkCmd_BackgroundNext",
    "SkCmd_SpotlightBrightness",
    "SkCmd_SpotlightRadius",
    "SkCmd_SpotlightColor",
    "SkCmd_TabBoardBgRgb",
    "SkCmd_ChapterStatsBgRgb",
    "SkCmd_RenderProbe",
    "SkCmd_DumpRenderState",
    "SkCmd_BotNamesToggle",
    "SkCmd_BotNameNick",
    "SkCmd_BotNameRochelle",
    "SkCmd_BotNameCoach",
    "SkCmd_BotNameEllis",
    "SkCmd_BotNameBill",
    "SkCmd_BotNameZoey",
    "SkCmd_BotNameFrancis",
    "SkCmd_BotNameLouis",
    "SkCmd_HudToggle",
    "SkCmd_HudPause",
    "SkCmd_Navigation",
    "SkCmd_SupplyRadar",
    "SkCmd_SupplyRadarEdit",
    "SkCmd_NavigationReload",
    "SkCmd_NavigationGoal",
    "SkCmd_UiReload",
    "SkCmd_UiVideomodeReload",
    "SkCmd_SupplyScan",
    "SkCmd_BugTeleport",
    "SkCmd_AcidOutlineToggle",
    "SkCmd_TankPropOutline",
    "SkCmd_TankBodyOutline",
    "SkCmd_WitchOutline",
    "SkCmd_LaserOutline",
    "SkCmd_InteractScan",
    "SkCmd_WorldHudToggle",
    "SkCmd_XhairToggle",
    "SkCmd_CharacterChangeToggle",
    "SkCmd_Character",
    "SkCmd_HoldSemi",
    "SkCmd_ViewModelMirror",
    "SkCmd_ChapStatsDown",
    "SkCmd_ChapStatsUp",
    "SkCmd_ChapStatsScoreReload",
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
    for i in range(len(lines) - 1, -1, -1):
        s = lines[i].rstrip()
        if s.lstrip().startswith("//"):
            continue
        if pat.match(s):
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


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_adren_shove_hud.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        if anchor in text:
            text = text.replace(anchor, anchor + "\n" + line, 1)
        else:
            raise RuntimeError("vcxproj anchor missing")
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def demote_skcmd(body: str) -> str:
    for name in SKCMD_HEADER_FUNCS:
        body = body.replace(f"static void {name}(", f"void {name}(")
    return body


def patch_runtime_skcmd(text: str) -> str:
    old_includes = '#include "skeeto_adren_shove_hud.h"\n'
    new_includes = (
        '#include "skeeto_adren_shove_hud.h"\n'
        '#include "skeeto_skcmd.h"\n'
        '#include "skeeto_finale_rescue_hud.h"\n'
    )
    if "skeeto_skcmd.h" not in text and old_includes in text:
        text = text.replace(old_includes, new_includes, 1)

    for old in [
        "static void SkCmd_ChapStatsDown(int* cmd);\n",
        "static void SkCmd_ChapStatsUp(int* cmd);\n",
        "static void SkCmd_ChapStatsScoreReload(int* cmd);\n",
        "static void FinaleRescueHudPaint();\n",
    ]:
        text = text.replace(old, "")

    text = text.replace(
        "\tif (g_optFinaleRescueHud && g_finaleRescueActive) return true;\n",
        "\tif (g_optFinaleRescueHud && FinaleRescueHudIsLive()) return true;\n",
    )
    text = text.replace(
        "\t\tif (customHudVisible && (HudWantsDraw(g_optFinaleRescueHud, 32) || g_finaleRescueActive)) FinaleRescueHudPaint();\n",
        "\t\tif (customHudVisible && (HudWantsDraw(g_optFinaleRescueHud, 32) || FinaleRescueHudIsLive())) FinaleRescueHudPaint();\n",
    )
    return text


def patch_runtime_finale_globals(text: str) -> str:
    blocks = [
        (
            "static bool g_finaleRescueActive = false;\n"
            "static DWORD g_finaleRescueT0 = 0;\n"
            "static bool g_finaleRescueVehicleReady = false;\n"
            "static DWORD g_finaleRescueVehicleAt = 0;\n"
            "static constexpr int kFinaleTankNodeMax = 8;\n"
            "static int g_finaleTankNodeCount = 0;\n",
            "",
        ),
        (
            "int g_finaleHudAlign = 4;             // legacy anchor; ignored after first draw\n"
            "bool g_finaleHudAbs = false;\n"
            "int g_finaleHudOffX = 0;\n"
            "int g_finaleHudOffY = 34;\n"
            "int g_finaleHudFont = 15;\n"
            "int g_finaleHudScale = 100;\n"
            "int g_finaleHudLayoutFont = 15;\n"
            "static unsigned long g_finaleHudFontId = 0;\n"
            "static int g_finaleHudFontTall = 0;\n"
            "static unsigned long g_finaleHudFontSmId = 0;\n"
            "static int g_finaleHudFontSmTall = 0;\n",
            "",
        ),
    ]
    for old, new in blocks:
        text = text.replace(old, new)
    text = text.replace("void ClampFinaleHud() { ClampHud6(&g_finaleHudAlign, &g_finaleHudOffX, &g_finaleHudOffY, &g_finaleHudFont, g_finaleHudAbs); }\n", "")
    text = text.replace(
        "void FinaleHudInvalidateFont() {\n"
        "\tg_finaleHudFontId = 0;\n"
        "\tg_finaleHudFontTall = 0;\n"
        "\tg_finaleHudFontSmId = 0;\n"
        "\tg_finaleHudFontSmTall = 0;\n"
        "}\n\n",
        "",
    )
    return text


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)

    sk_ranges: list[tuple[int, int]] = []
    sk_lo = line_of_def(lines, "SkCmd_CfgStatus")
    sk_hi = find_block_end(lines, line_of_def(lines, "SkCmd_CfgApply"))
    sk_ranges.append((sk_lo, sk_hi))

    sk_lo = line_of_def(lines, "SkCmd_SkeetoMenu")
    sk_hi = find_block_end(lines, sk_lo)
    sk_ranges.append((sk_lo, sk_hi))

    sk_lo = line_of_def(lines, "SkCmd_MainMenuUi")
    sk_hi = find_block_end(lines, line_of_def(lines, "SkCmd_Spotlight"))
    sk_ranges.append((sk_lo, sk_hi))

    fwd_lo = line_of(lines, "static bool SkCmdParseBoundedAt(const int* cmd, int index, int lo, int hi, int* out);")
    sk_lo = fwd_lo
    vm_lo = line_of(lines, "static void SkCmd_ViewModelMirror(int* cmd)")
    sk_hi = find_block_end(lines, vm_lo)
    sk_ranges.append((sk_lo, sk_hi))

    sk_lo = line_of_def(lines, "SkCmd_ChapStatsDown")
    sk_hi = find_block_end(lines, line_of_def(lines, "SkCmd_ChapStatsScoreReload"))
    sk_ranges.append((sk_lo, sk_hi))

    finale_ranges: list[tuple[int, int]] = []
    fin_lo = line_of_def(lines, "FinaleHudEnsureFonts")
    fin_hi = find_block_end(lines, fin_lo)
    finale_ranges.append((fin_lo, fin_hi))

    fin_lo = line_of(lines, "// Finale HUD is deliberately event-driven:")
    fin_hi = find_block_end(lines, line_of_def(lines, "FinaleRescueHudClear"))
    finale_ranges.append((fin_lo, fin_hi))

    fin_lo = line_of_def(lines, "FinaleRescueHudStart")
    fin_hi = find_block_end(lines, line_of_def(lines, "FinaleRescueHudOnVehicleReady"))
    finale_ranges.append((fin_lo, fin_hi))

    fin_lo = line_of_def(lines, "FinaleRescueHudPaint")
    fin_hi = find_block_end(lines, fin_lo)
    finale_ranges.append((fin_lo, fin_hi))

    sk_body = ""
    for lo, hi in sk_ranges:
        sk_body += extract_lines(lines, lo, hi)
    sk_body = demote_skcmd(sk_body)

    fin_body = ""
    for lo, hi in finale_ranges:
        fin_body += extract_lines(lines, lo, hi)
    fin_body = fin_body.replace("static void FinaleHudEnsureFonts()", "static void FinaleHudEnsureFonts()")
    fin_body = fin_body.replace("static void FinaleRescueHudPaint()", "void FinaleRescueHudPaint()")

    remove = sk_ranges + finale_ranges
    new_runtime = patch_runtime_finale_globals(patch_runtime_skcmd("".join(remove_ranges(lines, remove))))

    skcmd_h = "#pragma once\n\n"
    for name in SKCMD_HEADER_FUNCS:
        skcmd_h += f"void {name}(int* cmd);\n"

    (CORE / "skeeto_skcmd.h").write_text(skcmd_h, encoding="utf-8", newline="\n")

    (CORE / "skeeto_skcmd_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void Log(const char* fmt, ...);
void SaveSettings();
void MenuMarkDirty();
void MenuToggle();
void EngClientCmd(const char* cmd);

extern void* g_cvar;
extern void* g_engine;
extern bool g_settingsDirty;
extern uint32_t g_settingsSaveAt;
extern std::atomic_uint32_t g_menuBracketPendingAt;
extern uint32_t g_menuIgnoreOpenUntil;
extern uint32_t g_menuCmdStamp;
extern bool g_optCfgOverride;
extern bool g_optCfgOverrideRestore;
extern char g_cfgOverridePreset[64];
extern int g_cfgOvPresetCount;
extern int g_cfgOvPresetIdx;
extern bool g_cfgOvNeedScan;
extern char g_cfgOvPresets[32][64];
extern int g_cfgOvTouchedCount;

void CfgOvScanPresets();
bool CfgOvLoadCurrent();
void CfgOvApply(bool chapterEdge);
bool CfgOvCycle(int delta, bool applyNow);
void CfgOvRestoreTouched();

bool SkeetoFeaturesOn();
bool EngInGame();
bool ListenDetectHost();

void ViewModelConsoleMirror(int* cmd);
void MainUiShortcutRequest(int mode);
void MainUiSetEnabled(bool on);
void MainUiSettingsChanged();
extern bool g_optMainMenuUi;
extern std::atomic_uint32_t g_mainUiBackdropRgb;
extern std::atomic_bool g_mainUiBackgroundOnly;
extern std::atomic_uint32_t g_mainUiRequest;

void SpotlightVisionSetEnabled(bool on, bool user);
extern bool g_optSpotlightVision;
void AcidOutlineToggleFromCommand();
extern bool g_optClientAcidOutline;
void NavigationReloadMap();
void NavigationGoalCycle(int value, bool fromCommand);
bool SupplyRadarEditFromCommand(int argc, const char* arg);
void SktUiSoftReload(bool fonts);
void ClientUxScanSupplies();
void ClientUxTeleportToBug();
bool CharacterChangeFromCommand(int character);
int LocalPlayCharacterFromToken(const char* token);
void LocalPlayQueueCharacter(int character);
extern bool g_optClientHoldSemiFire;
extern bool g_optClientHoldSemiAac;
extern int g_holdSemiRate;
unsigned HoldSemiCycleBaseMs();
unsigned HoldSemiCycleSpanMs();
unsigned HoldSemiReleaseMs();
unsigned HoldSemiClickCount();
unsigned HoldSemiClickFailCount();
void MenuShellClampSfxVol();
unsigned HoldSemiClickFailCount();

extern std::atomic_int g_fastLoadCommand;
extern std::atomic_int g_fastLoadDiagCommand;
extern std::atomic_bool g_fastLoadReport;
extern std::atomic_bool g_fastLoadReset;
extern std::atomic_bool g_fastLoadLocalLevelEdge;
extern std::atomic_bool g_fastLoadLocalTransitionPending;
extern std::atomic_bool g_fastLoadLocalTransitionEnabled;
extern std::atomic_bool g_fastLoadLocalLevel;
extern bool g_hudPaused;
extern bool g_optCustomHudVisible;
extern bool g_optWorldHudVisible;
extern bool g_optXhairVisible;
extern bool g_optSupplyRadar;
extern bool g_optNavigation;
extern bool g_optInteractScan;
extern bool g_optCampaignTankPropOutline;
extern bool g_optCampaignTankBodyOutline;
extern bool g_optCampaignWitchOutline;
extern bool g_optLaserSightOutline;
extern bool g_optCharacterChange;
extern bool g_optClientBotNames;
extern char g_botNames[8][64];
extern int g_worldNamesColorR;
extern int g_worldNamesColorG;
extern int g_worldNamesColorB;
extern int g_worldNamesSize;
extern int g_spotlightBrightness;
extern int g_spotlightRadius;
extern int g_spotlightColorR;
extern int g_spotlightColorG;
extern int g_spotlightColorB;
constexpr int kSpotlightBrightnessMin = 20;
constexpr int kSpotlightBrightnessMax = 200;
constexpr int kSpotlightRadiusMin = 250;
constexpr int kSpotlightRadiusMax = 1200;
extern std::atomic_uint32_t g_renderProbeUntil;
extern int64_t g_renderProbeQpcFreq;
extern uint32_t g_renderProbeFrames;
extern uint32_t g_renderProbeSlowFrames;
extern uint32_t g_renderProbeMaxTotalUs;
extern uint32_t g_renderProbeMaxOrigUs;
extern uint32_t g_renderProbeMaxSkeetoUs;
struct ThrowPredictDiag { std::atomic_uint32_t probeMaxUs; };
extern ThrowPredictDiag g_throwPredictDiag;
extern std::atomic_bool g_paintInGame;
extern std::atomic_bool g_paintLoading;
extern bool g_hudPostMissionQuiet;
extern std::atomic_bool g_mapEnterGameThreadResetPending;
extern std::atomic_bool g_mapEnterCvarReapplyPending;

struct PanelStyle;
struct PanelStyle {
	int cr, cg, cb;
	int bg;
};
PanelStyle& TabBoardDisplay();
void MenuMarkDirty();
extern struct ChapStatsSettings {
	PanelStyle style;
	bool enabled;
} g_chapStatsSettings;
bool ChapStatsScoreLoad();
void ChapStatsBeginHold();
void ChapStatsEndHold();

void SurvivorGlowFromCommand(int* cmd, int character, const char* commandName);
void PluginsFromCommand(int* cmd);
void BackgroundEngineToggle();
void BackgroundEngineRescan();
void BackgroundEngineNext();
void BackgroundEnginePause(bool paused);
extern bool g_optBackgroundEngine;
extern bool g_backgroundPaused;
extern int g_backgroundVolume;

struct FastLoadSettings;
extern FastLoadSettings g_fastLoadSettings;

""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_skcmd.cpp").write_text(
        '#include "skeeto_skcmd.h"\n'
        '#include "skeeto_skcmd_bus_externs.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_settings_file_save.h"\n'
        '#include "skeeto_fast_load_settings.h"\n'
        '#include "skeeto_mainui_services.h"\n'
        '#include "skeeto_navigation.h"\n'
        '#include "skeeto_acid_outline.h"\n'
        '#include "skeeto_client_feature_menu_externs.h"\n'
        '#include "skeeto_chapstats_settings.h"\n'
        '#include "skeeto_chapstats_score_config.h"\n'
        '#include "skeeto_chapstats_panel.h"\n'
        '#include "skeeto_tab_board.h"\n'
        '#include "skeeto_plugin_platform.h"\n'
        '#include "skeeto_world_names_runtime.h"\n'
        '#include "skeeto_spotlight_vision.h"\n'
        '#include "skeeto_idle_flashlight.h"\n'
        '#include "skeeto_survivor_glow.h"\n'
        '#include "skeeto_background_engine.h"\n'
        '#include "skeeto_ui_reload.h"\n'
        '#include "skeeto_supply_radar.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n"
        "#include <cmath>\n\n"
        + sk_body,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_finale_rescue_hud.h").write_text(
        """#pragma once
#include <Windows.h>

extern int g_finaleHudAlign;
extern bool g_finaleHudAbs;
extern int g_finaleHudOffX;
extern int g_finaleHudOffY;
extern int g_finaleHudFont;
extern int g_finaleHudScale;
extern int g_finaleHudLayoutFont;

void ClampFinaleHud();
void FinaleHudResetPos();
void FinaleHudInvalidateFont();
void FinaleHudNudgeScreen(int dx, int dy);

void FinaleRescueHudClear();
void FinaleRescueHudStart(const char* eventName);
void FinaleRescueHudOnTankSpawn();
void FinaleRescueHudOnVehicleReady();
bool FinaleRescueHudIsLive();
void FinaleRescueHudPaint();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_finale_rescue_hud_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>
extern bool g_optFinaleRescueHud;
extern void* g_engine;
extern std::atomic_bool g_run;
bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
bool IdleSwapDeferEntityHud(bool preview);
void Log(const char* fmt, ...);
""",
        encoding="utf-8",
        newline="\n",
    )

    finale_preamble = (
        '#include "skeeto_finale_rescue_hud.h"\n'
        '#include "skeeto_finale_rescue_hud_bus_externs.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_ui_text.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        '#include "skeeto_menu_pages.h"\n'
        "#include <Windows.h>\n"
        "#include <cstdio>\n\n"
        "static constexpr int kFinaleTankNodeMax = 8;\n"
        "static bool g_finaleRescueActive = false;\n"
        "static DWORD g_finaleRescueT0 = 0;\n"
        "static bool g_finaleRescueVehicleReady = false;\n"
        "static DWORD g_finaleRescueVehicleAt = 0;\n"
        "static int g_finaleTankNodeCount = 0;\n"
        "int g_finaleHudAlign = 4;\n"
        "bool g_finaleHudAbs = false;\n"
        "int g_finaleHudOffX = 0;\n"
        "int g_finaleHudOffY = 34;\n"
        "int g_finaleHudFont = 15;\n"
        "int g_finaleHudScale = 100;\n"
        "int g_finaleHudLayoutFont = 15;\n"
        "static unsigned long g_finaleHudFontId = 0;\n"
        "static int g_finaleHudFontTall = 0;\n"
        "static unsigned long g_finaleHudFontSmId = 0;\n"
        "static int g_finaleHudFontSmTall = 0;\n\n"
        "void ClampFinaleHud() { ClampHud6(&g_finaleHudAlign, &g_finaleHudOffX, &g_finaleHudOffY, &g_finaleHudFont, g_finaleHudAbs); }\n"
        "void FinaleHudResetPos() {\n"
        "\tg_finaleHudAlign = 4;\n"
        "\tg_finaleHudOffX = 0;\n"
        "\tg_finaleHudOffY = 34;\n"
        "\tg_finaleHudAbs = false;\n"
        "}\n"
        "void FinaleHudInvalidateFont() {\n"
        "\tg_finaleHudFontId = 0;\n"
        "\tg_finaleHudFontTall = 0;\n"
        "\tg_finaleHudFontSmId = 0;\n"
        "\tg_finaleHudFontSmTall = 0;\n"
        "}\n"
        "void FinaleHudNudgeScreen(int dx, int dy) {\n"
        "\tHudNudgeAbs(&g_finaleHudAbs, &g_finaleHudOffX, &g_finaleHudOffY, g_finaleHudAlign, dx, dy);\n"
        "}\n"
        "bool FinaleRescueHudIsLive() { return g_finaleRescueActive; }\n\n"
    )

    (CORE / "skeeto_finale_rescue_hud.cpp").write_text(
        finale_preamble + fin_body,
        encoding="utf-8",
        newline="\n",
    )

    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    ensure_vcxproj(["skeeto_skcmd.cpp", "skeeto_finale_rescue_hud.cpp"])
    print("wave_f13 extract OK")


if __name__ == "__main__":
    main()