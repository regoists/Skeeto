// Exercise production style input, settings, viewport math, frame and paint engine.
// Only external services, Surface and menu navigation are deterministic here.
#define NOMINMAX
#include <cassert>
#include <string>
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_game_window.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "bus/skeeto_crash_report.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/shell/art/skeeto_menu_art.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_paint_engine.h"
#include "platform/skeeto_inline_edit.h"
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
enum class Fault { None, Atlas, CompactFont, Texture };
static Fault fault;
static std::string passes;
static int acquisitions, frames, headers, footers, outlines, pagerTips, draws, origin, pumps, prepared;
static COLORREF bodyInk;
static int fieldX, edits;
std::atomic_bool g_run{true};
bool g_menuVisible=true, g_menuParked=false;
void CrashMark(CrashSite site) { assert(site==CrashSite::Menu); }
void MenuDiscoveryPump() { ++pumps; }
void FeedbackPickerPreparePage() { assert(passes.empty()); ++prepared; }
const wchar_t* MenuDiscoveryHeading(const wchar_t* title) { return title; }
int MenuShellRootSubForTargetPage(int) { assert(false); return 0; }
void skedit::Paint(unsigned ticket,int x,int,int,int,unsigned long,int,COLORREF,COLORREF,const wchar_t*) {
    assert(ticket==1 && !g_menuLayoutDry);
    ++edits;
    fieldX=x;
}

void SurfText(int,int,COLORREF,const wchar_t*) {}
int SurfTextWFont(unsigned long,const wchar_t* text) { return SurfTextW(text); }
void SurfTextAt(unsigned long,int,int,COLORREF color,const wchar_t*) {
    if(color==RGB(255,56,56)) ++pagerTips;
}
void SurfColor(int,int,int,int) { assert(!g_menuLayoutDry); }
void SurfColorSwatch(int,int,int,int,COLORREF) { assert(false); }
void SurfLine(int,int,int,int) { assert(!g_menuLayoutDry); }
void SurfFill(int,int,int,int) { assert(!g_menuLayoutDry); }
void SurfOutline(int,int,int,int) { assert(!g_menuLayoutDry); ++outlines; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&,int,int weight,int,const char*) {
    if(weight==600) {
        ++frames;
        if(fault==Fault::CompactFont) return 0;
    }
    return 1;
}

namespace skmenuart {
int SymbolIndex(int page) { assert(page==kMenuPageSearch); return SearchLens; }
const Theme* Acquire(int selection,float,int& id,int) {
    static const Theme illustrated{{},nullptr,1,2,3,4,5,true};
    static const Theme tinted{{},nullptr,1,2,3,4,5,false};
    ++acquisitions;
    id=42;
    return fault==Fault::Atlas ? nullptr : selection==1 ? &illustrated : &tinted;
}
bool StampPanel(int id,Tile tile,int,int,int,int,int) {
    assert(!g_menuLayoutDry && id==42 && tile==skyline);
    ++headers;
    return fault!=Fault::Texture;
}
bool Stamp(int id,Tile tile,int,int,int,int,COLORREF,int,bool) {
    assert(!g_menuLayoutDry && id==42);
    if(tile==skyline) {
        ++headers;
        return fault!=Fault::Texture;
    }
    if(tile==deck) ++footers;
    return true;
}
}

// The synthetic page gets shorter after widening. A failed frame must repeat
// both measurements and restore the classic page tip, including after an inset.
void MenuRoutePaint(MenuPagePaint& ui) {
    const bool dry=g_menuLayoutDry;
    passes+=ui.themed ? (dry?'T':'t') : (dry?'C':'c');
    if(dry) {
        assert(!g_menuContentBottom && MenuSy(0)==g_menuOy);
        assert(MenuFrameDesignW()==(passes.size()%2 ? kMenuDesignW : 754));
    } else {
        ++draws;
        origin=MenuSy(0);
        bodyInk=ui.cText;
    }
    if(g_menuPage==kMenuPageSponsor) return;
    ui.Line(10,ui.cTitle,L"Title");
    if(g_menuPage==kMenuPageSearch) ui.chrome.SearchField(1,48,MenuDesignLineH(),2);
    MenuNoteTextDesign(720,L"W");
    MenuNoteBottom(MenuFrameDesignW()==kMenuDesignW ? 610 : 350);
    ui.PageNav(2);
    ui.Footer();
}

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

static void CheckMeasurements() {
    screenW=1920; screenH=1080;
    g_menuStyle.sizePct=100;
    for (bool outline : {false,true}) {
        g_menuStyle.outline=outline;
        MenuUpdateScale();
        MenuBeginMeasurement();
        MenuNotePanelSize(951,620);
        MenuNoteTextDesign(14,L"Footer");
        MenuReflowContent();
        assert(g_menuLayoutDry && MenuFrameDesignW()==951 && !g_menuContentBottom);
        // Neither the first-pass right edge nor its height can leak into reflow.
        MenuNotePanelSize(833,300);
        MenuCommitContentLayout();
        assert(!g_menuLayoutDry && MenuFrameDesignW()==833 && g_menuW==833);
        assert(g_menuH==300+MenuFooterReserve());
        MenuBeginMeasurement();
        MenuReflowContent();
        MenuCommitContentLayout();
        assert(g_menuW==kMenuDesignW && g_menuH==kMenuDesignH);
        MenuBeginMeasurement();
        MenuNotePanelSize(3000,3000);
        MenuReflowContent();
        MenuNotePanelSize(3000,3000);
        MenuCommitContentLayout();
        assert(g_menuW==screenW-2*kMenuMargin && g_menuH==screenH-2*kMenuMargin);
        assert(!MenuReserveHeader(44));
    }
}

static void CheckPaint() {
    screenW=1920; screenH=1080;
    for(const auto* key : {"menu_align_y=1","menu_outline=1","menu_font=20","menu_text=0",
                           "menu_size=100","ui_menu_theme=0"}) SkeetoSettingsLoadLine(key);
    auto paint=[](int page, Fault failure, const char* expect) {
        g_menuPage=page;
        fault=failure;
        passes.clear();
        acquisitions=frames=headers=footers=outlines=pagerTips=draws=prepared=0;
        const int before=pumps;
        MenuPaintEngine();
        assert(pumps==before+1 && passes==expect && !g_menuLayoutDry);
        assert(draws==(*expect ? 1 : 0));
    };
    const int page=kMenuPageMenuStyle;
    g_menuParked=true;
    paint(page,Fault::None,"");
    g_menuParked=false;

    paint(page,Fault::None,"CCc");
    assert(!acquisitions && outlines==1 && pagerTips==1 && !footers && g_menuH==432);
    const int classicY=g_menuOy;
    const COLORREF classicInk=bodyInk;
    SkeetoSettingsLoadLine("ui_menu_theme=1");
    paint(page,Fault::Atlas,"CCc");
    assert(acquisitions==1 && !frames && outlines==1 && bodyInk==classicInk);
    paint(page,Fault::None,"TTt");
    assert(acquisitions==1 && frames==1 && headers==1 && !outlines && !pagerTips && footers==1);
    assert(g_menuH==454 && origin==g_menuOy+44 && bodyInk!=classicInk);
    assert(MenuSy(0)==origin && g_menuOy==(screenH-g_menuH)/2);
    const COLORREF themedInk=bodyInk;
    for(Fault failure : {Fault::CompactFont, Fault::Texture}) {
        paint(page,failure,"TTCCc");
        assert(acquisitions==1 && frames==1 && headers==(failure==Fault::Texture));
        assert(outlines==1 && pagerTips==1 && !footers && g_menuH==432 && g_menuOy==classicY);
        assert(origin==classicY && bodyInk==themedInk);
    }
    SkeetoSettingsLoadLine("ui_menu_theme=2");
    paint(page,Fault::Texture,"TTCCc");
    assert(headers==1 && pagerTips==1 && origin==classicY && g_menuH==432);
    // Search keeps the acquired compact font and icon through a texture fault.
    paint(kMenuPageSearch,Fault::Texture,"TTCCc");
    assert(edits==1 && fieldX==MenuSx(14)+36);
    paint(kMenuPageSearch,Fault::CompactFont,"TTCCc");
    assert(edits==2 && fieldX==MenuSx(14));
    paint(kMenuPageFeedbackPicker,Fault::None,"TTt");
    assert(prepared==1 && footers==1);
    paint(kMenuPagePhilosophy,Fault::None,"CCc");
    assert(!acquisitions && outlines==1);
    const int oldHeight=g_menuH;
    paint(kMenuPageSponsor,Fault::None,"c");
    assert(!acquisitions && !outlines && !footers && g_menuH==oldHeight);
}

int main() {
    CheckSettings();
    CheckInput();
    CheckPosition();
    CheckMeasurements();
    CheckPaint();
}
