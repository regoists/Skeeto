#include "bus/commands/skeeto_skcmd_visual.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/system/skeeto_bot_names.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "menu/pages/skeeto_visual_client_menu.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_registry.h"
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
bool SkeetoFeaturesOn() { return true; }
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
void MenuNavigate(int page, int sub, int, int) { g_menuPage = page; g_menuSub = sub; }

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

int main() {
    Spotlight();
}
