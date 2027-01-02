#include "bus/commands/skeeto_skcmd_visual.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/system/skeeto_bot_names.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/pages/skeeto_visual_client_menu.h"
#include "menu/pages/skeeto_world_names_menu.h"
#include "settings/skeeto_client_visual_settings.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include <cassert>
#include <initializer_list>
#include <string>

static DWORD clockMs = 1000;
#include "spotlight.inc"
#include "bus/commands/skeeto_skcmd_helpers.h"
#include "commands.inc"

static int pawn[] = {0, 2, 0};
int g_offLifeState = 0, g_offTeam = 4, g_offObserverMode = 8;
std::atomic<bool> g_paintInGame{true}, g_paintLoading{false};
static bool features = true;
bool SkeetoFeaturesOn() { return features; }
int EngLocal() { return 1; }
float EngClientCurTime() { return 42.f; }
void* EntGet(int) { return pawn; }
bool EntReadable(void*) { return true; }
bool LocalEyePos(float*, void**) { return true; }
bool EngTraceLineWorld(const float*, const float*, unsigned, TraceResultPod*) { return false; }

bool g_optClientInfectedHp, g_optClientInfectedHpCompact, g_optClientDmgNum, g_optClientBotNames;
const BotNameDef kBotNameDefs[] = {{"a"},{"b"},{"c"},{"d"},{"e"},{"f"},{"g"},{"h"}};
void BotNameResetSettings() {}
void BotNameLoadUtf8Value(int, const char*) {}
void BotNameToUtf8(int, char* out, int) { *out = 0; }
void ClientUxApplyForceCvars(bool) { assert(false); }
void Log(const char*, ...) {}
void ClientDmgNumOnSizeChanged() { assert(false); }

struct MenuChrome {};
static std::wstring rows;
static void Draw(void (*paint)(MenuPagePaint&)) {
    MenuChrome chrome;
    bool themed = false;
    MenuPagePaint ui{chrome, themed};
    rows.clear();
    paint(ui);
}
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t* text, COLORREF) const { rows += text; }
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {}
int MenuDesignLineH() { return 20; }
int MenuHintGap() { return 4; }
int SurfWrapDesign(int y, COLORREF, const wchar_t*, int) { return y + 20; }

static int saves, accepts, back;
static std::string echo;
static const char* const* args;
int CmdArgC(const int* cmd) { return *cmd; }
const char* CmdArg(const int* cmd, int i) { assert(i > 0 && i < *cmd); return args[i - 1]; }
void ConEcho(const char* line) { echo = line; }
void EngClientCmd(const char* cmd) {
    if (!strcmp(cmd, "play buttons/button14")) ++accepts;
    else { assert(!strcmp(cmd, "play buttons/button11")); ++back; }
}
void SaveSettings() { ++saves; }

int g_menuPage = kMenuPageSpotlightVision, g_menuSub;
void MenuNavigate(int page, int sub, int) { g_menuPage = page; g_menuSub = sub; }

static void Run(void (*cmd)(int*), std::initializer_list<const char*> values, bool save, const char* output) {
    const int before = saves;
    echo.clear();
    args = values.begin();
    int argc = 1 + int(values.size());
    cmd(&argc);
    assert(saves == before + int(save) && echo == output);
}

static void Check(const char* lines) {
    static SkeetoSettingsSnapshot out;
    out.Reset();
    assert(SkeetoSettingsSaveAll(out));
    assert(strstr(out.Data(), lines));
}

static void Spotlight() {
    SkeetoSettingsResetAll();
    assert(!SpotlightVisionNeedsTick());
    Check("client_spotlight_vision=0\nclient_spotlight_brightness=115\nclient_spotlight_radius=350\nclient_spotlight_color=235,240,230\n");
    Run(SkCmd_SpotlightBrightness, {}, false, "[Skeeto] Spotlight brightness: 115%");
    Run(SkCmd_SpotlightBrightness, {"19"}, false, "usage: skeeto_spotlight_brightness 20-200");
    Run(SkCmd_SpotlightBrightness, {"+199","extra"}, true, "[Skeeto] Spotlight brightness: 199%");
    Run(SkCmd_SpotlightRadius, {"250x"}, false, "usage: skeeto_spotlight_radius 250-1200");
    Run(SkCmd_SpotlightRadius, {"251","extra"}, true, "[Skeeto] Spotlight radius: 251");
    Run(SkCmd_SpotlightColor, {"2","253","99"}, true, "[Skeeto] Spotlight color: 2 253 99");
    Run(SkCmd_SpotlightColor, {"0","1","256"}, false, "usage: skeeto_spotlight_color R G B  (0-255)");
    Run(SkCmd_SpotlightColor, {"0","1","2","3"}, false, "usage: skeeto_spotlight_color R G B  (0-255)");
    Run(SkCmd_SpotlightColor, {}, false, "[Skeeto] Spotlight color: 2 253 99");
    const int edits = saves;
    for (int key = 2; key <= 6; ++key) {
        assert(VisualClientMenuKey(key));
        SpotlightVisionAdjustSelected(0);
        SpotlightVisionAdjustSelected(key == 3 || key == 4 ? -8 : 8);
    }
    assert(saves == edits + 5 && accepts == 5);
    Draw(SpotlightVisionMenuPaint);
    assert(rows.find(L"104") != rows.npos && rows.find(L"250 units") != rows.npos);
    Check("client_spotlight_brightness=200\nclient_spotlight_radius=250\nclient_spotlight_color=0,255,104\n");
    assert(VisualClientMenuKey(7));
    Check("client_spotlight_color=235,240,230\n");
    assert(VisualClientMenuKey(8));
    Check("client_spotlight_color=255,218,170\n");
    assert(VisualClientMenuKey(9));
    Check("client_spotlight_color=190,225,255\n");
    assert(saves == edits + 8);
    SkeetoSettingsLoadLine("CLIENT_SPOTLIGHT_COLOR=-1,257,31 tail\n");
    SkeetoSettingsLoadLine("client_spotlight_color=12,5\n");
    Check("client_spotlight_color=0,255,31\n");
    SkeetoSettingsResetAll();
    SpotlightVisionAdjustSelected(-1);
    Check("client_spotlight_brightness=110\nclient_spotlight_radius=350\nclient_spotlight_color=235,240,230\n");
    Run(SkCmd_Spotlight, {"extra"}, true, "[Skeeto] Spotlight Vision: ON");
    assert(SpotlightVisionNeedsTick() && !allocations);
    SpotlightVisionTick();
    assert(allocations == 1 && probe.radius == 350 && probe.color.r == 129 && probe.color.exponent == 1);
    Run(SkCmd_SpotlightRadius, {"1200"}, true, "[Skeeto] Spotlight radius: 1200");
    clockMs += 32;
    SpotlightVisionTick();
    assert(allocations == 1 && probe.radius == 350);
    ++clockMs;
    SpotlightVisionTick();
    assert(allocations == 2 && probe.radius == 1200);
    assert(VisualClientMenuKey(1));
    assert(!SpotlightVisionNeedsTick() && allocations == 3 && probe.radius == 0 && probe.die < 42.f);
    assert(VisualClientMenuKey(1));
    SpotlightVisionTick();
    g_paintLoading = true;
    SpotlightVisionTick();
    assert(allocations == 5 && probe.radius == 0);
    g_paintLoading = false;
    pawn[1] = 3;
    SpotlightVisionTick();
    assert(allocations == 5);
    pawn[1] = 2;
    SpotlightVisionTick();
    SpotlightVisionReset();
    Run(SkCmd_Spotlight, {}, true, "[Skeeto] Spotlight Vision: OFF");
    assert(allocations == 6 && !SpotlightVisionNeedsTick());
    assert(VisualClientMenuKey(0) && back == 1 && g_menuPage == kMenuPageCombatVisual);
}

std::atomic_bool g_run{true}, g_hudPostMissionQuiet{false};
#include "test_support/hud_visibility.h"
bool g_worldHudRealism, g_optLaserSightOutline;
void *g_surf = pawn, *g_engine = pawn, *g_entlist = pawn;
int g_offOrigin = 12;
bool EngInGame() { return g_paintInGame; }
bool EngDrawingLoading() { return g_paintLoading; }
bool EngGameUiVisible() { return false; }
bool IdleSwapHudQuietActive() { return false; }
bool TeamHudRosterFresh() { return true; }
void ClientUxToggleNoCorpse(CorpseGroup) { assert(false); }
#include "names.inc"

static void WorldNames() {
    SkeetoSettingsResetAll();
    assert(registered && !TeamWorldNamesWanted() && !NativeWorldNamesWanted());
    Check("team_world_names_size=14\nteam_world_names_color=16772050\nteam_world_names=0\n");
    SkeetoSettingsLoadLine("team_world_names_size=15\n");
    SkeetoSettingsLoadLine("team_world_names_color=463137\n");
    Run(SkCmd_WorldNamesSize, {}, false, "skeeto_world_names_size 16");
    Run(SkCmd_WorldNamesColor, {}, false, "skeeto_world_names_color 33 17 7");
    SkeetoSettingsLoadLine("team_world_names_size=23\n");
    SkeetoSettingsLoadLine("team_world_names_color=-1\n");
    Check("team_world_names_size=14\nteam_world_names_color=16772050\n");
    const int before = saves;
    assert(!WorldNamesMenuAdjust(1) && !WorldNamesMenuKey(1));
    assert(CombatVisualMenuKey(9) && NativeWorldNamesWanted() && !TeamWorldNamesWanted());
    MenuNavigate(kMenuPageWorldNamesColor);
    assert(WorldNamesMenuKey(1) && TeamWorldNamesWanted() && !TeamWorldNamesReady());
    g_teamWorldNamesFont = 3;
    g_teamWorldNamesFontPx = 14;
    assert(TeamWorldNamesReady());
    assert(WorldNamesMenuAdjust(0) && !TeamWorldNamesReady());
    assert(saves == before + 3);
    Run(SkCmd_WorldNamesSize, {}, false, "skeeto_world_names_size 16");
    Run(SkCmd_WorldNamesSize, {"13"}, true, "skeeto_world_names_size 14");
    assert(TeamWorldNamesReady());
    const char* sizeUsage = "[Skeeto] Usage: skeeto_world_names_size 12..22 | default";
    Run(SkCmd_WorldNamesSize, {"22", "extra"}, false, sizeUsage);
    Run(SkCmd_WorldNamesSize, {"11"}, false, sizeUsage);
    Run(SkCmd_WorldNamesSize, {"21"}, true, "skeeto_world_names_size 22");
    assert(!TeamWorldNamesReady());
    Run(SkCmd_WorldNamesSize, {"DeFault"}, true, "skeeto_world_names_size 14");
    Run(SkCmd_WorldNamesColor, {"33", "17", "7"}, true, "skeeto_world_names_color 33 17 7");
    Run(SkCmd_WorldNamesColor, {"1", "3", "256"}, false,
        "[Skeeto] Usage: skeeto_world_names_color R G B (0..255) | default");
    Run(SkCmd_WorldNamesColor, {"1", "3"}, false, "[Skeeto] Usage: skeeto_world_names_color R G B | default");
    Check("team_world_names_color=463137\n");
    Draw(WorldNamesMenuPaint);
    assert(rows.find(L"自定义") != rows.npos);
    int edits = saves;
    assert(WorldNamesMenuKey(2) && MenuChoiceDigit() == 2 && saves == edits);
    assert(WorldNamesMenuAdjust(-1));
    Run(SkCmd_WorldNamesColor, {}, false, "skeeto_world_names_color 245 245 245");
    assert(WorldNamesMenuAdjust(1) && WorldNamesMenuAdjust(1));
    Run(SkCmd_WorldNamesColor, {}, false, "skeeto_world_names_color 255 64 72");
    assert(saves == edits + 3);
    Run(SkCmd_WorldNamesColor, {"DEFAULT"}, true, "skeeto_world_names_color 210 235 255");
    assert(WorldNamesMenuAdjust(1) && WorldNamesMenuKey(3));
    for (int i = 0; i < 4; ++i) assert(WorldNamesMenuAdjust(-1));
    Run(SkCmd_WorldNamesSize, {}, false, "skeeto_world_names_size 12");
    edits = saves;
    assert(WorldNamesMenuKey(4) && saves == edits + 1 && TeamWorldNamesReady() && NativeWorldNamesWanted());
    Check("team_world_names_size=14\nteam_world_names_color=16772050\nteam_world_names=1\n");
    Check("native_world_names=1\n");
    testWorldDisplay.hidden = true;
    assert(!TeamWorldNamesWanted() && NativeWorldNamesWanted());
    testWorldDisplay.hidden = false;
    g_worldHudRealism = true;
    assert(!TeamWorldNamesWanted() && !NativeWorldNamesWanted());
    g_worldHudRealism = false;
    features = false;
    assert(!TeamWorldNamesWanted() && !NativeWorldNamesWanted());
    features = true;
    TeamWorldHudInvalidateFonts();
    assert(TeamWorldNamesWanted() && !TeamWorldNamesReady());
    assert(WorldNamesMenuKey(0) && g_menuPage == kMenuPageWorldHud);
}

int main() {
    Spotlight();
    WorldNames();
}
