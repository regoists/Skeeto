"""Register Skeeto core translation units and check the curated source mirror.

ClCompile in Skeeto.Core.vcxproj is the full set of ``src/skeeto/core/**/*.cpp``
(draft paths excluded). Preserve the existing initialization order. New
units have deterministic, independent insertion points after that sequence.
The ``build.bat`` package mirror between
``skeeto-source-mirror:begin/end`` stays a hand-listed copy; this script reads
that block and does not replace it with every cpp.

``--check`` reports:

- vcxproj ClCompile == compilable core cpp
- each mirror source exists, resolves, and lands in an allowed mirror directory
- mirror cpp is a strict subset of core cpp
- draft paths are not ClCompile entries
- level-1 and level-2 domains that contain cpp are named in DOMAIN_LAYOUT.md
"""
from __future__ import annotations

import argparse
from html import escape, unescape
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from skeeto_core_paths import CORE, ROOT, core_compile_paths, is_core_draft, locate

SKEETO = ROOT / "src" / "skeeto"
VCXPROJ = SKEETO / "Skeeto.Core.vcxproj"
BUILD_BAT = SKEETO / "build.bat"
DOMAIN_DOC = CORE / "DOMAIN_LAYOUT.md"

CL_BEGIN = "    <!-- skeeto-core-clcompile:begin -->"
CL_EXTENSIONS = "    <!-- skeeto-core-clcompile:extensions -->"
CL_END = "    <!-- skeeto-core-clcompile:end -->"
MIRROR_BEGIN = "rem skeeto-source-mirror:begin"
MIRROR_END = "rem skeeto-source-mirror:end"
TAG_RE = re.compile(r'^    <ClCompile Include="([^"]+\.cpp)" />$', re.M)
FOR_RE = re.compile(r'^for %%F in \((.*)\) do copy /y "([^"]+)" "([^"]+)"(?:\s*>nul)?\s*$', re.I)
COPY_RE = re.compile(r'^copy /y "([^"]+)" "([^"]+)"(?:\s*>nul)?\s*$', re.I)

# Flat names, plus the two subtrees the existing copy block already uses.
ALLOWED_MIRROR_DIRS = {
    "",
    "cache_host",
    "skeeto_navigation",
    "skeeto_navigation/supply_radar",
}


class RegistrationError(Exception):
    pass


def _read_text(path: Path) -> tuple[str, bool, bool]:
    raw = path.read_bytes()
    bom = raw.startswith(b"\xef\xbb\xbf")
    text = raw.decode("utf-8-sig")
    crlf = "\r\n" in text
    return text.replace("\r\n", "\n"), bom, crlf


def _write_text(path: Path, text: str, bom: bool, crlf: bool) -> None:
    if crlf:
        text = text.replace("\n", "\r\n")
    data = text.encode("utf-8")
    if bom:
        data = b"\xef\xbb\xbf" + data
    path.write_bytes(data)


def compilable_cpp() -> list[str]:
    found: list[str] = []
    for path in CORE.rglob("*.cpp"):
        rel = path.relative_to(SKEETO).as_posix()
        if is_core_draft(rel):
            continue
        found.append(rel)
    return found


def _under(path: Path, root: Path) -> bool:
    try:
        path.resolve().relative_to(root.resolve())
    except ValueError:
        return False
    return True


def _bat_path(token: str) -> Path:
    expanded = token.replace("%~dp0", str(SKEETO) + os.sep).replace("%ROOT%", str(ROOT) + os.sep)
    return Path(expanded)


def _split_for_items(body: str) -> list[str]:
    items: list[str] = []
    buf: list[str] = []
    quoted = False
    for char in body:
        if char == '"':
            quoted = not quoted
            continue
        if char == " " and not quoted:
            if buf:
                items.append("".join(buf))
                buf = []
            continue
        buf.append(char)
    if buf:
        items.append("".join(buf))
    return items


def _subst_for(template: str, match: Path) -> Path:
    text = template.replace("%%~fF", str(match)).replace("%%~nxF", match.name).replace("%%F", match.name)
    if "%~dp0" in text or "%ROOT%" in text:
        return _bat_path(text)
    return Path(text)


def _expand_for(body: str, src_tmpl: str, dest_tmpl: str) -> list[tuple[Path, Path]]:
    pairs: list[tuple[Path, Path]] = []
    for item in _split_for_items(body):
        if any(mark in item for mark in ("%", "\\", "/", "*", "?")):
            pattern = _bat_path(item)
            if "*" in pattern.name or "?" in pattern.name:
                matches = sorted(path for path in pattern.parent.glob(pattern.name) if path.is_file())
                if not matches:
                    raise RegistrationError(f"mirror glob matched nothing: {item}")
            else:
                matches = [pattern]
            for match in matches:
                pairs.append((_subst_for(src_tmpl, match), _subst_for(dest_tmpl, match)))
            continue
        pairs.append((_bat_path(src_tmpl.replace("%%F", item)), _bat_path(dest_tmpl.replace("%%F", item))))
    return pairs


def mirror_block(text: str) -> str:
    begin = text.find(MIRROR_BEGIN)
    end = text.find(MIRROR_END)
    if begin < 0 or end < 0 or end < begin:
        raise RegistrationError("build.bat is missing skeeto-source-mirror begin/end markers")
    if text.find(MIRROR_BEGIN, begin + 1) >= 0 or text.find(MIRROR_END, end + 1) >= 0:
        raise RegistrationError("build.bat source-mirror markers are not unique")
    return text[begin + len(MIRROR_BEGIN):end]


def parse_mirror(block: str) -> list[tuple[Path, Path]]:
    if "*.cpp" in block.lower() or "for /r" in block.lower():
        raise RegistrationError("source mirror must not copy every cpp")
    pairs: list[tuple[Path, Path]] = []
    for raw in block.splitlines():
        line = raw.strip()
        if not line or line.startswith("rem ") or line.startswith("if not exist "):
            continue
        for_match = FOR_RE.match(line)
        if for_match:
            pairs.extend(_expand_for(for_match.group(1), for_match.group(2), for_match.group(3)))
            continue
        copy_match = COPY_RE.match(line)
        if copy_match:
            pairs.append((_bat_path(copy_match.group(1)), _bat_path(copy_match.group(2))))
            continue
        raise RegistrationError(f"unrecognized source-mirror line: {line}")
    if not pairs:
        raise RegistrationError("source mirror block has no copy entries")
    return pairs


def _mirror_rel(dest: Path) -> str:
    dest_s = os.path.normcase(os.path.abspath(dest))
    root_s = os.path.normcase(os.path.abspath(ROOT / "packages" / "Skeeto" / "source"))
    prefix = root_s + os.sep
    if not dest_s.startswith(prefix):
        raise RegistrationError(f"mirror dest is outside packages/Skeeto/source: {dest}")
    return dest_s[len(prefix):].replace("\\", "/")


def _canonical_error(src: Path) -> str | None:
    if not src.is_file():
        return f"mirror source missing: {src}"
    resolved = src.resolve()
    if not _under(resolved, CORE):
        resources = (SKEETO / "skeeto_resources.rc").resolve()
        if resolved == resources or _under(resolved, SKEETO / "cache_host") or _under(resolved, SKEETO / "plugin_sdk"):
            return None
        return f"mirror source is outside the curated roots: {src}"
    try:
        found = locate(src.name).resolve()
    except FileNotFoundError as exc:
        if "ambiguous" in str(exc):
            return None
        return f"mirror source does not resolve: {src.name}"
    if found != resolved:
        return f"mirror path is not the domain file for {src.name}: {src}"
    return None


def check_mirror(bat_text: str, disk: set[str]) -> tuple[list[str], int, int]:
    errors: list[str] = []
    try:
        pairs = parse_mirror(mirror_block(bat_text))
    except RegistrationError as exc:
        return [str(exc)], 0, 0
    disk_resolved = {(SKEETO / rel).resolve() for rel in disk}
    mirror_cpp: set[Path] = set()
    for src, dest in pairs:
        problem = _canonical_error(src)
        if problem:
            errors.append(problem)
            continue
        try:
            rel = _mirror_rel(dest)
        except RegistrationError as exc:
            errors.append(str(exc))
            continue
        parent = str(Path(rel).parent).replace("\\", "/")
        if parent == ".":
            parent = ""
        if parent not in ALLOWED_MIRROR_DIRS:
            errors.append(f"mirror dest directory is outside the curated layout: {rel}")
        if os.path.normcase(Path(rel).name) != os.path.normcase(src.name):
            errors.append(f"mirror copy renames {src.name} to {Path(rel).name}")
        if src.suffix.lower() == ".cpp" and _under(src, CORE):
            mirror_cpp.add(src.resolve())
    extra = sorted(path.relative_to(SKEETO).as_posix() for path in mirror_cpp - disk_resolved)
    if extra:
        errors.append("mirror cpp is not on the compilable disk set: " + ", ".join(extra))
    if mirror_cpp and mirror_cpp == disk_resolved:
        errors.append("source mirror lists every core cpp; keep the curated subset")
    return errors, len(pairs), len(mirror_cpp)


def check_domains(doc: str) -> list[str]:
    errors: list[str] = []
    level1: set[str] = set()
    level2: set[tuple[str, str]] = set()
    for path in CORE.rglob("*.cpp"):
        rel = path.relative_to(CORE)
        if is_core_draft("core/" + rel.as_posix()):
            continue
        parts = rel.parts
        if len(parts) == 1:
            errors.append(f"cpp at core root is outside a domain: {rel.as_posix()}")
            continue
        level1.add(parts[0])
        if len(parts) >= 3:
            level2.add((parts[0], parts[1]))
    for name in sorted(level1):
        if f"`{name}/`" not in doc:
            errors.append(f"DOMAIN_LAYOUT missing level-1 domain `{name}/`")
    for parent, child in sorted(level2):
        if f"`{parent}/{child}/`" in doc or f"`{child}/`" in doc:
            continue
        errors.append(f"DOMAIN_LAYOUT missing level-2 domain `{parent}/{child}/`")
    return errors


def _project_entries(text: str) -> tuple[list[str], list[str]]:
    markers = (CL_BEGIN, CL_EXTENSIONS, CL_END)
    if any(text.count(marker) != 1 for marker in markers):
        raise RegistrationError("Expected one begin, extensions and end marker in Skeeto.Core.vcxproj")
    begin, split, end = map(text.index, markers)
    if not begin < split < end:
        raise RegistrationError("Core registration markers are out of order")

    def entries(region):
        return [unescape(name).replace("\\", "/") for name in TAG_RE.findall(region)]

    stable = entries(text[begin:split])
    registered = stable + entries(text[split:end])
    # The project is also opened directly by the C++ IDE. Restrict generated
    # entries to literal ClCompile items without conditions, globs or metadata.
    if core_compile_paths(text) != registered:
        raise RegistrationError("Expected explicit ClCompile entries inside the Core registration block")
    return stable, registered


def _registration(stable: list[str], disk: list[str]) -> str:
    owners = {}
    groups = {}
    for path in sorted(disk):
        stem = Path(path).stem.casefold()
        if stem in owners:
            raise RegistrationError(f"Win32 object collision for {stem}.obj: {owners[stem]} and {path}")
        owners[stem] = path
        groups.setdefault(path.rpartition("/")[0], [])

    # Never insert a new constructor ahead of the original settings writers.
    # Generate even empty sections, so independent edits have distinct Git context.
    available = set(disk)
    retained = list(dict.fromkeys(path for path in stable if path in available))
    for path in sorted(available.difference(retained)):
        groups[path.rpartition("/")[0]].append(path)

    def item(path):
        relative = escape(path.replace("/", "\\"))
        return f'    <ClCompile Include="{relative}" />'

    lines = [CL_BEGIN, *map(item, retained), CL_EXTENSIONS]
    for directory in sorted(groups):
        lines.append(f"    <!-- {directory}/ -->")
        lines.extend(map(item, groups[directory]))
    lines.append(CL_END)
    return "\n".join(lines)


def check_vcxproj(text: str, disk: list[str]) -> list[str]:
    errors: list[str] = []
    stable, registered = _project_entries(text)
    expected = _registration(stable, disk)
    listed = set(registered)
    if len(registered) != len(listed):
        errors.append("Skeeto.Core.vcxproj repeats a ClCompile path")
    for rel in sorted(listed.difference(disk)):
        errors.append(f"draft or stale path in vcxproj: {rel}")
    for rel in sorted(set(disk) - listed):
        errors.append(f"disk cpp missing from vcxproj: {rel}")
    if not errors and expected not in text:
        errors.append("Stale Core registration sections. Run tools/generate_core_sources.py")
    return errors


def render_vcxproj(text: str, disk: list[str]) -> str:
    stable, _ = _project_entries(text)
    block = _registration(stable, disk)
    begin = text.index(CL_BEGIN)
    end = text.index(CL_END) + len(CL_END)
    return text[:begin] + block + text[end:]


def sync_vcxproj(disk: list[str]) -> bool:
    text, bom, crlf = _read_text(VCXPROJ)
    updated = render_vcxproj(text, disk)
    if updated == text:
        return False
    core_compile_paths(updated)  # Validate XML before touching the project.
    _write_text(VCXPROJ, updated, bom, crlf)
    return True


def run_checks(bat_text: str, vcx_text: str, disk: list[str]) -> tuple[list[str], int, int]:
    doc, _bom, _crlf = _read_text(DOMAIN_DOC)
    errors = check_vcxproj(vcx_text, disk)
    mirror_errors, mirror_files, mirror_cpp = check_mirror(bat_text, set(disk))
    errors.extend(mirror_errors)
    errors.extend(check_domains(doc))
    return errors, mirror_files, mirror_cpp


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Validate registration without writing the vcxproj.")
    args = parser.parse_args()
    disk = compilable_cpp()
    try:
        if not args.check:
            changed = sync_vcxproj(disk)
            if changed:
                print("updated Skeeto.Core.vcxproj ClCompile")
        bat_text, _bat_bom, _bat_crlf = _read_text(BUILD_BAT)
        vcx_text, _vcx_bom, _vcx_crlf = _read_text(VCXPROJ)
        errors, mirror_files, mirror_cpp = run_checks(bat_text, vcx_text, disk)
    except (RegistrationError, ValueError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print(
        f"core sources: vcxproj={len(disk)} disk={len(disk)} "
        f"mirror_files={mirror_files} mirror_cpp={mirror_cpp}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
