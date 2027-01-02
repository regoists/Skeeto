// Exercise the production host gate, decoder handoff and first menu scan.
// The worker is deliberately held inside teardown until the UI changes state.
#include "platform/skeeto_background.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>

static const DWORD paintThread = GetCurrentThreadId();
static HANDLE entered, resume;
static std::atomic_bool g_run{true}, g_backgroundCoreInitialized{false}, g_backgroundShutdownPending{false};
static std::atomic_int g_backgroundPauseRequest{-1};
static bool g_backgroundWasMenuActive, g_backgroundScanAttempted, g_optBackgroundEngine;
static bool g_optBackgroundRandomStart, allowed = true, connected, alive;
static int g_optBackgroundMp4Advance = 1, g_backgroundFit = -1, g_backgroundVolume = 31, nativeVolume = 31;
static int inits, shutdowns, reads, saves, scans, volume, fit, mode;
static void* g_backgroundVolumeVar = &nativeVolume;
static char g_gameL4d2Dir[8]{}, g_backgroundId[64] = "selected";
static constexpr int kPaintUiPanels = 1;
static bool g_engine = true;
static bool EngInGame() { return connected; }
static bool EngConnected() { return connected; }
static bool EngDrawingLoading() { return false; }
static void OnPaint() { assert(GetCurrentThreadId() == paintThread); }
static bool SkeetoFeaturesOn() { OnPaint(); return allowed; }
static void Log(const char*, ...) {}
static void BackgroundRestoreOriginal() { OnPaint(); }
static void BackgroundResetHoldBudget() { OnPaint(); }
static void BackgroundRememberAsset(const char*) { OnPaint(); }
static int ConVarReadIntBounded(void*, int, int) { OnPaint(); ++reads; return nativeVolume; }
static void RequestDeferredSettingsSave(DWORD) { OnPaint(); ++saves; }

void SkeetoBackgroundInitialize(const char*, SkeetoBackgroundLogFn) {
    OnPaint();
    assert(!alive && g_run && !g_backgroundShutdownPending && !g_backgroundCoreInitialized);
    alive = true;
    ++inits;
}
void SkeetoBackgroundShutdown() {
    assert(GetCurrentThreadId() != paintThread && g_backgroundShutdownPending && !g_backgroundCoreInitialized);
    assert(SetEvent(entered));
    assert(WaitForSingleObject(resume, 5000) == WAIT_OBJECT_0);
    alive = false;
    ++shutdowns;
}
static void Live() { OnPaint(); assert(alive && !g_backgroundShutdownPending); }
void SkeetoBackgroundSignalStop() { Live(); }
void SkeetoBackgroundSetMenuActive(bool) { Live(); }
void SkeetoBackgroundSetEnabled(bool) { Live(); }
void SkeetoBackgroundSetRandomStart(bool value) { Live(); assert(value == g_optBackgroundRandomStart); }
void SkeetoBackgroundSetMp4Advance(int value) { Live(); mode = value; }
void SkeetoBackgroundSelect(const char* id) { Live(); assert(!strcmp(id, "selected")); }
void SkeetoBackgroundSetFit(int value) { Live(); fit = value; }
void SkeetoBackgroundSetVolume(int value) { OnPaint(); volume = value; }
bool SkeetoBackgroundPreloadLoose() { assert(false); return false; }
bool SkeetoBackgroundPumpMp4Advance() { Live(); return false; }
bool SkeetoBackgroundScan() { Live(); ++scans; return true; }
const char* SkeetoBackgroundCurrentId() { Live(); return g_backgroundId; }
SkeetoBackgroundPlayback SkeetoBackgroundGetPlayback() { Live(); return {}; }
bool SkeetoBackgroundSetPaused(bool) { Live(); return false; }

// PRODUCTION_HANDOFF

static bool Paint() {
    // PRODUCTION_PAINT_GATE
    if (backgroundPaint) BackgroundPaintBeforeOriginal(kPaintUiPanels);
    return backgroundPaint;
}
static void Toggle(bool enabled) {
    g_optBackgroundEngine = enabled;
    BackgroundApplyConfig();
}
template<typename F>
static void ShutdownWhile(F duringShutdown) {
    std::thread worker(BackgroundLifecyclePump);
    assert(WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0);
    assert(g_backgroundShutdownPending && !g_backgroundCoreInitialized);
    duringShutdown();
    assert(SetEvent(resume));
    worker.join();
    assert(!g_backgroundShutdownPending && !g_backgroundCoreInitialized && !alive);
}

int main() {
    entered = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    resume = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    assert(entered && resume);
    Toggle(true);
    assert(Paint() && Paint() && scans == 1 && inits == 1);
    Toggle(false);
    Toggle(true);
    assert(!Paint() && inits == 1);
    const int before = reads;
    ShutdownWhile([] {
        assert(!Paint());
        g_optBackgroundRandomStart = true;
        g_optBackgroundMp4Advance = 2;
        g_backgroundFit = 1;
        nativeVolume = 44;
    });
    assert(inits == 1 && reads == before && !saves && scans == 1);
    allowed = false;
    assert(!Paint() && inits == 1);
    allowed = true;
    connected = true;
    assert(Paint() && inits == 2 && scans == 1);
    assert(volume == 44 && saves == 1 && reads == before + 1 && fit == 1 && mode == 2);
    connected = false;
    assert(Paint() && Paint() && scans == 2 && inits == 2);

    // An off request wins both during shutdown and after the worker releases it.
    Toggle(false);
    ShutdownWhile([] { Toggle(true); Toggle(false); assert(!Paint()); });
    assert(!Paint() && inits == 2);
    Toggle(true);
    assert(Paint() && inits == 3);
    Toggle(false);
    ShutdownWhile([] { Toggle(true); assert(!Paint()); });
    Toggle(false);
    assert(!Paint() && inits == 3);
    Toggle(true);
    assert(Paint() && inits == 4);

    // The worker can finish after the host has begun exiting.
    Toggle(false);
    ShutdownWhile([] { Toggle(true); g_run = false; });
    const int stopped = reads;
    assert(!Paint() && !alive && reads == stopped && inits == 4 && shutdowns == 4);
    CloseHandle(resume);
    CloseHandle(entered);
    puts("PASS worker teardown, deferred reopen, last request, exit, volume and first scan");
}
