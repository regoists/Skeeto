"""Run the production TPS geometry and command shaping in an MSVC x86 harness.

The fixtures check actual aim/movement results, including near walls and yaw wrap.
They do not substitute for a running L4D2 camera or remote server acceptance.
"""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
import re
import check_ui_text
from skeeto_core_paths import locate


HOOK_BOUNDARIES = r'''
enum class TpsAimState { Off, Waiting, Unsupported, Conflict, FirstPerson, Paused, Active, NoRay, Guarding, Recovering, Obstructed };
using DWORD=unsigned;
static TpsAimState g_tpsAimState=TpsAimState::Off;
static std::atomic<void*> g_tpsAimOriginal{nullptr};
static unsigned g_paintTid=7;
static void* g_tpsAimMode=(void*)1234;
enum class ClientModeState { Waiting, Ready, Unsupported, Conflict };
static struct { ClientModeState state=ClientModeState::Ready; } g_input;
static int g_offTpsMoveType=0x144;
static bool g_optClientTpsAim=true;
static bool g_optClientTpsAimAac=true;
static bool g_optFreeCam=false,g_freeCamFlying=false;
static unsigned flightCalls=0;
static bool FreeCamSceneReady() { return true; }
static void FreeCamEndSession() { assert(false); }
static void FreeCamApplyCreateMove(void*) { ++flightCalls; }
static void* TpsAimPrimaryMode() { return (void*)1234; }
static std::atomic<bool> g_run{true},g_tpsAimResetRequested{false};
struct TpsAimLastCommand {
    void* pointer=nullptr; TpsAimCommandPrefix raw{}, shaped{}; unsigned long at=0; bool valid=false;
    float eye[3]{},point[3]{};
};
static TpsAimLastCommand g_tpsAimLast;
// Same sight line as the synthetic target, with the camera behind the eye.
static struct { float camera[3]{-40,8,-2}; bool valid=true; } g_tpsAimPose;
static TpsAimAacState g_tpsAimAac;
static unsigned g_tpsAimAacLimited=0,g_tpsAimAacBlocked=0;
static unsigned g_tpsAimCommands=0,g_tpsAimApplied=0;
static std::atomic<unsigned> g_tpsAimInputThread{0},g_tpsAimForeignCalls{0};
static bool scene=true,loading=false,gameUi=false,third=true,pawn=true,ray=true,obstruction=false,policy=true,upstreamResult=true;
static bool idleBusy=false;
static bool IdleViewRestoreBusy(){return idleBusy;}
static std::atomic<bool> g_hudPostMissionQuiet{false},g_mapEnterGameThreadResetPending{false},g_xhairHideScene{false};
static XhairSettings fixtureXhair;
const XhairSettings& g_xhairSettings = fixtureXhair;
static unsigned thread=7,tick=12,upstreamCalls=0,traceCalls=0,viewCalls=0;
static float target[3]={100,-20,5},lastView[3]{};
static unsigned GetCurrentThreadId() { return thread; }
static unsigned GetTickCount() { return tick; }
static bool SkeetoFeaturesOn() { return policy; }
static bool TpsAimReadable(const void* p,size_t) { return p!=nullptr; }
static void TpsAimClear() {
    g_tpsAimLast=TpsAimLastCommand{};
    if (g_optClientTpsAimAac) {
        if (!g_tpsAimAac.interrupted) g_tpsAimAac.Suspend(GetTickCount());
    } else g_tpsAimAac=TpsAimAacState{};
}
static bool ShoulderRequested() { return third; }
static void* TpsAimLocalPawn(float* eye) { eye[0]=eye[1]=eye[2]=0;return pawn?(void*)5678:nullptr; }
static bool TpsAimCenterPoint(void*,const float*,float* point,bool* obstructed=nullptr) { ++traceCalls;if(obstructed)*obstructed=obstruction;std::memcpy(point,target,sizeof(target));return ray; }
static void EngSetViewAngles(const float* a) { ++viewCalls;std::memcpy(lastView,a,sizeof(lastView)); }
static void* g_engine=(void*)9876;
static void* g_entlist=(void*)1;
static void* g_trace=(void*)1;
static bool EngInGame() { return scene; }
static bool EngDrawingLoading() { return loading; }
static bool EngGameUiVisible() { return gameUi; }
static void* VGet(void*,int) { return (void*)1; }
static bool IsExec(void*) { return true; }
static bool __fastcall upstream(void*,void*,float,void*) { ++upstreamCalls;return upstreamResult; }
'''

DRAW_BOUNDARIES = r'''
static XhairDrawing g_hudXhairDrawing{};
static int g_hudXhairWin=0,g_hudXhairId=99;
static bool g_hudXhairOk=false,g_hudXhairAttempted=false,bakeResult=false;
static float g_hudXhairUv=1;
static int drawHeight=720,styleIndex=3,windowSize=64,bakes=0,fallbacks=0,textures=0;
static bool suppressed=false,surfaceReady=true,screenReady=true;
static bool SkeetoXhairSuppressed() { return suppressed; }
static bool MenuEnsureSurf() { return surfaceReady; }
static bool SurfGetScreenSize(int* w,int* h) { *w=1280;*h=drawHeight;return screenReady; }
XhairStaticStyle XhairReadStaticStyle() {
    XhairStaticStyle value{};
    value.index=static_cast<unsigned char>(styleIndex);
    value.enabled=fixtureXhair.enabled;
    return value;
}
int XhairDrawing::WindowSize() const { return windowSize; }
static bool XhairBakeHudTexture(const XhairDrawing& drawing,int win) {
    assert(drawing.height==drawHeight && drawing.style.index==styleIndex && win==windowSize);
    ++bakes;return bakeResult;
}
static void SurfColor(int,int,int,int) {}
static int centerLines=0;
static void SurfLine(int,int,int,int) { ++centerLines; }
static std::atomic<bool> g_tpsAimCenterVisible{false};
static bool suiteActive=false;
static bool XhairSuiteActive() { return suiteActive; }
static bool HudSuitesReplacingWeapon() { return true; }
static void SurfDrawTexturedUv(int,int,int,int,int,float,float,float,float) { ++textures; }
static void XhairDrawHudFallback(const XhairDrawing&,int,int) { ++fallbacks; }
static int g_hudXhairIds[5]={-1,-1,-1,-1,-1},allocatedIds=0;
static bool g_hudXhairLoggedFail=false;
static int createId(void*,bool) { return ++allocatedIds; }
static struct { decltype(&createId) create; void* surface; } factory{createId,(void*)1};
static void Log(const char*,int) {}
'''

CASES = r'''
static bool near(float a, float b, float eps=0.001f) { return std::fabs(a-b)<eps; }
static int viewWrites=0;
static float keptView[3]{};
static void keepView(const float* a) { ++viewWrites;std::memcpy(keptView,a,sizeof(keptView)); }
int main() {
    float eye[3]={0,0,0}, angles[3]={0,0,0}, out[3]={99,99,99};
    float point[3]={100,-20,5};
    assert(TpsAimAnglesToPoint(eye,point,angles,out));
    // Hand-derived atan2(-20,100) and -atan2(5,sqrt(100^2+20^2)).
    assert(near(out[0],-2.806370f) && near(out[1],-11.309932f) && out[2]==0);
    point[0]=10; point[1]=-20; point[2]=0;
    assert(TpsAimAnglesToPoint(eye,point,angles,out));
    assert(near(out[1],-63.434949f)); // no arbitrary 10-degree cap near cover
    point[0]=-10; point[1]=point[2]=0;
    const float cameraForward[3]={1,0,0};
    assert(!TpsAimPointAheadOfEye(eye,point,cameraForward)); // cover behind the eyes
    assert(TpsAimAnglesToPoint(eye,point,angles,out)); // geometry itself has no arbitrary turn cap
    angles[1]=179;point[0]=100;
    assert(TpsAimPointAheadOfEye(eye,point,cameraForward));
    assert(TpsAimAnglesToPoint(eye,point,angles,out)&&near(out[1],0)); // native camera lag during a fast turn
    angles[1]=0;
    point[0]=point[1]=point[2]=0;
    assert(!TpsAimAnglesToPoint(eye,point,angles,out));
    point[0]=std::numeric_limits<float>::quiet_NaN();
    assert(!TpsAimAnglesToPoint(eye,point,angles,out));
    point[0]=std::numeric_limits<float>::infinity();
    assert(!TpsAimAnglesToPoint(eye,point,angles,out));
    angles[1]=179; point[0]=-100; point[1]=-1.745506f; point[2]=0;
    assert(TpsAimAnglesToPoint(eye,point,angles,out));
    assert(near(out[1],-179.f)); // normalize across the +/-180 seam

    const float moves[][2]={{450,0},{0,450},{450,450},{-225,120},{0,0}};
    const float turns[][2]={{0,90},{179,-179},{-90,90},{23,17},{0,-63.434949f}};
    for(auto& move:moves) for(auto& turn:turns) {
        float f=move[0],s=move[1];
        assert(TpsAimPreserveMovement(turn[0],turn[1],&f,&s));
        const double oldYaw=turn[0]*3.141592653589793/180.0;
        const double newYaw=turn[1]*3.141592653589793/180.0;
        // An independent world-space reconstruction, not the shaping formula.
        assert(std::fabs((move[0]*std::cos(oldYaw)+move[1]*std::sin(oldYaw))
            -(f*std::cos(newYaw)+s*std::sin(newYaw)))<0.0003);
        assert(std::fabs((move[0]*std::sin(oldYaw)-move[1]*std::cos(oldYaw))
            -(f*std::sin(newYaw)-s*std::cos(newYaw)))<0.0003);
    }
    float f=450,s=0;
    assert(TpsAimPreserveMovement(0,90,&f,&s));
    assert(near(f,0) && near(s,450));
    f=std::numeric_limits<float>::quiet_NaN();s=12;
    assert(!TpsAimPreserveMovement(0,90,&f,&s) && s==12);

    // Native shoulder projection: the three independent projection rows recover
    // the exact camera origin and forward even when FOV/aspect scaling changes.
    const float matrix[4][4]={{0,-1,0,-20},{0,0,1,-69},{0,0,0,0},{1,0,0,40}};
    float camera[3]{},direction[3]{};
    assert(TpsAimCameraFromMatrix(matrix,camera,direction));
    assert(near(camera[0],-40)&&near(camera[1],-20)&&near(camera[2],69));
    assert(near(direction[0],1)&&near(direction[1],0)&&near(direction[2],0));
    for(float scale:{0.3f,1.f,2.4f}) {
        float m[4][4];std::memcpy(m,matrix,sizeof(m));
        for(int j=0;j<4;++j){m[0][j]*=scale;m[1][j]*=scale*1.7f;}
        assert(TpsAimCameraFromMatrix(m,camera,direction));
        assert(near(camera[0],-40)&&near(camera[1],-20)&&near(camera[2],69));
    }
    float broken[4][4]{};
    assert(!TpsAimCameraFromMatrix(broken,camera,direction));
    broken[0][0]=std::numeric_limits<float>::infinity();
    assert(!TpsAimCameraFromMatrix(broken,camera,direction));
    TpsAimCommandPrefix cmd{};
    cmd.vtable=0x12345678;cmd.number=31;cmd.tick=99;cmd.buttons=0x8001;
    cmd.forward=450;cmd.side=100;cmd.up=12;cmd.angles[2]=0;
    TpsAimCommandPrefix saved=cmd;
    angles[0]=angles[1]=angles[2]=0;
    point[0]=100;point[1]=-20;point[2]=5;
    assert(TpsAimShapeCommand(&cmd,eye,point));
    assert(near(cmd.angles[1],-11.309932f));
    assert(cmd.number==saved.number&&cmd.tick==saved.tick&&cmd.buttons==saved.buttons
        &&cmd.vtable==saved.vtable&&cmd.up==saved.up);
    saved=cmd;cmd.number=0;saved.number=0;
    assert(!TpsAimShapeCommand(&cmd,eye,point));
    assert(std::memcmp(&cmd,&saved,sizeof(cmd))==0);
    cmd.number=32;cmd.side=std::numeric_limits<float>::infinity();saved=cmd;
    assert(!TpsAimShapeCommand(&cmd,eye,point));
    assert(std::memcmp(&cmd,&saved,sizeof(cmd))==0); // failure is atomic
    cmd=saved;cmd.number=33;cmd.side=100;cmd.angles[0]=cmd.angles[1]=0;
    saved=cmd;bool applied=false;
    assert(!TpsAimCommitCommand(&cmd,eye,point,true,keepView,&applied));
    assert(applied && viewWrites==1 && keptView[0]==saved.angles[0]
        && keptView[1]==saved.angles[1] && near(cmd.angles[1],-11.309932f));
    cmd=saved;applied=false;
    assert(!TpsAimCommitCommand(&cmd,eye,point,false,keepView,&applied));
    assert(applied && viewWrites==1); // upstream false already owns camera handling
    cmd=saved;cmd.number=0;saved=cmd;applied=false;
    assert(TpsAimCommitCommand(&cmd,eye,point,true,keepView,&applied));
    assert(!applied && viewWrites==1 && std::memcmp(&cmd,&saved,sizeof(cmd))==0);
    cmd.number=34;saved=cmd;applied=false;
    assert(TpsAimCommitCommand(&cmd,eye,point,true,nullptr,&applied));
    assert(!applied && std::memcmp(&cmd,&saved,sizeof(cmd))==0); // missing camera setter
    g_tpsAimOriginal.store((void*)upstream);
    alignas(4) unsigned char storage[0x58];
    std::memset(storage,0x5a,sizeof(storage));
    auto live=(TpsAimCommandPrefix*)storage;
    *live=TpsAimCommandPrefix{};live->number=77;live->tick=123;live->forward=450;
    live->side=120;live->up=12;live->buttons=0x8001;
    unsigned char before[0x58];std::memcpy(before,storage,sizeof(before));
    g_optClientTpsAim=false;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(upstreamCalls==1 && traceCalls==0 && viewCalls==0
        && !std::memcmp(before,storage,sizeof(before)));
    g_optClientTpsAim=true;live->number=0;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(upstreamCalls==2 && traceCalls==0); // extra mouse sample true branch remains native
    live->number=77;third=false;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(upstreamCalls==3 && traceCalls==0 && !std::memcmp(before,storage,sizeof(before)));
    third=true;thread=8;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    thread=7;
    assert(Hooked_TpsAimCreateMove((void*)1111,nullptr,0.03f,live)); // secondary split-screen
    pawn=false;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(traceCalls==0);pawn=true;tick+=TpsAimAacState::kRecoveryMs;
    assert(!Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(upstreamCalls==7 && traceCalls==1 && viewCalls==1
        && near(lastView[0],0) && near(lastView[1],0));
    assert(near(live->angles[0],-2.806370f) && near(live->angles[1],-11.309932f));
    assert(!std::memcmp(before+0x28,storage+0x28,0x30)); // full retail suffix unchanged
    const TpsAimCommandPrefix once=*live;
    assert(!Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(upstreamCalls==8 && traceCalls==1 && viewCalls==2
        && !std::memcmp(live,&once,sizeof(once)) && near(lastView[1],0));
    // A new native input starts from the uncorrected look; correction cannot accumulate.
    std::memcpy(storage,before,sizeof(storage));live->number=78;upstreamResult=false;
    assert(!Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(viewCalls==2 && traceCalls==2 && near(live->angles[1],-11.309932f));
    upstreamResult=true;std::memcpy(storage,before,sizeof(storage));live->number=79;
    target[0]=std::numeric_limits<float>::quiet_NaN();
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(viewCalls==2 && live->angles[1]==0 && live->forward==450 && live->side==120);
    target[0]=100;ray=false;live->number=80;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(viewCalls==2 && live->angles[1]==0);ray=true;
    const unsigned traces=traceCalls;
    g_tpsAimResetRequested.store(true);live->number=81;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(traceCalls==traces && !g_tpsAimLast.valid && live->angles[1]==0);
    g_tpsAimResetRequested.store(false);scene=false;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(traceCalls==traces);
    // The production scene gate must not depend on the old visual hide timer.
    scene=true;g_xhairHideScene.store(true);fixtureXhair.hideAll=true;
    assert(TpsAimSceneReady());
    idleBusy=true;assert(!TpsAimSceneReady());idleBusy=false;
    g_hudPostMissionQuiet.store(true);assert(!TpsAimSceneReady());
    g_hudPostMissionQuiet.store(false);g_mapEnterGameThreadResetPending.store(true);
    assert(!TpsAimSceneReady());g_mapEnterGameThreadResetPending.store(false);
    assert(TpsAimSceneReady());
    g_optClientTpsAimAac=false;obstruction=true;
    std::memcpy(storage,before,sizeof(storage));live->number=90;
    assert(!Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(g_tpsAimState==TpsAimState::Obstructed && g_tpsAimLast.valid);
    assert(near(live->angles[1],-11.309932f));
    assert(!std::memcmp(storage+sizeof(*live),before+sizeof(*live),sizeof(storage)-sizeof(*live)));
    obstruction=false;std::memcpy(storage,before,sizeof(storage));live->number=91;
    assert(!Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(g_tpsAimState==TpsAimState::Active); // Removing cover recovers on the next usable command.
    // A stale shoulder preference must not survive an actual return to eye level.
    const unsigned priorTraces=traceCalls, priorViews=viewCalls;
    g_tpsAimPose.camera[1]=g_tpsAimPose.camera[2]=0;
    for (float dx : {0.f, 12.f, 24.f, 36.f, std::numeric_limits<float>::quiet_NaN()}) {
        g_tpsAimPose.camera[0]=dx;
        std::memcpy(storage,before,sizeof(storage));
        assert(third && Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
        assert(!g_tpsAimLast.valid && !std::memcmp(storage,before,sizeof(storage)));
    }
    g_tpsAimPose.camera[0]=-40;g_tpsAimPose.valid=false;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(traceCalls==priorTraces && viewCalls==priorViews && !std::memcmp(storage,before,sizeof(storage)));
    g_tpsAimPose.valid=true;
    assert(!Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live));
    assert(g_tpsAimState==TpsAimState::Active && traceCalls==priorTraces+1);
    assert(flightCalls==0);
    g_optFreeCam=g_freeCamFlying=true;g_offTpsMoveType=-1;
    g_input.state=ClientModeState::Conflict;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live) && flightCalls==0);
    g_input.state=ClientModeState::Ready;
    assert(Hooked_TpsAimCreateMove(g_tpsAimMode,nullptr,0.03f,live) && flightCalls==1);
    g_optFreeCam=g_freeCamFlying=false;g_offTpsMoveType=0x144;
    assert(CrosshairAllOff()); // global visibility hides the reticle only
    fixtureXhair.hideAll=false;assert(!CrosshairAllOff()); // TPS alone owns the reticle
    g_optClientTpsAim=false;assert(CrosshairAllOff());
    // Switching views keeps the suite sight. TPS supplies a cross only without a sight.
    SyncCenter(true,false); assert(suiteActive);
    SyncCenter(true,true); SurfDrawTpsAimCenter(); assert(suiteActive && centerLines==0);
    SyncCenter(false,true); SurfDrawTpsAimCenter(); assert(!suiteActive && centerLines>0);
    SyncCenter(false,false);
    // Shoulder correction keeps the spread sight, without adding the fallback cross.
    centerLines=0;
    fixtureXhair.ringEnabled=true;
    int worldFrames=0;
    for (int sight=1;sight<kXhairRingStyleCount;++sight) {
        fixtureXhair.ringStyle=sight;
        for (int motion=0;motion<kXhairRingMotionCount;++motion) {
            fixtureXhair.ringMotion=motion;
            for (bool shoulder : {false,true,false}) {
                SyncCenter(false,shoulder);
                assert(s_spreadPrepared && !engineRing);
                PaintCenter();
                ++worldFrames;
                assert(!centerLines && g_xhairSettings.ringStyle==sight && g_xhairSettings.ringMotion==motion);
                for (auto frame : {XhairFrame::Input,XhairFrame::Ui}) {
                    SyncCenter(false,shoulder,false,frame);
                    assert(s_spreadPrepared && !engineRing);
                }
                assert(prepares==worldFrames && spreadDraws==worldFrames);
            }
        }
    }
    drawSuppliesDot=false;
    SyncCenter(false,true); PaintCenter(); assert(centerLines>0);
    drawSuppliesDot=true; centerLines=0;
    canPrepare=false;
    SyncCenter(false,true); assert(engineRing && !s_spreadPrepared);
    PaintCenter(); assert(centerLines>0 && spreadDraws==worldFrames+1);
    canPrepare=true;
    SyncCenter(false,true,true); assert(!engineRing && !s_spreadPrepared); // projected marker
    fixtureXhair.ringStyle=0;
    SyncCenter(false,true); assert(engineRing && !s_spreadPrepared); // classic ring
    fixtureXhair.ringEnabled=false;
    SyncCenter(false,false);
    std::puts("PASS: spread styles and motions across shoulder switches, center fallback and marker priority");
    // Suite reticle is not demoted by other Skeeto styles; suite alone keeps the path alive.
    assert(!CrosshairAllOff(true));
    fixtureXhair.hideAll=true;assert(CrosshairAllOff(true));
    fixtureXhair.hideAll=false;g_optClientTpsAim=true;
    fixtureXhair.enabled=true;g_xhairHideScene.store(false);
    fixtureXhair.enabled=false; XhairSurfacePaint(); fixtureXhair.enabled=true;
    void* engine=g_engine; g_engine=nullptr; XhairSurfacePaint(); g_engine=engine;
    suppressed=true; XhairSurfacePaint(); suppressed=false;
    scene=false; XhairSurfacePaint(); scene=true;
    loading=true; XhairSurfacePaint(); loading=false;
    g_run=false; XhairSurfacePaint(); g_run=true;
    policy=false; XhairSurfacePaint(); policy=true;
    g_xhairHideScene=true; XhairSurfacePaint(); g_xhairHideScene=false;
    surfaceReady=false; XhairSurfacePaint(); surfaceReady=true;
    screenReady=false; XhairSurfacePaint(); screenReady=true;
    const int height=drawHeight;
    drawHeight=79; XhairSurfacePaint(); drawHeight=height;
    assert(!bakes && !textures && !fallbacks);
    SyncCenter(false,true);
    for (int i=0;i<120;++i) SurfDrawTpsAimCenter();
    assert(bakes==1 && fallbacks==120); // failed GDI bake is not retried every frame
    ++styleIndex;XhairSurfacePaint();assert(bakes==2);
    ++drawHeight;XhairSurfacePaint();assert(bakes==3);
    windowSize=128;bakeResult=true;XhairSurfacePaint();assert(bakes==4 && textures==1);
    for (int i=0;i<120;++i) XhairSurfacePaint();
    assert(bakes==4 && textures==121);
    XhairSurfaceInvalidate();XhairSurfacePaint();assert(bakes==5 && textures==122);
    assert(g_hudXhairDrawing.height==drawHeight);
    for (int cycle=0;cycle<120;++cycle) for (int pot:{32,64,128,256,512}) {
        assert(SelectHudTexture(pot));
        assert(g_hudXhairId>=1 && g_hudXhairId<=5);
    }
    assert(allocatedIds==5); // actual production selection never loses an old-size ID
    std::puts("PASS: TPS close/far aim, invalid rays, yaw wrap, world movement and camera projection");
    std::puts("PASS: TPS-only/global-hide scene isolation and bounded reticle bake attempts");
}
'''

def run():
    proxy = locate("skeeto_tps_aim.cpp").read_text(encoding="utf-8-sig")
    surface = locate("skeeto_xhair_surface.cpp").read_text(encoding="utf-8-sig")
    begin = "// TPS_AIM_GEOMETRY_BEGIN"
    end = "// TPS_AIM_GEOMETRY_END"
    if begin not in proxy or end not in proxy:
        raise AssertionError("TPS aim production geometry is not implemented yet")
    geometry = proxy.split(begin, 1)[1].split(end, 1)[0]
    aac_header = locate("skeeto_tps_aim_aac.h").read_text(encoding="utf-8-sig").replace("#pragma once\n", "")
    aac_commit = proxy.split("// TPS_AIM_AAC_COMMIT_BEGIN", 1)[1].split("// TPS_AIM_AAC_COMMIT_END", 1)[0]
    hook = proxy.split("// TPS_AIM_HOOK_BEGIN", 1)[1].split("// TPS_AIM_HOOK_END", 1)[0]
    primary_mode = proxy[proxy.index("bool TpsAimIsPrimaryMode(void* self) {"):
                         proxy.index("static bool ShoulderRequested() {")]
    scene_gate = proxy.split("static bool TpsAimSceneReady() {", 1)[1].split("static bool TpsAimCenterPoint", 1)[0]
    scene_gate = "static bool TpsAimSceneReady() {" + scene_gate
    xhair_runtime = locate("skeeto_xhair_runtime.cpp").read_text(encoding="utf-8-sig")
    xhair_tick = xhair_runtime.split("void XhairTick() {", 1)[1]
    all_off = re.search(r'if \((g_xhairSettings\.hideAll \|\| \([^\n]+\))\) \{', xhair_tick).group(1)
    source = "#include <cmath>\n#include <cstring>\n#include <cassert>\n#include <cstdio>\n#include <cstdint>\n#include <cstddef>\n#include <limits>\n#include <initializer_list>\n#include <atomic>\n"
    source += '#include "view/skeeto_xhair_style.h"\n'
    view = locate("skeeto_fpb_viewcompat.h").read_text(encoding="utf-8-sig")
    source += "namespace skeeto_fpb::viewcompat {\n" + view[view.index("inline constexpr float kEyeTolerance"):view.index("inline bool CanDecorateCamera")] + "}\n"
    paint = surface[surface.index("void XhairSurfacePaint("):]
    source += aac_header + geometry + HOOK_BOUNDARIES + primary_mode + scene_gate + aac_commit + hook + DRAW_BOUNDARIES + paint
    texture_selection = surface.split("\tint textureSlot = 0;",1)[1].split("\tSurfSetTextureRGBA(g_hudXhairId",1)[0]
    source += "static bool SelectHudTexture(int pot) { int textureSlot = 0;" + texture_selection + "return true; }\n"
    styles = xhair_tick[xhair_tick.index("const bool explicitStyle"):xhair_tick.index("static bool s_allOffPosted")]
    source += "static bool CrosshairAllOff(bool enabled=false) { "
    source += styles.replace("HudSuitePartEnabled(HudPartReticle)", "enabled")
    source += "return " + all_off + "; }\n"
    source += proxy[proxy.index("void SurfDrawTpsAimCenter() {"):proxy.index("bool XhairThirdPersonActive() {")]
    source += """
    static bool canPrepare=true,drawSuppliesDot=true,engineRing=false;
    static int prepares=0,spreadDraws=0;
    static bool SpreadSightPrepare() { ++prepares; return canPrepare; }
    static bool SpreadSightDraw() { ++spreadDraws; return drawSuppliesDot; }
    static bool IdleSwapDeferEntityHud(bool) { return false; }
    static void XhairSyncEngineHud(bool ring,bool,bool suite) { engineRing=ring; suiteActive=suite; }
    static void SurfDrawTexXhair() {}
    """
    source += xhair_runtime[xhair_runtime.index("static bool s_spreadPrepared"):
                            xhair_runtime.index("static void XhairUpdate(XhairFrame frame);")]
    scene = locate("skeeto_scene_paint.cpp").read_text(encoding="utf-8-sig")
    first = scene.index("const bool spreadDot = XhairPaintSpread();")
    source += "static void PaintCenter() {\n" + scene[first:scene.index("SurfDrawThirdPersonAimMarker();", first)] + "}\n"
    source += """static void SyncCenter(bool suite, bool tpsCenter, bool thirdFix=false, XhairFrame frame=XhairFrame::World) {
        const bool feat=true,ingame=true,hideScene=false,transitionQuiet=false;
        const bool gameUiVisible=false,localAlive=true,actionSuppressed=false;
        g_tpsAimCenterVisible.store(tpsCenter);
    """
    source += xhair_tick[xhair_tick.index("if (frame == XhairFrame::World) s_spreadPrepared"):].splitlines()[0] + "\n"
    first = xhair_tick.index("const bool centerVisible")
    source += xhair_tick[first:xhair_tick.index("HWND fg", first)]
    source += "assert(!wantOverlay);\n"
    first = xhair_tick.index("const bool shaped =")
    source += xhair_tick[first:xhair_tick.index("\n}", first)] + "\n}\n" + CASES
    # Validate the new UI against real calls, without inheriting unrelated catalog defects.
    catalog = dict(re.findall(r'SKEETO_UI\((TpsAim\w+),\s*('+check_ui_text.WIDE+r')\)',
        locate("skeeto_ui_en.inc").read_text(encoding="utf-8-sig")))
    ui_src = surface + '\n' + xhair_runtime + '\n' + proxy + '\n' + locate('skeeto_tps_aim_menu.cpp').read_text(encoding='utf-8-sig') + '\n' + locate('skeeto_skeeto_script_menu.h').read_text(encoding='utf-8-sig')
    calls = '\n'.join(m.group() for m in re.finditer(
        r'UiId::TpsAim\w+,\s*'+check_ui_text.WIDE, ui_src))
    errors, used = check_ui_text.validate_source(calls,catalog,{})
    assert not errors and set(catalog)==used, (errors,set(catalog)-used)
    with tempfile.TemporaryDirectory(prefix="skeeto-tps-aim-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=(*CPP17, "/W4", "/WX"), includes=[CORE])
        check_fixture(exe)

if __name__ == "__main__":
    run()
    from test_tps_aim_trace import run as run_trace
    run_trace()
    from test_surface_textures import run as run_textures
    run_textures()
