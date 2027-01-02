"""Exercise 3D damage grouping, target lifetimes, and independent kill counts."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import locate
from test_support.harness import block
from test_support.harness import compile_run


BOUNDARIES = r"""
#include <Windows.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"

DamageKillHudSettings g_damageKillHud{};
static bool g_optPauseSampling=false;
static int local=3;
static DWORD now=1000;
#define GetTickCount() (::now)
#define SkeetoAnimationMs() (::now)
static int EngLocal(){return local;}
struct Event { int infected, victim, attacker; bool headshot; };
static int EvInt(void* ev,const char* key,int fallback){
    const auto& x=*static_cast<Event*>(ev);
    if(!strcmp(key,"infected_id"))return x.infected<0?fallback:x.infected;
    if(!strcmp(key,"victim"))return x.victim;
    if(!strcmp(key,"attacker"))return x.attacker;
    return fallback;
}
static bool EvBool(void* ev,const char*){return static_cast<Event*>(ev)->headshot;}
static int serial=0;
static unsigned generation=0;
static void* EntGet(int id){return serial ? reinterpret_cast<void*>(id) : nullptr;}
static int EntGetRefHandle(void* p){return p ? (serial<<12) | int(p) : 0;}
static unsigned SiDamageGeneration(int id){assert(id>0 && id<=64);return generation;}
static bool g_optClientDmgNum=true;
static int worldWitchDamage=0;
static void ClientUxDmgPush(int id,int damage,const float*,float,bool,bool,unsigned gen){
    assert(id==700 && gen==0);worldWitchDamage+=damage;
}
static int g_offHealthCommon=3,g_offHealth=4,g_offMaxHealth=5;
static bool witchHpOk=false;
static int witchHp=0,witchMax=0;
static bool WitchHpReadHealth(int,int* health,int* maximum){
    if(!witchHpOk)return false;
    *health=witchHp;*maximum=witchMax;return true;
}
static bool EntRead(void*,int,int*){assert(false);return false;}
static const char* EntNetClassName(int){return nullptr;}
static bool IsCommonInfectedClass(const char*){return false;}
static bool IsWitchClass(const char*){return false;}
static int g_offOriginCommon=1,g_offOrigin=2;
static bool EntReadBlock(void*,int,void*,size_t){return false;}
static bool LocalEyePos(float* p){ p[0]=10;p[1]=20;p[2]=30;return true; }
static void EngGetViewAngles(float*){}
static void AngleVectors(float,float,float* f){f[0]=1;}
static int EstimateCommonDamage(bool headshot){return headshot?50:30;}
static bool FeedbackLocalSurvivorActive(){return true;}
static bool HudMenuPage(int){return false;}
static bool HudLayoutPeer(bool,int){return false;}
static constexpr int kMenuPageDamageKillHud=1;
static bool MenuEnsureSurf(){return true;}
static bool SurfGetScreenSize(int* w,int* h){*w=1920;*h=1080;return true;}
static int SurfHudMat(const char*){return 1;}
static void PaintCounter(DWORD,int,int,int,bool){}
static int draws;
"""

CASES = r"""
int main(int,char** argv){
    g_damageKillHud.enabled=true;
    g_damageKillHud.counterMode=DamageKillCounterMode::ChapterWipe;
    Event e{0,330,3,true};
    for(int type : {7,8,2,-1}){
        e.infected=type;OnZombieDeathHud(&e);
    }
    e.infected=0;e.attacker=13;OnZombieDeathHud(&e);
    e.attacker=0;OnZombieDeathHud(&e);
    e.attacker=3;e.victim=0;OnZombieDeathHud(&e);
    e.victim=2048;OnZombieDeathHud(&e);
    e.victim=330;
    assert(g_inboxCount==0&&g_sessionKills[0]==0);
    g_damageKillHud.enabled=false;
    OnZombieDeathHud(&e);
    assert(g_inboxCount==0);
    g_damageKillHud.enabled=true;
    OnZombieDeathHud(&e);
    now+=30;
    OnZombieDeathHud(&e); // Server recycles same entity index, both events count.
    assert(g_inboxCount==2&&g_sessionKills[0]==2&&g_inbox[0].headshot);
    for(unsigned i=0;i<g_inboxCount;++i)ApplyKill(g_inbox[i],now);
    assert(g_paint.combo[0].count==2);
    const auto& skull=g_paint.pops[g_paint.count-1];
    assert(skull.kind==PopKind::Combo&&skull.value==2&&skull.point[0]==165.f);

    auto before=g_inboxCount;
    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    assert(g_inboxCount==before+2&&g_sessionKills[2]==1); // Tank duplicates remain deduped.

    Kill deaths[kMaxPops];
    g_damageKillHud.counterMode=DamageKillCounterMode::Campaign;
    assert(DrainKills(deaths)==before+2 && g_paint.eventKills[0]==2 && g_paint.eventKills[2]==1);
    DamageKillHudReset();
    for(int i=0;i<40;++i) OnZombieDeathHud(&e); // Includes repeated entity indices.
    now+=351;
    const auto drained=DrainKills(deaths);
    assert(drained==kMaxPops);
    for(unsigned i=0;i<drained;++i) ApplyKill(deaths[i],now);
    assert(g_paint.count==0 && g_paint.eventKills[0]==40 && g_sessionKills[0]==2);
    assert(DrainKills(deaths)==0 && g_paint.eventKills[0]==40); // Snapshot, not an increment.

    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    assert(DrainKills(deaths)==2 && g_paint.eventKills[2]==1);
    OnZombieDeathHud(&e);
    DamageKillHudReset();
    OnZombieDeathHud(&e);
    assert(DrainKills(deaths)==1 && g_paint.eventKills[0]==1 && g_paint.eventKills[2]==0);

    const float a[]={1,2,3}, b[]={4,5,6};
    g_paint={};serial=1;
    // The default is the same fixed, exclusive 50 ms window as World HUD.
    assert(kDmgMergeMs==50 && g_damageKillHud.mode==DamageKillPopupMode::All && !g_damageKillHud.cumulative);
    AddDamage(8,a,10,false,100,PopKind::Damage);
    AddDamage(8,b,20,false,149,PopKind::Damage);
    AddDamage(8,b,30,false,150,PopKind::Damage);
    assert(g_paint.count==2 && g_paint.pops[0].value==30 && g_paint.pops[0].at==100);
    Load("script_damage_kills_mode","2");assert(!DamageKillHudNeedsCommonImpact());
    Load("script_damage_kills_mode","3");assert(DamageKillHudNeedsCommonImpact());
    assert(g_damageKillHud.mode==DamageKillPopupMode::All && g_damageKillHud.cumulative);
    Load("script_damage_kills_mode","1");
    assert(!DamageKillHudNeedsCommonImpact() && g_damageKillHud.cumulative);
    Load("script_damage_kills_cumulative","0");
    assert(g_damageKillHud.mode==DamageKillPopupMode::Kills && !g_damageKillHud.cumulative);
    Load("script_damage_kills_cumulative","1");Load("script_damage_kills_mode","0");
    g_damageKillHud.rings=false;assert(DamageKillHudNeedsSpecialDamage());
    SyncReset();assert(g_paint.count==0);
    AddDamage(8,a,10,false,100,PopKind::Damage);
    AddDamage(9,a,40,false,600,PopKind::Damage);
    AddDamage(8,b,20,true,999,PopKind::Damage);
    AddDamage(8,b,30,false,1800,PopKind::Damage);
    assert(g_paint.count==2 && g_paint.pops[0].value==60 && g_paint.pops[1].value==40);
    assert(g_paint.pops[0].point[0]==4 && !g_paint.pops[0].punch);
    AddDamage(8,a,42,false,2800,PopKind::Damage);
    ++generation;AddDamage(8,a,21,false,2810,PopKind::Damage);
    ++serial;AddDamage(8,a,7,false,2820,PopKind::Damage);
    assert(g_paint.count==5 && g_paint.pops[4].value==7);
    AddDamage(8,a,INT_MAX,false,2830,PopKind::Damage);
    assert(g_paint.pops[4].value==99999);
    // The kill is drained before the final HP delta in the same Paint.
    for(int id : {8,14,700}) {
        g_paint={};SyncReset();
        const auto tier=id==8 ? DamageKillTier::Special : DamageKillTier::Boss;
        AddDamage(id,a,90,false,2500,PopKind::Damage);
        ApplyKill(Kill{{},2840,id,tier,true,id==700},2840);
        int count=g_paint.count;
        AddDamage(id,b,5,false,2850,PopKind::Damage);
        assert(g_paint.count==count && g_paint.pops[0].value==95 && g_paint.pops[0].punch);
        AddDamage(id,b,3,false,2851,PopKind::Damage);
        assert(g_paint.count==count && g_paint.pops[0].value==98);
        ++serial;AddDamage(id,b,9,false,2860,PopKind::Damage);
        assert(g_paint.count==count+1 && g_paint.pops[count].value==9);
        Load("script_damage_kills_cumulative","0");SyncReset();
        assert(g_paint.count==1 && g_paint.pops[0].kind==PopKind::Combo);
        assert(g_paint.combo[static_cast<unsigned>(tier)].count==1);
        Load("script_damage_kills_cumulative","1");
    }

    // The first common hit waits for confirmation just once, even during rapid updates.
    g_paint={};now=3100;
    DamageKillHudOnCommonImpact(330,a,false);
    now+=80;DamageKillHudOnCommonImpact(330,b,false);
    DamageKillHudPaint(true,false);assert(draws==0);
    now+=40;DamageKillHudPaint(true,false);assert(draws==1 && g_paint.pops[0].value==60);
    ApplyKill(Kill{{},now,330,DamageKillTier::Common,true},now);
    assert(g_paint.pops[0].value==80 && g_paint.pops[0].lethal);
    assert(DamageKillHudOnCommonDamage(330,nullptr,17,false));
    assert(g_paint.pops[0].value==47);
    now+=1000;DamageKillHudPaint(true,false);assert(g_paint.count==1 && g_paint.pops[0].kind==PopKind::Combo);
    g_paint={};SyncReset();
    now=5100;DamageKillHudOnCommonDamage(330,a,13,false);
    now+=320;ApplyKill(Kill{{},now,330,DamageKillTier::Common,false},now);
    now+=30;assert(DamageKillHudOnCommonDamage(330,nullptr,19,false));
    assert(g_paint.count==2 && g_paint.pops[0].value==32);
    // Recycling the same slot must not attach a death to every visible number.
    g_paint={};SyncReset();
    now=6000;DamageKillHudOnCommonDamage(330,a,15,false);
    ++serial;now+=100;DamageKillHudOnCommonDamage(330,b,30,false);
    ApplyKill(Kill{{},now,330,DamageKillTier::Common,false},now);
    assert(!g_paint.pops[0].lethal && g_paint.pops[0].value==15);
    assert(g_paint.pops[1].lethal && g_paint.pops[1].value==30);
    ++serial;now+=20;DamageKillHudOnCommonImpact(330,a,false);
    assert(g_paint.count==4 && g_paint.pops[3].value==30);

    // A full display should evict the least recently updated number.
    g_paint={};SyncReset();
    for(int id=1;id<=kMaxPops;++id)AddDamage(id,a,1,false,++now,PopKind::Damage);
    AddDamage(1,a,3,false,++now,PopKind::Damage);
    AddDamage(40,b,1,false,++now,PopKind::Damage);
    AddDamage(1,a,7,false,++now,PopKind::Damage);
    assert(g_paint.count==kMaxPops && g_paint.pops[0].value==11);
    g_paint={};SyncReset();
    AddDamage(8,a,4,false,0xffffff80u,PopKind::Damage);
    AddDamage(8,b,7,false,50,PopKind::Damage);
    assert(g_paint.count==1 && g_paint.pops[0].value==11);
    DamageKillHudReset();SyncReset();assert(g_paint.count==0);
    now=7000;ClientUxDmgOnWitchEnt(700,a,120,2);
    now+=400;ApplyKill(Kill{{},now,700,DamageKillTier::Boss,false,true},now);
    now+=10;ClientUxDmgOnWitchEnt(700,b,18,2);
    assert(worldWitchDamage==138 && g_paint.count==2 && g_paint.pops[0].value==138);
    g_damageKillHud.rings=true;witchHpOk=true;witchHp=800;witchMax=1000;
    g_paint={};SyncReset();
    DamageKillHudOnSpecialDamage(700,EntGet(700),a,50,-1,true,-1);
    assert(g_paint.count==2 && g_paint.pops[1].kind==PopKind::Ring && g_paint.pops[1].value==16);
    witchHpOk=false;g_paint={};SyncReset();
    DamageKillHudOnSpecialDamage(700,EntGet(700),a,50,-1,true,-1);
    assert(g_paint.count==1 && g_paint.pops[0].kind==PopKind::Damage);
    g_damageKillHud.rings=false;

    char path[1024],key[100],value[100];
    sprintf_s(path,"%s/damage.ini",argv[1]);
    g_paint={};g_damageKillHud.rings=false;
    Load("script_damage_kills_mode","4");
    Load("script_damage_kills_special_only","1");
    assert(g_damageKillHud.mode==DamageKillPopupMode::DamageOnly && g_damageKillHud.ShowsDamage());
    DamageKillHudOnCommonImpact(330,a,false);
    assert(!DamageKillHudOnCommonDamage(330,a,40,false));
    ApplyKill(Kill{{1,2,3},now,330,DamageKillTier::Common,false},now);
    assert(!g_paint.count);
    AddDamage(8,a,42,false,now,PopKind::Damage);
    ApplyKill(Kill{{1,2,3},now,8,DamageKillTier::Special,false},now);
    assert(g_paint.count==1 && g_paint.pops[0].kind==PopKind::Damage);
    g_paint={};
    Load("script_damage_kills_special_only","0");
    ApplyKill(Kill{{1,2,3},now,330,DamageKillTier::Common,false},now);
    assert(g_paint.count==1 && g_paint.pops[0].kind==PopKind::CommonDamage);
    for(int mode=0;mode<4;++mode)for(int style=0;style<2;++style){
        g_damageKillHud.mode=static_cast<DamageKillPopupMode>(mode);
        g_damageKillHud.cumulative=style!=0;
        g_damageKillHud.specialOnly=style!=0;
        FILE* file=fopen(path,"w+");assert(file);Save(file);rewind(file);
        g_damageKillHud={};
        while(fscanf(file," %99[^=]=%99s",key,value)==2)Load(key,value);
        fclose(file);
        assert(g_damageKillHud.specialOnly==bool(style) && int(g_damageKillHud.mode)==mode && g_damageKillHud.cumulative==bool(style));
    }
}
"""

if __name__ == "__main__":
    events = locate("skeeto_game_events.cpp").read_text(encoding="utf-8")
    corpse = locate("skeeto_no_corpse.cpp").read_text(encoding="utf-8")
    hud = locate("skeeto_damage_kill_hud.cpp").read_text(encoding="utf-8")
    dispatch = block(events, r"^void GameEventsHandle\(")
    death_branch = dispatch.split('!strcmp(n, "zombie_death")', 1)[1].split("else if", 1)[0]
    assert death_branch.count("OnZombieDeathHud(ev)") == 1
    assert "DamageKillHudOnKill" not in block(corpse, r"^void ClientUxOnZombieDeath\(")
    state = hud[hud.index("constexpr int kPositionUnits"):hud.index("void SyncPaintGeneration(")]
    state += "void PaintPop(const Popup&,DWORD,DWORD,int,int,int,const float*,bool){++draws;}\n"
    implementation = "\n".join(
        block(hud, rx) for rx in (
            r"^bool DamageKillHudWanted\(", r"^bool HasPoint\(", r"^void Push\(",
            r"^bool DamageKillHudNeedsCommonImpact\(", r"^bool DamageKillHudNeedsSpecialDamage\(",
            r"^int DamageSum\(", r"^void AddDamage\(", r"^void SaveMode\(", r"^void LoadMode\(",
            r"^void SetRing\(", r"^bool ReadKillPoint\(", r"^void ApplyKill\(",
            r"^void SyncPaintGeneration\(", r"^void SyncReset\(", r"^unsigned DrainKills\(",
            r"^void DamageKillHudOnCommonImpact\(", r"^bool DamageKillHudOnCommonDamage\(",
            r"^void DamageKillHudOnSpecialDamage\(",
            r"^void DamageKillHudPaint\(",
            r"^void DamageKillHudReset\(", r"^void DamageKillHudOnKill\(",
        )
    )
    fields = '#include "settings/skeeto_settings_fields.cpp"\n#include "test_support/settings_capture.h"\n' + block(hud, r"^static const SkeetoSettingsField kDamageKillHudFields\[\]") + ";\n"
    fields += "static void Save(FILE* f) { WriteSettingFieldsForFixture(f, kDamageKillHudFields, (int)_countof(kDamageKillHudFields)); }\n"
    fields += "static void Load(const char* k, const char* v) { SkeetoSettingsFieldsLoad(kDamageKillHudFields, (int)_countof(kDamageKillHudFields), k, v, true); LoadMode(k, v); }\n"
    event = block(events, r"^static void OnZombieDeathHud\(")
    world = locate("skeeto_client_dmg_num.cpp").read_text(encoding="utf-8")
    implementation += "\n" + fields + "\n" + block(world, r"^void ClientUxDmgOnWitchEnt\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-remote-kill-hud-") as temp:
        compile_run('#include "settings/skeeto_settings_snapshot.h"\n' + "#include <atomic>\n#include <initializer_list>\n" + BOUNDARIES
                    + state + implementation + "\n" + event + "\n" + CASES, Path(temp))
    print("PASS 3D damage and kills: fixed and rolling windows, delayed confirmation, identity, expiry and reset")
