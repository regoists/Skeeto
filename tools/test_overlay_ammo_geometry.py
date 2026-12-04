"""Exercise the production overlay ammo sampler with captured geometry.

This verifies placement and rotation, not the appearance of the game window.
"""
import os
import sys
import subprocess
import tempfile
from pathlib import Path

from test_chapstats_pages import ROOT, block

sys.path.insert(0, str(ROOT / "tools"))
from skeeto_core_paths import locate, msvc_core_include_args
from test_last_music import compile_run


def run():
    hud = locate("skeeto_ammo_map_hud_runtime.cpp").read_text(encoding="utf-8")
    source = r'''
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
static std::atomic_bool g_run{true};
static void* g_engine = (void*)1;
static bool enabled=true, policy=true, inGame=true, loading=false;
static bool cfgPreview=false, sampleOk=true, screenOk=true;
static int cfgSide=3, cfgScale=100, cfgOffX=0, cfgOffY=0, cfgSw=1920, cfgSh=1080, calls=0;
static bool SkeetoFeaturesOn(){return policy;}
static bool EngInGame(){return inGame;}
static bool EngDrawingLoading(){return loading;}
static bool SurfGetScreenSize(int* w,int* h){*w=cfgSw;*h=cfgSh;return screenOk;}
static bool HudOverlayGetAmmoArcConfig(int* x,int* y,int* sc,int* s,bool* p){
 *x=cfgOffX;*y=cfgOffY;*sc=cfgScale;*s=cfgSide;*p=cfgPreview;return enabled;
}
static bool AmmoGfxSampleClip(int* clip,int* maxClip){*clip=15;*maxClip=30;return sampleOk;}
static void AmmoGfxHealthRgb(float,int* r,int* g,int* b){*r=*g=*b=255;}
static int HudScalePx(int px,int sc){return (px*sc+50)/100;}
struct Geometry {int x,y,radius,thick,clip,maxClip;float a0,a1,frac;bool preview;};
static Geometry geometry{};
static void HudOverlaySetAmmoArc(int,int,int x,int y,int r,int t,float a0,float a1,
 float f,int clip,int maxClip,int,int,int,bool p){
 ++calls;geometry={x,y,r,t,clip,maxClip,a0,a1,f,p};
}
'''
    source += block(hud, r"^void HudOverlayAmmoArcPaint\(\)")
    source += r'''
static bool near(float a,float b){return std::fabs(a-b)<0.001f;}
int main(){
 // The original right-side circle is 76px from the crosshair, independent of size.
 // Rotating that whole arrangement gives these four centers and outward midpoints.
 const int centers[4][2]={{0,76},{0,-76},{-76,0},{76,0}};
 const int scales[]={50,100,200};
 const int screens[][2]={{640,480},{1920,1080},{2560,1080},{1921,1081}};
 const int offsets[][2]={{0,0},{24,-16},{-32,40},{4096,-4096},{-4096,4096}};
 int cases=0;
 for(auto& screen:screens)for(int sc:scales)for(auto& offset:offsets)for(int s=0;s<4;++s){
  cfgSw=screen[0];cfgSh=screen[1];cfgScale=sc;cfgSide=s;cfgOffX=offset[0];cfgOffY=offset[1];
  const int oldCalls=calls;HudOverlayAmmoArcPaint();assert(calls==oldCalls+1);
  assert(geometry.x-cfgOffX==centers[s][0]&&geometry.y-cfgOffY==centers[s][1]);
  assert(geometry.radius==HudScalePx(46,cfgScale)&&geometry.thick==HudScalePx(8,cfgScale));
  const float mid=(geometry.a0+geometry.a1)*0.5f;
  const float dx=std::cos(mid),dy=std::sin(mid);
  // Circle center, arc midpoint and the unadjusted crosshair lie on one line.
  assert(near(centers[s][0]*dy-centers[s][1]*dx,0.f));
  assert(near(centers[s][0]*dx+centers[s][1]*dy,76.f));
  assert(near(geometry.a1-geometry.a0,3.14159265f*0.56f));
  assert(near(geometry.frac,0.5f)&&geometry.clip==15&&geometry.maxClip==30);
  ++cases;
 }
 // Invalid/disabled contexts never publish geometry; preview retains its sample fallback.
 auto hidden=[](){int n=calls;HudOverlayAmmoArcPaint();assert(calls==n);};
 enabled=false;hidden();enabled=true;g_run=false;hidden();g_run=true;
 policy=false;hidden();policy=true;g_engine=nullptr;hidden();g_engine=(void*)1;
 inGame=false;hidden();inGame=true;loading=true;hidden();loading=false;
 screenOk=false;hidden();screenOk=true;sampleOk=false;hidden();
 cfgPreview=true;int n=calls;HudOverlayAmmoArcPaint();assert(calls==n+1);
 assert(geometry.preview&&geometry.clip==18&&geometry.maxClip==30&&near(geometry.frac,0.6f));
 std::printf("PASS: %d four-direction geometry cases and 9 gating/preview cases\n",cases);
}
'''
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = subprocess.check_output(
        [str(vswhere), "-latest", "-products", "*", "-requires",
         "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
        text=True,
    ).strip()
    with tempfile.TemporaryDirectory(prefix="skeeto-ammo-geometry-") as temp:
        folder = Path(temp)
        (folder / "fixture.cpp").write_text(source, encoding="utf-8")
        (folder / "run.bat").write_text(
            f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\n'
            'if errorlevel 1 exit /b 1\n'
            'cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX fixture.cpp /Fe:fixture.exe\n'
            'if errorlevel 1 exit /b 1\nfixture.exe\nexit /b %errorlevel%\n',
            encoding="utf-8",
        )
        subprocess.run(["cmd", "/c", "run.bat"], cwd=folder, check=True)

    ammo_settings = locate("skeeto_ammo_map_hud_settings.cpp").read_text(encoding="utf-8-sig")
    migrate_source = r'''
#include "settings/skeeto_overlay_hud_settings.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
static bool g_ammoSegAbs=false;
static int g_ammoSegOffX=0,g_ammoSegOffY=0;
static int g_ammoGfxStyle=0,g_ammoGfxPos=3,g_ammoGfxScale=100;
'''
    migrate_source += "\n" + block(ammo_settings, r"^struct AmmoGfxLoadState \{") + ";\n"
    migrate_source += block(ammo_settings, r"^static bool AmmoMapHudLoadGfxLine\(") + "\n"
    migrate_source += block(ammo_settings, r"^static bool ApplyAmmoGfxMigration\(") + "\n"
    migrate_source += r'''
int main(){
 OverlayHudResetSettings();
 assert(!g_overlayHudSettings.ammo.enabled && !g_overlayHudSettings.reload.enabled && !g_overlayHudSettings.fire.enabled);
 assert(g_overlayHudSettings.ammo.side==3 && g_overlayHudSettings.reload.hideCrosshair);
 assert(g_overlayHudSettings.fire.showReload && g_overlayHudSettings.fire.showFire);
 OverlayHudLoadState legacy;
 assert(OverlayHudLoadSetting("ammo_arc_overlay_ox=76", legacy));
 assert(OverlayHudMigrateAmmoAnchor(legacy) && g_overlayHudSettings.ammo.offsetX==0);
 assert(OverlayHudLoadSetting("ammo_arc_overlay_ox=100", legacy));
 assert(OverlayHudMigrateAmmoAnchor(legacy) && g_overlayHudSettings.ammo.offsetX==24);
 OverlayHudLoadState current;
 assert(OverlayHudLoadSetting("ammo_arc_overlay_side=1", current));
 assert(OverlayHudLoadSetting("ammo_arc_overlay_ox=100", current));
 assert(!OverlayHudMigrateAmmoAnchor(current) && g_overlayHudSettings.ammo.offsetX==100 && g_overlayHudSettings.ammo.side==1);
 assert(OverlayHudLoadSetting("ammo_arc_overlay=1", current));
 assert(!OverlayHudLoadSetting("AMMO_ARC_OVERLAY=0", current));
 assert(OverlayHudLoadSetting("ammo_arc_overlay=0", current));
 assert(!OverlayHudLoadSetting("ammo_arc_overlay=bad", current));
 assert(!g_overlayHudSettings.ammo.enabled);
 assert(OverlayHudLoadSetting("ammo_arc_overlay_scale=700", current));
 assert(OverlayHudLoadSetting("reload_ring_overlay=1", current));
 assert(OverlayHudLoadSetting("reload_ring_overlay_hide_xhair=0", current));
 assert(OverlayHudLoadSetting("reload_ring_overlay_size=2", current));
 assert(OverlayHudLoadSetting("fire_gate_overlay=1", current));
 assert(OverlayHudLoadSetting("fire_gate_overlay_reload=0", current));
 assert(OverlayHudLoadSetting("fire_gate_overlay_oy=-9999", current));
 OverlayHudClampSettings();
 assert(g_overlayHudSettings.ammo.scale==200 && g_overlayHudSettings.reload.size==28);
 assert(g_overlayHudSettings.fire.offsetY==-4096);
 FILE* out = tmpfile();
 assert(out);
 OverlayHudSaveSettings(out);
 rewind(out);
 OverlayHudResetSettings();
 OverlayHudLoadState roundTrip;
 char line[128];
 int lines = 0;
 while (fgets(line, sizeof(line), out)) {
    assert(OverlayHudLoadSetting(line, roundTrip));
    ++lines;
 }
 assert(!ferror(out) && fclose(out)==0 && lines==20);
 assert(!OverlayHudMigrateAmmoAnchor(roundTrip));
 assert(g_overlayHudSettings.ammo.offsetX==100 && g_overlayHudSettings.ammo.side==1);
 assert(g_overlayHudSettings.reload.enabled && !g_overlayHudSettings.reload.hideCrosshair);
 assert(g_overlayHudSettings.fire.enabled && !g_overlayHudSettings.fire.showReload && g_overlayHudSettings.fire.showFire);
 // Resetting placement restores only size, offsets and direction.
 auto& ammo = g_overlayHudSettings.ammo;
 auto& reload = g_overlayHudSettings.reload;
 auto& fire = g_overlayHudSettings.fire;
 ammo.enabled = true;
 ammo.showText = true;
 ammo.cursorColor = 5;
 reload.offsetX = 40;
 reload.color = 3;
 fire.side = 2;
 fire.size = 140;
 ammo.ResetPlacement();
 reload.ResetPlacement();
 fire.ResetPlacement();
 assert(ammo.offsetX==0 && ammo.offsetY==0 && ammo.scale==100 && ammo.side==3);
 assert(ammo.enabled && ammo.showText && ammo.cursorColor==5);
 assert(reload.offsetX==0 && reload.offsetY==0 && reload.size==44);
 assert(reload.enabled && !reload.hideCrosshair && reload.color==3);
 assert(fire.offsetX==0 && fire.offsetY==0 && fire.size==56 && fire.side==0);
 assert(fire.enabled && !fire.showReload && fire.showFire);
 // Explicit settings, including a disabled style, outrank legacy keys in either order.
 for (bool modernFirst : {false, true}) {
    AmmoGfxLoadState load;
    const auto modern = [&] {
       assert(AmmoMapHudLoadGfxLine("ammo_gfx_style=0", load));
       assert(AmmoMapHudLoadGfxLine("ammo_gfx_pos=2", load));
       assert(AmmoMapHudLoadGfxLine("ammo_gfx_scale=125", load));
    };
    if (modernFirst) modern();
    assert(AmmoMapHudLoadGfxLine("ammo_seg_on=1", load));
    assert(AmmoMapHudLoadGfxLine("ammo_seg_scale=80", load));
    assert(AmmoMapHudLoadGfxLine("ammo_arc_pos=1", load));
    if (!modernFirst) modern();
    assert(!ApplyAmmoGfxMigration(load));
    assert(g_ammoGfxStyle==0&&g_ammoGfxPos==2&&g_ammoGfxScale==125);
 }
 // Another file can select segmented mode and its scale without leftover explicit flags.
 AmmoGfxLoadState segments;
 assert(AmmoMapHudLoadGfxLine("ammo_seg_on=1", segments));
 assert(AmmoMapHudLoadGfxLine("ammo_seg_scale=80", segments));
 assert(AmmoMapHudLoadGfxLine("ammo_arc_scale=90", segments));
 assert(ApplyAmmoGfxMigration(segments)&&g_ammoGfxStyle==1&&g_ammoGfxScale==80);
 // Retired mode takes priority over the old segment flag and remains off.
 assert(AmmoMapHudLoadGfxLine("ammo_gfx_mode=2", segments));
 assert(ApplyAmmoGfxMigration(segments)&&g_ammoGfxStyle==0&&g_ammoGfxScale==90);
 assert(!ApplyAmmoGfxMigration(AmmoGfxLoadState{}));
 std::puts("PASS: overlay defaults, explicit settings, legacy anchor, bounds and 20-key round trip");
}
'''
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = subprocess.check_output(
        [str(vswhere), "-latest", "-products", "*", "-requires",
         "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
        text=True,
    ).strip()
    with tempfile.TemporaryDirectory(prefix="skeeto-ammo-migration-") as temp:
        folder = Path(temp)
        (folder / "fixture.cpp").write_text(migrate_source, encoding="utf-8")
        (folder / "run.bat").write_text(
            f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\n'
            'if errorlevel 1 exit /b 1\n'
            f'cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX /D_CRT_SECURE_NO_WARNINGS {msvc_core_include_args()} fixture.cpp "{locate("skeeto_overlay_hud_settings.cpp")}" "{locate("skeeto_settings_registry.cpp")}" /Fe:fixture.exe\n'
            'if errorlevel 1 exit /b 1\nfixture.exe\nexit /b %errorlevel%\n',
            encoding="utf-8",
        )
        subprocess.run(["cmd", "/c", "run.bat"], cwd=folder, check=True)


def verify_bitmap_rendering():
    source = r'''
#include "hud/ammo/skeeto_overlay_render.cpp"
#include <cassert>
#pragma comment(lib, "gdiplus.lib")

static void VerifyLayer(HudLayerKind kind, const HudLayerSnapshot& frame) {
    HudLayerBounds bounds{};
    assert(HudLayerCalcBounds(frame, kind, &bounds));
    assert(bounds.width > 0 && bounds.height > 0);
    Gdiplus::Bitmap bitmap(bounds.width, bounds.height, PixelFormat32bppPARGB);
    {
        Gdiplus::Graphics gfx(&bitmap);
        assert(HudLayerRender(gfx, kind, frame, bounds));
    }
    Gdiplus::Color pixel;
    assert(bitmap.GetPixel(0, 0, &pixel) == Gdiplus::Ok && pixel.GetAlpha() == 0);
    int opaque = 0;
    for (int y = 0; y < bounds.height; ++y)
        for (int x = 0; x < bounds.width; ++x) {
            assert(bitmap.GetPixel(x, y, &pixel) == Gdiplus::Ok);
            if (pixel.GetAlpha()) ++opaque;
        }
    assert(opaque > 50 && opaque < bounds.width * bounds.height);
}

int main() {
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput input;
    assert(Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok);
    HudLayerSnapshot frame{};
    frame.screenW = 640;
    frame.screenH = 480;
    frame.ammoRadius = 42; frame.ammoThick = 6;
    frame.ammoA0 = 0.f; frame.ammoA1 = 3.f; frame.ammoFrac = .5f;
    frame.ammoClip = 14; frame.ammoMaxClip = 30;
    frame.reloadRadius = 44; frame.reloadThick = 6; frame.reloadFrac = .25f;
    frame.fireRadius = 56; frame.fireReloadEnabled = frame.fireShotEnabled = true;
    frame.fireReloading = true; frame.fireReloadFrac = .5f; frame.fireRemainFrac = .25f;
    VerifyLayer(HudLayerKind::Ammo, frame);
    VerifyLayer(HudLayerKind::Reload, frame);
    VerifyLayer(HudLayerKind::FireGate, frame);

    HudLayerSnapshot next = frame;
    next.reloadFrac = .75f;
    assert(HudLayerRenderEqual(frame, next, HudLayerKind::Ammo));
    assert(!HudLayerRenderEqual(frame, next, HudLayerKind::Reload));
    assert(HudLayerRenderEqual(frame, next, HudLayerKind::FireGate));
    next.ammoOffX = -frame.screenW / 2;
    HudLayerBounds edge{};
    assert(HudLayerCalcBounds(next, HudLayerKind::Ammo, &edge));
    assert(edge.left == 0 && edge.centerX == 0 && edge.width == 54);
    next.ammoOffX = -frame.screenW;
    assert(!HudLayerCalcBounds(next, HudLayerKind::Ammo, &edge));

    HudLayerReleaseFont();
    HudLayerReleaseFont();
    Gdiplus::GdiplusShutdown(token);
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-overlay-render-") as directory:
        compile_run(source, Path(directory))
    print("PASS: three GDI+ bitmap paths, clipping, render comparison and font cleanup")


def verify_frame_publication():
    menu_h = locate("skeeto_overlay_hud_menu.h").read_text(encoding="utf-8-sig")
    menu_cpp = locate("skeeto_overlay_hud_menu.cpp").read_text(encoding="utf-8-sig")
    xhair = locate("skeeto_xhair_runtime.cpp").read_text(encoding="utf-8-sig")
    pages = menu_h[menu_h.index("enum class OverlayHudEditAction"):menu_h.index("bool OverlayHudHubMenuKey")]
    impl = menu_cpp.index("static const OverlayHudRootMenuItem kOverlayHudRootMenuItems[]")
    pages += "\n" + menu_cpp[impl:menu_cpp.index("bool OverlayHudHubMenuAdjust", impl)]
    retry = block(xhair, r"^static void HudLayerTryStartUiThread\(DWORD now\) ")
    source = r'''
#include <Windows.h>
#include <cassert>
static DWORD frameTick = 100;
#define GetTickCount() frameTick
#include "hud/ammo/skeeto_overlay_frame.cpp"
#undef GetTickCount

OverlayHudSettings g_overlayHudSettings;

static DWORD g_hudLayerRetryAt;
static int startAttempts;
static bool startSucceeds;
static bool OverlayUiStart() { ++startAttempts; return startSucceeds; }
''' + retry + r'''

enum class UiId { OverlayHudAmmoEntry, OverlayHudReloadEntry, OverlayHudFireEntry };
constexpr int kMenuItemsPerPage = 9;
constexpr int kMenuPageOverlayAmmo = 99, kMenuPageOverlayReload = 100, kMenuPageOverlayFireGate = 101;
''' + pages + r'''

int main() {
    std::atomic_bool wantShown{true};
    HudLayerBeginFrame(false, false, false);
    assert(!HudLayerPublishFrame(true, wantShown));
    assert(!HudLayerReadFrame().HasRoutes());

    auto fill = [](float progress) {
        HudLayerBeginFrame(true, true, true);
        HudOverlaySetAmmoArc(640, 480, 0, 0, 48, 6, 0.f, 3.f, .5f, 12, 30, 255, 255, 255, true);
        HudOverlaySetReloadRing(640, 480, 0, 0, 44, 6, progress, true);
        assert(HudLayerFireRouted());
        HudLayerSetFireGate(640, 480, true, true, progress, .1f);
    };

    fill(.25f);
    auto sync = HudLayerPublishFrame(true, wantShown);
    assert(sync && sync->tick == 100 && sync->show);
    auto frame = HudLayerReadFrame();
    assert(frame.ammoShow && frame.reloadShow && frame.fireShow && frame.ammoClip == -1);
    assert(!HudLayerPublishFrame(true, wantShown));

    frameTick = 116;
    fill(.5f);
    assert(!HudLayerPublishFrame(true, wantShown));
    frame = HudLayerReadFrame();
    assert(frame.reloadFrac == .5f && frame.fireReloadFrac == .5f);

    frameTick = 117;
    fill(.75f);
    sync = HudLayerPublishFrame(true, wantShown);
    assert(sync && sync->tick == 117 && sync->show);

    wantShown = false;
    sync = HudLayerPublishFrame(true, wantShown);
    assert(sync && !sync->show && HudLayerUiActive(std::memory_order_acquire));
    frame = HudLayerReadFrame();
    assert(frame.HasRoutes() && !frame.ammoShow && !frame.reloadShow && !frame.fireShow);

    wantShown = true;
    assert(HudLayerPublishFrame(true, wantShown));
    sync = HudLayerPublishFrame(false, wantShown);
    assert(sync && !sync->show);
    HudLayerClearPublishedFrame();
    assert(!HudLayerReadFrame().HasRoutes() && !HudLayerUiActive(std::memory_order_relaxed));

    auto& fire = g_overlayHudSettings.fire;
    fire.enabled = true;
    for (int channels = 0; channels < 4; ++channels) {
        fire.showReload = (channels & 1) != 0;
        fire.showFire = (channels & 2) != 0;
        assert(fire.HasChannels() == (channels != 0));
        assert(g_overlayHudSettings.AnyEnabled() == (channels != 0));
        HudLayerBeginFrame(false, false, false);
        assert(HudLayerFireRouted() == (channels != 0));
    }
    fire.showReload = fire.showFire = false;
    HudLayerBeginFrame(false, false, true);
    assert(HudLayerFireRouted() && !fire.HasChannels());
    g_overlayHudSettings.ammo.enabled = true;
    assert(g_overlayHudSettings.AnyEnabled());
    g_overlayHudSettings.ammo.enabled = false;
    g_overlayHudSettings.reload.enabled = true;
    assert(g_overlayHudSettings.AnyEnabled());

    HudLayerTryStartUiThread(0xffffff00u);
    assert(startAttempts == 1 && g_hudLayerRetryAt == 4744u);
    HudLayerTryStartUiThread(0xfffffff0u);
    HudLayerTryStartUiThread(4743u);
    assert(startAttempts == 1);
    startSucceeds = true;
    HudLayerTryStartUiThread(4744u);
    assert(startAttempts == 2 && g_hudLayerRetryAt == 0);

    const auto* ammoPage = OverlayHudRootMenuItemAt(0, 1);
    const auto* reloadPage = OverlayHudRootMenuItemAt(0, 2);
    const auto* firePage = OverlayHudRootMenuItemAt(0, 3);
    assert(ammoPage && reloadPage && firePage && !OverlayHudRootMenuItemAt(1, 1));
    assert(ammoPage->targetPage == kMenuPageOverlayAmmo && reloadPage->targetPage == kMenuPageOverlayReload
        && firePage->targetPage == kMenuPageOverlayFireGate);
    assert(OverlayHudRootMenuItemForPage(kMenuPageOverlayReload) == reloadPage && !OverlayHudEditPage(0));
    assert(ammoPage->placement.range.step == 10 && reloadPage->placement.range.step == 4 && firePage->placement.range.step == 4);
    assert(OverlayHudEditMenuItemAt(*reloadPage, 5)->action == OverlayHudEditAction::ToggleReloadHideXhair);
    assert(!OverlayHudEditMenuItemAt(*reloadPage, 6) && !OverlayHudEditMenuItemAt(*ammoPage, 0));
    assert(OverlayHudEditMenuItemAt(*firePage, 6)->action == OverlayHudEditAction::ToggleFireRecovery);
    ammoPage->placement.size = 160;
    reloadPage->placement.offsetX = -24;
    firePage->placement.offsetY = 32;
    firePage->placement.enabled = true;
    assert(g_overlayHudSettings.ammo.scale == 160 && g_overlayHudSettings.reload.offsetX == -24
        && g_overlayHudSettings.fire.offsetY == 32 && g_overlayHudSettings.fire.enabled);
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-overlay-frame-") as directory:
        compile_run(source, Path(directory))
    print("PASS: frame routing, visibility, notification pacing, startup retry and menu bindings")


if __name__ == "__main__":
    run()
    verify_bitmap_rendering()
    verify_frame_publication()
