"""Exercise the production, allocation-free damage event routing rules."""
import _fixture_paths
from pathlib import Path
import tempfile
import unittest

from test_support.harness import compile_run
from test_support.harness import block
from skeeto_core_paths import locate


SOURCE = r'''
#include <cassert>
#include "clientux/combat/skeeto_damage_events.h"
int main() {
    using namespace skeeto_damage;
    assert(IsFriendlyFireDamage(2, 2, 1, 2, 11));
    assert(!IsFriendlyFireDamage(1, 2, 1, 2, 11)); // self damage
    assert(!IsFriendlyFireDamage(2, 3, 1, 2, 11)); // infected victim
    assert(!IsFriendlyFireDamage(2, 2, 3, 3, 11)); // enemy attacker
    assert(!IsFriendlyFireDamage(2, 2, 1, 2, 0));  // zero health damage

    assert(DamageSourceHudAccepts(kDamageSourceTeammates, 1, 2, 1, 2, 2, 2, 8));
    assert(!DamageSourceHudAccepts(kDamageSourceTeammates, 1, 2, 1, 2, 1, 2, 8)); // self
    assert(!DamageSourceHudAccepts(kDamageSourceTeammates, 1, 2, 1, 2, 3, 3, 8)); // enemy
    assert(DamageSourceHudAccepts(kDamageSourceAll, 1, 2, 1, 2, 3, 3, 8));
    assert(DamageSourceHudAccepts(kDamageSourceAll, 1, 2, 1, 2, 0, 0, 8)); // world/environment
    assert(!DamageSourceHudAccepts(kDamageSourceAll, 1, 2, 2, 2, 3, 3, 8)); // another victim
    assert(!DamageSourceHudAccepts(kDamageSourceAll, 1, 2, 1, 2, 3, 3, 0));

    assert(FriendlyFirePenaltyCents(0, 50) == 0);
    assert(FriendlyFirePenaltyCents(1, 50) == 50);   // 0.5 point
    assert(FriendlyFirePenaltyCents(2, 50) == 100);  // 1.0
    assert(FriendlyFirePenaltyCents(3, 50) == 150);  // 1.5
    assert(FriendlyFirePenaltyCents(5, 50) == 250);  // 2.5
    assert(FriendlyFirePenaltyCents(4, 25) == 100);  // 0.25 * 4
    assert(FriendlyFirePenaltyCents(5, 0) == 0);

    assert(IsLocalFriendlyFireDamage(1, 2, 2, 1, 2, 14));
    assert(!IsLocalFriendlyFireDamage(1, 1, 2, 2, 2, 14)); // local player was victim
    assert(!IsLocalFriendlyFireDamage(1, 2, 3, 1, 2, 14)); // infected victim
    assert(IsSurvivorSelfDamage(1, 2, 1, 12));
    assert(!IsSurvivorSelfDamage(1, 2, 2, 12));
    assert(IsReverseFfVocalizationProbe(2, 2, 1, 2, 1));
    assert(!IsReverseFfVocalizationProbe(2, 2, 1, 2, 12));
    assert(kReverseFfProbeWindowMs == 150);
    assert(FriendlyFireDamageTierFor(14) == kFriendlyFireDamageLight);
    assert(FriendlyFireDamageTierFor(15) == kFriendlyFireDamageHeavy);
    assert(FriendlyFireDamageTierFor(40) == kFriendlyFireDamageHeavy);
    assert(FriendlyFireDamageTierFor(0) == kFriendlyFireDamageNone);
    assert(FriendlyFireDamageFontPx(24) == 48);
    assert(FriendlyFireDamageFontPx(0) == 0);

    int tank = 8000;
    int total = ListenTankCombatDamage(tank, 450, 7550, false);
    total += ListenTankCombatDamage(tank, 5000, 900, true);
    assert(total == 8000 && tank == 0);
    assert(ListenTankCombatDamage(tank, 4999, 1, true) == 0);
    assert(ListenTankCombatDamage(tank, 4997, 2, true) == 0);
    assert(ListenTankCombatDamage(tank, 0, 5001, false) == 0);

    // Netvars can already indicate dying while earlier events are still queued.
    assert((tank = 3000, ListenTankCombatDamage(tank, 2700, 300, true)) == 300);
    assert(ListenTankCombatDamage(tank, 0, 3000, true) == 2700);
    assert(ListenTankCombatDamage(tank, 5000, 1, true) == 0);
    assert((tank = -1, ListenTankCombatDamage(tank, 4999, 1, true)) == 0);
    assert(ListenTankCombatDamage(tank, 0, 5001, false) == 0);
}
'''


class DamageEventRouting(unittest.TestCase):
    def test_direct_event_filters_and_fixed_ff_penalty(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-damage-routing-") as temporary:
            compile_run(SOURCE, Path(temporary))

    def test_tank_target_absolute_position_uses_full_screen_range(self):
        entity = locate("skeeto_satellite_hud_entity.cpp").read_text(encoding="utf-8-sig")
        hud = locate("skeeto_satellite_hud.cpp").read_text(encoding="utf-8-sig")
        helper = block(entity, r"^void TankTargetHudClampOffsets\(")
        source = r'''
#include <cassert>
''' + helper + r'''
int main() {
    int x=1200,y=900;
    TankTargetHudClampOffsets(true,&x,&y);
    assert(x==1200 && y==900);
    x=7000;y=4100;TankTargetHudClampOffsets(true,&x,&y);
    assert(x==7000 && y==4100);
    x=-30;y=9999;TankTargetHudClampOffsets(true,&x,&y);
    assert(x==0 && y==4320);
    x=1200;y=900;TankTargetHudClampOffsets(false,&x,&y);
    assert(x==600 && y==600);
}
'''
        with tempfile.TemporaryDirectory(prefix="skeeto-tank-hud-position-") as temporary:
            compile_run(source, Path(temporary))
        self.assertGreater(hud.find("TankTargetHudClampOffsets(g_tankTargetHudAbs"), -1,
                            "Tank target Paint should clamp using its current placement mode")

    def test_world_warning_and_source_hud_use_shared_concise_event(self):
        dispatch = locate("skeeto_damage_events_queue.cpp").read_text(encoding="utf-8-sig")
        self.assertGreater(dispatch.find("DrainDamageEventQueue"), -1,
                            "the concise event should feed one shared dispatch")
        self.assertGreater(dispatch.find("WorldNoticeSetFriendlyFire"), -1,
                            "the restored world warning should use resolved event damage")
        self.assertGreater(dispatch.find("DamageSourceHudOnEvent"), -1,
                            "the damage-source HUD should use the shared event path")
        self.assertEqual(dispatch.find('!strcmp(n, "player_hurt")'), -1,
                         "the unreliable local event must remain removed")

    def test_chapter_settle_drains_pending_damage(self):
        bridge_path = locate("skeeto_chapstats_bus_bridge.cpp")
        bridge = bridge_path.read_text(encoding="utf-8-sig")
        self.assertIn('#include "clientux/combat/skeeto_damage_events_queue.h"', bridge)
        self.assertNotIn("skeeto_hit_feedback_runtime_externs.h", bridge)
        drain = block(bridge, r"^void ChapStatsDrainPendingDamage\(", label=bridge_path)
        source = r'''
#include <cassert>
#include "clientux/combat/skeeto_damage_events_queue.h"
static bool pending;
static int drains;
bool DamageEventQueuePending() { return pending; }
void DrainDamageEventQueue(bool allowChapterSettle) {
    assert(allowChapterSettle);
    ++drains;
    pending = false;
}
''' + drain + r'''
int main() {
    ChapStatsDrainPendingDamage();
    assert(drains == 0);
    pending = true;
    ChapStatsDrainPendingDamage();
    assert(drains == 1 && !pending);
    ChapStatsDrainPendingDamage();
    assert(drains == 1);
}
'''
        with tempfile.TemporaryDirectory(prefix="skeeto-chapter-damage-drain-") as temporary:
            compile_run(source, Path(temporary))

    def test_friendly_fire_hud_coalesces_only_short_bursts(self):
        hud = locate("skeeto_satellite_hud.cpp").read_text(encoding="utf-8-sig")
        source = r'''
#include <Windows.h>
#include <cassert>
#include <cstring>
#include <cwchar>
static DWORD g_now=1000;
#define GetTickCount() g_now
struct PlayerInfo { char name[32]; int userid; };
static bool PlayerInfoIsBot(const PlayerInfo& player) { return player.userid == 5; }
static bool BotNameCopyDisplayForUser(int uid, wchar_t* out, int cap) {
    assert(uid == 5);
    wcscpy_s(out, cap, L"Custom");
    return true;
}
enum class UiId { FriendlyFireHudTeamRow, FriendlyFireHudRow };
static bool english=false;
static const wchar_t* UiText(UiId id,const wchar_t* fallback) {
    if (!english) return fallback;
    return id==UiId::FriendlyFireHudTeamRow ? L"%s hit %s for %d HP" : L"You hit %s for %d HP";
}
static int SurfTextWFont(unsigned long,const wchar_t* text){return (int)wcslen(text)*10;}
''' + hud[hud.index("static constexpr int kFriendlyFireHudMaxRows"):hud.index("void TankTargetHudResetPos()")] + hud[hud.index("void FriendlyFireHudClear()"):hud.index("void FriendlyFireHudPaint()")] + r'''
int main(){
    PlayerInfo me{"Local",1},b{"Coach",2},a{"Nick",3},c{"Nick",4};
    auto& rows=g_friendlyFireHudRows;
    FriendlyFireHudOnEvent(me,b,true,12);assert(rows[0].damage==12);
    g_now+=200;FriendlyFireHudOnEvent(me,b,true,8);assert(rows[0].damage==20);
    g_now+=500;FriendlyFireHudOnEvent(me,b,true,5);assert(rows[0].damage==5);
    FriendlyFireHudOnEvent(a,b,false,15);
    FriendlyFireHudOnEvent(c,b,false,8);
    FriendlyFireHudOnEvent(b,a,false,7);
    FriendlyFireHudOnEvent(a,b,false,6);
    assert(rows[1].damage==21 && rows[2].damage==8 && rows[3].damage==7);
    assert(!wcscmp(rows[1].attacker,L"Nick") && !wcscmp(rows[1].victim,L"Coach"));
    wchar_t line[96];
    FriendlyFireFormatRow(rows[0],1,300,line);
    assert(!wcscmp(line,L"你黑了 Coach  5 HP"));
    for(int lang=0;lang<2;++lang){
        english=lang!=0;
        wcscpy_s(rows[1].attacker,L"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
        wcscpy_s(rows[1].victim,L"BBBBBBBBBBBBBBBBBBBBBBBBBBBBBB");
        FriendlyFireFormatRow(rows[1],1,300,line);
        assert(SurfTextWFont(1,line)<=300 && wcsstr(line,L"21 HP") && wcschr(line,L'A') && wcschr(line,L'B'));
    }
    FriendlyFireHudClear();
    PlayerInfo bot{"Coach",5};
    FriendlyFireHudOnEvent(bot,a,false,6);
    FriendlyFireHudOnEvent(me,bot,true,4);
    assert(!wcscmp(rows[0].attacker,L"Custom") && !wcscmp(rows[1].victim,L"Custom"));
    FriendlyFireHudClear();
    g_now=0xfffffff0;FriendlyFireHudOnEvent(a,b,false,5);
    g_now=20;FriendlyFireHudOnEvent(a,b,false,10);assert(rows[0].damage==15);
}
'''
        with tempfile.TemporaryDirectory(prefix="skeeto-friendly-hud-burst-") as temporary:
            compile_run(source, Path(temporary))


if __name__ == "__main__":
    unittest.main()
