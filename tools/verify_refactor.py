"""Repeatable offline checks for the Skeeto core and module boundaries."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[1]

CHECKS = {
    "memory": ("check_memory_probes.py", "--self-test"),
    "catalog": ("generate_menu_discovery.py", "--check"),
    "menu": ("test_menu_registry.py",),
    "menu-discovery": ("test_menu_discovery.py",),
    "menu-navigation": ("test_menu_discovery_navigation.py",),
    "startup": ("test_core_failure_paths.py",),
    "threads": ("test_client_thread_shutdown.py",),
    "hud": ("test_p0_hud_lifecycle.py",),
    "mainui": ("test_mainui_release_regressions.py",),
    "escui": ("test_escui.py",),
    "nativeui": ("test_nativeui_config.py",),
    "viewmodel": ("test_viewmodel_menu.py",),
    "throw-preview": ("test_throw_preview.py",),
    "throw-notice": ("test_throw_notice.py",),
    "radar-menu": ("test_supply_radar_integration.py",),
}


def run_check(label, command, root, env=None):
    result = subprocess.run(
        command, cwd=root, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        encoding="utf-8", errors="replace", check=False,
    )
    status = f"FAIL ({result.returncode})" if result.returncode else "PASS"
    print(f"{status} {label}", flush=True)
    if result.returncode and result.stdout:
        print(result.stdout.rstrip(), flush=True)
    return result.returncode == 0


def run_tests(root, checks):
    outcomes = {}
    for name in checks:
        script, *args = CHECKS[name]
        command = [sys.executable, "-X", "utf8", str(root / "tools" / script), *args]
        outcomes[name] = run_check(name, command, root)
    passed = sum(outcomes.values())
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
            script = CHECKS["startup"][0]
            shutil.copyfile(ROOT / "tools" / script, root / "tools" / script)
        env = os.environ.copy()
        env["SKEETO_GAME_ROOT"] = str(staging / "no-game-deploy")
        if not run_check("MSVC x86 build", ["cmd", "/d", "/c", r"src\skeeto\build.bat"], root, env):
            return False
        return run_tests(root, checks)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--list", action="store_true", help="List check names and scripts.")
    parser.add_argument("--check", action="append", choices=CHECKS, help="Select one check. Repeat as needed.")
    parser.add_argument("--ref", action="append", help="Build and check an isolated Git revision. Repeat as needed.")
    args = parser.parse_args()
    if args.list:
        for name, command in CHECKS.items():
            print(f"{name}: {' '.join(command)}")
        return 0

    checks = list(dict.fromkeys(args.check or CHECKS))
    if args.ref:
        outcomes = [verify_ref(ref, checks) for ref in args.ref]
        return 0 if all(outcomes) else 1
    return 0 if run_tests(ROOT, checks) else 1


if __name__ == "__main__":
    sys.exit(main())
