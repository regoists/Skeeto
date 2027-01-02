// Compile the real adapter and exercise the radar lifecycle, live layout editing and artwork decode without a game.
#include <Windows.h>

// Drive the production edit path without inheriting keys held on the desktop.
static bool controlHeld, shiftHeld;
static SHORT FixtureKeyState(int key) {
    return (key == VK_CONTROL && controlHeld) || (key == VK_SHIFT && shiftHeld) ? SHORT(0x8000) : 0;
}
#define GetAsyncKeyState FixtureKeyState
#include "navigation/skeeto_navigation.cpp"
#undef GetAsyncKeyState
#include <cstdio>
#include <initializer_list>
static int calls=0,checks=0,failures=0;
static int laserModelCalls=0,precachedLaser=-1;
int LaserRoundModelKey(){++laserModelCalls;return precachedLaser;}
int g_hudNudgeStep=1;
void* g_engine=nullptr;void* g_entlist=nullptr;
std::atomic<unsigned> g_campaignMapEpoch{0};
void Log(const char*,...){}
int SurfTextWFont(unsigned long,const wchar_t*){return 0;}
void* EntGet(int){++calls;return nullptr;}
void* EntNetworkable(int){++calls;return nullptr;}
void* EntFromHandle(int){++calls;return nullptr;}
static int highestIndex=0,modeReads=0;
static const char* gameMode="coop";
void* CvarFind(const char* name){return Same(name,"mp_gamemode")?&gameMode:nullptr;}
bool CvarReadNativeText(void* var,char* out,size_t cap){
    ++modeReads;
    if(var!=&gameMode||!gameMode)return false;
    return strcpy_s(out,cap,gameMode)==0;
}
int EntHighestIndex(){++calls;return highestIndex;}
int EngLocal(){++calls;return 1;}
bool EngInGame(){++calls;return false;}
bool ListenCampaignFlowPercent(int*){return false;}
const wchar_t* const g_uiEnglishText[static_cast<std::size_t>(UiId::Count)]{};
void SurfColor(int,int,int,int){}
void SurfFill(int,int,int,int){}
void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t*){}
void SurfDrawTextured(int,int,int,int,int){}
bool SurfDrawTexturedUv(int,int,int,int,int,float,float,float,float){return true;}
static int uploadWidth, uploadHeight, uploadCount;
static bool rejectUpload=false;
bool SkeetoNavUploadRgba(int,const unsigned char*,int width,int height){
    uploadWidth=width;uploadHeight=height;++uploadCount;return !rejectUpload;
}
bool SkeetoNavTraceLine(const float*,const float*,unsigned,void*,void*,unsigned){return false;}
static void Check(bool value,const char* name){++checks;if(!value){++failures;std::printf("FAIL %s\n",name);}}
using namespace supplyradar;

// Independent contract from the pre-binding adapter. Reordering Settings must
// not reorder the public keys, change ranges, or let writes leak into a neighbor.
static void NavigationSettingsContract() {
    using namespace skeeto_nav;
    struct Expected { const char* key; int* field; int initial, lo, hi; };
    const Expected expected[] = {
        {"skeeto_nav_enable", &settings.enabled, 0, 0, 1},
        {"skeeto_nav_size", &settings.size, 300, 180, 480},
        {"skeeto_nav_range", &settings.range, 1200, 600, 4200},
        {"skeeto_nav_rotate", &settings.rotate, 1, 0, 1},
        {"skeeto_nav_teammates", &settings.teammates, 1, 0, 1},
        {"skeeto_nav_x", &settings.posX, 0, 0, 10000},
        {"skeeto_nav_y", &settings.posY, 0, 0, 10000},
        {"skeeto_nav_opacity", &settings.opacity, 235, 80, 255},
        {"skeeto_nav_navigation", &settings.navigation, 0, 0, 1},
        {"skeeto_nav_goal", &settings.goal, 0, 0, 16},
        {"skeeto_nav_items", &settings.items, 0, 0, 1},
        {"skeeto_nav_item_range", &settings.itemRange, 1200, 300, 2400},
        {"skeeto_nav_item_ammo", &settings.itemAmmo, 1, 0, 1},
        {"skeeto_nav_item_bile", &settings.itemBile, 1, 0, 1},
        {"skeeto_nav_item_molotov", &settings.itemMolotov, 1, 0, 1},
        {"skeeto_nav_item_pills", &settings.itemPills, 1, 0, 1},
        {"skeeto_nav_item_medkit", &settings.itemMedkit, 1, 0, 1},
        {"skeeto_nav_item_pipebomb", &settings.itemPipeBomb, 1, 0, 1},
        {"skeeto_nav_item_adrenaline", &settings.itemAdrenaline, 1, 0, 1},
        {"skeeto_nav_item_defib", &settings.itemDefib, 1, 0, 1},
        {"skeeto_nav_item_laser", &settings.itemLaser, 1, 0, 1},
        {"skeeto_nav_item_weapons", &settings.itemWeapons, 1, 0, 1},
        {"skeeto_nav_weapon_unknown", &settings.weapons[0], 1, 0, 1},
        {"skeeto_nav_weapon_ak", &settings.weapons[1], 1, 0, 1},
        {"skeeto_nav_weapon_m4", &settings.weapons[2], 1, 0, 1},
        {"skeeto_nav_weapon_30", &settings.weapons[3], 1, 0, 1},
        {"skeeto_nav_weapon_15", &settings.weapons[4], 1, 0, 1},
        {"skeeto_nav_weapon_mac", &settings.weapons[5], 1, 0, 1},
        {"skeeto_nav_weapon_uzi", &settings.weapons[6], 1, 0, 1},
        {"skeeto_nav_weapon_awp", &settings.weapons[7], 1, 0, 1},
        {"skeeto_nav_weapon_scout", &settings.weapons[8], 1, 0, 1},
        {"skeeto_nav_weapon_scar", &settings.weapons[9], 1, 0, 1},
        {"skeeto_nav_weapon_grenade", &settings.weapons[10], 1, 0, 1},
        {"skeeto_nav_weapon_m60", &settings.weapons[11], 1, 0, 1},
        {"skeeto_nav_weapon_pistol", &settings.weapons[12], 1, 0, 1},
        {"skeeto_nav_weapon_magnum", &settings.weapons[13], 1, 0, 1},
        {"skeeto_nav_weapon_pump", &settings.weapons[14], 1, 0, 1},
        {"skeeto_nav_weapon_chrome", &settings.weapons[15], 1, 0, 1},
        {"skeeto_nav_weapon_auto", &settings.weapons[16], 1, 0, 1},
        {"skeeto_nav_weapon_spas", &settings.weapons[17], 1, 0, 1},
        {"skeeto_nav_weapon_mp5", &settings.weapons[18], 1, 0, 1},
        {"skeeto_nav_weapon_sg552", &settings.weapons[19], 1, 0, 1},
        {"skeeto_nav_weapon_melee", &settings.weapons[20], 1, 0, 1},
        {"skeeto_nav_weapon_chainsaw", &settings.weapons[21], 1, 0, 1},
        {"skeeto_nav_world_navigation", &settings.worldNavigation, 1, 0, 1},
        {"skeeto_nav_refresh_fps", &settings.refreshFps, 10, 10, 120},
        {"skeeto_nav_style", &settings.style, 2, 0, 3},
        {"skeeto_nav_world_arrow_color", &settings.worldArrowColor, 0, 0, 6},
        {"skeeto_nav_world_hud_x", &settings.worldHudX, 5000, 0, 10000},
        {"skeeto_nav_world_hud_y", &settings.worldHudY, 1400, 0, 10000},
        {"skeeto_nav_shape", &settings.shape, 0, 0, 1},
        {"skeeto_nav_world_hud", &settings.worldHud, 1, 0, 1},
        {"skeeto_nav_item_style", &settings.itemStyle, 0, 0, 1},
        {"skeeto_nav_item_gascan", &settings.extraSupplies[0], 1, 0, 1},
        {"skeeto_nav_item_fireworks", &settings.extraSupplies[1], 1, 0, 1},
        {"skeeto_nav_item_cola", &settings.extraSupplies[2], 1, 0, 1},
        {"skeeto_nav_item_gnome", &settings.extraSupplies[3], 1, 0, 1},
        {"skeeto_nav_item_explosive_ammo", &settings.extraSupplies[4], 1, 0, 1},
        {"skeeto_nav_item_incendiary_ammo", &settings.extraSupplies[5], 1, 0, 1},
        {"skeeto_nav_height_window", &settings.heightWindow, 96, 32, 320},
        {"skeeto_nav_enemies", &settings.enemies, 1, 0, 1},
    };
    static_assert(_countof(expected)==kSettingCount);
    ResetDefaults();
    for (int i=0;i<kSettingCount;++i) {
        const Expected& e=expected[i];
        Check(Key(i) && !std::strcmp(Key(i),e.key) && Minimum(i)==e.lo && Maximum(i)==e.hi,e.key);
        Check(*e.field==e.initial && Get(i)==e.initial,e.key);
        for (int v : {e.lo-1,e.lo,e.hi,e.hi+1}) {
            Set(i,v);
            int normalized=v<e.lo ? e.lo : v>e.hi ? e.hi : v;
            Check(Get(i)==normalized && *e.field==normalized,e.key);
            for (int j=0;j<kSettingCount;++j) if (j!=i)
                Check(*expected[j].field==expected[j].initial,expected[j].key);
        }
        Set(i,e.initial);
    }
    for (int v=0;v<=130;++v) {
        Set(45,v);
        const int snapped=v<10 ? 10 : v>120 ? 120 : ((v+2)/5)*5;
        Check(Get(45)==snapped && settings.refreshFps==snapped,"refresh rate rounds to nearest five");
    }
    ResetDefaults();
    for (int i : {-1,kSettingCount,kSettingCount+1}) {
        Set(i,1);
        Check(!Get(i) && !Key(i) && !Minimum(i) && !Maximum(i),"no persistence for transient actions");
    }
    for (const Expected& e:expected) Check(*e.field==e.initial,e.key);
}

static void NavigationConsumers() {
    for (int mask=0; mask<16; ++mask) {
        skeeto_nav::ResetDefaults();
        skeeto_nav::Set(0, mask & 1);
        skeeto_nav::Set(8, (mask & 2) != 0);
        skeeto_nav::SetProgressEnabled((mask & 4) != 0);
        skeeto_nav::RadarSet(0, (mask & 8) != 0);
        Check(skeeto_nav::Active()==(mask!=0), "pump includes hidden progress");
        Check(skeeto_nav::PresentationActive()==((mask&11)!=0), "paint excludes hidden progress");
        inSession=true;
        skeeto_nav::RadarSet(0,0);
        if (mask & 8) Check(inSession==((mask&7)!=0), "release only after final consumer");
        skeeto_nav::Set(0,0);
        skeeto_nav::Set(8,0);
        skeeto_nav::SetProgressEnabled(false);
        const int before=calls;
        skeeto_nav::Pump(true,false,false);
        skeeto_nav::Paint(true,true,true);
        Check(!inSession && calls==before, "no entity or engine queries when disabled");
    }
    skeeto_nav::ResetDefaults();
}
static void DefaultsAndIsolation(){
    skeeto_nav::RadarResetDefaults();calls=0;
    Tick(100);
    Check(!skeeto_nav::RadarEnabled()&&calls==0,"disabled tick touches no engine/entity producer");
    Check(options::values[options::Enable]==0&&!options::values[options::ItemBase+32]&&options::values[options::ItemBase+34],"defaults: master off, new world supplies off");
    skeeto_nav::RadarSet(0,1);
    Check(skeeto_nav::RadarEnabled()&&mapPending,"enabling requests a map start on the next tick");
    publishedCount=1;phase=1;live=true;
    skeeto_nav::RadarSet(0,-1); // normalized to 0: must clean up exactly like an explicit off
    Check(!skeeto_nav::RadarEnabled()&&!live&&!phase&&!publishedCount&&!mapPending,"normalized close clears the display, scan and pending start");
    Check(!skeeto_nav::RadarItemSupported(10)&&skeeto_nav::RadarItemSupported(22)&&skeeto_nav::RadarItemSupported(23)&&skeeto_nav::RadarItemSupported(32)&&skeeto_nav::RadarItemSupported(34)&&!skeeto_nav::RadarItemSupported(30),"supported labels include pistols and world supplies");
    Check(std::wcslen(skeeto_nav::RadarItemName(34))>0&&std::wcslen(skeeto_nav::RadarItemName(1))>0,"every label has a name");
    Check(!ScanSetting(options::Opacity)&&!ScanSetting(options::Direction)&&!ScanSetting(options::LayoutBase)&&ScanSetting(options::Range)&&ScanSetting(options::ItemBase+3)&&ScanSetting(options::MapMetadata),"only entity-selection settings reset the scan");
}
static void LaserPrecache(){
    skeeto_nav::RadarResetDefaults();ClearMap();
    const auto id=unsigned(supplyradar::items::Label::Laser);
    options::Set(options::ItemBase+id,0);
    PrepareLaserModel(100);
    Check(laserModelCalls==0,"laser filter off never probes the precache");
    options::Set(options::ItemBase+id,1);
    PrepareLaserModel(100);precachedLaser=123;
    PrepareLaserModel(299);
    Check(laserModelCalls==1&&UpgradeLabel(123)==supplyradar::items::Label::None,"unresolved key retries at a bounded cadence without labeling unknown models");
    PrepareLaserModel(300);PrepareLaserModel(600);
    Check(laserModelCalls==2&&UpgradeLabel(123)==supplyradar::items::Label::Laser,"confirmed pickup index works even without model-name lookup");
    Check(UpgradeLabel(124)==supplyradar::items::Label::None,"other upgrade models are not classified as lasers");
    ClearMap();precachedLaser=321;PrepareLaserModel(301);
    Check(laserModelCalls==3&&UpgradeLabel(123)==supplyradar::items::Label::None&&UpgradeLabel(321)==supplyradar::items::Label::Laser,"new map invalidates the model index and retry timer");
    ClearMap();skeeto_nav::RadarResetDefaults();
}
static nav::ClientClass scanClass{};
static int liveLookups=0;
static bool scanDormant=false;
static nav::ClientClass* __fastcall ScanClass(void*,void*){return &scanClass;}
static bool __fastcall ScanDormant(void*,void*){return scanDormant;}
static void* netMethods[8]={nullptr,(void*)&ScanClass,nullptr,nullptr,nullptr,nullptr,nullptr,(void*)&ScanDormant};
static void** fakeNetworkable=netMethods;
static void* __fastcall ScanNetworkable(void*,void*,int){return &fakeNetworkable;}
static void* scanObject=nullptr;
static void* __fastcall ScanEntity(void*,void*,int){++liveLookups;return scanObject;}
static void* scanMethods[4]={(void*)&ScanNetworkable,nullptr,nullptr,(void*)&ScanEntity};
static void** fakeEntityList=scanMethods;
namespace enemy_fixture {
struct Pawn {
    Vec pos;
    int team=3,kind=3;
    unsigned char life=0,ghost=0,ragdoll=0;
    unsigned short solid=0;
    const char* name=nullptr;
    bool dormant=false;
};
static Pawn slots[513];
static int probes;
static void* __fastcall Network(void*,void*,int slot){
    ++probes;
    scanClass.name=slots[slot].name;
    scanDormant=slots[slot].dormant;
    scanObject=&slots[slot];
    return scanClass.name?&fakeNetworkable:nullptr;
}
static int clientQueries=0;
static void __fastcall Resolution(void*,void*,int& w,int& h){w=1920;h=1080;}
static int __fastcall Local(void*,void*){return 1;}
static void __fastcall Angles(void*,void*,Vec& a){a={};}
static int __fastcall Clients(void*,void*){++clientQueries;return 8;}
static void Markers(){
    Check(skeeto_nav::Get(skeeto_nav::kEnemiesSetting) && !skeeto_nav::Enabled(),
          "enemy markers default on without enabling the minimap");
    static nav::RecvProp fields[7]{};
    static nav::RecvTable table{fields,7};
    const char* names[]={"m_vecOrigin","m_iTeamNum","m_zombieClass","m_lifeState","m_isGhost","m_bClientSideRagdoll","m_usSolidFlags"};
    const int offsets[]={offsetof(Pawn,pos),offsetof(Pawn,team),offsetof(Pawn,kind),offsetof(Pawn,life),
                         offsetof(Pawn,ghost),offsetof(Pawn,ragdoll),offsetof(Pawn,solid)};
    for(int i=0;i<7;++i){fields[i].name=names[i];fields[i].offset=offsets[i];}
    auto saved=entities;
    scanClass.table=&table;mapProperties.Reset();entities=&fakeEntityList;scanMethods[0]=(void*)&Network;
    minimap::Scene scene;
    scene.view.Prepare();
    auto tick=[&](unsigned now){
        enemy_scan::Tick(now,scene.view,8,entities,mapProperties);
        enemy_scan::Collect(scene);
    };
    // Distinguish slots through the public scene. Z is not part of horizontal priority.
    for(int i=1;i<=512;++i)slots[i].pos.z=float(i)/1024;
    auto has=[&](int slot){
        for(int i=0;i<scene.enemyCount;++i)
            if(scene.enemies[i].position.z==slots[slot].pos.z)return true;
        return false;
    };
    auto cleared=[&](){
        enemy_scan::Collect(scene);
        return scene.enemyCount==0 && !enemy_scan::DiscoveryDue(1000);
    };
    for(int i=1;i<=5;++i)slots[i].name="CTerrorPlayer";
    slots[1].team=2;slots[2].ghost=1;slots[3].life=1;slots[4].kind=8;
    highestIndex=512;
    for(int i=9;i<=264;++i){
        slots[i].name="Infected";slots[i].pos.x=float(500-i);
    }
    slots[9].pos.x=20;slots[10].pos.x=801;slots[11].pos.z=201;
    slots[12].ragdoll=1;slots[13].solid=4;slots[14].dormant=true;
    slots[265].name="Witch";slots[265].pos.x=4000;
    slots[512].name="Infected";slots[512].pos.x=10;
    tick(100);
    Check(probes==8+256&&scene.enemyCount==96&&has(9)&&has(264)&&!has(120),"immediate low slot and nearest commons within one bounded slice");
    Check(has(4)&&has(5)&&!has(1)&&!has(2)&&!has(3),"only live non-ghost infected");
    tick(104);
    Check(probes==8+256&&!has(265),"high refresh rate does not rerun discovery");
    slots[9].name="CWeaponSpawn";
    tick(125);
    Check(scene.enemyCount==96&&has(265)&&has(512)&&!has(9)&&has(4)&&has(5),"Witch and nearby high slot displace distant commons; stale slot removed");
    Check(scene.enemies[95].kind==minimap::EnemyKind::Witch&&scene.enemies[94].kind==minimap::EnemyKind::Tank,"Witch and Tank retain their own markers");
    highestIndex=15;slots[15].pos.x=800;slots[15].pos.z=200;
    tick(150);
    Check(scene.enemyCount==3&&has(15)&&!has(265),"dormancy, corpses, range, height, and shrinking slot range");
    for(const char* mode:{"realism","survival","coop"}){
        gameMode=mode;tick(200);Check(scene.enemyCount==3,"supported PvE modes");
        for(const char* excluded:{"versus","scavenge","mutation12","custom",""}){
            gameMode=excluded;tick(201);
            Check(cleared(),"non-PvE mode clears even inside the throttle");
        }
    }
    gameMode=nullptr;tick(220);Check(!scene.enemyCount,"unknown live mode cannot fall back to coop");
    gameMode="coop";
    highestIndex=512;
    auto* savedEngine=engine;
    void* methods[22]{};
    methods[5]=(void*)&Resolution;
    methods[12]=(void*)&Local;
    methods[19]=(void*)&Angles;
    methods[21]=(void*)&Clients;
    void** tablePtr=methods;
    engine=&tablePtr;
    skeeto_nav::Set(0,1);
    skeeto_nav::Set(4,0);
    probes=modeReads=0;
    UpdateFrame(300);
    Check(liveFrame&&lastScene.enemyCount&&clientQueries==1&&modeReads==1&&probes==1+8+256,
          "enemy-only frame shares max clients and keeps one slice");
    skeeto_nav::Set(skeeto_nav::kEnemiesSetting,0);
    Check(cleared(),"disabling clears tracking");
    probes=modeReads=clientQueries=0;
    UpdateFrame(301);
    Check(liveFrame&&!lastScene.enemyCount&&!modeReads&&!clientQueries&&probes==1,
          "no marker work beyond the local player when both categories are off");
    skeeto_nav::Set(4,1);
    probes=0;
    UpdateFrame(302);
    Check(clientQueries==1&&probes==8&&!modeReads,"teammates alone skip enemy discovery");
    skeeto_nav::Set(skeeto_nav::kEnemiesSetting,1);
    probes=clientQueries=0;
    UpdateFrame(303);
    Check(clientQueries==1&&probes==8+8+256&&modeReads==1&&lastScene.enemyCount,
          "re-enable within the throttle restarts discovery and shares the client query");
    skeeto_nav::SetPaused(true);
    skeeto_nav::ProgressRoundBoundary(true);
    skeeto_nav::Pump(true,false,false);
    Check(cleared(),"pending slices cannot cross a round even with presentation paused");
    skeeto_nav::SetPaused(false);
    tick(304);
    Check(scene.enemyCount&&enemy_scan::DiscoveryDue(1000),"new round can resume immediately");
    StartMap("c1m1_hotel");
    Check(cleared(),"map start discards pending discovery");
    tick(305);
    StartMap("c1m1_hotel");
    Check(cleared(),"same-name restart discards pending discovery");
    tick(306);
    inSession=true;
    skeeto_nav::RadarSet(0,1);
    skeeto_nav::Set(0,0);
    Check(cleared()&&inSession&&skeeto_nav::RadarEnabled(),"hiding the map does not stop the radar");
    skeeto_nav::RadarSet(0,0);
    Check(!inSession,"last consumer releases the map");
    skeeto_nav::Set(0,1);
    tick(307);
    ResetSession();
    Check(cleared(),"session reset clears tracking");
    skeeto_nav::Set(skeeto_nav::kEnemiesSetting,0);
    ResetSession();
    Check(!skeeto_nav::Get(skeeto_nav::kEnemiesSetting),"session reset preserves disabled enemy markers");
    skeeto_nav::ResetDefaults();
    Check(skeeto_nav::Get(skeeto_nav::kEnemiesSetting),"reset restores enemy markers");
    engine=savedEngine;
    entities=saved;scanObject=nullptr;scanDormant=false;scanClass={};scanMethods[0]=(void*)&ScanNetworkable;highestIndex=0;mapProperties.Reset();
}
}
static void FilteredDiscovery(){
    skeeto_nav::RadarResetDefaults();ClearMap();entities=&fakeEntityList;liveLookups=0;
    Candidate found{};
    const int medical=options::ItemBase+unsigned(supplyradar::items::Label::Medical);
    scanClass.name="CFirstAidKit";options::Set(medical,0);
    Check(!Inspect(40,found)&&liveLookups==0,"disabled fixed-label supplies never resolve an entity");
    options::Set(medical,1);
    Check(!Inspect(40,found)&&liveLookups==1,"enabled fixed-label supplies still resolve the current entity");
    scanDormant=true;
    Check(!Inspect(40,found)&&liveLookups==1,"dormant filter remains in effect");
    scanDormant=false;
    const int laser=options::ItemBase+unsigned(supplyradar::items::Label::Laser);
    options::Set(laser,0);
    options::Set(options::ItemBase+unsigned(supplyradar::items::Label::ExplosiveAmmo),0);
    options::Set(options::ItemBase+unsigned(supplyradar::items::Label::IncendiaryAmmo),0);
    scanClass.name="CBaseUpgradeItem";
    Check(!Inspect(40,found)&&liveLookups==1,"upgrades skip live lookup when all three labels are disabled");
    options::Set(laser,1);
    Check(!Inspect(40,found)&&liveLookups==2,"laser still reaches the live lookup and model classifier");
    scanClass.name="CWeaponSpawn";
    Check(!Inspect(40,found)&&liveLookups==3,"weapon spawn still resolves the live weapon id before filtering");
    entities=nullptr;ClearMap();skeeto_nav::RadarResetDefaults();
}
static void RequestedSupplyLabels(){
    skeeto_nav::RadarResetDefaults();
    using supplyradar::items::Label;
    for(auto label:{Label::Pistol,Label::Magnum,Label::GasCan,Label::Fireworks}){
        unsigned id=unsigned(label),matches=0;
        for(unsigned drawn:hudOrder)matches+=drawn==id;
        auto cell=b4b_hud::Cell(id,1080,b4b_hud::Scale(1920,1080));
        Check(matches==1&&cell.w>0&&cell.h>0,"selectable supply has a render entry and automatic cell");
    }
    for(int columns=1;columns<=3;++columns){
        options::Set(options::Columns,columns);
        for(auto label:{Label::Pistol,Label::Magnum}){
            unsigned id=unsigned(label);
            auto cell=b4b_hud::Cell(id,1080,b4b_hud::Scale(1920,1080));
            bool distinct=true;
            for(unsigned other:hudOrder)if(other!=id&&other>=11&&other<=29){
                auto neighbor=b4b_hud::Cell(other,1080,b4b_hud::Scale(1920,1080));
                if(cell.x==neighbor.x&&cell.y==neighbor.y)distinct=false;
            }
            Check(cell.y>=0&&distinct,"sidearm cell is on screen and does not move onto a primary weapon");
        }
    }
    Check(supplyradar::items::WeaponLabel(1)==Label::Pistol&&supplyradar::items::WeaponLabel(32)==Label::Magnum,"stock pistol spawn IDs");
    Check(supplyradar::items::WeaponLabel(16)==Label::GasCan&&supplyradar::items::ClassLabel("CGasCan")==Label::GasCan,"stock gas can spawn and dropped-weapon forms");
    Check(supplyradar::items::WeaponLabel(29)==Label::Fireworks&&supplyradar::items::ClassLabel("CFireworkCrate")==Label::Fireworks,"stock fireworks spawn and dropped-weapon forms");
    Check(supplyradar::items::PhysicsSupply("models/props_junk/explosive_box001.mdl")==Label::Fireworks
        &&supplyradar::items::PhysicsSupply("models/props_industrial/barrel_fuel.mdl")==Label::GasCan
        &&supplyradar::items::PhysicsSupply("models/props_junk/gascan001a.mdl")==Label::GasCan
        &&supplyradar::items::PhysicsSupply("models/props_junk/oildrum001.mdl")==Label::None,"stock campaign prop models, not ordinary drums");
    skeeto_nav::RadarResetDefaults();
}
static const Vec* __fastcall SupplyPosition(void*,void*){static const Vec position{100,200,300};return &position;}
static const void* __fastcall SupplyModel(void*,void*,int model){
    static int models[3]{};
    return model>=40&&model<=42?models+model-40:nullptr;
}
static const char* __fastcall SupplyModelName(void*,void*,const void* model){
    if(model==SupplyModel(nullptr,nullptr,40))return "models/props_junk/explosive_box001.mdl";
    if(model==SupplyModel(nullptr,nullptr,41))return "models/props_industrial/barrel_fuel.mdl";
    return "models/props_junk/oildrum001.mdl";
}
static int __fastcall SupplyStockIndex(void*,void*,const char* name){
    if(!strcmp(name,"models/props_junk/gascan001a.mdl"))return 47;
    if(!strcmp(name,"models/props_junk/explosive_box001.mdl"))return 48;
    return -1;
}
static void StockSupplyInspection(){
    using supplyradar::items::Label;
    skeeto_nav::RadarResetDefaults();ClearMap();
    struct Supply {void** methods;unsigned owner;int effects;short model;int id;unsigned parent;Vec origin;};
    static void* methods[12]{};
    methods[11]=(void*)&SupplyPosition;
    Supply data{methods,~0u,0,40,0,~0u,{100,200,300}};
    nav::RecvProp props[6]{};
    props[0].name="m_hOwnerEntity";props[0].offset=offsetof(Supply,owner);
    props[1].name="m_fEffects";props[1].offset=offsetof(Supply,effects);
    props[2].name="m_nModelIndex";props[2].offset=offsetof(Supply,model);
    props[3].name="m_weaponID";props[3].offset=offsetof(Supply,id);
    props[4].name="moveparent";props[4].offset=offsetof(Supply,parent);
    props[5].name="m_vecOrigin";props[5].offset=offsetof(Supply,origin);
    nav::RecvTable table{props,6};
    worldOriginGetter=(WorldOriginFn)&SupplyPosition;scanObject=&data;entities=&fakeEntityList;
    scanClass.table=&table;scanClass.name="CWeaponSpawn";
    const auto inspect=[](Label label){Candidate out{};return Inspect(40,out)&&out.label==label;};
    data.id=1;Check(inspect(Label::Pistol),"unowned stock pistol spawn reaches the radar");
    data.id=32;Check(inspect(Label::Magnum),"unowned stock magnum spawn reaches the radar");
    data.id=16;Check(!inspect(Label::GasCan),"gas-can filter remains opt-in");
    options::Set(options::ItemBase+unsigned(Label::GasCan),1);
    Check(inspect(Label::GasCan),"gas-can spawn does not require model-name lookup");
    scanClass.name="CGasCan";
    Check(inspect(Label::GasCan),"dropped gas-can class does not require model-name lookup");
    options::Set(options::ItemBase+unsigned(Label::Fireworks),1);
    scanClass.name="CFireworkCrate";
    Check(inspect(Label::Fireworks),"dropped fireworks class does not require model-name lookup");
    data.owner=123;
    Check(!inspect(Label::Fireworks),"held fireworks are not displayed as map supplies");
    Candidate minimap{};
    auto utilities=[](Label label){return label==Label::GasCan||label==Label::Fireworks;};
    data.owner=~0u;
    options::Set(options::ItemBase+int(Label::Fireworks),0);
    Check(InspectFor(40,minimap,utilities,true,false)&&minimap.label==Label::Fireworks,
          "minimap can classify fireworks independently of disabled radar filters");
    Check(!inspect(Label::Fireworks),"minimap inspection does not enable the radar filter");
    options::Set(options::ItemBase+int(Label::Fireworks),1);

    data.owner=~0u;
    static void* modelMethods[4]{nullptr,(void*)&SupplyModel,(void*)&SupplyStockIndex,(void*)&SupplyModelName};
    static void** modelInterface=modelMethods;
    stockModels={&modelInterface,reinterpret_cast<StockModels::ByIndex>(&SupplyModel),
        reinterpret_cast<StockModels::IndexByName>(&SupplyStockIndex),reinterpret_cast<StockModels::Name>(&SupplyModelName)};
    scanClass.name="CPhysicsProp";
    Check(inspect(Label::Fireworks),"stock campaign fireworks prop reaches the radar");
    data.model=41;
    Check(inspect(Label::GasCan),"stock campaign fuel barrel reaches the radar");
    data.model=42;
    Candidate unknown{};
    Check(!Inspect(40,unknown),"ordinary non-explosive drum is not classified as a supply");
    // A coexisting model adapter may replace the dispatch entries after binding.
    modelMethods[1]=nullptr;
    modelMethods[2]=nullptr;
    data.model=40;
    Check(inspect(Label::Fireworks),"stock model-name path survives replaced dispatch slots");
    PrepareUtilityModels(100);
    data.model=47;
    Check(inspect(Label::GasCan),"precache identity finds a gas can without a render-model object");
    options::Set(options::ItemBase+int(Label::GasCan),0);
    Check(InspectFor(40,minimap,utilities,true,false)&&minimap.label==Label::GasCan,
          "minimap finds uncached gas-can props even when the radar filter is off");
    options::Set(options::ItemBase+int(Label::GasCan),1);
    data.model=48;
    Check(inspect(Label::Fireworks),"precache identity finds fireworks without a render-model object");
    ClearMap();
    Check(!Inspect(40,unknown),"map change clears old utility precache indices");
    scanClass.name="CDynamicProp";data.model=40;
    mapmeta::data.loaded=true;mapmeta::data.buttonDisplays=1;mapmeta::data.supplies=1;
    auto& hint=mapmeta::data.records[0];hint={};
    hint.label=unsigned(Label::Fireworks);hint.position=data.origin;hint.usable=true;hint.displayItem=true;hint.verifiedButton=true;
    options::Set(options::MapMetadata,0);
    Check(!Inspect(40,unknown),"radar map metadata setting still disables dispenser matching for radar");
    Check(InspectFor(40,minimap,utilities,true,false)&&minimap.label==Label::Fireworks,
          "minimap recognizes a verified dispenser without the radar metadata option");
    Check(!InspectFor(40,minimap,utilities,false,false),"shared classifier does not infer a dispenser without map metadata");
    stockModels={};
    scanClass={};scanObject=nullptr;entities=nullptr;worldOriginGetter=nullptr;ClearMap();
    skeeto_nav::RadarResetDefaults();
}
static void SetBoxes(unsigned id,layout::Box box,layout::Box plate){layout::boxes[id]=layout::automaticBoxes[id]=box;layout::panelBoxes[id]=plate;layout::visualBoxes[id]=box;}
static void SavedLayoutSurvivesMapCleanup(){
    skeeto_nav::RadarResetDefaults();
    constexpr unsigned id=1;
    const int at=options::LayoutBase+int(id)*4;
    skeeto_nav::RadarSet(at,1);skeeto_nav::RadarSet(at+1,5940);
    skeeto_nav::RadarSet(at+2,3665);skeeto_nav::RadarSet(at+3,125);
    auto saved=[id](){const auto& item=layout::items[id];return item.custom==1&&item.x==5940&&item.y==3665&&item.scale==125;};
    Check(saved(),"INI fields initialize the live custom card");
    ClearMap();
    Check(saved(),"first map cleanup preserves loaded placement without any edit session");
    layout::Begin(id);
    SetBoxes(id,{100,100,100,40},{104,104,92,16});
    ApplyEditKey(VK_OEM_PLUS);
    ClearMap();
    Check(!layout::active&&layout::items[id].scale==130&&options::values[at+3]==130,"map cleanup retains edits without Enter");
    ClearMap();
    Check(layout::items[id].scale==130,"repeated map cleanup preserves the edited layout");
    skeeto_nav::RadarResetDefaults();
}
static void LiveEditing(){
    skeeto_nav::RadarResetDefaults();skeeto_nav::RadarSet(0,1);mapPending=false;
    layout::width=1280;layout::height=720;SyncLayoutFromSettings();settingsChanged=false;
    // Selected card 1 starts at x=100, plate 104..196; card 2's plate left edge sits 5 px to the right of it.
    layout::Begin(1); // Begin clears the plates; the painted frame then fills them in
    SetBoxes(1,{100,100,100,40},{104,104,92,16});SetBoxes(2,{300,300,100,40},{109,300,92,16});
    Check(layout::active&&layout::selected==1,"edit starts on the requested item");
    ApplyEditKey(VK_RIGHT);
    Check(layout::items[1].custom==1&&layout::boxes[1].x==105,"arrow key snaps the plate edge to the peer within tolerance");
    Check(layout::GuideVisible(layout::guideX,true),"a snapped axis leaves an alignment guide");
    Check(options::values[options::LayoutBase+4]==1&&settingsChanged,"key moves immediately schedule a save");
    int draftX=layout::items[1].x;
    ApplyEditKey(VK_OEM_PLUS);
    Check(layout::items[1].scale==105&&options::values[options::LayoutBase+7]==105&&settingsChanged,"resize is saved without Enter");
    Check(layout::items[1].custom==1&&layout::items[1].x>0&&draftX>0,"position survives a resize");
    // Ctrl (free move) bypasses snapping: one pixel only.
    SetBoxes(1,{100,100,100,40},{104,104,92,16});layout::items[1]={1,draftX,0,105};layout::ResetCursor();
    controlHeld=true;
    ApplyEditKey(VK_RIGHT);
    Check(layout::boxes[1].x==101,"free move ignores alignment");
    g_hudNudgeStep=5;
    ApplyEditKey(VK_RIGHT);
    Check(layout::boxes[1].x==106,"radar uses the global HUD movement step");
    shiftHeld=true;
    ApplyEditKey(VK_LEFT);
    controlHeld=shiftHeld=false;
    Check(layout::boxes[1].x==96,"radar retains the Shift step");
    g_hudNudgeStep=1;
    // Esc exits but never rolls back a live edit.
    int before=options::values[options::LayoutBase+5];
    SetBoxes(1,{300,100,100,40},{304,104,92,16});layout::ResetCursor();
    ApplyEditKey(VK_RIGHT);
    int changed=options::values[options::LayoutBase+5];
    ApplyEditKey(VK_ESCAPE);
    Check(!layout::active&&changed!=before&&options::values[options::LayoutBase+5]==changed,"Esc preserves the already recorded position");
    layout::Begin(1);ApplyEditKey('R');
    Check(layout::items[1].custom==0&&options::values[options::LayoutBase+4]==0&&options::values[options::LayoutBase+7]==100,"R immediately restores the default");
    SetBoxes(2,{300,300,100,40},{304,304,92,16});
    EditPointer(312,312,0x201,true);
    EditPointer(345,330,0x200,true);
    EditPointer(345,330,0x202,true);
    Check(layout::selected==2&&options::values[options::LayoutBase+8]==1&&options::values[options::LayoutBase+9]>0,"dragging a different card moves and saves it on the first press");
    ApplyEditKey(VK_RETURN);
    Check(!layout::active&&options::values[options::LayoutBase+8]==1,"Enter exits rather than being required to save");
    Check(skeeto_nav::ConsumeSettingsChanged()&&!skeeto_nav::ConsumeSettingsChanged(),"save notification is consumed once");
    layout::Begin(1);editCursorShown=true;ClearMap();
    Check(!layout::active&&!live,"map cleanup cancels editing");
    Tick(GetTickCount());
    Check(!editCursorShown,"map cleanup also releases the edit cursor");
    skeeto_nav::RadarResetDefaults();
}
static void MenuDrivenEditStart(){
    // The menu click closes the menu and requests the edit in the same poll, before Tick can set live again.
    skeeto_nav::RadarResetDefaults();skeeto_nav::RadarSet(0,1);mapPending=false;
    layout::width=1280;layout::height=720;
    inSession=true;radarReady=true;live=false;playerValid=true;menuShown=true;
    skeeto_nav::RadarBeginEdit(1);
    Check(layout::active&&layout::selected==1,"edit starts while live is still false from the open menu");
    Check(skeeto_nav::RadarEditing(),"adapter reports editing");
    EndEdit();radarReady=false;
    skeeto_nav::RadarBeginEdit(1);
    Check(!layout::active,"edit is refused when the radar is not configured");
    radarReady=true;configured=true;playerValid=false;
    Check(std::wcscmp(skeeto_nav::RadarStatus(),UiText(UiId::RadarStatusWaiting,L"等待有效玩家"))==0,"status waits for a valid player");
    playerValid=true;live=false;menuShown=true;
    Check(std::wcscmp(skeeto_nav::RadarStatus(),UiText(UiId::RadarStatusWaiting,L"等待有效玩家"))!=0,"an open menu alone does not report a missing player");
    menuShown=false;inSession=false;radarReady=false;live=false;playerValid=false;skeeto_nav::RadarResetDefaults();
}
static bool releasedIcon[IconCount*4+1];
static bool __fastcall TestIconLive(void*,void*,int id){return id>0&&id<=uploadCount&&!releasedIcon[id];}
static int __fastcall TestCreateIcon(void*,void*,bool){return uploadCount+1;}
static int boundIcon;
static void __fastcall TestSetIcon(void*,void*,int id){boundIcon=id;}
static void __fastcall TestIconRect(void*,void*,int,int,int,int){}
static bool __fastcall TestDeleteIcon(void*,void*,int id){
    const bool owned=id>0&&id<=uploadCount&&!releasedIcon[id];
    Check(owned,"release each owned icon ID only once");
    if(owned)releasedIcon[id]=true;
    return owned;
}
static void SetupIconSurface(){
    static void* methods[35]{};
    methods[11]=methods[31]=(void*)&TestIconRect;
    methods[29]=(void*)&TestSetIcon;
    methods[32]=(void*)&TestIconLive;
    methods[33]=(void*)&TestDeleteIcon;
    methods[34]=(void*)&TestCreateIcon;
    static void** mockSurface=methods;
    surface=&mockSurface;
    uploadCount=0;
    std::memset(releasedIcon,0,sizeof releasedIcon);
}
static void ScanBudgetAndRecovery(){
    SetupIconSurface();
    auto frame=[](){
        const int before=uploadCount;
        unsigned budget=4,drawn=0;
        for(unsigned i=1;i<=12;++i){
            const unsigned id=i<=7?i:i+3;
            int w=0,h=0;
            ExternalIconSize(id,2560,1440,100,w,h);
            if(skeeto_nav::DrawSupplyIcon(id,0,0,w,h,budget))++drawn;
        }
        Check(uploadCount-before<=4,"one scan list shares a four-attempt budget");
        return drawn;
    };
    Check(frame()==4&&frame()==8&&frame()==12,"cold list fills over three passes without blocking cache hits");
    Check(frame()==12&&uploadCount==12,"warm scan never reuploads");
    Check(!pixels&&!decoding&&!hud_digit_font::handle&&!hud_numeric_font::handle&&!hud_heart_font::handle&&!hud_cat_font::handle,
          "scan does not load radar fonts or allocate the full atlas");
    ReleaseArtwork();

    rejectUpload=true;
    for(int pass=0;pass<6;++pass)Check(frame()==0,"failed upload does not present invalid artwork");
    Check(uploadCount==24,"failed rows back off independently so later rows get their turn");
    for(int i=13;i<=24;++i)Check(releasedIcon[i],"failed uploads release their newly created IDs");
    rejectUpload=false;
    scanRetry[1].failedAt=GetTickCount()-250;
    Check(frame()==1&&uploadCount==25,"only the expired scan slot retries");
    skeeto_nav::InvalidateFonts();
    Check(frame()==5&&frame()==9&&frame()==12,"UI invalidation allows immediate recovery");
    releasedIcon[scanTextures[1].fitted]=true; // the simulated Surface lost this texture
    Check(frame()==11&&frame()==11&&uploadCount==36,"a stale ID does not continually recreate the icon");
    scanRetry[1].failedAt=GetTickCount()-250;
    Check(frame()==12&&uploadCount==37,"stale icon recovers without rebuilding its peers");
    ReleaseArtwork();
    surface=nullptr;
}
static void RadarPanelRecovery(){
    SetupIconSurface();
    uploadsLeft=3;
    rejectUpload=true;
    for(unsigned i=1;i<12;++i)Icon(IconCount+i,0,0,70,28);
    Check(uploadCount==1&&uploadsLeft==2&&releasedIcon[1],"panel failure costs one attempt even across many radar rows");
    rejectUpload=false;
    skeeto_nav::InvalidateFonts();
    Icon(IconCount+2,0,0,70,28);
    Icon(IconCount+1,0,0,120,56);
    Check(uploadCount==2&&boundIcon==2&&uploadWidth==70&&uploadHeight==28,
          "radar rows stretch the same recovered panel and keep the original upload size");
    ReleaseTexture(textures[0]);
    Check(releasedIcon[2],"the shared panel is released once");
    surface=nullptr;
}
static void MapUploadRecovery(){
    SetupIconSurface();
    ResetMinimapTextures();
    rejectUpload=true;
    Check(!MapTexture(0,300)&&releasedIcon[1],"failed map upload releases a fresh ID");
    for(int frame=0;frame<20;++frame)Check(!MapTexture(0,300),"failed map stays inactive until retry");
    Check(uploadCount==1,"failed map does not recompose and allocate on every Paint");
    rejectUpload=false;
    mapRetry.failedAt=GetTickCount()-250;
    Check(MapTexture(0,300)==2&&MapTexture(0,300)==2&&uploadCount==2,"map self-recovers and reuses texture");
    ResetMinimapTextures();
    Check(releasedIcon[2],"map releases its recovered texture on reset");
    surface=nullptr;
}
static void SupplyIconUploads(bool minimapFirst){
    SetupIconSurface();
    for(unsigned id=1;id<IconCount;++id){
        const auto art=ArtworkMeta(id);
        int mw=0,mh=0,sw=0,sh=0;
        Check(MinimapIconSize(id,304,mw,mh)&&ExternalIconSize(id,2560,1440,100.f,sw,sh),
            "both layouts resolve the item dimensions");
        uploadsLeft=4;
        unsigned scanBudget=4;
        int minimap=0,scan=0;
        const auto drawMap=[&](){
            unsigned budget=1;
            Check(DrawMinimapIcon(id,0,0,mw,mh,budget),"draw minimap before radar");
            minimap=boundIcon;
            Check(minimap&&uploadWidth==mw&&uploadHeight==mh,"minimap image uses its own resolution");
        };
        const auto drawScan=[&](){
            Check(DrawExternalIcon(id,0,0,sw,sh,scanBudget),"draw scan before radar");
            scan=boundIcon;
            const bool full=sw>art.sourceWidth||sh>art.sourceHeight;
            Check(scan&&uploadWidth==(full?art.sourceWidth:sw)&&uploadHeight==(full?art.sourceHeight:sh),
                "every scan icon uses the displayed pixel size or original art");
        };
        if(minimapFirst){drawMap();drawScan();}else{drawScan();drawMap();}
        const int radar=CachedTexture(id,ArtworkPixels(id),art.sourceWidth,art.sourceHeight,13,13);
        Check(radar&&uploadWidth==13&&uploadHeight==13,"radar keeps its own size");
        Check(scan!=minimap&&scan!=radar&&minimap!=radar,"first user cannot set another HUD's resolution");
        const int zoomed=CachedExternalTexture(id,sw*2,sh*2,true,scanBudget);
        Check(zoomed&&zoomed!=minimap&&(zoomed==scan||(uploadWidth==art.sourceWidth&&uploadHeight==art.sourceHeight)),
            "scale changes have a full-resolution fallback");
        const int before=uploadCount;
        Check(CachedTexture(id,ArtworkPixels(id),art.sourceWidth,art.sourceHeight,42,42)==radar&&
            CachedExternalTexture(id,20,20,false,scanBudget)==minimap&&CachedExternalTexture(id,sw*3,sh*3,true,scanBudget)==zoomed&&
            CachedExternalTexture(id,sw,sh,true,scanBudget)==scan&&uploadCount==before,"resizing reuses cached IDs");
    }
    ReleaseArtwork();
    for(int i=1;i<=uploadCount;++i)Check(releasedIcon[i],"release all uploaded icons on shutdown");
    surface=nullptr;
}
static void ArtworkAndFonts(bool minimapFirst){
    unsigned ticks=0,largest=0;
    while(!pixels&&!artFailed&&++ticks<200){unsigned before=decodeOutput;ArtworkStep();if(decodeOutput-before>largest)largest=decodeOutput-before;}
    Check(pixels&&!artFailed&&decodeOutput==classic_hud_artwork::Count*classic_hud_artwork::Stride,"all classic HUD artwork decodes without external assets");
    if(pixels)for(unsigned id=0;id<classic_hud_artwork::Count;++id){
        const auto* sprite=classic_hud_artwork::ScanSprite(id);
        Check(sprite&&!std::memcmp(sprite,ArtworkPixels(id),classic_hud_artwork::Stride),
              "on-demand scan pixels match sequential decoding, including runs crossing sprite edges");
    }
    for(unsigned id=22;id<=23;++id){
        int w=0,h=0;classic_hud::IconSize(id,1,1,w,h);
        bool opaque=false;
        if(pixels)for(unsigned at=3;at<classic_hud_artwork::Stride;at+=4)opaque|=ArtworkPixels(id)[at]!=0;
        Check(w>0&&h>0&&opaque,"sidearm icon has nonzero artwork and draw dimensions");
    }
    Check(ticks>2&&largest<=64*1024+4*65535,"artwork decoding is chunked per tick");
    Check(hud_digit_font::Load()&&hud_numeric_font::Load()&&hud_heart_font::Load()&&hud_cat_font::Load(),"private HUD fonts register");
    fontBank[14]=123;uiFontBank[14]=321;radarFontBank[1][14]=456;supplyradar::font=123;
    skeeto_nav::InvalidateFonts();
    Check(!fontBank[14]&&!uiFontBank[14]&&!radarFontBank[1][14]&&!supplyradar::font&&supplyradar::textureDirty,"font invalidation drops handles and rebuilds textures lazily");
    if(pixels){RadarPanelRecovery();SupplyIconUploads(minimapFirst);}
    Check(!pixels&&!decodeOutput&&!decodeInput,"closing releases artwork and partial decoding");
    for(const auto& icon:scanTextures)Check(!icon.fitted&&!icon.original,"closing clears both scan textures");
    for(int id:minimapIconTextures)Check(!id,"closing clears minimap textures");
    UnloadFonts();
}
static void StatsLine(){
    char text[400]{};unsigned n=skeeto_nav::RadarStats(text,sizeof text);
    Check(n>20&&n<sizeof text&&std::strstr(text,"radar ready=")&&std::strstr(text,"work avg/peak="),"diagnostic line reports state and cost");
}
static int arrowLines;
static bool selectedHue;
static void __fastcall ArrowInk(void*,void*,int r,int g,int b,int){
    selectedHue|=r==0x60&&g==0xa5&&b==0xfa;
}
static void __fastcall ArrowLine(void*,void*,int,int,int,int){++arrowLines;}
static void GroundArrowDetail(){
    void* methods[16]{};
    methods[11]=(void*)&ArrowInk;
    methods[15]=(void*)&ArrowLine;
    void** mock=methods;
    auto saved=surface;
    surface=&mock;
    worldnav::Point mark[]={{100,50,200},{60,100,200},{140,100,200}};
    GroundChevron(mark,80,WorldArrowColor(4));
    Check(selectedHue&&arrowLines<=48,"ground facets preserve the configured color and line budget");
    arrowLines=0;selectedHue=false;mark[0].y=99;
    GroundChevron(mark,80,WorldArrowColor(4));
    Check(selectedHue&&arrowLines==8,"foreshortened arrows collapse to a legible single chevron");
    surface=saved;
}
static void MapNoticeSelection(){
    settings.navigation=1;
    mesh.count=1;
    navigator.state=guidance::State::Ambiguous;
    Check(!MapNotice(),"automatic candidate ambiguity stays off the minimap");
    navigator.state=guidance::State::InvalidGoal;
    Check(MapNotice()!=nullptr,"invalid manual selections are still reported");
    navigator.state=guidance::State::Off;
    mesh.count=0;
    settings.navigation=0;
}
static void NavigationCuesAndProgress(){
    nav::Area floors[3]={{1,guidance::Elevator,guidance::PlayerStart,0,0,0,100,100,0,0,0},
                         {2,guidance::Elevator,guidance::Checkpoint,0,0,500,100,100,500,500,500},
                         {3,0,0,80,0,240,130,100,240,240,240}};
    nav::Mesh m{};m.areas=floors;m.count=3;
    auto& n=navigator;
    n.BeginPrepare(m,{50,50,0});while(n.preparePhase)n.PrepareStep(m);
    n.ConnectLift(m,{50,50,0},{50,50,500},{50,50,0},nullptr,0);
    n.Select(0);n.Begin(m,{50,50,0},0);while(n.building)n.Step(m);
    worldnav::Path p;p.Build(m,n,{50,50,0});
    Check(p.hasCue&&p.cue==worldnav::Cue::LiftUp&&!p.count,"stop ground arrows at a confirmed lift");
    n.Begin(m,{50,50,200});p.Build(m,n,{50,50,200});
    Check(p.cue==worldnav::Cue::LiftUp,"maintain lift guidance in empty shaft");
    n.Begin(m,{50,50,250},2);p.Build(m,n,{50,50,250});
    Check(p.hasCue&&p.cue==worldnav::Cue::LiftUp&&!p.hasNext,"mid-shaft cue never leads back downstairs");
    n.Begin(m,{50,50,500},1);p.Build(m,n,{50,50,500});
    Check(p.cue==worldnav::Cue::Arrived,"reacquire destination on landing");
    n.Clear();
    progressEnabled=true;ResetProgress();n.state=guidance::State::Route;
    n.generation=1;n.routeLength=1000;UpdateProgress(300);
    n.routeLength=700;UpdateProgress(600);
    Check(progress.percent==30&&progress.notice==25,"physical distance drives remote progress");
    progress.soundPending=false;n.generation=2;n.routeLength=1400;UpdateProgress(900);
    Check(progress.percent==30&&!progress.soundPending,"late BSP hints preserve estimate and do not replay notices");
    progressEnabled=false;ResetProgress();n.Clear();
}
// Minimal IFileSystem serving one in-memory BSP, so parses can be counted.
static unsigned char fakeBsp[1100];static unsigned bspAt,bspOpens,bspCloses;
static unsigned char* bspData=fakeBsp;static unsigned bspBytes=sizeof fakeBsp;static bool bspMissing=false;
static unsigned char fakeNav[64];static unsigned navOpens,navCloses,bspCancels;
static int __fastcall BspRead(void*,void*,void* out,int n,void*){
    if(bspAt+unsigned(n)>bspBytes)n=int(bspBytes-bspAt);
    std::memcpy(out,bspData+bspAt,unsigned(n));bspAt+=unsigned(n);return n;
}
static void* __fastcall BspOpen(void*,void*,const char* path,const char*,const char*){
    if(std::strstr(path,".nav")){++navOpens;return fakeNav;}
    bspAt=0;if(bspMissing){++bspOpens;return nullptr;}++bspOpens;return bspData;}
static void __fastcall BspClose(void*,void*,void* handle){
    if(handle==fakeNav){++navCloses;return;}
    ++bspCloses;if(mapmeta::readBytes<mapmeta::entityBytes+mapmeta::modelBytes)++bspCancels;}
static void __fastcall BspSeek(void*,void*,void*,int offset,int){bspAt=unsigned(offset);}
static unsigned __fastcall BspTell(void*,void*,void*){return bspAt;}
static unsigned __fastcall BspSize(void*,void*,void* handle){return handle==fakeNav?sizeof fakeNav:bspBytes;}
static void* bspMethods[8]={(void*)&BspRead,nullptr,(void*)&BspOpen,(void*)&BspClose,(void*)&BspSeek,(void*)&BspTell,nullptr,(void*)&BspSize};
static void** bspFilesystem=bspMethods;
static void SharedMapMetadata(){
    const char lump[]="{\"classname\" \"worldspawn\"}\n";
    auto put=[](unsigned at,int value){std::memcpy(fakeBsp+at,&value,4);};
    std::memcpy(fakeBsp,"VBSP",4);put(4,21);put(8,1036);put(12,int(sizeof lump));
    put(8+14*16,1036);std::memcpy(fakeBsp+1036,lump,sizeof lump);
    auto savedFilesystem=filesystem;filesystem=&bspFilesystem;
    skeeto_nav::RadarResetDefaults();ClearMap();mapmeta::Release();settings=controls::Settings{};
    progressEnabled=true;CopyText(mapName,sizeof mapName,"c1m1_hotel");
    unsigned now=1000;auto tick=[&now]{for(int i=0;i<8;++i)TickSharedMap(now+=100);};
    tick();
    Check(bspOpens==1&&supplyHints.loaded,"route goals parse the map once without the radar");
    skeeto_nav::RadarSet(options::MapMetadata,0);skeeto_nav::RadarSet(0,1);tick();
    Check(bspOpens==1&&supplyHints.loaded,"enabling the radar keeps the map already parsed for the route");
    skeeto_nav::RadarSet(options::MapMetadata,1);radarReady=true;tick();
    Check(bspOpens==2&&supplyHints.loaded,"radar supplies add exactly one parse");
    skeeto_nav::RadarSet(0,0);
    Check(supplyHints.loaded&&!live,"disabling the radar keeps route goals loaded");
    tick();
    Check(bspOpens==2&&supplyHints.loaded,"removing a consumer never reparses");
    CopyText(mapName,sizeof mapName,"c1m2_streets");TickSharedMap(now+=100);
    Check(bspOpens==3,"a new map starts its own parse");
    progressEnabled=false;tick();
    Check(!supplyHints.loaded&&!mapmeta::identity[0],"the last consumer releases the shared map");
    std::printf("shared map parses: %u\n",bspOpens);
    // Narrowing the radar's wish while data is kept resets the display once, not every tick.
    progressEnabled=true;skeeto_nav::RadarSet(0,1);skeeto_nav::RadarSet(options::MapMetadata,1);radarReady=true;mapPending=false;tick();
    skeeto_nav::RadarSet(options::MapMetadata,0);tick();
    publishedCount=1;totalVisible=1;tick();
    Check(publishedCount==1&&totalVisible==1,"a kept parse does not reset the radar on every tick");
    publishedCount=totalVisible=0;skeeto_nav::RadarSet(0,0);progressEnabled=false;tick();

    // A lump that needs several slices: consumers change while it is read.
    static unsigned char big[1036+200*1024];std::memcpy(big,fakeBsp,1036);std::memset(big+1036,' ',200*1024);
    std::memcpy(big+sizeof big-sizeof lump,lump,sizeof lump);
    int bigLength=200*1024;std::memcpy(big+12,&bigLength,4);std::memset(big+8+14*16,0,16);
    bspData=big;bspBytes=sizeof big;bspOpens=bspCloses=0;
    progressEnabled=true;CopyText(mapName,sizeof mapName,"c2m1_highway");TickSharedMap(now+=100);
    Check(bspOpens==1&&mapmeta::file&&!mapmeta::Checkpoint(),"route guidance sees nothing before the parse finishes");
    skeeto_nav::RadarSet(options::MapMetadata,0);skeeto_nav::RadarSet(0,1);radarReady=true;TickSharedMap(now+=100);
    skeeto_nav::RadarSet(0,0);TickSharedMap(now+=100);
    Check(bspOpens==1&&bspCloses==0,"toggling the radar during a parse neither restarts nor cancels it");
    for(int i=0;i<400&&!mapmeta::Checkpoint();++i)TickSharedMap(now+=100);
    Check(mapmeta::Checkpoint()&&bspOpens==1&&bspCloses==1,"one incremental parse publishes and closes the file");
    CopyText(mapName,sizeof mapName,"c2m2_fairgrounds");TickSharedMap(now+=100);
    CopyText(mapName,sizeof mapName,"c2m3_coaster");TickSharedMap(now+=100);
    Check(bspOpens==3&&bspCloses==2&&!mapmeta::Checkpoint(),"a map switch cancels the unfinished parse and drops old checkpoints");
    StartMap("c2m3_coaster");TickSharedMap(now+=100);
    Check(bspOpens==4&&bspCloses==3&&mapmeta::file,"a same-map restart reads again");
    ResetSession();
    Check(!mapmeta::identity[0]&&!mapmeta::file&&!mapmeta::Checkpoint()&&bspCloses==4,"disconnect releases the map");
    bspMissing=true;bspOpens=0;progressEnabled=true;CopyText(mapName,sizeof mapName,"c3m1_plankcountry");
    for(int i=0;i<8;++i)TickSharedMap(now+=100);
    Check(bspOpens==1&&!mapmeta::Checkpoint(),"missing metadata is tried once");
    progressEnabled=false;TickSharedMap(now+=100);bspOpens=0;
    for(int i=0;i<8;++i)TickSharedMap(now+=100);
    Check(bspOpens==0&&!mapmeta::identity[0],"with every consumer off nothing is read");
    bspMissing=false;bspData=fakeBsp;bspBytes=sizeof fakeBsp;
    mapName[0]=0;filesystem=savedFilesystem;ClearMap();mapmeta::Release();skeeto_nav::RadarResetDefaults();
}
// Enabling a NAV consumer on the loaded map must not reload the map.
static void DeferredNav(){
    auto savedFilesystem=filesystem;filesystem=&bspFilesystem;
    unsigned now=100000;auto ticks=[&now](int n){for(int i=0;i<n;++i)TickSharedMap(now+=100);};
    auto reset=[]{
        skeeto_nav::SetBugScan(false,false);skeeto_nav::SetProgressEnabled(false);ResetSession();
        skeeto_nav::RadarResetDefaults();settings=controls::Settings{};
    };
    // Radar only on a running map: metadata parsed, NAV not read yet.
    auto radarOnly=[&](bool parsed){
        reset();skeeto_nav::RadarSet(options::MapMetadata,1);skeeto_nav::RadarSet(0,1);
        inSession=true;StartMap("c1m1_hotel");radarReady=supplyScanReady=true;mapPending=false;
        ticks(parsed?8:1);
        Check(navDeferred&&!navFile&&(mapmeta::Checkpoint()!=nullptr)==parsed,"radar-only map defers NAV");
        publishedCount=totalVisible=1;
    };
    auto count=[]{bspOpens=bspCloses=bspCancels=navOpens=navCloses=0;};
    auto report=[](const char* name){std::printf("%-24s bsp_opens=%u cancels=%u nav_opens=%u ready=%d\n",
        name,bspOpens,bspCancels,navOpens,mapmeta::Checkpoint()!=nullptr);};
    auto keeps=[&](const char* name){
        report(name);
        Check(bspOpens==1&&bspCancels==0&&navOpens==1&&navFile&&!navDeferred,name);
        Check(mapmeta::Checkpoint()&&publishedCount==1&&totalVisible==1,"radar metadata and rows survive the NAV load");
        ticks(8);Check(bspOpens==1&&bspCancels==0&&navOpens==1,"later ticks neither reparse nor reopen NAV");
    };

    count();radarOnly(true);skeeto_nav::SetBugScan(true,true);keeps("bug scan");
    skeeto_nav::SetBugScan(false,false);
    Check(mapmeta::Checkpoint()&&navFile,"disabling one consumer keeps data the radar uses");
    skeeto_nav::SetBugScan(true,true);Check(bspOpens==1&&navOpens==1,"re-enabling reads nothing again");

    count();radarOnly(true);skeeto_nav::Set(0,1);keeps("minimap enable");

    // A saved route toggle has no consumer while both route displays are off.
    for(int display : {0,controls::WorldIndex}){
        count();radarOnly(true);
        skeeto_nav::Set(controls::WorldIndex,0);
        skeeto_nav::Set(8,1);
        skeeto_nav::SetBugScan(true,true);
        ticks(8);
        Check(bspOpens==1&&navOpens==1&&bspCancels==0&&mapmeta::Checkpoint()
            &&!(mapmeta::covered&mapmeta::RouteGoals)&&publishedCount==1&&totalVisible==1,
            "bug scan with hidden routes keeps radar data without reading route metadata");
        skeeto_nav::Set(display,1);ticks(8);
        Check(bspOpens==2&&navOpens==1&&mapmeta::Checkpoint()&&(mapmeta::covered&mapmeta::RouteGoals),
            "showing either route display adds route metadata once and reuses NAV");
    }

    // A parse still in flight keeps running.
    static unsigned char big[1036+200*1024];std::memcpy(big,fakeBsp,1036);std::memset(big+1036,' ',200*1024);
    int bigLength=200*1024;std::memcpy(big+12,&bigLength,4);std::memset(big+8+14*16,0,16);
    std::memcpy(big+sizeof big-28,fakeBsp+1036,28);
    bspData=big;bspBytes=sizeof big;
    count();radarOnly(false);skeeto_nav::SetBugScan(true,true);
    Check(bspOpens==1&&bspCloses==0&&mapmeta::file&&navOpens==1,"NAV load leaves a running parse alone");
    for(int i=0;i<400&&!mapmeta::Checkpoint();++i)ticks(1);
    report("bug scan mid-parse");
    Check(mapmeta::Checkpoint()&&bspOpens==1&&bspCloses==1&&bspCancels==0,"the running parse completes once");
    bspData=fakeBsp;bspBytes=sizeof fakeBsp;

    // Route consumers need the models lump too, so exactly one more parse is right.
    for(int route=0;route<2;++route){
        count();radarOnly(true);
        if(route)skeeto_nav::Set(8,1);else skeeto_nav::SetProgressEnabled(true);
        Check(bspOpens==1&&navOpens==1&&mapmeta::Checkpoint(),"the NAV load itself does not release metadata");
        radarReady=supplyScanReady=true;ticks(8);
        report(route?"navigation enable":"progress enable");
        Check(bspOpens==2&&navOpens==1&&mapmeta::Checkpoint()&&(mapmeta::covered&mapmeta::RouteGoals),"a wider need parses once more");
    }

    // Real reloads still start over.
    count();radarOnly(true);skeeto_nav::SetBugScan(true,true);navCloses=0;
    skeeto_nav::Reload();radarReady=supplyScanReady=true;ticks(8);
    Check(bspOpens==2&&navOpens==2&&navCloses==1,"a manual reload rereads map and NAV");
    StartMap("c1m1_hotel");radarReady=supplyScanReady=true;ticks(8);
    Check(bspOpens==3&&navOpens==3&&navCloses==2,"a same-name map restart rereads");
    StartMap("c1m2_streets");radarReady=supplyScanReady=true;ticks(8);
    Check(bspOpens==4&&navOpens==4&&navCloses==3,"a new map rereads");
    ResetSession();
    Check(!mapmeta::identity[0]&&!navFile&&navCloses==4&&!inSession,"disconnect releases both");
    count();radarOnly(true);skeeto_nav::SetBugScan(true,true);skeeto_nav::RadarSet(0,0);ticks(1);
    skeeto_nav::SetBugScan(false,false);
    Check(!mapmeta::identity[0]&&!mapmeta::Checkpoint()&&!navFile&&navCloses==1&&!inSession,"the last consumer releases both");
    reset();supplyScanReady=false;radarReady=false;laserModelCalls=0;filesystem=savedFilesystem;
}
int main(){NavigationSettingsContract();NavigationConsumers();enemy_fixture::Markers();SharedMapMetadata();DeferredNav();NavigationCuesAndProgress();MapNoticeSelection();GroundArrowDetail();DefaultsAndIsolation();LaserPrecache();FilteredDiscovery();RequestedSupplyLabels();StockSupplyInspection();SavedLayoutSurvivesMapCleanup();LiveEditing();MenuDrivenEditStart();ScanBudgetAndRecovery();MapUploadRecovery();ArtworkAndFonts(true);ArtworkAndFonts(false);StatsLine();std::printf("%d runtime checks, %d failures\n",checks,failures);return failures?1:0;}
