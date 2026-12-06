"""Audit literal Core includes without evaluating preprocessor conditions."""
import argparse
from collections import Counter
from pathlib import PurePosixPath
import posixpath
import re

from skeeto_core_paths import CORE

INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*"([^"\r\n]+)"', re.M)
SUFFIXES = {".cpp", ".h", ".inl", ".inc"}


def domain(path):
    return path.partition("/")[0] if "/" in path else "(root)"


def collect(core):
    files = {p.relative_to(core).as_posix(): p for p in core.rglob("*")
             if p.is_file() and p.suffix in SUFFIXES}
    edges = {name: set() for name in files}
    bridges, noncanonical = set(), set()
    for name, file in sorted(files.items()):
        for match in INCLUDE.finditer(file.read_bytes()):
            spelling = match[1].decode("utf-8")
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
            if (target.endswith("_bus_externs.h") and domain(name) != "bus"
                    and domain(name) != domain(target)):
                bridges.add((name, target))
    return edges, sorted(bridges), sorted(noncanonical)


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
                        help="Fail on non-Core-relative includes or cross-domain bus externs.")
    args = parser.parse_args()
    edges, bridges, noncanonical = collect(CORE)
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
    return int(args.check and bool(bridges or noncanonical))


if __name__ == "__main__":
    raise SystemExit(main())
