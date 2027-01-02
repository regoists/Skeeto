#include "view/skeeto_spread_sight.h"
#include "view/skeeto_spread_art.h"
#include "view/skeeto_spread_sample.h"
#include "shared/skeeto_animation_clock.h"
#include "view/skeeto_xhair_engine.h"
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_palette.h"
#include "view/skeeto_freecam_fpb.h"
#include "view/skeeto_cf_xhair.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "settings/skeeto_hud_visibility.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <cmath>
#include <memory>

namespace {
using namespace spread_art;
struct Atlas {
    void* surface = nullptr;
    int id = -1, epoch = -1, color = -1, style = -1;
    bool accents = false, ready = false;
    DWORD failedAt = 0;
};
Atlas atlas;
struct Frame {
    int width, height, radius;
};
Frame frame;
Motion motion;

bool Upload(unsigned char* pixels) {
    auto factory = SurfFindRgbaTextureFactory();
    if (!factory.create) return false;
    __try {
        if (atlas.id < 0) atlas.id = factory.create(factory.surface,true);
        if (atlas.id < 0) return false;
        SurfSetTextureRGBA(atlas.id,pixels,Side,Side,1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    int w = 0, h = 0;
    return SurfTryTextureSize(atlas.id,&w,&h) && w == Side && h == Side;
}

bool EnsureAtlas(int color, int style, bool accents) {
    const int epoch = SurfUiFontEpoch();
    if (atlas.surface != g_surf) {
        atlas = {};
        atlas.surface = g_surf;
    }
    if (atlas.epoch == epoch && atlas.color == color && atlas.style == style && atlas.accents == accents) {
        if (atlas.ready) return true;
        if (GetTickCount() - atlas.failedAt < 3000u) return false;
    }
    atlas.epoch = epoch;
    atlas.color = color;
    atlas.style = style;
    atlas.accents = accents;
    atlas.ready = false;
    atlas.failedAt = GetTickCount();
    std::unique_ptr<unsigned char[]> pixels(new(std::nothrow) unsigned char[Side*Side*4]);
    if (!pixels) return false;
    XhairGdiplusInit();
    {
        XhairGdiBorrow borrow;
        if (!borrow.live || !Bake(pixels.get(),kXhairColorRgb[color],style,accents)) return false;
    }
    atlas.ready = Upload(pixels.get());
    return atlas.ready;
}
}

bool SpreadSightPrepare() {
    if (g_optPauseSampling || g_freeCamFlying || CfXhairWanted()) return false;
    spread_sight::Sample sample{};
    if (!spread_sight::ReadLocalGun(sample) || !MenuEnsureSurf()
        || !SurfGetScreenSize(&frame.width,&frame.height) || frame.width < 80 || frame.height < 80)
        return false;
    frame.radius = sample.radius(frame.width,g_xhairSettings.ringMode);
    return EnsureAtlas(g_xhairSettings.ringColor,g_xhairSettings.ringStyle,UsesAccents(g_xhairSettings.ringMotion));
}

bool SpreadSightDraw() {
    const auto& s = g_xhairSettings;
    const bool center = !s.enabled && !s.textureEnabled && !XhairSuiteActive();
    const float phase = motion.update(s.ringStyle,s.ringMotion,frame.radius,frame.height,SkeetoAnimationMs());
    const Layout layout = Arrange(s.ringStyle,frame.radius,frame.height,s.ringScale,center,s.ringMotion,phase);
    const int opacity = XhairRingAlphaEngine();
    int lastAlpha = -1;
    for (int i=0; i<layout.count; ++i) {
        const Stamp& part = layout.pieces[i];
        const int dx = int(std::lround(part.dx)), dy = int(std::lround(part.dy));
        const int x = frame.width/2 + dx, y = frame.height/2 + dy;
        const int half = layout.half;
        if (x+half<=0 || x-half>=frame.width || y+half<=0 || y-half>=frame.height) continue;
        const int alpha = (opacity*part.alpha+127)/255;
        if (alpha != lastAlpha) {
            SurfColor(255,255,255,alpha);
            lastAlpha = alpha;
        }
        // Keep the quad pixel-aligned. Move the subpixel remainder into the
        // transparent atlas gutter, undoing Surface's half-texel inset.
        constexpr int columns = Side / Tile;
        const float ratio = float(Tile)/(2*half);
        const float du = (dx-part.dx)*(part.mirror ? -ratio : ratio);
        const float dv = (dy-part.dy)*(part.flip ? -ratio : ratio);
        const float u = (part.tile%columns*Tile-.5f+du)/(Side-1);
        const float v = (part.tile/columns*Tile-.5f+dv)/(Side-1);
        constexpr float span = float(Tile)/(Side-1);
        if (!SurfDrawTexturedUv(x-half,y-half,x+half,y+half,atlas.id,
            part.mirror ? u+span : u, part.flip ? v+span : v,
            part.mirror ? u : u+span, part.flip ? v : v+span)) {
            atlas.ready = false;
            atlas.failedAt = GetTickCount();
            return false;
        }
    }
    return center;
}
