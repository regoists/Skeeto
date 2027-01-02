"""Report actual MSVC Core inputs and identifiable cross-domain object references.

Run after a Win32 build. This is advisory, not a link map or a read/write trace.
"""
import argparse
from collections import Counter, defaultdict
import json
import os
from pathlib import Path
import re
import subprocess

from check_core_dependencies import COMMENT_OR_LITERAL, collect, domain
from skeeto_core_paths import CORE, core_compile_paths, is_core_draft


def link_records(path):
    """Read MSBuild's tracking keys and their lines without assuming record order."""
    records = path.read_text("utf-16").splitlines()
    keys = [i for i, line in enumerate(records) if line.startswith("^")]
    for start, end in zip(keys, keys[1:] + [len(records)]):
        yield tuple(Path(x) for x in records[start][1:].split("|")), records[start + 1:end]


def compile_records(core, objects, files):
    logs = objects / "Skeeto.Core.tlog"
    # Both Cl.items and link.command can retain removed units. Identify the
    # link that produced this DLL before selecting any source or command.
    dll = objects / "skeeto.dll"
    writes = [key for key, outputs in link_records(logs / "link.write.1.tlog")
              if dll in map(Path, outputs)]
    if len(writes) != 1 or not dll.is_file():
        raise ValueError("expected one output record for the built Core DLL")
    linked = [path for path in writes[0] if path.suffix.lower() == ".obj"]
    active = set(linked)
    expected = {name for name in files if name.endswith(".cpp") and not is_core_draft(name)}
    units = {}
    for line in (logs / "Cl.items.tlog").read_text("utf-8-sig").splitlines():
        source, obj = map(Path, line.split(";"))
        unit = source.relative_to(core).as_posix()
        if unit not in expected and obj not in active and not source.exists():
            continue
        if unit in units:
            raise ValueError(f"duplicate compile record for {unit}")
        units[unit] = obj
    if expected != units.keys():
        raise ValueError(f"build and source units differ: {sorted(expected ^ units.keys())}")
    expected_objects = set(units.values())
    if active != expected_objects or len(linked) != len(units) or len(active) != len(units):
        raise ValueError("Core DLL link inputs do not match compiled objects")
    # link.read can omit a same-basename source move. Verify both the full
    # tracking key and the actual command arguments, including duplicates.
    matches = ["\n".join(lines) for key, lines in link_records(logs / "link.command.1.tlog")
               if key == writes[0]]
    if len(matches) != 1:
        raise ValueError("expected one link command matching current Core link inputs")
    args = re.findall(r'(?i)(?:^|\s)(?:"([^"\r\n]+\.obj)"|([^\s"]+\.obj))(?=\s|$)', matches[0])
    passed = [Path(a or b) for a, b in args]
    if set(passed) != expected_objects or len(passed) != len(units):
        raise ValueError("link inputs do not match compiled objects")
    # Equal sets can still link constructors in a different order and change
    # settings output. Compare arguments, not the tlog's tracking key.
    project = (core.parent / "Skeeto.Core.vcxproj").read_text(encoding="utf-8-sig")
    order = [name.removeprefix("core/") for name in core_compile_paths(project)]
    if passed != [units.get(name) for name in order]:
        raise ValueError("Core project, compiler and linker disagree on source order")
    paths = {str(core / name).upper(): name for name in files}
    times = {name: (core / name).stat().st_mtime_ns for name in files}
    inputs = {}
    unit = None
    prefix = str(core).upper() + os.sep
    for line in (logs / "CL.read.1.tlog").read_text("utf-16").splitlines():
        if line.startswith("^"):
            unit = paths.get(line[1:].upper())
            if unit in units:
                inputs[unit] = {unit}
        elif unit in units and line.upper().startswith(prefix):
            if line.upper() not in paths:
                raise ValueError(f"missing Core input for {unit}: {line}")
            inputs[unit].add(paths[line.upper()])
    linked_at = dll.stat().st_mtime_ns
    for unit, obj in units.items():
        if unit not in inputs or not obj.is_file():
            raise ValueError(f"missing read log or object for {unit}")
        built = obj.stat().st_mtime_ns
        if built > linked_at:
            raise ValueError(f"relink Core after changes to {unit}")
        stale = sorted(name for name in inputs[unit] if times[name] > built)
        if stale:
            raise ValueError(f"rebuild {unit} after changes to {stale}")
    return units, inputs


def symbols(units, nm):
    # Invoke once per batch. Short filenames keep the command independent of checkout depth.
    objects = {path.name: unit for unit, path in units.items()}
    names = sorted(objects)
    for i in range(0, len(names), 100):
        result = subprocess.run([nm, "-A", "--extern-only", *names[i:i+100]],
                                cwd=units[objects[names[i]]].parent,
                                check=True, capture_output=True, text=True, encoding="utf-8")
        for line in result.stdout.splitlines():
            obj, _, record = line.partition(":")
            fields = record.split()
            if len(fields) < 2 or obj not in objects:
                raise ValueError(f"unexpected llvm-nm record: {line}")
            kind, name = fields[-2:]
            if kind in ("U", "B", "D", "T", "R") and re.match(r"^\?[a-zA-Z_]", name):
                yield objects[obj], kind, name


def resolve(records):
    """Collect inter-unit references, including private links inside each domain."""
    definitions, uses = defaultdict(set), defaultdict(set)
    for unit, kind, name in records:
        if kind == "U":
            uses[name].add(unit)
        else:
            definitions[name].add((unit, kind))
    refs, unresolved = [], []
    for name, callers in sorted(uses.items()):
        targets = definitions[name]
        if len(targets) != 1:
            unresolved.append((name, len(targets), sorted(callers)))
            continue
        target, kind = next(iter(targets))
        for caller in sorted(callers):
            if caller != target:
                refs.append((caller, target, kind, name))
    return refs, unresolved


# The linker proves a reference. Only a header actually read by both compilers
# can establish a common contract. The spelling check is intentionally lexical:
# it cannot resolve overloads, shadowing, preprocessor branches or type aliases.
FUNCTION_DECL = re.compile(
    rb'(?:\b(?!(?:return|throw|case|new|delete|co_return|if|while|else|for|switch)\b)\w+\s+'
    rb'|[*&]\s*|(?<!-)>\s*)([A-Za-z_]\w*)\s*\('
)
EXTERN_NAME = re.compile(rb'\b([A-Za-z_]\w*)\s*(?=[\[;,]|\)\s*[\[(])')


def declaration_headers(core, inputs):
    headers = defaultdict(set)
    for path in sorted(set().union(*inputs.values())):
        if path.endswith(".cpp"):
            continue
        source = COMMENT_OR_LITERAL.sub(b" ", (core / path).read_bytes())
        source = re.sub(rb"\b__declspec\s*\([^)]*\)", b" ", source)
        for name in set(FUNCTION_DECL.findall(source)):
            headers[name.decode("ascii"), False].add(path)
        for group in re.findall(rb"\bextern\b[^;{}]+;", source):
            for name in EXTERN_NAME.findall(group):
                headers[name.decode("ascii"), True].add(path)
    return headers


def declaration_key(symbol):
    # MSVC ordinary named C++ symbols. @@3 is namespace-scope storage.
    return symbol[1:].partition("@")[0], symbol.partition("@@")[2].startswith("3")


def declaration_gaps(inputs, refs, headers):
    gaps = []
    for caller, owner, _, symbol in refs:
        declarations = headers.get(declaration_key(symbol), set())
        if not (declarations & inputs[owner] & inputs[caller]):
            gaps.append((caller, owner, symbol))
    return gaps


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", type=Path, help="write the per-unit report outside the source tree")
    parser.add_argument("--nm", default="llvm-nm")
    args = parser.parse_args()
    edges, *_ = collect(CORE)
    units, inputs = compile_records(CORE, CORE.parent / "obj/msbuild/core", edges)
    all_refs, unresolved = resolve(symbols(units, args.nm))
    gaps = declaration_gaps(inputs, all_refs, declaration_headers(CORE, inputs))
    print(f"{len(all_refs)} inter-unit references, {len(gaps)} without a shared declaration")
    refs = [ref for ref in all_refs if domain(ref[0]) != domain(ref[1])]
    included = {(domain(src), domain(dst)) for src, deps in edges.items() for dst in deps}
    indirect = Counter((domain(src), domain(dst)) for src, dst, *_ in refs
                       if (domain(src), domain(dst)) not in included)
    counts = Counter(kind for _, _, kind, _ in refs)
    data = {name for _, _, kind, name in refs if kind in ("B", "D")}
    reach = Counter(name for unit in inputs.values() for name in unit if not name.endswith(".cpp"))
    print(f"{len(units)} units, {len(refs)} cross-domain references, "
          f"{counts['T']} code, {counts['R']} read-only, {counts['B']+counts['D']} data "
          f"({len(data)} distinct), {len(unresolved)} unpaired or ambiguous names")
    print("No direct domain include:", ", ".join(f"{s}->{d} ({n})" for (s, d), n in sorted(indirect.items())))
    for name, count in sorted(reach.items(), key=lambda p: (-p[1], p[0]))[:15]:
        print(f"{count:4}  {name}")
    if args.json:
        report = {"inputs": {k: sorted(v) for k, v in inputs.items()},
                  "references": refs, "unresolved": unresolved,
                  "unit_reference_count": len(all_refs), "declaration_gaps": gaps}
        args.json.write_text(json.dumps(report, sort_keys=True, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
