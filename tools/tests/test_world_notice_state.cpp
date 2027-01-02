// Exercise the world-marker state and real roster layout without game memory.
#include "hud/world/skeeto_world_notice.h"
#include "hud/world/skeeto_world_notice_players.h"
#include "hud/team/skeeto_team_roster.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "settings/skeeto_settings_fields.cpp"
#include <cassert>
#include <cstring>

static TeamHudSlot roster[kTeamHudMax]{};
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax] = roster;
static DWORD tick;
static DWORD SkeetoAnimationMs() { return tick; }
static void TankRockSkeetClear() {}
static void WorldRescueReset() {}
static void Log(const char*, ...) {}
static int pawnA, pawnB, alpha, projections;
static const void* visiblePawn;
static int WorldNoticeKillPx(int x) { return x; }
static bool WorldNoticeHeadScreen(int ent, float* sx, float* sy, int, int, WorldHudScale&, const void* pawn) {
    ++projections;
    *sx = 600.f;
    *sy = 500.f;
    return ent > 0 && pawn == visiblePawn;
}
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
    s.present = false;
    Sample(510, false, 0);
    assert(!projections);
}

int main() {
    CheckLastLife();
}
