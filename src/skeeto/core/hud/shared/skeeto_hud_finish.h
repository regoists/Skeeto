#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// Small screen-space materials, shared by the independent in-game HUDs.
// All geometry is in final pixels. No state or settings are sampled here.
namespace skfinish {
void Wash(int x, int y, int w, int h, COLORREF ink, int alpha);
void Plate(int x, int y, int w, int h, COLORREF accent, int alpha = 100);
void Meter(int x, int y, int w, int h, float fraction, COLORREF color, int alpha = 255);
// Tabular numerals with narrow punctuation. Width never initializes Surface.
// Unsupported strings and unavailable textures leave drawing to the caller.
int DigitsWidth(int h, const wchar_t* text);
bool Digits(int x, int y, int h, COLORREF ink, const wchar_t* text, int alpha = 255);

enum class BossMark { Lock, Eye, Heart, Left, Right, Corner, Band };
bool BossIcon(BossMark mark, int x, int y, int size, COLORREF ink, int alpha = 255);
void BossBanner(int x, int y, int w, int h, int alpha);
void WitchFrame(int x, int y, int w, int h, int corner);

enum class Mark { Fire, Burst, Toss, Scan, Focus, Headshot, Hourglass, Alert, Streak };
bool Icon(Mark mark, int x, int y, int size, COLORREF ink, int alpha = 255);
enum class Stamp { Special, Common, Knife, Skeet, Slash, Headshot, Tank, Witch, Speed, Tally };
bool Emblem(Stamp stamp, int x, int y, int size, COLORREF ink);
bool ClockIcon(bool night, int x, int y, int size, COLORREF ink);
enum class Round { Incendiary, Explosive };
bool AmmoRound(Round kind, int x, int y, int size);
bool LaserSight(int x, int y, int size);
bool Stopwatch(int x, int y, int size, COLORREF ink, float angle);
void Tachometer(int x, int y, int w, int h, int speed, COLORREF ink);
bool LastLife(int cx, int cy, int radius, int alpha);
void PrismFrame(int x, int y, int w, int h, int alpha, COLORREF eventColor);
void Ribbon(int x, int y, int w, int h, int alpha);
// The arc tile has a 6 px outline at radius 76. Reserve two pixels of
// separation as it grows, retaining the usual gap for small reticles.
constexpr int InnerArcRadius(int outer) {
    const int gap = (outer * 6 + 75) / 76 + 2;
    return outer - (gap > 7 ? gap : 7);
}
// Position is the angle along the arc, measured clockwise from its start.
void Arc(int cx, int cy, int radius, int side, float position, bool tail, COLORREF ink);
void Funnel(int x, int y, int w, int h, float remaining, COLORREF color, int alpha);
void Magazine(int x, int y, int cell, int step, int colGap, int cells, int lit, COLORREF color);
}
