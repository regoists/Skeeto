#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_memread.h"
#include "settings/skeeto_settings_registry.h"
#include "platform/skeeto_player_resource.h"
#include <cassert>
#include <initializer_list>

struct Entity {
    int team, zombie, ability, weapon, state, target, observer, mode, pinned;
    unsigned char life, ghost, down;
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
static int reads, idle, take, owner;
static unsigned clockMs = 0xffffff00u;
static const char* weapon = "CRifle";
static const char* melee = "";
HWND g_gameHwnd = (HWND)1;
bool BackgroundConsoleOpen() { return false; }
bool SkeetoSettingsRegister(const SkeetoSettingsModule&) { return true; }
int EngLocal() { return 1; }
void* EntGet(int i) { ++reads; return i > 0 && i < 50 ? &slots[i] : nullptr; }
void* EntFromHandleStrict(int h) { return EntGet(h - 4096); }
int EntIndexFromHandle(int h) { return EntFromHandleStrict(h) ? h & 4095 : 0; }
const char* EntNetClassName(int i) { return i == 40 || i == 42 ? "CTongue" : weapon; }
void TeamHudFillMeleeStem(int, char* out, int n, bool) { strcpy_s(out, n, melee); }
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
#define GetForegroundWindow() g_gameHwnd
#define GetTickCount() clockMs
#include "clientux/combat/skeeto_tongue_watch.cpp"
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
    player.team = 2;
    player.weapon = 4096 + 41;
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
    tip.state = 4; player.mode = 0; tick();
    owner = 104; player.mode = 5; tick();
    assert(!take);
    owner = 101; tick(); tick(200);
    assert(take == 1);
    TongueDodgeOnSwap(101, 102, true); tick(500);
    assert(take == 1);
    player.team = 2; fire();
    player.team = 1; tip.state = 0; tick();  // Missing event and no observer target.
    player.observer = 8194; tick();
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
    tip.state = 4; player.team = 1; tick(240);
    assert(take == 3 && !TongueDodgeAllowsMacroIdle(false));
    slots[42].state = 4; tick(); assert(take == 4);
    TongueDodgeOnSwap(101, 102, true);

    // If idle reload started first, dodge takes over its existing request.
    player.team = 2;
    assert(TongueDodgeAllowsMacroIdle(true));
    fire(); assert(idle == 6 && !TongueDodgeAllowsMacroIdle(false));
    player.team = 1; tip.state = 4; tick(); assert(take == 5);
}
