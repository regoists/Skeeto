"""Exercise production RecvProxy queue and patch ownership in an MSVC x86 fixture."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import os, subprocess, sys, tempfile
ROOT=Path(__file__).resolve().parents[2]
from skeeto_core_paths import locate
def function(source, signature):
    at=source.index(signature); start=source.index("{",at); depth=1; end=start+1
    while depth:
        depth += (source[end]=="{")-(source[end]=="}"); end+=1
    return source[at:end]
def main():
    source=locate("skeeto_throw_notice.cpp").read_text(encoding="utf-8")
    laser_source=locate("skeeto_laser_round.cpp").read_text(encoding="utf-8")
    recv_header=locate("skeeto_recv_proxy.h").as_posix()
    si_source=locate("skeeto_si_presence_hud.cpp").read_text(encoding="utf-8")
    resource_path=locate("skeeto_player_resource.h").as_posix()
    resource=locate("skeeto_player_resource.cpp").read_text(encoding="utf-8")
    globals=source[source.index("struct ThrowNoticeProp {"):source.index("bool g_optCfThrowVoice = false;")]
    fixture=r'''#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "bus/helpers/skeeto_infected_players.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <intrin.h>
#include <initializer_list>
#include "settings/skeeto_settings_fields.cpp"
#include "test_support/settings_capture.h"
#include "test_support/guarded_entity.h"
struct ClientClass {};
'''+f'#include "{recv_header}"\n'+globals+function(source,"static void ThrowNoticeRecv(const void* data,")+"\n"+function(source,"static void ThrowNoticePatch(bool wanted)")+r'''
static unsigned nativeCalls=0;
static void Native(const void* data,void*,void* out){++nativeCalls;int wire=static_cast<const RecvProxyDataPod*>(data)->valueInt;*static_cast<int*>(out)=wire==-1?-1:wire+0x10000;}
static void Foreign(const void*,void*,void*){}
static void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
    alignas(void*) uint8_t prop[64]{};
    auto slot=reinterpret_cast<RecvVarProxyFn*>(prop+0x20);*slot=Native;
    g_throwNoticeProps[0]={prop,Native};g_throwNoticePropCount=1;
    RecvProxyDataPod data{};data.recvProp=prop;data.valueInt=(7<<12)|2;data.objectId=50;int out=0;
    ThrowNoticeRecv(&data,nullptr,&out);
    require(nativeCalls==1&&out==data.valueInt+0x10000&&g_throwNoticeQueued==0,"off preserves native output and publishes nothing");
    ThrowNoticePatch(true);require(*slot==ThrowNoticeRecv,"on installs the exact receive property");g_throwNoticeWanted=true;
    data.valueInt=-1;ThrowNoticeRecv(&data,nullptr,&out);require(g_throwNoticeQueued==0,"invalid thrower does not publish");
    data.valueInt=(7<<12)|2;
    for(int i=0;i<33;++i)ThrowNoticeRecv(&data,nullptr,&out);
    require(g_throwNoticeQueued==32&&nativeCalls==35,"queue is bounded and native always runs");
    require(g_throwNoticeQueue[0].index==50&&g_throwNoticeQueue[0].thrower==data.valueInt+0x10000,"native-decoded serial-bearing thrower is retained");
    AcquireSRWLockExclusive(&g_throwNoticeLock);ThrowNoticeRecv(&data,nullptr,&out);ReleaseSRWLockExclusive(&g_throwNoticeLock);
    require(g_throwNoticeQueued==32&&nativeCalls==36,"busy producer drops rather than blocking receive thread");
    ThrowNoticePatch(false);require(*slot==Native&&!g_throwNoticeWanted,"off restores native proxy and disables publication");
    auto count=g_throwNoticeQueued;ThrowNoticeRecv(&data,nullptr,&out);require(g_throwNoticeQueued==count,"no publication after off");
    ThrowNoticePatch(true);*slot=Foreign;ThrowNoticePatch(false);
    require(*slot==Foreign&&skmem::g_faults.load()==1,"foreign proxy is preserved and conflict is observable");
    std::puts("PASS throwable receive: native passthrough, bounds, invalid owner, nonblocking queue, disable, foreign ownership");
}
'''
    fixture=fixture.replace("int main(){", "static void ThrowTests(){")
    laser_start=laser_source.index("static std::atomic<int> g_laserRoundOp")
    laser_globals=laser_source[laser_start:laser_source.index("void LaserRoundSetUpgradeClass", laser_start)]
    fixture+=r'''
static DWORD fakeNow=10000;static unsigned checks=0;static int liveIndex=0;
static void* g_engine=reinterpret_cast<void*>(1);void* g_entlist=reinterpret_cast<void*>(1);
static std::atomic<bool> g_run{true},g_paintInGame{false},g_paintLoading{false};
#include "test_support/hud_visibility.h"
int g_offModelIndex=320,g_offEffects=224,g_offOwnerEntity=312;
static bool SkeetoFeaturesOn(){return true;}
int EntHighestIndex(){return 256;}
static bool LaserRoundLiveSight(int index){++checks;return index==liveIndex;}
#define GetTickCount() fakeNow
static int LaserRoundModelKey(){return 274;}
'''+laser_globals+function(laser_source,"static void LaserRoundPost(int op) {")+"\n"+function(laser_source,"static void LaserRoundModelRecv(const void* data,")+"\n"+function(laser_source,"static void LaserRoundPatch(bool wanted) {")+"\n"+function(laser_source,"static void LaserRoundApplyCommand() {")+"\n"+function(laser_source,"void LaserRoundNoticeTick() {")
    for marker in (
        "void LaserRoundRequestArm()", "void LaserRoundRequestClear()",
        "void LaserRoundHudResetPos()", "static void LaserRoundSettingsReset()",
    ):
        fixture+="\n"+function(laser_source,marker)+"\n"
    table=laser_source.index("static const SkeetoSettingsField kLaserRoundFields[]")
    fixture+="\n"+laser_source[table:laser_source.index("};",table)+2]+r'''
static constexpr int kLaserRows=static_cast<int>(sizeof(kLaserRoundFields)/sizeof(kLaserRoundFields[0]));
static void LaserRoundResetSettings() { SkeetoSettingsFieldsReset(kLaserRoundFields,kLaserRows); LaserRoundSettingsReset(); }
static void LaserRoundSaveSettings(FILE* f) { WriteSettingFieldsForFixture(f,kLaserRoundFields,kLaserRows); }
static void LaserRoundLoadSetting(const char* line) {
    char key[64]{};
    const char* eq=strchr(line,'=');
    require(eq && static_cast<size_t>(eq-line)<sizeof(key),"well formed laser line");
    memcpy(key,line,eq-line);
    SkeetoSettingsFieldsLoad(kLaserRoundFields,kLaserRows,key,eq+1,true);
}
static void LaserSettingsTests() {
    LaserRoundResetSettings();
    require(!g_optLaserRoundNotice && g_laserRoundHudAlign==4 && g_laserRoundHudOffY==68,
        "laser defaults preserve the published off state and top offset");
    const char* keys[]={
        "laser_round_notice=1\n", "laser_round_hud_abs=1\n", "laser_round_hud_align=2\n",
        "laser_round_hud_offset_x=-20\n", "laser_round_hud_offset_y=95\n",
        "laser_round_hud_font=26\n", "laser_round_hud_scale=110\n"
    };
    for (const char* line : keys) LaserRoundLoadSetting(line);
    LaserRoundLoadSetting("LASER_ROUND_NOTICE=0");
    require(g_optLaserRoundNotice,"laser casing matches the baseline parser");
    require(g_laserRoundGen==0,"config load does not post a Paint command");
    FILE* f=nullptr;
    require(fopen_s(&f,"laser-round.ini","w+")==0 && f,"temporary laser settings file");
    LaserRoundSaveSettings(f);
    rewind(f);
    char line[96]{};
    for (const char* key : keys) require(fgets(line,sizeof(line),f)&&!strcmp(line,key),"laser settings round trip");
    require(!fgets(line,sizeof(line),f),"settings writer emits each published key once");
    fclose(f);
    LaserRoundResetSettings();
}
'''
    fixture+=r'''
static ClientClass upgradeClass{},otherClass{};static ClientClass* candidateClass=&upgradeClass;
static int candidateModel=274,candidateEffects=0;static unsigned candidateOwner=~0u;
static bool candidateExists=true,candidateReadable=true;static unsigned candidateReads=0;
static constexpr int kEfNoDraw=32;
ClientClass* EntClientClass(int){return candidateClass;}
struct FallbackPlayer {int team;int zombieClass;uint8_t life;uint8_t ghost;};
static FallbackPlayer fallback[33]{};
static bool fallbackActive=false;
void* EntGet(int slot){
    if(fallbackActive)return slot>=1&&slot<=32&&fallback[slot].team?&fallback[slot]:nullptr;
    return candidateExists?&candidateModel:nullptr;
}
template<class T> static bool CandidateRead(void*,int offset,T* out){
    ++candidateReads;if(!candidateReadable)return false;
    *out=static_cast<T>(offset==g_offModelIndex?candidateModel:offset==g_offEffects?candidateEffects:candidateOwner);return true;
}
'''+function(laser_source,"static bool LaserRoundLiveSight(int index) {").replace("LaserRoundLiveSight(","ProductionLaserRoundLiveSight(").replace("EntRead(", "CandidateRead(")
    fixture+=r'''
static void CandidateTests(){
    g_laserUpgradeClass=&upgradeClass;g_laserModelKey=274;
    require(ProductionLaserRoundLiveSight(53),"upgrade class and chapter model key confirm laser");
    candidateClass=&otherClass;candidateReads=0;require(!ProductionLaserRoundLiveSight(53)&&candidateReads==0,"other classes skip entity fields");
    candidateClass=&upgradeClass;candidateModel=275;require(!ProductionLaserRoundLiveSight(53),"another upgrade model cannot trigger");
    candidateModel=274;candidateEffects=kEfNoDraw;require(!ProductionLaserRoundLiveSight(53),"hidden laser cannot trigger");
    candidateEffects=0;candidateOwner=2;require(!ProductionLaserRoundLiveSight(53),"owned laser cannot trigger");
    candidateOwner=0;require(ProductionLaserRoundLiveSight(53),"unowned zero handle is valid");
    candidateExists=false;require(!ProductionLaserRoundLiveSight(53),"removed entity is skipped");
    candidateExists=true;candidateReadable=false;require(!ProductionLaserRoundLiveSight(53),"failed boundary read is skipped");candidateReadable=true;
    std::puts("PASS laser candidates: exact class/model, hidden, owned, removed and unreadable");
}
'''
    fixture+=f'#include "{resource_path}"\n'
    fixture+=function(si_source,"struct SpecialInfectedSample {")+";\n"
    fixture+="static SpecialInfectedSample infectedSample{10000,4,2,0,true};\n"
    fixture+=r'''
#include "hud/satellite/skeeto_si_presence_hud.h"
static bool g_hudPostMissionQuiet=false;
static struct { int witchValue = -1; } commonPresence;
static std::atomic_bool g_siPresenceResetPending{false};
static void SiPresenceCommonReset() {}
static void SiPresenceCommonClearDeaths() {}
int g_offTeam=offsetof(FallbackPlayer,team),g_offZombieClass=offsetof(FallbackPlayer,zombieClass);
int g_offLifeState=offsetof(FallbackPlayer,life),g_offIsGhost=offsetof(FallbackPlayer,ghost);
bool EntReadable(void* entity){return entity!=nullptr;}
void* EntNetworkable(int slot){return EntGet(slot);}
static bool EngInGame(){return g_paintInGame.load();}static bool EngDrawingLoading(){return g_paintLoading.load();}
static bool playerResourceAvailable=true;
static int slots[33][5]{};
void* TabPrFindResource(){return slots;}
static int TabPrFixtureColumn(TabPrField field){
    switch(field){
    case TabPrField::Team: return 0;
    case TabPrField::Alive: return 1;
    case TabPrField::ZombieClass: return 2;
    case TabPrField::Ghost: return 3;
    case TabPrField::Connected: return 4;
    default: return -1;
    }
}
bool TabPrHasField(TabPrField field){return playerResourceAvailable&&TabPrFixtureColumn(field)>=0;}
bool TabPrRead(void*,TabPrField field,int slot,int* out){*out=slots[slot][TabPrFixtureColumn(field)];return true;}
'''
    fixture+=function(resource,"void* TabPrFindInfectedResource() {")+"\n"
    fixture+=function(resource,"bool TabPrReadInfected(")+"\n"
    fixture+=function(si_source,"void SiPresenceHudResetSample() {")+"\n"
    fixture+=function(si_source,"void SiPresenceHudRequestReset() {")+"\n"
    fixture+=function(si_source,"void SiPresenceHudPumpReset() {")+"\n"
    fixture+=function(si_source,"static void SiPresenceHudSampleImpl() {")+"\n"
    fixture+=function(si_source,"HudInfectedCounts SiPresenceHudCounts() {")+"\n"
    fields_begin=resource.index("struct TabPrArr")
    fields_end=resource.index("static int g_tbOffHumanSpecUid",fields_begin)
    fixture+=resource[fields_begin:fields_end].replace("static bool g_tbPrOffsDone = false;\n", "")
    fixture+=function(resource,"bool TabPrRead(").replace("bool TabPrRead(","static bool ProductionTabPrRead(")+"\n"
    cache_begin=resource.index("static int g_tbPrIdx")
    cache_end=resource.index("static TabPrArr TabPrArray",cache_begin)
    fixture+=resource[cache_begin:cache_end]
    fixture+=r'''
static int resourceIndex=0, resourceQueries=0;
const char* EntNetClassName(int slot){
    ++resourceQueries;
    return slot==resourceIndex?"CTerrorPlayerResource":"CBaseEntity";
}
'''
    fixture+=function(resource,"static void* TabPrEntity(")+"\n"
    fixture+=r'''
static void PlayerResourceReadTests() {
    alignas(4) uint8_t data[32]{};
    int value = 0;
    TabPrLayout(TabPrField::Alive) = {4, 1};
    data[5] = 255;
    require(ProductionTabPrRead(data,TabPrField::Alive,1,&value)&&value==255,"byte array read");
    TabPrLayout(TabPrField::Ping) = {8, 2};
    *reinterpret_cast<int16_t*>(data+10)=-300;
    require(ProductionTabPrRead(data,TabPrField::Ping,1,&value)&&value==-300,"signed short array read");
    TabPrLayout(TabPrField::Health) = {16, 4};
    *reinterpret_cast<int*>(data+20)=64000;
    require(ProductionTabPrRead(data,TabPrField::Health,1,&value)&&value==64000,"integer array read");
    require(!ProductionTabPrRead(data,TabPrField::MaxHealth,1,&value),"unresolved field");
    require(!ProductionTabPrRead(data,TabPrField::Health,-1,&value)
        &&!ProductionTabPrRead(data,TabPrField::Health,65,&value),"slot limits");
    require(!ProductionTabPrRead(nullptr,TabPrField::Health,1,&value),"missing resource");

    GuardedEntity memory;
    memory.data[memory.end-1]=255;
    TabPrLayout(TabPrField::Alive) = {memory.end-1, 1};
    require(ProductionTabPrRead(memory.data,TabPrField::Alive,0,&value) && value==255,
        "byte field may end on the last readable byte");
    for (int width : {2,4}) {
        TabPrLayout(TabPrField::Health) = {memory.end-1, width};
        require(!ProductionTabPrRead(memory.data,TabPrField::Health,0,&value) && value==255,
            "incomplete player resource field must not replace a previous value");
    }
}
static void PlayerResourceCacheTests() {
    auto queries=resourceQueries;
    require(!TabPrEntity(false)&&resourceQueries==queries,"cached-only lookup never starts a scan");
    for(int i=0;i<4;++i) {
        int prior=resourceQueries;
        require(!TabPrEntity()&&resourceQueries-prior<=64,"resource lookup budget");
    }
    require(resourceQueries-queries==255,"one full resource scan");
    resourceIndex=15;
    queries=resourceQueries;
    require(!TabPrEntity()&&resourceQueries==queries,"resource miss cooldown");
    fakeNow+=3000;
    require(TabPrEntity()&&resourceQueries==queries+15,"expired cooldown retries");
    queries=resourceQueries;
    require(TabPrEntity(false)&&resourceQueries==queries+1,"cached-only lookup revalidates a known index");
    queries=resourceQueries;
    require(TabPrEntity()&&resourceQueries==queries+1,"cached index revalidated");
    resourceIndex=20;
    queries=resourceQueries;
    require(TabPrEntity()&&resourceQueries==queries+21,"reused cached slot restarts the scan");
}
static void NativeModel(const void* data,void*,void* out){*static_cast<int*>(out)=static_cast<const RecvProxyDataPod*>(data)->valueInt;}
int main(){
    ThrowTests();
    CandidateTests();
    LaserSettingsTests();
    PlayerResourceReadTests();
    PlayerResourceCacheTests();
    alignas(void*) uint8_t prop[64]{};auto slot=reinterpret_cast<RecvVarProxyFn*>(prop+0x20);*slot=NativeModel;
    g_laserModelProp=prop;g_laserModelOriginal=NativeModel;
    g_optLaserRoundNotice=true;g_paintInGame=true;
    LaserRoundNoticeTick();require(g_laserRoundPhase==1&&g_laserRoundGen==1,"first usable Paint arms without round_start");
    require(*slot==LaserRoundModelRecv,"model receive hook installed");
    for(int i=0;i<40&&g_laserRoundPhase==1;++i){fakeNow+=400;unsigned before=checks;LaserRoundNoticeTick();require(checks-before<=128,"per-Paint baseline scan is capped");}
    require(g_laserRoundPhase==2&&checks==256,"one complete baseline sweep then passive wait");
    auto before=checks;for(int i=0;i<100;++i){fakeNow+=1600;LaserRoundNoticeTick();}
    require(checks==before,"no repeated table scan while no laser is received");
    RecvProxyDataPod data{};int out=0;data.objectId=100;data.valueInt=273;
    LaserRoundModelRecv(&data,nullptr,&out);LaserRoundNoticeTick();require(checks==before&&out==273,"unrelated model is native passthrough without candidate checks");
    liveIndex=100;
    data.valueInt=274;LaserRoundModelRecv(&data,nullptr,&out);LaserRoundNoticeTick();
    require(g_laserRoundShowUntil&&g_laserRoundPhase==0&&*slot==NativeModel,"late model notification shows once and restores hook");
    before=checks;fakeNow+=11000;LaserRoundNoticeTick();LaserRoundNoticeTick();
    require(checks==before&&!g_laserRoundShowUntil,"one notice per chapter, no rescanning after success");
    LaserRoundRequestClear();LaserRoundNoticeTick();require(g_laserRoundPhase==0,"round end stops scanning");
    LaserRoundRequestArm();LaserRoundNoticeTick();require(g_laserRoundPhase==1,"new round rearms scanning");
    g_paintLoading=true;LaserRoundNoticeTick();require(!g_laserRoundInGame&&!g_laserRoundPhase,"loading drops old chapter state");
    g_paintLoading=false;LaserRoundNoticeTick();require(g_laserRoundInGame&&g_laserRoundPhase==1,"reconnect rearms without an event");
    liveIndex=0;g_laserRoundPhase=2;fakeNow+=400;
    for(int i=1;i<=160;++i){data.objectId=i;LaserRoundModelRecv(&data,nullptr,&out);}
    for(int i=0;i<7;++i){before=checks;LaserRoundNoticeTick();require(checks-before<=32,"network candidate flood is capped at32 per Paint");}
    require(!g_laserPendingAny,"bounded notification flood drains without losing its tail");
    g_optLaserRoundNotice=false;before=checks;LaserRoundNoticeTick();require(!g_laserRoundShowUntil&&checks==before,"off has no scan or visible residue");
    require(*slot==NativeModel&&!g_laserModelWanted,"off restores model receive proxy");
    const unsigned faultsBeforeLaser=skmem::g_faults.load();
    LaserRoundPatch(true);*slot=Foreign;LaserRoundPatch(false);require(*slot==Foreign&&skmem::g_faults.load()==faultsBeforeLaser+1,"foreign model proxy is preserved");
    LaserRoundPatch(false);require(skmem::g_faults.load()==faultsBeforeLaser+1&&!g_laserModelWanted,"lost ownership cannot retry restoration every Paint");
    *slot=NativeModel;g_optLaserRoundNotice=true;g_laserRoundInGame=true;fakeNow=0xfffffff0u;
    LaserRoundRequestArm();LaserRoundNoticeTick();g_laserRoundPhase=2;g_laserRoundArmAt=fakeNow-300u;liveIndex=100;data.objectId=100;
    LaserRoundModelRecv(&data,nullptr,&out);LaserRoundNoticeTick();require(g_laserRoundShowUntil,"notice arms across tick rollover");
    fakeNow+=5000u;LaserRoundNoticeTick();require(g_laserRoundShowUntil,"notice survives rollover before deadline");
    fakeNow+=5001u;LaserRoundNoticeTick();require(!g_laserRoundShowUntil,"notice expires correctly after rollover");
    g_optLaserRoundNotice=false;LaserRoundNoticeTick();
    g_hudPostMissionQuiet=true;infectedSample.at=fakeNow;
    SiPresenceHudSampleImpl();require(!infectedSample.total&&!infectedSample.smokers&&!infectedSample.valid&&!infectedSample.at,"wipe clears both counts before the sampling throttle");
    infectedSample.total=7;SiPresenceHudSampleImpl();require(!infectedSample.total,"quiet cannot refill stale resource data");
    g_hudPostMissionQuiet=false;SiPresenceHudSampleImpl();require(infectedSample.at==fakeNow,"next round resumes sampling");
    for(int i=5;i<=7;++i){slots[i][0]=3;slots[i][1]=1;slots[i][2]=2;slots[i][4]=1;}
    fakeNow+=500;SiPresenceHudSampleImpl();require(infectedSample.total==3&&infectedSample.valid,"three connected live Boomers count");
    slots[7][2]=8;fakeNow+=500;SiPresenceHudSampleImpl();
    require(infectedSample.total==2&&infectedSample.tanks==1,"Tank is separate from regular SI");
    for(int i=5;i<=7;++i)slots[i][4]=0;
    fakeNow+=500;SiPresenceHudSampleImpl();require(infectedSample.total==0&&infectedSample.valid,"restart stale alive/class fields cannot count disconnected slots");
    slots[6][4]=1;slots[6][2]=1;fakeNow+=500;SiPresenceHudSampleImpl();require(infectedSample.total==1&&infectedSample.smokers==1,"reconnected slot resumes counting");
    g_paintLoading=true;infectedSample.total=5;SiPresenceHudSampleImpl();require(!infectedSample.total,"loading clears count residue");
    require(!infectedSample.valid,"loading invalidates the presentation sample");
    g_paintLoading=false;fallbackActive=true;playerResourceAvailable=false;
    fallback[1]={3,1,0,0};fallback[2]={3,8,0,0};fallback[3]={3,1,0,1};fallback[4]={3,4,1,0};
    SiPresenceHudSampleImpl();
    require(infectedSample.total==1&&infectedSample.tanks==1&&infectedSample.smokers==1&&infectedSample.valid,"entity fallback excludes ghosts and dead slots");
    SiPresenceHudRequestReset();require(infectedSample.valid,"event publication does not touch the Paint snapshot");
    SiPresenceHudPumpReset();require(!infectedSample.valid&&!infectedSample.at,"Paint consumes a pending reset");
    SiPresenceHudSampleImpl();SiPresenceHudPumpReset();
    require(infectedSample.valid,"the same request is consumed only once");
    commonPresence.witchValue=2;
    const int validTeam=g_offTeam;
    g_offTeam=-1; fakeNow+=500; SiPresenceHudSampleImpl();
    auto unavailable=SiPresenceHudCounts();
    require(unavailable.special==-1 && unavailable.tanks==-1 && unavailable.witches==2,
        "invalid player offsets cannot leak old counts or discard the independent Witch sample");
    g_offTeam=validTeam; fakeNow+=499; SiPresenceHudSampleImpl();
    require(!infectedSample.valid,"unavailable sample still observes the regular throttle");
    ++fakeNow; SiPresenceHudSampleImpl();
    auto resumed=SiPresenceHudCounts();
    require(resumed.special==1 && resumed.tanks==1 && resumed.witches==2,
        "shared counts recover on the next eligible frame");
    std::puts("PASS notice lifecycle: single baseline, passive late laser, bounded flood, close, stale disconnected SI and recount");
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-throw-notice-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=('/O2', '/MT', *CPP17, '/W3', '/WX', '/D_CRT_SECURE_NO_WARNINGS'), includes=[CORE])
        check_fixture(exe)
if __name__=="__main__":main()
