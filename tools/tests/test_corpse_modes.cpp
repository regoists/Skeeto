// Each case drives production menu branches, INI rows and timer code.
// Keep engine effects observable without creating entities or running commands.
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "settings/skeeto_settings_registry.cpp"
#include "settings/skeeto_settings_fields.cpp"
#include "shared/skeeto_render_effects.h"
#include <atomic>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>

static std::string calls, message;
static bool ownsLimits;
static int fires, g_dissPendingN;
static DWORD now = 100;
static std::atomic_bool g_run{true};
static void* g_engine = &now;
static bool EngInGame() { return true; }
static bool SkeetoFeaturesOn() { return true; }
static bool DissEffectsHoldRagdoll() { return false; }
void ClientUxFireDestroyRagdolls() { ++fires; }
bool ClientUxCorpseLimitOwned() { calls += '?'; return ownsLimits; }
void ClientUxApplyNoCorpseCvars(bool force) { assert(force); calls += 'A'; }
static void ClientUxDropNoCorpseKind(bool si) { calls += si ? 'S' : 'C'; }
static void ClientUxReleaseNoCorpseTracks() { calls += 'R'; }
static void SaveSettings() { calls += 'W'; }
static void EngClientCmd(const char* cmd) { assert(!strcmp(cmd, "play buttons/button14")); calls += 'B'; }
static bool MenuSelectChoice(int) { calls += 'Q'; return true; }
static void Log(const char* text, ...) {
    char line[128];
    va_list args;
    va_start(args, text);
    vsnprintf(line, sizeof(line), text, args);
    va_end(args);
    message = line;
    calls += 'L';
}

#define GetTickCount() (now)
// @production
#undef GetTickCount

static unsigned state() {
    return unsigned(g_optClientNoCorpseSi) | (g_optClientNoCorpseCi << 1) |
           (g_optClientCorpseDissolve << 2) | (g_optClientCorpseDissolveCi << 3) |
           (g_optClientDissolveRagClean << 4);
}

static void checkMenu() {
    using Combat = CombatVisualMenuAction;
    using Diss = DissolveMenuAction;
    constexpr const char* keys[] = {"clientNoCorpseSi", "clientNoCorpseCi", "clientCorpseDissolveSi",
                                     "clientCorpseDissolveCi", "clientDissolveRagClean"};
    // Include conflicting raw inputs before normalization, with both ownership states.
    for (unsigned before = 0; before < 32; ++before) for (bool owned : {false, true})
    for (unsigned action = 0; action < 5; ++action) {
        g_optClientNoCorpseSi = before & 1;
        g_optClientNoCorpseCi = before & 2;
        g_optClientCorpseDissolve = before & 4;
        g_optClientCorpseDissolveCi = before & 8;
        g_optClientDissolveRagClean = before & 16;
        calls.clear();
        ownsLimits = owned;
        if (action < 2) assert(CombatKey(action ? Combat::ToggleNoCorpseCi : Combat::ToggleNoCorpseSi));
        else assert(DissolveKey(action == 2 ? Diss::ToggleSi : action == 3 ? Diss::ToggleCi : Diss::ToggleRagClean));

        const unsigned bit = 1u << action;
        const bool enable = !(before & bit);
        const unsigned sameGroup = (action & 1) ? 2u : 1u;
        const bool otherHidden = (before & (3u ^ sameGroup)) != 0;
        unsigned expected = before ^ bit;
        if (enable && action < 4) expected &= ~(1u << (action ^ 2));
        assert(state() == expected);
        const std::string drop = (action & 1) ? "C" : "S";
        const auto release = drop + (otherHidden ? "" : "R");
        std::string trace;
        if (action < 2) trace = "LA" + (enable ? std::string{} : release);
        else if (action < 4) {
            if (enable && (before & sameGroup)) trace = release;
            if (!otherHidden) trace += '?';
            if (otherHidden || owned) trace += 'A';
            trace += 'L';
        } else trace = "L";
        assert(calls == trace + "WB");
        assert(message == std::string("menu: ") + keys[action] + (enable ? "=1" : "=0"));
    }
    calls.clear();
    assert(DissolveKey(Diss::AdjustMs) && DissolveKey(Diss::CycleType) && calls == "QQ");
}

static void checkSettings() {
    calls.clear();
    for (unsigned bits = 0; bits < 8; ++bits) for (int ci : {1, 0, -1}) {
        SkeetoSettingsResetAll();
        assert(state() == 0);
        if (ci >= 0) SkeetoSettingsLoadLine(ci ? "client_corpse_dissolve_ci=1" : "client_corpse_dissolve_ci=0");
        if (bits & 4) SkeetoSettingsLoadLine("client_corpse_dissolve=1");
        if (bits & 2) SkeetoSettingsLoadLine("client_no_corpse_ci=1");
        if (bits & 1) SkeetoSettingsLoadLine("client_no_corpse_si=1");
        NoCorpseSettingsLoadEnd();
        const unsigned siOption = (bits & 4) ? 4 : bits & 1;
        const unsigned ciOption = (ci < 0 ? bits & 4 : ci) ? 8 : bits & 2;
        assert(state() == (siOption | ciOption) && calls.empty());
    }
    SkeetoSettingsResetAll();
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    assert(!strcmp(out.Data(), "client_no_corpse_si=0\nclient_no_corpse_ci=0\nclient_corpse_dissolve=0\n"
                   "client_corpse_dissolve_ci=0\nclient_corpse_dissolve_type=2\nclient_corpse_dissolve_ms=550\n"
                   "client_dissolve_rag_clean=0\nscript_incap_roll=0\nscript_scorch=0\n"));
}

int main() {
    checkMenu();
    checkSettings();
    // No intervening Paint. Neither toggling off nor resetting may keep the old deadline.
    for (bool reset : {false, true}) {
        assert(DissolveKey(DissolveMenuAction::ToggleRagClean));
        ClientUxDissolveRagCleanPump();
        ++now;
        if (reset) SkeetoSettingsResetAll();
        else assert(DissolveKey(DissolveMenuAction::ToggleRagClean));
    }
    SkeetoSettingsLoadLine("client_dissolve_rag_clean=1");
    ClientUxDissolveRagCleanPump();
    assert(fires == 3);
    puts("PASS corpse modes: 320 action traces, 24 loads, serialization and immediate re-enable");
}
