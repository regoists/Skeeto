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
    Horizon,Wordmark,Rail,Row,Mode,Feature,Focus,Utility,Danger,Panel,Rule,Knob,Cursor,Glow,Beam,Swatch,Count
};
inline constexpr int featureActions[]={108,916,220};
struct Atlas {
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
