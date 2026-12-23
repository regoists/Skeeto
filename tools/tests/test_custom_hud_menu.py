from __future__ import annotations

import _fixture_paths
from test_support.harness import block
from test_support import menu_routes
import re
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
assert "SurfWrapDesign(y, cMuted, desc, MenuHintGap())" in source, "custom HUD descriptions should remain gray"
assert "打开 Skeeto 使用说明" not in source and "OpenSkeetoManual" not in source
assert "开启物资雷达后游戏可能会有掉帧现象。" not in source
assert actions.count("TogglePauseSampling") == 1
assert actions.count("ToggleHideAllCustomHud") == 1
assert actions.count("ToggleHudResolutionScale") == 1
assert actions[5] == "AdjustNudgeStep"
assert "case CustomHudMenuAction::AdjustNudgeStep:\n\t\treturn MenuSelectChoice(digit);" in key
assert "MenuChoiceLabel(buf, _countof(buf), i - start + 1, cAdjust)" in source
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
assert source.index("kSignalMenu[]") < source.index("kHudSuiteParts[]")
assert 'L"在场特感数量"' not in source[source.index("kSignalMenu[]"):source.index("kHudSuiteParts[]")]
assert "g_hudSuite = g_hudSuite == page.suite ? HudSuite::Off : page.suite;" in key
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
assert "const CustomHudMenuItem& item = kCustomHudMenu[i]" in source, (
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
