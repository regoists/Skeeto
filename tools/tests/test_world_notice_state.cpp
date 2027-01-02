// Exercise the world-marker state and real roster layout without game memory.
#include "hud/world/skeeto_world_notice.h"
#include "hud/world/skeeto_world_notice_state.h"
#include "hud/world/skeeto_world_notice_players.h"
#include "hud/world/skeeto_world_notice_boss.h"
#include "hud/world/skeeto_rescue_notice.h"
#include "hud/team/skeeto_team_roster.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "settings/skeeto_settings_fields.cpp"
#include <cassert>
#include <cstring>
#include <initializer_list>

static TeamHudSlot roster[kTeamHudMax]{};
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax] = roster;
static DWORD tick;
static DWORD SkeetoAnimationMs() { return tick; }
static void Log(const char*, ...) {}
static void TankRockSkeetClear() {}
static bool g_optMateSave;
static void MateAlertOnRescue(int) { assert(false); }
static bool g_hudPostMissionQuiet, publish, hidden;
static int alpha, projections, surfaces, fonts, drawn;
static constexpr int kFontFlagAntiAlias = 1, kFontFlagDropShadow = 2, kFontFlagOutline = 4;
struct SurfOwnedHudFont {};
template<int, int, int> static unsigned long SurfAcquireFixedFont() { return ++fonts; }
static unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int, int, int) { return ++fonts; }
static bool MenuEnsureSurf() { ++surfaces; return true; }
static int HudScalePx(int px, int) { return px; }
static bool SurfGetScreenSize(int* w, int* h) { *w = 1920; *h = 1080; return true; }
static int WorldNoticeKillPx(int px) { return px; }
static bool SkeetoFeaturesOn() { return true; }
static bool EngInGame() { return true; }
static bool EngDrawingLoading() { return false; }
static void* g_engine = &tick;
struct Player { float xyz[3] = {600.f, 500.f, 40.f}; };
static Player pawnA, pawnB;
static Player* visiblePawn;
static int g_offOrigin = 0, g_offZombieClass = -1, g_offViewOffset = -1;
static void* EntGet(int i) { return i > 0 ? visiblePawn : nullptr; }
static bool EntReadable(void* p) { return p != nullptr; }
static bool PtrCommitted(const void* p) { return p != nullptr; }
void* WorldNoticeSurvivorPawn(int i) { ++projections; return EntGet(i); }
static int EngPlayerForUserID(int id) { return id; }
static int EventPlayerSlot(void* e, const char*, const char*) { return *static_cast<int*>(e); }
static const char* EvStr(void*, const char*) { return "Tank"; }
static int EvInt(void* e, const char*) { return *static_cast<int*>(e); }
static float EvFloat(void*, const char*) { return 280.f; }
static bool IsLocalAttacker(void*) { return true; }
static float LocalPlayHeadLift(int) { return 40.f; }
static void BossDmgBoardOnWitchKilled() {}
static void BossDmgBoardOnTankKilled() {}
static void BossDmgBoardPump(DWORD) {
    if (publish) {
        ++tick;
        WorldNoticeBossDmgApplyTrophy(true, 2);
    }
}
#include "test_support/hud_visibility.h"
bool EngWorldToScreen(const float* point, float* x, float* y, int, int, float* depth) {
    *x = point[0]; *y = point[1]; *depth = 280.f;
    return !hidden;
}
static bool WorldNoticeProjectCloseKill(const float* point, float* x, float* y, int w, int h, WorldHudScale& scale) {
    return WorldHudProject(point, x, y, w, h, scale);
}
static void Draw(int a) { ++drawn; alpha = a; }
#define MARKER(name) void WorldNoticeDraw##name(int, int, int a, WorldHudScale) { Draw(a); }
MARKER(Rescue) MARKER(FriendlyFire) MARKER(MeleeSkeet) MARKER(Level)
MARKER(Skeet) MARKER(TongueCut) MARKER(RockSkeet) MARKER(TankSlayer)
MARKER(WitchStartle) MARKER(Bile)
#undef MARKER
void WorldNoticeDrawTrophy(int, int, int a, const wchar_t*, WorldHudScale) { Draw(a); }
void WorldNoticeDrawCrown(int, int, int a, int, WorldHudScale) { Draw(a); }
void WorldNoticeDrawBlackWhite(int x, int y, int opacity, int scale, WorldNoticeBadge badge) {
    assert(x == 593 && y == 447 && scale == 140 && badge == WorldNoticeBadge::BlackWhite);
    assert(!alpha);
    alpha = opacity;
}

#include "world_notice_state.inc"

static void Sample(DWORD now, bool third, int expected) {
    tick = now;
    roster[0].third = third;
    projections = alpha = 0;
    if (g_optWorldBlackWhite) WorldNoticePaintBlackWhite(tick, 1920, 1080);
    assert(alpha == expected);
}

static void CheckLastLife() {
    auto& s = roster[0];
    s.present = true;
    s.ent = 2;
    s.userid = 20;
    s.sampledPawn = &pawnA;
    visiblePawn = &pawnA;
    Sample(800, true, 0);
    assert(!projections);
    WorldNoticeToggleBlackWhite();
    Sample(1000, true, 40);
    Sample(1167, false, 225);
    // TeamHudGather compacts the roster. A healthy replacement must never inherit the fade.
    s.ent = 3;
    s.userid = 30;
    Sample(1190, false, 0);
    assert(!projections);
    Sample(1460, true, 40);
    WorldNoticeToggleBlackWhite();
    WorldNoticeToggleBlackWhite();
    Sample(1490, false, 0);
    Sample(1710, true, 40);
    WorldNoticeClear();
    Sample(1730, false, 0);
    Sample(2200, true, 40);
    s.userid = 31;
    Sample(2250, false, 0);
    Sample(2310, true, 40);
    s.sampledPawn = &pawnB;
    visiblePawn = &pawnB;
    Sample(2340, false, 0);
    Sample(2490, true, 40);
    visiblePawn = &pawnA;
    Sample(2530, true, 0);
    assert(projections == 1);
    visiblePawn = &pawnB;
    Sample(2690, true, 240);
    SkeetoSettingsFieldsLoad(&badgeField, 1, "world_black_white", "0", true);
    SkeetoSettingsFieldsLoad(&badgeField, 1, "world_black_white", "1", true);
    Sample(2720, false, 0);
    Sample(0xfffffff0u, true, 40);
    Sample(0xfffffff8u, false, 48);
    Sample(1u, false, 58);
    Sample(244u, false, 40);
    Sample(245u, false, 0);
    Sample(500, true, 40);
    WorldNoticeOnPlayerSpawn(3);
    Sample(500, false, 0);
    Sample(501, true, 40);
    s.present = false;
    Sample(510, false, 0);
    assert(!projections);
}

void WorldNoticeRescuePump() {
    if (publish) {
        ++tick;
        WorldNoticeTriggerRescue({2, WorldNoticeSurvivorPawn(2)});
        publish = false;
    }
}

static void Paint(DWORD now, int count) {
    tick = now;
    alpha = drawn = 0;
    WorldNoticePaint(false);
    assert(drawn == count);
}

static void CheckTimers() {
    WorldNoticeToggleBlackWhite();
    WorldNoticeClear();
    Paint(100, 0);
    assert(!surfaces && !WorldNoticeWanted(tick));
    int ent = 2;
    float point[3] = {200.f, 320.f, 410.f};
    auto check = [&](bool& option, DWORD duration, auto trigger, int last = 80) {
        option = true;
        for (DWORD start : {0ul, 0ul - duration, 0xfffffff0ul}) {
            tick = start;
            trigger();
            // Friendly fire already has an independent dispatch gate.
            if (&option != &g_optWorldFriendlyFire) assert(WorldNoticeWanted(tick));
            Paint(start, 1);
            assert(alpha == 245);
            WorldNoticeInvalidateFont();
            Paint(start + duration - 1, 1);
            assert(alpha == last);
            const int before = surfaces;
            Paint(start + duration, 0);
            assert(!WorldNoticeWanted(tick) && surfaces == before);
        }
        option = false;
    };
    check(g_optWorldFriendlyFire, 2200, [&] { WorldNoticeSetFriendlyFire(ent); });
    check(g_optWorldWitchKill, 5000, [&] {
        WorldNoticeOnWitchKilled(&ent);
        WorldNoticeBossDmgApplyTrophy(false, 0);
    });
    check(g_optWorldTankKill, 5000, [&] { WorldNoticeBossDmgApplyTrophy(true, ent); });
    check(g_optWorldRescue, 2000, [&] { WorldNoticeTriggerRescue({ent, WorldNoticeSurvivorPawn(ent)}); });
    check(g_optWorldMeleeSkeet, 2000, [&] { WorldNoticeOnSkeet(ent, point, true); });
    check(g_optWorldSkeet, 2000, [&] { WorldNoticeOnSkeet(ent, point, false); });
    check(g_optWorldLevel, 2000, [&] { WorldNoticeOnLevel(ent, point); });
    check(g_optWorldTongueCut, 2000, [&] { WorldNoticeOnTongueCut(ent, point); });
    check(g_optWorldMeleeCrown, 2200, [&] { WorldNoticeOnCrown(true, false, 1, 2, 3); });
    check(g_optWorldCrown, 2200, [&] { WorldNoticeOnCrown(false, false, 1, 2, 3); });
    check(g_optWorldCrown, 2200, [&] { WorldNoticeOnCrown(false, true, 1, 2, 3); });
    check(g_optWorldRockSkeet, 2000, [&] { WorldNoticeSetRockSkeet(point); });
    check(g_optWorldRockSkeet, 2000, [] { WorldNoticeSetRockSkeet(nullptr); });
    check(g_optWorldTankSlayer, 2600, [&] { WorldNoticeOnTankSlayer(&ent); }, 70);
    check(g_optWorldWitchStartle, 5000, [&] { WorldNoticeOnWitchStartle(ent, tick); }, 70);

    // The clock advances while the two publishers run in Paint.
    g_optWorldTankKill = g_optWorldRescue = publish = true;
    Paint(0xfffffffeu, 2);
    assert(tick == 0 && alpha == 245);
    WorldNoticeClear();
    Paint(1, 0);
    g_optWorldTankKill = g_optWorldRescue = false;
}

static void CheckPlayers() {
    int ent = 2;
    auto check = [&](bool& option, auto arm, auto toggle) {
        WorldNoticeClear();
        visiblePawn = &pawnA;
        option = true;
        tick = 700;
        arm();
        projections = 0;
        Paint(700, 1);
        assert(projections == 1);
        hidden = true;
        Paint(701, 0);
        hidden = false;
        Paint(702, 1);
        visiblePawn = &pawnB;
        Paint(703, 0);
        visiblePawn = &pawnA;
        Paint(704, 0);
        arm();
        projections = 0;
        for (int slot : {0, -1, 65, 3}) WorldNoticeOnPlayerSpawn(slot);
        assert(!projections);
        Paint(705, 1);
        WorldNoticeOnPlayerSpawn(ent);
        Paint(705, 0);
        arm();
        Paint(705, 1);
        toggle();
        toggle();
        Paint(705, 0);
        option = false;
    };
    check(g_optWorldFriendlyFire, [&] { WorldNoticeSetFriendlyFire(ent); }, WorldNoticeToggleFriendlyFire);
    check(g_optWorldWitchKill, [&] {
        WorldNoticeOnWitchKilled(&ent);
        WorldNoticeBossDmgApplyTrophy(false, 0);
    }, WorldNoticeToggleWitchKill);
    check(g_optWorldTankKill, [&] { WorldNoticeBossDmgApplyTrophy(true, ent); }, WorldNoticeToggleTankKill);
    check(g_optWorldRescue, [&] { WorldNoticeTriggerRescue({ent, WorldNoticeSurvivorPawn(ent)}); }, WorldRescueToggle);
    check(g_optWorldBileMark, [&] { WorldNoticeOnBile(&ent, true); }, WorldNoticeToggleBileMark);
    check(g_optWorldWitchStartle, [&] { WorldNoticeOnWitchStartle(ent, tick); }, WorldNoticeToggleWitchStartle);

    // The boss board can settle after a player replacement or a settings change.
    g_optWorldTankKill = true;
    WorldNoticeOnTankKilled(&ent);
    visiblePawn = &pawnB;
    WorldNoticeBossDmgApplyTrophy(true, 0);
    Paint(706, 0);
    WorldNoticeOnTankKilled(&ent);
    WorldNoticeOnPlayerSpawn(ent);
    WorldNoticeBossDmgApplyTrophy(true, 0);
    Paint(706, 0);
    WorldNoticeOnTankKilled(&ent);
    WorldNoticeToggleTankKill();
    WorldNoticeToggleTankKill();
    WorldNoticeBossDmgApplyTrophy(true, 0);
    Paint(706, 0);
    g_optWorldTankKill = false;

    // Another player's badges and a fixed kill location survive the spawn.
    int other = kWorldNoticePlayerMax;
    float point[] = {200.f, 320.f, 410.f};
    g_optWorldBileMark = g_optWorldWitchStartle = g_optWorldLevel = true;
    WorldNoticeOnLevel(ent, point);
    for (int id : {ent, other}) {
        WorldNoticeOnBile(&id, true);
        WorldNoticeOnWitchStartle(id, tick);
    }
    Paint(tick, 5);
    WorldNoticeOnPlayerSpawn(ent);
    Paint(tick, 3);
    WorldNoticeOnBile(&other, false);
    Paint(tick, 2);
    WorldNoticeOnPlayerSpawn(other);
    Paint(tick, 1);
    WorldNoticeClear();
    Paint(tick, 0);
}

int main() {
    CheckLastLife();
    CheckTimers();
    CheckPlayers();
}
