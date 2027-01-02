"""Consumers see the team roster through const views and cannot assign into it."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp

PREFIX = '#include "hud/team/skeeto_team_roster.h"\n'
READ = PREFIX + r'''
#include <type_traits>
static_assert(std::is_const_v<std::remove_reference_t<decltype(g_teamHudLocal)>>);
static_assert(std::is_const_v<std::remove_all_extents_t<std::remove_reference_t<decltype(g_teamHudSlots)>>>);
int main() { return 0; }
'''
WRITES = ("g_teamHudLocal.hp = 1;", "g_teamHudSlots[0] = TeamHudSlot{};", "g_teamHudSlots[1].present = true;")


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-roster-view-") as temp:
        folder = Path(temp)
        compile_cpp([write_cpp(folder / "read.cpp", READ)], folder / "read.exe", flags=CPP17, includes=[CORE])
        for index, statement in enumerate(WRITES):
            source = write_cpp(folder / f"write{index}.cpp", PREFIX + "int main() { " + statement + " }\n")
            try:
                compile_cpp([source], folder / f"write{index}.exe", flags=CPP17, includes=[CORE])
            except RuntimeError as error:
                assert any(code in str(error) for code in ("C3490", "C3892", "C2166", "C2678")), error
            else:
                raise AssertionError("roster view accepted a write: " + statement)
    owner = locate("skeeto_team_roster.cpp")
    writable = re.compile(r"\bs_teamHud(Slots|Local)\b|const_cast<[^>]*TeamHudSlot")
    for path in CORE.rglob("*"):
        if path.suffix in (".cpp", ".h", ".inl") and path.resolve() != Path(owner).resolve():
            assert not writable.search(path.read_text(encoding="utf-8-sig")), path
    print("PASS team roster is read-only outside its gather/reset owner")


if __name__ == "__main__":
    main()
