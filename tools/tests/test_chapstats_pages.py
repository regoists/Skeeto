"""Compile real chapter-stat scoring/page/sort code with deterministic records.

Engine drawing is deliberately excluded. This does not validate game behavior.
"""
import _fixture_paths
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

from test_support.harness import CPP17, compile_cpp, write_cpp, block, ROOT, locate, require_block


DISPLAY_BOUNDARIES = r"""
static DWORD displayNow;
static bool leftDown, rightDown;
static int keyReads;
static DWORD DisplayTickCount() { return displayNow; }
static SHORT DisplayKeyState(int key) {
    ++keyReads;
    const bool down = key == VK_LEFT ? leftDown : rightDown;
    return down ? static_cast<SHORT>(0x8000) : 0;
}
#define GetTickCount DisplayTickCount
#define GetAsyncKeyState DisplayKeyState
#include "chapstats/skeeto_chapstats_display.cpp"
#undef GetTickCount
#undef GetAsyncKeyState
"""

FIXTURES = r'''
void Log(const char*, ...) {}
void SkeetoGameRoot(char* out, size_t capacity) {
    GetCurrentDirectoryA(static_cast<DWORD>(capacity), out);
}
static constexpr char kScoreFile[] = "skeeto_chapstats_score.ini";
static bool LoadScoreFile(const char* text) {
    FILE* file = fopen(kScoreFile, "w");
    if (!file) return false;
    const bool wrote = fputs(text, file) >= 0;
    return fclose(file) == 0 && wrote && ChapStatsScoreLoad();
}

static void Reset() {
    g_chapStatsSettings.score = g_chapStatsSettings.overview = g_chapStatsSettings.kills = true;
    g_chapStatsSettings.specialInfected = g_chapStatsSettings.team = g_chapStatsSettings.special = true;
    g_chapStatsSettings.damage = false;
}
static ChapStatsRec Record() {
    ChapStatsRec r{};
    r.st[kCsCi] = 10; r.hsKill[kCsCi] = 2;
    r.st[kCsSmoker] = 2; r.hsKill[kCsSmoker] = 1;
    r.st[kCsTank] = r.st[kCsWitch] = 1;
    r.st[kCsRevive] = r.st[kCsPinned] = r.st[kCsMeleeSi] = 1;
    return r;
}
static bool Check(int got, int want, const char* label) {
    if (got == want) return true;
    printf("%s: got %d, expected %d\n", label, got, want);
    return false;
}
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const int test = atoi(argv[1]); Reset(); bool ok = true;
    const ChapStatsRec r = Record();
    if (test == 19) {
        // The 12px Surface floor applies even when manual size and automatic
        // resolution scale stack. Exercise real prewarming and quiet-screen Paint.
        checkGeometry = true;
        g_hudResolutionScaleRawPct = 65;
        screenWidth = 1280; screenHeight = 720;
        auto& opts = g_chapStatsSettings;
        opts.style.theme = PanelTheme::Beat;
        opts.resScale = opts.damage = g_uiEnglish = true;
        opts.maxRows = 16;
        auto& set = ChapStatsFrozenRecords();
        set.n = 20;
        for (int i = 0; i < set.n; ++i) {
            auto& p = set.rec[i];
            p = Record();
            p.present = p.survivor = true;
            p.userid = i + 1;
            p.st[kCsFfDamageTaken] = 12345;
            swprintf_s(p.name, L"Player %d", p.userid);
            wcscpy_s(p.display, p.name);
        }
        ChapStatsSnapshotMarkFrozen(1);
        const auto& fonts = ChapStatsPanelFontCache();
        for (int size : {50, 100, 200}) for (int layout = 0; layout < 5; ++layout) {
            opts.layout = layout;
            opts.scale = size;
            ChapStatsWarmAfterFreeze(65);
            ok &= Check(fonts.smallPx >= kSurfOwnedFontMinPx && fonts.namePx >= kSurfOwnedFontMinPx, 1, "real glyph height");
            const int builds = fontBuilds;
            ChapStatsPanelView panel{opts.style, fonts, ChapStatsScoreWeights(), ChapStatsPageSettings(), layout,
                16, size, 0, true, 1, 3000, false, ChapStatsEnsureFonts, TestPlaceLine, TestAvatar};
            textOverlap = false;
            glyphs.clear();
            avatarRequests = 0;
            ok &= Check(ChapStatsDrawPanel(set, panel, 0, 4, 400, true, false, false, true, screenWidth, screenHeight),
                        1, "small quiet panel draws");
            ok &= Check(fontBuilds == builds && avatarRequests == 16 && glyphs.size() >= 16 * 9, 1, "full roster without rebuilding");
            ok &= Check(!textOverlap, 1, "720p team metrics and captions do not collide");
        }
    } else if (test == 18) {
        g_chapStatsSettings.damage = true;
        ChapStatsSet set{};
        for (int i = 0; i < 20; ++i) {
            auto& p = set.rec[i];
            p.survivor = p.present = true;
            p.acct = p.userid = i + 1;
            p.ch = i % 8;
            p.st[kCsCi] = 20 - i;
            p.st[kCsFfDamageTaken] = 12345;
            p.st[kCsFfDamage] = 1;
            p.st[kCsTankDmg] = i * 100;
            wcscpy_s(p.name, L"Player with an extra long name");
            swprintf_s(p.display, L"%s (%d)", p.name, i + 1);
        }
        for (PanelTheme theme : {PanelTheme::Tide, PanelTheme::Beat, PanelTheme::Tsuki}) {
            PanelStyle style{};
            style.theme = g_chapStatsSettings.style.theme = theme;
            const int previous = warms;
            hudLoading = true;
            ChapStatsPrefetchFaces();
            ok &= Check(warms, previous, "loading never creates chapter artwork");
            hudLoading = false;
            ChapStatsPrefetchFaces();
            ok &= Check(warms, previous + 1, "in-game portrait prefetch prepares chapter artwork");
            ChapStatsSnapshotMarkFrozen(543);
            const int before = warms;
            ChapStatsWarmAfterFreeze(100);
            ChapStatsWarmAfterFreeze(100);
            ok &= Check(warms - before, 1, "each theme warms once per snapshot");
            for (int layout = 0; layout <= 4; ++layout) {
                for (int count : {0, 1, 4, 20}) {
                    const bool quiet = count == 20;
                    g_uiEnglish = count == 1 || count == 20;
                    style.motion = !quiet;
                    auto panel = TestPanel(&style);
                    panel.manualPage = count == 1;
                    panel.layout = layout;
                    set.n = count;
                    for (int page = 0; page < 6; ++page) {
                        avatarRequests = frameDraws = banners = 0;
                        textTrace.clear();
                        ok &= Check(ChapStatsDrawPanel(set, panel, 0, page, 400, quiet, !quiet, !quiet, quiet, 1920, 1080),
                                    1, "themed report draws");
                        ok &= Check(lastAllowFonts == !quiet && lastQuiet == quiet && lastPage == page, 1, "freeze and flip state");
                        ok &= Check(banners == 1 && frameDraws == 1, 1, "one illustration and panel per report");
                        ok &= Check(avatarRequests, count > 16 ? 16 : count, "one avatar per shown player");
                        const wchar_t* tabs[7]{};
                        ChapStatsFillTabLabels(tabs, 7);
                        ok &= Check(textTrace.find(tabs[page]) != std::wstring::npos, 1, "active localized tab always fits");
                        if (count == 20 && (page == 1 || page == 2))
                            ok &= Check(firstAvatar, page == 1 ? 1 : 20, "leader follows selected page");
                        if (count && page == 4)
                            ok &= Check(textTrace.find(L"12345") != std::wstring::npos, 1, "all nine team metrics retained");
                    }
                }
            }
        }
    } else if (test == 17) {
        g_chapStatsSettings.enabled = true;
        g_chapStatsSettings.layout = 0;
        auto* player = ChapStatsAllocateLiveRecord(1);
        if (!player) return 2;
        player->survivor = true;
        battleCapturePending = true;
        ChapStatsSnapshotRequest();
        TickChapterSettlement();
        ok &= Check(lifecycleCalls == "damage refresh capture disarm search upload warm warm ", 1,
                    "Paint drains, refreshes and captures before freezing and warming");
        ok &= Check(ChapStatsSnapshot().valid && !ChapStatsSnapshotPending()
                    && ChapStatsFrozenRecords().n == 1 && ChapStatsLiveRecords().n == 0,
                    1, "Paint commits snapshot and clears live ledger");
        lifecycleCalls.clear();
        ChapStatsTransitionPaint(false, true);
        ok &= Check(lifecycleCalls.empty(), 1, "game-only pass skips settle draw");
        ChapStatsTransitionPaint(true, false);
        ok &= Check(lifecycleCalls == "lease flush unlease ", 1, "UI pass paints and flushes within drawing lease");
        lifecycleCalls.clear();
        showGameUi = true;
        ChapStatsTransitionPaint(true, false);
        ok &= Check(lifecycleCalls.empty(), 1, "open in-game UI suppresses settle draw");

        lifecycleCalls.clear();
        ChapStatsSnapshotNextRound();
        ChapStatsSnapshotRequest();
        ok &= Check(ChapStatsSnapshotPending(), 1, "next round arms cached event freeze");
        ok &= Check(ChapStatsSnapshotConsumeRequest(), 1, "claim event settlement");
        ChapStatsFreezeChapter();
        ok &= Check(lifecycleCalls == "disarm search ", 1, "event freeze uses cached records and skips Paint work");
        lifecycleCalls.clear();
        g_hudPostMissionQuiet = false;
        ChapStatsSnapshotMarkFrozen(GetTickCount() - 1600u);
        TickChapterSettlement();
        ok &= Check(lifecycleCalls == "warm disarm release-tracked ", 1, "expired snapshot disarms and restores");
        ok &= Check(!ChapStatsSnapshot().valid && ChapStatsFrozenRecords().n == 0,
                    1, "expired snapshot clears frozen ledger");
        lifecycleCalls.clear();
        ChapStatsBeginHold();
        hudConnected = false;
        TickChapterSettlement();
        ok &= Check(lifecycleCalls == "cancel disarm release ", 1, "disconnect restores original panel");
        ok &= Check(ChapStatsHeld(), 0, "disconnect clears manual hold");
    } else if (test == 16) {
        g_chapStatsSettings.layout = 0;
        ok &= Check(ChapStatsLiveWanted() || ChapStatsQuietWanted() || ChapStatsPaint(false), 0,
                    "idle panel has no draw work");
        auto* player = ChapStatsAllocateLiveRecord(1);
        if (!player) return 2;
        player->survivor = true;
        player->st[kCsCi] = 1;
        chapPreviewPage = kMenuPageChapStatsStyle;
        ok &= Check(ChapStatsLiveWanted() && ChapStatsPaint(false), 1, "layout preview draws while option is off");
        ok &= Check(rosterRefreshes == 1 && avatarUploads == 1 && rosterRefreshesAtUpload == 1, 1, "live preview refreshes before upload");
        ok &= Check(!strcmp(lastMapStem, "live_map"), 1, "live preview uses current map");
        chapPreviewPage = -1;
        g_chapStatsSettings.enabled = true;
        ChapStatsBeginHold();
        ok &= Check(ChapStatsLiveWanted() && ChapStatsPaint(false), 1, "hold draws live chapter");
        hudLoading = true;
        ok &= Check(ChapStatsPaint(false), 0, "live panel skips loading");
        ChapStatsFreezeRecords();
        ChapStatsSnapshotMarkFrozen(GetTickCount());
        ChapStatsSnapshotSetLocation("frozen_map", L"Frozen campaign", L"Frozen chapter");
        ok &= Check(ChapStatsQuietWanted(), 1, "valid snapshot arms quiet panel");
        hudInGame = false;
        const int beforeUpload = avatarUploads, beforeFont = fontBuilds, beforeRefresh = rosterRefreshes;
        ok &= Check(ChapStatsPaint(true), 1, "connected loading path draws frozen data");
        ok &= Check(!strcmp(lastMapStem, "frozen_map"), 1, "quiet path uses frozen map");
        ok &= Check(avatarUploads == beforeUpload && fontBuilds == beforeFont && rosterRefreshes == beforeRefresh,
                    1, "quiet path skips uploads, font creation and roster refresh");
        g_chapStatsSettings.view = 2;
        ok &= Check(ChapStatsPaint(true), 0, "quiet hidden setting suppresses settle");
        g_chapStatsSettings.view = 0;
        hudConnected = false;
        ok &= Check(ChapStatsPaint(true), 0, "quiet panel skips disconnected Paint");
    } else if (test == 15) {
        ChapStatsResetPanelWarmup();
        ChapStatsWarmAfterFreeze(100);
        ok &= Check(fontBuilds == 0 && faceBinds == 0, 1, "missing snapshot skips warmup");
        ChapStatsSnapshotMarkFrozen(1);
        ChapStatsWarmAfterFreeze(100);
        ok &= Check(fontBuilds == 4 && faceBinds == 8, 1, "snapshot warms all fonts and faces");
        const int warmPx = ChapStatsPanelFontCache().namePx;
        ChapStatsWarmAfterFreeze(100);
        ok &= Check(fontBuilds == 4 && faceBinds == 8, 1, "same snapshot reuses warm assets");
        hudLoading = true;
        ok &= Check(ChapStatsEnsureFonts(200, false), 1, "loading reuses warmed font with different size");
        ok &= Check(ChapStatsPanelFontCache().namePx, warmPx, "quiet draw does not recreate font");
        ok &= Check(ChapStatsAvatarOrFace(99, 2, true), 999, "Steam avatar takes priority");
        ok &= Check(ChapStatsAvatarOrFace(0, 2, true), 102, "quiet fallback reuses warmed face");
        ok &= Check(faceBinds, 8, "quiet draws do not bind faces");
        ++hudFontEpoch;
        ChapStatsPrefetchFaces();
        ok &= Check(ChapStatsAvatarOrFace(0, 2, true), -1, "new epoch rejects stale face");
        ok &= Check(ChapStatsEnsureFonts(200, false), 0, "new epoch rejects stale fonts");
        ok &= Check(fontBuilds == 4 && faceBinds == 8, 1, "loading skips creation and prefetch");
        hudLoading = false;
        ChapStatsWarmAfterFreeze(100);
        ok &= Check(fontBuilds == 8 && faceBinds == 16, 1, "new epoch warms assets on Paint");
    } else if (test == 14) {
        g_chapStatsSettings.enabled = true;
        g_chapStatsSettings.scoreHud = true;
        ChapStatsScoreHudPaint();
        ok &= Check(fontBuilds == 2 && textDraws == 2 && hudFills > 0, 1, "active score HUD draws total");
        ChapStatsScoreHudPaint();
        ok &= Check(fontBuilds, 2, "same epoch and scale reuse fonts");
        ++hudFontEpoch;
        ChapStatsScoreHudPaint();
        ok &= Check(fontBuilds, 4, "new Surface epoch recreates fonts");
        g_menuVisible = true;
        const int before = textDraws;
        ChapStatsScoreHudPaint();
        ok &= Check(textDraws, before, "unrelated numbered menu blocks HUD");
        scoreHudPeer = true;
        ChapStatsScoreHudPaint();
        ok &= Check(textDraws, before + 2, "layout peer draws while menu is open");
        g_chapStatsSettings.scoreHud = false;
        ChapStatsAppendScoreToast({100, 0, kCsCi, 0, GetTickCount()});
        ChapStatsScoreHudPaint();
        ok &= Check(ChapStatsScoreToastCount(), 0, "disabled HUD clears pending score toasts");
        scoreHudPreview = true;
        ChapStatsScoreHudPaint();
        ok &= Check(textDraws, before + 4, "own page previews a disabled HUD");
        ok &= Check(ChapStatsScoreHudNudgeScreen(0, 0), 0, "zero nudge skips settings update");
        ok &= Check(ChapStatsScoreHudNudgeScreen(10, -20), 1, "nudge updates serialized position");
        ok &= Check(g_chapStatsSettings.scoreHudAbs, 1, "nudge switches anchor to absolute");
        ok &= Check(g_chapStatsSettings.scoreHudOffX == 1354 && g_chapStatsSettings.scoreHudOffY == 314,
                    1, "first nudge starts at legacy anchor");
    } else if (test == 13) {
        constexpr uint32_t beforeWrap = 0xFFFFFF00u;
        ChapStatsResetTankDedup(true);
        ok &= Check(ChapStatsTankAlreadyCounted(1, beforeWrap), 0, "first Tank event counts");
        ok &= Check(ChapStatsTankAlreadyCounted(2, beforeWrap), 0, "another Tank counts");
        ok &= Check(ChapStatsTankAlreadyCounted(1, beforeWrap + 4999u), 1, "paired event deduplicated across wrap");
        ok &= Check(ChapStatsTankAlreadyCounted(1, beforeWrap + 5000u), 0, "dedup deadline");
        ChapStatsResetTankDedup(false);
        ok &= Check(ChapStatsTankAlreadyCounted(2, beforeWrap + 1u), 0, "round reset forgets Tank userid");

        ChapStatsClearScoreToasts();
        for (int i = 1; i <= 9; ++i)
            ChapStatsAppendScoreToast({i, 0, kCsCi, 0, beforeWrap});
        ok &= Check(ChapStatsScoreToastCount(), 8, "toast queue bounded");
        ok &= Check(ChapStatsScoreToastFromNewest(7).delta, 2, "oldest toast evicted");
        ChapStatsExpireScoreToasts(beforeWrap + kCsScoreToastLifeMs - 1);
        ok &= Check(ChapStatsScoreToastCount(), 8, "toast present before deadline");
        ChapStatsExpireScoreToasts(beforeWrap + kCsScoreToastLifeMs);
        ok &= Check(ChapStatsScoreToastCount(), 0, "toast expiry across wrap");

        ChapStatsRec record{};
        record.st[kCsCi] = record.st[kCsHs] = record.hsKill[kCsCi] = 1;
        ChapStatsAppendScoreToast({100, 0, kCsCi, 0, 100});
        ChapStatsRememberCommonKill({1, true, true, 100, true, false});
        const auto& undo = ChapStatsPendingCommonKill();
        ok &= Check(undo.uid == 1 && undo.valid, 1, "paired event finds pending correction");
        ChapStatsRevertCommonKill(record, undo);
        ok &= Check(record.st[kCsCi], 1, "checkpoint owns common kill total");
        ok &= Check(record.st[kCsHs] || record.hsKill[kCsCi], 0, "correction removes headshot counters");
        ok &= Check(ChapStatsScoreToastCount(), 0, "correction retracts matching last toast");

        ChapStatsAppendScoreToast({100, 0, kCsCi, 0, 101});
        ChapStatsRememberCommonKill({1, false, true, 100, true, true});
        ChapStatsRevertCommonKill(record, undo);
        ok &= Check(record.st[kCsCi], 0, "correction removes event-owned common kill");
        ok &= Check(ChapStatsScoreToastCount(), 1, "later toast survives correction");
        ChapStatsForgetCommonKill();
        ok &= Check(undo.valid, 0, "paired event clears correction");
    } else if (test == 12) {
        if (!ChapStatsScoreLoad()) return 2;
        ok &= Check(GetFileAttributesA(kScoreFile) != INVALID_FILE_ATTRIBUTES, 1, "missing file writes defaults");
        const auto& weights = ChapStatsScoreWeights();
        ok &= Check(weights.ci == 1 && weights.hsMul == 125 && weights.ffDmgMul == 50, 1, "default weights loaded");
        if (!LoadScoreFile("score_ver=3\n  ci=3\nCI=5\nci=7\nci=bad\nhs_mul=999\n"
                           "tank_dmg_per_100=-3\nff_dmg_mul=0.257\n")) return 2;
        ok &= Check(weights.ci, 7, "last valid exact-case key wins");
        ok &= Check(weights.hsMul, 300, "headshot multiplier clamps");
        ok &= Check(weights.tankDmgPer100, 0, "damage multiplier clamps");
        ok &= Check(weights.ffDmgMul, 26, "friendly-fire multiplier rounds to hundredths");
        if (!LoadScoreFile("score_ver=2\nci=100\nff_dmg_mul=0\n")) return 2;
        ok &= Check(weights.ci == 1 && weights.ffDmgMul == 50, 1, "old file restores defaults");
        FILE* rewritten = fopen(kScoreFile, "r");
        if (!rewritten) return 2;
        char line[256];
        bool versionUpgraded = false;
        while (fgets(line, sizeof(line), rewritten))
            if (!strcmp(line, "score_ver=3\n")) versionUpgraded = true;
        fclose(rewritten);
        ok &= Check(versionUpgraded, 1, "old file rewritten at current version");
        if (!LoadScoreFile("score_ver=3\nci=9\n")) return 2;
        HANDLE locked = CreateFileA(kScoreFile, GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (locked == INVALID_HANDLE_VALUE) return 2;
        ok &= Check(ChapStatsScoreLoad(), 0, "share violation is reported");
        ok &= Check(weights.ci, 1, "reload failure leaves default score");
        CloseHandle(locked);
        if (!ChapStatsScoreLoad()) return 2;
        ok &= Check(weights.ci, 9, "locked score file was preserved");
    } else if (test == 11) {
        ChapStatsSnapshotReset();
        ok &= Check(ChapStatsSnapshot().valid, 0, "initial snapshot invalid");
        ok &= Check(ChapStatsSnapshotPending(), 0, "initial freeze idle");
        ChapStatsSnapshotRequest();
        ok &= Check(ChapStatsSnapshotPending(), 1, "map transition requests freeze");
        ok &= Check(ChapStatsSnapshotConsumeRequest() && !ChapStatsSnapshotConsumeRequest(),
                    1, "only the first settlement takes the freeze request");
        auto* player = ChapStatsAllocateLiveRecord(1);
        if (!player) return 2;
        player->survivor = true;
        ChapStatsFreezeRecords();
        constexpr uint32_t frozenAt = 0xFFFFFF00u;
        ChapStatsSnapshotMarkFrozen(frozenAt);
        ChapStatsSnapshotSetLocation("c1m1_hotel", L"Dead Center", L"Hotel");
        const auto& snapshot = ChapStatsSnapshot();
        ok &= Check(snapshot.valid && snapshot.frozenAt == frozenAt, 1, "snapshot published");
        ok &= Check(!strcmp(snapshot.map, "c1m1_hotel"), 1, "frozen map retained");
        ok &= Check(!wcscmp(snapshot.campaign, L"Dead Center") && !wcscmp(snapshot.chapter, L"Hotel"),
                    1, "frozen display names retained");
        ChapStatsSnapshotRequest();
        ok &= Check(ChapStatsSnapshotPending(), 0, "duplicate transition ignored");
        ChapStatsSnapshotNextRound();
        ok &= Check(snapshot.valid && ChapStatsFrozenRecords().n == 1, 1, "round start preserves snapshot");
        ChapStatsSnapshotRequest();
        ok &= Check(ChapStatsSnapshotPending(), 1, "new round may request freeze");
        ChapStatsSnapshotDiscardAttempt();
        ok &= Check(!ChapStatsSnapshotPending() && snapshot.valid, 1, "wipe cancels pending freeze");
        ok &= Check(ChapStatsSnapshotExpire(frozenAt + 1500u), 0, "quiet deadline across clock wrap");
        ok &= Check(ChapStatsSnapshotExpire(frozenAt + 1501u), 1, "snapshot expires after deadline");
        ok &= Check(snapshot.valid, 0, "expired snapshot is hidden");
        ChapStatsSnapshotRequest();
        ok &= Check(ChapStatsSnapshotPending(), 1, "expired snapshot permits next transition");
        ChapStatsSnapshotReset();
        ok &= Check(snapshot.valid || snapshot.map[0] || snapshot.campaign[0] || snapshot.chapter[0]
                    || ChapStatsSnapshotPending() || ChapStatsFrozenRecords().n, 0, "disconnect clears snapshot");
    } else if (test == 10) {
        displayNow = 100;
        ChapStatsBeginHold();
        ok &= Check(ChapStatsHeld(), 1, "press opens hold");
        ok &= Check(ChapStatsHoldStartedAt(), 100, "hold starts at first press");
        ok &= Check(ChapStatsTakeRosterRefresh(displayNow), 1, "first Paint refreshes roster");
        displayNow = 200;
        ok &= Check(ChapStatsTakeRosterRefresh(displayNow), 0, "next Paint reuses roster");
        ChapStatsBeginHold();
        ok &= Check(ChapStatsHoldStartedAt(), 100, "repeat preserves hold start");
        ok &= Check(ChapStatsTakeRosterRefresh(displayNow), 1, "repeat requests refresh");
        ok &= Check(ChapStatsTakeRosterRefresh(1199), 0, "roster interval lower boundary");
        ok &= Check(ChapStatsTakeRosterRefresh(1200), 1, "roster interval upper boundary");
        ChapStatsEndHold();
        ok &= Check(ChapStatsHeld(), 0, "release closes hold");
        ChapStatsBeginHold();
        ok &= Check(ChapStatsHoldStartedAt(), 200, "new press restarts hold");

        ok &= Check(ChapStatsPageMs(), 4000, "default page dwell");
        ok &= Check(ChapStatsResolvePage(4100, 3), 1, "automatic rotation");
        leftDown = rightDown = true;
        ok &= Check(ChapStatsResolvePage(4100, 0), 0, "empty layout");
        ok &= Check(keyReads, 2, "empty layout skips key sampling");
        ok &= Check(ChapStatsResolvePage(4100, 3), 2, "simultaneous edges favor right");
        ok &= Check(ChapStatsManualPage(), 1, "edge locks manual page");
        displayNow = 8200;
        ok &= Check(ChapStatsResolvePage(100, 3), 2, "lock remains at eight seconds");
        ++displayNow;
        ok &= Check(ChapStatsResolvePage(100, 3), 0, "manual timeout with held key");
        ok &= Check(ChapStatsManualPage(), 0, "automatic rotation resumes");
        leftDown = rightDown = false;
        ChapStatsResolvePage(100, 3);
        leftDown = true;
        ok &= Check(ChapStatsResolvePage(100, 3), 2, "left wraps from first page");
        ok &= Check(ChapStatsResolvePage(100, 2), 1, "shorter layout clamps manual page");
        ChapStatsResetPage();
        ok &= Check(ChapStatsHeld(), 1, "page reset preserves hold");
        ok &= Check(ChapStatsResolvePage(100, 2), 0, "page reset preserves held-key edge");
        ChapStatsDisplayReset();
        ok &= Check(ChapStatsHeld(), 0, "display reset closes hold");
        ok &= Check(ChapStatsTakeRosterRefresh(250), 1, "display reset releases roster throttle");
    } else if (test == 0) {
        // 30.5 non-SI kills + 9 SI + 10 team + 2 special; no duplicate SI.
        ok &= Check(ChapStatsScoreTotal(r), 5150, "all enabled total");
        ok &= Check(ChapStatsPageScoreContribution(r, kCsKindKills), 3950, "kills page includes SI");
        ok &= Check(ChapStatsPageScoreContribution(r, kCsKindSi), 900, "SI page");
        ok &= Check(ChapStatsPageScoreContribution(r, kCsKindTeam), 1000, "team page");
        ok &= Check(ChapStatsPageScoreContribution(r, kCsKindSpec), 200, "special page");
    } else if (test == 1) {
        g_chapStatsSettings.kills = false;
        ok &= Check(ChapStatsScoreTotal(r), 2100, "hidden kills");
        g_chapStatsSettings.kills = true; g_chapStatsSettings.specialInfected = false;
        ok &= Check(ChapStatsScoreTotal(r), 4250, "hidden SI");
        ok &= Check(ChapStatsPageScoreContribution(r, kCsKindKills), 3950, "kills page still shows SI");
        g_chapStatsSettings.specialInfected = true; g_chapStatsSettings.team = false;
        ok &= Check(ChapStatsScoreTotal(r), 4150, "hidden team");
        g_chapStatsSettings.team = true; g_chapStatsSettings.special = false;
        ok &= Check(ChapStatsScoreTotal(r), 4950, "hidden special");
        g_chapStatsSettings.overview = false;
        ok &= Check(ChapStatsScoreTotal(r), 4950, "overview visibility does not disable scoring");
    } else if (test == 2) {
        for (int mask = 0; mask < 32; ++mask) {
            g_chapStatsSettings.overview = (mask & 1) != 0;
            g_chapStatsSettings.kills = (mask & 2) != 0;
            g_chapStatsSettings.specialInfected = (mask & 4) != 0;
            g_chapStatsSettings.team = (mask & 8) != 0;
            g_chapStatsSettings.special = (mask & 16) != 0;
            const int pageKinds[] = {kCsKindScore, kCsKindKills, kCsKindSi, kCsKindTeam, kCsKindSpec};
            int expected[5]{}, n = 0;
            for (int k = 0; k < 5; ++k) if (mask & (1 << k)) expected[n++] = pageKinds[k];
            ok &= Check(ChapStatsPageCount(), n, "page count");
            const wchar_t* labels[5]{};
            ok &= Check(ChapStatsFillTabLabels(labels, 5), n, "tab count");
            for (int i = 0; i < n; ++i)
                ok &= Check(ChapStatsPageKind(i), expected[i], "page kind order");
            const int wantTotal = ((mask & 2) ? 3050 : 0) + ((mask & 4) ? 900 : 0)
                + ((mask & 8) ? 1000 : 0) + ((mask & 16) ? 200 : 0);
            ok &= Check(ChapStatsScoreTotal(r), wantTotal, "category total across all masks");
            const wchar_t* limited[1] = {nullptr};
            ok &= Check(ChapStatsFillTabLabels(limited, 1), n > 0 ? 1 : 0, "bounded tab write");
        }
        Reset(); g_chapStatsSettings.score = false;
        ok &= Check(ChapStatsPageCount(), 4, "legacy scoring disabled");
        ok &= Check(ChapStatsPageKind(0), kCsKindKills, "no overview without scoring");
    } else if (test == 3) {
        ChapStatsSet S{}; S.n = 2;
        S.rec[0].userid = 1; S.rec[0].st[kCsCi] = 100;
        S.rec[1].userid = 2; S.rec[1].st[kCsSmoker] = 10;
        const int total = 2;
        int idx[32] = {0, 1}; int page = 0;
        Sort(S, idx, total, page);
        ok &= Check(idx[0], 0, "overview leader");
        idx[0] = 0; idx[1] = 1; page = 2;
        Sort(S, idx, total, page);
        ok &= Check(idx[0], 1, "SI leader differs from total leader");
        S.rec[0] = {}; S.rec[1] = {};
        S.rec[0].userid = 1; S.rec[1].userid = 2;
        S.rec[0].st[kCsDeath] = 1; S.rec[1].st[kCsPinned] = 1;
        idx[0] = 0; idx[1] = 1; page = 3;
        Sort(S, idx, total, page);
        ok &= Check(idx[0], 1, "negative page scores descend");
        S.rec[0] = {}; S.rec[1] = {};
        S.rec[0].userid = 1; S.rec[0].bot = true; S.rec[1].userid = 2;
        idx[0] = 0; idx[1] = 1;
        Sort(S, idx, total, page);
        ok &= Check(idx[0], 1, "equal score humans first");
        S.rec[0].bot = false; idx[0] = 1; idx[1] = 0;
        Sort(S, idx, total, page);
        ok &= Check(idx[0], 0, "equal score userid order");

        // Match the reported kill counts, using Boomer weights for all SI in this fixture.
        S.n = 3;
        S.rec[0] = {}; S.rec[1] = {}; S.rec[2] = {};
        S.rec[0].st[kCsBoomer] = 52; S.rec[0].hsKill[kCsBoomer] = 14; S.rec[0].st[kCsWitch] = 1;
        S.rec[1].st[kCsBoomer] = 71; S.rec[1].hsKill[kCsBoomer] = 9; S.rec[1].st[kCsTank] = 1;
        S.rec[2].st[kCsBoomer] = 66; S.rec[2].hsKill[kCsBoomer] = 27;
        int killsOrder[32] = {0, 1, 2};
        Sort(S, killsOrder, S.n, 1);
        ok &= Check(killsOrder[0], 1, "kills page ranks using SI points");
        ok &= Check(killsOrder[1], 2, "headshot bonus is included in the ranking");
        ok &= Check(ChapStatsDisplayScore(TestPanel(), S.rec[1], 1), 15150, "displayed kills page score");
    } else if (test == 4) {
        ChapStatsRec special{};
        special.st[kCsMeleeSi] = 2;
        special.st[kCsMeleeSkeet] = special.st[kCsChargerLevel] = 1;
        ok &= Check(ChapStatsScoreTotal(special), 800, "no melee double bonus");
        if (!LoadScoreFile("score_ver=3\nhs_mul=150\nci=3\n")) return 2;
        ChapStatsRec custom{}; custom.st[kCsCi] = custom.hsKill[kCsCi] = 1;
        ok &= Check(ChapStatsScoreTotal(custom), 450, "custom weights preserved");
        g_chapStatsSettings.kills = false;
        ok &= Check(ChapStatsScoreTotal(custom), 0, "disabled custom score");
    } else if (test == 5) {
        ChapStatsRec ff{};
        ff.st[kCsFfDamage] = 1;
        ok &= Check(ChapStatsPageScoreContribution(ff, kCsKindTeam), -50, "one FF damage at 0.5 mul is half a point");
        ff.st[kCsFfDamage] = 2;
        ok &= Check(ChapStatsPageScoreContribution(ff, kCsKindTeam), -100, "two FF damage points cost one score point");
        ff.st[kCsFfDamage] = 5;
        ok &= Check(ChapStatsPageScoreContribution(ff, kCsKindTeam), -250, "odd FF damage keeps fractional penalty");
        ok &= Check(ChapStatsScoreTotal(ff), -250, "overview includes FF penalty while team page is enabled");
        if (!LoadScoreFile("score_ver=3\nff_dmg_mul=0.25\n")) return 2;
        ok &= Check(ChapStatsPageScoreContribution(ff, kCsKindTeam), -125, "custom 0.25 mul uses hundredths");
        if (!LoadScoreFile("score_ver=3\nff_dmg_mul=0.5\n")) return 2;
        g_chapStatsSettings.team = false;
        ok &= Check(ChapStatsScoreTotal(ff), 0, "hidden team page leaves FF penalty out of score");
    } else if (test == 6) {
        ChapStatsRec ff{};
        ff.st[kCsFfDamage] = 12;
        ff.st[kCsFfDamageTaken] = 500;
        ok &= Check(ChapStatsPageScoreContribution(ff, kCsKindTeam), -600,
            "received friendly fire must not change the attacker's damage penalty");
        ff.st[kCsFfDamage] = 0;
        ok &= Check(ChapStatsScoreTotal(ff), 0,
            "received friendly fire alone must not contribute to score");
    } else if (test == 7) {
        g_chapStatsSettings.damage = true;
        ChapStatsRec damage{};
        damage.st[kCsTankDmg] = 879; damage.st[kCsWitchDmg] = 250;
        ok &= Check(ChapStatsDmgScoreCents(damage, ChapStatsScoreWeights()), 1200, "damage page flooring and weights");
        ok &= Check(ChapStatsPageScoreContribution(damage, kCsKindDmg), 1200, "damage page contribution");
        ok &= Check(ChapStatsScoreTotal(damage), 1200, "damage adds to total");
        ok &= Check(ChapStatsPageCount(), 6, "damage page visibility");
        ok &= Check(ChapStatsPageKind(2), kCsKindDmg, "damage page order");
        damage.st[kCsTankDmg] = -100; damage.st[kCsWitchDmg] = -100;
        ok &= Check(ChapStatsDmgScoreCents(damage, ChapStatsScoreWeights()), 0, "negative damage is clamped");
    } else if (test == 8) {
        auto& live = ChapStatsLiveRecords();
        auto& frozen = ChapStatsFrozenRecords();
        ChapStatsSetClear(live);
        ChapStatsSetClear(frozen);
        for (int uid = 1; uid <= 5; ++uid) {
            auto* r = ChapStatsAllocateLiveRecord(uid);
            if (!r) return 2;
            r->ch = uid == 4 ? 2 : 1;
            r->survivor = uid != 5;
            r->present = uid < 3;
            r->st[kCsCi] = uid;
            r->hsKill[kCsCi] = uid;
            wcscpy_s(r->name, L"Same name");
        }
        auto* r = ChapStatsFindLiveRecord(1);
        if (!r) return 2;
        ChapStatsAddDamage(*r, kCsFfDamage, 0x7ffffffe);
        ChapStatsAddDamage(*r, kCsFfDamage, 5);
        ok &= Check(r->st[kCsFfDamage], 0x7fffffff, "damage saturation");
        ChapStatsFreezeRecords();
        ok &= Check(frozen.n, 2, "two present rows");
        ok &= Check(frozen.rec[0].userid, 1, "first same-character survivor retained");
        ok &= Check(frozen.rec[1].userid, 2, "second same-character survivor retained");
        ok &= Check(frozen.rec[0].st[kCsCi], 4, "absent same-character record merges into first owner");
        ok &= Check(frozen.rec[0].hsKill[kCsCi], 4, "headshots survive snapshot merge");
        ok &= Check(frozen.rec[1].st[kCsCi], 2, "separate survivors do not merge");
        ok &= Check(wcscmp(frozen.rec[1].display, L"Same name (1)") == 0, 1, "unique display labels");
        ChapStatsSetClear(live);
        ok &= Check(frozen.n, 2, "snapshot survives live clear");
        for (int uid = 1; uid <= kCsRecMax; ++uid)
            if (!ChapStatsAllocateLiveRecord(uid)) return 2;
        ok &= Check(ChapStatsAllocateLiveRecord(33) == nullptr, 1, "live ledger has a fixed cap");
        auto* absent = ChapStatsFindLiveRecord(2);
        if (!absent) return 2;
        absent->present = false;
        auto* recycled = ChapStatsAllocateLiveRecord(33);
        if (!recycled) return 2;
        ok &= Check(recycled->userid, 33, "only empty absent slot recycled");
        ok &= Check(live.n, kCsRecMax, "recycling does not grow live ledger");
    } else if (test == 9) {
        wchar_t fitted[48]{};
        panel_text::Player(fitted, L"AAAAAAAAAAAAAAAA", L"AAAAAAAAAAAAAAAA (2)", 60, 2);
        ok &= Check(wcsstr(fitted, L" (2)") != nullptr && SurfTextWFont(2, fitted) <= 60,
                    1, "duplicate suffix survives a narrow name cell");
        wchar_t unicode[] = L"AB\U0001F680XYZ";
        panel_text::Fit(unicode, 24, 2);
        ok &= Check(wcscmp(unicode, L"AB\u2026") == 0, 1, "UTF-16 pair is never split");
        ChapStatsSet set{};
        set.n = 2;
        for (int i = 0; i < set.n; ++i) {
            set.rec[i] = Record();
            set.rec[i].userid = i + 1;
            set.rec[i].present = set.rec[i].survivor = true;
            set.rec[i].ch = i;
            wcscpy_s(set.rec[i].display, i ? L"Ellis" : L"Coach");
        }
        for (int layout = 0; layout <= 4; ++layout) {
            auto panel = TestPanel();
            panel.layout = layout;
            hudFills = textDraws = avatarRequests = 0;
            ok &= Check(ChapStatsDrawPanel(set, panel, 0, 0, 250, false, true, true, false, 1920, 1080),
                        1, "each live layout draws");
            ok &= Check(hudFills > 0 && textDraws > 0 && avatarRequests == 2, 1, "frame, labels and avatars drawn");
            ok &= Check(lastAllowFonts, 1, "live drawing may build fonts");
            ok &= Check(ChapStatsDrawPanel(set, panel, 0, 0, 250, true, false, false, true, 1280, 720),
                        1, "each quiet layout draws");
            ok &= Check(lastAllowFonts, 0, "loading drawing reuses fonts");
        }
    } else return 2;
    return ok ? 0 : 1;
}
'''

PANEL_BOUNDARIES = r'''
static int frameDraws, textDraws, avatarRequests;
static bool lastAllowFonts;
static int banners, warms, lastPage, firstAvatar;
static bool lastQuiet;
static std::wstring textTrace;

static int screenWidth = 1920, screenHeight = 1080;
static std::vector<RECT> glyphs;
static bool checkGeometry, textOverlap;
void PanelStyleResolve(const PanelStyle& style, PanelStyleColors* out) {
    *out = {}; out->bgA = 230; out->theme = style.theme; out->motion = style.motion;
}
namespace panel_ui {
void Warm(PanelTheme) { ++warms; }
void Frame(const PanelStyleColors&, int, int, int, int, int) { ++frameDraws; }
void Animate(PanelStyleColors& ps, bool chapter, int page) {
    lastPage = chapter ? page : -1; lastQuiet = ps.quiet;
}
void Banner(const PanelStyleColors&, int, int, int, int, int) { ++banners; }
void Crest(const PanelStyleColors&, int, int, int, int) {}
void Fleck(const PanelStyleColors&, int, int, int, int) {}
void Slab(const PanelStyleColors&, int, int, int, int, COLORREF, int) {}
void Fade(const PanelStyleColors&, int, int, int, int, COLORREF, int) {}
}
void SurfTextAt(unsigned long font, int x, int y, COLORREF, const wchar_t* text) {
    ++textDraws;
    textTrace += text;
    if (!checkGeometry) return;
    const auto& f = ChapStatsPanelFontCache();
    const int h = font == f.title ? f.titlePx : font == f.smallId ? f.smallPx : f.namePx;
    RECT box{x, y, x + SurfTextWFont(font, text), y + h};
    for (const auto& old : glyphs) {
        if (box.left + 1 < old.right && old.left + 1 < box.right &&
            box.top + 1 < old.bottom && old.top + 1 < box.bottom)
            textOverlap = true;
    }
    glyphs.push_back(box);
}
COLORREF TeamHudCharColor(int) { return RGB(10, 20, 30); }
void SurfColor(int, int, int, int) {}
static int hudFills, hudFontEpoch, fontBuilds;
static bool scoreHudPeer, scoreHudPreview, hudLoading;
static bool hudInGame = true, hudConnected = true;
static bool battleCapturePending, showGameUi;
static std::string lifecycleCalls;
std::atomic_bool g_hudPostMissionQuiet{true};
void ChapStatsDrainPendingDamage() { lifecycleCalls += "damage "; }
void ChapStatsWarmPanel() { lifecycleCalls += "warm "; ChapStatsWarmAfterFreeze(100); }
bool ChapStatsGameUiVisible() { return showGameUi; }
bool ChapStatsNativeInSettlePhase(bool, bool) { return true; }
void ChapStatsNativeDisarm() { lifecycleCalls += "disarm "; }
void ChapStatsNativeRestartSearch() { lifecycleCalls += "search "; }
void ChapStatsNatRelease() { lifecycleCalls += "release "; }
void ChapStatsNativeReleaseIfTracked() { lifecycleCalls += "release-tracked "; }
SurfDrawingLease::SurfDrawingLease() { ready = true; lifecycleCalls += "lease "; }
SurfDrawingLease::~SurfDrawingLease() { lifecycleCalls += "unlease "; }
void SurfFillFlush() { lifecycleCalls += "flush "; }
static int chapPreviewPage = -1, rosterRefreshes, avatarUploads, rosterRefreshesAtUpload;
static char lastMapStem[64]{};
char g_lastChapterMap[64] = "live_map";
static int faceBinds;
void* g_surf = reinterpret_cast<void*>(1);
void* g_engine = reinterpret_cast<void*>(1);
std::atomic_bool g_run{true};
bool g_menuVisible, g_menuParked;
int g_localUserId = 1;
bool HudMenuPage(int page) {
    return page == chapPreviewPage || (page == kMenuPageChapStatsScoreHud && scoreHudPreview);
}
bool HudLayoutPeer(bool active, int) { return active && scoreHudPeer; }
bool HudCustomHidden() { return false; }
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return hudInGame; }
bool EngConnected() { return hudConnected; }
int EngLocal() { return 1; }
bool EngPlayerInfo(int, PlayerInfo*) { return false; }
void ChapStatsRefreshPlayers() { ++rosterRefreshes; lifecycleCalls += "refresh "; }
void MainUiBattleOnStatsPhase(ChapStatsPhase phase) {
    if (phase == ChapStatsPhase::Reset) lifecycleCalls += "cancel ";
    else if (battleCapturePending) {
        if (phase == ChapStatsPhase::Live) ChapStatsRefreshPlayers();
        lifecycleCalls += "capture ";
    }
    battleCapturePending = false;
}
void TabAvatarUploadTick(int) {
    ++avatarUploads;
    rosterRefreshesAtUpload = rosterRefreshes;
    lifecycleCalls += "upload ";
}
void MapHudCopyDisplayNames(const char*, wchar_t* campaign, int n, wchar_t* chapter, int m) {
    wcscpy_s(campaign, n, L"Test campaign");
    wcscpy_s(chapter, m, L"Test chapter");
}
void MapHudStem(const char* map, char* stem, int n) {
    strcpy_s(stem, n, map);
    strcpy_s(lastMapStem, map);
}
void MapHudParse(const char*, int* camp, int* chap) { *camp = 0; *chap = 0; }
bool MapHudChapterCounts(const char*, int*, int*) { return false; }
bool EngDrawingLoading() { return hudLoading; }
int TeamHudBindFace(int ch, bool) { ++faceBinds; return 100 + ch; }
int TabAvatarTex(uint32_t account) { return account == 99 ? 999 : -1; }
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int* w, int* h) { *w = screenWidth; *h = screenHeight; return true; }
int SurfUiFontEpoch() { return hudFontEpoch; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int, int, int, const char*) { return ++fontBuilds; }
void SurfFill(int, int, int, int) { ++hudFills; }
namespace skfinish {
void Plate(int, int, int, int, COLORREF, int) { ++hudFills; }
int DigitsWidth(int h, const wchar_t* text) { return int(wcslen(text)) * h * 2 / 3; }
bool Digits(int, int, int, COLORREF, const wchar_t*, int) { return false; } // exercise font fallback
}
bool g_optHudResolutionScale = false;
void RequestDeferredSettingsSave(std::uint32_t) { std::abort(); }
void SurfDrawTextured(int, int, int, int, int) {}
int SurfTextWFont(unsigned long, const wchar_t* text) { return int(wcslen(text)) * 6; }

static bool TestFonts(int, bool allow) { lastAllowFonts = allow; return true; }
static void TestPlaceLine(bool, int, int, wchar_t* text, int cap) { wcscpy_s(text, cap, L"Test chapter"); }
static int TestAvatar(uint32_t acct, int, bool) { if (!avatarRequests++) firstAvatar = acct; return 1; }

static ChapStatsPanelView TestPanel(const PanelStyle* variant = nullptr) {
    static const PanelStyle style{};
    static const ChapStatsPanelFonts fonts{1, 2, 3, 4, 21, 16, 12};
    return {variant ? *variant : style, fonts, ChapStatsScoreWeights(), ChapStatsPageSettings(), 0, 16, 100, 0, true, 1, 3000, false,
        TestFonts, TestPlaceLine, TestAvatar};
}

static int ChapStatsPageCount() { return ChapStatsPageCount(ChapStatsPageSettings()); }
static int ChapStatsPageKind(int slot) { return ChapStatsPageKind(ChapStatsPageSettings(), slot); }
static int ChapStatsFillTabLabels(const wchar_t** out, int maxOut) {
    return ChapStatsFillTabLabels(ChapStatsPageSettings(), out, maxOut);
}
static int ChapStatsPageScoreContribution(const ChapStatsRec& r, int pageKind) {
    return ChapStatsPageScoreContribution(TestPanel(), r, pageKind);
}
'''


class ChapterPages(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = (ROOT / "src/skeeto/core/chapstats/skeeto_chapstats_bus_bridge.cpp").read_text(encoding="utf-8-sig")
        chunks = ["#include <windows.h>\n#include <cstdint>\n#include <cstdio>\n#include <cstdlib>\n#include <cwchar>\n#include <cstring>",
                  '#include "shared/skeeto_ui_text.cpp"', '#include "chapstats/skeeto_chapstats_model.h"',
                  '#include "settings/skeeto_chapstats_settings.h"', 'ChapStatsSettings g_chapStatsSettings{};']
        chunks.append('#include "chapstats/skeeto_chapstats_score_config.h"')
        chunks.append('#include "chapstats/skeeto_chapstats_event_state.h"')
        chunks.append('#include "hud/satellite/skeeto_chapstats_score_hud.h"')
        chunks.append('#include "chapstats/skeeto_chapstats_panel_assets.h"')
        chunks.extend((
            '#include "shared/skeeto_runtime.h"', '#include "bus/helpers/skeeto_engine_client.h"', '#include "bus/helpers/skeeto_player_info.h"',
            '#include "hud/shared/skeeto_hud_layout.h"', '#include "settings/skeeto_settings_save_schedule.h"',
            '#include "menu/shell/skeeto_menu_pages.h"', '#include "chapstats/skeeto_chapstats_paint.h"',
            '#include "chapstats/skeeto_chapstats_display.h"', '#include "bus/helpers/skeeto_surf_helpers.h"',
            '#include "chapstats/skeeto_chapstats_lifecycle.h"', '#include "chapstats/skeeto_chapstats_events_host.h"',
            '#include <string>', '#include <vector>',
        ))
        chunks.append('#include "chapstats/skeeto_chapstats_panel.cpp"')
        paint = (ROOT / "src/skeeto/core/chapstats/skeeto_chapstats_paint.cpp").read_text(encoding="utf-8")
        chunks.append(block(paint, r"^static ChapStatsPageOptions ChapStatsPageSettings\(\) \{"))
        for name in ["ChapStatsScoreOf", "ChapStatsScoreTotal"]:
            chunks.append(block(source, rf"^(?:static )?[^;\n]*\b{name}\([^;]*?\)\s*\{{"))
        chunks.append(PANEL_BOUNDARIES)
        chunks.append(require_block(locate("skeeto_client_runtime.cpp"), r"^static void TickChapterSettlement\("))
        panel = (ROOT / "src/skeeto/core/chapstats/skeeto_chapstats_panel.cpp").read_text(encoding="utf-8-sig")
        sort = block(panel, r"^\tfor \(int i = 1; i < total; \+\+i\) \{ // stable insertion sort")
        chunks.append("static void Sort(const ChapStatsSet& S, int* idx, int total, int page) {\n"
                      "auto panel = TestPanel();\n" + sort + "\n}")
        chunks.extend((DISPLAY_BOUNDARIES, FIXTURES))
        cls.temp = tempfile.TemporaryDirectory(prefix="skeeto-chapstats-")
        out = Path(cls.temp.name)
        cpp = write_cpp(out / "test.cpp", "\n".join(chunks))
        cls.exe = out / "test.exe"
        core = ROOT / "src/skeeto/core"
        sources = [cpp, *(core / relative for relative in (
            "chapstats/skeeto_chapstats_model.cpp", "chapstats/skeeto_chapstats_score_config.cpp",
            "chapstats/skeeto_chapstats_event_state.cpp", "hud/satellite/skeeto_chapstats_score_hud.cpp",
            "chapstats/skeeto_chapstats_panel_assets.cpp", "chapstats/skeeto_chapstats_paint.cpp",
            "chapstats/skeeto_chapstats_themes.cpp", "panels/skeeto_panel_draw.cpp",
            "chapstats/skeeto_chapstats_lifecycle.cpp", "hud/shared/skeeto_hud_layout.cpp",
        ))]
        compile_cpp(sources, cls.exe, flags=(*CPP17, "/W3", "/D_CRT_SECURE_NO_WARNINGS"),
                    includes=[core])

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def run_case(self, case):
        with tempfile.TemporaryDirectory(dir=self.exe.parent) as case_root:
            result = subprocess.run([str(self.exe), str(case)], cwd=case_root, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_kill_score_breakdowns_do_not_duplicate_total(self): self.run_case(0)
    def test_hidden_categories_leave_the_total(self): self.run_case(1)
    def test_all_visibility_combinations(self): self.run_case(2)
    def test_actual_paint_sort_uses_current_page(self): self.run_case(3)
    def test_custom_weights_and_special_deduplication(self): self.run_case(4)
    def test_friendly_fire_damage_penalty_is_cumulative(self): self.run_case(5)
    def test_received_friendly_fire_is_recorded_without_score(self): self.run_case(6)
    def test_damage_score_is_included_on_its_own_page(self): self.run_case(7)
    def test_bounded_ledger_and_snapshot_merge(self): self.run_case(8)
    def test_all_layouts_draw_with_live_and_loading_fonts(self): self.run_case(9)
    def test_display_hold_refresh_and_manual_page_lifecycle(self): self.run_case(10)
    def test_snapshot_request_wipe_expiration_and_disconnect(self): self.run_case(11)
    def test_score_file_default_reload_upgrade_and_lock(self): self.run_case(12)
    def test_event_dedup_correction_and_toast_lifecycle(self): self.run_case(13)
    def test_score_hud_font_epoch_preview_and_nudge(self): self.run_case(14)
    def test_panel_warmup_and_loading_assets(self): self.run_case(15)
    def test_chapter_panel_paint_paths(self): self.run_case(16)
    def test_chapter_lifecycle_dispatch_order(self): self.run_case(17)
    def test_themes_cover_all_layouts_and_pages(self): self.run_case(18)
    def test_dense_720p_summary_uses_warmed_font_metrics(self): self.run_case(19)


if __name__ == "__main__":
    unittest.main()
