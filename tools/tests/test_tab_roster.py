"""Exercise the team HUD and TAB gathers together with synthetic server slots."""

import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run


HOST = r'''
#include "bus/skeeto_host.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/team/skeeto_team_roster.h"
#include "platform/skeeto_player_resource.h"
#include <algorithm>
#include <cassert>
#include <cwchar>

struct Pawn {
    int team=2, zombieClass=9, hp=100, observer=0, character=0;
    short model=1;
    unsigned char renderFx=0, renderMode=0, life=0, incap=0;
};
Pawn players[33];
int local=15, count=27, botSlot=0, idleOwner=0;
int g_offTeam=offsetof(Pawn, team), g_offZombieClass=offsetof(Pawn, zombieClass);
int g_offHealth=offsetof(Pawn, hp), g_offObserverMode=offsetof(Pawn, observer);
int g_offSurvivorCharacter=offsetof(Pawn, character), g_offModelIndex=offsetof(Pawn, model);
int g_offLifeState=offsetof(Pawn, life), g_offIsIncapacitated=offsetof(Pawn, incap);
int g_offReviveCount=-1, g_offIsGhost=-1, g_offMaxHealth=-1;
int g_offHanging=-1, g_offThirdStrike=-1, g_offClientIntensity=-1;
int g_offPummelAttacker=-1, g_offCarryAttacker=-1, g_offPounceAttacker=-1;
int g_offJockeyAttacker=-1, g_offTongueOwner=-1, g_offHangingTongue=-1, g_offReviveOwner=-1;
void* g_engine=players;
void* g_entlist=players;
bool EngInGame(){return true;}
bool EngDrawingLoading(){return false;}
int EngLocal(){return local;}
void* EntGet(int i){assert(i>0 && i<=32); return i<=count ? players+i : nullptr;}
void* EntNetworkable(int i){return EntGet(i);}
bool EntReadable(void* p){return p!=nullptr;}
bool PtrCommitted(const void* p){return p!=nullptr;}
int infoReads, replacementUid;
bool noName, preview, suite, showTeam = true;
DWORD now = 500;
#define GetTickCount() now
bool EngPlayerInfo(int i, PlayerInfo* out){
    ++infoReads;
    if(i>count) return false;
    out->userid=i == 1 && replacementUid ? replacementUid : 100+i;
    out->pad1[72]=i==botSlot;
    strcpy_s(out->name, noName ? "" : (replacementUid && i == 1 ? "New player" : "Human"));
    return true;
}
int classQueries;
const char* EntNetClassName(int i){++classQueries; return i==botSlot ? "SurvivorBot" : "CTerrorPlayer";}
bool ClientUxIsPlayerPawnClass(const char*){return true;}
int HudReadEntityIntOr(void* e,int offset,int fallback){
    int value;
    return EntRead(e,offset,&value) ? value : fallback;
}
int TabPrIdleOwner(int i,int uid,PlayerInfo* owner,bool){
    if(i!=botSlot || uid!=100+i) return 0;
    if(owner && idleOwner) strcpy_s(owner->name, "Owner");
    return idleOwner;
}
void* TabPrFindResource(){return nullptr;}
bool TabPrRead(void*,TabPrField,int,int*){return false;}
bool TabPrHasField(TabPrField){return false;}
void Log(const char*,...) {}
char g_elimLastMap[64]="c5m3_cemetery", g_teamHudSetMap[64]{};
int g_teamHudSetCached;
bool g_teamHudNameVoted, g_teamHudSetLogged, spectating;
PlayerInfo g_teamHudPlayerInfoCache[33];
bool g_teamHudPlayerInfoValid[33];
TeamHudSlot s_teamHudLocal{}, s_teamHudSlots[kTeamHudMax]{};
const TeamHudSlot& g_teamHudLocal=s_teamHudLocal;
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax]=s_teamHudSlots;
bool IdleSwapHudQuietActive(){return false;}
bool g_hudPostMissionQuiet, g_worldHudRealism, g_optMateLastLife, g_optMateLowHp;
bool NativeWorldNamesWanted(){return false;}
bool TeamWorldNamesWanted(){return false;}
bool HudSuitesWanted(){return suite;}
bool LocalIsSpectating(){return spectating;}
#define HudWantsDraw(option, page) (showTeam && (page) == 15)
enum { kMenuPageWorldHud = 22 };
bool HudMenuPage(int){return preview;}
DWORD g_teamHudGatherPaintAt=0;
void TeamHudSampleHealthBuffer(TeamHudSlot& s,void*){s.maxHp=100;}
int TeamHudReadHandleIdx(void*,int){return 0;}
bool TeamHudReadBool(void*,int){return false;}
float TeamHudReadProgressFrac(void*,float* =nullptr){return -1.f;}
int gearRequests, lastSlot;
DWORD maxAge;
void ReadSurvivorGear(void*,int slot,int,SurvivorGear&,DWORD age){
    ++gearRequests;
    lastSlot = slot;
    maxAge = age;
}
void ResetSurvivorGear(){}
void WeaponCapacityReset(){}
const wchar_t* TeamHudCharName(int){return L"Character";}
#define UiText(key, text) text
bool BotNameCopyForRole(int,const PlayerInfo&,wchar_t*,int){return false;}
void TeamHudFillTag(int,int*,wchar_t*,int){}
bool g_optHudSteamAvatars=false;
int TabAvatarPlayerAccount(const PlayerInfo&){return 0;}
int g_localUserId;
std::atomic_int g_dbgLocalTeam{2};
enum {kTeamCapNone,kTeamCapChargerPummel,kTeamCapCharger,kTeamCapHunter,kTeamCapJockey,kTeamCapSmoker};
struct Display {int maxRows=32; bool showSpecialStatus=true;} display;
const Display& TabBoardDisplay(){return display;}
void TabBoardKillsFor(int,int*,int*,int*){}
int TabBoardCreditUid(int uid){return uid;}

std::atomic_bool g_run{true};
constexpr int kTeamHudScaleMax=kHudScaleMax;
bool IdleSwapDeferEntityHud(bool){return false;}
bool SkeetoFeaturesOn(){return true;}
bool MenuEnsureSurf(){return true;}
bool SurfGetScreenSize(int* w,int* h){*w=1920; *h=1080; return true;}
void TeamHudEnsureFonts(){}
void TeamHudCardWH(int*,int*){}
void TeamHudCardWHAtScale(int*,int*,int){}
void HudPlaceAbs(int,int,int,int,int,int,int*,int*){}
int g_teamFont=1, g_teamHudShow, g_teamHudSel, g_teamHudScale=100, g_teamHudPxOverride;
int g_selfHudX,g_selfHudY,g_teamHudX[8],g_teamHudY[8],g_teamHudMaxOthers=8;
int selfEnt, selfHp, shown;
void TeamHudPaintCard(const TeamHudSlot& s,int slot,int,int,int,int,bool,bool self){
    assert(preview || s.present);
    if(self){
        assert(!selfEnt && slot==kTeamHudSelSelf);
        selfEnt=s.ent; selfHp=s.hp;
    } else {
        assert((!s.present || s.ent!=selfEnt) && slot==shown);
        ++shown;
    }
}

const char* models[]={
    nullptr, "models/survivors/survivor_gambler.mdl", "MODELS\\SURVIVORS\\SURVIVOR_PRODUCER.MDL",
    "models/mods/survivor_gambler.mdl", "models/survivors/survivor_gambler_alt.mdl",
    "models/survivors/survivor_namvet.mdl", "models/unknown.mdl"
};
bool modelInfoAlive=true;
void* GetIface(const char*,const char* name){
    assert(!strcmp(name,"VModelInfoClient004"));
    return models;
}
bool IfaceAlive(void*){return modelInfoAlive;}
bool IsExec(void* fn){return fn!=nullptr;}
void* __fastcall GetModel(void*,void*,int index){
    return index>0 && index<_countof(models) ? models+index : nullptr;
}
const char* __fastcall GetName(void*,void*,const void* model){
    return *static_cast<const char* const*>(model);
}
void* VGet(void*,int index){
    assert(index==1 || index==3);
    return index==1 ? (void*)GetModel : (void*)GetName;
}
'''

BOARD_STUBS = r'''
void TabBoardName(TabBoardRow&,const PlayerInfo&,const wchar_t*){}
int TabBoardSurvivorName(TabBoardRow&,const PlayerInfo&,const wchar_t*,int){return 0;}
void TabBoardUniqueNames(TabBoardRow*,int){}
'''

CASES = r'''
void Sample(int survivors, int infected, bool selfCard, bool selfRow=true){
    g_teamHudGatherPaintAt=0;
    TabBoardRequestGather();
    infoReads=gearRequests=0;
    TeamHudGather(false);
    assert(infoReads <= kTeamHudMax+1 && gearRequests <= kTeamHudMax+1);
    if(count == 32 && local == 32) assert(infoReads == 17 && gearRequests == 17);
    infoReads=gearRequests=0;
    TabBoardGather();
    if(count == 32 && local == 32) assert(infoReads == 32 && gearRequests <= 64);
    assert(g_tbSurvN==survivors && g_tbInfN==infected);
    assert(s_teamHudLocal.present==selfCard);
    if(selfCard) assert(s_teamHudLocal.ent==local && s_teamHudLocal.userid==100+local);
    assert((g_tbSurvN>0 && g_tbRows[0].local)==selfRow);
    if(selfRow) assert(g_tbRows[0].ent==local && g_tbRows[0].userid==100+local);
}

int main(){
    for(int i=16;i<=27;++i){players[i].team=3; players[i].zombieClass=2;}
    Pawn& me=players[local];
    Sample(15,12,true);
    me.team=3;
    me.zombieClass=3;
    Sample(14,13,false,false);
    me.team=2;
    for(int z=1;z<=8;++z){
        me.zombieClass=z;
        Sample(15,12,true);
        assert(!g_tbRows[0].dead);
    }
    me.life=1; me.hp=0; me.observer=4;
    Sample(15,12,false);
    assert(g_tbRows[0].dead);
    me.team=1;
    Sample(14,12,false,false);
    me=Pawn{};
    for(int i=16;i<=32;++i) players[i]=Pawn{};
    count=local=32;
    Sample(32,0,true);
    for(int i=0;i<kTeamHudMax;++i) assert(s_teamHudSlots[i].ent==i+1);
    display.maxRows=8;
    Sample(8,0,true);
    local=1;
    Sample(8,0,true);
    for(int i=0;i<kTeamHudMax;++i) assert(s_teamHudSlots[i].ent==i+2);

    count=local=4;
    strcpy_s(g_elimLastMap,"c12m2_traintunnel");
    Pawn& pick=players[4];
    auto role=[&](int raw, short model, const wchar_t* badge, int portrait) {
        pick.character=raw; pick.model=model;
        Sample(4,0,true);
        assert(!wcscmp(TabCharTag(g_tbRows[0].ch),badge));
        assert(s_teamHudLocal.character==portrait);
    };
    pick.renderFx=1; pick.renderMode=2;
    role(0,1,L"Ni",0);
    role(4,1,L"Ni",4);
    role(4,2,L"Ro",4);
    role(4,3,L"Bi",4);
    role(4,4,L"Bi",4);
    role(4,5,L"Bi",4);
    role(0,6,L"Bi",4);
    role(4,99,L"Bi",4);
    modelInfoAlive=false;
    g_modelNameCacheN=0;
    role(4,1,L"Bi",4);
    modelInfoAlive=true;
    spectating=true;
    role(0,1,L"Ni",4);

    // Follow only our confirmed idle body. Keep its entity in the remote
    // snapshot for world consumers, but draw it once at the self anchor.
    auto paint=[](int body,int hp,int others){
        g_teamHudGatherPaintAt=0;
        TeamHudGather(false);
        selfEnt=selfHp=shown=0;
        TeamHudPaintHud();
        assert(selfEnt==body && selfHp==hp && shown==others);
    };
    local=1; count=32; g_localUserId=101;
    players[local].team=g_dbgLocalTeam=1;
    botSlot=2; players[botSlot].hp=61; idleOwner=101;
    classQueries=0;
    paint(2,61,8);
    assert(!classQueries && !g_teamHudLocal.present && g_teamHudSlots[0].ent==2);
    g_teamHudShow=kTeamHudShowSelf;
    paint(2,61,0);
    idleOwner=103; paint(0,0,0);
    idleOwner=0; paint(0,0,0);
    botSlot=32; players[botSlot].hp=37; idleOwner=101;
    classQueries=0;
    paint(32,37,0);
    assert(classQueries==15 && g_teamHudSlots[kTeamHudMax-1].ent==32);
    idleOwner=0; paint(0,0,0);
    assert(g_teamHudSlots[kTeamHudMax-1].ent==17);
    spectating=false;
    players[local].team=g_dbgLocalTeam=2;
    players[local].hp=74;
    paint(1,74,0);

    // Slot reuse at an identical address must not borrow an earlier UID's name.
    TeamHudResetSurvivorSetCache();
    count=1; botSlot=0;
    replacementUid=501;
    paint(1,74,0);
    assert(g_teamHudLocal.userid==501 && !wcscmp(g_teamHudLocal.name,L"New player"));
    noName=true;
    paint(1,74,0);
    assert(!wcscmp(g_teamHudLocal.name,L"New player"));
    replacementUid=502;
    paint(1,74,0);
    assert(!wcscmp(g_teamHudLocal.name,L"Character"));
    noName=false;

    // Stable snapshots use the existing 50/100/200/250 ms Paint intervals.
    auto interval=[](bool precise, DWORD gap) {
        g_teamHudGatherPaintAt=0;
        TeamHudGather(precise);
        infoReads=0;
        now+=gap-1;
        TeamHudGather(precise);
        assert(!infoReads);
        ++now;
        TeamHudGather(precise);
        assert(infoReads==1);
    };
    interval(false,100);
    assert(lastSlot==1 && maxAge==250);
    suite=true;
    interval(true,50);
    assert(maxAge==100);
    suite=showTeam=false;
    gearRequests=0;
    interval(false,250);
    spectating=showTeam=true;
    interval(true,200);
    assert(!gearRequests);
    // A confirmed idle body is the only spectator gear exception for suites.
    suite=true; count=2; botSlot=2; idleOwner=101;
    players[local].team=g_dbgLocalTeam=1;
    paint(2,61,0);
    assert(gearRequests==1 && lastSlot==2 && maxAge==200);
    assert(g_teamHudSlots[0].userid==102 && g_teamHudSlots[0].idleOwnerUid==101);

    TeamHudResetRuntimeState();
    TeamHudResetSurvivorSetCache();
    assert(!g_teamHudGatherPaintAt && !g_teamHudLocal.present && !TeamHudIdleBody(101));
    assert(!g_modelNameCacheN && !g_teamHudNameCacheN);
    for (const auto& slot : g_teamHudSlots) assert(!slot.present && !slot.sampledPawn);
    preview=true;
    g_teamHudShow=kTeamHudShowAll;
    infoReads=gearRequests=selfEnt=shown=0;
    TeamHudPaintHud();
    assert(shown==kTeamHudCardMax && !gearRequests && !infoReads);
}
'''


def main():
    hud = locate("skeeto_team_hud.cpp").read_text(encoding="utf-8-sig")
    board = locate("skeeto_tab_board.cpp").read_text(encoding="utf-8-sig")
    panel = locate("skeeto_panel_draw.cpp").read_text(encoding="utf-8-sig")

    def function(source, name):
        return block(source, rf"^(?:static )?(?:int|bool|void|const (?:char|wchar_t|PlayerInfo)\*) {name}\([^;\n]*\) \{{")

    lookup = locate("skeeto_model_lookup.cpp").read_text(encoding="utf-8-sig")
    models = lookup[lookup.index("struct ModelNameCacheEntry {"):lookup.index("bool LocalIsSpectating() {")]
    models += function(lookup, "ClientModelName")
    names = hud[hud.index("struct TeamHudNameCacheEntry {"):hud.index("int TeamHudReadHandleIdx(void* e, int off) {")]
    team = ["TeamHudPlayerInfoCacheClear", "TeamHudPlayerInfoCached", "TeamHudResetRuntimeState",
            "TeamHudResetSurvivorSetCache", "TeamHudStrHasI",
            "TeamHudOfficialSet", "TeamHudQuerySurvivorSet", "TeamHudNameSetHint", "TeamHudFaceFromProp",
            "TeamHudFullReady", "TeamHudPropFromName", "TeamHudPropFromModel",
            "TeamHudResolveCharacter", "TeamHudResolveAvatarProp", "TeamHudTabCharacter",
            "TeamHudEntGhostObs", "TeamHudEntPriority", "TeamHudEntQualifies", "TeamHudDedupRecs",
            "TeamHudFillSlot", "TeamHudGather", "TeamHudPaintHud"]
    tab = ["TabRowBefore", "TabRowSort", "TabReadByte", "TabBoardGather"]
    definitions = board[board.index("static constexpr int kTabRowsMax"):board.index("static void TabBoardName(")]
    fixture = "\n".join([HOST, names, models, *(function(hud, name) for name in team), definitions, BOARD_STUBS,
                         *(function(board, name) for name in tab), function(panel, "TabCharTag"), CASES])
    with TemporaryDirectory(prefix="skeeto-tab-roster-") as temp:
        compile_run(fixture, Path(temp))
    print("PASS team and TAB rosters, team transitions, high slots, CSM badges and portrait fallback")


if __name__ == "__main__":
    main()
