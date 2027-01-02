"""Bounded x86 runtime soak. Use --seconds for a paced run or --cycles to replay."""
import _fixture_paths
import argparse
from pathlib import Path
import subprocess
import tempfile

import test_client_world_lifecycle as world
import test_menu_handoff as menu
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    count = parser.add_mutually_exclusive_group()
    count.add_argument("--seconds", type=int)
    count.add_argument("--cycles", type=int, default=1024)
    args = parser.parse_args()
    if ((args.seconds is not None and not 1 <= args.seconds <= 86400)
            or not 64 <= args.cycles <= 50_000_000):
        parser.error("use 1..86400 seconds or 64..50000000 cycles")
    with tempfile.TemporaryDirectory(prefix="skeeto-runtime-soak-") as scratch:
        folder = Path(scratch)
        write_cpp(folder / "world_lifecycle_production.inc", world.production_source())
        write_cpp(folder / "menu_handoff_production.inc", menu.production_source())
        sources = [Path(__file__).with_name(name) for name in ("runtime_soak.cpp", "runtime_soak_session.cpp")]
        sources.append(CORE / "platform/skeeto_text_input.cpp")
        sources.extend(CORE / "settings" / f"skeeto_settings_{part}.cpp"
                       for part in ("fields", "registry", "file_save", "file_read"))
        exe = folder / "soak.exe"
        compile_cpp(sources, exe, flags=(*CPP17, "/O2", "/UNDEBUG", "/D_CRT_SECURE_NO_WARNINGS"),
                    includes=[CORE, folder], libs=["psapi.lib"])
        subprocess.run([exe, str(args.seconds or 0), str(args.cycles)], cwd=folder, check=True,
                       timeout=60 + (args.seconds or args.cycles // 500))


if __name__ == "__main__":
    main()
