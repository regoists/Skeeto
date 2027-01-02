"""Exercise the production death subscriber order against deterministic game data."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from test_support.harness import block, compile_run, locate, require_block


def production():
    events = locate("skeeto_game_events.cpp")
    dispatch = require_block(events, r"^void GameEventsHandle\(")
    death = block(dispatch, r'else if \(!strcmp\(n, "player_death"\)\) \{')
    chapter = re.search(r"if \(g_chapStatsSettings.enabled\) ChapStatsOnEvent\(n, ev\);", dispatch)
    assert chapter and chapter.start() < dispatch.index(death)
    return "\n".join((
        require_block(locate("skeeto_attack_attribution.cpp"), r"^bool IsLocalAttacker\("),
        require_block(events, r"^void ElimTankDedupClear\("),
        require_block(events, r"^static bool ElimTankEventIsDup\("),
        require_block(events, r"^static void OnDeath\("),
        'void Dispatch(void* ev) { const char* n = "player_death";',
        chapter.group(), death.removeprefix("else "), "}",
    ))


if __name__ == "__main__":
    source = Path(__file__).with_suffix(".cpp").read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="skeeto-player-death-") as temp:
        compile_run(source.replace("// PRODUCTION", production()), Path(temp))
    print("PASS player death subscriber order, airborne credit, remote/idle, corpse, Tank and feedback")
