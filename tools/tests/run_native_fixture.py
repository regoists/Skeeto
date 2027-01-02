"""Compile and run the standalone C++ regressions in isolated scratch space."""
import argparse
from pathlib import Path
import tempfile

import _fixture_paths
from test_support.harness import CORE, CPP17, check_fixture, compile_cpp

HERE = Path(__file__).resolve().parent
CRT = "/D_CRT_SECURE_NO_WARNINGS"
UI_TEXT = CORE / "shared/skeeto_ui_text.cpp"

# Extra sources, fixture compiler flags, libraries, and linker flags.
FIXTURES = {
    "mainui_services": (
        [CORE / "ui_main/skeeto_mainui_services.cpp", CORE / "platform/skeeto_text_input.cpp"],
        ["/W3", CRT, "/DSKEETO_MAINUI_SERVICE_TEST"],
        ["ws2_32.lib", "user32.lib", "shell32.lib", "ole32.lib", "comdlg32.lib"], [],
    ),
    "supply_radar_algorithms": ([], ["/W4", CRT], [], []),
    "enemy_scan": (
        [CORE / "navigation/skeeto_navigation/enemy_scan.cpp"],
        ["/Od", "/RTC1", "/W3", CRT], [], [],
    ),
    "supply_radar_runtime": (
        [CORE / "navigation/skeeto_navigation/enemy_scan.cpp",
         CORE / "navigation/skeeto_navigation/supply_radar/classic_hud_artwork.cpp"],
        ["/Od", "/Gy", "/RTC1", "/W3", CRT], ["user32.lib"], ["/OPT:REF"],
    ),
    "supply_radar_settings": ([], ["/W3", "/WX", CRT], [], []),
    "match_rules": ([], ["/O2", "/W3", CRT], [], []),
    "memread": ([], ["/O2", "/W4", "/WX"], [], []),
    "minimap_disc": ([UI_TEXT], ["/W3", "/WX"], [], []),
    "crash_report": ([], ["/O2", "/MT", "/W3", "/WX"], [], []),
    "freecam": ([], ["/W4", "/WX"], [], []),
    "rescue_notice": ([CORE / "hud/world/skeeto_world_notice_players.cpp",
                      CORE / "bus/helpers/skeeto_event_player.cpp"], ["/W3", CRT], [], []),
    "nav_budget": ([], ["/W4", "/WX"], [], []),
    "ui_text": ([UI_TEXT], ["/W4", "/WX"], [], []),
    "macros": (
        [UI_TEXT, *(CORE / "macro" / (name + ".cpp") for name in
                    ("model", "document", "timeline", "session", "commands", "editor", "controls", "labels"))],
        ["/W3", "/MP4", CRT], ["user32.lib", "shell32.lib"], [],
    ),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", choices=FIXTURES)
    name = parser.parse_args().fixture
    extra, flags, libs, link_flags = FIXTURES[name]
    source = "mainui_services_test.cpp" if name == "mainui_services" else f"test_{name}.cpp"
    with tempfile.TemporaryDirectory(prefix=f"skeeto-{name}-") as temp:
        scratch = Path(temp)
        exe = scratch / f"{name}.exe"
        compile_cpp([HERE / source, *extra], exe, flags=(*CPP17, *flags),
                    includes=[CORE], libs=libs, link_flags=link_flags)
        if name == "mainui_services":
            (scratch / "left4dead2").mkdir()
            for mode in ("text", "write", "read"):
                check_fixture(exe, scratch, mode)
        elif name == "macros":
            check_fixture(exe, scratch)
        else:
            check_fixture(exe)


if __name__ == "__main__":
    main()
