#pragma once
#include "menu/shell/art/skeeto_menu_themes.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <algorithm>
#include <cmath>
namespace Gdiplus { using std::min; using std::max; }
#include <objidl.h>
#include <gdiplus.h>

namespace skmenuart {
// Design pixels. Each tile has a transparent gutter on all four sides.
struct Tile { int x,y,w,h; };
inline constexpr Tile skyline{2,2,600,80}, band{2,86,600,44}, focus{2,134,600,32},
    deck{2,170,600,48}, logo{610,2,40,40}, wordmark{656,2,124,28}, cap{788,2,28,24},
    arrow{820,2,24,24}, next{848,2,24,24}, switchRail{878,2,32,18}, dot{916,2,12,12},
    keyWide{936,2,56,24}, grain{610,168,384,80};
constexpr Tile Number(int n) { return {610+20*n,46,16,20}; }
enum SymbolId {
    Vision=1, SearchLens, Hit, Reticle, Pulse, Globe, Layers, Layout, Script,
    Boost, Landscape, Compass, Sweep, Sidearm, Mixer, Eye, Repair, Shield,
    Chain, Server, Trophy, BrushTip, Document, About, Plugin, Generic
};
constexpr Tile Icon(int i) { return {610+(i-1)%13*30,74+(i-1)/13*30,24,24}; }

static_assert(Icon(Generic).y+Icon(Generic).h<grain.y, "Menu symbols need another atlas row");

void Masthead(Gdiplus::Graphics& g);
void Symbol(Gdiplus::Graphics& g,int index);
int SymbolIndex(int targetPage);
void Monogram(Gdiplus::Graphics& g,const Theme& theme);
const Theme* Acquire(int selection,float scale,int& id);
bool Stamp(int id,Tile t,int x,int y,int w,int h,COLORREF color=RGB(255,255,255),int alpha=255,bool flip=false);
}
