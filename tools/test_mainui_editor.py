"""Exercise the independently linked homepage editor with its live-layout adapter."""
from pathlib import Path
import os
import subprocess
import tempfile

from test_chapstats_pages import ROOT

CORE = ROOT / "src/skeeto/core"

HOST = r"""
#include "ui_main/skeeto_mainui_editor.h"
#include "ui_main/skeeto_mainui_editor_host.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_services.h"

#include <cassert>

static int g_mainUiButtonLimit=256;
HWND g_gameHwnd = nullptr;
static int g_mainUiSw = 1024, g_mainUiSh = 768, g_mainUiFocus = 0;
static int g_mainUiPanel = 0, g_mainUiFlyout = -1, g_mainUiPressed = -1, g_mainUiBackdrop = 40;
static bool g_mainUiInputSeed = false;
static unsigned g_mainUiTextRevision = 0;
static unsigned long g_mainUiFonts[4]{};
static int g_mainUiFontPx[4]{};
static std::atomic_bool g_mainUiInputReady{false}, g_mainUiUnderlay{false};
struct MainUiButton { int x0, y0, x1, y1, action; };
static MainUiButton g_mainUiButtons[kMainUiHitMax]{};
static int g_mainUiButtonCount = 0, saves = 0;

void MainUiSettingsChanged() { ++saves; }
int MainUiFocusStep(int direction) { return g_mainUiFocus + direction; }
bool MainUiMouse(int*, int*) { return false; }
int MainUiHit(int, int) { return -1; }
void MainUiSound(bool) {}
COLORREF MainUiAccentColor() { return RGB(105, 222, 235); }
COLORREF MainUiSlotColor(int) { return RGB(255, 255, 255); }
const wchar_t* MainUiSlotTitle(const MainUiLayoutSlot& slot) { return slot.text; }
unsigned long MainUiElementFont(int) { return 0; }
int MainUiElementPixels(const MainUiLayoutSlot&, float) { return 0; }
void MainUiText(unsigned long, int, int, COLORREF, const wchar_t*, int, unsigned, int*) {}
int SurfUiFontEpoch() { return 1; }
unsigned long HudAcquireLayoutFont(int, unsigned long*, int*, int) { return 0; }
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void SurfLine(int, int, int, int) {}
bool MainUiExternalValid(int, const char*) { return false; }
void MainUiServicesCancelText(MainUiTextRequest) {}
MainUiTextRequest MainUiServicesText(const wchar_t*, const char*, int) { return 1; }
MainUiTextResult MainUiServicesTakeText(MainUiTextRequest, wchar_t*, int) { return MainUiTextResult::None; }
"""

CASES = r"""
int main() {
    MainUiLayoutReset();
    const int savedCount = g_mainUiAppliedLayout.count;
    const int savedWidth = g_mainUiAppliedLayout.slots[0].w;
    assert(savedCount > 0);

    MainUiEditorBegin();
    assert(!MainUiEditorActive() && saves == 0);
    g_mainUiInputReady = true;
    MainUiEditorBegin();
    assert(MainUiEditorActive() && g_mainUiFocus == kMainUiEditorHitBase);
    MainUiDrawEditor(true);
    assert(g_mainUiButtonCount > 0 && MainUiEditorHitAllowed(kMainUiEditorHitBase));
    assert(!MainUiEditorHitAllowed(kMainUiEditorHitBase + savedCount));

    MainUiEditorAction(703);
    assert(MainUiEditorActive() && MainUiEditorHitAllowed(892) && !MainUiEditorHitAllowed(700));
    MainUiEditorBack();
    assert(MainUiEditorActive() && MainUiEditorHitAllowed(700));
    MainUiEditorAction(702);
    assert(MainUiEditorTextActive() && MainUiEditorHitAllowed(732) && !MainUiEditorHitAllowed(724));
    MainUiEditorAction(732);
    assert(!MainUiEditorTextActive());
    MainUiEditorAction(710);
    assert(g_mainUiAppliedLayout.slots[0].w == savedWidth);
    MainUiEditorBack();
    assert(!MainUiEditorActive() && saves == 0 && g_mainUiAppliedLayout.slots[0].w == savedWidth);

    MainUiEditorBegin();
    MainUiEditorAction(710);
    MainUiEditorAction(724);
    assert(!MainUiEditorActive() && saves == 1);
    assert(g_mainUiAppliedLayout.count == savedCount && g_mainUiAppliedLayout.slots[0].w == savedWidth + 10);
    assert(g_mainUiInputSeed && g_mainUiFocus == -1 && g_mainUiPressed == -1);

    MainUiEditorBegin();
    MainUiEditorAction(723);
    assert(g_mainUiBackdrop == 40);
    MainUiEditorAction(724);
    assert(!MainUiEditorActive() && saves == 2 && g_mainUiBackdrop == 0);
    assert(g_mainUiAppliedLayout.slots[0].w == savedWidth);
    puts("PASS: linked editor readiness, hit regions, picker/text input gates, cancel, apply and default layout");
}
"""


def main():
    runtime = (CORE / "skeeto_client_runtime.cpp").read_text(encoding="utf-8")
    start = runtime.index("bool MainUiEditorCopyLayout(")
    adapter = runtime[start:runtime.index('#include "ui_main/skeeto_mainui_config.h"', start)]
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires",
                                  "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                                  "-property", "installationPath"], text=True).strip()
    with tempfile.TemporaryDirectory(prefix="skeeto-mainui-editor-") as temp:
        folder = Path(temp)
        (folder / "fixture.cpp").write_text(HOST + adapter + CASES, encoding="utf-8")
        editor = CORE / "skeeto_mainui_editor.cpp"
        (folder / "run.bat").write_text(
            f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvars32.bat" >nul\n'
            f'if errorlevel 1 exit /b 1\n'
            f'cl /nologo /EHsc /std:c++17 /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"{CORE}" fixture.cpp "{editor}" "{CORE / "skeeto_mainui_layout_model.cpp"}" "{CORE / "skeeto_mainui_layout.cpp"}" '
            f'/Fe:fixture.exe /link user32.lib\nif errorlevel 1 exit /b 1\nfixture.exe\nexit /b %errorlevel%\n',
            encoding="utf-8",
        )
        subprocess.run(["cmd", "/c", "run.bat"], cwd=folder, check=True)


if __name__ == "__main__":
    main()
