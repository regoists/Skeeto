"""Resolve Skeeto core sources after Phase G domain layout (for offline tools)."""
from __future__ import annotations

from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"

DOMAIN_DIRS = (
    "bus",
    "settings",
    "menu",
    "hud",
    "clientux",
    "view",
    "killfeed",
    "tab",
    "nativeui",
    "ui_main",
    "ui_esc",
    "navigation",
    "chapstats",
    "platform",
    "shared",
)


@lru_cache(maxsize=None)
def locate(name: str) -> Path:
    """Return the path to a core source/header by basename."""
    direct = CORE / name
    if direct.is_file():
        return direct
    for domain in DOMAIN_DIRS:
        dom = CORE / domain
        direct = dom / name
        if direct.is_file():
            return direct
        if dom.is_dir():
            for sub in dom.iterdir():
                if sub.is_dir():
                    nested = sub / name
                    if nested.is_file():
                        return nested
    matches = sorted(CORE.rglob(name))
    if matches:
        return matches[0]
    return direct


CLIENT_RUNTIME = locate("skeeto_client_runtime.cpp")
PROXY = locate("skeeto_proxy.cpp")
MEMREAD = locate("skeeto_memread.h")


def core_include_dirs() -> list[Path]:
    dirs: list[Path] = [CORE]
    for domain in DOMAIN_DIRS:
        dom = CORE / domain
        if not dom.is_dir():
            continue
        dirs.append(dom)
        for sub in sorted(dom.iterdir()):
            if sub.is_dir():
                dirs.append(sub)
    return dirs


def msvc_core_include_args() -> str:
    return " ".join(f'/I"{path}"' for path in core_include_dirs())


def rel_core_path(path: Path) -> str:
    """Path relative to repo root, forward slashes (for probe allowlists)."""
    return path.relative_to(ROOT).as_posix()


_VERIFY_DOMAINS = (
    "menu",
    "navigation",
    "hud",
    "clientux",
    "view",
    "settings",
    "ui_main",
    "ui_esc",
    "nativeui",
    "killfeed",
    "tab",
    "bus",
    "chapstats",
    "platform",
    "shared",
)


@lru_cache(maxsize=1)
def verify_proxy_bundle(encoding: str = "utf-8-sig") -> str:
    """Corpus for legacy tests that used to read a monolithic client_runtime."""
    parts: list[str] = []
    if CLIENT_RUNTIME.is_file():
        parts.append(CLIENT_RUNTIME.read_text(encoding=encoding))
    for domain in _VERIFY_DOMAINS:
        folder = CORE / domain
        if not folder.is_dir():
            continue
        for path in sorted(folder.rglob("*")):
            if path.suffix in {".cpp", ".h", ".inl"}:
                parts.append(path.read_text(encoding=encoding))
    for path in sorted(CORE.glob("*")):
        if path.is_file() and path.suffix in {".cpp", ".h", ".inl"}:
            parts.append(path.read_text(encoding=encoding))
    return "\n".join(parts)