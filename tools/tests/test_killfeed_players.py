"""Exercise CS2 streak ownership and gold event attribution."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


PRELUDE = r"""
#include <Windows.h>
#include <cassert>
#include "shared/skeeto_animation_clock.h"
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <sstream>
#include "killfeed/skeeto_killfeed_mod.h"
#include "killfeed/skeeto_killfeed_settings.h"
#include "settings/skeeto_settings_registry.h"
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
int g_killFeedLastWitch;
DWORD g_killFeedLastWitchAt;
void StockDamageRecordResetSearch() {}
bool g_optHudResolutionScale = false;
bool SurfGetScreenSize(int* w, int* h) { *w = 1920; *h = 1080; return true; }
void RequestDeferredSettingsSave(std::uint32_t) {}
struct Cvar { float value = 7; bool readable = true; int writes = 0; } cvar;
void* CvarFind(const char*) { return &cvar; }
bool CvarReadPair(void*, int*, float* out) {
    if (!cvar.readable) return false;
    *out = cvar.value;
    return true;
}
bool CvarWriteValue(const char*, const char* value) {
    ++cvar.writes;
    cvar.value = strtof(value, nullptr);
    return true;
}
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
bool AttackJockeyHighEnough(int ent, int uid) { return ent == uid + 10 && highEnough; }
bool VictimWasAirborne(int, bool jockey, bool) { return !jockey || highEnough; }
bool AttackChargeWindow(int) { return true; }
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
    // Never overwrite a stock death-notice cvar without an original value.
    KillFeedCvarPin pin{};
    const char* key = "hud_dmgrecord_persisttime_deaths";
    cvar.readable = false;
    KillFeedPinCvar(&pin, key, 0.f);
    KillFeedUnpinCvar(&pin);
    assert(!pin.have && cvar.value == 7 && !cvar.writes);
    KillFeedPinCvar(&pin, key, 0.f);
    cvar.readable = true;
    KillFeedPinCvar(&pin, key, 0.f);
    assert(pin.have && cvar.value == 0 && cvar.writes == 1);
    cvar.readable = false;
    KillFeedPinCvar(&pin, key, 0.f);
    assert(cvar.writes == 1);
    cvar.readable = true;
    KillFeedUnpinCvar(&pin);
    assert(!pin.have && cvar.value == 7 && cvar.writes == 2);

    const auto& settings = g_killFeedSettings;
    SkeetoSettingsResetAll();
    assert(!settings.cs2ModIcons && settings.iconMode == 2);
    SkeetoSettingsLoadLine("killfeed_icon_mode=1");
    SkeetoSettingsLoadLine("killfeed_icon_style=0");
    assert(settings.iconMode == 1);
    SkeetoSettingsResetAll();
    SkeetoSettingsLoadLine("killfeed_icon_style=0");
    assert(settings.iconMode == 0);
    SkeetoSettingsLoadLine("killfeed_icon_mode=1");
    SkeetoSettingsLoadLine("killfeed_cs2_mod_icons=1");
    static SkeetoSettingsSnapshot saved;
    assert(SkeetoSettingsSaveAll(saved));
    SkeetoSettingsResetAll();
    assert(!settings.cs2ModIcons && settings.iconMode == 2);
    std::istringstream input(saved.Data());
    for (std::string line; std::getline(input, line); )
        SkeetoSettingsLoadLine(line.c_str());
    assert(settings.cs2ModIcons && settings.iconMode == 1);
    SkeetoSettingsLoadLine("killfeed_cs2_mod_icons=0");
    assert(!settings.cs2ModIcons);
    int x = 0, y = 0;
    KillFeedPlace(1920, 1080, 300, 90, x, y);
    assert(settings.absolute && x == 1592 && y == 48);
    KillFeedApplyEdit(KillFeedEdit::CycleStyle, 1);
    KillFeedPlace(1920, 1080, 350, 100, x, y);
    assert(settings.x == 1592 && settings.y == 48);
    KillFeedApplyEdit(KillFeedEdit::ResetPosition, 0);
    KillFeedPlace(1920, 1080, 350, 100, x, y);
    assert(settings.absolute && x == 1560 && y == 72);
    KillFeedApplyEdit(KillFeedEdit::Toggle, 0);
    assert(settings.enabled && settings.style == 1);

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

            KillFeedApplyEdit(KillFeedEdit::Toggle, 0); // SIGNAL is the sole consumer
            assert(!settings.enabled && g_killFeedN == 0 && !g_kfNextStreakId);
            KillFeedGoldFromDeathState(row);
            assert(!row.hunterAirshot && !row.jockeyAirshot && !row.chargeBreak);
            KillFeedApplyEdit(KillFeedEdit::Toggle, 0);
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
    path = CORE / "killfeed/skeeto_killfeed_mod.cpp"
    source = path.read_text(encoding="utf-8-sig")
    names = (r"^static bool KillFeedStyleCs2", r"^static void KillFeedClearCs2State", r"^void KillFeedClear",
             r"^static void KillFeedPinCvar", r"^static void KillFeedUnpinCvar", r"^void KillFeedCopyUtf8", r"static void KillFeedResolvePaintFields", r"static int KillFeedWepFromName", r"static bool KillFeedSurvivorKill",
             r"static bool KillFeedGoldWeapon", r"static bool KillFeedIsHunterHeadRow",
             r"static bool KillFeedIsJockeyHeadRow", r"static void KillFeedCreditStreak",
             r"static void KillFeedApplyGoldPending", r"void KillFeedMarkChargeBreak",
             r"void KillFeedMarkHunterHead", r"void KillFeedMarkJockeyHead",
             r"void KillFeedOnGoldEvent")
    pin = block(source, r"^struct KillFeedCvarPin") + ";"
    weapon_constants = source[source.index("static constexpr int kKfPistol"):source.index("struct KillFeedRow")]
    death_state = block(source.split("// CS2 gold rows:", 1)[1], r"^\tif \(g_killFeedSettings\.enabled && KillFeedStyleCs2", label=path)
    production = weapon_constants + pin + "\n" + "\n".join(block(source, name) for name in names)
    with TemporaryDirectory(prefix="skeeto-killfeed-players-") as temp:
        work = Path(temp)
        cpp = write_cpp(work / "fixture.cpp", PRELUDE + production + "\nvoid KillFeedGoldFromDeathState(KillFeedRow& row) {\n"
                        "const int vicKind = row.vicKind, vicUid = row.vicUid;\n" + death_state + "\n}\n" + CASES)
        exe = work / "fixture.exe"
        compile_cpp([cpp, CORE / "killfeed/skeeto_killfeed_settings.cpp", CORE / "hud/shared/skeeto_hud_layout.cpp",
                     CORE / "settings/skeeto_settings_fields.cpp", CORE / "settings/skeeto_settings_registry.cpp"],
                    exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
        check_fixture(exe)
    print("PASS CS2 streak isolation, death and slot reuse, knife-only gold events and fallback, and MOD icon persistence")


if __name__ == "__main__":
    main()
