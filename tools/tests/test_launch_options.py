"""Launch overrides, bounded language discovery and challenge commands on x86."""
import _fixture_paths
from pathlib import Path
from shutil import copyfile
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def main():
    with TemporaryDirectory(prefix="skeeto-launch-") as tmp:
        folder = Path(tmp)
        test = Path(__file__).with_suffix(".cpp").read_text(encoding="utf-8-sig")
        dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
        challenge = block(dispatch, r"^static void MainUiPlayCurrentMutation\(")
        source = write_cpp(folder / "test.cpp", test.replace("PRODUCTION_CHALLENGE", challenge))
        exe = folder / "test.exe"
        compile_cpp([source, locate("skeeto_launch_options.cpp"), locate("skeeto_game_paths.cpp")], exe, includes=[CORE],
                    flags=("/O2", "/MT", *CPP17), libs=["shell32.lib"])

        # The fixture starts in the directory containing its executable.
        check_fixture(exe, "root")
        for relative, case in (("plugins", "root"), ("game root/bin/neko/plugins", "nested")):
            copy = folder / relative / exe.name
            copy.parent.mkdir(parents=True)
            copyfile(exe, copy)
            check_fixture(copy, case)

        # Exercise real Windows quoting and switch boundaries in fresh processes.
        check_fixture(exe, "late")
        check_fixture(exe, "missing", "-language")
        check_fixture(exe, "english", "-LANGUAGE", "ENGLISH", "-language", "other",
                      "-skeeto_plugin_platform", "0", "-SKEETO_NECOLA", "1",
                      "-skeeto_particle_platform", "0", "-SW", "-vulkan-debug")
        check_fixture(exe, "other", "-language", "schinese", "-language", "english",
                      "-skeeto_plugin_platform", "1", "-skeeto_necola", "0",
                      "-skeeto_particle_platform", "1", "-vulkan", "-swx")
        check_fixture(exe, "invalid", "-language", "english canada", "-skeeto_plugin_platform",
                      "01", "-skeeto_plugin_platform", "1", "-skeeto_particle_platform",
                      "-skeeto_necola", "", "-skeeto_necola", "0")
        check_fixture(exe, "end", "-skeeto_necola", "1", "-skeeto_necola", "0",
                      "-skeeto_plugin_platform", "2", "-skeeto_particle_platform")


if __name__ == "__main__":
    main()
