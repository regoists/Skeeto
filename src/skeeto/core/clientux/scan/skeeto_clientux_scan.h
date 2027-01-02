#pragma once

#include <cstdint>
#include "settings/skeeto_scan_outline_settings.h"

struct ClientClass;
struct CampaignOutlineSlot {
	int handle = 0;
	int kind = 0;
	int before[4]{};
	int written[4]{};
};

void CampaignOutlineOnRoundStart();
void CampaignOutlinePump();
extern bool g_campaignOutlineRejected;

// Commands request a pulse. Disabling schedules release on the next Paint,
// even if the option is enabled again before that Paint.
void InteractScanRequest();
void InteractScanToggle();
void InteractScanPump();
void SupplyScanRequest();
void SupplyScanToggle();
void SupplyScanHudToggle();
void SupplyScanPump();

struct SupplyScanSummary {
	bool live = false;
	int kinds = 0;
	uint16_t count[kSupplyScanKindCount]{};
};
extern const SupplyScanSummary& g_supplyScanHud;

bool CampaignOutlineResolve();
bool CampaignOutlineAcquire(CampaignOutlineSlot& slot, void* entity, int handle, int kind, int color, int range);
void CampaignOutlineRestore(CampaignOutlineSlot& slot);
int CampaignOutlineHandle(void* entity);
void CampaignOutlineWriteColor(void* entity, int color);
void CampaignOutlineInvokeSetGlowType(void* glowEntity, int type);
int CampaignOutlineGlowOffset();
int CampaignOutlineGlowTypeOffset();
ClientClass* CampaignOutlineCarClass();

void CampaignOutlineForgetSlot(CampaignOutlineSlot& slot);