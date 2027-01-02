#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

struct RecvTable;

// SI health proxy, attributed drops and the live infected health bar.

void SiHealthProxyResolveBegin();
int SiHealthProxyHookCount();
bool SiHealthHookRecvTable(RecvTable* table, const char* className);

void SiHealthSampleMeleeWindow();
void SiHealthResetCombatCache();
void SiHealthHitArmTick(bool playable);
extern bool g_optClientInfectedHp;
extern bool g_optClientInfectedHpCompact;
void SiHealthToggleInfectedHp();
void SiHealthInfectedHpPaint();
void SiHealthOnPlayerSpawn(int userId, int slot);
void SiHealthOnPlayerDeath(void* ev);

void SiHealthResetLives();
bool LocalPlayEntIsDead(void* ent);
float LocalPlayHeadLift(int zc);

unsigned SiDamageGeneration(int ent);
unsigned SiDamageEpoch();

void DrainHpDropQueue();

// Hints never query the engine or retain a candidate from the caller.
enum class TankFocus { None, RecentHit, HealthBar };
TankFocus SiHealthTankFocus(int slot, const void* pawn, DWORD now);
bool SiHealthBarCovers(int slot);
