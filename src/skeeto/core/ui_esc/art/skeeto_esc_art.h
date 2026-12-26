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
enum class Part {
    Row, Hover, Danger, Slider, Info, Mission, Track, Fill, Thumb, Emblem, Shade, Glint,
    Wing, Motif, Spark, Count
};
// Ornament stamps share the plate atlas. Positions stay in document space
// behind the controls, even for a completely rearranged player layout.
struct Scene {
    // Scene painters design the full rail. Compress the top under the
    // ceiling and keep the rest of the illustration at its final scale.
    static constexpr int sideWidth=565, sideHeight=1024, roofCrop=1080-sideHeight;
    static constexpr int bannerWidth=440;
    void (*place)(Part, int x, int y, int w, int h, int alpha, bool mirror);
    float seconds, open;
    bool moving, resume;
};
// The first pass covers a transparent, clipped tile. Copy its colors
// directly instead of blending the full rail against transparent black.
inline void ShadeBase(Gdiplus::Graphics& g,Gdiplus::Brush& ink,int w,int h) {
    g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    g.FillRectangle(&ink,0,0,w,h);
    g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
}
void Icon(Gdiplus::Graphics& g, int key);
void Aftermath(Gdiplus::Graphics& g, Part part);
void Signal(Gdiplus::Graphics& g, Part part);
void Frost(Gdiplus::Graphics& g, Part part);
void Regalia(Gdiplus::Graphics& g, Part part);
void RegaliaScene(const Scene& scene);
void Rush(Gdiplus::Graphics& g, Part part);
void RushScene(const Scene& scene);
void Bloom(Gdiplus::Graphics& g, Part part);
void BloomScene(const Scene& scene);
}
