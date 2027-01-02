// Link production style input, setting registration and viewport math.
// Only external services, Surface and menu navigation are deterministic here.
#define NOMINMAX
#include <cassert>
#include <string>
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_game_window.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "menu/shell/skeeto_menu_binding.h"
#include "menu/shell/skeeto_menu_language.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/shell/skeeto_menu_style.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"

bool g_optSound, g_optIcon;
int g_optSfxVol;
MenuBracketBinding g_menuBinding{};
int g_menuPage = kMenuPageMenuStyle, g_menuSub;
int g_sktFontEpoch = 1;
SurfDefaultText g_surfDefaultText{};
static int saves, clicks, choice, screenW, screenH;
static bool editing;
void Log(const char*, ...) {}
void SaveSettings() { ++saves; }
void EngClientCmd(const char* cmd) {
    assert(!strcmp(cmd,"play buttons/button14") || !strcmp(cmd,"play buttons/button11"));
    ++clicks;
}
void MenuShellLanguagePublish() { g_uiEnglish = g_uiLang == 2; }
void MenuBracketBinding::ToggleForce() { assert(false); }
void MenuNavigate(int,int,int,int) { assert(false); }
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int digit) { choice = digit; EngClientCmd("play buttons/button14"); return true; }
bool MenuPositionEditing() { return editing; }
void MenuSetPositionEditing(bool active) { editing = active; }
HWND ResolveGameWindow(GameWindowLookup) { return nullptr; }
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int* w, int* h) { *w=screenW; *h=screenH; return screenW>0; }

int SurfGlyphAdvance(unsigned long, wchar_t) { return 8; }
int SurfTextW(const wchar_t* text) { return int(wcslen(text))*8; }
void SurfText(int,int,COLORREF,const wchar_t*) {}
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&,int,int,int,const char*) { return 1; }

#include "style_actions.inc"

static std::string Snapshot() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}

static void CheckSettings() {
    const auto startup = Snapshot();
    assert(startup.find("menu_size=100\nmenu_align_x=0\nmenu_align_y=1\nui_menu_theme=5\n"
                        "menu_pos_x=-1\nmenu_pos_y=-1\nmenu_bg_alpha=90\nmenu_bg=0\n"
                        "menu_text=0\nmenu_title=0\nmenu_font=20\nmenu_outline=1\n") != std::string::npos);
    SkeetoSettingsResetAll();
    assert(Snapshot()==startup);
    for (const auto* line : {"menu_size=30","menu_align_x=-3","menu_align_y=6","ui_menu_theme=-8",
                            "menu_pos_x=1200000","menu_pos_y=-40","menu_bg_alpha=105","menu_bg=-1",
                            "menu_text=99","menu_title=3","menu_font=48","menu_outline=-1",
                            "menu_size=invalid","menu_font=bad"}) SkeetoSettingsLoadLine(line);
    const auto bounded = Snapshot();
    assert(bounded.find("menu_size=50\nmenu_align_x=0\nmenu_align_y=2\nui_menu_theme=0\n"
                        "menu_pos_x=1000000\nmenu_pos_y=-1\nmenu_bg_alpha=100\nmenu_bg=0\n"
                        "menu_text=4\nmenu_title=3\nmenu_font=28\nmenu_outline=1\n") != std::string::npos);
    SkeetoSettingsResetAll();
    assert(Snapshot()==bounded);
    SkeetoSettingsLoadLine("MENU_SIZE=90");
    SkeetoSettingsLoadLine("menu_font=21");
    SkeetoSettingsLoadLine("menu_font=-1");
    SkeetoSettingsLoadLine("menu_title=bad");
    assert(g_menuStyle.font==14 && g_menuStyle.title==3 && g_menuStyle.sizePct==90);
}

static void CheckInput() {
    auto select=[](int sub, int digit) {
        const auto before = Snapshot();
        const int prior = saves;
        g_menuSub = sub;
        assert(MenuShellStyleKey(digit) && choice==digit);
        assert(Snapshot()==before && saves==prior);
    };
    auto adjust=[](int dir) {
        const int prior = saves, heard = clicks;
        assert(MenuShellStyleAdjust(dir) && saves==prior+1 && clicks==heard+1);
    };
    g_surfDefaultText = {123,22};
    select(0,2);
    adjust(1);
    adjust(1);
    assert(g_menuStyle.sizePct==100 && g_surfDefaultText.font==123);
    select(0,6);
    adjust(-1);
    assert(g_menuStyle.background==kUiBgCount-1 && g_surfDefaultText.font==123);
    select(1,2);
    adjust(1);
    assert(g_menuStyle.font==16 && !g_surfDefaultText.font);
    g_surfDefaultText = {123,16};
    const int prior = saves;
    assert(MenuShellStyleKey(3) && !g_menuStyle.outline && !g_surfDefaultText.font && saves==prior+1);
    select(1,1);
    adjust(-1);
    assert(g_uiEnglish && g_menuStyle.font==16);
}

static void CheckPosition() {
    screenW=1920; screenH=1080;
    MenuUpdateScale();
    assert(g_menuScale==1.f && g_menuOx==1320 && g_menuOy==348);
    const int prior = saves;
    g_menuSub=0;
    assert(MenuShellStyleKey(3) && editing);
    assert(MenuMovePanelBy(-10,-1) && g_menuOx==1310 && g_menuOy==347 && saves==prior);
    const auto moved = Snapshot();
    screenW=screenH=0;
    MenuUpdateScale();
    assert(g_menuOx==10 && g_menuOy==10 && !MenuMovePanelBy(1,1));
    screenW=3840; screenH=2160;
    MenuUpdateScale();
    assert(g_menuScale==2.f && g_menuOx==2620 && g_menuOy==694);
    assert(Snapshot()==moved && MenuShellStyleKey(0) && !editing);
    assert(MenuShellStyleKey(4) && MenuShellStyleAdjust(1));
    assert(g_menuStyle.posX==-1 && g_menuStyle.posY>=0);
    assert(MenuShellStyleKey(5) && MenuShellStyleAdjust(1));
    assert(g_menuStyle.posY==-1 && g_menuStyle.alignY==0);
}

int main() {
    CheckSettings();
    CheckInput();
    CheckPosition();
}
