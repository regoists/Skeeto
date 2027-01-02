#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

extern bool g_optWorldFriendlyFire;
extern bool g_optWorldBileMark;
extern bool g_optWorldCrown;
extern bool g_optWorldLevel;
extern bool g_optWorldMeleeCrown;
extern bool g_optWorldMeleeSkeet;
extern bool g_optWorldSkeet;
extern bool g_optWorldTankKill;
extern bool g_optWorldTankSlayer;
extern bool g_optWorldTongueCut;
extern bool g_optWorldWitchKill;
extern bool g_optWorldWitchStartle;
extern const bool& g_optWorldBlackWhite;
extern bool g_optWorldRockSkeet;
extern bool g_optWorldActionProgress;

// The bit order is persisted across the original, rock and additional icon groups.
enum class WorldNoticeBadge : unsigned { MeleeSkeet, Level, Skeet, TongueCut, MeleeCrown, Crown, PerfectCrown, RockSkeet, TankSlayer, BlackWhite, SelfBlackWhite, Count };
constexpr unsigned WorldNoticeBadgeBit(WorldNoticeBadge badge) { return 1u << static_cast<unsigned>(badge); }
extern const unsigned& g_worldNoticeTextureStyles;
void WorldNoticeToggleTexture(WorldNoticeBadge badge);
void WorldNoticePaint(bool suiteProgress);
void WorldNoticeDrawBlackWhite(int cx, int cy, int alpha, int scalePct, WorldNoticeBadge badge);

// The owner maintains marker lifetimes, anchors and menu-disable cleanup.
void WorldNoticeInvalidateFont();
void WorldNoticeSetRockSkeet(const float* world);
void WorldNoticeClearRockSkeet();
void WorldNoticeClearBlackWhite();
bool WorldNoticeWanted(DWORD now);
void WorldNoticeClear();
void WorldNoticeOnPlayerSpawn(int slot);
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

void WorldNoticeToggleBlackWhite();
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
