from __future__ import annotations

import _fixture_paths
import re
from functools import lru_cache
from pathlib import Path

from generate_menu_discovery import array_rows, body as cpp_body
from skeeto_core_paths import CORE, locate, menu_page_ids
from test_support.harness import block as cpp_block

ROOT = Path(__file__).resolve().parents[2]

@lru_cache(maxsize=None)
def source(name: str) -> str:
    return locate(name).read_text(encoding="utf-8-sig")

def assert_shared_menu_lookup(owner: str, paint: str, key: str) -> None:
    assert paint in source(owner + ".h"), (owner, "paint", paint)
    assert key in source(owner + ".cpp"), (owner, "key", key)

PAINT = source("skeeto_menu_paint_engine.cpp")
SURVIVOR_GLOW_MENU = locate("skeeto_survivor_glow_menu.h").read_text(encoding="utf-8")
SI_WARNING_MENU = locate("skeeto_si_warning_hud_menu.h").read_text(encoding="utf-8")
WORLD_NAMES_MENU = locate("skeeto_world_names_menu.h").read_text(encoding="utf-8")
LAYOUT = locate("skeeto_mainui_layout.cpp").read_text(encoding="utf-8")
EDITOR = locate("skeeto_mainui_editor.cpp").read_text(encoding="utf-8")


def table_body(source: str, marker: str) -> str:
    # Domain split kept the same tables as constexpr, inline constexpr, or const.
    pattern = re.escape(marker).replace(
        re.escape("static constexpr"),
        r"(?:(?:static|inline)\s+)*(?:constexpr|const)",
    )
    hits = list(re.finditer(pattern, source))
    assert len(hits) == 1, f"expected one table declaration: {marker} (found {len(hits)})"
    tail = source[hits[0].end() :]
    return tail.split("\n};", 1)[0]


def initializer_count(body: str) -> int:
    return len(re.findall(r"^\s*\{UiId::", body, re.MULTILINE))


def braced_body(source: str, start: int) -> str:
    opening = source.find("{", start)
    assert opening >= 0, "expected a C++ block"
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError("unterminated C++ block")


def function_body(text: str, signature: str) -> str:
    # Match a definition at line start, never a declaration or a call site.
    prefix = re.escape(signature.removesuffix("{").strip().removeprefix("static "))
    definition = cpp_block(text, rf"^(?:static )?{prefix}[^;{{}}]*{{", label=signature)
    return definition[definition.index("{") + 1:-1]


HOST = source("skeeto_client_runtime.cpp")
INPUT = source("skeeto_menu_input_runtime.cpp")
SHELL_HEADER = source("skeeto_menu_shell_pages.h")
SCRIPT_HEADER = source("skeeto_skeeto_script_menu.h")
INTERACT_HEADER = source("skeeto_interact_scan_menu.h")
XHAIR_HEADER = source("skeeto_xhair_menu.h")
HOLD_HEADER = source("skeeto_hold_to_fire_menu.h")

_engine_paint = function_body(HOST, "void __fastcall Hooked_EnginePaint(")
_paint_engine = function_body(PAINT, "void MenuPaintEngine(")
_key_impl = function_body(INPUT, "void MenuProcessKeyImpl(")
_adjust = function_body(INPUT, "void MenuAdjustCurrentPage(")
_aux_adjust = function_body(INPUT, "void MenuAdjustAudioMixerAux(")
sub_count_body = function_body(HOST, "int MenuPageSubCount(")
_root_paint = function_body(SHELL_HEADER, "void MenuShellRootPaint(")
_root_key = function_body(source("skeeto_menu_shell_pages.cpp"), "bool MenuShellRootKey(")
_world_paint = function_body(source("skeeto_client_feature_menu.h"), "void WorldHudHubMenuPaint(")
_script_key = function_body(source("skeeto_skeeto_script_menu.cpp"), "bool SkeetoScriptHubMenuKey(")
_feature_key = function_body(source("skeeto_client_feature_menu.cpp"), "bool ClientFeatureHubMenuKey(")
_sound_key = function_body(source("skeeto_sound_volume_menu.cpp"), "bool SoundVolumeMenuKey(")
_crash_key = function_body(source("skeeto_crash_guard_menu.cpp"), "bool CrashGuardHubMenuKey(")
overlay_root_key = function_body(source("skeeto_overlay_hud_menu.cpp"), "bool OverlayHudHubMenuKey(")
_tab_paint = function_body(source("skeeto_tab_board_menu.h"), "void TabBoardHubMenuPaint(")
_tab_key = function_body(source("skeeto_tab_board_menu.cpp"), "bool TabBoardHubMenuKeyImpl(")
_force_lookup = function_body(source("skeeto_client_convenience_menu.h"), "const ForceCvarMenuItem* ForceCvarMenuItemAt(")
_interact_key = function_body(source("skeeto_interact_scan_menu.cpp"), "bool ClientUxScanMenuKey(")
_xhair_key = function_body(source("skeeto_xhair_menu.cpp"), "bool XhairMenuKey(")
_hold_key = function_body(source("skeeto_hold_to_fire.cpp"), "bool HoldSemiMenuKey(")
_hold_paint = function_body(HOLD_HEADER, "void HoldSemiMenuPaint(")


root_items = table_body(source("skeeto_menu_shell_pages.h"), "static constexpr MenuRootItem kMenuRootItems[] = {")
setup_items = table_body(source("skeeto_ui_main_menu.h"), "static constexpr MainUiSetupItem kMainUiSetupItems[] = {")
combat_items = table_body(source("skeeto_combat_visual_menu.h"), "static constexpr CombatVisualMenuItem kCombatVisualMenuItems[] = {")
nav_items = table_body(source("skeeto_navigation_menu.h"), "static constexpr NavCategoryItem kNavCategoryItems[] = {")
world_items = table_body(source("skeeto_client_feature_menu.h"), "static constexpr WorldHudMenuItem kWorldHudMenu[] = {")
sound_items = table_body(source("skeeto_sound_volume_menu.h"), "static constexpr SoundVolumeMenuItem kSoundVolumeMenuItems[] = {")
hit_feedback_items = table_body(source("skeeto_hit_feedback_menu.h"), "static constexpr HitFeedbackMenuItem kHitFeedbackMenuItems[] = {")
script_items = table_body(source("skeeto_skeeto_script_menu.h"), "static constexpr SkeetoScriptMenuItem kSkeetoScriptMenuItems[] = {")
style_items = table_body(source("skeeto_menu_shell_pages.h"), "static constexpr MenuStyleItem kMenuStyleItems[] = {")
local_debug_items = table_body(source("skeeto_local_listen_menu.h"), "static constexpr LocalDebugMenuItem kLocalDebugMenuItems[] = {")
survivor_glow_items = table_body(SURVIVOR_GLOW_MENU, "inline constexpr SurvivorGlowMenuItem kSurvivorGlowMenuItems[] = {")
radar_main_items = table_body(source("skeeto_supply_radar_menu.h"), "static constexpr RadarMainMenuItem kRadarMainMenuItems[] = {")
sound_aux_items = table_body(source("skeeto_sound_volume_menu.h"), "static constexpr SoundVolumeAuxMenuItem kSoundVolumeAuxMenuItems[] = {")
career_sections = table_body(source("skeeto_career_archive_menu.h"), "static constexpr CareerArchiveSection kCareerArchiveSections[] = {")
convenience_items = table_body(source("skeeto_client_convenience_menu.h"), "static constexpr ClientConvenienceMenuItem kClientConvenienceMenuItems[] = {")
force_cvar_items = table_body(source("skeeto_client_convenience_menu.h"), "static constexpr ForceCvarMenuItem kForceCvarMenuItems[] = {")
crash_guard_items = table_body(source("skeeto_client_convenience_menu.h"), "static constexpr CrashGuardMenuItem kCrashGuardMenuItems[] = {")
overlay_root_items = table_body(source("skeeto_overlay_hud_menu.cpp"), "static constexpr OverlayHudRootMenuItem kOverlayHudRootMenuItems[] = {")
local_listen_items = table_body(source("skeeto_local_listen_menu.h"), "static constexpr LocalListenMenuItem kLocalListenMenuItems[] = {")
last_music_items = table_body(source("skeeto_last_music_menu.h"), "static constexpr LastMusicMenuItem kLastMusicMenuItems[] = {")
safe_music_items = table_body(source("skeeto_safe_music_menu.h"), "static constexpr SafeMusicMenuItem kSafeMusicMenuItems[] = {")
si_warning_items = table_body(SI_WARNING_MENU, "inline constexpr SiWarningMenuItem kSiWarningMenuItems[] = {")
world_names_items = table_body(WORLD_NAMES_MENU, "inline constexpr WorldNamesMenuItem kWorldNamesMenuItems[] = {")
chap_stats_items = table_body(source("skeeto_tab_board_menu.h"), "static constexpr ChapStatsMenuItem kChapStatsMenuItems[] = {")
chap_stats_size_items = table_body(source("skeeto_tab_board_menu.h"), "static constexpr ChapStatsSizeMenuItem kChapStatsSizeMenuItems[] = {")
chap_stats_display_items = table_body(source("skeeto_tab_board_menu.h"), "static constexpr ChapStatsDisplayMenuItem kChapStatsDisplayMenuItems[] = {")
chap_stats_score_items = table_body(source("skeeto_tab_board_menu.h"), "static constexpr ChapStatsScoreHudMenuItem kChapStatsScoreHudMenuItems[] = {")
overlay_ammo_items = table_body(source("skeeto_overlay_hud_menu.h"), "static constexpr OverlayHudEditMenuItem kOverlayAmmoEditItems[] = {")
overlay_reload_items = table_body(source("skeeto_overlay_hud_menu.h"), "static constexpr OverlayHudEditMenuItem kOverlayReloadEditItems[] = {")
overlay_fire_items = table_body(source("skeeto_overlay_hud_menu.h"), "static constexpr OverlayHudEditMenuItem kOverlayFireEditItems[] = {")

assert initializer_count(root_items) == 25
root_ids = re.findall(r'\{UiId::(\w+),', root_items)
assert root_ids[:2] == ["AboutEntry", "FindRootSearch"]
assert "FindRootOverview" not in root_ids
assert root_ids[6:8] == ["HudSuites", "GameUiRootEntry"]
assert root_ids[9:11] == ["FastLoadEntry", "MainBackgroundEntry"]
assert root_ids[11] == "NavRoot", "navigation stays on the second root page"
# Root rendering renumbers an existing prefix; absent prefixes lose the key hint.
english = locate("skeeto_ui_en.inc").read_text(encoding="utf-8")
for ui_id, chinese in re.findall(r'\{UiId::(\w+), L"([^"\n]*)"', root_items):
    assert re.match(r"\[[1-9]\] ", chinese), f"missing root key prefix: {ui_id} (zh)"
    localized = re.search(r'SKEETO_UI\(' + ui_id + r', L"([^"\n]*)"', english)
    assert localized and re.match(r"\[[1-9]\] ", localized[1]), f"missing root key prefix: {ui_id} (en)"
assert "MenuRootPageCount()" in function_body(SHELL_HEADER, "constexpr int MenuShellRootPageCount(")
assert "case kMenuPageRoot: return MenuShellRootPageCount();" in sub_count_body
assert "MenuPageSubCount(" in _root_paint and "MenuRootItemAt(g_menuSub, digit)" in _root_key
assert_shared_menu_lookup('skeeto_menu_shell_pages', 'MenuRootItemAt(g_menuSub, row + 1)', 'MenuRootItemAt(g_menuSub, digit)')
assert "MenuRenumberItem(text, _countof(text), row + 1)" in _root_paint

assert initializer_count(setup_items) == 5
assert_shared_menu_lookup('skeeto_ui_main_menu', 'kMainUiSetupItems[i]', 'kMainUiSetupItems[digit - 1]')
assert "MainUiSetupItemCount() <= kMenuItemsPerPage" in source("skeeto_ui_main_menu.h")

assert initializer_count(combat_items) == 14
assert "CombatVisualMenuAction::OpenInteractScan" in combat_items
assert "CombatVisualMenuAction::OpenInteractScan, kMenuPageInteractScan" in combat_items
assert "CombatVisualMenuAction::OpenGunFeel, kMenuPageGunFeel" in combat_items
assert "CombatVisualMenuAction::OpenFreeCam, kMenuPageFreeCam" in combat_items
assert "CombatVisualMenuAction::ToggleSteady, -1" in combat_items
assert "OpenLighting" not in combat_items
combat_key = source("skeeto_combat_visual_menu.cpp")
open_cases = combat_key.split("case CombatVisualMenuAction::OpenCampaignOutline:",1)[1].split("g_menuPage = item->targetPage;",1)[0]
assert "ToggleSteady" not in open_cases and "OpenFreeCam" in open_cases
assert "OpenFreeCam" not in script_items
assert "CombatVisualMenuItemAt(g_menuSub, digit)" in source("skeeto_combat_visual_menu.cpp")
assert_shared_menu_lookup('skeeto_combat_visual_menu', 'CombatVisualMenuItemAt(g_menuSub, digit)', 'CombatVisualMenuItemAt(g_menuSub, digit)')
assert "&kCombatVisualMenuItems[index]" in source("skeeto_combat_visual_menu.h")
assert "static_assert(CombatVisualMenuItemCount() == 14" in source("skeeto_combat_visual_menu.h")

assert initializer_count(nav_items) == 4
assert_shared_menu_lookup('skeeto_navigation_menu', 'kNavCategoryItems[i]', 'kNavCategoryItems[digit - 1].targetPage')
assert "NavCategoryItemsUnique()" in source("skeeto_navigation_menu.h")

assert initializer_count(world_items) == 29
assert "WorldHudMenuAction::ToggleTankRockPath, -1" in world_items
assert "WorldHudMenuAction::ToggleCorpseMark, -1" in world_items
assert "WorldHudMenuAction::ToggleDownedMark, -1" in world_items
assert "WorldHudMenuAction::OpenPage, kMenuPageSiHeadMark" in world_items
assert "case kMenuPageWorldHud: return WorldHudMenuPageCount();" in sub_count_body
assert "WorldHudMenuItemAt(g_menuSub, row + 1)" in _world_paint
assert "WorldHudMenuItemAt(g_menuSub, digit)" in function_body(source("skeeto_client_feature_menu.cpp"), "bool WorldHudPagesMenuKey("), "world HUD paint and input must share row lookup"
assert "WorldHudMenuItemEnabled(item->action)" in _world_paint
assert "ToggleNoticeStyle" not in world_items
for feedback in ("MeleeSkeet", "Level", "Skeet", "TongueCut", "MeleeCrown", "Crown", "RockSkeet", "TankSlayer", "BlackWhite"):
    assert f"WorldHudMenuAction::Toggle{feedback}, kMenuPageWorldNotice{feedback}" in world_items
    assert f"case kMenuPageWorldNotice{feedback}:" in source("skeeto_menu_paint_engine.cpp")
world_key_fn = function_body(source("skeeto_client_feature_menu.cpp"), "bool WorldHudPagesMenuKey(int digit) {")
assert "g_menuSub = notice.parentSub;" in world_key_fn
assert "WorldNoticeMenuStyleBadge(g_menuPage, digit)" in world_key_fn
assert "g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(badge);" in world_key_fn
assert "BwSelfHudMenuAction::ToggleStyle" in source("skeeto_voice_menu.h")
assert "WorldNoticeBadge::SelfBlackWhite" in source("skeeto_voice_menu.cpp")
assert "WorldNoticeBadge::SelfBlackWhite" in source("skeeto_hud_nest_paint.cpp")

throw_items = table_body(source("skeeto_client_feature_menu.h"), "static constexpr ThrowLandMenuItem kThrowLandMenuItems[] = {")
assert re.findall(r"ThrowLandMenuAction::(\w+)", throw_items) == ["ToggleEnabled", "CycleStyle", "CycleRefreshRate", "CycleShowMode"]
assert "WorldHudMenuAction::OpenPage, kMenuPageThrowLand" in world_items
assert "ThrowLand" not in combat_items, "throw preview belongs only to world HUD"
# Throw-land and Necola rows paint/key in their page modules, not MenuPaintEngine.
throw_paint = function_body(source("skeeto_client_feature_menu.h"), "void ClientFeatureHubMenuPaint(")
throw_keys = _feature_key
necola_paint = function_body(source("skeeto_platform_menu.h"), "void NecolaStartupMenuPaint(")
necola_key = function_body(source("skeeto_platform_menu.cpp"), "bool PlatformMenuKey(")
for action in ("ToggleEnabled", "CycleStyle", "CycleRefreshRate", "CycleShowMode"):
    assert f"case ThrowLandMenuAction::{action}:" in throw_paint
    assert f"case ThrowLandMenuAction::{action}:" in throw_keys
assert "SinglePageMenuItemAt(kThrowLandMenuItems, g_menuSub, digit)" in throw_keys
assert "g_menuSub = ThrowLandParentSubpageForMenu();" in throw_keys, "return preserves the world HUD entry page"
assert "return ThrowLandParentSubpage();" in source("skeeto_client_feature_menu.h")
root_targets = re.findall(r"MenuRootAction::OpenPage, (kMenuPage\w+)", root_items)
necola_index = root_targets.index("kMenuPageNecolaStartup")
assert root_targets[necola_index-1:necola_index+2] == ["kMenuPageCrashGuard", "kMenuPageNecolaStartup", "kMenuPageLocalListen"]
necola_items = table_body(source("skeeto_platform_menu.h"), "static constexpr NecolaStartupMenuItem kNecolaStartupMenuItems[] = {")
assert re.findall(r"NecolaStartupMenuAction::(\w+)", necola_items) == ["ToggleAutoload"]
assert "case NecolaStartupMenuAction::ToggleAutoload:" in necola_paint
assert "case NecolaStartupMenuAction::ToggleAutoload:" in necola_key
assert "SinglePageMenuItemAt(kNecolaStartupMenuItems, g_menuSub, digit)" in necola_key
assert "const COLORREF yellow = RGB(255, 220, 80);" in necola_paint
assert re.search(r"(?m)^(?:static )?bool g_optNecolaAutoload = true;", source("skeeto_listen_local_settings.cpp"))
assert "ListenLocalSettingsResetDefaults();" in function_body(source("skeeto_client_runtime.cpp"), "static void LoadSettings() {")
assert "g_optNecolaAutoload = true;" in function_body(source("skeeto_listen_local_settings.cpp"), "void ListenLocalSettingsResetDefaults()")
world_action_body = table_body(source("skeeto_client_feature_menu.h"), "enum class WorldHudMenuAction : unsigned char {")
world_actions = re.findall(r"^\s*(\w+),?\s*$", world_action_body, re.MULTILINE)
world_enabled = function_body(source("skeeto_client_feature_menu.h"), "inline bool WorldHudMenuItemEnabled(WorldHudMenuAction action) {")
world_key_fn = function_body(source("skeeto_client_feature_menu.cpp"), "bool WorldHudPagesMenuKey(int digit) {")
world_key_start = world_key_fn.index("if (g_menuPage == kMenuPageWorldHud || notice.item) {")
world_key = world_key_fn[world_key_start:world_key_fn.index("if (g_menuPage == kMenuPageStaggerHud) {", world_key_start)]
assert world_actions[-5:] == ["ToggleFriendlyFireDamage", "ToggleTankRockPath", "ToggleRockSkeet", "ToggleCorpseMark", "ToggleDownedMark"]
for action in world_actions:
    assert f"WorldHudMenuAction::{action}" in world_enabled or action == "OpenPage"
    assert f"WorldHudMenuAction::{action}" in world_key

sound_entries = re.findall(r"^\s*\{\d+, UiId::SoundVolume", sound_items, re.MULTILINE)
assert len(sound_entries) == 17
sound_indices = list(map(int, re.findall(r"^\s*\{(\d+), UiId::SoundVolume", sound_items, re.MULTILINE)))
assert sound_indices == list(range(17)), "sound volume rows must remain aligned with setting indices"
assert "SoundVolumeMenuItemsValid()" in source("skeeto_sound_volume_menu.h")
assert "SoundVolumeMenuItemAt(g_menuSub, row)" in function_body(source("skeeto_sound_volume_menu.cpp"), "void SoundVolumeMenuPaintPage(")
assert "SoundVolumeMenuItemAt(g_menuSub, digit - 1)" in source("skeeto_sound_volume_menu.cpp"), "sound volume paint and input must share row lookup"
assert_shared_menu_lookup('skeeto_safe_music_menu', 'SafeMusicTrackIndexAt(g_menuSub, row + 1)', 'SafeMusicTrackIndexAt(g_menuSub, digit)')

# Formatting uses fixed printf arguments, so these descriptors must not drift
# away from the row actions paired with those arguments in the painter.
format_sensitive_tables = [
    ("MenuStyleMenuItemsValid", "kMenuStyleItems", "MenuStyleAction", [
        "SetLanguage", "CycleSize", "CycleAlignX", "CycleAlignY", "CycleBackgroundAlpha",
        "CycleBackground", "CycleTextColor", "CycleTitleColor", "CycleFont",
        "ToggleForceBind", "ToggleOutline", "ToggleKbListSection",
    ]),
    ("SkeetoScriptMenuItemsValid", "kSkeetoScriptMenuItems", "SkeetoScriptMenuAction", [
        "ToggleLowHealthCue", "ToggleHealFade", "ToggleEmptyMagSound", "ToggleLowAmmoSound",
        "ToggleShellImpact", "ToggleClankReload", "OpenHoldSemi", "OpenShotgunReload",
        "OpenViewRoll", "OpenDissolve", "OpenAcidOutline", "OpenTongueCut",
        "OpenLastMusic", "OpenTpsAim",
    ]),
]
_format_tables = {
    "kMenuStyleItems": style_items,
    "kSkeetoScriptMenuItems": script_items,
}
for validator, table, action_type, expected_actions in format_sensitive_tables:
    owner = SHELL_HEADER if table == "kMenuStyleItems" else SCRIPT_HEADER
    assert f"static_assert({validator}()" in owner, f"{table} needs a compile-time action-order check"
    ordered = re.findall(rf"{action_type}::(\w+)", _format_tables[table])
    assert ordered[:len(expected_actions)] == expected_actions, (
        f"{table} row order must stay aligned with its formatter arguments"
    )

survivor_valid = function_body(SURVIVOR_GLOW_MENU, "inline constexpr bool SurvivorGlowMenuItemsValid()")
assert "kSurvivorGlowMenuItems[9].action != SurvivorGlowMenuAction::SelectBrightness" in survivor_valid
assert "kSurvivorGlowMenuItems[9].valueIndex != 0" in survivor_valid
assert "kSurvivorGlowMenuItems[10].action != SurvivorGlowMenuAction::SelectBlur" in survivor_valid
assert "kSurvivorGlowMenuItems[10].valueIndex != 1" in survivor_valid

# Keep legacy click feedback for unused digits on the radar's short final page.
radar_key_body = function_body(source("skeeto_supply_radar_menu.cpp"), "bool SupplyRadarMenuKey(int digit) {")
assert "if (!RadarMenuPage(g_menuPage)) return false;" in radar_key_body
assert re.search(
    r"if \(!item\)\s*\{\s*EngClientCmd\(\"play buttons/button14\"\);\s*return true;\s*\}",
    radar_key_body,
), "unused digits on the last radar page must keep their button feedback"

# Derive visible selections and auxiliary adjustment steps from the same rows.
sound_adjust_body = function_body(source("skeeto_menu_input_runtime.cpp"), "static void MenuAdjustSoundVolume(int delta) {")
assert "SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel)" in sound_adjust_body
aux_adjust_body = function_body(source("skeeto_menu_input_runtime.cpp"), "static void MenuAdjustAudioMixerAux(int delta) {")
assert "SoundVolumeAuxItemForSelection(g_soundVolumeAuxSel)" in aux_adjust_body
assert "g_soundVolumeAuxSel == 3" not in aux_adjust_body
assert "g_soundVolumeAuxSel == 2" not in aux_adjust_body
assert "SoundVolumeAuxSelectedStep(g_soundVolumeAuxSel)" in source("skeeto_sound_volume_menu.cpp")
sound_paint = function_body(source("skeeto_sound_volume_menu.cpp"), "void SoundVolumeMenuPaintPage(")
assert "MenuAdjustLabel(buf, _countof(buf), item->settingIndex == g_soundVolumeMenuSel, cAdjust)" in sound_paint
assert re.search(r"aux->selectionIndex >= 0\s*\? MenuAdjustLabel\(buf, _countof\(buf\), aux->selectionIndex == g_soundVolumeAuxSel, cAdjust\)\s*:\s*cText", sound_paint)

# Row renderers moved out of MenuPaintEngine into menu page headers.
# An unhandled action must not reuse the previous row's text.
# Scan real menu owners per file, including the numbered tables owned by
# UI/feature domains rather than menu/. The ESC editor table is an explicit
# discovery exception; it is not a numbered settings page.
MENU_SOURCES = {
    path.relative_to(CORE).as_posix(): path.read_text(encoding="utf-8-sig")
    for path in sorted((CORE / "menu").rglob("*"))
    if path.suffix in {".cpp", ".h", ".inl"}
}
for relative in (
    "nativeui/skeeto_nativeui_menu.h",
    "nativeui/skeeto_nativeui_game_menu.h",
    "ui_esc/skeeto_escui_editor.cpp",
    "ui_esc/skeeto_ui_esc_menu.h",
    "ui_main/skeeto_ui_main_menu.h",
    "view/skeeto_viewmodel_runtime.cpp",
):
    MENU_SOURCES[relative] = source(relative)
_action_switch_count = 0
for filename, menu_paint in MENU_SOURCES.items():
    if not filename.endswith((".h", ".inl")):
        continue
    for switch in re.finditer(r"switch\s*\(([^)]*action)[^)]*\)\s*\{", menu_paint):
        body = braced_body(menu_paint, switch.start())
        if "line(" not in body and "swprintf" not in body:
            continue
        _action_switch_count += 1
        if "CampaignOutlineMenuAction::" in body:
            for action in ("Car", "Witch", "TankBody", "CarColor", "WitchColor", "TankBodyColor", "Range"):
                assert f"case CampaignOutlineMenuAction::{action}:" in body
            outline_paint = function_body(INTERACT_HEADER, "void CampaignOutlineMenuPaint(")
            assert 'const wchar_t* value = L""' in outline_paint, "fresh text state for each outline row"
        else:
            assert re.search(r"\bdefault\s*:", body), (filename, "renderer lacks a fallback", switch.group(1))
assert _action_switch_count, "expected action-based menu renderers"

# Hit feedback had been the renderer/input fallthrough for every otherwise
# unhandled page. Keep its rows explicit and use the same table for both paths.
assert initializer_count(hit_feedback_items) == 23
_hit_groups = [
    ['ToggleSound', 'ToggleIcon', 'AdjustVolume', 'ToggleInterruptSound', 'CycleStreakWindow', 'CycleCommonStyle', 'CycleSpecialStyle', 'ToggleSpecialVisual', 'ToggleSpecialSound'],
    ['OpenFeedbackPicker', 'OpenCfFeedback', 'OpenDamageNumbers', 'ToggleSpecialKill', 'ToggleFriendlyFire', 'ToggleThrowVoice', 'CycleHitMode', 'ToggleBloodSplat', 'ToggleHeadHit'],
    ['CycleBossHitTrigger', 'ToggleParticlePlatform', 'CycleJsonLimit', 'CycleParticleManifestLimit', 'ToggleWorkshopRecovery'],
]
_hit_rows = array_rows(source("skeeto_hit_feedback_menu.h"), "kHitFeedbackMenuItems")
assert [[row[4].split("::")[-1] for row in group]
        for group in (_hit_rows[0:9], _hit_rows[9:18], _hit_rows[18:23])] == _hit_groups

_hit_english = source("skeeto_ui_en.inc")
for i, row in enumerate(_hit_rows):
    digit = i % 9 + 1
    for id_col, label_col in ((0, 1), (2, 3)):
        if row[id_col] == "UiId{}":
            continue
        ui_id = row[id_col].split("::")[-1]
        assert row[label_col].startswith(f'L"[{digit}] '), (ui_id, digit)
        assert f'SKEETO_UI({ui_id}, L"[{digit}] ' in _hit_english, (ui_id, digit)
_picker_paint = source("skeeto_feedback_picker.h")
assert _picker_paint.index("UiId::FeedbackPickerTitle") < _picker_paint.index(
    'line(y, RGB(255, 56, 56), UiText(UiId::FeedbackPickerSwitchRole'
) < _picker_paint.index("for (int role = 0; role < 4; ++role)")
assert "g_optCfThrowVoice" not in source("skeeto_feedback_picker.cpp")

_hit_paint = locate("skeeto_hit_feedback_menu_paint.inl").read_text(encoding="utf-8")
_hit_keys = source("skeeto_hit_feedback_menu.cpp")
assert "HitFeedbackMenuItemAt(g_menuSub, digit)" in _hit_paint and "HitFeedbackMenuItemAt(g_menuSub, digit)" in _hit_keys
assert "HitFeedbackMenuItemAt(g_menuSub, MenuChoiceDigit())" in _hit_keys
assert "footer();" in _hit_paint and "pageNav(kHitFeedbackMenuPageCount);" in _hit_paint
assert "line(y, cSection, section);" in _hit_paint
assert re.findall(r'case HitFeedbackMenuAction::(\w+):\s*section = UiText\(UiId::\w+, L"—— ([^"]+) ——"\);', _hit_paint) == [
    ("ToggleSound", "总设置"), ("CycleCommonStyle", "素材包与特感反馈"),
    ("OpenCfFeedback", "独立反馈"), ("CycleHitMode", "击中反馈"),
    ("ToggleParticlePlatform", "其他设置"),
]
assert "HitFeedbackMenuPaint(line, rule, footerNav, pageNav," in _paint_engine
assert "g_menuPage = item->targetPage;" in _hit_keys
assert "'F', 'C', 'V'" in source("skeeto_menu_input_runtime.cpp")
for parent, file in (
    ("kMenuPageHitFeedback", "skeeto_feedback_picker.cpp"),
    ("kMenuPageHitFeedback", "skeeto_cf_feedback_menu.cpp"),
    ("kMenuPageHitFeedback", "skeeto_damage_kill_hud_menu.cpp"),
):
    assert re.search(fr"g_menuPage = {parent};\s*g_menuSub = 0;", source(file))
_hit_catalog = source("skeeto_menu_catalog.generated.inc")
for ident, dest in (("FeedbackPickerEnter", "159, 0, 0"), ("CfHudEntry", "160, 0, 0"),
                    ("ScriptDamageNumbersEntry", "157, 0, 0"), ("Text_952b51df", "1, 2, 2"),
                    ("FeedbackSoundPlayback", "1, 0, 4"), ("Text_b392dd20", "1, 0, 6"),
                    ("FeedbackHeadHit", "1, 1, 9"), ("FeedbackThrowVoice", "1, 1, 6"),
                    ("BossHitTrigger", "1, 2, 1")):
    entry = next(row for row in _hit_catalog.splitlines() if f"// {ident}" in row)
    assert "Hit feedback" in entry and f"{{{dest}}}" in entry, entry
assert "g_optSfxVol += dir" not in _adjust and "g_optSfxVol += dir" not in _aux_adjust
assert "MenuShellStyleAdjust(dir)" in _adjust
assert "MenuShellStyleAdjustAlpha(" not in _adjust and "MenuShellStyleAdjustAlpha(" not in SHELL_HEADER
assert "BackgroundEngineMenuAdjust(dir)" in _adjust

# Opening the numbered settings menu must not hide passive world markers.
for filename, fn in (
    ("skeeto_client_dmg_num.cpp", "ClientUxPaintDmgNums"),
    ("skeeto_si_health.cpp", "SiHealthInfectedHpPaint"),
    ("skeeto_stagger_hud.cpp", "StaggerHudPaint"),
    ("skeeto_tank_predict.cpp", "WorldTankPredictPaint"),
    ("world_draw.h", "DrawWorldNavigation"),
):
    paint = cpp_body(source(filename), fn)
    assert paint and not any(gate in paint for gate in (
        "g_menuVisible", "g_menuParked", "GameTextInputVisible",
    )), fn
assert "g_menuVisible && !g_menuParked" in cpp_body(
    source("skeeto_throw_land.cpp"), "ClientUxPaintThrowLand")


script_item_count = initializer_count(script_items)
assert script_item_count == 26
_script_english = locate("skeeto_ui_en.inc").read_text(encoding="utf-8-sig")
for ui_id, digit, mod_name in re.findall(r'\{UiId::(\w+), L"(\[\d+\] )[^"]+，即([^"]+)", SkeetoScriptMenuAction::', script_items):
    expected = digit + mod_name.replace("【进入设置】", "[Settings]")
    assert f'SKEETO_UI({ui_id}, L"{expected}")' in _script_english, (ui_id, expected)

assert "kMenuPageDamageKillHud" not in script_items
assert "SkeetoScriptMenuPageCount()" in sub_count_body
assert "SkeetoScriptMenuLabel(0, 1" in source("skeeto_skeeto_script_menu.h") and "SkeetoScriptMenuLabel(1, 6" in source("skeeto_skeeto_script_menu.h")
assert "SkeetoScriptMenuLabel(1, 7" in source("skeeto_skeeto_script_menu.h")
assert "SkeetoScriptMenuItemAt(g_menuSub, digit)" in _script_key
assert "SkeetoScriptMenuAction::OpenCampaignCompletion, kMenuPageRouteProgressHud" in script_items
assert "item->action == SkeetoScriptMenuAction::OpenCampaignCompletion" in source("skeeto_skeeto_script_menu.cpp")
assert "SkeetoScriptMenuAction::OpenBackItems, kMenuPageBackItems" in script_items
assert "SkeetoScriptMenuAction::OpenAlarmCarGlow, kMenuPageAlarmCarGlow" in script_items
assert "SkeetoScriptMenuAction::OpenClientPerf, kMenuPageClientPerf" in script_items
assert "SkeetoScriptMenuAction::OpenFpb, kMenuPageFpb" in script_items
assert "item->action == SkeetoScriptMenuAction::OpenBackItems" in source("skeeto_skeeto_script_menu.cpp")
assert "SkeetoScriptMenuAction::OpenParry, kMenuPageParryFlash" in script_items
assert "OpenGunFeel" not in script_items
assert "SkeetoScriptMenuAction::ToggleIncapRoll" in script_items
assert "item->action == SkeetoScriptMenuAction::OpenParry" in _script_key
assert "ParryFlashMenuItemAt(g_menuSub, digit)" in _feature_key

assert initializer_count(style_items) == 12
assert "MenuStylePageCount()" in source("skeeto_menu_shell_pages.h")
assert "MenuStyleMenuLabel(0, 1" in source("skeeto_menu_shell_pages.h") and "MenuStyleMenuLabel(1, 3" in source("skeeto_menu_shell_pages.h")
assert "MenuStyleItemAt(g_menuSub, digit)" in source("skeeto_menu_shell_pages.cpp")

assert initializer_count(local_debug_items) == 12
assert "LocalDebugMenuPageCount()" in sub_count_body
assert "LocalDebugMenuItemAt(g_menuSub, row)" in source("skeeto_local_listen_menu.h")
assert "LocalDebugMenuItemAt(g_menuSub, digit)" in source("skeeto_local_listen_menu.cpp")

assert initializer_count(survivor_glow_items) == 18
assert "SurvivorGlowMenuPageCount()" in SURVIVOR_GLOW_MENU
assert "SurvivorGlowMenuItemAt(" in SURVIVOR_GLOW_MENU
assert "SurvivorGlowMenuItemAt(g_menuSub, digit)" in locate("skeeto_survivor_glow_menu.cpp").read_text(encoding="utf-8")
assert "SurvivorGlowMenuCharacterPage(g_menuSub)" in SURVIVOR_GLOW_MENU, "paint, adjustment, and page hints must use the survivor page descriptor"
assert "SurvivorGlowMenuPaint(" in _paint_engine
assert "const int pageCount = SurvivorGlowMenuPageCount();" in SURVIVOR_GLOW_MENU
listen_header = locate("skeeto_local_listen_menu.h").read_text(encoding="utf-8")
local_debug_paint_start = listen_header.index("else if (g_menuPage == kMenuPageLocalDebugCvars)")
local_debug_paint_end = listen_header.index("else if (g_menuPage == kMenuPageLocalCharacterHub)", local_debug_paint_start)
local_debug_paint = listen_header[local_debug_paint_start:local_debug_paint_end]
assert "const int pageCount = LocalDebugMenuPageCount();" in local_debug_paint
assert "SurvivorGlowMenuPageCount()" not in local_debug_paint

# The remaining multi-page menus keep their page count and row routing tied to
# the same ordered descriptors/ranges used by paint and input.
radar_main_actions = re.findall(r"RadarMenuAction::(\w+)", radar_main_items)
assert len(radar_main_actions) == 21, "radar main page must describe 9, 9, and 3 rows"
radar_main_rows = [
    (int(setting), action)
    for setting, action in re.findall(r"\{(-?\d+), RadarMenuAction::(\w+)\}", radar_main_items)
]
assert radar_main_rows == (
    [(0, "None"), (-1, "OpenLayout"), (1, "None"), (2, "None"), (6, "None"), (5, "None"), (7, "None"), (8, "None"), (-1, "OpenItemFilter")]
    + [(3, "None"), (4, "None"), (15, "None"), (9, "None"), (10, "None"), (11, "None"), (12, "None"), (13, "None"), (14, "None")]
    + [(-1, "ResetLayout"), (-1, "ResetAll"), (-1, "PrintStatus")]
), f"radar main-page ordering or action targets changed: {radar_main_rows}"
assert "RadarMainMenuPageCount()" in sub_count_body
assert "RadarMainMenuItemAt(g_menuSub, row)" in source("skeeto_supply_radar_menu.h")
assert "RadarMainMenuItemAt(g_menuSub, digit - 1)" in source("skeeto_supply_radar_menu.cpp")
radar_validator = function_body(source("skeeto_supply_radar_menu.h"), "static constexpr bool RadarMainMenuItemsValid()")
assert "kRadarMainMenuItems[1].action != RadarMenuAction::OpenLayout" in radar_validator
assert "kRadarMainMenuItems[8].action != RadarMenuAction::OpenItemFilter" in radar_validator
assert "kRadarMainMenuItems[11].settingIndex != 15" in radar_validator
assert "kRadarMainMenuItems[18].action != RadarMenuAction::ResetLayout" in radar_validator
assert "kRadarMainMenuItems[20].action != RadarMenuAction::PrintStatus" in radar_validator
assert "MenuPageCountForItems(RadarMenuItemCount(false))" in sub_count_body
assert "MenuPageCountForItems(RadarMenuItemCount(true))" in sub_count_body

assert "SoundVolumeMenuPageCount()" in sub_count_body and "SoundVolumeContentIndex(" in source("skeeto_sound_volume_menu.h")
assert all("kSoundVolumePages" not in text for text in (sound_paint, _sound_key, sub_count_body))
assert len(re.findall(r"^\s*\{SoundVolumeAuxAction::", sound_aux_items, re.MULTILINE)) == 5
sound_aux_rows = re.findall(
    r"^\s*\{SoundVolumeAuxAction::(\w+), (-?\d+),", sound_aux_items, re.MULTILINE
)
assert sound_aux_rows == [
    ("OpenDspLock", "-1"),
    ("AdjustHitFeedback", "0"),
    ("AdjustBackground", "1"),
    ("AdjustSafeMusic", "2"),
    ("AdjustLastMusic", "3"),
], "sound auxiliary order or selection indexes changed"
assert "SoundVolumeAuxMenuItemAt(g_menuSub, row)" in sound_paint
assert "SoundVolumeAuxMenuItemAt(g_menuSub, digit - 1)" in source("skeeto_sound_volume_menu.cpp")
assert "SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel)" in _aux_adjust

assert "CareerArchiveSectionCount()" in sub_count_body
assert len(re.findall(r"CareerArchiveSection::", career_sections)) == 4
assert re.findall(r"CareerArchiveSection::(\w+)", career_sections) == [
    "Overview", "Team", "Weapons", "SurvivorsAndModes"
]
assert "CareerArchiveSectionAt(g_menuSub)" in source("skeeto_career_archive_menu.h")
assert "NavMenuPageCount(page)" in sub_count_body
assert "kNavSuppliesFirstSetting" in source("skeeto_navigation_menu.h") and "kNavSuppliesEndSetting" in source("skeeto_navigation_menu.h")
assert "kNavWeaponsFirstSetting" in source("skeeto_navigation_menu.h") and "kNavWeaponsEndSetting" in source("skeeto_navigation_menu.h")
assert not re.search(r"case .*?: return 1\b", sub_count_body), "one-page menus should use the default count"
assert not re.search(r"case .*?: return [234]\s*;", sub_count_body), "multi-page counts should be derived from descriptors or ranges"

assert re.findall(r"ClientConvenienceMenuAction::(\w+)", convenience_items) == [
    "OpenBotNames", "ToggleIdleFlashlight", "ToggleIdleViewRestore", "ToggleIdleWeaponRestore",
    "ToggleAutoClearDatacache", "ClearDatacacheNow", "OpenCfgOverride", "OpenSilentSi", "ToggleIdlePersonRestore",
    "OpenWModelScale",
]
assert_shared_menu_lookup('skeeto_client_convenience_menu', 'ClientConvenienceMenuItemAt(g_menuSub, digit)', 'ClientConvenienceMenuItemAt(g_menuSub, digit)')
assert "ClientConvenienceMenuItemCount() == 10" in source("skeeto_client_convenience_menu.h")

assert re.findall(r"ForceCvarMenuAction::(\w+)", force_cvar_items) == [
    "ToggleDirectorHud", "ToggleFog", "ToggleFarZ", "ToggleFlashlight", "ResetFlashlightBrightness",
    "ToggleNoModelDecals", "OpenColorCorrection", "ToggleWeather", "ToggleFullbright", "ToggleNoGroundCorpses",
]
assert_shared_menu_lookup('skeeto_client_convenience_menu', 'ForceCvarMenuItemAt(g_menuSub, digit)', 'ForceCvarMenuItemAt(g_menuSub, digit)')
assert "subpage * kMenuItemsPerPage + digit - 1" in _force_lookup

assert re.findall(r"CrashGuardMenuAction::(\w+)", crash_guard_items) == [
    "CycleCacheLimit", "CycleIndexBuffer", "OpenCacheOffload", "ToggleNoModelDecals",
    "ToggleAutoClearDatacache", "ClearDatacacheNow", "OpenClearDecals",
]
assert_shared_menu_lookup('skeeto_crash_guard_menu', 'CrashGuardMenuItemAt(g_menuSub, digit)', 'CrashGuardMenuItemAt(g_menuSub, digit)')
assert "CrashGuardMenuItemCount() == 7" in source("skeeto_client_convenience_menu.h")
assert "CrashGuardMenuItemCount() <= kMenuItemsPerPage" in source("skeeto_client_convenience_menu.h")
assert "kMenuPageClearDecals" in _crash_key
assert "ClearDecalsMenuItemAt(g_menuSub, digit)" in _crash_key

assert re.findall(r"OverlayHudRootAction::(Open\w+)", overlay_root_items) == [
    "OpenAmmoArc", "OpenReloadRing", "OpenFireGate"
]
assert_shared_menu_lookup('skeeto_overlay_hud_menu', 'OverlayHudRootMenuItemAt(g_menuSub, digit)', 'OverlayHudRootMenuItemAt(g_menuSub, digit)')
assert "g_menuPage = item->targetPage;" in overlay_root_key
assert "case kMenuPageOverlayHud: return MenuPageCountForItems(OverlayHudRootMenuItemCount());" in sub_count_body
assert re.findall(r"OverlayHudEditAction::(\w+)", overlay_ammo_items) == [
    "ToggleEnabled", "AdjustSize", "Reset", "CycleColor", "ToggleAmmoText", "CycleAmmoSide"
]
assert re.findall(r"OverlayHudEditAction::(\w+)", overlay_reload_items) == [
    "ToggleEnabled", "AdjustSize", "Reset", "CycleColor", "ToggleReloadHideXhair"
]
assert re.findall(r"OverlayHudEditAction::(\w+)", overlay_fire_items) == [
    "ToggleEnabled", "AdjustSize", "Reset", "CycleFireSide", "ToggleFireReload", "ToggleFireRecovery"
]
overlay_paint = function_body(locate("skeeto_overlay_hud_menu.h").read_text(encoding="utf-8"), "void OverlayHudHubMenuPaint(")
assert "digit <= editPage->editCount" in overlay_paint
assert "OverlayHudEditMenuItemAt(*editPage, digit)" in overlay_paint
assert "OverlayHudEditMenuItemAt(*editPage, digit)" in overlay_root_key
for action in re.findall(r"OverlayHudEditAction::(\w+)", overlay_ammo_items + overlay_reload_items + overlay_fire_items):
    assert f"case OverlayHudEditAction::{action}:" in overlay_paint
    assert f"case OverlayHudEditAction::{action}:" in overlay_root_key

assert re.findall(r"LastMusicMenuAction::(\w+)", last_music_items) == [
    "ToggleEnabled", "CycleMode", "AdjustVolume", "CycleVolumeStep", "RescanTrack",
    "ToggleAutoStop", "ToggleNotice", "SelectNoticeSize", "SelectNoticePosition",
]
assert_shared_menu_lookup("skeeto_last_music_menu", "kLastMusicMenuItems[i].action", "SinglePageMenuItemAt(kLastMusicMenuItems, g_menuSub, digit)")
assert "case kMenuPageLastMusic: return MenuPageCountForItems(SinglePageMenuItemCount(kLastMusicMenuItems));" in sub_count_body
assert re.findall(r"SafeMusicMenuAction::(\w+)", safe_music_items) == [
    "ToggleEnabled", "ToggleRandom", "OpenTrackList", "AdjustVolume", "CycleVolumeStep", "RescanTracks", "Preview", "Stop",
]
assert_shared_menu_lookup("skeeto_safe_music_menu", "kSafeMusicMenuItems[i].action", "SinglePageMenuItemAt(kSafeMusicMenuItems, g_menuSub, digit)")
assert "case kMenuPageSafeMusic: return MenuPageCountForItems(SinglePageMenuItemCount(kSafeMusicMenuItems));" in sub_count_body
assert re.findall(r"SiWarningMenuAction::(\w+)", si_warning_items) == [
    "ToggleSpawn", "ToggleProximity", "CycleStyle", "AdjustSize", "ResetPosition",
]
assert "kSiWarningMenuItems[i].action" in SI_WARNING_MENU
assert "SiWarningHudMenuPaint(" in _paint_engine and "SiWarningHudMenuKey(digit)" in _key_impl
assert "case kMenuPageSiWarningHud: return MenuPageCountForItems(SinglePageMenuItemCount(kSiWarningMenuItems));" in sub_count_body
assert re.findall(r"WorldNamesMenuAction::(\w+)", world_names_items) == [
    "ToggleVisible", "CycleColor", "AdjustSize", "ResetStyle",
]
assert "kWorldNamesMenuItems[i].action" in WORLD_NAMES_MENU
assert "WorldNamesMenuPaint(" in _paint_engine and "WorldNamesMenuKey(digit)" in _key_impl
assert "case kMenuPageWorldNamesColor: return MenuPageCountForItems(SinglePageMenuItemCount(kWorldNamesMenuItems));" in sub_count_body
assert re.findall(r"ChapStatsMenuAction::(\w+)", chap_stats_items) == [
    "ToggleEnabled", "ToggleScore", "CycleLayout", "OpenScoreHud", "OpenStyle", "OpenSize", "OpenDisplay", "CyclePageDuration",
]
assert "const auto& row = kChapStatsMenuItems[i];" in _tab_paint and "SinglePageMenuItemAt(kChapStatsMenuItems, g_menuSub, digit)" in _tab_key
assert "case kMenuPageChapStats: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsMenuItems));" in sub_count_body
assert re.findall(r"ChapStatsSizeMenuAction::(\w+)", chap_stats_size_items) == ["AdjustScale", "ToggleResolutionScale"]
assert "const auto& row = kChapStatsSizeMenuItems[i];" in _tab_paint and "SinglePageMenuItemAt(kChapStatsSizeMenuItems, g_menuSub, digit)" in _tab_key
assert "case kMenuPageChapStatsSize: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsSizeMenuItems));" in sub_count_body
assert re.findall(r"ChapStatsDisplayMenuAction::(\w+)", chap_stats_display_items) == [
    "CycleRows", "CycleView", "ToggleOverview", "ToggleKills", "ToggleDamage",
    "ToggleSpecialInfected", "ToggleTeam", "ToggleSpecial",
]
assert "const auto& row = kChapStatsDisplayMenuItems[i];" in _tab_paint and "SinglePageMenuItemAt(kChapStatsDisplayMenuItems, g_menuSub, digit)" in _tab_key
assert "case kMenuPageChapStatsDisplay: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsDisplayMenuItems));" in sub_count_body
assert re.findall(r"ChapStatsScoreHudMenuAction::(\w+)", chap_stats_score_items) == ["ToggleEnabled", "AdjustScale", "ResetPosition"]
assert "const auto& row = kChapStatsScoreHudMenuItems[i];" in _tab_paint and "SinglePageMenuItemAt(kChapStatsScoreHudMenuItems, g_menuSub, digit)" in _tab_key
assert "case kMenuPageChapStatsScoreHud: return MenuPageCountForItems(SinglePageMenuItemCount(kChapStatsScoreHudMenuItems));" in sub_count_body

assert re.findall(r"LocalListenMenuAction::(\w+)", local_listen_items) == [
    "CycleTick", "CycleNextbotRate", "ToggleAllowZeroLerp", "CycleLerp",
    "ToggleSoloIdle", "ToggleNoIdleDelay", "CycleAirAcceleration",
    "OpenCharacterSettings", "OpenDebugCvars",
]
assert "LocalListenMenuItemCount() == 16" in source("skeeto_local_listen_menu.h")
assert_shared_menu_lookup('skeeto_local_listen_menu', 'LocalListenMenuItemAt(g_menuSub, digit)', 'LocalListenMenuItemAt(g_menuSub, digit)')
listen_key_fn = function_body(source("skeeto_local_listen_menu.cpp"), "bool LocalListenHubMenuKey(int digit) {")
listen_key_start = listen_key_fn.index("if (g_menuPage == kMenuPageLocalListen)")
listen_key_end = listen_key_fn.index("if (g_menuPage == kMenuPage", listen_key_start + 1)
listen_key = listen_key_fn[listen_key_start:listen_key_end]
assert listen_key.index("if (digit == 0)") < listen_key.index("if (!ListenDetectHost())") < listen_key.index("LocalListenMenuItemAt(g_menuSub, digit)")
for action in re.findall(r"LocalListenMenuAction::(\w+)", local_listen_items):
    assert f"case LocalListenMenuAction::{action}:" in listen_key
listen_paint_start = listen_header.index("if (g_menuPage == kMenuPageLocalListen)")
listen_paint_end = listen_header.index("else if (g_menuPage ==", listen_paint_start + 1)
listen_paint = listen_header[listen_paint_start:listen_paint_end]
assert "LocalListenMenuItemAt(g_menuSub, digit)" in listen_paint
# Item loop must finish before the multi-page footer; do not pin absolute indent.
_item_guard = listen_paint.rfind("LocalListenMenuItemAt(g_menuSub, digit)")
assert _item_guard >= 0
assert re.search(r"if\s*\(\s*subN\s*>\s*1\s*\)", listen_paint[_item_guard:]), (
	"local listen item guard must close before page footer handling"
)

# Main-menu action numbers are serialized in current.hud. Keep the current set
# stable and make the editor list the validator's source of truth.
action_body = table_body(EDITOR, "static constexpr MainUiActionDef kMainUiActions[]={")
action_ids = list(map(int, re.findall(r"^\s*\{(\d+),\{UiId::", action_body, re.MULTILINE)))
allowed_ids = (
    {0, 1, 2, 3, 4, 5, 8, 11, 12, 27, 928, 929}
    | set(range(100, 109))
    | (set(range(200, 221)) - {215})
    | {900, 901, 902, 903}
    | (set(range(904, 926)) - {908, 909, 923})
    | set(range(930, 939))
)
assert len(action_ids) == len(set(action_ids)), "duplicate persisted main-menu action id"
assert set(action_ids) == allowed_ids, "serialized action ids changed; review current.hud compatibility"
assert "good=draft.seen[i]&&MainUiActionKnown(b.action)" in LAYOUT
assert "for (const auto& item : kMainUiActions) if (item.action == action) return true;" in EDITOR
assert "static_assert(MainUiActionCatalogUnique()" in EDITOR

print(
    "menu registry wiring passed: root=25, main-menu setup=5, combat=14, "
    f"navigation=4, world HUD={initializer_count(world_items)}, sound volume=17, serialized actions={len(action_ids)}"
)

assert "kNavDisplaySettings[] = {0, 50, 46, 45, 1, 2, 3, 4, 5, 6, 7, 52, -1, 59}" in source("skeeto_navigation_menu.h")
assert "g_menuPage == kMenuPageNavDisplay && g_menuSub == 1 && digit == 4" in source("skeeto_navigation_menu.cpp")
assert "g_menuPage == kMenuPageNavRoute && digit == 4" in source("skeeto_navigation_menu.cpp")
assert "g_menuPage == kMenuPageNavRoute && digit == 7" in source("skeeto_navigation_menu.cpp")
assert 'MapHudMissionPump((g_optMapHud || (SignalHudWanted() && HudSuiteMissionOn()) || TabBoardEnabled() || g_chapStatsSettings.enabled || EscUiWantsMapInfo())' in _engine_paint

# Read the declaration list directly; the header also checks numeric uniqueness in C++.
_menu_page_ids = menu_page_ids()
_next = max(_menu_page_ids.values()) + 1
paint_dispatch = cpp_body(_paint_engine, r"switch \(g_menuPage\) \{")
routes = {}
for match in re.finditer(r"((?:\s*case kMenuPage\w+:)+)\s*(\w+)\(", paint_dispatch):
    for page in re.findall(r"case (kMenuPage\w+):", match[1]):
        assert page not in routes, f"duplicate painter for {page}"
        routes[page] = match[2]
overlay = array_rows(source("skeeto_overlay_hud_menu.cpp"), "kOverlayHudRootMenuItems")
overlay_pages = {row[1] for row in overlay}
assert len(overlay_pages) == len(overlay) and not routes.keys() & overlay_pages
assert "if (OverlayHudEditPage(g_menuPage))" in paint_dispatch
retired_pages = {"kMenuPageLegacyRedirect", "kMenuPageAmmoSegHud"}
assert routes.keys() | overlay_pages == _menu_page_ids.keys() - retired_pages
assert routes["kMenuPageCfFeedback"] == "CfFeedbackMenuPaint"
assert routes["kMenuPageCfCrosshair"] == "CfXhairMenuPaint"
cf_rows = array_rows(source("skeeto_cf_xhair_menu.h"), "kCfXhairMenuItems")
assert [row[2].split("::")[-1] for row in cf_rows] == [
    "Toggle", "HitArt", "Style", "Color", "Size", "Gap", "ShotgunGap", "ShotgunRing",
    "Length", "Thick", "HitTime", "Reset",
]
ring_rows = array_rows(source("skeeto_xhair_menu.h"), "kRingCrosshairMenuItems")
assert [row[0].split("::")[-1] for row in ring_rows] == [
    "Toggle", "OpenCf", "CycleColor", "CycleMode", "CycleAlpha", "ToggleGunDebugSpread"
]
assert routes["kMenuPageFeedbackPicker"] == "FeedbackPickerPaint"

assert "FeedbackPickerDigit(digit)" in _key_impl
assert "FeedbackPickerPreviewPump()" in _engine_paint
assert "CfXhairMenuAdjust(dir)" in _adjust and "CfXhairMenuKey(digit)" in _key_impl
for page, painter in {
    "HitFeedback": "HitFeedbackMenuPaint",
    "BotNameEdit": "ClientFeatureHubMenuPaint",
    "ChatUi": "NativeUiPagesMenuPaint",
    "ConsoleUi": "NativeUiPagesMenuPaint",
    "MemoryHud": "MemoryHudMenuPaint",
    "WorldNamesColor": "WorldNamesMenuPaint",
    "ThrowNoticeHud": "ThrowNoticeHudMenuPaint",
    "LaserRoundNotice": "LaserRoundNoticeMenuPaint",
}.items():
    assert routes["kMenuPage" + page] == painter
assert "kViewRollMenuItems[]" in INTERACT_HEADER
assert "ViewRollMenuItemAt(digit)" in _interact_key
for _owner_header, _owner_key, _table, _at in (
    (INTERACT_HEADER, _interact_key, "kShotgunReloadMenuItems[]", "ShotgunReloadMenuItemAt(digit)"),
    (XHAIR_HEADER, _xhair_key, "kXhairTpMenuItems[]", "XhairTpMenuItemAt(digit)"),
    (INTERACT_HEADER, _interact_key, "kDissolveMenuItems[]", "DissolveMenuItemAt(digit)"),
    (INTERACT_HEADER, _interact_key, "kAcidOutlineMenuItems[]", "AcidOutlineMenuItemAt(digit)"),
):
    assert _table in _owner_header, f"missing {_table}"
    assert _at in _owner_key, f"missing {_at}"
assert "kHoldSemiMenuItems[]" in HOLD_HEADER
assert "kHoldSemiMenuItems[i]" in _hold_paint and "kHoldSemiMenuItems[digit - 1]" in _hold_key, (
    "hold-to-fire paint and key must share the ordered table"
)
assert "} else if (g_menuPage == kMenuPageRouteProgressHud)" not in _feature_key
print(
    f"menu page ids: {len(_menu_page_ids)} unique, next={_next}, "
    f"{len(routes) + len(overlay_pages)} pages routed to painters; setup tables=5"
)

# ---------------------------------------------------------------------------
# Dual-write contract: settings pages must be table-driven; exceptions only.
# ---------------------------------------------------------------------------

def _load_discovery_tables() -> dict[str, str]:
    gen = (ROOT / "tools/generate_menu_discovery.py").read_text(encoding="utf-8")
    body = re.search(r"TABLES = \{([\s\S]*?)\n\}", gen)
    assert body, "generate_menu_discovery.py TABLES missing"
    return dict(re.findall(r'"(k\w+)":\s*("(?:kMenuPage\w+|\d+)")', body.group(1)))


def _enumerate_menu_tables(source: str) -> set[str]:
    names = set(re.findall(
        r"(?:(?:static|inline)\s+)*(?:constexpr|const) \w+ (k\w+)\[\]",
        source,
    ))
    return {
        name
        for name in names
        if name.endswith(
            (
                "MenuItems",
                "EditItems",
                "ExperimentItems",
                "SetupItems",
                "RootItems",
                "CategoryItems",
                "StyleItems",
                "Menu",
            )
        )
    }


_discovery_tables = _load_discovery_tables()
_menu_tables = set().union(*(_enumerate_menu_tables(text) for text in MENU_SOURCES.values()))
# Native rows are ingested by the target filter. ESC editor chrome is not a numbered page.
_NOT_DISCOVERY_TABLES = frozenset({"kNativeUiMenuItems", "kEscUiEditItems"})
_discovery_gen = (ROOT / "tools/generate_menu_discovery.py").read_text(encoding="utf-8")
assert "array_rows(native,'kNativeUiMenuItems')" in _discovery_gen
_missing_discovery = sorted(_menu_tables - set(_discovery_tables) - _NOT_DISCOVERY_TABLES)
assert not _missing_discovery, (
    "menu tables missing from generate_menu_discovery.py TABLES: "
    + ", ".join(_missing_discovery)
)

# Permanent dual-write / special-layout exceptions (must not grow without review).
_DUAL_WRITE_EXCEPTIONS = frozenset(
    {
        "kMenuPageBotNameEdit",  # text editor flow
        "kMenuPageCareerArchive",  # archive browser, not 1–9 settings rows
    }
)

# MenuProcessKeyImpl now dispatches to *MenuKey. Literal digit rows that used to
# sit in that function live in the owning key functions and must not grow.
assert not re.search(r"\bdigit == [1-9]\b", _key_impl), (
    "dispatcher must not grow fixed digit rows"
)

def _digit_rows(text: str) -> int:
    return len(re.findall(r"\bdigit == [1-9]\b", text))


_bot_key = _feature_key[
    _feature_key.index("if (g_menuPage == kMenuPageBotNameEdit)"):
    _feature_key.index("if (g_menuPage == kMenuPageParryFlash)")
]
assert _digit_rows(_bot_key) >= 2 and "MenuItemAt(" not in _bot_key, (
    "bot-name edit stays a literal-digit exception"
)
_career_key = function_body(source("skeeto_career_archive_menu.cpp"), "bool CareerArchiveMenuKey(int digit) {")
assert "kMenuPageCareerArchive" in _career_key and _digit_rows(_career_key) >= 1
assert "MenuItemAt(" not in _career_key, "career archive stays a literal-digit exception"
_nav_key = function_body(source("skeeto_navigation_menu.cpp"), "bool NavigationMenuKey(int digit) {")
_literal_digit_rows = (
    _digit_rows(_sound_key) + _digit_rows(_nav_key) + _digit_rows(_bot_key) + _digit_rows(_career_key)
)
assert _literal_digit_rows <= 8, (
    f"new fixed rows must use tables ({_literal_digit_rows} literal digit tests)"
)

# Action symmetry for dedicated setup tables (paint + key both switch on Action::).
_SETUP_ACTION_TABLES = (
    # Action stem, table owner, paint entry, and actual key handler.
    ("ViewRoll", "skeeto_interact_scan_menu", "ViewRollSetupMenuPaint", _interact_key),
    ("ShotgunReload", "skeeto_interact_scan_menu", "ShotgunReloadMenuPaint", _interact_key),
    ("XhairTp", "skeeto_xhair_menu", "XhairTpMenuPaint", _xhair_key),
    ("HoldSemi", "skeeto_hold_to_fire_menu", "HoldSemiMenuPaint", _hold_key),
    ("Dissolve", "skeeto_interact_scan_menu", "DissolveSetupMenuPaint", _interact_key),
    ("AcidOutline", "skeeto_interact_scan_menu", "AcidOutlineSetupMenuPaint", _interact_key),
    ("KillFeed", "skeeto_killfeed_menu", "KillFeedMenuPaint",
     function_body(source("skeeto_killfeed_menu.cpp"), "bool KillFeedHudMenuKeyImpl(")),
    ("TabBoard", "skeeto_tab_board_menu", "TabBoardHubMenuPaint", _tab_key),
    ("TongueCutHud", "skeeto_tongue_cut_menu", "TongueCutHudMenuPaint",
     function_body(source("skeeto_tongue_cut_menu.cpp"), "bool TongueCutHudMenuKeyImpl(")),
    ("WModelScale", "skeeto_client_convenience_menu", "WModelScaleMenuPaint",
     function_body(source("skeeto_client_convenience_menu.cpp"), "bool WModelScaleMenuKey(")),
)
for _stem, _owner, _paint_fn, _key_body in _SETUP_ACTION_TABLES:
    _action_enum = _stem + "MenuAction"
    _table_name = "k" + _stem + "MenuItems"
    _header = source(_owner + ".h")
    _paint_body = function_body(_header, f"void {_paint_fn}(")
    _tbody = table_body(_header, f"static constexpr {_stem}MenuItem {_table_name}[] = {{")
    _actions = re.findall(rf"{_action_enum}::(\w+)", _tbody)
    assert _actions, f"no actions in {_table_name}"
    assert _table_name in _paint_body, f"paint must iterate {_table_name}"
    _paints_every_row = f"{_table_name}[i]" in _paint_body or f"{_table_name}[digit" in _paint_body
    for _action in _actions:
        _case = f"case {_action_enum}::{_action}:"
        _eq = f"== {_action_enum}::{_action}"
        assert _case in _paint_body or _eq in _paint_body or _paints_every_row, (
            f"paint missing {_action_enum}::{_action}"
        )
        assert _case in _key_body or _eq in _key_body, f"key missing {_action_enum}::{_action}"

print(
    f"menu dual-write contract: tables={len(_menu_tables)}, "
    f"discovery={len(_discovery_tables)}, "
    f"literal_digit_rows={_literal_digit_rows}, "
    f"dual_exceptions={sorted(_DUAL_WRITE_EXCEPTIONS)}"
)

# Page ids are named; adjustment is one direction-parameterised function.
for filename, text in MENU_SOURCES.items():
    assert not re.search(r"g_menuPage\s*(?:==|!=)\s*\d", text), (filename, "compare against named menu page ids")
assert not re.search(r"g_menuPage\s*(?:==|!=)\s*\d", HOST), "host must compare named menu page ids"
_vk_body = function_body(source("skeeto_menu_input_runtime.cpp"), "static void MenuOnVk(DWORD vk) {")
assert _vk_body.count("MenuAdjustCurrentPage(-1)") == 1 and _vk_body.count("MenuAdjustCurrentPage(1)") == 1
assert "MenuAdjustSfxVol" not in _vk_body and "MenuBumpHudScale" not in _vk_body, \
    "-/= adjustment belongs in MenuAdjustCurrentPage(dir)"

assert not re.search(r"(?m)^\telse", function_body(source("skeeto_menu_input_runtime.cpp"), "static void MenuAdjustCurrentPage(int dir) {")), \
    "MenuAdjustCurrentPage uses sibling early-return ifs, not an else-if chain"
