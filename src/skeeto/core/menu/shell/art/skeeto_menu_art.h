#pragma once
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
constexpr Tile Icon(int i) { return {610+(i-1)%13*30,74+(i-1)/13*30,24,24}; }

void Masthead(Gdiplus::Graphics& g);
void Symbol(Gdiplus::Graphics& g,int index);
int SymbolIndex(int targetPage);
void Sonar(Gdiplus::Graphics& g,Tile t);
void Redline(Gdiplus::Graphics& g,Tile t);
struct Theme {
    void (*paint)(Gdiplus::Graphics&,Tile);
    COLORREF body,accent,secondary,ink,soft;
};
void Monogram(Gdiplus::Graphics& g,const Theme& theme);
const Theme* Acquire(int selection,float scale,int& id);
bool Stamp(int id,Tile t,int x,int y,int w,int h,COLORREF color=RGB(255,255,255),int alpha=255,bool flip=false);
}
