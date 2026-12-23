#pragma once
// Options / offsets owned by client_runtime; consumed by no_corpse TU.
#include <Windows.h>
#include <atomic>
#include "settings/skeeto_listen_local_settings.h"

extern bool g_optClientNoCorpseSi;
extern bool g_optClientNoCorpseCi;
extern bool g_optClientCorpseDissolve;
extern bool g_optClientCorpseDissolveCi;
extern int g_dissCiHurtN;
extern DWORD g_dissRagCleanNextAt;
extern bool g_optClientDissolveRagClean;
extern int g_optClientDissolveMs;
extern int g_optClientDissolveType;
extern std::atomic<bool> g_paintLoading;
extern int g_offEffects;
extern int g_offRenderMode;
extern int g_offClrRender;
extern int g_offHealthCommon;
extern int g_offLifeStateCommon;
extern int g_offOriginCommon;
