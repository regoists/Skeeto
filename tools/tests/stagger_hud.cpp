#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

static std::uint32_t tick;
#define GetTickCount() tick
#include "clientux/combat/skeeto_stagger_hud.cpp"
#undef GetTickCount

struct Actor {
    int team = 3, zombieClass = 6, sequence = 33;
    float cycle = .5f, origin[3] = {100, 200, 300};
};
static Actor actor;
int g_offTeam = offsetof(Actor, team);
int g_offZombieClass = offsetof(Actor, zombieClass);
int g_offAnimSequence = offsetof(Actor, sequence);
int g_offAnimCycle = offsetof(Actor, cycle);
int g_offOrigin = offsetof(Actor, origin);
int g_offViewOffset = -1, g_offStaggerTimer = -1;
int g_hudFontTall = 16;
void* g_engine = &actor;
std::atomic_bool g_run{true};
bool g_optWorldHudPerspective;

static bool local = true, visible = true, dead;
static int activity, samples, screenReads, strips, hourglasses, fonts;
bool EngInGame() { return true; }
float EngClientCurTime() { return 1.f; }
bool IsLocalAttacker(void*) { return local; }
int EvInt(void* ev, const char* key, int) {
    assert(!strcmp(key, "userid"));
    return *static_cast<int*>(ev);
}
int EngPlayerForUserID(int id) { return id == 101 ? 7 : id == 202 ? 8 : 0; }
void* EntGet(int index) { return index == 7 && visible ? &actor : nullptr; }
bool EntReadable(void* p) { return p == &actor; }
bool LocalPlayEntIsDead(void*) { return dead; }
float LocalPlayHeadLift(int zc) { assert(zc == 6); return 70.f; }
bool PtrCommitted(const void* p) { return p != nullptr; }
void Log(const char*, ...) { assert(false); }

bool sequence_activity::Available() { return true; }
sequence_activity::Sample sequence_activity::Read(void* p, int seq) {
    assert(p == &actor && seq == actor.sequence);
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
    StaggerHudOnPlayerShoved(&first);
    StaggerHudToggle();
    StaggerHudPaint();
    assert(!g_staggerHud.enabled && !StaggerHudHasTarget());
    static SkeetoSettingsSnapshot state;
    assert(SkeetoSettingsSaveAll(state));
    assert(!strcmp(state.Data(), "staggerhud=0\nstaggerhud_style=1\n"));
}
