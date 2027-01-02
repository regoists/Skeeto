"""Cover Core include spelling and bridge resolution in a temporary tree."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from contextlib import redirect_stdout
from io import StringIO
from unittest.mock import patch
import sys

import check_core_dependencies as audit
from measure_core_dependencies import compile_records, resolve
from check_core_dependencies import collect, cycle_examples, ownership_violations


def compiled_dependencies():
    # A local forward declaration bypasses a literal include check.
    name = "?RequestRepair@@YAXXZ"
    caller, target = "platform/adapter.cpp", "hud/stock.cpp"
    refs, unknown = resolve([(caller, "U", name), (caller, "U", name), (target, "T", name),
                             (caller, "U", "?External@@YAXXZ")])
    assert refs == [(caller, target, "T", name)]
    assert unknown == [("?External@@YAXXZ", 0, [caller])]
    assert ownership_violations({caller: {target}}) == [(caller, target)]
    # Rendering and storage consume engine output. Dependencies in the other
    # direction would make these components own UI state again.
    for lower, upper in (
        ("bus/helpers/view.cpp", "hud/scale.h"),
        ("bus/helpers/network.cpp", "clientux/listen.h"),
        ("bus/helpers/sound.cpp", "settings/audio.h"),
        ("view/input.cpp", "ui_main/editor.h"),
        ("chapstats/report.cpp", "ui_main/battle.h"),
    ):
        assert ownership_violations({lower: {upper}}) == [(lower, upper)]
        assert not ownership_violations({upper: {lower}})
    with TemporaryDirectory(prefix="skeeto-dependency-objects-") as temp:
        root = Path(temp) / "core"
        root.mkdir()
        (root.parent / "Skeeto.Core.vcxproj").write_text(
            '<Project><ItemGroup><ClCompile Include="core/one.cpp" /></ItemGroup></Project>',
            encoding="utf-8")
        logs = root / "Skeeto.Core.tlog"
        logs.mkdir()
        source, header, obj = root / "one.cpp", root / "one.h", root / "one.obj"
        source.touch()
        header.touch()
        (logs / "Cl.items.tlog").write_text(f"{source};{obj}\n", encoding="utf-8")
        link = logs / "link.command.1.tlog"
        dll = root / "skeeto.dll"
        dll.touch()
        writes = logs / "link.write.1.tlog"
        produced = f"^{obj}\n{dll}\n"
        writes.write_text(produced, encoding="utf-16")
        command = f'^{obj}\n/DLL "{obj}"\n'
        link.write_text(command, encoding="utf-16")
        (logs / "CL.read.1.tlog").write_text(f"^{source}\n{header}\n", encoding="utf-16")

        def measure():
            return compile_records(root, root, ["one.cpp", "one.h"])

        def reject(reason):
            try:
                measure()
            except ValueError as e:
                assert reason in str(e), e
            else:
                raise AssertionError(f"accepted {reason} input")

        reject("missing")
        obj.touch()
        dll.touch()
        assert measure()[1] == {"one.cpp": {"one.cpp", "one.h"}}
        stale = f'^{obj}|old.obj\n/DLL "{obj}" old.obj\n'
        for valid in (stale + command, command + stale):
            link.write_text(valid, encoding="utf-16")
            assert measure()[1] == {"one.cpp": {"one.cpp", "one.h"}}
        for invalid in (f"^{obj}\n/DLL\n", f"{command}\"{obj}\"\n", f"^wrong.obj\n{obj}\n",
                        stale, command * 2, f"^{obj}|{obj}\n{obj}\n"):
            link.write_text(invalid, encoding="utf-16")
            reject("link inputs")
        link.write_text(command, encoding="utf-16")
        # Deleting a unit can leave both its .obj and Cl.items record.
        # They are historical only if this DLL's write key excludes them.
        old_source, old_obj = root / "old.cpp", root / "old.obj"
        old_obj.touch()
        with (logs / "Cl.items.tlog").open("a", encoding="utf-8") as items:
            items.write(f"{old_source};{old_obj}\n")
        stale = f'^{obj}|{old_obj}\n/DLL "{obj}" "{old_obj}"\n'
        old_write = f"^{obj}|{old_obj}\n{dll}\n"
        link.write_text(command + stale, encoding="utf-16")
        assert measure()[0] == {"one.cpp": obj}
        writes.write_text(old_write, encoding="utf-16")
        reject("build and source units differ")
        writes.write_text(old_write + produced, encoding="utf-16")
        reject("output record")
        writes.write_text(produced, encoding="utf-16")
        old_source.touch()
        reject("build and source units differ")
        old_source.unlink()
        import os
        os.utime(obj, (dll.stat().st_mtime + 5,) * 2)
        reject("relink")
        os.utime(dll, (obj.stat().st_mtime + 1,) * 2)
        os.utime(header, (obj.stat().st_mtime + 5,) * 2)
        reject("rebuild")


def main():
    compiled_dependencies()
    bridge = "menu/demo_bus_externs.h"
    with TemporaryDirectory(prefix="skeeto-dependency-paths-") as temp:
        root = Path(temp)
        headers = (bridge, "view/owner.h")
        for name in headers:
            path = root / name
            path.parent.mkdir(exist_ok=True)
            path.touch()
        source = root / "view"
        cases = {
            "canonical.cpp": bridge,
            "relative.cpp": "../" + bridge,
            "rooted_dotdot.cpp": "menu/../" + bridge,
            "windows.cpp": r"..\menu\demo_bus_externs.h",
            "local.cpp": "owner.h",
            "external.cpp": "plugin_api.h",
        }
        for name, include in cases.items():
            (source / name).write_text(f'#include "{include}"\n', encoding="utf-8")

        edges, bridges, noncanonical, unrestricted, missing = collect(root)
        assert not missing
        assert unrestricted == edges
        bridge_cases = ("canonical.cpp", "relative.cpp", "rooted_dotdot.cpp", "windows.cpp")
        assert set(bridges) == {(f"view/{name}", bridge) for name in bridge_cases}
        assert all(edges[f"view/{name}"] == {bridge} for name in bridge_cases)
        assert edges["view/local.cpp"] == {"view/owner.h"}
        assert not edges["view/external.cpp"]
        assert set(noncanonical) == {
            *((f"view/{name}", cases[name], bridge) for name in bridge_cases[1:]),
            ("view/local.cpp", "owner.h", "view/owner.h"),
        }

    with TemporaryDirectory(prefix="skeeto-core-boundaries-") as temp:
        root = Path(temp)
        cases = {
            "bus/engine/skeeto_netvars.h": "extern int g_offTeam;\n",
            "bus/umbrella.h": '#include "bus/engine/skeeto_netvars.h"\n// g_offTeam\n',
            "hud/use.cpp": '#include "bus/engine/skeeto_netvars.h"\nint Id() { return g_offTeam; }\n',
            "hud/bridge.h": 'extern /* alias */ int g_offTeam;\n',
            "shared/quiet.h": "#pragma once\n",
            "menu/stale.cpp": '#include "shared/deleted.h"\n',
            "shared/bad.h": '#include "menu/page.h"\n',
            "shared/skeeto_survivor_glow_palette.h": '#include "hud/satellite/skeeto_hud.h"\n',
            "hud/satellite/skeeto_hud.h": "#pragma once\n",
            "platform/bad.cpp": '#include "menu/page.h"\n',
            "platform/ok.cpp": '#include "shared/quiet.h"\n',
            "menu/page.h": '#include "shared/quiet.h"\n',
            "menu/loop_a.h": '#include "menu/loop_b.h"\n',
            "menu/loop_b.h": '#include "menu/loop_a.h"\n',
            "menu/maybe_a.h": '#if FLAG\n#include "menu/maybe_b.h"\n#endif\n',
            "menu/maybe_b.h": '#include "menu/maybe_a.h"\n',
            "menu/comments.cpp": (
                '/*\n#include "menu/page.h"\n*/\n'
                'const auto text = R"note(\n#include "menu/page.h"\n)note";\n'
                '// #include "menu/page.h"\n'
            ),
        }
        for name, source in cases.items():
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(source, encoding="utf-8")
        edges, _, _, unconditional, missing = collect(root)
        assert missing == [("menu/stale.cpp", "shared/deleted.h")]
        assert not edges["menu/comments.cpp"]
        assert ownership_violations(edges) == [
            ("platform/bad.cpp", "menu/page.h"), ("shared/bad.h", "menu/page.h"),
            ("shared/skeeto_survivor_glow_palette.h", "hud/satellite/skeeto_hud.h"),
        ]
        assert cycle_examples(unconditional) == [
            ["menu/loop_a.h", "menu/loop_b.h", "menu/loop_a.h"],
        ]
        assert len(cycle_examples(edges)) == 2
        with patch.object(audit, "CORE", root), patch.object(sys, "argv", ["audit", "--check"]):
            with redirect_stdout(StringIO()) as blocked:
                assert audit.main() == 1
            assert "Missing Core include" in blocked.getvalue()
            assert "Forbidden Core ownership edge" in blocked.getvalue()
            assert "Unconditional literal include cycle" in blocked.getvalue()
            assert "bus/umbrella.h imports netvars without using them" in blocked.getvalue()
            assert "hud/bridge.h redeclares engine offsets" in blocked.getvalue()
            for name in ("bus/umbrella.h", "hud/bridge.h",
                         "menu/stale.cpp", "platform/bad.cpp", "shared/bad.h", "shared/skeeto_survivor_glow_palette.h",
                         "menu/loop_a.h", "menu/loop_b.h"):
                (root / name).unlink()
            with redirect_stdout(StringIO()):
                assert audit.main() == 0  # the conditional candidate is still present
    print("Core include paths, ownership edges and unconditional cycles passed")


if __name__ == "__main__":
    main()
