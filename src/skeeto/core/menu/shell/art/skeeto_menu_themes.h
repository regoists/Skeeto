#pragma once
#include "shared/ui_ids/menu.generated.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace Gdiplus { class Graphics; }
namespace skmenuart {
struct Tile;
struct Motion;
void DuskTheme(Gdiplus::Graphics&,Tile);
void Sonar(Gdiplus::Graphics&,Tile);
void Redline(Gdiplus::Graphics&,Tile);
void Regalia(Gdiplus::Graphics&,Tile);
void Rush(Gdiplus::Graphics&,Tile);
void Bloom(Gdiplus::Graphics&,Tile);
void RegaliaMotion(const Motion&);
void RushMotion(const Motion&);
void BloomMotion(const Motion&);

struct Theme {
    UiTextEntry label;
    void (*paint)(Gdiplus::Graphics&,Tile);
    COLORREF body,accent,secondary,ink,soft;
    // Illustrated atlases include full-colour rows, their own controls and
    // a complete title field. The original themes use tintable strips.
    bool illustrated=false;
    void (*animate)(const Motion&)=nullptr;
    int labelStart=112;
};

// Stored as ui_menu_theme. Keep Classic at zero and append new styles.
inline constexpr Theme themes[]={
    {{UiId::MenuClassic,L"经典"},nullptr,0,0,0,0,0},
    {{UiId::MenuDusk,L"暮城 DUSK"},DuskTheme,RGB(13,23,30),RGB(109,235,211),RGB(255,195,100),RGB(248,246,233),RGB(156,186,199)},
    {{UiId::MenuSonar,L"夜航 SONAR"},Sonar,RGB(12,19,39),RGB(111,217,255),RGB(192,170,255),RGB(229,242,255),RGB(154,181,222)},
    {{UiId::MenuRedline,L"赤印 REDLINE"},Redline,RGB(27,23,23),RGB(255,171,118),RGB(255,209,116),RGB(255,239,213),RGB(206,182,160)},
    {{UiId::MenuRegalia,L"鎏金 REGALIA"},Regalia,RGB(5,23,25),RGB(250,211,139),RGB(124,245,213),
        RGB(255,248,224),RGB(219,201,158),true,RegaliaMotion,118},
    {{UiId::MenuRush,L"疾驰 RUSH"},Rush,RGB(6,12,30),RGB(211,255,48),RGB(119,221,255),
        RGB(245,251,255),RGB(170,205,243),true,RushMotion,124},
    {{UiId::MenuBloom,L"花信 BLOOM"},Bloom,RGB(29,18,42),RGB(255,175,207),RGB(255,224,170),
        RGB(255,244,250),RGB(222,193,239),true,BloomMotion}
};
inline constexpr int lastTheme=int(sizeof(themes)/sizeof(themes[0]))-1;
} // namespace skmenuart
