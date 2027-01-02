#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <atomic>
#include <initializer_list>
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_home_view.h"
#include "ui_main/skeeto_mainui_dispatch.h"
#include "ui_main/skeeto_mainui_native.h"
#include "ui_main/skeeto_mainui_hits.h"
#include "ui_main/skeeto_mainui_slot_paint.h"
#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_hub.h"
#include "shared/ui_ids/main.generated.h"
#include "shared/skeeto_ui_text.cpp"
static bool asyncHeld[256];
#define GetAsyncKeyState(k) (asyncHeld[k] ? 0x8000 : 0)
#include "shared/skeeto_ui_keys.h"
static UiMenuKeys g_mainUiKeys;
static int g_mainUiPanel, g_mainUiFlyout = -1, g_mainUiFlyAnchor, g_mainUiPressed = -1, g_mainUiFocus = -1;
static int g_mainUiSw = 1088, g_mainUiSh = 648, g_mainUiBackdrop, g_mainUiMouseX = -1, g_mainUiMouseY = -1;
static bool g_mainUiMouseMode, g_mainUiInputSeed, g_optMainUiServerQuery;
static unsigned long g_mainUiFonts[4];
static int g_mainUiFontPx[4];
static std::atomic_bool g_mainUiUnderlay{};
static MainUiHitList s_homeHits;
static MainUiActionSource s_dispatch;
MainUiAppliedLayout g_mainUiAppliedLayout{};
static int cursorX, cursorY;
bool MainUiMouse(int* x, int* y) {
    *x = cursorX;
    *y = cursorY;
    return true;
}
int MainUiHit(int, int);
struct Playback {
    bool available, seekable;
};
Playback SkeetoBackgroundGetPlayback() { return {}; }
bool MainUiEditorActive() { return false; }
void MainUiEditorAddServer(int) { assert(false); }
void MainUiEditorPoll() { assert(false); }
void MainUiEditorAction(int) { assert(false); }
bool MainUiEditorHitAllowed(int) { return false; }
bool MainUiIsFriendAction(int) { return false; }
bool MainUiFriendHitAllowed(int) { return false; }
constexpr int kFriendActionBase = 10000, kFriendActionsPerSlot = 32, kFriendMore = 31;
void MainUiFriendsNext(int) { assert(false); }
bool MainUiOpenNative(const char*) {
    assert(false);
    return false;
}
int MainUiNextButtonLimit() { return 512; }
bool BackgroundCanSelect() { return true; }
void MainUiTraceAction(const char*, int, int, int) {}
void MainUiSound(bool) {}
enum class MainUiCaptureResult { Inactive, Listening };
MainUiCaptureResult MainUiCaptureInput(bool) { return MainUiCaptureResult::Inactive; }
void MainUiToggleServerQuery() { g_optMainUiServerQuery = !g_optMainUiServerQuery; }
static int dispatched, changed, playbackDrags;
void MainUiDispatchSlot(const MainUiLayoutSlot& slot) { dispatched = slot.id; }
void MainUiDispatchFixed(int action) { assert(MainUiHubDispatch(action)); }
bool MainUiAcceptAction(int) { return true; }
const int* MainUiSliderValue(int) { return nullptr; }
void MainUiDragSlider(int, int, bool = false) { assert(false); }
int MainUiSliderStep(int) { return 1; }
void MainUiNativeVolumeSet(int, int, bool) { assert(false); }
void MainUiSetSlider(int, int) { assert(false); }
void MainUiSetCvarSlider(const MainUiLayoutSlot& b, float, int, bool, bool) { changed = b.id; }
void MainUiPlaybackDrag(const MainUiHitList&, int, int, bool) { ++playbackDrags; }
void MainUiPlaybackCancelDrag() {}
void MainUiPlaybackStep(int, int) { assert(false); }
void MainUiDrawHome(MainUiHitList* hits) {
    hits->Clear();
    if (g_mainUiPanel == 5)
        MainUiHubDraw(hits);
    else
        MainUiDrawCustomFlyout(hits);
}
COLORREF MainUiAccentColor() { return 0; }
COLORREF MainUiBackdropColor(COLORREF c) { return c; }
COLORREF MainUiSlotColor(int) { return 0; }
const wchar_t* MainUiSlotTitle(const MainUiLayoutSlot&) { return L""; }
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void MainUiText(unsigned long, int, int, COLORREF, const wchar_t*, int, unsigned = 0) {}
namespace skmain {
struct Box {
    int x, y, w, h;
};
bool Active() { return false; }
void Panel(Box) {}
} // namespace skmain
static int rendered[30], renders;
void MainUiPaintSlot(const MainUiLayoutSlot& b, const MainUiSlotPaintState&, int action, int x, int y, int w,
                     int h, int, const wchar_t*, unsigned) {
    const auto& row = s_homeHits.rows[renders];
    assert(row.x0 == x && row.y0 == y && row.x1 == x + w && row.y1 == y + h && row.action == action);
    rendered[renders++] = b.id;
}
static MainUiHubSnapshot g_mainUiHub;
static int g_mainUiServerTab, g_mainUiHubPage, g_mainUiSaveSlot;
static bool g_optMainUiRememberServers, g_optMainUiBattleArchive;
static char command[128];
void MainUiRestore() {}
void EngClientCmdUnrestricted(const char* body) { strcpy_s(command, body); }
void MainUiEditorSuspendInput() { assert(false); }
void MainUiHubSelect(int) { assert(false); }
void MainUiHubJob(bool) { assert(false); }
void MainUiToggleBattleArchive() { assert(false); }
void MainUiToggleServerHistory() { assert(false); }
bool MainUiOpenBattleReport() { return false; }
bool MainUiServicesProfile(int, const char*, const char*) { return false; }
bool MainUiServicesOpen(int, const char*) { return false; }
char* MainUiConfigBody() { return nullptr; }
bool MainUiConfigCapture(char*) { return false; }
const wchar_t* MainUiActionTitle(int) { return L""; }
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) {}
bool MainUiLayoutParamValid(int a, const char*) {
    assert(a == 900);
    return true;
}
#include "fly.inc"

static void Fill(int count, int kind = 902, int last = 0) {
    auto& layout = g_mainUiAppliedLayout;
    ++layout.revision;
    layout.count = count + 1;
    for (int i = 0; i < layout.count; i++) {
        auto& b = layout.slots[i];
        b = MainUiLayoutBlank();
        b.id = 600 + i;
        b.action = i ? (i == count && last ? last : kind) : 903;
        b.parent = i ? 600 : -1;
        sprintf_s(b.parameter, "server-%d", i);
    }
    g_mainUiFlyout = -1;
    MainUiToggleFlyout(600, 12);
}
static void Poll(int vk, bool held) {
    asyncHeld[vk] = held;
    MainUiPollHomeInput();
}
static void ClickThrough(int target = 902) {
    dispatched = changed = playbackDrags = 0;
    const int count = target == 910 ? 6 : 10;
    Fill(count, 902, target);
    MainUiDrawHome(&s_homeHits);
    auto first = s_homeHits.rows[0];
    cursorX = first.x0 + 1;
    cursorY = first.y0 + 1;
    Poll(VK_LBUTTON, true);
    assert(g_mainUiPressed == 330);
    Poll(VK_UP, true);
    Poll(VK_UP, false);
    assert(g_mainUiFocus == 319);
    Poll(VK_RETURN, true);
    Poll(VK_RETURN, false);
    assert(s_homeHits.count == 3);
    Poll(VK_LBUTTON, false);
    assert(g_mainUiFlyout == 12 && g_mainUiPressed == -1 && !dispatched && !changed && !playbackDrags);
    // A fresh click on the same coordinates still acts on the second page.
    Poll(VK_LBUTTON, true);
    Poll(VK_LBUTTON, false);
    assert(dispatched == (target == 902 ? 600 + count : 0));
    assert(changed == (target == 910 ? 600 + count : 0));
    assert(playbackDrags == (target == 929 ? 2 : 0));
}
static void ChangeServers(int action) {
    command[0] = 0;
    Fill(kMainUiHubPageSize + 1, 900);
    g_mainUiFlyout = -1;
    g_mainUiPanel = 5;
    g_mainUiFocus = 540;
    g_mainUiHubPage = 0;
    g_mainUiServerTab = 1;
    g_mainUiHub.recentCount = 1;
    strcpy_s(g_mainUiHub.recent[0].address, "recent");
    MainUiDrawHome(&s_homeHits);
    auto first = s_homeHits.rows[3];
    assert(first.action == kMainUiHubRowAction);
    cursorX = first.x0 + 1;
    cursorY = first.y0 + 1;
    Poll(VK_LBUTTON, true);
    assert(g_mainUiPressed == kMainUiHubRowAction);
    if (action) {
        const int vk = action == 549 ? VK_UP : VK_DOWN;
        for (int i = 0; i < (action == 549 ? 1 : 2); ++i) {
            Poll(vk, true);
            Poll(vk, false);
        }
        assert(g_mainUiFocus == action);
        Poll(VK_RETURN, true);
        Poll(VK_RETURN, false);
    } else
        ++g_mainUiHub.revision;
    Poll(VK_LBUTTON, false);
    // Status updates keep the held server. Changing lists or pages cancels it.
    assert(action ? !command[0] : !strcmp(command, "connect server-1"));
    Poll(VK_LBUTTON, true);
    Poll(VK_LBUTTON, false);
    assert(!strcmp(command, action == 549   ? "connect server-23"
                            : action == 542 ? "connect recent"
                                            : "connect server-1"));
    g_mainUiPanel = 0;
}

static void ExpectRows(int first, int count, int controls) {
    for (int width : {1088, 1366, 1920}) {
        g_mainUiSw = width;
        g_mainUiSh = width * 9 / 16;
        MainUiDrawHome(&s_homeHits);
        renders = 0;
        MainUiDrawCustomFlyout(nullptr);
        assert(s_homeHits.count == renders && renders == count + controls);
        for (int row = 0; row < count; ++row) {
            assert(rendered[row] == first + row);
            assert(s_homeHits.rows[row].action == kMainUiCustomItemAction + row);
        }
    }
}

static void Pages(int kind, int capacity) {
    const int controls = kind == 900 ? 4 : 2;
    Fill(2 * capacity + 1, kind);
    for (int page = 0; page < 3; ++page) {
        const int first = 1 + page * capacity, count = page == 2 ? 1 : capacity;
        ExpectRows(600 + first, count, controls);
        assert(MainUiCustomSlider(330) == (kind == 910));
        assert(MainUiPlaybackSlider(330) == (kind == 929));
        if (kind == 900) {
            char addresses[kMainUiQueryMax][96]{};
            // The independent recent list remains warm ahead of the visible rows.
            g_mainUiHub.recentCount = 1;
            strcpy_s(g_mainUiHub.recent[0].address, "recent");
            assert(MainUiCollectServerQueries(addresses) == count + 1);
            assert(!strcmp(addresses[0], "recent"));
            for (int row = 0; row < count; ++row)
                assert(!strcmp(addresses[row + 1], g_mainUiAppliedLayout.slots[first + row].parameter));
        }
        if (page == 2) {
            assert(!MainUiCustomSlider(331) && !MainUiPlaybackSlider(331));
            assert(MainUiCustomDispatch(331) && g_mainUiFlyout == 12);
        }
        MainUiDispatch(319);
    }
    ExpectRows(601, capacity, controls);
    MainUiDispatch(319);
    MainUiFlyoutBack();
    assert(g_mainUiFlyout == -1 && g_mainUiFocus == 600);
    MainUiToggleFlyout(600, 12);
    ExpectRows(601, capacity, controls);
}

static void ReplaceLayout() {
    Fill(10);
    MainUiDispatch(319);
    ExpectRows(610, 1, 2);
    MainUiInterruptInput(MainUiInputPause::ModeChange);
    auto& layout = g_mainUiAppliedLayout;
    ++layout.revision;
    layout.count = 6;
    layout.slots[1].action = 903;
    layout.slots[2].parent = 601;
    layout.slots[2].action = 910;
    layout.slots[3].visible = layout.slots[4].visible = layout.slots[5].visible = 0;
    MainUiToggleFlyout(600, 12);
    ExpectRows(601, 1, 1);
    MainUiToggleFlyout(601, 12);
    ExpectRows(602, 1, 1);
    assert(MainUiCustomSlider(330));
    MainUiFlyoutBack();
    ExpectRows(601, 1, 1);
    assert(!MainUiCustomSlider(330));
    MainUiFlyoutBack();
    Fill(0);
    ExpectRows(0, 0, 1);
}

int main() {
    // Keep a press on row zero, select Next with the keyboard, then release on the reused row.
    for (int target : {902, 910, 929}) ClickThrough(target);
    for (int action : {549, 542, 0}) ChangeServers(action);
    Pages(902, 9);
    Pages(910, 5);
    Pages(929, 9);
    Pages(900, 22);
    ReplaceLayout();
}
