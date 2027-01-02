"""Resolve Skeeto core sources after Phase G domain layout (for offline tools)."""
from __future__ import annotations

from functools import lru_cache
from pathlib import Path
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
PLUGIN_SDK_INCLUDE = ROOT / "src/skeeto/plugin_sdk/include"


def is_core_draft(name: str) -> bool:
    parts = name.replace("\\", "/").lower().split("/")
    return any(p in {"draft", "drafts"} for p in parts) or ".draft." in parts[-1]


def core_compile_paths(project_xml: str) -> list[str]:
    """Read the explicit VC++ compile and link order, relative to src/skeeto."""
    try:
        project = ET.fromstring(project_xml)
    except ET.ParseError as error:
        raise ValueError(f"Invalid Core project XML: {error}") from error
    return [item.attrib["Include"].replace("\\", "/")
            for item in project.findall(".//{*}ClCompile[@Include]")]


def locate(name: str, core: Path | None = None) -> Path:
    """Return the path to a core source/header by basename or core-relative path.

    `core` overrides the search root for a checkout that is not this repo.
    """
    if core is None:
        return _locate_cached(name)
    return _locate_in(name, Path(core))


@lru_cache(maxsize=None)
def _locate_cached(name: str) -> Path:
    return _locate_in(name, CORE)


def _locate_in(name: str, base: Path) -> Path:
    normalized = name.replace("\\", "/")
    if "/" in normalized:
        direct = base / normalized
        if direct.is_file():
            return direct
    direct = base / name
    if direct.is_file():
        return direct
    matches = sorted(path for path in base.rglob(name)
                     if path.is_file() and not is_core_draft(path.relative_to(base).as_posix()))
    if len(matches) > 1:
        raise FileNotFoundError(
            f"ambiguous core basename {name!r}: {[m.relative_to(base).as_posix() for m in matches]}"
        )
    if matches:
        return matches[0]
    return direct


@lru_cache(maxsize=None)
def core_include_path(name: str) -> str:
    """Include string relative to the `core` MSBuild root (for fixture source)."""
    path = locate(name)
    if path.is_file():
        return path.relative_to(CORE).as_posix()
    return name.replace("\\", "/")


CLIENT_RUNTIME = locate("skeeto_client_runtime.cpp")
PROXY = locate("skeeto_proxy.cpp")
MEMREAD = locate("skeeto_memread.h")


def menu_page_ids() -> dict[str, int]:
    """Read the same numbered page definitions as the C++ declarations."""
    path = locate("menu/shell/skeeto_menu_page_ids.inl")
    rows = re.findall(r"^SKEETO_MENU_PAGE\((kMenuPage\w+), (\d+)\)", path.read_text(encoding="utf-8"), re.M)
    ids = {name: int(number) for name, number in rows}
    if not ids or len(ids) != len(rows) or len(set(ids.values())) != len(ids):
        raise ValueError("Missing or duplicate numbered menu page IDs")
    return ids


def core_include_dirs() -> list[Path]:
    return [CORE]


def msvc_core_include_args() -> str:
    return f'/I"{CORE}"'


def rel_core_path(path: Path) -> str:
    """Path relative to repo root, forward slashes (for probe allowlists)."""
    return path.relative_to(ROOT).as_posix()
