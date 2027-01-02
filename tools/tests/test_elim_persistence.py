"""Run the production kill-stat owner against isolated on-disk saves."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp, write_cpp


FIXTURE = r"""
#include "hud/satellite/skeeto_elim_persist.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <cstdio>
#include <direct.h>
#include <string>
#include <thread>
#include <Windows.h>

static thread_local bool onWorker;
static void (*duringIo)();
static int paths;

bool g_optHudResolutionScale = false;
bool SurfGetScreenSize(int*, int*) { assert(false); return false; }
void RequestDeferredSettingsSave(std::uint32_t) { assert(false); }
void HudStatusInvalidateFont() { assert(false); }
void ClientDmgNumInvalidateFonts() { assert(false); }
void AttackClearUnusedTrackers() { assert(!onWorker); }

static void ToggleHud(bool enabled) {
    assert(g_elimHud.mode == 3 && g_elimHud.enabled != enabled);
    ElimHudApplyEdit(ElimHudEdit::Toggle, 0);
    assert(g_elimHud.enabled == enabled);
}

void SkeetoGameRoot(char* out, size_t n) {
    assert(onWorker);
    ++paths;
    if (duringIo) {
        // Pause a real worker read/write at path resolution. A separate
        // thread changes the HUD before the worker can continue.
        std::thread paint(duringIo);
        paint.join();
        duringIo = nullptr;
    }
    snprintf(out, n, ".");
}

static void Pump(bool shutdown = false, bool paint = true) {
    onWorker = true;
    ElimPersistWorker(shutdown);
    onWorker = false;
    if (!shutdown && paint) ElimPersistApplyLoaded();
}

static void Credit() {
    g_elimSi.fetch_add(1, std::memory_order_relaxed);
    ElimPersistMarkChanged();
}

static void CloseAndDisconnect() {
    ToggleHud(false);
    assert(ElimPersistOnWorldBoundary(true));
    assert(!g_elimSi && !g_elimTank);
}

static void DelayedLoad(const std::string& test) {
    Credit(); // A HUD suite already counted this before persistence was active.
    ToggleHud(true);
    Credit();
    if (test == "clear-before") {
        ElimResetCounts();
        Pump();
        assert(!paths && !g_elimSi);
    } else if (test == "clear-after") {
        Pump(false, false);
        ElimResetCounts();
        ElimPersistApplyLoaded();
        assert(!g_elimSi && !g_elimCi);
    } else if (test == "close-before") {
        CloseAndDisconnect();
        Pump();
        assert(paths == 3 && !g_elimSi);
        ToggleHud(true);
        Pump();
        assert(g_elimSi == 26 && g_elimCi == 16 && g_elimTank == 8);
    } else if (test == "no-paint") {
        return; // Shutdown must still combine and write the delta.
    } else if (test == "denied") {
        HANDLE busy = CreateFileA("skeeto_elim_stats.dat", GENERIC_READ, 0, nullptr,
                                  OPEN_EXISTING, 0, nullptr);
        assert(busy != INVALID_HANDLE_VALUE);
        assert(!ElimPersistOnWorldBoundary(true));
        Pump();
        assert(paths == 1 && g_elimSi == 2);
        assert(CloseHandle(busy));
        Pump();
        assert(paths == 1); // No polling. The next boundary can retry.
    } else if (test == "read-reset") {
        duringIo = [] { ElimResetCounts(); Credit(); };
        Pump();
        assert(g_elimSi == 1 && !g_elimCi);
    } else if (test == "closed-legacy") {
        duringIo = CloseAndDisconnect;
        Pump();
        ToggleHud(true);
        ElimPersistApplyLoaded();
        assert(g_elimSi == 26 && g_elimHsPool == 7 && !g_elimWitch && !g_elimTank);
    } else if (test == "read-close") {
        duringIo = CloseAndDisconnect;
        Pump();
        assert(!g_elimSi);
    } else if (test == "read-adopt") {
        duringIo = [] {
            ElimHudApplyEdit(ElimHudEdit::Mode, 1);
            ElimResetCounts();
            ElimHudApplyEdit(ElimHudEdit::Mode, -1);
            Credit();
        };
        Pump();
        assert(g_elimSi == 1 && !g_elimCi);
    } else {
        duringIo = Credit;
        Pump(false, false);
        Credit();
        assert(g_elimSi == 4);
        ElimPersistApplyLoaded();
        ElimPersistApplyLoaded();
        assert(g_elimSi == (test == "limit" ? INT_MAX : 28));
        assert(g_elimTank == 8 && g_elimWitch == 9);
    }
}

static void ClosingSave(const std::string& test) {
    Credit();
    if (test == "leave-mode") {
        ElimPersistOnModeChange(3, 2, true);
        ElimResetCounts();
    } else if (test == "write-close") {
        assert(!ElimPersistOnWorldBoundary(true));
        duringIo = [] {
            CloseAndDisconnect();
            ToggleHud(true);
            assert(g_elimSi == 26);
            Credit();
            CloseAndDisconnect();
        };
    } else {
        CloseAndDisconnect();
        if (test == "disabled-mode") {
            ElimHudApplyEdit(ElimHudEdit::Mode, 1);
            ElimHudApplyEdit(ElimHudEdit::Mode, -1);
        }
    }
    if (test == "close-retry") assert(!_mkdir("skeeto_elim_stats.dat.tmp"));
    Pump();
    assert(!g_elimSi && !duringIo);
    if (test == "close-retry") assert(!_rmdir("skeeto_elim_stats.dat.tmp"));
    if (test == "reopen") {
        Credit(); // Counts while disabled do not belong to the saved session.
        ToggleHud(true);
        assert(g_elimSi == 26 && g_elimTank == 8);
        Credit();
    }
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string test = argv[1];
    const bool manual = test == "adopt" || test == "adopt-disabled";
    const bool closing = test == "leave-mode" || test == "write-close" || test == "disabled-mode"
                         || test == "reopen" || test == "close-retry";
    const bool enabled = closing || test == "active" || test == "retry" || test == "adopt";
    SkeetoSettingsResetAll();
    ElimHudSettingsLoadBegin();
    SkeetoSettingsLoadLine(enabled ? "elim=1" : "elim=0");
    SkeetoSettingsLoadLine(manual ? "elim_mode=0" : "elim_mode=3");
    ElimHudSettingsLoadEnd();
    assert(g_elimHud.enabled == enabled && g_elimHud.mode == (manual ? 0 : 3));
    onWorker = true;
    ElimPersistStartup(g_elimHud.enabled, g_elimHud.mode);
    onWorker = false;
    if (manual) {
        Credit();
        if (enabled) {
            ElimHudApplyEdit(ElimHudEdit::Mode, -1);
        } else {
            for (int next : {2, 1, 3}) {
                ElimHudApplyEdit(ElimHudEdit::Mode, 1);
                assert(g_elimHud.mode == next && !paths);
            }
            ToggleHud(true);
        }
        assert(g_elimHud.mode == 3);
        Pump();
        assert(!paths && g_elimSi == 1);
        ElimHudApplyEdit(ElimHudEdit::Mode, 1);
        Pump();
        assert(paths == 2);
    } else if (test == "cancel") {
        ToggleHud(true);
        ToggleHud(false);
        Credit();
        assert(!ElimPersistOnWorldBoundary(false) && g_elimSi == 1);
        assert(ElimPersistOnWorldBoundary(true) && !g_elimSi);
        Pump();
        assert(!paths);
    } else if (closing) {
        ClosingSave(test);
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
    } else if (test == "shutdown" || test == "legacy" || test == "missing" || test == "invalid") {
        ToggleHud(true);
        assert(!paths && !g_elimSi);
        assert(!ElimPersistOnWorldBoundary(false));
        if (test != "shutdown") {
            Pump();
            assert(paths == 3 && !g_elimTank && !g_elimWitch);
            if (test == "legacy") assert(g_elimSi == 25 && g_elimHsPool == 7);
            else assert(!g_elimSi);
        }
    } else {
        DelayedLoad(test);
    }
    Pump(true);
    assert(!duringIo);
    if (test == "cancel") assert(!paths);
    if (test == "shutdown") assert(paths == 3 && !g_elimSi);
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
        compile_cpp([cpp, CORE / "hud/satellite/skeeto_elim_persist.cpp", CORE / "hud/shared/skeeto_hud_layout.cpp",
                     CORE / "settings/skeeto_elim_hud_settings.cpp", CORE / "settings/skeeto_settings_registry.cpp",
                     CORE / "settings/skeeto_settings_fields.cpp"], exe,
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
            ("clear-before", current, stats(0, empty=True)),
            ("clear-after", current, stats(0, empty=True)),
            ("close-before", current, stats(26)),
            ("no-paint", current, stats(26)),
            ("denied", current, stats(26)),
            ("read-reset", current, stats(1, empty=True)),
            ("read-close", current, stats(26)),
            ("closed-legacy", legacy, migrated.replace("si=25", "si=26")),
            ("read-adopt", current, stats(1, empty=True)),
            ("delta", current, stats(28)),
            ("limit", stats(2147483646), stats(2147483647)),
            ("leave-mode", current, stats(26)),
            ("disabled-mode", current, stats(26)),
            ("close-retry", current, stats(26)),
            ("write-close", current, stats(27)),
            ("reopen", current, stats(27)),
        ):
            if before is not None:
                path.write_text(before, encoding="ascii")
            check_fixture(exe, test, timeout=10)
            assert path.read_text(encoding="ascii") == expected, test
            assert not path.with_suffix(".dat.tmp").exists(), test
    print("PASS elimination persistence, menu and world transitions, v1/v2, shutdown and failed save")


if __name__ == "__main__":
    main()
