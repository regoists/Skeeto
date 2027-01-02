#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/combat/skeeto_cf_feedback.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "menu/pages/skeeto_cf_feedback_menu.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_cf_feedback_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include <atomic>
#include <cassert>
#include <cstring>
#include <string>

static std::atomic_bool g_cfHudReset{false};
static skcfhud::State g_cfHudDemo;
static DWORD g_cfHudDemoUntil;
static DWORD SkeetoAnimationMs() { return 2000; }
#include "controls.inc"

int g_menuPage = kMenuPageCfFeedback, g_menuSub;
static int saves, accepts, backs;
void SaveSettings() { ++saves; }
void EngClientCmd(const char* cmd) {
    if (!strcmp(cmd, "play buttons/button14")) ++accepts;
    else { assert(!strcmp(cmd, "play buttons/button11")); ++backs; }
}
void MenuNavigate(int page, int sub, int, int) {
    g_menuPage = page;
    g_menuSub = sub;
    MenuClearChoice();
}

struct MenuChrome {};
static int navPages;
static std::wstring rows;
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t* text, COLORREF) const { rows += text; }
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {}
void MenuPagePaint::PageNav(int pages) { navPages = pages; }
int MenuDesignLineH() { return 20; }
int MenuHintGap() { return 4; }
static void Draw() {
    MenuChrome chrome;
    bool themed = false;
    MenuPagePaint ui{chrome, themed};
    rows.clear();
    CfFeedbackMenuPaint(ui);
}

static std::string Snapshot() {
    static SkeetoSettingsSnapshot out;
    out.Reset();
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}

static void CheckLayout(const char* layout) {
    const std::string expected = std::string("cf_feedback_layout=") + layout + ",0\n";
    assert(Snapshot().find(expected) != std::string::npos);
}

static void LayoutFormats() {
    SkeetoSettingsResetAll();
    const auto defaults = Snapshot();
    assert(defaults == "cf_feedback_mode=0\ncf_feedback_scope=0\n"
                       "cf_feedback_layout=100,100,100,100,100,97,38,180,29,100,100,50,80,0\ncf_defense=0\n");
    SkeetoSettingsLoadLine("cf_feedback_layout=1,2,3,4,5,6,7,8,9,10,11\n");
    assert(Snapshot() == defaults);
    SkeetoSettingsLoadLine("cf_feedback_layout=300,15,90,-1,101,255,2,3,4,5,6,7\n");
    CheckLayout("250,30,250,30,90,0,100,250,2,3,30,5,6");
    SkeetoSettingsLoadLine("cf_feedback_layout=40,41,42,43,44,45,46,47,48,49,50,51,52\n");
    CheckLayout("40,41,40,41,42,43,44,45,46,47,48,49,50");
    SkeetoSettingsLoadLine("cf_feedback_layout=40,41,42,43,44,45,46,47,48,49,50,51,52,53 tail\n");
    CheckLayout("40,41,42,43,44,45,46,47,48,49,50,51,52");
    const auto current = Snapshot();
    std::string padded = "1,2,3,4,5,6,7,8,9,10,11,12,13,0";
    padded.resize(141, ' ');
    SkeetoSettingsLoadDispatch("cf_feedback_layout", padded.c_str());
    assert(Snapshot() == current);
    padded.pop_back();
    SkeetoSettingsLoadDispatch("cf_feedback_layout", padded.c_str());
    CheckLayout("30,30,30,30,30,6,7,30,9,10,30,12,13");
}

static void Controls() {
    SkeetoSettingsResetAll();
    assert(!g_cfFeedbackMode && !g_cfDefense && g_cfHudReset.exchange(false));
    assert(CfFeedbackMenuKey(2) && !g_cfFeedbackMode && !saves);
    assert(CfFeedbackMenuKey(1) && g_cfFeedbackMode == 1);
    assert(CfFeedbackMenuKey(2) && g_cfFeedbackMode == 2);
    assert(CfFeedbackMenuKey(3) && g_cfDefense);
    assert(CfFeedbackMenuKey(4) && CfFeedbackMenuAdjust(-1) && g_cfFeedbackScope == 2);
    assert(saves == 4 && accepts == 4);
    g_cfHudReset = false;
    for (int i = 4; i < 17; ++i) {
        MenuNavigate(kMenuPageCfFeedback, i / kMenuItemsPerPage);
        const int digit = MenuRowDigit(i);
        const int before = saves;
        assert(CfFeedbackMenuKey(digit) && MenuChoiceDigit() == digit && saves == before);
        assert(CfFeedbackMenuAdjust(1) && saves == before + 1);
    }
    CheckLayout("105,105,105,105,105,98,39,185,30,100,105,51,81");
    assert(!g_cfHudReset);
    const int edits = saves;
    assert(CfFeedbackMenuKey(9) && g_cfHudDemoUntil == 12000 && g_cfHudDemo.mode == 2 && saves == edits);
    MenuNavigate(kMenuPageCfFeedback);
    assert(CfFeedbackMenuKey(1) && !g_cfFeedbackMode && !g_cfHudDemoUntil && g_cfDefense);
    assert(CfFeedbackMenuKey(1) && g_cfFeedbackMode == 2 && g_cfHudReset.exchange(false));
    MenuNavigate(kMenuPageCfFeedback, 2);
    Draw();
    assert(navPages == 3 && rows.find(L"[1]") != rows.npos);
    assert(CfFeedbackMenuKey(1) && saves == edits + 3 && g_cfHudReset);
    CheckLayout("100,100,100,100,100,97,38,180,29,100,100,50,80");
    assert(g_cfFeedbackMode == 2 && g_cfFeedbackScope == 2 && g_cfDefense);
    assert(CfFeedbackMenuKey(0) && g_menuPage == kMenuPageHitFeedback && backs == 1);
    assert(!CfFeedbackMenuKey(1) && !CfFeedbackMenuAdjust(1));
}

int main() {
    LayoutFormats();
    Controls();
}
