// Replay the console, settings menu and homepage with a deterministic media backend.
#define NOMINMAX
#include "menu/pages/skeeto_background_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "settings/skeeto_background_settings.h"
#include "platform/skeeto_background.h"
#include "ui_main/skeeto_background_controls.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_owned_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "settings/skeeto_settings_registry.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

int g_menuPage = kMenuPageBackgroundEngine, g_menuSub = 0;
std::atomic_bool g_backgroundCoreInitialized{false}, g_backgroundShutdownPending{false};

static std::string events, echo;
static int selected, count, fit, mode, volume;
static const char* current = "new";

void MenuNavigate(int, int, int, int) { assert(false); }
bool MenuSelectChoice(int digit) { selected = digit; return true; }
int MenuChoiceDigit() { return selected; }
void ConEcho(const char* text) { echo = text; events += "echo "; }
void SaveSettings() { events += "save "; }
void Log(const char*, ...) { events += "log "; }
void EngClientCmd(const char* text) {
    if (!strcmp(text, "play buttons/button10")) events += "deny ";
    else { assert(!strcmp(text, "play buttons/button14")); events += "accept "; }
}
void EngClientCmdUnrestricted(const char* text) { events += text; }
void MainUiSharedSettingsChanged() { events += "defer "; }
void BackgroundApplyConfig() {
    events += "apply ";
    if (!g_backgroundShutdownPending) g_backgroundCoreInitialized = g_optBackgroundEngine;
}
int SkeetoBackgroundCount() { assert(!g_backgroundShutdownPending); return count; }
bool SkeetoBackgroundScan() { events += "scan "; return count != 0; }
bool SkeetoBackgroundReload() { events += "reload "; return count != 0; }
bool SkeetoBackgroundStep(int dir) { events += dir > 0 ? "next " : "prev "; return count != 0; }
const char* SkeetoBackgroundCurrentId() { events += "id "; return current; }
const char* SkeetoBackgroundCurrentName() { return "movie"; }
void SkeetoBackgroundSetRandomStart(bool on) { events += on ? "random " : "ordered "; }
void SkeetoBackgroundSetMp4Advance(int value) { mode = value; events += "mode "; }
void SkeetoBackgroundSetFit(int value) { fit = value; events += "fit "; }
void SkeetoBackgroundSetVolume(int value) { volume = value; events += "volume "; }
static int nativeVolume, registrations;
static std::uint32_t deadline;
void* RegisterSkeetoOwnedIntConVar(const char* name, const char*, int value, const char*, int lo, int hi) {
    ++registrations;
    assert(!strcmp(name, "skeeto_background_volume") && lo == 0 && hi == 100);
    nativeVolume = value;
    return &nativeVolume;
}
bool SkeetoOwnedConVarSetInt(void* var, int value) {
    assert(var == &nativeVolume);
    events += "flush ";
    nativeVolume = value;
    return true;
}
int ConVarReadIntBounded(void* var, int lo, int hi) {
    assert(var == &nativeVolume && lo == 0 && hi == 100);
    events += "read ";
    return nativeVolume;
}
void RequestDeferredSettingsSave(std::uint32_t at) { deadline = at; events += "defer "; }

#include "background_handlers.inc"

static void Expect(const char* value) {
    if (events != value) fprintf(stderr, "Expected '%s', saw '%s'\n", value, events.c_str());
    assert(events == value);
    events.clear();
}

int main() {
    SkeetoSettingsSnapshot snapshot;
    assert(SkeetoSettingsSaveAll(snapshot));
    assert(!strcmp(snapshot.Data(), "background_engine=0\nbackground_random_start=0\n"
        "background_mp4_advance=1\nbackground_id=@auto\nbackground_fit=-1\nbackground_volume=100\n"));
    SkeetoSettingsLoadLine("background_id=old");
    SkeetoSettingsLoadLine("background_volume=95");
    SkCmd_BackgroundNext(nullptr);
    assert(echo.find("OFF") != std::string::npos);
    Expect("echo ");
    assert(BackgroundEngineMenuKey(2) && !selected);
    Expect("deny ");
    SkCmd_BackgroundToggle(nullptr);
    assert(g_optBackgroundEngine && echo.find("ON") != std::string::npos);
    Expect("apply scan save echo ");
    assert(BackgroundEngineMenuKey(2) && selected == 2);
    assert(BackgroundEngineMenuAdjust(-1));
    Expect("prev deny ");
    assert(!strcmp(g_backgroundId, "old"));
    count = 2;
    assert(BackgroundEngineMenuAdjust(-1));
    Expect("prev id save log accept ");
    assert(!strcmp(g_backgroundId, "new"));
    current = "next";
    SkCmd_BackgroundNext(nullptr);
    Expect("next id save echo ");
    assert(!strcmp(g_backgroundId, "next") && echo.find("movie") != std::string::npos);
    count = 0;
    SkCmd_BackgroundNext(nullptr);
    Expect("next echo ");
    assert(!strcmp(g_backgroundId, "next"));
    current = nullptr;
    SkCmd_BackgroundReload(nullptr);
    Expect("reload id save echo ");
    assert(!*g_backgroundId);
    current = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    assert(BackgroundEngineMenuKey(7));
    Expect("reload id save log accept ");
    assert(strlen(g_backgroundId) == 63 && !strncmp(g_backgroundId, current, 63));

    Home(14); Expect("skeeto_background_toggle");
    Home(15); Expect("skeeto_background_next");
    assert(BackgroundEngineMenuKey(3) && BackgroundEngineMenuAdjust(-1));
    assert(fit == SKEETO_BG_STRETCH && g_backgroundFit == fit);
    Expect("fit save log accept ");
    Home(16); Expect("fit defer ");
    assert(fit == -1 && g_backgroundFit == -1);
    current = "random";
    Home(17); Expect("random defer ");
    assert(g_optBackgroundRandomStart && strlen(g_backgroundId) == 63);
    assert(BackgroundEngineMenuKey(5));
    Expect("ordered id save log accept ");
    assert(!g_optBackgroundRandomStart && !strcmp(g_backgroundId, current));
    Home(18); Expect("mode defer ");
    assert(mode == SKEETO_BG_MP4_RANDOM && g_optBackgroundMp4Advance == mode);
    Home(18); Expect("mode defer ");
    assert(mode == SKEETO_BG_MP4_LOOP);
    assert(BackgroundEngineMenuKey(6) && BackgroundEngineMenuAdjust(-1));
    Expect("mode save log accept ");
    assert(mode == SKEETO_BG_MP4_RANDOM);
    BackgroundSyncVolumeFromConVar();
    Expect("");
    RegisterSkeetoBackgroundVolumeConVar();
    RegisterSkeetoBackgroundVolumeConVar();
    assert(registrations == 1 && nativeVolume == 95);
    assert(BackgroundEngineMenuKey(4) && BackgroundEngineMenuAdjust(1));
    Expect("volume save log accept ");
    assert(g_backgroundVolume == 100 && volume == 100);

    assert(nativeVolume == 95);
    BackgroundFlushVolumeConVar();
    BackgroundFlushVolumeConVar();
    Expect("flush ");
    assert(nativeVolume == 100);
    BackgroundSyncVolumeFromConVar();
    nativeVolume = -1;
    BackgroundSyncVolumeFromConVar();
    nativeVolume = 101;
    BackgroundSyncVolumeFromConVar();
    Expect("read read read ");
    assert(g_backgroundVolume == 100);
    nativeVolume = 77;
    const DWORD start = GetTickCount();
    BackgroundSyncVolumeFromConVar();
    Expect("read volume defer ");
    assert(g_backgroundVolume == 77 && volume == 77);
    assert(DWORD(deadline - start - 800) <= DWORD(GetTickCount() - start));

    g_backgroundShutdownPending = true;
    assert(BackgroundEngineMenuKey(5));
    Expect("save log accept ");
    assert(g_optBackgroundRandomStart && !strcmp(g_backgroundId, "random"));
    Home(17);
    Expect("defer ");
    Home(18);
    Expect("defer ");
    assert(mode == SKEETO_BG_MP4_RANDOM && g_optBackgroundMp4Advance == SKEETO_BG_MP4_LOOP);
    assert(BackgroundEngineMenuKey(7));
    Expect("deny ");
    SkCmd_BackgroundReload(nullptr);
    Expect("echo ");
    assert(BackgroundEngineMenuKey(1));
    Expect("apply save log accept ");
    assert(BackgroundEngineMenuKey(1));
    Expect("apply save log accept ");
    g_backgroundCoreInitialized = false;
    Home(17); Home(18);
    Expect("defer defer ");
    assert(g_optBackgroundRandomStart && g_optBackgroundMp4Advance == SKEETO_BG_MP4_SEQUENTIAL);
    // The worker released the old core but Paint has not resumed playback.
    g_backgroundShutdownPending = false;
    current = "";
    assert(BackgroundEngineMenuKey(5));
    Expect("save log accept ");
    assert(!g_optBackgroundRandomStart && !strcmp(g_backgroundId, "random"));
    assert(BackgroundEngineMenuKey(1) && !g_optBackgroundEngine);
    Expect("apply save log accept ");
    assert(BackgroundEngineMenuKey(5));
    Expect("id save log accept ");
    assert(g_optBackgroundRandomStart && !*g_backgroundId);
    puts("PASS background command, menu and homepage transitions, persistence and handoff");
}
