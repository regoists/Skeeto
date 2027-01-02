// Exercise the production homepage requests and full BeforePaint with a fake native panel.
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "ui_main/skeeto_mainui_native.h"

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
static HMODULE module = reinterpret_cast<HMODULE>(1);
#define GetModuleHandleA(name) (::module)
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
static const char *g_mainUiModalName = "", *g_mainUiGate = "", *g_mainUiLastGate = "", *g_mainUiModalClass = "";
static char g_mainUiLastCommand[64]{};
static MainUiActionSource actionSource;
const MainUiActionSource& g_mainUiActionSource = actionSource;
static int g_mainUiPopupTotal, g_mainUiPopupChecked, g_mainUiModalChildren, g_mainUiBackdrop;
static unsigned g_mainUiDrawCount;
static bool g_mainUiModalKeyboard, g_mainUiModalMouse, g_optBackgroundEngine, g_backgroundWasMenuActive,
    g_backgroundGameUiHooked;
static int echoes;
void MainUiTraceAction(const char*, int, int, int) {}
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
static bool childVisible;
static int stockShows, browserPolls;
static unsigned HudVguiChild(unsigned parent, int index) { return parent ? 2 + index : 0; }
static void HudVguiSetVisible(unsigned, bool flag) {
    if (flag) ++stockShows;
    visibleHome = flag;
}
static bool HudVguiIsVisible(unsigned id) { return id == 1 ? visibleHome : childVisible; }
static void HudVguiGetPos(unsigned, int* x, int* y) { *x = *y = 100; ++browserPolls; }
static void HudVguiGetSize(unsigned, int* w, int* h) { *w = *h = 300; }
static int HudVguiEnginePanel(int) { return 1; }
static unsigned HudVguiPanelIdentity(unsigned) { return 2; }
static unsigned HudVguiParent(unsigned) { return 3; }
static void MainUiFindHome(int, int, int*, unsigned* found, int* hits) {
    *found = 1;
    *hits = 1;
}
static void BackgroundLocateGameUiPaint(void*, void***, uintptr_t*) {}
static bool browser, scanOk = true, homeMatches = true, panelMissing, commandFault;
static unsigned liveBrowser = 7;
static int cursor = 20, commands, scans;
static bool MainUiScanPopups() {
    ++scans;
    if (browser) {
        s_browserPanel = liveBrowser;
        g_mainUiModal = liveBrowser != 0;
    }
    return scanOk;
}
static bool MainUiMouse(int* x, int* y) { *x = cursor; *y = 200; return true; }
void MainUiGate(const char* gate) { g_mainUiGate = gate; }
bool MainUiHomeMatches() { return homeMatches; }

// Native entry points are local fakes. No game modules or real panels.
static int panel, ui;
static void* g_ipanel = &ui;
static void* __fastcall GetHomePanel(void* self, void*, unsigned id, const char* name) {
    assert(self == g_ipanel && id == g_mainUiHome && !strcmp(name, "GameUI"));
    return panelMissing ? nullptr : &panel;
}
static void __fastcall OnHomeCommand(void* self, void*, const char* command) {
    assert(self == &panel && !strcmp(command, g_mainUiLastCommand));
    assert(!g_mainUiNative && g_mainUiFlyout == -1);
    ++commands;
    if (commandFault) RaiseException(0xE0000001, 0, 0, nullptr);
}
static uintptr_t FindPat(const char*, const char*) { return uintptr_t(OnHomeCommand); }
static bool IsExec(void*) { return true; }
static void* VGet(void* self, int index) {
    if (self == g_ipanel && index == 55) return reinterpret_cast<void*>(GetHomePanel);
    assert(self == &panel && index == 96);
    return reinterpret_cast<void*>(OnHomeCommand);
}
struct MainUiLobbyNativeApi;
static bool MainUiLobbyNativeBind(MainUiLobbyNativeApi*);
static bool MainUiLobbySettingsText(const char* parameter, char*, size_t) { return parameter && *parameter; }
static bool IfaceAlive(void* self) { return self == &ui; }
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

static int lobbyStep;
enum class Lobby { Success, Missing, ParseFailed, Rejected, Fault };
static Lobby lobby;
static void* LobbyBase() {
    assert(lobbyStep++ == 0);
    if (lobby == Lobby::Fault) RaiseException(0xE0000002, 0, 0, nullptr);
    return &ui;
}
static void* LobbyParse(const char*, const char*, const char**) {
    assert(lobbyStep++ == 1);
    return lobby == Lobby::ParseFailed ? nullptr : &panel;
}
static void __fastcall LobbyClose(void* self, void*, int flag) {
    assert(lobbyStep++ == 2 && self == &ui && !flag);
    assert(visibleHome && !g_mainUiOwned && !g_mainUiInputReady);
}
static void* __fastcall LobbyOpen(void* self, void*, const int* window, void*, bool active, void* data) {
    assert(lobbyStep++ == 3 && self == &ui && *window == 11 && active && data == &panel);
    return lobby == Lobby::Rejected ? nullptr : &panel;
}
static void __fastcall LobbyDestroy(void* data, void*) { assert(lobbyStep++ == 4 && data == &panel); }
static bool MainUiLobbyNativeBind(MainUiLobbyNativeApi* api) {
    api->base = LobbyBase;
    api->parse = LobbyParse;
    api->close = reinterpret_cast<decltype(api->close)>(LobbyClose);
    api->open = reinterpret_cast<decltype(api->open)>(LobbyOpen);
    api->destroy = reinterpret_cast<decltype(api->destroy)>(LobbyDestroy);
    return lobby != Lobby::Missing;
}

static void CheckNativeDialogs() {
    assert(g_mainUiOwned && g_mainUiInputReady);
    assert(!MainUiPopupOwnsInput(1, false, false, 3));
    assert(MainUiPopupOwnsInput(1, true, false, 0) && MainUiPopupOwnsInput(1, false, true, 0));
    assert(MainUiPopupOwnsInput(1, false, false, 33) && MainUiPopupOwnsInput(0, false, false, 1));
    childVisible = true;
    assert(MainUiPopupOwnsInput(1, false, false, 1));
    childVisible = false;
    g_hvPanelFaulted = true;
    assert(MainUiPopupOwnsInput(1, false, false, 1));
    g_hvPanelFaulted = false;

    g_mainUiPressed = 209;
    g_mainUiInputSeed = false;
    MainUiExpectPopup(MainUiPopupSource::CustomCommand);
    assert(g_mainUiInputSeed && g_mainUiPressed == -1 && !g_mainUiPopupAt && g_mainUiOwned);
    Frame();
    actionSource = {1, -1};
    assert(MainUiAcceptAction(1));
    g_mainUiFlyout = 4;
    module = nullptr;
    assert(!MainUiOpenNative("OpenServerBrowser"));
    module = reinterpret_cast<HMODULE>(1);
    homeMatches = false;
    assert(!MainUiOpenNative("OpenServerBrowser"));
    homeMatches = true;
    panelMissing = true;
    assert(!MainUiOpenNative("OpenServerBrowser"));
    assert(!commands && !g_mainUiFault && g_mainUiFlyout == 4 && !g_mainUiServerHandoff && !visibleHome);
    panelMissing = false;
    assert(MainUiOpenNative("OpenServerBrowser"));
    assert(commands == 1 && g_mainUiServerHandoff && !g_mainUiOwned && visibleHome && !g_mainUiInputReady);
    assert(s_nativeFailure.recovered && !g_mainUiPopupAt && !g_mainUiNotice && !g_mainUiNative);
    assert(!MainUiAcceptAction(4) && g_mainUiServerHandoff);
    browser = true;
    Frame();
    assert(!visibleHome && g_mainUiUnderlay && g_mainUiOwned && !g_mainUiInputReady);
    const int shows = stockShows;
    auto sample = [](bool held, int x) {
        keys[VK_LBUTTON] = held;
        cursor = x;
        clockMs += 10;
        MainUiBeforePaint(kPaintUiPanels);
    };
    sample(false, 20);
    sample(true, 200); sample(false, 20); // drag
    sample(true, 95); sample(false, 95);  // resize border
    sample(true, 20); sample(false, 200);
    sample(true, 20); foregroundWindow = false; sample(false, 20); foregroundWindow = true; sample(false, 20);
    sample(true, 20); consoleOpen = true; sample(false, 20); consoleOpen = false; sample(false, 20);
    sample(true, 20); MainUiBeforePaint(0); sample(false, 20); // world-only frame breaks the click
    sample(true, 20); ++liveBrowser; sample(false, 20);
    sample(true, 20); liveBrowser = 0; sample(false, 20);
    assert(commands == 1 && stockShows == shows && !g_mainUiUnderlay && g_mainUiInputReady);
    const int polls = browserPolls, before = scans;
    for (int i = 0; i < 60; ++i) sample(i % 2 == 0, 20);
    assert(browserPolls == polls && scans == before + 6);
    liveBrowser = 8;
    Frame();
    sample(false, 20);
    sample(true, 20); sample(false, 20); sample(false, 20);
    assert(commands == 2 && stockShows == shows && !visibleHome && g_mainUiUnderlay);
    commandFault = true;
    sample(true, 20); sample(false, 20);
    assert(commands == 3 && !g_mainUiServerHandoff && g_mainUiFault && visibleHome && !g_mainUiOwned);
    assert(!strcmp(g_mainUiGate, "native-command-fault"));
    commandFault = false;
    liveBrowser = 0;
    Frame();
    assert(g_mainUiFault && !g_mainUiInputReady && !strcmp(g_mainUiGate, "panel-fault"));
    MainUiShowHome();
    Frame();
    assert(!g_mainUiFault && g_mainUiInputReady);
    assert(MainUiAcceptAction(4));
    MainUiHandOff(MainUiDestination::StockHome);
    assert(g_mainUiNative && !g_mainUiOwned && visibleHome);
    MainUiShowHome();
    Frame();
    assert(MainUiOpenNative("SteamController") && g_mainUiNative && !g_mainUiInputReady);
    Frame();
    assert(!g_mainUiOwned && visibleHome);
    MainUiShowHome();
    Frame();
    assert(g_mainUiInputReady && !g_mainUiNative);

    actionSource = {0, -1};
    assert(!MainUiOpenLobbyPreset("") && g_mainUiNotice == 2);
    for (Lobby result : {Lobby::Missing, Lobby::ParseFailed, Lobby::Rejected, Lobby::Fault, Lobby::Success}) {
        assert(MainUiAcceptAction(0));
        lobby = result;
        lobbyStep = 0;
        assert(MainUiOpenLobbyPreset("preset") == (result == Lobby::Success));
        if (result == Lobby::Missing || result == Lobby::ParseFailed) {
            assert(lobbyStep == (result == Lobby::Missing ? 0 : 2));
            assert(g_mainUiOwned && !visibleHome);
        } else {
            assert(!g_mainUiOwned && visibleHome && !g_mainUiInputReady);
            if (result == Lobby::Fault) {
                assert(lobbyStep == 1 && g_mainUiFault && !strcmp(g_mainUiGate, "lobby-preset-fault"));
                MainUiShowHome();
            } else {
                assert(lobbyStep == 5 && !g_mainUiNative);
                assert((g_mainUiNotice == 0) == (result == Lobby::Success));
            }
            assert(!MainUiOpenLobbyPreset("preset")); // no input gate while handed off
        }
        Frame();
    }
    assert(g_mainUiOwned && s_nativeFailure.recovered && !strcmp(g_mainUiLastCommand, "CreateLobby preset: preset"));
    scanOk = false;
    Frame();
    assert(g_mainUiFault && visibleHome && !g_mainUiInputReady && !strcmp(g_mainUiGate, "popup-api"));
    scanOk = true;
    MainUiShowHome();
    Frame();
    assert(!g_mainUiFault && !visibleHome && g_mainUiInputReady);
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
    for (int i = 0; i < 60; ++i) {
        clockMs += 16;
        MainUiBeforePaint(kPaintUiPanels);
        assert(!g_mainUiInputReady && g_mainUiDraw && !visibleHome);
    }
    clockMs += 2899 - 60 * 16;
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
    CheckNativeDialogs();
}
