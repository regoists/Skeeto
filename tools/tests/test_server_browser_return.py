"""Replay Paint, menu requests and native handoffs on x86 with fake engine interfaces."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CPP17, ROOT, block, check_fixture, compile_cpp, locate, write_cpp


def function(text, name):
    return block(text, rf"^(?:static )?void {name}\(")


def test_return():
    paint = locate("skeeto_mainui_paint_frame.cpp").read_text(encoding="utf-8-sig")
    commands = locate("skeeto_skcmd_mainmenu.cpp").read_text(encoding="utf-8-sig")
    native = locate("skeeto_mainui_native.cpp").read_text(encoding="utf-8-sig")
    dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
    owner = paint[paint.index("std::atomic_bool g_mainUiMenuContext{"):paint.index("struct UiTraceBudget")]
    config = locate("skeeto_mainui_config.cpp").read_text(encoding="utf-8-sig")
    shortcuts = locate("skeeto_mainui_shortcuts.cpp").read_text(encoding="utf-8-sig")
    driver = "\n".join((
        shortcuts[shortcuts.index("static MainUiShortcutState"):shortcuts.index("static bool MainUiBindShortcut")],
        function(shortcuts, "MainUiSeedCapturedKeys"),
        block(shortcuts, r"^bool MainUiStartKeyCapture\("),
        function(config, "MainUiRememberHomePreference"),
        block(locate("skeeto_mainui_dispatch.h").read_text(encoding="utf-8-sig"),
              r"^enum class MainUiInputPause") + ";",
        function(dispatch, "MainUiInterruptInput"),
        block(shortcuts, r"^MainUiCaptureResult MainUiCaptureInput\("),
        function(locate("skeeto_mainui_sliders.cpp").read_text(encoding="utf-8-sig"), "MainUiPlaybackCancelDrag"),
        block(dispatch, r"^static bool MainUiPollActionKeys\("),
        owner,
        native[native.index("// Paint-owned history"):native.index("const wchar_t* MainUiNoticeText()")],
        native[native.index("void MainUiFailureStatus("):native.index("static bool MainUiLobbyNativeBind(")],
        block(native, r"^bool MainUiOpenLobbyPreset\("),
        function(commands, "SkCmd_MainMenuUi"),
        function(commands, "SkCmd_MainMenuBackground"),
        block(paint, r"^static bool MainUiPopupOwnsInput\("),
        block(paint, r"^struct BrowserClick") + ";",
        function(paint, "MainUiBeforePaint"),
    ))
    with TemporaryDirectory(prefix="skeeto-mainui-presentation-") as tmp:
        folder = Path(tmp)
        write_cpp(folder / "home_driver.inc", driver)
        exe = folder / "home.exe"
        compile_cpp([Path(__file__).with_name("test_mainui_presentation.cpp")], exe,
                    flags=("/O2", "/MT", *CPP17), includes=[folder, ROOT / "src/skeeto/core"])
        check_fixture(exe)


if __name__ == "__main__":
    test_return()
