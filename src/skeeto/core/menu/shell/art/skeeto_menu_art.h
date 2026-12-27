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
struct Tile {
    int x,y,w,h;
    constexpr bool operator==(Tile other) const { return x==other.x && y==other.y; }
    constexpr bool operator!=(Tile other) const { return !(*this==other); }
};
inline constexpr Tile skyline{2,2,600,80}, band{2,83,600,44}, focus{2,128,600,32},
    deck{2,161,600,48}, searchBand{2,210,600,43},
    logo{610,2,40,40}, wordmark{656,2,124,28}, cap{788,2,28,24},
    arrow{820,2,24,24}, next{848,2,24,24}, switchRail{878,2,32,18}, dot{916,2,12,12},
    keyWide{936,2,56,24}, grain{610,168,384,80},
    pressed{610,136,28,24}, spark{644,136,26,26}, trail{676,136,88,26},
    rowCap{770,136,28,24}, footerCap{804,136,28,24}, footerZero{840,136,16,20},
    pagerCap{860,136,28,24};
constexpr Tile Number(int n) { return {610+20*n,46,16,20}; }
constexpr Tile RowNumber(int n) { return {810+20*n,46,16,20}; }
enum SymbolId {
    Vision=1, SearchLens, Hit, Reticle, Pulse, Globe, Layers, Layout, Script,
    Boost, Landscape, Compass, Sweep, Sidearm, Mixer, Eye, Repair, Shield,
    Chain, Server, Trophy, BrushTip, Document, About, Plugin, KeyMacro, SupportHeart, Generic
};
constexpr Tile Icon(int i) { return {610+(i-1)%14*28,74+(i-1)/14*30,24,24}; }

static_assert(Icon(Generic).y+Icon(Generic).h<pressed.y, "Menu symbols need another atlas row");
static_assert(searchBand.y+searchBand.h<256);
static_assert(RowNumber(9).x+RowNumber(9).w<1024);

void Masthead(Gdiplus::Graphics& g);
void Symbol(Gdiplus::Graphics& g,int index);
int SymbolIndex(int targetPage);
void Monogram(Gdiplus::Graphics& g,const Theme& theme);
const Theme* Acquire(int selection,float scale,int& id,int fontTall);
bool Stamp(int id,Tile t,int x,int y,int w,int h,COLORREF color=RGB(255,255,255),int alpha=255,bool flip=false);
bool StampPanel(int id,Tile t,int x,int y,int w,int h,int alpha);

// A transient view of one animated stamping area in screen pixels. Effects
// stay in art space, and never move hit targets, text or command numbers.
struct Motion {
    enum Place { Header, Entrance, Search, Selection } place;
    static constexpr unsigned entranceMs=420;
    int id,x,y,w,h;
    unsigned elapsed;
    int opacity=255;
    float EntranceProgress() const { return elapsed/float(entranceMs); }
    float Cycle(unsigned duration,unsigned offset=0) const {
        return (elapsed+offset)%duration/float(duration);
    }
    void Draw(Tile tile,float cx,float cy,float width,float height,int alpha=255,bool flip=false) const {
        const float sx=w/600.f, sy=h/float(place==Header?80:place==Selection?32:43);
        const int dx=int(width*sx+.5f), dy=int(height*sy+.5f);
        if (alpha<=0 || !dx || !dy) return;
        // A centred odd-sized gleam can round a pixel past the bottom edge.
        const int ox=std::clamp(int(cx*sx+.5f)-dx/2,0,w-dx);
        const int oy=std::clamp(int(cy*sy+.5f)-dy/2,0,h-dy);
        Stamp(id,tile,x+ox,y+oy,dx,dy,RGB(255,255,255),alpha*opacity/255,flip);
    }
};
}
