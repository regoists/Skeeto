#include "bus/commands/skeeto_skcmd_decls.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/pages/skeeto_cfg_override_menu.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <cstring>
#include <string>
#include <vector>

static SkeetoSettingsModule settings;
bool SkeetoSettingsRegister(const SkeetoSettingsModule& module) { settings = module; return true; }
char g_gameL4d2Dir[MAX_PATH] = ".";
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
void EngClientCmd(const char* command) { commands.emplace_back(command); }
bool SkeetoFeaturesOn() { return true; }
bool UnlockConCommand(const char*, int, int) { return true; }
void* CvarFind(const char*) { return nullptr; }
bool CvarReadValueSnapshot(void*, CvarValueSnapshot&) { return false; }
CvarTextResult CvarRestoreNativeClientValue(void*, const CvarValueSnapshot&) {
    return CvarTextResult::Unavailable;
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

int main() {
    static_assert(sizeof(g_cfgOverridePreset) == 48);
    assert(CreateDirectoryA("cfg", nullptr));
    SkCmd_CfgNext(nullptr);
    assert(output.back() == "[Skeeto] skt_cfg_next: no presets");
    run("apply");
    assert(output.back() == "[Skeeto] skt_cfg apply: no preset");
    assert(!saves && commands.empty() && !g_optCfgOverride);
    output.clear();
    preset("skeeto_beta.cfg", "\xef\xbb\xbf// preview\r\nvolume 1\n");
    preset("skeeto_alpha.cfg", "volume 0\n");
    preset("other.cfg", "ignored\n");
    settings.load("cvar_override_preset", "  skeeto_beta\t");
    run("list");
    assert(output.size() == 2 && output[0] == "  skeeto_alpha" && output[1] == "  skeeto_beta  <--");
    assert(!saves && commands.empty() && !g_optCfgOverride);
    assert(CfgOverrideMenuKey(2) && selection == 2 && !saves && commands.empty());
    assert(CfgOverrideMenuAdjust(1) && saves == 1 && g_optCfgOverride);
    assert(commands.size() == 2 && commands[0] == "exec skeeto_alpha" && commands[1] == "play buttons/button14");
    assert(g_cfgOvLineCount == 1 && !strcmp(g_cfgOvLines[0], "volume 0"));
    commands.clear();
    run("set", "SKEETO_beta.CFG");
    assert(commands.size() == 1 && commands.back() == "exec skeeto_beta" && saves == 2);
    assert(g_cfgOvLineCount == 2 && !strcmp(g_cfgOvLines[0], "// preview"));
    run("set", "missing");
    assert(saves == 2 && commands.size() == 1 && !strcmp(g_cfgOverridePreset, "skeeto_beta"));
    run("next");
    SkCmd_CfgPrev(nullptr);
    assert(saves == 4 && commands.size() == 3 && commands[1] == "exec skeeto_alpha" && commands[2] == "exec skeeto_beta");
    run("off");
    run("reload");
    assert(!g_optCfgOverride && commands.size() == 3 && saves == 6);
    SkCmd_CfgApply(nullptr);
    assert(g_optCfgOverride && commands.size() == 4 && commands.back() == "exec skeeto_beta" && saves == 7);
    settings.reset();
    assert(g_cfgOvNeedScan && !g_cfgOvLoaded && !g_cfgOverridePreset[0] && !g_cfgOvPresetCount);
    settings.load("cfg_override_preset", "skeeto_12345678901234567890123456789012345678901234567890");
    assert(strlen(g_cfgOverridePreset) == sizeof(g_cfgOverridePreset)-1);
    run("list");
    assert(g_cfgOvPresetIdx == 0 && !strcmp(g_cfgOverridePreset, "skeeto_alpha"));
    assert(saves == 7 && commands.size() == 4);
    puts("CFG command, menu, preset loading and settings checks passed");
}
