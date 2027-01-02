"""Verify MSVC x86 build dependencies in an isolated checkout."""
import _fixture_paths
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile
import time
import zipfile

import pefile

from skeeto_core_paths import locate


ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path("src/skeeto")
OBJECTS = SOURCE / "obj/msbuild"
CORE = Path("runtime/dll/skeeto.dll")
PROXY = Path("runtime/bootstrap/wininet.dll")
HELPER = SOURCE / "obj/cache_host/skeeto_cache_host.exe"
RESOURCE = OBJECTS / "core/skeeto_resources.res"
CORE_LINK = OBJECTS / "core/skeeto.dll"
PROXY_LINK = OBJECTS / "wininet/wininet.dll"


def build(root, game, label):
    env = os.environ.copy()
    env["SKEETO_GAME_ROOT"] = str(game)
    start = time.perf_counter()
    completed = subprocess.run(
        ["cmd", "/d", "/c", r"src\skeeto\build.bat"], cwd=root, env=env,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False,
    )
    if completed.returncode:
        raise RuntimeError(completed.stdout.decode(errors="replace"))
    print(f"{label}: {time.perf_counter() - start:.2f} s", flush=True)


def snapshot(root):
    outputs = (
        CORE, PROXY, HELPER, RESOURCE, CORE_LINK, PROXY_LINK,
        SOURCE / "core/skeeto_version.generated.h",
        SOURCE / "core/shared/skeeto_ui_ids.generated.inc",
        SOURCE / "core/shared/skeeto_ui_en.inc",
        locate("skeeto_menu_catalog.generated.inc", root / SOURCE / "core").relative_to(root),
        OBJECTS / "wininet/generated/wininet.def",
        OBJECTS / "wininet/generated/wininet_thunks.asm",
        OBJECTS / "wininet/generated/wininet_exports.inc",
    )
    stamp = {path: (root / path).stat().st_mtime_ns for path in outputs}
    for path in (root / SOURCE / "core/shared/ui_ids").glob("*.generated.h"):
        stamp[path.relative_to(root)] = path.stat().st_mtime_ns
    for path in (root / OBJECTS).glob("*/*.obj"):
        stamp[path.relative_to(root)] = path.stat().st_mtime_ns
    return stamp


def assert_changed(before, after, expected):
    changed = {path for path in before.keys() | after.keys() if before.get(path) != after.get(path)}
    assert changed == expected, f"unexpected rebuild scope: changed={sorted(changed)}, expected={sorted(expected)}"


def touch_source(root, relative):
    with (root / SOURCE / relative).open("ab") as source:
        source.write(b"\n// Incremental build dependency check in a temporary checkout.\n")


def recorded_header_consumers(root, header):
    log = root / OBJECTS / "core/Skeeto.Core.tlog/CL.read.1.tlog"
    needle = str((root / SOURCE / header).resolve()).casefold()
    consumers = set()
    sources = []
    for line in log.read_text(encoding="utf-16").splitlines():
        if line.startswith("^"):
            sources = line[1:].split("|")
        elif line.casefold() == needle:
            consumers.update(OBJECTS / "core" / (Path(path).stem.lower() + ".obj")
                             for path in sources)
    return consumers


def verify_images(root):
    system_wininet = Path(os.environ["WINDIR"]) / "SysWOW64/wininet.dll"
    with pefile.PE(str(root / CORE)) as core, pefile.PE(str(root / PROXY)) as proxy, \
            pefile.PE(str(root / HELPER)) as helper, pefile.PE(str(system_wininet)) as native:
        assert all(image.FILE_HEADER.Machine == 0x14C for image in (core, proxy, helper))
        assert core.is_dll() and proxy.is_dll() and not helper.is_dll()
        assert helper.FILE_HEADER.Characteristics & 0x20, "cache helper lost large-address support"
        native_exports = {(symbol.ordinal, symbol.name) for symbol in native.DIRECTORY_ENTRY_EXPORT.symbols}
        proxy_exports = {(symbol.ordinal, symbol.name) for symbol in proxy.DIRECTORY_ENTRY_EXPORT.symbols}
        identity = {entry for entry in proxy_exports if entry[1] == b"SkeetoWininetProxyIdentity"}
        assert len(identity) == 1, "proxy identity export missing"
        assert proxy_exports - identity == native_exports, "WinINet forwarding exports differ"
        rcdata = next(entry for entry in core.DIRECTORY_ENTRY_RESOURCE.entries if entry.id == 10)
        payload = next(entry for entry in rcdata.directory.entries if str(entry.name) == "SKEETO_CACHE_HOST")
        data = payload.directory.entries[0].data.struct
        assert core.get_data(data.OffsetToData, data.Size) == (root / HELPER).read_bytes()


def verify_source_mirror(root):
    # Flat package copies of modules that used to be reached through host includes.
    # locate() finds the domain path; the mirror stays a curated flat subset.
    core = root / SOURCE / "core"
    mirror_root = root / "packages/Skeeto/source"
    for name in (
        "skeeto_mainui_home_view.cpp", "skeeto_mainui_home_view.h",
        "skeeto_mainui_layout.cpp", "skeeto_mainui_layout_model.cpp",
        "skeeto_mainui_sliders.cpp", "skeeto_mainui_sliders.h",
        "skeeto_mainui_shortcuts.cpp", "skeeto_mainui_shortcuts.h",
        "skeeto_source_keys.cpp", "skeeto_source_keys.h",
        "skeeto_mainui_slot_paint.cpp", "skeeto_mainui_slot_paint.h",
        "skeeto_nativeui_runtime.cpp", "skeeto_native_chat.cpp", "skeeto_native_chat.h",
    ):
        source = locate(name, core)
        assert source.is_file(), f"source mirror name has no domain path: {name}"
        mirror = mirror_root / name
        assert mirror.is_file(), f"missing source mirror: {name}"
        assert mirror.read_bytes() == source.read_bytes(), f"outdated source mirror: {name}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--ref", default="HEAD", help="Commit to copy via git archive.")
    source.add_argument("--index", action="store_true", help="Copy staged sources for pre-commit checks.")
    parser.add_argument("--skip-deploy", action="store_true",
                        help="Verify build dependencies and artifacts while the game is open.")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="skeeto-incremental-") as temp:
        staging = Path(temp)
        root = staging / "source"
        root.mkdir()
        if args.index:
            subprocess.run(["git", "checkout-index", "--all", f"--prefix={root.as_posix()}/"], cwd=ROOT, check=True)
        else:
            archive = staging / "source.zip"
            subprocess.run(["git", "archive", "--format=zip", f"--output={archive}", args.ref], cwd=ROOT, check=True)
            with zipfile.ZipFile(archive) as contents:
                contents.extractall(root)

        no_game = staging / "no-game"
        build(root, no_game, "Clean checkout")
        verify_source_mirror(root)
        original = snapshot(root)
        assert len([p for p in original if p.parent == OBJECTS / "core" and p.suffix == ".obj"]) > 1
        verify_images(root)

        build(root, no_game, "No changes")
        assert_changed(original, snapshot(root), set())

        clock_source = locate("skeeto_clock_hud.cpp", root / SOURCE / "core").relative_to(root / SOURCE)
        touch_source(root, clock_source)
        build(root, no_game, "One source")
        one_source = snapshot(root)
        assert_changed(original, one_source, {CORE, CORE_LINK, OBJECTS / "core/skeeto_clock_hud.obj"})

        layout_header = locate("skeeto_mainui_layout_types.h", root / SOURCE / "core").relative_to(root / SOURCE)
        layout_consumers = recorded_header_consumers(root, layout_header)
        assert OBJECTS / "core/skeeto_mainui_layout_model.obj" in layout_consumers
        assert len(layout_consumers) > 1, "shared header probe must cover multiple translation units"
        touch_source(root, layout_header)
        build(root, no_game, "Shared header")
        shared_header = snapshot(root)
        assert_changed(one_source, shared_header, {CORE, CORE_LINK} | layout_consumers)

        touch_source(root, "cache_host/skeeto_cache_host.cpp")
        build(root, no_game, "Embedded cache host")
        changed_helper = snapshot(root)
        assert_changed(shared_header, changed_helper, {CORE, CORE_LINK, HELPER, RESOURCE, OBJECTS / "cache_host/skeeto_cache_host.obj"})
        verify_images(root)

        english = root / SOURCE / "core/shared/ui_en/hud_status.inc"
        copy_before = english.read_bytes()
        old = b'ScriptDamageKillCounterMode, L"Kill counter mode")'
        new = b'ScriptDamageKillCounterMode, L"Probe kill counter mode")'
        assert copy_before.count(old) == 1
        english.write_bytes(copy_before.replace(old, new))
        catalog = locate("skeeto_menu_catalog.generated.inc", root / SOURCE / "core")
        consumers = recorded_header_consumers(root, catalog.relative_to(root / SOURCE))
        assert consumers, "menu catalog probe must have at least one compiled consumer"
        build(root, no_game, "One English menu label")
        changed_english = snapshot(root)
        assert_changed(changed_helper, changed_english, {
            CORE, CORE_LINK, catalog.relative_to(root), SOURCE / "core/shared/skeeto_ui_en.inc",
            OBJECTS / "core/skeeto_ui_text.obj",
        } | consumers)
        assert b'Probe kill counter mode' in catalog.read_bytes()

        if not args.skip_deploy:
            game = staging / "fixture game"
            (game / "bin").mkdir(parents=True)
            (game / "left4dead2").mkdir()
            (game / "left4dead2.exe").touch()
            (game / "bin/engine.dll").touch()
            build(root, game, "Isolated deployment")
            assert_changed(changed_english, snapshot(root), set())
            for binary, target in ((CORE, "skeeto.dll"), (PROXY, "bin/wininet.dll")):
                expected = hashlib.sha256((root / binary).read_bytes()).digest()
                assert hashlib.sha256((game / target).read_bytes()).digest() == expected
        else:
            print("SKIP isolated deployment (--skip-deploy)", flush=True)
    print("PASS build dependencies, x86 artifacts, embedded helper and exports.")
    if not args.skip_deploy:
        print("PASS isolated deployment hashes.")


if __name__ == "__main__":
    main()
