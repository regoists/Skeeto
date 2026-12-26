#pragma once
#include "ui_esc/art/skeeto_esc_art.h"

namespace skesc::art {
struct Tile { int x, y, w, h; };
struct Theme {
    const wchar_t* label;
    void (*paint)(Gdiplus::Graphics&,Part);
    COLORREF ink, accent, shade, activeInk, danger, numeral;
    float slant, weight, rightExtent;
    void (*scene)(const Scene&) = nullptr;
};
struct Atlas {
    int id, width, height;
    const Theme* theme;
    Tile ceiling, key, alert, edge;
    Tile parts[int(Part::Count)], icons[IconCount], numbers[13], clock[13];
    Tile part(Part p) const { return parts[int(p)]; }
};

const Theme* Style(int theme);
const Atlas* Acquire(int theme, float scale);
}
