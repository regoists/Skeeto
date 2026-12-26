#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <algorithm>
#include <cmath>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace skesc::art {
enum class Part { Row, Hover, Danger, Slider, Info, Mission, Track, Fill, Thumb, Emblem, Shade, Glint, Count };
void Icon(Gdiplus::Graphics& g, int key);
void Aftermath(Gdiplus::Graphics& g, Part part);
void Signal(Gdiplus::Graphics& g, Part part);
void Frost(Gdiplus::Graphics& g, Part part);
}
