// Real pin and revive handlers with deterministic time and two independent consumers.
#include "hud/world/skeeto_rescue_notice.h"
#include "shared/skeeto_animation_clock.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

static DWORD tick = 10000;
#define GetTickCount() tick
#define SkeetoAnimationMs() tick
#include "hud/world/skeeto_rescue_notice.cpp"
#undef SkeetoAnimationMs
#undef GetTickCount

struct Event { int user, victim, helper; };
static int alerts, queries, observedPouncer;
static int replacementTeam = 2;
static bool replaced;
static int team[] = {0, 2, 2, 3};
int g_offTeam = 0, g_offTongueOwner = 4, g_offPounceAttacker = 8;
int g_offJockeyAttacker = 12, g_offCarryAttacker = 16, g_offPummelAttacker = 20;
bool g_optMateSave = false;
int EngLocal() { return 1; }
int EngPlayerForUserID(int id) { return id; }
bool EntReadable(void* e) { return e != nullptr; }
void* EntGet(int id) {
    ++queries;
    if (id == 2 && replaced) return &replacementTeam;
    return id > 0 && id <= 3 ? &team[id] : nullptr;
}
bool PtrCommitted(const void* p) { return p != nullptr; }
int EntReadHandleIndex(void*, int offset) {
    return offset == g_offPounceAttacker ? observedPouncer : 0;
}
const char* EvStr(void*, const char*, const char*) { return "Hunter"; }
int EvInt(void* ev, const char* key, int def) {
    auto& e = *static_cast<Event*>(ev);
    if (!strcmp(key, "userid")) return e.user;
    if (!strcmp(key, "victim") || !strcmp(key, "subject")) return e.victim;
    if (!strcmp(key, "attacker")) return e.helper;
    return def;
}
void MateAlertOnRescue(int helper) {
    assert(g_optMateSave && helper == 2);
    ++alerts;
}

static void SetMate(bool on) {
    g_optMateSave = on;
    WorldRescueOptionsChanged();
}
static void Load(bool marker, bool mate) {
    WorldRescueReset();
    g_optWorldRescue = marker;
    g_optMateSave = mate;
    alerts = queries = observedPouncer = 0;
    replaced = false;
}

static void CheckPinLifetime(DWORD start) {
    Event pin{3,1,0}, assist{3,0,2};
    auto begin = [&] {
        Load(true, true);
        tick = start;
    };
    auto expect = [&](bool rescue) {
        const auto badge = WorldRescueSnapshot(tick);
        assert(alerts == int(rescue) && badge.player.ent == (rescue ? 2 : 0));
    };

    // The poll budget is shared by both consumers, including at tick zero.
    begin();
    WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
    WorldNoticeRescuePump();
    const int reads = queries;
    tick += 199;
    WorldNoticeRescuePump();
    assert(reads && queries == reads);
    ++tick;
    WorldNoticeRescuePump();
    assert(queries > reads);

    for (bool swap : {false, true}) {
        for (DWORD delay : {3u, 500u, 501u}) {
            begin();
            WorldNoticeOnPinKill(&assist);
            observedPouncer = 3;
            replaced = swap;
            tick += delay;
            WorldNoticeRescuePump();
            expect(!swap && delay <= 500);
        }
        for (DWORD age : {200u, 3000u, 3001u}) {
            begin();
            WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
            WorldNoticeOnPinShove(&assist);
            tick += age - 200;
            WorldNoticeOnPinEnd(&pin, nullptr);
            replaced = swap;
            tick += 199;
            WorldNoticeRescuePump();
            expect(false);
            ++tick;
            WorldNoticeRescuePump();
            expect(!swap && age <= 3000);
        }
    }
    for (DWORD delay : {3u, 1200u, 1201u, 1400u}) {
        begin();
        WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
        WorldNoticeOnPinEnd(&pin, nullptr);
        tick += delay;
        WorldNoticeOnPinKill(&assist);
        expect(delay <= 1200);
    }
}

int main() {
    Event pin{3,1,0}, killed{3,0,2}, revive{2,1,0}, remote{2,3,0};
    for (int mask = 0; mask < 4; ++mask) {
        const bool marker = (mask & 1) != 0, mate = (mask & 2) != 0;
        Load(marker, mate);
        WorldNoticeOnDefibSuccess(&remote);
        assert(!alerts && !WorldRescueSnapshot(tick).time.duration);
        WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
        WorldNoticeOnPinKill(&killed);
        auto badge = WorldRescueSnapshot(tick);
        assert(bool(badge.time.duration) == marker && alerts == int(mate));
        if (marker) assert(badge.player.ent == 2 && badge.time.born == tick && badge.time.duration == 2000);
        WorldNoticeOnReviveSuccess(&revive);
        WorldNoticeOnDefibSuccess(&revive);
        assert(alerts == 3 * int(mate));
        assert(!WorldRescueSnapshot(tick + 2000).time.duration);
        WorldNoticeRescuePump();
        if (!mask) assert(!queries);
    }

    for (bool markerFirst : {false, true}) {
        Load(true, true);
        WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
        if (markerFirst) WorldRescueToggle();
        else SetMate(false);
        WorldNoticeOnPinKill(&killed);
        assert(bool(WorldRescueSnapshot(tick).time.duration) == !markerFirst);
        assert(alerts == int(markerFirst));
        WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
        if (markerFirst) SetMate(false);
        else WorldRescueToggle();
        assert(!WorldRescueSnapshot(tick).time.duration);
        WorldRescueToggle();
        SetMate(true);
        WorldNoticeOnPinKill(&killed);
        assert(!WorldRescueSnapshot(tick).time.duration && alerts == int(markerFirst));
    }

    Load(true, true);
    WorldNoticeOnReviveSuccess(&revive);
    WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
    WorldRescueReset();
    WorldNoticeOnPinKill(&killed);
    assert(!WorldRescueSnapshot(tick).time.duration && alerts == 1);
    Load(true, true);
    WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
    WorldRescueForgetPlayer(3);
    WorldNoticeOnPinKill(&killed);
    WorldNoticeOnPinShove(&killed);
    assert(!alerts && !WorldRescueSnapshot(tick).player.ent);
    WorldRescueForgetPlayer(2);
    observedPouncer = 3;
    const int before = queries;
    WorldNoticeRescuePump();
    assert(queries == before && !alerts);
    WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
    WorldNoticeOnPinShove(&killed);
    WorldRescueForgetPlayer(2);
    WorldNoticeOnPinEnd(&pin, nullptr);
    tick += 200;
    WorldNoticeRescuePump();
    assert(!alerts);
    WorldNoticeOnPinKill(&killed);
    assert(alerts == 1 && WorldRescueSnapshot(tick).player.ent == 2);
    WorldRescueForgetPlayer(2);
    assert(!WorldRescueSnapshot(tick).player.ent);

    // A new local control event cancels the previous shove even if the
    // new controller cannot yet be resolved from its event fields.
    Load(true, true);
    WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
    WorldNoticeOnPinShove(&killed);
    Event unknown{0,1,0};
    WorldNoticeOnControlStarted(&unknown, kWorldPinPounce);
    WorldNoticeOnPinEnd(&pin, nullptr);
    tick += 200;
    WorldNoticeRescuePump();
    assert(!alerts);

    // A release with no rescuer cannot re-arm an already credited Jockey.
    Load(true, true);
    WorldNoticeOnControlStarted(&pin, kWorldPinJockey);
    WorldNoticeOnPinKill(&killed);
    WorldNoticeOnPinEnd(&pin, "rescuer");
    WorldNoticeOnPinShove(&killed);
    tick += 200;
    WorldNoticeRescuePump();
    assert(alerts == 1);

    // Paint may retire the old marker after a shove or kill by its replacement.
    for (bool shove : {false, true}) {
        Load(true, true);
        WorldNoticeOnReviveSuccess(&revive);
        replaced = true;
        if (shove) {
            WorldNoticeOnControlStarted(&pin, kWorldPinPounce);
            WorldNoticeOnPinShove(&killed);
            WorldNoticeOnPinEnd(&pin, nullptr);
        } else {
            WorldNoticeOnPinKill(&killed);
            observedPouncer = 3;
        }
        WorldRescueForgetPlayer(2, &replacementTeam);
        assert(!WorldRescueSnapshot(tick).player.ent);
        tick += 200;
        WorldNoticeRescuePump();
        assert(alerts == 2 && WorldRescueSnapshot(tick).player.sampledPawn == &replacementTeam);
    }

    for (DWORD start : {0u, 0u - 2000u, 0xfffffff0u}) {
        Load(true, false);
        tick = start;
        WorldNoticeOnReviveSuccess(&revive);
        auto badge = WorldRescueSnapshot(tick);
        assert(badge.player.ent == 2 && badge.time.born == tick && !alerts);
        assert(WorldRescueSnapshot(tick + 1999).player.ent == 2);
        assert(!WorldRescueSnapshot(tick + 2000).player.ent);
    }
    for (DWORD start : {12000u, 0u, 0u - 200u, 0u - 500u, 0u - 1200u, 0u - 1220u, 0xfffffff0u})
        CheckPinLifetime(start);
    std::puts("PASS rescue consumers, pin windows, delayed helper identity, shutdown and map reset");
}
