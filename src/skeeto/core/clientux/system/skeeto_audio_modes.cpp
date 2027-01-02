#include "clientux/system/skeeto_audio_modes.h"
#include "clientux/system/skeeto_gun_feel.h"

bool g_optClientDspLock = false;
bool g_optGunFeel = false;
bool g_optGunReverb = false;

void AudioModesFinishLoad() {
	// Loading preserves the reverb preference. Its runtime respects DSP lock.
	// No sound has started at this point.
	if (g_optClientDspLock) g_optGunFeel = false;
}

void AudioToggleDspLock() {
	g_optClientDspLock = !g_optClientDspLock;
	if (!g_optClientDspLock) return;
	g_optGunReverb = false;
	if (g_optGunFeel) GunFeelStop();
	g_optGunFeel = false;
}

void AudioToggleGunFeel() {
	g_optGunFeel = !g_optGunFeel;
	if (g_optGunFeel) {
		g_optClientDspLock = false;
		GunFeelStart();
	} else GunFeelStop();
}

void AudioToggleGunReverb() {
	g_optGunReverb = !g_optGunReverb;
	if (g_optGunReverb) g_optClientDspLock = false;
}
