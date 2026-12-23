#pragma once
// Script-extras options / shared offsets owned by client_runtime.
extern bool g_optParry;
extern bool g_optParryWhiteFlash;
extern bool g_optParryHunter;
extern bool g_optParryJockey;
extern bool g_optParryLevel;
extern bool g_optParryRock;
extern bool g_optParryTongue;
extern bool g_optParryBoomer;
extern bool g_optParryWitch;
extern bool g_optParrySkeet;
extern bool g_optParryMeleeSkeet;
extern bool g_optLadderStep;
extern bool g_optJockeyLeap;
extern bool g_optGunReverb;
extern bool g_optPauseSampling;
extern bool g_optClientDspLock;
extern int g_parryFlashDurationTenths;
extern int g_offFlags;
extern int g_offZombieClass;
extern int g_offTeam;
extern int g_offLifeState;
extern int g_offAbsVelocity;
extern int g_offCustomAbility;

// Loose parry cues are scanned under the game directory (def in client_runtime).
extern char g_gameL4d2Dir[];
