"""Phase F-extra wave 12: memprobe, cache offload HUD paint, adren/shove HUD."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"


def line_of(lines: list[str], needle: str, start: int = 1) -> int:
    for i in range(start - 1, len(lines)):
        if needle in lines[i]:
            return i + 1
    raise ValueError(f"marker not found: {needle!r}")


def line_of_def(lines: list[str], name: str) -> int:
    import re

    pat = re.compile(rf"^(?:static\s+)?(?:inline\s+)?[\w:<>\s]+\s+{re.escape(name)}\s*\([^;]*\{{\s*$")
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
    anchor = '    <ClCompile Include="core\\skeeto_fire_gate_hud.cpp" />'
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        if anchor in text:
            text = text.replace(anchor, anchor + "\n" + line, 1)
        else:
            raise RuntimeError("vcxproj anchor missing")
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def patch_runtime(text: str) -> str:
    inserts = [
        (
            '#include "skeeto_reload_progress.h"\n',
            '#include "skeeto_reload_progress.h"\n'
            '#include "skeeto_memprobe_runtime.h"\n'
            '#include "skeeto_cache_offload_hud.h"\n'
            '#include "skeeto_adren_shove_hud.h"\n',
        ),
    ]
    for old, new in inserts:
        if "skeeto_adren_shove_hud.h" not in text and old in text:
            text = text.replace(old, new, 1)

    for old in [
        "static bool CacheOffloadHudWanted();",
        "static void CacheOffloadHudPaint();",
        "static void MemProbeGamePump();",
        "static void SkCmd_MemProbe(int*);",
        "static void AdrenHudPaint();",
        "static void ShoveHudPaint();",
        "static void CacheOffloadHudInvalidateFont() {",
    ]:
        text = text.replace(old, "")

    # Drop static font ids moved to satellite TUs.
    block = (
        "static unsigned long g_adrenHudFontId = 0;\n"
        "static int g_adrenHudFontTall = 0;\n"
        "static unsigned long g_adrenHudFontSmId = 0;\n"
        "static int g_adrenHudFontSmTall = 0;\n"
    )
    text = text.replace(block, "")
    block2 = (
        "static unsigned long g_shoveHudFontId = 0;\n"
        "static int g_shoveHudFontTall = 0;\n"
    )
    text = text.replace(block2, "")
    block3 = (
        "static unsigned long g_cacheHudFontId = 0;\n"
        "static int g_cacheHudFontTall = 0;\n"
    )
    text = text.replace(block3, "")
    text = text.replace(
        "static unsigned long g_adrenLayoutFontId = 0;\n"
        "static int g_adrenLayoutFontPx = 0;\n"
        "static unsigned long g_adrenLayoutFontSmId = 0;\n"
        "static int g_adrenLayoutFontSmPx = 0;\n",
        "",
    )
    text = text.replace("\tg_adrenLayoutFontId = 0;\n\tg_adrenLayoutFontSmId = 0;\n", "\tAdrenHudInvalidateLayoutFonts();\n")

    # CacheOffloadHudWanted body was static — export from new TU.
    text = text.replace(
        "static bool CacheOffloadHudWanted() {\n"
        "\treturn g_optCacheOffload && HudWantsDraw(g_optCacheOffloadHud, kMenuPageCacheOffload);\n"
        "}\n\n",
        "",
    )
    return text


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)

    mem_lo = line_of(lines, "// skeeto_memprobe: page-query")
    mem_hi = find_block_end(lines, line_of_def(lines, "SkCmd_MemProbe"))

    cache_lo = line_of(lines, "struct CacheOffloadHudLayout")
    cache_hi = find_block_end(lines, line_of_def(lines, "CacheOffloadHudPaint"))
    cache_inv_lo = line_of_def(lines, "CacheOffloadHudInvalidateFont")
    cache_inv_hi = find_block_end(lines, cache_inv_lo)

    adren_lo = line_of_def(lines, "AdrenDurationCvar")
    adren_hi = find_block_end(lines, line_of_def(lines, "ShoveHudPaint"))

    mem_body = extract_lines(lines, mem_lo, mem_hi)
    mem_body = mem_body.replace("static void MemProbeReport()", "void MemProbeReport()")
    mem_body = mem_body.replace("static void MemProbeGamePump()", "void MemProbeGamePump()")
    mem_body = mem_body.replace("static void SkCmd_MemProbe", "void SkCmd_MemProbe")

    cache_body = extract_lines(lines, cache_lo, cache_hi)
    cache_body += extract_lines(lines, cache_inv_lo, cache_inv_hi)
    cache_body = cache_body.replace("static const wchar_t* CacheOffloadHudState", "static const wchar_t* CacheOffloadHudState")
    cache_body = cache_body.replace("static void CacheOffloadHudRefresh", "static void CacheOffloadHudRefresh")
    cache_body = cache_body.replace("static void CacheOffloadHudPaint()", "void CacheOffloadHudPaint()")
    cache_body = cache_body.replace("static void CacheOffloadHudInvalidateFont()", "void CacheOffloadHudInvalidateFont()")
    cache_body = (
        "bool CacheOffloadHudWanted() {\n"
        "\treturn g_optCacheOffload && HudWantsDraw(g_optCacheOffloadHud, kMenuPageCacheOffload);\n"
        "}\n\n"
        + cache_body
    )

    adren_body = extract_lines(lines, adren_lo, adren_hi)
    for needle, repl in [
        ("static void AdrenHudPaint()", "void AdrenHudPaint()"),
        ("static void ShoveHudPaint()", "void ShoveHudPaint()"),
        ("static void AdrenHudEnsureFonts()", "static void AdrenHudEnsureFonts()"),
        ("static void ShoveHudEnsureFonts()", "static void ShoveHudEnsureFonts()"),
        ("static bool AdrenHudSample", "static bool AdrenHudSample"),
        ("static bool ShoveHudSample", "static bool ShoveHudSample"),
    ]:
        adren_body = adren_body.replace(needle, repl)
    adren_body += """
void AdrenHudInvalidateLayoutFonts() {
\tg_adrenLayoutFontId = 0;
\tg_adrenLayoutFontSmId = 0;
}
"""

    remove = [
        (mem_lo, mem_hi),
        (cache_lo, cache_hi),
        (cache_inv_lo, cache_inv_hi),
        (adren_lo, adren_hi),
    ]

    new_runtime = patch_runtime("".join(remove_ranges(lines, remove)))

    (CORE / "skeeto_memprobe_runtime.h").write_text(
        """#pragma once
void MemProbeGamePump();
void SkCmd_MemProbe(int* cmd);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_memprobe_bus_externs.h").write_text(
        """#pragma once
#include <cstdint>
extern void* g_self;
extern bool g_optClientHideBackItems;
extern bool g_clientAddonHooked;
extern bool g_clientAddonFailed;
extern uint32_t g_clientAddonCalls;
extern uint32_t g_clientAddonFiltered;
#include <atomic>
extern std::atomic_uint32_t g_clientAddonWrongThread;
void ConEcho(const char* s);
void Log(const char* fmt, ...);
void ViewModelFormatProcessStats(char* out, int cap);
void ViewModelFormatMirrorStats(char* out, int cap);
void ViewModelFormatScaleStats(char* out, int cap);
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_memprobe_runtime.cpp").write_text(
        '#include "skeeto_memprobe_runtime.h"\n'
        '#include "skeeto_memprobe_bus_externs.h"\n'
        '#include "skeeto_memread.h"\n'
        '#include "skeeto_viewmodel_runtime.h"\n'
        "#include <Windows.h>\n"
        "#include <atomic>\n"
        "#include <cstdio>\n\n"
        + mem_body,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_cache_offload_hud.h").write_text(
        """#pragma once
bool CacheOffloadHudWanted();
void CacheOffloadHudPaint();
void CacheOffloadHudInvalidateFont();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_cache_offload_hud_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>
extern bool g_optCacheOffload;
extern bool g_optCacheOffloadHud;
extern int g_cacheHudFont;
extern int g_cacheHudScale;
extern int g_cacheHudAlign;
extern bool g_cacheHudAbs;
extern bool g_cacheHudDirty;
extern int g_cacheHudOffX;
extern int g_cacheHudOffY;
extern int g_menuPage;
extern std::atomic_bool g_run;
extern std::atomic_bool g_uiEnglish;
extern void* g_engine;
bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_cache_offload_hud.cpp").write_text(
        '#include "skeeto_cache_offload_hud.h"\n'
        '#include "skeeto_cache_offload_hud_bus_externs.h"\n'
        '#include "skeeto_menu_pages.h"\n'
        '#include "skeeto_cache_offload.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_ui_text.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        "#include <Windows.h>\n"
        "#include <cstdio>\n\n"
        + cache_body,
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_adren_shove_hud.h").write_text(
        """#pragma once
void AdrenHudOnLocalUsed();
void AdrenHudPaint();
void ShoveHudPaint();
void AdrenHudInvalidateLayoutFonts();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_adren_shove_hud_bus_externs.h").write_text(
        """#pragma once
#include <Windows.h>
#include <atomic>
extern bool g_optAdrenHud;
extern int g_adrenHudAlign;
extern bool g_adrenHudAbs;
extern int g_adrenHudOffX;
extern int g_adrenHudOffY;
extern int g_adrenHudFont;
extern int g_adrenHudScale;
extern int g_adrenHudLayoutFont;
extern bool g_optShoveHud;
extern int g_shoveHudAlign;
extern bool g_shoveHudAbs;
extern int g_shoveHudOffX;
extern int g_shoveHudOffY;
extern int g_shoveHudFont;
extern int g_shoveHudScale;
extern int g_shoveHudLayoutFont;
extern int g_offAdrenalineActive;
extern int g_offShovePenalty;
extern int g_offNextShoveTime;
extern void* g_engine;
extern void* g_entlist;
extern std::atomic_bool g_run;
bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
bool IdleSwapDeferEntityHud(bool preview);
int EngLocal();
void* EntGet(int index);
bool EntReadable(void* ent);
bool PtrCommitted(const void* p);
float EngClientCurTime();
void* CvarFind(const char* name);
bool CvarReadPair(void* var, int* n, float* f);
int CvarGetIntRange(const char* name, int lo, int hi, int def);
int ConVarReadIntBounded(void* var, int lo, int hi);
const char* ReadMpGamemode();
void ClampAdrenHud();
void ClampShoveHud();
void AdrenHudInvalidateFont();
void ShoveHudInvalidateFont();
""",
        encoding="utf-8",
        newline="\n",
    )

    (CORE / "skeeto_adren_shove_hud.cpp").write_text(
        '#include "skeeto_adren_shove_hud.h"\n'
        '#include "skeeto_adren_shove_hud_bus_externs.h"\n'
        '#include "skeeto_satellite_hud_externs.h"\n'
        '#include "skeeto_hud.h"\n'
        '#include "skeeto_host.h"\n'
        '#include "skeeto_ui_text.h"\n'
        '#include "skeeto_engine_helpers.h"\n'
        '#include "skeeto_surf_helpers.h"\n'
        "#include <Windows.h>\n"
        "#include <cmath>\n"
        "#include <cstdio>\n\n"
        "static unsigned long g_adrenHudFontId = 0;\n"
        "static int g_adrenHudFontTall = 0;\n"
        "static unsigned long g_adrenHudFontSmId = 0;\n"
        "static int g_adrenHudFontSmTall = 0;\n"
        "static unsigned long g_adrenLayoutFontId = 0;\n"
        "static int g_adrenLayoutFontPx = 0;\n"
        "static unsigned long g_adrenLayoutFontSmId = 0;\n"
        "static int g_adrenLayoutFontSmPx = 0;\n"
        "static unsigned long g_shoveHudFontId = 0;\n"
        "static int g_shoveHudFontTall = 0;\n\n"
        + adren_body,
        encoding="utf-8",
        newline="\n",
    )

    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    ensure_vcxproj(
        [
            "skeeto_memprobe_runtime.cpp",
            "skeeto_cache_offload_hud.cpp",
            "skeeto_adren_shove_hud.cpp",
        ]
    )
    print("wave_f12 extract OK")


if __name__ == "__main__":
    main()