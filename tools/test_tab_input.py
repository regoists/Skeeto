"""Verify TAB key routing against a controlled game scene and clock."""

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
SOURCE = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <string>
#include <vector>

void* g_engine = reinterpret_cast<void*>(1);
std::atomic_bool g_paintGameUiVisible{false};
static bool inGame = true, loading = false, hidden = false, features = true;
static DWORD now = 1000;
static int gathers = 0, rowClears = 0, killClears = 0;
static std::vector<std::string> commands;
bool EngInGame() { return inGame; }
bool EngDrawingLoading() { return loading; }
bool HudCustomHidden() { return hidden; }
bool SkeetoFeaturesOn() { return features; }
void EngClientCmdUnrestricted(const char* command) { commands.emplace_back(command); }
void TabBoardRequestGather() { ++gathers; }
void TabBoardClearCachedRows() { ++rowClears; }
void TabBoardKillsClear() { ++killClears; }

#define GetTickCount FixtureTickCount
static DWORD FixtureTickCount() { return now; }
#include "skeeto_tab_input.cpp"
#undef GetTickCount

static void CheckCommands(std::initializer_list<std::string> expected) {
    assert(commands == std::vector<std::string>(expected));
    commands.clear();
}

int main() {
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
    assert(!TabBoardEnabled() && !TabBoardShowing() && rowClears == 4 && killClears == 1);
    CheckCommands({"-showscores"});
    SkCmd_TabVanillaUp(nullptr);
    CheckCommands({});
}
'''


def main():
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = Path(subprocess.check_output([
        str(vswhere), "-latest", "-products", "*", "-requires",
        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath",
    ], text=True).strip())
    with tempfile.TemporaryDirectory(prefix="skeeto-tab-input-") as temp:
        work = Path(temp)
        (work / "fixture.cpp").write_text(SOURCE, encoding="utf-8")
        (work / "compile.bat").write_text(
            f'@echo off\ncall "{vs / "VC/Auxiliary/Build/vcvarsall.bat"}" x86 >nul\n'
            f'cl /nologo /EHsc /std:c++17 /utf-8 /I "{CORE}" fixture.cpp /Fe:fixture.exe\n',
            encoding="utf-8",
        )
        subprocess.run(["cmd", "/d", "/c", "compile.bat"], cwd=work, check=True)
        subprocess.run([str(work / "fixture.exe")], cwd=work, check=True, timeout=10)
    print("PASS TAB binding, double-tap, native scoreboard release and scene boundaries")


if __name__ == "__main__":
    main()
