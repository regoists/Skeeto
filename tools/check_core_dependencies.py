"""Audit literal Core includes without evaluating preprocessor conditions."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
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
    bridges = []
    for name, file in sorted(files.items()):
        for match in INCLUDE.finditer(file.read_bytes()):
            target = match[1].decode("utf-8")
            if target not in files:
                relative = (PurePosixPath(name).parent / target).as_posix()
                if relative not in files:
                    continue
                target = relative
            edges[name].add(target)
            if (target.endswith("_bus_externs.h") and domain(name) != "bus"
                    and domain(name) != domain(target)):
                bridges.append((name, target))
    return edges, sorted(set(bridges))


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
                        help="Fail only on business-to-other-domain bus extern includes.")
    args = parser.parse_args()
    edges, bridges = collect(CORE)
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
          f"{len(bridges)} cross-domain bus extern edges")
    return int(args.check and bool(bridges))


if __name__ == "__main__":
    raise SystemExit(main())
