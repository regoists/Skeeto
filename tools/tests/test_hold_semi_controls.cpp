#include "bus/commands/skeeto_skcmd_hold_viewmodel.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "clientux/system/skeeto_hold_to_fire.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include <cassert>
#include <cstring>
#include <string>

static DWORD tick = 1000;
#define GetTickCount() tick
#include "hold_controls.inc"
#undef GetTickCount

int g_menuPage = kMenuPageHoldSemiSetup, g_menuSub = 0;
static int choice, saves, deferred, confirms, back, argc;
static DWORD deadline;
static std::string echo;
static const char* arg;
int CmdArgC(const int*) { return argc; }
const char* CmdArg(const int*, int i) { assert(i == 1); return arg; }
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int digit) { choice = digit; return true; }
void MenuNavigate(int page, int, int, int) { g_menuPage = page; }
void Log(const char*, ...) {}
void EngClientCmd(const char* cmd) {
    if (!strcmp(cmd, "play buttons/button14")) ++confirms;
    else if (!strcmp(cmd, "play buttons/button11")) ++back;
    else assert(false);
}
void SaveSettings() { ++saves; }
void RequestDeferredSettingsSave(std::uint32_t time) { deadline = time; ++deferred; }
void ConEcho(const char* line) { echo = line; }
void ViewModelConsoleMirror(int*) { assert(false); }

// Status formatting only. These sentinels make a missing or swapped counter observable.
DWORD HoldSemiCycleBaseMs() { return 100; }
DWORD HoldSemiCycleSpanMs() { return 15; }
DWORD HoldSemiReleaseMs() { return 20; }
unsigned HoldSemiClickCount() { return 7; }
unsigned HoldSemiClickFailCount() { return 2; }

static void Run(const char* value, int count = 2) {
    arg = value;
    argc = count;
    echo.clear();
    SkCmd_HoldSemi(nullptr);
}

static std::string Saved() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}

int main() {
    const auto defaults = Saved();
    assert(defaults == "client_hold_semiauto_fire=0\nclient_hold_semiauto_aac=0\n"
                       "client_hold_semiauto_rate=2\nshotgun_autoreload_pump=0\nshotgun_autoreload_auto=0\n");
    Run("", 1);
    const std::string status = echo;
    Run("sTaTuS");
    assert(status == echo && status.find("enabled=0 aac=0 rate_step=3") != std::string::npos);
    Run("bad");
    assert(echo == "[Skeeto] skeeto_hold_semiauto 0|1|status");
    Run("1", 3);
    assert(echo == "[Skeeto] skeeto_hold_semiauto 0|1|status");
    assert(!saves && !deferred && !g_holdToFire.enabled);
    Run("1");
    assert(g_holdToFire.enabled && deferred == 1 && deadline == 1400 && !saves);
    assert(echo == "[Skeeto hold semi] enabled=1 aac=0 rate_step=3 press_ms=100-115 release_ms=20 pulses=7 failures=2");
    tick = 0xfffffff0u;
    Run("0");
    assert(!g_holdToFire.enabled && deferred == 2 && deadline == tick + 400u && !saves);

    assert(HoldSemiMenuKey(1) && g_holdToFire.enabled && saves == 1 && confirms == 1);
    assert(HoldSemiMenuKey(2) && choice == 2 && saves == 1);
    SkeetoSettingsLoadLine("client_hold_semiauto_rate=999");
    assert(g_holdToFire.rate == 5 && HoldSemiMenuAdjust(1) && g_holdToFire.rate == 0);
    assert(saves == 2 && confirms == 1);
    assert(HoldSemiMenuKey(3) && g_holdToFire.aac && saves == 3 && confirms == 2);
    assert(HoldSemiMenuKey(0) && g_menuPage == kMenuPageSkeetoScript && back == 1);
    assert(!ShotgunReloadMenuKey(1));
    g_menuPage = kMenuPageShotgunReload;
    assert(ShotgunReloadMenuKey(9) && saves == 3 && confirms == 2);
    assert(ShotgunReloadMenuKey(1) && g_holdToFire.reloadPump && !g_holdToFire.reloadAuto);
    assert(ShotgunReloadMenuKey(2) && g_holdToFire.reloadAuto && g_holdToFire.ReloadEnabled());
    assert(ShotgunReloadMenuKey(0) && g_menuPage == kMenuPageSkeetoScript);
    assert(back == 2 && saves == 5 && confirms == 4 && deferred == 2);
    SkeetoSettingsResetAll();
    assert(Saved() == defaults && !g_holdToFire.ReloadEnabled());
}
