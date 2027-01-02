"""Run the UI reload pump and command callbacks against a synthetic clock and Surface."""
import _fixture_paths  # noqa: F401
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

PROVIDERS = r'''
#include "bus/skeeto_ui_reload.h"
#include "menu/shell/skeeto_menu_style.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.cpp"
#include "shared/ui_ids/menu.generated.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

static DWORD tick = 0xfffffca0u;
#define GetTickCount() tick
static int width = 1280, mats, crosshairs, notices;
static bool reenter;
static std::vector<std::string> modes;
void* g_surf = (void*)1;
int g_sktFontEpoch = 1;
MenuStyle g_menuStyle{};
bool g_sktUiFontsHold = false;
SurfDefaultText g_surfDefaultText{};
void ConEcho(const char*) {}
void Log(const char*, ...) {}
void SktUiDropAllFonts() { ++g_sktFontEpoch; g_surfDefaultText = {}; }
void HudMatOnUiReload() { ++mats; }
void TexXhairRebind() { ++crosshairs; }
int SktUiWindowedFlag() { return 2; }
bool SurfGetScreenSize(int* w, int* h) { *w = width; *h = 720; return width > 0; }
bool MenuEnsureSurf() { return true; }
void MenuShellEnsureFont(int px) { g_surfDefaultText = {12, px}; }
int SurfTextWFont(unsigned long, const wchar_t*) { return 120; }
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) { ++notices; }
void EngClientCmdUnrestricted(const char* cmd) {
    modes.emplace_back(cmd);
    if (reenter) {
        reenter = false;
        SktUiRequestVideoReload();
        SktUiPumpReload();
    }
}
'''

CASES = r'''
int main() {
    SkCmd_UiReload(nullptr);
    SktUiRequestReload();
    assert(mats == 0 && !SktUiReloadNoticeActive());
    SktUiPumpReload();
    assert(mats == 1 && crosshairs == 1 && g_sktFontEpoch == 2);
    tick += 1499;
    SkCmd_UiReload(nullptr);
    SktUiPumpReload();
    assert(mats == 1 && SktUiReloadNoticeActive());
    tick += 1000;
    SktUiReloadNoticePaint();
    assert(notices == 1 && SktUiReloadNoticeActive());
    ++tick;
    SktUiReloadNoticePaint();
    assert(notices == 1 && !SktUiReloadNoticeActive() && !g_sktUiReloadNoticeUntil);

    // A failed mode change consumes only the request, leaving fonts usable.
    width = 0;
    SktUiRequestVideoReload();
    SktUiPumpReload();
    assert(modes.empty() && !g_sktUiFontsHold && g_sktFontEpoch == 2);
    width = 1280;
    tick += 10000;
    reenter = true;
    SkCmd_UiVideomodeReload(nullptr);
    SktUiRequestVideoReload();
    SkCmd_UiReload(nullptr);
    SktUiPumpReload();
    assert(g_sktUiFontsHold && g_sktFontEpoch == 4 && mats == 2 && crosshairs == 2);
    assert(modes.size() == 2 && modes[0] == "mat_setvideomode 1280 720 0"
        && modes[1] == "mat_setvideomode 1280 720 2");
    tick += 2999;
    SktUiPumpReload();
    assert(g_sktUiFontsHold && mats == 2);
    ++tick;
    SktUiPumpReload();
    assert(!g_sktUiFontsHold && mats == 3);
    tick += 1500;
    SktUiPumpReload();
    SktUiRequestVideoReload();
    SktUiPumpReload();
    assert(modes.size() == 2 && !g_sktUiFontsHold && mats == 4 && crosshairs == 4);

    tick += 5500;
    SktUiWatchScreen();
    width = 1600;
    SktUiWatchScreen();
    tick += 499;
    SktUiWatchScreen();
    assert(mats == 4);
    ++tick;
    SktUiWatchScreen();
    assert(mats == 5 && crosshairs == 5 && g_sktFontEpoch == 7);
}
'''


def main():
    bus = CORE / "bus"
    reload = (bus / "skeeto_ui_reload.cpp").read_text(encoding="utf-8-sig")
    commands = (bus / "commands/skeeto_skcmd_nav.cpp").read_text(encoding="utf-8-sig")
    source = PROVIDERS + reload[reload.index("static bool g_sktUiReloadRequest"):reload.index("static int SktUiWindowedFlag")]
    source += block(reload, r"^static void SktUiIssueVideoMode\(") + "\n"
    source += block(reload, r"^static bool SktUiSoftReload\(") + "\n"
    for name in ("SktUiPumpReload", "SktUiReloadNoticePaint", "SktUiWatchScreen"):
        source += block(reload, rf"^void {name}\(") + "\n"
    for name in ("SkCmd_UiReload", "SkCmd_UiVideomodeReload"):
        source += block(commands, rf"^void {name}\(") + "\n"
    with TemporaryDirectory(prefix="skeeto-ui-reload-") as temp:
        exe = Path(temp) / "reload.exe"
        cpp = write_cpp(exe.with_suffix(".cpp"), source + CASES)
        compile_cpp([cpp], exe, flags=(*CPP17, "/O2", "/W3"), includes=[CORE])
        check_fixture(exe)
    print("PASS menu and command coalescing, notice expiry, re-entry and screen changes")


if __name__ == "__main__":
    main()
