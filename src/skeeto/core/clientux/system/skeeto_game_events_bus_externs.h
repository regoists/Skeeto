#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "clientux/system/skeeto_game_events_shared.h"
#include "ui_main/skeeto_mainui_services.h"
#include <Windows.h>
#include <atomic>

extern volatile LONG g_fireCalls;

void TankSpawnNoticeClear();

extern void* g_events;

using AddListenerFn = bool(__thiscall*)(void*, void*, const char*, bool);
using RemoveListenerFn = void(__thiscall*)(void*, void*);
