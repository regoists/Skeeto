"""Mirror the menu sources with every routed row table reversed, for reorder invariance."""
from __future__ import annotations

from pathlib import Path
import re
import shutil
import subprocess
import sys

from skeeto_core_paths import ROOT

ROUTES = "src/skeeto/core/menu/shell/skeeto_menu_routes.inl"
CATALOG = "src/skeeto/core/menu/shell/skeeto_menu_catalog.generated.inc"
_ORDER_PINS = re.compile(r"^[ \t]*static_assert\((?:[^;\"]|\"(?:\\.|[^\"\\])*\")*\);[ \t]*$", re.M)
_LEX = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'')


def mirror(out: Path, root: Path = ROOT) -> Path:
    for name in ("src", "tools"):
        shutil.copytree(root / name, out / name, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("local", "build", "__pycache__", "*.obj", "*.pdb"))
    shutil.copy2(root / "VERSION.txt", out / "VERSION.txt")
    return out


def table_names(root: Path) -> list[str]:
    text = (root / ROUTES).read_text(encoding="utf-8-sig")
    groups = re.findall(r"^SKEETO_MENU_ROUTE\(\w+,\s*\(([^)]*)\)", text, re.M)
    return sorted({name.strip() for group in groups for name in group.split(",") if name.strip()})


def _masked(text: str) -> str:
    return _LEX.sub(lambda m: "".join("\n" if c == "\n" else " " for c in m[0]), text)


def reverse_table(text: str, name: str) -> str | None:
    """Return `text` with the entries of `name[] = {...}` in reverse order."""
    clean = _masked(text)
    match = re.search(r"\b" + name + r"\s*\[\w*\]\s*=\s*\{", clean)
    if not match:
        return None
    start = match.end()
    depth, cuts, last = 1, [], start
    for i in range(start, len(clean)):
        c = clean[i]
        if c in "({[":
            depth += 1
        elif c in ")}]":
            depth -= 1
            if not depth:
                cuts.append((last, i))
                break
        elif c == "," and depth == 1:
            cuts.append((last, i))
            last = i + 1
    entries = [text[a:b] for a, b in cuts if clean[a:b].strip()]
    return text[:start] + ",".join(reversed(entries)) + ",\n" + text[cuts[-1][1]:]


def reverse_tables(root: Path, names: list[str]) -> None:
    missing = set(names)
    for path in sorted((root / "src/skeeto/core").rglob("*")):
        if path.suffix not in (".h", ".cpp", ".inl"):
            continue
        text = original = path.read_text(encoding="utf-8-sig")
        if "menu" in path.parts:
            text = _ORDER_PINS.sub("", text)  # production pins today's order; the fixture moves it
        for name in names:
            changed = reverse_table(text, name)
            if changed is not None:
                text = changed
                missing.discard(name)
        if text != original:
            path.write_text(text, encoding="utf-8-sig")
    if missing:
        raise ValueError(f"row tables not found: {sorted(missing)}")


def regenerate_catalog(root: Path) -> None:
    subprocess.run([sys.executable, "-X", "utf8", str(root / "tools/generate_menu_discovery.py")], check=True,
                   capture_output=True, text=True, encoding="utf-8", errors="replace")
