#pragma once
#include "view/skeeto_spread_art.h"
#include <Windows.h>
#include <gdiplus.h>
#include <cmath>
#include <initializer_list>

namespace spread_art::detail {
using namespace Gdiplus;
constexpr int Columns = Side / Tile;
constexpr int Dot = 0, Fixed = 1, Spark = 3, Rotor = 4;
constexpr int Steps = (Columns * Columns - Rotor) / 2;
constexpr float Quarter = 1.570796327f;
using Points = std::initializer_list<PointF>;

// Each motif faces right, with its inner tip anchored to the spread boundary.
// Color channels are swapped here because the Surface upload expects RGBA.
inline Color pigment(int r, int g, int b, int a = 255) {
    return Color(BYTE(a), BYTE(b), BYTE(g), BYTE(r));
}

struct Ink {
    Graphics& g;
    Color dye, glint, depth;
    const Color white = pigment(247,253,255);
    const Color edge = pigment(4,10,20,245);

    void at(int tile, float degrees = 0.f) {
        g.ResetTransform();
        g.TranslateTransform(float(tile % Columns * Tile + Tile/2), float(tile / Columns * Tile + Tile/2));
        g.ScaleTransform(2.f,2.f);
        g.RotateTransform(degrees);
    }

    void plane(Points path, Color fill, float rim = 0.f) {
        if (rim > 0) {
            Pen pen(edge,2*rim);
            pen.SetLineJoin(LineJoinRound);
            g.DrawPolygon(&pen,path.begin(),int(path.size()));
        }
        SolidBrush brush(fill);
        g.FillPolygon(&brush,path.begin(),int(path.size()));
    }

    void stroke(Points path, Color color, float width, float rim = 0.f) {
        auto line = [&](Color c, float w) {
            Pen pen(c,w);
            pen.SetLineJoin(LineJoinRound);
            pen.SetLineCap(LineCapFlat,LineCapFlat,DashCapFlat);
            g.DrawLines(&pen,path.begin(),int(path.size()));
        };
        if (rim > 0) line(edge,width+rim*2);
        line(color,width);
    }

    void band(float x, float r, float start, float span, float width, Color color) {
        Pen pen(color,width);
        g.DrawArc(&pen,x-r,-r,r*2,r*2,start,span);
    }
};

struct Pose {
    Layout layout{};
    float r, unit, turn;
    float px(float value) const { return value * unit; }

    // Negating both the coordinates and UV axes gives the exact opposite.
    // No independent rounding or trigonometry for the remaining quadrants.
    void quad(int tile, float x, float y, int alpha = 255) {
        auto* p = layout.pieces + layout.count;
        p[0] = {tile,    x, y,false,false,alpha};
        p[1] = {tile+1, -y, x,false,false,alpha};
        p[2] = {tile,   -x,-y,true,true,alpha};
        p[3] = {tile+1,  y,-x,true,true,alpha};
        layout.count += 4;
    }
    void wheel(float distance, float phase) {
        const float t = phase - std::floor(phase);
        int step = int(t*Steps + .5f);
        float a = t * Quarter;
        if (step == Steps) {
            step = 0;
            a -= Quarter;
        }
        quad(Rotor+2*step,distance*std::cos(a),distance*std::sin(a));
    }
    void sparks(float distance, float phase, int tile = Spark, int alpha = 255) {
        const float a = phase * Quarter;
        const float x = distance*std::cos(a), y = distance*std::sin(a);
        auto* p = layout.pieces + layout.count;
        p[0] = {tile, x, y,false,false,alpha};
        p[1] = {tile,-y, x,false,false,alpha};
        p[2] = {tile,-x,-y,false,false,alpha};
        p[3] = {tile, y,-x,false,false,alpha};
        layout.count += 4;
    }
};

// Store the perpendicular copy once at upload. Surface can then draw every
// orientation using the suite's filtered rectangles and double-axis UV flips.
inline int offset(int tile, int x, int y) {
    return 4*((tile/Columns*Tile+y)*Side + tile%Columns*Tile+x);
}
inline void perpendicular(unsigned char* pixels, int tile) {
    for (int y=0; y<Tile; ++y)
        for (int x=0; x<Tile; ++x)
            memcpy(pixels+offset(tile+1,Tile-1-y,x),pixels+offset(tile,x,y),4);
}
inline void radial(unsigned char* pixels, int tile) {
    for (int y=0; y<Tile/2; ++y) {
        for (int x=0; x<Tile/2; ++x) {
            const auto* src = pixels+offset(tile,x,y);
            memcpy(pixels+offset(tile,Tile-1-y,x),src,4);
            memcpy(pixels+offset(tile,Tile-1-x,Tile-1-y),src,4);
            memcpy(pixels+offset(tile,y,Tile-1-x),src,4);
        }
    }
}

// Indices refer to quartets in the style's resting pose, before the dot.
// Distances are measured from the current spread rim at 1080p / 100%.
struct Accents {
    int anchor, lit;
    bool diagonalWings, diagonalLight;
    int wing, shine, wave;
};

void PaintAccents(Ink& a, const Accents& accents);
void FinishAccents(unsigned char* rgba, const Stamp& lit);
unsigned EffectDuration(int mode);
void ApplyEffect(Pose& p, const Accents& accents, int mode, float phase);
}
