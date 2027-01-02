from __future__ import annotations

from pathlib import Path
import re
import tempfile

import _fixture_paths
from test_support.harness import block, compile_run
from test_support import menu_routes
from generate_menu_discovery import array_rows
from skeeto_core_paths import CLIENT_RUNTIME, locate


source = locate("skeeto_custom_hud_hub_menu.h").read_text(encoding="utf-8-sig")
key = locate("skeeto_custom_hud_hub_menu.cpp").read_text(encoding="utf-8-sig")
bus = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
pages = locate("skeeto_menu_pages.h").read_text(encoding="utf-8-sig")
english = locate("skeeto_ui_en.inc").read_text(encoding="utf-8-sig")

marker = "static constexpr CustomHudMenuItem kCustomHudMenu[] = {"
assert source.count(marker) == 1, "custom HUD menu must have one ordered descriptor table"
start = source.find(marker)
assert start >= 0, "custom HUD menu must have one ordered descriptor table"
end = source.find("\n};", start)
assert end >= 0, "custom HUD descriptor table is not closed"
table = source[start:end]

row_pattern = re.compile(
    r'UiId::(?P<name>\w+), L"(?:\\.|[^"\\])*", UiId::(?P<desc>\w+), L"(?:\\.|[^"\\])*", '
    r'CustomHudMenuAction::(?P<action>\w+), (?P<target>[^,]+)'
)
rows = [row_pattern.fullmatch(", ".join(fields)) for fields in array_rows(source, "kCustomHudMenu")]
assert rows and all(rows), "every table row must be a complete descriptor"

# Custom HUD titles and explanatory lines are separate localized resources.
# A title accidentally bound to its description is especially visible in EN,
# where description strings start with indentation to render as a subline.
english_text = {
    match.group("id"): match.group("text")
    for match in re.finditer(
        r'SKEETO_UI\((?P<id>\w+), L"(?P<text>(?:\\.|[^"\\])*)"\)',
        english,
    )
}
for row in rows:
    name_id, desc_id = row.group("name"), row.group("desc")
    assert name_id != desc_id, f"title and description share UiId::{name_id}"
    localized_name = english_text.get(name_id)
    assert localized_name is None or not localized_name.startswith("    "), (
        f"title UiId::{name_id} resolves to an indented description"
    )

actions = [row.group("action") for row in rows]
assert actions[:5] == [
    "ReloadUi",
    "ReloadVideoMode",
    "ToggleHideAllCustomHud",
    "TogglePauseSampling",
    "ToggleHudResolutionScale",
], "reload, hide, pause, and scaling controls must keep their approved order"
assert 'L"    重建 Skeeto 字体和界面贴图缓存，游戏内更改显示模式后字体消失时使用。控制台：skeeto_ui_reload"' in table
assert 'L"    游戏会卡死一段时间然后恢复，可以触发资源重载。控制台：skeeto_ui_videomode_reload"' in table
assert 'L"    临时隐藏SKT的所有自定义HUD，不改变各 HUD 的开关状态，不影响隐藏原版 HUD；控制台指令：skeeto_hud_toggle"' in table
assert 'L"    自定义 HUD、世界 HUD、统计与命中反馈全部暂停，菜单与准星保留。"' in table
assert "SurfWrapDesign(y, ui.cMuted, desc, MenuHintGap())" in key, "custom HUD descriptions should remain gray"
assert "打开 Skeeto 使用说明" not in source and "OpenSkeetoManual" not in source
assert "开启物资雷达后游戏可能会有掉帧现象。" not in source
assert actions.count("TogglePauseSampling") == 1
assert actions.count("ToggleHideAllCustomHud") == 1
assert actions.count("ToggleHudResolutionScale") == 1
assert actions[5] == "AdjustNudgeStep"
assert "case CustomHudMenuAction::AdjustNudgeStep:\n\t\treturn MenuSelectChoice(digit);" in key
assert "MenuChoiceLabel(buf, _countof(buf), i - start + 1, ui.cAdjust)" in key
routes = menu_routes.load()
assert routes["kMenuPageCustomHudHub"].adjust == "CustomHudHubMenuAdjust"
adjust = block(locate("skeeto_custom_hud_hub_menu.cpp").read_text(encoding="utf-8-sig"), r"^void CustomHudHubMenuAdjust\(")
assert "MenuChoiceDigit()" in adjust and "kCustomHudMenu[index].action != CustomHudMenuAction::AdjustNudgeStep" in adjust
assert "ClampAdd(g_hudNudgeStep, dir, 1, kHudNudgeMax)" in adjust
assert actions[6] == "OpenSettings" and rows[6].group("target") == "kMenuPageHudSteamAvatars"
assert "ToggleSignal" not in actions and "kHudSuiteParts" in source
assert 'L"在场特感数量"' in source and 'L"地图和计时器"' in source
assert "HudSuiteSiCountFlag(page.suite)" in key and "HudSuiteMissionFlag(page.suite)" in key
assert "kHudSuiteSiCount" in source and "kHudSuites" in source
parts = source[source.index("kHudSuiteParts[]"):source.index("static_assert(_countof(kHudSuiteParts)")]
assert 'L"在场特感数量"' in parts and 'L"地图和计时器"' in parts
suite_rows = array_rows(source, "kHudSuites")
assert routes["kMenuPageHudSuites"].pages == "MenuRowPages(kHudSuites)"
assert len({row[3] for row in suite_rows}) == len(suite_rows)
for label, _, page, suite, menu, _ in suite_rows:
    name = suite.removeprefix("HudSuite::")
    assert (label, page) == (f"UiId::{name}Name", f"kMenuPage{name}")
    assert routes[page].rows == (menu,) and routes[page].pages == f"MenuRowPages({menu})"
    entries = array_rows(source, menu)
    links = [(row[0], row[2]) for row in entries if row[2] != "-1"]
    assert links == [(f"UiId::{name}Parts", page + "Parts")]
    assert routes[page + "Parts"].rows == ("kHudSuiteParts",)
    assert all(row[0] != "UiId::HudSuiteSiCount" for row in entries)
assert "g_hudSuite = g_hudSuite == page.suite ? HudSuite::Off : page.suite;" in key

# Stress the real painter, lookup and key path with the components link moved
# beyond the first nine controls. Keep the catalog in this checkout untouched.
suite_menu = source[source.index("struct HudSuiteMenuItem"):source.index("struct HudSteamAvatarMenuItem")]
signal = array_rows(source, "kSignalMenu")
link = next(row for row in signal if row[2] != "-1")
controls = [row for row in signal if row != link]
expanded = (controls * 9)[:9] + [link]
a = suite_menu.index("{", suite_menu.index("kSignalMenu[]")) + 1
b = suite_menu.index("};", a)
suite_menu = suite_menu[:a] + ",\n".join("{" + ", ".join(row) + "}" for row in expanded) + suite_menu[b:]
probe = r"""
#include <cassert>
#include <string>
#include "menu/shell/skeeto_menu_page.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/ui_ids/hud.generated.h"
const wchar_t* const g_uiEnglishText[kUiTextCapacity]{};
HudSuite g_hudSuite = HudSuite::Off;
HudSuiteOptions g_hudSuiteOptions[int(HudSuite::Count)];
int g_menuPage = kMenuPageHudSuites, g_menuSub, saves;
void MenuNavigate(int page) { g_menuPage = page; g_menuSub = 0; }
void SaveSettings() { ++saves; }

void EngClientCmd(const char*) {}
int MenuDesignLineH() { return 20; }
int MenuHintGap() { return 2; }
int SurfWrapDesign(int y, COLORREF, const wchar_t*, int) { return y; }
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_page_paint.h"
static std::wstring title, first;
void MenuPagePaint::Line(int y, MenuRowStyle, const wchar_t* text, COLORREF) const {
    if (y == 10) title = text;
    if (y == 48) first = text;
}
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {}
""" + suite_menu + block(key, r"^void HudSuiteMenuPaint\(") + "\n" + key[key.index("bool CustomHudHubMenuKey("):key.index("if (g_menuPage == kMenuPageHudSteamAvatars)")] + r"""
    return false;
}
int main() {
    static_assert(MenuRowPages(kSignalMenu) == 2);
    int i = 0;
    while (i < int(_countof(kHudSuites)) && kHudSuites[i].suite != HudSuite::Signal) ++i;
    assert(i < int(_countof(kHudSuites)));
    g_menuSub = i / kMenuItemsPerPage;
    assert(CustomHudHubMenuKey(MenuRowDigit(i)) && g_menuPage == kMenuPageSignal);
    g_menuSub = 1;
    MenuChrome chrome{};
    MenuPagePaint ui{chrome, false};
    auto paint = [&] { title.clear(); first.clear(); HudSuiteMenuPaint(ui); };
    paint();
    assert(title == L"SIGNAL HUD套件 (2/2)" && first.find(L"[1] SIGNAL 组件") == 0);
    assert(CustomHudHubMenuKey(1) && g_menuPage == kMenuPageSignalParts);
    g_menuSub = 1;
    paint();
    assert(title == L"SIGNAL 组件 (2/2)" && first.find(L"[1] 在场特感数量") == 0);
    assert(CustomHudHubMenuKey(1) && saves == 1 && !HudSuiteSiCountFlag(HudSuite::Signal));
    assert(HudSuiteSiCountFlag(HudSuite::Relay));
    const int before=HudSuiteMask(HudSuite::Signal);
    assert(before & (1<<HudPartVoice));
    assert(CustomHudHubMenuKey(3) && saves==2);
    assert(HudSuiteMask(HudSuite::Signal)==(before ^ (1<<HudPartVoice)));
    assert(HudSuiteMask(HudSuite::Relay) & (1<<HudPartVoice));
    const int self=1<<HudPartInteraction, peers=1<<HudPartWorldInteraction;
    assert((before & (self|peers)) == (self|peers));
    const int prior=HudSuiteMask(HudSuite::Signal);
    for(int digit : {4,5,4,5}) {
        const int old=HudSuiteMask(HudSuite::Signal);
        assert(CustomHudHubMenuKey(digit));
        assert(HudSuiteMask(HudSuite::Signal)==(old ^ (digit==4 ? self:peers)));
        assert((HudSuiteMask(HudSuite::Relay) & (self|peers)) == (self|peers));
    }
    assert(HudSuiteMask(HudSuite::Signal)==prior);
    assert(CustomHudHubMenuKey(0) && g_menuPage == kMenuPageSignal);
    assert(CustomHudHubMenuKey(0) && g_menuPage == kMenuPageHudSuites);
    g_menuSub = 1;
    paint();
    assert(title == L"HUD套件 (2/2)" && first.find(L"[1] BLOOM HUD套件（花信）") == 0);
    assert(CustomHudHubMenuKey(1) && g_menuPage == kMenuPageBloom);
    assert(CustomHudHubMenuKey(1) && g_hudSuite == HudSuite::Bloom && saves == 7);
    assert(CustomHudHubMenuKey(2) && g_menuPage == kMenuPageBloomParts);
    g_menuSub = 1;
    assert(CustomHudHubMenuKey(3) && !(HudSuiteMask(HudSuite::Bloom) & (1<<HudPartVoice)));
    assert(HudSuiteMask(HudSuite::Rush) & (1<<HudPartVoice));
    assert(CustomHudHubMenuKey(0) && g_menuPage == kMenuPageBloom);
    assert(CustomHudHubMenuKey(0) && g_menuPage == kMenuPageHudSuites);
    // The two tactical suites follow BLOOM on page two. Toggling either
    // progress component must leave all other suites' choices untouched.
    const int bloomMask = HudSuiteMask(HudSuite::Bloom);
    for (auto suite : {HudSuite::Mw4, HudSuite::Bf6}) {
        const bool mw = suite == HudSuite::Mw4;
        const auto other = mw ? HudSuite::Bf6 : HudSuite::Mw4;
        const int otherMask = HudSuiteMask(other);
        g_menuSub = 1;
        assert(CustomHudHubMenuKey(mw ? 2 : 3));
        assert(g_menuPage == (mw ? kMenuPageMw4 : kMenuPageBf6));
        assert(CustomHudHubMenuKey(1) && g_hudSuite == suite);
        assert(CustomHudHubMenuKey(2) && g_menuPage == (mw ? kMenuPageMw4Parts : kMenuPageBf6Parts));
        g_menuSub = 1;
        const int initial = HudSuiteMask(suite);
        assert(CustomHudHubMenuKey(4) && HudSuiteMask(suite) == (initial ^ self));
        assert(CustomHudHubMenuKey(5) && HudSuiteMask(suite) == (initial ^ self ^ peers));
        assert(HudSuiteMask(other) == otherMask && HudSuiteMask(HudSuite::Bloom) == bloomMask);
        assert(CustomHudHubMenuKey(0) && CustomHudHubMenuKey(0) && g_menuPage == kMenuPageHudSuites);
    }
}
"""
with tempfile.TemporaryDirectory(prefix="skeeto-suite-menu-") as temp:
    compile_run(probe, Path(temp))

steam_rows = array_rows(source, "kHudSteamAvatarMenuItems")
assert [row[2] for row in steam_rows] == ["&g_optHudSteamAvatars", "&g_optStockHudSteamAvatars"]
assert "g_menuPage == kMenuPageHudSteamAvatars" in key
assert "MenuRowAt(kHudSteamAvatarMenuItems, g_menuSub, digit)" in key
assert "!g_optStockHudSteamAvatars" in locate("skeeto_stock_hud_avatar.cpp").read_text(encoding="utf-8-sig")
assert actions.count("ReloadUi") == 1
assert actions.count("ReloadVideoMode") == 1
assert "TeamHudIdleCrashWarning" not in source and "TeamHudIdleCrashWarning" not in english
assert actions.count("OpenTabBoard") == 1 and actions.count("OpenChapterStats") == 1
assert next(row.group("target").strip() for row in rows if row.group("action") == "OpenTabBoard") == "kMenuPageTabBoard"
assert next(row.group("target").strip() for row in rows if row.group("action") == "OpenChapterStats") == "kMenuPageChapStats"

for row in rows:
    action = row.group("action")
    target = row.group("target").strip()
    if action in {"OpenSettings", "OpenTabBoard", "OpenChapterStats"}:
        assert target != "-1", f"{action} row has no destination"
    else:
        assert target == "-1", f"{action} row must not have a page destination"

assert routes["kMenuPageCustomHudHub"].pages == "CustomHudMenuPageCount()", (
    "custom HUD page count must derive from descriptor count"
)
assert "constexpr int kMenuItemsPerPage = 9;" in pages
assert "static constexpr int kCustomHudMenuItemsPerPage = kMenuItemsPerPage;" in source
assert "return (CustomHudMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;" in source
assert "const CustomHudMenuItem& item = kCustomHudMenu[i]" in key, (
    "custom HUD drawing must read the ordered descriptors"
)
key_access = "const CustomHudMenuItem& item = kCustomHudMenu[displayIndex]"
assert key_access in key, (
    "custom HUD key dispatch must use the same ordered descriptors"
)
assert key.index("if (displayIndex < 0 || displayIndex >= CustomHudMenuItemCount()) return false;") < key.index(key_access), (
    "key dispatch must reject blank or invalid positions before indexing the table"
)
assert "CustomHudDisplayItem" not in source, "the index remapper must be removed"
assert "UiTextList<52> kNames" not in source and "UiTextList<52> kDesc" not in source
assert "static const int kSub[]" not in source

print(f"custom HUD menu descriptors: {len(rows)}; ordering and shared wiring passed")
