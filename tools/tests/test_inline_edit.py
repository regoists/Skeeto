"""Exercise the real Unicode search edit on a private Windows desktop."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp


def main():
    with TemporaryDirectory(prefix="skeeto-inline-edit-") as work:
        exe = Path(work) / "inline_edit.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp"), CORE / "ui_main/skeeto_inline_edit.cpp",
                     CORE / "ui_main/skeeto_inline_edit_paint.cpp"],
                    exe, flags=(*CPP17, "/MT", "/DNOMINMAX"), includes=[CORE],
                    libs=["user32.lib", "imm32.lib", "comctl32.lib"])
        check_fixture(exe, timeout=10)


if __name__ == "__main__":
    main()
