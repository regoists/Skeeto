#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ui_esc/skeeto_escui_layout.h"
#include <Windows.h>

namespace skesc::skin {
// ESC owns these resources. Call only inside the existing GameUI Surface lease.
struct Box { int x, y, w, h; };
struct Label {
    int x, y, width;
    COLORREF ink;
    bool valueDrawn;
};
bool Begin(int theme, float scale, Box canvas, bool editing, bool motion, bool opening, int focus, int page, bool resume);
Label DrawItem(const Layout& layout, int index, Box box, int fontPx, COLORREF color,
               COLORREF accent, bool selected, bool pressed, bool muted, float fraction, const wchar_t* value, COLORREF fill=0);
Label ThemeTab(Box box, int theme, bool selected, bool hover, int fontPx);
Label Button(Box box, int id, bool selected, bool pressed, int fontPx, COLORREF color, float scale);
bool Digits(const wchar_t* text, int x, int y, int width, int height, COLORREF color);
void PresetPanel(Box box);
bool ResumeFits(const Layout& layout);
inline constexpr Box resumeBox{808,962,304,62};
}
