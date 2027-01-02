"""Exercise Silent SI's real Paint, settings, spawn queue and spatial voice boundaries."""
from pathlib import Path
from tempfile import TemporaryDirectory

import _fixture_paths
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


HARNESS = r"""
#include "clientux/system/skeeto_back_items.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "bus/helpers/skeeto_engine_sound.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <intrin.h>

static SiWarningHudSettings warnings;
const SiWarningHudSettings& g_siWarningHud = warnings;
bool g_optClientHideBackItems = false;
bool g_optClientBackItemHidden[(int)ClientBackItemCategory::Count]{};
static DWORD fixtureNow = 1000;
#define GetTickCount() fixtureNow

struct Player {
    int team, zombie, model, observer;
    unsigned char life, ghost;
    float origin[3];
};
static Player survivor{2}, infected{3, 1};
static int g_offTeam = offsetof(Player, team), g_offLifeState = offsetof(Player, life);
static int g_offModelIndex = offsetof(Player, model), g_offObserverMode = offsetof(Player, observer);
static int g_offOrigin = offsetof(Player, origin), g_offIsGhost = offsetof(Player, ghost);
static int g_offZombieClass = offsetof(Player, zombie);
static void* g_engine = &survivor;
static void* g_entlist = &infected;
void* g_engineSound = &fixtureNow;
static bool on = true, inGame = true, ready = true, failMusic = false, present = false;
static int cached, prepared, emitted, resolves, unavailableSlot = -1, speaker;
static const char* played;
static bool SkeetoFeaturesOn() { return on; }
static bool EngInGame() { return inGame; }
static int EngLocal() { return 1; }
static int EngPlayerForUserID(int id) { ++resolves; return id == 7 ? 2 : 0; }
static int EvInt(void* ev, const char*, int) { return *static_cast<int*>(ev); }
static void* EntGet(int i) { return i == 1 ? &survivor : i == 2 && present ? &infected : nullptr; }
static const char* ClientModelName(int) { return "boomette"; }
static void Log(const char*, ...) {}
struct SurfOwnedHudFont {};
namespace skmem {
static bool SpanProbeAt(void* p, size_t bytes, uintptr_t) {
    assert(bytes <= sizeof(Player));
    return p == &survivor || p == &infected;
}
}

static bool IfaceAlive(void* object) { return object == &fixtureNow && ready; }
static bool IsExec(void* fn) { return fn != nullptr; }
static bool __fastcall Cached(void*, void*, const char*) { ++cached; return false; }
static bool __fastcall Prepare(void*, void*, const char* sample, bool preload, bool ui) {
    assert(!preload && !ui);
    ++prepared;
    return !failMusic || strncmp(sample, "music/", 6);
}
static void __fastcall Emit(void*, void*, void*, int entity, int channel, const char* sample,
        float volume, float attenuation, int flags, int pitch, const float* origin, const float*,
        void*, bool update, float delay, int player) {
    assert(channel == 6 && volume == 1.f && attenuation == .8f && !flags && pitch == 100);
    assert(origin && update && !delay && player == -1);
    ++emitted;
    speaker = entity;
    played = sample;
}
static int __fastcall Guid(void*, void*) { return 17; }
static void* VGet(void*, int slot) {
    if (slot == unavailableSlot) return nullptr;
    switch (slot) {
    case 0: return (void*)Prepare;
    case 1: return (void*)Cached;
    case 6: return (void*)Emit;
    case 14: return (void*)Guid;
    default: assert(false); return nullptr;
    }
}
"""


CASES = r"""
int main() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out) && strstr(out.Data(),
        "client_silent_si=0\nclient_silent_si_proximity=1\nclient_silent_si_source=0\n"));
    SkeetoSettingsLoadLine("client_silent_si_source=1");
    SkeetoSettingsLoadLine("client_silent_si_source=oops");
    assert(g_silentSiSettings.source == 1);
    SkeetoSettingsLoadLine("client_silent_si_source=2");
    assert(!g_silentSiSettings.source);
    SilentSiOnLevelInit();
    int id = 7;
    SilentSiOnPlayerSpawn(&id);
    SilentSiTick();
    assert(!prepared && !cached && !emitted && !g_silentSiPendingCount);

    present = true;
    SilentSiToggle();
    assert(prepared == 7 && g_silentSiSettings.enabled && !emitted);
    SilentSiTick();
    assert(g_silentSiSlots[2].spawnDone && !emitted);
    fixtureNow += 350;
    SilentSiTick();
    assert(!emitted);
    fixtureNow += 100;
    SilentSiTick();
    assert(emitted == 1 && speaker == 1 && strstr(played, "smoker_alert"));

    SilentSiOnPlayerSpawn(&id);
    SilentSiOnPlayerSpawn(&id);
    assert(g_silentSiPendingCount == 1 && !resolves && emitted == 1);
    infected.zombie = 2;
    fixtureNow += 100;
    SilentSiTick();
    assert(resolves == 1 && emitted == 2 && speaker == 2 && strstr(played, "female_boomer"));
    SilentSiToggleProximity();
    assert(!g_silentSiSettings.proximity && g_silentSiSlots[2].proximityArmed && !g_silentSiSlots[2].lastEmitAt);
    SilentSiClear(false);
    assert(!g_silentSiPendingCount && !g_silentSiSlots[2].entity);
    present = false;
    SilentSiCycleSource();
    assert(g_silentSiSettings.source == 1 && prepared == 13);
    fixtureNow += 450;
    SilentSiTick();
    assert(emitted == 3 && strstr(played, "music/bacteria/smoker"));

    // A failed level init must not call the spatial emitter. HUD timing and
    // bounded spawn processing still run while the sound interface recovers.
    warnings.spawn = true;
    present = true;
    failMusic = true;
    SilentSiOnLevelInit();
    assert(prepared == 25);
    SilentSiTick();
    assert(prepared == 37 && emitted == 3 && g_silentSiSlots[2].hudUntil == fixtureNow + 2600);
    failMusic = false;
    fixtureNow += 999;
    SilentSiTick();
    assert(prepared == 37);
    ++fixtureNow;
    SilentSiTick();
    assert(prepared == 43 && cached == 43 && emitted == 3);
    SilentSiOnPlayerSpawn(&id);
    fixtureNow += 100;
    SilentSiTick();
    assert(emitted == 4 && speaker == 2 && strstr(played, "boomerbacteria"));

    unavailableSlot = 6;
    assert(SilentSiEmit(2, played, infected.origin) == -1 && emitted == 4);
    unavailableSlot = 14;
    assert(SilentSiEmit(2, played, infected.origin) == -1 && emitted == 5);
    ready = false;
    assert(SilentSiEmit(2, played, infected.origin) == -1 && emitted == 5);
    SilentSiToggle();
    SilentSiTick();
    assert(!g_silentSiSettings.enabled && !g_silentSiTestAt && !g_silentSiPendingCount);

    // The menu's source choice is saved even while disabled. Neither the
    // choice nor a disabled tick may precache or schedule a preview.
    ready = true;
    present = false;
    unavailableSlot = -1;
    fixtureNow += 2000;
    const int before = prepared, beforeChecks = cached, beforeCues = emitted;
    SilentSiCycleSource();
    SilentSiTick();
    assert(!g_silentSiSettings.source && !g_silentSiTestAt && prepared == before && cached == beforeChecks);
    out.Reset();
    assert(SkeetoSettingsSaveAll(out) && strstr(out.Data(), "client_silent_si_source=0\n"));

    // An alert bank prepared successfully. A failed switch to music must
    // block its preview, then retry on the existing Paint schedule.
    SilentSiToggle();
    assert(prepared == before + 7);
    failMusic = true;
    SilentSiCycleSource();
    const int afterSwitch = prepared;
    assert(afterSwitch == before + 7 + 12);
    fixtureNow += 450;
    SilentSiTick();
    assert(emitted == beforeCues && prepared == afterSwitch + 12);
    failMusic = false;
    fixtureNow += 999;
    SilentSiTick();
    assert(prepared == afterSwitch + 12);
    ++fixtureNow;
    SilentSiTick();
    assert(prepared == afterSwitch + 12 + 6);
    present = true;
    fixtureNow += 100;
    SilentSiTick();
    assert(emitted == beforeCues + 1 && strstr(played, "boomerbacteria"));

    // Re-enabling the same source must also invalidate the last success.
    SilentSiToggle();
    failMusic = true;
    SilentSiToggle();
    SilentSiTick();
    SilentSiOnPlayerSpawn(&id);
    fixtureNow += 100;
    SilentSiTick();
    assert(emitted == beforeCues + 1 && !g_silentSiTestAt);

    // The distance HUD also works without proximity voice. Crossing its
    // trigger and rearm radii cannot schedule a new sound in that mode.
    failMusic = false;
    warnings.spawn = false;
    warnings.proximity = true;
    assert(!g_silentSiSettings.proximity && SilentSiWarningHudWanted());
    infected.origin[0] = 500.f;
    SilentSiOnLevelInit();
    SilentSiTick();
    const int afterSpawn = emitted;
    auto& slot = g_silentSiSlots[2];
    assert(slot.spawnDone && !slot.hudUntil);
    infected.origin[0] = 300.f;
    fixtureNow += 99;
    SilentSiTick();
    assert(!slot.hudUntil);
    ++fixtureNow;
    SilentSiTick();
    assert(slot.hudProximity && slot.hudUntil == fixtureNow + 220 && emitted == afterSpawn);
    infected.origin[0] = 400.f;
    fixtureNow += 100;
    SilentSiTick();
    assert(!slot.hudUntil && !slot.hudProximity && emitted == afterSpawn);

    // Conversely the sound remains independent of both display switches.
    warnings.proximity = false;
    SilentSiToggleProximity();
    assert(g_silentSiSettings.proximity && !SilentSiWarningHudWanted());
    infected.origin[0] = 270.f;
    fixtureNow += 100;
    SilentSiTick();
    assert(emitted == afterSpawn + 1 && !slot.hudUntil);
    warnings.spawn = true;
    SilentSiOnPlayerSpawn(&id);
    fixtureNow += 100;
    SilentSiTick();
    assert(slot.hudUntil == fixtureNow + 2600 && !slot.hudProximity);
    SilentSiToggle();
    assert(!slot.hudUntil && !g_silentSiPendingCount && !SilentSiWarningHudWanted());
}
"""


def build_warning(folder):
    feature = (CORE / "clientux/listen/skeeto_silent_si.cpp").read_text(encoding="utf-8-sig")
    inputs = (CORE / "menu/shell/skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    selection = inputs[inputs.index("static int g_menuChoiceDigit"):inputs.index("static bool MenuEatsButtonCode")]
    state = feature[feature.index("SilentSiSettings g_silentSiSettings"):feature.index("static SurfOwnedHudFont hudLayoutFontSlot")]
    write_cpp(folder / "si_warning.inc", "\n".join((
        selection, state, block(feature, r"^struct SilentSiSlot ") + ";", "static SilentSiSlot g_silentSiSlots[33];",
        block(feature, r"^static constexpr const wchar_t\* kWarnNames") + ";",
        block(feature, r"^void SilentSiWarningHudPaint\("))))
    write_cpp(folder / "skeeto_version.generated.h", '#define SKEETO_VERSION_W L"TEST"\n')
    exe = folder / "warning.exe"
    compile_cpp([Path(__file__).with_name("test_si_warning_hud.cpp"),
                 CORE / "menu/pages/skeeto_si_warning_hud_menu.cpp",
                 CORE / "settings/skeeto_notice_hud_settings.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp",
                 CORE / "hud/shared/skeeto_hud_layout.cpp",
                 CORE / "shared/skeeto_ui_text.cpp"],
                exe, flags=(*CPP17, "/O2", "/FItest_support/hud_layout_clock.h"), includes=[folder, CORE])
    return exe


def main():
    sound = (CORE / "bus/helpers/skeeto_engine_sound.cpp").read_text(encoding="utf-8-sig")
    feature = (CORE / "clientux/listen/skeeto_silent_si.cpp").read_text(encoding="utf-8-sig")
    spatial = sound[sound.index("static constexpr int kVmtEngineSoundEmitAtten"):sound.index("static void* LocalSfxTarget")]
    spatial += block(sound, r"^int EngEmitLocalSpatialVoice\(")
    logic = feature[feature.index("SilentSiSettings g_silentSiSettings"):feature.index("void SilentSiDrawWarningIcon(")]
    with TemporaryDirectory(prefix="skeeto-silent-si-") as tmp:
        folder = Path(tmp)
        fixture = write_cpp(folder / "fixture.cpp", "\n".join((HARNESS, spatial, logic, CASES)))
        exe = folder / "fixture.exe"
        compile_cpp([fixture, CORE / "settings/skeeto_clientux_settings.cpp",
                     CORE / "settings/skeeto_settings_registry.cpp", CORE / "settings/skeeto_settings_fields.cpp"],
                    exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
        check_fixture(build_warning(folder))
    print("PASS Silent SI settings, event queue, Paint, preparation retry, preview, spatial failure and warning HUD")


if __name__ == "__main__":
    main()
