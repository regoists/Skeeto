"""Phase F-extra wave 15: CfgOv, skt_cvar, fastload pump, SkCmd leftovers."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"


def line_of_skcmd(lines: list[str], name: str) -> int:
    needle = f" {name}("
    for i in range(len(lines) - 1, -1, -1):
        s = lines[i]
        if needle not in s:
            continue
        if "void" in s or "static void" in s:
            return i + 1
    return line_of_def(lines, name)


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


def demote_functions(body: str, names: list[str]) -> str:
    for name in names:
        body = re.sub(rf"\bstatic void {re.escape(name)}\(", f"void {name}(", body)
        body = re.sub(rf"\bstatic bool {re.escape(name)}\(", f"bool {name}(", body)
        body = re.sub(rf"\bstatic int {re.escape(name)}\(", f"int {name}(", body)
        body = re.sub(rf"\bstatic const wchar_t\* {re.escape(name)}\(", f"const wchar_t* {name}(", body)
    return body


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_kb_list_section.cpp" />'
    if anchor not in text:
        anchor = '    <ClCompile Include="core\\skeeto_skcmd_chapstats.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        text = text.replace(anchor, anchor + "\n" + line, 1)
        anchor = line
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def patch_runtime(text: str) -> str:
    inc_anchor = '#include "skeeto_kb_list_section.h"\n'
    new_includes = (
        '#include "skeeto_kb_list_section.h"\n'
        '#include "skeeto_cfg_override_impl.h"\n'
        '#include "skeeto_skt_cvar.h"\n'
        '#include "skeeto_fastload_game_pump.h"\n'
        '#include "skeeto_nativeui_commands.h"\n'
    )
    if "skeeto_cfg_override_impl.h" not in text and inc_anchor in text:
        text = text.replace(inc_anchor, new_includes, 1)

    for snippet in (
        "static void SktCvarSuspendLive();\n",
        "static void SktCvarResumeLive();\n",
        "static void SktCvarReapplyOnMapEnter();\n",
        "static void SktCvarApplyLoaded();\n",
        "static void SktCvarFlushPins(bool force);\n",
        "static bool SktCvarSetFromString(void* var,const char* name,const char* value);\n",
        "static void FastLoadBeginLocalReady(bool background);\n",
        "static const wchar_t* FastLoadStatusText();\n",
        "static bool FastLoadAttachFailed();\n",
        "void FastLoadGamePump();\n",
    ):
        text = text.replace(snippet, "")

    if "void SkCmd_Cvar(int* cmd);" not in text and "skeeto_skcmd_decls.h" in text:
        pass  # SkCmd_Cvar declared in skeeto_skt_cvar.h for Register path

    # Drop stray nativeui include mid-file
    text = text.replace('#include "skeeto_nativeui_commands.h"\n', "", 1)

    cfg_menu = """void CfgOvMenuScanPresets() { CfgOvScanPresets(); }
bool CfgOvMenuLoadCurrent() { return CfgOvLoadCurrent(); }
void CfgOvMenuApply(bool chapterEdge) { CfgOvApply(chapterEdge); }
bool CfgOvMenuCycle(int delta, bool applyNow) { return CfgOvCycle(delta, applyNow); }
void CfgOvMenuRestoreTouched() { CfgOvRestoreTouched(); }
bool CfgOvMenuSetById(const char* id, bool applyNow) { return CfgOvSetById(id, applyNow); }
"""
    if "CfgOvMenuScanPresets()" not in text or "CfgOvScanPresets();" not in text:
        anchor = "static void RegisterSkeetoCvarCommands() {"
        if anchor in text:
            text = text.replace(anchor, cfg_menu + "\n" + anchor, 1)

    return text


def update_decls() -> None:
    decl = CORE / "skeeto_skcmd_decls.h"
    text = decl.read_text(encoding="utf-8")
    extras = [
        "void SkCmd_MainMenuUi(int* cmd);",
        "void SkCmd_MainMenuNative(int* cmd);",
        "void SkCmd_MainMenuHome(int* cmd);",
        "void SkCmd_MainMenuEdit(int* cmd);",
        "void SkCmd_MainMenuBgRgb(int* cmd);",
        "void SkCmd_MainMenuBackground(int* cmd);",
        "void SkCmd_HoldSemi(int* cmd);",
        "void SkCmd_ViewModelMirror(int* cmd);",
    ]
    for line in extras:
        if line not in text:
            text = text.rstrip() + "\n" + line + "\n"
    decl.write_text(text, encoding="utf-8", newline="\n")


def update_cfg_externs() -> None:
    p = CORE / "skeeto_cfg_override_externs.h"
    text = p.read_text(encoding="utf-8")
    extra = "bool CfgOvMenuSetById(const char* id, bool applyNow);\n"
    if extra.strip() not in text:
        if not text.endswith("\n"):
            text += "\n"
        text += extra
    p.write_text(text, encoding="utf-8", newline="\n")


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)
    ranges: list[tuple[int, int]] = []

    cfg_enum_lo = line_of(lines, "// Config Override: loose cfg/skeeto_*.cfg + vanilla exec each chapter. Default off.")
    cfg_enum_lo = line_of(lines, "enum {", cfg_enum_lo)
    cfg_enum_hi = line_of(lines, "static void CfgOvRestoreTouched();")
    ranges.append((cfg_enum_lo, cfg_enum_hi))

    cfg_impl_lo = line_of(lines, "static bool CfgOvSafeIdChar(char c)")
    cfg_impl_hi = find_block_end(lines, line_of_def(lines, "CfgOvSetById"))
    ranges.append((cfg_impl_lo, cfg_impl_hi))

    skt_data_lo = line_of(lines, "static constexpr int kSktCvarMax = 64")
    skt_data_hi = find_block_end(lines, line_of_def(lines, "SktCvarReapplyOnMapEnter"))
    ranges.append((skt_data_lo, skt_data_hi))

    skt_cmd_lo = line_of(lines, "static void SktCvarConPrint(const char* line)")
    skt_cmd_hi = find_block_end(lines, line_of_def(lines, "SkCmd_Cvar"))
    ranges.append((skt_cmd_lo, skt_cmd_hi))

    pin_lo = line_of(lines, "static void SktCvarPinPath(wchar_t* out, int cap)")
    pin_hi = find_block_end(lines, line_of_def(lines, "SktCvarWritePinJob"))
    ranges.append((pin_lo, pin_hi))

    fast_lo = line_of(lines, "static bool FastLoadAsyncRead(const char* name,int* n,float* f)")
    fast_hi = find_block_end(lines, line_of_def(lines, "FastLoadGamePump"))
    ranges.append((fast_lo, fast_hi))

    mm_lo = line_of_def(lines, "SkCmd_MainMenuUi")
    mm_hi = find_block_end(lines, line_of_def(lines, "SkCmd_MainMenuBackground"))
    ranges.append((mm_lo, mm_hi))

    hold_lo = line_of_skcmd(lines, "SkCmd_HoldSemi")
    vm_lo = line_of_skcmd(lines, "SkCmd_ViewModelMirror")
    hold_hi = vm_lo if "{" not in lines[vm_lo - 1] or "}" in lines[vm_lo - 1] else find_block_end(lines, vm_lo)
    ranges.append((hold_lo, hold_hi))

    bot_lo = line_of_def(lines, "SkCmd_BotName")
    bot_hi = find_block_end(lines, bot_lo)
    ranges.append((bot_lo, bot_hi))

    wn_lo = line_of_def(lines, "WorldNamesParseInt")
    wn_hi = find_block_end(lines, wn_lo)
    ranges.append((wn_lo, wn_hi))

    cfg_body = demote_functions(
        extract_lines(lines, cfg_enum_lo, cfg_enum_hi)
        + extract_lines(lines, cfg_impl_lo, cfg_impl_hi),
        ["CfgOvScanPresets", "CfgOvLoadCurrent", "CfgOvApply", "CfgOvSelectPreset", "CfgOvCycle", "CfgOvSetById", "CfgOvRestoreTouched"],
    )
    cfg_inc = (
        '#include "skeeto_cfg_override_externs.h"\n'
        '#include "skeeto_cfg_override_impl.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        "#include <Windows.h>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "extern char g_gameL4d2Dir[];\n"
        "bool SkeetoFeaturesOn();\n"
        "void EngClientCmd(const char* cmd);\n\n"
    )
    (CORE / "skeeto_cfg_override_impl.h").write_text(
        """#pragma once

enum CfgOvLimits {
\tkCfgOvMaxPresets = 16,
\tkCfgOvMaxLines = 64,
\tkCfgOvLineMax = 240,
\tkCfgOvIdMax = 48,
\tkCfgOvMaxFileBytes = 64u * 1024u,
\tkCfgOvMaxTracked = 96
};

extern char g_cfgOvPresets[CfgOvLimits::kCfgOvMaxPresets][CfgOvLimits::kCfgOvIdMax];
extern int g_cfgOvPresetCount;
extern int g_cfgOvPresetIdx;
extern int g_cfgOvTouchedCount;

void CfgOvScanPresets();
bool CfgOvLoadCurrent();
void CfgOvApply(bool chapterEdge);
bool CfgOvCycle(int delta, bool applyNow);
bool CfgOvSetById(const char* id, bool applyNow);
void CfgOvRestoreTouched();
""",
        encoding="utf-8",
        newline="\n",
    )
    cfg_body = cfg_body.replace("kCfgOvMaxPresets", "CfgOvLimits::kCfgOvMaxPresets")
    cfg_body = cfg_body.replace("kCfgOvMaxLines", "CfgOvLimits::kCfgOvMaxLines")
    cfg_body = cfg_body.replace("kCfgOvLineMax", "CfgOvLimits::kCfgOvLineMax")
    cfg_body = cfg_body.replace("kCfgOvIdMax", "CfgOvLimits::kCfgOvIdMax")
    cfg_body = cfg_body.replace("kCfgOvMaxFileBytes", "CfgOvLimits::kCfgOvMaxFileBytes")
    cfg_body = cfg_body.replace("kCfgOvMaxTracked", "CfgOvLimits::kCfgOvMaxTracked")
    cfg_body = cfg_body.replace("static_assert(kCfgOvIdMax == kCfgOverridePresetMax", "static_assert(CfgOvLimits::kCfgOvIdMax == kCfgOverridePresetMax")
    (CORE / "skeeto_cfg_override_impl.cpp").write_text(cfg_inc + cfg_body, encoding="utf-8", newline="\n")

    skt_body = demote_functions(
        extract_lines(lines, skt_data_lo, skt_data_hi)
        + extract_lines(lines, skt_cmd_lo, skt_cmd_hi)
        + extract_lines(lines, pin_lo, pin_hi),
        [
            "SktCvarSuspendLive",
            "SktCvarResumeLive",
            "SktCvarReapplyOnMapEnter",
            "SktCvarApplyLoaded",
            "SktCvarFlushPins",
            "SktCvarPinPath",
            "SktCvarConPrint",
            "SktCvarFormatValue",
            "UiLanguagePump",
            "UiReadGameLanguage",
            "SkCmd_Cvar",
        ],
    )
    skt_inc = (
        '#include "skeeto_skt_cvar.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_escui_editor.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_idle_flashlight.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n"
        "#include <cmath>\n\n"
        "int CmdArgC(const int* cmd);\n"
        "const char* CmdArg(const int* cmd, int i);\n"
        "void ConEcho(const char* s);\n"
        "void Log(const char* fmt, ...);\n"
        "bool SkeetoFeaturesOn();\n"
        "void MenuMarkDirty();\n"
        "bool UiResolveEnglish(int mode, const char* language);\n"
        "extern void* g_cvar;\n"
        "extern std::atomic_bool g_pureSuppress;\n"
        "extern bool g_optSktCvarRemember;\n"
        "extern int g_uiLang;\n"
        "extern bool g_uiAutoEnglish;\n"
        "extern std::atomic_bool g_uiEnglish;\n"
        "extern char g_mapHudLayoutStem[];\n"
        "extern char g_botNameMenuStatus[];\n"
        "extern std::atomic_bool g_run;\n"
        "extern bool g_uiLanguageReady;\n\n"
    )
    (CORE / "skeeto_skt_cvar.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>

struct SktCvarSlot;
constexpr int kSktCvarMax = 64;

extern int g_sktCvarN;
extern bool g_sktCvarPinsLoaded;
extern DWORD g_sktCvarSaveAt;

void SktCvarEnsureLoaded();
void SktCvarClearPins();
void SktCvarWritePinJob();
int SktCvarMenuWrite(const char* name, float value);
void SkCmd_Cvar(int* cmd);

void SktCvarSuspendLive();
void SktCvarResumeLive();
void SktCvarReapplyOnMapEnter();
void SktCvarFlushPins(bool force);

void MenuShellLanguagePublish();
void UiLanguagePump();
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_skt_cvar.cpp").write_text(skt_inc + skt_body, encoding="utf-8", newline="\n")

    fast_body = demote_functions(
        extract_lines(lines, fast_lo, fast_hi),
        [
            "FastLoadAsyncRead",
            "FastLoadAsyncWrite",
            "FastLoadVpkTarget",
            "FastLoadVpkMission",
            "FastLoadAsyncEdge",
            "FastLoadBindNativeAsync",
            "FastLoadBeginLocalReady",
        ],
    )
    fast_inc = (
        '#include "skeeto_fastload_game_pump.h"\n'
        '#include "skeeto_fast_load_settings.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_memread.h"\n'
        "#include <Windows.h>\n"
        "#include <Psapi.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "bool SkeetoFeaturesOn();\n"
        "void ConEcho(const char* s);\n"
        "bool EngDrawingLoading();\n"
        "extern void* g_engine;\n"
        "extern void* g_engineVgui;\n"
        "extern std::atomic_bool g_run;\n"
        "extern std::atomic_bool g_paintLoading;\n"
        "extern std::atomic_bool g_paintInGame;\n"
        "extern std::atomic_int g_fastLoadCommand;\n"
        "extern std::atomic_int g_fastLoadDiagCommand;\n"
        "extern std::atomic_bool g_fastLoadReport;\n"
        "extern std::atomic_bool g_fastLoadReset;\n"
        "extern std::atomic_bool g_fastLoadLocalLevelEdge;\n"
        "extern std::atomic_bool g_fastLoadLocalTransitionPending;\n"
        "extern std::atomic_bool g_fastLoadLocalLevel;\n"
        "extern std::atomic_bool g_fastLoadLocalTransitionEnabled;\n\n"
    )
    (CORE / "skeeto_fastload_game_pump.h").write_text(
        "#pragma once\n\nvoid FastLoadGamePump();\nvoid FastLoadBeginLocalReady(bool background);\n",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_fastload_game_pump.cpp").write_text(fast_inc + fast_body, encoding="utf-8", newline="\n")

    mm_body = demote_functions(
        extract_lines(lines, mm_lo, mm_hi),
        [
            "SkCmd_MainMenuUi",
            "SkCmd_MainMenuNative",
            "SkCmd_MainMenuHome",
            "SkCmd_MainMenuEdit",
            "SkCmd_MainMenuBgRgb",
            "SkCmd_MainMenuBackground",
        ],
    )
    mm_inc = (
        '#include "skeeto_skcmd_decls.h"\n'
        '#include "skeeto_mainui_shortcuts.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "int CmdArgC(const int* cmd);\n"
        "const char* CmdArg(const int* cmd, int i);\n"
        "void ConEcho(const char* s);\n"
        "void MainUiSetEnabled(bool on);\n"
        "void MainUiUseNative();\n"
        "void MainUiShortcutRequest(int which);\n"
        "void MainUiSettingsChanged();\n"
        "extern bool g_optMainMenuUi;\n"
        "extern std::atomic_bool g_mainUiMenuContext;\n"
        "extern std::atomic_uint g_mainUiHome;\n"
        "extern bool g_mainUiOwned;\n"
        "extern bool g_mainUiNative;\n"
        "extern bool g_mainUiModal;\n"
        "extern bool g_mainUiFault;\n"
        "extern char g_mainUiModalName[];\n"
        "extern char g_mainUiModalClass[];\n"
        "extern bool g_mainUiModalKeyboard;\n"
        "extern bool g_mainUiModalMouse;\n"
        "extern int g_mainUiModalChildren;\n"
        "extern int g_mainUiPopupTotal;\n"
        "extern int g_mainUiPopupChecked;\n"
        "extern const char* g_mainUiGate;\n"
        "extern const char* g_mainUiLastGate;\n"
        "extern unsigned g_mainUiPaintCount;\n"
        "extern unsigned g_mainUiHideCount;\n"
        "extern unsigned g_mainUiDrawCount;\n"
        "extern int g_mainUiPaintMode;\n"
        "extern int g_mainUiSearchVisited;\n"
        "extern int g_mainUiSearchHits;\n"
        "extern bool g_mainUiConnected;\n"
        "extern bool g_mainUiInGame;\n"
        "extern bool g_mainUiLoading;\n"
        "extern unsigned int g_mainUiSearchRoot;\n"
        "extern int g_mainUiPanel;\n"
        "extern int g_mainUiFlyout;\n"
        "extern const char* g_mainUiLastCommand;\n"
        "extern int g_mainUiNotice;\n"
        "extern bool g_mainUiUnderlay;\n"
        "extern bool g_backgroundGameUiHooked;\n"
        "extern int g_mainUiBackdrop;\n"
        "extern int g_mainUiAddonsState;\n"
        "extern bool g_optBackgroundEngine;\n"
        "extern bool g_backgroundWasMenuActive;\n"
        "extern std::atomic_int g_mainUiRequest;\n"
        "extern std::atomic_bool g_mainUiBackgroundOnly;\n"
        "extern int g_mainUiBackdropRgb;\n\n"
    )
    (CORE / "skeeto_skcmd_mainmenu.cpp").write_text(mm_inc + mm_body, encoding="utf-8", newline="\n")

    misc_body = demote_functions(
        extract_lines(lines, hold_lo, hold_hi),
        ["SkCmd_HoldSemi", "SkCmd_ViewModelMirror"],
    )
    misc_inc = (
        '#include "skeeto_skcmd_decls.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_hold_semi.h"\n'
        '#include "skeeto_viewmodel_mirror.h"\n'
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "int CmdArgC(const int* cmd);\n"
        "const char* CmdArg(const int* cmd, int i);\n"
        "void ConEcho(const char* s);\n"
        "void MenuMarkDirty();\n"
        "void ViewModelConsoleMirror(int* cmd);\n"
        "extern bool g_optClientHoldSemiFire;\n"
        "extern bool g_optClientHoldSemiAac;\n"
        "extern int g_holdSemiRate;\n"
        "extern bool g_settingsDirty;\n"
        "extern uint32_t g_settingsSaveAt;\n\n"
    )
    (CORE / "skeeto_skcmd_hold_viewmodel.cpp").write_text(misc_inc + misc_body, encoding="utf-8", newline="\n")

    native_h = CORE / "skeeto_nativeui_commands.h"
    native_src = native_h.read_text(encoding="utf-8")
    native_src = native_src.replace("static void NativeUiCommand", "void NativeUiCommand")
    native_src = native_src.replace("static void SkCmd_ChatUi", "void SkCmd_ChatUi")
    native_src = native_src.replace("static void SkCmd_ConsoleUi", "void SkCmd_ConsoleUi")
    wn_impl = demote_functions(extract_lines(lines, wn_lo, wn_hi), ["WorldNamesParseInt"])
    native_cpp = (
        '#include "skeeto_nativeui_commands.h"\n'
        '#include "skeeto_nativeui_settings.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <cstdio>\n"
        "#include <cstring>\n\n"
        "int CmdArgC(const int* cmd);\n"
        "const char* CmdArg(const int* cmd, int i);\n"
        "void ConEcho(const char* s);\n\n"
        + wn_impl
        + "\n"
        + native_src.replace("#pragma once\n", "")
    )
    native_h.write_text(
        """#pragma once

void NativeUiCommand(int* cmd, int target);
void SkCmd_ChatUi(int* cmd);
void SkCmd_ConsoleUi(int* cmd);
bool WorldNamesParseInt(const char* text, int lo, int hi, int* out);
""",
        encoding="utf-8",
        newline="\n",
    )
    (CORE / "skeeto_nativeui_commands.cpp").write_text(native_cpp, encoding="utf-8", newline="\n")

    new_lines = remove_ranges(lines, sorted(ranges, reverse=True))
    new_text = patch_runtime("".join(new_lines))
    RUNTIME.write_text(new_text, encoding="utf-8", newline="\n")

    update_decls()
    update_cfg_externs()
    ensure_vcxproj(
        [
            "skeeto_cfg_override_impl.cpp",
            "skeeto_skt_cvar.cpp",
            "skeeto_fastload_game_pump.cpp",
            "skeeto_skcmd_mainmenu.cpp",
            "skeeto_skcmd_hold_viewmodel.cpp",
            "skeeto_nativeui_commands.cpp",
        ]
    )
    print("wave_f15 extract OK", len(ranges), "ranges", "removed", sum(hi - lo + 1 for lo, hi in ranges), "lines")


if __name__ == "__main__":
    main()