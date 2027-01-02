#pragma once

// Checkpoint damage and the last observed boss have different lifetimes.
void CheckpointDmgResetSample();
void CheckpointDmgResetMap();
void CheckpointOnTankSpawn(int userId);
bool CheckpointObserveWitch(int entity);
int CheckpointWitchKillTarget(void* event);
void CheckpointOnWitchKilled();
bool CheckpointReadHostWitchHealth(int* health, int* maximum);
void CheckpointDamagePaintPump();
