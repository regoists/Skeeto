"""Run the ground-hazard tracker against deterministic client entity snapshots."""
import _fixture_paths
import tempfile
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture

src = (CORE / "hud/satellite/skeeto_haz_hud.cpp").read_text(encoding="utf-8-sig")
events = (CORE / "clientux/system/skeeto_game_events.cpp").read_text(encoding="utf-8-sig")
assert 'GameEventsAddListener("spit_burst")' not in events
assert "kind != kHazBileGround" in src, "throw prediction must only start the bile timer"
assert 'L"~%.1f"' in src and 'L"…"' in src
body = src.split("namespace {\nconstexpr float kStockAcidLifetime", 1)[1].split("} // namespace", 1)[0]
fixture = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
using DWORD = unsigned long;
using LONG = long;

constexpr int kHazMolotov = 1, kHazSpitGround = 3, kHazZoneMax = 8;
struct Table { const char* name; };
struct ClientClass { Table* table; };
Table acidTable{"DT_InsectSwarm"}, flameTable{"DT_Inferno"}, otherTable{"DT_FireCrackerBlast"};
ClientClass acid{&acidTable}, flame{&flameTable}, other{&otherTable};
struct Entity { ClientClass* cls; unsigned handle; int count, owner; bool dormant; };
Entity entities[2050]{};
bool g_optHazMolotov = true, g_optHazSpitter = true, listen = false;
void* g_entlist = entities;
int g_offOwnerEntity = 2, highest = 7, reads = 0;
DWORD tick = 1;
float localFire = 25.f;
DWORD GetTickCount() { return tick; }
bool ListenIsHost() { return listen; }
void* CvarFind(const char*) { return &localFire; }
bool CvarReadPair(void* p, int*, float* v) { *v = *static_cast<float*>(p); return true; }
int FindOffset(Table*, const char* n) { assert(!strcmp(n, "m_fireCount")); return 1; }
int EntHighestIndex() { return highest; }
int EngLocal() { return 1; }
void* EntGet(int i) { return entities[i].handle ? &entities[i] : nullptr; }
ClientClass* EntClientClass(int i) { ++reads; return entities[i].cls; }
bool EntNetDormant(int i) { return entities[i].dormant; }
void* EntFromHandleStrict(int h) {
    auto& e = entities[static_cast<unsigned>(h) & 0xfff];
    return h && e.handle == static_cast<unsigned>(h) ? &e : nullptr;
}
bool EntRead(void* p, int off, int* v) {
    if (!p || off < 1) return false;
    const auto& e = *static_cast<Entity*>(p);
    *v = off == 1 ? e.count : e.owner;
    return true;
}
int EntGetRefHandle(void* p) { return p ? static_cast<int>(static_cast<Entity*>(p)->handle) : 0; }
namespace {
constexpr float kStockAcidLifetime""" + body + r"""
}
GroundHazard* Find(unsigned h) {
    for (auto& item : g_groundHazards) if (item.handle == h) return &item;
    return nullptr;
}
void Frame(float now) { UpdateGroundHazards(now); tick += 32; }
int main() {
    entities[1].handle = 4097;
    entities[2] = {&acid, 4098, 0, 0, false};
    entities[3] = {&flame, 4099, 2, 4097, false};
    entities[4] = {&flame, 4100, 3, 4101, false};
    entities[5].handle = 4101;
    entities[6] = {&other, 4102, 2, 4097, false};
    Frame(20.f);
    assert(!Find(4098) && !Find(4100) && !Find(4102));
    assert(Find(4099)->seenAt == 20.f && Find(4099)->duration == 15.f);
    entities[2].count = 2;
    Frame(21.f);
    assert(Find(4098)->duration == 7.f && Find(4098)->seenAt == 21.f);
    Frame(30.f);
    assert(Find(4098)->visible && Find(4098)->seenAt == 21.f);
    entities[2].dormant = true;
    Frame(31.f);
    assert(!Find(4098)->visible);
    entities[2].handle = 8194;
    entities[2].dormant = false;
    listen = true;
    entities[7] = {&flame, 4103, 1, 4097, false};
    Frame(32.f);
    assert(!Find(4098) && Find(8194)->seenAt == 32.f);
    assert(Find(4103)->duration == 25.f && Find(4099)->duration == 15.f);
    entities[3] = {};
    Frame(33.f);
    assert(!Find(4099));
    highest = 2047; reads = 0;
    Frame(34.f);
    assert(reads == 256);
    g_optHazMolotov = g_optHazSpitter = false;
    reads = 0;
    Frame(35.f);
    assert(reads == 0);
    puts("PASS confirmed hazards, own Molotov scope, stock and host lifetimes, dormancy, reuse and discovery budget");
}
"""
with tempfile.TemporaryDirectory(prefix="skeeto-haz-") as tmp:
    base = Path(tmp)
    cpp = write_cpp(base / "fixture.cpp", fixture)
    exe = base / "fixture.exe"
    compile_cpp([cpp], exe, flags=CPP17, includes=[CORE], libs=[])
    check_fixture(exe)
