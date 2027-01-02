#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

struct WorldNoticeState {
	int ent = 0;
	DWORD born = 0;
	DWORD until = 0;
};

void* WorldNoticeSurvivorPawn(int ent);
bool WorldNoticeSurvivorEnt(int ent);
int WorldNoticeEventPlayer(void* ev, const char* key, const char* fallbackKey = nullptr);
