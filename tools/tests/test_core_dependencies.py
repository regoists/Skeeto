"""Cover Core include spelling and bridge resolution in a temporary tree."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from check_core_dependencies import collect


def main():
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

        edges, bridges, noncanonical = collect(root)
        bridge_cases = ("canonical.cpp", "relative.cpp", "rooted_dotdot.cpp", "windows.cpp")
        assert set(bridges) == {(f"view/{name}", bridge) for name in bridge_cases}
        assert all(edges[f"view/{name}"] == {bridge} for name in bridge_cases)
        assert edges["view/local.cpp"] == {"view/owner.h"}
        assert not edges["view/external.cpp"]
        assert set(noncanonical) == {
            *((f"view/{name}", cases[name], bridge) for name in bridge_cases[1:]),
            ("view/local.cpp", "owner.h", "view/owner.h"),
        }
    print("Core include paths and cross-domain bridge regression passed")


if __name__ == "__main__":
    main()
