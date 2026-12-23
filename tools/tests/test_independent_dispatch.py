"""Each isolated consumer must run without an unrelated HUD opening the gate."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import CLIENT_RUNTIME
from test_support.harness import CPP17, CORE, block, check_fixture, compile_cpp, write_cpp

FIXTURE = r'''
#include <cassert>
static bool g_hudPostMissionQuiet=false, gameUiVisible=false, hidden=false, g_optPauseSampling=false;
static bool g_optClientLowAmmoSound=false, g_optClientEmptyMagSound=false, g_optClientShellImpact=false;
static bool g_optGunReverb=false, g_optGunFeel=false, g_optLocalDirector=false, boxes=false, clock=false;
static const int kMenuPageLocalDirector=1;
static int lowAmmo=0, splat=0, director=0, bugs=0, scans=0, navPaint=0;
static bool HudCustomHidden() { return hidden; }
static bool HudWantsDraw(bool opt, int) { return opt; }
static void ClientUxLowAmmoPaintTick() { ++lowAmmo; }
static void HitFeedbackBloodSplatPaint() { ++splat; }
static void ListenDirectorPanelPaint() { ++director; }
static bool MenuEnsureSurf() { return true; }
static void SurfFillFlush() {}
static void SurfDrawColorInvalidate() {}
namespace skeeto_nav {
bool BugBoxesWanted() { return boxes; }
void PaintBug() { ++bugs; }
void Paint() { ++navPaint; }
}
static void Dispatch() {
GAME_UI
DISPATCH
}
static void Reset() { lowAmmo=splat=director=bugs=scans=navPaint=0; }
int main() {
    // All off: splat still polls its own due flag, nothing else runs.
    Dispatch();
    assert(lowAmmo==0 && director==0 && bugs==0 && splat==1 && navPaint==0);

    Reset(); g_optGunFeel=true; Dispatch();
    assert(lowAmmo==1 && director==0 && bugs==0 && splat==1);
    Reset(); g_optGunFeel=false; g_optGunReverb=true; Dispatch();
    assert(lowAmmo==1 && splat==1);
    Reset(); g_optGunReverb=false; g_optLocalDirector=true; Dispatch();
    assert(director==1 && lowAmmo==0);
    Reset(); g_optLocalDirector=false; boxes=true; Dispatch();
    assert(bugs==1 && navPaint==0);
    Reset(); boxes=false; clock=true; g_optGunFeel=true; Dispatch();
    assert(lowAmmo==1 && splat==1 && navPaint==0);

    // Disabled while the clock stays on: the consumer stops, the clock path is untouched.
    Reset(); g_optGunFeel=false; Dispatch();
    assert(lowAmmo==0 && splat==1);

    Reset(); g_optLocalDirector=true; hidden=true; Dispatch();
    assert(director==0);
    Reset(); hidden=false; boxes=true; g_optPauseSampling=true; Dispatch();
    assert(bugs==0);
    Reset(); g_optPauseSampling=false; g_hudPostMissionQuiet=true; Dispatch();
    assert(bugs==0 && splat==0);
    Reset(); g_hudPostMissionQuiet=false; gameUiVisible=true; Dispatch();
    assert(bugs==0 && splat==0);
}
'''


def main():
    runtime = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
    hud = block(runtime, r"^\tif \(!g_hudPostMissionQuiet && !gameUiVisible && HudAnyCustomPaintWanted\(\)\)")
    for symbol in ("ClientUxLowAmmoPaintTick", "HitFeedbackBloodSplatPaint",
                   "ListenDirectorPanelPaint", "PaintBug"):
        assert symbol not in hud, symbol
    dispatch = block(runtime, r"^\t// These consumers are not HUD visibility\.")
    # The comment is followed by the dispatch block; take through its closing brace.
    start = runtime.index("\tif (!g_hudPostMissionQuiet && !gameUiVisible) {\n\t\tif (g_optClientLowAmmoSound")
    end = runtime.index("\n\t}", start) + len("\n\t}")
    dispatch = runtime[start:end]
    assert dispatch.count("ClientUxLowAmmoPaintTick") == 1
    assert dispatch.count("HitFeedbackBloodSplatPaint") == 1
    assert dispatch.count("ListenDirectorPanelPaint") == 1
    assert dispatch.count("PaintBug") == 1
    source = FIXTURE.replace("GAME_UI", "").replace("DISPATCH", dispatch)
    with tempfile.TemporaryDirectory(prefix="skeeto-independent-dispatch-") as temp:
        folder = Path(temp)
        exe = folder / "dispatch.exe"
        compile_cpp([write_cpp(folder / "dispatch.cpp", source)], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("PASS isolated gun feel, reverb, director, bug boxes and blood splat dispatch")


if __name__ == "__main__":
    main()
