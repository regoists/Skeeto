"""Phase F wave 2: move Surf*/Eng* helper bodies from skeeto_client_runtime.cpp."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
SURF = ROOT / "src/skeeto/core/skeeto_surf_helpers.cpp"
ENG = ROOT / "src/skeeto/core/skeeto_engine_helpers.cpp"

SURF_CHUNKS: list[tuple[int, int]] = [
    (287, 308),  # screen size paint cache tls + SurfScreenPaintCacheScope
    (8165, 8222),  # vmt slots, HudSmLayoutBase, HudAcquireLayoutFont
    (8334, 8712),  # drawing lease through SurfFill (excludes menu input focus block)
    (8827, 8845),  # SurfTryTextureSize
    (9087, 9184),  # textured draw + RGBA upload helpers
    (9871, 10140),  # outline/line/text metrics (through SurfTextW)
    (10353, 10620),  # HUD/ESC fonts
    (11769, 11983),  # HudMat surf helpers + SurfHudMat*
    (12584, 12599),  # SurfDrawArc
]

ENG_CHUNKS: list[tuple[int, int]] = [
    (274, 282),  # ClientUiNextMessage
    (3671, 3706),  # EngGameUiVisible, EngClientCurTime
    (5194, 5216),  # LocalPlayWorldToScreen
    (5548, 5604),  # EngEmitLocalSfxBus (+ SkRcptFilter)
    (10718, 10725),  # NetGraphHudChanFloat
    (20380, 20404),  # EngPlayerInfo, RefreshLocalUserId
    (22014, 22071),  # trace types include + EngTraceLine
]

SURF_PREAMBLE = r'''// Platform Surface / HUD helpers (Phase F wave 2 continuation).
#include "skeeto_surf_helpers.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_vgui_panel.h"
#include "skeeto_fcvar_bits.h"
#include <cmath>
#include <cstdio>
#include <cstring>

extern bool MenuGdiNow();
extern HDC g_menuPaintDc;
extern DWORD g_menuPaintTid;
extern HFONT g_menuGdiFont;
extern int g_menuGdiFontTall;
extern int g_menuGdiR, g_menuGdiG, g_menuGdiB;
extern unsigned long g_menuFont;
extern int g_menuFontTall;
extern int g_menuFontFlags;
extern bool g_uiOutline;
extern int g_elimFont, g_elimLang;
extern int g_hudFontLang;
extern unsigned long g_hudSubFont;
extern int g_hudSubFontTall;
extern int g_uiSizePct;
extern int g_hudResolutionScaleRawPct;
extern bool g_optHudResolutionScale;
extern HudMatCache g_hudMat[kHudMatMax];
extern int g_hudMatN;
extern int g_hudMatCreatesThisPaint;
extern int g_hudMatCreateTotal;
extern int g_hudMatInvalidations;
extern int g_hudMatHealthCursor;
extern DWORD g_hudMatHealthAt;
extern bool g_hudMatTouchedThisPaint;
extern int g_hudMatNameHot[kHudMatMax];
extern int g_hudMatIdHot[kHudMatMax];
extern unsigned int g_surfTextureDrawFaults;
extern unsigned int g_surfTextureQueryFaults;
extern unsigned int g_surfTextureCreateFaults;
extern int g_texXhairId;
extern char g_texXhairBound[80];
extern int g_texXhairW, g_texXhairH;
extern int g_texXhairProbeMisses;
extern unsigned int g_texXhairInvalidations;
extern int g_texXhairRecoveryCount;
extern char g_texXhairRecoveryBlockedMat[80];
extern thread_local SurfPaintDrawingScope* g_surfPaintDrawingScope;

constexpr int kHudMatCreateBudgetPerPaint = 2;
constexpr int kHudMatCreateLifeMax = 128;
constexpr int kHudMatSoftInvalidationLifeMax = 64;

bool DlcGameFileExists(const char* vmtPath);
void HudMatRebuildHot();
static unsigned HudMatNameHash(const char* s);
static void HudMatIndexOne(int i);
static void HudMatDropAt(int at);
static void HudMatInvalidateAt(int at, bool allowRetry = true);
static bool HudMatRebindAt(int at);
static void SurfTextureFaulted(int id, bool immediate = false);
static void SurfHudMatQuerySize(int texId, int* tw, int* th);
static bool SurfDrawingTouch();
static int SurfNormalizeVguiFontTall(int tall);
static bool SurfApplyGlyphFace(void* surf,
	bool(__thiscall* glyph)(void*, unsigned long, const char*, int, int, int, int, int, int, int),
	unsigned long font, int tall, int weight, int flags);
static int SurfMenuTrackPx();
void SurfEnsureFont(int tall);
void SurfText(int x, int y, COLORREF rgb, const wchar_t* text);

'''

ENG_PREAMBLE = r'''// Platform engine helpers (Phase F wave 2 continuation).
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_trace_types.h"
#include <cstring>
#include <cstdio>

extern void* g_engineVgui;
extern void* g_engineSound;
extern bool g_emitSoundOk;
extern int g_emitSoundIdx;
extern int g_localUserId;
extern DWORD g_lastLocalUidRefreshAt;
static constexpr int kEngWorldToScreenMatrix = 37;

uintptr_t FindPat(const char* module, const char* pattern);

'''


def extract_chunks(lines: list[str], chunks: list[tuple[int, int]]) -> str:
    parts: list[str] = []
    for lo, hi in chunks:
        block = lines[lo - 1 : hi]
        parts.append("".join(block))
        if not block[-1].endswith("\n"):
            parts.append("\n")
    return "".join(parts)


def remove_chunks(lines: list[str], chunks: list[tuple[int, int]]) -> list[str]:
    remove = set()
    for lo, hi in chunks:
        remove.update(range(lo, hi + 1))
    return [line for i, line in enumerate(lines, start=1) if i not in remove]


def patch_runtime_g_symbols(text: str) -> str:
    text = text.replace(
        "void* g_surf = nullptr; // IMatSystemSurface — menu / HUD / HP gauge",
        "// g_surf → skeeto_surf_helpers.cpp",
    )
    text = text.replace(
        "static void* g_engineVgui = nullptr;",
        "void* g_engineVgui = nullptr;",
    )
    text = text.replace("static void* g_engineSound = nullptr;", "void* g_engineSound = nullptr;")
    text = text.replace("static bool g_emitSoundOk = true;", "bool g_emitSoundOk = true;")
    text = text.replace("static int g_emitSoundIdx = 5;", "int g_emitSoundIdx = 5;")
    text = text.replace("static HDC g_menuPaintDc = nullptr;", "HDC g_menuPaintDc = nullptr;")
    text = text.replace("static DWORD g_menuPaintTid = 0;", "DWORD g_menuPaintTid = 0;")
    text = text.replace("static HFONT g_menuGdiFont = nullptr;", "HFONT g_menuGdiFont = nullptr;")
    text = text.replace("static int g_menuGdiFontTall = 0;", "int g_menuGdiFontTall = 0;")
    text = text.replace(
        "static int g_menuGdiR = 255, g_menuGdiG = 255, g_menuGdiB = 255;",
        "int g_menuGdiR = 255, g_menuGdiG = 255, g_menuGdiB = 255;",
    )
    text = text.replace("static unsigned long g_menuFont = 0;", "unsigned long g_menuFont = 0;")
    text = text.replace("static int g_hudFontLang = -1;", "int g_hudFontLang = -1;")
    text = text.replace(
        "static int g_hudResolutionScaleRawPct = 100;",
        "int g_hudResolutionScaleRawPct = 100;",
    )
    text = text.replace(
        "static thread_local SurfPaintDrawingScope* g_surfPaintDrawingScope = nullptr;",
        "// g_surfPaintDrawingScope → skeeto_surf_helpers.cpp",
    )
    text = text.replace(
        "static bool MenuGdiNow() {",
        "bool MenuGdiNow() {",
    )
    # Drop duplicate forward decls removed with chunks
    for decl in (
        "bool EngGameUiVisible()",
        "float EngClientCurTime()",
        "bool EngEmitLocalSfxBus",
        "bool EngPlayerInfo",
        "bool EngTraceLine",
        "bool SurfGetScreenSize",
        "void SurfFillFlush",
        "void SurfDrawColorInvalidate",
        "void SurfColor",
        "void SurfFill",
        "void SurfLine",
        "void SurfOutline",
        "void SurfTextAt",
        "int SurfTextWFont",
        "unsigned long SurfAcquireVguiFont",
        "void SurfEnsureHudFont",
        "int SurfHudMat",
        "bool SurfHudMatSize",
        "float NetGraphHudChanFloat",
        "bool LocalPlayWorldToScreen",
        'uintptr_t FindPat(const char* module, const char* pattern);',
        '#include "skeeto_trace_types.h"',
    ):
        text = text.replace(decl, f"// moved F2: {decl}")
    return text


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)
    surf_body = extract_chunks(lines, SURF_CHUNKS)
    eng_body = extract_chunks(lines, ENG_CHUNKS)
    new_lines = remove_chunks(lines, sorted(SURF_CHUNKS + ENG_CHUNKS, key=lambda x: x[0]))
    new_runtime = patch_runtime_g_symbols("".join(new_lines))

  # g_surf definition in surf body
    surf_append = SURF_PREAMBLE + 'void* g_surf = nullptr;\n\n' + surf_body
    eng_append = ENG_PREAMBLE + eng_body

    surf_existing = SURF.read_text(encoding="utf-8", errors="replace")
    if "Phase F wave 2" not in surf_existing:
        surf_existing = surf_existing.replace(
            "// Platform Surface / HUD layout helpers (Phase F wave 1).",
            "// Platform Surface / HUD layout helpers (Phase F wave 1 + 2).",
        )
        SURF.write_text(surf_existing + "\n\n" + surf_append, encoding="utf-8", newline="\n")

    eng_existing = ENG.read_text(encoding="utf-8", errors="replace")
    if "Phase F wave 2" not in eng_existing:
        eng_existing = eng_existing.replace(
            "// Platform engine / cvar helpers (Phase F wave 1).",
            "// Platform engine / cvar helpers (Phase F wave 1 + 2).",
        )
        ENG.write_text(eng_existing + "\n\n" + eng_append, encoding="utf-8", newline="\n")

    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    print("wave_f2_extract: appended helpers and trimmed runtime")


if __name__ == "__main__":
    main()