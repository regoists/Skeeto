"""Exercise the production bounded inventory walk and its shared Paint cache."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run

HOST = r'''
#include "hud/team/skeeto_survivor_gear.h"
#include <cassert>
#include <cstdint>
#include <cstring>

struct Pawn { int handles[16]; int active; };
Pawn player{{1,2,3,4,5,6,7,8}}, other{{1}};
const char* classes[] = {nullptr, "CWeaponAK47", "CPistol", "CPipeBomb",
    "CFirstAidKit", "CPainPills", nullptr, "CVomitJar", "CWeaponMelee"};
int g_offMyWeapons = offsetof(Pawn, handles);
int probes, queries, serverReads;
void* badAddress;
bool hasStem;
DWORD tick = 100;
#define GetTickCount() tick
int g_offActiveWeapon=offsetof(Pawn,active), g_localUserId=301;
bool EntReadable(void* p) { return p != nullptr; }
bool PtrCommitted(const void* p) { return p != badAddress; }
int EntIndexFromHandle(int handle) { ++probes; return handle; }
Pawn* localPawn = nullptr;
int EngLocal() { return 32; }
void* EntGet(int index) { return index == 32 ? (void*)localPawn : (void*)&classes[index]; }
int WepClipCapResolve(int index, int) { return index == 1 ? 30 : 15; }
bool HudLayoutSubPage() { return false; }
bool HudLayoutPeer(bool, int) { return false; }
#include "hud/ammo/skeeto_ammo_hud.h"
const AmmoHudSettings& g_ammoHud = AmmoHudSettings{true, false, true};
bool EntNetworkable(int index) { return index != 7; }
const char* EntNetClassName(int index) { ++queries; return classes[index]; }
int WeaponKindAtEntity(int, const char* cn) { return WeaponKindFromClass(cn); }
void ReadMeleeStem(int, char* out, int size) { strcpy_s(out, size, hasStem ? "knife" : ""); }
int primaryClip = 30;
void ReadWeaponAmmo(void* pawn, int index, int, int* clip, int* ammo) {
    *clip = index == 1 ? primaryClip : 15;
    if (ammo && pawn == &other) *ammo = 0;
}
int ListenReadPlayerReserveAmmo(int ent, int index) {
    ++serverReads;
    assert(ent == 32 && index == 1);
    return 112;
}
'''

CASES = r'''
void CheckAmmoWidgets() {
    ResetSurvivorGear();
    Pawn me{{1, 2, 3}, 1};
    localPawn = &me;
    probes = queries = 0;
    auto frame = [&](bool text, bool graphic, int expected, int walks) {
        if (text) assert(TextClip() == expected);
        if (graphic) {
            int clip, capacity;
            const bool shown = AmmoGfxSampleClip(&clip, &capacity);
            // Only the graphic HUD falls back to the primary when no gun is held.
            const int graphicClip = localPawn && !me.active ? primaryClip : expected;
            assert(clip == graphicClip && shown == (graphicClip >= 0));
        }
        assert(queries == walks * 3);
    };
    frame(true, false, 30, 1);
    primaryClip = 22;
    frame(false, true, 22, 1);
    frame(true, true, 22, 1);
    me.active = 2;
    frame(true, true, 15, 2);
    me.active = 3;
    frame(false, false, -1, 2);
    frame(false, true, -1, 3);
    frame(true, false, -1, 3);
    me.active = 0;
    frame(true, true, -1, 4);
    localPawn = nullptr;
    frame(true, true, -1, 4);
    localPawn = &me;
    ++g_localUserId;
    frame(true, true, -1, 5);
    me.active = 1;
    frame(true, true, 22, 6);
    ResetSurvivorGear();
    frame(false, true, 22, 7);
    frame(true, false, 22, 7);
}

int main() {
    assert(WeaponModelIsHuntRifle("models/w_sniper_mini14.mdl"));
    assert(!WeaponModelIsHuntRifle("models/w_sniper_military.mdl"));
    assert(WeaponKindFromClass("CHuntingRifle") == TW_Hunt);
    assert(WeaponKindFromClass("C_SnIpEr_HuNtInG") == TW_Hunt);
    assert(WeaponKindFromClass(nullptr) == TW_None);
    assert(WeaponKindFromClass("") == TW_None);
    assert(WeaponKindFromClass("CWeaponRifle") == TW_M16);
    assert(WeaponKindFromEvent("RIFLE_AK47") == TW_Ak);
    assert(WeaponKindFromEvent("fireaxe") == TW_Melee);
    assert(WeaponKindFromEvent("weapon_hunting_rifle") == TW_Hunt);
    SurvivorGear out{};
    auto sample = [&](DWORD time, DWORD age, int walks, Pawn& pawn) {
        tick = time;
        ReadSurvivorGear(&pawn, 32, 301, out, age);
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
    ReadSurvivorGear(&player, 32, 301, out, 100);
    assert(probes == 130 && !out.nadeValid && !out.nade && out.side == TW_Pistol && out.sideClip == 15);

    // Reused address and slot, new userid. Rebuild before the old deadline.
    badAddress = nullptr;
    probes = queries = 0;
    ReadSurvivorGear(&player, 32, 302, out, 100);
    assert(probes == 16 && out.nadeValid && out.side == TW_Melee);
    ResetSurvivorGear();
    ReadSurvivorGear(&player, 32, 302, out, 100);
    assert(probes == 32);

    // Text and graphic ammo consume the same active handle. A held-weapon
    // change invalidates once, even when neither widget had time to expire.
    ResetSurvivorGear();
    probes = queries = 0;
    player.active = 1;
    assert(ReadActiveLocalGear(&player, 32, out) == 1 && probes == 17);
    assert(ReadActiveLocalGear(&player, 32, out) == 1 && probes == 18);
    player.active = 8;
    assert(ReadActiveLocalGear(&player, 32, out) == 8 && probes == 35);
    ReadSurvivorGear(&player, 32, g_localUserId, out, 100);
    assert(probes == 35 && queries == 14);
    player.active = 0;
    assert(ReadActiveLocalGear(&player, 32, out) == 0 && probes == 51);
    // Larger local indices use the uncached walk without touching server reserve.
    int reads = serverReads;
    ReadSurvivorGear(&player, 33, 303, out, 100);
    ReadSurvivorGear(&player, 33, 303, out, 100);
    assert(probes == 83 && serverReads == reads && out.ammo == -1);
    CheckAmmoWidgets();
}
'''


def main():
    gear = locate("skeeto_survivor_gear.cpp").read_text(encoding="utf-8-sig")
    ammo = locate("skeeto_ammo_hud.cpp").read_text(encoding="utf-8-sig")
    numbers = block(ammo, r"^void AmmoHudPaintHud\(\) \{")
    selection = numbers[numbers.index("int clip = -1,"):numbers.index("if (!drawPri && !drawSec)")]
    fixture = "\n".join([
        '#include "shared/skeeto_weapon_kind.cpp"',
        HOST, gear[gear.index("namespace {"):],
        "int TextClip() { const bool preview = false, wantPri = true;",
        selection, "return drawPri ? clip : (drawSec ? secClip : -1); }",
        block(ammo, r"^static bool AmmoGfxSampleClip\("), CASES,
    ])
    with TemporaryDirectory(prefix="skeeto-survivor-gear-") as temp:
        compile_run(fixture, Path(temp))
    print("PASS bounded inventory, class selection, melee, reserve, shared ammo widgets and lifecycle")


if __name__ == "__main__":
    main()
