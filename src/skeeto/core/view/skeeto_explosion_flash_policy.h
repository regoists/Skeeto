#pragma once
#include <cstring>

namespace explosion {
enum Source { Launcher, Pipe, Propane, Oxygen, Barrel, Gas, Unresolved };
enum class Family { Other, Grenade, Shared, Fire };

inline Family Flash(const char* leaf) {
    if (!strcmp(leaf, "weapon_grenade_flash") || !strcmp(leaf, "weapon_grenade_flash_mod")
        || !strcmp(leaf, "weapon_grenade_flash_screen")) return Family::Grenade;
    if (!strcmp(leaf, "weapon_pipebomb_child_flash") || !strcmp(leaf, "weapon_pipebomb_child_flash_mod")
        || !strcmp(leaf, "weapon_pipebomb_child_flash_screen") || !strcmp(leaf, "weapon_pipebomb_water_child_flash"))
        return Family::Shared;
    if (!strcmp(leaf, "molotov_explosion_child_glow")) return Family::Fire;
    return Family::Other;
}

inline bool RootIs(const char* name, const char* base) {
    const size_t len = strlen(base);
    if (strncmp(name, base, len)) return false;
    const char* suffix = name + len;
    return !*suffix || !strcmp(suffix, "_dirt") || !strcmp(suffix, "_water") || !strcmp(suffix, "_backup");
}
struct Point { float x, y, z; };
inline constexpr unsigned kHintMs=480;
struct Hint {
    Point position;
    unsigned time;
    Source source;
    bool broken;
};

// The native barrel, both tanks and a thrown pipe bomb all dispatch weapon_pipebomb.
// Prefer a confirmed break to a nearby intact prop. Ties across sources keep stock light.
inline Source Match(const Point& origin, unsigned now, const Hint* hints, int count, bool fire) {
    Source best = Unresolved;
    int rank = 0;
    for (int i = 0; i < count; ++i) {
        const Hint& h = hints[i];
        if ((h.source == Gas) != fire || now - h.time > kHintMs) continue;
        const float x = origin.x - h.position.x, y = origin.y - h.position.y, z = origin.z - h.position.z;
        const float radius = h.source == Pipe ? 64.f : 44.f;
        if (!(x*x + y*y + z*z <= radius*radius)) continue;
        const int score = h.broken ? 2 : 1;
        if (score > rank) { rank = score; best = h.source; }
        else if (score == rank && h.source != best) best = Unresolved;
    }
    return best;
}
inline Source Classify(Family family, const char* root, const Point& origin, unsigned now,
                       const Hint* hints, int count) {
    if (family == Family::Other) return Unresolved;
    if (RootIs(root, "weapon_grenadelauncher")) return family == Family::Fire ? Unresolved : Launcher;
    if (family == Family::Fire) {
        return !strcmp(root, "molotov_explosion") ? Match(origin, now, hints, count, true) : Unresolved;
    }
    if (family != Family::Shared || !RootIs(root, "weapon_pipebomb")) return Unresolved;
    return Match(origin, now, hints, count, false);
}
} // namespace explosion
