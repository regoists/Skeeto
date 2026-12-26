"""Compile the actual HUD suite runtime and all suites against a recording Surface."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_hud_suite_draws import suite_sources
from test_support.harness import compile_run, block, CORE


FIXTURE = r"""
#define NOMINMAX
#include <Windows.h>
__SUITE_SOURCES__
#include <cassert>
using namespace hud_suite;

#include "shared/skeeto_ui_text.cpp"
HudSuite g_hudSuite=HudSuite::Off;
HudSuiteOptions g_hudSuiteOptions[int(HudSuite::Count)];
static bool isSuite(HudSuite id) { return ui.atlas && ui.atlas->art==&FindSuite(id)->art(); }
static bool isPrint() { return isSuite(HudSuite::DeadPrint); }
static bool isOrbit() { return isSuite(HudSuite::Orbit); }
static bool isKoi() { return isSuite(HudSuite::Koi); }
bool g_hudPostMissionQuiet, hidden, preview, quiet, observer, fail;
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
std::atomic<int> g_dbgLocalTeam{2}, g_dbgLifeState{0};
// Stands in for the gather owner: the fixture writes its storage, consumers see the const views.
static TeamHudSlot s_teamHudLocal{}, s_teamHudSlots[kTeamHudMax]{};
const TeamHudSlot& g_teamHudLocal = s_teamHudLocal;
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax] = s_teamHudSlots;
#define g_teamHudLocal s_teamHudLocal
#define g_teamHudSlots s_teamHudSlots
char g_elimLastMap[64]="streets";
bool HudCustomHidden() { return hidden; }
bool HudLayoutSubPage() { return preview; }
bool IdleSwapHudQuietActive() { return quiet; }
bool TeamHudLocalIsSpectating() { return observer; }
int EngLocal() { return 1; }
bool inspectingVoice;
int voiceReads, voiceDraws, playerReads, vox;
float curTime;
unsigned char voiceStatus[0x2850]{};
void* VoiceHudMgr() { ++voiceReads; return voiceStatus; }
int CvarGetIntRange(const char* key, int, int, int) { assert(!strcmp(key,"voice_vox")); return vox; }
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
void XhairGdiplusInit() {}
XhairGdiBorrow::XhairGdiBorrow():live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
int __fastcall FakeCreate(void*,void*,bool procedural) {
    assert(procedural);
    return ++atlasCreates;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&FakeCreate),g_surf};
}
void SurfSetTextureRGBA(int,const unsigned char* rgba,int w,int h,int) {
    ++uploads;
    textureW=w; textureH=h;
    Atlas check{};
    check.art=&FindSuite(g_hudSuite)->art();
    check.width=w; check.height=h;
    assert(Pack(check,ui.scale));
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
    if (width==1920) headMasks[int(g_hudSuite)]=fingerprint;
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
            deadMasks[int(g_hudSuite)]=fingerprint;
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
        counterMasks[int(g_hudSuite)]=fingerprint;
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
                   check.marks[g_hudSuite>=HudSuite::Vesper ? int(ArcBase) : g_hudSuite==HudSuite::Koi ? int(koi_suite::KoiSeal) : isOrbit() ? int(orbit_suite::OrbitDial)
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
bool SurfTryTextureSize(int,int* w,int* h) { *w=textureW; *h=textureH; return true; }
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
void SurfFill(int,int,int,int) {}
void SurfDrawTextured(int x,int y,int r,int b,int id) {
    if (inspectLayout) {
        assert(id==97 && x>=0 && r<=width && y>height/2 && b<=height);
        ++portraits;
        return;
    }
    assert(id==97 && x<width/2 && (isKoi() ? y>height*2/3 : y>height*3/4));
    ++portraits;
}
bool SurfDrawTexturedUv(int x,int y,int r,int b,int id,float u,float v,float s,float t) {
    ++calls;
    assert(x>=0 && y>=0 && r<=width && b<=height && r>=x && b>=y);
    for (float uv : {u,v,s,t}) assert(uv>=0 && uv<=1);
    // Reconstruct the sampled span after the Source half-texel inset.
    const int sx=int(.5f+u*(textureW-1)+.1f), sy=int(.5f+v*(textureH-1)+.1f);
    const auto& map=*ui.atlas;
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
        if (g_hudSuite==HudSuite::Bloom && mark(bloom_suite::Wreath) && x>width*3/4) {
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
            if (y<height/3 && (g_hudSuite==HudSuite::Vesper ? x==0 : r>width*2/5 && x<width*3/5)) {
                ++headerPanels;
                if (g_hudSuite!=HudSuite::Vesper) assert(abs(x+r-width)<=3);
            }
            if (g_hudSuite==HudSuite::Relay && y>height*2/3) ++consolePanels;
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
int TeamHudBindPlayerFace(uint32_t account,int,bool) {
    if (HudSuitePartEnabled(HudPartSelfOnly)) assert(ui.self && account==ui.self->steamAccount);
    ++faceRequests;
    return -1;
}
const wchar_t* TeamHudCharName(int) { return L"Nick"; }
const wchar_t* TeamHudWepLabel(int) { return L"Equipment"; }
bool TeamHudTryDrawWepIconLetterbox(int,int,int,int,int,const char*) { return false; }
int TeamHudReadHandleIdx(void*,int) { return active; }
int WepClipCapResolve(int id, int kind) { return id==5 && kind==TW_M16 ? 80 : id==6 && kind==TW_Pistol ? 25 : 0; }
void TeamHudReadGunAmmo(void*,int id,int,int* clip,int* reserve) {
    ++magazineReads;
    assert(id==active && (id==5 || id==6));
    *clip=150;
    if (reserve) *reserve=9999;
}
float LocalHorizSpeed() { return 218; }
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

int main() {
    for (auto& options : g_hudSuiteOptions) options.mask=kHudSuitePartsAll;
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
    ULONG_PTR token;
    Gdiplus::GdiplusStartupInput startup;
    assert(Gdiplus::GdiplusStartup(&token,&startup,nullptr)==Gdiplus::Ok);
    auto& m=g_teamHudLocal;
    m.ent=1; m.present=m.nadeValid=true; m.sampledPawn=EntGet(1);
    m.maxHp=100; m.hp=91; m.tempHp=8; m.revive=-1;
    m.wep=TW_M16; m.priWepIdx=5; m.side=TW_Pistol; m.sideWepIdx=6;
    m.nade=TW_Bile; m.nadeIdx=7; m.kit=TW_Kit; m.kitIdx=8; m.pills=TW_Pills; m.pillsIdx=9;
    wcscpy(m.name,L"一位名字非常长的玩家");
    for (auto& s : g_teamHudSlots) s=m;
    g_teamHudSlots[0].third=true;
    g_teamHudSlots[1].incap=true;
    g_teamHudSlots[2].revive=.5f;
    assert(!HudSuitesBegin() && !HudSuitesReplacingStock());
    g_hudSuite=HudSuite::Signal;
    for (auto gate : {&hidden,&preview,&quiet,&observer,&g_hudPostMissionQuiet,&m.dead}) {
        *gate=true;
        assert(!HudSuitesBegin());
        *gate=false;
    }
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
    HudSuiteSiCountFlag(HudSuite::Signal)=false;
    legendDraws=0;
    directorTextY=-1;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!legendDraws);
    assert(directorTextY>=0 && directorTextY<signalDirectorY);
    HudSuiteSiCountFlag(HudSuite::Signal)=true;
    HudSuiteMissionFlag(HudSuite::Signal)=false;
    backgrounds=0;
    HudSuitesPaint();
    assert(!backgrounds);
    HudSuiteMissionFlag(HudSuite::Signal)=true;
    arcs=elimLines=portraits=feedIcons=killTitles=lookups=0;
    HudSuiteMask(HudSuite::Signal)=0;
    active=5;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!arcs && !elimLines && !killTitles);
    assert(!HudSuitesNeedKillFeed() && !lookups && !feedIcons && !portraits);
    HudSuiteMask(HudSuite::Signal)=1<<HudPartAnnouncement;
    dispatches();
    assert(HudSuitesNeedKillFeed() && !feedIcons && portraits==1);
    HudSuiteMask(HudSuite::Signal)=1<<HudPartFeed;
    dispatches();
    assert(HudSuitesNeedKillFeed() && feedIcons==4 && portraits==1);
    HudSuiteMask(HudSuite::Signal)=kHudSuitePartsAll;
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
    HudSuiteMask(HudSuite::Signal)=kHudSuitePartsAll;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(arcs==2);
    g_dbgLocalTeam=1;
    assert(!HudSuitesBegin());
    g_teamHudSlots[1].idleOwnerUid=g_localUserId;
    assert(HudSuitesBegin() && ui.self==&g_teamHudSlots[1]);
    HudSuitesPaint();
    g_dbgLocalTeam=2;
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
    g_hudSuite=HudSuite::DeadPrint;
    HudSuiteMask(HudSuite::Signal)=0;
    assert(!HudSuitesReplacingStock());
    for (auto size : {SIZE{640,480}, SIZE{800,600}, SIZE{1024,768}, SIZE{1280,720}, SIZE{2560,1440}, SIZE{3440,1440}, SIZE{3840,2160}}) {
        width=size.cx; height=size.cy;
        for (active=5;active<=10;++active) {
            HudSuiteMask(HudSuite::DeadPrint)=kHudSuitePartsAll;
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
            HudSuiteMask(HudSuite::DeadPrint)=0;
            calls=arcs=elimLines=feedIcons=portraits=lookups=0;
            assert(HudSuitesBegin());
            HudSuitesPaint();
            assert(!HudSuitesNeedKillFeed() && !arcs && !elimLines && !lookups && !portraits);
            assert(before==uploads);
        }
    }
    HudSuiteMask(HudSuite::DeadPrint)=1<<HudPartAnnouncement;
    portraits=feedIcons=0;
    dispatches();
    assert(HudSuitesNeedKillFeed() && portraits==1 && !feedIcons);
    HudSuiteMask(HudSuite::DeadPrint)=1<<HudPartFeed;
    dispatches();
    assert(HudSuitesNeedKillFeed() && portraits==1 && feedIcons==4);
    fail=true;
    assert(HudSuitesBegin());
    HudSuitesPaint();
    assert(!HudSuitesReplacingStock() && !HudSuitesBegin());
    fail=false;
    g_hudSuite=HudSuite::Signal;
    assert(HudSuitesBegin() && isSuite(HudSuite::Signal) && atlasCreates==2);
    HudSuitesPaint();
    assert(HudSuitesReplacingStock() && !HudSuitesNeedKillFeed());
    ++epoch; // Recover from the failed print upload above.
    for (auto suite : {HudSuite::Koi,HudSuite::Orbit}) {
        g_hudSuite=suite;
        assert(!HudSuitesReplacingStock());
        for (auto size : {SIZE{640,480},SIZE{800,600},SIZE{1280,720},SIZE{2560,1440},SIZE{3440,1440},SIZE{3840,2160}}) {
            width=size.cx; height=size.cy;
            for (active=5;active<=10;++active) {
                HudSuiteMask(suite)=kHudSuitePartsAll;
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
                HudSuiteMask(suite)=0;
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
        g_hudSuite=suite;
        HudSuiteMask(HudSuite::Koi)=HudSuiteMask(HudSuite::Orbit)=kHudSuitePartsAll;
        HudSuiteMask(HudSuite::DeadPrint)=HudSuiteMask(HudSuite::Signal)=kHudSuitePartsAll;
        observer=true;
        g_dbgLifeState=2;
        m.present=m.nadeValid=false;
        m.sampledPawn=nullptr;
        fishDraws=wakes=magazineReads=elimLines=0;
        assert(HudSuitesBegin() && !ui.self);
        HudSuitesPaint();
        assert(HudSuitesReplacingStock() && !HudSuitesReplacingWeapon());
        assert(!magazineReads && !fishDraws && !wakes && elimLines==5 && HudSuitesNeedKillFeed());
        g_dbgLifeState=0;
        observer=false;
        m.present=m.nadeValid=true;
        m.sampledPawn=EntGet(1);
        assert(HudSuitesBegin() && ui.self==&m);
        HudSuitesPaint();
        assert(HudSuitesReplacingWeapon());
        m.steamAccount=42;
        for (int i=0;i<3;++i) g_teamHudSlots[i].steamAccount=100+i;
        HudSuiteMask(suite)|=1<<HudPartSelfOnly;
        faceRequests=elimLines=mounts=fishDraws=0;
        assert(HudSuitesBegin() && ui.self==&m);
        HudSuitesPaint();
        assert(HudSuitesReplacingWeapon() && elimLines==5 && HudSuitesNeedKillFeed());
        assert(faceRequests==int(suite==HudSuite::Signal || suite==HudSuite::DeadPrint));
        if (isKoi()) assert(!mounts && fishDraws==1 && koi_suite::page.roster==0);
        if (isPrint()) assert(dead_print_suite::page.directorY==39);
        faceRequests=elimLines=0;
        g_dbgLifeState=2;
        assert(HudSuitesBegin() && !ui.self);
        HudSuitesPaint();
        assert(!faceRequests && !HudSuitesReplacingWeapon() && elimLines==5);
        g_dbgLifeState=0;
        g_dbgLocalTeam=1;
        g_teamHudSlots[1].idleOwnerUid=g_localUserId;
        assert(HudSuitesBegin() && ui.self==&g_teamHudSlots[1]);
        HudSuitesPaint();
        assert(faceRequests==int(suite==HudSuite::Signal || suite==HudSuite::DeadPrint));
        g_dbgLocalTeam=2;
        HudSuiteMask(suite)&=~(1<<HudPartSelfOnly);
        faceRequests=0;
        assert(HudSuitesBegin());
        HudSuitesPaint();
        assert(faceRequests>=3);
    }
    width=1920; height=1080;
    for (auto suite : {HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi}) {
        g_hudSuite=suite;
        HudSuiteMask(suite)=kHudSuitePartsAll;
        HudSuiteSiCountFlag(suite)=true;
        assert(HudSuitesBegin());
        directorTextY=-1;
        HudSuitesPaint();
        const int directorOn=directorTextY;
        assert(directorOn>=0);
        HudSuiteSiCountFlag(suite)=false;
        assert(HudSuitesBegin());
        directorTextY=-1;
        HudSuitesPaint();
        if (suite==HudSuite::DeadPrint) assert(directorTextY==directorOn);
        else assert(directorTextY>=0 && directorTextY<directorOn);
        HudSuiteSiCountFlag(suite)=true;
        if (suite==HudSuite::Orbit) {
            HudSuiteMask(suite)=kHudSuitePartsAll & ~(1<<HudPartKills);
            assert(HudSuitesBegin());
            directorTextY=-1;
            HudSuitesPaint();
            const int killsOff=directorTextY;
            HudSuiteSiCountFlag(suite)=false;
            assert(HudSuitesBegin());
            directorTextY=-1;
            HudSuitesPaint();
            assert(directorTextY>=0 && directorTextY<killsOff);
            assert(directorTextY==ui.px(orbit_suite::page.drop+143-6));
            HudSuiteSiCountFlag(suite)=true;
            HudSuiteMask(suite)=kHudSuitePartsAll;
        }
    }
    for (int index=1;index<int(HudSuite::Count);++index) {
        const auto suite=HudSuite(index);
        g_hudSuite=suite;
        HudSuiteMask(suite)=1<<HudPartReticle;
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
            HudSuiteMask(suite)=0;
            assert(HudSuitesBegin());
            reticle();
            assert(sights==1);
            HudSuiteMask(suite)=1<<HudPartReticle;
            assert(HudSuitesBegin());
            reticle();
            assert(sights==2 && uploads==before);
        }
    }
    for (auto suite : {HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi}) {
        g_hudSuite=suite;
        HudSuiteMask(suite)=1<<HudPartFeed;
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
        g_hudSuite=suite;
        HudSuiteMask(suite)=1<<HudPartAnnouncement;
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
        g_hudSuite=suite;
        for (auto size : {SIZE{1024,768},SIZE{2560,1440},SIZE{3440,1440}}) {
            width=size.cx; height=size.cy;
            for (int mask=0;mask<8;++mask) {
                HudSuiteMissionFlag(suite)=bool(mask&1);
                HudSuiteSiCountFlag(suite)=bool(mask&2);
                HudSuiteMask(suite)=(1<<HudPartSelfOnly) | ((mask&4) ?
                    (1<<(suite==HudSuite::Soda ? HudPartKills : HudPartDirector)) : 0);
                headerPanels=consolePanels=0;
                assert(HudSuitesBegin());
                HudSuitesPaint();
                assert(headerPanels==int((mask & (suite==HudSuite::Soda ? 5 : 7))!=0));
                if (suite==HudSuite::Relay) assert(consolePanels==1);
            }
        }
    }
    // A full upper-left map and eight survivors leave too little room for
    // the VESPER chapter and director above the cards. Reclaim the left
    // corner once the map shrinks without leaving a gap above the feed.
    width=1920; height=1080;
    g_hudSuite=HudSuite::Vesper;
    HudSuiteMask(g_hudSuite)=(1<<HudPartDirector)|(1<<HudPartFeed)|(1<<HudPartKills);
    for (auto& s : g_teamHudSlots) s=m;
    mixedFeed=true;
    for (int size : {480,240}) {
        leftMapSize=size;
        firstCardY=firstFeedY=height;
        directorX=directorTextY=-1;
        faceRequests=0;
        assert(HudSuitesBegin());
        HudSuitesPaint();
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
        g_hudSuite=suite;
        HudSuiteMissionFlag(suite)=HudSuiteSiCountFlag(suite)=true;
        HudSuiteMask(suite)=kHudSuitePartsDefault;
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
        g_hudSuite=suite;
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
        g_hudSuite=HudSuite(index);
        int& parts=HudSuiteMask(g_hudSuite);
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
        g_dbgLocalTeam=1;
        g_teamHudSlots[1].idleOwnerUid=g_localUserId;
        assert(HudSuitesBegin());
        checkVoice(1);
        g_dbgLocalTeam=2;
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
    Gdiplus::GdiplusShutdown(token);
    puts("PASS HUD suite layout, AA, gear, survivor ownership, independent feed, portrait fallback, victim colors and UI reload");
}
"""

if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-suites-") as folder:
        includes = "\n".join(f'#include "{source}"' for source in suite_sources())
        voice = (CORE / "hud/satellite/skeeto_voice_hud.cpp").read_text(encoding="utf-8-sig")
        fixture = FIXTURE.replace("__SUITE_SOURCES__", includes)
        compile_run(fixture.replace("__VOICE_READ__", block(voice, r"^VoiceSpeakers VoiceHudSpeakers\(")),
                    Path(folder), libs=["gdiplus.lib"])
