"""Record every Surface call the HUD suites make and compare it with a golden.

The production suite sources and the production suite settings are compiled
against a recording Surface, a fixed clock and scripted game data. Each
suite/resolution cell hashes the ordered stream of draw calls, data reads,
font and texture requests across many player, feed and menu states.

  python tools/tests/test_hud_suite_draws.py             compare with the golden
  python tools/tests/test_hud_suite_draws.py --progress-only
        check suite registration and interaction progress without the golden replay
  python tools/tests/test_hud_suite_draws.py --update    accept an intended visual change
  python tools/tests/test_hud_suite_draws.py --capture DIR
        also write the full streams and baked atlas hashes, for a local
        before/after diff. Atlas pixels depend on installed fonts and GDI+, so
        they are compared between two captures, not against the golden.
"""
import _fixture_paths
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import CORE
from test_support.harness import CPP17, compile_cpp, embed_rc, run_fixture, write_cpp

GOLDEN = Path(__file__).resolve().parent / "data" / "hud_suite_draws.txt"
SETTINGS = "settings/skeeto_hud_gate_settings.cpp"


def suite_sources():
    """Every suite translation unit; a new suite directory is picked up as is."""
    return sorted(p.relative_to(CORE).as_posix() for p in (CORE / "hud/suites").rglob("*.cpp"))


PRELUDE = r"""
#define NOMINMAX
#include <atomic>
#include <Windows.h>
#include "platform/skeeto_gdiplus_session.cpp"
#include <cstdint>
#include <cassert>
#include "shared/skeeto_animation_clock.h"
static DWORD g_clock=100000;
static std::uint32_t FakeAnimationMs() { return g_clock; }
static void FakeLocalTime(SYSTEMTIME* t) { *t={}; t->wHour=23; t->wMinute=7; t->wSecond=5; }
#define SkeetoAnimationMs FakeAnimationMs
#define GetLocalTime FakeLocalTime
"""

FIXTURE = r"""
#include <cstdio>
#include <string>
#include <vector>

#include "shared/skeeto_ui_text.cpp"

// ---- recording ------------------------------------------------------------
static size_t g_uploads;
static std::string g_capture;
static std::vector<std::string> g_atlasLines;
static unsigned long long g_hash;
static FILE* g_full=nullptr;
static void Feed64(const char* p,size_t n) {
    for (size_t i=0;i<n;++i) g_hash=(g_hash^(unsigned char)p[i])*1099511628211ull;
}
static void Rec(const char* format,...) {
    if (SKEETO_PROGRESS_ONLY) return;
    char line[512];
    va_list args;
    va_start(args,format);
    int n=vsnprintf(line,sizeof(line)-1,format,args);
    va_end(args);
    if (n<0 || n>(int)sizeof(line)-2) n=(int)sizeof(line)-2;
    line[n++]='\n';
    Feed64(line,n);
    if (g_full) fwrite(line,1,n,g_full);
}
static unsigned HashW(const wchar_t* s) {
    unsigned h=2166136261u;
    for (;s && *s;++s) h=(h^*s)*16777619u;
    return h;
}

// ---- host state the suites read --------------------------------------------
std::atomic_bool g_hudPostMissionQuiet{};
int g_hudResolutionScalePct=100, g_hudResolutionScaleRawPct=100;
bool SkeetoSettingsRegister(const SkeetoSettingsModule&) { return true; }
static bool preview, quiet, observer, fail, sight=true;
static int width=1920, height=1080, active=5, epoch, surfaceTag;
int g_offActiveWeapon=8, g_localUserId=11;
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{0}, {0}, {2}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
// Stands in for the gather owner: the fixture writes its storage, consumers see the const views.
static TeamHudSlot s_teamHudLocal{}, s_teamHudSlots[kTeamHudMax]{};
const TeamHudSlot& g_teamHudLocal = s_teamHudLocal;
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax] = s_teamHudSlots;
#define g_teamHudLocal s_teamHudLocal
#define g_teamHudSlots s_teamHudSlots
char g_lastChapterMap[64]="streets";
static int clipValue=150, reserveValue=9999, capValue=0, faceId=-1, portraitId=97;
static float speed=218;
static int phase=1;
static bool phaseKnown=true;
static int kills[5]={125,0,4,120000,10000};
static HudInfectedCounts infected{12,4,0};
static int chapter=2, chapterTotal=5;
static const wchar_t* title=L"An unusually long custom campaign chapter title";
static DWORD roundMs=12345678;
static int feedCount=4, feedKind=kKfVicHunter;
static DWORD feedAge=0;
static bool feedHeadshot=true, feedLocal=true, feedInfected=true;
static int scriptedWeapon=TW_M16;
static int mapX, mapY, mapSize;
static bool paired;

std::atomic_bool g_ready{false}, g_run{true};
std::atomic<DWORD> g_paintTid{0};
void* RegisterEngineCommand(const char*,void*,const char*) { return nullptr; }
const char* CmdArg(const int*,int) { return ""; }
void EngClientCmd(const char*) { assert(false); }
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
bool FsReadGAME(const char*,char**,int*,unsigned int) { return false; }
bool WeaponDualPistols(int index) { Rec("dual %d %d",index,int(paired)); return paired; }
int CvarGetIntRange(const char* name,int,int,int value) { Rec("cvar %s",name); return value; }
int SurfHudMat(const char* name) {
    assert(strcmp(name,"skeeto/hud/tactical"));
    Rec("material %s",name);
    return -1;
}
bool SurfHudMatSize(int,int*,int*) { return false; }

bool XhairSuiteActive() { return sight; }
bool HudLayoutSubPage() { return preview; }
bool IdleSwapHudQuietActive() { return quiet; }
bool LocalIsSpectating() { return observer; }
int EngLocal() { return 1; }
VoiceSpeakers VoiceHudSpeakers() { return {}; }
int EngPlayerForUserID(int) { return 0; }
bool EngPlayerInfo(int,PlayerInfo*) { return false; }
void* EntGet(int) { return &g_teamHudLocal; }
bool MenuEnsureSurf() { return true; }
bool SurfUiFontsHeld() { return false; }
int SurfUiFontEpoch() { return epoch; }
void* g_surf=&surfaceTag;
void Log(const char*, ...) {}
static int creates, textureW, textureH;
static int progressCalls=-1, progressX, progressY, progressBottom;
static int __fastcall FakeCreate(void*,void*,bool procedural) { Rec("create %d",int(procedural)); return ++creates; }
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&FakeCreate),g_surf};
}
void SurfSetTextureRGBA(int id,const unsigned char* rgba,int w,int h,int filter) {
    textureW=w; textureH=h;
    Rec("upload %d %d %d %d",id,w,h,filter);
    ++g_uploads;
    // Pixel hashes belong to --capture only. The golden records Surface calls.
    if (g_capture.empty()) return;
    unsigned long long hash=1469598103934665603ull;
    for (size_t i=0;i<size_t(w)*h*4;++i) hash=(hash^rgba[i])*1099511628211ull;
    char line[160];
    sprintf_s(line,"atlas suite=%d screen=%dx%d size=%dx%d rgba=%016llx",int(s_suites.active),width,height,w,h,hash);
    g_atlasLines.push_back(line);
}
bool SurfTryTextureSize(int,int* w,int* h) { *w=textureW; *h=textureH; return true; }
bool skeeto_nav::MinimapBounds(int& x,int& y,int& size) { x=mapX; y=mapY; size=mapSize; return mapSize>0; }
bool SurfGetScreenSize(int* w,int* h) { *w=width; *h=height; return true; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& f,int px,int weight,int flags,const char* face) {
    f.linePx=px>12 ? px : 12;
    Rec("font %d %d %d %d",px,weight,flags,int(face!=nullptr));
    return f.handle=f.linePx*1000+weight/100+(flags&1)*10;
}
int SurfTextWFont(unsigned long f,const wchar_t* s) { Rec("measure %lu %08x",f,HashW(s)); return int(f/1000*wcslen(s)*3/5); }
void SurfTextAt(unsigned long f,int x,int y,COLORREF color,const wchar_t* s) { Rec("text %lu %d %d %06lx %08x",f,x,y,color,HashW(s)); }
void SurfColor(int r,int g,int b,int a) { Rec("color %d %d %d %d",r,g,b,a); }
void SurfFill(int x,int y,int r,int b) { Rec("fill %d %d %d %d",x,y,r,b); }
void SurfDrawTextured(int x,int y,int r,int b,int id) { Rec("tex %d %d %d %d %d",x,y,r,b,id); }
bool SurfDrawTexturedUv(int x,int y,int r,int b,int id,float u,float v,float s,float t) {
    if (progressCalls>=0) {
        if (!progressCalls++) { progressX=x; progressY=y; progressBottom=b; }
        assert(x<r && y<b && u>=0 && u<=1 && s>=0 && s<=1 && v>=0 && t<=1 && t>v);
    }
    Rec("uv %d %d %d %d %d %.9g %.9g %.9g %.9g",x,y,r,b,id,u,v,s,t);
    return !fail;
}
int TeamHudBindPlayerFace(uint32_t account,int character,bool incap) {
    Rec("face %u %d %d",account,character,int(incap));
    return faceId<0 ? -1 : faceId+character;
}
const wchar_t* TeamHudCharName(int c) { return c&1 ? L"Rochelle" : L"Nick"; }
const wchar_t* TeamHudWepLabel(int kind) { return kind==TW_M16 ? L"Assault Rifle M16" : L"Equipment"; }
bool TeamHudTryDrawWepIconLetterbox(int x,int y,int w,int h,int kind,const char* melee) {
    Rec("icon %d %d %d %d %d %s",x,y,w,h,kind,melee ? melee : "-");
    return kind!=TW_Bile;
}
int EntReadHandleIndex(void*,int offset) { Rec("handle %d",offset); return active; }
int WepClipCapResolve(int id,int kind) { Rec("cap %d %d",id,kind); return capValue ? capValue : id==5 && kind==TW_M16 ? 80 : id==6 && kind==TW_Pistol ? 25 : 0; }
void ReadWeaponAmmo(void*,int id,int kind,int* clip,int* reserve) {
    Rec("ammo %d %d %d",id,kind,int(reserve!=nullptr));
    *clip=clipValue;
    if (reserve) *reserve=reserveValue;
}
float LocalHorizSpeed() { return speed; }
void MemoryHudCompact(wchar_t (&out)[96]) { Rec("memory"); wcscpy_s(out,L"DC  123/512    AV  320 MB"); }
void NetGraphHudCompact(wchar_t (&out)[96]) { Rec("net"); wcscpy_s(out,L"FPS  150    PING  40 ms"); }
bool DirectorTempoRead(int* out) { Rec("tempo"); *out=phase; return phaseKnown; }
int KillFeedBindVictimPortrait(int kind) { Rec("portrait %d",kind); return kind==kKfVicWitch ? -1 : portraitId; }
int ElimCountAt(int i) { Rec("elim %d",i); return kills[i]; }
void MapHudStem(const char* map,char* out,int size) { Rec("stem %s %d",map,size); strcpy_s(out,size,map); }
bool MapHudChapterCounts(const char*,int* a,int* b) { Rec("chapters"); *a=chapter; *b=chapterTotal; return true; }
void MapHudCopyDisplayNames(const char*,wchar_t*,int,wchar_t* chapterName,int size) { Rec("names"); wcsncpy_s(chapterName,size,title,_TRUNCATE); }
void KillFeedCopyUtf8(wchar_t* out,int size,const char* text) { Rec("utf8"); swprintf_s(out,size,L"%hs",text); }
DWORD RoundElapsedMs() { return roundMs; }
HudInfectedCounts SiPresenceHudCounts() { Rec("counts"); return infected; }
bool KillFeedRecent(int i,DWORD now,KillFeedEntry& row) {
    Rec("feed %d %lu",i,now);
    if (i>=feedCount) return false;
    row={i&1 ? L"A very long attacker name" : L"\x4e00\x4f4d\x540d\x5b57\x975e\x5e38\x957f\x7684\x73a9\x5bb6",
         i&1 ? L"Very long victim name" : L"HUNTER",feedAge+i*200,i==2 ? TW_None : scriptedWeapon,
         feedLocal && !i,feedHeadshot && !(i&1),feedInfected && i!=3,feedKind};
    return true;
}

// ---- scenarios --------------------------------------------------------------
static void Step(const char* label) {
    g_clock+=16;
    Rec("== %s",label);
    const bool begun=SKEETO_SUITE_BEGIN();
    Rec("begin %d",int(begun));
    const auto* who=begun ? SKEETO_SUITE_PAINT() : nullptr;
    if (!strcmp(label,"base")) assert(who==&g_teamHudLocal);
    if (!strcmp(label,"idle bot")) assert(who==&g_teamHudSlots[1]);
    if (!strcmp(label,"death camera")) assert(!who);
    // A missing atlas must never become an accepted blank golden stream.
    if (!strcmp(label,"base") || !strcmp(label,"idle bot") || !strcmp(label,"switch")) {
        assert(begun && SKEETO_SUITE_STOCK() && SKEETO_SUITE_WEAPON());
    } else if (!strcmp(label,"death camera")) {
        assert(begun && SKEETO_SUITE_STOCK() && !SKEETO_SUITE_WEAPON());
    } else if (!strcmp(label,"idle without bot") || !strcmp(label,"off") || !strcmp(label,"hidden")) {
        assert(!begun && !SKEETO_SUITE_STOCK() && !SKEETO_SUITE_WEAPON());
    }
    Rec("replacing %d weapon %d feed %d wanted %d",int(SKEETO_SUITE_STOCK()),int(SKEETO_SUITE_WEAPON()),
        int(SKEETO_SUITE_FEED()),int(SKEETO_SUITE_WANTED()));
}

static void Player(TeamHudSlot& s,int i) {
    s={};
    s.present=s.gear.nadeValid=true; s.ent=1; s.sampledPawn=EntGet(1); s.character=i&7;
    s.maxHp=100; s.hp=91; s.tempHp=8; s.revive=-1; s.userid=20+i; s.steamAccount=100+i;
    s.gear.wep=TW_M16; s.gear.priWepIdx=5; s.gear.side=TW_Pistol; s.gear.sideWepIdx=6;
    s.gear.nade=TW_Bile; s.gear.nadeIdx=7; s.gear.kit=TW_Kit; s.gear.kitIdx=8; s.gear.pills=TW_Pills; s.gear.pillsIdx=9;
    s.gear.ammo=360; s.intensity=(i*29)%101;
    swprintf_s(s.name,L"Long survivor name %d",i);
}

static void Reset() {
    s_suites.active=HudSuite::Off;
    s_visibility.hideCustom=s_visibility.pauseSampling=g_hudPostMissionQuiet=preview=quiet=observer=fail=false;
    sight=true; g_uiEnglish=false;
    testPawn.team=2; testPawn.lifeState=0; g_offActiveWeapon=8; active=5;
    clipValue=150; reserveValue=9999; capValue=0; faceId=-1; portraitId=97; speed=218;
    phase=1; phaseKnown=true; infected={12,4,0}; chapter=2; chapterTotal=5; roundMs=12345678;
    title=L"An unusually long custom campaign chapter title";
    feedCount=4; feedKind=kKfVicHunter; feedAge=0; feedHeadshot=feedLocal=feedInfected=true; scriptedWeapon=TW_M16;
    mapX=mapY=mapSize=0;
    kills[0]=125; kills[1]=0; kills[2]=4; kills[3]=120000; kills[4]=10000;
    Player(g_teamHudLocal,0);
    for (auto& s : g_teamHudSlots) s={};
    for (int i=0;i<3;++i) Player(g_teamHudSlots[i],i+1);
    SKEETO_SUITE_RESET();
}

static void Defaults(HudSuite suite) {
    s_suites.profiles[int(suite)].mask=SKEETO_PARTS_DEFAULT;
    s_suites.profiles[int(suite)].siCount=true;
    s_suites.profiles[int(suite)].mission=true;
}

static void States(HudSuite suite) {
    TeamHudSlot& me=g_teamHudLocal;
    Reset(); Defaults(suite); s_suites.active=suite;
    Step("base");
    if (suite==HudSuite::Mw4 || suite==HudSuite::Bf6) {
        // The two 480-high designs keep their roster and loadout when
        // every optional instrument is off. Replay an interrupted switch.
        s_suites.profiles[int(suite)].mask=0;
        s_suites.profiles[int(suite)].siCount=s_suites.profiles[int(suite)].mission=false;
        me.gear.clip=clipValue=50; me.gear.sideClip=15; reserveValue=360;
        Step("roster and gear");
        active=6; clipValue=14; Step("sidearm");
        g_clock+=44; Step("half selected");
        active=8; Step("interrupt with kit");
        g_clock+=140; Step("kit selected");
        paired=true; active=6; clipValue=30; Step("dual pistols");
        paired=false; me.gear.wep=TW_None; me.gear.priWepIdx=0; me.gear.clip=15; clipValue=15;
        Step("pistol without primary");
        active=5; clipValue=150; reserveValue=9999;
        Player(me,0); Defaults(suite);
    }
    for (active=5;active<=10;++active) Step("slot");
    active=0; Step("no active weapon"); active=5;
    // Magazine, reserve, speed and the empty pulse.
    for (int clip : {-1,0,1,6,13,26,50,80,150,1000}) {
        clipValue=clip; capValue=50; Step("clip"); g_clock+=113;
    }
    capValue=1000; clipValue=1000; reserveValue=-1; speed=320; Step("reserve fallback");
    capValue=12; clipValue=3; reserveValue=0; speed=0; active=6; Step("pistol");
    capValue=0; clipValue=150; reserveValue=9999; speed=218; active=5;
    faceId=40; Step("faces"); faceId=-1;
    g_uiEnglish=true; Step("english"); g_uiEnglish=false;
    // Survivor conditions, own and teammate.
    for (int hp : {1,24,25,39,100,150,999,10000}) { me.hp=hp; me.maxHp=hp>100 ? hp : 100; Step("hp"); }
    Player(me,0);
    me.incap=true; me.hp=240; Step("incap"); g_clock+=200; Step("incap later");
    me.incap=false; me.hanging=true; Step("hanging"); me.hanging=false;
    me.cap=2; Step("pinned"); me.cap=0;
    me.third=true; me.hp=30; Step("third"); me.third=false;
    me.revive=.5f; Step("revive"); me.revive=-1;
    me.tempHp=0; me.gear.nade=me.gear.kit=me.gear.pills=TW_None; Step("empty gear");
    me.gear.side=TW_Melee; strcpy_s(me.gear.melee,"katana"); active=6; Step("melee"); active=5;
    Player(me,0);
    // Damage trail over time.
    me.hp=100; me.tempHp=0; Step("trail full"); me.hp=65; me.tempHp=10; Step("trail hit");
    g_clock+=200; Step("trail fading"); g_clock+=300; Step("trail gone");
    me.userid=99; me.hp=30; Step("trail new player"); Player(me,0);
    for (int count : {0,1,4,5,7,8}) {
        for (auto& s : g_teamHudSlots) s={};
        for (int i=0;i<count;++i) Player(g_teamHudSlots[i],i+1);
        Step("squad size");
    }
    g_teamHudSlots[0].dead=true; g_teamHudSlots[0].hp=0;
    g_teamHudSlots[1].incap=true; g_teamHudSlots[2].hanging=true; g_teamHudSlots[3].cap=1;
    g_teamHudSlots[4].third=true; g_teamHudSlots[4].hp=20; g_teamHudSlots[5].revive=.25f;
    g_teamHudSlots[6].hp=1200; g_teamHudSlots[6].maxHp=1500; g_teamHudSlots[7].gear.nade=TW_None;
    Step("squad conditions");
    faceId=60; Step("squad faces"); faceId=-1;
    // Components.
    const int all=SKEETO_PARTS_DEFAULT | (1<<SKEETO_PART_SELF_ONLY);
    for (int part=0;part<=SKEETO_PART_SELF_ONLY;++part) {
        s_suites.profiles[int(suite)].mask=1<<part; Step("only part");
        s_suites.profiles[int(suite)].mask=all & ~(1<<part) & ~(1<<SKEETO_PART_SELF_ONLY); Step("all but part");
    }
    s_suites.profiles[int(suite)].mask=0; Step("no parts");
    s_suites.profiles[int(suite)].mask=all; Step("self only");
    Defaults(suite);
    for (int si=0;si<2;++si) for (int mission=0;mission<2;++mission) for (int killsOn=0;killsOn<2;++killsOn) {
        s_suites.profiles[int(suite)].siCount=si; s_suites.profiles[int(suite)].mission=mission;
        s_suites.profiles[int(suite)].mask=killsOn ? SKEETO_PARTS_DEFAULT : SKEETO_PARTS_DEFAULT & ~1;
        Step("si mission kills");
    }
    Defaults(suite);
    // Mission, counters and director.
    for (int p=0;p<4;++p) { phase=p; Step("tempo"); }
    phaseKnown=false; Step("tempo unknown"); phaseKnown=true;
    for (int n : {0,1,4,5,120}) { infected={n,n,n}; Step("counts"); }
    infected={12,4,0};
    SKEETO_SUITE_RESET(); chapter=0; title=L"Short"; roundMs=65000; Step("chapterless");
    SKEETO_SUITE_RESET(); chapter=120; chapterTotal=0; title=L""; Step("totalless empty title");
    SKEETO_SUITE_RESET(); chapter=18; chapterTotal=20;
    title=L"Workshop campaign with an extraordinarily long chapter title that must page across several lines of the header \xd83d\xde00 and keep going until it cannot fit";
    Step("paged title"); g_clock+=4000; Step("paged title next"); g_clock+=4000; Step("paged title third");
    SKEETO_SUITE_RESET(); chapter=2; chapterTotal=5; title=L"Dead Center"; Step("after map change");
    // Feed and announcement.
    for (DWORD age : {0u,45u,90u,180u,740u,1080u,1200u,1249u,1250u,4800u,4999u}) { feedAge=age; Step("feed age"); }
    feedAge=300;
    for (int kind : {int(kKfVicHunter),int(kKfVicWitch),int(kKfVicTank)}) { feedKind=kind; Step("victim"); }
    feedKind=kKfVicHunter; feedHeadshot=false; Step("body kill");
    feedInfected=false; Step("friendly"); feedInfected=true;
    feedLocal=false; Step("remote"); feedLocal=true;
    scriptedWeapon=TW_None; Step("no weapon icon"); scriptedWeapon=TW_M16;
    portraitId=-1; Step("no portrait"); portraitId=97;
    for (int n : {0,1,2}) { feedCount=n; Step("feed count"); }
    feedCount=4;
    // Minimap reservations.
    const int maps[][3]={{8,10,180},{8,10,420},{-1,20,420},{-1,8,150},{width/2-90,4,180},{8,height/2,200}};
    for (const auto& m : maps) {
        mapX=m[0]<0 ? width-m[2]-20 : m[0]; mapY=m[1]; mapSize=m[2];
        for (auto& s : g_teamHudSlots) s={};
        for (int i=0;i<3;++i) Player(g_teamHudSlots[i],i+1);
        Step("minimap small squad");
        for (int i=0;i<8;++i) Player(g_teamHudSlots[i],i+1);
        Step("minimap large squad");
    }
    mapSize=0;
    // Death camera, idle and gates.
    testPawn.lifeState=2; observer=true; me.present=me.gear.nadeValid=false; me.sampledPawn=nullptr; Step("death camera");
    testPawn.lifeState=0; observer=false; Player(me,0);
    me.dead=true; Step("dead local slot"); me.dead=false;
    testPawn.team=1; Step("idle without bot");
    g_teamHudSlots[1].idleOwnerUid=g_localUserId; Step("idle bot");
    s_suites.profiles[int(suite)].mask=all; Step("idle self only"); Defaults(suite);
    testPawn.team=3; Step("infected team"); testPawn.team=2;
    s_visibility.hideCustom=true; Step("hidden"); s_visibility.hideCustom=false;
    preview=true; Step("layout preview"); preview=false;
    quiet=true; Step("idle swap quiet"); quiet=false;
    g_hudPostMissionQuiet=true; Step("post mission"); g_hudPostMissionQuiet=false;
    me.sampledPawn=nullptr; Step("stale pawn"); me.sampledPawn=EntGet(1);
    g_offActiveWeapon=-1; Step("no offset"); g_offActiveWeapon=8;
    Step("recovered");
    SKEETO_SUITE_RESET(); Rec("after reset %d %d",int(SKEETO_SUITE_STOCK()),int(SKEETO_SUITE_WEAPON()));
    // Crosshair ownership and texture reuse.
    sight=false; Step("no suite sight"); sight=true;
    s_suites.profiles[int(suite)].mask=SKEETO_PARTS_DEFAULT & ~(1<<SKEETO_PART_RETICLE); Step("reticle off");
    Defaults(suite); Step("reticle on");
    // Upload failure holds off until the font epoch changes; surface changes rebuild ids.
    fail=true; Step("blit fails"); Step("held"); fail=false; Step("still held");
    ++epoch; Step("new epoch");
    g_surf=&epoch; Step("new surface"); g_surf=&surfaceTag; Step("old surface");
}

static const HudSuite kSuites[]={HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi,
    HudSuite::Vesper,HudSuite::Soda,HudSuite::Relay,HudSuite::Regalia,HudSuite::Rush,HudSuite::Bloom,
    HudSuite::Mw4,HudSuite::Bf6};
static const char* kNames[]={"signal","dead_print","orbit","koi","vesper","soda","relay","regalia",
    "rush","bloom","mw4","bf6"};
static_assert(_countof(kSuites)==_countof(kNames) && _countof(kSuites)+1==int(HudSuite::Count));

int survivor_mark_art::StackClearance() { return 55; }
int g_optInteractHudAlign=4, g_interactHudOffX=41, g_interactHudOffY=76, g_interactHudScale=100, g_interactHudFont=14;
bool g_optInteractHudAbs=true;
int HudScalePx(int base,int scale) { return (base*scale+50)/100; }
void HudFinalizePos(bool*,int* ox,int* oy,int,int,int,int,int,int* x,int* y) { *x=*ox; *y=*oy; }

// Actual baked art on the recording Surface. Check geometry, focus and cache
// lifetimes without baking any machine-specific GDI+ pixels into the golden.
static void ProgressDraws() {
    using namespace interaction_hud;
    Reset();
    const int ids=creates;
    assert(!DrawPersonal(HudSuite::Off,true,1500,1024,.5f,1,L"HEALING"));
    for (auto suite : kSuites) {
        s_suites.active=suite;
        const auto before=g_uploads;
        assert(DrawPersonal(suite,true,1500,1024,0.f,30.f,L"HEALING"));
        const auto* personal=ProgressSheet(suite,false,1.f);
        const auto* world=ProgressSheet(suite,true,1.f);
        assert(personal && world && personal->art==world->art && personal->id!=world->id);
        assert(g_uploads==before+2);
        for (float fraction:{0.f,.01f,.25f,.5f,.95f,1.f}) {
            const float seconds=(1.f-fraction)*30;
            g_clock+=53;
            progressCalls=0;
            assert(DrawPersonal(suite,true,1500,1024,fraction,seconds,L"HEALING"));
            assert(progressCalls>=4 && progressY==629 && progressX==(1500-personal->art->local.w)/2);
            OverheadBatch batch(suite,1500,1024);
            int previousTop=690;
            for (float scale:{.5f,.75f,.875f,1.f,1.125f,1.25f}) {
                progressCalls=0;
                assert(batch.draw(750,689,{scale},fraction,seconds,0));
                assert(progressCalls>=4 && progressBottom<=previousTop);
                previousTop=progressY;
            }
        }
        progressCalls=0;
        assert(DrawPersonal(suite,false,1500,1024,.5f,1.5f,L"HEALING") && progressX==41 && progressY==76);
        assert(g_uploads==before+2); // no per-frame or per-teammate uploads
        fail=true;
        assert(!DrawPersonal(suite,true,1500,1024,.5f,1.5f,L"HEALING"));
        fail=false;
        for (int scale:{50,65,125,200,225,400}) {
            g_interactHudScale=scale;
            assert(DrawPersonal(suite,false,3840,2160,.5f,1.5f,L"HEALING"));
        }
        g_interactHudScale=100;
    }
    assert(creates==ids+4); // three local sizes and one overhead atlas, reused by all suites
    const auto before=g_uploads;
    ++epoch;
    assert(ProgressSheet(s_suites.active,true,1.f) && g_uploads==before+1);
    assert(creates==ids+4);
    g_surf=&epoch;
    assert(ProgressSheet(s_suites.active,true,1.f) && creates==ids+5);
    fprintf(stderr,"interaction progress: %zu suites, local and world layers, scales and cache reuse OK\n",_countof(kSuites));
}

int main(int argc,char** argv) {
    // Independent of the registration list: a swapped layout can draw but
    // would attribute failures to another suite and change saved identities.
    assert(!hud_suite::FindSuite(HudSuite::Off) && !hud_suite::FindSuite(HudSuite::Count));
    for (int i=0;i<int(_countof(kSuites));++i) {
        const auto* suite=hud_suite::FindSuite(kSuites[i]);
        assert(int(kSuites[i])==i+1 && suite && suite->id==kSuites[i]);
    }
    if (argc>2) g_capture=argv[2];
    GdiPlusInit();
    if (!GdiPlusReady()) return 2;
    const int sizes[][2]={{640,480},{800,600},{1024,768},{1280,720},{1366,768},{1600,900},
        {1920,1080},{1920,1200},{2560,1080},{2560,1440},{3440,1440},{3840,2160}};
    auto cell=[&](const std::string& name,auto&& run) {
        g_hash=1469598103934665603ull;
        if (!g_capture.empty()) fopen_s(&g_full,(g_capture+"/"+name+".log").c_str(),"wb");
        run();
        if (g_full) { fclose(g_full); g_full=nullptr; }
        printf("%s %016llx\n",name.c_str(),g_hash);
    };
    // Keep the first four suites on their original animation timeline. The
    // second switch pass also crosses between legacy and new suites.
    auto series=[&](int first,int end,const char* switchCell) {
        for (int i=first;i<end;++i) for (const auto& size : sizes) {
            width=size[0]; height=size[1];
            cell(std::string(kNames[i])+"_"+std::to_string(width)+"x"+std::to_string(height),[&]{ States(kSuites[i]); });
        }
        // Every baked size the clamp allows, including both texture widths.
        for (int i=first;i<end;++i) cell(std::string(kNames[i])+"_scales",[&]{
            for (int step=14;step<=92;++step) {
                const float scale=step*.025f;
                width=int(1500*scale+.5f); height=int(1024*scale+.5f);
                Reset(); Defaults(kSuites[i]); s_suites.active=kSuites[i];
                ++epoch; Step("scale");
            }
        });
        // Live switching between suites without a map change.
        cell(switchCell,[&]{
            width=1920; height=1080;
            Reset();
            for (int round=0;round<3;++round) for (int i=0;i<end;++i) {
                const auto suite=kSuites[i];
                Defaults(suite); s_suites.active=suite;
                Rec("before begin %d %d",int(SKEETO_SUITE_STOCK()),int(SKEETO_SUITE_WEAPON()));
                Step("switch");
                feedAge+=70; Step("switch again");
            }
            s_suites.active=HudSuite::Off; Step("off");
        });
    };
    if (!SKEETO_PROGRESS_ONLY) {
        series(0,4,"switching");
        series(4,7,"switching_all");
        series(7,10,"switching_ten");
        series(10,_countof(kSuites),"switching_tactical");
    }
    ProgressDraws();
    GdiPlusShutdown();
    if (!g_capture.empty()) {
        FILE* f=nullptr;
        fopen_s(&f,(g_capture+"/atlas.txt").c_str(),"wb");
        for (const auto& line : g_atlasLines) fprintf(f,"%s\n",line.c_str());
        fclose(f);
    }
    fprintf(stderr,"atlas uploads %zu\n",g_uploads);
    return 0;
}
"""

# Names of the suite API under test.
API = {
    "SKEETO_SUITE_BEGIN": "HudSuitesBegin",
    "SKEETO_SUITE_PAINT": "HudSuitesPaint",
    "SKEETO_SUITE_RESET": "HudSuitesReset",
    "SKEETO_SUITE_STOCK": "HudSuitesReplacingStock",
    "SKEETO_SUITE_WEAPON": "HudSuitesReplacingWeapon",
    "SKEETO_SUITE_FEED": "HudSuitesNeedKillFeed",
    "SKEETO_SUITE_WANTED": "HudSuitesWanted",
    "SKEETO_PARTS_DEFAULT": "kHudSuitePartsDefault",
    "SKEETO_PART_SELF_ONLY": "HudPartSelfOnly",
    "SKEETO_PART_RETICLE": "HudPartReticle",
}


def build_and_run(folder, sources, api, capture=None, progress_only=False):
    defines = "".join(f"#define {name} {value}\n" for name, value in api.items())
    defines += f"#define SKEETO_PROGRESS_ONLY {int(progress_only)}\n"
    includes = "".join(f'#include "{source}"\n' for source in sources)
    cpp = write_cpp(folder / "fixture.cpp", PRELUDE + includes + defines + FIXTURE)
    exe = folder / "fixture.exe"
    # Optimized like the release build, so float rounding matches the shipped DLL.
    compile_cpp([cpp], exe, flags=(*CPP17, "/O2", "/MT", "/D_CRT_SECURE_NO_WARNINGS"),
                includes=[CORE], libs=["gdiplus.lib"], timeout=180)
    embed_rc(exe, "SKEETO_TACTICAL")
    args = [folder]
    if capture:
        capture.mkdir(parents=True, exist_ok=True)
        args.append(capture.resolve())
    result = run_fixture(exe, *args, timeout=600)
    if result.returncode:
        raise RuntimeError(f"fixture failed ({result.returncode}):\n{result.stdout}{result.stderr}")
    print(result.stderr.strip())
    return result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update", action="store_true")
    parser.add_argument("--capture", type=Path)
    parser.add_argument("--progress-only", action="store_true")
    args = parser.parse_args()
    if args.progress_only and (args.update or args.capture):
        parser.error("--progress-only cannot update or capture draw streams")
    with TemporaryDirectory(prefix="skeeto-suites-") as folder:
        sources = [*suite_sources(), SETTINGS, "hud/interaction/skeeto_progress_atlas.cpp",
                   "hud/interaction/skeeto_interaction_draw.cpp"]
        output = build_and_run(Path(folder), sources, API, args.capture, args.progress_only)
    if args.progress_only:
        return
    if args.update:
        GOLDEN.parent.mkdir(exist_ok=True)
        GOLDEN.write_text(output, encoding="utf-8", newline="\n")
        print(f"updated {GOLDEN}")
        return
    expected = dict(line.split() for line in GOLDEN.read_text(encoding="utf-8").splitlines())
    actual = dict(line.split() for line in output.splitlines())
    changed = sorted(name for name in expected.keys() | actual.keys() if expected.get(name) != actual.get(name))
    if changed:
        raise SystemExit("HUD suite draw streams changed: " + ", ".join(changed)
                         + "\nIf the change is intended, rerun with --update.")
    print(f"PASS HUD suite draw streams: {len(actual)} suite/resolution cells unchanged")


if __name__ == "__main__":
    main()
