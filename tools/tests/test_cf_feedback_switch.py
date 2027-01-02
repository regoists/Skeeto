"""Replay CF menu, preview and registration against the real layout settings."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def build(folder):
    runtime = (CORE / "clientux/combat/skeeto_cf_feedback_runtime.cpp").read_text(encoding="utf-8-sig")
    inputs = (CORE / "menu/shell/skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    choice = inputs[inputs.index("static int g_menuChoiceDigit"):inputs.index("static bool MenuEatsButtonCode")]
    write_cpp(folder / "controls.inc", choice + "\n".join(
        block(runtime, rf"^void {name}\(") for name in (
            "CfFeedbackRequestReset", "CfFeedbackSetMode", "CfFeedbackPreview")))
    write_cpp(folder / "skeeto_version.generated.h", '#define SKEETO_VERSION_W L"TEST"\n')
    exe = folder / "cf_switch.exe"
    compile_cpp([Path(__file__).with_suffix(".cpp"),
                 CORE / "menu/pages/skeeto_cf_feedback_menu.cpp",
                 CORE / "settings/skeeto_cf_feedback_settings.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp",
                 CORE / "shared/skeeto_ui_text.cpp"],
                exe, flags=(*CPP17, "/O2", "/D_CRT_SECURE_NO_WARNINGS"), includes=[folder, CORE])
    return exe


if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-cf-switch-") as tmp:
        check_fixture(build(Path(tmp)))
    print("PASS CF menu: mode, scope, preview, layout edits, old and current INI formats")
