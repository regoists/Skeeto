"""Compile the actual HUD suite runtime and all suites against a recording Surface."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_hud_suite_draws import suite_sources
from test_support.harness import compile_run, block, CORE


FIXTURE = r"""
#define NOMINMAX
#include <atomic>
#include <Windows.h>
#include "platform/skeeto_gdiplus_session.cpp"
__SUITE_SOURCES__
#include <cassert>
#include <vector>
using namespace hud_suite;

#include "shared/skeeto_ui_text.cpp"
static HudSuiteSettings testSuites;
const HudSuiteSettings& g_hudSuites = testSuites;
static bool isSuite(HudSuite id) { return ui.atlas && ui.atlas->art==&FindSuite(id)->art(); }
static bool isPrint() { return isSuite(HudSuite::DeadPrint); }
static bool isOrbit() { return isSuite(HudSuite::Orbit); }
static bool isKoi() { return isSuite(HudSuite::Koi); }
std::atomic_bool g_hudPostMissionQuiet{};
#include "test_support/hud_visibility.h"
bool preview, quiet, observer, fail;
bool& hidden=testHudVisibility.hideCustom;
bool suiteSight;
int sights;
bool XhairSuiteActive() { return suiteSight; }
int fishDraws, wakes, seals, mounts, tabs, waves;
int dials, wings, sockets, cyanWings, cyanRails;
int wingsDrawn, cardFrames;
int width, height, active, magazineReads, atlasCreates, calls, epoch;
int g_offActiveWeapon = 8;
int g_localUserId=11;
int elimLines=0, arcs=0, fillHeight=0, backgrounds=0, mirrorW=0, pointers=0;
void MemoryHudCompact(wchar_t (&out)[96]) { wcscpy_s(out,L"DC  123/512    AV  320 MB"); }
void NetGraphHudCompact(wchar_t (&out)[96]) { wcscpy_s(out,L"FPS  150    PING  40 ms"); }
bool DirectorTempoRead(int* phase) { *phase=1; return true; }
int lookups=0, portraits=0, feedIcons=0, killTitles=0, fallback=0, witchIcons=0;
bool mixedFeed=false;
int feedTrims=0, feedNodes=0, feedLabels=0;
unsigned headMasks[int(HudSuite::Count)]{}, deadMasks[int(HudSuite::Count)]{}, counterMasks[int(HudSuite::Count)]{};
int victimKind=kKfVicHunter;
bool missing=false;
DWORD killAge=0;
int KillFeedBindVictimPortrait(int kind) {
    assert(kind==victimKind);
    return missing || kind==kKfVicWitch ? -1 : 97;
}
int ElimCountAt(int i) { assert(i<5); ++elimLines; return 125; }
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
__CUSTOM_HIDDEN__
bool HudLayoutSubPage() { return preview; }
bool IdleSwapHudQuietActive() { return quiet; }
bool LocalIsSpectating() { return observer; }
int EngLocal() { return 1; }
bool inspectingVoice, inspectingStock;
int voiceReads, voiceDraws, playerReads, vox;
float curTime;
unsigned char voiceStatus[0x2850]{};
void* VoiceHudMgr() { ++voiceReads; return voiceStatus; }
int CvarGetIntRange(const char* key, int, int, int fallback) {
    if (!strcmp(key,"voice_vox")) return vox;
    assert(!strcmp(key,"survivor_incap_health") || !strcmp(key,"survivor_ledge_grab_health"));
    return fallback;
}
std::atomic_bool g_ready{true};
std::atomic<DWORD> g_paintTid{GetCurrentThreadId()};
void (*runIconsCommand)(int*);
int iconTicket, iconCommands, iconReads, modDraws;
char iconArg[12];
bool allowIconReads;
void* RegisterEngineCommand(const char* name,void* handler,const char*) {
    assert(!strcmp(name,"__skeeto_loadout_icons"));
    runIconsCommand=reinterpret_cast<void(*)(int*)>(handler);
    return handler;
}
const char* CmdArg(const int*,int index) { assert(index==1); return iconArg; }
void EngClientCmd(const char* line) {
    assert(sscanf_s(line,"__skeeto_loadout_icons %d",&iconTicket)==1);
    ++iconCommands;
}
bool FsReadGAME(const char* path,char** data,int* length,unsigned int) {
    assert(allowIconReads && "a suite must not open weapon scripts while painting");
    if (strcmp(path,"scripts/weapon_rifle.txt")) return false;
    ++iconReads;
    *data=_strdup("WeaponData { TextureData { weapon { file vgui/mod_rifle } } }");
    *length=int(strlen(*data));
    return true;
}
bool WeaponDualPistols(int) { return false; }
constexpr int firstTactical=3; // after the two ordinary sheet widths
constexpr int modTexture=321;
struct TacticalSheet {
    int w,h;
    std::vector<BYTE> alpha;
};
TacticalSheet sheets[2];
bool tacticalTexture(int id) { return id==firstTactical || id==firstTactical+1; }
int badSheetSize=-1, sheetUploads=0;
bool inspectReadouts;
int SurfHudMat(const char* name) {
    assert(strcmp(name,"skeeto/hud/tactical")); // Never probe the preset pack.
    if (!strcmp(name,"vgui/mod_rifle")) return modTexture;
    return -1;
}
bool SurfHudMatSize(int id,int* w,int* h) { *w=*h=1024; return id==modTexture; }
struct TacticalDraws {
    int roster, equipment, items, primaryX, primaryY, side, utility;
    int panels[3], liveFills, shadows;
    int digits, ammoDigits, speed, incapacitatedFaces;
    int foreground, shadowsAndHalos, titles;
    int badgeColors, badgeDigits, badgeTiles[kTeamHudCardMax+1], supplyCounts, localHealth;
    hud_suite::Region badge;
};
TacticalDraws tacticalDraws{};
// Each panel is sampled as a single region. States are resting, selected
// and (BF6 utilities only) empty.
hud_suite::Region equipmentRegion(int slot,int state) {
    if (testSuites.active==HudSuite::Mw4) return mw4_suite::Kit().beds[slot][state].region;
    return bf6_suite::panels[bf6_suite::panelIndex(slot)+state];
}
int panelStates(int slot) { return testSuites.active==HudSuite::Bf6 && slot>=2 ? 3 : 2; }
float EngClientCurTime() { return curTime; }
#include "bus/helpers/skeeto_memread.h"
__VOICE_READ__
int EngPlayerForUserID(int uid) { return uid==103 ? 3 : 0; }
bool EngPlayerInfo(int ent,PlayerInfo* out) {
    ++playerReads;
    out->userid=ent+100;
    out->pad1[72]=ent==4;
    return true;
}
void* EntGet(int) { return &g_teamHudLocal; }
bool MenuEnsureSurf() { return true; }
bool SurfUiFontsHeld() { return false; }
int SurfUiFontEpoch() { return epoch; }
void* g_surf=&epoch;
int textureW, textureH, uploads, legendDraws, directorTextY=-1;
int __fastcall FakeCreate(void*,void*,bool procedural) {
    assert(procedural);
    return ++atlasCreates;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&FakeCreate),g_surf};
}
void SurfSetTextureRGBA(int id,const unsigned char* rgba,int w,int h,int) {
    if (tacticalTexture(id)) {
        auto& sheet=sheets[id-firstTactical];
        assert(w==1024 && (h==1024 || h==2048));
        assert(!sheet.h || sheet.h==h);
        assert(sheets[1-(id-firstTactical)].h!=h);
        sheet.w=w; sheet.h=h;
        // Original atlas pixels, including transparent white.
        unsigned long long hash=1469598103934665603ull;
        for (int i=0;i<644*w;++i) {
            assert(rgba[4*i]==255 && rgba[4*i+1]==255 && rgba[4*i+2]==255);
            hash=(hash^rgba[4*i+3])*1099511628211ull;
        }
        assert(hash==0x81005f6b504a7b2eull);
        sheet.alpha.resize(w*(h-644));
        for (int i=0;i<w*(h-644);++i) sheet.alpha[i]=rgba[4*(644*w+i)+3];
        ++sheetUploads;
        return;
    }
    ++uploads;
    textureW=w; textureH=h;
    Atlas check{};
    check.art=&FindSuite(testSuites.active)->art();
    check.width=w; check.height=h;
    assert(Pack(check,ui.scale));
    if (testSuites.active==HudSuite::Mw4 || testSuites.active==HudSuite::Bf6) {
        // Sample inside the bed, away from the key and border. Test the
        // uploaded alpha, so an empty or overwritten tile cannot pass.
        for (int slot=0;slot<5;++slot) {
            int alpha[3]{};
            for (int state=0;state<panelStates(slot);++state) {
                const auto r=equipmentRegion(slot,state);
                assert(r.w>0 && r.h>0 && r.x>=0 && r.y>=0 && r.x+r.w<=w && r.y+r.h<=h);
                alpha[state]=rgba[4*((r.y+r.h/3)*w+r.x+r.w/3)+3];
            }
            assert(alpha[0]>0 && alpha[1]>alpha[0]);
            if (panelStates(slot)==3) assert(alpha[2]>0 && alpha[2]<alpha[0]);
        }
    }
    if (testSuites.active==HudSuite::Mw4) {
        // Validate the uploaded masks, including the compact 8+1 roster.
        // A snapped staircase can have the right slope but loses edge coverage.
        for (int i=0;i<_countof(mw4_suite::rowSizes);++i) {
            const auto& row=mw4_suite::Row(i);
            int key=mw4_suite::RowStart+3*i;
            for (const auto r : {row.health,row.accent,row.frame}) {
                const auto slot=check.marks[key++];
                assert(r.x==slot.x && r.y==slot.y && r.w<=slot.w && r.h<=slot.h);
                auto alpha=[&](int x,int y) { return rgba[4*((r.y+y)*w+r.x+x)+3]; };
                if (r.x==row.frame.x && r.y==row.frame.y) {
                    assert(!alpha(r.w/2,r.h/2));
                    int corners=0;
                    for (int x=0;x<r.w;++x) for (int y=0;y<r.h;++y)
                        if (alpha(x,y) && alpha(x,y)<223 && (x<row.margin || x>=r.w-row.margin))
                            corners|=1<<((x>=r.w/2)+2*(y>=r.h/2));
                    assert(corners==15);
                    continue;
                }
                const float thickness=row.pixels*(r.y==row.health.y && r.x==row.health.x ? 4.f : 1.65f);
                for (int x=0;x<r.w;++x) {
                    const float edge=row.lift-(x+.5f)*8.5f/233.f;
                    const int first=int(edge);
                    assert(first>=0 && first<r.h);
                    const float firstCoverage=(std::min)(thickness,first+1-edge);
                    assert(fabsf(firstCoverage-alpha(x,first)/255.f)<.005f);
                }
            }
        }
    }
    {
        const auto colon=check.colon;
        int topX=0,topN=0,botX=0,botN=0;
        for (int y=0;y<colon.h;++y) for (int x=0;x<colon.w;++x) {
            if (rgba[4*((colon.y+y)*w+colon.x+x)+3] < 128) continue;
            if (y < colon.h/2) { topX+=x; ++topN; }
            else { botX+=x; ++botN; }
        }
        assert(topN && botN);
        const int lean=topX/topN-botX/botN;
        assert(check.art->colonTop!=check.art->colonBottom ? lean>0 : lean>=-1 && lean<=1);
    }
    unsigned voiceHashes[2]{};
    for (int frame=0;frame<2;++frame) {
        auto r=check.voice[frame];
        int visible=0, edge=0;
        for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
            auto p=rgba+4*((r.y+y)*w+r.x+x);
            visible+=p[3]>=128;
            edge+=p[3]>0 && p[3]<255;
            for (int k=0;k<4;++k) voiceHashes[frame]=voiceHashes[frame]*16777619u ^ p[k];
        }
        assert(visible>r.w*r.h/8 && edge);
    }
    assert(voiceHashes[0]!=voiceHashes[1]);
    unsigned fingerprint=2166136261u;
    for (auto key : {Feed,FeedWing}) {
        auto r=check.marks[key];
        int ink=0;
        for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
            auto p=rgba+4*((r.y+y)*w+r.x+x);
            if (key==Feed) fingerprint=(fingerprint^p[3])*16777619u;
            if (p[3]) { assert(p[0]==255 && p[1]==255 && p[2]==255); ++ink; }
        }
        assert(ink>r.w && ink<r.w*r.h);
    }
    if (width==1920) headMasks[int(testSuites.active)]=fingerprint;
    {
        const auto r=check.marks[Dead];
        unsigned fingerprint=2166136261u;
        int ink=0, holes=0;
        for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
            const auto p=rgba+4*((r.y+y)*w+r.x+x);
            fingerprint=(fingerprint^p[3])*16777619u;
            if (p[3]) { assert(p[0]==255 && p[1]==255 && p[2]==255); ++ink; }
            else ++holes;
        }
        assert(ink>0 && holes>0);
        if (width==1920) {
            assert(ink>r.w && holes>r.w && ink<r.w*r.h);
            deadMasks[int(testSuites.active)]=fingerprint;
        }
    }
    if (width==1920) {
        unsigned fingerprint=2166136261u;
        for (auto key : {Biohazard,Tank,Claws}) {
            const auto r=check.marks[key];
            int ink=0;
            for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
                const auto p=rgba+4*((r.y+y)*w+r.x+x);
                fingerprint=(fingerprint^p[3])*16777619u;
                if (p[3]) { assert(p[0]==255 && p[1]==255 && p[2]==255); ++ink; }
            }
            assert(ink>r.w && ink<r.w*r.h);
        }
        counterMasks[int(testSuites.active)]=fingerprint;
    }
    if (HudSuitePartEnabled(HudPartReticle)) {
        const auto r=check.marks[Reticle];
        assert(r.w==r.h && !(r.w%2) && r.w>=28);
        const auto p=rgba+4*((r.y+r.h/2)*w+r.x+r.w/2);
        assert(p[3]==255 && p[0]>170);
        assert(!rgba[4*(r.y*w+r.x)+3]);
    }
    // Surface multiplies its tint by the uploaded RGB. Alpha coverage alone
    // cannot distinguish a working gauge from a completely black one.
    if (isKoi()) {
        for (auto plate : {koi_suite::KoiFish,koi_suite::KoiSurf,koi_suite::KoiKnot}) {
            const auto art=check.marks[plate];
            int red=0, ivory=0;
            for (int y=0;y<art.h;++y) for (int x=0;x<art.w;++x) {
                const auto p=rgba+4*((art.y+y)*w+art.x+x);
                if (p[3]<160) continue;
                red+=p[0]>195 && p[1]<115 && p[2]<60;
                ivory+=p[0]>240 && p[1]>230 && p[2]>190;
            }
            if (plate==koi_suite::KoiFish) assert(red>art.w && ivory>art.w);
            else assert(red+ivory>art.w/3);
        }
    }
    if (isOrbit() || isKoi()) for (int key=isKoi() ? int(koi_suite::KoiWake) : int(orbit_suite::OrbitDial);
        key<kCommonMarkCount+check.art->sizeCount; ++key) {
        const auto r=check.marks[key];
        int visible=0;
        for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
            const auto pixel=rgba+4*((r.y+y)*w+r.x+x);
            if (!pixel[3]) continue;
            assert(pixel[0]==255 && pixel[1]==255 && pixel[2]==255);
            ++visible;
        }
        assert(visible>0);
    }
    for (auto r : {check.marks[Biohazard],check.marks[Tank],check.marks[Claws],check.marks[Feed],
                   check.marks[testSuites.active>=HudSuite::Vesper ? int(ArcBase) : testSuites.active==HudSuite::Koi ? int(koi_suite::KoiSeal) : isOrbit() ? int(orbit_suite::OrbitDial)
                       : isPrint() ? int(dead_print_suite::Moth) : int(signal_suite::Edge)],check.marks[Speed],check.marks[TankText],
                   check.marks[ArcFill],check.marks[DirectorText],check.numbers[70][5],check.numbers[20][2]}) {
        int partial=0;
        for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
            const auto a=rgba[((r.y+y)*w+r.x+x)*4+3];
            partial+=a>0 && a<255;
        }
        assert(partial>r.h/2);
    }
}
bool SurfTryTextureSize(int id,int* w,int* h) {
    if (tacticalTexture(id)) {
        if (badSheetSize>=0) { *w=*h=badSheetSize; return badSheetSize!=0; }
        const auto& sheet=sheets[id-firstTactical];
        *w=sheet.w; *h=sheet.h; return sheet.h!=0;
    }
    *w=textureW; *h=textureH; return true;
}
int leftMapSize, leftMapY=20, firstCardY, directorX, firstFeedY;
int rightMapY, feedX, feedBottom, headerBottom;
bool skeeto_nav::MinimapBounds(int& x,int& y,int& size) {
    if (rightMapY) { size=height*4/9; x=width-size-20; y=rightMapY; return true; }
    if (leftMapSize) { x=20; y=leftMapY; size=leftMapSize; return true; }
    if (width==800) { x=8; y=10; size=180; return true; }
    x=width-440; y=20; size=420;
    return width==2560 && height==1440;
}
bool SurfGetScreenSize(int* w, int* h) { *w=width; *h=height; return true; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& f,int px,int,int,const char*) {
    f.linePx=std::max(12,px);
    return f.handle=f.linePx;
}
int SurfTextWFont(unsigned long f,const wchar_t* s) { return int(f*wcslen(s)); }
void SurfTextAt(unsigned long f,int x,int y,COLORREF color,const wchar_t* s) {
    if (mixedFeed && (s[0]=='A' || s[0]=='V')) ++feedLabels;
    if (!wcscmp(s,L"HUNTER")) {
        int red,green,blue;
        KillFeedVicRgb(victimKind,&red,&green,&blue);
        assert(color==RGB(red,green,blue));
    }
    assert(x>=0 && y>=0 && x+SurfTextWFont(f,s)<=width && y+int(f)<=height);
}
COLORREF tintRgb;
int tintOpacity;
bool inspectingPanels, inspectLayout;
int arcTips, tipX, tipY, itemRings;
int previousRingX, previousRingY;
int headerPanels, consolePanels;
void SurfColor(int r,int g,int b,int a) { tintRgb=RGB(r,g,b);tintOpacity=a; }
void SurfFill(int x,int y,int,int) {
    if (x>width/2 && y>height*3/4) ++tacticalDraws.liveFills;
}
void SurfDrawTextured(int x,int y,int r,int b,int id) {
    if (inspectLayout) {
        assert(id==97 && x>=0 && r<=width && y>height/2 && b<=height);
        ++portraits;
        return;
    }
    assert(id==97 && x<width/2 && (isKoi() ? y>height*2/3 : y>height*3/4));
    ++portraits;
}
void recordRosterPrint(int x,int y,int r,int b,int tile) {
    auto& d=tacticalDraws;
    if (testSuites.active==HudSuite::Bf6) {
        if (tintRgb==RGB(231,255,217)) ++d.localHealth;
        return;
    }
    // Pair each tinted badge with exactly one whole, upright numeral.
    // Verify centring from final pixel bounds rather than layout coordinates.
    if (tintRgb==RGB(32,31,26)) {
        const auto box=d.badge;
        assert(box.w>r-x && box.h>b-y);
        assert(abs(x+r-2*box.x-box.w)<=2 && abs(y+b-2*box.y-box.h)<=2);
        for (int i=0;i<d.badgeDigits;++i) assert(tile!=d.badgeTiles[i]);
        assert(d.badgeDigits<_countof(d.badgeTiles));
        d.badgeTiles[d.badgeDigits++]=tile;
        d.badge={};
    } else if (tintRgb==RGB(237,248,252)) {
        ++d.supplyCounts;
    } else {
        for (int i=0;i<_countof(mw4_suite::squadColors);++i) {
            const auto c=mw4_suite::squadColors[i];
            if (tintRgb!=RGB(c>>16,c>>8,c)) continue;
            assert(!d.badge.w && !(d.badgeColors & (1<<i)));
            d.badgeColors|=1<<i;
            d.badge={x,y,r-x,b-y};
        }
    }
}
bool SurfDrawTexturedUv(int x,int y,int r,int b,int id,float u,float v,float s,float t) {
    ++calls;
    assert(x>=0 && y>=0 && r<=width && b<=height && r>=x && b>=y);
    for (float uv : {u,v,s,t}) assert(uv>=0 && uv<=1);
    if (id==modTexture) { ++modDraws; return true; }
    if (inspectingStock) return !fail;
    if (tacticalTexture(id)) {
        assert(testSuites.active==HudSuite::Bf6 || testSuites.active==HudSuite::Mw4);
        assert(r>x && b>y && u<s && v<t);
        if (x<width/2) ++tacticalDraws.roster;
        else ++tacticalDraws.equipment;
        if (inspectReadouts && (x<width/2 || y>height*3/4)) {
            const auto& sheet=sheets[id-firstTactical];
            const float left=.5f+u*(sheet.w-1), top=.5f+v*(sheet.h-1);
            const float sw=(s-u)*(sheet.w-1), sh=(t-v)*(sheet.h-1);
            if (roundf(top)>=644) {
                // Check both sides of the HUD after the Source half-texel inset,
                // including each numeral's translucent pass and the squad badges.
                if (fabsf(left-roundf(left))>.001f || fabsf(top-roundf(top))>.001f ||
                    fabsf(sw-(r-x))>.001f || fabsf(sh-(b-y))>.001f) {
                    fprintf(stderr,"%dx%d tactical readout %.2fx%.2f texels -> %dx%d px\n",
                            width,height,sw,sh,r-x,b-y);
                    exit(1);
                }
                const int l=int(roundf(left)), row=int(roundf(top))-644;
                assert(l+r-x<=sheet.w && 644+row+b-y<=sheet.h);
                bool smooth=false;
                for (int j=0;j<b-y;++j) for (int i=0;i<r-x;++i) {
                    const BYTE a=sheet.alpha[(row+j)*sheet.w+l+i];
                    smooth|=a>0 && a<255;
                }
                assert(smooth);
                if (x<width/2) recordRosterPrint(x,y,r,b,row*sheet.w+l);
                else if (tintOpacity<255) ++tacticalDraws.shadowsAndHalos;
                else if (testSuites.active==HudSuite::Mw4 && y>=height*434/480) ++tacticalDraws.titles;
                else ++tacticalDraws.foreground;
            }
        }
        return !fail;
    }
    // Reconstruct the sampled span after the Source half-texel inset.
    const int sx=int(.5f+u*(textureW-1)+.1f), sy=int(.5f+v*(textureH-1)+.1f);
    const auto& map=*ui.atlas;
    if (!inspectingVoice && (testSuites.active==HudSuite::Mw4 || testSuites.active==HudSuite::Bf6)) {
        for (int h : heights) for (const auto& glyph : map.numbers[h])
            if (sx==glyph.x && sy==glyph.y) {
                if (inspectReadouts) assert(r-x==glyph.w && b-y==glyph.h);
                if (x<width/2) ++tacticalDraws.digits;
                else if (y>height*3/4) ++tacticalDraws.ammoDigits;
            }
        if (testSuites.active==HudSuite::Mw4 && sx==mw4_suite::Kit().shade.x && sy==mw4_suite::Kit().shade.y) {
            // The same soft shadow scales to all four row pitches.
            assert(x<width/2 && r>x && b>y && tintOpacity>0);
            ++tacticalDraws.shadows;
            return !fail;
        }
        for (int slot=0;slot<5;++slot) for (int state=0;state<panelStates(slot);++state) {
            const auto tile=equipmentRegion(slot,state);
            if (sx!=tile.x || sy!=tile.y) continue;
            assert(x>width/2 && y>height*3/4);
            assert(!(tacticalDraws.panels[state] & (1<<slot)));
            tacticalDraws.panels[state]|=1<<slot;
        }
    }
    for (const auto icon : map.voice) {
        if (sx!=icon.x || sy!=icon.y) continue;
        assert(r-x==icon.w && b-y==icon.h);
        ++voiceDraws;
        return !fail;
    }
    if (inspectLayout) {
        auto mark=[&](int k){return sx==map.marks[k].x && sy==map.marks[k].y;};
        // Text, team health and threat readouts must clear a top-left map,
        // whether they stay underneath it or relocate to the other side.
        if (leftMapSize && (mark(DirectorText) || mark(Biohazard) || mark(Clock) || mark(Rail) || mark(Bar)))
            assert(x>=20+leftMapSize || y>=leftMapY+leftMapSize);
        if (rightMapY) {
            if (mark(Feed)) {
                feedX=x;
                firstFeedY=std::min(firstFeedY,y);
                feedBottom=std::max(feedBottom,b);
            }
            if (mark(Rail)) firstCardY=std::min(firstCardY,y);
            if (x<width/2 && (mark(DirectorText) || mark(Biohazard))) headerBottom=std::max(headerBottom,b);
        }
        if (mark(ArcTip)) {
            ++arcTips;
            tipX=(x+r)/2;
            tipY=(y+b)/2;
        }
        if (mark(Reticle)) ++sights;
        if (mark(Feed)) ++feedIcons;
        if (testSuites.active==HudSuite::Bloom && mark(bloom_suite::Wreath) && x>width*3/4) {
            // Adjacent sockets, including the raised one, stay separate
            // below the map even on the two-column equipment layout.
            if (itemRings++) assert(abs(x-previousRingX)>=r-x || abs(y-previousRingY)>=b-y);
            previousRingX=x; previousRingY=y;
        }
        return !fail;
    }
    if (inspectingVoice) return !fail;
    if (inspectingPanels) {
        if (leftMapSize) {
            auto mark=[&](int key) { return sx==map.marks[key].x && sy==map.marks[key].y; };
            if (x==0 && mark(vesper_suite::Panel)) firstCardY=std::min(firstCardY,y);
            if (mark(DirectorText)) { directorX=x; directorTextY=b; }
            if (mark(FeedWing)) firstFeedY=std::min(firstFeedY,y);
            return !fail;
        }
        // Count broad dark underlays including old Glow / Shade layers. Exclude
        // the individual chips, glyphs and colored foreground artwork.
        if (tintRgb==Ink && r-x>=ui.px(180)) {
            if (y<height/3 && (testSuites.active==HudSuite::Vesper ? x==0 : r>width*2/5 && x<width*3/5)) {
                ++headerPanels;
                if (testSuites.active!=HudSuite::Vesper) assert(abs(x+r-width)<=3);
            }
            if (testSuites.active==HudSuite::Relay && y>height*2/3) ++consolePanels;
        }
        return !fail;
    }
    if (sx==map.marks[Shade].x && sy==map.marks[Shade].y && x==0 && y==0) ++backgrounds;
    const auto sight=map.marks[Reticle];
    if (sx==sight.x && sy==sight.y) {
        assert(x+r==2*(width/2) && y+b==2*(height/2));
        assert(r-x==sight.w && b-y==sight.h && tintRgb==RGB(255,255,255) && tintOpacity==255);
        ++sights;
    }
    const auto gauge=map.marks[ArcFill];
    if (sx==map.marks[ArcTip].x && sy==map.marks[ArcTip].y) {
        ++pointers;
        assert(isPrint() ? y>ui.px(ui.h/2+35) : x>ui.px(ui.w/2+30));
    }
    if (isPrint() && u>s && sy==gauge.y && sx>gauge.x && sx<=gauge.x+gauge.w) {
        mirrorW=r-x;
        assert(r==ui.px(ui.w/2)-ui.px(4));
    }
    if (sx==map.marks[ArcFill].x && sy>=map.marks[ArcFill].y
        && sy<map.marks[ArcFill].y+map.marks[ArcFill].h) {
        ++arcs;
        fillHeight=isPrint() ? r-x : b-y;
        if (isPrint()) assert(x==ui.px(ui.w/2)+ui.px(4) && y==ui.px(ui.h/2)+ui.px(48));
        else assert(b==ui.px(ui.h/2)-map.marks[ArcFill].h/2+map.marks[ArcFill].h);
    }
    if (isPrint()) {
        const auto wing=map.marks[dead_print_suite::Moth];
        if (sx==wing.x && sy==wing.y) {
            assert(abs(x+r-width)<ui.px(6) && y>height*3/4);
            ++wingsDrawn;
        }
        for (int key=dead_print_suite::Card;key<=dead_print_suite::CardFanEdge;++key) {
            const auto area=map.marks[key];
            if ((sx==area.x || sx==area.x+area.w) && sy==area.y) {
                assert(x>width/2 && y>height*3/4);
                assert(fabsf(fabsf(s-u)*(textureW-1)-(r-x))<1.01f);
                assert(fabsf(fabsf(t-v)*(textureH-1)-(b-y))<1.01f);
                ++cardFrames;
                return !fail;
            }
        }
    }
    for (int key : {int(Shade),int(Glow),int(Dots),isKoi() ? int(koi_suite::KoiWash) : int(Shade)}) {
        const auto area=map.marks[key];
        if (sx>=area.x && sx<=area.x+area.w && sy>=area.y && sy<=area.y+area.h)
            return !fail;
    }
    assert(fabsf(fabsf(s-u)*(textureW-1)-(r-x))<.01f);
    assert(fabsf(fabsf(t-v)*(textureH-1)-(b-y))<.01f);
    auto isMark=[&](int key){ return sx==map.marks[key].x && sy==map.marks[key].y; };
    if (isMark(DirectorText)) directorTextY=y;
    if (isKoi()) {
        if (isMark(koi_suite::KoiFish)) {
            ++fishDraws;
            assert(x<width/4 && tintRgb==RGB(255,255,255));
            if (width==800) assert(y>=190);
        }
        if (isMark(koi_suite::KoiWake)) ++wakes;
        if (isMark(koi_suite::KoiSeal)) ++seals;
        if (isMark(koi_suite::KoiMount)) ++mounts;
        if (isMark(koi_suite::KoiSash)) ++tabs;
        if (isMark(koi_suite::KoiSurf)) ++waves;
    }
    if (isOrbit()) {
        if (tintRgb==RGB(78,237,255) && tintOpacity==255) {
            if (isMark(orbit_suite::OrbitRail) && r-x==map.marks[orbit_suite::OrbitRail].w) ++cyanRails;
            const auto wing=map.marks[orbit_suite::OrbitWing];
            if (sy==wing.y && std::min(sx,int(.5f+s*(textureW-1)+.1f))==wing.x && r-x==ui.px(226))
                ++cyanWings;
        }
        if (isMark(orbit_suite::OrbitDial)) { ++dials; assert(r<width/2 && y>height*3/4); }
        if (isMark(orbit_suite::OrbitSocket)) ++sockets;
        if (sy==map.marks[orbit_suite::OrbitScale].y && (sx==map.marks[orbit_suite::OrbitScale].x ||
            sx==map.marks[orbit_suite::OrbitScale].x+map.marks[orbit_suite::OrbitScale].w)) { ++wings; assert(b<height/8); }
    }
    const COLORREF suiteIcon=isOrbit() ? Mint : isPrint() ? Paper : isKoi() ? Gold : Mint;
    if (isMark(Biohazard) || isMark(Tank)) assert(tintRgb==suiteIcon && tintOpacity==255);
    if (isMark(Claws)) assert(tintRgb==suiteIcon && tintOpacity==145);
    if (isMark(Feed)) ++feedIcons;
    if (isMark(FeedWing)) ++feedTrims;
    if (isOrbit() && isMark(orbit_suite::FeedNode)) ++feedNodes;
    if (isMark(Toast)) ++fallback;
    if (isMark(Witch) && y>height/2) ++witchIcons;
    if (isMark(KillsText)) {
        ++killTitles;
        if (isKoi()) { assert(x==ui.px(36) && y>height*2/3); return !fail; }
        assert(x==ui.px(isPrint() ? 84 : ui.w/2-221));
        if (isPrint() && width==800) assert(y>190);
        else assert(y<height/8);
    }
    if (sx==map.marks[TankText].x && sy==map.marks[TankText].y) ++legendDraws;
    if (width==2560 && height==1440 && sx==map.marks[Feed].x && sy==map.marks[Feed].y)
        assert(y>440);
    return !fail;
}
int faceRequests;
int TeamHudBindPlayerFace(uint32_t account,int,bool incap) {
    if (incap) ++tacticalDraws.incapacitatedFaces;
    if (HudSuitePartEnabled(HudPartSelfOnly)) assert(ui.self && account==ui.self->steamAccount);
    ++faceRequests;
    return -1;
}
const wchar_t* TeamHudCharName(int) { return L"Nick"; }
const wchar_t* TeamHudWepLabel(int) { return L"Equipment"; }
bool TeamHudTryDrawWepIconLetterbox(int x,int y,int w,int h,int kind,const char*) {
    if ((testSuites.active==HudSuite::Bf6 || testSuites.active==HudSuite::Mw4) && x>width/2 && y>height*3/4) {
        assert(w>0 && h>0 && x+w<=width && y+h<=height);
        ++tacticalDraws.items;
        if (kind==TW_M16 || kind==TW_SmgS) { tacticalDraws.primaryX=x; tacticalDraws.primaryY=y; }
        else if (kind==TW_Pistol) ++tacticalDraws.side;
        else ++tacticalDraws.utility;
    }
    return false;
}
int EntReadHandleIndex(void*,int) { return active; }
int WepClipCapResolve(int id, int kind) {
    if (id==5 && kind==TW_SmgS) return 50;
    return id==5 && kind==TW_M16 ? 80 : id==6 && kind==TW_Pistol ? 25 : 0;
}
void ReadWeaponAmmo(void*,int id,int kind,int* clip,int* reserve) {
    ++magazineReads;
    assert(id==active && (id==5 || id==6));
    *clip=kind==TW_SmgS ? 50 : 150;
    if (reserve) *reserve=kind==TW_SmgS ? 1023 : 9999;
}
float LocalHorizSpeed() { ++tacticalDraws.speed; return 218; }
void MapHudStem(const char*,char*,int) {}
bool MapHudChapterCounts(const char*,int* a,int* b) { *a=2; *b=5; return true; }
void MapHudCopyDisplayNames(const char*,wchar_t*,int,wchar_t* s,int) {
    wcscpy(s,L"An unusually long custom campaign chapter title");
}
void KillFeedCopyUtf8(wchar_t*,int,const char*) {}
DWORD RoundElapsedMs() { return 12345678; }
HudInfectedCounts SiPresenceHudCounts() { return {12,4,0}; }
bool KillFeedRecent(int i,DWORD,KillFeedEntry& row) {
    ++lookups;
    if (mixedFeed) {
        row={L"A very long attacker name",L"Very long victim name",killAge,
             i==1 ? TW_None : TW_M16,!i,i%2==0,i!=3,victimKind};
        return true;
    }
    row={L"一位名字非常长的玩家",L"HUNTER",i==0?killAge:4999u,TW_M16,!i,true,true,victimKind};
    return true;
}

void checkGauge() {
    const auto fill=ui.atlas->marks[ArcFill];
    const int length=isPrint() ? fill.w : fill.h;
    const int before=uploads;
    for (int clip : {-1,0,1,6,15,25,50,80}) {
        mirrorW=arcs=pointers=0;
        const int start=calls;
        ammoGauge(clip,50);
        if (clip<0) { assert(calls==start); continue; }
        assert(pointers==1 && arcs==(clip ? 2 : 1));
        assert(calls-start==(isPrint() ? 7 : 4)+(clip ? (isPrint() ? 2 : 1) : 0));
        if (isPrint()) assert(mirrorW==fillHeight);
        if (clip>=6) assert(abs(fillHeight-length*std::min(clip,50)/50)<=1);
    }
    assert(uploads==before);
}

void checkLoadoutIcons() {
    auto run=[](int ticket) {
        sprintf_s(iconArg,"%d",ticket);
        allowIconReads=true;
        runIconsCommand(nullptr);
        allowIconReads=false;
    };
    auto paint=[](HudSuite suite) {
        testSuites.active=suite;
        tacticalDraws={};
        modDraws=0;
        assert(HudSuitesBegin() && HudSuitesPaint());
        return modDraws;
    };
    active=5;
    registerLoadoutIconsCommand();
    testSuites.active=HudSuite::Signal;
    loadoutIconsLevelInit();
    run(99); // A user-entered command without a pending request does nothing.
    assert(!paint(HudSuite::Mw4) && !paint(HudSuite::Mw4) && iconCommands==1);
    const int stale=iconTicket;
    hidden=true;
    loadoutIconsLevelInit();
    assert(!HudSuitesBegin());
    hidden=false;
    assert(!paint(HudSuite::Bf6) && iconCommands==2);
    run(stale);
    testHudVisibility.pauseSampling=true;
    run(iconTicket);
    testHudVisibility.pauseSampling=false;
    assert(!iconReads && !paint(HudSuite::Bf6) && iconCommands==3);
    testSuites.active=HudSuite::Off;
    run(iconTicket);
    assert(!iconReads && !paint(HudSuite::Mw4) && iconCommands==4);
    run(iconTicket);
    run(iconTicket);
    assert(iconReads==1 && paint(HudSuite::Mw4)==2 && paint(HudSuite::Bf6)==2 && iconCommands==4);
    allowIconReads=true;
    loadoutIconsLevelInit();
    allowIconReads=false;
    assert(iconReads==2 && paint(HudSuite::Bf6)==2 && iconCommands==4);
    testSuites.active=HudSuite::Off;
    loadoutIconsLevelInit();
}

void checkTactical() {
    inspectingPanels=inspectingVoice=false;
    g_uiEnglish=false;
    auto& me=g_teamHudLocal;
    me.gear.clip=50; me.gear.sideClip=15; me.gear.ammo=360;
    me.hp=100; me.tempHp=0;
    for (auto& s : g_teamHudSlots) s={};
    for (int i=0;i<8;++i) {
        auto& s=g_teamHudSlots[i];
        s=me; s.userid=201+i; s.ent=2+i;
    }
    int lastHeight=0;
    for (const auto suite : {HudSuite::Mw4,HudSuite::Bf6}) {
        testSuites.active=suite;
        testSuites.profiles[int(suite)].siCount=testSuites.profiles[int(suite)].mission=false;
        testSuites.profiles[int(suite)].mask=0;
        const bool mw=suite==HudSuite::Mw4;
        for (auto size : {SIZE{1280,720},SIZE{1366,768},SIZE{1920,1080},SIZE{2560,1440},
                          SIZE{3440,1440},SIZE{3840,2160},SIZE{640,480}}) {
            width=size.cx; height=size.cy;
            active=5;
            HudSuitesReset();
            DWORD now=1000;
            auto paint=[&] {
                tacticalDraws={};
                magazineReads=lookups=elimLines=0;
                assert(HudSuitesBegin());
                ui.now=now;
                const auto* owner=HudSuitesPaint();
                assert(owner==(testPawn.lifeState.load()>0 ? nullptr : &g_teamHudLocal));
                assert(HudSuitesReplacingStock() && !lookups && !elimLines);
                return tacticalDraws;
            };
            const int previous=sheetUploads;
            const auto full=paint();
            assert(sheetUploads==previous+int(height!=lastHeight));
            lastHeight=height;
            assert(HudSuitesReplacingWeapon() && magazineReads==1);
            assert(full.speed==1 && full.digits>=8);
            assert(full.roster && full.equipment && full.items==5 && full.side==1 && full.utility==3);
            assert(full.panels[0]==0x1e && full.panels[1]==1 && !full.panels[2]);
            if (mw) assert(full.shadows==9);
            // Screen anchors of the original primary icon box on a 480-high plane.
            const float factor=height/480.f;
            assert(fabsf(width-full.primaryX-(mw ? 131.8f : 118.f)*factor)<2);
            assert(fabsf(full.primaryY-(mw ? 419.48f : 416.5f)*factor)<2);
            const int before=uploads;
            const int baked=sheetUploads, allocated=atlasCreates;
            inspectReadouts=true;
            auto checkRoster=[&](const TacticalDraws& d,int peers) {
                if (mw) {
                    assert(d.badgeColors==(1<<(peers+1))-1 && d.badgeDigits==peers+1);
                    assert(d.supplyCounts==3*peers);
                } else assert(d.localHealth==3);
                assert(uploads==before && sheetUploads==baked && atlasCreates==allocated);
            };
            for (int kind : {TW_SmgS,TW_M16}) {
                me.gear.wep=kind;
                const auto stable=paint();
                checkRoster(stable,8);
                // MAC-10 50/1023 and M16 150/9999. BF6 adds the slash
                // and a second row showing the pistol's two-digit clip.
                const int characters=(kind==TW_SmgS ? 6 : 7)+(mw ? 0 : 3);
                assert(stable.foreground==characters && stable.shadowsAndHalos==characters);
                assert(stable.titles==int(mw));
            }
            // Switch from the compact nine-player roster to an ordinary
            // four-player party, retaining the teammates numbered 2..4.
            for (int i=0;i<5;++i) g_teamHudSlots[i].present=false;
            checkRoster(paint(),3);
            for (int i=0;i<5;++i) g_teamHudSlots[i].present=true;
            checkRoster(paint(),8);
            inspectReadouts=false;
            auto& mate=g_teamHudSlots[0];
            const int hp=mate.hp;
            mate.hp-=25;
            paint();
            assert(trails[0].last==hp-25+mate.tempHp && trails[0].peak==hp+mate.tempHp);
            mate.hp=hp;
            mate.incap=true;
            mate.revive=.5f;
            const auto rescue=paint();
            assert(trails[0].capacity==300 && rescue.incapacitatedFaces==int(mw));
            mate.incap=false; mate.revive=-1;
            if (mw) {
                const auto last=tactical::badge(g_teamHudSlots[7]);
                assert(last==2 && tactical::badge(me)==1);
                std::swap(g_teamHudSlots[0],g_teamHudSlots[7]);
                paint();
                assert(tactical::badge(g_teamHudSlots[0])==last);
                std::swap(g_teamHudSlots[0],g_teamHudSlots[7]);
            }
            testSuites.profiles[int(suite)].mask=1<<HudPartSelfOnly;
            const auto solo=paint();
            assert(solo.roster>0 && solo.roster<full.roster && solo.equipment==full.equipment);
            if (mw) assert(solo.shadows==1);
            testSuites.profiles[int(suite)].mask=0;
            // Only the outgoing and incoming slots need live layers during
            // the switch. Once the animation settles all five are baked.
            active=6;
            assert(paint().panels[1]==1);
            now+=60;
            const auto moving=paint();
            assert(moving.panels[0]==0x1c && !moving.panels[1] && !moving.panels[2]);
            assert(moving.liveFills>full.liveFills);
            now+=65;
            const auto settled=paint();
            assert(settled.panels[0]==0x1d && settled.panels[1]==2 && !settled.panels[2]);
            assert(settled.liveFills<moving.liveFills);
            if (!mw) {
                me.gear.pills=TW_None;
                const auto empty=paint();
                assert(empty.panels[2]==(1<<4) && empty.items==4);
                me.gear.pills=TW_Pills;
            }
            active=8;
            assert(paint().items==5 && !magazineReads);
            testPawn.lifeState=2;
            const auto dead=paint();
            assert(!HudSuitesReplacingWeapon() && dead.roster && !dead.equipment && !dead.items && !dead.speed);
            testPawn.lifeState=0;
            active=6;
            assert(paint().items==5 && magazineReads==1 && tactical::weight(1)==1.f);
            assert(uploads==before);
            assert(sheetUploads==baked && atlasCreates==allocated);
            if (width==1920) {
                const float scale=ui.scale;
                const int textures=atlasCreates;
                testSuites.active=HudSuite::Off;
                assert(!HudSuitesBegin() && !HudSuitesReplacingStock());
                testSuites.active=suite;
                assert(paint().panels[1]==2 && uploads==before);
                // Same scale, different pixel rounding for right-anchored slots.
                width+=321;
                hidden=true;
                assert(!HudSuitesBegin() && uploads==before);
                hidden=false;
                const auto wide=paint();
                assert(ui.scale==scale && uploads==before+1);
                assert(abs(wide.primaryX-full.primaryX-321)<=1);
                assert(paint().panels[1]==2 && uploads==before+1 && atlasCreates==textures);
                assert(sheetUploads==baked);
            }
        }
    }
    assert(sheets[0].h && sheets[1].h);
    const int allocated=atlasCreates;
    for (int unavailable : {0,512}) {
        badSheetSize=unavailable;
        ++epoch;
        const int before=sheetUploads;
        for (int n=0;n<2;++n) {
            tacticalDraws={};
            assert(HudSuitesBegin() && HudSuitesPaint() && HudSuitesReplacingWeapon());
            assert(!tacticalDraws.roster && !tacticalDraws.equipment);
            assert(tacticalDraws.digits>=8 && tacticalDraws.ammoDigits>=2 && tacticalDraws.items==5);
        }
        assert(sheetUploads==before+1);
        badSheetSize=-1;
        ++epoch;
        tacticalDraws={};
        assert(HudSuitesBegin() && HudSuitesPaint() && tacticalDraws.equipment);
        assert(sheetUploads==before+2 && atlasCreates==allocated);
    }
}

// Real stock HUD discovery and panel ownership, with a progress panel below
// the shallow viewport walk. No player hide bits or cvars should be touched.
static DWORD stockNow = 30000;
#define GetTickCount() stockNow
#include "hud/satellite/skeeto_stock_hud.cpp"
#undef GetTickCount
std::atomic_bool g_run{true}, g_paintGameUiVisible{false};
bool g_menuVisible, g_menuParked, g_hvPanelFaulted;
int g_offHideHUD=-1;
void* g_engine=&g_run;
void* g_entlist=nullptr;
bool SkeetoSettingsRegister(const SkeetoSettingsModule&) { return true; }
bool SkeetoFeaturesOn() { return true; }
bool TeamWorldNamesReady() { return false; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
bool EntReadable(void*) { assert(false); return false; }
bool PtrCommitted(const void*) { assert(false); return false; }
void* CvarFind(const char*) { assert(false); return nullptr; }
bool CvarWriteValue(const char*,const char*) { assert(false); return false; }
void Log(const char*,...) {}
void TabAvatarClearStockPlayers() {}
struct StockPanel { const char* name; int x=35, y=46; bool visible=true; };
StockPanel stock[]={{""},{"root"},{"CHudTeamDisplay"},{"CHudWeaponSelection"},
    {"Viewport"},{"layer"},{"container"},{"CHudProgressBar"}};
static int panelChecks;
bool HudVguiReady() { ++panelChecks; return true; }
unsigned HudVguiEnginePanel(int type) { return type==kPanelClientDll ? 1 : 0; }
unsigned HudVguiEmbedded() { return 0; }
unsigned HudVguiParent(unsigned p) { return p>4 ? p-1 : 1; }
int HudVguiChildCount(unsigned p) { return p==1 ? 3 : int(p>=4 && p<7); }
unsigned HudVguiChild(unsigned p,int i) { return i<HudVguiChildCount(p) ? p+1+i : 0; }
const char* HudVguiName(unsigned p) { return stock[p].name; }
const char* HudVguiClass(unsigned p) { return stock[p].name; }
bool HudVguiIsVisible(unsigned p) { return stock[p].visible; }
void HudVguiSetVisible(unsigned p,bool v) { stock[p].visible=v; }
void HudVguiGetPos(unsigned p,int* x,int* y) { *x=stock[p].x; *y=stock[p].y; }
void HudVguiSetPos(unsigned p,int x,int y) { stock[p].x=x; stock[p].y=y; }
__PANEL_BAGS__

static bool supportedAction=true;
SuiteInteraction InteractHudSample(const TeamHudSlot& owner) {
    assert(&owner==(testPawn.team==1 ? &g_teamHudSlots[1] : &g_teamHudLocal));
    if (!supportedAction) return {};
    return {owner.sampledPawn,L"Healing",.5f,2.f};
}

void checkStockDamageRecord() {
    StockDamageRecordApply(false);
    for (int i=1; i<=3; ++i) {
        g_killFeedRecordSearchAt=0;
        StockDamageRecordApply(true);
        assert(!g_hvDmgRecord.n && g_killFeedRecordTries==i);
        StockDamageRecordApply(true);
        assert(g_killFeedRecordTries==i);
    }
    assert(g_killFeedRecordGaveUp);
    const char* name=stock[2].name;
    stock[2].name="PZDamageRecord";
    g_killFeedRecordSearchAt=0;
    StockDamageRecordApply(true);
    assert(!g_hvDmgRecord.n && stock[2].visible);
    StockDamageRecordResetSearch();
    StockDamageRecordApply(true);
    assert(g_hvDmgRecord.n==1 && !stock[2].visible && stock[2].x==-8000);
    StockDamageRecordApply(false);
    assert(!g_hvDmgRecord.n && stock[2].visible && stock[2].x==35 && !g_killFeedRecordTries);
    stock[2].name=name;
}


void checkStockRecovery(DWORD start) {
    stockNow = start;
    HudSuitesReset();
    testSuites.active = HudSuite::Off;
    HudHideInvalidate();
    SuiteInteraction sample;
    HudHideTick(sample);
    const int idleChecks = panelChecks;
    for (int i = 0; i < 32; ++i) HudHideTick(sample);
    assert(panelChecks == idleChecks); // never enabled: zero panel calls

    HudHideToggle(HudHidePart::Progress);
    HudHideTick(sample);
    assert(!stock[7].visible);
    const auto searches = HudHideDiagnostics().searches;
    for (DWORD delay : {2500u, 10000u}) {
        g_hvPanelFaulted = true;
        const int before = panelChecks;
        HudHideTick(sample);
        assert(!g_hvPanelFaulted && !g_hvFaultBlocked);
        stockNow += delay - 1;
        HudHideTick(sample);
        assert(panelChecks == before && !stock[7].visible);
        ++stockNow;
        HudHideTick(sample);
        assert(panelChecks > before && HudHideDiagnostics().searches == searches);
    }
    g_hvPanelFaulted = true;
    const int before = panelChecks;
    HudHideTick(sample);
    stockNow += 30000;
    HudHideTick(sample);
    assert(panelChecks == before && g_hvFaultBlocked && HudHideDiagnostics().faults == 3);

    g_hvPanelFaulted = true;
    assert(!HudHideSetScriptHidden(false) && g_hvPanelFaulted && g_hvFaultBlocked);
    HudHideToggle(HudHidePart::Progress);
    assert(!g_hvPanelFaulted && !g_hvFaultBlocked && !g_hvFaultAttempts);
    assert(stock[7].visible && stock[7].x == 35 && stock[7].y == 46);

    g_hvPanelFaulted = true;
    assert(HudHideSetScriptHidden(true) && !g_hvPanelFaulted);
    g_hvPanelFaulted = true;
    assert(HudHideSetScriptHidden(false) && !g_hvPanelFaulted);
    g_hvPanelFaulted = true;
    HudHideInvalidate();
    assert(!g_hvPanelFaulted && !HudHideDiagnostics().faults && !HudHideDiagnostics().searches);
    HudHideTick(sample);
}

void checkStockSearchAtZero() {
    stockNow = 0;
    assert(HudHideSetScriptHidden(true));
    SuiteInteraction sample;
    HudHideTick(sample); // No matching script panel in this fixture.
    assert(HudHideDiagnostics().searches == 1);
    for (DWORD tick : {DWORD(1), kHudVguiSearchGapMs - 1}) {
        stockNow = tick;
        HudHideTick(sample);
        assert(HudHideDiagnostics().searches == 1);
    }
    stockNow = kHudVguiSearchGapMs;
    HudHideTick(sample);
    assert(HudHideDiagnostics().searches == 2);
    assert(HudHideSetScriptHidden(false));
    HudHideInvalidate();
}

void checkStockProgress() {
    inspectingStock=true;
    SuiteInteraction sample;
    auto tick=[&](bool expectHidden, bool stillTracking=false) {
        HudHideTick(sample);
        assert(stock[7].visible==!expectHidden);
        assert(stock[7].x==(expectHidden ? -8000 : 35) && stock[7].y==(expectHidden ? -8000 : 46));
        assert(HudHideDiagnostics().progress==int(expectHidden || stillTracking));
        assert(bool(sample.pawn)==(expectHidden && supportedAction && HudSuitePartEnabled(HudPartInteraction)));
    };
    HudSuitesReset();
    width=1920; height=1080; active=5;
    for (int id=1;id<int(HudSuite::Count);++id) {
        testSuites.active=HudSuite(id);
        auto& parts=testSuites.profiles[int(testSuites.active)].mask;
        parts=1<<HudPartInteraction;
        tick(false); // The previous suite's atlas must not cover this selection.
        parts=1<<HudPartWorldInteraction;
        assert(HudSuitesBegin() && HudSuitesPaint());
        tick(false);
        assert(!stock[2].visible && !stock[3].visible);
        g_hvSearchTries=kHudVguiSearchMaxTries;
        parts=1<<HudPartInteraction;
        tick(true); // Enabling only this part reopens the bounded deep search.
        const auto searches=HudHideDiagnostics().searches;
        stock[7].visible=true;
        tick(true);
        supportedAction=false;
        tick(false,true); // Native prompt returns, but no second deep search is needed.
        supportedAction=true;
        tick(true);
        assert(HudHideDiagnostics().searches==searches);
        assert(!HudHideOptions().progress && !HudHideOptions().master);
        parts=0;
        tick(false);
        assert(!stock[2].visible && !stock[3].visible);
        parts=1<<HudPartInteraction;
        tick(true);
    }
    for (auto gate : {&hidden,&preview,&testHudVisibility.pauseSampling}) {
        *gate=true;
        tick(false);
        *gate=false;
        tick(true);
    }
    g_paintGameUiVisible=true;
    tick(false);
    g_paintGameUiVisible=false;
    tick(true);
    testPawn.lifeState=2;
    assert(HudSuitesBegin() && !HudSuitesPaint());
    tick(false);
    assert(!stock[2].visible && stock[3].visible);
    testPawn.lifeState=0;
    testPawn.team=1;
    g_teamHudSlots[1].idleOwnerUid=g_localUserId;
    assert(HudSuitesBegin() && HudSuitesPaint()==&g_teamHudSlots[1]);
    tick(true);
    testPawn.team=2;
    g_teamHudLocal.present=false;
    assert(!HudSuitesBegin());
    tick(false);
    g_teamHudLocal.present=true;
    assert(HudSuitesBegin() && HudSuitesPaint());
    tick(true);
    HudHideToggle(HudHidePart::Progress);
    tick(true); // Manual hide must not disable a supported suite interaction.
    supportedAction=false;
    tick(true); // Explicit hide still wins when the suite leaves a script prompt alone.
    testSuites.active=HudSuite::Off;
    tick(true);
    assert(HudHideOptions().progress && HudHideOptions().master);
    HudHideToggle(HudHidePart::Progress);
    tick(false);
    supportedAction=true;
    testSuites.active=HudSuite::Mw4;
    assert(HudSuitesBegin() && HudSuitesPaint());
    tick(true);
    HudHideInvalidate();
    HudSuitesReset();
    tick(false);
    assert(HudSuitesBegin() && HudSuitesPaint());
    tick(true);
    tick(true);
    g_run=false;
    tick(false);
    assert(stock[2].visible && stock[3].visible);
    inspectingStock=false;
}

int main() {
    for (auto& options : testSuites.profiles) options.mask=kHudSuitePartsAll;
    for (int step=400; step<=2250; ++step) {
        Atlas packed{};
        const float scale=step/1000.f;
        packed.width=scale>1.6f ? 2048 : 1024;
        packed.height=1024;
        for (int index=1;index<int(HudSuite::Count);++index) {
            const auto suite=HudSuite(index);
            packed.art=&FindSuite(suite)->art();
            if (suite==HudSuite::Signal && step<500) continue;
            assert(Pack(packed,scale));
        }
    }
    GdiPlusInit();
    assert(GdiPlusReady());
    auto& m=g_teamHudLocal;
    m.ent=1; m.present=m.gear.nadeValid=true; m.sampledPawn=EntGet(1);
    m.maxHp=100; m.hp=91; m.tempHp=8; m.revive=-1;
    m.gear.wep=TW_M16; m.gear.priWepIdx=5; m.gear.side=TW_Pistol; m.gear.sideWepIdx=6;
    m.gear.nade=TW_Bile; m.gear.nadeIdx=7; m.gear.kit=TW_Kit; m.gear.kitIdx=8; m.gear.pills=TW_Pills; m.gear.pillsIdx=9;
    wcscpy(m.name,L"一位名字非常长的玩家");
    for (auto& s : g_teamHudSlots) s=m;
    g_teamHudSlots[0].third=true;
    g_teamHudSlots[1].incap=true;
    g_teamHudSlots[2].revive=.5f;
    assert(!HudSuitesBegin() && !HudSuitesReplacingStock());
    testSuites.active=HudSuite::Signal;
    for (auto gate : {&hidden,&preview,&quiet,&observer,&m.dead}) {
        *gate=true;
        assert(!HudSuitesBegin());
        *gate=false;
    }
    g_hudPostMissionQuiet=true;
    assert(!HudSuitesBegin());
    g_hudPostMissionQuiet=false;
    m.sampledPawn=nullptr;
    assert(!HudSuitesBegin() && !atlasCreates);
    m.sampledPawn=EntGet(1);
    for (auto size : {SIZE{1024,768},SIZE{1280,720},SIZE{1680,945},SIZE{2560,1080},SIZE{2560,1440},SIZE{3840,2160}}) {
        width=size.cx; height=size.cy;
        HudSuitesReset();
        g_uiEnglish=width==1024;
        for (active=5; active<=10; ++active) {
            magazineReads=calls=legendDraws=arcs=backgrounds=0;
            assert(HudSuitesBegin());
            HudSuitesPaint();
            assert(HudSuitesReplacingStock() && calls>0 && calls<270);
            assert(magazineReads==int(active<=6));
            assert(legendDraws==1 && backgrounds==1);
            assert(arcs==(active<=6 ? 2 : 0));
            checkGauge();
        }
    }
    assert(uploads==6 && atlasCreates==2);
    assert(elimLines==6*6*5 && arcs>0);
    assert(killTitles==36 && portraits==36 && feedIcons==144);
    assert(HudSuitesBegin());
    directorTextY=-1;
    HudSuitesPaint();
    const int signalDirectorY=directorTextY;
    assert(signalDirectorY>=0);
    testSuites.profiles[int(HudSuite::Signal)].siCount=false;
    legendDraws=0;
    directorTextY=-1;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!legendDraws);
    assert(directorTextY>=0 && directorTextY<signalDirectorY);
    testSuites.profiles[int(HudSuite::Signal)].siCount=true;
    testSuites.profiles[int(HudSuite::Signal)].mission=false;
    backgrounds=0;
    HudSuitesPaint();
    assert(!backgrounds);
    testSuites.profiles[int(HudSuite::Signal)].mission=true;
    arcs=elimLines=portraits=feedIcons=killTitles=lookups=0;
    testSuites.profiles[int(HudSuite::Signal)].mask=0;
    active=5;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!arcs && !elimLines && !killTitles);
    assert(!HudSuitesNeedKillFeed() && !lookups && !feedIcons && !portraits);
    testSuites.profiles[int(HudSuite::Signal)].mask=1<<HudPartAnnouncement;
    dispatches();
    assert(HudSuitesNeedKillFeed() && !feedIcons && portraits==1);
    testSuites.profiles[int(HudSuite::Signal)].mask=1<<HudPartFeed;
    dispatches();
    assert(HudSuitesNeedKillFeed() && feedIcons==4 && portraits==1);
    testSuites.profiles[int(HudSuite::Signal)].mask=kHudSuitePartsAll;
    dispatches();
    assert(feedIcons==8 && portraits==2);
    victimKind=kKfVicWitch;
    dispatches();
    assert(witchIcons==1 && portraits==2);
    victimKind=kKfVicHunter;
    missing=true;
    dispatches();
    assert(fallback==1);
    missing=false;
    killAge=1250;
    dispatches();
    assert(portraits==2);
    killAge=0;
    testSuites.profiles[int(HudSuite::Signal)].mask=kHudSuitePartsAll;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(arcs==2);
    testPawn.team=1;
    assert(!HudSuitesBegin());
    g_teamHudSlots[1].idleOwnerUid=g_localUserId;
    assert(HudSuitesBegin() && ui.self==&g_teamHudSlots[1]);
    HudSuitesPaint();
    testPawn.team=2;
    assert(HudSuitesBegin() && ui.self==&m);
    HudSuitesPaint();
    hidden=true;
    assert(!HudSuitesReplacingStock());
    hidden=false;
    fail=true;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!HudSuitesReplacingStock() && !HudSuitesBegin());
    fail=false; ++epoch;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    HudSuitesReset();
    assert(!HudSuitesReplacingStock());
    assert(uploads==7 && atlasCreates==2);
    testSuites.active=HudSuite::DeadPrint;
    testSuites.profiles[int(HudSuite::Signal)].mask=0;
    assert(!HudSuitesReplacingStock());
    for (auto size : {SIZE{640,480}, SIZE{800,600}, SIZE{1024,768}, SIZE{1280,720}, SIZE{2560,1440}, SIZE{3440,1440}, SIZE{3840,2160}}) {
        width=size.cx; height=size.cy;
        for (active=5;active<=10;++active) {
            testSuites.profiles[int(HudSuite::DeadPrint)].mask=kHudSuitePartsAll;
            wingsDrawn=cardFrames=calls=arcs=elimLines=feedIcons=portraits=magazineReads=0;
            assert(HudSuitesBegin() && isSuite(HudSuite::DeadPrint));
            const int before=uploads;
            HudSuitesPaint();
            assert(HudSuitesReplacingStock() && calls>0 && calls<280);
            assert(arcs==(active<=6 ? 2 : 0) && magazineReads==int(active<=6));
            assert(elimLines==5 && feedIcons==4 && portraits==1);
            assert(wingsDrawn==2 && cardFrames==10);
            if (width==2560) assert(ui.px(dead_print_suite::page.rightDrop)>=439 && dead_print_suite::page.feedY>dead_print_suite::page.rightDrop+150);
            if (width==800) assert(ui.px(dead_print_suite::page.leftDrop)>=189 && dead_print_suite::page.directorY>220);
            checkGauge();
            testSuites.profiles[int(HudSuite::DeadPrint)].mask=0;
            calls=arcs=elimLines=feedIcons=portraits=lookups=0;
            assert(HudSuitesBegin());
            HudSuitesPaint();
            assert(!HudSuitesNeedKillFeed() && !arcs && !elimLines && !lookups && !portraits);
            assert(before==uploads);
        }
    }
    testSuites.profiles[int(HudSuite::DeadPrint)].mask=1<<HudPartAnnouncement;
    portraits=feedIcons=0;
    dispatches();
    assert(HudSuitesNeedKillFeed() && portraits==1 && !feedIcons);
    testSuites.profiles[int(HudSuite::DeadPrint)].mask=1<<HudPartFeed;
    dispatches();
    assert(HudSuitesNeedKillFeed() && portraits==1 && feedIcons==4);
    fail=true;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!HudSuitesReplacingStock() && !HudSuitesBegin());
    fail=false;
    testSuites.active=HudSuite::Signal;
    assert(HudSuitesBegin() && isSuite(HudSuite::Signal) && atlasCreates==2);
    HudSuitesPaint();
    assert(HudSuitesReplacingStock() && !HudSuitesNeedKillFeed());
    ++epoch; // Recover from the failed print upload above.
    for (auto suite : {HudSuite::Koi,HudSuite::Orbit}) {
        testSuites.active=suite;
        assert(!HudSuitesReplacingStock());
        for (auto size : {SIZE{640,480},SIZE{800,600},SIZE{1280,720},SIZE{2560,1440},SIZE{3440,1440},SIZE{3840,2160}}) {
            width=size.cx; height=size.cy;
            for (active=5;active<=10;++active) {
                testSuites.profiles[int(suite)].mask=kHudSuitePartsAll;
                fishDraws=wakes=seals=mounts=tabs=waves=0;
                calls=arcs=elimLines=feedIcons=portraits=magazineReads=dials=wings=sockets=0;
                assert(HudSuitesBegin() && isSuite(suite));
                const int before=uploads;
                HudSuitesPaint();
                assert(HudSuitesReplacingStock() && calls>0 && calls<280);
                assert(arcs==(active<=6 ? 2 : 0) && magazineReads==int(active<=6));
                assert(elimLines==5 && feedIcons==4 && portraits==1);
                if (isKoi()) {
                    assert(fishDraws==1 && wakes==2 && waves==1 && seals==2);
                    assert(mounts==kTeamHudCardMax && tabs==2*int(active<=9));
                    assert(koi_suite::page.roster==202);
                } else {
                    assert(dials==1 && wings==2 && sockets==6);
                    if (width==800) assert(ui.px(orbit_suite::page.drop)>=189);
                }
                checkGauge();
                testSuites.profiles[int(suite)].mask=0;
                arcs=elimLines=lookups=portraits=0;
                assert(HudSuitesBegin());
                HudSuitesPaint();
                assert(!HudSuitesNeedKillFeed() && !arcs && !elimLines && !lookups && !portraits);
                assert(before==uploads && atlasCreates==2);
            }
        }
    }
    // Three full-health teammates plus the mirrored personal gauge.
    width=1920; height=1080;
    m.hp=100; m.tempHp=0;
    for (auto& s : g_teamHudSlots) s={};
    for (int i=0;i<3;++i) g_teamHudSlots[i]=m;
    cyanWings=cyanRails=0;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(cyanWings==2 && cyanRails==3);
    // The live edge moves immediately. Damage afterglow expires or resets on slot changes.
    auto sample=m;
    ui.now=1000;
    trails={};
    auto span=healthSpan(sample,0,100);
    assert(span.solid==100 && !span.fade);
    sample.hp=65; sample.tempHp=10;
    ui.now+=10;
    span=healthSpan(sample,0,100);
    assert(span.solid==65 && span.total==75 && span.peak==100 && span.fade==190);
    ui.now+=210;
    assert(healthSpan(sample,0,100).fade==95);
    ui.now+=210;
    assert(!healthSpan(sample,0,100).fade);
    sample.hp=40;
    ++sample.userid;
    assert(!healthSpan(sample,0,100).fade);
    for (auto suite : {HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi}) {
        testSuites.active=suite;
        testSuites.profiles[int(HudSuite::Koi)].mask=testSuites.profiles[int(HudSuite::Orbit)].mask=kHudSuitePartsAll;
        testSuites.profiles[int(HudSuite::DeadPrint)].mask=testSuites.profiles[int(HudSuite::Signal)].mask=kHudSuitePartsAll;
        observer=true;
        testPawn.lifeState=2;
        m.present=m.gear.nadeValid=false;
        m.sampledPawn=nullptr;
        fishDraws=wakes=magazineReads=elimLines=0;
        assert(HudSuitesBegin() && !ui.self);
        HudSuitesPaint();
        assert(HudSuitesReplacingStock() && !HudSuitesReplacingWeapon());
        assert(!magazineReads && !fishDraws && !wakes && elimLines==5 && HudSuitesNeedKillFeed());
        testPawn.lifeState=0;
        observer=false;
        m.present=m.gear.nadeValid=true;
        m.sampledPawn=EntGet(1);
        assert(HudSuitesBegin() && ui.self==&m);
        HudSuitesPaint();
        assert(HudSuitesReplacingWeapon());
        m.steamAccount=42;
        for (int i=0;i<3;++i) g_teamHudSlots[i].steamAccount=100+i;
        testSuites.profiles[int(suite)].mask|=1<<HudPartSelfOnly;
        faceRequests=elimLines=mounts=fishDraws=0;
        assert(HudSuitesBegin() && ui.self==&m);
        HudSuitesPaint();
        assert(HudSuitesReplacingWeapon() && elimLines==5 && HudSuitesNeedKillFeed());
        assert(faceRequests==int(suite==HudSuite::Signal || suite==HudSuite::DeadPrint));
        if (isKoi()) assert(!mounts && fishDraws==1 && koi_suite::page.roster==0);
        if (isPrint()) assert(dead_print_suite::page.directorY==39);
        faceRequests=elimLines=0;
        testPawn.lifeState=2;
        assert(HudSuitesBegin() && !ui.self);
        HudSuitesPaint();
        assert(!faceRequests && !HudSuitesReplacingWeapon() && elimLines==5);
        testPawn.lifeState=0;
        testPawn.team=1;
        g_teamHudSlots[1].idleOwnerUid=g_localUserId;
        assert(HudSuitesBegin() && ui.self==&g_teamHudSlots[1]);
        HudSuitesPaint();
        assert(faceRequests==int(suite==HudSuite::Signal || suite==HudSuite::DeadPrint));
        testPawn.team=2;
        testSuites.profiles[int(suite)].mask&=~(1<<HudPartSelfOnly);
        faceRequests=0;
        assert(HudSuitesBegin());
        HudSuitesPaint();
        assert(faceRequests>=3);
    }
    width=1920; height=1080;
    for (auto suite : {HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi}) {
        testSuites.active=suite;
        testSuites.profiles[int(suite)].mask=kHudSuitePartsAll;
        testSuites.profiles[int(suite)].siCount=true;
        assert(HudSuitesBegin());
        directorTextY=-1;
        HudSuitesPaint();
        const int directorOn=directorTextY;
        assert(directorOn>=0);
        testSuites.profiles[int(suite)].siCount=false;
        assert(HudSuitesBegin());
        directorTextY=-1;
        HudSuitesPaint();
        if (suite==HudSuite::DeadPrint) assert(directorTextY==directorOn);
        else assert(directorTextY>=0 && directorTextY<directorOn);
        testSuites.profiles[int(suite)].siCount=true;
        if (suite==HudSuite::Orbit) {
            testSuites.profiles[int(suite)].mask=kHudSuitePartsAll & ~(1<<HudPartKills);
            assert(HudSuitesBegin());
            directorTextY=-1;
            HudSuitesPaint();
            const int killsOff=directorTextY;
            testSuites.profiles[int(suite)].siCount=false;
            assert(HudSuitesBegin());
            directorTextY=-1;
            HudSuitesPaint();
            assert(directorTextY>=0 && directorTextY<killsOff);
            assert(directorTextY==ui.px(orbit_suite::page.drop+143-6));
            testSuites.profiles[int(suite)].siCount=true;
            testSuites.profiles[int(suite)].mask=kHudSuitePartsAll;
        }
    }
    for (int index=1;index<int(HudSuite::Count);++index) {
        const auto suite=HudSuite(index);
        testSuites.active=suite;
        testSuites.profiles[int(suite)].mask=1<<HudPartReticle;
        for (auto size : {SIZE{640,480},SIZE{1280,720},SIZE{1919,1079},SIZE{1920,1080},SIZE{2560,1440},SIZE{3840,2160}}) {
            width=size.cx; height=size.cy;
            assert(HudSuitesBegin());
            const int before=uploads;
            sights=0;
            suiteSight=false;
            reticle();
            assert(!sights);
            suiteSight=true;
            reticle();
            assert(sights==1);
            testSuites.profiles[int(suite)].mask=0;
            assert(HudSuitesBegin());
            reticle();
            assert(sights==1);
            testSuites.profiles[int(suite)].mask=1<<HudPartReticle;
            assert(HudSuitesBegin());
            reticle();
            assert(sights==2 && uploads==before);
        }
    }
    for (auto suite : {HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi}) {
        testSuites.active=suite;
        testSuites.profiles[int(suite)].mask=1<<HudPartFeed;
        for (auto size : {SIZE{640,480},SIZE{1920,1080},SIZE{2560,1440}}) {
            width=size.cx; height=size.cy;
            mixedFeed=true;
            assert(HudSuitesBegin());
            mixedFeed=false;
            squad();
            const int before=uploads;
            mixedFeed=true;
            for (DWORD age : {0u,180u,5000u}) {
                killAge=age;
                feedLabels=feedTrims=feedNodes=feedIcons=calls=portraits=0;
                dispatches();
                assert(feedLabels==8 && feedTrims==4 && feedIcons==2);
                assert(feedNodes==(isOrbit()?2:0) && !portraits);
                assert(uploads==before && calls<=26);
            }
            mixedFeed=false;
        }
    }
    for(int i=1;i<int(HudSuite::Count);++i) {
        assert(headMasks[i] && deadMasks[i] && counterMasks[i]);
        for(int j=1;j<i;++j) {
            assert(headMasks[i]!=headMasks[j] && deadMasks[i]!=deadMasks[j]);
            assert(counterMasks[i]==counterMasks[j]);
        }
    }
    // Replay a full announcement without the list, including the expiry frame.
    for (auto suite : {HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi}) {
        testSuites.active=suite;
        testSuites.profiles[int(suite)].mask=1<<HudPartAnnouncement;
        width=1280; height=720;
        assert(HudSuitesBegin());
        squad();
        victimKind=kKfVicHunter; missing=false;
        const int before=uploads;
        for (DWORD age : {0u,90u,180u,740u,1249u,1250u}) {
            killAge=age; portraits=feedIcons=feedNodes=calls=0;
            dispatches();
            assert(portraits==int(age<1250) && !feedIcons && uploads==before);
            assert(feedNodes==2*int(isOrbit() && age<1250));
            assert(calls<=8);
        }
        killAge=300; victimKind=kKfVicWitch;
        witchIcons=portraits=0;
        dispatches();
        assert(witchIcons==1 && !portraits);
    }
    // Reproduce the bright-map seam with each group of components toggled.
    inspectingPanels=true;
    for (auto suite : {HudSuite::Relay,HudSuite::Vesper,HudSuite::Soda}) {
        testSuites.active=suite;
        for (auto size : {SIZE{1024,768},SIZE{2560,1440},SIZE{3440,1440}}) {
            width=size.cx; height=size.cy;
            for (int mask=0;mask<8;++mask) {
                testSuites.profiles[int(suite)].mission=bool(mask&1);
                testSuites.profiles[int(suite)].siCount=bool(mask&2);
                testSuites.profiles[int(suite)].mask=(1<<HudPartSelfOnly) | ((mask&4) ?
                    (1<<(suite==HudSuite::Soda ? HudPartKills : HudPartDirector)) : 0);
                headerPanels=consolePanels=0;
                assert(HudSuitesBegin());
                DirectorHudBounds bounds;
                HudSuitesPaint(&bounds);
                assert((bounds.mission.right > bounds.mission.left) == bool(mask&1));
                assert((bounds.threats.bottom > bounds.threats.top) == bool(mask&2));
                assert((bounds.director.right > bounds.director.left) == (bool(mask&4) && suite!=HudSuite::Soda));
                assert((bounds.kills.right > bounds.kills.left) == (bool(mask&4) && suite==HudSuite::Soda));
                assert(headerPanels==int((mask & (suite==HudSuite::Soda ? 5 : 7))!=0));
                if (suite==HudSuite::Relay) assert(consolePanels==1);
            }
        }
    }
    // A full upper-left map and eight survivors leave too little room for
    // the VESPER chapter and director above the cards. Reclaim the left
    // corner once the map shrinks without leaving a gap above the feed.
    width=1920; height=1080;
    testSuites.active=HudSuite::Vesper;
    testSuites.profiles[int(testSuites.active)].mask=(1<<HudPartDirector)|(1<<HudPartFeed)|(1<<HudPartKills);
    for (auto& s : g_teamHudSlots) s=m;
    mixedFeed=true;
    for (int size : {480,240}) {
        leftMapSize=size;
        firstCardY=firstFeedY=height;
        directorX=directorTextY=-1;
        faceRequests=0;
        assert(HudSuitesBegin());
        DirectorHudBounds bounds;
        HudSuitesPaint(&bounds);
        assert(bounds.director.left <= directorX && directorX < bounds.director.right);
        // This probe records the bottom edge of the director title stamp.
        assert(bounds.director.top < directorTextY && directorTextY <= bounds.director.bottom);
        assert(faceRequests==8 && firstCardY>=20+size && firstCardY<height);
        assert(directorTextY>0 && firstFeedY<height);
        if (size==480) assert(directorX>width/2 && directorTextY<firstFeedY);
        else assert(directorX<width/2 && directorTextY<firstCardY && firstFeedY<height/10);
    }
    // Exercise all five slots against the live eight-card composition.
    // Oversized maps and mixed kill ages guard both sides of the screen.
    inspectingPanels=false;
    inspectLayout=true;
    suiteSight=true;
    victimKind=kKfVicHunter;
    for (HudSuite suite : {HudSuite::Regalia,HudSuite::Rush,HudSuite::Bloom}) {
        testSuites.active=suite;
        testSuites.profiles[int(suite)].mission=testSuites.profiles[int(suite)].siCount=true;
        testSuites.profiles[int(suite)].mask=kHudSuitePartsDefault;
        for (auto size : {SIZE{640,480}, SIZE{1280,720}, SIZE{1919,1079}, SIZE{2560,1440}, SIZE{3440,1440}}) {
            width=size.cx; height=size.cy;
            assert(HudSuitesBegin());
            const int before=uploads;
            if (suite==HudSuite::Bloom) {
                // The petal arc opens toward the sight. Its star travels
                // down the right rim, furthest from centre at half a clip.
                int x[3], y[3];
                for (int i=0; i<3; ++i) {
                    arcTips=0;
                    ammoGauge(50-i*25,50);
                    assert(arcTips==1 && tipX>width/2);
                    x[i]=tipX;
                    y[i]=tipY;
                }
                assert(x[1]>x[0] && x[1]>x[2] && abs(x[0]-x[2])<=1);
                assert(y[0]<y[1] && y[1]<y[2] && abs(y[1]-height/2)<=2);
            }
            for (int slot=0;slot<5;++slot) {
                leftMapSize=slot==1 || slot==3 ? height*4/9 : 0;
                leftMapY=height*(slot==3 ? 138 : 52)/1080;
                active=5+slot;
                killAge=slot*310;
                faceRequests=arcTips=portraits=itemRings=sights=feedIcons=0;
                assert(HudSuitesBegin());
                HudSuitesPaint();
                assert(faceRequests==8 && portraits==1 && feedIcons>=2 && sights==1);
                assert(arcTips==int(slot<2) && uploads==before);
                if(suite==HudSuite::Bloom) assert(itemRings==5);
            }
        }
    }
    // A low right map would put four feed rows over the tachometer or
    // magazine. Fit the list between the opposite header and the full
    // squad, then restore the right column when the map moves up.
    leftMapSize=0;
    mixedFeed=false;
    killAge=1300;
    active=5;
    for (auto suite : {HudSuite::Rush,HudSuite::Regalia}) {
        testSuites.active=suite;
        for (auto size : {SIZE{1920,1080},SIZE{640,360}}) {
            width=size.cx; height=size.cy;
            for (bool low : {true,false}) {
                rightMapY=low ? height/4 : height/50;
                firstCardY=firstFeedY=height;
                headerBottom=feedBottom=faceRequests=feedIcons=0;
                assert(HudSuitesBegin());
                HudSuitesPaint();
                assert(faceRequests==8 && feedIcons==4 && firstCardY<height);
                if (low) {
                    assert(feedX<width/2 && firstFeedY>headerBottom && feedBottom<firstCardY);
                } else {
                    assert(feedX>width/2 && firstFeedY>rightMapY+height*4/9);
                    assert(feedBottom<height-ui.px(201));
                }
            }
        }
    }
    rightMapY=0;
    mixedFeed=true;
    inspectLayout=false;
    width=1920; height=1080;
    active=5;
    // Exercise the actual game-field reader and the final UV draw. Keep a
    // talking human, an idle owner, a bot and a stale client index in view.
    leftMapSize=0;
    inspectingVoice=true;
    mixedFeed=false;
    for (auto& s : g_teamHudSlots) s={};
    for (int i=0;i<4;++i) {
        auto& s=g_teamHudSlots[i];
        s=m;
        s.ent=i+2; s.userid=i+102;
    }
    g_teamHudSlots[1].ent=24;
    g_teamHudSlots[1].idleOwnerUid=103;
    g_teamHudSlots[3].userid=70;
    const uint32_t remote=0x1e;
    const float until=43.f;
    memcpy(voiceStatus+0x284c,&until,sizeof(until));
    for (int index=1;index<int(HudSuite::Count);++index) {
        testSuites.active=HudSuite(index);
        int& parts=testSuites.profiles[int(testSuites.active)].mask;
        parts=1<<HudPartVoice;
        assert(HudSuitesBegin());
        int before=uploads;
        auto checkVoice=[&](int expected) {
            voiceDraws=voiceReads=playerReads=0;
            HudSuitesPaint();
            assert(voiceDraws==expected && uploads==before);
            assert(voiceReads==int(HudSuitePartEnabled(HudPartVoice)));
        };
        vox=0; voiceStatus[0x25]=1;
        memcpy(voiceStatus+0x10,&remote,sizeof(remote));
        checkVoice(3);
        assert(playerReads==4);
        parts|=1<<HudPartSelfOnly;
        checkVoice(1);
        assert(!playerReads);
        testPawn.team=1;
        g_teamHudSlots[1].idleOwnerUid=g_localUserId;
        assert(HudSuitesBegin());
        checkVoice(1);
        testPawn.team=2;
        g_teamHudSlots[1].idleOwnerUid=103;
        assert(HudSuitesBegin());
        parts=0;
        checkVoice(0);
        assert(!playerReads);
        parts=1<<HudPartVoice;
        vox=1; curTime=42.9f;
        checkVoice(3);
        curTime=until;
        checkVoice(2);
        curTime+=1;
        checkVoice(2);
        voiceStatus[0x25]=0;
        memset(voiceStatus+0x10,0,sizeof(remote));
        checkVoice(0);
        assert(!playerReads);
    }
    checkTactical();
    checkLoadoutIcons();
    checkStockDamageRecord();
    checkStockRecovery(30000);
    checkStockRecovery(0u - 2500u);  // first deadline at wrap
    checkStockRecovery(0u - 12500u); // second deadline at wrap
    checkStockSearchAtZero();
    checkStockProgress();
    GdiPlusShutdown();
    puts("PASS HUD suite layout, AA, gear, survivor ownership, stock progress takeover, independent feed, portrait fallback, victim colors and UI reload");
}
"""

if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-suites-") as folder:
        includes = "\n".join(f'#include "{source}"' for source in suite_sources())
        voice = (CORE / "hud/satellite/skeeto_voice_hud.cpp").read_text(encoding="utf-8-sig")
        fixture = FIXTURE.replace("__SUITE_SOURCES__", includes)
        gates = (CORE / "settings/skeeto_hud_gate_settings.cpp").read_text(encoding="utf-8-sig")
        fixture = fixture.replace("__CUSTOM_HIDDEN__", block(gates, r"^bool HudCustomHidden\("))
        panel = (CORE / "platform/skeeto_vgui_panel.cpp").read_text(encoding="utf-8-sig")
        bags = block(panel, r"^int HudVguiFillKids\(") + "\n" + panel[panel.index("static uint32_t HudVguiIdentityHash"):]
        fixture = fixture.replace("__PANEL_BAGS__", bags)
        compile_run(fixture.replace("__VOICE_READ__", block(voice, r"^VoiceSpeakers VoiceHudSpeakers\(")),
                    Path(folder), libs=["gdiplus.lib"], resources=("SKEETO_TACTICAL",))
