"""Exercise CS2 streak ownership and gold event attribution."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import ROOT, block, compile_run


PRELUDE = r"""
#include <Windows.h>
#include <cassert>
#include "shared/skeeto_animation_clock.h"
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "killfeed/skeeto_killfeed_types.h"
struct KillFeedRow {
    int vicUid, atkUid, atkSlot, atkTeam, vicTeam, vicKind, streakOrdinal, wep;
    unsigned streakId;
    DWORD born, chargeBorn;
    bool envOnly, localAtk, hs, chargeBreak, hunterAirshot, jockeyAirshot;
    int witchWeaponUid;
    bool pendingBotAttacker, pendingBotVictim;
    wchar_t atk[20], vic[20];
};
static int nameLookups;
static bool BotNameCopyDisplayForUser(int uid, wchar_t* out, int cap) {
    ++nameLookups;
    if (uid != 8) return false;
    wcscpy_s(out, cap, L"Custom");
    return true;
}
static void KillFeedResolveWitchWeapon(KillFeedRow&) { assert(false); }
struct KillFeedStreak {
    int uid, count; unsigned id; DWORD lastKill, comicBorn, stoppedAt; bool stopped;
};
KillFeedStreak g_kfStreaks[65]{};
KillFeedRow g_killFeed[1]{};
int g_killFeedN;
struct KillFeedGoldMark { int victimUid, attackerUid; DWORD born; };
KillFeedGoldMark g_kfCharges[8]{}, g_kfHunterHeads[8]{}, g_kfJockeyHeads[8]{};
int g_kfNextCharge, g_kfNextHunter, g_kfNextJockey;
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
    if (!strcmp(key,"userid")) return ev.charging ? ev.victim : ev.attacker;
    if (!strcmp(key,"attacker")) return ev.attacker;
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
bool VictimWasAirborne(int, bool jockey, bool) { return !jockey || highEnough; }
bool WorldNoticeChargeWindow(int) { return true; }
"""

CASES = r"""
int main() {
    wchar_t label[20]{};
    KillFeedCopyUtf8(label, 20, "1234567890123456789012345678901");
    assert(!wcscmp(label, L"1234567890123456789"));
    KillFeedCopyUtf8(label, 20, u8"123456789012345678\U0001F680");
    assert(!wcscmp(label, L"123456789012345678"));
    KillFeedCopyUtf8(label, 20, u8"玩家");
    assert(!wcscmp(label, L"玩家"));
    KillFeedRow bots{};
    bots.atkUid = 8; bots.vicUid = 30;
    wcscpy_s(bots.vic, L"Original");
    bots.pendingBotAttacker = bots.pendingBotVictim = true;
    KillFeedResolvePaintFields(bots);
    KillFeedResolvePaintFields(bots);
    assert(nameLookups == 2 && !wcscmp(bots.atk, L"Custom") && !wcscmp(bots.vic, L"Original"));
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
    teammate.wep = kKfMelee;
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

    for (const auto& special : {kKfVicHunter, kKfVicJockey, kKfVicCharger}) {
        const char* event = special == kKfVicHunter ? "hunter_headshot"
            : special == kKfVicJockey ? "jockey_headshot" : "charger_killed";
        for (const char* weapon : {"rifle", "pumpshotgun", "player", "chainsaw", "katana", "melee"}) {
            KillFeedRow row{};
            row.atkUid = 8; row.atkTeam = 2;
            row.vicUid = 30; row.vicTeam = 3; row.vicKind = special;
            row.hs = true;
            row.wep = KillFeedWepFromName(weapon, 0);
            const bool knife = !strcmp(weapon, "katana") || !strcmp(weapon, "melee");
            const auto checkGold = [special, knife](const KillFeedRow& r) {
                assert(r.chargeBreak == (knife && special == kKfVicCharger));
                assert(r.hunterAirshot == (knife && special == kKfVicHunter));
                assert(r.jockeyAirshot == (knife && special == kKfVicJockey));
            };
            Event hit{row.atkUid, row.vicUid, true, special == kKfVicCharger};
            g_killFeedN = 0;
            KillFeedOnGoldEvent(&hit, event); // event before player_death
            row.born = SkeetoAnimationMs();
            KillFeedRow pending = row;
            KillFeedApplyGoldPending(pending);
            checkGold(pending);

            g_killFeed[0] = row;
            g_killFeedN = 1;
            KillFeedOnGoldEvent(&hit, event); // event after player_death
            checkGold(g_killFeed[0]);

            g_optKillFeed = false; // SIGNAL is the sole consumer
            KillFeedGoldFromDeathState(row);
            assert(!row.hunterAirshot && !row.jockeyAirshot && !row.chargeBreak);
            g_optKillFeed = true;
            KillFeedGoldFromDeathState(row); // no separate event
            checkGold(row);
            g_killFeedN = 0;
        }
    }
    highEnough = false;
    KillFeedRow low{};
    low.atkUid = 8; low.atkTeam = 2;
    low.vicUid = 30; low.vicTeam = 3; low.vicKind = kKfVicJockey;
    low.hs = true; low.wep = kKfMelee; low.born = SkeetoAnimationMs();
    g_killFeed[0] = low;
    g_killFeedN = 1;
    Event hit{8, 30, true, false};
    KillFeedOnGoldEvent(&hit, "jockey_headshot");
    assert(!g_killFeed[0].jockeyAirshot);
    KillFeedGoldFromDeathState(low);
    assert(!low.jockeyAirshot);

    low.vicKind = kKfVicHunter;
    g_killFeed[0] = low;
    hit.lunging = false;
    KillFeedOnGoldEvent(&hit, "hunter_headshot");
    assert(!g_killFeed[0].hunterAirshot);
}
"""


def main():
    path = ROOT / "src/skeeto/core/killfeed/skeeto_killfeed_mod.cpp"
    source = path.read_text(encoding="utf-8-sig")
    names = (r"^void KillFeedCopyUtf8", r"static void KillFeedResolvePaintFields", r"static int KillFeedWepFromName", r"static bool KillFeedSurvivorKill",
             r"static bool KillFeedGoldWeapon", r"static bool KillFeedIsHunterHeadRow",
             r"static bool KillFeedIsJockeyHeadRow", r"static void KillFeedCreditStreak",
             r"static void KillFeedApplyGoldPending", r"void KillFeedMarkChargeBreak",
             r"void KillFeedMarkHunterHead", r"void KillFeedMarkJockeyHead",
             r"void KillFeedOnGoldEvent", r"void KillFeedSettingsResetDefaults")
    table = block(source, r"^static const SkeetoSettingsField kKillFeedFields\[\] = \{") + ";"
    # The registry drives the production table and the legacy loader under these names.
    table += r"""
static constexpr int kKillFeedRows = static_cast<int>(sizeof(kKillFeedFields) / sizeof(kKillFeedFields[0]));
static void KillFeedSettingsSave(FILE* f) { WriteSettingFieldsForFixture(f, kKillFeedFields, kKillFeedRows); }
static void KillFeedSettingsLoad(const char* k, const char* v) {
    SkeetoSettingsFieldsLoad(kKillFeedFields, kKillFeedRows, k, v, false);
    KillFeedLegacyLoad(k, v);
}
"""
    table = block(source, r"^static void KillFeedLegacyLoad") + "\n" + table
    default_mode = next(line for line in source.splitlines() if line.startswith("bool g_killFeedCs2ModIcons = "))
    weapon_constants = source[source.index("static constexpr int kKfPistol"):source.index("struct KillFeedRow")]
    death_state = block(source.split("// CS2 gold rows:", 1)[1], r"^\tif \(g_optKillFeed && KillFeedStyleCs2", label=path)
    production = weapon_constants + default_mode + "\n" + "\n".join(block(source, name) for name in names) + "\n" + table
    with TemporaryDirectory(prefix="skeeto-killfeed-players-") as temp:
        compile_run('#include "settings/skeeto_settings_fields.cpp"\n#include "test_support/settings_capture.h"\n' + PRELUDE + production + "\nvoid KillFeedGoldFromDeathState(KillFeedRow& row) {\n"
                    "const int vicKind = row.vicKind, vicUid = row.vicUid;\n" + death_state + "\n}\n" + CASES,
                    Path(temp))
    print("PASS CS2 streak isolation, death and slot reuse, knife-only gold events and fallback, and MOD icon persistence")


if __name__ == "__main__":
    main()
