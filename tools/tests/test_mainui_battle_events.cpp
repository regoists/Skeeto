// Run the production dispatch, chapter model, archive and hub against simulated
// player refreshes, counter events, rendering and asynchronous queue responses.
#define NOMINMAX
#include <Windows.h>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <thread>
#include "chapstats/skeeto_chapstats_lifecycle.h"
#include "chapstats/skeeto_chapstats_lifecycle_host.h"

static DWORD clockMs = 100;
static unsigned clockReads;
#define GetTickCount() (++clockReads, clockMs)
#include "ui_main/skeeto_mainui_battle_capture.cpp"

static MainUiBattleRecord last{};
static int submissions, accepted, refreshes, drains, finalDamage, finalKills;
static bool canSubmit = true, policy = true;
ChapStatsSettings g_chapStatsSettings{true};
bool g_optMainMenuUi = true, g_optMainUiBattleArchive = true;
bool g_mainUiConnected = true, g_mainUiInGame = true, g_mainUiLoading = false;
bool g_optMainUiRememberServers = false, g_optMainUiServerQuery = false;
bool g_mainUiDraw = false, g_mainUiNative = false;
int g_mainUiPanel, g_mainUiFlyout, g_mainUiNotice;
std::atomic_bool g_mainUiInputReady{}, g_mainUiUnderlay{};
int g_localUserId = 7;
char g_lastChapterMap[64] = "test1";
static unsigned serverReads;
static HANDLE lockHeld, resumeAccess;
static bool pauseWriter;
static void PauseAccess(bool writer) {
    if (lockHeld && writer == pauseWriter) {
        SetEvent(lockHeld);
        assert(WaitForSingleObject(resumeAccess, 5000) == WAIT_OBJECT_0);
    }
}
static bool ReadShared(SRWLOCK* lock) {
    ++serverReads;
    if (!TryAcquireSRWLockShared(lock)) return false;
    PauseAccess(false);
    return true;
}
static bool WriteExclusive(SRWLOCK* lock) {
    if (!TryAcquireSRWLockExclusive(lock)) return false;
    PauseAccess(true);
    return true;
}
#define TryAcquireSRWLockShared ReadShared
#define TryAcquireSRWLockExclusive WriteExclusive
#include "ui_main/skeeto_mainui_current_server.cpp"
#undef TryAcquireSRWLockExclusive
#undef TryAcquireSRWLockShared

struct Spawn {
    const char* address;
    const char* name;
    int port, maxPlayers;
    int field = 0;
};
static int reportedMax;
static bool escEnabled;
bool EscUiEnabled() { return escEnabled; }
void EscUiSetServerMax(int value) { reportedMax = value; }
int EvInt(void* data, const char* key, int fallback) {
    auto& ev = *static_cast<Spawn*>(data);
    if (!strcmp(key, "maxplayers")) {
        assert(ev.field++ == 0 && fallback == 0);
        return ev.maxPlayers;
    }
    assert(!strcmp(key, "port") && ev.field++ == 3 && fallback == 27015);
    return ev.port;
}
const char* EvStr(void* data, const char* key, const char* fallback) {
    auto& ev = *static_cast<Spawn*>(data);
    assert(!fallback[0]);
    if (!strcmp(key, "address")) {
        assert(ev.field++ == 1);
        return ev.address;
    }
    assert(!strcmp(key, "hostname") && ev.field++ == 2);
    return ev.name;
}

bool SkeetoFeaturesOn() { return policy; }
void ChapStatsRefreshPlayers() {
    ++refreshes;
    if (finalKills) {
        assert(ChapStatsLiveRecords().n && !ChapStatsSnapshotPending());
        ChapStatsLiveRecords().rec[0].st[kCsCi] += finalKills;
        finalKills = 0;
    }
}
const ChapStatsScoreW& ChapStatsScoreWeights() {
    static const ChapStatsScoreW weights{1, 0, 0, 0, 0, 0, 0, 0, 0, 100};
    return weights;
}
int ChapStatsScoreTotal(const ChapStatsRec& r) {
    return ChapStatsComputeScore(r, ChapStatsScoreWeights(), {true, true, true, true, true}).total;
}
void MapHudCopyDisplayNames(const char*, wchar_t*, int, wchar_t*, int) {}
bool MainUiServicesBattle(const MainUiBattleRecord& row) {
    assert(ChapStatsLiveRecords().n);
    ++submissions;
    if (!canSubmit) return false;
    ++accepted;
    last = row;
    return true;
}

static char g_mainUiQueryAddresses[kMainUiQueryMax][96];
static int g_mainUiQueryAddressCount;
static DWORD g_mainUiQueryCollectAt, g_mainUiHubReadAt;
static unsigned g_mainUiHubRowsRevision;
static MainUiHubSnapshot g_mainUiHub;
static bool MainUiEditorActive() { return false; }
static void MainUiConfigPersistPump() {}
static void MainUiPrefetchReportAvatar() { assert(false); }
bool ListenAddrIsLoopback(const char* address) { return !strncmp(address, "localhost", 9); }
bool ListenAddrIsStrictLoopback(const char* address) { return !strncmp(address, "127.", 4); }
bool MainUiLayoutParamValid(int action, const char* address) {
    assert(action == 900);
    return !strchr(address, '!');
}
static char* MainUiConfigBody() { return nullptr; }
static bool MainUiImportHomeProfile(const char*) { return false; }
static int MainUiCollectServerQueries(char (*)[96]) { return 0; }
void MainUiServicesSetWanted(bool show, bool query) { assert(!show && !query); }
void MainUiServicesCancelProfiles() {}
static int posts;
static bool queueFull;
static MainUiServerRecord recent;
bool MainUiServicesRecent(const MainUiServerRecord& row) {
    ++posts;
    assert(g_optMainMenuUi && policy && g_optMainUiRememberServers);
    assert(g_mainUiConnected && g_mainUiInGame && !g_mainUiLoading);
    if (queueFull) return false;
    recent = row;
    return true;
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

// The real chapter model owns the pending request and both rosters. Give it
// the event counters used here and keep unrelated HUD work dormant.
void* g_engine = &policy;
std::atomic_bool g_hudPostMissionQuiet{true};
bool EngConnected() { return g_mainUiConnected; }
bool EngInGame() { return g_mainUiInGame; }
bool EngDrawingLoading() { return g_mainUiLoading; }
bool ChapStatsHeld() { return false; }
void ChapStatsOnEvent(const char* name, void*) {
    if (!strcmp(name, "map_transition")) ChapStatsSnapshotRequest();
    if (!strcmp(name, "mission_lost")) {
        ChapStatsSetClear(ChapStatsLiveRecords());
        ChapStatsSnapshotDiscardAttempt();
    }
    if (!strcmp(name, "round_start")) {
        assert(!ChapStatsSnapshotPending());
        ChapStatsSetClear(ChapStatsLiveRecords());
        ChapStatsSnapshotNextRound();
    }
}
void ChapStatsDrainPendingDamage() {
    ++drains;
    if (finalDamage) {
        assert(ChapStatsSnapshotPending() && ChapStatsLiveRecords().n && finalKills);
        ChapStatsLiveRecords().rec[0].st[kCsTankDmg] += finalDamage;
        finalDamage = 0;
    }
}
void ChapStatsNativeDisarm() {}
void ChapStatsNativeReleaseIfTracked() {}
void ChapStatsNativeRestartSearch() {}
void ChapStatsResetPage() {}
void ChapStatsClearScoreToasts() {}
void ChapStatsResetTankDedup(bool) {}
void ChapStatsWarmPanel() {}
void ChapStatsResetPanelWarmup() {}
void ChapStatsAvatarFlush() {}
void ChapStatsNatRelease() {}
void ChapStatsDisplayReset() {}
bool ChapStatsScoreLoad() { return true; }

#include "battle_driver.inc"

static void Event(const char* name) {
    MainUiBattleOnEventBeforeChapterStats(name);
    DispatchChapterStats(name, &policy);
}
static void Win() { Event("finale_win"); }
static void Transition() { Event("map_transition"); }
static void Pump() {
    MainUiHubPump();
    TickChapterSettlement();
}
static ChapStatsRec& SeedPlayer() {
    ChapStatsSetClear(ChapStatsLiveRecords());
    auto& me = *ChapStatsAllocateLiveRecord(7);
    me.survivor = true;
    me.st[kCsCi] = 12;
    wcscpy_s(me.name, L"Player");
    return me;
}
static void Begin() {
    Event("round_start");
    SeedPlayer();
}

static void CheckOutgoingRecord() {
    // One complete queued record, before the worker adds a wall-clock timestamp.
    MainUiBattleRecord expected{};
    strcpy_s(expected.map, "test1");
    strcpy_s(expected.player, "Player");
    strcpy_s(expected.version, "test");
    expected.seconds = 4;
    expected.pageMask = 1 | 2 | 4 | 16;
    expected.statCount = kCsStatN;
    expected.scoreEnabled = expected.mateCount = 1;
    expected.weights[kCsCi] = 1;
    expected.weights[kCsHs] = 100;
    expected.weights[kCsFfDamageTaken] = -1;
    auto& player = expected.mates[0];
    strcpy_s(player.name, "Player");
    player.local = player.mvp = 1;
    player.userid = 7;
    player.score = expected.score = 1200;
    player.stats[kCsCi] = expected.stats[kCsCi] = 12;
    assert(!memcmp(&last, &expected, sizeof(last)));
}

static void SettlementOrder() {
    Begin();
    Event("bullet_impact");
    Pump();
    Transition();
    assert(!submissions && !refreshes);
    Event("mission_lost");
    Pump();
    assert(!submissions && !refreshes && !drains);

    Begin();
    Transition();
    clockMs += 4200;
    Event("round_start"); // No entity refresh or damage drain in this fallback.
    assert(!ChapStatsLiveRecords().n && ChapStatsFrozenRecords().n == 1);
    assert(accepted == 1 && !refreshes && !drains);
    CheckOutgoingRecord();
    SeedPlayer();
    Win();
    assert(accepted == 2 && last.seconds == 0); // New clock after the old submission.
    Event("finale_vehicle_leaving");
    Pump();
    assert(accepted == 2);

    Begin();
    Transition();
    Event("game_newmap"); // New archive identity alone does not consume a freeze.
    assert(ChapStatsSnapshotPending() && ChapStatsLiveRecords().n == 1 && accepted == 2);
    Pump();
    assert(!ChapStatsSnapshotPending() && accepted == 2);

    Begin();
    const int reads = refreshes, drainsBefore = drains;
    finalDamage = 200;
    finalKills = 3;
    Transition();
    Transition();
    g_mainUiLoading = true;
    g_mainUiInGame = false;
    Pump();
    assert(accepted == 3 && refreshes == reads + 1 && drains == drainsBefore + 1);
    assert(last.stats[kCsCi] == 15 && last.stats[kCsTankDmg] == 200);
    assert(!ChapStatsLiveRecords().n && !ChapStatsSnapshotPending());
    g_mainUiConnected = false;
    Pump();
    MainUiBattleOnDisconnect();
    SeedPlayer();
    g_mainUiConnected = g_mainUiInGame = true;
    g_mainUiLoading = false;
    Pump();
    clockMs += 5100;
    Win();
    assert(accepted == 4 && last.seconds == 5);
}

static void FailedAttempts() {
    Begin();
    const int before = accepted;
    int attempts = submissions;
    canSubmit = false;
    Win();
    assert(submissions == attempts + 1 && accepted == before);
    canSubmit = true;
    Pump();
    Pump();
    assert(submissions == attempts + 2 && accepted == before + 1);

    Begin();
    attempts = submissions;
    g_localUserId = 0;
    Win();
    Pump();
    g_localUserId = 7;
    Pump();
    assert(submissions == attempts); // No stale retry when the identity appears later.
    policy = false;
    Win();
    Pump();
    assert(submissions == attempts);
    policy = true;
    Win();
    assert(accepted == before + 2);

    Begin();
    canSubmit = false;
    Transition();
    Pump();
    canSubmit = true;
    SeedPlayer();
    Pump();
    assert(accepted == before + 2); // A failed freeze may not borrow the next roster.
    Begin();
    Transition();
    g_mainUiConnected = false;
    Pump();
    MainUiBattleOnDisconnect();
    g_mainUiConnected = true;
    SeedPlayer();
    Pump();
    assert(accepted == before + 2);
}

static void ToggleBoundaries() {
    Begin();
    Transition();
    const int attempts = submissions, reads = refreshes;
    Toggle(); Toggle(); // No hub or Paint tick between the two menu actions.
    SeedPlayer();
    Pump();
    assert(submissions == attempts && refreshes == reads && !ChapStatsSnapshotPending());
    Win();
    Toggle(); Toggle();
    SeedPlayer();
    Win();
    assert(submissions == attempts + 1); // Successful submission survives the toggle.

    bool* gates[] = {&g_optMainMenuUi, &g_optMainUiBattleArchive, &g_chapStatsSettings.enabled};
    for (bool* gate : gates) {
        int before = accepted;
        *gate = false;
        clockReads = 0;
        Pump();
        if (gate == &g_optMainMenuUi) assert(clockReads == 0);
        *gate = true;
        SeedPlayer();
        Pump();
        Win();
        Pump();
        assert(accepted == before);
        *gate = false;
        Pump();
        clockMs += 300000;
        Event("round_start");
        Win();
        Pump();
        assert(accepted == before);
        *gate = true;
        SeedPlayer();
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
}

static void LiveAndFrozenRows() {
    Begin();
    auto& live = ChapStatsLiveRecords();
    auto& me = live.rec[0];
    live.n = 4;
    auto& previous = live.rec[1];
    previous = {};
    previous.acct = me.acct = 100;
    previous.userid = 6;
    previous.ch = me.ch = 0;
    previous.survivor = true;
    previous.st[kCsCi] = 3;
    previous.hsKill[0] = 2;
    auto& bot = live.rec[2];
    bot = me;
    bot.bot = true;
    bot.userid = 9;
    bot.idleOwner = 7;
    bot.idleAccount = 100;
    bot.st[kCsRescue] = 99;
    live.rec[3] = me;
    me.userid = 8;
    me.acct = 101;
    me.ch = 1;
    const int before = accepted;
    Transition();
    Pump();
    assert(accepted == before + 1);
    assert(last.stats[kCsCi] == 15 && last.headshots[0] == 2 && last.score == 1500);
    assert(last.mateCount == 3 && last.mates[0].userid == 7 && last.mates[0].local && last.mates[0].mvp);
    assert(last.mates[0].score == 1200 && last.mates[2].bot);
    const auto& frozen = ChapStatsFrozenRecords();
    assert(frozen.n == 3 && frozen.rec[2].userid == 7 && frozen.rec[2].st[kCsRescue] == 99);
    assert(last.stats[kCsRescue] == 0 && last.mates[0].stats[kCsRescue] == 0);
    assert(last.mates[0].stats[kCsCi] == 12 && last.mates[2].stats[kCsRescue] == 99);
}

static void ServerIdentity() {
    MainUiServerRecord server{};
    g_optMainUiRememberServers = true;
    g_optMainMenuUi = false;
    Spawn hidden{"ignored", "off", 1, 80};
    MainUiHubServerSpawn(&hidden);
    assert(hidden.field == 1 && reportedMax == 64);
    assert(MainUiTryReadCurrentServer(server) && !server.address[0] && !server.name[0]);

    escEnabled = true;
    char name[] = "first";
    Spawn first{"192.0.2.1", name, 65536, -1};
    MainUiHubServerSpawn(&first);
    name[0] = 0;
    assert(first.field == 4 && reportedMax == 0);
    assert(MainUiTryReadCurrentServer(server));
    assert(!strcmp(server.address, "192.0.2.1:27015") && !strcmp(server.name, "first"));
    MainUiHubPump();
    assert(!posts);
    g_optMainMenuUi = true;
    policy = false;
    hidden.field = 0;
    MainUiHubServerSpawn(&hidden);
    assert(hidden.field == 1 && MainUiTryReadCurrentServer(server) && !server.address[0]);
    policy = true;
    Spawn noAddress{nullptr, "unnamed", 1, 4};
    MainUiHubServerSpawn(&noAddress);
    assert(noAddress.field == 3 && MainUiTryReadCurrentServer(server));
    assert(!server.address[0] && !strcmp(server.name, "unnamed"));

    for (const char* address : {"localhost", "127.0.0.1", "bad!"}) {
        MainUiServerSpawn(address, nullptr, 1);
        MainUiHubPump();
    }
    assert(!posts);
    Spawn live{"192.0.2.2:27020", "active", 1, 8};
    MainUiHubServerSpawn(&live);
    assert(live.field == 4 && reportedMax == 8);
    g_mainUiLoading = true;
    MainUiHubPump();
    g_mainUiLoading = false;
    queueFull = true;
    clockMs = 0xffffff38u; // The 200 ms deadline falls exactly on tick zero.
    MainUiHubPump();
    assert(posts == 1);
    const unsigned before = serverReads;
    MainUiServerSpawn("192.0.2.3", "latest", 27030);
    queueFull = false;
    clockMs += 199;
    MainUiHubPump();
    assert(posts == 1 && serverReads == before);
    ++clockMs;
    MainUiHubPump();
    assert(posts == 2 && !strcmp(recent.address, "192.0.2.3:27030"));
    assert(!strcmp(recent.name, "latest") && !strcmp(recent.map, g_lastChapterMap));
    const unsigned handled = serverReads;
    for (int i = 0; i < 100; ++i) MainUiHubPump();
    assert(posts == 2 && serverReads == handled);

    Begin();
    Win();
    assert(!strcmp(last.server, recent.address) && !strcmp(last.serverName, recent.name));
    MainUiServerSpawn("192.0.2.3", "same", 27030);
    MainUiHubPump();
    assert(posts == 2);
    MainUiServerDisconnected();
    assert(MainUiTryReadCurrentServer(server) && !server.address[0] && !server.name[0]);
}

// Pin a reader or writer between acquiring its lock and copying. The other
// action must complete without waiting for that lock.
static void DuringServerAccess(bool writing, void (*change)()) {
    lockHeld = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    resumeAccess = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    assert(lockHeld && resumeAccess);
    pauseWriter = writing;
    std::thread blocked([writing] {
        if (writing) {
            MainUiServerSpawn("192.0.2.4", "in-flight", 27015);
            return;
        }
        MainUiServerRecord row{};
        strcpy_s(row.address, "unchanged");
        assert(!MainUiTryReadCurrentServer(row));
        assert(!strcmp(row.address, "unchanged"));
    });
    assert(WaitForSingleObject(lockHeld, 5000) == WAIT_OBJECT_0);
    change();
    SetEvent(resumeAccess);
    blocked.join();
    CloseHandle(lockHeld);
    CloseHandle(resumeAccess);
    lockHeld = resumeAccess = nullptr;
}

static void ServerChanges() {
    MainUiServerRecord server{};
    MainUiServerSpawn("192.0.2.4", "old", 27015);
    DuringServerAccess(false, [] { MainUiServerSpawn("192.0.2.5", "new", 27016); });
    assert(MainUiTryReadCurrentServer(server) && !strcmp(server.address, "192.0.2.5:27016"));
    Begin();
    Win();
    assert(!strcmp(last.server, server.address) && !strcmp(last.serverName, "new"));
    DuringServerAccess(false, [] {
        MainUiServerSpawn("192.0.2.6", "intermediate", 27017);
        MainUiServerSpawn("192.0.2.7", "latest", 27018);
    });
    assert(MainUiTryReadCurrentServer(server) && !strcmp(server.name, "latest"));
    DuringServerAccess(false, MainUiServerDisconnected);
    assert(MainUiTryReadCurrentServer(server) && !server.address[0] && !server.name[0]);
    // A new connection can end while its first server_spawn is still in flight.
    DuringServerAccess(true, MainUiServerDisconnected);
    assert(MainUiTryReadCurrentServer(server) && !server.address[0] && !server.name[0]);
    Begin();
    Win();
    assert(!last.server[0] && !last.serverName[0]);

    const int before = posts;
    MainUiServerSpawn("192.0.2.8", "one", 27015);
    MainUiHubPump();
    assert(posts == before + 1);
    g_optMainUiRememberServers = false;
    g_mainUiConnected = g_mainUiInGame = false;
    MainUiHubPump();
    MainUiServerDisconnected();
    g_mainUiConnected = g_mainUiInGame = true;
    strcpy_s(g_lastChapterMap, "second");
    MainUiServerSpawn("192.0.2.8", "two", 27015);
    MainUiHubPump();
    assert(posts == before + 1 && !strcmp(recent.name, "one"));
    g_optMainUiRememberServers = true;
    MainUiHubPump();
    assert(posts == before + 2 && !strcmp(recent.name, "two") && !strcmp(recent.map, "second"));

    queueFull = true;
    MainUiServerSpawn("192.0.2.9", "pending", 27015);
    MainUiHubPump();
    assert(posts == before + 3);
    MainUiServerDisconnected();
    ++clockMs;
    queueFull = false;
    MainUiServerSpawn("192.0.2.10", "reconnected", 27015);
    MainUiHubPump();
    assert(posts == before + 4 && !strcmp(recent.name, "reconnected"));
}

int main() {
    SettlementOrder();
    FailedAttempts();
    ToggleBoundaries();
    LiveAndFrozenRows();
    ServerIdentity();
    ServerChanges();
}
