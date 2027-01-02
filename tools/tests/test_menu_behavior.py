"""Drive the whole production numbered menu with synthetic keys, one process per action.

Every core translation unit is linked (test_support/menu_app.py); only drawing,
engine commands, logging and desktop side effects are replaced. Pages come from
the route list, so the full run covers new pages automatically. Smoke mode
samples digit scenarios but still checks all previews and targeted interactions.

Checked for every page, subpage, number-row digit, numpad digit and +/- follow-up,
from default settings, a walked non-default state and with a delayed edit pending:
  * no crash, painting never persists, one action persists at most once,
    a changed setting is always persisted and the written file matches it;
  * selecting a row or opening a page does not persist;
  * painted digits are contiguous and the search catalog names the painted row;
  * reversing every routed row table moves digits, search rows and actions together.
Fixtures with a deliberately broken copy prove the checks fail, and three
extension exercises in a mirrored tree prove the cost of adding rows, pages and keys.
"""
import _fixture_paths  # noqa: F401
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from skeeto_core_paths import ROOT, menu_page_ids
from test_support import menu_app, menu_reorder, menu_routes
from test_support.harness import block
from test_support.menu_run import MenuApp

DRIVER = ROOT / "tools/tests/menu_behavior_driver.cpp"
CATALOG = menu_reorder.CATALOG
# Row tables read through an adapter instead of a route's row list.
ADAPTER_TABLES = ["kNavDisplaySettings", "kNavRouteRows"]
ROW = re.compile(r"(?:^|）|^> )\[([1-9])\] *")
NOT_ACTIONS = ("page", "paint", "done", "claim")


class Run:
    def __init__(self, records: list[dict], pages: list[dict]):
        self.ids = {p["page"]: p["id"] for p in pages}
        self.subs = {p["page"]: p["subs"] for p in pages}
        self.paint = {(r["page"], r["sub"]): r for r in records if r["op"] == "paint"}
        self.actions = [r for r in records if r["op"] not in NOT_ACTIONS]
        self.press = {(r["page"], r["sub"], r["digit"]): r for r in self.actions if r["op"] in ("press", "numpad")}

    def rows(self, page: str, sub: int) -> dict[int, str]:
        """Painted digit -> text following it."""
        found = {}
        for text in self.paint[(page, sub)]["rows"]:
            for match in ROW.finditer(text):
                found[int(match[1])] = text[match.end():]
        return found


def where(r: dict) -> tuple:
    return (r["page"].removeprefix("kMenuPage"), r["sub"], r["op"], r["digit"])


def persisted(r: dict) -> bool:
    return bool(r["saves"] or r["deferred"])


def save_violations(run: Run, outstanding: bool = False) -> list[str]:
    bad = [f"crash {k}" for k, p in run.paint.items() if not p["ok"]]
    bad += [f"paint persisted {k}" for k, p in run.paint.items() if p["saves"] or p["deferred"]]
    # Digits whose -/+ follow-up changes a value that bare -/+ on the page does not:
    # pressing such a digit selected that value.
    bare = defaultdict(set)
    for r in run.actions:
        if r["op"].startswith("bare"):
            bare[(r["page"], r["sub"])].update(r["changed"])
    adjustable = {(r["page"], r["sub"], r["digit"]) for r in run.actions
                  if r["op"] in ("adjust+", "adjust-", "after+", "after-") and set(r["changed"]) - bare[(r["page"], r["sub"])]}
    for r in run.actions:
        at = where(r)
        if not r["ok"]:
            bad.append(f"crash {at}")
        if r["saves"] > 1:
            bad.append(f"saved {r['saves']} times {at}")
        if r["file"] == 0:
            bad.append(f"file differs from state {at}")
        if outstanding:
            # The pending edit is either still scheduled or already in the written file.
            if not r["saves"] and not r["deferred"]:
                bad.append(f"outstanding edit dropped {at}")
            if r["kept"] == 0 and "hud_nudge_step" not in r["changed"]:
                bad.append(f"outstanding edit lost from file {at}")
            continue
        if r["saves"] and r["deferred"]:
            bad.append(f"saved and deferred {at}")
        if r["changed"] and not persisted(r):
            bad.append(f"changed without persisting {at} {r['changed'][:3]}")
        if persisted(r) and not r["changed"]:
            # Re-applying a value (clamp, reset) keeps its immediate save. Moving the
            # selection or leaving the page without changing anything must not save.
            digit = str(r["digit"])
            selected = r["op"] in ("press", "numpad") and r["marked"][0] != digit and (
                r["marked"][1] == digit or (r["page"], r["sub"], r["digit"]) in adjustable)
            opened = r["op"] in ("press", "numpad") and r["dest"][0] != run.ids[r["page"]]
            if selected or opened:
                bad.append(f"{'selection' if selected else 'opening a page'} persisted {at}")
    return bad


def choice_adjustments(run: Run, bad: list[str]):
    """Exercise real key, paint and adjust paths independently of table order."""
    actions = {(r["page"], r["sub"], r["digit"], r["op"]): r for r in run.actions}
    changed = defaultdict(Counter)
    for key, press in run.press.items():
        if not press["choice"]:
            continue
        if press["choice"] != key[2] or press["changed"] or persisted(press) or press["marked"][1] != str(key[2]):
            bad.append(f"select {key}: {press}")
            continue
        clear = actions[key + ("deselect",)]
        if clear["choice"] or clear["marked"][1] or clear["changed"] or persisted(clear):
            bad.append(f"deselect {key}: {clear}")
        # At numeric bounds a single direction can be a no-op.
        for op in ("adjust+", "adjust-"):
            step = actions[key + (op,)]
            if step["changed"] and not persisted(step):
                bad.append(f"{op} {key}: {step}")
            changed[key[0], op].update(step["changed"])

    return changed


def menu_choice_violations(run: Run, classic: Run) -> list[str]:
    bad = save_violations(classic)
    changed = choice_adjustments(run, bad)
    palette = choice_adjustments(classic, bad)
    for page, prefix in (("kMenuPageTabBoardStyle", "tab_board_style_"),
                         ("kMenuPageChapStatsStyle", "chapter_stats_style_")):
        colors = {prefix + field for field in ("bg", "accent", "text")}
        for op in ("adjust+", "adjust-"):
            if colors.intersection(changed[page, op]) or not colors.issubset(palette[page, op]):
                bad.append(f"{page} {op}: colors must be adjustable in Classic only")
        for sample, enabled in ((run, True), (classic, False)):
            toggled = any(prefix + "motion" in r["changed"] for r in sample.press.values() if r["page"] == page
                          and len(r["changed"]) == 1)
            if toggled != enabled:
                bad.append(f"{page}: expected motion enabled={enabled}")

    # These choices are profile fields, outside the INI diff recorded by the driver.
    page = "kMenuPageMainMenuUi"
    for label in ("视觉主题", "强调色"):
        digits = [digit for digit, text in run.rows(page, 0).items() if text.startswith(label)]
        if len(digits) != 1 or run.press[page, 0, digits[0]]["choice"] != digits[0]:
            bad.append(f"{page} {label}: expected one selectable choice")

    # Require both directions for each formerly immediate preset. Two badge rows
    # can edit distinct bits of one field. Alpha and size can hit a clamp.
    fields = {
        "AcidOutlineSetup": "client_acid_outline_radius client_acid_outline_width client_acid_outline_color",
        "AlarmCarGlow": "client_alarm_car_glow_range client_alarm_car_glow_color",
        "BwSelfHud": "world_extra_notice_texture_styles",
        "CampaignOutline": (
            "campaign_tank_prop_outline_color campaign_witch_outline_color "
            "campaign_tank_body_outline_color campaign_outline_range"
        ),
        "CfCrosshair": "cf_xhair_style cf_xhair_hold",
        "CfFeedback": "cf_feedback_scope",
        "ChapStatsStyle": "chapter_stats_style_theme chapter_stats_alpha chapter_stats_style_border",
        "ChatUi": (
            "chat_ui_font_face chat_ui_text_rgb chat_ui_input_rgb chat_ui_bg_rgb "
            "chat_ui_input_bg_rgb chat_ui_survivor_rgb chat_ui_infected_rgb"
        ),
        "ClearDecals": "crashguard_clear_decals_interval",
        "ClientDmgNum": "client_dmg_crit_thresh client_dmg_crit_thresh2",
        "ConsoleUi": (
            "console_ui_font_face console_ui_text_rgb console_ui_input_rgb console_ui_bg_rgb "
            "console_ui_input_bg_rgb console_ui_developer_rgb console_ui_title_text_rgb "
            "console_ui_title_bg_rgb"
        ),
        "CrashGuard": "crashguard_datacache_mb crashguard_index_buffer_size",
        "DamageKillHud": "script_damage_kills_cumulative",
        "DamageSourceHud": "damage_source_hud_mode",
        "DirectorPhaseHud": "director_phase_hud_mode",
        "DissolveSetup": "client_corpse_dissolve_type",
        "ElimHud": "elim_show elim_texture elim_tank_mode",
        "EscMenuUi": "escmenu_theme",
        "FpbPos": "script_fpb_step",
        "FriendlyFireHud": "friendly_fire_hud_all",
        "HitFeedback": "feedback_interrupt_sound si_dedicated si_sound boss_hit_active_only",
        "HoldSemiSetup": "client_hold_semiauto_rate",
        "InteractScan": "interact_scan_color",
        "LastMusic": "last_music_mode last_music_volume_step",
        "MateLast": "mate_last_texture",
        "MenuStyle": "ui_menu_theme",
        "MateLow": "mate_low_texture",
        "MateSave": "mate_save_texture",
        "MemoryHud": "memory_hud_style memory_hud_info memory_hud_texture",
        "NetGraphHud": "netgraphhud_detail netgraphhud_texture",
        "OverlayAmmo": "ammo_arc_overlay_scale ammo_arc_overlay_cursor_color ammo_arc_overlay_side",
        "OverlayFireGate": "fire_gate_overlay_size fire_gate_overlay_side",
        "OverlayReload": "reload_ring_overlay_size reload_ring_overlay_color",
        "ParryFlash": "script_parry_flash_tenths",
        "RingCrosshair": "xhair_ring_style xhair_ring_scale xhair_ring_motion",
        "RoundTimer": "timer_texture",
        "RouteProgressHud": "route_progress_mode",
        "SafeMusic": "safe_music_random safe_music_volume_step",
        "ShoveHud": "shovehud_texture",
        "SiWarningHud": "si_warning_hud_style",
        "SilentSi": "client_silent_si_source",
        "SoundVolume": "client_sound_volume_step",
        "Speed": "speed_texture",
        "StaggerHud": "staggerhud_style",
        "TabBoardStyle": "tab_board_style_theme tab_board_alpha tab_board_style_border",
        "TeamHealth": "teamhud_show",
        "ThrowLand": "client_throw_land_style client_throw_land_hz client_throw_land_on_attack",
        "TongueCutHud": "tongue_cut_hud_style",
        "WorldClock": "clock_texture",
        "WorldInteraction": "world_action_progress_style",
        "WorldNoticeBlackWhite": "world_extra_notice_texture_styles",
        "WorldNoticeCrown": "world_notice_texture_styles world_notice_texture_styles",
        "WorldNoticeLevel": "world_notice_texture_styles",
        "WorldNoticeMeleeCrown": "world_notice_texture_styles",
        "WorldNoticeMeleeSkeet": "world_notice_texture_styles",
        "WorldNoticeRockSkeet": "world_rock_skeet_texture",
        "WorldNoticeSkeet": "world_notice_texture_styles",
        "WorldNoticeTankSlayer": "world_extra_notice_texture_styles",
        "WorldNoticeTongueCut": "world_notice_texture_styles",
    }
    for page, names in fields.items():
        for op in ("adjust+", "adjust-"):
            missing = Counter(names.split()) - changed["kMenuPage" + page, op]
            if missing:
                bad.append(f"{page} {op} missing selected adjustments: {missing}")
    return bad


def hud_choice_violations(run: Run, only: set[str] | None = None) -> list[str]:
    """Check actual painted rows before and after reversal, including the selected -/+ target."""
    checks = {
        "kMenuPageElimHud": {"统计模式": "elim_mode", "数字显示": "elim_num_style", "整体": "elim_scale"},
        "kMenuPageSpeed": {"整体": "speed_scale"},
        "kMenuPageFinaleHud": {"整体": "finalehud_scale"},
        "kMenuPageDirectorPhaseHud": {
            "显示模式": "director_phase_hud_mode", "整体": "director_phase_hud_scale", "字号": "director_phase_hud_font",
        },
        "kMenuPageWitchStartleHud": {"整体": "witch_startle_hud_scale", "字号": "witch_startle_hud_font"},
        "kMenuPageTankSpawnNotice": {"整体": "tanknoticehud_scale", "字号": "tanknoticehud_font"},
        "kMenuPageTankRockNotice": {
            "显示时长": "tank_rock_notice_ms", "整体": "tankrocknoticehud_scale", "字号": "tankrocknoticehud_font",
        },
        "kMenuPageSiPresenceHud": {"整体": "si_presence_hud_scale"},
        "kMenuPageBossPresenceHud": {"整体": "si_presence_hud_boss_scale"},
        "kMenuPageDamageSourceHud": {"来源范围": "damage_source_hud_mode", "整体": "damage_source_hud_scale"},
        "kMenuPageFriendlyFireHud": {"显示范围": "friendly_fire_hud_all", "整体": "friendly_fire_hud_scale"},
        "kMenuPageTankTargetHud": {"整体": "tank_target_hud_scale"},
        "kMenuPageSiAggroHud": {"整体": "si_aggro_hud_scale"},
        "kMenuPageWitchRageHud": {"整体": "witch_rage_hud_scale"},
        "kMenuPageBossDmgBoardHud": {"整体": "boss_dmg_board_hud_scale"},
        "kMenuPageIgniteHud": {"整体": "ignite_hud_scale"},
        "kMenuPageWitchHpHud": {"整体": "witch_hp_hud_scale"},
    }
    actions = {(r["page"], r["sub"], r["digit"], r["op"]): r for r in run.actions}
    bad = []
    for page, labels in checks.items():
        if only is not None and page not in only:
            continue
        for label, field in labels.items():
            matches = [(page, sub, digit) for sub in range(run.subs[page])
                       for digit, text in run.rows(page, sub).items() if text.startswith(label)]
            if len(matches) != 1:
                bad.append(f"{page} {label}: {matches}")
                continue
            key = matches[0]
            press = run.press[key]
            if press["choice"] != key[2] or press["changed"] or persisted(press) or press["marked"][1] != str(key[2]):
                bad.append(f"select {key}: {press}")
                continue
            for op in ("adjust+", "adjust-"):
                step = actions[key + (op,)]
                if field not in step["changed"] or not persisted(step):
                    bad.append(f"{op} {field}: {step}")
            clear = actions[key + ("deselect",)]
            if clear["choice"] or clear["marked"][1] or clear["changed"] or persisted(clear):
                bad.append(f"deselect {key}: {clear}")
    toggles = {
        "kMenuPageDirectorHud": {"显示导演压力 HUD": "custom_director_hud"},
        "kMenuPageWitchRageHud": {"游荡怒气细条": "witch_rage_hud_wander"},
        "kMenuPageBossPresenceHud": {
            "显示 Tank 数量": "si_presence_hud_boss_tank",
            "显示 Witch 数量": "si_presence_hud_boss_witch",
        },
        "kMenuPageUpgradeAmmoHud": {
            "显示高爆弹 / 燃烧弹 / 激光 HUD": "upgradeammo_hud",
            "显示高爆弹": "upgradeammo_hud_explosive",
            "显示燃烧弹": "upgradeammo_hud_incendiary",
            "显示激光瞄准器": "upgradeammo_hud_laser",
        },
        "kMenuPageTabBoard": {
            "显示主武器和弹药": "tab_board_primary",
            "显示副武器": "tab_board_secondary",
        },
    }
    for page, labels in toggles.items():
        if only is not None and page not in only:
            continue
        for label, field in labels.items():
            matches = [run.press[page, sub, digit] for sub in range(run.subs[page])
                       for digit, text in run.rows(page, sub).items() if text.split("【")[0].strip() == label]
            if len(matches) != 1 or matches[0]["changed"] != [field] or matches[0]["saves"] != 1:
                bad.append(f"{page} {label}: expected one edit to {field}, got {matches}")
    return bad


def listen_menu_violations(run: Run) -> list[str]:
    page = "kMenuPageLocalListen"
    rows = [run.rows(page, i) for i in range(run.subs[page])]
    if [len(items) for items in rows] != [9, 9, 1]:
        return [f"unexpected listen subpages {rows}"]
    parents = [sub for sub, items in enumerate(rows) for text in items.values() if "智能按键宏" in text]
    back = run.press["kMenuPageMacros", 0, 0]
    if len(parents) != 1 or back["dest"] != [run.ids[page], parents[0]] or persisted(back):
        return [f"macro return {back} does not reach its painted parent {parents}"]
    return []


def layout_violations(run: Run) -> list[str]:
    bad = []
    for (page, sub) in run.paint:
        digits = sorted(run.rows(page, sub))
        if digits != list(range(1, len(digits) + 1)):
            bad.append(f"digits not contiguous {page} {sub} {digits}")
    return bad


def arrow_violations(run: Run) -> list[str]:
    """Left/Right page a multi-page menu and never edit a setting; movement belongs to the tick."""
    bad = []
    for r in run.actions:
        if r["op"] not in ("left", "right"):
            continue
        at, here = where(r), [run.ids[r["page"]], r["sub"]]
        if r["changed"] or persisted(r):
            bad.append(f"arrow edited or persisted {at}")
        if r["page"] == "kMenuPageFeedbackPicker":  # its arrows move inside the picker
            continue
        count = run.subs[r["page"]]
        turned = [here[0], (r["sub"] + (1 if r["op"] == "right" else -1)) % count]
        if r["dest"] != turned:
            bad.append(f"arrow paging {at} {r['dest']} expected {turned}")
    return bad


def preview_violations(records: list[dict], pages: list[dict]) -> list[str]:
    routes = menu_routes.load()
    bad = [] if len(records) == len(pages) else [f"previewed {len(records)} of {len(pages)} pages"]
    for r in records:
        declared = routes[r["page"]].preview
        if not r["own"] or (declared in ("true", "false") and r["open"] != (declared == "true")):
            bad.append(f"preview differs from the route {r['page']} {r}")
        if r["parked"] or r["closed"]:
            bad.append(f"preview survives park or close {r['page']}")
        if r["saves"] or r["deferred"] or r["changed"]:
            bad.append(f"preview changed settings {r['page']} {r}")
    assert any(r["open"] for r in records), "no page previews"
    return bad


def catalog_entries(root: Path) -> list[tuple[str, int, int, int]]:
    entries = []
    for line in (root / CATALOG).read_text(encoding="utf-8-sig").splitlines():
        match = re.match(r'\s*\{L"((?:[^"\\]|\\.)*)".*\{(\d+), (\d+), (\d+)\}', line)
        if match:
            entries.append((match[1], int(match[2]), int(match[3]), int(match[4])))
    return entries


def search_violations(run: Run, root: Path, only: set[str] | None = None) -> tuple[list[str], int]:
    pages = {v: k for k, v in run.ids.items()}
    bad, checked = [], 0
    for label, page, sub, row in catalog_entries(root):
        if not row or (only is not None and pages[page] not in only):
            continue
        checked += 1
        painted = run.rows(pages[page], sub).get(row, "")
        if label.split(" / ")[-1].split(" ")[0] not in painted:
            bad.append(f"search '{label}' -> {pages[page]} {sub} row {row}, painted '{painted}'")
    return bad, checked


def numpad_violations(number_row: Run, numpad: Run) -> list[str]:
    fields = ("changed", "dest", "saves", "deferred", "cmds", "choice", "visible", "marked")
    return [f"numpad differs {where(r)} {[f for f in fields if r[f] != number_row.press[key][f]]}"
            for key, r in numpad.press.items() if any(r[f] != number_row.press[key][f] for f in fields)]


def effects(run: Run) -> dict:
    """page -> visible label -> what pressing its digit does (independent of position)."""
    out = defaultdict(lambda: defaultdict(list))
    positions = defaultdict(list)
    for page, sub in run.paint:
        for digit, text in run.rows(page, sub).items():
            r = run.press[(page, sub, digit)]
            label = re.sub(r"[-0-9.]+", "", re.split(r"【|\[|  ", text)[0]).strip(" <>:")
            destination = r["dest"][0] if r["dest"][0] != run.ids[page] else "same"
            out[page][label].append(repr((destination, r["changed"], r["cmds"], r["saves"], r["deferred"])))
            positions[(page, label)].append((sub, digit))
    for labels in out.values():
        for values in labels.values():
            values.sort()
    return {"effects": out, "positions": positions}


def reorder_violations(before: Run, after: Run) -> tuple[list[str], int]:
    a, b = effects(before), effects(after)
    bad = []
    for page, labels in a["effects"].items():
        other = b["effects"].get(page, {})
        for label in set(labels) | set(other):
            if labels.get(label) != other.get(label):
                bad.append(f"reorder changed {page} '{label}': {labels.get(label)} -> {other.get(label)}")
    moved = sum(a["positions"][k] != b["positions"].get(k) for k in a["positions"])
    return bad, moved


def require(violations: list[str], what: str) -> None:
    assert not violations, f"{what}: {len(violations)} violations\n" + "\n".join(violations[:25])


class Tree:
    """A source tree (the checkout or a mutated mirror) linked with the driver."""

    def __init__(self, work: Path, name: str, root: Path = ROOT, *, built_core=False, reuse="app"):
        self.root = root
        baseline = work / reuse if name != "app" else None
        exe = (menu_app.link_built_core(work / name, DRIVER) if built_core else
               menu_app.build(work / name, DRIVER, root, baseline=baseline))
        self.app = MenuApp(exe, work / f"{name}-run")
        self.pages = self.app.pages()

    def run(self, mode: str = "clean", state: str = "-", only: set[str] | None = None) -> Run:
        # A loaded state can change a dynamic page count; only reachable subpages exist.
        listed = self.pages if state == "-" else self.app.pages(state)
        pages = [p for p in listed if only is None or p["page"] in only]
        return Run(self.app.scenarios(mode, state, pages), listed)


def mirrored(work: Path, name: str, edits: list[tuple[str, str, str]]) -> Path:
    root = menu_reorder.mirror(work / f"{name}-src")
    for relative, old, new in edits:
        path = root / relative
        raw = path.read_bytes()
        text = raw.decode("utf-8-sig").replace("\r\n", "\n")
        assert text.count(old) >= 1, (name, relative, old)
        path.write_text(text.replace(old, new, 1), encoding="utf-8-sig")
    return root


CORE = "src/skeeto/core/"
PAGES = CORE + "menu/pages/"


def negative_controls(work: Path, app: Tree) -> None:
    """Each broken copy must be rejected by the check that guards that contract."""
    scale = PAGES + "skeeto_client_convenience_menu.cpp"
    root = mirrored(work, "selection", [(scale, "persist = false;", "persist = true;")])
    bad = save_violations(Tree(work, "selection", root).run(only={"kMenuPageWModelScale"}))
    assert any("selection persisted" in line for line in bad), ("selection save not detected", bad)

    root = mirrored(work, "missing", [(PAGES + "skeeto_tps_aim_menu.cpp",
                                       "\tSaveSettings();\n", "")])
    bad = save_violations(Tree(work, "missing", root).run(only={"kMenuPageTpsAim"}))
    assert any("changed without persisting" in line for line in bad), ("missing save not detected", bad)

    # A painter that keeps a hard-coded digit no longer follows its table.
    platform = PAGES + "skeeto_platform_menu.cpp"
    painter = block((ROOT / platform).read_text(encoding="utf-8-sig"), r"^void BackItemsMenuPaint\(")
    pinned = painter.replace("MenuRenumberItem(", "(void)sizeof(", 1)
    assert pinned != painter, "back-item numbering fixture did not change any code"
    root = mirrored(work, "pinned", [(platform, painter, pinned)])
    menu_reorder.reverse_tables(root, ["kClientBackItemMenuItems"])
    menu_reorder.regenerate_catalog(root)
    broken = Tree(work, "pinned", root).run(only={"kMenuPageBackItems"})
    good = app.run(only={"kMenuPageBackItems"})
    bad, _ = reorder_violations(good, broken)
    assert bad, "a painter with fixed digits was not detected"

    # Two modules claiming one key.
    root = mirrored(work, "claim", [(CORE + "settings/skeeto_cf_feedback_settings.cpp",
                                     "\tif (strcmp(key, \"cf_feedback_layout\") != 0) return;",
                                     "\tif (!_stricmp(key, \"hud_nudge_step\")) g_cfFeedbackMode = atoi(value) % 3;\n"
                                     "\tif (strcmp(key, \"cf_feedback_layout\") != 0) return;")])
    bad = claim_violations(Tree(work, "claim", root).app.records("claims"))
    assert any("'hud_nudge_step'" in line and "cf_feedback" in line for line in bad), ("foreign parser not detected", bad)


def claim_violations(records: list[dict]) -> list[str]:
    return [f"key '{r['key']}' written by {r['owner']} is also accepted by {r['others']}"
            for r in records if r["others"]]


def check_exercise_page(tree: Tree, run: Run, toggle: int, count: int) -> None:
    page = "kMenuPageExerciseHud"
    assert run.subs[page] == 1 and set(run.rows(page, 0)) == {1, 2}
    assert run.press[(page, 0, 0)]["dest"][0] == run.ids["kMenuPageGameUi"]
    switch = run.press[(page, 0, toggle)]
    assert switch["changed"] == ["exercise_toggle"] and switch["saves"] == switch["file"] == 1, switch
    assert switch["repainted"], switch
    selection = run.press[(page, 0, count)]
    assert selection["choice"] == count and selection["marked"] == ["", str(count)], selection
    assert not selection["changed"] and not persisted(selection)
    edits = [r for r in run.actions if r["page"] == page and r["digit"] == count and r["op"] in ("adjust+", "adjust-")]
    assert len(edits) == 2
    for edit in edits:
        assert edit["changed"] == ["exercise_count"] and edit["saves"] == edit["file"] == 1, edit
        assert edit["repainted"], edit
    for language, labels in (("zh", {toggle: "练习开关", count: "练习数量"}),
                             ("en", {toggle: "Exercise switch", count: "Exercise count"})):
        hits = tree.app.records("page-search", "-", run.ids[page], language)
        assert len(hits) == 2 and {r["row"]: r["query"] for r in hits} == labels, hits
        for hit in hits:
            assert hit["opened"] and hit["back"] and hit["clean"] and hit["passive"], hit
            assert any(text.startswith(f"[{hit['row']}] {hit['query']} ") for text in hit["rows"]), hit


def extension_exercises(work: Path) -> None:
    """Three routine changes in a mirrored tree. Nothing here ships."""
    feature = PAGES + "skeeto_world_hud_menu.h"
    ids = CORE + "menu/shell/skeeto_menu_page_ids.inl"
    next_page = max(menu_page_ids().values()) + 1
    routes = CORE + "menu/shell/skeeto_menu_routes.inl"
    game_ui = PAGES + "skeeto_nativeui_menu.cpp"
    master = "SiHeadMarkMenuAction::ToggleMaster},"
    root = mirrored(work, "extend", [
        # 1. One extra row, placed second: one row definition with its text.
        (feature, "#pragma once", '#pragma once\n#include "shared/ui_ids/exercise.generated.h"'),
        (feature, master, master + "\n\t{UiId::ExerciseRow, L\"练习行\", UiId::ExerciseRowHint, L\"练习\", "
                                   "SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkTank},"),
        # 2. The new page has private rows and settings in a separate translation unit.
        (routes, '#include "menu/pages/skeeto_fastload_menu.h"',
         '#include "menu/pages/skeeto_exercise_hud_menu.h"\n#include "menu/pages/skeeto_fastload_menu.h"'),
        (routes, "SKEETO_MENU_ROUTE(kMenuPageMainMenuUi,",
         "SKEETO_MENU_ROUTE(kMenuPageExerciseHud, (kExerciseHudMenuItems), ExerciseHudMenuKey, ExerciseHudMenuAdjust, "
         "ExerciseHudMenuPages(), &MenuMovePx<ExerciseHudNudge>, true, true,\n"
         "\tExerciseHudMenuPaint(painter))\n"
         "SKEETO_MENU_ROUTE(kMenuPageMainMenuUi,"),
        (game_ui, '#include "menu/pages/skeeto_nativeui_menu.h"',
         '#include "menu/pages/skeeto_nativeui_menu.h"\n#include "shared/ui_ids/exercise.generated.h"'),
        (game_ui, "kMenuPageConsoleUi},\n",
         "kMenuPageConsoleUi},\n\t{UiId::ExerciseHudEntry, L\"[5] 练习 HUD 【进入设置】\", kMenuPageExerciseHud},\n"),
    ])
    with (root / ids).open("a", encoding="utf-8") as pages:
        pages.write(f"\nSKEETO_MENU_PAGE(kMenuPageExerciseHud, {next_page})\n")
    fixture = Path(__file__).parent / "data/menu_extension"
    for name in ("skeeto_exercise_hud_menu.h", "skeeto_exercise_hud_menu.cpp"):
        shutil.copyfile(fixture / name, root / PAGES / name)
    shutil.copyfile(fixture / "exercise.inc", root / CORE / "shared/ui_en/exercise.inc")
    subprocess.run([sys.executable, "-X", "utf8", str(root / "tools/generate_core_sources.py")], check=True)
    assert root / PAGES / "skeeto_exercise_hud_menu.cpp" in menu_app.sources(root)
    # The generator must also catch private tables omitted from discovery.
    declared = (root / routes).read_bytes()
    (root / routes).write_bytes(declared.replace(b"(kExerciseHudMenuItems)", b"()"))
    missing = subprocess.run([sys.executable, "-X", "utf8", str(root / "tools/generate_menu_discovery.py")],
                             capture_output=True, text=True, encoding="utf-8")
    assert missing.returncode and "Register new numbered-menu tables: kExerciseHudMenuItems" in missing.stderr, missing
    (root / routes).write_bytes(declared)
    menu_reorder.regenerate_catalog(root)
    subprocess.run([sys.executable, "-X", "utf8", str(root / "tools/tests/test_menu_routes.py")], check=True)
    for name in ("skeeto_menu_route_dispatch.cpp", "skeeto_menu_paint_engine.cpp"):
        relative = CORE + "menu/shell/" + name
        assert (root / relative).read_bytes() == (ROOT / relative).read_bytes(), f"extension edited {name}"
    tree = Tree(work, "extend", root)
    run = tree.run(only={"kMenuPageSiHeadMark", "kMenuPageGameUi", "kMenuPageExerciseHud"})
    require(save_violations(run) + layout_violations(run), "extended layout")

    mark = "kMenuPageSiHeadMark"
    assert run.subs[mark] == 2, "eleven rows make two pages"
    assert len(run.rows(mark, 0)) == 9 and run.rows(mark, 1)[2].startswith("Tank"), run.rows(mark, 1)
    assert run.rows(mark, 0)[2].startswith("练习行"), run.rows(mark, 0)
    assert run.press[(mark, 0, 2)]["changed"] == run.press[(mark, 1, 2)]["changed"] != [], "row 2 runs its own action"
    assert run.press[(mark, 0, 4)]["changed"] != run.press[(mark, 0, 2)]["changed"]
    assert run.press[(mark, 1, 0)]["dest"][0] != run.ids[mark], "return leaves the page"
    assert ("练习行", run.ids[mark], 0, 2) in catalog_entries(root), "search follows the inserted row"
    assert ("Tank", run.ids[mark], 1, 2) in catalog_entries(root), "search follows the moved row"

    page = "kMenuPageExerciseHud"
    assert run.press[("kMenuPageGameUi", 0, 5)]["dest"] == [run.ids[page], 0], "parent link opens the page"
    check_exercise_page(tree, run, toggle=1, count=2)
    for vk, shift, expected in (("right", "0", "1,0"), ("down", "1", None)):
        out = tree.app.records("move", "-", page, vk, shift)[0]
        assert out["saves"] == 0 and out["deferred"] == 1, ("movement defers one save", out)
        if expected:
            assert any(expected in text for text in out["rows"]), ("one global step", out)
        else:
            assert any(re.search(r" 0,(?:[2-9]|\d\d)\b", text) for text in out["rows"]), ("Shift moves further", out)

    # 3. The same values edited through the menu have one owner and round-trip.
    fields = tree.app.records("fields")[0]
    assert fields["defaults"] == ["exercise_toggle=0", "exercise_count=3", "exercise_x=0", "exercise_y=0"], fields
    assert fields["clamped"] == ["exercise_toggle=1", "exercise_count=9", "exercise_x=0", "exercise_y=0"], fields
    assert fields["reloaded"] == fields["clamped"] and fields["missing"] == fields["defaults"], fields

    menu_reorder.reverse_tables(root, ["kExerciseHudMenuItems"])
    menu_reorder.regenerate_catalog(root)
    reversed_tree = Tree(work, "extend-reversed", root, reuse="extend")
    reversed_run = reversed_tree.run(only={page})
    require(save_violations(reversed_run) + layout_violations(reversed_run), "reordered private page")
    check_exercise_page(reversed_tree, reversed_run, toggle=2, count=1)


def measured(run: Run) -> str:
    return (f"{len(run.actions)} actions, {sum(r['saves'] for r in run.actions)} immediate saves, "
            f"{sum(r['deferred'] for r in run.actions)} deferred")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--smoke", action="store_true",
                        help="Link a fresh MSBuild core and exercise representative menus, previews and navigation.")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="skm-", ignore_cleanup_errors=True) as temp:
        work = Path(temp)
        app = Tree(work, "app", built_core=args.smoke)
        # Exercise paging, toggles, numeric choices and dynamic HUD rows. Each
        # sampled key still starts in its own process with fresh settings.
        sample = {"kMenuPageRoot", "kMenuPageElimHud", "kMenuPageSpeed", "kMenuPageTankRockNotice",
                  "kMenuPageUpgradeAmmoHud", "kMenuPageTabBoard", "kMenuPageLocalListen", "kMenuPageMacros"}
        only = sample if args.smoke else None
        default = app.run(only=only)
        assert {page for page, _ in default.paint} == (only or set(default.ids)), "missing menu pages"
        require(save_violations(default) + layout_violations(default) + arrow_violations(default), "default settings")
        require(listen_menu_violations(default), "local menu")
        require(hud_choice_violations(default, only), "HUD choices")
        bad, searched = search_violations(default, ROOT, only)
        require(bad, "search rows")
        assert searched, "no search rows exercised"

        previews = app.app.records("preview")
        require(preview_violations(previews, app.pages), "layout preview")

        rows = app.app.records("remediate")
        remediate = {row["op"]: row for row in rows}
        search = remediate["search"]
        require([] if search["guns"] and search["catEnter"] == -1 and search["catGuns"] == 2
                and search["openSame"] and search["savesOpen"] == 0 and search["pageBack"] == default.ids["kMenuPageSearch"]
                and search["queryKept"] and search["catAgain"] == -1 and search["againSame"] and search["savesAgain"] == 0
                else [f"search re-entry {search}"], "search re-entry")
        require([] if remediate["toggle"]["saves"] == 1 and remediate["toggle"]["changed"] else [f"deliberate toggle {remediate['toggle']}"],
                "deliberate filter toggle")
        reopen = remediate["reopen"]
        require([] if reopen["opened"] and reopen["cat"] == -1 and reopen["same"] and reopen["saves"] == 1
                else [f"search reopen {reopen}"], "search reopen")
        cats = [row for row in rows if row["op"] == "category"]
        require([] if len(cats) == 5 and all(row["found"] and row["enter"] == -1 and row["opened"] == row["row"] - 1
                                            and row["againEnter"] == -1 and row["again"] == row["row"] - 1 and row["same"]
                                            for row in cats)
                else [f"category re-entry {cats}"], "category re-entry")
        detail = remediate["detail"]
        require([] if detail["pages"] > 1 and detail["cat"] == 2 and detail["changed"] and detail["again"] == -1 and detail["same"]
                else [f"detail subpage {detail}"], "later detail subpage")
        require([] if remediate["second"]["found"] and remediate["second"]["cat"] == -1 else [f"second query {remediate['second']}"],
                "second search query")
        language = remediate["language"]
        require([] if language["en"] and language["zh"] and language["tab"] and language["tabPage"] == 82
                and language["chapter"] and language["chapterPage"] == 83 else [f"language {language}"],
                "bilingual search")
        require([] if remediate["style"]["tab"] and not remediate["style"]["chap"] else [f"shared style {remediate['style']}"],
                "TAB style leaves chapter style unchanged")
        parent = remediate["parent"]
        require([] if parent["page"] == default.ids["kMenuPageSupplyScanFilter"] and parent["enter"] == -1
                and parent["opened"] == 2 and parent["back"] == -1 and parent["backPage"] == default.ids["kMenuPageSupplyScanFilter"]
                else [f"parent filter {parent}"], "normal parent filter")
        radar = remediate["radar"]
        require([] if radar["sel"] == 1 and radar["child"] == default.ids["kMenuPageSupplyRadarItems"]
                and radar["back"] == default.ids["kMenuPageSupplyRadar"] and radar["restored"] == radar["sel"]
                else [f"radar return {radar}"], "radar selection return")
        focus = remediate["focus"]
        require([] if focus["x1"] != focus["x0"] and focus["resume"] == focus["x1"] and focus["repress"] != focus["resume"]
                else [f"focus hold {focus}"], "focus hold")
        require([] if remediate["park"]["before"] == remediate["park"]["resume"] else [f"park {remediate['park']}"],
                "parked hold")
        require([] if remediate["opposed"]["held"] == remediate["opposed"]["after"] else [f"opposed {remediate['opposed']}"],
                "opposed arrows")
        require([] if remediate["reopenmove"]["before"] == remediate["reopenmove"]["after"] else [f"reopen move {remediate['reopenmove']}"],
                "reopen hold")
        require([] if remediate["switch"]["before"] == remediate["switch"]["after"] else [f"page switch {remediate['switch']}"],
                "movable page switch")
        require([] if remediate["worker"]["before"] == remediate["worker"]["after"] else [f"worker {remediate['worker']}"],
                "worker movement")
        require([] if remediate["master"]["before"] == remediate["master"]["after"] and not remediate["master"]["visible"]
                else [f"master off {remediate['master']}"], "master off")
        elim = remediate["elim"]
        require([] if elim["held"] == elim["start"] and elim["sub"] != 0 and elim["editing"] and elim["moved"] != elim["held"]
                and elim["editSub"] == 1 and not elim["editOff"]
                else [f"elim edit {elim}"], "kill stats position edit")
        require([] if remediate["safemusic"]["saves"] == 0 and remediate["safemusic"]["volume"] == 0
                else [f"safe music {remediate['safemusic']}"], "safe music digits")
        presence = remediate["presence"]
        require([] if presence["open"] and presence["selected"] and presence["back"]
                and presence["common"] == ["si_presence_hud_common"] and presence["scale"] == ["si_presence_hud_scale"]
                else [str(presence)], "infected counts menu")
        panel = remediate["panel"]
        require([f"{flag} {panel}" for flag, value in panel.items() if flag != "op" and not value],
                "menu panel movement")
        support = remediate["support"]
        require([f"{flag} {support}" for flag, value in support.items() if flag != "op" and not value],
                "support shortcuts, passive navigation and return")
        paint = remediate["paint"]
        require([] if paint["open"] and not paint["preview"] and not paint["parked"] and not paint["closed"]
                else [f"menu paint {paint}"], "menu-only paint demand")

        if args.smoke:
            print(f"PASS menu smoke: {len(sample)} sampled pages, {len(default.paint)} subpages, {len(previews)} previews, "
                  f"{measured(default)}, {searched} search rows")
            return

        classic = work / "classic.ini"
        classic.write_text("tab_board_style_theme=0\nchapter_stats_style_theme=0\n", encoding="utf-8")
        panels = {"kMenuPageTabBoardStyle", "kMenuPageChapStatsStyle"}
        require(menu_choice_violations(default, app.run(state=str(classic), only=panels)), "menu choices")
        counts = Counter(len(default.rows(*key)) for key in default.paint)
        assert {0, 1, 9} <= set(counts), ("empty, single and full pages are all present", counts)
        assert any(app_page["subs"] >= 2 and len(default.rows(app_page["page"], 0)) == 9
                   and len(default.rows(app_page["page"], 1)) == 9 for app_page in app.pages), "an 18-row family"
        require(numpad_violations(default, app.run("numpad")), "numpad")

        state = work / "walk.ini"
        state.write_text(app.app.call("walk"), encoding="utf-8")
        walked = app.run(state=str(state))
        require(save_violations(walked) + layout_violations(walked) + arrow_violations(walked), "walked settings")

        pending = app.run("outstanding")
        require(save_violations(pending, outstanding=True), "immediate save with a delayed edit pending")

        root = menu_reorder.mirror(work / "reorder-src")
        menu_reorder.reverse_tables(root, menu_reorder.table_names(root) + ADAPTER_TABLES)
        menu_reorder.regenerate_catalog(root)
        reverse = Tree(work, "reorder", root)
        reordered = reverse.run()
        bad, moved = reorder_violations(default, reordered)
        require(bad + save_violations(reordered) + layout_violations(reordered), "reversed row tables")
        require(menu_choice_violations(reordered, reverse.run(state=str(classic), only=panels)), "menu choices after reorder")
        require(listen_menu_violations(reordered), "local menu after reorder")
        require(hud_choice_violations(reordered), "HUD choices after reorder")
        require(search_violations(reordered, root)[0], "search rows after reorder")
        assert moved > 300, ("the fixture must really move rows", moved)

        claims = app.app.records("claims")
        require(claim_violations(claims), "settings key claimed by a second parser")

        negative_controls(work, app)
        extension_exercises(work)
        print(f"PASS menu behavior: {len(app.pages)} pages, {len(default.paint)} painted subpages, "
              f"row counts {dict(sorted(counts.items()))}")
        print(f"  default: {measured(default)}; walked: {measured(walked)}; pending edit: {measured(pending)}")
        print(f"  search rows checked {searched}; rows moved by reorder {moved}; keys and case or range variants probed {len(claims)}")


if __name__ == "__main__":
    main()
