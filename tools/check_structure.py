"""Ratchet gate against structural decay in src/skeeto/core.

The budget is a tripwire, not a split recipe. When it fails, move the new
responsibility to its real owner. Do not split a file by line count or prefix.

  python tools/check_structure.py             check
  python tools/check_structure.py --ratchet   lower budgets after cleanup
  python tools/check_structure.py --self-test

Raising a budget is a deliberate hand edit of structure_budget.json with a
non-empty "reason", visible in review. --ratchet never raises anything.
"""

import argparse
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
BUDGET = ROOT / "tools/structure_budget.json"
NEW_FILE_LIMIT = 1000
STEP = 25
# Generated catalogs, translated string tables and baked art are data.
DATA = re.compile(r"(\.generated\.inc|skeeto_ui_en\.inc|_font\.h|_artwork\.(cpp|h))$")
EXTERN = re.compile(r'^\s*extern\s+(?!"C")', re.M)


def measure(core):
    lines, externs = {}, {}
    for path in sorted(core.rglob("*")):
        if path.suffix not in (".cpp", ".h", ".inc") or DATA.search(path.name):
            continue
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        name = path.relative_to(core).as_posix()
        lines[name] = len(text.splitlines())
        count = len(EXTERN.findall(text))
        if count:
            externs[name] = count
    return lines, externs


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
    if args.ratchet:
        budget = ratchet(lines, externs, budget)
        write(budget)
    missing = [n for n, e in budget["files"].items() if not e.get("reason", "").strip()]
    problems = [f"{n}: budget needs a reason" for n in missing] + check(lines, externs, budget)
    if problems:
        sys.exit("structure gate failed:\n  " + "\n  ".join(problems))
    print(f"structure gate passed: {len(budget['files'])} oversized files, "
          f"{sum(externs.values())} extern declarations")


if __name__ == "__main__":
    main()
