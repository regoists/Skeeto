"""Phase F wave 3: Surf/Eng/menu helper extraction from skeeto_client_runtime.cpp."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
SURF = ROOT / "src/skeeto/core/skeeto_surf_helpers.cpp"
ENG = ROOT / "src/skeeto/core/skeeto_engine_helpers.cpp"

# 1-based inclusive line ranges to MOVE (not copy globals TexXhair list block).
REMOVE_RANGES: list[tuple[int, int]] = [
    (8127, 8133),      # SurfColorSwatch
    (8352, 8479),      # SurfEnsureTexXhair
    (9168, 9288),      # MenuSx..SurfWrapDesign (→ menu_layout + surf)
    (9739, 9750),      # HudMatIndexOne + HudMatRebuildHot dup
    (10471, 10495),    # HudMatDropAt/InvalidateAt dup
    (10497, 10564),    # HudMatOnLevelInit + SurfHudMatHealthTick
    (9135, 9165),      # SurfDrawTexXhair
    (18180, 18191),    # SurfDrawHudXhair
    (5584, 5605),      # EngEmitLocalSpatialVoice
    (18858, 18860),    # duplicate EngEmitLocalSfx
    (18903, 18958),    # FindPat + CountPat
    (20514, 20588),    # trace filters dup + EngTraceLineSkip2/World
]

SURF_APPEND_PREAMBLE = r'''
// Phase F wave 3 (Surf tex xhair, HudMat ops, menu wrap, color swatch).
#include "skeeto_menu_layout.h"
#include "skeeto_tex_xhair.h"
#include "skeeto_xhair_style.h"
#include "skeeto_xhair_surface.h"
#include "skeeto_tps_aim.h"
#include "skeeto_style.h"
#include <atomic>

extern std::atomic_bool g_run;
extern void* g_engine;
extern bool g_hudPostMissionQuiet;
extern std::atomic_bool g_xhairHideScene;
extern XhairSettings g_xhairSettings;
extern char g_gameL4d2Dir[];
extern DWORD g_texXhairCreateRetryAt;
extern int g_texXhairCreateFailures;
extern DWORD g_texXhairMissingUntil;
extern char g_texXhairMissingMat[80];
extern int g_hudMatTouchedThisPaint;

const char* TexXhairPickCurrent();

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

'''

ENG_APPEND_PREAMBLE = r'''
// Phase F wave 3 (spatial voice emit, trace skip/world, pattern scan).
static constexpr int kVmtEngineSoundEmitAtten = 6;

using EngineSoundEmitFn = void(__thiscall*)(void*, void*, int, int, const char*,
	float, float, int, int, const float*, const float*, void*, bool, float, int);

extern bool g_silentSiSoundsPrepared;

'''


def extract(lines: list[str], ranges: list[tuple[int, int]]) -> str:
    out: list[str] = []
    for lo, hi in ranges:
        block = lines[lo - 1 : hi]
        out.append("".join(block))
        if block and not block[-1].endswith("\n"):
            out.append("\n")
    return "".join(out)


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def patch_runtime_vars(text: str) -> str:
    text = text.replace("static bool g_menuLayoutDry = false;", "bool g_menuLayoutDry = false;")
    text = text.replace("static int g_menuOx = 10;", "int g_menuOx = 10;")
    text = text.replace("static int g_menuOy = 10;", "int g_menuOy = 10;")
    text = text.replace("static int g_menuContentRight = 0;", "int g_menuContentRight = 0;")
    text = text.replace(
        "static int g_menuFrameDesignH = kMenuDesignH;",
        "int g_menuFrameDesignH = kMenuDesignH;",
    )
    text = text.replace(
        "static int g_menuFrameDesignW = kMenuDesignW;",
        "int g_menuFrameDesignW = kMenuDesignW;",
    )
    text = text.replace("static const int kMenuDesignW = 600;\n", "")
    if "#include \"skeeto_menu_layout.h\"" not in text:
        text = text.replace(
            '#include "skeeto_host.h"',
            '#include "skeeto_host.h"\n#include "skeeto_menu_layout.h"',
            1,
        )
    text = text.replace("static DWORD g_texXhairMissingUntil = 0;", "DWORD g_texXhairMissingUntil = 0;")
    text = text.replace("static char g_texXhairMissingMat[80]{};", "char g_texXhairMissingMat[80]{};")
    text = text.replace("static bool SurfDrawTexXhair();", "")
    text = text.replace("static void SurfHudMatHealthTick();", "")
    # Auth forward decls in runtime for moved bodies
    text = text.replace(
        "static int EngEmitLocalSpatialVoice(int entIndex, const char* sample, const float origin[3]);",
        "int EngEmitLocalSpatialVoice(int entIndex, const char* sample, const float origin[3]);",
    )
    # Clean easy moved F2 comment lines
    for marker in (
        "// moved F2: uintptr_t FindPat(const char* module, const char* pattern);\n",
        "// moved F2: // moved F2: void SurfFillFlush();\n",
        "// moved F2: int SurfHudMat(const char* mat);\n",
        "// moved F2: bool SurfHudMatSize(int id, int* tw, int* th);\n",
        "// moved F2: bool EngPlayerInfo(int ent, PlayerInfo* out);\n",
        "// moved F2: bool SurfGetScreenSize(int* sw, int* sh);\n",
        "// moved F2: void SurfEnsureHudFont();\n",
        "// moved F2: void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text);\n",
        "// moved F2: void SurfColor(int r, int g, int b, int a);\n",
        "// moved F2: void SurfFill(int x0, int y0, int x1, int y1);\n",
        "// moved F2: void SurfLine(int x0, int y0, int x1, int y1);\n",
        "// moved F2: void SurfOutline(int x0, int y0, int x1, int y1);\n",
        "// moved F2: unsigned long SurfAcquireVguiFont(int tall, int weight, int flags);\n",
        "// moved F2: int SurfTextWFont(unsigned long font, const wchar_t* text);\n",
        "// moved F2: void SurfDrawColorInvalidate();\n",
    ):
        text = text.replace(marker, "")
    return text


def surf_fixup(text: str) -> str:
    text = text.replace("static bool SurfEnsureTexXhair()", "static bool SurfEnsureTexXhair()")
    text = text.replace("static void SurfDrawTexXhair()", "void SurfDrawTexXhair()")
    text = text.replace("static void SurfColorSwatch", "void SurfColorSwatch")
    text = text.replace("static void SurfHudMatHealthTick()", "void SurfHudMatHealthTick()")
    text = text.replace("static void HudMatIndexOne", "static void HudMatIndexOne")
    # SurfWrapDesign already non-static
    return text


def eng_fixup(text: str) -> str:
    text = text.replace("static int EngEmitLocalSpatialVoice", "int EngEmitLocalSpatialVoice")
    text = text.replace("static bool EngTraceLineSkip2", "bool EngTraceLineSkip2")
    text = text.replace("static bool EngTraceLineWorld", "bool EngTraceLineWorld")
    text = text.replace("static bool EngEmitLocalSfx", "bool EngEmitLocalSfx")
    return text


def main() -> None:
    lines = RUNTIME.read_text(encoding="utf-8", errors="replace").splitlines(keepends=True)

    surf_only = [
        (8127, 8133),
        (8352, 8479),
        (9230, 9288),
        (9746, 9750),
        (10497, 10564),
        (9135, 9165),
        (18180, 18191),
    ]
    eng_only = [
        (5584, 5605),
        (18903, 18958),
        (20542, 20588),
    ]

    surf_body = surf_fixup(extract(lines, surf_only))
    eng_body = eng_fixup(extract(lines, eng_only))
    new_lines = remove_ranges(lines, REMOVE_RANGES)
    new_runtime = patch_runtime_vars("".join(new_lines))

    surf_src = SURF.read_text(encoding="utf-8", errors="replace")
    if "Phase F wave 3" not in surf_src:
        surf_src = surf_src.replace(
            "void HudMatRebuildHot();",
            "",
        )
        SURF.write_text(surf_src + SURF_APPEND_PREAMBLE + surf_body, encoding="utf-8", newline="\n")

    eng_src = ENG.read_text(encoding="utf-8", errors="replace")
    if "Phase F wave 3" not in eng_src:
        eng_src = eng_src.replace("uintptr_t FindPat(const char* module, const char* pattern);\n\n", "")
        ENG.write_text(eng_src + ENG_APPEND_PREAMBLE + eng_body, encoding="utf-8", newline="\n")

    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    print("wave_f3_extract: done")


if __name__ == "__main__":
    main()