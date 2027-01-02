#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// The owner maintains marker lifetimes, anchors and menu-disable cleanup.
void WorldNoticeInvalidateFont();
void WorldNoticeSetRockSkeet(const float* world);
void WorldNoticeClearRockSkeet();
bool WorldNoticeWanted(DWORD now);
void WorldNoticeClear();
void WorldNoticeSetFriendlyFire(int attackerEnt);
void WorldNoticeOnBile(void* ev, bool active);
void WorldNoticeOnWitchKilled(void* ev);
void WorldNoticeOnTankKilled(void* ev);
void WorldNoticeOnTankSlayer(void* ev);
void WorldNoticeOnSkeet(int slot, const float (&point)[3], bool melee);
void WorldNoticeOnLevel(int slot, const float (&point)[3]);
void WorldNoticeOnTongueCut(int slot, const float* position);
void WorldNoticeOnCrown(bool melee, bool perfect, float x, float y, float z);
void WorldNoticeOnWitchStartle(int survivor, DWORD now);

void WorldNoticeToggleWitchKill();
void WorldNoticeToggleTankKill();
void WorldNoticeToggleMeleeSkeet();
void WorldNoticeToggleLevel();
void WorldNoticeToggleSkeet();
void WorldNoticeToggleTongueCut();
void WorldNoticeToggleMeleeCrown();
void WorldNoticeToggleCrown();
void WorldNoticeToggleBileMark();
void WorldNoticeToggleRockSkeet();
void WorldNoticeToggleTankSlayer();
void WorldNoticeToggleWitchStartle();
void WorldNoticeToggleFriendlyFire();
