#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

static std::uint32_t tick;
#define GetTickCount() tick
#include "clientux/combat/skeeto_stagger_hud.cpp"
#undef GetTickCount

struct Actor {
    int team = 3, zombieClass = 6, sequence = 33;
    float cycle = .5f, origin[3] = {100, 200, 300};
};
static Actor actor;
static Actor* current = &actor;
int g_offTeam = offsetof(Actor, team);
int g_offZombieClass = offsetof(Actor, zombieClass);
int g_offAnimSequence = offsetof(Actor, sequence);
int g_offAnimCycle = offsetof(Actor, cycle);
int g_offOrigin = offsetof(Actor, origin);
int g_offViewOffset = -1, g_offStaggerTimer = -1;
int g_hudFontTall = 16;
void* g_engine = &actor;
std::atomic_bool g_run{true};
#include "test_support/hud_visibility.h"

static bool local = true, visible = true, dead;
static int activity, samples, screenReads, projections, strips, hourglasses, fonts;
bool EngInGame() { return true; }
float EngClientCurTime() { return 1.f; }
bool IsLocalAttacker(void*) { return local; }
int EvInt(void* ev, const char* key, int) {
    assert(!strcmp(key, "userid"));
    return *static_cast<int*>(ev);
}
int EngPlayerForUserID(int id) { return id == 101 || id == 707 ? 7 : id == 202 ? 8 : 0; }
void* EntGet(int index) { return index == 7 && visible ? current : nullptr; }
bool EntReadable(void* p) { return p == current; }
bool LocalPlayEntIsDead(void*) { return dead; }
float LocalPlayHeadLift(int zc) { assert(zc == 6); return 70.f; }
void Log(const char*, ...) { assert(false); }

bool sequence_activity::Available() { return true; }
sequence_activity::Sample sequence_activity::Read(void* p, int seq) {
    assert(p == current && seq == current->sequence);
    ++samples;
    return {activity, false};
}

bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int* w, int* h) {
    ++screenReads;
    *w = 1920;
    *h = 1080;
    return true;
}
bool EngWorldToScreen(const float* pos, float* x, float* y, int w, int h, float* depth) {
    ++projections;
    assert(w == 1920 && h == 1080 && pos[2] == 370.f);
    *x = 960.f;
    *y = 540.f;
    *depth = 320.f;
    return true;
}
void SurfColor(int, int, int, int) {}
void SurfFill(int x, int y, int right, int bottom) { assert(right > x && bottom > y); ++strips; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int px, int weight, int, const char*) {
    assert(px == 18 && weight == 800);
    ++fonts;
    return 123;
}
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) { assert(false); }
int SurfTextWFont(unsigned long, const wchar_t*) { assert(false); return 0; }
int skfinish::DigitsWidth(int, const wchar_t*) { return 12; }
bool skfinish::Digits(int, int, int, COLORREF, const wchar_t* value, int) {
    assert(!wcscmp(value, L"1"));
    return true;
}
void skfinish::Funnel(int, int, int w, int h, float fraction, COLORREF, int) {
    assert(w == 36 && h == 46 && fraction == .5f);
    ++hourglasses;
}

static void replacement() {
    int first = 101, next = 707;
    Actor second;
    activity = 621;
    StaggerHudOnPlayerShoved(&first);
    StaggerHudPaint();
    const int before = samples;
    current = &second;
    StaggerHudPaint();
    assert(!StaggerHudHasTarget() && samples == before);

    // A new shove can arrive before Paint sees the replacement. Neither an
    // address reuse nor a new pawn may inherit the previous animation.
    for (bool sameAddress : {false, true}) {
        current = &actor;
        activity = 621;
        StaggerHudOnPlayerShoved(&first);
        StaggerHudPaint();
        if (!sameAddress) current = &second;
        activity = 620;
        StaggerHudOnPlayerShoved(&next);
        StaggerHudPaint();
        assert(StaggerHudHasTarget());
        StaggerHudOnPlayerSpawn(8);
        assert(StaggerHudHasTarget());
        StaggerHudOnPlayerSpawn(7);
        assert(!StaggerHudHasTarget());
    }
    current = &actor;
}

static void partialFields() {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const int edge = static_cast<int>(info.dwPageSize);
    assert(edge < 0x3FF0);
    auto* page = static_cast<unsigned char*>(VirtualAlloc(nullptr, edge * 2,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    DWORD previous = 0;
    assert(page && VirtualProtect(page + edge, edge, PAGE_NOACCESS, &previous));
    current = new (page) Actor{};
    const auto calls = samples;
    const auto queries = skmem::g_queries.load();
    const auto faults = skmem::g_faults.load();
    float fraction = -1.f;
    for (int bytes : {1, 2, 3}) {
        // The first byte is readable. A complete int or float crosses the boundary.
        g_offAnimSequence = edge - bytes;
        assert(!StaggerHudAnimSample(current, fraction));
        g_offAnimSequence = offsetof(Actor, sequence);
        g_offAnimCycle = edge - bytes;
        assert(!StaggerHudAnimSample(current, fraction));
        g_offAnimCycle = offsetof(Actor, cycle);
        g_offStaggerTimer = edge - bytes - int(sizeof(float));
        assert(StaggerHudRemainingSeconds(current, .25f) == .5f);
    }
    assert(samples == calls && fraction == -1.f && skmem::g_faults.load() > faults);
    const auto after = skmem::g_faults.load();
    g_offAnimSequence = 0x3FF1;
    g_offStaggerTimer = 0x3FF9;
    assert(!StaggerHudAnimSample(current, fraction));
    assert(StaggerHudRemainingSeconds(current, .25f) == .5f);
    assert(skmem::g_faults.load() == after);
    g_offAnimSequence = offsetof(Actor, sequence);
    g_offStaggerTimer = -1;

    int uid = 101;
    StaggerHudToggle();
    g_offTeam = edge - 1;
    StaggerHudOnPlayerShoved(&uid);
    assert(!StaggerHudHasTarget());
    g_offTeam = offsetof(Actor, team);
    g_offZombieClass = edge - 2;
    StaggerHudOnPlayerShoved(&uid);
    assert(StaggerHudHasTarget() && target.zombieClass == 0);
    g_offZombieClass = offsetof(Actor, zombieClass);
    StaggerHudOnPlayerShoved(&uid);
    activity = 621;
    const int before = projections;
    g_offOrigin = edge - 8;
    StaggerHudPaint();
    assert(projections == before);
    g_offOrigin = offsetof(Actor, origin);
    g_offViewOffset = edge - 8;
    StaggerHudPaint();
    assert(projections == before + 1);
    g_offTeam = edge - 1;
    StaggerHudPaint();
    assert(!StaggerHudHasTarget() && projections == before + 1);
    assert(skmem::g_queries.load() == queries);
    current = &actor;
    assert(VirtualFree(page, 0, MEM_RELEASE));
}

int main() {
    int first = 101, other = 202;
    SkeetoSettingsResetAll();
    assert(!g_staggerHud.enabled && g_staggerHud.style == 0);
    StaggerHudOnPlayerShoved(&first);
    StaggerHudPaint();
    assert(!StaggerHudHasTarget() && !samples);
    SkeetoSettingsLoadLine("staggerhud=1");
    SkeetoSettingsLoadLine("staggerhud_style=1");
    SkeetoSettingsLoadLine("staggerhud_style=2");
    assert(g_staggerHud.enabled && g_staggerHud.style == 0);

    local = false;
    StaggerHudOnPlayerShoved(&first);
    local = true;
    StaggerHudOnPlayerShoved(&other);
    assert(!StaggerHudHasTarget());
    for (DWORD start : {0ul, 0ul - 900ul, 0ul - 500ul}) {
        tick = start;
        StaggerHudOnPlayerShoved(&first);
        StaggerHudPaint();
        assert(StaggerHudHasTarget());
        tick += 900;
        StaggerHudPaint();
        assert(StaggerHudHasTarget());
        ++tick;
        StaggerHudPaint();
        assert(!StaggerHudHasTarget());
    }
    assert(!screenReads);

    StaggerHudOnPlayerShoved(&first);
    StaggerHudOnPlayerDeath(&other);
    assert(StaggerHudHasTarget());
    activity = 621;
    StaggerHudPaint();
    assert(screenReads == 1 && strips && !fonts);
    StaggerHudCycleStyle();
    StaggerHudPaint();
    StaggerHudPaint();
    assert(hourglasses == 2 && fonts == 1);
    StaggerHudInvalidateFont();
    StaggerHudPaint();
    assert(hourglasses == 3 && fonts == 2);
    activity = 620;
    StaggerHudPaint();
    assert(!StaggerHudHasTarget());

    StaggerHudOnPlayerShoved(&first);
    StaggerHudOnPlayerDeath(&first);
    assert(!StaggerHudHasTarget());
    StaggerHudOnPlayerShoved(&first);
    dead = true;
    StaggerHudPaint();
    assert(!StaggerHudHasTarget());
    dead = false;
    replacement();
    StaggerHudOnPlayerShoved(&first);
    StaggerHudToggle();
    StaggerHudPaint();
    assert(!g_staggerHud.enabled && !StaggerHudHasTarget());
    static SkeetoSettingsSnapshot state;
    assert(SkeetoSettingsSaveAll(state));
    assert(!strcmp(state.Data(), "staggerhud=0\nstaggerhud_style=1\n"));
    partialFields();
}
