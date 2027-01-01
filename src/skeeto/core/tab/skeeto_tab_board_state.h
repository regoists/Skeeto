#pragma once

#include "panels/skeeto_panel_draw.h"

struct TabBoardDisplaySettings {
	int scale;
	bool resolutionScale;
	bool showSpecialStatus;
	int maxRows;
	PanelStyle style;
	bool showPrimary = true;
	bool showSecondary = true;
};

TabBoardDisplaySettings& TabBoardDisplay();
const PanelStyle& TabBoardDefaultStyle();

// The event and Paint callers resolve player identity before updating the ledger.
void TabBoardRecordKill(int creditedUserId, int kind);
void TabBoardUndoCommonKill(int creditedUserId);
void TabBoardKillsFor(int userId, int* common, int* special, int* survivors);
void TabBoardSampleCheckpointKills(int userId, int common, int special,
	int idleBot = 0, int botCommon = 0, int botSpecial = 0);
void TabBoardIdleSpecialKill(int owner, int bot);
void TabBoardResetCheckpointKills(bool subtractBase);
void TabBoardKillsClear();
