#include "bus/commands/skeeto_skcmd_cfg.h"
#include "bus/helpers/skeeto_cvar.h"
#include "platform/skeeto_game_paths.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include "menu/pages/skeeto_cfg_override_menu.h"
#include "settings/skeeto_settings_registry.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include <Windows.h>
#include <cassert>
#include <cstring>
#include <string>
#include <vector>

const char* const g_gameL4d2Dir = ".";
int g_menuPage = kMenuPageCfgOverride, g_menuSub = 0;
void* g_cvar = nullptr;
static int saves, selection;
static std::vector<std::string> commands, output;
static const char* args[3];
int CmdArgC(const int*) { return args[2] ? 3 : 2; }
const char* CmdArg(const int*, int i) { return args[i]; }
void MenuNavigate(int, int, int, int) {}
int MenuChoiceDigit() { return selection; }
bool MenuSelectChoice(int digit) { selection = digit; return true; }

void SaveSettings() { ++saves; }
void Log(const char*, ...) {}
void ConEcho(const char* line) { output.emplace_back(line); }
// Stand in for the client process. The production parser and restore ledger
// read this value before the fake engine applies the selected file.
static int speed, reads, restores;
static bool gate = true, readable = true, writable = true, reenter;
void EngClientCmd(const char* command) {
    commands.emplace_back(command);
    if (!strcmp(command, "exec skeeto_alpha")) {
        speed = 7;
        if (reenter) {
            reenter = false;
            CfgOvOnChapterStart();
        }
    }
}
bool SkeetoFeaturesOn() { return gate; }
bool UnlockConCommand(const char*, int, int) { return true; }
void* CvarFind(const char* name) { return !strcmp(name, "test_speed") ? &speed : nullptr; }
bool CvarReadValueSnapshot(void* var, CvarValueSnapshot& value) {
    assert(var == &speed);
    ++reads;
    if (!readable) return false;
    value.integer = speed;
    return true;
}
CvarTextResult CvarRestoreNativeClientValue(void* var, const CvarValueSnapshot& value) {
    assert(var == &speed);
    ++restores;
    if (!writable) return CvarTextResult::Unavailable;
    speed = value.integer;
    return CvarTextResult::Applied;
}

static void run(const char* op, const char* id = nullptr) {
    args[1] = op;
    args[2] = id;
    SkCmd_Cfg(nullptr);
}

static void preset(const char* name, const char* contents) {
    FILE* file = fopen((std::string("cfg/") + name).c_str(), "wb");
    assert(file);
    fputs(contents, file);
    fclose(file);
}

enum class Restart { Menu, Console, Reapply, Reload, NoApply, SettingsReset };

static void CheckRestoreLifetime(Restart restart) {
    SkeetoSettingsResetAll();
    speed = 10;
    reads = restores = 0;
    assert(CfgOverrideMenuKey(5));
    run("set", "skeeto_alpha");
    assert(speed == 7 && reads == 1 && !restores);
    if (restart == Restart::SettingsReset) {
        SkeetoSettingsResetAll();
        SkeetoSettingsLoadLine("cfg_override=1");
        SkeetoSettingsLoadLine("cfg_override_preset=skeeto_alpha");
        SkeetoSettingsLoadLine("cfg_override_restore=1");
    } else {
        assert(CfgOverrideMenuKey(5));
        if (restart == Restart::Menu) assert(CfgOverrideMenuKey(1));
        if (restart == Restart::Console) run("off");
    }
    assert(speed == 7 && !restores);

    // Once tracking ends, an intervening player edit must survive the next
    // restore, even if the override itself stayed on the entire time.
    speed = 40;
    if (restart != Restart::SettingsReset) assert(CfgOverrideMenuKey(5));
    if (restart == Restart::Menu || restart == Restart::Console) run("on");
    if (restart == Restart::Reapply) assert(CfgOverrideMenuKey(4));
    if (restart == Restart::Reload || restart == Restart::SettingsReset) run("reload");
    const bool applied = restart != Restart::NoApply;
    assert(speed == (applied ? 7 : 40));
    assert(CfgOverrideMenuKey(1));
    assert(speed == 40 && reads == (applied ? 2 : 1) && restores == (applied ? 1 : 0));
}

static std::string Saved() {
    SkeetoSettingsSnapshot snapshot;
    assert(SkeetoSettingsSaveAll(snapshot));
    return {snapshot.Data(), snapshot.Size()};
}

static void CheckExecutionBoundaries() {
    SkeetoSettingsResetAll();
    commands.clear();
    saves = reads = restores = 0;
    speed = 42;
    assert(Saved() == "cfg_override=0\ncfg_override_preset=\ncfg_override_restore=0\n");
    SkeetoSettingsLoadLine("CVAR_OVERRIDE_PRESET=  skeeto_alpha\t\r\n");
    SkeetoSettingsLoadLine("cfg_override_restore=1");
    CfgOvOnChapterStart();
    SkeetoSettingsLoadLine("cvar_override=1");
    gate = false;
    CfgOvOnChapterStart();
    assert(commands.empty() && !reads && !restores && !g_cfgPresets.count);
    assert(Saved() == "cfg_override=1\ncfg_override_preset=skeeto_alpha\ncfg_override_restore=1\n");

    gate = reenter = true;
    CfgOvOnChapterStart();
    assert(!reenter && commands.size() == 1 && speed == 7 && reads == 1 && !restores && !saves);
    assert(CfgOverrideMenuKey(3));
    assert(commands.size() == 2 && commands.back() == "play buttons/button14");
    run("reload");
    assert(commands.size() == 3 && commands.back() == "exec skeeto_alpha");
    assert(saves == 2 && reads == 1 && !restores); // additive within a chapter

    // The selected file can disappear after scanning. Keep the previous
    // baseline until a chapter actually has something to execute.
    assert(DeleteFileA("cfg/skeeto_alpha.cfg"));
    CfgOvOnChapterStart();
    assert(commands.size() == 3 && !restores && reads == 1 && speed == 7);
    run("on");
    assert(g_cfgOverride.enabled && !g_cfgPresets.lineCount && commands.size() == 3 && saves == 3);
    preset("skeeto_alpha.cfg", "test_speed 7\n");
    CfgOvLoadPreviewIfNeeded();
    assert(!g_cfgPresets.lineCount); // failed preview retries only after invalidation
    CfgOvOnChapterStart();
    assert(commands.size() == 4 && reads == 2 && restores == 1 && speed == 7);
    run("off");
    assert(speed == 42 && restores == 2 && saves == 4);

    // Failed captures are not baselines. Failed restores are not retried
    // against the user's next edit.
    readable = false;
    run("on");
    run("off");
    assert(speed == 7 && reads == 3 && restores == 2);
    readable = true;
    writable = false;
    speed = 13;
    run("exec");
    run("0");
    assert(speed == 7 && reads == 4 && restores == 3);
    writable = true;
    speed = 31;
    run("1");
    run("off");
    assert(speed == 31 && reads == 5 && restores == 4);
}

static void CheckPresetAliasConflict() {
    SkeetoSettingsLoadLine("cfg_override_preset=skeeto_untouched");
    static bool other;
    static const SkeetoSettingsField fields[] = { SkeetoField("CVAR_OVERRIDE_PRESET", other) };
    assert(!SkeetoSettingsRegisterFields("another_feature", fields));
    const auto failure = SkeetoSettingsFirstRegistrationFailure();
    assert(failure.owner && !strcmp(failure.owner, "cfg_override"));
    assert(failure.key && !_stricmp(failure.key, "cvar_override_preset"));
    SkeetoSettingsLoadLine("cvar_override_preset=1");
    assert(!other && !strcmp(g_cfgOverride.preset, "skeeto_untouched"));
    SkeetoSettingsSnapshot snapshot;
    assert(!SkeetoSettingsSaveAll(snapshot));
}

int main() {
    static_assert(sizeof(g_cfgOverride.preset) == 48);
    assert(CreateDirectoryA("cfg", nullptr));
    SkCmd_CfgNext(nullptr);
    assert(output.back() == "[Skeeto] skt_cfg_next: no presets");
    run("apply");
    assert(output.back() == "[Skeeto] skt_cfg apply: no preset");
    assert(!saves && commands.empty() && !g_cfgOverride.enabled);
    output.clear();
    preset("skeeto_beta.cfg", "\xef\xbb\xbf// preview\r\nvolume 1\n");
    preset("skeeto_alpha.cfg", "volume 0\n");
    preset("other.cfg", "ignored\n");
    SkeetoSettingsLoadDispatch("cvar_override_preset", "  skeeto_beta\t");
    run("list");
    assert(output.size() == 2 && output[0] == "  skeeto_alpha" && output[1] == "  skeeto_beta  <--");
    assert(!saves && commands.empty() && !g_cfgOverride.enabled);
    assert(CfgOverrideMenuKey(2) && selection == 2 && !saves && commands.empty());
    assert(CfgOverrideMenuAdjust(1) && saves == 1 && g_cfgOverride.enabled);
    assert(commands.size() == 2 && commands[0] == "exec skeeto_alpha" && commands[1] == "play buttons/button14");
    assert(g_cfgPresets.lineCount == 1 && !strcmp(g_cfgPresets.lines[0], "volume 0"));
    commands.clear();
    run("set", "SKEETO_beta.CFG");
    assert(commands.size() == 1 && commands.back() == "exec skeeto_beta" && saves == 2);
    assert(g_cfgPresets.lineCount == 2 && !strcmp(g_cfgPresets.lines[0], "// preview"));
    run("set", "missing");
    assert(saves == 2 && commands.size() == 1 && !strcmp(g_cfgOverride.preset, "skeeto_beta"));
    run("next");
    SkCmd_CfgPrev(nullptr);
    assert(saves == 4 && commands.size() == 3 && commands[1] == "exec skeeto_alpha" && commands[2] == "exec skeeto_beta");
    run("off");
    run("reload");
    assert(!g_cfgOverride.enabled && commands.size() == 3 && saves == 6);
    SkCmd_CfgApply(nullptr);
    assert(g_cfgOverride.enabled && commands.size() == 4 && commands.back() == "exec skeeto_beta" && saves == 7);
    SkeetoSettingsResetAll();
    assert(!g_cfgPresets.lineCount && !g_cfgOverride.preset[0] && !g_cfgPresets.count);
    SkeetoSettingsLoadDispatch("cfg_override_preset", "skeeto_12345678901234567890123456789012345678901234567890");
    assert(strlen(g_cfgOverride.preset) == sizeof(g_cfgOverride.preset)-1);
    run("list");
    assert(g_cfgOverride.presetIndex == 0 && !strcmp(g_cfgOverride.preset, "skeeto_alpha"));
    assert(saves == 7 && commands.size() == 4);
    preset("skeeto_alpha.cfg", "test_speed 7\n");
    for (auto restart : {Restart::Menu, Restart::Console, Restart::Reapply,
                         Restart::Reload, Restart::NoApply, Restart::SettingsReset})
        CheckRestoreLifetime(restart);
    CheckExecutionBoundaries();
    CheckPresetAliasConflict(); // registration failures stop later dispatch
    puts("CFG command, menu, preset loading and settings checks passed");
}
