"""Exercise the real GDI+ sheets, shared settings and independent view clocks."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp


def main():
    with TemporaryDirectory(prefix="skeeto-panel-art-") as temp:
        exe = Path(temp) / "panels.exe"
        panels = CORE / "panels"
        sources = [Path(__file__).with_name("panel_theme_fixture.cpp"),
                   panels / "skeeto_panel_draw.cpp", panels / "skeeto_panel_style.cpp",
                   panels / "skeeto_panel_atlas.cpp", CORE / "shared/skeeto_ui_text.cpp",
                   *sorted((panels / "art").glob("*.cpp"))]
        compile_cpp(sources, exe, flags=(*CPP17, "/MP4", "/D_CRT_SECURE_NO_WARNINGS"),
                    includes=[CORE], libs=["gdiplus.lib"])
        check_fixture(exe)
    print("PASS shared panel palettes, art, timing, quiet transitions, ID reuse and fallback")


if __name__ == "__main__":
    main()
