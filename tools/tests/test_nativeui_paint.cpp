// Real NativeUiPaintPump and TickTarget with fake Win32, engine and panel operations.
#include "nativeui/skeeto_nativeui_runtime.h"
#include "nativeui/skeeto_nativeui_settings.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <intrin.h>

static std::atomic_bool g_run{true};
static std::atomic<DWORD> mapEntry{1};
static bool faultApply;
static bool ready = true, features = true, enableConsoleOnApply = false;
static unsigned reads[2], applied[2], restored[2], searches[2];
static DWORD nowMs = 1000;
static HMODULE modules[2] = {(HMODULE)1, (HMODULE)2};
constexpr int kPaintUiPanels = 2, g_surf = 1, g_ipanel = 1;

static bool SkeetoFeaturesOn() { return features; }
static bool HudVguiReady() { return ready; }
static bool VGet(int, int) { return true; }
static bool IsExec(bool) { return true; }
static bool SurfGetScreenSize(int* w, int* h) { *w = 1280; *h = 720; return true; }
namespace skmem {
static int FaultFilter(DWORD, EXCEPTION_POINTERS*) { return EXCEPTION_EXECUTE_HANDLER; }
static unsigned faults;
static void NoteFault(uintptr_t) { ++faults; }
}

static void Enable(int target, bool on) {
    auto c = sknativeui::Defaults(target);
    c.v[sknativeui::Enabled] = on;
    NativeUiApplyEdit(target, c);
}

namespace sknativeui_runtime {
using namespace sknativeui;
#include "nativeui_targets.inc"
static void Resolve(Target& s, int target) { s.module = modules[target]; }
static bool Alive(const Panel&, int) { return true; }
static void DiscoverChat(Target& s) { ++searches[0]; s.count = 1; }
static void DiscoverConsole(Target& s) { ++searches[1]; s.count = 1; }
static void Restore(Target&, Panel&, int target) { ++restored[target]; }
static bool Font(Target&, const Config&, int, bool&) { return true; }
static void Apply(Target&, Panel&, const Config&, int target, int, int, bool) {
    ++applied[target];
    if (faultApply) RaiseException(0xe0110011u, 0, 0, nullptr);
    if (!target && enableConsoleOnApply) {
        enableConsoleOnApply = false;
        Enable(1, true); // The current Paint still owns its original mask.
    }
}
static void ChatCvars(Target&, const Config&, bool, bool) {}
static Config CountedConfig(int target) {
    ++reads[target];
    return NativeUiConfig(target);
}
#define NativeUiConfig CountedConfig
#define GetModuleHandleA(name) modules[*(name) == 'g']
#include "nativeui_tick.inc"
#undef GetModuleHandleA
#undef NativeUiConfig
}

#define GetTickCount() nowMs
#include "nativeui_pump.inc"
#undef GetTickCount

static void Frame(DWORD advance = 250) {
    nowMs += advance;
    NativeUiPaintPump(kPaintUiPanels, mapEntry);
}

void TestNativeUiPaint() {
    SkeetoSettingsResetAll();
    Frame();
    assert(!reads[0] && !reads[1]);
    Enable(0, true);
    enableConsoleOnApply = true;
    Frame();
    Frame(249);
    assert(reads[0] == 1 && !reads[1] && applied[0] == 1 && !applied[1]);
    Frame(1);
    assert(reads[0] == 2 && reads[1] == 1 && applied[1] == 1);
    ++mapEntry;
    Frame();
    assert(searches[0] == 2 && searches[1] == 1);
    Enable(0, false);
    ready = false;
    Frame();
    assert(!restored[0]);
    ready = true;
    Frame();
    Frame();
    assert(restored[0] == 1 && reads[0] == 4 && reads[1] == 4);
    features = false;
    Frame();
    Frame();
    assert(restored[1] == 1 && reads[0] == 4 && reads[1] == 5);
    features = true;
    Frame();
    assert(applied[1] == 5 && reads[1] == 6);
    modules[1] = nullptr;
    Enable(1, false);
    Frame();
    Frame();
    assert(restored[1] == 1 && reads[1] == 7);
    const auto reset = [](NativeUiStatus status) {
        const auto report = g_nativeUiReport[1].load();
        assert(report.status == status && !report.bindings);
        assert(!sknativeui_runtime::g_targets[1].count);
    };
    reset(NativeUiStatus::Off);

    // First apply fails after discovery. The report must not claim a live
    // binding, and disabling must clear the error without restoring stale UI.
    modules[1] = (HMODULE)2;
    Enable(1, true);
    faultApply = true;
    Frame();
    assert(skmem::faults == 1);
    reset(NativeUiStatus::Fault);
    faultApply = false;
    Enable(1, false);
    Frame();
    reset(NativeUiStatus::Off);
    assert(restored[1] == 1);
    const unsigned idle = reads[1];
    Frame();
    assert(reads[1] == idle);

    // Lose the backing module while enabled, then discover its replacement.
    modules[1] = nullptr;
    Enable(1, true);
    Frame();
    reset(NativeUiStatus::Waiting);
    modules[1] = (HMODULE)3;
    Frame();
    assert(g_nativeUiReport[1].load().bindings == 1u);
    faultApply = true;
    Frame();
    reset(NativeUiStatus::Fault);
    const unsigned before = searches[1];
    faultApply = false;
    for (int i = 0; i < 7; ++i) Frame();
    assert(searches[1] == before);
    reset(NativeUiStatus::Waiting);
    Frame();
    assert(searches[1] == before + 1 && g_nativeUiReport[1].load().bindings == 1u);
    Enable(1, false);
    Frame();
    reset(NativeUiStatus::Off);
    assert(restored[1] == 2 && skmem::faults == 2);
}
