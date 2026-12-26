#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ui_main/art/skeeto_mainui_themes.h"
#include <algorithm>
#include <cmath>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace skmainart {
struct Tile { int x,y,w,h; };
enum class Part {
    Horizon,Wordmark,Rail,Row,Mode,Feature,Focus,Utility,Danger,Panel,Rule,Knob,Cursor,Glow,Beam,Swatch,Particle,Inlay,Count
};
inline constexpr int featureActions[]={108,916,220};
struct Atlas {
    // Logical drawing bounds. Stamp sizes can instead match the on-screen
    // pixel grid inside these doubled allocation cells.
    static constexpr Tile design[]={
        {4,4,744,98},{4,110,280,48},{848,4,172,388},
        {4,168,232,36},{4,212,232,36},{4,256,232,36},{4,300,232,36},{4,344,232,36},{4,388,232,36},
        {302,114,350,186},{305,319,262,8},{580,316,14,14},{608,316,18,23},{664,110,168,168},{650,318,98,30},{652,370,46,26},
        {310,346,64,64},{378,346,264,80}
    };
    static_assert(_countof(design)==int(Part::Count));
    int id;
    const Style* style;
    Tile regions[int(Part::Count)];
    Tile marks[49];
    Tile featured[_countof(featureActions)];
    Tile chevron;
    Tile get(Part p) const {return regions[int(p)];}
};
inline constexpr int width=2048,height=1024;
const Atlas* Acquire(int theme,float scale);
}

namespace skmain {
// Artist coordinates stay in the parent tile's design units even when the
// settings preview crops the panorama or the layout stretches a row.
struct Motion {
    skmainart::Part layer;
    DWORD tick;
    float shine;
    int alpha;
    int x,y,w,h;
    float cropX,designW,designH;
    float phase(DWORD period) const { return (tick%period)/float(period); }
    void Stamp(skmainart::Part image,float left,float top,float width,float height,
               float opacity=1.f,bool flip=false) const;
};
}
