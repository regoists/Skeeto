"""Run production UI/input thread functions without loading or changing L4D2.

Real Win32 threads, queues, windows and stop events; GDI/input effects are counted
stubs. This tests ownership and stop races, not game/driver shutdown acceptance.
"""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp
import os, subprocess, tempfile, sys

ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import CLIENT_RUNTIME, locate

CROSSHAIR_WINDOW = r'''
#include <Windows.h>
BOOL WINAPI TestCrosshairUpdate(HWND,HDC,POINT*,SIZE*,HDC,POINT*,COLORREF,BLENDFUNCTION*,DWORD);
BOOL WINAPI TestCrosshairPosition(HWND,HWND,int,int,int,int,UINT);
HBITMAP WINAPI TestCrosshairDib(HDC,const BITMAPINFO*,UINT,VOID**,HANDLE,DWORD);
#define CreateDIBSection TestCrosshairDib
#define UpdateLayeredWindow TestCrosshairUpdate
#define SetWindowPos TestCrosshairPosition
#include "view/skeeto_xhair_window.cpp"
'''

OVERLAY_WINDOW = r'''
#include <Windows.h>
#include "test_support/private_desktop.h"
#include <cassert>
static HWND testForeground, testGame;
static UINT_PTR lastTimer;
static bool refuseTimer;
static UINT_PTR WINAPI TestTimer(HWND window,UINT_PTR id,UINT interval,TIMERPROC proc) {
    assert(!window && !id && interval==5000 && !proc);
    return lastTimer=refuseTimer?0:SetTimer(window,id,interval,proc);
}
static HWND WINAPI TestFindGameWindow(LPCSTR, LPCSTR) { return testGame; }
static int layerUpdates;
static HWND WINAPI TestForegroundWindow() { return testForeground; }
static BOOL WINAPI RejectLayerUpdate(HWND, HDC, POINT*, SIZE*, HDC, POINT*, COLORREF, BLENDFUNCTION*, DWORD) {
    ++layerUpdates;
    return FALSE;
}
#define GetForegroundWindow TestForegroundWindow
#define UpdateLayeredWindow RejectLayerUpdate
#define FindWindowA TestFindGameWindow
#include "bus/skeeto_game_window.cpp"
#undef FindWindowA
#define SetTimer TestTimer
#include "hud/ammo/skeeto_overlay_window.cpp"
#undef SetTimer
#undef GetForegroundWindow
#undef UpdateLayeredWindow
#include "shared/skeeto_runtime.h"

#ifdef SKEETO_TEST_XHAIR_WINDOW
#include "view/skeeto_xhair_window.h"
#include "view/skeeto_xhair_style.h"
#include <gdiplus.h>

static int draws, pushes;
static bool failUpload, failShow, failBitmap;
HBITMAP WINAPI TestCrosshairDib(HDC dc,const BITMAPINFO* info,UINT mode,VOID** bits,HANDLE section,DWORD off) {
    return failBitmap ? nullptr : CreateDIBSection(dc,info,mode,bits,section,off);
}
BOOL WINAPI TestCrosshairUpdate(HWND h,HDC dst,POINT* p,SIZE* size,HDC src,POINT* from,
                                COLORREF key,BLENDFUNCTION* blend,DWORD flags) {
    ++pushes;
    return !failUpload && UpdateLayeredWindow(h,dst,p,size,src,from,key,blend,flags);
}
BOOL WINAPI TestCrosshairPosition(HWND h,HWND after,int x,int y,int w,int height,UINT flags) {
    if (failShow && (flags & SWP_SHOWWINDOW)) return FALSE;
    return SetWindowPos(h,after,x,y,w,height,flags);
}
void XhairDrawing::Draw(Gdiplus::Graphics& graphics, float x, float y) const {
    assert(x == 32.f && y == 32.f);
    graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
    ++draws;
}

static void TestXhairWindow(UINT_PTR hudTimer) {
    // The UI resolves the active game before measuring its client area.
    assert(ResolveGameWindow(GameWindowLookup::Refresh) == testGame);
    XhairEnsureWindow(64);
    const HWND hwnd = XhairWindowHandle();
    assert(hwnd && !IsWindowVisible(hwnd) && !GetWindow(hwnd, GW_OWNER));
    const LONG required = WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_LAYERED;
    assert((GetWindowLongW(hwnd, GWL_EXSTYLE) & required) == required);
    assert(SendMessageW(hwnd, WM_NCHITTEST, 0, 0) == HTTRANSPARENT);
    assert(SendMessageW(hwnd, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);
    SendMessageW(hwnd, WM_LBUTTONDOWN, 0, 0);
    MSG msg{};
    assert(!PeekMessageW(&msg, testGame, WM_LBUTTONDOWN, WM_LBUTTONDOWN, PM_REMOVE));
    SendMessageW(hwnd, WM_LBUTTONUP, 0, 0);
    assert(PeekMessageW(&msg, testGame, WM_LBUTTONUP, WM_LBUTTONUP, PM_REMOVE));
    SendMessageW(hwnd, WM_CLOSE, 0, 0);
    assert(PeekMessageW(&msg, testGame, WM_CLOSE, WM_CLOSE, PM_REMOVE));
    XhairDrawing drawing{{},1080};
    auto present=[&](bool force=false){return XhairWindowPresent(64,{0,0},drawing,force);};
    failUpload=true;
    assert(!present(true) && !IsWindowVisible(hwnd) && pushes==1);
    MSG retry{};
    retry.message=WM_TIMER;
    retry.wParam=hudTimer;
    assert(!XhairWindowConsumeRetry(retry));
    retry.wParam=lastTimer;
    assert(lastTimer && lastTimer!=hudTimer && !HudLayerConsumeRenderRetry(retry));
    retry.hwnd=hwnd;
    assert(!XhairWindowConsumeRetry(retry));
    retry.hwnd=nullptr;
    failUpload=false;
    assert(!present() && !present(true) && draws==1 && pushes==1);
    assert(XhairWindowConsumeRetry(retry) && !XhairWindowConsumeRetry(retry));
    assert(present() && IsWindowVisible(hwnd) && draws==2);
    assert(present() && draws==2);
    ++drawing.height;
    assert(present() && draws==3);
    ++drawing.style.color;
    assert(present() && draws==4);

    failUpload=true;
    assert(!present(true) && !IsWindowVisible(hwnd)); // Never leave the previous frame on screen.
    retry.wParam=lastTimer;
    XhairUiHide();
    assert(!XhairWindowConsumeRetry(retry));
    failUpload=false;
    failShow=true;
    assert(!present() && !IsWindowVisible(hwnd));
    retry.wParam=lastTimer;
    failShow=false;
    assert(XhairWindowConsumeRetry(retry) && present() && IsWindowVisible(hwnd));

    const int uploaded=pushes;
    failBitmap=true;
    assert(!present(true) && pushes==uploaded && !IsWindowVisible(hwnd));
    retry.wParam=lastTimer;
    failBitmap=false;
    assert(XhairWindowConsumeRetry(retry) && present() && IsWindowVisible(hwnd));

    failUpload=refuseTimer=true;
    assert(!present(true) && !lastTimer && !IsWindowVisible(hwnd));
    const int failed=draws;
    failUpload=refuseTimer=false;
    assert(!present(true) && draws==failed);
    XhairUiHide();
    assert(present() && IsWindowVisible(hwnd));

    failUpload=true;
    assert(!present(true));
    retry.wParam=lastTimer;
    XhairUiDestroyWindow("map boundary");
    assert(!IsWindow(hwnd) && !XhairWindowHandle() && !XhairWindowConsumeRetry(retry));
    XhairEnsureWindow(64);
    failUpload=false;
    assert(XhairWindowHandle() && !IsWindowVisible(XhairWindowHandle()) && present());
    failUpload=true;
    assert(!present(true));
    retry.wParam=lastTimer;
    XhairUiDestroyWindow("ui thread exit");
    assert(!XhairWindowHandle() && !XhairWindowConsumeRetry(retry));
    XhairWindowSetParked(true);
    XhairWindowResetAfterJoin();
    assert(!XhairWindowParked());
}
#endif

std::atomic_bool g_run{true};
void Log(const char*, ...) {}

int main() {
    fixture::AttachPrivateDesktop();
    GdiPlusInit();
    assert(GdiPlusReady());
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
    testGame = game;
    assert(ResolveGameWindow(GameWindowLookup::Refresh) == game);
    HudLayerPresent(frame, wantShown, canDraw);
    assert(canDraw && !layerUpdates && !g_ammoArcLayer.hwnd);
    testForeground = game;
    HudLayerPresent(frame, wantShown, canDraw);
    assert(!canDraw && layerUpdates == 1 && g_ammoArcLayer.hwnd && !g_ammoArcLayer.bitmap);
    const UINT_PTR firstRetry = lastTimer;
    assert(firstRetry);
    HudLayerPresent(frame, wantShown, canDraw);
    assert(layerUpdates == 1 && lastTimer == firstRetry);
#ifdef SKEETO_TEST_XHAIR_WINDOW
    TestXhairWindow(firstRetry);
#endif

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
    HudLayerPresent(frame, wantShown, canDraw);
    assert(!canDraw && layerUpdates == 2 && s_hudRetry.Pending());
    HudLayerCancelRenderRetry();
    assert(!s_hudRetry.Pending());
    HudLayerDestroyPresentation();
    assert(!g_ammoArcLayer.hwnd && DestroyWindow(game));
    HudLayerReleaseFont();
    GdiPlusShutdown();
    assert(!GdiPlusReady());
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
#include "test_support/private_desktop.h"
#include <atomic>
#include <mutex>
#include <optional>
#include <cstdio>
#include <cstdlib>
#include <cstring>
std::atomic_bool g_run{true};
static std::atomic_bool g_xhairWantShown{true},g_hudLayerWantShown{true};
static HANDLE gate=nullptr,applied=nullptr,ready=nullptr;
static std::atomic<unsigned> desiredRevision{0},appliedRevision{0};
static std::atomic_bool shownAtApply{false};
static std::atomic<unsigned> applies{0};
bool OverlayUiRunning();
static HWND g_xhairHwnd=nullptr;
static void XhairEngineInvalidate(){}
static bool g_xhairParked=false,g_xhairOsShown=false,g_xhairParkedOffscreen=false;
static std::atomic<unsigned> shutdowns{0},wrongOwner{0},installs{0},unhooks{0},releases{0};
static std::atomic<DWORD> owner{0};
static bool HudLayerConsumeRenderRetry(const MSG& m){return m.message==WM_TIMER&&m.wParam==71;}
static bool XhairWindowConsumeRetry(const MSG& m){return m.message==WM_TIMER&&m.wParam==72;}
static void HudLayerCancelRenderRetry(){if(owner&&GetCurrentThreadId()!=owner)++wrongOwner;}
static void require(bool yes,const char* why){if(!yes){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
void Log(const char*,...){}
#include <objidl.h>
#include <gdiplus.h>
static std::atomic<unsigned> startups{0};
static bool rejectStartup;
namespace Gdiplus {
 static Status FixtureStartup(ULONG_PTR* token,GdiplusStartupInput*,void*){
  ++startups;
  if(rejectStartup)return GenericError;
  owner=GetCurrentThreadId();*token=12345;return Ok;
 }
 static void FixtureShutdown(ULONG_PTR token){
  require(token==12345,"release the successful session");
  ++shutdowns;if(GetCurrentThreadId()!=owner)++wrongOwner;
 }
}
#define GdiplusStartup FixtureStartup
#define GdiplusShutdown FixtureShutdown
#include "platform/skeeto_gdiplus_session.cpp"
#undef GdiplusShutdown
#undef GdiplusStartup
static void OverlayUiApplyHostState(){
 if(!g_run||!OverlayUiRunning()){ SetEvent(ready);return; }
 shownAtApply=g_xhairWantShown.load();appliedRevision=desiredRevision.load();
 if(!g_xhairHwnd)g_xhairHwnd=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,8,8,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 if(++applies>1&&applied)SetEvent(applied);
 SetEvent(ready);
 if(gate)WaitForSingleObject(gate,INFINITE);
}
static void XhairUiDestroyWindow(const char*){if(!g_xhairHwnd)return;if(GetCurrentThreadId()!=owner)++wrongOwner;DestroyWindow(g_xhairHwnd);g_xhairHwnd=nullptr;}
static void HudLayerDestroyPresentation(){if(owner&&GetCurrentThreadId()!=owner)++wrongOwner;}
static void HudLayerMarkUiInactive(){}
struct HudLayerSnapshot;
static void HudLayerPresent(const HudLayerSnapshot&, const std::atomic_bool&, std::atomic_bool&){}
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
static bool rejectRelease = false;
static UINT FakeInput(UINT,const INPUT* in,int){
 bool up=in->type==INPUT_KEYBOARD?(in->ki.dwFlags&KEYEVENTF_KEYUP)!=0:(in->mi.dwFlags&MOUSEEVENTF_LEFTUP)!=0;
 if(up){++releases;if(rejectRelease)return 0;}
 else if(inputGate){SetEvent(inputEntered);WaitForSingleObject(inputGate,INFINITE);}
 return 1;
}
#define SendInput FakeInput
static LRESULT CALLBACK HoldSemiMouseProc(int,WPARAM,LPARAM){return 0;}
static HHOOK FakeHook(int,HOOKPROC,HINSTANCE,DWORD){++installs;return reinterpret_cast<HHOOK>(1);}
static BOOL FakeUnhook(HHOOK){++unhooks;return TRUE;}
#define SetWindowsHookExW FakeHook
#define UnhookWindowsHookEx FakeUnhook
// UI and input threads create their own queues. The process desktop is not inherited.
static HANDLE entering = nullptr, startupGate = nullptr;
static bool waitFault = false;
static HANDLE waitersReady = nullptr;
static std::atomic_uint waiters{0};
static DWORD WINAPI ControlledWait(DWORD n,const HANDLE* h,BOOL all,DWORD ms,DWORD mask) {
    if (waitFault) return WAIT_FAILED;
    static thread_local bool counted = false;
    if(waitersReady&&!counted){
        counted=true;
        if(++waiters==2)SetEvent(waitersReady);
    }
    return MsgWaitForMultipleObjects(n,h,all,ms,mask);
}
#define MsgWaitForMultipleObjects ControlledWait
static BOOL FixturePeek(MSG* msg, HWND window, UINT low, UINT high, UINT flags) {
    static thread_local const bool isolated = [] {
        fixture::AttachPrivateDesktop();
        if (entering) { SetEvent(entering); WaitForSingleObject(startupGate, INFINITE); }
        return true;
    }();
    return PeekMessageW(msg, window, low, high, flags);
}
#define PeekMessageW FixturePeek
static bool failStopEvent = false;
static HANDLE WINAPI CreateStopEvent(LPSECURITY_ATTRIBUTES attrs,BOOL manual,BOOL initial,LPCWSTR name) {
    require(manual&&!initial&&!name,"one private manual-reset stop for all idle owners");
    if(failStopEvent)return nullptr;
    if(entering){SetEvent(entering);WaitForSingleObject(startupGate,INFINITE);}
    return CreateEventW(attrs,manual,initial,name);
}
#define CreateEventW CreateStopEvent
#include "bus/skeeto_ui_worker.cpp"
#undef CreateEventW
static bool rejectThreadCreation = false;
static unsigned attempts = 0;
static HANDLE WINAPI StartUiThread(LPSECURITY_ATTRIBUTES attrs,SIZE_T stack,LPTHREAD_START_ROUTINE entry,
                                   LPVOID context,DWORD flags,LPDWORD id) {
    ++attempts;
    if(rejectThreadCreation)return nullptr;
    return CreateThread(attrs,stack,entry,context,flags,id);
}
#define CreateThread StartUiThread
'''
    fixture += function(source, 'void HoldSemiRequestStop(') + '\n'
    for signature in ('static bool HoldSemiMakeRelease(', 'static bool HoldSemiInjectMouse(', 'static bool HoldSemiInjectReloadKey(', 'void HoldSemiReleaseOwnedInput('):
        fixture += function(source,signature)+'\n'
    if xhair.is_file():
        xhair_source = xhair.read_text(encoding="utf-8-sig")
        fixture += function(xhair_source, "void XhairWindowResetAfterJoin()") + "\n"
    ui_source = ui.read_text(encoding="utf-8-sig")
    fixture += ui_source[ui_source.index("static constexpr UINT WM_OVERLAY_SYNC"):] + "\n#undef CreateThread\n"
    for signature in ('void XhairShutdown() {',
                      'static DWORD WINAPI HoldSemiHookThreadProc(', 'static void HoldSemiEnsureHookThread() {',
                      'void HoldSemiShutdownHookThread() {'):
        fixture += function(source,signature)+'\n'
    fixture += r'''
int main(int argc,char** argv){
 fixture::AttachPrivateDesktop();
 require(argc==2,"case argument");
 const char* mode=argv[1];
 ready=CreateEventW(nullptr,TRUE,FALSE,nullptr);
 failStopEvent=!std::strcmp(mode,"no-stop");
 const bool lateStopEvent=!std::strcmp(mode,"late-stop");
 if(lateStopEvent){
  entering=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  startupGate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  HANDLE creator=CreateThread(nullptr,0,[](void*)->DWORD{ClientUiPrepareStopEvent();return 0;},nullptr,0,nullptr);
  require(WaitForSingleObject(entering,1000)==WAIT_OBJECT_0,"stop event not published yet");
  g_run=false;ClientUiSignalStop();SetEvent(startupGate);
  require(WaitForSingleObject(creator,1000)==WAIT_OBJECT_0,"late event creation finishes");
  CloseHandle(creator);
 }else ClientUiPrepareStopEvent();
 if(failStopEvent||lateStopEvent){
  HoldSemiEnsureHookThread();
  OverlayUiTryStart(100);
  require(!g_holdSemiHookThread&&!attempts&&!g_overlayUiThread,"no owner without wakeable stop or after exit");
  ClientUiSignalStop();
  require(g_clientUiWaitFaults==unsigned(failStopEvent),"count only actual event failure");
 }else if(!std::strcmp(mode,"surface")){
  rejectStartup=true;
  GdiPlusInit();
  { GdiPlusBorrow bake;require(!bake.live&&!GdiPlusReady(),"failed startup denies baking"); }
  OverlayUiShutdown();
  require(startups==1&&!shutdowns&&!attempts,"no window or session after failed Surface startup");
  rejectStartup=false;
  GdiPlusInit();GdiPlusInit();
  { GdiPlusBorrow bake;require(bake.live&&GdiPlusReady()&&startups==2,"reuse the successful retry"); }
  g_run=false;
  { GdiPlusBorrow bake;require(!bake.live&&GdiPlusReady(),"stop denies new bakes before teardown"); }
  XhairShutdown();OverlayUiShutdown();GdiPlusInit();
  require(!attempts&&startups==2&&shutdowns==1&&!wrongOwner&&!GdiPlusReady(),"Surface-only shutdown once, no restart");
 }else if(!std::strcmp(mode,"timer-routing")){
  applied=CreateEventW(nullptr,FALSE,FALSE,nullptr);
  OverlayUiTryStart(100);
  require(WaitForSingleObject(ready,1000)==WAIT_OBJECT_0,"owner ready for render retries");
  g_hudLayerCanDraw=false;
  require(PostThreadMessageW(g_overlayUiTid,WM_TIMER,72,0)&&WaitForSingleObject(applied,1000)==WAIT_OBJECT_0,"crosshair retry dispatch");
  require(!OverlayUiCanDraw()&&applies==2,"crosshair retry cannot resume a suspended HUD");
  require(PostThreadMessageW(g_overlayUiTid,WM_TIMER,71,0)&&WaitForSingleObject(applied,1000)==WAIT_OBJECT_0,"HUD retry dispatch");
  require(OverlayUiCanDraw()&&applies==3,"only the HUD timer reopens its draw gate");
  XhairShutdown();
 }else if(!std::strcmp(mode,"joint-stop")){
  waitersReady=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  HoldSemiEnsureHookThread();
  OverlayUiTryStart(100);
  require(WaitForSingleObject(waitersReady,2000)==WAIT_OBJECT_0,"both owners idle");
  g_run=false;ClientUiSignalStop();
  const HANDLE owners[]={g_overlayUiThread,g_holdSemiHookThread};
  require(WaitForMultipleObjects(2,owners,TRUE,1000)==WAIT_OBJECT_0,"single wake ends both loops without Paint or WM_QUIT");
  XhairShutdown();HoldSemiShutdownHookThread();
  require(!g_overlayUiThread&&!g_holdSemiHookThread&&shutdowns==1&&unhooks==1&&!wrongOwner&&!g_clientUiWaitFaults,"both owners released once");
 }else if(!std::strcmp(mode,"release-fault")){
  HoldSemiInjectMouse(true);HoldSemiInjectReloadKey(true);
  rejectRelease=true;g_run=false;ClientUiSignalStop();HoldSemiReleaseOwnedInput();
  require(g_holdSemiInjectedDown&&g_holdSemiReloadDown&&g_clientUiWaitFaults==2,"rejected releases remain owned and count separately");
  rejectRelease=false;HoldSemiReleaseOwnedInput();HoldSemiReleaseOwnedInput();
  require(!g_holdSemiInjectedDown&&!g_holdSemiReloadDown&&releases==4&&g_clientUiWaitFaults==2,"retry releases only outstanding input");
 }else if(!std::strcmp(mode,"queue-delay") || !std::strcmp(mode,"queue-stop")){
  entering=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  startupGate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  HANDLE caller=CreateThread(nullptr,0,[](void*)->DWORD{
   fixture::AttachPrivateDesktop();
   OverlayUiTryStart(100);
   OverlayUiPostSync();
   return 0;
  },nullptr,0,nullptr);
  require(WaitForSingleObject(entering,1000)==WAIT_OBJECT_0,"owner stalled before queue");
  require(WaitForSingleObject(caller,1000)==WAIT_OBJECT_0,"Paint returns before queue creation");
  CloseHandle(caller);
  HANDLE thread=g_overlayUiThread;
  require(thread&&!OverlayUiHasThread()&&!OverlayUiCanDraw(),"no premature queue or GDI publication");
  for(unsigned revision=1;revision<=6;++revision){
   g_xhairWantShown=(revision%2)!=0;
   desiredRevision=revision;
   OverlayUiTryStart(100+revision);
   OverlayUiPostSync();OverlayUiPostHudSync();
  }
  require(g_overlayUiThread==thread&&!g_hudLayerSyncPending&&!applies,"one starting owner without stranded messages");
  if(!std::strcmp(mode,"queue-stop")){
   g_run=false;ClientUiSignalStop();
   SetEvent(startupGate);XhairShutdown();
   require(!OverlayUiHasThread()&&!OverlayUiRunning()&&!g_overlayUiThread&&!applies,"stop before queue readiness");
  }else{
   SetEvent(startupGate);
   require(WaitForSingleObject(ready,1000)==WAIT_OBJECT_0&&applies==1,"first apply after queue creation");
   require(!shownAtApply&&appliedRevision==6&&OverlayUiHasThread()&&OverlayUiCanDraw(),"newest state before the first frame");
   applied=CreateEventW(nullptr,FALSE,FALSE,nullptr);
   desiredRevision=7;g_xhairWantShown=true;OverlayUiPostSync();
   require(WaitForSingleObject(applied,1000)==WAIT_OBJECT_0&&shownAtApply&&appliedRevision==7,"first live update");
   XhairShutdown();
   require(!wrongOwner&&shutdowns==1&&!g_xhairHwnd,"owner released once after delayed startup");
  }
 }else if(!std::strncmp(mode,"retry-",6)){
  const DWORD failed=!std::strcmp(mode,"retry-zero")?0u-5000u:0xffffff00u;
  rejectThreadCreation=true;
  OverlayUiTryStart(failed);
  require(attempts==1&&!g_overlayUiThread,"OS rejected startup");
  OverlayUiTryStart(failed+1);OverlayUiTryStart(failed+4999u);
  require(attempts==1,"no retry before deadline even when the deadline is zero");
  rejectThreadCreation=false;
  OverlayUiTryStart(failed+(!std::strcmp(mode,"retry-idle")?0x80002000u:5000u));
  require(attempts==2&&WaitForSingleObject(ready,1000)==WAIT_OBJECT_0,"restart on deadline or after long idle");
  XhairShutdown();
 }else if(!std::strncmp(mode,"retiring-",9)){
  // Keep the real thread handle unsignalled after its message loop has exited.
  inputEntered=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  inputGate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  waitFault=true;g_overlayUiRun=true;
  g_overlayUiThread=CreateThread(nullptr,0,[](void*)->DWORD{
   DWORD result=OverlayUiThread(nullptr);
   SetEvent(inputEntered);WaitForSingleObject(inputGate,INFINITE);return result;
  },nullptr,0,nullptr);
  require(WaitForSingleObject(inputEntered,1000)==WAIT_OBJECT_0&&!OverlayUiRunning(),"loop exited before thread");
  HANDLE old=g_overlayUiThread;
  OverlayUiTryStart(101);
  require(!attempts&&g_overlayUiThread==old,"failed owner still holds the thread handle");
  SetEvent(inputGate);
  require(WaitForSingleObject(old,1000)==WAIT_OBJECT_0,"failed owner exits completely");
  waitFault=false;ResetEvent(ready);
  OverlayUiTryStart(5100);
  require(!attempts,"single cooldown still active");
  const bool stop=!std::strcmp(mode,"retiring-stop");
  if(stop){g_run=false;ClientUiSignalStop();}
  OverlayUiTryStart(5101);
  require(attempts==unsigned(!stop),"retry once after one cooldown unless the process is stopping");
  if(!stop)require(WaitForSingleObject(ready,1000)==WAIT_OBJECT_0,"recovered after delayed thread termination");
  XhairShutdown();
  require(!g_overlayUiThread&&!wrongOwner&&shutdowns==unsigned(stop?1:2),"release each owner exactly once");
 }else if(!std::strcmp(mode,"queue-fault")){
  waitFault=true;OverlayUiTryStart(100);
  require(g_overlayUiThread&&WaitForSingleObject(g_overlayUiThread,1000)==WAIT_OBJECT_0,"failed wait exits");
  require(!OverlayUiRunning()&&!OverlayUiHasThread()&&!OverlayUiCanDraw()&&g_clientUiWaitFaults==1,"withdraw stale owner");
  waitFault=false;
  OverlayUiTryStart(101);
  require(!g_overlayUiThread&&attempts==1,"reap failed owner and back off");
  ResetEvent(ready);
  OverlayUiTryStart(5100);
  require(!g_overlayUiThread,"no retry while cooling down");
  OverlayUiTryStart(5101);
  require(WaitForSingleObject(ready,1000)==WAIT_OBJECT_0&&OverlayUiHasThread(),"replacement owns a live queue");
  XhairShutdown();
  require(!wrongOwner&&shutdowns==2,"failed and recovered sessions released once");
 }else if(!std::strcmp(mode,"start-busy")){
  const std::lock_guard<std::mutex> busy(g_overlayUiLifecycle);
  HANDLE caller=CreateThread(nullptr,0,[](void*)->DWORD{
   OverlayUiTryStart(100);return 0;
  },nullptr,0,nullptr);
  require(WaitForSingleObject(caller,1000)==WAIT_OBJECT_0&&!g_overlayUiThread,"Paint never waits for a lifecycle owner");
  CloseHandle(caller);
 }else if(!std::strcmp(mode,"reload-only")){
  HoldSemiInjectReloadKey(true);g_run=false;ClientUiSignalStop();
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
   g_run=false;ClientUiSignalStop();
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
   g_run=false;ClientUiSignalStop();
   OverlayUiTryStart(100);
   require(!attempts&&!OverlayUiHasThread(),"stopped client rejects new UI owner");
   g_overlayUiRun=true;
   g_overlayUiThread=CreateThread(nullptr,0,OverlayUiThread,nullptr,0,nullptr);
  }else{
   OverlayUiTryStart(100);
   require(g_overlayUiThread&&attempts==1,"production startup creates UI owner");
  }
  HANDLE thread=g_overlayUiThread;
  require(thread&&WaitForSingleObject(ready,1000)==WAIT_OBJECT_0,"UI ready");
  HANDLE borrower=nullptr;
  if(!std::strcmp(mode,"bake")){
   inputEntered=CreateEventW(nullptr,TRUE,FALSE,nullptr);inputGate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
   borrower=CreateThread(nullptr,0,[](void*)->DWORD{GdiPlusBorrow borrow;require(borrow.live,"live HUD bake borrows session");SetEvent(inputEntered);WaitForSingleObject(inputGate,INFINITE);return 0;},nullptr,0,nullptr);
   require(WaitForSingleObject(inputEntered,1000)==WAIT_OBJECT_0,"HUD bake is in flight");
   g_run=false;ClientUiSignalStop();XhairShutdown();
   require(shutdowns==0&&g_overlayUiThread==thread,"GDI waits for outstanding bake without freeing its resources");
   SetEvent(inputGate);WaitForSingleObject(borrower,1000);require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"owner completes after bake releases");
  }else if(!std::strcmp(mode,"event")||!std::strcmp(mode,"late")){
   g_run=false;ClientUiSignalStop();require(WaitForSingleObject(thread,1000)==WAIT_OBJECT_0,"UI stop wakes idle GetMessage without Paint");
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
   OverlayUiTryStart(101);
   require(attempts==1&&g_overlayUiThread==thread,"start cannot replace an owner after a join timeout");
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
    with tempfile.TemporaryDirectory(prefix='skeeto-thread-stop-') as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        compile_cpp([cpp], folder / "fixture.exe", flags=("/O2", "/MT", *CPP17, "/W3"),
                    includes=[CORE, ROOT / "tools"], libs=["user32.lib"])
        for case in sys.argv[1:] or ['no-stop','late-stop','joint-stop','release-fault','surface','timer-routing',
                                   'queue-delay','queue-stop','queue-fault','start-busy',
                                   'retiring-retry','retiring-stop','retry-wrap','retry-zero','retry-idle',
                                   'owner','event','late','timeout','bake','sync','input-late','input-event','input-race','input-cycle','reload-only','physical-disable']:
            subprocess.run([str(folder/'fixture.exe'),case],check=True,timeout=8)
        if overlay.is_file() and not sys.argv[1:]:
            cpp = write_cpp(folder / "overlay.cpp", OVERLAY_WINDOW)
            extra_flags = ("/DSKEETO_TEST_XHAIR_WINDOW",) if xhair.is_file() else ()
            models = [write_cpp(folder / "xhair.cpp", CROSSHAIR_WINDOW)] if xhair.is_file() else []
            compile_cpp([cpp, render, locate("skeeto_gdiplus_session.cpp"), *models], folder / "overlay.exe",
                        flags=("/MT", *CPP17, *extra_flags), includes=[CORE, ROOT / "tools"],
                        libs=["user32.lib", "gdi32.lib", "gdiplus.lib"])
            subprocess.run([str(folder / "overlay.exe")], check=True, timeout=8)
            print("PASS overlay window/bitmap lifecycle and presentation retry")
            if xhair.is_file():
                print("PASS crosshair window messages, presentation and lifecycle")

if __name__=='__main__':main()
