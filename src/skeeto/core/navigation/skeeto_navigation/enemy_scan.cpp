#include "navigation/skeeto_navigation/enemy_scan.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_entity.h"
#include "navigation/skeeto_navigation/entity_properties.h"
#include "navigation/skeeto_navigation/minimap_scene.h"
#include <algorithm>

namespace enemy_scan {
namespace {
using minimap::EnemyKind;

constexpr int Slice = 256;
constexpr unsigned IntervalMs = 25;
constexpr float CommonRange = 800.f, CommonHeight = 200.f;

struct Target {
    int slot;
    minimap::Enemy marker;
    float distanceSquared;
};
Target tracked[minimap::MaxEnemies];
int trackedCount, cursor;
unsigned lastScan;
bool moreSlots;

// Survivors in PvE only; mutations and unknown modes stay hidden.
bool Allowed() {
    // Never fall back to the default cvar string when a live mutation is unknown.
    char mode[32];
    return CvarReadNativeText(CvarFind("mp_gamemode"), mode, sizeof mode)
           && (!_stricmp(mode, "coop") || !_stricmp(mode, "realism") || !_stricmp(mode, "survival"));
}

nav::ClientClass* ActiveClass(void* entities, int index) {
    auto network = VCall<void*(__thiscall*)(void*, int)>(entities, 0)(entities, index);
    if (!MethodOK(network, 1) || !MethodOK(network, 7)
        || VCall<bool(__thiscall*)(void*)>(network, 7)(network))
        return nullptr;
    auto* cls = VCall<nav::ClientClass*(__thiscall*)(void*)>(network, 1)(network);
    return Readable(cls, sizeof *cls) && cls->name ? cls : nullptr;
}

// Only fetch an entity after its network class qualifies. No pointers or
// positions from a previous scan are trusted when a slot is reused.
bool Read(int index, bool player, const minimap::View& view, void* entities,
          minimap::EntityProperties& properties, Target& target) {
    auto* cls = ActiveClass(entities, index);
    if (!cls) return false;
    bool witch = false;
    if (!player) {
        char name[12];
        if (!skmem::CopyCStr(name, sizeof name, cls->name)) return false;
        witch = Same(name, "Witch");
        if (!witch && !Same(name, "Infected")) return false;
    }
    auto* entity = VCall<void*(__thiscall*)(void*, int)>(entities, 3)(entities, index);
    if (!entity) return false;
    EnemyKind kind;
    if (player) {
        int team = 0, zombie = 0;
        unsigned char life = 1, ghost = 0;
        if (!properties.Read(entity, cls, "m_iTeamNum", team) || team != 3
            || !properties.Read(entity, cls, "m_lifeState", life) || life != 0
            || !properties.Read(entity, cls, "m_isGhost", ghost) || ghost
            || !properties.Read(entity, cls, "m_zombieClass", zombie))
            return false;
        if (zombie != 8 && (zombie < 1 || zombie > 6)) return false;
        kind = zombie == 8 ? EnemyKind::Tank : EnemyKind::Special;
    } else {
        unsigned char ragdoll = 0;
        unsigned short solid = 0;
        if (!properties.Read(entity, cls, "m_bClientSideRagdoll", ragdoll) || ragdoll) return false;
        if (properties.Read(entity, cls, "m_usSolidFlags", solid) && (solid & 4)) return false;
        kind = witch ? EnemyKind::Witch : EnemyKind::Common;
    }
    Vec p;
    if (!properties.Read(entity, cls, "m_vecOrigin", p) || !Finite(p.x) || !Finite(p.y) || !Finite(p.z))
        return false;
    const auto delta = p - view.player;
    const float distanceSquared = delta.x * delta.x + delta.y * delta.y;
    if (kind == EnemyKind::Common) {
        if (distanceSquared > CommonRange * CommonRange || nav::Abs(delta.z) > CommonHeight) return false;
        bool edge = false;
        minimap::TeamPoint(view, p, &edge);
        if (edge) return false;
    }
    target = {index, {p, kind}, distanceSquared};
    return true;
}

bool HigherPriority(const Target& a, const Target& b) {
    const auto rank = [](EnemyKind kind) {
        return kind == EnemyKind::Common ? 2 : kind == EnemyKind::Witch ? 1 : 0;
    };
    const int x = rank(a.marker.kind), y = rank(b.marker.kind);
    if (x != y) return x < y;
    if (a.distanceSquared != b.distanceSquared) return a.distanceSquared < b.distanceSquared;
    return a.slot < b.slot;
}

} // namespace

void Reset() {
    trackedCount = cursor = 0;
    lastScan = 0;
    moreSlots = false;
}

bool DiscoveryDue(unsigned now) { return moreSlots && now - lastScan >= IntervalMs; }

// Rolling discovery is independent of the player's map refresh rate. Each
// slice is visible immediately. Keep existing targets outside it only after
// re-reading them, so a despawn never has to wait for a complete sweep.
void Tick(unsigned now, const minimap::View& view, int maxClients, void* entities,
          minimap::EntityProperties& properties) {
    if (!Allowed()) {
        Reset();
        return;
    }
    if (cursor && now - lastScan < IntervalMs) return;
    lastScan = now;
    const int highest = Limit(EntHighestIndex(), maxClients, 2047);
    if (cursor <= maxClients || cursor > highest) cursor = maxClients + 1;
    const int end = (std::min)(cursor + Slice, highest + 1);
    // The three sets are disjoint. Each edict is inspected at most once.
    Target candidates[minimap::MaxPlayers + Slice + minimap::MaxEnemies];
    int n = 0;
    const auto consider = [&](int slot, bool player) {
        if (Read(slot, player, view, entities, properties, candidates[n])) ++n;
    };
    for (int i = 1; i <= maxClients; ++i) consider(i, true);
    for (int i = 0; i < trackedCount; ++i) {
        const int slot = tracked[i].slot;
        if (slot <= maxClients || slot > highest || (slot >= cursor && slot < end)) continue;
        consider(slot, false);
    }
    for (int i = cursor; i < end; ++i) consider(i, false);
    cursor = end;
    moreSlots = end <= highest;
    trackedCount = (std::min)(n, minimap::MaxEnemies);
    if (n > trackedCount)
        std::nth_element(candidates, candidates + trackedCount, candidates + n, HigherPriority);
    // Stable order for Scene::Matches. Draw commons first and bosses on top.
    std::sort(candidates, candidates + trackedCount, [](const Target& a, const Target& b) {
        if (a.marker.kind != b.marker.kind) return a.marker.kind < b.marker.kind;
        return a.slot < b.slot;
    });
    for (int i = 0; i < trackedCount; ++i)
        tracked[i] = candidates[i];
}

void Collect(minimap::Scene& scene) {
    scene.enemyCount = trackedCount;
    for (int i = 0; i < trackedCount; ++i)
        scene.enemies[i] = tracked[i].marker;
}
} // namespace enemy_scan
