#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>

extern std::atomic<DWORD> g_meleeAttackUntil;
extern std::atomic<DWORD> g_lastLocalGunImpactAt;

bool FeedbackLocalSurvivorActive();
bool IsLocalAttacker(void* ev);
bool HitFeedbackBossActiveAttack(DWORD now);
void AttackAttributionReset();
void AttackClearAirborneHits();
void AttackTrackAirborneHit(void* ent, int victim);
bool ConsumeAirborneKill(int ve, bool jockey);
void AttackOnMeleeKill(void* ev);
bool EventWeaponIsMelee(void* ev);
bool VictimWasAirborne(int ve, bool jockey);
bool VictimWasAirborne(int ve, bool jockey, bool useLocalHit);
