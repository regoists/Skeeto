"""Exercise production HWND discovery, focus and consumer decisions with no desktop I/O."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import block, compile_run, locate


def consumer(file, pattern):
    source = locate(file).read_text(encoding="utf-8-sig")
    return block(source, pattern)


def main():
    cases = Path(__file__).with_suffix(".cpp").read_text(encoding="utf-8")
    consumers = "\n".join((
        consumer("skeeto_client_runtime.cpp", r"^static void InputFocusTick\(\) \{"),
        consumer("skeeto_xhair_runtime.cpp", r"^static bool XhairPushLayer\("),
        consumer("skeeto_xhair_window.cpp", r"^static void XhairForwardToGame\("),
        consumer("skeeto_mainui_dispatch.cpp", r"^bool MainUiMouse\("),
    ))
    with TemporaryDirectory(prefix="skeeto-window-") as temp:
        compile_run(cases.replace('#include "consumers.inc"', consumers), Path(temp))


if __name__ == "__main__":
    main()
