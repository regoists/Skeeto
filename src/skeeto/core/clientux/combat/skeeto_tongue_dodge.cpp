#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_engine_trace.h"
#include "bus/helpers/skeeto_network_channel.h"
#include "shared/skeeto_runtime.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "bus/engine/skeeto_netvars.h"
#include "clientux/combat/skeeto_tongue_dodge.h"
#include "clientux/combat/skeeto_tongue_watch.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_game_window.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "platform/skeeto_player_resource.h"
#include "settings/skeeto_settings_registry.h"
#include "ui_main/skeeto_mainui_background.h"
#include "shared/skeeto_trace_types.h"
#include <cmath>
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
    unsigned requested, idleSince, lastAttempt, attempts;
};
Handoff pending{};
unsigned macroIdleAt;
bool macroIdleRequested;
struct Flight {
    int target;
    float tip[3];
    float stamp, speed, lead, gap, eta;
    bool imminent;
};
struct Launch {
    int ability;
    bool handled; // One request per extension, including a server refusal.
    Flight flight;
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
    ReadMeleeStem(slot, stem, sizeof(stem));
    constexpr const char* blunt[] = {"baseball_bat", "cricket_bat", "electric_guitar",
        "frying_pan", "golfclub", "shovel", "tonfa", "riotshield"};
    for (auto value : blunt) if (!strcmp(stem, value)) return true;
    return false;
}

// Only use a CTongue belonging to the current live Smoker in this slot.
void* Flying(const tongue_watch::Smoker& smoker, int& target) {
    int ability;
    void* entity = EntGet(smoker.slot);
    if (entity != smoker.identity || !tongue_watch::Live(entity)
        || !EntRead(entity, g_offCustomAbility, &ability)) return nullptr;
    void* tongue = EntFromHandleStrict(ability);
    if (!tongue) return nullptr;
    auto& launch = launches[smoker.slot];
    if (launch.ability != ability) {
        const char* cls = EntNetClassName(ability & 0xFFF);
        if (!cls || strcmp(cls, "CTongue")) return nullptr;
        launch = {ability};
    }
    int state;
    if (!EntRead(tongue, g_offTongueStateNv, &state)) return nullptr;
    if (state != tongue_watch::Extending) {
        if (launch.handled || launch.flight.target) launch = {ability};
        return nullptr;
    }
    return EntRead(tongue, tipTarget, &target) ? tongue : nullptr;
}

// Paint sees a snapshot after input. ClientCmd queues the idle command, and
// stock servers apply it in PreThink. High packet rates do not remove those
// stages. Keep 150 ms at normal rates, plus RTT and any slower packet cadence.
constexpr float normalPeriod = 1.f / 30.f;
void SampleLead(Flight& f) {
    f.lead = 0.150f;
    f.gap = normalPeriod;
    void* channel = EngNetChanFromClient();
    if (!channel) return;
    const float rtt = NetGraphHudChanFloat(channel, 10, 0, 0.f, 1.f);
    if (rtt > 0.f) f.lead += rtt;
    const auto interval = [channel](int flow) {
        const float pps = NetGraphHudChanFloat(channel, 14, flow, 10.f, 1000.f);
        return pps > 0.f && pps < 30.f ? 1.f / pps : normalPeriod;
    };
    f.lead += interval(0) - normalPeriod;
    f.gap = interval(1);
}

float Distance(const float* a, const float* b) {
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x*x + y*y + z*z);
}

bool NearImpact(Flight& f, void* tongue, int target, void* me) {
    float tip[3], eye[3], view[3];
    if (!EntReadBlock(tongue, g_offTongueTipPos, tip, sizeof(tip))) return false;
    if (f.target == target && !memcmp(f.tip, tip, sizeof(tip))) return f.imminent;
    if (!EntReadBlock(me, g_offOrigin, eye, sizeof(eye))
        || !EntReadBlock(me, g_offViewOffset, view, sizeof(view))) return false;
    eye[2] += view[2]; // CTongue follows EyePositionZOnly, even in third person.
    const float distance = Distance(tip, eye);
    if (!std::isfinite(distance)) return false;

    // tongue_fly_speed is server-only. Measure actual travel in server time;
    // repeated Paint calls on a single snapshot must not advance the tongue.
    const float stamp = EngLastTimeStamp();
    if (f.target != target) {
        f = {};
        f.target = target;
        SampleLead(f);
    } else if (f.stamp > 0.f && stamp > f.stamp) {
        const float dt = stamp - f.stamp;
        // Low frame rates can skip several snapshots even on a local server.
        if (dt > f.gap) f.gap = dt < 0.100f ? dt : 0.100f;
        const float measured = Distance(tip, f.tip) / dt;
        if (measured > 0.f && std::isfinite(measured))
            f.speed = f.speed > 0.f ? 0.70f * f.speed + 0.30f * measured : measured;
    }
    memcpy(f.tip, tip, sizeof(tip));
    f.stamp = stamp;
    f.imminent = false;

    // Use the stock speed only until two distinct samples are available.
    // Project player motion along the remaining segment, not total run speed.
    float closing = f.speed > 0.f ? f.speed : 1000.f;
    float velocity[3];
    if (distance > 5.f && EntReadBlock(me, g_offAbsVelocity, velocity, sizeof(velocity))) {
        for (int i = 0; i < 3; ++i) closing += (tip[i] - eye[i]) * velocity[i] / distance;
    }
    if (distance > 5.f && !(closing > 0.f)) return false;
    f.eta = distance > 5.f ? (distance - 5.f) / closing : 0.f;
    if (f.eta > f.lead + (f.gap - normalPeriod)) return false;

    // Reject solid world geometry on the last segment. Let the server handle
    // breakable entities and other players; grates do not stop a flying tongue.
    constexpr unsigned travel = kContentsSolid | kContentsWindow | kContentsMoveable
        | kContentsMonster | 0x2000u; // CONTENTS_IGNORE_NODRAW_OPAQUE
    TraceResultPod hit{};
    f.imminent = EngTraceLineWorld(tip, eye, travel, &hit)
        && !hit.startsolid && !hit.allsolid && hit.fraction == 1.f;
    return f.imminent;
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
    // A late idle confirmation must still leave time for the hold and retry.
    const unsigned age = now - (pending.idleSince ? pending.idleSince : pending.requested);
    if (age >= 2500u || (team != 1 && team != 2)
        || (team == 2 && (pending.idleSince || (!pending.botUid && age >= 1000u)))) {
        pending = {};
        return;
    }
    // player_bot_replace can precede both team replication and SetHumanSpectator.
    if (team != 1) return;
    // Start the half second when the spectator state arrives, not on command send.
    if (!pending.idleSince) {
        pending.idleSince = now;
        Log("[TongueDodge] idle confirmed after %ums", age);
    }
    const unsigned idleMs = now - pending.idleSince;
    if (idleMs < 500u || (pending.attempts && now - pending.lastAttempt < 350u)) return;
    // Keep the existing flight timeout: a stale snapshot must not strand us in idle.
    if (idleMs < 1500u && StillFlying(now)) return;
    if (EngPlayerForUserID(pending.playerUid) != local
        || !TabPrOwnIdleBot(me, pending.playerUid, pending.botUid)) return;
    pending.lastAttempt = now;
    if (++pending.attempts == 2) pending = {};
    EngClientCmdUnrestricted("spec_next");
}

void Observe(unsigned now, int local, void* me, bool allowStart) {
    const auto& roster = tongue_watch::Candidates(now);
    bool warming = false;
    for (int i = 0; i < roster.count; ++i) {
        const auto& smoker = roster.entries[i];
        auto& launch = launches[smoker.slot];
        int target;
        void* tongue = Flying(smoker, target);
        if (!tongue || launch.handled) continue;
        // m_potentialTarget can change during flight. CTongue fixes the actual
        // victim in m_currentTipTarget at launch, including on harder AI settings.
        if (EntFromHandleStrict(target) != me) continue;
        // An idle macro already sent the command. Only take over its return.
        auto& flight = launch.flight;
        const bool first = flight.target != target;
        if (!macroIdleRequested && !NearImpact(flight, tongue, target, me)) {
            // Start bounded player-resource discovery while the tongue is still far away.
            if (first && flight.target && !warming) {
                TabPrCanCheckIdleOwner();
                warming = true;
            }
            continue;
        }
        launch.handled = true;
        if (!allowStart) continue;
        const HWND game = ResolveGameWindow(GameWindowLookup::Published);
        if (!game || GetForegroundWindow() != game
            || BackgroundConsoleOpen() || tongue_watch::Controlled(me)) continue;
        if (!WeaponAllowsDodge(me)) {
            Log("[TongueDodge] skip weapon smoker=%d", smoker.slot);
            continue;
        }
        if (!TabPrCanCheckIdleOwner()) {
            launch.handled = false;
            return;
        }
        PlayerInfo info{};
        if (!EngPlayerInfo(local, &info) || info.userid <= 0 || PlayerInfoIsBot(info)) continue;
        pending = {info.userid, 0, target, now};
        // A single decision per extension. Never log every Paint or tip sample.
        if (macroIdleRequested) {
            Log("[TongueDodge] using macro idle smoker=%d", smoker.slot);
        } else {
            EngClientCmdUnrestricted("go_away_from_keyboard");
            Log("[TongueDodge] request idle smoker=%d eta=%.0fms lead=%.0fms speed=%.0f",
                smoker.slot, flight.eta * 1000.f, (flight.lead + flight.gap - normalPeriod) * 1000.f,
                flight.speed > 0.f ? flight.speed : 1000.f);
        }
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
    if (!inPlay || tipTarget < 0 || !g_listenHost.load(std::memory_order_relaxed)) {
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
