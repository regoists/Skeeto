#include <Windows.h>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstring>

static DWORD tick = 1000;
#define GetTickCount() tick
// Compile the complete recovery owner with a deterministic clock.
#include "clientux/system/skeeto_idle_flashlight.cpp"
#undef GetTickCount
#include "menu/pages/skeeto_client_convenience_menu.h"

struct Pawn {
    int observer, effects, weapon;
    unsigned char incapacitated;
} pawn{};
int g_offActiveWeapon = offsetof(Pawn, weapon), g_offObserverMode = offsetof(Pawn, observer);
int g_offEffects = offsetof(Pawn, effects), g_offIsIncapacitated = offsetof(Pawn, incapacitated);
void* g_engine = &pawn;
std::atomic_bool g_run{true}, g_paintInGame{true}, g_mapEnterGameThreadResetPending{false};
std::atomic_int g_dbgLocalTeam{2}, g_dbgLifeState{0};
int g_localUserId = 7, light = 0, toggles = 0, shoulders = 0, firsts = 0, resyncs = 0;
bool playing = true, third = true, shoulder = true, normal = true;
float brightness = 0.25f;
bool gate = true;
int owner = 7, slots, viewWrites, viewReads, saves, confirms;
float yaw = 15;
bool SkeetoFeaturesOn() { return gate; }
bool EngDrawingLoading() { return false; }
void Log(const char*, ...) {}
void EngClientCmd(const char* cmd) {
    if (!strcmp(cmd, "impulse 100"))
        ++toggles;
    else if (!strcmp(cmd, "thirdpersonshoulder"))
        ++shoulders;
    else if (!strcmp(cmd, "firstperson"))
        ++firsts;
    else if (!strncmp(cmd, "slot", 4))
        ++slots;
    else if (!strcmp(cmd, "play buttons/button14"))
        ++confirms;
    else
        assert(false);
}
int EngLocal() { return 1; }
void* EntGet(int) {
    pawn.observer = playing ? 0 : 1;
    pawn.effects = light ? 4 : 0;
    return &pawn;
}
bool PtrCommitted(const void* p) { return p != nullptr; }
bool EntReadable(void* p) { return p == &pawn; }
bool EngPlayerInfo(int i, PlayerInfo* out) {
    out->userid = owner;
    return i == 1;
}
void RefreshLocalUserId() {}
int EntIndexFromHandle(int handle) { return handle; }
const char* EntNetClassName(int i) { return i == 3 ? "CRifle" : "CPistol"; }
void EngGetViewAngles(float* out) {
    ++viewReads;
    out[0] = out[2] = 0;
    out[1] = yaw;
}
void EngSetViewAngles(const float* in) {
    ++viewWrites;
    yaw = in[1];
}
bool SamplePlayingCamera(const void*, bool& a, bool& b) {
    a = third;
    b = shoulder;
    return normal;
}
void EngClientCmdUnrestricted(const char* cmd) {
    if (!strcmp(cmd, "firstperson; thirdpersonshoulder"))
        ++resyncs;
    else
        EngClientCmd(cmd);
}
bool UnlockConCommand(const char*, int, int) { return true; }
void* CvarFind(const char*) { return &brightness; }
bool CvarReadPair(void*, int*, float* f) {
    *f = brightness;
    return true;
}
CvarTextResult CvarSetNativeClientText(void*, const char* v, char*, size_t) {
    brightness = strtof(v, nullptr);
    return CvarTextResult::Applied;
}
void step(DWORD ms = 50) {
    tick += ms;
    IdlePersonRestorePump();
    IdleFlashlightPump();
}
void swap(bool back, int uid = 7) {
    const char* ev = back ? "bot_player_replace" : "player_bot_replace";
    IdlePersonRestoreOnSwap(ev, uid, 13);
    IdleFlashlightOnSwap(ev, uid, 13);
}

// Link the actual menu key handler. No unrelated menu action is expected.
int g_menuPage = kMenuPageClientConvenience, g_menuSub = 0, g_wmsMenuSel, g_clientFlashlightBrightnessQ;
wchar_t g_botNameMenuStatus[128];
bool g_optClientAutoClearDatacache, g_optClientDirectorHud, g_optWModelScale;
float g_optWModelScaleSi, g_optWModelScaleCommon;
bool g_optClientForceFog, g_optClientForceFarZ, g_optClientForceMeleeSwing, g_optClientForceFlashlight;
bool g_optClientDisableWeather, g_optClientFullbright, g_optClientNoGroundCorpses, g_optClientNoModelDecals;
void ClientUxApplyNoCorpseCvars(bool) { assert(false); }
void ClientUxApplyForceCvars(bool) { assert(false); }
void ClientUxApplyDirectorHud(bool) { assert(false); }
void MemoryHudToggleAutoClear() { assert(false); }
void MemoryHudRequestManualClear() { assert(false); }
void CfgOvLoadPreviewIfNeeded() { assert(false); }
void MenuNavigate(int, int, int, int) { assert(false); }
void SaveSettings() { ++saves; }
void menu(int digit) {
    int was = saves;
    assert(ClientConvenienceMenuKey(digit));
    assert(saves == was + 1 && confirms == saves);
}

static void CheckViewAndWeapon() {
    menu(3);
    IdleViewRestoreOnSwap("player_bot_replace", 7, 13);
    assert(IdleViewRestoreBusy()); // no playing sample yet
    menu(3);
    assert(!IdleViewRestoreBusy());

    menu(3);
    yaw = 23;
    IdleViewRestorePump();
    IdleViewRestorePump();
    assert(viewReads == 1);
    IdleViewRestoreOnSwap("player_bot_replace", 7, 13);
    yaw = 111;
    IdleViewRestoreOnSwap("bot_player_replace", 7, 13);
    tick += 99;
    IdleViewRestorePump();
    assert(!viewWrites && IdleViewRestoreBusy());
    ++tick;
    IdleViewRestorePump();
    assert(viewWrites == 1 && yaw == 23);
    menu(3);
    tick += 200;
    IdleViewRestorePump();
    assert(!IdleViewRestoreBusy() && viewWrites == 1);

    menu(4);
    pawn.weapon = 3;
    IdleWepRestorePump();
    IdleWepRestoreOnSwap("player_bot_replace", 7, 13);
    pawn.weapon = 4;
    IdleWepRestoreOnSwap("bot_player_replace", 7, 13);
    tick += 99;
    IdleWepRestorePump();
    assert(!slots);
    ++tick;
    IdleWepRestorePump();
    assert(slots == 1);
    menu(4);
    tick += 150;
    IdleWepRestorePump();
    assert(slots == 1);
}

static void CheckLampAndCamera() {
    SkeetoSettingsResetAll();
    assert(!g_idleRecovery.flashlight && !g_idleRecovery.person && !g_idleRecovery.view && !g_idleRecovery.weapon);
    menu(2);
    menu(9);
    // Missing baseline at first takeover must not poison the following cycle.
    playing = false;
    swap(true);
    step();
    playing = true;
    step();
    step();
    swap(false, 8);
    step();
    assert(brightness == 0.25f);
    playing = false;
    swap(false);
    assert(IdleFlashMuteActive());
    step();
    assert(brightness == 0.f);
    IdleFlashlightBrightWrite(0.75f);
    assert(brightness == 0.f);
    brightness = 0.25f;
    step();
    assert(brightness == 0.f);
    swap(true);
    step(300);
    assert(!shoulders && !toggles);
    playing = true;
    third = shoulder = false;
    normal = false;
    step(100);
    normal = true;
    step(100);
    step(100);
    assert(shoulders == 1 && !toggles && brightness == 0.f);
    // Stale OFF sample, delayed bot ON, delayed impulse acknowledgement.
    light = 1;
    step(100);
    assert(toggles == 1 && brightness == 0.f);
    third = shoulder = true;
    swap(true);
    step(100);
    step(100);
    assert(toggles == 1 && shoulders == 1);
    light = 0;
    step(100);
    assert(brightness == 0.f);
    step(100);
    assert(brightness == 0.75f && toggles == 1);
    assert(IdleFlashMuteActive());
    step(400);
    assert(!IdleFlashMuteActive());
    // No intervening Paint, state already correct. Hold through delayed updates.
    third = shoulder = false;
    step();
    step();
    swap(false);
    swap(true);
    step();
    third = shoulder = true;
    step(150);
    assert(firsts == 1);
    step(300);
    assert(brightness == 0.f);
    step(100);
    assert(brightness == 0.75f && toggles == 1 && firsts == 1);
    swap(false);
    step();
    assert(brightness == 0.f);
    IdleFlashlightRoundBoundary();
    step();
    assert(brightness == 0.75f && !IdleFlashMuteActive());
    swap(false);
    step();
    SkeetoSettingsLoadLine("client_idle_flashlight=0");
    step();
    assert(brightness == 0.75f);
    SkeetoSettingsLoadLine("client_idle_flashlight=1");
    light = 1;
    step();
    swap(false);
    step();
    assert(brightness == 0.75f);
    swap(true);
    step();
    light = 0;
    step(150);
    assert(toggles == 2);
    step(4100);
    assert(!IdleFlashlightStateLive());
    IdlePersonRestoreReset();
    step();
    third = shoulder = true;
    step();
    swap(false);
    playing = false;
    step();
    swap(true);
    playing = true;
    third = false;
    step();
    step(100);
    step(100);
    assert(resyncs == 1);
    // A round reset followed by a takeover before Paint must discard the old camera.
    IdlePersonRestoreReset();
    swap(true);
    step();
    step(150);
    assert(resyncs == 1);
    // Another idle before acknowledgement starts a new one-toggle budget.
    IdleFlashlightRoundBoundary();
    light = 0;
    step();
    swap(false);
    step();
    light = 1;
    swap(true);
    step();
    step(150);
    assert(toggles == 3);
    swap(false);
    step();
    swap(true);
    step();
    step(150);
    step(100);
    assert(toggles == 4);
    light = 0;
    step(100);
    step(100);
    assert(brightness == 0.75f);

    // A pin can end before its external camera blends back to the eyes.
    // Several consecutive external samples must not become shoulder intent.
    menu(2);
    shoulders = resyncs = firsts = 0;
    IdlePersonRestoreReset();
    step();
    third = shoulder = false;
    step();
    step();
    normal = false;
    third = true;
    step();
    step();
    normal = true;
    step();
    step();
    step();
    swap(false);
    playing = false;
    step();
    swap(true);
    playing = true;
    third = false;
    step();
    step(100);
    step(250);
    assert(!shoulders && !resyncs && !firsts);

    // The same passive camera can outlast takeover. Wait for it to end
    // before confirming or restoring the player's actual shoulder selection.
    third = shoulder = true;
    step();
    step();
    swap(false);
    playing = false;
    step();
    swap(true);
    playing = true;
    shoulder = false;
    step();
    step(150);
    step(250);
    assert(!shoulders && !resyncs && !firsts);
    third = false;
    step();
    step(100);
    assert(shoulders == 1);
    third = shoulder = true;
    step();
    step(250);
    assert(shoulders == 1 && !resyncs && !firsts);

    // Enabling while already pulled back gives no usable pre-idle sample.
    IdlePersonRestoreReset();
    step();
    shoulder = false;
    step();
    step();
    swap(false);
    swap(true);
    third = false;
    step();
    step(150);
    assert(shoulders == 1 && !resyncs && !firsts);

    // Menu disable releases a live brightness hold immediately, before Paint.
    menu(2);
    light = 0;
    step();
    swap(false);
    step();
    assert(brightness == 0.f);
    menu(2);
    assert(!IdleFlashMuteActive() && brightness == 0.75f);
    menu(9);
    assert(!g_idleRecovery.person);
}

int main() {
    CheckLampAndCamera();
    CheckViewAndWeapon();
}
