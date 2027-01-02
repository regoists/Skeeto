"""Shared x86 MSVC and production-source helpers for offline fixtures."""
from __future__ import annotations

import re
import shutil
import subprocess
import tempfile
from functools import lru_cache
from pathlib import Path

from skeeto_core_paths import CORE, ROOT, core_include_path, locate
from .msvc import build_env


# Recognize comments and literals before braces. Keep an unterminated block a
# hard failure instead of silently returning a partial implementation.
_CPP_TOKEN = re.compile(
    r'R"(?P<raw_delim>[^ ()\\\t\r\n]{0,16})\(.*?\)(?P=raw_delim)"'
    r'|//[^\n]*(?:\\\n[^\n]*)*|/\*.*?\*/'
    r'|"(?:\\.|[^"\\\n])*"|(?<![\w])\x27(?:\\.|[^\x27\\\n])*\x27|[{}();]',
    re.S,
)


def required_match(source: str, pattern: str, *, label: object) -> str:
    match = re.search(pattern, source, re.MULTILINE)
    if match is None:
        raise ValueError(f"{label}: missing production anchor {pattern!r}")
    return match[0]


def block(source: str, pattern: str, *, label: object = "production source") -> str:
    """Extract one brace-delimited C++ definition beginning at a regex match."""
    match = re.search(pattern, source, re.MULTILINE)
    if match is None:
        raise ValueError(f"{label}: missing production block {pattern!r}")
    depth = parens = 0
    for token in _CPP_TOKEN.finditer(source, match.start()):
        value = token[0]
        if not depth:
            if value == "(":
                parens += 1
            elif value == ")":
                parens = max(0, parens - 1)
            elif value == ";" and not parens:
                raise ValueError(f"{label}: declaration has no production body for {pattern!r}")
            if parens:
                continue
        if value == "{":
            depth += 1
        elif value == "}" and depth:
            depth -= 1
            if depth == 0:
                return source[match.start():token.end()]
        elif value == "}":
            break
    raise ValueError(f"{label}: unbalanced production block {pattern!r}")


def require_block(path: Path, pattern: str) -> str:
    """Read and extract from the named production file, with path diagnostics."""
    return block(path.read_text(encoding="utf-8-sig"), pattern, label=path)


def write_cpp(path: Path, source: str) -> Path:
    """Write a generated fixture as UTF-8 with consistent CRLF, no BOM."""
    normalized = source.replace("\r\n", "\n").replace("\r", "\n")
    path.write_bytes(normalized.replace("\n", "\r\n").encode("utf-8"))
    return path


@lru_cache(maxsize=1)
def _toolchain() -> tuple[str, dict[str, str]]:
    env = build_env()
    cl = shutil.which("cl.exe", path=env["PATH"])
    if cl is None:
        raise RuntimeError("Offline fixture compiler cl.exe was not found")
    return cl, env


def built_core_objects(project: Path) -> Path:
    """Locate the current x86 build for probes that link MSBuild objects."""
    core = project / "core"
    objects = project / "obj/msbuild/core"
    dll = objects / "skeeto.dll"
    assert dll.is_file(), "build the core first: cmd /c src\\skeeto\\build.bat"
    sources = (p for p in core.rglob("*") if p.suffix in (".cpp", ".h", ".hpp", ".inc", ".inl"))
    built = dll.stat().st_mtime
    newer = [p.name for p in sources if p.stat().st_mtime > built]
    assert not newer, f"core objects are older than {newer[:5]}; rebuild before this check"
    return objects


def compile_cpp(sources, output: Path, *, flags=(), includes=(), libs=(),
                link_flags=(), timeout=90) -> None:
    """Compile/link EXE or DLL with per-fixture flags and isolated objects.

    Callers own compiler flags (/TC, /LD, /std:, /MT, /WX, etc.) and any
    fixture-specific linker options. Products stay in the caller's scratch dir.
    """
    output = output.resolve()
    paths = [Path(p).resolve() for p in sources]
    if not paths or not all(p.is_file() for p in paths):
        raise ValueError(f"Missing fixture source(s): {paths}")
    cl, env = _toolchain()
    with tempfile.TemporaryDirectory(prefix="msvc-obj-", dir=output.parent) as obj:
        cmd = [cl, "/nologo", *flags, *(f"/I{Path(p).resolve()}" for p in includes), f"/I{ROOT / 'tools'}",
               f"/Fo{obj}\\", f"/Fe{output}", *map(str, paths), *libs]
        if link_flags:
            cmd.extend(["/link", *link_flags])
        # Long checkout paths can put the settings probe above CreateProcessW's limit.
        if len(subprocess.list2cmdline(cmd).encode("utf-16-le")) >= 32767 * 2:
            rsp = Path(obj) / "compile.rsp"
            rsp.write_text("\n".join(subprocess.list2cmdline([arg]) for arg in cmd[1:]),
                           encoding="utf-16")
            cmd = [cl, "@" + str(rsp)]
        # With /utf-8, cl writes UTF-8 diagnostics. Decoding them with the ANSI
        # code page (GBK) swallows the ASCII byte after each quote and breaks
        # assertions that match identifiers in compiler errors.
        result = subprocess.run(cmd, cwd=output.parent, env=env, capture_output=True,
                                text=True, encoding="utf-8", errors="replace", timeout=timeout)
        if result.returncode:
            raise RuntimeError(f"MSVC failed for {output.name} ({result.returncode}):\n"
                               f"{result.stdout}{result.stderr}")
        if not output.is_file():
            raise RuntimeError(f"MSVC did not produce {output}")


CPP17 = ("/EHsc", "/std:c++17", "/utf-8")


def run_fixture(exe: Path, *args, timeout=60) -> subprocess.CompletedProcess[str]:
    """Run a fixture in its own directory, preserving output for assertions."""
    exe = exe.resolve()
    return subprocess.run([str(exe), *map(str, args)], cwd=exe.parent,
                          capture_output=True, text=True, errors="replace",
                          timeout=timeout)


def check_fixture(exe: Path, *args, timeout=60) -> None:
    result = run_fixture(exe, *args, timeout=timeout)
    if result.stdout:
        print(result.stdout, end="")
    if result.returncode:
        raise RuntimeError(f"{exe.name} failed ({result.returncode}):\n"
                           f"{result.stdout}{result.stderr}")


def embed_rc(exe: Path, name: str) -> None:
    """Attach a named RCDATA file from the production DLL's resource script."""
    import ctypes
    from ctypes import wintypes

    rc = CORE.parent / "skeeto_resources.rc"
    match = re.search(rf'^\s*{re.escape(name)}\s+RCDATA\s+"([^"]+)"', rc.read_text(encoding="utf-8-sig"), re.M)
    if not match:
        raise ValueError(f"{rc}: missing RCDATA resource {name!r}")
    data = (rc.parent / match[1].replace("\\\\", "/")).read_bytes()
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.BeginUpdateResourceW.restype = wintypes.HANDLE
    k.BeginUpdateResourceW.argtypes = [wintypes.LPCWSTR, wintypes.BOOL]
    k.UpdateResourceW.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.LPCWSTR, wintypes.WORD,
                                  ctypes.c_char_p, wintypes.DWORD]
    k.EndUpdateResourceW.argtypes = [wintypes.HANDLE, wintypes.BOOL]
    handle = k.BeginUpdateResourceW(str(exe), False)
    if not handle:
        raise ctypes.WinError(ctypes.get_last_error())
    if not k.UpdateResourceW(handle, 10, name, 0, data, len(data)):
        error = ctypes.get_last_error()
        k.EndUpdateResourceW(handle, True)
        raise ctypes.WinError(error)
    if not k.EndUpdateResourceW(handle, False):
        raise ctypes.WinError(ctypes.get_last_error())


def compile_run(source: str, folder: Path, *, libs=(), resources=()) -> None:
    """Standard single-source fixture that receives its scratch path as argv[1]."""
    cpp = write_cpp(folder / "fixture.cpp", source)
    exe = folder / "fixture.exe"
    compile_cpp([cpp], exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"),
                includes=[CORE], libs=libs, timeout=60)
    for name in resources:
        embed_rc(exe, name)
    check_fixture(exe, folder)
