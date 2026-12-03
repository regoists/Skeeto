#pragma once

extern int g_optHitMode;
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
bool HitFeedbackConsumeLegacyPtDispMigration();