#include <algorithm>
#include "view/skeeto_spread_ink.h"
#include "view/skeeto_xhair_style.h"

namespace spread_art::detail {
namespace {
// Rest poses only read 0..5 and 34..35. Reuse the intervening rotation
// tiles for lit facets and the rest for mirrored wings, arcs and flares.
constexpr int Shine = Rotor+2, ShineFrames = (Steps-2)/2;
constexpr int Wings = Rotor+Steps+2, Waves = Wings+4, WaveFrames = 8;
constexpr int Stars = Waves+2*WaveFrames, StarFrames = 8;
static_assert(Stars+StarFrames <= Columns*Columns);

float smooth(float x) {
    if (x >= 1) return 1;
    if (x <= 0) return 0;
    return x*x*(3-2*x);
}

void Recoil(Pose& p, const Accents& a, float t) {
    const float ms = t*600;
    const float kick = p.px(8)*smooth(ms/90)*(ms <= 100 ? 1.f : std::exp((100-ms)*.0068f));
    for (int i=0; i<p.layout.count; i+=4) {
        if (i == 4*a.anchor) continue;
        auto* group = p.layout.pieces+i;
        const float d = std::sqrt(group->dx*group->dx+group->dy*group->dy);
        const float ratio = 1.f + kick/d;
        for (int j=0; j<4; ++j) {
            group[j].dx *= ratio;
            group[j].dy *= ratio;
        }
    }
}

// In the local basis the two winglets move equal distances in opposite
// directions. Rotate that pair as a unit for the diagonal styles.
void OpenWings(Pose& p, const Accents& a, float t) {
    const float ms = t*640;
    const float open = smooth(ms/220)*(1-smooth((ms-220)/420));
    const int alpha = open >= .5f ? 255 : int(std::lround(510*open));
    if (!alpha) return;
    const float d = (std::max)(p.px(18),p.r+p.px(float(a.wing)));
    const float y = p.px(3+6*open);
    if (a.diagonalWings) {
        const float low = (d-y)*.70710678f, high = (d+y)*.70710678f;
        p.quad(Wings,high,low,alpha);
        p.quad(Wings+2,low,high,alpha);
    } else {
        p.quad(Wings,d,-y,alpha);
        p.quad(Wings+2,d,y,alpha);
    }
}

void Glint(Pose& p, const Accents& a, float t) {
    const int tile = Shine + 2*int(t*ShineFrames);
    auto* facets = p.layout.pieces+4*a.lit;
    for (int i=0; i<4; ++i) facets[i].tile = tile+(i&1);
    const float v = 1-std::abs(22*t-1-a.shine)/6;
    if (v <= 0) return;
    const int star = Stars+int(std::lround((StarFrames-1)*v));
    const int alpha = int(std::lround(255*smooth(3*v)*smooth((1-t)*12)));
    if (alpha) p.sparks(p.r+p.px(float(a.shine)),a.diagonalLight ? .5f : 0.f,star,alpha);
}

void Echo(Pose& p, const Accents& a, float t) {
    const int alpha = int(std::lround(255*std::sin(2*Quarter*std::sqrt(t))));
    if (alpha <= 0) return;
    const float d = p.r+p.px(a.wave+12*t*(2-t));
    const float x = a.diagonalLight ? d*.70710678f : d;
    p.quad(Waves+2*int(t*WaveFrames),x,a.diagonalLight ? x : 0.f,alpha);
}

struct Effect {
    unsigned duration;
    void (*apply)(Pose&, const Accents&, float);
};
constexpr Effect effects[] = {{600,Recoil},{640,OpenWings},{550,Glint},{550,Echo}};
static_assert(sizeof(effects)/sizeof(Effect) + 3 == kXhairRingMotionCount);
}

unsigned EffectDuration(int mode) {
    return effects[mode-3].duration;
}
void ApplyEffect(Pose& p, const Accents& accents, int mode, float phase) {
    effects[mode-3].apply(p,accents,phase);
}

void PaintAccents(Ink& a, const Accents& accents) {
    for (int i=0; i<2; ++i) {
        a.at(Wings+2*i,accents.diagonalWings ? 45.f : 0.f);
        const float s = i ? 1.f : -1.f;
        a.plane({{-1,-s},{2,-.6f*s},{4,2.1f*s},{1.8f,6*s},{1.3f,2.6f*s}},a.dye,.8f);
        a.plane({{-1,-s},{4,2.1f*s},{1.3f,2.6f*s}},a.white);
    }
    for (int i=0; i<WaveFrames; ++i) {
        a.at(Waves+2*i,accents.diagonalLight ? 45.f : 0.f);
        const float degrees = (5.f+i)*180.f/(32*2*Quarter);
        a.band(-32,32,-degrees,2*degrees,3.4f,a.edge);
        a.band(-32,32,-degrees,2*degrees,1.85f,a.dye);
        a.band(-32,32,-degrees*.42f,degrees*.84f,1.4f,a.white);
    }
    for (int i=0; i<StarFrames; ++i) {
        a.at(Stars+i);
        const float d = 6.f*(i+1)/StarFrames, h = .2f*d;
        a.plane({{0,-d},{h,-h},{d,0},{h,h},{0,d},{-h,h},{-d,0},{-h,-h}},a.white);
    }
}

void FinishAccents(unsigned char* rgba, const Stamp& lit) {
    // Sample the resting motif once, in 2x atlas pixels. Preserve its exact
    // alpha mask at every phase, including the transparent filtering gutter.
    for (int y=0; y<Tile; ++y) {
        for (int x=0; x<Tile; ++x) {
            const auto* src = rgba+offset(lit.tile,x,y);
            if (!src[3]) continue;
            const float u = lit.dx+(x+.5f-Tile/2)*.5f;
            const float v = lit.dy+(y+.5f-Tile/2)*.5f;
            const float radius = std::sqrt(u*u+v*v)-16;
            for (int i=0; i<ShineFrames; ++i) {
                const float t = (i+.5f)/ShineFrames;
                const float light = .92f*smooth(1-std::abs(radius-(22*t-1))/5)
                    *smooth(t*10)*smooth((1-t)*10);
                auto* dest = rgba+offset(Shine+2*i,x,y);
                for (int c=0; c<3; ++c) dest[c] = BYTE(src[c]+light*(255-src[c])+.5f);
                dest[3] = src[3];
            }
        }
    }
    for (int i=0; i<ShineFrames; ++i) perpendicular(rgba,Shine+2*i);
    for (int i=Wings; i<Stars; i+=2) perpendicular(rgba,i);
    for (int i=0; i<StarFrames; ++i) radial(rgba,Stars+i);
}
}
