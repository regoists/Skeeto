"""Check x86 Core inputs and imports, including header-only uses and calls without a header."""
import _fixture_paths

from collections import defaultdict
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from check_core_dependencies import bus_extern_violations, collect, ownership_violations
from measure_core_dependencies import (
    compile_records, declaration_gaps, declaration_headers, declaration_key, resolve,
)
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


def input_violations(inputs):
    # An inline definition or a macro can reach a TU without a named COFF
    # reference. CL.read records each TU's inputs, so an out-of-line call
    # does not bring the callee's private includes into the caller.
    blocked = set(ownership_violations(inputs)) | set(bus_extern_violations(inputs))
    return [f"Forbidden compiled Core input: {src} -> {dst}" for src, dst in sorted(blocked)]


# The data definitions exposed by these interfaces own all direct stores.
# Derive the names and their consumers from the current build, so a new field
# in any of these publications gets the same policy without editing a list.
PUBLICATIONS = {
    "bus/skeeto_paint_pawn.h",
    "bus/skeeto_paint_snapshot.h",
    "bus/skeeto_paint_thread.h",
    "bus/skeeto_world_state.h",
    "nativeui/skeeto_nativeui_settings.h",
    "nativeui/skeeto_nativeui_runtime.h",
    "clientux/combat/skeeto_hit_feedback.h",
}


def foreign_stores(units, refs, headers, publications, env):
    owners, users = {}, {}
    for src, dst, _, symbol in refs:
        key = declaration_key(symbol)
        if key[1] and headers.get(key, set()) & publications:
            owners[symbol] = dst
            users[src] = units[src]
    unused = publications - {path for symbol in owners for path in headers[declaration_key(symbol)]}
    if unused:
        raise ValueError(f"no compiled data publications found in {sorted(unused)}")
    stores = set()
    for symbol, unit, function, kind in accesses(users, owners, env):
        if unit != owners[symbol] and kind in ("write", "update"):
            stores.add((unit, owners[symbol], symbol, function))
    return sorted(stores)


def negative_control(env):
    with tempfile.TemporaryDirectory(prefix="skeeto-ownership-") as tmp:
        # Hosted Windows runners can expose TEMP through an 8.3 alias.
        # /sourceDependencies emits the expanded path.
        folder = Path(tmp).resolve()
        # These private headers declare the same names independently. A
        # comment, quoted declaration or actual call is no substitute.
        for name in ("local.h", "private.h"):
            (folder / name).write_text("void Repair(); extern volatile int status;", encoding="ascii")
        (folder / "common.h").write_text("""
            /* void Repair(); extern volatile int status; */
            static const char* sample = R"txt(void Repair(); extern volatile int status;)txt";
            inline int Invoke(int (*Repair)()) { return Repair(); }
            extern const int (&table)[2];
            int Sum(int);
        """, encoding="ascii")
        (folder / "published.h").write_text("extern volatile int frame;", encoding="ascii")
        src, dst, peer = "platform/adapter.cpp", "hud/feature.cpp", "hud/observer.cpp"
        for unit in (src, dst, peer):
            (folder / unit).parent.mkdir(exist_ok=True)
        (folder / src).write_text("""
            #include "local.h"
            #include "common.h"
            #include "published.h"
            int Read() { return status + frame; }
            void Tick() { Repair(); status = 4; frame = Sum(table[0]); }
            void Advance() { ++status; ++frame; }
            volatile int* Address() { return &status; }
        """, encoding="ascii")
        (folder / dst).write_text("""
            #include "private.h"
            #include "common.h"
            #include "published.h"
            void Repair() {}
            volatile int status, frame;
            static const int values[2] = {1, 2};
            const int (&table)[2] = values;
            int Sum(int v) { frame = v; return v + 1; }
        """, encoding="ascii")
        (folder / peer).write_text("""
            #include "local.h"
            #include "published.h"
            int Observe() { Repair(); return frame; }
        """, encoding="ascii")

        # The literal includes are legal. Only the compiler sees the menu
        # macro and whether the platform TU actually reads the widget.
        # Preview must not inherit the menu's private bus declarations.
        reader, preview, owner = "platform/labels.cpp", "view/preview.cpp", "menu/draw.cpp"
        fixtures = {
            "shared/scale.h": "constexpr int scale = 2;",
            "hud/layout.h": "constexpr int height = 12;",
            "bus/labels.inl": '#include "shared/scale.h"\n#include "hud/layout.h"\n'
                              '#if 0\n#include "menu/widget.h"\n#endif\n',
            "menu/tint.h": "constexpr int tint = 5;",
            "menu/private_bus_externs.h": "extern bool editing;",
            "menu/widget.h": '#include "menu/private_bus_externs.h"\n',
            reader: '#include "bus/labels.inl"\n#define TINT <menu/tint.h>\n#include TINT\n'
                    'int Label() { return height * scale + tint; }\n',
            preview: '#include "menu/widget.h"\nbool Preview() { return sizeof(editing) == 1; }\n',
            owner: '#include "menu/widget.h"\n#include "bus/labels.inl"\n'
                   'int Draw() { return sizeof(editing) + height * scale; }\n',
        }
        for name, code in fixtures.items():
            file = folder / name
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text(code, encoding="ascii")

        edges, bridges, noncanonical, _, missing_inputs = collect(folder)
        if ownership_violations(edges) or bridges or noncanonical or missing_inputs:
            raise ValueError("the compiler-input control should pass the literal include checks")
        objects, inputs = {}, {}
        for unit in (src, dst, peer, reader, preview, owner):
            obj = Path(unit).with_suffix(".obj").name
            subprocess.run([shutil.which("cl.exe", path=env["PATH"]), "/nologo", "/c",
                            "/I.", f"/Fo{obj}", "/sourceDependencies", "deps.json", unit],
                           cwd=folder, env=env, check=True, stdout=subprocess.PIPE)
            objects[unit] = folder / obj
            report = json.loads((folder / "deps.json").read_text(encoding="utf-8-sig"))
            includes = ((folder / h).resolve() for h in report["Data"]["Includes"])
            inputs[unit] = {path.relative_to(folder).as_posix() for path in includes if path.is_relative_to(folder)}
            inputs[unit].add(unit)
        refs, _ = resolve(imports(objects, env))
        if any(caller in (reader, preview, owner) for caller, *_ in refs):
            raise ValueError("header-only control unexpectedly depends on a compiled symbol")
        expected = [
            f"Forbidden compiled Core input: {reader} -> hud/layout.h",
            f"Forbidden compiled Core input: {reader} -> menu/tint.h",
            f"Forbidden compiled Core input: {preview} -> menu/private_bus_externs.h",
        ]
        errors = input_violations(inputs)
        if errors != expected:
            raise ValueError(f"missed a private input or blocked a legal indirect include: {errors}")
        headers = declaration_headers(folder, inputs)
        missing = {(a, b, declaration_key(sym)[0]) for a, b, sym in declaration_gaps(inputs, refs, headers)}
        if missing != {(src, dst, "Repair"), (src, dst, "status"), (peer, dst, "Repair")}:
            raise ValueError(f"failed to distinguish common and local declarations: {missing}")
        stores = foreign_stores(objects, refs, headers, {"published.h"}, env)
        bad = {(a, b, declaration_key(sym)[0], func.split("@")[0]) for a, b, sym, func in stores}
        if bad != {(src, dst, "frame", "?Tick"), (src, dst, "frame", "?Advance")}:
            raise ValueError(f"missed a foreign write or flagged a reader: {stores}")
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
    units, inputs = compile_records(CORE, CORE.parent / "obj/msbuild/core", collect(CORE)[0])
    refs, unmatched = resolve(imports(units, env))
    if not refs:
        raise ValueError("cannot validate an empty inter-unit object graph")
    headers = declaration_headers(CORE, inputs)
    gaps = declaration_gaps(inputs, refs, headers)
    stores = foreign_stores(units, refs, headers, PUBLICATIONS, env)
    print(f"{len(units)} compiled units, {len(refs)} inter-unit references, {len(unmatched)} unpaired names")
    for src, dst, symbol in gaps:
        print(f"Missing common Core declaration: {src} -> {dst} ({symbol})")
    for src, dst, symbol, function in stores:
        print(f"Foreign Core store: {src} in {function} writes {symbol} owned by {dst}")
    bad_inputs = input_violations(inputs)
    for error in bad_inputs:
        print(error)
    blocked = set(violations(refs))
    for src, dst, _, symbol in refs:
        if (src, dst) in blocked:
            print(f"Forbidden compiled Core reference: {src} -> {dst} ({symbol})")
    return int(bool(blocked or bad_inputs or gaps or stores))


if __name__ == "__main__":
    raise SystemExit(main())
