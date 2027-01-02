"""Drive the production menu tick on two ordered threads without a game window."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, locate, write_cpp


def definitions(source, *names):
    return "\n".join(block(source, rf"^(?:static )?(?:void|bool) {name}\(") for name in names)


def production_source():
    menu = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    local = locate("skeeto_local_play.cpp").read_text(encoding="utf-8-sig")
    home = locate("skeeto_mainui_paint_frame.cpp").read_text(encoding="utf-8-sig")
    dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
    picker = locate("skeeto_feedback_picker.cpp").read_text(encoding="utf-8-sig")
    services = locate("skeeto_mainui_services.cpp").read_text(encoding="utf-8-sig")
    return "\n".join((
        definitions(menu, "MenuCancelHudHold", "MenuWatchFocus", "MenuForceClose", "MenuParkInput",
                    "MenuSuspendInput", "MenuTickHudMove", "MenuTick", "MenuStartAtPage", "MenuOpenFromChat"),
        block(local, r"^struct LocalPlayCharPick ") + ";",
        block(local, r"^static const LocalPlayCharPick kLocalPlayChars") + ";",
        definitions(local, "LocalPlayQueueCharacter", "LocalPlayPumpCharacterCommand"),
        block(locate("skeeto_mainui_dispatch.h").read_text(encoding="utf-8-sig"),
              r"^enum class MainUiInputPause") + ";",
        definitions(dispatch, "MainUiInterruptInput"),
        definitions(home, "MainUiRestore"),
        definitions(services, "MainUiServicesTextOwnsWindow"),
        definitions(menu, "MenuPollDialogFocus"),
        definitions(picker, "FeedbackPickerCancelInput", "FeedbackPickerPump"),
    ))


def main():
    host = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    worker = block(host, r"^static DWORD WINAPI MainThread\(")
    assert re.search(r"PollGameWindow\((\w+)\).*?MenuWatchFocus\(\1\);", worker, re.S)
    for call in ("MenuTick();", "MenuForceClose();", "MenuNavigate("):
        assert call not in worker, call
    assert "MenuDiscoveryCancelInput();" in worker
    for hook in ("Hooked_EnginePaint", "Hooked_BackgroundEarlyEnginePaint"):
        assert "PublishPaintThread();" in block(host, rf"^static void __fastcall {hook}\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-menu-handoff-") as temp:
        folder = Path(temp)
        write_cpp(folder / "menu_handoff_production.inc", production_source())
        exe = folder / "menu_handoff.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp"), CORE / "platform/skeeto_text_input.cpp"],
                    exe, flags=CPP17, includes=[folder, CORE])
        check_fixture(exe)


if __name__ == "__main__":
    main()
