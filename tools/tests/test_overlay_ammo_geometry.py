"""Exercise the production overlay ammo sampler with captured geometry.

This verifies placement and rotation, not the appearance of the game window.
"""
import _fixture_paths
import sys
import tempfile
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp, check_fixture

from test_support.harness import ROOT, block

from skeeto_core_paths import locate
from test_support.harness import compile_run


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
    with tempfile.TemporaryDirectory(prefix="skeeto-ammo-geometry-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=(*CPP17, "/W4", "/WX"))
        check_fixture(exe)

    ammo_settings = locate("skeeto_ammo_map_hud_settings.cpp").read_text(encoding="utf-8-sig")
    migrate_source = r'''
#include "settings/skeeto_overlay_hud_settings.h"
#include "settings/skeeto_settings_fields.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include "settings/skeeto_settings_registry.h"
#include "test_support/settings_capture.h"
#include <initializer_list>
static bool g_ammoSegAbs=false;
static int g_ammoSegOffX=0,g_ammoSegOffY=0;
static int g_ammoGfxStyle=0,g_ammoGfxPos=3,g_ammoGfxScale=100;
'''
    migrate_source += "\n" + block(ammo_settings, r"^struct AmmoGfxLoadState \{") + ";\n"
    # The production table rows and legacy loader, fed one line at a time.
    first = ammo_settings.index('SkeetoField("ammo_gfx_style"')
    last = ammo_settings.index("\n", ammo_settings.index('SkeetoField("ammo_seg_oy"'))
    migrate_source += "static AmmoGfxLoadState g_ammoGfxLoad;\n"
    migrate_source += block(ammo_settings, r"^static int NormalizeAmmoGfxStyle") + "\n"
    migrate_source += "static const SkeetoSettingsField kGfxRows[] = {\n" + ammo_settings[first:last] + "\n};\n"
    migrate_source += block(ammo_settings, r"^static void AmmoMapHudSettingsLoad") + "\n"
    migrate_source += r'''
static bool Load(const char* line, AmmoGfxLoadState& pending) {
 const char* eq = strchr(line, '=');
 char key[64]{};
 memcpy(key, line, static_cast<size_t>(eq - line));
 g_ammoGfxLoad = pending;
 SkeetoSettingsFieldsLoad(kGfxRows, static_cast<int>(sizeof(kGfxRows) / sizeof(kGfxRows[0])), key, eq + 1, true);
 AmmoMapHudSettingsLoad(key, eq + 1);
 pending = g_ammoGfxLoad;
 return true;
}
'''
    migrate_source += block(ammo_settings, r"^static bool ApplyAmmoGfxMigration\(") + "\n"
    migrate_source += r'''
int main(){
 SkeetoSettingsResetAll();
 assert(!g_overlayHudSettings.ammo.enabled && !g_overlayHudSettings.reload.enabled && !g_overlayHudSettings.fire.enabled);
 assert(g_overlayHudSettings.ammo.side==3 && g_overlayHudSettings.reload.hideCrosshair);
 assert(g_overlayHudSettings.fire.showReload && g_overlayHudSettings.fire.showFire);
 auto feed = [](const char* line) { SkeetoSettingsLoadLine(line); };
 OverlayHudSettingsLoadBegin();
 feed("ammo_arc_overlay_ox=76");
 assert(OverlayHudSettingsLoadEnd() && g_overlayHudSettings.ammo.offsetX==0);
 OverlayHudSettingsLoadBegin();
 feed("ammo_arc_overlay_ox=100");
 assert(OverlayHudSettingsLoadEnd() && g_overlayHudSettings.ammo.offsetX==24);
 OverlayHudSettingsLoadBegin();
 feed("ammo_arc_overlay_side=1");
 feed("ammo_arc_overlay_ox=100");
 assert(!OverlayHudSettingsLoadEnd() && g_overlayHudSettings.ammo.offsetX==100 && g_overlayHudSettings.ammo.side==1);
 feed("ammo_arc_overlay=1");
 feed("AMMO_ARC_OVERLAY=0");
 assert(g_overlayHudSettings.ammo.enabled);
 feed("ammo_arc_overlay=0");
 feed("ammo_arc_overlay=bad");
 assert(!g_overlayHudSettings.ammo.enabled);
 feed("ammo_arc_overlay_scale=700");
 feed("reload_ring_overlay=1");
 feed("reload_ring_overlay_hide_xhair=0");
 feed("reload_ring_overlay_size=2");
 feed("fire_gate_overlay=1");
 feed("fire_gate_overlay_reload=0");
 feed("fire_gate_overlay_oy=-9999");
 OverlayHudClampSettings();
 assert(g_overlayHudSettings.ammo.scale==200 && g_overlayHudSettings.reload.size==28);
 assert(g_overlayHudSettings.fire.offsetY==-4096);
 FILE* out = tmpfile();
 assert(out && WriteRegisteredSettingsForFixture(out));
 rewind(out);
 g_overlayHudSettings = {};
 OverlayHudSettingsLoadBegin();
 char line[128];
 int lines = 0;
 while (fgets(line, sizeof(line), out)) {
    feed(line);
    ++lines;
 }
 assert(!ferror(out) && fclose(out)==0 && lines==20);
 assert(!OverlayHudSettingsLoadEnd());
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
       assert(Load("ammo_gfx_style=0", load));
       assert(Load("ammo_gfx_pos=2", load));
       assert(Load("ammo_gfx_scale=125", load));
    };
    if (modernFirst) modern();
    assert(Load("ammo_seg_on=1", load));
    assert(Load("ammo_seg_scale=80", load));
    assert(Load("ammo_arc_pos=1", load));
    if (!modernFirst) modern();
    assert(!ApplyAmmoGfxMigration(load));
    assert(g_ammoGfxStyle==0&&g_ammoGfxPos==2&&g_ammoGfxScale==125);
 }
 // Another file can select segmented mode and its scale without leftover explicit flags.
 AmmoGfxLoadState segments;
 assert(Load("ammo_seg_on=1", segments));
 assert(Load("ammo_seg_scale=80", segments));
 assert(Load("ammo_arc_scale=90", segments));
 assert(ApplyAmmoGfxMigration(segments)&&g_ammoGfxStyle==1&&g_ammoGfxScale==80);
 // Retired mode takes priority over the old segment flag and remains off.
 assert(Load("ammo_gfx_mode=2", segments));
 assert(ApplyAmmoGfxMigration(segments)&&g_ammoGfxStyle==0&&g_ammoGfxScale==90);
 assert(!ApplyAmmoGfxMigration(AmmoGfxLoadState{}));
 std::puts("PASS: overlay defaults, explicit settings, legacy anchor, bounds and 20-key round trip");
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-ammo-migration-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", migrate_source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp, locate("skeeto_overlay_hud_settings.cpp"), locate("skeeto_settings_registry.cpp"),
                     locate("skeeto_settings_fields.cpp")],
                    exe, flags=(*CPP17, "/W4", "/WX", "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
        check_fixture(exe)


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

static void VerifySmallReadout(HudLayerSnapshot frame, int radius, int thick, int clip, int capacity) {
    frame.ammoRadius = radius;
    frame.ammoThick = thick;
    frame.ammoClip = clip;
    frame.ammoMaxClip = capacity;
    frame.ammoA0 = -.88f;
    frame.ammoA1 = .88f;
    HudLayerBounds b{};
    assert(HudLayerCalcBounds(frame, HudLayerKind::Ammo, &b));
    Gdiplus::Bitmap image(b.width, b.height, PixelFormat32bppPARGB);
    {
        Gdiplus::Graphics gfx(&image);
        assert(HudLayerRender(gfx, HudLayerKind::Ammo, frame, b));
    }
    // Expect the numerator and denominator to each span at least two digits.
    // An automatic wrap used to leave the last M60 zero on its own line.
    for (int sign = -1; sign <= 1; sign += 2) {
        int first = 9, last = -9;
        for (int dy = 2; dy <= 9; ++dy)
            for (int dx = -8; dx <= 8; ++dx) {
                Gdiplus::Color pixel;
                assert(image.GetPixel(b.centerX + dx, b.centerY + sign * dy, &pixel) == Gdiplus::Ok);
                if (pixel.GetAlpha() > 185 && pixel.GetR() > 155) {
                    if (dx < first) first = dx;
                    if (dx > last) last = dx;
                }
            }
        assert(last - first >= 7);
    }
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
    VerifySmallReadout(frame, 15, 3, 18, 30);
    VerifySmallReadout(frame, 23, 4, 150, 150);
    VerifySmallReadout(frame, 23, 4, 98, 150);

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
    page_h = locate("skeeto_menu_page.h").read_text(encoding="utf-8-sig")
    row_lookup = block(page_h, r"^template <typename Item, size_t N>\r?\nconstexpr const Item\* MenuRowAt\(") + "\n"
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
''' + row_lookup + pages + r'''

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
    assert(OverlayHudEditMenuItemAt(*reloadPage, 0, 2)->action == OverlayHudEditAction::ToggleReloadHideXhair);
    assert(!OverlayHudEditMenuItemAt(*reloadPage, 0, 6) && !OverlayHudEditMenuItemAt(*ammoPage, 0, 0));
    assert(OverlayHudEditMenuItemAt(*firePage, 0, 3)->action == OverlayHudEditAction::ToggleFireRecovery);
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
