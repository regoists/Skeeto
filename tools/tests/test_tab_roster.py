"""Exercise the team HUD and TAB gathers together with synthetic server slots."""

import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run


HOST = r'''
#include "bus/helpers/skeeto_engine_client.h"
#include "shared/skeeto_ui_text.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/team/skeeto_team_roster.h"
#include "platform/skeeto_player_resource.h"
#include <algorithm>
#include <cassert>
#include <cwchar>
#include <cmath>

struct Pawn {
    int team=2, zombieClass=9, hp=100, observer=0, character=0;
    short model=1;
    unsigned char renderFx=0, renderMode=0, life=0, incap=0, hangingTongue=0;
    int pummel=0, carry=0, pounce=0, jockey=0, tongue=0, reviveBy=0, intensity=0;
    float start=0.f, duration=0.f;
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
int infoReads, replacementUid, handleReads, modelReads;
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
int EntReadIntOr(const void* e,int offset,int fallback){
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
char g_lastChapterMap[64]="c5m3_cemetery";
bool spectating, glow;
bool SurvivorGlowWanted(){return glow;}
bool HudCustomHidden(){return false;}
bool IdleSwapHudQuietActive(){return false;}
std::atomic_bool g_hudPostMissionQuiet{};
bool g_worldHudRealism, g_optMateLastLife, g_optMateLowHp;
bool NativeWorldNamesWanted(){return false;}
bool TeamWorldNamesWanted(){return false;}
bool HudSuitesWanted(){return suite;}
bool LocalIsSpectating(){return spectating;}
#define HudWantsDraw(option, page) (showTeam && (page) == 15)
enum { kMenuPageWorldHud = 22, kMenuPageTeamHealth = 15 };
bool HudMenuPage(int){return preview;}
int g_offProgStart=-1, g_offProgDur=-1;
struct TimingReads { int starts[33], durations[33], stamps; };
TimingReads reads{};
int failedOffset=-1;
float stamp;
float EngLastTimeStamp(){++reads.stamps; return stamp;}
bool EntRead(void* pawn,int off,float* out){
    if(off<0) return false;
    const auto index=static_cast<Pawn*>(pawn)-players;
    assert(index>0 && index<=32);
    if(off==g_offProgStart) ++reads.starts[index];
    else if(off==g_offProgDur) ++reads.durations[index];
    if(index==1 && off==failedOffset) return false;
    return EntRead<float>(pawn,off,out);
}
int ClientReadTempHealth(void*,int){return 0;}
int EntReadHandleIndex(void* pawn,int off){
    if(off<0) return 0;
    ++handleReads;
    int idx=0;
    return EntRead(pawn,off,&idx) ? idx : 0;
}
int gearRequests, lastSlot, gearUid;
DWORD maxAge;
void ReadSurvivorGear(void*,int slot,int uid,SurvivorGear&,DWORD age){
    gearUid=uid;
    ++gearRequests;
    lastSlot = slot;
    maxAge = age;
}
bool invalidated[33]{};
void ForgetSurvivorGear(int ent){assert(ent>0 && ent<=32); invalidated[ent]=true;}
void ResetSurvivorGear(){}
void WeaponCapacityReset(){}
#define UiText(key, text) text
bool BotNameCopyForRole(int,const PlayerInfo&,wchar_t*,int){return false;}
bool BotNameCopyDisplay(int,const PlayerInfo&,wchar_t*,int){return false;}
bool g_optHudSteamAvatars=false;
int TabAvatarPlayerAccount(const PlayerInfo&){return 0;}
int g_localUserId;
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{0}, {-1}, {2}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
struct Display {int maxRows=32; bool showSpecialStatus=true;} display;
const Display& TabBoardDisplay(){return display;}
void TabBoardKillsFor(int,int*,int*,int*){}
int TabBoardCreditUid(int uid){return uid;}

std::atomic_bool g_run{true};
#include "hud/team/skeeto_team_card_layout.h"
bool IdleSwapDeferEntityHud(bool){return false;}
bool SkeetoFeaturesOn(){return true;}
bool MenuEnsureSurf(){return true;}
bool SurfGetScreenSize(int* w,int* h){*w=1920; *h=1080; return true;}
void TeamHudEnsureFonts(){}
void HudPlaceAbs(int,int,int,int,int,int,int*,int*){}
int g_teamFont=1, g_hudResolutionScalePct=100;
static TeamCardSettings cards;
const TeamCardSettings& g_teamCards = cards;
int selfEnt, selfHp, shown;
const TeamHudSlot* highlighted;
void TeamHudPaintCard(const TeamHudSlot& s,int slot,int,int,const TeamCardLayout& card,bool selected,bool self){
    if(selected) highlighted=&s;
    assert(card.factor==(self?12000:10000));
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
    ++modelReads;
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
    if(count == 32 && local == 32) assert(infoReads == 32 && gearRequests == 32);
    assert(g_tbSurvN==survivors && g_tbInfN==infected);
    assert(s_teamHudLocal.present==selfCard);
    if(selfCard) assert(s_teamHudLocal.ent==local && s_teamHudLocal.userid==100+local);
    assert((g_tbSurvN>0 && g_tbRows[0].local)==selfRow);
    if(selfRow) assert(g_tbRows[0].ent==local && g_tbRows[0].userid==100+local);
}

void CheckCharacterEvidence(){
    TeamHudResetSurvivorSetCache();
    strcpy_s(g_lastChapterMap,"my_custom_map");
    PlayerInfo human{}, bill{}, zoey{};
    strcpy_s(human.name,"Bill");
    strcpy_s(bill.name,"BiLL");
    strcpy_s(zoey.name,"Zoey");
    bill.pad1[72]=zoey.pad1[72]=1;
    Pawn pawn;
    pawn.model=6;
    pawn.character=2;
    SurvivorIdentity sample[]={{&pawn,1,2,&human},{&pawn,2,4,&bill},{&pawn,3,5,&zoey}};
    assert(TeamHudResolveAvatarProp(&pawn,2,&human)==2);
    ResolveSurvivorCast(sample,2);
    assert(TeamHudResolveAvatarProp(&pawn,2,&human)==2);
    ResolveSurvivorCast(sample,3);
    assert(sample[0].character==7 && sample[1].character==4 && sample[2].character==5);
    assert(TeamHudResolveAvatarProp(&pawn,3,&human)==6);
    strcpy_s(bill.name,"Bill MOD");
    assert(TeamHudResolveAvatarProp(&pawn,3,&bill)==6);
    TeamHudResetSurvivorSetCache();
    assert(TeamHudResolveAvatarProp(&pawn,3,&human)==3);
}

void CheckProgress(){
    count=2;
    g_offProgStart=offsetof(Pawn,start);
    g_offProgDur=offsetof(Pawn,duration);
    g_offReviveOwner=offsetof(Pawn,reviveBy);
    Pawn& target=players[1];
    Pawn& owner=players[2];
    target.reviveBy=2;
    target.start=owner.start=0.f;
    target.duration=4.f;
    owner.duration=8.f;
    PlayerInfo pi{}; pi.userid=101;
    TeamHudSlot slot;
    auto sample=[&](float at,float action,float remain,float revive,int ownerReads,int stamps){
        stamp=at;
        reads={};
        SampleSurvivorStatus(slot,{&target,1,0,&pi},true,SurvivorName::Player);
        assert(slot.actionProgress==action && slot.actionRemain==remain && slot.revive==revive);
        assert(reads.starts[1]==1 && reads.durations[1]==(failedOffset==g_offProgStart ? 0 : 1));
        assert(reads.starts[2]==ownerReads && reads.durations[2]==ownerReads && reads.stamps==stamps);
    };
    sample(2,.5f,2,.5f,0,1);
    sample(-1,0,4,0,0,1);
    // A timed action expires only beyond 120 ms. Revive remains clamped to
    // one even when the owner has a different, still active timer.
    const float limit=target.duration+.12f;
    sample(limit,1,0,1,0,1);
    sample(std::nextafter(limit,5.f),-1,-1,1,0,1);
    target.duration=.2f;
    sample(0,0,.2f,0,0,1);
    target.duration=30.f;
    sample(0,0,30,0,0,1);
    for(float duration:{.19f,30.01f,NAN}){
        target.duration=duration;
        sample(2,-1,-1,.25f,1,1);
    }
    target.duration=4.f;
    target.start=NAN;
    sample(2,-1,-1,.25f,1,2);
    target.start=0.f;
    for(int field:{g_offProgStart,g_offProgDur}){
        failedOffset=field;
        sample(2,-1,-1,.25f,1,1);
    }
    failedOffset=-1;
    owner.duration=target.duration=0.f;
    sample(2,-1,-1,2,1,0);
    target.reviveBy=1;
    sample(2,-1,-1,2,0,0);  // A self-link cannot supply a second clock.

    target.duration=4.f;
    target.reviveBy=0;
    sample(2,.5f,2,-1,0,1);
    target.reviveBy=3;
    sample(2,.5f,2,-1,0,1);

    reads={};
    g_hudPostMissionQuiet=true;
    TeamHudGather(true);
    g_hudPostMissionQuiet=false;
    assert(!reads.starts[1] && !reads.starts[2] && !reads.stamps);
    target.reviveBy=0;
    g_offProgStart=g_offProgDur=-1;
}

void CheckStatus(){
    g_offPummelAttacker=offsetof(Pawn,pummel);g_offCarryAttacker=offsetof(Pawn,carry);
    g_offPounceAttacker=offsetof(Pawn,pounce);g_offJockeyAttacker=offsetof(Pawn,jockey);
    g_offTongueOwner=offsetof(Pawn,tongue);g_offHangingTongue=offsetof(Pawn,hangingTongue);
    g_offReviveOwner=offsetof(Pawn,reviveBy);g_offClientIntensity=offsetof(Pawn,intensity);
    count=3;
    PlayerInfo pi{}; pi.userid=101;
    Pawn& pawn=players[1];
    pawn.pummel=pawn.carry=pawn.pounce=pawn.jockey=pawn.tongue=2;
    pawn.reviveBy=3; pawn.intensity=200;
    TeamHudSlot slot{};
    auto check=[&](int cap,int attacker){
        SampleSurvivorStatus(slot,{&pawn,1,0,&pi},true,SurvivorName::Player);
        assert(slot.cap==cap && slot.capAtk==attacker);
        assert(slot.capAtkUserId==(attacker?102:0));
    };
    check(kTeamCapChargerPummel,2);
    assert(slot.reviveBy==3 && slot.reviveByUserId==103 && slot.revive==2.f && slot.intensity==100);
    pawn.pummel=0; check(kTeamCapCharger,2);
    pawn.carry=0; check(kTeamCapHunter,2);
    pawn.pounce=0; check(kTeamCapJockey,2);
    pawn.jockey=0; check(kTeamCapSmoker,2);
    pawn.tongue=0; pawn.hangingTongue=1; check(kTeamCapSmoker,0);
    pawn.hp=0; pawn.life=1; pawn.incap=1;
    check(kTeamCapSmoker,0); assert(!slot.dead && slot.incap);
    pawn.incap=0;
    check(kTeamCapNone,0); assert(slot.dead && !slot.reviveBy && slot.revive<0 && !slot.intensity);
    g_offHealth=-1;
    check(kTeamCapNone,0); assert(!slot.present && !slot.dead && !slot.sampledPawn);
}

int main(){
    for(int i=16;i<=27;++i){players[i].team=3; players[i].zombieClass=2;}
    Pawn& me=players[local];
    Sample(15,12,true);
    invalidated[local]=false;
    me.team=3;
    me.zombieClass=3;
    Sample(14,13,false,false);
    assert(invalidated[local]);
    me.team=2;
    for(int z=1;z<=8;++z){
        me.zombieClass=z;
        Sample(15,12,true);
        assert(!g_tbRows[0].dead);
    }
    invalidated[local]=false;
    me.life=1; me.hp=0; me.observer=4;
    Sample(15,12,false);
    assert(g_tbRows[0].dead && invalidated[local]);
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
    strcpy_s(g_lastChapterMap,"c12m2_traintunnel");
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
    players[local].team=testPawn.team=1;
    botSlot=2; players[botSlot].hp=61; idleOwner=101;
    classQueries=0;
    paint(2,61,8);
    assert(!classQueries && !g_teamHudLocal.present && g_teamHudSlots[0].ent==2);
    cards.show=kTeamHudShowSelf;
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
    players[local].team=testPawn.team=2;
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
    assert(!wcscmp(g_teamHudLocal.name,TeamHudCharName(g_teamHudLocal.character)));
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
    players[local].team=testPawn.team=1;
    paint(2,61,0);
    assert(gearRequests==1 && lastSlot==2 && gearUid==102 && maxAge==200);
    assert(g_teamHudSlots[0].userid==102 && g_teamHudSlots[0].idleOwnerUid==101);

    TeamHudResetRuntimeState();
    TeamHudResetSurvivorSetCache();
    assert(!g_teamHudGatherPaintAt && !g_teamHudLocal.present && !TeamHudIdleBody(101));
    assert(!g_modelNameCacheN && !g_teamHudNameCacheN);
    for (const auto& slot : g_teamHudSlots) assert(!slot.present && !slot.sampledPawn);
    preview=true;
    cards.show=kTeamHudShowAll;
    infoReads=gearRequests=selfEnt=shown=handleReads=modelReads=0;
    TeamHudPaintHud();
    assert(shown==kTeamHudCardMax && !gearRequests && !infoReads && !handleReads && !modelReads);
    preview=suite=false;
    botSlot=0;count=local=1;replacementUid=0;g_localUserId=101;
    players[local].team=testPawn.team=2;
    spectating=false;
    paint(1,74,0);
    assert(TeamHudRosterFresh());
    now+=300;
    assert(TeamHudRosterFresh());
    ++now;
    assert(!TeamHudRosterFresh());
    CheckCharacterEvidence();
    CheckProgress();
    CheckStatus();

    // Card movement hints and highlights must identify the same survivor.
    // Sweep idle-body positions before, within and after the visible anchors.
    preview=true;
    for (int team : {1, 2}) for (int body=-1; body<=kTeamHudCardMax+1; ++body) {
        testPawn.team=team;
        for (int i=0; i<kTeamHudMax; ++i) {
            s_teamHudSlots[i]={};
            s_teamHudSlots[i].ent=i+2;
            s_teamHudSlots[i].present=i!=3;
            s_teamHudSlots[i].idleOwnerUid=i==body ? g_localUserId : 0;
        }
        const TeamCardPlayers order;
        const bool idle=team==1 && body>=0 && body!=3;
        const auto* self=idle ? &g_teamHudSlots[body] : &g_teamHudLocal;
        assert(&order.At(kTeamHudSelSelf)==self);
        int anchor=0;
        for (const auto& expected : g_teamHudSlots) {
            if (&expected==self) continue;
            cards.selected=anchor;
            highlighted=nullptr;
            selfEnt=shown=0;
            TeamHudPaintHud();
            assert(highlighted==&expected && highlighted==&order.At(anchor));
            if (++anchor==kTeamHudCardMax) break;
        }
        assert(anchor==kTeamHudCardMax);
    }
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
    identity = locate("skeeto_survivor_identity.cpp").read_text(encoding="utf-8-sig")
    roster = locate("skeeto_team_roster.cpp").read_text(encoding="utf-8-sig")
    team = [identity[identity.index("namespace {"):], roster[roster.index("// Gather and reset"):],
            block(hud, r"^TeamCardPlayers::TeamCardPlayers\("), function(hud, "TeamHudPaintHud")]
    tab = ["TabRowBefore", "TabRowSort", "TabReadByte", "TabBoardGather"]
    definitions = board[board.index("static constexpr int kTabRowsMax"):board.index("static void TabBoardName(")]
    fixture = "\n".join([HOST, models, *team, definitions, BOARD_STUBS,
                         *(function(board, name) for name in tab), function(panel, "TabCharTag"), CASES])
    with TemporaryDirectory(prefix="skeeto-tab-roster-") as temp:
        compile_run(fixture, Path(temp))
    print("PASS team and TAB rosters, team transitions, high slots, CSM badges and portrait fallback")


if __name__ == "__main__":
    main()
