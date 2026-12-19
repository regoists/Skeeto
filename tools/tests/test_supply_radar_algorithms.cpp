// Offline checks for the BSP entity-lump supply metadata (SupplyRadar 1.3.6 parser): the incremental
// parser must publish exactly what the one-shot parser publishes, at any step size, and fail closed.
#include <cstdio>
#include <string>
#include "navigation/skeeto_navigation/performance.h"
#include "navigation/skeeto_navigation/supply_radar/radar_abi.h"
namespace supplyradar {
#include "navigation/skeeto_navigation/supply_radar/radar_math.h"
#include "navigation/skeeto_navigation/supply_radar/items.h"
#include "navigation/skeeto_navigation/supply_radar/budget_clock.h"
#include "navigation/skeeto_navigation/supply_radar/map_supply.h"
#include "navigation/skeeto_navigation/supply_radar/map_supply_parser.h"
}
using namespace supplyradar;
static int failures=0,checks=0;
static void Check(bool ok,const char* name){++checks;if(!ok){++failures;std::printf("FAIL %s\n",name);}}
static const unsigned char* Bytes(const std::string& s){return reinterpret_cast<const unsigned char*>(s.data());}
static std::string Entity(const char* classname,const char* origin,const std::string& extra=""){
    return std::string("{\"classname\" \"")+classname+"\" \"origin\" \""+origin+"\" "+extra+"}\n";
}
static map_supply::Parser parser;
// Runs the incremental parser with a tiny action budget and checks it equals the one-shot result.
static bool Increment(map_supply::Map& map,const std::string& data,unsigned actions=7){
    static map_supply::Map oneShot;
    bool expected=oneShot.Parse(Bytes(data),unsigned(data.size()));
    bool began=parser.Begin(map,Bytes(data),unsigned(data.size()));
    unsigned calls=0;
    while(parser.Active()&&++calls<400000)parser.Step(100000,actions);
    Check(!parser.Active(),"incremental parser terminates");
    Check(map.loaded==expected&&(began||!expected),"incremental result matches one-shot result");
    if(expected&&map.loaded)Check(map.supplies==oneShot.supplies&&map.parents==oneShot.parents&&map.entities==oneShot.entities&&
        map.buttonDisplays==oneShot.buttonDisplays&&map.upgradeSiteCount==oneShot.upgradeSiteCount&&
        map.upgradeSiteOverflow==oneShot.upgradeSiteOverflow,"incremental counts match one-shot counts");
    return map.loaded;
}
static void SupplyFlags(){
    static map_supply::Map map;
    std::string data=Entity("weapon_rifle_spawn","10 0 0")+Entity("weapon_rifle_spawn","20 0 0","\"spawnflags\" \"8\"");
    Check(Increment(map,data),"finite and infinite supplies parse");
    Check(map.Find({12,{10,0,0},nullptr})==map_supply::Finite&&map.Find({12,{20,0,0},nullptr})==map_supply::Unlimited,"spawnflags 8 marks an unlimited supply");
    Check(Increment(map,data,1)&&Increment(map,data,64),"different action budgets complete");
    data+=Entity("weapon_rifle_spawn","20 0 0");
    Check(Increment(map,data)&&map.Find({12,{20,0,0},nullptr})==map_supply::Unknown,"conflicting finite and infinite records stay unknown");
}
static void Parents(){
    static map_supply::Map map;
    std::string door=Entity("func_door","100 0 0","\"targetname\" \"door\" \"model\" \"*1\"");
    std::string supply=Entity("weapon_rifle_spawn","110 0 0","\"parentname\" \"door\"");
    Check(Increment(map,supply+door),"parented supply parses");
    Check(map.Find({12,{10,0,0},"*1"})==map_supply::Finite,"unique unrotated parent supplies use local coordinates");
    Check(Increment(map,supply+door+door)&&map.Find({12,{10,0,0},"*1"})==map_supply::Unknown,"duplicate parent names leave the supply unknown");
    std::string rotated=Entity("func_door","100 0 0","\"targetname\" \"door\" \"model\" \"*1\" \"angles\" \"0 90 0\"");
    Check(Increment(map,supply+rotated)&&map.Find({12,{10,0,0},"*1"})==map_supply::Unknown,"rotated parent is conservatively unknown");
}
static void Laser(){
    static map_supply::Map map;
    Check(Increment(map,Entity("upgrade_laser_sight","0 0 0","\"spawnflags\" \"8\""))&&map.FixedLaser({0,0,8})&&!map.FixedLaser({2,0,0}),"fixed laser uses a tight position match");
    Check(Increment(map,Entity("upgrade_spawn","0 0 0","\"laser_sight\" \"1\" \"upgradepack_incendiary\" \"1\" \"upgradepack_explosive\" \"0\""))&&!map.FixedLaser({0,0,0}),"mixed upgrade pack is not a fixed laser");
}
static void DroppedLaserSpawner(){
    static map_supply::Map map;
    const auto only=Entity("upgrade_spawn","0 0 60","\"laser_sight\" \"1\"");
    Check(Increment(map,only)&&map.FixedLaser({0,0,0})&&map.FixedLaser({0,0,-60}),"laser-only spawner survives floor drop and omitted ammo keys");
    Check(!map.FixedLaser({0,0,-61})&&!map.FixedLaser({2,0,0})&&!map.FixedLaser({0,0,69}),"fallback keeps directional, vertical and horizontal limits");
    const auto mixed=Entity("upgrade_spawn","0 0 0","\"laser_sight\" \"1\" \"upgradepack_incendiary\" \"1\"");
    Check(Increment(map,only+mixed)&&!map.FixedLaser({0,0,0}),"overlapping mixed sites veto a fallback guess");
    const auto ammo=Entity("upgrade_spawn","0 0 20","\"upgradepack_explosive\" \"1\"");
    Check(Increment(map,only+ammo)&&!map.FixedLaser({0,0,0}),"overlapping ammo-only sites veto a fallback guess");
    const auto elsewhere=Entity("upgrade_spawn","200 0 0","\"laser_sight\" \"1\" \"upgradepack_incendiary\" \"1\"");
    Check(Increment(map,only+elsewhere)&&map.FixedLaser({0,0,0}),"unrelated mixed sites do not mask a confirmed column");
    std::string overflow=only;for(int i=0;i<256;++i)overflow+=elsewhere;
    Check(Increment(map,overflow)&&map.upgradeSiteOverflow&&!map.FixedLaser({0,0,0}),"overflow disables only the extended spawner hint");
    Check(Increment(map,only)&&map.FixedLaser({0,0,0}),"new map clears overflow and stale upgrade sites");
}
static void MalformedAndLimits(){
    static map_supply::Map map;
    const std::string malformed[]={"","{\"classname\" \"worldspawn\"","{\"origin\" \"1 2\"}","{\"classname\" \"worldspawn\" \"classname\" \"func_door\"}","{\"spawnflags\" \"4294967296\"}"};
    for(const auto& data:malformed)Check(!Increment(map,data)&&!map.loaded,"malformed BSP fails closed without partial hints");
    std::string token="{\"classname\" \"worldspawn\" \"script\" \""+std::string(9000,'x')+"\"}";
    Increment(map,token); // a long unknown value is skipped in chunks; equivalence with the one-shot parser is checked inside
    std::string pairs="{";for(int i=0;i<129;++i)pairs+="\"unknown\" \"value\" ";pairs+="}";
    Increment(map,pairs); // many unknown pairs: incremental and one-shot results must agree
    std::string many;for(int i=0;i<513;++i)many+=Entity("weapon_rifle_spawn","0 0 0");
    Check(!Increment(map,many),"supply capacity rejects excessive records");
    std::string tail("{}");tail.push_back('\0');tail.push_back('x');
    Check(!Increment(map,tail),"data after the terminating NUL is rejected");
    Check(parser.Begin(map,Bytes(token),unsigned(token.size())),"partial parse begins");
    unsigned at=parser.reader.at;parser.Step(100000,64);
    Check(parser.reader.at<=at+64||!parser.Active(),"one Step never reads far beyond its action budget");
    parser.Cancel();map.Clear();Check(!parser.Active()&&!map.loaded&&!map.supplies,"cancel leaves an empty map");
}
static void Buttons(){
    static map_supply::Map map;
    std::string display=Entity("prop_dynamic","0 0 0","\"targetname\" \"reward\" \"model\" \"models/w_models/weapons/w_m60.mdl\"");
    Check(Increment(map,display)&&map.DisplayLabel({0,{0,0,0},nullptr})==0,"a display prop alone creates no supply hint");
}
static void UtilityDispensers(){
    static map_supply::Map map;
    const auto parent=Entity("func_rotating","160 0 42","\"targetname\" \"pedestal\" \"model\" \"*1\" \"angles\" \"0 0 0\"");
    const auto item=Entity("prop_dynamic_override","160 0 0","\"targetname\" \"reward\" \"parentname\" \"pedestal\" \"model\" \"models/props_junk/explosive_box001.mdl\"");
    const auto gas=Entity("prop_dynamic_override","160 0 0","\"targetname\" \"reward\" \"parentname\" \"pedestal\" \"model\" \"models/props_junk/gascan001a.mdl\"");
    const auto button=[](const char* command){
        return Entity("func_button","0 0 0",std::string("\"spawnflags\" \"1025\" \"wait\" \"0\" \"glow\" \"reward\" \"OnPressed\" \"!activator\x1bRunScriptCode\x1b")+command+"\x1b" "0.01\x1b-1\"");
    };
    const auto display=[&](){return map.DisplayLabel({0,{0,0,-42},"*1"});};
    const auto fireworks=button("self.GiveItem(WeaponNames.fireworks)");
    Check(Increment(map,parent+item+fireworks)&&display()==33,"named fireworks dispenser matches beyond 96 units on its rotating pedestal");
    Check(Increment(map,parent+gas+button("self.GiveItem(WeaponNames.gas)"))&&display()==32,"named GasCan dispenser uses the same live entity identity");
    Check(Increment(map,parent+gas+button("self.GiveItemWithSkin(WeaponNames.gas,3)"))&&display()==32,"stock skinned GasCan dispenser");
    Check(Increment(map,parent+gas+fireworks)&&!display(),"wrong dispenser output does not classify a prop");
    Check(Increment(map,parent+item+item+fireworks)&&!display(),"ambiguous duplicate remains unknown");
}
static void SidearmAndFireworksLabels(){
    Check(map_supply::Label("weapon_pistol_spawn")==22&&map_supply::Label("weapon_pistol_magnum_spawn")==23,"BSP names map pistol and magnum");
    Check(map_supply::Label("weapon_fireworkcrate_spawn")==33&&map_supply::Label("weapon_gascan_spawn")==32,"BSP names map fireworks and gas cans");
    Check(items::WeaponLabel(1)==items::Label::Pistol&&items::WeaponLabel(32)==items::Label::Magnum&&items::WeaponLabel(29)==items::Label::Fireworks,"weapon IDs map sidearms and fireworks");
    Check(items::ClassLabel("CFireworkCrate")==items::Label::Fireworks&&!items::PhysicsClass("CFireworkCrate"),"networked fireworks use the weapon class path");
}
static void RouteMetadata(){
    static map_supply::Map map;
    std::string data=Entity("weapon_pain_pills_spawn","1 2 3","\"angles\" \"0\"")
        +Entity("weapon_pain_pills_spawn","4 5 6","\"angles\" \"bad\"")
        +Entity("func_elevator","50 50 20","\"bottom\" \"50 50 20\" \"top\" \"50 50 200\"")
        +Entity("info_elevator_floor","50 50 120")+Entity("prop_health_cabinet","50 50 210");
    Check(Increment(map,data,1)&&map.supplies==1,"scalar rotation accepted; malformed rotation isolated");
    Check(map.checkpoint.liftCount==1&&map.checkpoint.lifts[0].top.z==200&&map.checkpoint.floorCount==1&&map.checkpoint.cabinetCount==1,"route metadata survives optional rotation");
    map.Clear();Check(!map.checkpoint.liftCount&&!map.checkpoint.floorCount&&!map.checkpoint.cabinetCount,"clear route hints");
}
int main(){RouteMetadata();SupplyFlags();Parents();Laser();DroppedLaserSpawner();MalformedAndLimits();Buttons();UtilityDispensers();SidearmAndFireworksLabels();std::printf("%d algorithm checks, %d failures\n",checks,failures);return failures?1:0;}
