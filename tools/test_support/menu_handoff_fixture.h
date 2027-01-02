#pragma once
#include "platform/skeeto_text_input.h"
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
static HWND foreground=&game;
static int g_menuPage=2, moves=0, closes=0, cancels=0;
static const int kMenuPageRoot=0;
static DWORD g_menuIgnoreOpenUntil=0, now=500;
static bool right=false;
static thread_local DWORD tid=1;
static DWORD GetCurrentThreadId() { return tid; }
static DWORD GetTickCount() { return now; }
static HWND GetForegroundWindow() { return foreground; }
static HWND ResolveGameWindow() { return &game; }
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
static int g_mainUiPanel, g_mainUiFlyout, g_mainUiNotice;
static int captureStops, reseeds;
static void MainUiCancelKeyCapture(bool reseed) {
    ++captureStops;
    if (reseed) ++reseeds;
}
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
static std::atomic_uint g_feedbackPickerText;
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
    if (result==MainUiTextResult::Accepted) {
        assert(sktext::Release(request));
        wcscpy_s(text,capacity,L"role");
    }
    return result;
}

#include "menu_handoff_production.inc"
