"""Drive production painters and key handlers together: the digit a player sees runs that row."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CORE, block, compile_run

PAGE = (CORE / "menu/shell/skeeto_menu_page.h").read_text(encoding="utf-8-sig")
HELPERS = block(PAGE, r"^inline void MenuRenumberItem\(") + "\n" + PAGE[
    PAGE.index("constexpr int MenuRowPagesFor(int count)"):PAGE.index("inline const wchar_t* MenuOnOff(")]
COMMON = r'''
#include <Windows.h>
#include <cassert>
#include <string>
#include <vector>
constexpr int kMenuItemsPerPage = 9;
static const wchar_t* MenuOnOff(bool v) { return v ? L"on" : L"off"; }
static COLORREF MenuToggleRgb(bool) { return 0; }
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
static void Line(int, COLORREF, const wchar_t* t) { if (t[0] == L'[') painted.rows.push_back(t); }
static void Nothing() {}
static void Footer() { painted.footer = true; }
static void CheckDigits(size_t expected) {
    assert(painted.rows.size() == expected && painted.footer);
    for (size_t i = 0; i < painted.rows.size(); ++i)
        assert(painted.rows[i].compare(0, 3, L"[" + std::to_wstring(i + 1) + L"]") == 0);
}
'''


def ids(*texts: str) -> str:
    return "enum class UiId { " + ", ".join(sorted(set(re.findall(r"UiId::(\w+)", "".join(texts))))) + " };\n"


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
static bool g_optKillFeed, g_killFeedRecordGaveUp; static int g_killFeedRecordTries, g_killFeedRecordSearchAt;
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
        assert(KillFeedHudMenuKey(digit));
        const bool choice = action == KillFeedMenuAction::AdjustScale || action == KillFeedMenuAction::CycleSiLang
            || action == KillFeedMenuAction::CycleSide || action == KillFeedMenuAction::CycleStyle
            || action == KillFeedMenuAction::CycleIconStyle;
        // A choice row only selects; every other row acts once and saves once.
        assert(choice ? (selected == digit && saves == before) : saves == before + 1);
        if (action == KillFeedMenuAction::Toggle) assert(g_optKillFeed != on && cleared == (on ? 1 : 0));
        if (!choice) selected = sel;
    }
    selected = 2;
    assert(KillFeedHudMenuAdjust(1) && g_killFeedScale == 105 && saves == 3);
    assert(!KillFeedHudMenuKey(8) && saves == 3);
    assert(KillFeedHudMenuKey(0) && g_menuPage == kMenuPageCustomHudHub && saves == 3);
    painted.rows.clear(); painted.footer = false;
    KillFeedMenuPaint(Line, Nothing, Footer, 0, 0, 0, 0, 0);
    assert(painted.rows.empty());  // another page paints nothing here
}
''')

# Specialized page: runtime-named line toggles, then the Tank count mode that moved here.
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
static const wchar_t* ElimTankModeName() { return g_elimTankMode ? L"all" : L"own"; }
static void ClampElimHud() {}
''' + elim_table + elim_paint + block(elim, r"^bool ElimHudLinesMenuKey\(int digit\) \{") + r'''
int main() {
    g_menuPage = kMenuPageElimLines;
    ElimHudLinesMenuPaint(Line, Nothing, Footer, 0, 0);
    CheckDigits(kElimLineCount + 1);
    for (int digit = 1; digit <= kElimLineCount; ++digit) {
        assert(ElimHudLinesMenuKey(digit) && !ElimLineOn(digit - 1) && saves == digit && g_elimTankMode == 0);
    }
    assert(ElimHudLinesMenuKey(9) && g_elimTankMode == 1 && saves == 9);
    assert(painted.rows[8].find(L"Tank") != std::wstring::npos);
    assert(!ElimHudLinesMenuKey(10) && saves == 9);
    ElimHudLinesMenuKey(0);
    assert(g_menuPage == kMenuPageElimHud && saves == 9);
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
static int g_survivorGlowSel = -1, g_survivorGlowRenderSel = -1, g_glowStateSel = -1;
static int g_survivorGlowColor[8]{}, g_glowStateColor[5]{}, g_survivorGlowBrightnessPct = 100, g_survivorGlowBlurPct = 100;
static bool g_optSurvivorGlowAlways, g_menuLayoutDry = true;
static int g_menuContentBottom, g_menuFrameDesignH, applied;
static void SurvivorGlowDescribeW(int, wchar_t* b, int) { wcscpy_s(b, 80, L"v"); }
static void GlowStateDescribeW(int, wchar_t* b, int) { wcscpy_s(b, 72, L"v"); }
static void SurvivorGlowConfigChanged() {}
static void ClientUxApplyForceCvars(bool) { ++applied; }
static void MenuNoteBottom(int) {}
static unsigned long MenuOutlineTipFont(unsigned long*, int*) { return 0; }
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
            if (row->action == SurvivorGlowMenuAction::SelectStateColor) assert(g_glowStateSel == row->valueIndex);
        }
        const int before = saves;
        SurvivorGlowMenuKey(10);
        assert(saves == before);  // no row 10: nothing changes
    }
    assert(saves == 3 && applied == 2);
}
''')
print("PASS menu page actions: kill feed, kill HUD row settings and survivor glow draw, act and save per row")
