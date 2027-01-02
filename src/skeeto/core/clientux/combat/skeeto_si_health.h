#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

struct RecvTable;

// SI HP proxy, drop queue, checkpoint boss dmg, infected HP bar (Phase F-extra wave 6).

void SiHealthProxyResolveBegin();
int SiHealthProxyHookCount();
bool SiHealthHookRecvTable(RecvTable* table, const char* className);

void SiHealthSampleMeleeWindow();
void SiHealthResetCombatCache();
void SiHealthHitArmTick(bool playable);
void SiHealthCheckpointDmgPaintPump();
extern bool g_optClientInfectedHp;
extern bool g_optClientInfectedHpCompact;
void SiHealthToggleInfectedHp();
void SiHealthInfectedHpPaint();
void SiHealthOnHpLifeEvent(void* ev, bool spawn);

void SiHealthResetLives();
bool LocalPlayEntIsDead(void* ent);
float LocalPlayHeadLift(int zc);

unsigned SiDamageGeneration(int ent);
unsigned SiDamageEpoch();

void DrainHpDropQueue();
// Checkpoint damage and the last observed boss have different lifetimes.
void CheckpointDmgResetSample();
void CheckpointDmgResetMap();
void CheckpointOnTankSpawn(int userId);
bool CheckpointObserveWitch(int entity);
int CheckpointWitchKillTarget(void* event);
void CheckpointOnWitchKilled();
bool CheckpointReadHostWitchHealth(int* health, int* maximum);

extern int g_hpTrackEnt;
extern DWORD g_hpTrackUntil;
