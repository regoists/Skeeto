"""Exercise CS2 streak ownership and gold event attribution."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import ROOT, block, compile_run


PRELUDE = r"""
#include <Windows.h>
#include <cassert>
#include <cstring>
#include <cstdio>
#include "killfeed/skeeto_killfeed_types.h"
struct KillFeedRow {
    int vicUid, atkUid, atkSlot, atkTeam, vicTeam, vicKind, streakOrdinal;
    unsigned streakId;
    DWORD born, chargeBorn;
    bool envOnly, localAtk, hs, chargeBreak, hunterAirshot, jockeyAirshot;
};
struct KillFeedStreak {
    int uid, count; unsigned id; DWORD lastKill, comicBorn, stoppedAt; bool stopped;
};
KillFeedStreak g_kfStreaks[65]{};
unsigned g_kfNextStreakId;
bool g_optKillFeed = true;
bool g_killFeedAbs = false, g_killFeedIconModeLoaded = false;
int g_optKillFeedStyle = 1, g_killFeedAlign = 0, g_killFeedOffX = 0, g_killFeedOffY = 0;
int g_killFeedScale = 100, g_killFeedSiLang = 2, g_killFeedSide = 0, g_killFeedIconStyle = 1;
void KillFeedResetPos() {}
void KillFeedClear() {}
bool KillFeedStyleCs2() { return true; }
int KillFeedSlotOfUid(int uid) { return uid == 8 ? 3 : uid == 9 ? 4 : 0; }
struct Event { int attacker, victim; bool lunging, charging; };
int EvInt(void* ptr, const char* key, int fallback) {
    auto& ev = *static_cast<Event*>(ptr);
    if (!strcmp(key,"userid")) return ev.attacker;
    if (!strcmp(key,"hunteruserid") || !strcmp(key,"jockeyuserid")) return ev.victim;
    return fallback;
}
bool EvBool(void* ptr, const char* key, bool fallback) {
    auto& ev = *static_cast<Event*>(ptr);
    if (!strcmp(key,"islunging")) return ev.lunging;
    if (!strcmp(key,"charging")) return ev.charging;
    return fallback;
}
int EngPlayerForUserID(int uid) { return uid + 10; }
bool highEnough = true;
bool WorldNoticeJockeyHighEnough(int ent, int uid) { return ent == uid + 10 && highEnough; }
int markedKind, markedVictim, markedAttacker;
void mark(int kind, int victim, int attacker) { markedKind = kind; markedVictim = victim; markedAttacker = attacker; }
void KillFeedMarkChargeBreak(int v, int a) { mark(kKfVicCharger, v, a); }
void KillFeedMarkHunterHead(int v, int a) { mark(kKfVicHunter, v, a); }
void KillFeedMarkJockeyHead(int v, int a) { mark(kKfVicJockey, v, a); }
"""

CASES = r"""
int main() {
    assert(!g_killFeedCs2ModIcons); // missing key keeps the original atlas
    KillFeedSettingsLoad("killfeed_cs2_mod_icons", "1");
    assert(g_killFeedCs2ModIcons && g_killFeedIconStyle == 1);
    FILE* file = nullptr;
    assert(tmpfile_s(&file) == 0 && file);
    KillFeedSettingsSave(file);
    rewind(file);
    KillFeedSettingsResetDefaults();
    assert(!g_killFeedCs2ModIcons);
    for (char line[128]; fgets(line, sizeof line, file); ) {
        char* value = strchr(line, '=');
        assert(value);
        *value++ = '\0';
        KillFeedSettingsLoad(line, value);
    }
    fclose(file);
    assert(g_killFeedCs2ModIcons && g_killFeedIconStyle == 1);
    KillFeedSettingsLoad("killfeed_cs2_mod_icons", "0");
    assert(!g_killFeedCs2ModIcons);

    KillFeedRow teammate{}, local{};
    teammate.atkTeam = local.atkTeam = 2;
    teammate.vicTeam = local.vicTeam = 3;
    teammate.vicUid = local.vicUid = 30;
    teammate.vicKind = local.vicKind = kKfVicHunter;
    teammate.atkUid = 8; teammate.atkSlot = 3;
    local.atkUid = 9; local.atkSlot = 4; local.localAtk = true;
    for (int i = 1; i <= 5; ++i) {
        teammate.born = local.born = i * 500;
        KillFeedCreditStreak(teammate);
        KillFeedCreditStreak(local);
        assert(teammate.streakOrdinal == i && local.streakOrdinal == i);
        assert(teammate.streakId && teammate.streakId != local.streakId);
    }
    teammate.hs = true;
    assert(KillFeedIsHunterHeadRow(teammate));
    teammate.vicKind = kKfVicJockey;
    assert(KillFeedIsJockeyHeadRow(teammate));
    KillFeedRow dies{};
    dies.vicUid = 8; dies.born = 2600;
    KillFeedCreditStreak(dies);
    assert(g_kfStreaks[3].stopped && !g_kfStreaks[4].stopped);
    teammate.born = 2700;
    KillFeedCreditStreak(teammate);
    assert(teammate.streakOrdinal == 1 && teammate.streakId != local.streakId);
    teammate.atkUid = 18; teammate.born = 2800;
    KillFeedCreditStreak(teammate);
    assert(teammate.streakOrdinal == 1 && g_kfStreaks[3].uid == 18);
    const unsigned beforeTimeout = teammate.streakId;
    teammate.born += 12001;
    KillFeedCreditStreak(teammate);
    assert(teammate.streakOrdinal == 1 && teammate.streakId != beforeTimeout);
    teammate.envOnly = true; teammate.streakOrdinal = 0;
    KillFeedCreditStreak(teammate);
    assert(teammate.streakOrdinal == 0 && !KillFeedIsJockeyHeadRow(teammate));

    Event hit{8, 30, true, false};
    KillFeedOnGoldEvent(&hit, "hunter_headshot");
    assert(markedKind == kKfVicHunter && markedVictim == 30 && markedAttacker == 8);
    markedKind = 0; hit.lunging = false;
    KillFeedOnGoldEvent(&hit, "hunter_headshot");
    assert(!markedKind);
    hit.lunging = true;
    KillFeedOnGoldEvent(&hit, "jockey_headshot");
    assert(markedKind == kKfVicJockey && markedVictim == 30 && markedAttacker == 8);
    markedKind = 0; highEnough = false;
    KillFeedOnGoldEvent(&hit, "jockey_headshot");
    assert(!markedKind);
}
"""


def main():
    path = ROOT / "src/skeeto/core/killfeed/skeeto_killfeed_mod.cpp"
    source = path.read_text(encoding="utf-8-sig")
    names = (r"static bool KillFeedSurvivorKill", r"static bool KillFeedIsHunterHeadRow",
             r"static bool KillFeedIsJockeyHeadRow", r"static void KillFeedCreditStreak",
             r"void KillFeedOnGoldEvent", r"void KillFeedSettingsResetDefaults",
             r"static void KillFeedSettingsSave", r"static void KillFeedSettingsLoad")
    default_mode = next(line for line in source.splitlines() if line.startswith("bool g_killFeedCs2ModIcons = "))
    production = default_mode + "\n" + "\n".join(block(source, name) for name in names)
    with TemporaryDirectory(prefix="skeeto-killfeed-players-") as temp:
        compile_run(PRELUDE + production + CASES, Path(temp))
    print("PASS CS2 streak isolation, death and slot reuse, native gold event fields, and MOD icon persistence")


if __name__ == "__main__":
    main()
