#pragma once

enum class DamageKillTier { Common, Special, Boss };

bool DamageKillHudWanted();
bool DamageKillHudNeedsCommonImpact();
bool DamageKillHudNeedsSpecialDamage();
void DamageKillHudOnSpecialHeadImpact(int entity);
void DamageKillHudOnCommonImpact(int entity, const float* point, bool headshot);
void DamageKillHudOnSpecialDamage(int entity, void* target, const float* point, int damage, int remainingHp, bool witch = false);
void DamageKillHudOnKill(DamageKillTier tier, int entity, const float* point, bool headshot, bool witch = false);
void DamageKillHudReset();
void DamageKillHudResetDefaults();
void DamageKillHudPaint(bool worldVisible, bool screenVisible);

enum class DamageKillPopupMode { All, Kills, Skulls, Count };
struct DamageKillHudSettings {
    bool enabled = false;
    DamageKillPopupMode mode = DamageKillPopupMode::All;
    bool counter = true;
    bool rings = true;
};
extern DamageKillHudSettings g_damageKillHud;
