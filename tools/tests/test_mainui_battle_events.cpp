// Replay the actual chapter event, homepage driver and stats settlement boundary.
// Only the game, UI rendering and asynchronous record queue are replaced.
#include <Windows.h>
#include <cassert>
#include <cstring>
#include "chapstats/skeeto_chapstats_lifecycle_host.h"

static DWORD clockMs = 100;
static unsigned clockReads;
#define GetTickCount() (++clockReads, clockMs)
#include "ui_main/skeeto_mainui_battle_capture.cpp"

static ChapStatsSet live{};
static MainUiBattleRecord last{};
static int submissions, accepted, refreshes;
static bool canSubmit = true, policy = true;
ChapStatsSettings g_chapStatsSettings{true};
bool g_optMainMenuUi = true, g_optMainUiBattleArchive = true;
bool g_mainUiConnected = true, g_mainUiInGame = true, g_mainUiLoading = false;
bool g_optMainUiRememberServers = false, g_optMainUiServerQuery = false;
bool g_mainUiDraw = false, g_mainUiNative = false;
int g_mainUiPanel, g_mainUiFlyout, g_mainUiNotice;
std::atomic_bool g_mainUiInputReady{}, g_mainUiUnderlay{};
int g_localUserId = 7;
char g_elimLastMap[64] = "test1";
SRWLOCK g_mainUiServerLock = SRWLOCK_INIT;
MainUiServerRecord g_mainUiCurrentServer{};
std::atomic_uint g_mainUiServerGeneration{};

bool SkeetoFeaturesOn() { return policy; }
ChapStatsSet& ChapStatsLiveRecords() { return live; }
void ChapStatsRefreshPlayers() { ++refreshes; }
int ChapStatsKills(const ChapStatsRec& r) { return r.st[0]; }
int ChapStatsScoreTotal(const ChapStatsRec& r) { return r.st[0] * 100; }
const ChapStatsScoreW& ChapStatsScoreWeights() {
    static ChapStatsScoreW weights{};
    return weights;
}
void MapHudCopyDisplayNames(const char*, wchar_t*, int, wchar_t*, int) {}
bool MainUiServicesBattle(const MainUiBattleRecord& row) {
    ++submissions;
    if (!canSubmit) return false;
    ++accepted;
    last = row;
    return true;
}

static char g_mainUiLastRecordedServer[96], g_mainUiQueryAddresses[kMainUiQueryMax][96];
static int g_mainUiQueryAddressCount;
static DWORD g_mainUiQueryCollectAt, g_mainUiHubReadAt;
static unsigned g_mainUiHubRowsRevision;
static MainUiHubSnapshot g_mainUiHub;
static bool MainUiEditorActive() { return false; }
static void MainUiConfigPersistPump() {}
static void MainUiPrefetchReportAvatar() { assert(false); }
static bool ListenAddrIsLoopback(const char*) { return false; }
static bool ListenAddrIsStrictLoopback(const char*) { return false; }
static bool MainUiLayoutParamValid(int, const char*) { return false; }
static char* MainUiConfigBody() { return nullptr; }
static bool MainUiConfigApply(char*) { return false; }
static int MainUiCollectServerQueries(char (*)[96]) { return 0; }
void MainUiServicesSetWanted(bool show, bool query) { assert(!show && !query); }
void MainUiServicesCancelProfiles() {}
bool MainUiServicesRecent(const MainUiServerRecord&) {
    assert(false);
    return false;
}
bool MainUiServicesCopy(MainUiHubSnapshot*) {
    assert(false);
    return false;
}
bool MainUiServicesQuery(const char*, int) {
    assert(false);
    return false;
}
bool MainUiServicesTakeProfile(char*, int) {
    assert(false);
    return false;
}

// Preserve ChapStatsTick and the freeze path. Unrelated HUD work is dormant.
void* g_engine = &live;
bool g_hudPostMissionQuiet = false;
bool EngConnected() { return g_mainUiConnected; }
bool EngInGame() { return g_mainUiInGame; }
bool EngDrawingLoading() { return g_mainUiLoading; }
static bool freeze;
bool ChapStatsSnapshotPending() { return freeze; }
bool ChapStatsHeld() { return false; }
void ChapStatsSnapshotConsumeRequest() { freeze = false; }
void ChapStatsSnapshotSetLocation(const char*, const wchar_t*, const wchar_t*) {}
const ChapStatsSnapshotInfo& ChapStatsSnapshot() {
    static ChapStatsSnapshotInfo snapshot{};
    return snapshot;
}
bool ChapStatsSnapshotExpire(uint32_t) { return false; }
ChapStatsSet& ChapStatsFrozenRecords() {
    assert(false);
    return live;
}
void ChapStatsSetClear(ChapStatsSet& records) { records.n = 0; }
void ChapStatsFreezeRecords() {}
void ChapStatsDrainPendingDamage() {}
void ChapStatsSnapshotMarkFrozen(uint32_t) {}
void ChapStatsNativeDisarm() {}
void ChapStatsNativeReleaseIfTracked() {}
void ChapStatsNativeRestartSearch() {}
void ChapStatsResetPage() {}
void ChapStatsClearScoreToasts() {}
void ChapStatsResetTankDedup(bool) {}
void ChapStatsWarmPanel() {}
void ChapStatsResetPanelWarmup() {}
void ChapStatsAvatarFlush() {}
static void ChapStatsClearAll() { ChapStatsCancelBattleCapture(); }

#include "battle_driver.inc"

static void Win() { MainUiBattleOnEventBeforeChapterStats("finale_win"); }
static void Transition() { MainUiBattleOnEventBeforeChapterStats("map_transition"); }
static void Pump() {
    MainUiHubPump();
    ChapStatsTick();
}

int main() {
    live.n = 1;
    auto& me = live.rec[0];
    me.userid = 7;
    me.survivor = me.present = true;
    me.st[0] = 12;
    wcscpy_s(me.name, L"Player");
    MainUiBattleOnChapterStart();
    MainUiBattleOnEventBeforeChapterStats("bullet_impact");
    Transition();
    assert(!submissions && !refreshes);
    MainUiBattleOnEventBeforeChapterStats("mission_lost");
    Pump();
    assert(!submissions && !refreshes);
    Transition();
    clockMs += 4200;
    MainUiBattleOnEventBeforeChapterStats("round_start");
    ChapStatsFreezeData(false); // no entity refresh from a round_start event
    assert(!live.n);
    live.n = 1;
    Pump();
    assert(accepted == 1 && !refreshes && last.seconds == 4 && last.score == 1200 && last.mateCount == 1);
    Win();
    Pump();
    assert(accepted == 1);
    MainUiBattleOnChapterStart();
    canSubmit = false;
    Win();
    assert(submissions == 2 && accepted == 1);
    canSubmit = true;
    Pump();
    Pump();
    assert(submissions == 3 && accepted == 2);
    MainUiBattleOnEventBeforeChapterStats("finale_vehicle_leaving");
    assert(accepted == 2);
    MainUiBattleOnChapterStart();
    g_localUserId = 0;
    Win();
    Pump();
    g_localUserId = 7;
    Pump();
    assert(submissions == 3); // One retry, never keep sampling a stale chapter.
    Transition();
    ChapStatsCancelBattleCapture();
    Pump();
    assert(accepted == 2);
    policy = false;
    Win();
    Pump();
    assert(accepted == 2);
    policy = true;
    Win();
    assert(accepted == 3);

    // A disabled homepage skips all archive timing and may span a map change.
    bool* gates[] = {&g_optMainMenuUi, &g_optMainUiBattleArchive, &g_chapStatsSettings.enabled};
    for (bool* gate : gates) {
        int before = accepted;
        *gate = false;
        clockReads = 0;
        Pump();
        if (gate == &g_optMainMenuUi) assert(clockReads == 0);
        *gate = true;
        Pump();
        Win();
        Pump();
        assert(accepted == before); // same-chapter duplicate after off/on
        *gate = false;
        Pump();
        clockMs += 300000;
        MainUiBattleOnChapterStart();
        Win();
        Pump();
        assert(accepted == before);
        *gate = true;
        g_mainUiLoading = true;
        Pump();
        clockMs += 10000;
        g_mainUiLoading = false;
        Pump();
        clockMs += 2100;
        Win();
        Pump();
        assert(accepted == before + 1 && last.seconds == 2);
    }

    MainUiBattleOnChapterStart();
    int before = accepted;
    Transition();
    freeze = true;
    g_mainUiLoading = true;
    g_mainUiInGame = false;
    Pump(); // freeze can still run while loading before disconnect
    assert(accepted == before + 1 && !freeze && !live.n);
    g_mainUiConnected = false;
    Pump();
    MainUiBattleOnDisconnect();
    live.n = 1;
    g_mainUiConnected = g_mainUiInGame = true;
    g_mainUiLoading = false;
    Pump();
    clockMs += 5100;
    Win();
    assert(accepted == before + 2 && last.seconds == 5);

    MainUiBattleOnChapterStart();
    Transition();
    g_mainUiConnected = false;
    Pump();
    MainUiBattleOnDisconnect();
    g_mainUiConnected = true;
    Pump();
    assert(accepted == before + 2); // rejected by disconnect, never applies to another server

    // The personal report merges the same account's previous userid. Squad
    // standings show only present survivors and break tied scores in favor of local.
    MainUiBattleOnChapterStart();
    live.n = 4;
    auto& previous = live.rec[1];
    previous.acct = me.acct = 100;
    previous.userid = 6;
    previous.st[0] = 3;
    previous.hsKill[0] = 2;
    auto& bot = live.rec[2];
    bot = me;
    bot.bot = true;
    bot.userid = 9;
    live.rec[3] = me;
    me.userid = 8;
    me.acct = 101;
    Win();
    assert(last.stats[0] == 15 && last.headshots[0] == 2 && last.score == 1500);
    assert(last.mateCount == 3 && last.mates[0].userid == 7 && last.mates[0].local && last.mates[0].mvp);
    assert(last.mates[0].score == 1200 && last.mates[2].bot);
}
