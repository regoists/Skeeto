"""Ratchet gate against structural decay in src/skeeto/core.

The budget is a tripwire, not a split recipe. When it fails, move the new
responsibility to its real owner. Do not split a file by line count or prefix.

  python tools/check_structure.py             check
  python tools/check_structure.py --ratchet   lower budgets after cleanup
  python tools/check_structure.py --self-test

Broad headers (reached by more than a quarter of the translation units) are
budgeted by size: every line added there is recompiled and exposed widely, even
when the extern total does not move.

Raising a budget is a deliberate hand edit of structure_budget.json with a
non-empty "reason", visible in review. --ratchet never raises anything.
"""

import argparse
import json
from pathlib import Path
import re
import sys
import tempfile

from check_core_dependencies import collect

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
BUDGET = ROOT / "tools/structure_budget.json"
NEW_FILE_LIMIT = 1000
STEP = 25
SOURCES = (".cpp", ".h", ".inc", ".inl")
BROAD_SHARE = 0.25
BROAD_NEW_LIMIT = 200
# Generated catalogs, translated string tables and baked art are data.
DATA = re.compile(r"(\.generated\.inc|skeeto_ui_en\.inc|_font\.h|_artwork\.(cpp|h))$")
EXTERN = re.compile(r'^\s*extern\s+(?!"C")', re.M)


def measure(core):
    lines, externs = {}, {}
    for path in sorted(core.rglob("*")):
        if path.suffix not in SOURCES or DATA.search(path.name):
            continue
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        name = path.relative_to(core).as_posix()
        lines[name] = len(text.splitlines())
        count = len(EXTERN.findall(text))
        if count:
            externs[name] = count
    return lines, externs


def broad_headers(core, lines):
    """{header: (reaching TUs, total TUs, lines)} for headers most builds pull in."""
    edges = collect(core)[0]
    units = [name for name in edges if name.endswith(".cpp")]
    reach = {}
    for unit in units:
        seen, stack = set(), [unit]
        while stack:
            for target in edges[stack.pop()]:
                if target not in seen:
                    seen.add(target)
                    stack.append(target)
        for name in seen:
            reach[name] = reach.get(name, 0) + 1
    return {name: (count, len(units), lines[name]) for name, count in reach.items()
            if name in lines and count > len(units) * BROAD_SHARE}


def check_broad(broad, budget):
    problems = []
    entries = budget.get("broad_headers", {})
    for name, (count, total, size) in sorted(broad.items()):
        entry = entries.get(name)
        limit = entry["lines"] if entry else BROAD_NEW_LIMIT
        if size > limit:
            problems.append(f"{name}: {size} lines exceeds {limit} for a header reached by "
                            f"{count}/{total} translation units; declare it in the owner's narrow header")
    return problems


def broad_entries(broad, reason):
    return {name: {"lines": rounded(size), "reason": reason}
            for name, (_, _, size) in sorted(broad.items()) if size > BROAD_NEW_LIMIT}


def ratchet_broad(broad, budget):
    budget["broad_headers"] = {
        name: dict(entry, lines=min(entry["lines"], rounded(broad[name][2])))
        for name, entry in budget.get("broad_headers", {}).items()
        if name in broad and broad[name][2] > BROAD_NEW_LIMIT}
    return budget


def rounded(value):
    return (value + STEP - 1) // STEP * STEP


def check(lines, externs, budget):
    problems = []
    files = budget["files"]
    for name, count in lines.items():
        entry = files.get(name)
        if entry is None:
            if count > NEW_FILE_LIMIT:
                problems.append(f"{name}: {count} lines exceeds {NEW_FILE_LIMIT} for an unbudgeted file")
        elif count > entry["lines"]:
            problems.append(f"{name}: {count} lines exceeds its budget {entry['lines']}; "
                            "put the new responsibility in its own owner")
    for name in files:
        if name not in lines:
            problems.append(f"{name}: budgeted file no longer exists; run --ratchet")
    total = sum(externs.values())
    if total > budget["externs"]["total"]:
        worst = ", ".join(f"{n}={c}" for n, c in sorted(externs.items(), key=lambda i: -i[1])[:5])
        problems.append(f"extern declarations grew to {total} (budget {budget['externs']['total']}); "
                        f"use the owner's narrow header instead. Largest: {worst}")
    return problems


def ratchet(lines, externs, budget):
    files = {}
    for name, entry in budget["files"].items():
        if name in lines and lines[name] > NEW_FILE_LIMIT:
            entry["lines"] = min(entry["lines"], rounded(lines[name]))
            files[name] = entry
    budget["files"] = files
    budget["externs"]["total"] = min(budget["externs"]["total"], sum(externs.values()))
    return budget


def initial(lines, externs):
    return {
        "files": {name: {"lines": rounded(count), "reason": "existing debt at gate introduction"}
                  for name, count in lines.items() if count > NEW_FILE_LIMIT},
        "externs": {"total": sum(externs.values()), "reason": "existing debt at gate introduction"},
    }


def self_test():
    budget = {"files": {"a.cpp": {"lines": 1200, "reason": "x"}}, "externs": {"total": 1, "reason": "x"}}
    assert not check({"a.cpp": 1200, "b.cpp": 1000}, {"a.cpp": 1}, budget)
    assert len(check({"a.cpp": 1201, "b.cpp": 1001}, {"a.cpp": 2}, budget)) == 3
    assert check({"b.cpp": 1}, {}, budget)  # deleted owner must leave the budget
    assert ratchet({"a.cpp": 1101}, {}, json.loads(json.dumps(budget)))["files"]["a.cpp"]["lines"] == 1125
    assert ratchet({"a.cpp": 2000}, {"a.cpp": 9}, json.loads(json.dumps(budget))) == budget
    assert not ratchet({"a.cpp": 900}, {}, budget)["files"]
    with tempfile.TemporaryDirectory() as directory:
        core = Path(directory)
        declarations = "extern int a;\n"
        for name in ("hand.inl", "hand.h", "table.generated.inc", "skeeto_ui_en.inc",
                     "x_font.h", "x_artwork.cpp", "x_artwork.h", "notes.txt"):
            (core / name).write_text(declarations, encoding="utf-8")
        lines, externs = measure(core)
        assert sorted(lines) == ["hand.h", "hand.inl"]  # only real data is exempt
        assert sum(externs.values()) == 2
        (core / "hand.h").write_text("int f();\n" * 250, encoding="utf-8")
        for i in range(4):
            (core / f"u{i}.cpp").write_text('#include "hand.inl"\n' if i else "", encoding="utf-8")
        (core / "hand.inl").write_text('#include "hand.h"\n', encoding="utf-8")
        lines, externs = measure(core)
        broad = broad_headers(core, lines)
        assert broad["hand.h"] == (3, 5, 250)  # reach follows INL; x_artwork.cpp is a unit too
        # A shared header can grow while the extern total stays put.
        held = {"broad_headers": {"hand.h": {"lines": 250, "reason": "x"}}}
        assert not check_broad(broad, held)
        (core / "hand.h").write_text("int f();\n" * 251, encoding="utf-8")
        grown_lines, grown_externs = measure(core)
        assert grown_externs == externs
        assert check_broad(broad_headers(core, grown_lines), held)
        assert check_broad(broad, {})  # a new large broad header needs a decision
        assert ratchet_broad(broad, {"broad_headers": {"gone.h": {"lines": 500, "reason": "x"}}}) == {
            "broad_headers": {}}
    print("PASS structure gate self-test")


def write(budget):
    BUDGET.write_text(json.dumps(budget, indent=2) + "\n", encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ratchet", action="store_true")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    lines, externs = measure(CORE)
    if not BUDGET.exists():
        if not args.ratchet:
            sys.exit("structure_budget.json is missing")
        write(initial(lines, externs))
    budget = json.loads(BUDGET.read_text(encoding="utf-8"))
    broad = broad_headers(CORE, lines)
    if args.ratchet:
        if "broad_headers" not in budget:
            budget["broad_headers"] = broad_entries(broad, "existing reach at gate extension")
        budget = ratchet_broad(broad, ratchet(lines, externs, budget))
        write(budget)
    entries = {**budget["files"], **budget.get("broad_headers", {})}
    missing = [n for n, e in entries.items() if not e.get("reason", "").strip()]
    problems = ([f"{n}: budget needs a reason" for n in missing] + check(lines, externs, budget)
                + check_broad(broad, budget))
    if problems:
        sys.exit("structure gate failed:\n  " + "\n  ".join(problems))
    print(f"structure gate passed: {len(budget['files'])} oversized files, "
          f"{sum(externs.values())} extern declarations")
    print("broad headers (TUs reaching / total, lines):")
    for name, (count, total, size) in sorted(broad.items(), key=lambda i: (-i[1][0], i[0])):
        print(f"  {count:4}/{total} {size:5}  {name}")


if __name__ == "__main__":
    main()
