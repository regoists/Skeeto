"""Exercise the TAB presentation with real Paint, localized labels and deterministic font metrics."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def board_fixture(work):
    board = locate("skeeto_tab_board.cpp").read_text(encoding="utf-8-sig")
    board = (board[:board.index("static void TabBoardName(")] +
             block(board, r"^static void TabBoardUniqueNames\(") +
             "\nstatic void TabBoardGather() {}\n" +
             board[board.index("static unsigned long g_tbFontTitle"):board.index("int TabAvatarBoardAccounts(")])
    board = board.replace(block(board, r"^static const wchar_t\* TabDifficultyLabel\("),
                          'static const wchar_t* TabDifficultyLabel() { return L"Expert"; }')
    return write_cpp(work / "board_fixture.inc", board)


def main():
    with TemporaryDirectory(prefix="skeeto-tab-paint-") as temp:
        work = Path(temp)
        board_fixture(work)
        draw = locate("skeeto_panel_draw.cpp").read_text(encoding="utf-8-sig")
        surface = write_cpp(work / "draw.cpp", draw[:draw.index("void PanelStyleDrawFrame(")])
        cpp = Path(__file__).with_name("tab_board_paint_fixture.cpp")
        exe = work / "fixture.exe"
        compile_cpp([cpp, surface, locate("skeeto_tab_presentation.cpp"), locate("skeeto_panel_style.cpp"),
                     locate("skeeto_ui_text.cpp")], exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"),
                    includes=[CORE, work])
        check_fixture(exe)
    print("PASS TAB theme composition, roster and score ordering, localized text fit, quiet and hidden data")


if __name__ == "__main__":
    main()
