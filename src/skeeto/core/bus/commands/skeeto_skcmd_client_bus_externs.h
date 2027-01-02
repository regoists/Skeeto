#pragma once
#include <Windows.h>
#include <cstdint>

extern bool g_optLocalBug;
extern bool g_optClientAcidOutline;
extern bool g_optCampaignTankPropOutline;
extern bool g_optCampaignTankBodyOutline;
extern bool g_optCampaignWitchOutline;
extern bool g_optLaserSightOutline;
extern bool g_optInteractScan;
extern bool g_interactScanArm;
extern bool g_optLocalCharChange;

void ClientUxAcidOutlineClear();
void LocalPlaySetCharChangeEnabled(bool on, const char* reason);
int LocalPlayCharacterFromToken(const char* token);
void LocalPlayQueueCharacter(int character);
