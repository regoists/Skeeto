"""Exercise menu layout and shared Surface measurement with deterministic glyphs."""
import _fixture_paths  # noqa: F401
from pathlib import Path
from tempfile import TemporaryDirectory

from generate_skeeto_version import generate
from test_support.harness import CORE, CPP17, ROOT, block, check_fixture, compile_cpp, write_cpp

PRELUDE = r'''
#include "menu/shell/skeeto_menu_layout.cpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

SurfDefaultText g_surfDefaultText{};
void* g_surf = (void*)1;
MenuStyle g_menuStyle{};
HWND ResolveGameWindow(GameWindowLookup) { return nullptr; }
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int*, int*) { return false; }
int g_sktFontEpoch = 1;
bool g_sktUiFontsHold = false;

static int x, y, attempts;
static bool fontOk = true;
struct Draw { int x, y; std::wstring text; };
static std::vector<Draw> stream;
static void __fastcall Pos(void*, void*, int left, int top) { x = left; y = top; }
static void __fastcall Print(void*, void*, const wchar_t* text, int n, int) {
    stream.push_back({x, y, std::wstring(text, n)});
}
static void __fastcall SetFont(void*, void*, unsigned long) {}
static void __fastcall Color(void*, void*, int, int, int, int) {}
static void __fastcall Measure(void*, void*, unsigned long, const wchar_t* text, int* w, int* h) {
    *h = 17;
    *w = 0;
    while (*text) *w += *text++ > 127 ? 16 : 8;
}
static void* VGet(void*, int index) {
    switch (index) {
    case kVmtSurfGetTextSize: return (void*)Measure;
    case kVmtSurfDrawSetTextPos: return (void*)Pos;
    case kVmtSurfDrawSetTextFont: return (void*)SetFont;
    case kVmtSurfDrawSetTextColor: return (void*)Color;
    case kVmtSurfDrawPrintText: return (void*)Print;
    default: assert(false); return nullptr;
    }
}
static bool IsExec(void*) { return true; }
thread_local SurfPaintDrawingScope* g_surfPaintDrawingScope = nullptr;
bool SurfPaintDrawingScope::Touch() { return true; }
void SurfFillFlush() {}
static int SurfOwnedFontLinePx(unsigned long, int px) { return px; }
static bool SurfReconfigureOwnedFont(unsigned long, int, int, int, const char*) { return fontOk; }
unsigned long SurfMakeGameFontRaw(int, int, int, const char*) { ++attempts; return fontOk ? attempts : 0; }
'''

CASES = r'''

static void VerifyText(int px, bool outline, int tracking) {
    g_menuStyle.font = px;
    g_menuStyle.outline = outline;
    MenuShellInvalidateFont();
    assert(!g_surfDefaultText.font && g_surfDefaultText.flags == -1);
    MenuShellEnsureFont(px * 2);
    const auto font = g_surfDefaultText.font;
    assert(font && g_surfDefaultText.tall == px * 2);
    SurfOwnedHudFont slot;
    assert(font == SurfAcquireOwnedHudFont(slot, px * 2, 700, outline ? kFontFlagOutline : kFontFlagAntiAlias));
    assert(SurfTextWFont(slot.handle, L"A中B") == 32 + tracking * 2);
    assert(SurfTextWFont(font + 100, L"A中B") == 32);
    stream.clear();
    SurfTextAt(slot.handle, 13, 35, RGB(1, 2, 3), L"A中B");
    assert(stream.size() == (tracking ? 3 : 1));
    if (tracking) assert(stream[2].x == 13 + 24 + tracking * 2 && stream[2].y == 35);
    SurfTextAt(font + 100, 13, 35, 0, L"A中B");
    assert(stream.back().text == L"A中B");
}

int main() {
    VerifyText(18, true, 0);
    VerifyText(20, true, 1);
    VerifyText(22, true, 2);
    VerifyText(24, false, 0);
    g_menuFrameDesignW = 116;
    const wchar_t* text = L"  123456789";
    g_menuLayoutDry = true;
    stream.clear();
    int end = SurfWrapDesign(8, 0, text, 9);
    assert(end == 8 + 2 * (48 + 4) + 4 && g_menuContentBottom == end);
    assert(g_menuContentRight == 14 + 80 && stream.empty());
    g_menuLayoutDry = false;
    assert(SurfWrapDesign(8, 0, text, 9) == end && stream.size() == 2);
    assert(stream[0].text == L"  12345678" && stream[1].text == L"  9");
    assert(stream[1].y == MenuSy(8) + 52);
    assert(SurfWrapDesign(8, 0, nullptr) == 8 && SurfWrapDesign(8, 0, L"") == 8);
    g_menuFrameDesignW = 4096;
    stream.clear();
    SurfWrapDesign(8, 0, std::wstring(251, L'a').c_str());
    assert(stream.size() == 2 && stream[0].text.size() == 250 && stream[1].text == L"a");

    const auto first = MenuOutlineTipFont();
    assert(first && first != g_surfDefaultText.font);
    const auto warm = attempts;
    for (int i = 0; i < 1000; ++i) assert(MenuOutlineTipFont() == first);
    assert(attempts == warm);
    MenuShellEnsureFont(1);
    assert(g_surfDefaultText.tall == 12);
    MenuShellEnsureFont(200);
    assert(g_surfDefaultText.tall == 64);
    fontOk = false;
    MenuShellEnsureFont(36);
    assert(!g_surfDefaultText.font && g_surfDefaultText.tall == 64);
    const auto before = attempts;
    MenuShellEnsureFont(36);
    assert(attempts == before);
    ++g_sktFontEpoch;
    g_sktUiFontsHold = true;
    MenuShellInvalidateFont();
    MenuShellEnsureFont(36);
    assert(!g_surfDefaultText.font && !g_surfDefaultText.tall && attempts == before);
    assert(!MenuOutlineTipFont() && attempts == before);
    g_sktUiFontsHold = false;
    fontOk = true;
    MenuShellEnsureFont(36);
    assert(g_surfDefaultText.font && g_surfDefaultText.tall == 36 && attempts == before + 1);
    assert(MenuOutlineTipFont() == first);
    ++g_sktFontEpoch;
    MenuShellInvalidateFont();
    MenuShellEnsureFont(36);
    fontOk = false;
    const auto retries = attempts;
    for (int i = 0; i < 1000; ++i) assert(MenuOutlineTipFont() == g_surfDefaultText.font);
    assert(attempts == retries + 1);
}
'''


def main():
    surface = (CORE / "bus/helpers/skeeto_surf_helpers.cpp").read_text(encoding="utf-8-sig")
    source = PRELUDE
    for name in ("SurfAcquireOwnedHudFont", "SurfGlyphAdvance", "SurfTextAt", "SurfTextAtAlpha",
                 "SurfText", "SurfTextWFont", "SurfTextW"):
        source += block(surface, rf"^(?:unsigned long|int|void) {name}\(.*\) \{{") + "\n"
    with TemporaryDirectory(prefix="skeeto-menu-text-") as temp:
        exe = Path(temp) / "layout.exe"
        cpp = write_cpp(exe.with_suffix(".cpp"), source + CASES)
        compile_cpp([cpp], exe, flags=(*CPP17, "/O2", "/W3"), includes=[CORE], libs=["user32.lib"])
        check_fixture(exe)
        pages = (CORE / "menu/shell/skeeto_menu_shell_pages.cpp").read_text(encoding="utf-8-sig")
        write_cpp(Path(temp) / "style_actions.inc",
                  "\n".join(block(pages, rf"^bool {name}\(") for name in ("MenuShellStyleKey", "MenuShellStyleAdjust")))
        generate(ROOT / "VERSION.txt", Path(temp) / "skeeto_version.generated.h")
        style = Path(temp) / "style.exe"
        compile_cpp([Path(__file__).with_name("test_menu_style.cpp"),
                     CORE / "menu/shell/skeeto_menu_layout.cpp",
                     CORE / "menu/shell/skeeto_menu_paint_engine.cpp",
                     CORE / "menu/shell/skeeto_menu_chrome.cpp",
                     CORE / "shared/skeeto_ui_text.cpp",
                     CORE / "settings/skeeto_menu_shell_settings.cpp",
                     CORE / "settings/skeeto_settings_fields.cpp",
                     CORE / "settings/skeeto_settings_registry.cpp"],
                    style, flags=(*CPP17, "/O2", "/MT"), includes=[CORE, temp], libs=["user32.lib"])
        check_fixture(style)
    print("PASS shared font tracking, wrap layout, style load and editing, panel placement and paint fallback")


if __name__ == "__main__":
    main()
