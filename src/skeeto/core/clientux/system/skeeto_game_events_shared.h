#pragma once

#include <Windows.h>

struct GameEventsCiKillUndo {
	int uid = 0;
	bool elimCi = false;
	bool elimHsPool = false;
	bool elimHs = false;
	bool tabCi = false;
	bool valid = false;
};

constexpr int kGameEventsBcEvent = 2; // matches kBcEvent in skeeto_client_runtime.cpp