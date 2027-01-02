#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include "shared/skeeto_ui_text.cpp"
#include "shared/ui_ids/main.generated.h"
#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_native.h"
#include "test_support/game_window_fixture.h"

// Replay the real worker and Paint pump on a synthetic clock. All files live under the fixture root.
static DWORD clockMs = 100;
#define GetTickCount() clockMs
static bool g_optMainMenuUi = true, g_mainUiDraw = true, g_optMainUiServerQuery, g_mainUiNative;
static bool g_mainUiConnected, g_mainUiInGame, g_mainUiLoading;
static std::atomic_bool g_mainUiInputReady{true}, g_mainUiUnderlay{};
static int g_mainUiPanel = 7, g_mainUiFlyout = -1;
static MainUiActionSource s_dispatch;
const MainUiActionSource& g_mainUiActionSource = s_dispatch;
void RuntimeEvent(const char*, const char*) {}
bool MainUiEditorActive() { return false; }
bool SkeetoFeaturesOn() { return true; }
void MainUiConfigPersistPump() {}
void MainUiPrefetchReportAvatar() {}
void MainUiBattleTick(DWORD) {}
void MainUiRememberServerTick(bool, DWORD) {}
int MainUiCollectServerQueries(char (*)[96]) {
    assert(false);
    return 0;
}
static char body[kMainUiProfileBytes];
char* MainUiConfigBody() { return body; }
bool MainUiImportHomeProfile(const char* data) { return strstr(data, "valid=1") != nullptr; }
#include "notices.inc"

static void ExpectNotice(int code, UiToken token) {
    assert(g_mainUiNotice == code);
    const auto* chinese = MainUiNoticeText();
    assert(chinese && *chinese);
    g_uiEnglish = true;
    assert(!wcscmp(MainUiNoticeText(), UiText(token, L"")) && wcscmp(MainUiNoticeText(), chinese));
    g_uiEnglish = false;
}

static int Paint() {
    clockMs += 200;
    MainUiHubPump();
    return g_mainUiNotice;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    MainUiServicesInit(argv[1]);
    assert(!Paint());
    auto fail = [] {
        MainUiHubJob(MainUiServicesProfile(2, "missing.hud"));
        assert(!g_mainUiNotice);
        MainUiServicesWorkerPump();
    };
    auto refresh = [] {
        assert(MainUiServicesRefresh());
        MainUiServicesWorkerPump();
    };
    fail();
    assert(Paint() == 5);
    ExpectNotice(5, UiId::MainUiHubIoError);
    MainUiHubJob(MainUiServicesRefresh());
    assert(!g_mainUiNotice);
    MainUiServicesWorkerPump();
    assert(!Paint()); // Refreshing the list must not reissue the previous error.
    assert(!MainUiNativeFailure("panel-missing") && g_mainUiNotice == 1);
    refresh();
    assert(Paint() == 1); // Preserve the newer native failure.
    ExpectNotice(1, UiId::MainUiPanelMissing);
    fail();
    refresh();
    assert(Paint() == 5); // A fresh failure survives a second publication before the next read.

    assert(MainUiServicesProfile(3, "invalid.hud", "bad header"));
    MainUiServicesWorkerPump();
    MainUiHubJob(MainUiServicesProfile(2, "invalid.hud"));
    MainUiServicesWorkerPump();
    assert(Paint() == 2);
    ExpectNotice(2, UiId::MainUiEditorInvalid);

    assert(MainUiServicesProfile(3, "good.hud", "SKEETO_MAINMENU_UI=1\nvalid=1\n"));
    MainUiServicesWorkerPump();
    assert(Paint() == 2); // A background save alone does not clear an unrelated notice.
    MainUiHubJob(MainUiServicesProfile(2, "good.hud"));
    MainUiServicesWorkerPump();
    assert(Paint() == 4);
    ExpectNotice(4, UiId::MainUiProfileApplied);
    refresh();
    assert(Paint() == 4);

    for (int i = 0; i < 4; ++i) assert(MainUiServicesRefresh());
    MainUiHubJob(MainUiServicesRefresh());
    assert(g_mainUiNotice == 3);
    MainUiServicesWorkerPump();
    assert(Paint() == 3);
    ExpectNotice(3, UiId::MainUiHubBusy);
    MainUiServicesShutdown();
}
