#pragma once
#include "navigation/skeeto_navigation/nav.h"

// A map frame in base texture coordinates. Discovery uses the same projection
// and edge rules as marker drawing without pulling in the renderer or routing.
namespace minimap {
constexpr int Pixels = 320;
struct Point {
    float x, y;
};

inline void SinCos(float degrees, float& s, float& c) {
    // Bounded polynomial; avoids an external CRT dependency.
    float x = degrees * 0.0174532925199433f;
    while (x > 3.141592654f)
        x -= 6.283185307f;
    while (x < -3.141592654f)
        x += 6.283185307f;
    const float x2 = x * x;
    s = x * (1 + x2 * (-1.f / 6 + x2 * (1.f / 120 + x2 * (-1.f / 5040
        + x2 * (1.f / 362880 + x2 * (-1.f / 39916800))))));
    c = 1 + x2 * (-1.f / 2 + x2 * (1.f / 24 + x2 * (-1.f / 720
        + x2 * (1.f / 40320 + x2 * (-1.f / 3628800 + x2 / 479001600)))));
}

struct View {
    Vec player{};
    float yaw = 0, range = 1200, ground = 0, band = 96;
    int layer = 0, style = 0, shape = 0;
    bool rotate = true, layering = true;
    float s = 0, c = 1, scale = 1, markerScale = 1;
    unsigned groundArea = nav::Invalid;
    void Prepare() {
        SinCos(yaw, s, c);
        scale = (Pixels - 16) / (2 * range);
    }
    Point Project(float x, float y) const {
        float dx = x - player.x, dy = y - player.y;
        if (rotate)
            return {Pixels * .5f + (dx * s - dy * c) * scale, Pixels * .5f - (dx * c + dy * s) * scale};
        return {Pixels * .5f + dx * scale, Pixels * .5f - dy * scale};
    }
    Vec World(float x, float y) const {
        float dx = (x - Pixels * .5f) / scale, dy = -(y - Pixels * .5f) / scale;
        return rotate ? Vec{player.x + dx * s + dy * c, player.y - dx * c + dy * s, 0}
                      : Vec{player.x + dx, player.y + dy, 0};
    }
    float LayerZ() const { return ground + layer * 192.f; }
};

enum class EnemyKind : unsigned char { Common, Special, Tank, Witch };
struct Enemy {
    Vec position;
    EnemyKind kind;
};
constexpr int MaxPlayers = 64;
constexpr int MaxEnemies = 96;
struct Scene {
    View view;
    Vec teammates[MaxPlayers]{};
    int count = 0;
    Enemy enemies[MaxEnemies]{};
    int enemyCount = 0;
    unsigned meshSerial = 0, overlaySerial = 0, routeSerial = 0;
    static bool Moved(Vec a, Vec b, float tolerance) {
        return nav::Abs(a.x - b.x) > tolerance || nav::Abs(a.y - b.y) > tolerance || nav::Abs(a.z - b.z) > 2;
    }
    bool TerrainMatches(const Scene& other) const {
        const auto& a = view;
        const auto& b = other.view;
        float delta = nav::Abs(a.yaw - b.yaw);
        if (delta > 180) delta = nav::Abs(delta - 360);
        return meshSerial == other.meshSerial && a.style == b.style && a.shape == b.shape
               && a.rotate == b.rotate && (!a.rotate || delta <= .25f) && a.markerScale == b.markerScale
               && a.range == b.range && a.groundArea == b.groundArea && a.band == b.band && a.layer == b.layer
               && a.layering == b.layering && nav::Abs(a.ground - b.ground) <= 2
               && !Moved(a.player, b.player, .35f / a.scale);
    }
    bool Matches(const Scene& other) const {
        const auto& a = view;
        const auto& b = other.view;
        float delta = nav::Abs(a.yaw - b.yaw);
        if (delta > 180) delta = nav::Abs(delta - 360);
        if (meshSerial != other.meshSerial || overlaySerial != other.overlaySerial
            || routeSerial != other.routeSerial || count != other.count || enemyCount != other.enemyCount
            || a.style != b.style || a.shape != b.shape || delta > .25f || a.markerScale != b.markerScale
            || a.range != b.range || a.groundArea != b.groundArea || a.band != b.band || a.layer != b.layer
            || a.rotate != b.rotate || a.layering != b.layering || nav::Abs(a.ground - b.ground) > 2
            || Moved(a.player, b.player, .35f / a.scale))
            return false;
        for (int i = 0; i < count; ++i)
            if (Moved(teammates[i], other.teammates[i], .35f / a.scale)) return false;
        for (int i = 0; i < enemyCount; ++i)
            if (enemies[i].kind != other.enemies[i].kind
                || Moved(enemies[i].position, other.enemies[i].position, .35f / a.scale))
                return false;
        return true;
    }
};

// Disc geometry in texture pixels around the texture centre.
constexpr float Center = Pixels * .5f, Rim = Pixels * .5f - 1.5f, RingInner = Rim - 5,
                TickOuter = RingInner - 1;
constexpr float TargetRadius = TickOuter - 22, TeamRadius = TickOuter - 16;
inline float Root(float x) {
    if (x <= 0) return 0;
    union {
        float f;
        unsigned u;
    } bits{x};
    bits.u = (bits.u >> 1) + 0x1fbd1df5u;
    float r = bits.f;
    for (int i = 0; i < 3; ++i)
        r = .5f * (r + x / r);
    return r;
}
// Shape 0 is the disc, shape 1 a rounded square with the same outer extent.
constexpr float SquareCorner = 22;
// Clamp a texture point into the shape; `limit` is the disc radius or square half extent.
inline Point ClampShape(Point p, int shape, float limit, bool* clamped = nullptr) {
    float dx = p.x - Center, dy = p.y - Center;
    if (!shape) {
        float d = Root(dx * dx + dy * dy);
        bool outside = d > limit;
        if (clamped) *clamped = outside;
        return outside ? Point{Center + dx * limit / d, Center + dy * limit / d} : p;
    }
    bool outside = false;
    if (dx > limit) {
        dx = limit;
        outside = true;
    } else if (dx < -limit) {
        dx = -limit;
        outside = true;
    }
    if (dy > limit) {
        dy = limit;
        outside = true;
    } else if (dy < -limit) {
        dy = -limit;
        outside = true;
    }
    const float corner = nav::Max(SquareCorner - (Rim - limit), 6.f), inner = limit - corner;
    float ax = nav::Abs(dx) - inner, ay = nav::Abs(dy) - inner;
    if (ax > 0 && ay > 0) {
        float d = Root(ax * ax + ay * ay);
        if (d > corner) {
            float k = corner / d;
            ax *= k;
            ay *= k;
            dx = (dx < 0 ? -1.f : 1.f) * (inner + ax);
            dy = (dy < 0 ? -1.f : 1.f) * (inner + ay);
            outside = true;
        }
    }
    if (clamped) *clamped = outside;
    return outside ? Point{Center + dx, Center + dy} : p;
}
inline float NorthBadge(float markerScale) { return float(Limit(int(8 * markerScale + .5f), 6, 15)); }
inline Point NorthPoint(const View& v) {
    Point north = v.Project(v.player.x, v.player.y + v.range);
    float dx = north.x - Center, dy = north.y - Center, d = Root(dx * dx + dy * dy);
    float r = TickOuter - NorthBadge(v.markerScale) - 3;
    if (d <= .001f) return {Center, Center - r};
    if (!v.shape) return {Center + dx * r / d, Center + dy * r / d};
    float m = nav::Max(nav::Abs(dx), nav::Abs(dy));
    return ClampShape({Center + dx * r / m, Center + dy * r / m}, 1, r);
}
// Project off-screen markers along their bearing. Independent X/Y clamping
// would pile distant objectives into the square's corners.
inline Point EdgePoint(const View& v, Vec world, float limit, float reach, bool* clamped) {
    const Point p = v.Project(world.x, world.y);
    const float dx = p.x - Center, dy = p.y - Center;
    const float extent = v.shape ? nav::Max(nav::Abs(dx), nav::Abs(dy)) : Root(dx * dx + dy * dy);
    const float scale = extent > limit ? limit / extent : 1.f;
    bool corner = false;
    Point at{Center + dx * scale, Center + dy * scale};
    if (v.shape) at = ClampShape(at, 1, limit, &corner);
    const bool edge = extent > limit || corner;
    if (clamped) *clamped = edge;
    if (!edge) return p;
    // Only edge arrows can slide inward to make room for the north badge.
    const Point north = NorthPoint(v);
    const float clear = NorthBadge(v.markerScale) + 2 + reach;
    const float x = at.x - north.x, y = at.y - north.y;
    if (x * x + y * y < clear * clear) {
        const float nx = north.x - Center, ny = north.y - Center;
        const float radius = Root(nx * nx + ny * ny) - clear;
        const float ax = at.x - Center, ay = at.y - Center;
        const float k = nav::Min(radius / Root(ax * ax + ay * ay), 1.f);
        at = {Center + ax * k, Center + ay * k};
    }
    return at;
}
inline Point TeamPoint(const View& v, Vec p, bool* clamped = nullptr) {
    const float reach = 12 * v.markerScale;
    return EdgePoint(v, p, nav::Min(TeamRadius, TickOuter - reach), reach, clamped);
}
} // namespace minimap
