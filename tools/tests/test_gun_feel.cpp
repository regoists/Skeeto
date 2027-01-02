// The sound-menu test supplies the production classifier and registration.
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_sound.h"
#include "bus/skeeto_feature_gate.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "settings/skeeto_hud_visibility.h"
#include "settings/skeeto_settings_registry.h"
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <thread>

static DWORD now = 1000;
static bool playing = true, loading, features = true;
#include "test_support/hud_visibility.h"
bool SkeetoFeaturesOn() { return features; }
bool EngInGame() { return playing; }
bool EngDrawingLoading() { return loading; }

struct Sound {
    std::string sample;
    float volume;
    int pitch;
};
static std::vector<Sound> played;
bool EngEmitLocalSfxBus(const char* sample, float volume, SfxEmitBus bus, int pitch) {
    assert(bus == SfxEmitBus::ClientUx);
    played.push_back({sample, volume, pitch});
    return true;
}

// Exercise the production clip detector with a stable weapon and a mutable clip.
void* g_engine = &playing;
static bool g_optClientLowAmmoSound, g_optClientEmptyMagSound, g_optClientShellImpact;
static int clipCount = 7, activeWeapon = 3, lowClicks, emptyClicks;
static int g_offActiveWeapon = 0;
int EngLocal() { return 1; }
static void* EntGet(int) { return &activeWeapon; }
static bool EntReadable(void*) { return true; }
static int EntIndexFromHandle(int handle) { return handle; }
static bool EntNetworkable(int) { return true; }
static const char* EntNetClassName(int) { return "rifle"; }
static bool ClientUxWeaponLowAmmoExcluded(const char*) { return false; }
static int WeaponKindAtEntity(int, const char*) { return 1; }
static bool WeaponUsesPrimaryOrSideSlot(int) { return true; }
static void ReadWeaponAmmo(void*, int, int, int* value, void*) { *value = clipCount; }
static bool ClientUxWeaponInReload(int) { return false; }
static bool ClientUxIsShotgunKind(int) { return false; }
static const char* ClientUxDryfireSoundForKind(int) { return "empty"; }
static void ClientUxPlayGamesound(const char*) { ++emptyClicks; }
static bool ClientUxLowAmmoShouldClick(int, int) { return true; }
static void ClientUxPlayLowAmmoClick() { ++lowClicks; }
static bool ClientUxShellImpactParamsForKind(int, int*, float*) { return false; }
static void ClientUxQueueSisShell(int, float) { assert(false); }
static void ScriptExtrasOnLocalShot() { assert(false); }

// Pause a hook after its private copy, before it attempts publication.
static HANDLE copied, resume;
static thread_local bool holdWriter;
static DWORD Clock() {
    if (holdWriter) {
        SetEvent(copied);
        assert(WaitForSingleObject(resume, 5000) == WAIT_OBJECT_0);
    }
    return now;
}
#define GetTickCount() Clock()
#include "clientux/system/skeeto_gun_feel.cpp"
#include "gun_feel_inputs.h"
#undef GetTickCount

static void expect(const char* sample, float volume, int pitch) {
    assert(played.size() == 1 && played[0].sample == sample);
    assert(std::abs(played[0].volume - volume) < .00001f && played[0].pitch == pitch);
    played.clear();
}

static void checkHandoff(const char* pistol, const char* rifle) {
    AudioToggleGunFeel();
    copied = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    resume = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    assert(copied && resume);
    for (bool cancel : {false, true}) {
        const auto session = GunFeelCaptureSession();
        std::thread writer([=] {
            holdWriter = true;
            GunFeelNoteGunfire(session, pistol);
        });
        assert(WaitForSingleObject(copied, 5000) == WAIT_OBJECT_0);
        assert(!g_sampleBusy.test_and_set()); // another callback owns the shared sample
        GunFeelNoteGunfire(session, rifle);
        GunFeelOnLocalShot();
        assert(played.empty());
        g_sampleBusy.clear();
        if (cancel) {
            AudioToggleGunFeel();
            assert(!GunFeelCaptureSession());
            AudioToggleGunFeel();
            assert(GunFeelCaptureSession() && GunFeelCaptureSession() != session);
        }
        SetEvent(resume);
        writer.join();
        GunFeelPump();
        if (!cancel) expect(pistol, .55f, 168);
        else {
            GunFeelOnLocalShot();
            assert(played.empty());
            GunFeelNoteGunfire(GunFeelCaptureSession(), rifle);
            GunFeelNoteGunfire(session, pistol); // completed name lookup from before disable
            GunFeelPump();
            expect(rifle, .55f, 168);
        }
    }
    testHudVisibility.pauseSampling = true;
    GunFeelPump();
    assert(!GunFeelCaptureSession());
    testHudVisibility.pauseSampling = false;
    GunFeelPump();
    assert(GunFeelCaptureSession());
    CloseHandle(copied);
    CloseHandle(resume);
}

static void checkWorldChanges(const char* pistol) {
    auto paint = [](DWORD delta) { now += delta; ClientUxLowAmmoPaintTick(); };
    g_gunFeel.preset = 2;
    paint(16);
    GunFeelNoteGunfire(GunFeelCaptureSession(), pistol);
    --clipCount;
    paint(16);
    expect(pistol, .55f, 78);
    ClientUxResetShotCues(); // loading before a scheduled tail
    paint(2000);
    --clipCount;
    paint(16);
    ClientUxResetShotCues(); // disconnect before the fallback
    paint(1500);
    GunFeelNoteGunfire(GunFeelCaptureSession(), pistol);
    ClientUxResetShotCues(); // ready map reset with no loading frame
    --clipCount;
    paint(16);
    paint(180);
    assert(played.empty());
    g_optClientLowAmmoSound = g_optClientEmptyMagSound = true;
    for (int count = 1; count <= 4; ++count) {
        AudioToggleGunFeel();
        --clipCount;
        paint(16);
        assert(lowClicks == (count < 4 ? count : 3));
        assert(emptyClicks == (count == 4));
    }
    assert(played.empty());
}

int main() {
    constexpr auto rifle = "weapons/rifle/gunfire/rifle_fire_1.wav";
    constexpr auto pistol = "weapons/pistol/gunfire/pistol_fire_1.wav";
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    assert(!strcmp(out.Data(), "gun_feel=0\ngun_feel_preset=0\ngun_feel_gain=55\n"));
    SkeetoSettingsLoadLine("gun_feel_preset=4");
    SkeetoSettingsLoadLine("gun_feel_gain=101");
    SkeetoSettingsLoadLine("gun_feel=1");
    GunFeelPump();
    GunFeelNoteGunfire(GunFeelCaptureSession(), pistol);
    GunFeelNoteGunfire(GunFeelCaptureSession(), "ui/menu_click01.wav");
    GunFeelNoteGunfire(GunFeelCaptureSession(), "skeeto/weapons/rifle/gunfire/test.wav");
    now += 120;
    GunFeelOnLocalShot();
    expect(pistol, 1.f, 168);

    // Waiting shots use the first fresh path, or the rifle at the deadline.
    ++now;
    GunFeelOnLocalShot();
    now += 119;
    GunFeelPump();
    assert(played.empty());
    ++now;
    GunFeelPump();
    expect(rifle, 1.f, 168);
    SkeetoSettingsLoadLine("gun_feel_preset=1");
    SkeetoSettingsLoadLine("gun_feel_gain=30");
    GunFeelOnLocalShot();
    now += 10;
    GunFeelNoteGunfire(GunFeelCaptureSession(), pistol);
    GunFeelPump();
    expect(pistol, .3f, 45);

    SkeetoSettingsLoadLine("gun_feel_preset=2");
    AudioToggleGunReverb();
    GunFeelOnLocalShot();
    expect(pistol, .225f, 78);
    now += 89;
    GunFeelPump();
    assert(played.empty());
    ++now;
    GunFeelPump();
    expect(pistol, .225f * .55f, 58);
    GunFeelPump();
    assert(played.empty());

    // Both mode transitions must discard any outstanding wait or tail.
    GunFeelOnLocalShot();
    expect(pistol, .225f, 78);
    AudioToggleDspLock();
    AudioToggleGunFeel();
    now += 150;
    GunFeelPump();
    GunFeelOnLocalShot();
    AudioToggleGunFeel();
    AudioToggleGunFeel();
    now += 150;
    GunFeelPump();
    assert(played.empty());

    SkeetoSettingsLoadLine("gun_feel_preset=3");
    now = 0xffffffd0u;
    GunFeelNoteGunfire(GunFeelCaptureSession(), pistol);
    now += 60;
    GunFeelOnLocalShot();
    expect(pistol, .3f, 210);
    SkeetoSettingsLoadLine("gun_feel_gain=-1");
    GunFeelOnLocalShot();
    now += 150;
    GunFeelPump();
    assert(played.empty());
    SkeetoSettingsResetAll();
    assert(SkeetoSettingsSaveAll(out));
    assert(!strcmp(out.Data(), "gun_feel=0\ngun_feel_preset=0\ngun_feel_gain=55\n"));
    checkHandoff(pistol, rifle);
    checkWorldChanges(pistol);
}
