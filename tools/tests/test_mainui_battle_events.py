"""Lock the MainUI battle archive's event phases and capture gates."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import compile_run, locate, require_block


def main():
    dispatch = require_block(locate("skeeto_game_events.cpp"), r"^void GameEventsHandle\(")
    ordered = (
        "if (!SkeetoFeaturesOn()) return;",
        "if (!n) return;",
        "MainUiBattleOnEventBeforeChapterStats(n);",
        "LaserRoundRequestClear();",
        "ChapStatsOnEvent(n, ev);",
        "MainUiBattleOnChapterStart();",
        "HitFeedbackOnBulletImpact(ev);",
    )
    indexes = [dispatch.index(token) for token in ordered]
    assert indexes == sorted(set(indexes))
    assert 'if (!strcmp(n, "round_start") || !strcmp(n, "game_newmap"))\n\t\tMainUiBattleOnChapterStart();' in dispatch
    assert "g_mainUiBattlePending" not in dispatch

    owner = locate("skeeto_mainui_battle_capture.cpp")
    production = "\n".join(require_block(owner, rf"^void {name}\(") for name in (
        "MainUiBattleOnEventBeforeChapterStats", "MainUiBattleOnChapterStart",
    ))
    source = r"""
#include <cassert>
#include <cstring>
static struct { bool enabled; } g_chapStatsSettings{true};
static bool g_optMainMenuUi=true, g_optMainUiBattleArchive=true;
static bool g_mainUiBattlePending=false, g_mainUiBattleCaptured=false, succeed=true;
static unsigned long g_mainUiBattleStart=0;
static unsigned refreshed=0, captured=0;
static unsigned long GetTickCount() { return 42; }
static void ChapStatsRefreshPlayers() { ++refreshed; }
static void MainUiHubCaptureLive(int result) {
    assert(result==0 && refreshed==captured+1);
    ++captured; g_mainUiBattleCaptured=succeed;
}
""" + production + r"""
int main() {
    MainUiBattleOnEventBeforeChapterStats("bullet_impact");
    assert(!g_mainUiBattlePending && !captured);
    MainUiBattleOnEventBeforeChapterStats("map_transition");
    assert(g_mainUiBattlePending && !captured && !refreshed); // preserve Paint capture
    MainUiBattleOnEventBeforeChapterStats("mission_lost");
    assert(!g_mainUiBattlePending && !captured);
    g_optMainUiBattleArchive=false;
    MainUiBattleOnEventBeforeChapterStats("finale_win");
    assert(!g_mainUiBattlePending && !captured);
    g_optMainUiBattleArchive=true; succeed=false;
    MainUiBattleOnEventBeforeChapterStats("finale_win");
    assert(g_mainUiBattlePending && captured==1 && refreshed==1);
    succeed=true;
    MainUiBattleOnEventBeforeChapterStats("finale_vehicle_leaving");
    assert(!g_mainUiBattlePending && g_mainUiBattleCaptured && captured==2 && refreshed==2);
    g_mainUiBattlePending=true; g_chapStatsSettings.enabled=false;
    MainUiBattleOnEventBeforeChapterStats("finale_win");
    assert(g_mainUiBattlePending && captured==2);
    MainUiBattleOnChapterStart();
    assert(!g_mainUiBattlePending && g_mainUiBattleCaptured && !g_mainUiBattleStart);
    g_chapStatsSettings.enabled=true;
    MainUiBattleOnChapterStart();
    assert(!g_mainUiBattlePending && !g_mainUiBattleCaptured && g_mainUiBattleStart==42);
}
"""
    with TemporaryDirectory(prefix="skeeto-mainui-battle-events-") as scratch:
        compile_run(source, Path(scratch))
    print("MainUI battle archive event gates and Chapter Stats ordering passed")


if __name__ == "__main__":
    main()
