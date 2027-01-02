from __future__ import annotations

import _fixture_paths
import re
from functools import lru_cache

from generate_menu_discovery import TABLES, array_rows, body as cpp_body
from skeeto_core_paths import CORE, locate, menu_page_ids
from test_support.harness import block as cpp_block
from test_support import menu_routes


@lru_cache(maxsize=None)
def source(name: str) -> str:
    return locate(name).read_text(encoding="utf-8-sig")

def assert_shared_menu_lookup(owner: str, paint: str, key: str) -> None:
    impl = source(owner + ".cpp")
    assert key in impl, (owner, "key", key)
    for unit in (source(owner + ".h"), impl):
        pattern = r"^(?:static )?void \w*Paint\w*\([^;{}]*\)\s*\{"
        if any(paint in cpp_block(unit[match.start():], pattern) for match in re.finditer(pattern, unit, re.M)):
            return
    raise AssertionError((owner, "paint", paint))

SURVIVOR_GLOW_MENU = source("skeeto_survivor_glow_menu.h")
SI_WARNING_MENU = source("skeeto_si_warning_hud_menu.h")
WORLD_NAMES_MENU = source("skeeto_world_names_menu.h")
LAYOUT = source("skeeto_mainui_layout.cpp")
EDITOR = source("skeeto_mainui_editor.cpp")


def table_body(text: str, name: str) -> str:
    return cpp_body(text, rf"\b{name}\s*\[\s*\]\s*=\s*\{{")


def initializer_count(body: str) -> int:
    return len(re.findall(r"\{\s*UiId::", body))


def function_body(text: str, signature: str) -> str:
    # Match a definition at line start, never a declaration or a call site.
    prefix = re.escape(signature.removesuffix("{").strip().removeprefix("static "))
    definition = cpp_block(text, rf"^(?:static )?{prefix}[^;{{}}]*{{", label=signature)
    return definition[definition.index("{") + 1:-1]


HOST = source("skeeto_client_runtime.cpp")
SHELL_HEADER = source("skeeto_menu_shell_pages.h")
INTERACT_HEADER = source("skeeto_interact_scan_menu.h")
XHAIR_HEADER = source("skeeto_xhair_menu.h")
HOLD_MENU = source("skeeto_hold_to_fire_menu.cpp")

_engine_paint = function_body(HOST, "void __fastcall Hooked_EnginePaint(")
ROUTES = menu_routes.load()
_root_paint = function_body(source("skeeto_menu_shell_pages.cpp"), "void MenuShellRootPaint(")
_root_key = function_body(source("skeeto_menu_shell_pages.cpp"), "bool MenuShellRootKey(")
_world_paint = function_body(source("skeeto_world_hud_menu.cpp"), "void WorldHudHubMenuPaint(")
_script_key = function_body(source("skeeto_skeeto_script_menu.cpp"), "bool SkeetoScriptHubMenuKey(")
_feature_key = function_body(source("skeeto_client_feature_menu.cpp"), "bool ClientFeatureHubMenuKey(")
_sound_key = function_body(source("skeeto_sound_volume_menu.cpp"), "bool SoundVolumeMenuKey(")
_crash_key = function_body(source("skeeto_crash_guard_menu.cpp"), "bool CrashGuardHubMenuKey(")
overlay_root_key = function_body(source("skeeto_overlay_hud_menu.cpp"), "bool OverlayHudHubMenuKey(")
_tab_paint = function_body(source("skeeto_tab_board_menu.cpp"), "void TabBoardHubMenuPaint(")
_tab_key = function_body(source("skeeto_tab_board_menu.cpp"), "bool TabBoardHubMenuKeyImpl(")
_force_lookup = function_body(source("skeeto_client_convenience_menu.h"), "const ForceCvarMenuItem* ForceCvarMenuItemAt(")
_interact_key = function_body(source("skeeto_interact_scan_menu.cpp"), "bool ClientUxScanMenuKey(")
_xhair_key = function_body(source("skeeto_xhair_menu.cpp"), "bool XhairMenuKey(")
_hold_key = function_body(HOLD_MENU, "bool HoldSemiMenuKey(")
_shotgun_key = function_body(HOLD_MENU, "bool ShotgunReloadMenuKey(")
_hold_paint = function_body(HOLD_MENU, "void HoldSemiMenuPaint(")


root_items = table_body(source("skeeto_menu_shell_pages.h"), "kMenuRootItems")
setup_items = table_body(source("skeeto_ui_main_menu.h"), "kMainUiSetupItems")
combat_items = table_body(source("skeeto_combat_visual_menu.h"), "kCombatVisualMenuItems")
nav_items = table_body(source("skeeto_navigation_menu.h"), "kNavCategoryItems")
world_items = table_body(source("skeeto_world_hud_menu.h"), "kWorldHudMenu")
sound_items = table_body(source("skeeto_sound_volume_menu.h"), "kSoundVolumeMenuItems")
script_items = table_body(source("skeeto_skeeto_script_menu.h"), "kSkeetoScriptMenuItems")
style_items = table_body(source("skeeto_menu_shell_pages.h"), "kMenuStyleItems")
local_debug_items = table_body(source("skeeto_local_listen_menu.h"), "kLocalDebugMenuItems")
sound_aux_items = table_body(source("skeeto_sound_volume_menu.h"), "kSoundVolumeAuxMenuItems")
career_sections = table_body(source("skeeto_career_archive_menu.h"), "kCareerArchiveSections")
convenience_items = table_body(source("skeeto_client_convenience_menu.h"), "kClientConvenienceMenuItems")
force_cvar_items = table_body(source("skeeto_client_convenience_menu.h"), "kForceCvarMenuItems")
crash_guard_items = table_body(source("skeeto_crash_guard_menu.h"), "kCrashGuardMenuItems")
overlay_root_items = table_body(source("skeeto_overlay_hud_menu.cpp"), "kOverlayHudRootMenuItems")
local_listen_items = table_body(source("skeeto_local_listen_menu.h"), "kLocalListenMenuItems")
last_music_items = table_body(source("skeeto_last_music_menu.h"), "kLastMusicMenuItems")
safe_music_items = table_body(source("skeeto_safe_music_menu.h"), "kSafeMusicMenuItems")
si_warning_items = table_body(SI_WARNING_MENU, "kSiWarningMenuItems")
world_names_items = table_body(WORLD_NAMES_MENU, "kWorldNamesMenuItems")
chap_stats_items = table_body(source("skeeto_tab_board_menu.h"), "kChapStatsMenuItems")
chap_stats_size_items = table_body(source("skeeto_tab_board_menu.h"), "kChapStatsSizeMenuItems")
chap_stats_display_items = table_body(source("skeeto_tab_board_menu.h"), "kChapStatsDisplayMenuItems")
chap_stats_score_items = table_body(source("skeeto_tab_board_menu.h"), "kChapStatsScoreHudMenuItems")
overlay_ammo_items = table_body(source("skeeto_overlay_hud_menu.h"), "kOverlayAmmoEditItems")
overlay_reload_items = table_body(source("skeeto_overlay_hud_menu.h"), "kOverlayReloadEditItems")
overlay_fire_items = table_body(source("skeeto_overlay_hud_menu.h"), "kOverlayFireEditItems")

root_ids = re.findall(r'\{\s*UiId::(\w+)\s*,', root_items)
assert len(root_ids) == initializer_count(root_items) == len(set(root_ids)), "check root labels"
assert root_ids[:3] == ["AboutEntry", "SupportAuthorEntry", "FindRootSearch"]
assert "FindRootOverview" not in root_ids
assert root_ids[7:9] == ["HudSuites", "GameUiRootEntry"]
assert root_ids[9:12] == ["MainScriptEntry", "FastLoadEntry", "MainBackgroundEntry"]
assert root_ids[12] == "NavRoot", "navigation stays on the second root page"
# Root rendering renumbers an existing prefix; absent prefixes lose the key hint.
english = source("skeeto_ui_en.inc")
for ui_id, chinese in re.findall(r'\{\s*UiId::(\w+)\s*,\s*L"([^"\n]*)"', root_items):
    assert re.match(r"\[[1-9]\] ", chinese), f"missing root key prefix: {ui_id} (zh)"
    localized = re.search(r'SKEETO_UI\(' + ui_id + r', L"([^"\n]*)"', english)
    assert localized and re.match(r"\[[1-9]\] ", localized[1]), f"missing root key prefix: {ui_id} (en)"
assert "MenuRootPageCount()" in function_body(SHELL_HEADER, "constexpr int MenuShellRootPageCount(")
assert ROUTES["kMenuPageRoot"].pages == "MenuShellRootPageCount()"
assert "MenuPageSubCount(" in _root_paint and "MenuRootItemAt(g_menuSub, digit)" in _root_key
assert "MenuRootItemAt(g_menuSub, row + 1)" in _root_paint
assert "MenuRenumberItem(text, _countof(text), row + 1)" in _root_paint

assert initializer_count(setup_items) == 7
assert_shared_menu_lookup('skeeto_ui_main_menu', 'kMainUiSetupItems[i]', 'MenuRowAt(kMainUiSetupItems, g_menuSub, digit)')

assert initializer_count(combat_items) == 15 and "TongueDodge" not in combat_items
assert array_rows(source("skeeto_local_listen_menu.h"), "kLocalListenMenuItems")[17:] == [
    ["LocalListenMenuAction::OpenMacros", "kMenuPageMacros"],
    ["LocalListenMenuAction::ToggleTongueDodge"],
]
assert "CombatVisualMenuAction::OpenExplosionFlash, kMenuPageExplosionFlash" in combat_items
assert "CombatVisualMenuAction::OpenInteractScan, kMenuPageInteractScan" in combat_items
assert "CombatVisualMenuAction::OpenGunFeel, kMenuPageGunFeel" in combat_items
assert "CombatVisualMenuAction::OpenFreeCam, kMenuPageFreeCam" in combat_items
assert "CombatVisualMenuAction::ToggleSteady, -1" in combat_items
assert "OpenLighting" not in combat_items
combat_key = source("skeeto_combat_visual_menu.cpp")
open_cases = combat_key.split("case CombatVisualMenuAction::OpenCampaignOutline:",1)[1].split("MenuNavigate(item->targetPage);",1)[0]
assert "ToggleSteady" not in open_cases and "OpenFreeCam" in open_cases
assert "OpenFreeCam" not in script_items
assert_shared_menu_lookup('skeeto_combat_visual_menu', 'CombatVisualMenuItemAt(g_menuSub, digit)', 'CombatVisualMenuItemAt(g_menuSub, digit)')
assert "MenuRowAt(kCombatVisualMenuItems, subpage, digit)" in source("skeeto_combat_visual_menu.h")

assert initializer_count(nav_items) == 4
assert_shared_menu_lookup('skeeto_navigation_menu', 'kNavCategoryItems[i]', 'kNavCategoryItems[digit - 1].targetPage')

assert initializer_count(world_items) == 30
assert "WorldHudMenuAction::TogglePerspective, -1" in world_items
assert "WorldHudMenuAction::ToggleTankRockPath, -1" in world_items
assert "WorldHudMenuAction::ToggleCorpseMark, -1" in world_items
assert "WorldHudMenuAction::ToggleDownedMark, -1" in world_items
assert "WorldHudMenuAction::OpenPage, kMenuPageSiHeadMark" in world_items
assert ROUTES["kMenuPageWorldHud"].pages == "MenuRowPages(kWorldHudMenu)"
assert "MenuRowAt(kWorldHudMenu, g_menuSub, row + 1)" in _world_paint
world_key_fn = function_body(source("skeeto_world_hud_menu.cpp"), "bool WorldHudPagesMenuKey(")
assert "MenuRowAt(kWorldHudMenu, g_menuSub, digit)" in world_key_fn, "world HUD paint and input must share row lookup"
assert "WorldHudMenuItemEnabled(item->action)" in _world_paint
assert "ToggleNoticeStyle" not in world_items
for feedback in ("MeleeSkeet", "Level", "Skeet", "TongueCut", "MeleeCrown", "Crown", "RockSkeet", "TankSlayer", "BlackWhite"):
    assert f"WorldHudMenuAction::Toggle{feedback}, kMenuPageWorldNotice{feedback}" in world_items
    assert ROUTES[f"kMenuPageWorldNotice{feedback}"].paint.startswith("WorldNoticeSettingsPaint(")
assert "MenuNavigate(notice ? kMenuPageWorldHud : kMenuPageRoot);" in world_key_fn
assert "WorldNoticeMenuStyleBadge(g_menuPage, digit)" in world_key_fn
world_adjust_fn = function_body(source("skeeto_world_hud_menu.cpp"), "bool WorldHudPagesMenuAdjust(int dir) {")
assert "return MenuSelectChoice(digit);" in world_key_fn
assert "WorldNoticeMenuStyleBadge(g_menuPage, digit)" in world_adjust_fn
assert "g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(badge);" in world_adjust_fn
assert "g_worldNoticeTextureStyles ^=" not in world_key_fn
assert "BwSelfHudMenuAction::ToggleStyle" in source("skeeto_voice_menu.h")
assert "WorldNoticeBadge::SelfBlackWhite" in source("skeeto_voice_menu.cpp")
assert "WorldNoticeBadge::SelfBlackWhite" in source("skeeto_hud_nest_paint.cpp")

throw_items = table_body(source("skeeto_client_feature_menu.h"), "kThrowLandMenuItems")
throw_actions = re.findall(r"ThrowLandMenuAction::(\w+)", throw_items)
assert throw_actions == ["ToggleEnabled", "CycleStyle", "CycleRefreshRate", "CycleShowMode"]
assert "WorldHudMenuAction::OpenPage, kMenuPageThrowLand" in world_items
assert "ThrowLand" not in combat_items, "throw preview belongs only to world HUD"
# Throw-land and Necola rows paint/key in their page modules, not MenuPaintEngine.
throw_paint = function_body(source("skeeto_client_feature_menu.cpp"), "void ClientFeatureHubMenuPaint(")
throw_keys = _feature_key
necola_paint = function_body(source("skeeto_platform_menu.cpp"), "void NecolaStartupMenuPaint(")
necola_key = function_body(source("skeeto_platform_menu.cpp"), "bool PlatformMenuKey(")
for action in throw_actions:
    assert f"case ThrowLandMenuAction::{action}:" in throw_paint
    assert f"case ThrowLandMenuAction::{action}:" in throw_keys
assert "MenuRowAt(kThrowLandMenuItems, g_menuSub, digit)" in throw_keys
assert "MenuNavigate(kMenuPageWorldHud, ThrowLandParentSubpage());" in throw_keys, "return preserves the world HUD entry page"
assert "static_assert(ThrowLandParentSubpage() >= 0" in source("skeeto_client_feature_menu.cpp")
root_targets = re.findall(r"MenuRootAction::\w+,\s*(kMenuPage\w+|-1)", root_items)
assert root_targets[18:] == [
    "kMenuPageCrashGuard",
    "kMenuPagePluginPlatform", "kMenuPageNecolaStartup", "kMenuPageLocalListen",
    "kMenuPageCareerArchive", "kMenuPageMenuStyle", "-1", "kMenuPageHelpDebug",
]
necola_items = table_body(source("skeeto_platform_menu.h"), "kNecolaStartupMenuItems")
assert re.findall(r"NecolaStartupMenuAction::(\w+)", necola_items) == ["ToggleAutoload"]
assert "case NecolaStartupMenuAction::ToggleAutoload:" in necola_paint
assert "case NecolaStartupMenuAction::ToggleAutoload:" in necola_key
assert "MenuRowAt(kNecolaStartupMenuItems, g_menuSub, digit)" in necola_key
assert re.search(r"(?m)^(?:static )?bool g_optNecolaAutoload = true;", source("skeeto_listen_local_settings.cpp"))
assert 'SkeetoField("necola_autoload", g_optNecolaAutoload)' in source("skeeto_listen_local_settings.cpp")
world_action_body = cpp_body(source("skeeto_world_hud_menu.h"), r"\benum\s+class\s+WorldHudMenuAction\b")
world_actions = re.findall(r"^\s*(\w+),?\s*$", world_action_body, re.MULTILINE)
world_enabled = function_body(source("skeeto_world_hud_menu.cpp"), "static bool WorldHudMenuItemEnabled(WorldHudMenuAction action) {")
world_key_start = world_key_fn.index("if (g_menuPage == kMenuPageWorldHud || notice) {")
world_key = world_key_fn[world_key_start:world_key_fn.index("if (g_menuPage == kMenuPageStaggerHud) {", world_key_start)]
assert world_actions[-5:] == ["ToggleFriendlyFireDamage", "ToggleTankRockPath", "ToggleRockSkeet", "ToggleCorpseMark", "ToggleDownedMark"]
for action in world_actions:
    assert f"WorldHudMenuAction::{action}" in world_enabled or action == "OpenPage"
    assert f"WorldHudMenuAction::{action}" in world_key

sound_indices = list(map(int, re.findall(r"\{\s*(\d+)\s*,\s*UiId::SoundVolume", sound_items)))
assert sound_indices == list(range(17)), "sound volume rows must remain aligned with setting indices"
sound_paint = function_body(source("skeeto_sound_volume_menu.cpp"), "void SoundVolumeMenuPaint(")
assert "SoundVolumeMenuItemAt(g_menuSub, row)" in sound_paint
assert "SoundVolumeMenuItemAt(g_menuSub, digit - 1)" in source("skeeto_sound_volume_menu.cpp"), "sound volume paint and input must share row lookup"
assert_shared_menu_lookup('skeeto_safe_music_menu', 'SafeMusicTrackIndexAt(g_menuSub, row + 1)', 'SafeMusicTrackIndexAt(g_menuSub, digit)')

# Formatting uses fixed printf arguments, so these descriptors must not drift
# away from the row actions paired with those arguments in the painter.
format_sensitive_tables = [
    (style_items, "MenuStyleAction", [
        "CycleTheme", "CycleSize", "TogglePositionEdit", "CycleAlignX", "CycleAlignY",
        "CycleBackground", "CycleBackgroundAlpha", "CycleTextColor", "CycleTitleColor",
        "SetLanguage", "CycleFont", "ToggleOutline", "ToggleForceBind", "ToggleKbListSection",
    ]),
    (script_items, "SkeetoScriptMenuAction", [
        "ToggleLowHealthCue", "ToggleHealFade", "ToggleEmptyMagSound", "ToggleLowAmmoSound",
        "ToggleShellImpact", "ToggleClankReload", "OpenHoldSemi", "OpenShotgunReload",
        "OpenViewRoll", "OpenDissolve", "OpenAcidOutline", "OpenTongueCut",
        "OpenLastMusic", "OpenTpsAim",
    ]),
]
for table, action_type, expected_actions in format_sensitive_tables:
    ordered = re.findall(rf"{action_type}::(\w+)", table)
    assert ordered[:len(expected_actions)] == expected_actions, (
        f"{action_type} row order must stay aligned with its formatter arguments"
    )

# Keep legacy click feedback for unused digits on the radar's short final page.
radar_key_body = function_body(source("skeeto_supply_radar_menu.cpp"), "bool SupplyRadarMenuKey(int digit) {")
assert "if (!RadarMenuPage(g_menuPage)) return false;" in radar_key_body
assert re.search(
    r"if \(!item\)\s*\{\s*EngClientCmd\(\"play buttons/button14\"\);\s*return true;\s*\}",
    radar_key_body,
), "unused digits on the last radar page must keep their button feedback"

# Derive visible selections and auxiliary adjustment steps from the same rows.
sound_adjust_body = function_body(source("skeeto_sound_volume_menu.cpp"), "bool SoundVolumeMenuAdjust(int direction) {")
assert "SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel)" in sound_adjust_body
aux_adjust_body = function_body(source("skeeto_sound_volume_menu.cpp"), "static void MenuAdjustAudioMixerAux(")
assert "SoundVolumeAuxItemForSelection(g_soundVolumeAuxSel)" in aux_adjust_body
assert "g_soundVolumeAuxSel == 3" not in aux_adjust_body
assert "g_soundVolumeAuxSel == 2" not in aux_adjust_body
assert "SoundVolumeAuxSelectedStep(g_soundVolumeAuxSel)" in source("skeeto_sound_volume_menu.cpp")
assert "MenuAdjustLabel(buf, _countof(buf), item->settingIndex == g_soundVolumeMenuSel, ui.cAdjust)" in sound_paint
assert re.search(r"aux->selectionIndex >= 0\s*\? MenuAdjustLabel\(buf, _countof\(buf\), aux->selectionIndex == g_soundVolumeAuxSel, ui\.cAdjust\)\s*:\s*ui\.cText", sound_paint)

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
    "ui_esc/skeeto_ui_esc_menu.cpp",
    "ui_main/skeeto_ui_main_menu.h",
    "ui_main/skeeto_ui_main_menu.cpp",
):
    MENU_SOURCES[relative] = source(relative)


def renderer_gaps(sources: dict[str, str]) -> list[str]:
    """A switch that formats a row needs a fallback or exhaustive typed cases."""
    enums = {}
    for text in sources.values():
        for name, contents in re.findall(r"\benum\s+class\s+(\w+)[^;{}]*\{([^{}]*)\}", text):
            contents = re.sub(r"//[^\n]*|/\*.*?\*/", "", contents, flags=re.S)
            enums[name] = set(re.findall(r"(?:^|,)\s*(\w+)", contents))

    gaps = []
    for filename, text in sources.items():
        for switch in re.finditer(r"switch\s*\(([^)]*action)[^)]*\)\s*\{", text):
            body = cpp_block(text[switch.start():], r"^switch", label=filename)
            if not re.search(r"\b(?:Line|swprintf_s?|wcscpy_s?|wcsncpy_s?|MenuOnOff)\s*\(", body):
                continue
            if re.search(r"\bdefault\s*:", body):
                continue
            cases = re.findall(r"\bcase\s+(\w+)::(\w+)\s*:", body)
            kinds = {kind for kind, _ in cases}
            if len(kinds) != 1 or not kinds <= enums.keys():
                gaps.append(f"{filename} {switch.group(1)} lacks a fallback")
                continue
            kind, = kinds
            missing = enums[kind] - {value for _, value in cases}
            if missing:
                gaps.append(f"{filename} {kind} missing {sorted(missing)}")
    return gaps


_outline = function_body(source("skeeto_interact_scan_menu.cpp"), "void CampaignOutlineMenuPaint(")
assert 'const wchar_t* value = L""' in _outline, "fresh text state for each outline row"
_row_gaps = renderer_gaps(MENU_SOURCES)
assert not _row_gaps, _row_gaps
# Make the check fail on an actual painter if a new row has no formatting branch.
_broken = {name: text.replace("case CampaignOutlineMenuAction::TankBodyColor:", "")
           for name, text in MENU_SOURCES.items()}
assert any("TankBodyColor" in failure for failure in renderer_gaps(_broken))

# Hit feedback had been the renderer/input fallthrough for every otherwise
# unhandled page. Keep its rows explicit and use the same table for both paths.
_hit_groups = [
    ['ToggleSound', 'ToggleIcon', 'AdjustVolume', 'ToggleInterruptSound', 'CycleStreakWindow', 'CycleCommonStyle', 'CycleSpecialStyle', 'ToggleSpecialVisual', 'ToggleSpecialSound'],
    ['OpenFeedbackPicker', 'OpenCfFeedback', 'OpenDamageNumbers', 'ToggleSpecialKill', 'ToggleFriendlyFire', 'ToggleThrowVoice', 'CycleHitMode', 'ToggleBloodSplat', 'ToggleHeadHit'],
    ['CycleBossHitTrigger', 'ToggleParticlePlatform', 'CycleJsonLimit', 'CycleParticleManifestLimit', 'ToggleWorkshopRecovery'],
]
_hit_rows = array_rows(source("skeeto_hit_feedback_menu.h"), "kHitFeedbackMenuItems")
assert [row[4].split("::")[-1] for row in _hit_rows] == [
    action for group in _hit_groups for action in group
]

for i, row in enumerate(_hit_rows):
    digit = i % 9 + 1
    for id_col, label_col in ((0, 1), (2, 3)):
        if row[id_col] == "UiToken{}":
            continue
        ui_id = row[id_col].split("::")[-1]
        assert row[label_col].startswith(f'L"[{digit}] '), (ui_id, digit)
        assert f'SKEETO_UI({ui_id}, L"[{digit}] ' in english, (ui_id, digit)
_picker_paint = function_body(source("skeeto_feedback_picker.cpp"), "void FeedbackPickerPaint(")
assert _picker_paint.index("UiId::FeedbackPickerTitle") < _picker_paint.index(
    "UiId::FeedbackPickerSwitchRole"
) < _picker_paint.index("UiId::FeedbackPickerSummaryEditing")
assert "g_optCfThrowVoice" not in source("skeeto_feedback_picker.cpp")

_hit_owner = source("skeeto_hit_feedback_menu.cpp")
_hit_paint = function_body(_hit_owner, "void HitFeedbackMenuPaint(")
_hit_keys = function_body(_hit_owner, "bool HitFeedbackMenuKey(") + function_body(_hit_owner, "bool HitFeedbackMenuAdjust(")
assert "HitFeedbackMenuItemAt(g_menuSub, digit)" in _hit_paint and "HitFeedbackMenuItemAt(g_menuSub, digit)" in _hit_keys
assert "HitFeedbackMenuItemAt(g_menuSub, MenuChoiceDigit())" in _hit_keys
assert "ui.Footer();" in _hit_paint and "ui.PageNav(kHitFeedbackMenuPageCount);" in _hit_paint
assert re.search(r"ui\.Line\([^;]*,\s*section\s*\)", _hit_paint)
assert re.findall(r"case\s+HitFeedbackMenuAction::(\w+):\s*section\s*=\s*UiText\(UiId::(\w+)", _hit_paint) == [
    ("ToggleSound", "HitFeedbackGroupMain"), ("CycleCommonStyle", "HitFeedbackPackSection"),
    ("OpenCfFeedback", "HitFeedbackExtraSection"), ("CycleHitMode", "HitFeedbackHitSection"),
    ("ToggleParticlePlatform", "HitFeedbackOtherSection"),
]
assert "MenuNavigate(item->targetPage);" in _hit_keys
assert "'F', 'C', 'V'" in source("skeeto_menu_input_runtime.cpp")
for file in ("skeeto_feedback_picker.cpp", "skeeto_cf_feedback_menu.cpp", "skeeto_damage_kill_hud_menu.cpp"):
    assert "MenuNavigate(kMenuPageHitFeedback);" in source(file)
_hit_catalog = source("skeeto_menu_catalog.generated.inc")
for ident, dest in (("FeedbackPickerEnter", "159, 0, 0"), ("CfHudEntry", "160, 0, 0"),
                    ("ScriptDamageNumbersEntry", "157, 0, 0"), ("Text_952b51df", "1, 2, 2"),
                    ("FeedbackSoundPlayback", "1, 0, 4"), ("Text_b392dd20", "1, 0, 6"),
                    ("FeedbackHeadHit", "1, 1, 9"), ("FeedbackThrowVoice", "1, 1, 6"),
                    ("BossHitTrigger", "1, 2, 1")):
    entry = next(row for row in _hit_catalog.splitlines() if f"// {ident}" in row)
    assert "Hit feedback" in entry and f"{{{dest}}}" in entry, entry
assert "g_optSfxVol += dir" not in aux_adjust_body
assert ROUTES["kMenuPageMenuStyle"].adjust == "MenuShellStyleAdjust"
assert ROUTES["kMenuPageBackgroundEngine"].adjust == "BackgroundEngineMenuAdjust"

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


assert initializer_count(script_items) == 26
for ui_id, digit, mod_name in re.findall(r'\{\s*UiId::(\w+)\s*, L"(\[\d+\] )[^"]+，即([^"]+)", SkeetoScriptMenuAction::', script_items):
    expected = digit + mod_name.replace("【进入设置】", "[Settings]")
    assert f'SKEETO_UI({ui_id}, L"{expected}")' in english, (ui_id, expected)

assert "kMenuPageDamageKillHud" not in script_items
assert ROUTES["kMenuPageSkeetoScript"].pages == "SkeetoScriptMenuPageCount()"
script_labels = re.findall(r"SkeetoScriptMenuLabel\(\s*(\d+)\s*,\s*(\d+)\s*\)", source("skeeto_skeeto_script_menu.cpp"))
assert {("0", "1"), ("1", "6"), ("1", "7")} <= set(script_labels)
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
assert "MenuRowAt(kParryFlashMenuItems, g_menuSub, digit)" in _feature_key

assert initializer_count(style_items) == 14
assert "MenuStylePageCount()" in SHELL_HEADER
assert_shared_menu_lookup('skeeto_menu_shell_pages', 'MenuStyleItemAt(g_menuSub, digit)', 'MenuStyleItemAt(g_menuSub, digit)')

assert initializer_count(local_debug_items) == 12
assert ROUTES["kMenuPageLocalDebugCvars"].pages == "LocalDebugMenuPageCount()"
assert "LocalDebugMenuItemAt(g_menuSub, row)" in source("skeeto_local_listen_menu.cpp")
assert "LocalDebugMenuItemAt(g_menuSub, digit)" in source("skeeto_local_listen_menu.cpp")

survivor_rows = array_rows(SURVIVOR_GLOW_MENU, "kSurvivorGlowMenuItems")
assert len(survivor_rows) == 18
assert [row[2:] for row in survivor_rows if row[2].endswith(("::SelectBrightness", "::SelectBlur"))] == [
    ["SurvivorGlowMenuAction::SelectBrightness", "0"],
    ["SurvivorGlowMenuAction::SelectBlur", "1"],
]
assert ROUTES["kMenuPageSurvivorGlow"].pages == "SurvivorGlowMenuPageCount()"
assert "SurvivorGlowMenuItemAt(g_menuSub, digit)" in source("skeeto_survivor_glow_menu.cpp")
assert "SurvivorGlowMenuCharacterPage(g_menuSub)" in source("skeeto_survivor_glow_menu.cpp"), "paint, adjustment, and page hints must use the survivor page descriptor"
assert "SurvivorGlowMenuPageCount()" in function_body(source("skeeto_survivor_glow_menu.cpp"), "void SurvivorGlowMenuPaint(")
local_debug_paint = function_body(source("skeeto_local_listen_menu.cpp"), "void LocalDebugCvarsMenuPaint(MenuPagePaint& ui) {")
assert "LocalDebugMenuPageCount()" in local_debug_paint
assert "SurvivorGlowMenuPageCount()" not in local_debug_paint

# The remaining multi-page menus keep their page count and row routing tied to
# the same ordered descriptors/ranges used by paint and input.
radar_main_rows = [
    (int(row[0]), row[1].removeprefix("RadarMenuAction::"))
    for row in array_rows(source("skeeto_supply_radar_menu.cpp"), "kRadarMainMenuItems")
]
assert radar_main_rows == (
    [(0, "None"), (-1, "OpenLayout"), (1, "None"), (2, "None"), (6, "None"), (5, "None"), (7, "None"), (8, "None"), (-1, "OpenItemFilter")]
    + [(3, "None"), (4, "None"), (15, "None"), (9, "None"), (10, "None"), (11, "None"), (12, "None"), (13, "None"), (14, "None")]
    + [(-1, "ResetLayout"), (-1, "ResetAll"), (-1, "PrintStatus")]
), f"radar main-page ordering or action targets changed: {radar_main_rows}"
assert ROUTES["kMenuPageSupplyRadar"].pages == "RadarMainMenuPageCount()"
assert "RadarMainMenuItemAt(g_menuSub, row)" in source("skeeto_supply_radar_menu.cpp")
assert "RadarMainMenuItemAt(g_menuSub, digit - 1)" in source("skeeto_supply_radar_menu.cpp")
assert ROUTES["kMenuPageSupplyRadarItems"].pages == "MenuPageCountForItems(RadarMenuItemCount(false))"
assert ROUTES["kMenuPageSupplyRadarLayout"].pages == "MenuPageCountForItems(RadarMenuItemCount(true))"

assert ROUTES["kMenuPageSoundVolume"].pages == "SoundVolumeMenuPageCount()" and "SoundVolumeContentIndex(" in source("skeeto_sound_volume_menu.h")
assert all("kSoundVolumePages" not in text for text in (sound_paint, _sound_key))
sound_aux_rows = re.findall(
    r"\{\s*SoundVolumeAuxAction::(\w+)\s*,\s*(-?\d+)\s*,", sound_aux_items, re.MULTILINE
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
assert "SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel)" in sound_adjust_body

assert ROUTES["kMenuPageCareerArchive"].pages == "CareerArchiveSectionCount()"
assert re.findall(r"CareerArchiveSection::(\w+)", career_sections) == [
    "Overview", "Team", "Weapons", "SurvivorsAndModes"
]
assert "CareerArchiveSectionAt(g_menuSub)" in source("skeeto_career_archive_menu.cpp")
for page in ("NavDisplay", "NavSupplies", "NavWeapons"):
    assert ROUTES["kMenuPage" + page].pages == "NavMenuPageCount(page)"
assert "kNavSuppliesFirstSetting" in source("skeeto_navigation_menu.h") and "kNavSuppliesEndSetting" in source("skeeto_navigation_menu.h")
assert "kNavWeaponsFirstSetting" in source("skeeto_navigation_menu.h") and "kNavWeaponsEndSetting" in source("skeeto_navigation_menu.h")
assert all(r.pages not in {"2", "3", "4"} for r in ROUTES.values()), "multi-page counts should be derived from descriptors or ranges"

assert re.findall(r"ClientConvenienceMenuAction::(\w+)", convenience_items) == [
    "OpenBotNames", "ToggleIdleFlashlight", "ToggleIdleViewRestore", "ToggleIdleWeaponRestore",
    "ToggleAutoClearDatacache", "ClearDatacacheNow", "OpenCfgOverride", "OpenSilentSi", "ToggleIdlePersonRestore",
    "OpenWModelScale",
]
assert_shared_menu_lookup('skeeto_client_convenience_menu', 'ClientConvenienceMenuItemAt(g_menuSub, digit)', 'ClientConvenienceMenuItemAt(g_menuSub, digit)')

assert re.findall(r"ForceCvarMenuAction::(\w+)", force_cvar_items) == [
    "ToggleDirectorHud", "ToggleFog", "ToggleFarZ", "ToggleFlashlight", "ResetFlashlightBrightness",
    "ToggleNoModelDecals", "OpenColorCorrection", "ToggleWeather", "ToggleFullbright", "ToggleNoGroundCorpses",
]
assert_shared_menu_lookup('skeeto_client_convenience_menu', 'ForceCvarMenuItemAt(g_menuSub, digit)', 'ForceCvarMenuItemAt(g_menuSub, digit)')
assert "MenuRowAt(kForceCvarMenuItems, subpage, digit)" in _force_lookup

assert re.findall(r"CrashGuardMenuAction::(\w+)", crash_guard_items) == [
    "CycleCacheLimit", "CycleIndexBuffer", "OpenCacheOffload", "ToggleNoModelDecals",
    "ToggleAutoClearDatacache", "ClearDatacacheNow", "OpenClearDecals",
]
assert_shared_menu_lookup('skeeto_crash_guard_menu', 'CrashGuardMenuItemAt(g_menuSub, digit)', 'CrashGuardMenuItemAt(g_menuSub, digit)')
assert "kMenuPageClearDecals" in _crash_key
assert "ClearDecalsMenuItemAt(g_menuSub, digit)" in _crash_key

assert re.findall(r"OverlayHudRootAction::(Open\w+)", overlay_root_items) == [
    "OpenAmmoArc", "OpenReloadRing", "OpenFireGate"
]
assert_shared_menu_lookup('skeeto_overlay_hud_menu', 'OverlayHudRootMenuItemAt(g_menuSub, digit)', 'OverlayHudRootMenuItemAt(g_menuSub, digit)')
assert "MenuNavigate(item->targetPage);" in overlay_root_key
assert ROUTES["kMenuPageOverlayHud"].pages == "MenuPageCountForItems(OverlayHudRootMenuItemCount())"
assert re.findall(r"OverlayHudEditAction::(\w+)", overlay_ammo_items) == [
    "ToggleEnabled", "ToggleAmmoText", "CycleAmmoSide", "CycleColor", "AdjustSize", "Reset"
]
assert re.findall(r"OverlayHudEditAction::(\w+)", overlay_reload_items) == [
    "ToggleEnabled", "ToggleReloadHideXhair", "CycleColor", "AdjustSize", "Reset"
]
assert re.findall(r"OverlayHudEditAction::(\w+)", overlay_fire_items) == [
    "ToggleEnabled", "ToggleFireReload", "ToggleFireRecovery", "CycleFireSide", "AdjustSize", "Reset"
]
overlay_paint = function_body(source("skeeto_overlay_hud_menu.cpp"), "void OverlayHudHubMenuPaint(")
assert "OverlayHudEditMenuItemAt(*editPage, g_menuSub, digit)" in overlay_paint
assert "OverlayHudEditMenuItemAt(*editPage, g_menuSub, digit)" in overlay_root_key
for action in set(re.findall(r"OverlayHudEditAction::(\w+)", overlay_ammo_items + overlay_reload_items + overlay_fire_items)):
    assert f"case OverlayHudEditAction::{action}:" in overlay_paint
    assert f"case OverlayHudEditAction::{action}:" in overlay_root_key

assert re.findall(r"LastMusicMenuAction::(\w+)", last_music_items) == [
    "ToggleEnabled", "CycleMode", "AdjustVolume", "CycleVolumeStep", "RescanTrack",
    "ToggleAutoStop", "ToggleNotice", "SelectNoticeSize", "SelectNoticePosition",
]
assert_shared_menu_lookup("skeeto_last_music_menu", "kLastMusicMenuItems[i].action", "MenuRowAt(kLastMusicMenuItems, g_menuSub, digit)")
assert ROUTES["kMenuPageLastMusic"].pages == "MenuRowPages(kLastMusicMenuItems)"
assert re.findall(r"SafeMusicMenuAction::(\w+)", safe_music_items) == [
    "ToggleEnabled", "ToggleRandom", "OpenTrackList", "AdjustVolume", "CycleVolumeStep", "RescanTracks", "Preview", "Stop",
]
assert_shared_menu_lookup("skeeto_safe_music_menu", "kSafeMusicMenuItems[i].action", "MenuRowAt(kSafeMusicMenuItems, g_menuSub, digit)")
assert ROUTES["kMenuPageSafeMusic"].pages == "MenuRowPages(kSafeMusicMenuItems)"
assert re.findall(r"SiWarningMenuAction::(\w+)", si_warning_items) == [
    "ToggleSpawn", "ToggleProximity", "CycleStyle", "AdjustSize", "ResetPosition",
]
assert "kSiWarningMenuItems[i].action" in source("skeeto_si_warning_hud_menu.cpp")
assert ROUTES["kMenuPageSiWarningHud"].key == "SiWarningHudMenuKey"
assert ROUTES["kMenuPageSiWarningHud"].pages == "MenuRowPages(kSiWarningMenuItems)"
assert re.findall(r"WorldNamesMenuAction::(\w+)", world_names_items) == [
    "ToggleVisible", "CycleColor", "AdjustSize", "ResetStyle",
]
assert "kWorldNamesMenuItems[i].action" in source("skeeto_world_names_menu.cpp")
assert ROUTES["kMenuPageWorldNamesColor"].key == "WorldNamesMenuKey"
assert ROUTES["kMenuPageWorldNamesColor"].pages == "MenuRowPages(kWorldNamesMenuItems)"
assert re.findall(r"ChapStatsMenuAction::(\w+)", chap_stats_items) == [
    "ToggleEnabled", "ToggleScore", "CycleLayout", "OpenScoreHud", "OpenStyle", "OpenSize", "OpenDisplay", "CyclePageDuration",
]
assert re.findall(r"ChapStatsSizeMenuAction::(\w+)", chap_stats_size_items) == ["AdjustScale", "ToggleResolutionScale"]
assert re.findall(r"ChapStatsDisplayMenuAction::(\w+)", chap_stats_display_items) == [
    "CycleRows", "CycleView", "ToggleOverview", "ToggleKills", "ToggleDamage",
    "ToggleSpecialInfected", "ToggleTeam", "ToggleSpecial",
]
assert re.findall(r"ChapStatsScoreHudMenuAction::(\w+)", chap_stats_score_items) == ["ToggleEnabled", "AdjustScale", "ResetPosition"]
for page in ("ChapStats", "ChapStatsSize", "ChapStatsDisplay", "ChapStatsScoreHud"):
    table = f"k{page}MenuItems"
    assert f"{table}[i]" in _tab_paint and f"MenuRowAt({table}, g_menuSub, digit)" in _tab_key
    assert ROUTES["kMenuPage" + page].pages == f"MenuRowPages({table})"

assert re.findall(r"LocalListenMenuAction::(\w+)", local_listen_items) == [
    "CycleTick", "CycleNextbotRate", "ToggleAllowZeroLerp", "CycleLerp",
    "ToggleSoloIdle", "ToggleNoIdleDelay", "CycleAirAcceleration",
    "OpenCharacterSettings", "OpenDebugCvars",
    "OpenBugTool", "OpenListenDirector", "ToggleNoFall", "ToggleNoDamageSlow",
    "ToggleMeleeScriptTiming", "TogglePausable", "OpenSlots", "ToggleBlockSmoker", "OpenMacros",
    "ToggleTongueDodge",
]
assert ROUTES["kMenuPageLocalListen"].pages == "MenuRowPages(kLocalListenMenuItems)"
listen_key_fn = function_body(source("skeeto_local_listen_menu.cpp"), "bool LocalListenHubMenuKey(int digit) {")
listen_key_start = listen_key_fn.index("if (g_menuPage == kMenuPageLocalListen)")
listen_key_end = listen_key_fn.index("if (g_menuPage == kMenuPage", listen_key_start + 1)
listen_key = listen_key_fn[listen_key_start:listen_key_end]
listen_lookup = "MenuRowAt(kLocalListenMenuItems, g_menuSub, digit)"
assert listen_key.index("if (digit == 0)") < listen_key.index(listen_lookup) < listen_key.index("if (!ListenDetectHost())") < listen_key.index("switch (item->action)")
for action in re.findall(r"LocalListenMenuAction::(\w+)", local_listen_items):
    assert f"case LocalListenMenuAction::{action}:" in listen_key
listen_paint = function_body(source("skeeto_local_listen_menu.cpp"), "void LocalListenMenuPaint(MenuPagePaint& ui) {")
# Item loop must finish before the multi-page footer; do not pin absolute indent.
_item_guard = listen_paint.rfind(listen_lookup)
assert _item_guard >= 0
assert "ui.PageNav(subN)" in listen_paint[_item_guard:], (
	"local listen item guard must close before page footer handling"
)

# Main-menu action numbers are serialized in current.hud. Keep the current set
# stable and make the editor list the validator's source of truth.
action_body = table_body(EDITOR, "kMainUiActions")
action_ids = list(map(int, re.findall(r"\{\s*(\d+)\s*,\s*\{\s*UiId::", action_body)))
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
assert re.search(r"good\s*=\s*draft\.seen\[i\]\s*&&\s*MainUiActionKnown\(b\.action\)", LAYOUT)
known = function_body(EDITOR, "bool MainUiActionKnown(")
assert "kMainUiActions" in known and re.search(r"item\.action\s*==\s*action", known)

print(
    f"menu registry wiring passed: root={initializer_count(root_items)}, main-menu setup={initializer_count(setup_items)}, combat={initializer_count(combat_items)}, "
    f"navigation={initializer_count(nav_items)}, world HUD={initializer_count(world_items)}, "
    f"sound volume={len(sound_indices)}, serialized actions={len(action_ids)}"
)

_nav_h, _nav_cpp = source("skeeto_navigation_menu.h"), source("skeeto_navigation_menu.cpp")
assert "kNavRowEditMap" in table_body(_nav_h, "kNavDisplaySettings")
nav_rows = cpp_body(_nav_h, r"\bkNavRouteRows\[\]\s*=\s*\{")
assert [row.strip() for row in nav_rows.split(",") if row.strip()] == [
    "8", "9", "44", "kNavRowReload", "kNavArrowColorSetting", "kNavWorldHudSetting", "kNavRowWorldEdit"
]
assert all(f"index == {row}" in _nav_cpp for row in ("kNavRowEditMap", "kNavRowReload", "kNavRowWorldEdit"))

# Read the declaration list directly; the header also checks numeric uniqueness in C++.
_menu_page_ids = menu_page_ids()
_next = max(_menu_page_ids.values()) + 1
routes = {page: route.paint.split("(", 1)[0] for page, route in ROUTES.items() if route.paint != "(void)0"}
retired_pages = {"kMenuPageLegacyRedirect", "kMenuPageAmmoSegHud"}
assert ROUTES.keys() == _menu_page_ids.keys(), "every page id has exactly one route"
assert routes.keys() == _menu_page_ids.keys() - retired_pages
overlay_pages = {row[1] for row in array_rows(source("skeeto_overlay_hud_menu.cpp"), "kOverlayHudRootMenuItems")}
assert all(routes[page] == "OverlayHudHubMenuPaint" for page in overlay_pages)
assert routes["kMenuPageCfFeedback"] == "CfFeedbackMenuPaint"
assert routes["kMenuPageCfCrosshair"] == "CfXhairMenuPaint"
cf_rows = array_rows(source("skeeto_cf_xhair_menu.h"), "kCfXhairMenuItems")
assert [row[2].split("::")[-1] for row in cf_rows] == [
    "Toggle", "HitArt", "Style", "Color", "Size", "Gap", "ShotgunGap", "ShotgunRing",
    "Length", "Thick", "HitTime", "Reset",
]
ring_rows = array_rows(source("skeeto_xhair_menu.h"), "kRingCrosshairMenuItems")
assert [row[0].split("::")[-1] for row in ring_rows] == [
    "Toggle", "OpenCf", "CycleColor", "CycleMode", "CycleAlpha", "ToggleGunDebugSpread",
    "CycleStyle", "AdjustScale", "CycleMotion",
]
texture_rows = array_rows(XHAIR_HEADER, "kTextureCrosshairMenuItems")
assert [row[2].split("::")[-1] for row in texture_rows] == [
    "Toggle", "CycleGroup", "CycleMaterial", "CycleSize", "ToggleFullScreen",
]
assert routes["kMenuPageFeedbackPicker"] == "FeedbackPickerPaint"

assert ROUTES["kMenuPageFeedbackPicker"].key == "FeedbackPickerDigit"
assert "FeedbackPickerPreviewPump()" in _engine_paint
# A recovery pass can replace the catalog. Consume old input before exposing its new rows.
assert _engine_paint.index("FeedbackCatalogPump();") < _engine_paint.index("MenuPollPaintKeys();") < _engine_paint.index("MenuPaintEngine();")
_menu_draw = function_body(source("skeeto_menu_paint_engine.cpp"), "void MenuPaintEngine(")
assert _menu_draw.index("FeedbackPickerPreparePage();") < _menu_draw.index("MenuPagePaint painter")
assert ROUTES["kMenuPageCfCrosshair"].adjust == "CfXhairMenuAdjust"
assert ROUTES["kMenuPageCfCrosshair"].key == "CfXhairMenuKey"
for page, painter in {
    "HitFeedback": "HitFeedbackMenuPaint",
    "SurvivorGlow": "SurvivorGlowMenuPaint",
    "SiWarningHud": "SiWarningHudMenuPaint",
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
assert "ViewRollMenuItemAt(g_menuSub, digit)" in _interact_key
for _owner_header, _owner_key, _table, _at in (
    (HOLD_MENU, _shotgun_key, "kShotgunReloadMenuItems[]", "MenuRowAt(kShotgunReloadMenuItems, g_menuSub, digit)"),
    (XHAIR_HEADER, _xhair_key, "kXhairTpMenuItems[]", "XhairTpMenuItemAt(g_menuSub, digit)"),
    (INTERACT_HEADER, _interact_key, "kDissolveMenuItems[]", "DissolveMenuItemAt(g_menuSub, digit)"),
    (INTERACT_HEADER, _interact_key, "kAcidOutlineMenuItems[]", "AcidOutlineMenuItemAt(g_menuSub, digit)"),
):
    assert _table in _owner_header, f"missing {_table}"
    assert _at in _owner_key, f"missing {_at}"
assert "kHoldSemiMenuItems[]" in HOLD_MENU
assert "kHoldSemiMenuItems[i]" in _hold_paint and "kHoldSemiMenuItems[digit - 1]" in _hold_key, (
    "hold-to-fire paint and key must share the ordered table"
)
assert "} else if (g_menuPage == kMenuPageRouteProgressHud)" not in _feature_key
print(
    f"menu page ids: {len(_menu_page_ids)} unique, next={_next}, "
    f"{len(routes)} pages routed to painters"
)

# ---------------------------------------------------------------------------
# Dual-write contract: settings pages must be table-driven; exceptions only.
# ---------------------------------------------------------------------------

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


_menu_tables = set().union(*(_enumerate_menu_tables(text) for text in MENU_SOURCES.values()))
# Native rows are ingested by the target filter. ESC editor chrome is not a numbered page.
_NOT_DISCOVERY_TABLES = frozenset({"kNativeUiMenuItems", "kEscUiEditItems"})
_missing_discovery = sorted(_menu_tables - set(TABLES) - _NOT_DISCOVERY_TABLES)
assert not _missing_discovery, (
    "menu tables missing from generate_menu_discovery.py TABLES: "
    + ", ".join(_missing_discovery)
)

def _digit_rows(text: str) -> int:
    return len(re.findall(r"\bdigit\s*==\s*[1-9]\b", text))


_bot_key = _feature_key[
    _feature_key.index("if (g_menuPage == kMenuPageBotNameEdit)"):
    _feature_key.index("if (g_menuPage == kMenuPageParryFlash)")
]
assert "MenuRowAt(kBotNameEditMenuItems" in _bot_key, "bot-name rows come from their table"
_career_key = function_body(source("skeeto_career_archive_menu.cpp"), "bool CareerArchiveMenuKey(int digit) {")
assert "kMenuPageCareerArchive" in _career_key
assert "MenuRowAt(kCareerArchiveMenuItems" in _career_key, "career archive rows come from their table"
_nav_key = function_body(source("skeeto_navigation_menu.cpp"), "bool NavigationMenuKey(int digit) {")
_literal_digit_rows = (
    _digit_rows(_sound_key) + _digit_rows(_nav_key) + _digit_rows(_bot_key) + _digit_rows(_career_key)
)
assert _literal_digit_rows == 0, f"new fixed rows must use tables ({_literal_digit_rows} literal digit tests)"

# Action symmetry for dedicated setup tables (paint + key both switch on Action::).
_SETUP_ACTION_TABLES = (
    # Action stem, table owner, paint entry, and actual key handler.
    ("ViewRoll", "skeeto_interact_scan_menu", "ViewRollSetupMenuPaint", _interact_key),
    ("ShotgunReload", "skeeto_hold_to_fire_menu", "ShotgunReloadMenuPaint", _shotgun_key),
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
    _unit = locate(_owner + ".cpp")
    _code = _header + "\n" + source(_unit.name) if _unit.is_file() else _header
    _paint_body = function_body(_code, f"void {_paint_fn}(")
    _tbody = table_body(_code, _table_name)
    _actions = re.findall(rf"{_action_enum}::(\w+)", _tbody)
    assert _actions, f"no actions in {_table_name}"
    assert _table_name in _paint_body, f"paint must iterate {_table_name}"
    _paints_every_row = f"{_table_name}[i]" in _paint_body or f"{_table_name}[digit" in _paint_body
    for _action in set(_actions):
        _case = f"case {_action_enum}::{_action}:"
        _eq = f"== {_action_enum}::{_action}"
        assert _case in _paint_body or _eq in _paint_body or _paints_every_row, (
            f"paint missing {_action_enum}::{_action}"
        )
        assert _case in _key_body or _eq in _key_body, f"key missing {_action_enum}::{_action}"

print(
    f"menu dual-write contract: tables={len(_menu_tables)}, "
    f"discovery={len(TABLES)}, "
    f"literal_digit_rows={_literal_digit_rows}"
)

# Page ids are named; adjustment is one direction-parameterised function.
for filename, text in MENU_SOURCES.items():
    assert not re.search(r"g_menuPage\s*(?:==|!=)\s*\d", text), (filename, "compare against named menu page ids")
assert not re.search(r"g_menuPage\s*(?:==|!=)\s*\d", HOST), "host must compare named menu page ids"
_vk_body = function_body(source("skeeto_menu_input_runtime.cpp"), "static void MenuOnVk(DWORD vk) {")
assert _vk_body.count("MenuRouteAdjust(-1)") == 1 and _vk_body.count("MenuRouteAdjust(1)") == 1
assert "MenuAdjustSfxVol" not in _vk_body and "MenuBumpHudScale" not in _vk_body, \
    "-/= adjustment belongs in the routed page handler"
