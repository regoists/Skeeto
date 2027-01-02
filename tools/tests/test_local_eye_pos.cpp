#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include <cassert>
#include <cmath>

static int engine, local = 1, matrixQueries, matrixLookups;
static void* entity = nullptr;
static float matrix[16], angles[3];
static bool exec = true;
static const float* current = matrix;
void* g_entlist = &engine;
void* g_engine = &engine;
int g_offOrigin = 0, g_offViewOffset = -1;
#include "test_support/hud_visibility.h"
int EngLocal() { return local; }
void* EntGet(int) { return entity; }

static const float* __fastcall Matrix(void* self, void*) {
    assert(self == g_engine);
    ++matrixQueries;
    return current;
}

static void __fastcall SetAngles(void* self, void*, const float* in) {
    assert(self == g_engine);
    memcpy(angles, in, sizeof(angles));
}

static void __fastcall GetAngles(void* self, void*, float* out) {
    assert(self == g_engine);
    memcpy(out, angles, sizeof(angles));
}

void* VGet(void* self, int slot) {
    assert(self == g_engine);
    if (slot == 19) return reinterpret_cast<void*>(&GetAngles);
    if (slot == 20) return reinterpret_cast<void*>(&SetAngles);
    assert(slot == 37);
    ++matrixLookups;
    return reinterpret_cast<void*>(&Matrix);
}

bool IsExec(void* p) { return p && exec; }

static void CheckView() {
    float input[] = {3.f, 30.f, 0.f}, output[3]{};
    EngSetViewAngles(input);
    EngGetViewAngles(output);
    assert(!memcmp(input, output, sizeof(input)));
    AngleVectors(0.f, 90.f, output);
    assert(fabsf(output[0]) < 1e-6f && output[1] == 1.f && !output[2]);

    matrix[0] = matrix[5] = matrix[14] = 1.f;
    float point[] = {32.f, 0.f, 640.f};
    float x = -10.f, y = -20.f, depth = 1.f;
    assert(!EngWorldToScreen(point, &x, &y, 7, 600) && !matrixLookups);
    exec = false;
    assert(!EngWorldToScreen(point, &x, &y, 1000, 600, &depth));
    assert(x == -10.f && y == -20.f && depth == 1.f && matrixLookups == 1 && !matrixQueries);
    exec = true;
    current = nullptr;
    assert(!EngWorldToScreen(point, &x, &y, 1000, 600, &depth));
    assert(x == -10.f && y == -20.f && depth == 1.f && matrixQueries == 1);
    current = matrix;
    assert(EngWorldToScreen(point, &x, &y, 1000, 600, &depth));
    assert(x == 525.5f && y == 300.5f && depth == 640.f);
    WorldHudScale fixed;
    assert(WorldHudProject(point, &x, &y, 1000, 600, fixed));
    assert(fixed.Px(20) == 20);
    testWorldDisplay.perspective = true;
    WorldHudScale farScale;
    float x2, y2;
    assert(WorldHudProject(point, &x2, &y2, 1000, 600, farScale));
    assert(x == x2 && y == y2 && farScale.Px(-20) == -10 && farScale.NamePx(14) == 12);
    assert(farScale.Badge().Px(32) == 24 && fixed.Badge().Px(32) == 32);
    WorldHudScale nearScale;
    nearScale.FromDepth(160);
    assert(nearScale.Px(20) == 25);
    point[2] = -1;
    assert(!WorldHudProject(point, &x, &y, 1000, 600, nearScale));
    testWorldDisplay.perspective = false;
    assert(nearScale.factor == 1.25f);
    float offscreen[] = {5000.f, 0.f, 640.f};
    testWorldDisplay.perspective = true;
    assert(!WorldHudProject(offscreen, &x, &y, 1000, 600, nearScale));
    assert(nearScale.factor == .5f && x > 1080.f);
    assert(matrixQueries == 6 && matrixLookups == 2);
}

static void require(bool value, const char* why) { if (!value) { fprintf(stderr, "FAIL: %s\n", why); exit(1); } }
static void* viewer = nullptr;
static int call(float* out) {
    __try { return LocalEyePos(out, &viewer) ? 1 : 0; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
int main() {
    CheckView();
    auto* pages = (uint8_t*)VirtualAlloc(nullptr, 8192, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    require(pages != nullptr, "fixture allocation"); DWORD old = 0;
    require(VirtualProtect(pages + 4096, 4096, PAGE_NOACCESS, &old) != FALSE, "fixture inaccessible field");
    entity = pages + 4080; const float origin[] = {1, 2, 3}; memcpy(entity, origin, sizeof(origin));
    float out[] = {90, 91, 92}; g_offOrigin = 32;
    require(call(out) == 0, "unreadable origin returns failure rather than raising an access violation");
    require(!viewer && out[0] == 90 && out[1] == 91 && out[2] == 92, "failed origin does not publish partial output");
    require(skmem::g_faults == 1, "origin failure is observable in existing memory counters");
    g_offOrigin = 0; g_offViewOffset = 32;
    require(call(out) == 0 && out[0] == 90 && out[1] == 91 && out[2] == 92, "failed view offset preserves caller output");
    require(skmem::g_faults == 2, "view-offset failure is counted");
    g_offViewOffset = -1;
    require(call(out) == 1 && out[0] == 1 && out[1] == 2 && out[2] == 65, "missing view-offset retains the established height fallback");
    entity = pages; g_offOrigin = 0; g_offViewOffset = 32;
    memcpy(entity, origin, sizeof(origin)); const float view[] = {4, 5, 6}; memcpy(pages + 32, view, sizeof(view));
    require(call(out) == 1 && viewer == entity && out[0] == 5 && out[1] == 7 && out[2] == 9, "valid origin and offset are summed");
    g_offOrigin = -1; require(call(out) == 0, "missing origin is unavailable");
    g_offOrigin = 0; entity = nullptr; require(call(out) == 0, "missing local entity is unavailable");
    local = 0; require(call(out) == 0, "disconnected local slot is unavailable");
    require(call(nullptr) == 0, "null output is rejected");
    VirtualFree(pages, 0, MEM_RELEASE);
    puts("PASS view, perspective, offscreen depth, local eye fields and atomic output");
}
