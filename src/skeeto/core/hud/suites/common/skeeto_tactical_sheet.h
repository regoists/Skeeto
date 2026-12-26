#pragma once
#include "hud/suites/common/skeeto_tactical.h"

namespace hud_suite::tactical::sheet {
inline constexpr int side = 1024;
struct Glyph { char ch; Region region; float advance, left; int top; };
struct PrintRow { float size; Region cells[12]; };
int acquire(int screenHeight);
int height();
const Glyph& glyph(char ch, DigitFace face);
const PrintRow& row(DigitFace face, float size);
Region digit(const PrintRow& row, char ch);
Region mask(Mask key);
const BYTE* coverage(Region r);
int bilinear(const BYTE* src,Region r,int x,int y,int w,int h);
const Region* sprite(std::string_view id);
const Region* title(std::string_view id);
}
