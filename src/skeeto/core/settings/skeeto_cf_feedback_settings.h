#pragma once

extern int g_cfFeedbackMode;   // 0 off, 1 bio, 2 challenge
extern int g_cfFeedbackScope;  // 0 all, 1 common, 2 special
extern bool g_cfDefense;       // Independent of the selected mode.

struct CfFeedbackLayout {
	int bioStarSize = 100, bioFlightSpeed = 100;
	int challengeStarSize = 100, challengeFlightSpeed = 100;
	int sideSize = 100, sideX = 97, sideY = 38;
	int energySize = 180, energyX = 29, energyY = 100;
	int badgeSize = 100, badgeX = 50, badgeY = 80;
};
using CfLayoutField = int CfFeedbackLayout::*;
extern const CfFeedbackLayout& g_cfLayout;

void CfFeedbackAdjustLayout(CfLayoutField field, int steps);
void CfFeedbackResetLayout();
