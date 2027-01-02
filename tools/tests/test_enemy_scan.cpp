// Link only the production enemy scanner. No navigation host, renderer, files or live game.
#include "navigation/skeeto_navigation/enemy_scan.h"
#include "navigation/skeeto_navigation/entity_properties.h"
#include "navigation/skeeto_navigation/minimap_scene.h"

#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {
struct Infected {
    Vec origin;
    unsigned char ragdoll = 0;
    unsigned short solid = 0;
};

constexpr int MaxClients = 64;
Infected pawns[2048];
bool seen[2048];
int probes, highest = 2047, highestQueries, modeReads;
const char* mode = "coop";
nav::ClientClass currentClass;
minimap::EntityProperties properties;
minimap::Scene scene;

nav::ClientClass* __fastcall Class(void*, void*) { return &currentClass; }
bool __fastcall Dormant(void*, void*) { return false; }
void* networkMethods[8] = {nullptr, (void*)&Class, nullptr, nullptr, nullptr, nullptr, nullptr, (void*)&Dormant};
void** network = networkMethods;

void* __fastcall Network(void*, void*, int slot) {
    assert(slot > 0 && slot < 2048 && !seen[slot]);
    seen[slot] = true;
    ++probes;
    if (slot <= MaxClients) return nullptr;
    currentClass.name = slot == 2047 ? "Witch" : "Infected";
    return &network;
}
void* __fastcall Entity(void*, void*, int slot) { return &pawns[slot]; }
void* methods[] = {(void*)&Network, nullptr, nullptr, (void*)&Entity};
void** list = methods;

void Tick(unsigned now) {
    std::memset(seen, 0, sizeof seen);
    probes = highestQueries = modeReads = 0;
    enemy_scan::Tick(now, scene.view, MaxClients, &list, properties);
    enemy_scan::Collect(scene);
    assert(modeReads == 1 && highestQueries <= 1);
    assert(probes <= MaxClients + 256 + minimap::MaxEnemies);
    assert(scene.enemyCount <= minimap::MaxEnemies);
}

void RollingBudget() {
    constexpr unsigned start = 0xfffffff0u;
    highest = 8192; // The engine may report an index outside the supported slot range.
    for (int slot = 65; slot <= 2047; ++slot)
        pawns[slot].origin = {20, 0, slot * .0625f};
    scene.view.Prepare();
    Tick(start);
    assert(probes == 64 + 256 && seen[65] && seen[320] && !seen[321]);
    // Equal distance uses the lower slot first, in stable drawing order.
    assert(scene.enemyCount == 96);
    for (int i = 0; i < 96; ++i) assert(scene.enemies[i].position.z == pawns[65 + i].origin.z);

    assert(!enemy_scan::DiscoveryDue(start + 24u));
    Tick(start + 24u);
    assert(!probes && !highestQueries && scene.enemyCount == 96);
    assert(enemy_scan::DiscoveryDue(start + 25u));
    pawns[65].ragdoll = 1;
    Tick(start + 25u);
    assert(probes == 64 + 256 + 96 && seen[65] && seen[321] && seen[576]);
    assert(scene.enemies[0].position.z == pawns[66].origin.z);
    for (int i = 2; i < 8; ++i) {
        assert(enemy_scan::DiscoveryDue(start + i * 25u));
        Tick(start + i * 25u);
    }
    assert(seen[2047] && scene.enemies[95].kind == minimap::EnemyKind::Witch);
    assert(!enemy_scan::DiscoveryDue(start + 200u));

    Tick(start + 200u);
    assert(seen[65] && seen[2047] && enemy_scan::DiscoveryDue(start + 225u));
    mode = "versus";
    Tick(start + 201u);
    assert(!probes && !highestQueries && !scene.enemyCount && !enemy_scan::DiscoveryDue(start + 230u));
    mode = "coop";
    Tick(start + 202u);
    assert(seen[65] && !seen[2047] && scene.enemyCount == 96);
    enemy_scan::Reset();
    enemy_scan::Collect(scene);
    assert(!scene.enemyCount && !enemy_scan::DiscoveryDue(start + 240u));
}

void ShapeAndRebind() {
    highest = 65;
    pawns[65] = {{400, 400, 0}};
    scene.view.rotate = false;
    scene.view.range = 600;
    scene.view.Prepare();
    Tick(400);
    assert(!scene.enemyCount); // Outside the disc, inside the square.
    scene.view.shape = 1;
    Tick(425);
    assert(scene.enemyCount == 1 && scene.enemies[0].kind == minimap::EnemyKind::Common);

    // The same receive table address acquires a different field after a map boundary.
    auto* fields = currentClass.table->props;
    fields[1].offset = offsetof(Infected, solid);
    pawns[65].solid = 1;
    Tick(450);
    assert(scene.enemyCount == 1);
    properties.Reset();
    enemy_scan::Reset();
    Tick(451);
    assert(!scene.enemyCount && probes == 65);
    fields[1].offset = offsetof(Infected, ragdoll);
    properties.Reset();
}

void TableLookup() {
    nav::RecvProp nested[1]{}, root[2]{};
    nav::RecvTable child{nested, 1}, table{root, 2};
    nested[0].name = "value";
    nested[0].offset = 4;
    root[0].type = 6;
    root[0].table = &child;
    root[0].offset = 8;
    root[1].name = "value";
    root[1].offset = 16;
    nav::ClientClass cls{};
    cls.table = &table;
    assert(properties.Offset(&cls, "value") == 16);
    assert(properties.Offset(&cls, "late") == -1);
    root[1].name = "late";
    assert(properties.Offset(&cls, "late") == -1);
    properties.Reset();
    assert(properties.Offset(&cls, "value") == 12);
    assert(properties.Offset(&cls, "late") == 16);
    root[1].offset = 65535;
    properties.Reset();
    int out = 27;
    assert(!properties.Read(&pawns[65], &cls, "late", out) && out == 27);
    properties.Reset();
}
} // namespace

int EntHighestIndex() { ++highestQueries; return highest; }
void* CvarFind(const char* name) { return Same(name, "mp_gamemode") ? &mode : nullptr; }
bool CvarReadNativeText(void* var, char* out, size_t cap) {
    ++modeReads;
    return var == &mode && strcpy_s(out, cap, mode) == 0;
}

int main() {
    nav::RecvProp fields[3]{};
    nav::RecvTable table{fields, 3};
    fields[0].name = "m_vecOrigin";
    fields[0].offset = offsetof(Infected, origin);
    fields[1].name = "m_bClientSideRagdoll";
    fields[1].offset = offsetof(Infected, ragdoll);
    fields[2].name = "m_usSolidFlags";
    fields[2].offset = offsetof(Infected, solid);
    currentClass.table = &table;
    RollingBudget();
    ShapeAndRebind();
    TableLookup();
    std::puts("PASS enemy scan: 416 probes, tick rollover, slot reuse, shape bounds, map and table reset");
}
