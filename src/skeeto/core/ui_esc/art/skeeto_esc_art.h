#pragma once
#include "ui_esc/skeeto_escui_actions.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <algorithm>
#include <cmath>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace skesc::art {
// Action icons use their layout ID. Keep contextual icons after that range.
enum ExtraIcon : int {
    IconPing=kActionCount, IconPlayers, IconAddress, IconMusic, IconSensitivity,
    IconEdit, IconNext, IconBack, IconHome, IconVolume, IconCount
};
enum class Part { Row, Hover, Danger, Slider, Info, Mission, Track, Fill, Thumb, Emblem, Shade, Glint, Count };
void Icon(Gdiplus::Graphics& g, int key);
void Aftermath(Gdiplus::Graphics& g, Part part);
void Signal(Gdiplus::Graphics& g, Part part);
void Frost(Gdiplus::Graphics& g, Part part);
}
