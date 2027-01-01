#include "view/skeeto_spread_ink.h"
#include "view/skeeto_xhair_style.h"

namespace spread_art {
using namespace detail;
namespace {

// ORBIT. Two concentric tracks move past the four fixed sight teeth.
void OrbitDial(Ink& a) {
    a.plane({{0,0},{4.7f,-2.35f},{4,0},{4.7f,2.35f}},a.white,1);
}
void OrbitTrack(Ink& a) {
    a.band(-12,13,-35,70,4.6f,a.edge);
    a.band(-12,13,-33,66,2.45f,a.dye);
    a.band(-12,13,-14,28,2.45f,a.glint);
    a.band(-12,16.3f,-24,48,2.7f,a.edge);
    a.band(-12,16.3f,-22,44,1.1f,a.white);
    for (float s : {-1.f,1.f}) {
        a.band(-12,13,s*25-2,4,3,a.edge);
        a.band(-12,16.3f,s*31-3,6,3.6f,a.edge);
        a.band(-12,16.3f,s*31-2,4,2.1f,a.dye);
    }
    a.plane({{1,0},{4.3f,-2.4f},{7,0},{4.3f,2.4f}},a.edge,.55f);
    a.plane({{2.3f,0},{4.3f,-1.4f},{6,0},{4.3f,1.4f}},a.white);
}
void Orbit(Pose& p) {
    p.quad(Fixed,p.r,0);
    p.wheel(p.r+p.px(7),.5f+p.turn);
}

// VIEWFINDER. Four scale marks revolve inside a fixed, double-bevel frame.
// The arms are cut through at the ends so the registration ticks stand free.
void FinderShoe(Ink& a) {
    a.stroke({{-9,-1.1f},{-3.5f,-1.1f},{-1.1f,-3.5f},{-1.1f,-9}},a.dye,2.25f,1.1f);
    a.stroke({{-6.3f,-2.4f},{-6.3f,.25f}},a.edge,1.3f);
    a.stroke({{-2.4f,-6.3f},{.25f,-6.3f}},a.edge,1.3f);
    a.stroke({{-3.8f,-1.15f},{-1.15f,-3.8f}},a.glint,1.5f);
    a.plane({{-5,3},{-1,3},{3,-1},{3,-5},{1,-3},{1,-1.8f},{-1.8f,1},{-3,1}},a.white,.95f);
}
void FinderSweep(Ink& a) {
    a.plane({{0,-.95f},{4.2f,-.95f},{4.2f,.95f},{0,.95f}},a.white,1);
}
void Finder(Pose& p) {
    const float d = std::round(p.r*.707107f+p.px(11.5f));
    p.quad(Fixed,d,d);
    p.wheel(p.r,p.turn);
}

// LOTUS. The bright central fold follows the rib of each translucent petal.
// Two swept sepals hold it in place, with a vein of air on either side.
void LotusHeart(Ink& a) {
    a.plane({{0,0},{2.5f,-1.5f},{4.3f,0},{2.5f,1.5f}},a.glint,.85f);
}
void LotusPetal(Ink& a) {
    GraphicsPath leaf;
    leaf.AddBezier(0.f,0.f, 6.f,-1.3f, 5.2f,-6.f, 13.5f,0.f);
    leaf.AddBezier(13.5f,0.f, 5.2f,6.f, 6.f,1.3f, 0.f,0.f);
    Pen border(a.edge,1.9f);
    border.SetLineJoin(LineJoinRound);
    a.g.DrawPath(&border,&leaf);
    LinearGradientBrush wash(PointF(2,0),PointF(14,0),a.dye,a.glint);
    a.g.FillPath(&wash,&leaf);
    a.plane({{2.8f,0},{7.6f,-1.6f},{11.4f,0},{7.6f,1.6f}},a.depth);
    a.plane({{5,0},{8,-.85f},{9.7f,0},{8,.85f}},a.white);
    for (float s : {-1.f,1.f}) {
        GraphicsPath fold;
        fold.AddBezier(.2f,s*.6f, 1.f,s*6.1f, 5.7f,s*7.8f, 10.5f,s*6.6f);
        fold.AddBezier(10.5f,s*6.6f, 6.5f,s*3.2f, 3.f,s*5.2f, .2f,s*.6f);
        a.g.DrawPath(&border,&fold);
        SolidBrush veil(a.dye);
        a.g.FillPath(&veil,&fold);
        a.stroke({{1.8f,3.4f*s},{4.4f,5.5f*s},{6.8f,6.3f*s}},a.glint,.85f);
    }
}
void LotusPearl(Ink& a) {
    a.plane({{0,-2},{2,0},{0,2},{-2,0}},a.glint,.85f);
}
void Lotus(Pose& p) {
    p.quad(Fixed,p.r,0);
    p.wheel(p.r+p.px(6),.5f-p.turn);
    p.sparks(p.r+p.px(12),-p.turn);
}

// PRISM. A cut-glass spear and a separate, polished setting. The narrow
// reflected face is bright at the point and tinted toward the wider base.
void PrismFacet(Ink& a) {
    a.plane({{0,0},{7.8f,-4.1f},{10.4f,0},{7.8f,4.1f}},a.dye,1.1f);
    a.plane({{0,0},{7.8f,-4.1f},{6.6f,-1.5f}},a.white);
    a.plane({{0,0},{6.6f,-1.5f},{8,0}},a.glint);
    a.plane({{0,0},{6.6f,1.5f},{7.8f,4.1f}},a.depth);
    a.plane({{0,0},{8,0},{6.6f,1.5f}},a.dye);
    a.plane({{6.6f,-1.5f},{7.8f,-4.1f},{10.4f,0},{8,0}},a.depth);
    a.plane({{6.6f,1.5f},{10.4f,0},{7.8f,4.1f}},a.glint);
    a.plane({{5.4f,0},{7.8f,-.85f},{9,0},{7.8f,.85f}},a.white);
    a.plane({{8,-6},{13.7f,0},{8,6},{11.6f,0}},a.dye,.85f);
    a.plane({{11.6f,0},{13.7f,0},{10.5f,3.5f}},a.glint);
}
void PrismFlare(Ink& a) {
    a.plane({{0,-3.5f},{.8f,-.8f},{3.5f,0},{.8f,.8f},{0,3.5f},{-.8f,.8f},{-3.5f,0},{-.8f,-.8f}},a.white,.8f);
}
void Prism(Pose& p) {
    p.wheel(p.r,p.turn);
    p.sparks(p.r+p.px(5.5f),p.turn+.5f);
}

// RAZOR. A hooked blade with an open notch and a sharpened silver edge.
// Its trailing cut follows the sweep while the inner teeth stay on axis.
void RazorTooth(Ink& a) {
    a.plane({{0,0},{3.6f,-1.8f},{3.6f,1.8f}},a.white,.95f);
}
void RazorBlade(Ink& a) {
    GraphicsPath blade;
    blade.AddBezier(-1.65f,-12.f, 3.6f,-9.6f, 7.2f,-4.f, 6.2f,4.9f);
    blade.AddLine(6.2f,4.9f, 4.f,2.5f);
    blade.AddBezier(4.f,2.5f, 3.5f,5.4f, 1.4f,7.5f, -1.2f,8.3f);
    blade.AddBezier(-1.2f,8.3f, .1f,5.8f, .3f,1.4f, -.4f,-1.2f);
    blade.AddLine(-.4f,-1.2f, 2.f,.2f);
    blade.AddBezier(2.f,.2f, 1.7f,-4.f, 1.4f,-8.7f, -1.65f,-12.f);
    Pen keyline(a.edge,1.95f);
    keyline.SetLineJoin(LineJoinRound);
    a.g.DrawPath(&keyline,&blade);
    SolidBrush enamel(a.dye);
    a.g.FillPath(&enamel,&blade);
    a.plane({{-1.65f,-12},{1.6f,-8.2f},{3.2f,-5.1f},{5,1},{2,.2f},{1.4f,-5.6f}},a.depth);
    a.plane({{-1.65f,-12},{1.2f,-10},{3.6f,-6.8f},{5.2f,-2.7f},{2,-7}},a.white);
    a.plane({{-1.2f,8.3f},{.2f,4.5f},{-.4f,-1.2f},{1.8f,.4f},{1,4.8f}},a.glint);
    a.plane({{2.2f,1.2f},{6.2f,4.9f},{4,2.5f},{3,5.5f}},a.depth);
}
void Razor(Pose& p) {
    p.quad(Fixed,p.r,0);
    p.wheel(p.r+p.px(8.6f),.5f+p.turn);
}

// PULSE. Stationary split bars keep the center readable even at full turn.
// The end caps extend as they line up with the bars, then retract.
void PulseRail(Ink& a) {
    a.plane({{0,-1},{8,-1},{8,1},{0,1}},a.dye,1);
    a.plane({{0,-1},{2,-1},{2,1},{0,1}},a.white);
    a.stroke({{5,-1.2f},{5,1.2f}},a.edge,1.15f);
}
void PulseEcho(Ink& a) {
    a.plane({{0,-4.2f},{2.4f,-1.8f},{2.4f,1.8f},{0,4.2f}},a.dye,.95f);
    a.plane({{4.5f,-1.2f},{6.3f,-1.2f},{6.3f,1.2f},{4.5f,1.2f}},a.white,.9f);
}
void Pulse(Pose& p) {
    p.quad(Fixed,p.r,0);
    const float pulse = std::sin(p.turn*2*Quarter);
    p.wheel(p.r+p.px(7.5f+6*pulse*pulse),.5f-p.turn);
}

// RIME. Pairs of ice branches grow from a single needle. Diamond flakes
// stay midway between the branches as the entire crystal turns.
void RimeNeedle(Ink& a) {
    for (float s : {-1.f,1.f}) {
        a.plane({{.7f,0},{6.4f,6.6f*s},{6.1f,3.6f*s},{3.1f,0}},a.dye,.85f);
        a.plane({{5.1f,0},{10.4f,5.7f*s},{10,3.1f*s},{7.8f,0}},a.glint,.85f);
    }
    a.plane({{0,0},{3.1f,-1.1f},{8,-.75f},{11.4f,-1.4f},{14.1f,0},
             {11.4f,1.4f},{8,.75f},{3.1f,1.1f}},a.dye,.7f);
    a.plane({{0,0},{11.4f,-.8f},{14.1f,0},{11.4f,.8f}},a.white);
}
void RimeFlake(Ink& a) {
    a.plane({{0,-2.4f},{2.4f,0},{0,2.4f},{-2.4f,0}},a.glint,.8f);
    a.plane({{0,-1.1f},{1.1f,0},{0,1.1f},{-1.1f,0}},a.depth);
}
void Rime(Pose& p) {
    p.wheel(p.r,-p.turn);
    p.sparks(p.r+p.px(10.5f),.5f-p.turn);
}

// CORONA. A hollow crown of rays turns around four counter-rotating
// points of light. Their separate radii keep the two paths clear.
void CoronaCrown(Ink& a) {
    for (float s : {-1.f,1.f}) {
        a.plane({{-1,0},{-1.5f,5*s},{-2.6f,8.1f*s},{.8f,6.6f*s},{1.9f,5*s},
                 {5.8f,7.9f*s},{4.2f,3.7f*s},{6.7f,1.5f*s},{3.7f,0}},a.dye,1);
        a.plane({{.2f,0},{-.6f,5*s},{1.6f,2.8f*s},{4,5.4f*s},{3,2*s},{4.3f,0}},a.depth);
        a.plane({{-2.6f,8.1f*s},{-1.3f,4.5f*s},{-.6f,.1f},{.6f,2*s},{-.4f,6.1f*s}},a.glint);
    }
    a.plane({{.6f,0},{5.2f,-2.7f},{13.6f,0},{5.2f,2.7f}},a.dye,1);
    a.plane({{.6f,0},{5.2f,-1.5f},{13.6f,0},{5.2f,1.5f}},a.white);
    a.plane({{3.2f,0},{5.2f,-1.2f},{7.2f,0},{5.2f,1.2f}},a.depth);
}
void CoronaStar(Ink& a) {
    a.plane({{0,-1.8f},{1.8f,0},{0,1.8f},{-1.8f,0}},a.dye,.85f);
}
void Corona(Pose& p) {
    p.wheel(p.r+p.px(8),p.turn);
    p.sparks(p.r,.5f-p.turn);
}

struct Design {
    void (*fixed)(Ink&);
    void (*rotor)(Ink&);
    void (*spark)(Ink&);
    void (*pose)(Pose&);
    float travel;
    float period;
    Accents accents;
};
constexpr Design designs[] = {
    {OrbitDial,OrbitTrack,nullptr,Orbit,.82f,2450,     {0,1,false,true,   9,11,15}},
    {FinderShoe,FinderSweep,nullptr,Finder,.5f,1800,  {1,0,false,true,  10,16,20}},
    {LotusHeart,LotusPetal,LotusPearl,Lotus,.42f,3800,{0,1,false,true,  10,15,20}},
    {nullptr,PrismFacet,PrismFlare,Prism,.5f,2900,    {0,0,true, false, 12,12,15}},
    {RazorTooth,RazorBlade,nullptr,Razor,.9f,1650,    {0,1,false,true,   8,12,16}},
    {PulseRail,PulseEcho,nullptr,Pulse,.5f,2100,      {0,1,false,true,  12,13,15}},
    {nullptr,RimeNeedle,RimeFlake,Rime,.38f,4450,     {0,0,true, false, 14,12,16}},
    {nullptr,CoronaCrown,CoronaStar,Corona,.64f,3600,  {1,0,true, false, 14,16,23}}
};
static_assert(sizeof(designs)/sizeof(Design) + 1 == kXhairRingStyleCount);
}

bool Bake(unsigned char* rgba, unsigned rgb, int style, bool accents) {
    if (style < 1 || style >= kXhairRingStyleCount) return false;
    const Design& design = designs[style-1];
    {
        Bitmap image(Side,Side,Side*4,PixelFormat32bppARGB,rgba);
        Graphics g(&image);
        if (image.GetLastStatus()!=Ok || g.GetLastStatus()!=Ok || g.Clear(Color(0,0,0,0))!=Ok) return false;
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        const int r=GetRValue(rgb), green=GetGValue(rgb), b=GetBValue(rgb);
        Ink a{g,pigment(r,green,b),pigment(170+r/3,185+green/4,192+b/5),
              pigment(10+r/3+green/12,14+green/3+b/6,30+b/3+r/6+green/5)};
        a.at(Dot);
        a.plane({{-1.2f,-1.2f},{1.2f,-1.2f},{1.2f,1.2f},{-1.2f,1.2f}},a.white,1);
        if (design.fixed) {
            a.at(Fixed);
            design.fixed(a);
        }
        if (design.spark) {
            a.at(Spark);
            design.spark(a);
        }
        // Non-rotating effects only need the resting 0 and 45 degree tiles.
        const int stride = accents ? Steps/2 : 1;
        for (int i=0; i<Steps; i+=stride) {
            a.at(Rotor+2*i,i*90.f/Steps);
            design.rotor(a);
        }
        if (accents) PaintAccents(a,design.accents);
        if (g.GetLastStatus()!=Ok) return false;
    }
    radial(rgba,Dot);
    if (design.spark) radial(rgba,Spark);
    if (design.fixed) perpendicular(rgba,Fixed);
    if (accents) {
        perpendicular(rgba,Rotor);
        perpendicular(rgba,Rotor+Steps);
        const auto rest = Arrange(style,16,1080,100,false,0,0);
        FinishAccents(rgba,rest.pieces[4*design.accents.lit]);
    } else {
        for (int i=0; i<Steps; ++i) perpendicular(rgba,Rotor+2*i);
    }
    return true;
}

float Motion::update(int design, int motion, int radius, int height, std::uint32_t now) {
    const auto& spec = designs[design-1];
    const auto dt = now-last;
    const bool reset = style!=design || mode!=motion || dt>250;
    last = now;
    style = design;
    mode = motion;
    if (!motion) return turn=0;
    if (motion >= 3) {
        const unsigned duration = EffectDuration(motion);
        if (reset) elapsed = duration;
        else {
            if (elapsed < duration) elapsed += dt;
            // Let a sweep finish during automatic fire. A constant spread,
            // even a wide shotgun pattern, never starts another cycle.
            if (elapsed >= duration && radius > previousRadius) elapsed = 0;
        }
        previousRadius = radius;
        return elapsed < duration ? float(elapsed)/duration : 0.f;
    }
    if (motion == 2) {
        constexpr float continuousSpeed = 1.4f;
        turn = reset ? 0.f : turn + dt*continuousSpeed/spec.period;
        turn -= std::floor(turn);
    } else {
        // A shotgun can be wide even at rest. Respond to widening, then
        // settle square on the axes at any steady spread, including zoom.
        const float current = radius*1080.f/height;
        if (reset || current < resting) resting = current;
        const float spread = (current-resting)/22.f;
        resting += (current-resting)*(1.f-std::exp(-float(dt)/330.f));
        const float t = spread > 1 ? 1 : spread;
        const float target = t*(2.f-t)*spec.travel;
        turn = reset ? target : turn+(target-turn)*(1.f-std::exp(-float(dt)/72.f));
        if (turn < .0005f) turn = 0;
    }
    return turn;
}

Layout Arrange(int style, int radius, int height, int scale, bool center, int mode, float phase) {
    if (style < 1 || style >= kXhairRingStyleCount) return {};
    Pose p{};
    const float base = height < 900 ? 900.f : (height > 2160 ? 2160.f : float(height));
    p.layout.half = int(std::lround(16.f * base * scale / 108000.f));
    p.unit = p.layout.half / 16.f;
    p.r = radius < p.px(5) ? p.px(5) : float(radius);
    p.turn = mode == 1 || mode == 2 ? phase : 0.f;
    const Design& design = designs[style-1];
    design.pose(p);
    if (mode >= 3 && phase > 0.f && phase < 1.f) ApplyEffect(p,design.accents,mode,phase);
    if (center) p.layout.pieces[p.layout.count++] = {Dot,0,0,false,false};
    return p.layout;
}
}
