#pragma once
// Vocalizer: points the character wheel binds (+ch1..+ch9) at the survivor being played.

extern bool g_optVocalizerAuto;
void VocalizerTick();      // game thread
int VocalizerSurvivor();   // 0..7 (Nick..Louis), -1 unknown
