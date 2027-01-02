#pragma once

#include <Windows.h>

extern volatile LONG g_fireCalls;
extern void* g_events;

void GameEventsHandle(void* ev);

void GameEventsEnsureListeners();
void GameEventsSyncListenDamage();
bool GameEventsListening();
