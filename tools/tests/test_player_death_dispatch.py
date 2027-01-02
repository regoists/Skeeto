"""Exercise the production death subscriber order against deterministic game data."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from test_support.harness import block, compile_run, locate, require_block


def production():
    dispatch = require_block(locate("skeeto_game_events.cpp"), r"^void GameEventsHandle\(")
    assert 'const bool playerDeath = n && !strcmp(n, "player_death");' in dispatch
    death = block(dispatch, r"if \(playerDeath\) \{")
    assert re.search(r"DispatchPlayerDeath\(ev\);\s*return;", death)
    assert dispatch.index("MainUiBattleOnEventBeforeChapterStats(n);") < dispatch.index(death)
    assert dispatch.index(death) < dispatch.index("DispatchChapterStats(n, ev);")
    tank = block(dispatch, r'else if \(!strcmp\(n, "tank_killed"\)\) \{')
    assert "DispatchTankKill(ev);" in tank
    elim = locate("skeeto_elim_persist.cpp").read_text(encoding="utf-8-sig")
    assert "ElimTankDedupClear();" in block(elim, r"^void ElimResetCounts\(")
    player = locate("skeeto_player_death.cpp").read_text(encoding="utf-8-sig")
    world = locate("skeeto_world_notice.cpp").read_text(encoding="utf-8-sig")
    markers = ("OnSkeet", "OnLevel", "OnTongueCut", "OnCrown", "ToggleMeleeSkeet",
               "ToggleSkeet", "ToggleLevel", "ToggleMeleeCrown", "ToggleCrown")
    return "\n".join((
        block(world, r"^template<typename Notice>\s+static void ToggleMarker\("),
        *(block(world, rf"^void WorldNotice{method}\(") for method in markers),
        require_block(locate("skeeto_attack_attribution.cpp"), r"^bool IsLocalAttacker\("),
        require_block(locate("skeeto_elim_persist.h"), r"^enum class ElimTankSource ") + ";",
        elim[elim.index("struct ElimTankDedupSlot"):elim.index("void ElimResetCounts(")],
        player[player.index("static int g_deathLogLeft"):],
    ))


if __name__ == "__main__":
    source = Path(__file__).with_suffix(".cpp").read_text(encoding="utf-8")
    world = locate("skeeto_world_notice.cpp").read_text(encoding="utf-8-sig")
    source = source.replace("// NOTICE TYPES", "\n".join(
        block(world, rf"^struct {name} ") + ";" for name in ("WorldCrownNotice", "WorldInfectedNoticeState")
    ))
    with tempfile.TemporaryDirectory(prefix="skeeto-player-death-") as temp:
        compile_run(source.replace("// PRODUCTION", production()), Path(temp))
    print("PASS player death subscriber order, airborne credit, remote/idle, corpse, Tank and feedback")
