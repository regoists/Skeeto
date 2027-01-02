"""Locate direct accesses to shared writable storage in a Skeeto Win32 build.

COFF symbols can name a data dependency even if the code only reads it.
Classify symbolic operands in the compiler's own objects. An address may be
passed to another function, stored in a table, or used for an atomic. Review
these sites in source. Neither absence of stores nor a count proves safety.
"""

import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import re
import shutil
import subprocess

from check_core_dependencies import collect, domain
from measure_core_dependencies import compile_records, symbols
from skeeto_core_paths import CORE
from test_support.msvc import build_env

SYMBOL = re.compile(rb"\?[a-zA-Z_]\w*@[\w?$@]*")
INSTRUCTION = re.compile(rb"^\s*[a-fA-F0-9]+:\s+(?:lock\s+)?(\w+)\s+(.+)")
# Only classify operations whose memory operand role is known. Leave unfamiliar
# instructions visible in the report instead of assuming they are reads.
UPDATES = set(b"add sub inc dec and or xor adc sbb not neg shl shr sar rol ror bts btr btc xadd cmpxchg".split())
READS = set(b"cmp test bt push call jmp fld fild fadd fmul fsub fdiv movzx movsx imul".split())
STORES = set(b"pop fst fstp fist fistp".split())


def operand_access(operation, operand, position):
    if operation == b"lea" or b"offset " in operand:
        return "address"
    if b"[" not in operand:
        return "unknown"
    if operation == b"xchg" or (position == 0 and (operation in UPDATES or operation.startswith(b"cmpxchg"))):
        return "update"
    if operation in STORES or operation.startswith(b"set"):
        return "write"
    if operation in READS or operation.startswith((b"cmov", b"cmpxchg")):
        return "read"
    if operation.startswith((b"mov", b"vmov")):
        return "read" if position else "write"
    if position and (operation in UPDATES or operation.endswith((b"ss", b"sd", b"ps", b"pd"))):
        return "read"
    return "unknown"


def scan(data, objects, wanted):
    """Yield (symbol, unit, function, access) for direct symbolic operands."""
    unit = None
    function = ""
    seen = set()
    for line in data.splitlines():
        if line.startswith(b"Dump of file "):
            unit = objects[line[len(b"Dump of file "):].strip().decode("ascii")]
            function = ""
            seen.add(unit)
        elif line.startswith(b"?") and line.endswith(b":"):
            function = line.split(None, 1)[0].decode("ascii", "replace")
        elif unit and b"?" in line:
            match = INSTRUCTION.match(line)
            if not match:
                continue
            op, args = match.groups()
            for position, operand in enumerate(args.split(b",")):
                for symbol in SYMBOL.findall(operand):
                    name = symbol.decode("ascii")
                    if name in wanted:
                        yield name, unit, function, operand_access(op, operand, position)
    if seen != set(objects.values()):
        raise ValueError(f"Missing disassembly for {sorted(set(objects.values()) - seen)}")


def accesses(units, wanted, env):
    dumpbin = shutil.which("dumpbin.exe", path=env["PATH"])
    if not dumpbin:
        raise RuntimeError("MSVC dumpbin.exe is required")
    names = sorted(units)
    for start in range(0, len(names), 24):
        batch = names[start:start+24]
        objects = {units[name].name: name for name in batch}
        if len(batch) != len(objects):
            raise ValueError("Expected unique object names")
        raw = subprocess.check_output([dumpbin, "/nologo", "/disasm:nobytes", *objects],
                                      cwd=units[batch[0]].parent, env={**env, "VSLANG": "1033"})
        yield from scan(raw, objects, wanted)


def measure(units, records, env):
    owners, users = defaultdict(set), defaultdict(set)
    for unit, kind, symbol in records:
        if kind in ("B", "D"):
            owners[symbol].add(unit)
        elif kind == "U":
            users[symbol].add(unit)
    report = {}
    for name, definitions in sorted(owners.items()):
        if len(definitions) != 1 or not users[name]:
            continue
        owner, = definitions
        report[name] = {"owner": owner, "sites": {unit: {} for unit in sorted(users[name] | {owner})}}
    for symbol, unit, function, kind in accesses(units, report, env):
        sites = report[symbol]["sites"].setdefault(unit, {})
        kinds = sites.setdefault(function, Counter())
        kinds[kind] += 1
    return report


def summarize(report):
    external, writers, unresolved = 0, Counter(), 0
    kinds = Counter()
    for name, info in report.items():
        for unit, methods in info["sites"].items():
            if unit == info["owner"]:
                continue
            external += domain(unit) != domain(info["owner"])
            unresolved += not methods
            used = set()
            for counts in methods.values():
                used.update(counts)
            kinds.update(used)
            if used.intersection({"write", "update"}):
                writers[name] += 1
    print(f"{len(report)} shared data symbols, {external} cross-domain references")
    print(f"Non-owner (unit, symbol) pairs by direct access (overlap possible): {dict(sorted(kinds.items()))}")
    print(f"{unresolved} pairs without classified instruction sites, including data initializers")
    multiple = Counter()
    for info in report.values():
        units = [unit for unit, functions in info["sites"].items()
                 if any(counts.get("write") or counts.get("update") for counts in functions.values())]
        if len(units) > 1:
            multiple["units"] += 1
        if len({domain(unit) for unit in units}) > 1:
            multiple["domains"] += 1
    print(f"Multiple direct writers in {multiple['units']} symbols, "
          f"including {multiple['domains']} across domains")
    print(f"{len(writers)} symbols with direct writes outside their definition unit, "
          f"{writers.total()} writer pairs")
    for symbol, count in writers.most_common(15):
        print(f"{count:3}  {symbol[1:].partition('@')[0]}  {report[symbol]['owner']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", type=Path, default=CORE, help="Core directory of the Win32 build")
    parser.add_argument("--nm", default="llvm-nm")
    parser.add_argument("--json", type=Path, help="Save the per-function evidence outside the checkout")
    args = parser.parse_args()
    core = args.core.resolve()
    units, _ = compile_records(core, core.parent / "obj/msbuild/core", collect(core)[0])
    report = measure(units, symbols(units, args.nm), build_env())
    summarize(report)
    if args.json:
        args.json.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
