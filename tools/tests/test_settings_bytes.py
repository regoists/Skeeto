"""Byte-compare real LoadSettings/SaveSettings output with the committed golden.

The probe links the production core objects, so run src/skeeto/build.bat first.
Every scenario runs in its own temporary directory: the probe has no module
handle, so the settings path is relative to that directory.

After an intended change to saved bytes, rebuild, run with --write-golden and
review the golden diff. --source-root compares another checkout that was built.
"""
import _fixture_paths
import argparse
import difflib
import hashlib
import re
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import core_compile_paths
from test_support.harness import ROOT, built_core_objects, compile_cpp, write_cpp

GOLDEN = ROOT / "tools/tests/settings_bytes_golden.txt"
NAME = "skeeto_setting.ini"
PROBE = r'''
#include <Windows.h>
#include <cassert>
#include <cstring>
#include <thread>
#include "bus/skeeto_settings_session.h"
#include "settings/skeeto_settings_file_save.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_settings_writer.h"

static void CheckPublication(const char* path) {
    RequestDeferredSettingsSave(GetTickCount() + 60000u);
    PumpDeferredSettings();
    assert(DeferredSettingsSavePending());
    BeginSettingsSaveHold();
    SaveSettings();
    assert(EndSettingsSaveHold() && DeferredSettingsSavePending());

    // Paint publishes a snapshot. Only the worker may replace the file.
    SkeetoSettingsLoadLine("gun_feel_gain=41");
    RequestDeferredSettingsSave(GetTickCount());
    PumpDeferredSettings();
    assert(!DeferredSettingsSavePending());
    SkeetoSettingsLoadLine("gun_feel_gain=69");
    assert(CopyFileA(path, "queued.ini", TRUE));
    std::thread worker([&] { SettingsWriterPump(path); });
    worker.join();
    assert(CopyFileA(path, "committed.ini", TRUE));

    SaveSettings();
    SkeetoSettingsLoadLine("gun_feel_gain=77");
    SettingsWriterPump(path, true);
}

int main(int argc, char** argv) {
    const char* mode = argc > 1 ? argv[1] : "";
    char path[MAX_PATH]{};
    SettingsFilePath(path, sizeof(path));
    HANDLE locked = INVALID_HANDLE_VALUE;
    if (!strcmp(mode, "locked")) {
        locked = CreateFileA(path, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        assert(locked != INVALID_HANDLE_VALUE);
    }
    LoadSettings();
    if (!strcmp(mode, "startup")) return 0;
    if (!strcmp(mode, "publication")) {
        CheckPublication(path);
        return 0;
    }
    if (locked != INVALID_HANDLE_VALUE) {
        CloseHandle(locked);
        assert(SettingsSavesBlocked());
    } else if (argc > 1) {
        if (!strcmp(mode, "replace") && !CopyFileA("second.ini", path, FALSE)) return 2;
        LoadSettings();
    }
    SaveSettings();
    SettingsWriterPump(path, true);
    return 0;
}
'''

# Retired spellings and order-dependent migrations, each in isolation.
LEGACY = {
    "legacy-hud-suite": "hud_suite=2\nhud_suite_team=1\nhud_suite_weapon=1\nhud_suite_announcement=0\n",
    "legacy-memory": "l4n_usage_hud=1\nl4n_usage_hud_offset_x=81\nl4n_usage_hud_offset_x=57\n"
                     "l4n_usage_hud_style=4\nl4n_usage_hud_info=0\nl4n_usage_hud_texture=1\n",
    "legacy-memory-current-wins": "memory_hud_offset_x=19\nl4n_usage_hud_offset_x=81\n"
                                  "l4n_usage_hud_font=30\nmemory_hud_font=22\n",
    "legacy-ammo": "ammo_seg_on=1\nammo_seg_scale=80\nammo_arc_scale=90\n",
    "legacy-ammo-mode": "ammo_gfx_mode=2\nammo_seg_on=1\n",
    "legacy-overlay-anchor": "ammo_arc_overlay_ox=100\n",
    "current-overlay-anchor": "ammo_arc_overlay_ox=100\nammo_arc_overlay_side=1\n",
    "legacy-xhair-shared": "xhair_color=3\nxhair_size=120\nxhair_length=16\nxhair_dot=11\n",
    "legacy-xhair-vanilla": "xhair_tex_mat=vgui/gfx/vgui/crosshair\nxhair_tex_full=1\n",
    "legacy-hit": "hit_feedback=1\nci_style=2\nsi_style=0\nsi_streak_window=8\npt_disp_warm=1\n",
    "legacy-hit-mode-wins": "hit_mode=1\nhit_feedback=1\n",
    "legacy-hud-hide": "hud_hide=1\n",
    "legacy-hud-hide-parts": "hud_hide=1\nhud_hide_tips=0\n",
    "legacy-fast-load": "fast_load_async=1\n",
    "legacy-dissolve": "client_corpse_dissolve=1\nclient_no_corpse_ci=1\nclient_no_corpse_si=1\n",
    "legacy-kill-icons": "icon_style=2\nicon=1\n",
    "legacy-notes": "# user note\r\n\r\nplayer_note=keep\r\nxhair=1\r\n",
}

# Saved switches that must survive a load and save: scenario -> (input, line kept).
ROUNDTRIP = {
    "tab-theme": ("tab_board_style_theme=0\ntab_board_style_motion=0\n", "tab_board_style_theme=0"),
    "chapter-theme": ("chapter_stats_style_theme=3\nchapter_stats_style_motion=0\n", "chapter_stats_style_theme=3"),
    "suite-screen": ("hud_bloom_interaction=0\nhud_bloom_parts=0\n", "hud_bloom_interaction=0"),
    "suite-world": ("hud_rush_world_interaction=0\n", "hud_rush_world_interaction=0"),
    "personal-progress": ("interacthud_style=13\n", "interacthud_style=13"),
    "teammate-progress": ("world_action_progress_style=4\n", "world_action_progress_style=4"),
    "menu-sonar": ("ui_menu_theme=2\n", "ui_menu_theme=2"),
    "esc-frost": ("escmenu_theme=3\n", "escmenu_theme=3"),
    "reverse-compat-on": ("friendly_fire_reverse_compat=1\n", "friendly_fire_reverse_compat=1"),
    "reverse-compat-off": ("friendly_fire_reverse_compat=0\n", "friendly_fire_reverse_compat=0"),
}


def build_probe(source_root: Path, work: Path) -> Path:
    project = source_root / "src/skeeto"
    core = project / "core"
    vcxproj = (project / "Skeeto.Core.vcxproj").read_text(encoding="utf-8-sig")
    objects = built_core_objects(project)

    # Object order is static initialization order, which is the order of the saved file.
    units = [objects / (Path(item).stem + ".obj") for item in core_compile_paths(vcxproj)]
    if source_root != ROOT and not (core / "bus/skeeto_settings_session.h").exists():
        # Older --source-root baselines kept LoadSettings and SettingsFilePath private.
        source = PROBE.replace('#include "bus/skeeto_settings_session.h"', '#include "bus/skeeto_client_runtime.cpp"')
        units[units.index(objects / "skeeto_client_runtime.obj")] = write_cpp(work / "probe.cpp", source)
    else:
        units.append(write_cpp(work / "probe.cpp", PROBE))
    libs = re.search(r"<AdditionalDependencies>([^<%]+)", vcxproj)[1].strip(";").split(";")
    exe = work / "probe.exe"
    compile_cpp(units, exe, flags=("/O2", "/MT", "/EHsc", "/std:c++17", "/utf-8",
                                   "/DWIN32", "/D_CRT_SECURE_NO_WARNINGS"),
                includes=[core, project / "plugin_sdk/include"], libs=libs,
                link_flags=("/SUBSYSTEM:CONSOLE",), timeout=300)
    return exe


def run_probe(exe: Path, folder: Path, content: str | None, *args: str) -> bytes:
    """Run in folder; a second run on the same folder is a restart."""
    folder.mkdir(exist_ok=True)
    ini = folder / NAME
    if content is not None:
        ini.write_bytes(content.encode("utf-8"))
    result = subprocess.run([str(exe), *args], cwd=folder, capture_output=True, timeout=60)
    assert result.returncode == 0, f"{folder.name}: probe exit {result.returncode}"
    return ini.read_bytes()


def check_session(exe: Path, work: Path, default: bytes) -> None:
    # Startup creates or migrates synchronously, before the runtime worker ticks.
    assert run_probe(exe, work / "startup", None, "startup") == default
    folder = work / "migration"
    folder.mkdir()
    legacy = folder / "hstm_killfeed_settings.ini"
    legacy.write_bytes(b"gun_feel_gain=37\r\n")
    migrated = run_probe(exe, folder, None, "startup")
    assert b"gun_feel_gain=37" in migrated.splitlines()
    assert legacy.read_bytes() == b"gun_feel_gain=37\r\n"

    # Losing access at load blocks every later save, even after the lock is released.
    original = "# keep me\r\ngun_feel_gain=24\r\n"
    assert run_probe(exe, folder, original, "locked") == original.encode()
    assert not (folder / (NAME + ".tmp")).exists()

    folder = work / "publication"
    initial = "# keep me\r\n" + default.decode("utf-8")
    final = run_probe(exe, folder, initial, "publication")
    assert (folder / "queued.ini").read_bytes() == initial.encode()
    committed = (folder / "committed.ini").read_bytes().splitlines()
    assert b"# keep me" in committed and b"gun_feel_gain=41" in committed
    assert b"# keep me" in final.splitlines() and b"gun_feel_gain=69" in final.splitlines()


def scenarios(default_lines: list[str]):
    keys = list(dict.fromkeys(line.split("=", 1)[0] for line in default_lines if "=" in line))
    every = lambda value: "".join(f"{key}={value}\n" for key in keys)
    cases = {"no-file": None, "empty": "", "saved-defaults": "\r\n".join(default_lines) + "\r\n"}
    for name, value in (("zero", "0"), ("one", "1"), ("seven", "7"), ("huge", "999999"),
                        ("negative", "-999999"), ("text", "abc"), ("blank", ""),
                        ("tuple", "3,60,3,3,3,3,3,50"), ("path", "scope/test,100,1")):
        cases[name] = every(value)
    cases["duplicates-last-wins"] = every("1") + every("0")
    cases["duplicates-bad-last"] = every("5") + every("abc")
    cases["reverse-order"] = "".join(f"{key}=2\n" for key in reversed(keys))
    cases["upper-case"] = "".join(f"{key.upper()}=1\n" for key in keys)
    cases.update(LEGACY)
    cases.update({name: content for name, (content, _) in ROUNDTRIP.items()})
    return cases


def render(name: str, data: bytes, base: list[str]) -> list[str]:
    lines = data.decode("utf-8", errors="backslashreplace").splitlines()
    header = f"== {name} sha256={hashlib.sha256(data).hexdigest()}"
    if name == "default":
        return [header, *lines]
    return [header, *list(difflib.unified_diff(base, lines, n=0, lineterm=""))[2:]]


def sections(lines: list[str]) -> dict[str, list[str]]:
    found, name = {}, None
    for line in lines:
        if line.startswith("== "):
            name = line.split()[1]
            found[name] = []
        found[name].append(line)
    return found


def check_reload(exe: Path, work: Path, name: str, first: str, expected: list[str], second: str) -> None:
    folder = work / name
    saved = run_probe(exe, folder, first).decode("utf-8").splitlines()
    assert set(expected) <= set(saved), (name, set(expected) - set(saved))
    # A changed file in the same process must start with the same defaults
    # as a fresh process, even after the first load applied duplicate keys.
    (folder / "second.ini").write_bytes(second.encode("utf-8"))
    again = run_probe(exe, folder, first, "replace")
    fresh = run_probe(exe, work / ("fresh-" + name), second)
    assert again == fresh, f"{name}: settings leaked across reload"


def check_team_layout(exe: Path, work: Path) -> None:
    check_reload(exe, work, "team-limits",
                 "teamhud_show=1\nteamhud_sel=3\nteamhud_font=-1\nteamhud_font=9999\nteamhud_font=bad\n"
                 "teamhud_max_others=-5\nteamhud_scale=117\nteamhud_style=-12\n"
                 "teamhud_x=-1,8800,19\nteamhud_y=5500,-8\nselfhud_x=99999\nselfhud_y=-10\n",
                 ["teamhud_show=1", "teamhud_sel=8", "teamhud_font=72", "teamhud_max_others=1",
                  "teamhud_style=0", "teamhud_scale=115", "teamhud_x=0,7680,19,16,384,384,384,384",
                  "teamhud_y=4320,0,256,376,16,136,256,376", "selfhud_x=7680", "selfhud_y=0"],
                 "teamhud_show=2\nteamhud_sel=-3\nteamhud_x=bad\nteamhud_max_others=12\n")


def check_audio_modes(exe: Path, work: Path) -> None:
    for bits in range(8):
        lock, feel, reverb = bits & 1, bits >> 1 & 1, bits >> 2 & 1
        lines = [f"client_dsp_lock={lock}", f"gun_feel={feel}", f"script_gun_reverb={reverb}"]
        first = "\n".join(lines) + "\n"
        expected = [lines[0], f"gun_feel={feel if not lock else 0}", lines[2]]
        check_reload(exe, work, f"audio-{bits}", first, expected, "gun_feel=bad\n")
        saved = run_probe(exe, work / f"reverse-{bits}", "\n".join(reversed(lines)) + "\n")
        assert set(expected) <= set(saved.decode("utf-8").splitlines())


def check_large_snapshot(exe: Path, work: Path, default: bytes):
    # The largest dynamic table must fit. Preserved comments have no snapshot cap.
    note = "# " + "x" * (140 * 1024) + "\r\n"
    rows = [f"xhair_tex_t{i}={'m' * 76}{i:03d},123,1" for i in range(256)]
    saved = run_probe(exe, work / "full-catalog", note + default.decode() + "\n".join(rows) + "\n")
    assert saved.startswith(note.encode()) and b"clock=" in saved
    assert [line for line in saved.decode().splitlines() if line.startswith("xhair_tex_t")] == rows
    assert run_probe(exe, work / "full-catalog", None) == saved


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-golden", action="store_true")
    parser.add_argument("--source-root", type=Path, default=ROOT)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="skeeto-settings-bytes-") as temp:
        work = Path(temp)
        exe = build_probe(args.source_root.resolve(), work)
        default = run_probe(exe, work / "default", None)
        check_session(exe, work, default)
        check_team_layout(exe, work)
        check_audio_modes(exe, work)
        check_large_snapshot(exe, work, default)
        golden = None
        if not args.write_golden:
            golden = sections(GOLDEN.read_text(encoding="utf-8").splitlines())
        base = default.decode("utf-8").splitlines() if args.write_golden else golden["default"][1:]
        emitted = [line.split("=", 1)[0].lower() for line in default.decode("utf-8").splitlines() if "=" in line]
        assert len(emitted) == len(set(emitted)), "duplicate emitted settings key in SaveAll output"
        cases = scenarios(base)
        def check_case(name):
            initial = run_probe(exe, work / name, cases[name])
            repeated = run_probe(exe, work / ("again-" + name), cases[name], "again")
            # A second load in one process reads either the untouched input or the file the
            # first load rewrote. Restart on that exact file, without replaying setup.
            restarted = run_probe(exe, work / name, None)
            assert repeated in (initial, restarted), f"repeated initialization leaks state: {name}"
            return initial

        with ThreadPoolExecutor(max_workers=8) as pool:
            outputs = {"default": default, **dict(zip(cases, pool.map(check_case, cases)))}
    for name, (_, kept) in ROUNDTRIP.items():
        assert kept in outputs[name].decode("utf-8").splitlines(), f"{name}: {kept} did not survive load and save"
    actual = {name: render(name, data, base) for name, data in outputs.items()}
    if args.write_golden:
        text = "".join(f"{line}\n" for block in actual.values() for line in block)
        GOLDEN.write_text(text, encoding="utf-8", newline="\n")
    else:
        failures = []
        for name in sorted(set(actual) | set(golden)):
            if actual.get(name) != golden.get(name):
                delta = difflib.unified_diff(golden.get(name, []), actual.get(name, []),
                                             "golden", "actual", n=1, lineterm="")
                failures.append(f"--- scenario {name}\n" + "\n".join(list(delta)[:30]))
        assert not failures, f"{len(failures)} scenarios differ\n" + "\n".join(failures[:8])
    print(f"PASS settings bytes: {len(actual)} scenarios, {len(base)} default lines, byte hashes match golden")


if __name__ == "__main__":
    main()
