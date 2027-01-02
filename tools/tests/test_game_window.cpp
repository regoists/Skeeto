// Only the Win32 boundary is synthetic. No desktop, game or graphics device.
#include "bus/skeeto_game_window.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>

static HWND const a = HWND(1), b = HWND(2), child = HWND(3), dialog = HWND(4);
static HWND candidate, invalid, foreground, focus, capture;
static int searches, validations, queries, guiQueries;
static bool guiReady = true, haveThread = true;
static DWORD wall = 100, g_focusLeftAt;
static std::atomic_bool g_paintInGame{true};
static int left, restored;

static HWND FindValve(const char* name, const char* title) {
    assert(!strcmp(name,"Valve001") && !title);
    ++searches;
    return candidate;
}
static BOOL Valid(HWND w) { ++validations; return w && w != invalid; }
static DWORD Thread(HWND w, DWORD*) { assert(w == a); ++queries; return haveThread ? 10 : 0; }
static BOOL Gui(DWORD tid, GUITHREADINFO* info) {
    assert(tid == 10 && info->cbSize == sizeof(*info));
    ++guiQueries;
    info->hwndFocus = focus;
    info->hwndCapture = capture;
    info->flags = 99;
    return guiReady;
}
static void Log(const char* message, ...) {
    if (strstr(message, "input-focus left")) ++left;
    else { assert(strstr(message, "input-focus restore")); ++restored; }
}

#define FindWindowA FindValve
#define IsWindow Valid
#define GetForegroundWindow() foreground
#define GetWindowThreadProcessId Thread
#define GetGUIThreadInfo Gui
#define IsChild(parent, w) ((parent) == a && (w) == child)
#define GetTickCount() wall
#include "bus/skeeto_game_window.cpp"

static HWND Cached() { return ResolveGameWindow(GameWindowLookup::Published); }
static void Budget(int finds, int checks) {
    assert(searches == finds && validations == checks);
    searches = validations = 0;
}
static void ReplaceFromPaint(HWND replacement) {
    std::thread([=] {
        candidate = replacement;
        assert(ResolveGameWindow(GameWindowLookup::Refresh) == replacement);
    }).join();
}

static bool ready;
static HWND converted, measured, posted;
static int g_mainUiSw = 1280, g_mainUiSh = 720;
static HWND XhairWindowHandle() { return dialog; }
static bool XhairGdiplusReady() { return ready; }
static int XhairWantWin() { return 64; }
static int XhairStyleSig() { return 1; }
static void XhairDrawAll() {}
static bool XhairWindowPresent(int width, POINT pt, int sig, bool force, void(*)()) {
    assert(width == 64 && pt.x == 288 && pt.y == 148 && sig && force);
    return true;
}
static BOOL ClientRect(HWND w, RECT* rect) {
    measured = w;
    *rect = RECT{0, 0, 640, 360};
    return TRUE;
}
static BOOL Convert(HWND w, POINT* point) {
    converted = w;
    *point = POINT{25, 30};
    ReplaceFromPaint(b);
    return TRUE;
}
#define GetClientRect ClientRect
#define ClientToScreen(w, p) (converted = (w))
#define GetCursorPos(p) TRUE
#define ScreenToClient Convert
#define PostMessageW(w, msg, wp, lp) (posted = (w))
#include "consumers.inc"

static void FocusChanges() {
    foreground = a;
    focus = child;
    capture = dialog;
    InputFocusTick();
    ++wall;
    InputFocusTick(); // No second sample inside the 100 ms throttle.
    assert(queries == 1 && guiQueries == 1 && !left && !restored);
    Budget(0, 1);
    focus = dialog;
    wall += 100;
    InputFocusTick();
    assert(left == 1 && !restored);
    guiReady = false;
    wall += 100;
    InputFocusTick(); // A failed GUI query must not expose partial outputs.
    assert(restored == 1);
    GameInputFocus sample = InputFocusSample(a);
    assert(!sample.available && !sample.focus && !sample.capture && !sample.flags);
    guiReady = true;
    sample = InputFocusSample(a);
    assert(sample.available && sample.focus == dialog && sample.capture == dialog && sample.flags == 99);
    haveThread = false;
    assert(!InputFocusSample(a).available && !InputFocusSample(nullptr).available);
    assert(queries == 6 && guiQueries == 5);
    Budget(0, 2);
}

int main() {
    HWND game;
    assert(PollGameWindow(game) && !game && !Cached());
    Budget(1, 0);
    candidate = invalid = a;
    assert(PollGameWindow(game) && !game); // Failed discovery does not arm shutdown.
    Budget(1, 1);
    invalid = nullptr;
    assert(ResolveGameWindow(GameWindowLookup::IfMissing) == a && Cached() == a);
    assert(PollGameWindow(game) && game == a);
    Budget(1, 2);
    FocusChanges();

    candidate = b;
    invalid = a;
    assert(ResolveGameWindow(GameWindowLookup::IfMissing) == a);
    XhairForwardToGame(WM_CLOSE, 0, 0);
    assert(!posted);
    assert(ResolveGameWindow(GameWindowLookup::Probe) == b && Cached() == a);
    Budget(1, 3);
    assert(!XhairPushLayer(true)); // GDI unavailable, no discovery.
    Budget(0, 0);
    ready = true;
    assert(XhairPushLayer(true) && converted == b && measured == b && Cached() == b);
    Budget(1, 1);

    invalid = nullptr;
    candidate = a;
    assert(ResolveGameWindow() == b); // Do not switch a valid cached window.
    assert(ResolveGameWindow(GameWindowLookup::Refresh) == a);
    Budget(1, 2);
    int x, y;
    assert(MainUiMouse(&x, &y) && x == 50 && y == 60);
    assert(converted == a && measured == a && Cached() == b);
    XhairForwardToGame(WM_CLOSE, 0, 0);
    assert(posted == b);
    Budget(1, 2);

    candidate = a;
    invalid = b;
    {
        OverlayGameWindow frame;
        assert(frame.observed == b && frame.ForPresent() == a);
        assert(Cached() == b && frame.ForPresent() == a);
    }
    assert(Cached() == a);
    Budget(1, 3);
    {
        OverlayGameWindow frame;
        invalid = a;
        candidate = nullptr;
        assert(!frame.ForPresent() && Cached() == a);
        ReplaceFromPaint(b);
    }
    assert(Cached() == b); // Delayed overlay cannot clear Paint's replacement.
    Budget(2, 2);

    invalid = b;
    candidate = a;
    assert(PollGameWindow(game) && game == a && Cached() == a);
    invalid = a;
    candidate = nullptr;
    assert(!PollGameWindow(game) && !game && Cached() == a);
    assert(!ResolveGameWindow() && !Cached());
    Budget(3, 4);
    puts("PASS game window discovery, shutdown, focus, GDI, per-frame HWND and overlay handoff");
}
