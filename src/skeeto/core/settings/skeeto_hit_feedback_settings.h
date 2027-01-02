#pragma once

inline constexpr int kSkeetoParticleManifestLimits[] = {16, 32, 48, 64, 96, 128};
inline constexpr int kSkeetoParticleManifestDefault = 32;

extern bool g_optIcon;
extern int g_optHitMode;
extern bool g_optHitHead;
extern bool g_optKillFx;
extern bool g_optFeedbackInterruptSound;
extern bool g_optSiVisual;
extern bool g_optSiSound;
extern bool g_optFeedbackWorkshopRecovery;
extern bool g_optFf;
extern bool g_optSkeetoParticlePlatform;
extern int g_skeetoParticleManifestLimit;
extern int g_feedbackStreakWindowSec;
extern bool g_optBloodSplat;

void HitFeedbackSettingsLoadBegin();
void HitFeedbackSettingsLoadEnd();
void HitFeedbackClampStreakWindow();
void HitFeedbackCycleStreakWindow(int dir);
bool HitFeedbackConsumeLegacyPtDispMigration();
