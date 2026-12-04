"""Exercise the production chapter transition panel through a fake VGUI tree."""

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
SOURCE = r'''
#include "chapstats/skeeto_chapstats_native.h"
#include "bus/skeeto_host.h"
#include "platform/skeeto_vgui_panel.h"

#include <cassert>

namespace {
constexpr unsigned int viewport = 9, root = 10, wrapper = 20, body = 30;
bool loading = false, inGame = true, connected = true, ready = true;
bool rootVisible = false, bodyVisible = true, bodyExists = true;
int bodyX = 120, bodyY = 240;
int positionWrites = 0, visibilityWrites = 0, searches = 0;
DWORD now = 1000;
uint32_t generation = 1;
}

void* g_engine = reinterpret_cast<void*>(1);
bool g_hvPanelFaulted = false;
void Log(const char*, ...) {}
bool EngDrawingLoading() { return loading; }
bool EngInGame() { return inGame; }
bool EngConnected() { return connected; }
bool HudVguiReady() { return ready; }
unsigned int HudVguiEnginePanel(int type) { return type == kPanelClientDll ? viewport : 0; }
unsigned int HudVguiEmbedded() { return viewport; }
unsigned int HudVguiParent(unsigned int panel) { return panel == root ? viewport : 0; }
const char* HudVguiName(unsigned int panel) {
    if (panel == root) return "transition_stats";
    if (panel == body) return "SurvivorHighlightStatsPanel";
    return "other";
}
const char* HudVguiClass(unsigned int) { return ""; }
bool HudVguiIsVisible(unsigned int panel) {
    if (panel == root) return rootVisible;
    if (panel == body) return bodyVisible;
    return true;
}
uint32_t HudVguiPanelIdentity(unsigned int panel) { return panel == body ? generation : 0; }
void HudVguiVisitViewportLeaves(unsigned int panel, void (*visit)(unsigned int)) {
    assert(panel == viewport);
    ++searches;
    visit(root);
}
int HudVguiFillKids(unsigned int panel, unsigned int* children, int limit) {
    assert(limit > 0);
    if (panel == root) { children[0] = wrapper; return 1; }
    if (panel == wrapper && bodyExists) { children[0] = body; return 1; }
    return 0;
}
void HudVguiGetPos(unsigned int panel, int* x, int* y) {
    assert(panel == body);
    *x = bodyX; *y = bodyY;
}
void HudVguiSetPos(unsigned int panel, int x, int y) {
    assert(panel == body);
    bodyX = x; bodyY = y; ++positionWrites;
}
void HudVguiSetVisible(unsigned int panel, bool visible) {
    assert(panel == body);
    bodyVisible = visible; ++visibilityWrites;
}

#define GetTickCount FixtureTickCount
static DWORD FixtureTickCount() { return now; }
#include "chapstats/skeeto_chapstats_native.cpp"
#undef GetTickCount

int main() {
    ChapStatsNativeTick(false);
    assert(searches == 0 && positionWrites == 0 && visibilityWrites == 0);
    ChapStatsNativeTick(true);
    assert(searches == 1 && !ChapStatsNativeInSettlePhase(false, true));
    assert(bodyVisible && positionWrites == 0 && visibilityWrites == 0);

    rootVisible = true;
    ChapStatsNativeTick(true);
    assert(ChapStatsNativeInSettlePhase(false, true));
    assert(bodyX == -8000 && bodyY == -8000 && !bodyVisible);
    assert(positionWrites == 1 && visibilityWrites == 1);
    ChapStatsNativeTick(true);
    assert(searches == 1 && positionWrites == 1 && visibilityWrites == 1);
    bodyVisible = true;
    ChapStatsNativeTick(true);
    assert(!bodyVisible && positionWrites == 1 && visibilityWrites == 2);

    loading = true;
    ChapStatsNativeTick(false);
    assert(!ChapStatsNativeInSettlePhase(true, true));
    assert(bodyX == -8000 && !bodyVisible);
    assert(positionWrites == 1 && visibilityWrites == 2);
    loading = false;
    ChapStatsNativeTick(false);
    assert(bodyX == 120 && bodyY == 240 && bodyVisible);
    assert(positionWrites == 2 && visibilityWrites == 3);

    bodyVisible = false;
    ChapStatsNativeTick(true);
    ChapStatsNativeTick(false);
    assert(bodyX == 120 && bodyY == 240 && !bodyVisible);
    assert(positionWrites == 4 && visibilityWrites == 3);

    bodyVisible = true;
    ChapStatsNativeTick(true);
    assert(positionWrites == 5 && visibilityWrites == 4);
    ++generation;
    bodyX = 30; bodyY = 40; bodyVisible = true;
    ChapStatsNativeTick(false);
    assert(bodyX == 30 && bodyY == 40 && bodyVisible);
    assert(positionWrites == 5 && visibilityWrites == 4);

    bodyExists = false;
    ChapStatsNativeTick(true);
    assert(ChapStatsNativeInSettlePhase(false, true));
    const int previousSearches = searches;
    now += 499;
    ChapStatsNativeTick(true);
    assert(searches == previousSearches);
    ++now;
    ChapStatsNativeTick(true);
    assert(searches == previousSearches + 1);
    assert(positionWrites == 5 && visibilityWrites == 4);
    rootVisible = false;
    assert(!ChapStatsNativeInSettlePhase(false, true));
    inGame = false;
    assert(ChapStatsNativeInSettlePhase(false, false));
}
'''


def main():
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = Path(subprocess.check_output([
        str(vswhere), "-latest", "-products", "*", "-requires",
        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath",
    ], text=True).strip())
    with tempfile.TemporaryDirectory(prefix="skeeto-chapter-native-") as temp:
        work = Path(temp)
        (work / "fixture.cpp").write_text(SOURCE, encoding="utf-8")
        (work / "compile.bat").write_text(
            f'@echo off\ncall "{vs / "VC/Auxiliary/Build/vcvarsall.bat"}" x86 >nul\n'
            f'cl /nologo /EHsc /std:c++17 /utf-8 /D_CRT_SECURE_NO_WARNINGS /I "{CORE}" fixture.cpp /Fe:fixture.exe\n',
            encoding="utf-8",
        )
        subprocess.run(["cmd", "/d", "/c", "compile.bat"], cwd=work, check=True)
        subprocess.run([str(work / "fixture.exe")], cwd=work, check=True, timeout=10)
    print("PASS chapter panel arming, body-only parking, deferred restoration and changed identity")


if __name__ == "__main__":
    main()
