"""Run the production kill-stat owner against isolated on-disk saves."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp, write_cpp


FIXTURE = r"""
#include "hud/satellite/skeeto_elim_persist.h"
#include <cassert>
#include <cstdio>
#include <direct.h>
#include <string>

static bool onWorker;
static int paths;

void SkeetoGameRoot(char* out, size_t n) {
    assert(onWorker);
    ++paths;
    snprintf(out, n, ".");
}

static void Pump(bool shutdown = false) {
    onWorker = true;
    ElimPersistWorker(shutdown);
    onWorker = false;
}

static void Credit() {
    g_elimSi.fetch_add(1, std::memory_order_relaxed);
    ElimPersistMarkChanged();
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string test = argv[1];
    const bool manual = test == "adopt" || test == "adopt-disabled";
    const bool enabled = test == "active" || test == "retry" || test == "adopt";
    onWorker = true;
    ElimPersistStartup(enabled, manual ? 0 : 3);
    onWorker = false;
    if (manual) {
        Credit();
        ElimPersistOnModeChange(0, 3, enabled);
        if (!enabled) ElimPersistOnHudToggle(true, 3);
        Pump();
        assert(!paths && g_elimSi == 1);
        ElimPersistOnModeChange(3, 0, true);
        Pump();
        assert(paths == 2);
    } else if (test == "cancel") {
        ElimPersistOnHudToggle(true, 3);
        ElimPersistOnHudToggle(false, 3);
        Credit();
        assert(!ElimPersistOnWorldBoundary(false) && g_elimSi == 1);
        assert(ElimPersistOnWorldBoundary(true) && !g_elimSi);
        Pump();
        assert(!paths);
    } else if (enabled) {
        assert(paths == 1 && g_elimSi == 25 && g_elimTank == 8 && g_elimWitch == 9);
        assert(!ElimPersistOnWorldBoundary(true));
        Pump();
        assert(paths == 1 && g_elimSi == 25);
        Credit();
        Pump();
        assert(paths == 1);
        if (test == "retry") {
            assert(!_mkdir("skeeto_elim_stats.dat.tmp"));
            assert(!ElimPersistOnWorldBoundary(false));
            Pump();
            assert(paths == 3);
            assert(!_rmdir("skeeto_elim_stats.dat.tmp"));
            Pump(); // Retry only at a later save boundary.
            assert(paths == 3);
        }
    } else {
        ElimPersistOnHudToggle(true, 3);
        assert(!paths && !g_elimSi);
        assert(!ElimPersistOnWorldBoundary(false));
        if (test != "shutdown") {
            Pump();
            assert(paths == 3 && !g_elimTank && !g_elimWitch);
            if (test == "legacy") assert(g_elimSi == 25 && g_elimHsPool == 7);
            else assert(!g_elimSi);
        }
    }
    Pump(true);
    if (test == "cancel") assert(!paths);
    if (test == "shutdown") assert(paths == 3 && g_elimSi == 25);
}
"""


def stats(si, *, legacy=False, empty=False):
    keys = ("si", "ci", "melee", "skeet", "melee_skeet", "headshots", "headshot_pool", "tank", "witch")
    values = [si, 16, 3, 4, 5, 6, 7, 8, 9] if not empty else [si] + [0] * 8
    rows = [f"{key}={value}" for key, value in zip(keys, values)]
    return "\n".join((["version=1", *rows[:7]] if legacy else ["version=2", *rows])) + "\n"


def main():
    current = stats(25)
    legacy = stats(25, legacy=True)
    migrated = legacy.replace("version=1", "version=2") + "tank=0\nwitch=0\n"
    with tempfile.TemporaryDirectory(prefix="skeeto-elim-") as temp:
        work = Path(temp)
        cpp = write_cpp(work / "fixture.cpp", FIXTURE)
        exe = work / "fixture.exe"
        compile_cpp([cpp, CORE / "hud/satellite/skeeto_elim_persist.cpp"], exe,
                    flags=(*CPP17, "/O2"), includes=[CORE])
        path = work / "skeeto_elim_stats.dat"
        for test, before, expected in (
            ("missing", None, stats(0, empty=True)),
            ("invalid", "version=2\nsi=25\n", stats(0, empty=True)),
            ("legacy", legacy, migrated),
            ("shutdown", legacy, migrated),
            ("active", current, stats(26)),
            ("retry", current, stats(26)),
            ("cancel", current, current),
            ("adopt", current, stats(1, empty=True)),
            ("adopt-disabled", current, stats(1, empty=True)),
        ):
            if before is not None:
                path.write_text(before, encoding="ascii")
            check_fixture(exe, test, timeout=10)
            assert path.read_text(encoding="ascii") == expected, test
            assert not path.with_suffix(".dat.tmp").exists(), test
    print("PASS elimination persistence, menu and world transitions, v1/v2, shutdown and failed save")


if __name__ == "__main__":
    main()
