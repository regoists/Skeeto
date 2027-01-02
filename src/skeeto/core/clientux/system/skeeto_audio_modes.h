#pragma once

// Settings are bound directly to these flags. Interactive changes go through
// the transitions below so only the audio owner resolves conflicting modes.
extern bool g_optClientDspLock;
extern bool g_optGunFeel;
extern bool g_optGunReverb;

void AudioModesFinishLoad();
void AudioToggleDspLock();
void AudioToggleGunFeel();
void AudioToggleGunReverb();
