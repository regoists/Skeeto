#include "clientux/combat/skeeto_tongue_dodge.h"
#include "clientux/combat/skeeto_tongue_watch.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_game_window.h"
#include "bus/skeeto_host.h"
#include "hud/satellite/skeeto_hud.h"
#include "platform/skeeto_player_resource.h"
#include "settings/skeeto_settings_registry.h"
#include "ui_main/skeeto_mainui_background.h"
#include <cstring>

namespace {
bool enabled = false;
int tipTarget = -1;
const SkeetoSettingsField fields[] = { SkeetoField("client_tongue_dodge", enabled) };
struct Register {
    Register() { SkeetoSettingsRegisterFields("tongue_dodge", fields); }
} registration;

// The game thread owns both the Paint pump and the replacement events.
// Never send a delayed blind click. spec_next would cycle an ordinary spectator.
struct Handoff {
    int playerUid, botUid;
    int target;
    unsigned requested, lastAttempt, attempts;
};
Handoff pending{};
unsigned macroIdleAt;
bool macroIdleRequested;
struct Launch {
    int ability;
    bool handled; // One request per extension, including a server refusal.
};
Launch launches[tongue_watch::MaxPlayers + 1]{};

bool WeaponAllowsDodge(void* survivor) {
    int handle;
    if (!EntRead(survivor, g_offActiveWeapon, &handle) || !EntFromHandleStrict(handle)) return false;
    const int slot = handle & 0xFFF;
    const char* name = EntNetClassName(slot);
    if (!name || !*name || strstr(name, "Chainsaw")) return false;
    if (!strstr(name, "Melee")) return true;

    // Only known blunt weapons opt in. Unknown/custom melee models may cut
    // the tongue, as can the pitchfork outside the trainer's timing table.
    char stem[32]{};
    TeamHudFillMeleeStem(slot, stem, sizeof(stem));
    constexpr const char* blunt[] = {"baseball_bat", "cricket_bat", "electric_guitar",
        "frying_pan", "golfclub", "shovel", "tonfa", "riotshield"};
    for (auto value : blunt) if (!strcmp(stem, value)) return true;
    return false;
}

// Only use a CTongue belonging to the current live Smoker in this slot.
bool Flying(const tongue_watch::Smoker& smoker, int& target) {
    int ability;
    void* entity = EntGet(smoker.slot);
    if (entity != smoker.identity || !tongue_watch::Live(entity)
        || !EntRead(entity, g_offCustomAbility, &ability)) return false;
    void* tongue = EntFromHandleStrict(ability);
    if (!tongue) return false;
    auto& launch = launches[smoker.slot];
    if (launch.ability != ability) {
        const char* cls = EntNetClassName(ability & 0xFFF);
        if (!cls || strcmp(cls, "CTongue")) return false;
        launch = {ability, false};
    }
    int state;
    if (!EntRead(tongue, g_offTongueStateNv, &state)) return false;
    if (state != tongue_watch::Extending) {
        launch.handled = false;
        return false;
    }
    return EntRead(tongue, tipTarget, &target);
}

bool StillFlying(unsigned now) {
    // A second tongue may still be following the same survivor when the
    // first drops. Returning while either is in flight makes us eligible again.
    const auto& roster = tongue_watch::Candidates(now);
    for (int i = 0; i < roster.count; ++i) {
        int target;
        if (Flying(roster.entries[i], target) && target == pending.target) return true;
    }
    return false;
}

void Resume(unsigned now, int local, void* me, int team) {
    const unsigned age = now - pending.requested;
    if (age >= 2500u || (team != 1 && team != 2)
        || (team == 2 && (pending.attempts || (!pending.botUid && age >= 1000u)))) {
        pending = {};
        return;
    }
    // player_bot_replace can precede both team replication and SetHumanSpectator.
    if (team != 1 || (pending.attempts && now - pending.lastAttempt < 350u)) return;
    if (age < 1500u && StillFlying(now)) return;
    if (EngPlayerForUserID(pending.playerUid) != local
        || !TabPrOwnIdleBot(me, pending.playerUid, pending.botUid)) return;
    pending.lastAttempt = now;
    if (++pending.attempts == 2) pending = {};
    EngClientCmdUnrestricted("spec_next");
}

void Observe(unsigned now, int local, void* me, bool allowStart) {
    const auto& roster = tongue_watch::Candidates(now);
    for (int i = 0; i < roster.count; ++i) {
        const auto& smoker = roster.entries[i];
        auto& launch = launches[smoker.slot];
        int target;
        if (!Flying(smoker, target) || launch.handled) continue;
        // m_potentialTarget can change during flight. CTongue fixes the actual
        // victim in m_currentTipTarget at launch, including on harder AI settings.
        if (EntFromHandleStrict(target) != me) continue;
        launch.handled = true;
        if (!allowStart || !g_gameHwnd || GetForegroundWindow() != g_gameHwnd
            || BackgroundConsoleOpen() || tongue_watch::Controlled(me)
            || !WeaponAllowsDodge(me)) continue;
        // Resource discovery advances one bounded batch per Paint.
        if (!TabPrCanCheckIdleOwner()) {
            launch.handled = false;
            return;
        }
        PlayerInfo info{};
        if (!EngPlayerInfo(local, &info) || info.userid <= 0 || PlayerInfoIsBot(info)) continue;
        pending = {info.userid, 0, target, now};
        if (!macroIdleRequested) EngClientCmdUnrestricted("go_away_from_keyboard");
        macroIdleRequested = false;
        return;
    }
}
} // namespace

bool TongueDodgeEnabled() { return enabled; }

void TongueDodgeToggle() {
    enabled = !enabled;
    TongueDodgeReset();
}

void TongueDodgeResolve(int currentTipTarget) { tipTarget = currentTipTarget; }

void TongueDodgeReset() {
    pending = {};
    macroIdleRequested = false;
    memset(launches, 0, sizeof(launches));
}

bool TongueDodgeAllowsMacroIdle(bool starting) {
    if (!enabled) return true;
    if (pending.playerUid) return false;
    macroIdleRequested = starting;
    if (starting) macroIdleAt = GetTickCount();
    return true;
}

void TongueDodgeOnSwap(int playerUid, int botUid, bool takeover) {
    if (!pending.playerUid || playerUid != pending.playerUid) return;
    if (takeover || (pending.botUid && pending.botUid != botUid)) pending = {};
    else if (botUid > 0) pending.botUid = botUid;
}

void TongueDodgePump(bool inPlay, bool allowStart) {
    if (!enabled) return;
    if (!inPlay || tipTarget < 0) {
        pending = {};
        macroIdleRequested = false;
        return;
    }
    const int local = EngLocal();
    void* me = local > 0 ? EntGet(local) : nullptr;
    int team;
    if (!EntRead(me, g_offTeam, &team)) return;
    const unsigned now = GetTickCount();
    if (macroIdleRequested && (team != 2 || now - macroIdleAt >= 1000u)) macroIdleRequested = false;
    if (pending.playerUid) {
        Resume(now, local, me, team);
        return;
    }
    unsigned char life;
    if (team == 2 && EntRead(me, g_offLifeState, &life) && !life)
        Observe(now, local, me, allowStart);
}
