"""Audit literal Core includes without evaluating preprocessor conditions."""
import argparse
from collections import Counter
from pathlib import PurePosixPath
import posixpath
import re

from skeeto_core_paths import CORE

SUFFIXES = {".cpp", ".h", ".inl", ".inc"}
DIRECTIVE = re.compile(
    rb'^[ \t]*#[ \t]*(?:(if|ifdef|ifndef|endif)\b|include[ \t]*"([^"\r\n]+)")',
    re.M,
)
# Ignore comments without recognizing include directives inside multiline literals.
COMMENT_OR_LITERAL = re.compile(
    rb'/\*[\s\S]*?\*/|//[^\r\n]*|R"([^ \t\r\n()\\]{0,16})\([\s\S]*?\)\1"'
    rb'|"(?:\\[\s\S]|[^"\\\r\n])*"|\'(?:\\[\s\S]|[^\'\\\r\n])*\''
)


def uncomment(source):
    def replace(match):
        value = match[0]
        if value.startswith(b"R\""):
            return re.sub(rb"[^\r\n]", b" ", value)
        if value.startswith(b"/"):
            return re.sub(rb"[^\r\n]", b" ", value)
        return value
    return COMMENT_OR_LITERAL.sub(replace, source.removeprefix(b"\xef\xbb\xbf"))


def domain(path):
    return path.partition("/")[0] if "/" in path else "(root)"


def collect(core):
    files = {p.relative_to(core).as_posix(): p for p in core.rglob("*")
             if p.is_file() and p.suffix in SUFFIXES}
    edges = {name: set() for name in files}
    unconditional = {name: set() for name in files}
    bridges, noncanonical = set(), set()
    for name, file in sorted(files.items()):
        depth = 0
        for match in DIRECTIVE.finditer(uncomment(file.read_bytes())):
            conditional, name_bytes = match.groups()
            if conditional:
                depth = max(0, depth - 1) if conditional == b"endif" else depth + 1
                continue
            spelling = name_bytes.decode("utf-8")
            include = spelling.replace("\\", "/")
            # Quoted includes check the including file's directory before /I.
            target = posixpath.normpath(str(PurePosixPath(name).parent / include))
            if target not in files:
                target = posixpath.normpath(include)
                if target not in files:
                    continue
            if spelling != target:
                noncanonical.add((name, spelling, target))
            edges[name].add(target)
            if not depth:
                unconditional[name].add(target)
            if (target.endswith("_bus_externs.h") and domain(name) != "bus"
                    and domain(name) != domain(target)):
                bridges.add((name, target))
    return edges, sorted(bridges), sorted(noncanonical), unconditional


# This is intentionally narrower than a full domain allowlist. Keep this
# legacy exact edge isolated rather than allowing all Shared -> HUD imports.
LEGACY_SHARED = ("shared/skeeto_survivor_glow_palette.h", "hud/satellite/skeeto_hud.h")


def ownership_violations(edges):
    violations = []
    for src, targets in edges.items():
        for dst in targets:
            if (domain(src) == "shared" and domain(dst) != "shared"
                    and not dst.startswith("bus/helpers/") and (src, dst) != LEGACY_SHARED):
                violations.append((src, dst))
            elif domain(src) == "platform" and domain(dst) not in {"platform", "shared", "bus", "(root)"}:
                violations.append((src, dst))
    return sorted(violations)


def cycle_examples(edges):
    """One witness per DFS back-edge, not an exhaustive cycle enumeration."""
    visited = set()
    active = {}
    stack = []
    cycles = []

    def visit(name):
        visited.add(name)
        active[name] = len(stack)
        stack.append(name)
        for target in sorted(edges[name]):
            if target in active:
                cycles.append(stack[active[target]:] + [target])
            elif target not in visited:
                visit(target)
        stack.pop()
        del active[name]

    for name in sorted(edges):
        if name not in visited:
            visit(name)
    return cycles


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="Fail on noncanonical paths, forbidden ownership edges or unconditional literal cycles.")
    args = parser.parse_args()
    edges, bridges, noncanonical, unconditional = collect(CORE)
    violations = ownership_violations(edges)
    hard_cycles = cycle_examples(unconditional)
    for src, dst in violations:
        print(f"Forbidden Core ownership edge: {src} -> {dst}")
    for cycle in hard_cycles:
        print("Unconditional literal include cycle: " + " -> ".join(cycle))
    for src, spelling, target in noncanonical:
        print(f"Non-canonical Core include: {src} -> {spelling}; use {target}")
    for src, dst in bridges:
        print(f"Cross-domain bus extern: {src} -> {dst}")
    if not args.check:
        domains = Counter((domain(src), domain(dst)) for src, targets in edges.items()
                          for dst in targets if domain(src) != domain(dst))
        for (src, dst), count in sorted(domains.items()):
            print(f"{src:12} -> {dst:12} {count:3} file edges")
        cycles = cycle_examples(edges)
        print(f"{len(cycles)} cycle witnesses (static includes; conditions not evaluated)")
        for cycle in cycles:
            print("  " + " -> ".join(cycle))
    print(f"{len(edges)} files; {sum(map(len, edges.values()))} local include edges; "
          f"{len(bridges)} cross-domain bus extern edges; "
          f"{len(noncanonical)} non-canonical includes")
    return int(args.check and bool(bridges or noncanonical or violations or hard_cycles))


if __name__ == "__main__":
    raise SystemExit(main())
