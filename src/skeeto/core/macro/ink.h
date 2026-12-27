#pragma once
#include "macro/studio.h"
#include <Windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace skmacro::editor {
using Tint = unsigned;
constexpr Tint Night = 0xff12161b, Deck = 0xff1a2026, Inset = 0xff11161b, Surface = 0xff242b33;
constexpr Tint Edge = 0xff36404a, White = 0xfff3f3ed, Fog = 0xffadb8c1, Dim = 0xff8997a3;
constexpr Tint Fire = 0xffff9954, Sun = 0xffffbe74, Mint = 0xff65e1c1, Blue = 0xff83bafa;
constexpr Tint Lilac = 0xffbcabff, Red = 0xffff7b78;
constexpr Tint Opacity(Tint c, unsigned alpha) { return (c & 0xffffffu) | (alpha << 24); }

enum class Icon {
    Plus, Minus, Times, Right, Left, Up, Down, Load, Save, Edit, Copy, Paste,
    Bin, Clone, Filter, Wave, Key, Mouse, Command, Record, Play, Stop, Check,
    Once, Loop, Toggle, Count, Timer, Fit, Undo, Reload, Skeet, Sword, Shove, Hop,
    Capsule, Axe, Grip, Mark, Mic, Warning, Lock
};
enum class Face { Regular, Bold, Code, Number, Brand };
enum class Align { Left, Center, Right };

struct Ink {
    Gdiplus::Graphics& g;
    Studio& ui;
    float scale;
    Gdiplus::FontFamily prose{L"Microsoft YaHei UI"};
    Gdiplus::FontFamily latin{L"Segoe UI"};
    Gdiplus::FontFamily numeric{L"Bahnschrift"};
    Gdiplus::FontFamily code{L"Consolas"};
    Gdiplus::FontFamily logo{L"Arial Black"};
    Ink(Gdiplus::Graphics& graphics, Studio& s, float factor) : g(graphics),ui(s),scale(factor) {}
    void Rect(Box b, Tint fill, int radius = 0, Tint border = 0);
    void Fade(Box b, Tint first, Tint last, bool vertical = false, int radius = 0);
    void Line(float x, float y, float x1, float y1, Tint c, float stroke = 1);
    void Dot(float x, float y, float r, Tint c);
    void Label(Box b, const wchar_t* text, int size, Tint c = White,
               Face face = Face::Regular, Align align = Align::Left);
    void Glyph(Icon icon, float x, float y, Tint color, float size = 21, float weight = 1.9f);
    void Mark(int x, int y, int size);
    void Button(Box b, Act action, int arg, const wchar_t* caption, Icon glyph,
                Tint fill = Surface, Tint text = White, const wchar_t* tip = nullptr);
    void IconButton(Box b, Act action, int index, Icon glyph, const wchar_t* tip,
                    Tint ink = Fog, Tint fill = 0);
    void Switch(Box b, Act action, bool value, const wchar_t* caption, const wchar_t* tip);
    void Number(Box b, Field field, int value, bool jitter = false);
    void Header();
    void Shelf();
    void Settings();
    void TimelinePanel();
    void Inspector();
    void Footer();
    void Dialog();
    void KeyPanel();
    void Actions();
    void TimingPanel();
    void Filters();
    void Confirm();
};
}
