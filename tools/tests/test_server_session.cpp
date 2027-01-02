// Production server-session policy with deterministic engine observations and sinks.
#include "bus/engine/skeeto_server_rules.h"
#include "bus/helpers/skeeto_match_rules.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/skeeto_server_session.h"
#include "bus/skeeto_world_state.h"
#include "ui_main/skeeto_mainui_current_server.h"

#include <cassert>
#include <cstdio>
#include <string>
#include <thread>

std::atomic<DWORD> g_paintTid{GetCurrentThreadId()};
std::atomic_bool g_listenHost{false};
bool g_optNetGraphHud = true;
static int policy, observations, modeReads;
static const char* mode;
static std::string calls;

void Log(const char*, ...) {}
MatchMode ReadMatchMode() {
    ++modeReads;
    MatchMode sample;
    if (mode) strcpy_s(sample.name, mode);
    return sample;
}
int ReadClientSvPureMode() { ++observations; return policy; }
void MenuForceClose() { assert(!SkeetoFeaturesOn()); calls += "close "; }
void SktCvarSuspendLive() { calls += "suspend "; }
void SktCvarResumeLive() { assert(SkeetoFeaturesOn()); calls += "resume "; }
void NetGraphHudApplyVanilla(bool on) { calls += on ? "enable " : "disable "; }
void FreeCamEndSession() { calls += "camera "; }
void FpbEndSession() { calls += "body "; }
void BackgroundResetHoldBudget() { calls += "background "; }
void TpsAimRequestReset() { calls += "aim "; }
void LastMusicRequestReset() { calls += "music "; }
void ClientWorldInvalidateMap() { calls += "map "; }
void MainUiBattleOnDisconnect() { calls += "archive "; }
void LaserRoundRequestClear() { calls += "laser "; }
void WorldTankPredictClear() { calls += "tank "; }
void MainUiServerDisconnected() { calls += "server "; }
void EscUiSetServerMax(int count) { assert(!count); calls += "slots "; }

static void Check(const std::string& expected) {
    assert(observations == modeReads && calls == expected);
    calls.clear();
}

int main() {
    static const std::string leave = "camera body background aim music map archive laser tank slots server ";
    static const std::string lock = "close disable suspend ";
    assert(SkeetoFeaturesOn());
    ServerSessionPaint(false, false);
    assert(!observations);

    mode = "realism";
    ServerSessionOnSpawn(true);
    assert(SkeetoFeaturesOn() && calls.empty());
    ServerSessionPaint(true, false);
    assert(observations == 1 && g_worldHudRealism);
    Check(lock);
    ServerSessionPaint(true, false);
    assert(observations == 1 && !SkeetoFeaturesOn());
    ServerSessionPaint(true, true);
    assert(observations == 2);
    Check("");

    // A worker cannot consume a queued event, touch live cvars or run disconnect cleanup.
    std::thread foreign([] {
        ServerSessionOnSpawn(true);
        ServerSessionOnSpawn(false);
        ServerSessionPaint(true, true);
        ServerSessionPaint(false, false);
    });
    foreign.join();
    assert(observations == 2 && !SkeetoFeaturesOn());
    Check("");
    mode = nullptr;
    ServerSessionPaint(true, true);
    assert(observations == 3 && !g_worldHudRealism && SkeetoFeaturesOn());
    Check("resume enable ");
    ServerSessionPaint(false, false);
    Check(leave);

    for (bool host : {false, true}) for (bool vanilla : {false, true}) {
        for (int observed : {-2, 0, 1, 2}) {
            g_listenHost = host;
            policy = observed;
            mode = "coop";
            const bool restricted = !host && (vanilla || observed > 0);
            const int before = observations;
            ServerSessionOnSpawn(vanilla);
            ServerSessionPaint(true, true);
            assert(SkeetoFeaturesOn() == !restricted);
            Check(restricted ? lock : "");
            for (int i = 0; i < 1024; ++i) ServerSessionPaint(true, true);
            assert(observations == before + 1);
            ServerSessionRecheckPolicy("level_init");
            assert(observations == before + 2);
            Check("");
            ServerSessionPaint(false, false);
            assert(SkeetoFeaturesOn() && !g_worldHudRealism);
            Check((restricted ? "resume " : "") + leave);
            ServerSessionPaint(false, false);
            Check("");
        }
    }

    g_listenHost = false;
    policy = 0;
    g_optNetGraphHud = false;
    ServerSessionPaint(true, true); // No stale vanilla bit after disconnect.
    Check("");
    ServerSessionOnSpawn(true);
    ServerSessionPaint(true, true);
    Check(lock);
    ServerSessionOnSpawn(false);
    ServerSessionPaint(true, true);
    Check("resume ");
    std::puts("PASS server session: remote policy, local host, event coalescing, Paint thread, level reset, disconnect");
}
