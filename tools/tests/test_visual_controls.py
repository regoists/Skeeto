"""Exercise visual settings, menu edits and commands against a fake Paint backend."""
from pathlib import Path
from tempfile import TemporaryDirectory

import _fixture_paths
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def build(directory):
    light = (CORE / "clientux/system/skeeto_spotlight.cpp").read_text(encoding="utf-8-sig")
    commands = (CORE / "bus/commands/skeeto_skcmd_visual.cpp").read_text(encoding="utf-8-sig")
    calls = ("Spotlight", "SpotlightBrightness", "SpotlightRadius", "SpotlightColor")
    write_cpp(directory / "commands.inc", "\n".join(
        block(commands, rf"^void SkCmd_{name}\(") for name in calls))
    light = light[:light.index("static SpotlightAllocDlightFn SpotlightVisionAllocFn(")] + """
static SpotlightDlight probe;
static int allocations;
static SpotlightDlight* SpotlightVisionAlloc() { ++allocations; return &probe; }
""" + light[light.index("void SpotlightVisionDestroy("):]
    write_cpp(directory / "spotlight.inc", light.replace("GetTickCount()", "clockMs"))
    write_cpp(directory / "skeeto_version.generated.h", '#define SKEETO_VERSION_W L"TEST"\n')
    exe = directory / "visual_controls.exe"
    compile_cpp([Path(__file__).with_suffix(".cpp"),
                 CORE / "menu/pages/skeeto_visual_client_menu.cpp",
                 CORE / "settings/skeeto_client_visual_settings.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp",
                 CORE / "shared/skeeto_ui_text.cpp"],
                exe, flags=(*CPP17, "/O2", "/D_CRT_SECURE_NO_WARNINGS"),
                includes=[directory, CORE])
    return exe


if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-visual-") as tmp:
        check_fixture(build(Path(tmp)))
    print("OK visual controls: commands, menu, settings, light lifetime")
