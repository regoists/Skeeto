"""Run production UI/input thread functions without loading or changing L4D2.

Real Win32 threads, queues, windows and stop events; GDI/input effects are counted
stubs. This tests ownership and stop races, not game/driver shutdown acceptance.
"""
from pathlib import Path
import os, subprocess, tempfile, sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from skeeto_core_paths import CLIENT_RUNTIME, locate, msvc_core_include_args

OVERLAY_WINDOW = r'''
#include <Windows.h>
static HWND testForeground;
static int layerUpdates;
static HWND WINAPI TestForegroundWindow() { return testForeground; }
static BOOL WINAPI RejectLayerUpdate(HWND, HDC, POINT*, SIZE*, HDC, POINT*, COLORREF, BLENDFUNCTION*, DWORD) {
    ++layerUpdates;
    return FALSE;
}
#define GetForegroundWindow TestForegroundWindow
#define UpdateLayeredWindow RejectLayerUpdate
#include "hud/ammo/skeeto_overlay_window.cpp"
#undef GetForegroundWindow
#undef UpdateLayeredWindow
#include "shared/skeeto_runtime.h"
#include <cassert>

#ifdef SKEETO_TEST_XHAIR_WINDOW
#include "view/skeeto_xhair_window.h"
#include <gdiplus.h>

HWND g_gameHwnd = nullptr;
static int draws = 0;
static int WindowSize() { return 64; }
static HWND FindTestWindow() { return g_gameHwnd; }
static void Draw(Gdiplus::Graphics& graphics, float x, float y) {
    assert(x == 32.f && y == 32.f);
    graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
    ++draws;
}

static void TestXhairWindow() {
    g_gameHwnd = CreateWindowExW(0, L"STATIC", L"", WS_POPUP,
        0, 0, 64, 64, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    assert(g_gameHwnd);
    XhairEnsureWindow(WindowSize, FindTestWindow);
    const HWND hwnd = XhairWindowHandle();
    assert(hwnd && !IsWindowVisible(hwnd) && !GetWindow(hwnd, GW_OWNER));
    const LONG required = WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_LAYERED;
    assert((GetWindowLongW(hwnd, GWL_EXSTYLE) & required) == required);
    assert(SendMessageW(hwnd, WM_NCHITTEST, 0, 0) == HTTRANSPARENT);
    assert(SendMessageW(hwnd, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);
    SendMessageW(hwnd, WM_LBUTTONDOWN, 0, 0);
    MSG msg{};
    assert(!PeekMessageW(&msg, g_gameHwnd, WM_LBUTTONDOWN, WM_LBUTTONDOWN, PM_REMOVE));
    SendMessageW(hwnd, WM_LBUTTONUP, 0, 0);
    assert(PeekMessageW(&msg, g_gameHwnd, WM_LBUTTONUP, WM_LBUTTONUP, PM_REMOVE));
    SendMessageW(hwnd, WM_CLOSE, 0, 0);
    assert(PeekMessageW(&msg, g_gameHwnd, WM_CLOSE, WM_CLOSE, PM_REMOVE));
    assert(XhairWindowPresent(64, {0, 0}, 7, true, Draw) && draws == 1);
    XhairUiHide();
    assert(!IsWindowVisible(hwnd));
    XhairUiDestroyWindow("map boundary");
    assert(!IsWindow(hwnd) && !XhairWindowHandle());
    XhairEnsureWindow(WindowSize, FindTestWindow);
    assert(XhairWindowHandle() && !IsWindowVisible(XhairWindowHandle()));
    XhairWindowFinish();
    assert(!XhairWindowHandle());
    XhairWindowSetParked(true);
    XhairWindowResetAfterJoin();
    assert(!XhairWindowParked());
    assert(DestroyWindow(g_gameHwnd));
}
#endif

std::atomic_bool g_run{true};
void Log(const char*, ...) {}

int main() {
    XhairGdiplusInit();
    assert(XhairGdiplusReady());
    HudLayerSurface layer;
    assert(HudLayerEnsureWindow(layer));
    const HWND hwnd = layer.hwnd;
    assert(!IsWindowVisible(hwnd));
    assert(SendMessageW(hwnd, WM_NCHITTEST, 0, 0) == HTTRANSPARENT);
    assert(SendMessageW(hwnd, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);
    assert(HudLayerEnsureWindow(layer) && layer.hwnd == hwnd);
    assert(HudLayerEnsureBitmap(layer, 32, 24));
    const HBITMAP dib = layer.dib;
    assert(HudLayerEnsureBitmap(layer, 32, 24) && layer.dib == dib);
    assert(!HudLayerEnsureBitmap(layer, 1025, 24) && layer.dib == dib);
    assert(HudLayerEnsureBitmap(layer, 25, 32));
    assert(layer.width == 25 && layer.height == 32 && layer.bits && layer.bitmap);
    HudLayerReleaseBitmap(layer);
    assert(IsWindow(hwnd) && !layer.dc && !layer.dib && !layer.bitmap && !layer.bits);
    HudLayerDestroyWindow(layer);
    assert(!IsWindow(hwnd) && !layer.hwnd);
    assert(HudLayerEnsureWindow(layer) && !IsWindowVisible(layer.hwnd));
    assert(HudLayerEnsureBitmap(layer, 32, 24));
    HudLayerDestroyWindow(layer);
    HudLayerDestroyWindow(layer);
    assert(!layer.hwnd && !layer.dc && !layer.dib && !layer.bitmap && !layer.bits);
#ifdef SKEETO_TEST_XHAIR_WINDOW
    TestXhairWindow();
#endif
    HWND game = CreateWindowExW(0, L"STATIC", L"", WS_POPUP,
        0, 0, 640, 480, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    assert(game);
    HudLayerSnapshot frame{};
    frame.screenW = 640;
    frame.screenH = 480;
    frame.ammoRoute = frame.ammoShow = true;
    frame.ammoRadius = 42;
    frame.ammoThick = 6;
    frame.ammoA1 = 3.f;
    frame.ammoFrac = .5f;
    std::atomic_bool wantShown{true}, canDraw{true};
    auto findGame = [] { return testForeground; };
    HudLayerPresent(frame, game, findGame, wantShown, canDraw);
    assert(canDraw && !layerUpdates && !g_ammoArcLayer.hwnd);
    testForeground = game;
    HudLayerPresent(frame, game, findGame, wantShown, canDraw);
    assert(!canDraw && layerUpdates == 1 && g_ammoArcLayer.hwnd && !g_ammoArcLayer.bitmap);
    const UINT_PTR firstRetry = g_hudLayerRenderRetryTimerId;
    assert(firstRetry);
    HudLayerPresent(frame, game, findGame, wantShown, canDraw);
    assert(layerUpdates == 1 && g_hudLayerRenderRetryTimerId == firstRetry);

    MSG retry{};
    retry.message = WM_TIMER;
    retry.wParam = firstRetry;
    retry.hwnd = hwnd;
    assert(!HudLayerConsumeRenderRetry(retry));
    retry.hwnd = nullptr;
    ++retry.wParam;
    assert(!HudLayerConsumeRenderRetry(retry));
    --retry.wParam;
    assert(HudLayerConsumeRenderRetry(retry) && !HudLayerConsumeRenderRetry(retry));
    canDraw = true;
    HudLayerPresent(frame, game, findGame, wantShown, canDraw);
    assert(!canDraw && layerUpdates == 2 && g_hudLayerRenderRetryTimerId);
    HudLayerCancelRenderRetry();
    assert(!g_hudLayerRenderRetryTimerId);
    HudLayerDestroyPresentation();
    assert(!g_ammoArcLayer.hwnd && DestroyWindow(game));
    HudLayerReleaseFont();
    XhairGdiplusShutdown();
    assert(!XhairGdiplusReady());
}
'''

def function(source, signature):
    at = source.index(signature); start = source.index('{', at); end = start + 1; depth = 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}'); end += 1
    return source[at:end]

def main():
    source = CLIENT_RUNTIME.read_text(encoding='utf-8')
    for name in (
        "skeeto_hold_to_fire.cpp",
        "skeeto_overlay_ui.cpp",
        "skeeto_xhair_runtime.cpp",
    ):
        path = locate(name)
        if path.is_file():
            source += path.read_text(encoding="utf-8-sig")
    overlay = locate("skeeto_overlay_window.cpp")
    ui = overlay.with_name("skeeto_overlay_ui.cpp")
    render = overlay.with_name("skeeto_overlay_render.cpp")
    xhair = locate("skeeto_xhair_window.cpp")
    fixture = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static std::atomic_bool g_run{true};
static HANDLE g_clientUiStopEvent=nullptr;
static std::atomic<unsigned> g_clientUiWaitFaults{0};
static std::atomic_bool g_xhairWantShown{true},g_hudLayerWantShown{true};
static HANDLE gate=nullptr,applied=nullptr;
static std::atomic<unsigned> applies{0};
bool OverlayUiRunning();
static HWND g_xhairHwnd=nullptr;
static void XhairEngineInvalidate(){}
static bool g_xhairParked=false,g_xhairOsShown=false,g_xhairParkedOffscreen=false;
static std::atomic_bool g_gdiplusOk{false};static ULONG_PTR g_gdiplusToken=1;
static SRWLOCK g_xhairGdiLock=SRWLOCK_INIT;
static std::atomic<unsigned> shutdowns{0},wrongOwner{0},installs{0},unhooks{0},releases{0};
static std::atomic<DWORD> owner{0};
static bool HudLayerConsumeRenderRetry(const MSG&){return false;}
static void HudLayerCancelRenderRetry(){if(owner&&GetCurrentThreadId()!=owner)++wrongOwner;}
static void require(bool yes,const char* why){if(!yes){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
static void Log(const char*,...){}
namespace Gdiplus {
 static constexpr int Ok=0;struct GdiplusStartupInput {};
 static int GdiplusStartup(ULONG_PTR*,GdiplusStartupInput*,void*){owner=GetCurrentThreadId();return Ok;}
 static void GdiplusShutdown(ULONG_PTR){++shutdowns;if(GetCurrentThreadId()!=owner)++wrongOwner;}
}
static void OverlayUiApplyHostState(){
 if(!g_run||!OverlayUiRunning())return;
 if(!g_xhairHwnd)g_xhairHwnd=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,8,8,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 if(++applies>1&&applied)SetEvent(applied);
 if(gate)WaitForSingleObject(gate,INFINITE);
}
static void XhairUiDestroyWindow(const char*){if(GetCurrentThreadId()!=owner)++wrongOwner;DestroyWindow(g_xhairHwnd);g_xhairHwnd=nullptr;}
static void HudLayerDestroyPresentation(){if(owner&&GetCurrentThreadId()!=owner)++wrongOwner;}
static void HudLayerMarkUiInactive(){}
struct HudLayerSnapshot;
static void HudLayerPresent(const HudLayerSnapshot&, HWND&, HWND (*)(), const std::atomic_bool&, std::atomic_bool&){}
static void HudLayerReleaseFont(){if(owner&&GetCurrentThreadId()!=owner)++wrongOwner;}
static std::atomic_bool g_holdSemiHookRun{false},g_holdSemiHookAlive{false},g_holdSemiPhysDown{false};
static std::atomic<unsigned> g_holdSemiHookEvents{0};
static std::atomic<DWORD> g_holdSemiHookTid{0};
static std::atomic_bool g_holdSemiInjectedDown{false},g_holdSemiReloadDown{false};
static HHOOK g_holdSemiMouseHook=nullptr;static HANDLE g_holdSemiHookThread=nullptr;
static DWORD g_holdSemiShutdownWait=WAIT_OBJECT_0;
static SRWLOCK g_holdSemiInputLock=SRWLOCK_INIT;
static INPUT g_holdSemiReloadInput{};
static HANDLE inputEntered=nullptr,inputGate=nullptr;
static bool HoldSemiResolveReloadInput(INPUT* in){*in={};in->type=INPUT_KEYBOARD;in->ki.wVk='R';return true;}
static UINT FakeInput(UINT,const INPUT* in,int){
 bool up=in->type==INPUT_KEYBOARD?(in->ki.dwFlags&KEYEVENTF_KEYUP)!=0:(in->mi.dwFlags&MOUSEEVENTF_LEFTUP)!=0;
 if(up)++releases;
 else if(inputGate){SetEvent(inputEntered);WaitForSingleObject(inputGate,INFINITE);}
 return 1;
}
#define SendInput FakeInput
static LRESULT CALLBACK HoldSemiMouseProc(int,WPARAM,LPARAM){return 0;}
static HHOOK FakeHook(int,HOOKPROC,HINSTANCE,DWORD){++installs;return reinterpret_cast<HHOOK>(1);}
static BOOL FakeUnhook(HHOOK){++unhooks;return TRUE;}
#define SetWindowsHookExW FakeHook
#define UnhookWindowsHookEx FakeUnhook
'''
    helpers = locate("skeeto_engine_helpers.cpp").read_text(encoding="utf-8-sig")
    for signature in ('bool ClientUiNextMessage(', 'void HoldSemiRequestStop('):
        owner = helpers if signature in helpers else source
        if signature in owner: fixture += function(owner, signature)+'\n'
    for signature in ('static bool HoldSemiMakeRelease(', 'static bool HoldSemiInjectMouse(', 'static bool HoldSemiInjectReloadKey(', 'void HoldSemiReleaseOwnedInput('):
        fixture += function(source,signature)+'\n'
    if overlay.is_file():
        overlay_source = overlay.read_text(encoding="utf-8-sig")
        header = overlay.with_suffix(".h").read_text(encoding="utf-8-sig")
        fixture += function(header, "struct XhairGdiBorrow {") + ";\n"
        for signature in ("XhairGdiBorrow::XhairGdiBorrow()", "XhairGdiBorrow::~XhairGdiBorrow()",
                          "bool XhairGdiplusReady()", "void XhairGdiplusInit()", "void XhairGdiplusShutdown()"):
            fixture += function(overlay_source, signature) + "\n"
    else:
        fixture += function(source,'struct XhairGdiBorrow {')+';\n'
        for signature in ('static void XhairGdiplusInit() {','static void XhairGdiplusShutdown() {'):
            fixture += function(source,signature)+'\n'
    if xhair.is_file():
        xhair_source = xhair.read_text(encoding="utf-8-sig")
        for signature in ("void XhairWindowFinish()", "void XhairWindowResetAfterJoin()"):
            fixture += function(xhair_source, signature) + "\n"
    ui_source = ui.read_text(encoding="utf-8-sig")
    fixture += ui_source[ui_source.index("static constexpr UINT WM_OVERLAY_SYNC"):] + "\n"
    for signature in ('void XhairShutdown() {',
                      'static DWORD WINAPI HoldSemiHookThreadProc(', 'static void HoldSemiEnsureHookThread() {',
                      'void HoldSemiShutdownHookThread() {'):
        fixture += function(source,signature)+'\n'
    fixture += r'''
int main(int argc,char** argv){
 require(argc==2,"case argument");g_clientUiStopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
 const char* mode=argv[1];
 if(!std::strcmp(mode,"reload-only")){
  HoldSemiInjectReloadKey(true);g_run=false;SetEvent(g_clientUiStopEvent);
  HoldSemiReleaseOwnedInput();HoldSemiReleaseOwnedInput();
  require(releases==1&&!g_holdSemiReloadDown,"reload-only stops without a mouse-hook thread and is idempotent");
 }else if(!std::strcmp(mode,"physical-disable")){
  HoldSemiEnsureHookThread();HANDLE observer=nullptr;
  require(DuplicateHandle(GetCurrentProcess(),g_holdSemiHookThread,GetCurrentProcess(),&observer,SYNCHRONIZE,FALSE,0)!=FALSE,"observe held-button stop");
  for(int i=0;i<1000&&!g_holdSemiHookAlive;++i)Sleep(1);
  require(g_holdSemiHookAlive,"held-button owner ready");g_holdSemiPhysDown=true;HoldSemiInjectMouse(true);
  AcquireSRWLockExclusive(&g_holdSemiInputLock);HoldSemiShutdownHookThread();ReleaseSRWLockExclusive(&g_holdSemiInputLock);
  require(WaitForSingleObject(observer,1000)==WAIT_OBJECT_0,"held-button owner stops");CloseHandle(observer);
  require(releases==0,"normal disable preserves physically-held left button");
  require(!g_holdSemiInjectedDown&&!g_holdSemiPhysDown,"physical hold takes ownership before state clears");
  HoldSemiReleaseOwnedInput();require(releases==0,"later worker cleanup does not release handed-back input");
  HoldSemiEnsureHookThread();observer=nullptr;
  require(DuplicateHandle(GetCurrentProcess(),g_holdSemiHookThread,GetCurrentProcess(),&observer,SYNCHRONIZE,FALSE,0)!=FALSE,"observe restart");
  for(int i=0;i<1000&&!g_holdSemiHookAlive;++i)Sleep(1);
  require(g_holdSemiHookAlive&&installs==2,"feature restarts after held-button disable");HoldSemiInjectMouse(true);
  HoldSemiShutdownHookThread();require(WaitForSingleObject(observer,1000)==WAIT_OBJECT_0,"restarted owner stops");CloseHandle(observer);
  require(releases==1&&!g_holdSemiInjectedDown,"unheld synthetic input still releases on next cycle");
 }else if(!std::strcmp(mode,"input-cycle")){
  DWORD steady=0;
  for(int cycle=0;cycle<32;++cycle){
   HoldSemiEnsureHookThread();HANDLE observer=nullptr;
   require(DuplicateHandle(GetCurrentProcess(),g_holdSemiHookThread,GetCurrentProcess(),&observer,SYNCHRONIZE,FALSE,0)!=FALSE,"observe hook thread");
   for(int i=0;i<1000&&!g_holdSemiHookAlive;++i)Sleep(1);
   require(g_holdSemiHookAlive,"cycled thread ready");HoldSemiShutdownHookThread();
   require(WaitForSingleObject(observer,1000)==WAIT_OBJECT_0,"cycled thread stops");
   HoldSemiShutdownHookThread();CloseHandle(observer);require(!g_holdSemiHookThread,"finished handle reaped");
   DWORD count=0;GetProcessHandleCount(GetCurrentProcess(),&count);
   if(cycle==0)steady=count;else require(count<=steady+1,"toggle cycles do not accumulate thread handles");
  }
 }else if(std::strncmp(mode,"input",5)==0){
  g_holdSemiHookRun=true;
  if(!std::strcmp(mode,"input-late")){
   g_holdSemiHookThread=CreateThread(nullptr,0,HoldSemiHookThreadProc,nullptr,CREATE_SUSPENDED,nullptr);
   HANDLE thread=g_holdSemiHookThread;HoldSemiShutdownHookThread();ResumeThread(thread);
   require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"stop before queue publication is not lost");
   require(installs==0,"cancelled input startup never installs a hook");
  }else{
   HoldSemiEnsureHookThread();HANDLE thread=g_holdSemiHookThread;
   for(int i=0;i<1000&&!g_holdSemiHookAlive;++i)Sleep(1);
   require(g_holdSemiHookAlive,"input thread ready");
   HANDLE sender=nullptr;
   if(!std::strcmp(mode,"input-race")){
    inputEntered=CreateEventW(nullptr,TRUE,FALSE,nullptr);inputGate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    sender=CreateThread(nullptr,0,[](void*)->DWORD{HoldSemiInjectMouse(true);return 0;},nullptr,0,nullptr);
    require(WaitForSingleObject(inputEntered,1000)==WAIT_OBJECT_0,"synthetic press is in flight");
   }else{HoldSemiInjectMouse(true);HoldSemiInjectReloadKey(true);}
   g_run=false;SetEvent(g_clientUiStopEvent);
   if(sender){SetEvent(inputGate);require(WaitForSingleObject(sender,1000)==WAIT_OBJECT_0,"sender completes");}
   require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"input exits without Paint/WM_QUIT");
   require(unhooks==1&&releases==unsigned(sender?1:2)&&!g_holdSemiInjectedDown&&!g_holdSemiReloadDown,"owner unhooks and releases outstanding synthetic input");
   require(!HoldSemiInjectMouse(true)&&!HoldSemiInjectReloadKey(true),"no synthetic press after shutdown");
  }
 }else{
  if(!std::strcmp(mode,"timeout"))gate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  if(!std::strcmp(mode,"sync")){
   gate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
   applied=CreateEventW(nullptr,FALSE,FALSE,nullptr);
  }
  if(!std::strcmp(mode,"late")){
   g_run=false;SetEvent(g_clientUiStopEvent);
   require(!OverlayUiStart()&&!OverlayUiHasThread(),"stopped client rejects new UI owner");
   g_overlayUiReady=CreateEventW(nullptr,TRUE,FALSE,nullptr);
   g_overlayUiRun=true;
   DWORD tid=0;
   g_overlayUiThread=CreateThread(nullptr,0,OverlayUiThread,g_overlayUiReady,0,&tid);
   g_overlayUiTid.store(tid,std::memory_order_release);
  }else{
   require(OverlayUiStartAndWait()&&OverlayUiHasThread(),"production startup creates UI owner");
  }
  HANDLE thread=g_overlayUiThread;
  require(thread&&WaitForSingleObject(g_overlayUiReady,1000)==WAIT_OBJECT_0,"UI ready");
  HANDLE borrower=nullptr;
  if(!std::strcmp(mode,"bake")){
   inputEntered=CreateEventW(nullptr,TRUE,FALSE,nullptr);inputGate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
   borrower=CreateThread(nullptr,0,[](void*)->DWORD{XhairGdiBorrow borrow;require(borrow.live,"live HUD bake borrows session");SetEvent(inputEntered);WaitForSingleObject(inputGate,INFINITE);return 0;},nullptr,0,nullptr);
   require(WaitForSingleObject(inputEntered,1000)==WAIT_OBJECT_0,"HUD bake is in flight");
   g_run=false;SetEvent(g_clientUiStopEvent);XhairShutdown();
   require(shutdowns==0&&g_overlayUiThread==thread,"GDI waits for outstanding bake without freeing its resources");
   SetEvent(inputGate);WaitForSingleObject(borrower,1000);require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"owner completes after bake releases");
  }else if(!std::strcmp(mode,"event")||!std::strcmp(mode,"late")){
   g_run=false;SetEvent(g_clientUiStopEvent);require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"UI stop wakes idle GetMessage without Paint");
  }else if(!std::strcmp(mode,"sync")){
   for(int i=0;i<10;++i)OverlayUiPostHudSync();
   require(g_hudLayerSyncPending==1,"one HUD message waits for the owner");
   SetEvent(gate);
   require(WaitForSingleObject(applied,1000)==WAIT_OBJECT_0&&applies==2,"pending HUD updates are coalesced");
   OverlayUiPostSync();
   require(WaitForSingleObject(applied,1000)==WAIT_OBJECT_0&&applies==3,"explicit crosshair update wakes the same owner");
   XhairShutdown();
   require(!OverlayUiHasThread()&&!OverlayUiCanDraw(),"normal shutdown resets owner readiness");
  }else if(!std::strcmp(mode,"timeout")){
   Sleep(20);XhairShutdown();require(shutdowns==0&&g_overlayUiThread==thread,"timeout keeps live thread resources owned");
   require(!OverlayUiStart()&&g_overlayUiThread==thread,"start cannot replace an owner after a join timeout");
   SetEvent(gate);require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"blocked owner finishes after release");
   OverlayUiShutdown();
   require(!OverlayUiHasThread()&&!g_overlayUiThread,"later join reaps the original owner");
  }else XhairShutdown();
  require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0||g_overlayUiThread==nullptr,"UI exits");
  require(shutdowns==unsigned(!std::strcmp(mode,"late")?0:1)&&wrongOwner==0&&g_xhairHwnd==nullptr,"windows/fonts/GDI released safely exactly once");
 }
 std::printf("PASS %s\n",mode);return 0;
}
'''
    vswhere=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/Installer/vswhere.exe'
    vs=subprocess.check_output([str(vswhere),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath'],text=True).strip()
    with tempfile.TemporaryDirectory(prefix='skeeto-thread-stop-') as tmp:
        folder=Path(tmp);(folder/'fixture.cpp').write_text(fixture,encoding='utf-8')
        (folder/'build.bat').write_text('@echo off\ncall "'+vs+'\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\ncl /nologo /O2 /MT /EHsc /std:c++17 /utf-8 /W3 fixture.cpp user32.lib /Fe:fixture.exe\n',encoding='utf-8')
        subprocess.run(['cmd','/c','build.bat'],cwd=folder,check=True)
        for case in sys.argv[1:] or ['owner','event','late','timeout','bake','sync','input-late','input-event','input-race','input-cycle','reload-only','physical-disable']:
            subprocess.run([str(folder/'fixture.exe'),case],check=True,timeout=8)
        if overlay.is_file() and not sys.argv[1:]:
            (folder / "overlay.cpp").write_text(OVERLAY_WINDOW, encoding="utf-8")
            xhair_flag = "/D SKEETO_TEST_XHAIR_WINDOW " if xhair.is_file() else ""
            xhair_source = f'"{xhair}" ' if xhair.is_file() else ""
            (folder / "build-overlay.bat").write_text(
                f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\n'
                f'cl /nologo /MT /EHsc /std:c++17 /utf-8 {msvc_core_include_args()} {xhair_flag}'
                f'overlay.cpp "{render}" {xhair_source}user32.lib gdi32.lib gdiplus.lib /Fe:overlay.exe\n',
                encoding="utf-8",
            )
            subprocess.run(["cmd", "/c", "build-overlay.bat"], cwd=folder, check=True)
            subprocess.run([str(folder / "overlay.exe")], check=True, timeout=8)
            print("PASS overlay window/bitmap lifecycle and presentation retry")
            if xhair.is_file():
                print("PASS crosshair window messages, presentation and lifecycle")

if __name__=='__main__':main()
