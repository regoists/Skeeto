#include <Windows.h>
#include <cassert>

static DWORD tick=1000;
#define GetTickCount() tick
#include "clientux/system/skeeto_reload_progress.cpp"
#include "hud/ammo/skeeto_overlay_frame.cpp"
#include "view/skeeto_xhair_runtime.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.cpp"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "shared/skeeto_bounded_step.h"

struct Weapon { float next; unsigned char loading; } gun;
int handle=0x1002;
int g_offActiveWeapon=0, g_offNextPrimaryAttack=offsetof(Weapon,next), g_offInReload=offsetof(Weapon,loading);
bool preview, reloadingReadable=true, screen=true;
int samples;
OverlayHudSettings g_overlayHudSettings;
std::atomic_bool g_run{true}, g_hudLayerWantShown{true};
void* g_engine=&gun;
bool SkeetoFeaturesOn(){return true;}
bool EngInGame(){return true;}
bool EngDrawingLoading(){return false;}
int EngLocal(){++samples;return 1;}
int EntIndexFromHandle(int h){return h&0xfff;}
void* EntGet(int i){return i==1?static_cast<void*>(&handle):static_cast<void*>(&gun);}
bool EntReadable(void* p){return p!=nullptr;}
bool PtrCommitted(const void* p){return p!=&gun.loading||reloadingReadable;}
float EngClientCurTime(){return 0.f;}
bool SurfGetScreenSize(int* w,int* h){*w=640;*h=480;return screen;}
bool HudMenuPage(int page){return preview && page==kMenuPageOverlayReload;}
bool HudWantsDraw(bool enabled,int page){return enabled || HudMenuPage(page);}
bool HudLayoutPeer(bool,int){return false;}
bool MenuEnsureSurf(){return true;}
bool IdleSwapDeferEntityHud(bool){return false;}
bool OverlayUiCanDraw(){return true;}
void RequestDeferredSettingsSave(std::uint32_t){assert(false);}
void ClampHudAbsCoord(bool,int*,int*,int,int){}
float arc=-1.f;
void skfinish::Arc(int,int,int,int,float fraction,bool fire,COLORREF){if(!fire)arc=fraction;}
#include "ring_paint.inc"

static bool posted;

static float paint(bool active,float remaining,bool eligible=true){
    gun={remaining,static_cast<unsigned char>(active)};
    HudLayerBeginFrame(false,preview,false);
    arc=-1.f;
    if(eligible){
        if(g_optFireGateHud)FireGateHudPaint();
        HudOverlayReloadRingPaint();
        HudOverlayFireGatePaint();
    }
    posted=HudLayerPublishFrame(eligible,g_hudLayerWantShown).has_value();
    ReloadProgressEndPaint();
    const auto frame=HudLayerReadFrame();
    return frame.reloadShow?frame.reloadFrac:-1.f;
}

int main(){
    auto& ring=g_overlayHudSettings.reload;
    auto& fire=g_overlayHudSettings.fire;
    ring.enabled=true;
    assert(paint(true,4)==0.f);
    assert(paint(true,2)==.5f);
    // UI-only Paints can refresh suppression without committing a game panel.
    assert(ReloadProgressSample().reloading && ReloadProgressSample().fraction==.5f);
    assert(paint(true,1)==.75f);
    handle=0x2002; // Same index, different entity generation.
    assert(paint(true,1)==0.f);
    handle=0x1002;
    assert(paint(false,0)==-1.f);
    paint(true,2);
    handle=0;
    assert(paint(false,0)==-1.f);
    handle=0x1002;
    paint(true,3);
    reloadingReadable=false;
    assert(paint(false,0)==-1.f);
    // Unavailable reload flags must not suppress a known fire interval.
    gun.next=.5f;
    const auto shot=ReloadProgressSample();
    assert(!shot.reloading && !shot.weaponHandle && shot.ShowsProgress());
    reloadingReadable=true;

    paint(true,4);
    ring.enabled=false;
    const int before=samples;
    assert(paint(false,0)==-1.f && samples==before);
    ring.enabled=true;
    assert(paint(false,0)==-1.f);
    paint(true,4);
    ring.enabled=false;
    paint(false,0);
    ring.enabled=true;
    assert(paint(true,1)==0.f);
    screen=false; assert(paint(true,1)==-1.f); screen=true;
    assert(paint(false,0)==-1.f);
    paint(true,4);
    assert(paint(false,0,false)==-1.f);
    assert(paint(false,0)==-1.f);

    // Either fire HUD can still own a continuous observation while the ring is off.
    paint(true,4);
    ring.enabled=false;
    fire.enabled=true;
    assert(paint(true,2)==-1.f);
    auto frame=HudLayerReadFrame();
    assert(frame.fireShow && frame.fireReloading && frame.fireReloadFrac==.5f);
    fire.enabled=false;
    g_optFireGateHud=true;
    assert(paint(true,1)==-1.f && arc==.75f);
    g_optFireGateHud=false;
    ring.enabled=true;
    assert(paint(true,.5f)==.875f);
    ReloadProgressReset();
    HudLayerResetReload();
    assert(paint(false,0)==-1.f);
    paint(true,4);
    ReloadProgressReset();
    HudLayerResetReload();
    assert(paint(true,1)==0.f);

    // A same-weapon falling edge retains the original 120 ms tail.
    tick=0u-120u;
    assert(paint(false,0)==1.f);
    tick+=119;
    assert(paint(false,0)==1.f);
    ++tick;
    assert(paint(false,0)==-1.f);
    assert(paint(true,2)==0.f && posted);
    tick=16;
    assert(paint(true,1)==.5f && !posted);
    ++tick;
    assert(paint(true,.5f)==.75f && posted);
    assert(paint(false,.3f)==1.f);
    assert(paint(true,4)==0.f);
    tick=0u-60u;
    assert(paint(false,0)==1.f);
    tick=59;
    assert(paint(false,0)==1.f);
    tick=60;
    assert(paint(false,0)==-1.f);

    ring.enabled=false;
    preview=true;
    assert(paint(false,0)==.58f && HudLayerReadFrame().reloadPreview);
    preview=false;
    assert(paint(false,0)==-1.f);
}
