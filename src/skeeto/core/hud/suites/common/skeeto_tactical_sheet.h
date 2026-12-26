#pragma once
#include "hud/suites/common/skeeto_tactical.h"

namespace hud_suite::tactical::sheet {
inline constexpr int side = 1024;
struct Glyph { char ch; Region region; float advance, left; int top; };
int acquire();
const Glyph& glyph(char ch, DigitFace face);
Region digit(const Glyph& glyph, DigitFace face, int height);
Region mask(Mask key);
const BYTE* coverage(Region r);
const Region* sprite(std::string_view id);
const Region* title(std::string_view id, int height);
}
