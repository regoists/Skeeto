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

static DWORD now = 1000;
static bool playing = true, loading, features = true;
bool g_optPauseSampling;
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

#define GetTickCount() (::now)
#include "clientux/system/skeeto_gun_feel.cpp"
#include "gun_feel_inputs.h"
#undef GetTickCount

static void expect(const char* sample, float volume, int pitch) {
    assert(played.size() == 1 && played[0].sample == sample);
    assert(std::abs(played[0].volume - volume) < .00001f && played[0].pitch == pitch);
    played.clear();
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
    GunFeelNoteGunfire(pistol);
    GunFeelNoteGunfire("ui/menu_click01.wav");
    GunFeelNoteGunfire("skeeto/weapons/rifle/gunfire/test.wav");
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
    GunFeelNoteGunfire(pistol);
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
    GunFeelNoteGunfire(pistol);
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
}
