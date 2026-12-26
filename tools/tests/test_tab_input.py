"""Verify TAB routing, settings and kill counters against a controlled game scene."""

import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
from skeeto_core_paths import locate


ROOT = Path(__file__).resolve().parents[2]
CORE = ROOT / "src/skeeto/core"
SOURCE = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <string>
#include <vector>
#include "settings/skeeto_settings_registry.h"
static void TabBoardResetSettings() { SkeetoSettingsResetAll(); }
static void TabBoardSaveSettings(FILE* f) { assert(SkeetoSettingsSaveAll(f)); }
static bool TabBoardLoadSetting(const char* line) {
    const char* eq = strchr(line, '=');
    if (!eq || eq <= line || (size_t)(eq - line) >= 64) return false;
    char key[64]{}; memcpy(key, line, (size_t)(eq - line));
    const auto* mod = SkeetoSettingsModuleAt(0);
    if (!mod) return false;
    bool known = !strncmp(key, "tab_board", 9);
    if (!known) return false;
    for (int i = 0; i < mod->fieldCount; ++i)
        if (mod->fields[i].key && !strcmp(mod->fields[i].key, key)) {
            int v = 0;
            if (sscanf(eq + 1, "%d", &v) != 1) return false;
            SkeetoSettingsLoadLine(line);
            return true;
        }
    SkeetoSettingsLoadLine(line);
    return true;
}

void* g_engine = reinterpret_cast<void*>(1);
std::atomic_bool g_paintGameUiVisible{false};
static bool inGame = true, loading = false, hidden = false, features = true;
static DWORD now = 1000;
static int gathers = 0, rowClears = 0;
static std::vector<std::string> commands;
bool EngInGame() { return inGame; }
bool EngDrawingLoading() { return loading; }
bool HudCustomHidden() { return hidden; }
bool SkeetoFeaturesOn() { return features; }
void EngClientCmdUnrestricted(const char* command) { commands.emplace_back(command); }
void TabBoardRequestGather() { ++gathers; }
void TabBoardClearCachedRows() { ++rowClears; }
int HudClampScale(int scale) { return scale; }

#define GetTickCount FixtureTickCount
static DWORD FixtureTickCount() { return now; }
#include "tab/skeeto_tab_input.cpp"
#undef GetTickCount

static void CheckCommands(std::initializer_list<std::string> expected) {
    assert(commands == std::vector<std::string>(expected));
    commands.clear();
}

static void CheckKills(int uid, int common, int special, int survivors) {
    int ci, si, sk;
    TabBoardKillsFor(uid, &ci, &si, &sk);
    assert(ci == common && si == special && sk == survivors);
}

static void CheckSettings() {
    TabBoardResetSettings();
    const auto& settings = TabBoardDisplay();
    assert(settings.scale == 100 && settings.resolutionScale && settings.showSpecialStatus);
    assert(settings.maxRows == 16 && settings.style.alpha == 85);
    assert(settings.style.theme == PanelTheme::Beat && settings.style.motion);
    assert(!TabBoardLoadSetting("TAB_BOARD_SCALE=125"));
    assert(TabBoardLoadSetting("tab_board_scale=125"));
    assert(TabBoardLoadSetting("tab_board_res_scale=0"));
    assert(TabBoardLoadSetting("tab_board_si_status=0"));
    assert(TabBoardLoadSetting("tab_board_max_rows=20"));
    assert(!TabBoardLoadSetting("tab_board_max_rows=broken"));
    assert(TabBoardLoadSetting("tab_board_alpha=94"));
    assert(TabBoardLoadSetting("tab_board_style_bg_rgb=-3,40,400"));
    assert(TabBoardLoadSetting("tab_board_style_unknown=1"));
    assert(TabBoardLoadSetting("tab_board_style_theme=0"));
    assert(TabBoardLoadSetting("tab_board_style_motion=0"));
    FILE* file = tmpfile();
    assert(file);
    TabBoardSaveSettings(file);
    rewind(file);
    TabBoardResetSettings();
    char line[256];
    int count = 0;
    while (fgets(line, sizeof(line), file)) {
        assert(TabBoardLoadSetting(line));
        ++count;
    }
    assert(!ferror(file) && fclose(file) == 0 && count == 15);
    assert(settings.scale == 125 && !settings.resolutionScale && !settings.showSpecialStatus);
    assert(settings.maxRows == 24 && settings.style.alpha == 90);
    assert(settings.style.cr == 0 && settings.style.cg == 40 && settings.style.cb == 255);
    assert(settings.style.theme == PanelTheme::Classic && !settings.style.motion);
    assert(TabBoardLoadSetting("tab_board_style_theme=-1"));
    assert(settings.style.theme == PanelTheme::Classic);
    assert(TabBoardLoadSetting("tab_board_style_theme=3"));
    assert(TabBoardLoadSetting("tab_board_style_theme=4"));
    assert(settings.style.theme == PanelTheme::Classic);
}

static void CheckCheckpoint() {
    TabBoardResetCheckpointKills(true);
    TabBoardSampleCheckpointKills(10, 20, 10);
    CheckKills(10, 0, 0, 0);
    TabBoardSampleCheckpointKills(10, 25, 12);
    CheckKills(10, 5, 2, 0);
    TabBoardSampleCheckpointKills(10, 3, 13);
    TabBoardSampleCheckpointKills(10, 5, 14);
    CheckKills(10, 2, 4, 0);
    TabBoardResetCheckpointKills(false);
    CheckKills(10, 0, 0, 0);
    TabBoardSampleCheckpointKills(10, 5, 14);
    CheckKills(10, 5, 14, 0);
    TabBoardUndoCommonKill(10);
    TabBoardRecordKill(10, 2);
    CheckKills(10, 4, 14, 1);
}

int main() {
    CheckSettings();
    CheckCheckpoint();
    TabBoardResetInputDefaults();
    assert(!TabBoardEnabled() && TabBoardDoubleTapMs() == 280);
    SkCmd_TabDown(nullptr);
    SkCmd_TabVanillaDown(nullptr);
    SkCmd_TabUp(nullptr);
    assert(!TabBoardShowing());
    CheckCommands({"+showscores"});
    SkCmd_TabVanillaUp(nullptr);
    SkCmd_TabVanillaUp(nullptr);
    CheckCommands({"-showscores"});

    assert(TabBoardLoadInputSetting("tab_board=1"));
    assert(TabBoardEnabled());
    assert(TabBoardLoadInputSetting("tab_board_double_ms=999"));
    assert(TabBoardDoubleTapMs() == 600);
    assert(TabBoardLoadInputSetting("tab_board_double_ms=1"));
    assert(TabBoardDoubleTapMs() == 150);
    assert(!TabBoardLoadInputSetting("TAB_BOARD=0") && TabBoardEnabled());

    now = 2000;
    SkCmd_TabDown(nullptr);
    assert(TabBoardShowing() && gathers == 1);
    now += 20;
    SkCmd_TabDown(nullptr);
    assert(TabBoardShowing() && gathers == 1);
    SkCmd_TabVanillaDown(nullptr);
    assert(TabBoardShowing());  // The second binding has independent double-tap state.
    CheckCommands({});
    SkCmd_TabUp(nullptr);
    assert(!TabBoardShowing());
    CheckCommands({"+showscores"});
    SkCmd_TabVanillaUp(nullptr);
    CheckCommands({"-showscores"});

    now += 20;
    SkCmd_TabDown(nullptr);
    assert(!TabBoardShowing());  // Second tap swaps the Skeeto-first route.
    CheckCommands({"+showscores"});
    SkCmd_TabUp(nullptr);
    CheckCommands({"-showscores"});
    SkCmd_TabVanillaDown(nullptr);
    assert(TabBoardShowing() && gathers == 2);  // The other binding swaps in reverse.
    SkCmd_TabVanillaUp(nullptr);
    assert(!TabBoardShowing());
    CheckCommands({});

    now += 1000;
    SkCmd_TabDown(nullptr);
    assert(TabBoardShowing());
    g_paintGameUiVisible = true;
    TabBoardTick();
    assert(!TabBoardShowing() && rowClears == 1);
    CheckCommands({});
    SkCmd_TabUp(nullptr);
    SkCmd_TabDown(nullptr);
    assert(!TabBoardShowing());
    CheckCommands({"+showscores"});
    loading = true;
    TabBoardTick();
    assert(!TabBoardShowing() && rowClears == 2);
    CheckCommands({"-showscores"});
    SkCmd_TabUp(nullptr);
    TabBoardTick();
    CheckCommands({});

    loading = false;
    g_paintGameUiVisible = false;
    now += 20;
    SkCmd_TabDown(nullptr);
    assert(TabBoardShowing());  // Loading dropped the held and double-tap latches.
    inGame = false;
    TabBoardTick();
    assert(!TabBoardShowing() && rowClears == 3);
    SkCmd_TabUp(nullptr);
    CheckCommands({});

    inGame = true;
    now += 1000;
    SkCmd_TabVanillaDown(nullptr);
    CheckCommands({"+showscores"});
    TabBoardToggle();
    assert(!TabBoardEnabled() && !TabBoardShowing() && rowClears == 4);
    CheckKills(10, 0, 0, 0);
    CheckCommands({"-showscores"});
    SkCmd_TabVanillaUp(nullptr);
    CheckCommands({});
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-tab-input-") as temp:
        work = Path(temp)
        cpp = write_cpp(work / "fixture.cpp", SOURCE)
        exe = work / "fixture.exe"
        compile_cpp([cpp, locate("skeeto_tab_board_state.cpp"), locate("skeeto_panel_style.cpp"), locate("skeeto_ui_text.cpp"), locate("skeeto_settings_registry.cpp"), locate("skeeto_settings_fields.cpp")], exe, flags=CPP17, includes=[CORE], libs=[])
        check_fixture(exe, timeout=10)

    print("PASS TAB bindings, native scoreboard release, settings round trip and checkpoint rebase")


if __name__ == "__main__":
    main()
