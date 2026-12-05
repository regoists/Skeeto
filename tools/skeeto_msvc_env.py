"""Run compile-backed tests on hosts where reg.exe is blocked.

vcvarsall.bat discovers the Windows SDK through reg.exe. When that lookup is
blocked, INCLUDE ends up without the UCRT headers and every cl invocation
fails C1083 on <cassert>/<windows.h>, even though the headers are on disk.

This wrapper discovers the same directories directly from the filesystem and
injects them into the test process. Test scripts stay unchanged and still work
normally on machines where reg.exe is available.

Usage:
    python tools/skeeto_msvc_env.py tools/test_xxx.py [unittest args...]
"""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent


def _newest(directory: Path) -> Path | None:
    if not directory.is_dir():
        return None
    dirs = [p for p in directory.iterdir() if p.is_dir()]
    return max(dirs, key=lambda p: p.name) if dirs else None


def _vs_install() -> Path | None:
    # vswhere resolves the VS install without the registry lookups that
    # vcvarsall.bat performs, and is already used by the test harness.
    vswhere = Path(os.environ.get("ProgramFiles(x86)", "")) / \
        "Microsoft Visual Studio/Installer/vswhere.exe"
    if not vswhere.is_file():
        return None
    try:
        out = subprocess.check_output(
            [str(vswhere), "-latest", "-products", "*", "-requires",
             "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
             "-property", "installationPath"],
            text=True, errors="replace", timeout=30,
        ).strip()
    except (subprocess.SubprocessError, OSError):
        return None
    return Path(out) if out else None


def build_env() -> dict[str, str]:
    """Return an environment with x86 MSVC INCLUDE/LIB/PATH resolved from disk."""
    env = os.environ.copy()
    vs = _vs_install()
    msvc = _newest(vs / "VC/Tools/MSVC") if vs else None
    kits = Path(os.environ.get("ProgramFiles(x86)", "")) / "Windows Kits/10"
    sdk = _newest(kits / "Include")
    if msvc is None or sdk is None:
        raise SystemExit("skeeto_msvc_env: cannot discover MSVC or Windows SDK on disk")

    ver = sdk.name
    include = [str(msvc / "include")]
    include += [str(kits / "Include" / ver / d)
                for d in ("ucrt", "shared", "um", "winrt", "cppwinrt")
                if (kits / "Include" / ver / d).is_dir()]
    lib = [str(msvc / "lib/x86")]
    lib += [str(kits / "Lib" / ver / d / "x86")
            for d in ("ucrt", "um", "winrt")
            if (kits / "Lib" / ver / d / "x86").is_dir()]

    env["INCLUDE"] = ";".join(include) + (";" + env["INCLUDE"] if env.get("INCLUDE") else "")
    env["LIB"] = ";".join(lib) + (";" + env["LIB"] if env.get("LIB") else "")
    env["PATH"] = str(msvc / "bin/Hostx86/x86") + ";" + env.get("PATH", "")
    return env


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    target = Path(sys.argv[1])
    if not target.is_absolute():
        candidate = ROOT / target
        target = candidate if candidate.is_file() else Path(sys.argv[1]).resolve()
    return subprocess.run(
        [sys.executable, str(target), *sys.argv[2:]],
        cwd=ROOT, env=build_env(),
    ).returncode


if __name__ == "__main__":
    sys.exit(main())
