// Exercise the production homepage requests and full BeforePaint with a fake native panel.
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "ui_main/skeeto_mainui_paint.h"

static DWORD clockMs = 1000;
static bool foregroundWindow = true, consoleOpen = false, connected = false, loading = false;
static bool inGame, textActive;
static bool engine = true, enabled = true, visible = true, surface = true, visibleHome = true;
static bool keys[256]{}, editing = false;
static int begins, aborts, closes, activates, quits, saves, immediate, backs;
static const char* argument;
static DWORD g_mainUiSearchAt, g_mainUiPopupAt;
static unsigned g_mainUiHome = 1, g_mainUiIdentity = 2, g_mainUiParent = 3, g_mainUiSearchRoot;
static unsigned s_browserPanel, g_mainUiPaintCount, g_mainUiHideCount;
static int g_mainUiSw = 800, g_mainUiSh = 600, g_mainUiPaintMode, g_mainUiSearchVisited, g_mainUiSearchHits;
static int g_mainUiPanel, g_mainUiFlyout, g_mainUiPressed, g_mainUiNotice;
static bool g_optMainMenuUi = true, g_mainUiOwned, g_mainUiDraw, g_mainUiNative;
static bool g_mainUiInputSeed, g_mainUiFault, g_mainUiModal, typing;
static bool g_mainUiConnected, g_mainUiInGame, g_mainUiLoading, g_mainUiServerHandoff;
static bool g_hvPanelFaulted, g_menuVisible, g_menuParked;
static std::atomic_bool g_run{true};
static std::atomic_bool g_ready{true};
static constexpr int kPaintUiPanels = 1;
static const HWND g_game = reinterpret_cast<HWND>(1);
#define GetTickCount() (::clockMs)
#define GetForegroundWindow() (foregroundWindow ? g_game : 0)
#define GetModuleHandleA(name) nullptr
#define GetAsyncKeyState(key) (keys[key] ? 0x8000 : 0)
#define g_engine (::engine)
#include "shared/skeeto_ui_keys.h"
static UiMenuKeys g_mainUiKeys;
static int g_mainUiPlaybackDragId = -1;
static bool MainUiBindShortcut(int, int) { assert(false); return false; }
static HWND ResolveGameWindow() { return g_game; }
static bool EngConnected() { return connected; }
static bool EngInGame() { return inGame; }
static bool EngDrawingLoading() { return loading; }
static bool EngGameUiVisible() { return visible; }
static bool SkeetoFeaturesOn() { return enabled; }
static bool BackgroundConsoleOpen() { return consoleOpen; }
static void EngClientCmdUnrestricted(const char* command) {
    if (!strcmp(command, "gameui_activate"))
        ++activates;
    else {
        assert(!strcmp(command, "quit"));
        ++quits;
    }
}
static int CmdArgC(int*) { return argument ? 2 : 1; }
static const char* CmdArg(int*, int) { return argument; }
static const char *g_mainUiModalName = "", *g_mainUiGate = "", *g_mainUiLastGate = "", *g_mainUiModalClass = "",
                  *g_mainUiLastCommand = "";
static int g_mainUiPopupTotal, g_mainUiPopupChecked, g_mainUiModalChildren, g_mainUiBackdrop;
static unsigned g_mainUiDrawCount;
static bool g_mainUiModalKeyboard, g_mainUiModalMouse, g_optBackgroundEngine, g_backgroundWasMenuActive,
    g_backgroundGameUiHooked;
static int echoes;
static void MainUiFailureStatus(char*, size_t) {}
static void ConEcho(const char*) { ++echoes; }
static int preferenceEvents;
static void RuntimeEvent(const char* module, const char* event) {
    if (!strcmp(module, "MainUI") && !strncmp(event, "setting=", 8)) {
        assert(!strcmp(event, g_optMainMenuUi ? "setting=enabled" : "setting=disabled"));
        ++preferenceEvents;
    }
}
static bool DebugLogWanted() { return false; }
static void MainUiSettingsChanged() { ++saves; assert(saves == preferenceEvents); }
static void MainUiConfigRequestImmediateSave() { ++immediate; }
static bool MainUiEditorActive() { return editing; }
static bool MainUiEditorTextActive() { return textActive; }
static int NativeAddonsLoadState() {
    assert(false);
    return -1;
}
static void MainUiEditorAbort() {
    editing = false;
    ++aborts;
}
static void MainUiEditorBegin() {
    editing = true;
    ++begins;
}
static void MainUiEditorBack() {
    editing = false;
    ++backs;
}
static int suspends;
static void MainUiEditorSuspendInput() { ++suspends; }
// Fixed shortcuts must not query or update the player's key bindings.
static const char* EngLookupBinding(const char*) { assert(false); return nullptr; }
static int SourceBindingVirtualKey(const char*) { assert(false); return 0; }
static void MainUiFriendsStop() {}
static void MenuDiscoveryPump() {}
static void MenuForceClose() { ++closes; }
static void MenuParkInput() { g_menuParked = true; }
static bool MenuEnsureSurf() { return surface; }
static bool HudVguiReady() { return true; }
static bool SurfEnsureDrawingFns() { return true; }
static bool SurfGetScreenSize(int* w, int* h) {
    *w = 800;
    *h = 600;
    return true;
}
static void HudVguiSetVisible(unsigned, bool flag) { visibleHome = flag; }
static bool HudVguiIsVisible(unsigned) { return visibleHome; }
static void HudVguiGetPos(unsigned, int*, int*) {}
static void HudVguiGetSize(unsigned, int*, int*) {}
static int HudVguiEnginePanel(int) { return 1; }
static unsigned HudVguiPanelIdentity(unsigned) { return 2; }
static unsigned HudVguiParent(unsigned) { return 3; }
static void MainUiFindHome(int, int, int*, unsigned* found, int* hits) {
    *found = 1;
    *hits = 1;
}
static void BackgroundLocateGameUiPaint(void*, void***, uintptr_t*) {}
static bool MainUiScanPopups() { return true; }
static bool MainUiMouse(int*, int*) { return false; }
static bool MainUiOpenNative(const char*) {
    assert(false);
    return false;
}
void MainUiGate(const char*) {}
bool MainUiHomeMatches() { return true; }
bool MainUiEnsureFonts() { return true; }
namespace skedit {
bool Active() { return typing; }
} // namespace skedit
namespace skmacro {
bool EditorWanted() { return false; }
void SuspendEditorInput(bool = false) {}
} // namespace skmacro

#include "home_driver.inc"

static void Home(const char* arg) {
    argument = arg;
    SkCmd_MainMenuUi(nullptr);
}
static void Background(const char* arg) {
    argument = arg;
    SkCmd_MainMenuBackground(nullptr);
}
static void Frame() {
    clockMs += 100;
    MainUiBeforePaint(kPaintUiPanels);
}

int main() {
    g_mainUiPressed = g_mainUiPlaybackDragId = 929;
    g_mainUiKeys.click.held = true;
    g_mainUiInputSeed = false;
    Frame(); // The mouse was released on the first binding refresh.
    assert(g_mainUiInputSeed && g_mainUiPressed == 929);
    UiMenuKeys sample;
    assert(!MainUiPollActionKeys(sample));
    assert(!g_mainUiInputSeed && g_mainUiPressed == -1 && g_mainUiPlaybackDragId == -1);
    assert(MainUiPollActionKeys(sample) && !sample.click.released && !sample.click.pressed);

    // Refreshing while still held preserves the drag and its eventual release.
    keys[VK_LBUTTON] = true;
    assert(MainUiPollActionKeys(sample) && sample.click.pressed);
    g_mainUiKeys = sample;
    g_mainUiPressed = g_mainUiPlaybackDragId = 929;
    MainUiInterruptInput(MainUiInputPause::ReseedKeys);
    assert(!MainUiPollActionKeys(sample));
    assert(g_mainUiPressed == 929 && g_mainUiPlaybackDragId == 929);
    keys[VK_LBUTTON] = false;
    assert(MainUiPollActionKeys(sample) && sample.click.released);
    g_mainUiKeys = sample;
    MainUiPlaybackCancelDrag();
    g_mainUiPressed = -1;
    assert(g_mainUiOwned && g_mainUiInputReady && !g_mainUiUnderlay);
    Home("status");
    assert(echoes == 6 && saves == 0);
    Home("invalid");
    Background("invalid");
    Frame();
    assert(saves == 0 && g_mainUiInputReady && !editing);
    // A requested edit waits until the console and native modal both yield input.
    consoleOpen = true;
    Home("edit");
    Frame();
    assert(!begins && !g_mainUiInputReady && g_mainUiUnderlay && saves == 1);
    consoleOpen = false;
    g_mainUiModal = true;
    Frame();
    assert(!begins && !g_mainUiInputReady);
    g_mainUiModal = false;
    Frame();
    Frame();
    assert(begins == 1 && editing);
    MainUiShortcutRequest(2);
    Frame();
    assert(!editing && backs == 1);
    // Losing focus temporarily preserves the request but cancels a held click.
    foregroundWindow = false;
    Home("edit");
    g_mainUiInputSeed = false;
    g_mainUiPressed = 208;
    const int beforeSuspend = suspends;
    Frame();
    assert(suspends == beforeSuspend + 1 && g_mainUiInputSeed && g_mainUiPressed == -1);
    assert(!editing && !g_mainUiInputReady);
    foregroundWindow = true;
    Frame();
    assert(begins == 2 && editing);
    Home("native");
    Frame();
    assert(g_mainUiNative && !g_mainUiOwned && !editing && aborts == 1);
    Home("home");
    Frame();
    // A consumed edit waiting for visibility must not survive an explicit Home.
    consoleOpen = true;
    Home("edit");
    Frame();
    Home("home");
    Frame();
    consoleOpen = false;
    Frame();
    assert(begins == 2 && !editing);
    // The engine can leave the homepage before the next foreground frame.
    foregroundWindow = false;
    Home("edit");
    Frame();
    connected = true;
    Frame();
    assert(!g_mainUiMenuContext && !g_mainUiOwned);
    connected = false;
    foregroundWindow = true;
    Frame();
    assert(begins == 2 && !editing);
    // Background mode must cancel a deferred edit, close the menu and restore on Escape.
    consoleOpen = true;
    Home("edit");
    Frame();
    Background("1");
    Frame();
    consoleOpen = false;
    Frame();
    assert(!editing && begins == 2 && !g_mainUiInputReady);
    keys[VK_ESCAPE] = true;
    Frame();
    Frame();
    keys[VK_ESCAPE] = false;
    Frame();
    assert(!editing && activates == 1 && g_mainUiInputReady);
    Background("1");
    MainUiBeforePaint(0);
    assert(!g_mainUiInputReady);
    Frame();
    Home("home");
    Frame();
    assert(g_mainUiInputReady);
    // Last user intent wins even when a background request has not reached Paint.
    Background("1");
    Home("edit");
    Frame();
    assert(editing && begins == 3 && g_mainUiInputReady);
    Background("1");
    Frame();
    assert(!editing && !g_mainUiInputReady);
    Background("0");
    Frame();
    assert(g_mainUiInputReady);
    Home("0");
    Frame();
    assert(!g_mainUiInputReady && !g_optMainMenuUi);
    Background("1");
    Frame();
    assert(!g_optMainMenuUi && !g_mainUiInputReady);
    keys[VK_ESCAPE] = true;
    Frame();
    Frame();
    keys[VK_ESCAPE] = false;
    assert(!g_optMainMenuUi && !g_mainUiOwned && activates == 2);
    Home("home");
    Frame();
    assert(g_mainUiInputReady && !g_mainUiNative);

    // Preserve all shortcut gates and the 80 ms repeat filter.
    connected = true;
    MainUiShortcutRequest(2);
    connected = false;
    inGame = true;
    MainUiShortcutRequest(2);
    inGame = false;
    loading = true;
    MainUiShortcutRequest(2);
    loading = false;
    textActive = true;
    MainUiShortcutRequest(2);
    textActive = false;
    MainUiApplyShortcutProfile(true, false);
    assert(MainUiStartKeyCapture(0));
    MainUiShortcutRequest(2);
    MainUiApplyShortcutProfile(true, true);
    Frame();
    assert(!editing && begins == 3);
    MainUiShortcutRequest(2);
    MainUiShortcutRequest(0);
    Frame();
    assert(editing && begins == 4 && !g_mainUiNative);
    MainUiShortcutRequest(2);
    Frame();
    assert(!editing && backs == 2);

    // A held Escape on entry is not an instruction to leave the background.
    keys[VK_ESCAPE] = true;
    MainUiShowBackground();
    Frame();
    Frame();
    assert(activates == 2 && !g_mainUiInputReady);
    keys[VK_ESCAPE] = false;
    Frame();
    keys[VK_ESCAPE] = true;
    Frame();
    keys[VK_ESCAPE] = false;
    assert(g_mainUiInputReady && activates == 3);
    Background("1");
    Frame();
    keys[VK_SHIFT] = keys[VK_TAB] = true;
    Frame();
    keys[VK_SHIFT] = keys[VK_TAB] = false;
    assert(g_mainUiNative && !g_mainUiInputReady && !g_mainUiOwned);
    Home("home");
    Frame();

    // A hidden native parent or a missing drawing interface can recover.
    visible = false;
    Home("edit");
    Frame();
    assert(!editing && !g_mainUiInputReady);
    visible = true;
    surface = false;
    Frame();
    assert(!editing);
    surface = true;
    Frame();
    assert(editing && begins == 5);
    Home("native");
    Frame();
    Home("home");
    Frame();

    // Quit drops an older pending edit and closes the input gate immediately.
    consoleOpen = true;
    Home("edit");
    Frame();
    consoleOpen = false;
    g_mainUiPressed = 5;
    g_mainUiInputSeed = false;
    MainUiRequestQuit();
    assert(!g_mainUiInputSeed && g_mainUiPressed == -1);
    assert(!g_mainUiInputReady && immediate == 1 && quits == 1);
    clockMs += 2899;
    Frame();
    assert(!g_mainUiInputReady && !editing);
    ++clockMs;
    MainUiBeforePaint(kPaintUiPanels);
    assert(g_mainUiInputSeed && g_mainUiInputReady && !editing && begins == 5);
    // A new command is valid even after the engine rejected an earlier quit.
    Home("edit");
    Frame();
    assert(editing && begins == 6);
    Home("native");
    Frame();
    assert(!editing && !g_mainUiOwned);
    Home("home");
    Frame();
    Home("0");
    Frame();

    // No active session to cancel. Startup may receive the command before the
    // engine is available. Early Paint can display home but cannot accept input.
    engine = false;
    Home("edit");
    MainUiBeforePaint(kPaintUiPanels, true);
    assert(!editing && !g_mainUiInputReady);
    engine = true;
    MainUiBeforePaint(kPaintUiPanels, true);
    MainUiBeforePaint(kPaintUiPanels, true);
    assert(!editing && !g_mainUiInputReady);
    MainUiBeforePaint(0);
    assert(!editing);
    Frame();
    Frame();
    assert(editing && begins == 7 && g_mainUiInputReady);
    Home("native");
    Frame();
    Home("home");
    Frame();

    // Expired requests cannot leak across loading or a policy change.
    foregroundWindow = false;
    Home("edit");
    Frame();
    loading = true;
    Frame();
    loading = false;
    foregroundWindow = true;
    Frame();
    assert(!editing && begins == 7);
    consoleOpen = true;
    Home("edit");
    Frame();
    enabled = false;
    Frame();
    consoleOpen = false;
    enabled = true;
    Frame();
    assert(!editing && begins == 7);

    // Focus loss and typing seed the held keys. A blocked edge must not replay.
    MainUiShowHome();
    Frame();
    assert(!g_mainUiNative && g_mainUiInputReady);
    for (bool* block : {&consoleOpen, &typing}) {
        *block = true;
        keys[VK_F3] = true;
        Frame();
        *block = false;
        Frame();
        assert(!g_mainUiNative);
        keys[VK_F3] = false;
        Frame();
    }
    foregroundWindow = false;
    keys[VK_F3] = true;
    Frame();
    foregroundWindow = true;
    Frame();
    assert(!g_mainUiNative);
    keys[VK_F3] = false;
    Frame();

    // The 80 ms repeat gate gives a simultaneous press to the native shortcut.
    keys[VK_F3] = keys[VK_F4] = true;
    Frame();
    assert(g_mainUiNative);
    keys[VK_F3] = false;
    Frame();
    assert(g_mainUiNative);
    keys[VK_F4] = false;
    Frame();
    keys[VK_F4] = true;
    Frame();
    assert(!g_mainUiNative && g_mainUiInputReady);
    keys[VK_F4] = false;
    keys[VK_F5] = true;
    Frame();
    assert(editing);
    Frame();
    assert(editing);
    keys[VK_F5] = false;
    Frame();
    keys[VK_F5] = true;
    Frame();
    assert(!editing);
}
