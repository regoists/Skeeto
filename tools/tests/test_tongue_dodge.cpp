#include <atomic>
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_network_channel.h"
#include "bus/helpers/skeeto_memread.h"
#include "settings/skeeto_settings_registry.h"
#include "platform/skeeto_player_resource.h"
#include "shared/skeeto_trace_types.h"
#include <cassert>
#include <initializer_list>

struct Entity {
    int team, zombie, ability, weapon, state, target, observer, mode, pinned;
    unsigned char life, ghost, down;
    float origin[3], view[3], tip[3], velocity[3];
} slots[50]{};
static auto& player = slots[1];
static auto& tip = slots[40];
static int observerTarget = offsetof(Entity, observer), g_tbOffHumanSpecUid = 1;
int g_offTeam = offsetof(Entity, team), g_offZombieClass = offsetof(Entity, zombie);
int g_offLifeState = offsetof(Entity, life), g_offIsGhost = offsetof(Entity, ghost);
int g_offActiveWeapon = offsetof(Entity, weapon), g_offCustomAbility = offsetof(Entity, ability);
int g_offTongueStateNv = offsetof(Entity, state), g_offTongueOwner = offsetof(Entity, pinned);
int g_offObserverMode = offsetof(Entity, mode), g_offIsIncapacitated = offsetof(Entity, down);
int g_offPounceAttacker = -1, g_offJockeyAttacker = -1, g_offCarryAttacker = -1, g_offPummelAttacker = -1;
int g_offOrigin = offsetof(Entity, origin), g_offViewOffset = offsetof(Entity, view);
int g_offTongueTipPos = offsetof(Entity, tip), g_offAbsVelocity = offsetof(Entity, velocity);
static int reads, idle, take, owner, traces;
static bool blocked;
void Log(const char*, ...) {}
static float stamp = 10.f, rtt, pps = 30.f;
float EngLastTimeStamp() { return stamp; }
sknet::ClientChannel sknet::ClientChannel::Current() { return {slots, nullptr}; }
float sknet::ClientChannel::AverageLatency() const { return rtt; }
sknet::Rates sknet::ClientChannel::PacketsPerSecond() const { return {pps, pps}; }
bool EngTraceLineWorld(const float*, const float* eye, unsigned mask, TraceResultPod* hit) {
    assert(eye[0] == player.origin[0] && eye[2] == player.origin[2] + player.view[2]);
    assert((mask & kContentsSolid) && !(mask & 8)); // No grates.
    ++traces;
    hit->fraction = blocked ? 0.5f : 1.f;
    return true;
}
static unsigned clockMs = 0xffffff00u;
static const char* weapon = "CRifle";
static const char* melee = "";
#include "test_support/game_window_fixture.h"
bool BackgroundConsoleOpen() { return false; }
bool SkeetoSettingsRegister(const SkeetoSettingsModule&) { return true; }
int EngLocal() { return 1; }
void* EntGet(int i) { ++reads; return i > 0 && i < 50 ? &slots[i] : nullptr; }
void* EntFromHandleStrict(int h) { return EntGet(h - 4096); }
int EntIndexFromHandle(int h) { return EntFromHandleStrict(h) ? h & 4095 : 0; }
const char* EntNetClassName(int i) { return i == 40 || i == 42 ? "CTongue" : weapon; }
void ReadMeleeStem(int, char* out, int n, bool) { strcpy_s(out, n, melee); }
int EngPlayerForUserID(int id) { return id - 100; }
bool EngPlayerInfo(int i, PlayerInfo* info) { info->userid = i + 100; return true; }
void TabPrResolveOffsets() {}
void* TabPrFindResource() { return slots; }
bool TabPrHasField(TabPrField) { return true; }
int TabPrIdleOwner(int bot, int id, PlayerInfo*, bool) { return bot == 2 && id == 102 ? owner : 0; }
// Player resource functions
void EngClientCmdUnrestricted(const char* cmd) {
    if (!strcmp(cmd, "go_away_from_keyboard")) ++idle;
    else { assert(!strcmp(cmd, "spec_next")); ++take; }
}
#define GetForegroundWindow() testGameWindow
#define GetTickCount() clockMs
#include "clientux/combat/skeeto_tongue_watch.cpp"
std::atomic_bool g_listenHost{true};
#include "clientux/combat/skeeto_tongue_dodge.cpp"

static void tick(unsigned dt = 10, bool allow = true) {
    clockMs += dt;
    TongueDodgePump(true, allow);
}
static void fire(bool allow = true) {
    tip.state = 0; tick();
    tip.state = 2; tick(10, allow);
}
int main() {
    testGameWindow = reinterpret_cast<HWND>(1);
    player.team = 2;
    player.weapon = 4096 + 41;
    player.view[0] = 15.f; // Server ignores horizontal eye offsets.
    player.view[2] = 62.f;
    tip.tip[2] = 62.f;
    tip.tip[0] = 48.f;
    // The fifth Smoker is the one targeting us, beyond the trainer's display cap.
    for (int i = 3; i <= 7; ++i) slots[i] = {3, 1};
    slots[7].ability = 4096 + 40;
    tip.target = 4097;
    TongueDodgeResolve(offsetof(Entity, target));
    tick();
    assert(!TongueDodgeEnabled() && reads == 0);
    TongueDodgeToggle();
    tick();
    int before = reads;
    assert(tongue_watch::Candidates(clockMs).count == 5 && reads == before);
    tip.target = 4098; fire();       // Teammate.
    tip.target = 8193; fire();       // Stale serial with our slot.
    tip.target = 4097; fire(false); tick();
    player.pinned = 4099; fire(); player.pinned = 0;
    player.down = 1; fire(); player.down = 0;
    slots[7].ghost = 1; fire(); slots[7].ghost = 0;
    g_tbOffHumanSpecUid = -1; fire(); g_tbOffHumanSpecUid = 1;
    weapon = "CChainsaw"; fire();
    weapon = "CTerrorMeleeWeapon";
    for (const char* stem : {"knife","katana","machete","crowbar","fireaxe","pitchfork","custom",""}) {
        melee = stem; fire();
    }
    assert(!idle && !take);
    melee = "tonfa"; fire();
    tick(1200); tick();               // Server refused. No repeat for this tongue.
    assert(idle == 1 && !take);
    weapon = "CRifle"; fire();
    assert(idle == 2);
    TongueDodgeOnSwap(104, 102, false);
    TongueDodgeOnSwap(101, 102, false);
    player.team = 1; owner = 101; player.mode = 5; tick();
    tip.state = 4; player.mode = 0; tick(500);
    owner = 104; player.mode = 5; tick();
    assert(!take);
    owner = 101; tick(); tick(200);
    assert(take == 1);
    TongueDodgeOnSwap(101, 102, true); tick(500);
    assert(take == 1);
    player.team = 2; fire();
    player.team = 1; tip.state = 0; tick();  // Missing event and no observer target.
    player.observer = 8194; tick(500);
    assert(take == 1);
    player.observer = 4098; tick();
    assert(take == 2);
    tick(360); tick(400);
    assert(take == 3);                // At most one retry.
    player.team = 2; fire();
    TongueDodgePump(false, false);    // Disconnected.
    player.team = 1; tip.state = 0; tick();
    assert(idle == 4 && take == 3);
    player.team = 2; fire(); TongueDodgeToggle();
    player.team = 1; tip.state = 0; tick(); TongueDodgeToggle(); tick();
    assert(idle == 5 && take == 3);

    // Discovery can finish on a later Paint within the same launch.
    player.team = 2; g_tbOffHumanSpecUid = -1; fire(); assert(idle == 5);
    g_tbOffHumanSpecUid = 1; tick(); assert(idle == 6 && !TongueDodgeAllowsMacroIdle(true));
    TongueDodgeOnSwap(101, 102, false);
    slots[6].ability = 4096 + 42; slots[42].target = 4097; slots[42].state = 2;
    tip.state = 4; player.team = 1; tick(240); tick(500);
    assert(take == 3 && !TongueDodgeAllowsMacroIdle(false));
    slots[42].state = 4; tick(); assert(take == 4);
    TongueDodgeOnSwap(101, 102, true);

    // If idle reload started first, dodge takes over its existing request.
    player.team = 2;
    assert(TongueDodgeAllowsMacroIdle(true));
    fire(); assert(idle == 6 && !TongueDodgeAllowsMacroIdle(false));
    // A delayed server acknowledgment must not eat into the idle interval.
    tick(650);
    player.team = 1; tip.state = 4; tick(); tick(499); assert(take == 4);
    tick(1); assert(take == 5);
    TongueDodgeOnSwap(101, 102, true);
    player.team = 2; slots[6].ability = 0;

    // 600 units at stock speed. Wall time and repeated Paint calls on a single
    // snapshot cannot cause idle. The next samples use server time only.
    const auto sample = [](float x, float seconds) {
        stamp += seconds;
        tip.tip[0] = x;
        tick();
    };
    traces = 0;
    tip.tip[0] = 600.f; fire(); tick(650);
    sample(300.f, .300f); sample(235.f, .065f);
    assert(idle == 6 && !traces);
    sample(195.f, .040f); assert(idle == 7 && traces == 1); // sparse snapshots
    TongueDodgeReset();

    // The first two samples distinguish modified slow and fast tongues.
    tip.tip[0] = 200.f; fire(); sample(100.f, .200f); assert(idle == 8);
    TongueDodgeReset();
    tip.tip[0] = 300.f; fire(); sample(240.f, .030f); assert(idle == 9);
    TongueDodgeReset();
    rtt = .080f; tip.tip[0] = 260.f; fire(); assert(idle == 9);
    sample(230.f, .030f); assert(idle == 10);
    TongueDodgeReset();
    // High-rate local play must not shrink lead time to just 33 ms.
    rtt = 0.f; pps = 128.f;
    tip.tip[0] = 180.f; fire(); assert(idle == 10);
    for (int step = 1; step <= 3; ++step) sample(180.f - step * 7.8125f, 1.f / 128.f);
    assert(idle == 10);
    sample(148.75f, 1.f / 128.f); assert(idle == 11);
    TongueDodgeReset();

    // Recheck direction, walls, weapon, target and cancellation at impact.
    pps = 30.f; player.velocity[0] = -200.f;
    tip.tip[0] = 145.f; fire(); assert(idle == 11);
    player.velocity[0] = 200.f;
    tip.tip[0] = 175.f; fire(); assert(idle == 12);
    TongueDodgeReset();
    player.velocity[0] = 0.f;
    tip.tip[0] = 300.f; fire(); blocked = true;
    sample(50.f, .250f); tick(); blocked = false; tip.state = 4; tick();
    tip.tip[0] = 300.f; fire(); weapon = "CTerrorMeleeWeapon"; melee = "katana";
    sample(50.f, .250f); weapon = "CRifle"; tick();
    tip.tip[0] = 300.f; fire(); tip.target = 4098; sample(50.f, .250f);
    tip.target = 4097; tip.tip[0] = 300.f; fire(); tip.state = 3; sample(1.f, .300f);
    assert(idle == 12);
    tip.tip[0] = 300.f; weapon = "CTerrorMeleeWeapon"; fire();
    weapon = "CRifle"; sample(50.f, .250f); assert(idle == 13);

    // A manual takeover during the half second cancels the delayed command.
    player.team = 1; tip.state = 4; tick(); tick(300);
    TongueDodgeOnSwap(101, 102, true); tick(400); assert(take == 5);

    // An old in-flight snapshot must not leave the player idle indefinitely.
    player.team = 2; tip.tip[0] = 40.f; fire(); assert(idle == 14);
    player.team = 1; tick(); tick(1499); assert(take == 5);
    tick(1); assert(take == 6);
    TongueDodgeOnSwap(101, 102, true);

    // Swap event arrives before the spectator netvar. The initial request
    // timeout must not consume the half-second hold or the retry window.
    player.team = 2; fire(); assert(idle == 15);
    TongueDodgeOnSwap(101, 102, false);
    tick(2000); player.team = 1; tip.state = 4; tick(100);
    tick(499); assert(take == 6);
    tick(1); assert(take == 7);
    tick(350); assert(take == 8);

    // At 30 Hz the previous trigger would miss the 72-unit sample and wait
    // until only 39 units remained. Allow time for the queued idle command.
    player.team = 2; tip.tip[0] = 172.f; fire(); assert(idle == 15);
    sample(139.f, .033f); assert(idle == 16);
    TongueDodgeReset();
    tip.tip[0] = 190.f; fire(); sample(175.f, .030f); sample(145.f, .060f);
    assert(idle == 16); // Slower server tongue still has 280 ms to travel.
    sample(85.f, .120f); assert(idle == 17);
    {
        // Losing host status cancels a pending takeover before any entity read.
        const int heldReads = reads;
        g_listenHost = false;
        player.team = 1;
        TongueDodgeOnSwap(101, 102, false);
        tick(); tick(600);
        player.team = 2; tip.tip[0] = 20.f; fire();
        assert(reads == heldReads && idle == 17 && take == 8 && TongueDodgeEnabled());
        g_listenHost = true;
        fire(); assert(idle == 18 && take == 8);
    }
}
