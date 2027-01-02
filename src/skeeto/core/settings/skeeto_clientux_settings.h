#pragma once

enum class ClientBackItemCategory : unsigned char {
	Medicine, Medical, Throwables, Tongue, Count
};

extern bool g_optBossHitActiveOnly;

extern bool g_optClientSilentSi;
extern bool g_optClientSilentSiProximity;
extern int g_optClientSilentSiSource;

extern bool g_optWModelScale;
extern float g_optWModelScaleSi;
extern float g_optWModelScaleCommon;

extern bool g_optClientHideBackItems;
extern bool g_optClientBackItemHidden[(int)ClientBackItemCategory::Count];

extern int g_clientFlashlightBrightnessQ;

extern bool g_optClientSoundVolume;
extern int g_optClientSoundVolStep;
extern int g_soundVolumeMenuSel;
extern int g_soundVolumeAuxSel;
