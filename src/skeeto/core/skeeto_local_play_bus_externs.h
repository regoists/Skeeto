#pragma once

#include "skeeto_listen_local_settings.h"
#include "skeeto_client_visual_settings.h"
#include "skeeto_host.h"
#include "skeeto_menu_pages.h"
#include "skeeto_proxy_bridge.h"
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern HWND g_gameHwnd;
extern int g_offTeam;
extern int g_offMaxHealth;
extern int g_offSurvivorCharacter;
extern int g_offHealth;
extern int g_offZombieClass;
extern int g_offOriginCommon;
extern int g_localUserId;
extern std::atomic_bool g_listenHost;
extern bool g_optLocalCharChange;
extern bool g_optClientBotNames;
extern bool g_optKillFx;
extern int g_menuPage;
extern int g_menuSub;
extern bool g_menuVisible;
extern wchar_t g_hpTipLine[160];
extern DWORD g_hpTipUntil;
extern const BotNameDef kBotNameDefs[];
extern wchar_t g_clientBotNames[kBotNameCount][kBotNameMaxUnits + 1];
extern char g_clientBotNamesUtf8[kBotNameCount][96];
extern wchar_t g_botNameMenuStatus[128];
extern bool g_settingsDirty;
extern DWORD g_settingsSaveAt;

bool VtProtectWrite(void** slot, void* neu, void** prevOut);
void MenuReturnReset();