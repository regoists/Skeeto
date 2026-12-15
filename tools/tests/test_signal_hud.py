"""Compile the actual SIGNAL renderer against a recording Surface."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import compile_run


FIXTURE = r"""
#include "hud/signal/skeeto_signal_hud.cpp"
#include <cassert>

const wchar_t* const g_uiEnglishText[] = {
#define SKEETO_UI(key, value) value,
#include "shared/skeeto_ui_en.inc"
#undef SKEETO_UI
};
bool g_optSignalHud, g_hudPostMissionQuiet, hidden, preview, quiet, observer, fail;
int width, height, active, magazineReads, atlasCreates, calls, epoch;
int g_offActiveWeapon = 8;
std::atomic<int> g_dbgLocalTeam{2};
TeamHudSlot g_teamHudLocal{}, g_teamHudSlots[kTeamHudMax]{};
char g_elimLastMap[64]="streets";
bool HudCustomHidden() { return hidden; }
bool HudLayoutSubPage() { return preview; }
bool IdleSwapHudQuietActive() { return quiet; }
bool TeamHudLocalIsSpectating() { return observer; }
int EngLocal() { return 1; }
void* EntGet(int) { return &g_teamHudLocal; }
bool MenuEnsureSurf() { return true; }
bool SurfUiFontsHeld() { return false; }
int SurfUiFontEpoch() { return epoch; }
int signal_art::Acquire() { ++atlasCreates; return 1; }
bool SurfGetScreenSize(int* w, int* h) { *w=width; *h=height; return true; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& f,int px,int,int,const char*) {
    f.linePx=std::max(12,px);
    return f.handle=f.linePx;
}
int SurfTextWFont(unsigned long f,const wchar_t* s) { return int(f*wcslen(s)); }
void SurfTextAt(unsigned long f,int x,int y,COLORREF,const wchar_t* s) {
    assert(x>=0 && y>=0 && x+SurfTextWFont(f,s)<=width && y+int(f)<=height);
}
void SurfColor(int,int,int,int) {}
void SurfFill(int,int,int,int) {}
void SurfDrawTextured(int,int,int,int,int) {}
bool SurfDrawTexturedUv(int x,int y,int r,int b,int id,float u,float v,float s,float t) {
    ++calls;
    assert(x>=0 && y>=0 && r<=width && b<=height && r>=x && b>=y);
    for (float uv : {u,v,s,t}) assert(uv>=0 && uv<=1);
    return !fail;
}
int TeamHudBindPlayerFace(uint32_t,int,bool) { return -1; }
const wchar_t* TeamHudCharName(int) { return L"Nick"; }
const wchar_t* TeamHudWepLabel(int) { return L"Equipment"; }
bool TeamHudTryDrawWepIconLetterbox(int,int,int,int,int,const char*) { return false; }
int TeamHudReadHandleIdx(void*,int) { return active; }
int TeamHudGunMaxClipKind(int k) { return k==TW_M16 || k==TW_Pistol ? 50 : 0; }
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
HudInfectedCounts SiPresenceHudCounts() { return {12,4,-1}; }
bool KillFeedRecent(int i,DWORD,KillFeedEntry& row) {
    row={L"一位名字非常长的玩家",L"HUNTER",i==0?0u:4999u,TW_M16,!i,true,true};
    return true;
}

int main() {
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
    assert(!SignalHudBegin() && !SignalHudReplacingStock());
    g_optSignalHud=true;
    for (auto gate : {&hidden,&preview,&quiet,&observer,&g_hudPostMissionQuiet,&m.dead}) {
        *gate=true;
        assert(!SignalHudBegin());
        *gate=false;
    }
    m.sampledPawn=nullptr;
    assert(!SignalHudBegin() && !atlasCreates);
    m.sampledPawn=EntGet(1);
    for (auto size : {SIZE{1024,768},SIZE{1280,720},SIZE{1680,945},SIZE{2560,1080}}) {
        width=size.cx; height=size.cy;
        SignalHudReset();
        g_uiEnglish=width==1024;
        for (active=5; active<=10; ++active) {
            magazineReads=calls=0;
            assert(SignalHudBegin());
            SignalHudPaint();
            assert(SignalHudReplacingStock() && calls>0 && calls<200);
            assert(magazineReads==int(active<=6));
        }
    }
    hidden=true;
    assert(!SignalHudReplacingStock());
    hidden=false;
    fail=true;
    assert(SignalHudBegin());
    SignalHudPaint();
    assert(!SignalHudReplacingStock() && !SignalHudBegin());
    fail=false; ++epoch;
    assert(SignalHudBegin());
    SignalHudPaint();
    SignalHudReset();
    assert(!SignalHudReplacingStock());
    puts("PASS SIGNAL layout, survivor ownership, gear, suppression and UI reload");
}
"""

if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-signal-") as folder:
        compile_run(FIXTURE, Path(folder))
