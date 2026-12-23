"""One route per page, one row order, and a pinned list of routing exceptions."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import menu_page_ids
from test_support import menu_routes
from test_support.harness import CORE, block, compile_run

routes = menu_routes.load()
pages = set(menu_page_ids())
assert set(routes) == pages, ("every page id needs exactly one route", pages ^ set(routes))


def names(predicate) -> set[str]:
    return {page.removeprefix("kMenuPage") for page, route in routes.items() if predicate(route)}


movable = names(lambda r: r.move != "nullptr")
previewed = names(lambda r: r.preview != "false")
assert names(lambda r: r.key == "MenuIgnoreInput") == {"LegacyRedirect", "AmmoSegHud"}
assert names(lambda r: r.paint == "(void)0") == {"LegacyRedirect", "AmmoSegHud"}
assert movable - previewed == {
    "ThrowNoticeHud", "OverlayAmmo", "OverlayReload", "OverlayFireGate", "LastMusic", "ChatUiPosition",
}, "a movable page normally previews its layout; justify a new exception here"
assert previewed - movable == {"ClientDmgNum", "AmmoSegHud"}

fixed_single = names(lambda r: r.rows != () and r.pages == "1")
assert fixed_single == {"HudSuites", "Signal", "DeadPrint", "Orbit", "Koi"}, (
    "a row table must supply its own page count", fixed_single)

declared = {table for route in routes.values() for table in route.rows}
for page, route in routes.items():
    counted = re.fullmatch(r"MenuRowPages\((\w+)\)", route.pages)
    if counted:
        # A family sharing one table declares it on its first page only.
        assert route.rows == (counted[1],) or (not route.rows and counted[1] in declared), (
            page, "page count and discovery must name the same table")

# Left/Right both pages and moves on a movable multi-page page. ElimHud already did; add no more.
assert {p for p, r in routes.items() if r.move != "nullptr" and r.rows and "ElimHud" in p} == {"kMenuPageElimHud"}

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
