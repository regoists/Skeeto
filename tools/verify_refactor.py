"""Repeatable offline checks for the Skeeto core and module boundaries."""

import argparse
from concurrent.futures import ThreadPoolExecutor
from time import monotonic
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[1]

PACKAGE = Path("packages/Skeeto-dev")
MANIFEST = PACKAGE / "Skeeto/Manifest.json"
BINARIES = {
    "core": ("skeeto.dll", Path("runtime/dll/skeeto.dll")),
    "proxy": ("bin/wininet.dll", Path("runtime/bootstrap/wininet.dll")),
}
CHECKS = {
    "payload": (),
    "memory": ("check_memory_probes.py",),
    "catalog": ("generate_menu_discovery.py", "--check"),
    "menu": ("test_menu_registry.py",),
    "ui-text": ("check_ui_text.py",),
    "menu-discovery": ("test_menu_discovery.py",),
    "menu-navigation": ("test_menu_discovery_navigation.py",),
    "menu-routes": ("test_menu_routes.py",),
    "menu-behavior": ("test_menu_behavior.py",),
    "menu-page-actions": ("test_menu_page_actions.py",),
    "menu-text": ("test_menu_text.py",),
    "ui-reload": ("test_ui_reload.py",),
    "menu-navigation-owner": ("test_menu_navigation_owner.py",),
    "startup": ("test_core_failure_paths.py",),
    "threads": ("test_client_thread_shutdown.py",),
    "menu-handoff": ("test_menu_handoff.py",),
    "hud": ("test_p0_hud_lifecycle.py",),
    "mainui": ("test_mainui_release_regressions.py",),
    "escui": ("test_escui.py",),
    "nativeui": ("test_nativeui_config.py",),
    "viewmodel": ("test_viewmodel_menu.py",),
    "throw-preview": ("test_throw_preview.py",),
    "throw-notice": ("test_throw_notice.py",),
    "radar-menu": ("test_supply_radar_integration.py",),
}

# Keep the default comparison matrix usable on revisions predating the newer
# fixtures. Any check can still be explicitly selected with --check.
REFERENCE_CHECKS = tuple(CHECKS)
CHECKS.update({
    "menu-smoke": ("test_menu_behavior.py", "--smoke"),
    "hud-settings": ("test_hud_settings_roundtrip.py",),
    "elim-persistence": ("test_elim_persistence.py",),
    "settings-ownership": ("test_settings_ownership.py",),
    "settings-bytes": ("test_settings_bytes.py",),
    "memory-hud": ("test_memory_hud.py",),
    "netvar-resolution": ("test_netvar_resolution.py",),
    "memread": ("run_native_fixture.py", "memread"),
    "entity-access": ("test_entity_access.py",),
    "game-window": ("test_game_window.py",),
    "inline-edit": ("test_inline_edit.py",),
    "mainui-services": ("run_native_fixture.py", "mainui_services"),
    "mainui-preferences": ("test_mainui_preferences.py", "--preferences-only"),
    "mainui-editor": ("test_mainui_editor.py",),
    "overlay-hud": ("test_overlay_ammo_geometry.py",),
    "crosshair": ("test_xhair_style_catalog.py",),
    "viewmodel-io": ("test_viewmodel_io.py",),
    "viewmodel-profile": ("test_viewmodel_pose.py",),
    "core-sources": ("generate_core_sources.py", "--check"),
    "source-registration": ("test_core_registration.py",),
    "sequence-activity": ("test_sequence_activity.py",),
})


# Discovery checks both generated files from the same rows it tests.
CURRENT_CHECKS = tuple(name for name in CHECKS if name not in ("menu-behavior", "catalog"))
CHECKS.update({
    "structure": ("check_structure.py",),
    "project-skills": ("test_project_skills.py",),
    "dependencies": ("check_core_dependencies.py", "--check"),
    "compiled-ownership": ("test_compiled_ownership.py",),
    "dependency-paths": ("test_core_dependencies.py",),
    "fast-load-menu": ("test_fast_load_menu.py",),
    "local-transition-wait": ("test_local_transition_wait.py",),
    "hold-semi": ("test_hold_semi_mount.py",),
    "idle-recovery": ("test_idle_recovery.py",),
    "engine-dispatch": ("test_engine_dispatch.py",),
    "crash-report": ("run_native_fixture.py", "crash_report"),
    "launch-options": ("test_launch_options.py",),
    "engine-view": ("test_local_eye_pos.py",),
    "match-rules": ("run_native_fixture.py", "match_rules"),
    "client-channel": ("test_listen_netchan.py",),
    "listen-slots": ("test_listen_slots.py",),
    "local-melee-timing": ("test_local_melee_timing.py",),
    "listen-smoker-gate": ("test_listen_smoker_gate.py",),
    "mainui-battle-events": ("test_mainui_battle_events.py",),
    "sound-volume-menu": ("test_sound_volume_menu.py",),
    "silent-si": ("test_silent_si.py",),
    "philosophy-page": ("test_philosophy_page.py",),
    "support-postcard": ("test_support_postcard.py",),
    "feedback-dispatch": ("test_feedback_dispatch.py",),
    "checkpoint-targets": ("test_checkpoint_targets.py",),
    "feedback-sources": ("test_feedback_sources.py",),
    "feedback-menu": ("test_hit_feedback_menu.py",),
    "feedback-workshop": ("test_feedback_workshop_recovery.py",),
    "cf-feedback": ("test_cf_feedback.py",),
    "cf-feedback-switch": ("test_cf_feedback_switch.py",),
    "throw-voice": ("test_throw_voice.py",),
    "tab-avatar": ("test_tab_avatar.py",),
    "tab-roster": ("test_tab_roster.py",),
    "tab-input": ("test_tab_input.py",),
    "tab-board": ("test_tab_board_paint.py",),
    "chapter-pages": ("test_chapstats_pages.py",),
    "panel-themes": ("test_panel_themes.py",),
    "custom-hud-menu": ("test_custom_hud_menu.py",),
    "world-lifecycle": ("test_client_world_lifecycle.py",),
    "server-session": ("test_server_session.py",),
    "test-harness": ("test_skeeto_test_harness.py",),
    "test-mutations": ("test_harness_mutations.py",),
    "feature-owner-settings": ("test_feature_owner_settings.py",),
    "elim-checkpoint": ("test_elim_checkpoint.py",),
    "damage-routing": ("test_damage_event_routing.py",),
    "player-death-dispatch": ("test_player_death_dispatch.py",),
    "jockey-height": ("test_jockey_airshot_height.py",),
    "cfg-override": ("test_cfg_override.py",),
    "settings-save-schedule": ("test_settings_save_schedule.py",),
    "scene-view": ("test_scene_view.py",),
    "explosion-flash": ("test_explosion_flash.py",),
    "weapon-capacity": ("test_weapon_capacity.py",),
    "hud-suites": ("test_hud_suites.py",),
    "hud-suite-draws": ("test_hud_suite_draws.py",),
    "hud-suite-progress": ("test_hud_suite_draws.py", "--progress-only"),
    "team-hud-icons": ("test_team_hud_icons.py",),
    "owned-hud-fonts": ("test_owned_hud_fonts.py",),
    "director-hud-portrait": ("test_director_hud_portrait.py",),
    "tank-rock-path": ("test_tank_rock_path.py",),
    "infected-portraits": ("test_infected_portraits.py",),
    "bot-names": ("test_bot_names.py",),
    "corpse-limit": ("test_corpse_limit.py",),
    "dissolve-events": ("test_dissolve_events.py",),
    "dissolve-queue": ("test_dissolve_queue.py",),
    "killfeed-players": ("test_killfeed_players.py",),
    "rescue-notice": ("run_native_fixture.py", "rescue_notice"),
    "world-notice-style": ("test_world_notice_style.py",),
    "hud-finish": ("test_hud_finish.py",),
    "mate-alert-card": ("test_mate_alert_card.py",),
    "instrument-hud-skin": ("test_instrument_hud_skin.py",),
    "interaction-hud-skin": ("test_interaction_hud_skin.py",),
    "killstreak-hud-skin": ("test_killstreak_hud_skin.py",),
    "shove-hud-skin": ("test_shove_hud_skin.py",),
    "shove-hud-art": ("test_shove_hud_art.py",),
    "status-hud-layout": ("test_status_hud_layout.py",),
    "tps-aim": ("test_tps_aim.py",),
    "client-mode": ("test_client_mode_layout.py",),
    "freecam-input": ("test_freecam_input.py",),
    "bus-regressions": ("test_bus_audit_regressions.py",),
    "clientux-regressions": ("test_clientux_audit_fixes.py",),
    "scan-state": ("test_scan_state.py",),
    "local-play": ("test_local_play.py",),
    "visual-controls": ("test_visual_controls.py",),
    "damage-numbers": ("test_damage_number_tiers.py",),
    "finale-rescue": ("test_finale_rescue_hud.py",),
    "hud-regressions": ("test_hud_audit_regressions.py",),
    "fpb-profiles": ("test_fpb_profiles.py",),
    "wmodel-scale": ("test_wmodel_scale.py",),
    "menu-binding": ("test_menu_binding_ownership.py",),
    "command-registration": ("test_console_command_registration.py",),
    "macros": ("run_native_fixture.py", "macros"),
    "independent-dispatch": ("test_independent_dispatch.py",),
    "blood-splat-boundary": ("test_blood_splat_boundary.py",),
    "team-roster-view": ("test_team_roster_view.py",),
    "survivor-gear": ("test_survivor_gear.py",),
    "item-hud": ("test_item_hud.py",),
    "ammo-hud": ("test_ammo_follow_active.py",),
    "hud-move-save": ("test_hud_move_save.py",),
    "settings-save-failures": ("test_settings_save_failures.py",),
    "settings-writer": ("test_settings_writer.py",),
    "runtime-soak": ("test_runtime_soak.py",),
    "minimap-roster": ("test_minimap_toggle_idle_roster.py",),
    "radar-runtime": ("run_native_fixture.py", "supply_radar_runtime"),
    "enemy-scan": ("run_native_fixture.py", "enemy_scan"),
})


PREFLIGHT = ("core-sources", "menu-discovery", "dependencies", "project-skills", "structure")
PROFILES = {
    "preflight": PREFLIGHT,
    "quick": ("core-sources", "structure", "dependencies", "menu", "ui-text", "settings-ownership"),
    "feedback": ("catalog", "menu", "feedback-dispatch", "checkpoint-targets", "feedback-sources", "feedback-menu", "feedback-workshop",
                 "cf-feedback", "cf-feedback-switch", "throw-voice", "crosshair", "damage-routing",
                 "player-death-dispatch", "jockey-height"),
    "panels": ("panel-themes", "tab-board", "tab-input", "tab-roster", "tab-avatar", "chapter-pages"),
    "hud": ("menu", "custom-hud-menu", "hud-settings", "item-hud", "ammo-hud", "tab-avatar", "world-lifecycle", "team-hud-icons", "owned-hud-fonts", "scene-view", "explosion-flash", "weapon-capacity", "hud-suites", "hud-suite-draws", "director-hud-portrait", "tank-rock-path", "infected-portraits", "killfeed-players", "rescue-notice", "world-notice-style", "mate-alert-card", "hud-finish", "instrument-hud-skin", "interaction-hud-skin", "killstreak-hud-skin", "shove-hud-skin", "shove-hud-art", "status-hud-layout"),
    "windows-ci": CURRENT_CHECKS + (
        "project-skills", "structure", "dependencies", "compiled-ownership", "dependency-paths", "fast-load-menu", "local-transition-wait", "listen-slots", "client-channel", "match-rules", "engine-dispatch", "crash-report", "launch-options", "engine-view", "idle-recovery", "hold-semi", "local-melee-timing", "listen-smoker-gate", "tps-aim", "client-mode", "freecam-input",
        "mainui-battle-events", "sound-volume-menu", "silent-si", "feedback-dispatch", "checkpoint-targets", "feedback-sources", "feedback-menu", "feedback-workshop", "cf-feedback", "cf-feedback-switch",
        "throw-voice", "tab-avatar", "custom-hud-menu", "world-lifecycle", "server-session",
        "feature-owner-settings", "elim-checkpoint", "damage-routing", "player-death-dispatch",
        "jockey-height", "bot-names", "corpse-limit", "dissolve-events", "dissolve-queue",
        "cfg-override", "settings-save-schedule", "team-hud-icons", "owned-hud-fonts", "scene-view", "explosion-flash", "weapon-capacity", "hud-suites", "hud-suite-progress", "director-hud-portrait", "tank-rock-path", "infected-portraits", "killfeed-players", "rescue-notice", "world-notice-style", "mate-alert-card", "hud-finish", "instrument-hud-skin", "interaction-hud-skin", "killstreak-hud-skin", "shove-hud-skin", "shove-hud-art", "status-hud-layout",
        "bus-regressions", "clientux-regressions", "scan-state", "local-play", "visual-controls", "damage-numbers", "finale-rescue", "hud-regressions", "fpb-profiles", "wmodel-scale", "menu-binding", "command-registration",
        "independent-dispatch", "hud-move-save", "minimap-roster", "radar-runtime", "enemy-scan", "settings-save-failures", "settings-writer", "macros",
        "blood-splat-boundary", "team-roster-view", "survivor-gear", "item-hud", "ammo-hud",
    ),
}

# Only these checks load the DLL, link MSBuild objects or inspect the package.
BUILT = ("payload", "startup", "menu-smoke", "settings-bytes", "compiled-ownership")
PROFILES["post-build"] = tuple(name for name in PROFILES["windows-ci"] if name not in PREFLIGHT)
PROFILES["fixtures"] = tuple(name for name in PROFILES["post-build"] if name not in BUILT)
PROFILES["built"] = BUILT

def binary_hashes(manifest_text):
    entries = json.loads(manifest_text)["files"]
    hashes = {}
    for role, (relative, _) in BINARIES.items():
        matching = [entry for entry in entries if entry["role"] == role]
        if len(matching) != 1 or matching[0]["relative"].replace("\\", "/") != relative:
            raise ValueError(f"manifest must contain one {role} entry at {relative}")
        digest = matching[0]["hash"].lower()
        if len(digest) != 64 or any(c not in "0123456789abcdef" for c in digest):
            raise ValueError(f"invalid SHA-256 for {relative}")
        hashes[role] = digest
    return hashes


def verify_file(path, expected):
    actual = hashlib.sha256(path.read_bytes()).hexdigest()
    if actual != expected:
        raise ValueError(f"{path}: expected {expected}, got {actual}")


def verify_payload(root):
    try:
        hashes = binary_hashes((root / MANIFEST).read_text(encoding="utf-8-sig"))
        for role, (relative, runtime) in BINARIES.items():
            verify_file(root / runtime, hashes[role])
            verify_file(root / PACKAGE / relative, hashes[role])
            print(f"  {relative} SHA-256 {hashes[role]}", flush=True)
    except (OSError, KeyError, TypeError, ValueError, AttributeError) as error:
        print(f"FAIL payload: {error}", flush=True)
        return False
    print("PASS payload", flush=True)
    return True


def verify_installed(game_root, expected_ref):
    try:
        if expected_ref:
            revision = subprocess.check_output(
                ["git", "rev-parse", "--verify", "--end-of-options", f"{expected_ref}^{{commit}}"],
                cwd=ROOT, text=True,
            ).strip()
            manifest = subprocess.check_output(
                ["git", "show", f"{revision}:{MANIFEST.as_posix()}"], cwd=ROOT,
            ).decode("utf-8-sig")
        else:
            manifest = (ROOT / MANIFEST).read_text(encoding="utf-8-sig")
        hashes = binary_hashes(manifest)
    except (OSError, KeyError, TypeError, ValueError, AttributeError, subprocess.CalledProcessError) as error:
        print(f"FAIL installed manifest: {error}", flush=True)
        return False
    matched = True
    for role, (relative, _) in BINARIES.items():
        try:
            verify_file(game_root / relative, hashes[role])
        except (OSError, ValueError) as error:
            print(f"FAIL installed {relative}: {error}", flush=True)
            matched = False
        else:
            print(f"PASS installed {relative} SHA-256 {hashes[role]}", flush=True)
    return matched


def run_check(label, command, root, env=None):
    start = monotonic()
    result = subprocess.run(
        command, cwd=root, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        encoding="utf-8", errors="replace", check=False,
    )
    status = f"FAIL ({result.returncode})" if result.returncode else "PASS"
    print(f"{status} {label} ({monotonic() - start:.2f}s)", flush=True)
    if result.returncode and result.stdout:
        print(result.stdout.rstrip(), flush=True)
    return result.returncode == 0


def check_script(root, script):
    tools = root / "tools"
    fixture = tools / "tests" / script
    return fixture if fixture.is_file() else tools / script


def run_tests(root, checks, jobs=1):
    def run(name):
        if name == "payload":
            return verify_payload(root)
        script, *args = CHECKS[name]
        command = [sys.executable, "-X", "utf8", str(check_script(root, script)), *args]
        return run_check(name, command, root)

    # Only the exhaustive menu suite builds its own copy of the whole core.
    serial = [name for name in checks if name == "menu-behavior"]
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        outcomes = list(pool.map(run, (name for name in checks if name not in serial)))
    outcomes.extend(map(run, serial))
    passed = sum(outcomes)
    print(f"{passed}/{len(outcomes)} checks passed", flush=True)
    return passed == len(outcomes)


def verify_ref(ref, checks):
    sha = subprocess.check_output(
        ["git", "rev-parse", "--verify", "--end-of-options", f"{ref}^{{commit}}"],
        cwd=ROOT, text=True,
    ).strip()
    print(f"Revision {ref} ({sha})", flush=True)
    with tempfile.TemporaryDirectory(prefix="skeeto-verify-") as folder:
        staging = Path(folder)
        archive = staging / "source.zip"
        root = staging / "source"
        subprocess.run(
            ["git", "archive", "--format=zip", f"--output={archive}", sha],
            cwd=ROOT, check=True,
        )
        with zipfile.ZipFile(archive) as source:
            source.extractall(root)
        if "startup" in checks:
            # Give older DLLs the same temporary startup settings.
            tools = root / "tools"
            fixtures = tools / "tests"
            fixtures.mkdir(exist_ok=True)
            for script in (CHECKS["startup"][0], "_fixture_paths.py"):
                shutil.copyfile(ROOT / "tools" / "tests" / script, fixtures / script)
            target_support = tools / "test_support"
            target_support.mkdir(exist_ok=True)
            for module in ("__init__.py", "harness.py", "msvc.py"):
                shutil.copyfile(ROOT / "tools" / "test_support" / module, target_support / module)
        env = os.environ.copy()
        env["SKEETO_GAME_ROOT"] = str(staging / "no-game-deploy")
        if not run_check("MSVC x86 build", ["cmd", "/d", "/c", r"src\skeeto\build.bat"], root, env):
            return False
        return run_tests(root, checks)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--list", action="store_true", help="List check names and scripts.")
    parser.add_argument("--profile", choices=PROFILES, help="Select a named group for the current checkout.")
    parser.add_argument("--check", action="append", choices=CHECKS, help="Select one check. Repeat as needed.")
    parser.add_argument("--ref", action="append", help="Build and check an isolated Git revision. Repeat as needed.")
    parser.add_argument("--installed-root", type=Path, help="Compare both installed DLLs without modifying them.")
    parser.add_argument("--installed-ref", help="Expected manifest revision. Defaults to the current candidate manifest.")
    args = parser.parse_args()
    if args.installed_ref and not args.installed_root:
        parser.error("--installed-ref requires --installed-root")
    if args.ref and args.installed_root:
        parser.error("--ref builds isolated candidates; use --installed-ref for the installed DLLs")
    if args.ref and args.profile:
        parser.error("--profile is for the current checkout; use --check for historical refs")
    if args.list:
        for name, names in PROFILES.items():
            print(f"profile {name}: {', '.join(names)}")
        for name, command in CHECKS.items():
            detail = " ".join(command) if command else "runtime and development package SHA-256"
            defaults = ("current and --ref" if name in CURRENT_CHECKS and name in REFERENCE_CHECKS else
                        "--ref only" if name in REFERENCE_CHECKS else
                        "current only" if name in CURRENT_CHECKS else "explicit --check")
            print(f"{name}: {detail} [default: {defaults}]")
        return 0

    default_checks = REFERENCE_CHECKS if args.ref else CURRENT_CHECKS
    selected = PROFILES[args.profile] + tuple(args.check or ()) if args.profile else (args.check or default_checks)
    checks = list(dict.fromkeys(selected))
    for full, subset in (("menu-behavior", "menu-smoke"), ("hud-suite-draws", "hud-suite-progress"),
                         ("menu-discovery", "catalog")):
        if full in checks and subset in checks:
            checks.remove(subset)
    if args.ref:
        outcomes = [verify_ref(ref, checks) for ref in args.ref]
        return 0 if all(outcomes) else 1
    jobs = 3 if args.profile in ("windows-ci", "preflight", "post-build", "fixtures", "built", "quick") else 1
    offline_ok = run_tests(ROOT, checks, jobs)
    installed_ok = not args.installed_root or verify_installed(args.installed_root, args.installed_ref)
    return 0 if offline_ok and installed_ok else 1


if __name__ == "__main__":
    sys.exit(main())
