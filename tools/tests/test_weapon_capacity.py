"""Compile production capacity sampling against mutable weapon-data fixtures."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
from skeeto_core_paths import CORE

def main():
    fixture=r'''#include "hud/ammo/skeeto_weapon_capacity.cpp"
#include <cstdio>
#include <cstdlib>
struct Info{char pad[0x160]{};int capacity=0;};
struct Weapon{Info* info;uint8_t dual=0; int owner=0x1001, clip=0, shells=0, type=0; bool reload=false; char pad[0xa00]{};};
struct Player{int active=0x1002, reserve=120;} player;
int g_offHasDualWeapons=offsetof(Weapon,dual), g_offWeaponOwner=offsetof(Weapon,owner);
int g_offAmmoType=offsetof(Weapon,type), g_offAmmo=offsetof(Player,reserve), g_offActiveWeapon=offsetof(Player,active);
std::atomic_bool g_listenHost{true};
static int g_lookupCalls=0, kind=TW_M16;
static Info* g_info=nullptr;
static Weapon* gun=nullptr;
static void* __cdecl NativeInfo(unsigned short){++g_lookupCalls;return g_info;}
void Log(const char*,...){}
int EngLocal(){return 1;}
void* EntGet(int id){return id==1?(void*)&player:id==2?(void*)gun:nullptr;}
bool EntReadable(void* e){return e!=nullptr;}
int EntGetRefHandle(void* e){return e==gun?player.active:0x1001;}
const char* EntNetClassName(int){return "test";}
int TeamHudWepKindCorrected(int,const char*){return kind;}
int CountPat(const char*,const char*,uintptr_t*,int){return 0;}
bool IsExec(void*){return true;}
uint8_t* FindRecvProp(RecvTable*,const char*){return nullptr;}
int FindOffset(RecvTable*,const char*){return -1;}
static void original(const void* raw,void*,void* out){
 auto d=static_cast<const RecvProxyDataPod*>(raw);
 if(out==&gun->reload) gun->reload=d->valueInt!=0;
 else *static_cast<int*>(out)=d->valueInt;
}
static void send(Field f,int value){
 RecvProxyDataPod d{}; d.objectId=2; d.valueInt=value;
 auto fn=*reinterpret_cast<RecvVarProxyFn*>(hooks[f].prop+0x20);
 fn(&d,gun,reinterpret_cast<uint8_t*>(gun)+hooks[f].offset);
}
static void require(bool b,const char* msg){if(!b){puts(msg);exit(1);}}

int main(){
 g_weaponInfoFn=&NativeInfo; Info data{};Weapon weapon{&data};g_info=&data;data.capacity=80;
 require(WeaponClipCapacity(&weapon,TW_M16)==80,"script capacity overrides hardcoded rifle 50");
 data.capacity=37;require(WeaponClipCapacity(&weapon,TW_M16)==37,"capacity changes are read without stale cache");
 data.capacity=25;require(WeaponClipCapacity(&weapon,TW_Pistol)==25,"single pistol capacity over 16 is not mistaken for dual pistols");
 weapon.dual=1;require(WeaponClipCapacity(&weapon,TW_Pistol)==50,"dual pistols scale actual script capacity");
 weapon.dual=0;data.capacity=-1;require(WeaponClipCapacity(&weapon,TW_Pistol)==15,"invalid script capacity preserves baseline fallback");
 data.capacity=1000000;require(WeaponClipCapacity(&weapon,TW_M16)==50,"bounded external capacity");
 const COLORREF healthy=RGB(140,190,220);
 data.capacity=25;weapon.dual=0;
 require(AmmoHudClipColor(5,WeaponClipCapacity(&weapon,TW_Pistol),healthy)==RGB(255,196,72),"25-round pistol yellow at 5");
 require(AmmoHudClipColor(3,WeaponClipCapacity(&weapon,TW_Pistol),healthy)==RGB(255,72,72),"25-round pistol red at 3");
 weapon.dual=1;
 require(AmmoHudClipColor(10,WeaponClipCapacity(&weapon,TW_Pistol),healthy)==RGB(255,196,72),"50-round dual yellow at 10");
 require(AmmoHudClipColor(11,WeaponClipCapacity(&weapon,TW_Pistol),healthy)==healthy,"healthy secondary retains blue");
 require(AmmoHudClipColor(2,8,healthy)==RGB(255,196,72),"magnum uses capacity percentage");
 require(AmmoHudClipColor(0,8,healthy)==RGB(255,72,72),"empty secondary red");
 g_listenHost.store(false);const int calls=g_lookupCalls;
 data.capacity=80;weapon.dual=0;
 require(WeaponClipCapacity(&weapon,TW_M16)==50,"remote primary uses original hardcoded table");
 data.capacity=25;
 require(WeaponClipCapacity(&weapon,TW_Pistol)==15,"remote pistol ignores local script capacity");
 weapon.dual=1;
 require(WeaponClipCapacity(&weapon,TW_Pistol)==30,"remote dual pistols use original table times two");
 require(g_lookupCalls==calls,"remote path does not call native script lookup");
 gun=&weapon; weapon.dual=0;
 alignas(void*) uint8_t props[3][64]{};
 int offsets[]={offsetof(Weapon,clip),offsetof(Weapon,reload),offsetof(Weapon,shells)};
 for(int i=0;i<3;++i){
   *reinterpret_cast<RecvVarProxyFn*>(props[i]+0x20)=original;
   hooks[i]={props[i],original,offsets[i],false};
 }
 auto pump=[](){WeaponCapacityPump(true);};
 pump();
 weapon.clip=98; pump();
 require(WepClipCapResolve(2)==50,"prediction alone cannot teach capacity");
 send(Clip,70); pump();
 require(WepClipCapResolve(2)==70 && WeaponClipCapacity(gun,kind)==50,"observed lower bound is display only");
 auto reload=[&](int n){
   send(Reload,1); send(Clip,0); pump();
   send(Reload,0); send(Clip,n); pump();
 };
 reload(80);
 require(WepClipCapResolve(2)==80 && WeaponClipCapacity(gun,kind)==80,"confirmed increase");
 send(Clip,12); pump(); reload(25);
 require(WepClipCapResolve(2)==25,"confirmed decrease supersedes prior peak");
 player.reserve=0; reload(7);
 require(WepClipCapResolve(2)==25,"insufficient reserve");
 player.reserve=99; weapon.owner=0x1003;
 require(WepClipCapResolve(2)==50,"owner change");
 weapon.owner=0x1001; player.active+=0x1000;
 require(WepClipCapResolve(2)==50,"new entity generation");
 kind=TW_Pump;
 send(Clip,3); pump(); send(Shells,3); send(Reload,1); pump();
 send(Clip,4); pump(); send(Reload,0); pump();
 require(WepClipCapResolve(2)==8,"cancelled shell sequence");
 send(Reload,1); send(Shells,2); pump(); send(Clip,6); pump(); send(Reload,0); pump();
 require(WeaponClipCapacity(gun,kind)==6,"complete planned shell count");
 WeaponCapacityReset(); pump();
 require(WepClipCapResolve(2)==8,"world boundary");
 send(Clip,12); pump();
 require(WepClipCapResolve(2)==12 && WeaponClipCapacity(gun,kind)==8,"shotgun peak never controls reload");
 send(Clip,3); pump(); send(Reload,1); send(Shells,4); pump();
 send(Clip,7); WeaponCapacityReset(); pump(); send(Reload,0); pump();
 require(WepClipCapResolve(2)==8,"pending deltas discarded on reset");
 kind=TW_Pistol; dualOffset=offsetof(Weapon,reload); weapon.dual=1; weapon.reload=false;
 require(WepClipCapResolve(2)==15,"single wield while owning dual pistols");
 dualOffset=-1;
 require(WepClipCapResolve(2)==30,"ownership fallback when wield flag unavailable");
 WeaponCapacityPump(false);
 for(int i=0;i<3;++i)require(*reinterpret_cast<RecvVarProxyFn*>(props[i]+0x20)==original,"restore callbacks");
 g_listenHost.store(true);weapon.dual=0;
 require(WeaponClipCapacity(&weapon,TW_Pistol)==25,"return to local host uses script without stale capacity cache");
 g_weaponInfoFn=nullptr;require(WeaponClipCapacity(&weapon,TW_M16)==50,"missing ABI keeps baseline");
 puts("PASS weapon capacity: scripts, authoritative clip deltas, reloads, shell plans, dual pistols, isolation and reset");
}'''
    with tempfile.TemporaryDirectory(prefix='skeeto-capacity-') as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, includes=[CORE], flags=("/O2", "/MT", *CPP17))
        check_fixture(exe)

if __name__ == '__main__':
    main()
