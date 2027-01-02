"""Exercise the production bounded inventory walk and its shared Paint cache."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run

HOST = r'''
#include "hud/team/skeeto_team_roster.h"
#include <cassert>
#include <cctype>
#include <cstring>

struct Pawn { int handles[16]; };
Pawn player{{1,2,3,4,5,6,7,8}}, other{{1}};
const char* classes[] = {nullptr, "CWeaponAK47", "CPistol", "CPipeBomb",
    "CFirstAidKit", "CPainPills", nullptr, "CVomitJar", "CWeaponMelee"};
int g_offMyWeapons = offsetof(Pawn, handles);
int probes, queries, serverReads;
void* badAddress;
bool hasStem;
DWORD tick = 100;
#define GetTickCount() tick
TeamHudGearCache g_teamHudGearCache[33]{};
bool EntReadable(void* p) { return p != nullptr; }
bool PtrCommitted(void* p) { return p != badAddress; }
int EntIndexFromHandle(int handle) { ++probes; return handle; }
void* EntGet(int index) { return &classes[index]; }
bool EntNetworkable(int index) { return index != 7; }
const char* EntNetClassName(int index) { ++queries; return classes[index]; }
int TeamHudWepKindCorrected(int, const char* cn) { return TeamHudWepKind(cn); }
void TeamHudFillMeleeStem(int, char* out, int size) { strcpy_s(out, size, hasStem ? "knife" : ""); }
void TeamHudReadGunAmmo(void* pawn, int index, int, int* clip, int* ammo) {
    *clip = index == 1 ? 30 : 15;
    if (ammo && pawn == &other) *ammo = 0;
}
int ListenReadPlayerReserveAmmo(int ent, int index) {
    ++serverReads;
    assert(ent == 32 && index == 1);
    return 112;
}
'''

CASES = r'''
int main() {
    assert(TeamHudWepKind("CHuntingRifle") == TW_Hunt);
    assert(TeamHudWepKind("CWeaponRifle") == TW_M16);
    assert(TeamHudWepKindFromDeathWeapon("RIFLE_AK47") == TW_Ak);
    assert(TeamHudWepKindFromDeathWeapon("fireaxe") == TW_Melee);
    assert(TeamHudWepKindFromDeathWeapon("weapon_hunting_rifle") == TW_Hunt);
    TeamHudSlot out{};
    auto sample = [&](DWORD time, DWORD age, int walks, Pawn& pawn) {
        tick = time;
        TeamHudReadWepsCached(&pawn, 32, &out, age);
        assert(probes == walks * 16);
    };
    sample(100, 250, 1, player);
    assert(queries == 7 && serverReads == 1);
    assert(out.wep == TW_Ak && out.priWepIdx == 1 && out.clip == 30 && out.ammo == 112);
    assert(out.side == TW_Melee && out.sideWepIdx == 8 && !out.melee[0]);
    assert(out.nadeValid && out.nade == TW_Pipe && out.nadeIdx == 3);
    assert(out.kit == TW_Kit && out.kitIdx == 4 && out.pills == TW_Pills && out.pillsIdx == 5);
    // A missing melee model gets one early retry. Reads return a copy.
    out.wep = TW_None;
    hasStem = true;
    sample(149, 250, 1, player);
    assert(!out.melee[0] && out.wep == TW_Ak);
    sample(150, 250, 2, player);
    assert(!strcmp(out.melee, "knife"));
    sample(151, 200, 3, player);
    sample(200, 100, 4, player);
    sample(299, 250, 4, player);
    sample(300, 100, 5, player);
    assert(serverReads == 5);
    sample(301, 250, 6, other);
    assert(serverReads == 5 && out.ammo == 0 && !out.side && !out.nade && out.nadeValid);
    // Deadline comparison must work across DWORD wraparound.
    sample(0xfffffff0u, 100, 7, player);
    sample(83, 100, 7, player);
    sample(84, 100, 8, player);
    // A partial handle array is different from an empty or stale slot.
    badAddress = &player.handles[2];
    tick = 184;
    TeamHudReadWepsCached(&player, 32, &out, 100);
    assert(probes == 130 && !out.nadeValid && !out.nade && out.side == TW_Pistol && out.sideClip == 15);
}
'''


def main():
    hud = locate("skeeto_team_hud.cpp").read_text(encoding="utf-8-sig")
    icons = locate("skeeto_team_hud_icons.cpp").read_text(encoding="utf-8-sig")

    def functions(source, names):
        return "\n".join(block(source, rf"^(?:bool|int|void) {name}\([^;]*?\) \{{") for name in names)

    fixture = "\n".join([
        '#include "hud/team/skeeto_team_roster.h"\n#include <cctype>',
        functions(hud, ["TeamHudHas", "TeamHudCnIHas", "TeamHudIsHuntRifle", "TeamHudWepKind",
                        "TeamHudWepKindFromDeathWeapon", "TeamHudIsGun", "TeamHudIsSide", "TeamHudIsPrimary"]),
        functions(icons, ["TeamHudIsNade", "TeamHudIsKit", "TeamHudIsPills"]),
        HOST, functions(hud, ["TeamHudReadWeps", "TeamHudCopyGear", "TeamHudReadWepsCached"]), CASES,
    ])
    with TemporaryDirectory(prefix="skeeto-survivor-gear-") as temp:
        compile_run(fixture, Path(temp))
    print("PASS inventory scan cap, class selection, missing stems, freshness, pawn reuse and reserve fallback")


if __name__ == "__main__":
    main()
