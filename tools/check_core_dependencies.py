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
    noncanonical, missing = set(), set()
    domains = {domain(name) for name in files} - {"(root)"}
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
                    # SDK headers and other external includes are outside this graph.
                    # A deleted Core header must not look like a removed dependency.
                    if domain(target) in domains:
                        missing.add((name, spelling))
                    continue
            if spelling != target:
                noncanonical.add((name, spelling, target))
            edges[name].add(target)
            if not depth:
                unconditional[name].add(target)
    return edges, bus_extern_violations(edges), sorted(noncanonical), unconditional, sorted(missing)


def bus_extern_violations(edges):
    return sorted((src, dst) for src, targets in edges.items() for dst in targets
                  if dst.endswith("_bus_externs.h") and domain(src) not in {"bus", domain(dst)})


def ownership_violations(edges):
    violations = []
    for src, targets in edges.items():
        for dst in targets:
            if (domain(src) == "shared" and domain(dst) != "shared"
                    and not dst.startswith("bus/helpers/")):
                violations.append((src, dst))
            elif domain(src) == "platform" and domain(dst) not in {"platform", "shared", "bus", "(root)"}:
                violations.append((src, dst))
            elif src.startswith("bus/helpers/") and domain(dst) not in {"bus", "platform", "shared"}:
                violations.append((src, dst))
            elif domain(src) in {"chapstats", "view"} and domain(dst) == "ui_main":
                violations.append((src, dst))
    return sorted(violations)


def netvar_violations(core, edges):
    """Raw offsets belong to the engine adapter and files which actually use them."""
    owner = "bus/engine/skeeto_netvars.h"
    violations = []
    for name, includes in sorted(edges.items()):
        if name == owner:
            continue
        source = (core / name).read_bytes()
        if owner not in includes and b"g_off" not in source:
            continue
        code = COMMENT_OR_LITERAL.sub(b" ", source)
        if re.search(rb"\bextern\s+int\s+g_off\w+", code):
            violations.append(f"{name} redeclares engine offsets")
        if owner in includes and not re.search(
                rb"\b(?:g_off\w+|ClientReadTempHealth|SkeetoResolveNetvars)\b", code):
            violations.append(f"{name} imports netvars without using them")
    return violations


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
                        help="Fail on missing or noncanonical paths, forbidden ownership edges or unconditional literal cycles.")
    args = parser.parse_args()
    edges, bridges, noncanonical, unconditional, missing = collect(CORE)
    violations = ownership_violations(edges)
    offsets = netvar_violations(CORE, edges)
    for error in offsets:
        print(error)
    hard_cycles = cycle_examples(unconditional)
    for src, spelling in missing:
        print(f"Missing Core include: {src} -> {spelling}")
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
    return int(args.check and bool(missing or bridges or noncanonical or violations or offsets or hard_cycles))


if __name__ == "__main__":
    raise SystemExit(main())
