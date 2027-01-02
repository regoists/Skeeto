"""Drive the production menu tick on two ordered threads without a game window."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import block, compile_run, locate

PREFIX = r"""
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>
using DWORD = unsigned;
using HWND = int;
enum { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT };
static std::atomic_bool g_run{true}, g_paintInGame{true}, g_mainUiMenuContext{false};
static std::atomic_bool g_mainUiInputReady{false}, g_menuHoldReset{false};
static std::atomic<DWORD> g_paintTid{0};
static bool g_menuVisible=true, g_menuParked=false, enabled=true, g_engine=true;
static HWND foreground=1, g_gameHwnd=1;
static int g_menuPage=2, moves=0, closes=0, cancels=0;
static const int kMenuPageRoot=0;
static DWORD g_menuIgnoreOpenUntil=0, now=500;
static bool right=false;
static thread_local DWORD tid=1;
static DWORD GetCurrentThreadId() { return tid; }
static DWORD GetTickCount() { return now; }
static HWND GetForegroundWindow() { return foreground; }
static bool IsWindow(HWND w) { return w==1; }
static HWND FindGameWindow() { return 1; }
static int GetAsyncKeyState(int key) { return right && key==VK_RIGHT ? 0x8000 : 0; }
static bool SkeetoFeaturesOn() { return enabled; }
static void Log(const char*,...) {}
static void MenuReturnReset() {}
static void MenuDiscoveryCancelInput() { ++cancels; }
static void MenuNavigate(int page) { g_menuPage=page; ++closes; }
using MenuMoveOp = void(*)(int,int,bool);
static MenuMoveOp MenuRouteMove(int) {
    return [](int dx,int dy,bool fast) { assert(tid==1 && dx==1 && !dy && !fast); ++moves; };
}
"""

CASES = r"""
int main() {
    // Release/acquire steps serialize all ordinary fixture state. Never induce a C++ race.
    std::atomic_int turn{0};
    int foreignWrites=0;
    std::thread worker([&] {
        tid=2;
        for (int i=1;i<=7;i+=2) {
            while (turn.load()!=i) std::this_thread::yield();
            const bool parked=g_menuParked, visible=g_menuVisible;
            const int before=cancels;
            WorkerSample();
            if (parked!=g_menuParked || visible!=g_menuVisible || before!=cancels) ++foreignWrites;
            turn.store(i+1);
        }
    });
    auto sample = [&](int step) {
        turn.store(step);
        while (turn.load()!=step+1) std::this_thread::yield();
    };
    // A focus sample before the first Paint cannot acquire menu ownership.
    foreground=0; MenuWatchFocus(g_gameHwnd);
    assert(!g_menuParked && !moves && !closes);
    foreground=1; g_paintTid=tid;
    MenuTick();
    right=true; MenuTick(); assert(moves==1);
    // A focus loss and regain between Paints must suppress a held arrow too.
    foreground=0; sample(1); foreground=1; now+=400; MenuTick();
    assert(!g_menuParked && moves==1);
    foreground=0; sample(3); MenuTick(); assert(g_menuParked);
    now+=400; foreground=1; MenuTick();
    assert(!g_menuParked && moves==1); // no accumulated repeat
    right=false; MenuTick(); right=true; MenuTick(); assert(moves==2);
    g_paintInGame=false; g_mainUiMenuContext=true;
    MenuTick(); assert(g_menuVisible && g_menuParked);
    g_mainUiInputReady=true; MenuTick(); assert(!g_menuParked);
    g_mainUiMenuContext=false; sample(5); MenuTick();
    assert(!g_menuVisible && !g_menuParked && closes==1 && g_menuPage==kMenuPageRoot);
    now+=500; g_paintInGame=true; g_menuVisible=true; g_menuPage=2;
    MenuTick(); assert(g_menuVisible && moves==2);
    g_run=false; sample(7); worker.join(); // no further frame
    assert(!foreignWrites);
}
"""


def main():
    menu = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    host = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    worker = block(host, r"^static DWORD WINAPI MainThread\(")
    assert "MenuWatchFocus(gw);" in worker
    for call in ("MenuTick();", "MenuForceClose();", "MenuNavigate("):
        assert call not in worker, call
    assert "MenuDiscoveryCancelInput();" in worker
    for hook in ("Hooked_EnginePaint", "Hooked_BackgroundEarlyEnginePaint"):
        assert "PublishPaintThread();" in block(host, rf"^static void __fastcall {hook}\(")
    functions = "\n".join(block(menu, rf"^(?:static )?void {name}\(") for name in (
        "MenuCancelHudHold", "MenuWatchFocus", "MenuForceClose", "MenuSuspendInput", "MenuTickHudMove", "MenuTick"))
    with tempfile.TemporaryDirectory(prefix="skeeto-menu-handoff-") as temp:
        compile_run(PREFIX + functions + "\nvoid WorkerSample(){ MenuWatchFocus(g_gameHwnd); }\n" + CASES, Path(temp))


if __name__ == "__main__":
    main()
