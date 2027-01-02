"""Build and run the offline minimap benchmark (not part of the pass/fail suite).

    python tools/tests/bench_minimap.py time [file.nav ...]
    python tools/tests/bench_minimap.py digest [file.nav ...]

Without NAV files it uses synthetic maps. Compare two source trees with --keep.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

import _fixture_paths
from test_support.harness import CORE, CPP17, compile_cpp

HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("time", "digest"))
    parser.add_argument("nav", nargs="*", type=Path)
    parser.add_argument("--keep", type=Path, help="copy the built executable here")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="skeeto-bench-minimap-") as temp:
        exe = Path(temp) / "bench_minimap.exe"
        compile_cpp(
            [HERE / "bench_minimap.cpp",
             CORE / "navigation/skeeto_navigation/enemy_scan.cpp",
             CORE / "navigation/skeeto_navigation/supply_radar/classic_hud_artwork.cpp",
             CORE / "shared/skeeto_ui_text.cpp"],
            exe, flags=(*CPP17, "/O2", "/Oy", "/MT", "/Gy", "/W3"), includes=[CORE],
            libs=["user32.lib"], link_flags=["/OPT:REF"], timeout=300)
        if args.keep:
            shutil.copyfile(exe, args.keep)
        subprocess.run([str(exe), args.mode, *(str(p.resolve()) for p in args.nav)],
                       cwd=temp, check=True, timeout=1800)


if __name__ == "__main__":
    main()
