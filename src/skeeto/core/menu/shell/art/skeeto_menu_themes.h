#pragma once
#include "shared/skeeto_ui_text.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace Gdiplus { class Graphics; }
namespace skmenuart {
struct Tile;
void DuskTheme(Gdiplus::Graphics&,Tile);
void Sonar(Gdiplus::Graphics&,Tile);
void Redline(Gdiplus::Graphics&,Tile);

struct Theme {
    UiTextEntry label;
    void (*paint)(Gdiplus::Graphics&,Tile);
    COLORREF body,accent,secondary,ink,soft;
};

// Stored as ui_menu_theme. Keep Classic at zero and append new styles.
inline constexpr Theme themes[]={
    {{UiId::MenuClassic,L"经典"},nullptr,0,0,0,0,0},
    {{UiId::MenuDusk,L"暮城 DUSK"},DuskTheme,RGB(13,23,30),RGB(109,235,211),RGB(255,195,100),RGB(248,246,233),RGB(156,186,199)},
    {{UiId::MenuSonar,L"夜航 SONAR"},Sonar,RGB(12,19,39),RGB(111,217,255),RGB(192,170,255),RGB(229,242,255),RGB(154,181,222)},
    {{UiId::MenuRedline,L"赤印 REDLINE"},Redline,RGB(27,23,23),RGB(255,171,118),RGB(255,209,116),RGB(255,239,213),RGB(206,182,160)}
};
inline constexpr int lastTheme=int(sizeof(themes)/sizeof(themes[0]))-1;
} // namespace skmenuart
