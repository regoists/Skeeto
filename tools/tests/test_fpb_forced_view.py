"""Exercise the real FPB Paint decision while Source controls the camera."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from test_support.harness import ROOT, block
from test_support.harness import compile_run


BOUNDARIES = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "view/skeeto_fpb_viewcompat.h"
#include "view/skeeto_fpb_profiles.h"


static DWORD g_paintTid=GetCurrentThreadId();
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{1}, {0}, {2}, {0}};
const PaintLocalPawn& g_paintPawn = testPawn;
static skeeto_fpb::Settings g_fpb{};
static skeeto_fpb::StudioInfo g_fpbStudio{};
static skeeto_fpb::dynamic::Track g_fpbTrack{};
static skeeto_fpb::viewcompat::CameraLatch g_fpbViewLatch{};
static skeeto_fpb::freecamerabody::Transition g_fpbCamTransition{};
static skeeto_fpb::viewcompat::Mode g_fpbViewMode{};
static float g_fpbViewHoriz, g_fpbViewEyeZ;
static int g_fpbShoulderCached;
static char g_fpbStatus[128];
static uint32_t g_fpbCamEpoch=1;
static bool g_fpbDecorate,g_fpbWorldBody,g_fpbGateOpen,g_fpbStudioHooked,g_freeCamFlying;
static void* g_fpbLocalEnt;
static float g_fpbViewOffset[3];
static bool g_fpbHaveViewOffset;
static skeeto_fpb::dynamic::Vec3 g_fpbMotionVelocity{};

static int g_offTongueOwner=4,g_offPounceAttacker=8,g_offJockeyAttacker=12;
static int g_offCarryAttacker=16,g_offPummelAttacker=20,g_offStaggerTimer=24,g_offOrigin=40,g_offViewOffset=52;
static int g_offFlags=64,g_offAbsVelocity=68,g_offTeam=80;
static int g_offUseAction=84,g_offUseActionOwner=88,g_offUseActionTarget=92,g_offReviveTarget=96;
static unsigned char pawn[112]{}, mate[112]{}, world[112]{};
static float clientTime=10.f;
static uint64_t viewTick=1000;
#define GetTickCount64() viewTick
static bool shoulder=false, cameraReady=true;
static skeeto_fpb::dynamic::Vec3 cameraEye{0.f,0.f,64.f};
static bool FpbWanted(){return true;}
static bool FreeCamSceneReady(){return true;}
static void* EntGet(int idx){return idx==1 ? pawn : idx==2 ? mate : idx==40 ? world : nullptr;}
static bool TestEntReadBlock(const void* ent,int offset,void* out,size_t size){
    const size_t bytes=ent==pawn ? sizeof(pawn) : ent==mate ? sizeof(mate) : ent==world ? sizeof(world) : 0;
    if(!bytes || offset<0 || size>bytes || (size_t)offset>bytes-size) return false;
    memcpy(out,(const unsigned char*)ent+offset,size);
    return true;
}
template<class T> static bool TestEntRead(const void* ent,int offset,T* out){
    return TestEntReadBlock(ent,offset,out,sizeof(T));
}
#define EntRead TestEntRead
#define EntReadBlock TestEntReadBlock
static int EntIndexFromHandle(int handle){
    if(handle==17 || handle==1 || handle==2 || handle==40) return handle;
    return 0;
}
static float EngClientCurTime(){return clientTime;}
static bool ScriptExtrasLocalOnLadder(){return false;}
static bool FpbShoulderThirdPerson(){return shoulder;}
static bool FpbSampleLiveCamera(skeeto_fpb::dynamic::CameraPose& pose){
    pose.eye=cameraEye;
    return cameraReady;
}
static bool FpbInstallStudioHook(){return g_fpbStudioHooked=true;}
static void FpbRemoveStudioHook(){g_fpbStudioHooked=false;}
static void FpbSetGate(bool enable){g_fpbGateOpen=enable;}
static void FpbResetTrack(){g_fpbTrack.Reset();++g_fpbCamEpoch;}
static skeeto_fpb::ProfileLibrary g_fpbProfiles{};
using FpbStudioFn=void(__thiscall*)(void*,void*,const void*,float(*)[3][4],float*,float*,const float*,int);
static int drawCalls=0;
static bool drewOriginal=false;
static float (*sourceBones)[3][4];
static void __fastcall RecordStudio(void*, void*, void*, const void*, float (*bones)[3][4],
    float*, float*, const float*, int) {
    ++drawCalls;
    drewOriginal=bones==sourceBones;
}
static FpbStudioFn g_fpbStudioOriginal=reinterpret_cast<FpbStudioFn>(&RecordStudio);
"""

CASES = r"""
static void CheckNative(){
    FpbPaintPump();
    assert(!g_fpbDecorate && !g_fpbGateOpen && !g_fpbLocalEnt);
}
static void CheckBody(){
    FpbPaintPump();
    assert(g_fpbDecorate && g_fpbGateOpen && g_fpbLocalEnt==pawn);
}
int main(){
    skeeto_fpb::Settings defaults{};
    assert(defaults.up==3.f && defaults.fallbackEyeHeight==5.f);
    defaults.up=5.f;
    skeeto_fpb::Normalize(defaults);
    assert(defaults.up==5.f); // Keep explicit saved offsets.
    using skeeto_fpb::viewcompat::CanDecorateCamera;
    skeeto_fpb::dynamic::CameraPose view{};
    float modelOrigin[]={10.f,20.f,32.f};
    float viewOffset[]={0.f,0.f,64.f};
    view.eye={11.f,19.f,96.f};
    assert(CanDecorateCamera(view,modelOrigin,viewOffset));
    view.eye={30.f,20.f,96.f};
    assert(!CanDecorateCamera(view,modelOrigin,viewOffset)); // Early pull-back, below the old 58-unit radius.
    view.eye={10.f,20.f,130.f};
    assert(!CanDecorateCamera(view,modelOrigin,viewOffset)); // A vertical camera transition is also outside eye space.
    view.eye={10.f,20.f,114.f};
    assert(!CanDecorateCamera(view,modelOrigin,viewOffset));
    assert(CanDecorateCamera(view,modelOrigin,viewOffset,{0.f,0.f,250.f}));
    view.eye={10.f,20.f,78.f};
    assert(CanDecorateCamera(view,modelOrigin,viewOffset,{0.f,0.f,-250.f}));
    view.eye={30.f,20.f,114.f};
    assert(!CanDecorateCamera(view,modelOrigin,viewOffset,{0.f,0.f,250.f}));
    view.eye={10.f,20.f,140.f};
    assert(!CanDecorateCamera(view,modelOrigin,viewOffset,{0.f,0.f,1000.f}));
    viewOffset[2]=28.f;
    view.eye={10.f,20.f,60.f};
    assert(CanDecorateCamera(view,modelOrigin,viewOffset)); // Follow current crouched eye height.
    assert(!CanDecorateCamera(view,modelOrigin,nullptr));

    g_fpb.thirdPersonCompat=false;
    CheckBody();
    const int live=17, stale=18, none=0;
    for(int offset : {g_offTongueOwner,g_offPounceAttacker,g_offJockeyAttacker,g_offCarryAttacker,g_offPummelAttacker}){
        memcpy(pawn+offset,&live,sizeof(live));
        CheckNative();
        memcpy(pawn+offset,&stale,sizeof(stale));
        CheckBody();
        memcpy(pawn+offset,&none,sizeof(none));
    }
    const float end=10.5f, expired=9.f, invalid=100.f;
    memcpy(pawn+g_offStaggerTimer+sizeof(float),&end,sizeof(end));
    CheckNative();
    g_freeCamFlying=true;
    CheckBody();
    assert(g_fpbWorldBody);
    g_freeCamFlying=false;
    memcpy(pawn+g_offStaggerTimer+sizeof(float),&expired,sizeof(expired));
    CheckBody();
    memcpy(pawn+g_offStaggerTimer+sizeof(float),&invalid,sizeof(invalid));
    CheckBody();
    const int survivorTeam=2, localHandle=1, mateHandle=2, worldHandle=40, healing=1;
    memcpy(pawn+g_offTeam,&survivorTeam,sizeof(survivorTeam));
    memcpy(mate+g_offTeam,&survivorTeam,sizeof(survivorTeam));
    memcpy(pawn+g_offUseAction,&healing,sizeof(healing));
    memcpy(pawn+g_offUseActionOwner,&localHandle,sizeof(localHandle));
    memcpy(pawn+g_offUseActionTarget,&localHandle,sizeof(localHandle));
    CheckNative(); // Self heal pulls the camera before the view leaves the eye.
    memcpy(pawn+g_offUseActionTarget,&mateHandle,sizeof(mateHandle));
    CheckNative(); // Healing a teammate uses the same pull-back.
    memcpy(pawn+g_offUseActionTarget,&worldHandle,sizeof(worldHandle));
    CheckBody(); // A world use target does not pull the survivor camera.
    memcpy(pawn+g_offUseActionOwner,&mateHandle,sizeof(mateHandle));
    memcpy(pawn+g_offUseActionTarget,&localHandle,sizeof(localHandle));
    CheckBody(); // The player being healed stays in first person.
    const int noneAction=0, noneHandle=0;
    memcpy(pawn+g_offUseAction,&noneAction,sizeof(noneAction));
    memcpy(pawn+g_offUseActionOwner,&noneHandle,sizeof(noneHandle));
    memcpy(pawn+g_offUseActionTarget,&noneHandle,sizeof(noneHandle));
    CheckBody();
    memcpy(pawn+g_offReviveTarget,&mateHandle,sizeof(mateHandle));
    CheckNative();
    memcpy(pawn+g_offReviveTarget,&noneHandle,sizeof(noneHandle));
    FpbPaintPump();
    viewTick+=110;
    CheckBody();
    g_fpb.thirdPersonCompat=true;
    const float eyeOffset[]={0.f,0.f,64.f};
    memcpy(pawn+g_offViewOffset,eyeOffset,sizeof(eyeOffset));
    shoulder=true;
    CheckNative();
    viewTick+=110;
    CheckBody(); // A stale shoulder flag cannot hide a confirmed first-person view.
    cameraEye={-45.f,0.f,64.f};
    CheckNative();
    cameraEye={0.f,0.f,64.f};
    shoulder=false;
    FpbPaintPump();
    assert(!g_fpbDecorate && !g_fpbGateOpen); // Existing first-person re-entry confirmation.
    viewTick+=110;
    CheckBody();
    const float jumpVelocity[]={0.f,0.f,250.f};
    memcpy(pawn+g_offAbsVelocity,jumpVelocity,sizeof(jumpVelocity));
    cameraEye={0.f,0.f,82.f};
    CheckBody();
    memcpy(pawn+g_offJockeyAttacker,&live,sizeof(live));
    CheckNative();
    memcpy(pawn+g_offJockeyAttacker,&none,sizeof(none));
    FpbPaintPump();
    viewTick+=110;
    CheckBody();
    cameraEye={-45.f,0.f,82.f};
    CheckNative();
    cameraEye={0.f,0.f,64.f};
    FpbPaintPump();
    viewTick+=110;
    CheckBody();
    const int onGround=1;
    memcpy(pawn+g_offFlags,&onGround,sizeof(onGround));
    cameraEye={0.f,0.f,82.f};
    CheckBody(); // A near mismatch alone cannot release the FPB gate.
    cameraEye={0.f,0.f,64.f};
    CheckBody();
    const float forwardVelocity[]={250.f,0.f,0.f};
    memcpy(pawn+g_offAbsVelocity,forwardVelocity,sizeof(forwardVelocity));
    cameraEye={18.f,0.f,64.f};
    CheckBody(); // Horizontal prediction persists across the grounded/airborne boundary.
    cameraEye={18.f,0.f,84.f};
    CheckBody(); // Ambiguous moving sample is not positive third-person evidence.

    alignas(4) unsigned char raw[0xa0]{}, info[28]{};
    const uint32_t magic=0x54534449u;
    const int count=1;
    memcpy(raw,&magic,sizeof(magic));
    memcpy(raw+0x9c,&count,sizeof(count));
    void* rawPtr=raw;
    void* renderable=pawn+4;
    memcpy(info,&rawPtr,sizeof(rawPtr));
    memcpy(info+24,&renderable,sizeof(renderable));
    g_fpbStudio.raw=raw;
    g_fpbStudio.count=1;
    g_fpb.hideHead=true;
    g_fpb.dynamicAnchor=false;
    float bones[1][3][4]={{{1,0,0,0},{0,1,0,0},{0,0,1,0}}};
    sourceBones=bones;
    const float origin[]={0.f,0.f,0.f};
    const auto Draw=[&](){
        drawCalls=0;
        Hooked_FpbStudio(nullptr,nullptr,nullptr,info,bones,nullptr,nullptr,origin,0);
    };
    Draw();
    assert(drawCalls==0); // Do not flash the untouched local model on an ambiguous jump frame.
    cameraReady=false;
    Draw();
    assert(drawCalls==0); // No valid view: do not draw an unmodified first-person body.
    cameraReady=true;
    g_fpbMotionVelocity={};
    Draw();
    assert(drawCalls==0); // The camera can advance before the velocity sample changes.
    g_fpbMotionVelocity={250.f,0.f,0.f};
    cameraEye={18.f,0.f,64.f};
    Draw();
    assert(drawCalls==1 && !drewOriginal);
    cameraEye={-85.f,0.f,64.f};
    Draw();
    assert(drawCalls==1 && drewOriginal); // Clear third-person camera before the next Paint.
    cameraEye={18.f,0.f,64.f};
    g_freeCamFlying=true;
    Draw();
    assert(drawCalls==1 && drewOriginal);
    g_freeCamFlying=false;
    renderable=pawn+8;
    memcpy(info+24,&renderable,sizeof(renderable));
    Draw();
    assert(drawCalls==1 && drewOriginal); // Other actors are untouched.
}
"""

if __name__ == "__main__":
    impl = (ROOT / "src/skeeto/core/view/skeeto_freecam_fpb.cpp").read_text(encoding="utf-8")
    functions = ""
    if re.search(r"^static bool FpbForcedThirdPerson\(", impl, re.M):
        functions += block(impl, r"^static bool FpbOffsetOk\(") + "\n"
        functions += block(impl, r"^static bool FpbHandleIsLocal\(") + "\n"
        functions += block(impl, r"^static bool FpbSurvivorHandle\(") + "\n"
        functions += block(impl, r"^static bool FpbForcedThirdPerson\(") + "\n"
    functions += block(impl, r"^static skeeto_fpb::viewcompat::Observation ObservePlayerView\(") + "\n"
    functions += block(impl, r"^void FpbPaintPump\(") + "\n"
    functions += block(impl, r"^static void __fastcall Hooked_FpbStudio\([^;]*\) \{") + "\n"
    with tempfile.TemporaryDirectory(prefix="skeeto-fpb-forced-view-") as temp:
        compile_run(BOUNDARIES + functions + CASES, Path(temp))
    print("PASS FPB Paint and Studio: prediction mismatch, airborne eye offset, forced control, FreeCam, and shoulder")
