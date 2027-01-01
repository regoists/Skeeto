"""Exercise the team HUD and TAB gathers together with synthetic server slots."""

import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run


HOST = r'''
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_memread.h"
#include "hud/team/skeeto_team_roster.h"
#include "platform/skeeto_player_resource.h"
#include <cassert>
#include <cwchar>

struct Pawn {
    int team=2, zombieClass=9, hp=100, observer=0, character=0;
    short model=1;
    unsigned char renderFx=0, renderMode=0, life=0, incap=0;
};
Pawn players[33];
int local=15, count=27;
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
bool EngPlayerInfo(int i, PlayerInfo* out){
    if(i>count) return false;
    out->userid=100+i;
    strcpy_s(out->name, "Human");
    return true;
}
const char* EntNetClassName(int){return "CTerrorPlayer";}
bool ClientUxIsPlayerPawnClass(const char*){return true;}
int HudReadEntityIntOr(void* e,int offset,int fallback){
    int value;
    return EntRead(e,offset,&value) ? value : fallback;
}
int TabPrIdleOwner(int,int,PlayerInfo*,bool){return 0;}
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
bool IdleSwapHudQuietActive(){return false;}
bool g_hudPostMissionQuiet, g_worldHudRealism, g_optMateLastLife, g_optMateLowHp;
bool NativeWorldNamesWanted(){return false;}
bool TeamWorldNamesWanted(){return false;}
bool HudSuitesWanted(){return false;}
bool TeamHudLocalIsSpectating(){return spectating;}
#define HudWantsDraw(...) true
bool HudMenuPage(int){return false;}
DWORD g_teamHudGatherPaintAt=0;
void TeamHudSampleHealthBuffer(TeamHudSlot& s,void*){s.maxHp=100;}
int TeamHudReadHandleIdx(void*,int){return 0;}
bool TeamHudReadBool(void*,int){return false;}
float TeamHudReadProgressFrac(void*,float* =nullptr){return -1.f;}
void TeamHudReadWepsCached(void*,int,TeamHudSlot*,DWORD){}
void TeamHudApplyName(TeamHudSlot& s,int,int,bool,const PlayerInfo* pi){s.userid=pi->userid;}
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

ModelNameCacheEntry g_modelNameCache[32]{};
int g_modelNameCacheN=0;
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
    TeamHudGather(false);
    TabBoardGather();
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
}
'''


def main():
    hud = locate("skeeto_team_hud.cpp").read_text(encoding="utf-8-sig")
    board = locate("skeeto_tab_board.cpp").read_text(encoding="utf-8-sig")
    panel = locate("skeeto_panel_draw.cpp").read_text(encoding="utf-8-sig")

    def function(source, name):
        return block(source, rf"^(?:static )?(?:int|bool|void|const (?:char|wchar_t|PlayerInfo)\*) {name}\([^;\n]*\) \{{")

    team = ["TeamHudPlayerInfoCacheClear", "TeamHudPlayerInfoCached", "TeamHudStrHasI",
            "TeamHudOfficialSet", "TeamHudQuerySurvivorSet", "TeamHudNameSetHint", "TeamHudFaceFromProp",
            "TeamHudFullReady", "TeamHudModelNameInner", "TeamHudPropFromName", "TeamHudPropFromModel",
            "TeamHudResolveCharacter", "TeamHudResolveAvatarProp", "TeamHudTabCharacter",
            "TeamHudEntGhostObs", "TeamHudEntPriority", "TeamHudEntQualifies", "TeamHudDedupRecs",
            "TeamHudFillSlot", "TeamHudGather"]
    tab = ["TabRowBefore", "TabRowSort", "TabReadByte", "TabBoardGather"]
    definitions = board[board.index("static constexpr int kTabRowsMax"):board.index("static void TabBoardName(")]
    fixture = "\n".join([HOST, *(function(hud, name) for name in team), definitions, BOARD_STUBS,
                         *(function(board, name) for name in tab), function(panel, "TabCharTag"), CASES])
    with TemporaryDirectory(prefix="skeeto-tab-roster-") as temp:
        compile_run(fixture, Path(temp))
    print("PASS team and TAB rosters, team transitions, high slots, CSM badges and portrait fallback")


if __name__ == "__main__":
    main()
