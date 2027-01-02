"""Check named x86 Core imports, including calls without a header include."""
import _fixture_paths

from collections import defaultdict
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from check_core_dependencies import collect, ownership_violations
from measure_core_dependencies import compile_records, resolve
from measure_state_access import accesses, operand_access
from skeeto_core_paths import CORE
from test_support.msvc import build_env


def imports(units, env):
    """Use the build's MSVC tools. Storage classes are only needed by the LLVM report."""
    dumpbin = shutil.which("dumpbin.exe", path=env["PATH"])
    if not dumpbin:
        raise RuntimeError("MSVC dumpbin.exe is required to inspect the x86 build")
    objects = {path.name: unit for unit, path in units.items()}
    names = sorted(objects)
    if len(names) != len(units):
        raise ValueError("non-unique Core object names")
    for i in range(0, len(names), 32):
        group = names[i:i+32]
        directory = units[objects[group[0]]].parent
        raw = subprocess.check_output([dumpbin, "/nologo", "/symbols", *group],
                                      cwd=directory, env=env)
        # Each input has one file banner and a COFF symbol table. Ignore
        # mangled forms other than the named C++ symbols in the dependency report.
        seen = set()
        unit = None
        for line in raw.splitlines():
            if line.endswith(b".obj"):
                name = line.rsplit(b" ", 1)[-1].decode("ascii")
                if name in objects:
                    seen.add(name)
                    unit = objects[name]
            if b"External" not in line or b"| ?" not in line:
                continue
            entry, _, symbol = line.partition(b"| ")
            fields = entry.split()
            if not unit or len(fields) < 5 or not re.match(rb"\?[a-zA-Z_]", symbol):
                continue
            loc = fields[2]
            if loc == b"UNDEF" or loc.startswith(b"SECT"):
                yield unit, "U" if loc == b"UNDEF" else "defined", symbol.split(None, 1)[0].decode("ascii")
        if seen != set(group):
            raise ValueError(f"could not identify all dumpbin inputs: {sorted(set(group) ^ seen)}")


def violations(refs):
    edges = defaultdict(set)
    for src, dst, _, _ in refs:
        edges[src].add(dst)
    return ownership_violations(edges)


def negative_control(env):
    with tempfile.TemporaryDirectory(prefix="skeeto-ownership-") as tmp:
        folder = Path(tmp)
        (folder / "adapter.cpp").write_text("""
            extern volatile int status;
            void Repair();
            int Read() { return status; }
            void Tick() { Repair(); status = 4; }
            void Advance() { ++status; }
            volatile int* Address() { return &status; }
        """, encoding="ascii")
        (folder / "feature.cpp").write_text("void Repair() {} volatile int status;", encoding="ascii")
        subprocess.run([shutil.which("cl.exe", path=env["PATH"]), "/nologo", "/c",
                        "adapter.cpp", "feature.cpp"], cwd=folder, env=env, check=True, stdout=subprocess.PIPE)
        src, dst = "platform/adapter.cpp", "hud/feature.cpp"
        objects = {src: folder / "adapter.obj", dst: folder / "feature.obj"}
        refs, _ = resolve(imports(objects, env))
        calls = [ref for ref in refs if ref[3].startswith("?Repair@@")]
        if violations(calls) != [(src, dst)]:
            raise ValueError("missed a compiled Platform -> HUD call through a local declaration")
        for lower, higher in (
            ("bus/helpers/view.cpp", "settings/scale.cpp"),
            ("chapstats/report.cpp", "ui_main/archive.cpp"),
            ("view/edit.cpp", "ui_main/input.cpp"),
        ):
            remapped = [(lower, higher, kind, symbol) for _, _, kind, symbol in refs]
            for name in ("Repair", "status"):
                group = [r for r in remapped if r[3].startswith(f"?{name}@@")]
                if violations(group) != [(lower, higher)]:
                    raise ValueError(f"missed compiled dependency {lower} -> {higher} via {name}")
        names = {symbol for *_, symbol in refs if symbol.startswith("?status@@")}
        used = defaultdict(set)
        for symbol, unit, method, kind in accesses(objects, names, env):
            if unit == src:
                used[method.split("@")[0]].add(kind)
        if not (used["?Read"] == {"read"} and "write" in used["?Tick"]
                and used["?Address"] == {"address"}
                and used["?Advance"] in ({"update"}, {"read", "write"})):
            raise ValueError(f"misclassified compiled data accesses: {dict(used)}")
        assert operand_access(b"cmpxchg", b"[state]", 0) == "update"
        assert operand_access(b"cmp", b"[state]", 0) == "read"
        assert operand_access(b"unrecognized", b"[state]", 0) == "unknown"


def main():
    env = build_env()
    env["VSLANG"] = "1033"
    negative_control(env)
    units, _ = compile_records(CORE, CORE.parent / "obj/msbuild/core", collect(CORE)[0])
    refs, unmatched = resolve(imports(units, env))
    if not refs:
        raise ValueError("cannot validate an empty cross-domain object graph")
    print(f"{len(units)} compiled units, {len(refs)} cross-domain references, {len(unmatched)} unpaired names")
    blocked = set(violations(refs))
    for src, dst, _, symbol in refs:
        if (src, dst) in blocked:
            print(f"Forbidden compiled Core reference: {src} -> {dst} ({symbol})")
    return int(bool(blocked))


if __name__ == "__main__":
    raise SystemExit(main())
