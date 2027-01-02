"""Drive production painters and key handlers together: the digit a player sees runs that row."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CORE, CPP17, block, compile_run, compile_cpp, check_fixture, write_cpp

PAGE = (CORE / "menu/shell/skeeto_menu_page.h").read_text(encoding="utf-8-sig")
HELPERS = block(PAGE, r"^inline void MenuRenumberItem\(") + "\n" + PAGE[
    PAGE.index("constexpr int MenuRowPagesFor(int count)"):PAGE.index("inline const wchar_t* MenuOnOff(")]
COMMON = r'''
#include "menu/shell/skeeto_menu_row.h"
#include <cassert>
#include <string>
#include <vector>
constexpr int kMenuItemsPerPage = 9;
static const wchar_t* MenuOnOff(bool v) { return v ? L"on" : L"off"; }
static int MenuDesignLineH() { return 20; }
static int MenuHintGap() { return 2; }
static int SurfWrapDesign(int y, COLORREF, const wchar_t*, int) { return y + 20; }
static const wchar_t* SKEETO_VERSION_W = L"0";
static int saves, clicks;
static void SaveSettings() { ++saves; }
static void Log(const char*, ...) {}
static void EngClientCmd(const char*) { ++clicks; }
static int g_menuPage, g_menuSub;
static void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
struct Painted { std::vector<std::wstring> rows; bool footer = false; };
static Painted painted;
static void Line(int, MenuRowStyle, const wchar_t* t) { if (t[0] == L'[') painted.rows.push_back(t); }
static void Nothing() {}
static void Footer() { painted.footer = true; }
static void CheckDigits(size_t expected) {
    assert(painted.rows.size() == expected && painted.footer);
    for (size_t i = 0; i < painted.rows.size(); ++i)
        assert(painted.rows[i].compare(0, 3, L"[" + std::to_wstring(i + 1) + L"]") == 0);
}
'''


def ids(*texts: str) -> str:
    return "enum class UiId { " + ", ".join(sorted(set(re.findall(r"UiId::(\w+)", "".join(texts))))) + " }; using UiToken = UiId;\n"


def run(name: str, source: str) -> None:
    with tempfile.TemporaryDirectory(prefix=f"skeeto-menu-{name}-") as temp:
        compile_run(COMMON + HELPERS + source, Path(temp))


# Regular single-page table with toggles, a direct shortcut and choices: kill feed.
feed_h = locate("skeeto_killfeed_menu.h").read_text(encoding="utf-8-sig")
feed = locate("skeeto_killfeed_menu.cpp").read_text(encoding="utf-8-sig")
feed_table = feed_h[feed_h.index("enum class KillFeedMenuAction"):feed_h.index("template <class Line")]
feed_paint = feed_h[feed_h.index("template <class Line, class Rule, class Footer>\nvoid KillFeedMenuPaint"):]
feed_paint = feed_paint[:feed_paint.index("\n}\n") + 3]
run("killfeed", ids(feed_paint) + r'''
static const wchar_t* UiText(UiId, const wchar_t* t) { return t; }
constexpr int kMenuPageKillFeed = 1, kMenuPageCustomHudHub = 2;
static bool g_optKillFeed;
static int recordResets;
static void StockDamageRecordResetSearch() { ++recordResets; }
static int g_killFeedScale = 100, g_killFeedSiLang, g_killFeedSide, g_optKillFeedStyle, g_killFeedIconStyle;
static bool g_killFeedCs2ModIcons; static int selected, cleared;
static int MenuChoiceDigit() { return selected; }
static bool MenuSelectChoice(int digit) { selected = digit; return true; }
static void KillFeedClear() { ++cleared; }
static void KillFeedResetPos() {}
static void ClampKillFeed() {}
static int g_killFeedOffX, g_killFeedOffY;
constexpr int kHudScaleStep = 5, kHudScaleMin = 50, kHudScaleMax = 200;
static int ClampAdd(int v, int d, int lo, int hi) { v += d; return v < lo ? lo : v > hi ? hi : v; }
static int HudClampScale(int v) { return v; }
static COLORREF MenuChoiceLabel(wchar_t*, size_t, int, COLORREF c) { return c; }
static int MenuCycleWrap(int v, int lo, int hi, int d) { v += d; return v > hi ? lo : v < lo ? hi : v; }
static const wchar_t* Language() { return L"x"; }
''' + feed_table + feed_paint + block(feed, r"^static bool KillFeedHudMenuKeyImpl\(int digit, int dir\) \{")
    + block(feed, r"^bool KillFeedHudMenuKey\(int digit\) \{")
    + block(feed, r"^bool KillFeedHudMenuAdjust\(int dir\) \{") + r'''
int main() {
    g_menuPage = kMenuPageKillFeed;
    KillFeedMenuPaint(Line, Nothing, Footer, 0, 0, 0, 0, 0);
    CheckDigits(_countof(kKillFeedMenuItems));
    // -/+ without a selected row changes nothing and saves nothing.
    assert(KillFeedHudMenuAdjust(1) && saves == 0 && g_killFeedScale == 100);
    for (int digit = 1; digit <= (int)_countof(kKillFeedMenuItems); ++digit) {
        const auto action = MenuRowAt(kKillFeedMenuItems, 0, digit)->action;
        const int before = saves, sel = selected;
        const bool on = g_optKillFeed;
        const int resetsBefore = recordResets;
        assert(KillFeedHudMenuKey(digit));
        assert(recordResets == resetsBefore + (action == KillFeedMenuAction::Toggle));
        const bool choice = action == KillFeedMenuAction::AdjustScale || action == KillFeedMenuAction::CycleSiLang
            || action == KillFeedMenuAction::CycleSide || action == KillFeedMenuAction::CycleStyle
            || action == KillFeedMenuAction::CycleIconStyle;
        // A choice row only selects; every other row acts once and saves once.
        assert(choice ? (selected == digit && saves == before) : saves == before + 1);
        if (action == KillFeedMenuAction::Toggle) assert(g_optKillFeed != on && cleared == (on ? 1 : 0));
        if (!choice) selected = sel;
    }
    for (int i = 0; i < (int)_countof(kKillFeedMenuItems); ++i)
        if (kKillFeedMenuItems[i].action == KillFeedMenuAction::AdjustScale) selected = MenuRowDigit(i);
    assert(KillFeedHudMenuAdjust(1) && g_killFeedScale == 105 && saves == 3);
    assert(!KillFeedHudMenuKey(8) && saves == 3);
    assert(KillFeedHudMenuKey(0) && g_menuPage == kMenuPageCustomHudHub && saves == 3);
    painted.rows.clear(); painted.footer = false;
    KillFeedMenuPaint(Line, Nothing, Footer, 0, 0, 0, 0, 0);
    assert(painted.rows.empty());  // another page paints nothing here
}
''')

# Specialized page: runtime-named line toggles only. Tank mode lives on the settings page.
elim_h = locate("skeeto_elim_menu.h").read_text(encoding="utf-8-sig")
elim = locate("skeeto_elim_menu.cpp").read_text(encoding="utf-8-sig")
elim_table = elim_h[elim_h.index("// Row-settings page"):elim_h.index("static_assert(_countof(kElimLinesMenuItems)")]
at = elim_h.index("void ElimHudLinesMenuPaint(")
elim_paint = "template <class Line, class Rule, class Footer>\n" + elim_h[at:elim_h.index("\n}\n", at) + 3]
run("elim-lines", ids(elim_paint) + r'''
static const wchar_t* UiText(UiId, const wchar_t* t) { return t; }
constexpr int kMenuPageElimLines = 1, kMenuPageElimHud = 2, kElimLineCount = 8;
static int g_elimTankMode, g_elimShow = 0xFF;
static bool ElimLineOn(int i) { return (g_elimShow & (1 << i)) != 0; }
static void ElimSetLine(int i, bool on) { g_elimShow = on ? g_elimShow | (1 << i) : g_elimShow & ~(1 << i); }
static void ElimFormatLine(int i, wchar_t* buf, int) { swprintf_s(buf, 96, L"line%d", i); }
static void ClampElimHud() {}
''' + elim_table + elim_paint + block(elim, r"^bool ElimHudLinesMenuKey\(int digit\) \{") + r'''
int main() {
    g_menuPage = kMenuPageElimLines;
    ElimHudLinesMenuPaint(Line, Nothing, Footer, 0, 0);
    CheckDigits(kElimLineCount);
    for (int digit = 1; digit <= kElimLineCount; ++digit) {
        assert(ElimHudLinesMenuKey(digit) && !ElimLineOn(digit - 1) && saves == digit && g_elimTankMode == 0);
    }
    assert(!ElimHudLinesMenuKey(9) && saves == 8 && g_elimTankMode == 0);
    ElimHudLinesMenuKey(0);
    assert(g_menuPage == kMenuPageElimHud && saves == 8);
}
''')

# Multi-page family with selection rows: survivor glow, both pages.
glow_h = locate("skeeto_survivor_glow_menu.h").read_text(encoding="utf-8-sig")
glow = locate("skeeto_survivor_glow_menu.cpp").read_text(encoding="utf-8-sig")
glow_table = glow_h[glow_h.index("enum class SurvivorGlowMenuAction"):glow_h.index("template <class Line")]
glow_paint = glow_h[glow_h.index("template <class Line, class Rule, class Footer, class OnOff, class Col>\nvoid SurvivorGlowMenuPaint"):]
glow_paint = glow_paint[:glow_paint.index("\n}\n") + 3]
run("glow", ids(glow_paint, glow_table) + r'''
static const wchar_t* UiText(UiId, const wchar_t* t) { return t; }
constexpr int kMenuPageSurvivorGlow = 1, kMenuPageCombatVisual = 2, kGlowStateCvarCount = 5;
static int g_survivorGlowSel = -1, g_survivorGlowRenderSel = -1;
static int g_survivorGlowColor[8]{}, g_glowStateColor[5]{}, g_survivorGlowBrightnessPct = 100, g_survivorGlowBlurPct = 100;
static bool g_optSurvivorGlowAlways, g_menuLayoutDry = true;
static int g_menuContentBottom, g_menuFrameDesignH, applied;
static void SurvivorGlowDescribeW(int, wchar_t* b, int) { wcscpy_s(b, 80, L"v"); }
static void GlowStateDescribeW(int, wchar_t* b, int) { wcscpy_s(b, 72, L"v"); }
static void SurvivorGlowToggleAlways() { g_optSurvivorGlowAlways = !g_optSurvivorGlowAlways; SaveSettings(); }
static void ClientUxApplyForceCvars(bool) { ++applied; }
static void MenuNoteBottom(int) {}
static unsigned long MenuOutlineTipFont() { return 0; }
static int MenuSy(int v) { return v; } static int MenuSx(int v) { return v; }
static int MenuFooterReserve() { return 0; }
static void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) {}
''' + glow_table + glow_paint + block(glow, r"^bool SurvivorGlowMenuKey\(int digit\) \{") + r'''
int main() {
    g_menuPage = kMenuPageSurvivorGlow;
    for (g_menuSub = 0; g_menuSub < SurvivorGlowMenuPageCount(); ++g_menuSub) {
        painted.rows.clear(); painted.footer = false;
        SurvivorGlowMenuPaint(Line, Nothing, Footer, 0, 0, 0, 0, 0, MenuOnOff, [](bool) { return COLORREF(0); });
        CheckDigits(9);
        for (int digit = 1; digit <= 9; ++digit) {
            const auto* row = SurvivorGlowMenuItemAt(g_menuSub, digit);
            assert(row == &kSurvivorGlowMenuItems[g_menuSub * 9 + digit - 1]);
            const int before = saves;
            assert(SurvivorGlowMenuKey(digit));
            const bool writes = row->action == SurvivorGlowMenuAction::ToggleAlways
                || row->action == SurvivorGlowMenuAction::ResetRenderValues
                || row->action == SurvivorGlowMenuAction::ResetStateColors;
            // Selection rows save nothing; toggles and resets save exactly once.
            assert(saves == before + (writes ? 1 : 0));
            if (row->action == SurvivorGlowMenuAction::SelectSurvivor) assert(g_survivorGlowSel == row->valueIndex);
            if (row->action == SurvivorGlowMenuAction::SelectStateColor) assert(g_survivorGlowRenderSel == row->valueIndex + 2);
        }
        const int before = saves;
        SurvivorGlowMenuKey(10);
        assert(saves == before);  // no row 10: nothing changes
    }
    assert(saves == 3 && applied == 2);
}
''')
# Exercise the actual themed and classic draw decisions, replacing only surface output.
engine = locate("skeeto_menu_paint_engine.cpp").read_text(encoding="utf-8-sig")
chrome = locate("skeeto_menu_chrome.cpp").read_text(encoding="utf-8-sig")
plugin = locate("skeeto_plugins_menu.cpp").read_text(encoding="utf-8-sig")
plugin_page = locate("skeeto_plugins_menu.h").read_text(encoding="utf-8-sig")
plugin_rows = block(plugin_page.split("if (ready && !skplugins::Pending())")[1], r"^\s*for \(int row")
world = locate("skeeto_client_convenience_menu.h").read_text(encoding="utf-8-sig")
world_paint = locate("skeeto_client_convenience_menu.cpp").read_text(encoding="utf-8-sig")
world_rows = block(world_paint, r"^\s*for \(int i = MenuRowBegin\(kWModelScaleMenuItems")
radar = locate("skeeto_supply_radar_menu.cpp").read_text(encoding="utf-8-sig")
radar_row = block(radar, r"^\s*if \(index >= 0\)")
with tempfile.TemporaryDirectory(prefix="skeeto-menu-rows-") as temp:
    source = (r'''
#include "menu/shell/art/skeeto_menu_art.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "platform/skeeto_plugins.h"
#include "menu/shell/skeeto_menu_page.h"
#include "shared/skeeto_ui_text.cpp"
#include "shared/ui_ids/client.generated.h"
#include "shared/ui_ids/radar.generated.h"
#include "shared/ui_ids/script.generated.h"
#include <cassert>
#include <algorithm>
#include <string>
using namespace skmenuart;
constexpr COLORREF coral = 6, white = RGB(255,255,255);
#include "bus/helpers/skeeto_surf_helpers.h"
SurfDefaultText g_surfDefaultText{0, 20};
static int g_menuOx = 0, g_menuW = 600;
static int focused, switches, swatches;
static std::wstring caption, hint;
int MenuChoiceDigit() { return 2; }
int MenuSx(int x) { return x; }
int Px(int x) { return x; }
int SurfTextW(const wchar_t* text) { return int(wcslen(text))*8; }
void SurfText(int, int, COLORREF ink, const wchar_t* text) { (ink == 2 ? hint : caption) += text; }
static COLORREF lastColor, keyColor;
void SurfColorSwatch(int,int,int,int,COLORREF ink) { ++swatches; lastColor=ink; }
void Key(const MenuChrome&,int,int,int,int,COLORREF ink,bool) { keyColor=ink; }
void MenuChrome::Heading(const wchar_t*,bool,COLORREF) const { assert(false); }
void MenuChrome::Home(int,int,int,const wchar_t*,COLORREF,int) const { assert(false); }
static int g_menuPage=kMenuPagePluginPage, g_menuSub=0, measured;
static bool g_menuLayoutDry=false, g_menuDiscoveryFailed=false;
static DWORD g_menuDiscoveryNoticeUntil=0;
static int MenuSy(int y){return y;}
static int MenuDesignLineH(){return 20;}
static int MenuHomeStep(){return 30;}
static void MenuNoteBottom(int){}
static std::wstring measuredText;
static void MenuNoteTextDesign(int x,const wchar_t* text){measured=x;measuredText=text;}
static const wchar_t* MenuDiscoveryHeading(const wchar_t* s){return s;}
static bool MenuDiscoveryPage(int){return false;}
enum class MenuStyleAction{CycleBackground,CycleTextColor,CycleTitleColor};
struct Item{int targetPage; MenuStyleAction action;};
const Item* MenuRootItemAt(int,int){return nullptr;}
const Item* MenuStyleItemAt(int,int){return nullptr;}
bool skmenuart::Stamp(int,Tile t,int,int,int,int,COLORREF,int,bool) {
    focused += t == focus; switches += t == switchRail;
    return true;
}
namespace skeeto_nav {
constexpr int kRadarItemBase=32;
int RadarGet(int index){return index;}
int RadarMaximum(int index){return index==0?1:100;}
const wchar_t* RadarItemName(unsigned){return L"item";}
}
''' + world[world.index("enum class WModelScaleMenuAction"):world.index("static const WModelScaleMenuItem*")]
        + block(radar, r"^static const UiTextEntry kRadarUiLabels") + ";\n"
        + block(chrome, r"^bool MenuChrome::Row\(")
        + block(plugin, r"^void PluginMenuValue\(")
        + block(engine, r"^static void MenuPaintNumberedLine\(")
        + block(engine, r"^void MenuPagePaint::Line\(") + r'''
int main() {
    skmenuart::Theme theme{{},nullptr,0,5,0,0,0};
    MenuChrome chrome{};
    chrome.style = &theme;
    chrome.text = 1; chrome.adjust = 2; chrome.muted = 3;
    const COLORREF cText=1,cAdjust=2,cMuted=3,cTitle=4,background=5;
    bool themed=false;
    MenuPagePaint painter{chrome,themed,background,cText,0,cMuted,cTitle,cTitle,0,0,cAdjust};
    auto line = [&](int y, MenuRowStyle row, const wchar_t* text, COLORREF swatch = CLR_INVALID) {
        painter.Line(y, row, text, swatch);
    };
    themed=true; g_menuPage=kMenuPageRoot; g_menuLayoutDry=true;
    line(58,cText,L"[1] Viewmodel adjustments");
    assert(measured==136 && measuredText==L"[1] Viewmodel adjustments");
    theme.illustrated=true; theme.labelStart=124;
    line(58,cText,L"[1] Viewmodel adjustments");
    assert(measured==244 && measuredText==L"Viewmodel adjustments");
    theme.illustrated=false; themed=false; g_menuPage=kMenuPagePluginPage; g_menuLayoutDry=false;
    skplugins::Page page{};
    page.count=1;
    page.items[0].type=SKT_MENU_NUMBER;
    page.items[0].value=2.5;
    wcscpy_s(page.items[0].label,L"Volume");
    auto pluginRow=[&](int g_pluginMenuSelection) {
        wchar_t text[320]{};
''' + plugin_rows + r'''
    };
    const auto onoff=MenuOnOff;
    const auto col=MenuToggleStyle;
    auto worldRows=[&](WModelScaleMenuAction g_wmsSelection) {
        auto& ui = painter;
        wchar_t buf[192]{}; int y=50,lh=20;
        bool g_optWModelScale=true;
        float g_optWModelScaleSi=1.f,g_optWModelScaleCommon=1.f;
''' + world_rows + r'''
    };
    auto radarRow=[&](int index,int g_radarMenuSel) {
        auto& ui = painter;
        wchar_t buf[192]{}; int y=50,row=index;
''' + radar_row + r'''
    };
    for (const bool english : {false, true}) {
        g_uiEnglish = english;
        auto draw = [&](MenuRowStyle row, const wchar_t* label, int width=600, bool inlineValue=false) {
            int x=0;
            focused=switches=swatches=0;
            caption.clear(); hint.clear();
            g_menuW=width;
            return chrome.Row(x,0,2,label,row,inlineValue,4);
        };
        for (const bool on : {false,true}) {
            const auto toggle = MenuToggleStyle(on);
            const auto label = std::wstring(L"item ") + MenuOnOff(on);
            assert(!draw(toggle.ink,label.c_str()) && !switches);
            assert(draw(toggle,label.c_str()) && switches==1 && !focused && caption==label);
            assert(!draw(toggle,(label+L" (local)").c_str()) && !switches);
            assert(!draw(toggle,label.c_str(),60) && !switches);
        }
        wchar_t label[128]=L"[9] setting";
        const auto row = MenuChoiceLabel(label,_countof(label),2,MenuToggleStyle(false).ink);
        MenuRenumberItem(label,_countof(label),2);
        const auto value = std::wstring(label+4+wcslen(L"setting"));
        assert(!draw(chrome.adjust,label+4) && !focused);
        assert(draw(row,label+4) && focused==1 && !switches && swatches==1);
        assert(caption==L"setting" && hint==value);
        assert(!draw(row,label+4,60) && focused==1 && !swatches);
        MenuPaintNumberedLine(0,0,row,1,2,label);
        assert(caption==L"[2] setting" && hint==value);
        assert(!draw(row,label+4,600,true) && !swatches);
        for (bool skin : {false,true}) {
            themed=skin;
            for (int digit : {2,3}) {
                for (COLORREF color : {chrome.adjust,chrome.muted,MenuToggleStyle(true).ink}) {
                    wchar_t preview[128]{};
                    swprintf_s(preview,L"[%d] color",digit);
                    const auto sample=MenuPreviewLabel(preview,_countof(preview),digit,color);
                    focused=switches=swatches=0; caption.clear(); hint.clear();
                    g_menuLayoutDry=true;
                    line(52,sample,preview);
                    assert(!swatches && measured==(skin?24:14)+23);
                    g_menuLayoutDry=false;
                    line(52,sample,preview);
                    assert(swatches==1 && lastColor==color && !switches);
                    assert(focused==int(skin && digit==2));
                    if (skin) assert(keyColor==(digit==2?chrome.adjust:theme.accent));
                    assert(hint==(digit==2?value:value.substr(0,value.size()-3)));
                }
            }
            // Independent selections must not follow MenuChoiceDigit() (fixed at 2 above).
            for (int selection : {0,1,2}) {
                focused=switches=0; hint.clear();
                worldRows(selection == 1 ? WModelScaleMenuAction::Si : selection == 2 ?
                          WModelScaleMenuAction::Common : WModelScaleMenuAction::ToggleEnabled);
                assert(focused==int(skin && selection!=0) && switches==int(skin));
                assert(std::count(hint.begin(),hint.end(),L'<')==int(selection!=0));
                for (int index : {0,1,2}) {
                    focused=switches=0; hint.clear();
                    radarRow(index,selection);
                    const bool selected=index!=0 && selection==index;
                    assert(focused==int(skin && selected) && switches==int(skin && index==0));
                    assert(std::count(hint.begin(),hint.end(),L'<')==int(selected));
                }
            }
            for (int selection : {-1,0}) {
                focused=switches=swatches=0; caption.clear(); hint.clear();
                pluginRow(selection);
                assert(caption==(skin?L"Volume  2.5":L"[1] Volume  2.5"));
                assert(hint==(selection==0?value:value.substr(0,value.size()-3)));
                assert(focused==int(skin && selection==0) && !switches && !swatches);
            }
        }
        wchar_t combo[128]=L"scale -/+  Shift+-/+";
        const auto shortcut = MenuShortcutLabel(combo,_countof(combo),2,chrome.adjust);
        assert(!draw(shortcut,combo) && focused==1);
        MenuPaintNumberedLine(0,0,shortcut,1,2,combo);
        assert(caption==L"scale   Shift+" && hint==L"-/+-/+  <");
    }
}
''')
    exe = Path(temp) / "rows.exe"
    compile_cpp([write_cpp(Path(temp) / "rows.cpp", source)], exe,
                flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE, CORE.parent / "plugin_sdk/include"])
    check_fixture(exe)
print("PASS menu page actions, settings writes, bilingual classic and themed row controls")
