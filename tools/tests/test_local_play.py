"""Exercise listen-only actions at menu, console, Paint, and reset boundaries."""
import _fixture_paths
import tempfile
from pathlib import Path

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def read(path):
    return (CORE / path).read_text(encoding="utf-8-sig")


def fixture():
    local = read("clientux/system/skeeto_local_play.cpp")
    settings = read("settings/skeeto_listen_local_settings.cpp")
    commands = read("bus/commands/skeeto_skcmd_client.cpp")
    menu = read("menu/pages/skeeto_local_listen_menu.cpp")
    health = read("clientux/combat/skeeto_si_health.cpp")
    features = block(read("menu/pages/skeeto_world_hud_menu.cpp"), r"^bool WorldHudPagesMenuKey\(")
    toggle = features.split("case InfectedHpMenuAction::Toggle:", 1)[1].split("break;", 1)[0]
    return "\n".join([
        STUBS,
        *[line for line in settings.splitlines() if line.startswith(("bool g_optLocalCharChange ", "bool g_optLocalBug"))],
        local[local.index("static wchar_t s_characterNotice"):local.index("static bool LocalPlayOptsWanted")],
        health[health.index("bool g_optClientInfectedHp ="):health.index("enum { kHpDropMax")],
        block(health, r"^static void LocalPlayClearHpTrack\(\) \{"),
        block(health, r"^void SiHealthResetLives\("),
        block(health, r"^void SiHealthToggleInfectedHp\("),
        "void ToggleInfectedHp() {" + toggle + "}",
        *[block(local, rf"^(?:static )?(?:int|void|bool) {name}\(") for name in (
            "LocalPlaySetCharChangeEnabled", "LocalPlayRememberChar", "LocalPlayChangeSurvivor",
            "LocalPlayCharacterFromToken", "LocalPlayQueueCharacter", "LocalPlayPumpCharacterCommand",
            "LocalPlayScheduleCharReapply", "ReapplyCharacterAfterTakeover", "LocalPlayCharacterTick",
            "LocalPlayMenuPickCharacter", "LocalPlayRestore", "GameEventsLocalPlayOnRoundBoundary",
            "LocalBugTeleport",
        )],
        *[block(commands, rf"^(?:static )?void SkCmd_{name}\(") for name in (
            "SetClientOption", "BugToggle", "BugTeleport", "CharacterChangeToggle", "Character",
        )],
        "bool key(int g_menuPage, int digit) {",
        *[block(menu, rf"^\s*if \(g_menuPage == kMenuPageLocal{name}\) \{{")
          for name in ("CharacterHub", "CharacterPick", "Bug")],
        "return false; }",
        TEST,
    ])


STUBS = r'''
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "clientux/system/skeeto_local_play.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/combat/skeeto_si_health.h"
#include "settings/skeeto_listen_local_settings.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "bus/commands/skeeto_skcmd_helpers.h"

bool host, inGame = true, point, cheats;
int changes, cache, restores, forgets, picks, queries, sends, saves, scheduled;
int offsets, stagger, tank, g_menuSub, lastPick = -1;
int EngLocal() { return 1; }
std::atomic_bool g_run{true}, g_listenHost{false};
bool features = true;
bool SkeetoFeaturesOn() { return features; }
int gameReads, noticeChecks;
bool EngInGame() { ++gameReads; return inGame; }
int team = 2, g_offTeam = 12;
void* EntGet(int local) { assert(local == 1); return &team; }
bool EntReadable(void* p) { return p == &team; }
int EntReadIntOr(const void*, int off, int fallback) { return off == 12 ? team : fallback; }
void PaintCharacterNotice() { ++noticeChecks; }
static ULONGLONG nowMs = 0xffffffffull - 79;
#define GetTickCount64() nowMs
bool ListenDetectHost() { return host; }
void LocalPlayPrecacheAllSurvivors(const char*) { assert(host && inGame); ++cache; }
void LocalPlayInvalidateCharacterOffset() { ++offsets; }
void ListenLocalRestoreNamed(const char* const* names) {
    assert(!strcmp(names[0], "precache_all_survivors") && !names[1]);
    ++restores;
}
void ListenLocalSnapForget(const char* name) {
    assert(!strcmp(name, "precache_all_survivors"));
    ++forgets;
}
bool LocalPlayChangeSurvivorAt(int, int prop, const char*, const wchar_t*, bool) {
    assert(host && inGame);
    lastPick = prop;
    ++changes;
    return true;
}
namespace skeeto_nav {
    bool BugNearestPoint(float* x, float* y, float* z) {
        assert(host && g_optLocalBug);
        ++queries;
        *x = 12.25f; *y = -1.75f; *z = 1.999f;
        return point;
    }
}
void* CvarFind(const char*) { return &cheats; }
bool CvarReadPair(void*, int*, float* out) { *out = cheats ? 1.f : 0.f; return true; }
void EngClientCmdUnrestricted(const char* text) {
    assert(point && host && g_optLocalBug);
    assert(strstr(text, "12.25 -1.75 2.00"));
    ++sends;
}
void EngClientCmd(const char*) {}
void MenuNavigate(int) {}
void MenuOpenFromChat(int) { ++picks; }
void Log(const char*, ...) {}
void ConEcho(const char*) {}
void StaggerHudClear() { ++stagger; }
void WorldTankPredictClear() { ++tank; }
void SaveSettings() { ++saves; }
#define GetTickCount() 200u
void RequestDeferredSettingsSave(DWORD when) { assert(when == 600); ++scheduled; }
const char* arg;
int CmdArgC(const int*) { return arg ? 2 : 1; }
const char* CmdArg(const int*, int) { return arg; }
inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }
inline const char* SkCmdArg(const int* cmd, int index) { return CmdArg(cmd, index); }
'''

TEST = r'''
int main() {
    key(kMenuPageLocalCharacterHub, 1); key(kMenuPageLocalCharacterPick, 2);
    key(kMenuPageLocalBug, 1); key(kMenuPageLocalBug, 3);
    SkCmd_BugToggle(nullptr); SkCmd_BugTeleport(nullptr);
    assert(!g_optLocalCharChange && !g_optLocalBug && !changes && !queries && !saves && !scheduled);

    // A preference can be saved before hosting. Executing a choice still needs a local server.
    arg = "on"; SkCmd_CharacterChangeToggle(nullptr);
    assert(g_optLocalCharChange && scheduled == 1 && !cache);
    arg = "coach"; SkCmd_Character(nullptr);
    assert(g_charCommandPending == -1);
    host = true;
    arg = "on"; SkCmd_CharacterChangeToggle(nullptr);
    assert(cache == 1 && scheduled == 2);
    arg = "unknown"; SkCmd_Character(nullptr); assert(g_charCommandPending == -1);
    arg = "Coach"; SkCmd_Character(nullptr); assert(g_charCommandPending == 2);
    host = false; LocalPlayPumpCharacterCommand();
    host = true; LocalPlayPumpCharacterCommand();
    assert(!changes && g_charCommandPending == -1);
    arg = "Z"; SkCmd_Character(nullptr);
    features = false;
    LocalPlayCharacterTick();
    assert(!changes);
    features = true;
    g_run = false; LocalPlayCharacterTick(); assert(!changes);
    g_run = true; LocalPlayCharacterTick();
    assert(changes == 1 && lastPick == 5);
    key(kMenuPageLocalCharacterPick, 8);
    assert(changes == 2 && lastPick == 7 && g_charWantProp == 7);
    SkCmd_Character(nullptr);
    // A takeover just before the 32-bit clock wraps must not fire early
    // or lose either reapply, even if a deadline lands exactly on zero.
    g_listenHost = host;
    LocalPlayScheduleCharReapply();
    const int before = gameReads;
    nowMs += 79; ReapplyCharacterAfterTakeover();
    assert(changes == 2 && gameReads == before);
    ++nowMs; ReapplyCharacterAfterTakeover(); assert(changes == 3 && lastPick == 7);
    nowMs += 369; ReapplyCharacterAfterTakeover(); assert(changes == 3);
    ++nowMs; ReapplyCharacterAfterTakeover(); assert(changes == 4);
    const int settled = gameReads;
    for (int i = 0; i < 1000; ++i) ReapplyCharacterAfterTakeover();
    assert(gameReads == settled);
    team = 1;
    LocalPlayScheduleCharReapply();
    nowMs += 450; ReapplyCharacterAfterTakeover(); assert(changes == 4);
    team = 2;
    LocalPlayScheduleCharReapply();
    s_characterNoticeUntil = 25; s_characterNotice[0] = L'A';
    LocalPlayRestore("left-listen");
    assert(g_charCommandPending == -1 && offsets == 1 && !s_characterNoticeUntil && !s_characterNotice[0]);
    assert(g_charWantProp == 7);
    nowMs += 500; LocalPlayCharacterTick();
    assert(changes == 4 && !g_charReapplyAt && !g_charReapplyAt2);
    SkCmd_Character(nullptr);
    g_charReapplyAt = g_charReapplyAt2 = 10;
    key(kMenuPageLocalCharacterHub, 1);
    assert(!g_optLocalCharChange && restores == 1 && forgets == 1 && saves == 1);
    assert(g_charCommandPending == -1 && g_charWantProp == -1 && !g_charWantModel[0] && !g_charWantName[0]);
    assert(!g_charReapplyAt && !g_charReapplyAt2);

    const int disabled = noticeChecks;
    LocalPlayCharacterTick();
    assert(noticeChecks == disabled);
    key(kMenuPageLocalBug, 3); assert(!queries);
    key(kMenuPageLocalBug, 1); assert(g_optLocalBug && saves == 2);
    key(kMenuPageLocalBug, 3); assert(queries == 1 && !sends);
    point = true; host = false;
    SkCmd_BugTeleport(nullptr); assert(!LocalBugTeleport() && queries == 1);
    host = true; SkCmd_BugTeleport(nullptr);
    cheats = true; key(kMenuPageLocalBug, 3);
    assert(sends == 2 && queries == 3 && saves == 2);
    arg = "invalid"; SkCmd_BugToggle(nullptr); assert(g_optLocalBug && scheduled == 2);
    arg = "off"; SkCmd_BugToggle(nullptr);
    assert(!g_optLocalBug && scheduled == 3 && !LocalBugTeleport());
    SkCmd_BugToggle(nullptr); assert(scheduled == 4);

    // SI health is independent of listen-server ownership.
    host = false;
    g_hpTrackEnt = g_hpLocalSiEnt = 12;
    g_hpLifeUid[64] = 1; g_hpLifeDead[64] = true;
    ToggleInfectedHp(); assert(g_hpTrackEnt);
    ToggleInfectedHp();
    assert(!g_hpTrackEnt && !g_hpLocalSiEnt && !g_hpLifeUid[64] && !g_hpLifeDead[64]);
    g_hpMax[1] = 600; g_hpLifeSpawn[1] = 7; g_witchId[0] = 13;
    GameEventsLocalPlayOnRoundBoundary(false); assert(g_hpMax[1] == 600 && g_witchId[0] == 13);
    GameEventsLocalPlayOnRoundBoundary(true);
    assert(!g_hpMax[1] && !g_hpLifeSpawn[1] && !g_witchId[0] && stagger == 2 && tank == 2);
}
'''


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-local-play-") as path:
        work = Path(path)
        exe = work / "local-play.exe"
        compile_cpp([write_cpp(work / "local-play.cpp", fixture())], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("Local host gates, menu/command actions, and SI lifetime resets passed")
