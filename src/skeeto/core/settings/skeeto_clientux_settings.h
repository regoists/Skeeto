#pragma once

extern bool g_optBossHitActiveOnly;

extern bool g_optWModelScale;
extern float g_optWModelScaleSi;
extern float g_optWModelScaleCommon;

inline float WModelScaleClamp(float v) {
	if (!(v == v)) return 1.f;
	if (v < 0.10f) return 0.10f;
	if (v > 5.00f) return 5.00f;
	return v;
}

extern int g_clientFlashlightBrightnessQ;

extern int g_soundVolumeMenuSel;
extern int g_soundVolumeAuxSel;
