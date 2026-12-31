"""Discover a complete x86 MSVC toolset and Windows SDK for offline fixtures."""
from __future__ import annotations

import os
import subprocess
from pathlib import Path


def _newest_complete(directory: Path, required: tuple[str, ...]) -> Path | None:
    if not directory.is_dir():
        return None
    versions = (p for p in directory.iterdir()
                if all(part.isdigit() for part in p.name.split("."))
                and all((p / f.format(name=p.name)).is_file() for f in required))
    return max(versions, key=lambda p: tuple(map(int, p.name.split("."))), default=None)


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
    msvc = _newest_complete(vs / "VC/Tools/MSVC",
                            ("bin/Hostx86/x86/cl.exe", "bin/Hostx86/x86/link.exe",
                             "include/vcruntime.h", "lib/x86/libcmt.lib")) if vs else None
    roots = []
    if os.name == "nt":
        import winreg
        for view in (winreg.KEY_WOW64_32KEY, winreg.KEY_WOW64_64KEY):
            try:
                with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,
                                    r"SOFTWARE\Microsoft\Windows Kits\Installed Roots",
                                    0, winreg.KEY_READ | view) as key:
                    roots.append(Path(winreg.QueryValueEx(key, "KitsRoot10")[0]))
            except OSError:
                continue
    roots.append(Path(os.environ.get("ProgramFiles(x86)", "")) / "Windows Kits/10")
    for kits in dict.fromkeys(roots):
        sdk = _newest_complete(kits / "Include",
                               ("ucrt/corecrt.h", "um/Windows.h", "shared/sdkddkver.h",
                                "../../Lib/{name}/ucrt/x86/ucrt.lib",
                                "../../Lib/{name}/um/x86/kernel32.lib"))
        if sdk is not None:
            break
    if msvc is None or sdk is None:
        raise RuntimeError("Skeeto offline tests: complete x86 MSVC/Windows SDK not found; "
                           "install the Desktop development with C++ workload and Windows SDK.")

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
