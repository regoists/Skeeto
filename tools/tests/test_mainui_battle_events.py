"""Lock the MainUI battle archive's event phases and capture gates."""
import _fixture_paths
from test_support.mainui_notices import notice_state
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CPP17, ROOT, check_fixture, compile_cpp, locate, require_block, write_cpp


def main():
    dispatch = require_block(locate("skeeto_game_events.cpp"), r"^void GameEventsHandle\(")
    ordered = (
        "if (!SkeetoFeaturesOn()) return;",
        "if (!n) return;",
        "MainUiBattleOnEventBeforeChapterStats(n);",
        "LaserRoundRequestClear();",
        "DispatchChapterStats(n, ev);",
        "HitFeedbackOnBulletImpact(ev);",
    )
    indexes = [dispatch.index(token) for token in ordered]
    assert indexes == sorted(set(indexes))
    assert "g_mainUiBattlePending" not in dispatch

    paint = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    assert paint.index("MainUiHubPump();") < paint.index("TickChapterSettlement();") < paint.index("ServerSessionPaint(g_paintConnected")
    disconnect = require_block(locate("skeeto_server_session.cpp"), r"^void ServerSessionPaint\(")
    assert "MainUiBattleOnDisconnect();" in disconnect
    lifecycle = locate("skeeto_chapstats_lifecycle.cpp")
    menu = locate("skeeto_tab_board_menu.cpp").read_text(encoding="utf-8-sig")
    toggle = menu.split("case ChapStatsMenuAction::ToggleEnabled:", 1)[1].split("break;", 1)[0]
    driver = "\n".join((
        require_block(locate("skeeto_game_events.cpp"), r"^static void MainUiHubServerSpawn\("),
        notice_state(services=True),
        require_block(locate("skeeto_mainui_hub.cpp"), r"^void MainUiHubPump\("),
        require_block(lifecycle, r"^static void ChapStatsClearAll\("),
        require_block(lifecycle, r"^void ChapStatsFreezeChapter\("),
        require_block(lifecycle, r"^ChapStatsPhase ChapStatsPreparePaint\("),
        require_block(lifecycle, r"^void ChapStatsFinishPaint\("),
        require_block(lifecycle, r"^void ChapStatsOnToggle\("),
        require_block(locate("skeeto_game_events.cpp"), r"^static void DispatchChapterStats\("),
        require_block(locate("skeeto_client_runtime.cpp"), r"^static void TickChapterSettlement\("),
        "static void Toggle() {" + toggle + "}",
    ))
    with TemporaryDirectory(prefix="skeeto-mainui-battle-events-") as scratch:
        folder = Path(scratch)
        write_cpp(folder / "skeeto_version.generated.h", '#define SKEETO_VERSION "test"\n')
        write_cpp(folder / "battle_driver.inc", driver)
        exe = folder / "battle.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp"), locate("skeeto_chapstats_model.cpp")],
                    exe, flags=("/O2", "/MT", *CPP17),
                    includes=[folder, ROOT / "src/skeeto/core"])
        check_fixture(exe)
    print("MainUI battle archive and current server: event order, capture, retry, disable and disconnect passed")


if __name__ == "__main__":
    main()
