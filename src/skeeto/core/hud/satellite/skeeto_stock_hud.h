#pragma once

#include "platform/skeeto_vgui_panel.h"
#include <cstdio>

struct StockHudOptions {
	bool master;
	bool team;
	bool weapon;
	bool pickup;
	bool progress;
	bool tips;
	bool script;
};

enum class HudHidePart { Team, Weapon, Pickup, Progress, Tips, Core };

const StockHudOptions& HudHideOptions();
void HudHideSettingsLoadBegin();
void HudHideFinishSettings();

void HudHideToggle(HudHidePart part);
bool HudHideSetScriptHidden(bool hidden);
struct SuiteInteraction;
void HudHideTick(SuiteInteraction& interaction);
void HudHideInvalidate();
void StockDamageRecordResetSearch();
void StockDamageRecordApply(bool hide);
bool StockHudSteamAvatarBeforePaint(bool gamePanels);
void StockHudSteamAvatarAfterPaint();

struct StockHudDiagnostics {
	int team, weapon, pickup, script, progress, tips;
	unsigned searches, faults;
	HudVguiBagDiagnostics bags;
};
StockHudDiagnostics HudHideDiagnostics();
