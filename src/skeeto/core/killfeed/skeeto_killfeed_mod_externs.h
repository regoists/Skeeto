#pragma once
#include <Windows.h>
#include "killfeed/skeeto_killfeed_mod.h"

extern bool g_killFeedCs2ModIcons;

bool CvarWriteValue(const char* name, const char* value);
bool HudCustomHidden();
bool VictimWasAirborne(int ve, bool jockey);
bool VictimWasAirborne(int ve, bool jockey, bool useLocalHit);
