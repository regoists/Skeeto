#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <thread>
using DWORD = unsigned;
using HWND = void*;
static int game, dialog, other;
enum { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT };
static std::atomic_bool g_run{true}, g_paintInGame{true}, g_mainUiMenuContext{false};
static std::atomic_bool g_mainUiInputReady{false}, g_menuHoldReset{false};
static std::atomic<DWORD> g_paintTid{0};
static bool g_menuVisible=true, g_menuParked=false, enabled=true, g_engine=true;
static HWND foreground=&game, g_gameHwnd=&game;
static int g_menuPage=2, moves=0, closes=0, cancels=0;
static const int kMenuPageRoot=0;
static DWORD g_menuIgnoreOpenUntil=0, now=500;
static bool right=false;
static thread_local DWORD tid=1;
static DWORD GetCurrentThreadId() { return tid; }
static DWORD GetTickCount() { return now; }
static HWND GetForegroundWindow() { return foreground; }
static bool IsWindow(HWND w) { return w==&game; }
static HWND FindGameWindow() { return &game; }
static int GetAsyncKeyState(int key) { return right && key==VK_RIGHT ? 0x8000 : 0; }
static bool SkeetoFeaturesOn() { return enabled; }
static void Log(const char*,...) {}
static int depth;
static void MenuReturnReset() { depth=0; }
static void MenuDiscoveryCancelInput() { ++cancels; }
static void MenuNavigate(int page) { g_menuPage=page; ++closes; }
using MenuMoveOp = void(*)(int,int,bool);
static MenuMoveOp MenuRouteMove(int) {
    return [](int dx,int dy,bool fast) { assert(tid==1 && dx==1 && !dy && !fast); ++moves; };
}

// Boundaries used by the actual character command, home UI and picker pumps.
constexpr int kMenuPageLocalCharacterHub=3, kMenuPageFeedbackPicker=4;
static bool g_optLocalCharChange, host, inGame;
static std::atomic_int g_charCommandPending{-1};
static int changes, sounds;
static DWORD g_menuCmdStamp;
static std::atomic<DWORD> g_menuBracketPendingAt;
static bool ListenDetectHost() { return host; }
static bool EngInGame() { return inGame; }
static void LocalPlayChangeSurvivor(int prop,const char*,const wchar_t*) {
    assert(prop==7);
    ++changes;
}
static void EngClientCmd(const char* cmd) {
    assert(!strcmp(cmd,"play buttons/button14"));
    assert(g_menuVisible && !depth && g_menuPage==kMenuPageLocalCharacterHub);
    ++sounds;
}

static bool g_mainUiQuitting, g_mainUiOwned, g_mainUiDraw, g_hvPanelFaulted, g_mainUiInputSeed;
static int g_mainUiHome, g_mainUiPressed, restores, parkLogs;
static struct { int capture; } g_mainUiShortcuts;
static std::atomic_bool g_mainUiUnderlay;
static void MainUiFriendsStop() {}
static void MainUiAddonsStop() {}
static bool MainUiHomeMatches() { return true; }
static bool HudVguiIsVisible(int) { return false; }
static void HudVguiSetVisible(int,bool value) { assert(value); }
static bool DebugLogWanted() { return true; }
static void RuntimeEvent(const char* topic,const char* reason) {
    assert(!strcmp(topic,"MainUI") && !strcmp(reason,"menu parked reason=home-restore"));
    assert(!g_menuParked && !g_mainUiInputReady);
    ++parkLogs;
}
static void MainUiEditorSuspendInput() {
    assert(!g_mainUiInputReady && !g_mainUiOwned && g_mainUiInputSeed && g_mainUiPressed==-1);
    if (g_mainUiMenuContext && g_menuVisible) assert(g_menuParked && g_menuHoldReset);
    ++restores;
}

using MainUiTextRequest = unsigned;
enum class MainUiTextResult { None, Accepted, Cancelled, Failed };
static std::atomic_uint g_feedbackPickerText, activeTextTicket, dialogTextTicket;
static struct { std::atomic<HWND> window; } profileDialog;
static unsigned g_feedbackPickerGeneration;
static wchar_t g_feedbackPickerQuery[65];
static int reads, collects;
static MainUiTextResult result;
static unsigned DlcCatalogGeneration() { return 1; }
static void FeedbackPickerCollect() { g_feedbackPickerGeneration=DlcCatalogGeneration(); ++collects; }
static MainUiTextResult MainUiServicesTakeText(unsigned request, wchar_t* text, int capacity) {
    assert(request==g_feedbackPickerText);
    ++reads;
    if (result==MainUiTextResult::Accepted) wcscpy_s(text,capacity,L"role");
    return result;
}

#include "menu_handoff_production.inc"

static void CharacterCommand() {
    g_run=true;
    g_menuVisible=false;
    g_menuParked=false;
    depth=2;
    g_menuCmdStamp=997; g_menuIgnoreOpenUntil=now+50; g_menuBracketPendingAt=998;
    const int before=cancels;
    LocalPlayQueueCharacter(8); // Disabled at enqueue.
    assert(g_charCommandPending==-1);
    for (int gate=0;gate<3;++gate) {
        g_optLocalCharChange=true;
        LocalPlayQueueCharacter(8);
        g_optLocalCharChange=gate!=0; host=gate!=1; inGame=gate!=2;
        LocalPlayPumpCharacterCommand();
        assert(g_charCommandPending==-1 && !g_menuVisible && depth==2 && !sounds);
    }
    host=inGame=true;
    LocalPlayQueueCharacter(7); LocalPlayPumpCharacterCommand();
    assert(changes==1 && !g_menuVisible && !sounds);
    for (bool parked : {false,true}) {
        depth=2; g_menuParked=parked;
        LocalPlayQueueCharacter(8);
        LocalPlayPumpCharacterCommand();
        LocalPlayPumpCharacterCommand();
        assert(g_menuVisible && g_menuParked==parked && sounds==1+int(parked));
        assert(!depth && changes==1 && cancels==before);
        assert(g_menuCmdStamp==997 && g_menuIgnoreOpenUntil==now+50 && g_menuBracketPendingAt==998);
    }
}

static void RestoreHome() {
    g_menuParked=false; g_menuHoldReset=false; g_mainUiMenuContext=false;
    g_mainUiInputReady=true; g_mainUiOwned=true; depth=2;
    MainUiRestore();
    assert(!g_menuParked && !g_menuHoldReset && !parkLogs);
    g_mainUiMenuContext=true; g_menuVisible=false;
    MainUiRestore();
    assert(!g_menuParked && !g_menuHoldReset && !parkLogs);
    g_menuVisible=true;
    MainUiRestore();
    assert(g_menuVisible && g_menuParked && g_menuHoldReset && depth==2 && parkLogs==1);
    g_menuHoldReset=false;
    MainUiRestore();
    assert(g_menuVisible && g_menuParked && g_menuHoldReset && parkLogs==1 && restores==4);
}

static void PickerFocus() {
    g_menuPage=kMenuPageFeedbackPicker;
    g_feedbackPickerGeneration=1;
    g_feedbackPickerText=activeTextTicket=11;
    dialogTextTicket=10; profileDialog.window=foreground=&dialog;
    FeedbackPickerPump();
    assert(g_menuParked && reads==1); // Stale dialog.
    dialogTextTicket=11; foreground=&other;
    FeedbackPickerPump();
    assert(g_menuParked && reads==2); // Unrelated application.
    foreground=&dialog; activeTextTicket=0;
    FeedbackPickerPump();
    assert(g_menuParked && reads==3); // Window outlives its cancelled ticket.
    activeTextTicket=11;
    FeedbackPickerPump();
    assert(!g_menuParked && g_feedbackPickerText==11 && reads==4);
    g_menuParked=true; result=MainUiTextResult::Accepted;
    FeedbackPickerPump();
    assert(!g_menuParked && !g_feedbackPickerText && !wcscmp(g_feedbackPickerQuery,L"role"));
    assert(collects==1 && reads==5);
    g_menuParked=true; g_menuPage=kMenuPageRoot;
    g_feedbackPickerText=activeTextTicket=dialogTextTicket=12;
    FeedbackPickerPump();
    assert(g_menuParked && !g_feedbackPickerText && !activeTextTicket && reads==5);
}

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
            MenuWatchFocus(g_gameHwnd);
            if (parked!=g_menuParked || visible!=g_menuVisible || before!=cancels) ++foreignWrites;
            turn.store(i+1);
        }
    });
    auto sample = [&](int step) {
        turn.store(step);
        while (turn.load()!=step+1) std::this_thread::yield();
    };
    // A focus sample before the first Paint cannot acquire menu ownership.
    foreground=nullptr; MenuWatchFocus(g_gameHwnd);
    assert(!g_menuParked && !moves && !closes);
    foreground=&game; g_paintTid=tid;
    MenuTick();
    right=true; MenuTick(); assert(moves==1);
    // A focus loss and regain between Paints must suppress a held arrow too.
    foreground=nullptr; sample(1); foreground=&game; now+=400; MenuTick();
    assert(!g_menuParked && moves==1);
    foreground=nullptr; sample(3); MenuTick(); assert(g_menuParked);
    now+=400; foreground=&game; MenuTick();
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
    CharacterCommand();
    RestoreHome();
    PickerFocus();
}
