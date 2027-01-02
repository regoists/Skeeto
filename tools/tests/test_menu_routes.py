"""One route per page, one row order, and a pinned list of routing exceptions."""
import _fixture_paths  # noqa: F401
from collections import Counter
from pathlib import Path
import re
import tempfile

from generate_menu_discovery import array_rows, flatten_proxy_source
from skeeto_core_paths import menu_page_ids
from test_support import menu_routes
from test_support.harness import CORE, block, compile_run

routes = menu_routes.load()
try:
    menu_routes.parse("\nSKEETO_MENU_ROUTE(Example, (), Key, Adjust, 1, nullptr, false, false, Paint(ui); Save())")
except ValueError as error:
    assert "painter name" in str(error)
else:
    raise AssertionError("routes must reject inline paint logic")

pages = set(menu_page_ids())
assert set(routes) == pages, ("every page id needs exactly one route", pages ^ set(routes))


def names(predicate) -> set[str]:
    return {page.removeprefix("kMenuPage") for page, route in routes.items() if predicate(route)}


movable = names(lambda r: r.move != "nullptr")
previewed = names(lambda r: r.preview != "false")
assert names(lambda r: r.key == "MenuIgnoreInput") == {"LegacyRedirect", "AmmoSegHud"}
assert names(lambda r: r.paint == "MenuNoPaint") == {"LegacyRedirect", "AmmoSegHud"}
assert movable - previewed == {
    "MenuStyle",  # The visible panel itself moves. This must not enable unrelated HUD previews.
    "ThrowNoticeHud", "OverlayAmmo", "OverlayReload", "OverlayFireGate", "LastMusic", "ChatUiPosition",
}, "a movable page normally previews its layout; justify a new exception here"
assert previewed - movable == {"ClientDmgNum", "AmmoSegHud"}

fixed_single = names(lambda r: r.rows != () and r.pages == "1")
assert not fixed_single, (
    "a row table must supply its own page count", fixed_single)

declared = {table for route in routes.values() for table in route.rows}
for page, route in routes.items():
    counted = re.fullmatch(r"MenuRowPages\((\w+)\)", route.pages)
    if counted:
        # A family sharing one table declares it on its first page only.
        assert route.rows == (counted[1],) or (not route.rows and counted[1] in declared), (
            page, "page count and discovery must name the same table")

# A file-local table can be declared in a .cpp. Check the same inputs as
# discovery and reject two private tables sharing a routed name.
source = flatten_proxy_source()
definitions = Counter(re.findall(r"\b(k\w+)\[\]\s*=\s*\{", source))
for table in declared:
    assert definitions[table] == 1, ("expected one routed table definition", table, definitions[table])


def counted_table(route: menu_routes.Route) -> bool:
    if route.pages.startswith("MenuRowPages("):
        return True
    if len(route.rows) != 1:
        return False
    # A private table exposes its count through the page's own function.
    count = re.escape(route.pages)
    table = route.rows[0]
    return bool(re.search(rf"\b{count}\s*\{{\s*return\s+MenuRowPages\(\s*{table}\s*\)\s*;\s*\}}", source))


# A movable multi-page HUD needs a position editor to leave arrows for paging.
elim_hud = source.split("kElimHudMenuItems[]")[1].split("};")[0]
elim_lines = source.split("kElimLinesMenuItems[]")[1].split("};")[0]
assert "CycleTankMode" in elim_hud and "ToggleTexture" in elim_hud
assert elim_hud.index("ToggleTexture") < elim_hud.index("CycleTankMode")
assert "CycleTankMode" not in elim_lines
assert "TogglePositionEdit" in elim_hud
overlap = []
for page, route in routes.items():
    if route.move == "nullptr" or not route.rows:
        continue
    tables = [array_rows(source, table) for table in route.rows]
    multi = any(len(rows) > 9 for rows in tables)
    if not counted_table(route) and not page.startswith("kMenuPageOverlay"):
        multi = True
    if multi and not any("TogglePositionEdit" in str(rows) for rows in tables):
        overlap.append((page, route.rows))
assert not overlap, ("a movable multi-page HUD needs an explicit position-edit mode", overlap)


numeric = []
for path in CORE.rglob("*"):
    if path.suffix not in (".cpp", ".h", ".inl") or "ui_main" in path.parts:
        continue
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    numeric += [(path.name, m[0]) for m in re.finditer(r"g_menuPage\s*(?:=|==|!=)\s*[1-9]\d*", text)]
assert not numeric, ("page destinations must use kMenuPage* names", numeric)

# Row helpers: the digit a player sees selects exactly the row at that position.
header = (CORE / "menu/shell/skeeto_menu_page.h").read_text(encoding="utf-8-sig")
helpers = header[header.index("constexpr int MenuRowPagesFor(int count)"):header.index("inline const wchar_t* MenuOnOff(")]
pages_h = (CORE / "menu/shell/skeeto_menu_pages.h").read_text(encoding="utf-8-sig")
fixture = r'''
#include <cassert>
#include <cstddef>
constexpr int kMenuItemsPerPage = 9;
''' + block(pages_h, r"^inline constexpr int MenuPageCountForItems\(int itemCount\) \{") + "\n" + helpers + r'''
struct Row { int action; };
template <size_t N>
void Check() {
    Row rows[N]{};
    for (size_t i = 0; i < N; ++i) rows[i].action = (int)i;
    assert(MenuRowPages(rows) == MenuPageCountForItems((int)N));
    int visited = 0;
    for (int sub = 0; sub < MenuRowPages(rows); ++sub) {
        for (int i = MenuRowBegin(rows, sub); i < MenuRowEnd(rows, sub); ++i, ++visited)
            assert(MenuRowAt(rows, sub, MenuRowDigit(i)) == &rows[i]);
        assert(!MenuRowAt(rows, sub, 0) && !MenuRowAt(rows, sub, 10) && !MenuRowAt(rows, sub, -1));
    }
    assert(visited == (int)N);
    assert(!MenuRowAt(rows, -1, 1) && !MenuRowAt(rows, MenuRowPages(rows), 1));
    assert(MenuRowBegin(rows, MenuRowPages(rows)) >= MenuRowEnd(rows, MenuRowPages(rows)));
}
int main() {
    static_assert(MenuRowPagesFor(0) == 1, "an empty page still exists");
    Check<1>(); Check<9>(); Check<10>(); Check<18>(); Check<19>();
}
'''
with tempfile.TemporaryDirectory(prefix="skeeto-menu-routes-") as temp:
    compile_run(fixture, Path(temp))
print(f"PASS menu routes: {len(routes)} pages, {len(movable)} movable, row digits for 1/9/10/18/19 rows")

# Drive one production page: painted digit, key handler and save count must agree.
impl = (CORE / "menu/pages/skeeto_world_hud_menu.cpp").read_text(encoding="utf-8-sig")
paint = block(impl, r"^void SiHeadMarkMenuPaint\(")
branch = block(impl, r"^\s*if \(g_menuPage == kMenuPageSiHeadMark\) \{")
digits = r'''
#include <Windows.h>
#include <cassert>
#include <string>
#include <vector>
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/pages/skeeto_world_hud_menu.h"

const wchar_t* const g_uiEnglishText[kUiTextCapacity]{};
struct MenuChrome {
    std::vector<std::wstring> rows;
    std::vector<MenuRowStyle> styles;
};
void MenuPagePaint::Line(int, MenuRowStyle row, const wchar_t* text, COLORREF) const {
    if (text[0] != L'[') return;
    chrome.rows.emplace_back(text);
    chrome.styles.push_back(row);
}
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() { hasFooter = true; }
void MenuPagePaint::PageNav(int pages) { footerPages = pages; }
static int MenuDesignLineH() { return 20; }
static int MenuHintGap() { return 2; }
static int SurfWrapDesign(int y, COLORREF, const wchar_t*, int) { return y + 20; }
static const wchar_t* SKEETO_VERSION_W = L"0";
static int g_menuPage = kMenuPageSiHeadMark, g_menuSub;
static void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
static bool master, kinds[kSiHeadMarkKindCount];
static int selected;
int MenuChoiceDigit() { return selected; }
bool MenuSelectChoice(int digit) { selected = digit; return true; }
COLORREF SiHeadMarkColorRgb() { return RGB(255,36,36); }
const wchar_t* SiHeadMarkColorName() { return L"Red"; }
bool SiHeadMarkEnabled() { return master; }
void SiHeadMarkSetEnabled(bool v) { master = v; }
bool SiHeadMarkKindEnabled(int k) { return kinds[k]; }
void SiHeadMarkSetKindEnabled(int k, bool v) { kinds[k] = v; }
static int saves;
static void SaveSettings() { ++saves; }
static void EngClientCmd(const char*) {}
''' + paint + "\nstatic bool Key(int digit) {\n" + branch + "\n    return false;\n}\n" + r'''
int main() {
    int total = 0, expectedSaves = 0;
    for (g_menuSub = 0; g_menuSub < MenuRowPages(kSiHeadMarkMenuItems); ++g_menuSub) {
        MenuChrome chrome;
        const bool themed = false;
        MenuPagePaint ui{chrome, themed};
        SiHeadMarkMenuPaint(ui);
        assert(ui.hasFooter && ui.footerPages == MenuRowPages(kSiHeadMarkMenuItems));
        const auto& rows = chrome.rows;
        for (size_t i = 0; i < rows.size(); ++i) {
            const int digit = (int)i + 1;
            assert(rows[i].compare(0, 3, L"[" + std::to_wstring(digit) + L"]") == 0);
            const auto* row = MenuRowAt(kSiHeadMarkMenuItems, g_menuSub, digit);
            assert(row && rows[i].find(row->name) != std::wstring::npos);
            // The visible digit must run the action of the row drawn there, saving once.
            bool before[kSiHeadMarkKindCount + 1]{ master };
            for (int k = 0; k < kSiHeadMarkKindCount; ++k) before[k + 1] = kinds[k];
            if (row->action == SiHeadMarkMenuAction::CycleColor) {
                assert(chrome.styles[i].kind == MenuRowStyle::Preview && chrome.styles[i].ink == SiHeadMarkColorRgb());
                assert(Key(digit) && selected == digit && saves == expectedSaves);
                ++total;
                continue;
            }
            const int target = row->action == SiHeadMarkMenuAction::ToggleMaster ? 0 : row->kind + 1;
            assert(target >= 0 && target <= kSiHeadMarkKindCount);
            assert(chrome.styles[i].kind == MenuRowStyle::Toggle);
            assert(chrome.styles[i].active == before[target]);
            assert(Key(digit) && saves == ++expectedSaves);
            bool after[kSiHeadMarkKindCount + 1]{ master };
            for (int k = 0; k < kSiHeadMarkKindCount; ++k) after[k + 1] = kinds[k];
            for (int k = 0; k <= kSiHeadMarkKindCount; ++k) assert((before[k] != after[k]) == (k == target));
            ++total;
        }
    }
    assert(total == (int)_countof(kSiHeadMarkMenuItems));
}
'''
with tempfile.TemporaryDirectory(prefix="skeeto-menu-digits-") as temp:
    compile_run(digits, Path(temp))
print("PASS menu digits: painted row, action and save count agree")
