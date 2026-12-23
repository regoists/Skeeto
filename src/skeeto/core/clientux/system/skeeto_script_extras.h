#pragma once
// SkeetoScript extras — true TU API (defs in skeeto_script_extras.cpp).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ScriptExtrasSettingsResetDefaults();
bool ScriptExtrasActive();
void ScriptExtrasPaint();
void ScriptExtrasParrySlowPump();
void ScriptExtrasClearParry();
void ScriptExtrasOnLocalKill(const char* vn, bool melee, bool airborne,
	bool chargerLevel, bool hunterOrJockey);
void ScriptExtrasOnTongueCut();
void ScriptExtrasOnShove(void* ev);
void ScriptExtrasOnWitch(bool localKiller);
void ScriptExtrasOnLocalRockSkeet();
void ScriptExtrasOnLocalShot();
bool ScriptExtrasLocalOnLadder();

// Parry cue catalog: scanned on the menu key and once before the first random play.
void ParrySoundRefreshList();
void ParrySoundCycle();
const char* ParrySoundSample();
const char* ParrySoundDisplayName();
bool ParrySoundHasSelection();
bool ParrySoundListEmpty();
