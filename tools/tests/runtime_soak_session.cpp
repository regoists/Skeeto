// Real Paint transitions and menu commands using the short fixtures' engine boundaries.
// The Win32 events in runtime_soak.cpp order access to non-atomic simulated inputs.
#include "test_support/menu_handoff_fixture.h"
namespace world {
#include "world_lifecycle_production.inc"
}

static void Frame(bool connected, bool playable, bool loading) {
    world::tick = now;
    world::g_paintInGame = g_paintInGame = playable;
    world::g_paintLoading = loading;
    world::PumpClientWorldTransition(connected, playable, loading);
    world::PumpGameThreadMapEnterReset();
    assert(world::teamClears == world::survivorClears && world::teamClears == world::suiteClears);
    assert(world::crosshairClears == world::feedbackClears && world::teamClears == world::feedbackClears);
    assert(world::idleKillResets == world::disconnects);
}

static void LevelInit(bool roundStart = true) {
    world::tick = now;
    world::ClientWorldInvalidateMap();
    world::HudMapEnterStableArm(world::WorldEntry::LevelInit);
    world::ClientWorldEnterChapter("test_map");
    if (roundStart) world::HudMapEnterStableArm(world::WorldEntry::RoundStart);
}

void BeginSession(unsigned cycle) {
    world::closeMenu = ::MenuForceClose;
    world::user = int(cycle) + 100;
    world::g_mapRoundStartSeen = true;
    g_paintTid = tid;
    now += 500;
    Frame(true, true, false); // Reconnect without a LevelInit.
    assert(!g_menuVisible && !g_menuParked && !depth && g_menuPage == kMenuPageRoot);
    assert(world::g_localUserId == -1 && !world::IdleSwapHudQuietActive());
    world::IdleSwapHudOnSwapEvent("player_bot_replace", world::user, 9);
    assert(world::IdleSwapHudQuietActive() && !world::IdleSwapDeferEntityHud(true));
    assert(world::identityQueries == cycle && world::g_localUserId == world::user);
    g_optLocalCharChange = host = inGame = true;
    g_menuVisible = true;
    g_menuPage = 2;
    foreground = &game;
    right = false;
    MenuTick();
    right = true;
    MenuTick();
    assert(unsigned(moves) == cycle);
    foreground = nullptr; // Losing focus between two Paints must still suppress key repeat.
}

void WorkerFocus() {
    tid = 2;
    const int before = cancels;
    MenuWatchFocus(&game);
    assert(g_menuHoldReset && g_menuVisible && !g_menuParked && before == cancels);
    LocalPlayQueueCharacter(8);
}

void FinishSession(unsigned cycle) {
    now += 400;
    foreground = &game;
    MenuTick();
    assert(!g_menuParked && unsigned(moves) == cycle);
    LocalPlayPumpCharacterCommand();
    LocalPlayPumpCharacterCommand();
    assert(g_charCommandPending == -1 && unsigned(sounds) == cycle);
    if (cycle == 1) sktext::Start();
    const auto ticket = sktext::Reserve();
    assert(ticket);
    g_menuPage = kMenuPageFeedbackPicker;
    g_feedbackPickerGeneration = DlcCatalogGeneration();
    g_feedbackPickerText = ticket;
    assert(!sktext::TryOpenDialog(ticket + 1));
    profileDialog.window = foreground = &dialog;
    MenuTick();
    result = MainUiTextResult::None;
    FeedbackPickerPump();
    assert(g_menuParked && g_feedbackPickerText == ticket);
    assert(sktext::TryOpenDialog(ticket));
    FeedbackPickerPump();
    assert(!g_menuParked);
    if (cycle % 2 == 0) {
        result = MainUiTextResult::Accepted;
        FeedbackPickerPump();
        assert(!g_feedbackPickerText && !wcscmp(g_feedbackPickerQuery, L"role"));
    }
    LevelInit();
    Frame(false, false, true);
    FeedbackPickerPump();
    assert(!g_menuVisible && !g_menuParked && !g_feedbackPickerText && !sktext::Owns(ticket));
    sktext::DialogClosed();
    assert(world::g_mapEnterGameThreadResetPending && world::disconnects == cycle - 1);
    Frame(false, false, true);
    now += cycle % 2 ? 12000 : 250;
    world::g_feedbackCatalogRecoveryRunning = true;
    Frame(true, true, false);
    assert(!world::g_mapEnterGameThreadResetPending && world::catalogCancels == cycle);
    assert(!world::IdleSwapHudQuietActive() && world::g_localUserId == -1);
    LevelInit(cycle % 8 != 0);
    Frame(true, true, false); // Chapter change with no loading Paint.
    assert(world::bindingRepairs == cycle / 8 && world::GameEventsListening());
    LevelInit();
    Frame(false, false, false); // Disconnect must consume an armed, now stale reset.
    Frame(false, false, false);
    assert(!world::g_mapEnterGameThreadResetPending && !world::g_mapEnterCvarReapplyPending);
    assert(!world::g_levelInitResetRequestedAt && world::disconnects == cycle);
    assert(world::g_campaignMapEpoch == 1 + 3 * cycle && !world::g_lastChapterMap[0]);
    assert(world::healthClears == cycle * 3 && world::feedbackClears == cycle * 5);
    assert(world::menuCloses == cycle * 4 && unsigned(collects) == cycle / 2);
    assert(!g_menuVisible && !g_menuParked && !depth && g_menuPage == kMenuPageRoot);
}
