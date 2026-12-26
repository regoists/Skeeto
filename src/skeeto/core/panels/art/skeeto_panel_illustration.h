#pragma once
#include "hud/shared/skeeto_atlas_ink.h"
#include <cmath>

namespace panel_art {
enum class Motif { Banner, Crest, Fleck };
using Penwork = hud_art::Ink;
inline Gdiplus::Color Pigment(unsigned rgb,int a=255) { return hud_art::pigment(rgb,a); }
void Tide(Gdiplus::Graphics& g,Motif part);
void Beat(Gdiplus::Graphics& g,Motif part);
void Tsuki(Gdiplus::Graphics& g,Motif part);
}
