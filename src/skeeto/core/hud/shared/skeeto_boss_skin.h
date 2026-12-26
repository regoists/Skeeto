#pragma once
#include "hud/shared/skeeto_hud_finish.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <algorithm>

// Geometry only. Sampling, timers and saved coordinates stay with each HUD.
namespace boss_hud {
inline constexpr COLORREF ivory=RGB(247,246,239), rose=RGB(255,162,201);
inline void Backing(int x,int y,int w,int h) {
    SurfColor(9,14,23,106);
    SurfFill(x,y,x+w,y+h);
}

// Work only on the current Paint's rectangle, never on the saved anchor.
inline int ClearPeer(int x,int y,int w,int h,const RECT& peer,int gap,int screenH) {
    if (peer.right<=peer.left || peer.right<=x || x+w<=peer.left || peer.bottom<=y || y+h<=peer.top) return y;
    const int above=peer.top-gap-h, below=peer.bottom+gap;
    if (above>=0 && (below+h>screenH || y-above<=below-y)) return above;
    return below+h<=screenH ? below : y;
}
inline int NumberWidth(unsigned long font,int h,const wchar_t* text) {
    return (std::max)(skfinish::DigitsWidth(h,text),SurfTextWFont(font,text));
}
inline int Number(unsigned long font,int right,int cy,int h,int line,COLORREF ink,const wchar_t* text) {
    const int x=right-skfinish::DigitsWidth(h,text);
    if (skfinish::Digits(x,cy-h/2,h,ink,text)) return x;
    const int fallback=right-SurfTextWFont(font,text);
    SurfTextAt(font,fallback,cy-line/2,ink,text);
    return fallback;
}
inline void Fill(int x,int y,int w,int h,COLORREF ink,int alpha=255) {
    if (w<1 || h<1) return;
    SurfColor(GetRValue(ink),GetGValue(ink),GetBValue(ink),alpha);
    SurfFill(x,y,x+w,y+h);
}
inline void Health(int x,int y,int w,int height,float ratio,COLORREF color,int gap) {
    const int end=int(w*ratio+.5f);
    for (int i=0;i<4;++i) {
        const int start=i*w/4, stop=(i+1)*w/4-(i<3 ? gap : 0);
        const int cursor=(std::clamp)(end,start,stop);
        Fill(x+start,y,cursor-start,height,color);
        Fill(x+cursor,y,stop-cursor,height,RGB(8,15,25),188);
    }
}
// The rising ten-step scale encodes agitation. Clip the active step to the
// sampled value; the smaller blue rail is a separate wander reading.
inline void Startle(int x,int y,int w,int height,float ratio,COLORREF color,int gap) {
    const int end=int(w*ratio+.5f);
    for (int i=0;i<10;++i) {
        const int start=i*w/10, stop=(i+1)*w/10-(i<9 ? gap : 0);
        const int cursor=(std::clamp)(end,start,stop);
        const int h=height-(9-i)*height/15;
        Fill(x+start,y+height-h,cursor-start,h,color);
        Fill(x+cursor,y+height-h,stop-cursor,h,RGB(9,14,24),190);
    }
}
}
