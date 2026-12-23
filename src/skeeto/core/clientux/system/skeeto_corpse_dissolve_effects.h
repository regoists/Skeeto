#pragma once
// Private to corpse dissolve: the retail effect backend, live effects and the
// per-player-life identity guard. Game thread only.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

constexpr int kDissActiveMax = 6; // live effects

void DissLog(const char* msg);
bool ClientUxDissolveResolve();
bool DissIsFx(void* fx);
bool DissReadOrigin(void* e, float out[3]);
int DissTeam(void* e);
bool DissRagdollNet(const char* cn);
bool DissRagdollVt(void* e);

unsigned int DissPlayerLifeEpoch(int userid, bool create);
bool DissPlayerLifeCurrent(int userid, unsigned int spawnEpoch);
void DissPlayerLifeAdvance(int userid);

bool DissApply(void* target, int targetIndex, bool trustExactId,
	int playerUserId = 0, unsigned int playerSpawnEpoch = 0);
bool DissTargetBusy(void* ptr);
int DissEffectsActiveCount();
int DissEffectsCommonCount();
bool DissEffectsHoldPlayer(int userid);
// Retires dead, expired or reused-life effects.
void DissEffectsPump(DWORD now);
void DissEffectsShutdown(bool restoreTargets);
void DissEffectsDrop();
