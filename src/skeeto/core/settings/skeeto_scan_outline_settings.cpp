#include "settings/skeeto_scan_outline_settings.h"

#include "clientux/scan/skeeto_acid_outline.h"
#include "clientux/scan/skeeto_alarm_car_glow.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

bool g_optCampaignTankPropOutline = false;
bool g_optCampaignWitchOutline = false;
bool g_optCampaignTankBodyOutline = false;
bool g_optLaserSightOutline = false;
bool g_optInteractScan = false;
int g_interactScanRadius = 2000;
int g_interactScanHoldSec = 6;
int g_interactScanColor = 3;
unsigned g_interactScanCat = kInteractScanCatDefault;
int g_campaignTankBodyColor = 5;
int g_campaignTankPropColor = 4;
int g_campaignWitchColor = 7;
int g_campaignOutlineRange = 1500;
bool g_optAlarmCarGlow = false;
int g_optAlarmCarGlowRange = 2000;
int g_optAlarmCarGlowColor = 4;

bool g_optSupplyScan = false;
bool g_optSupplyScanSound = true;
bool g_optSupplyScanFx = true;
bool g_optSupplyScanHud = true;
bool g_supplyScanHudAbs = false;
int g_supplyScanHudAlign = 1;
int g_supplyScanHudOffX = 28;
int g_supplyScanHudOffY = 88;
int g_supplyScanHudFont = 16;
int g_supplyScanHudScale = 100;
int g_supplyScanRadius = 1600;
int g_supplyScanHoldSec = 5;
int g_supplyScanSlotLimit = 192;
unsigned long long g_supplyScanFilter = (1ull << kSupplyScanKindCount) - 1ull;
unsigned g_supplyScanCatGate = 0x1Fu;
int g_supplyScanColor[4] = { 0, 2, 3, 4 };

void ScanOutlineSettingsResetDefaults() {
	g_interactScanCat = kInteractScanCatDefault;
	g_optAlarmCarGlow = false;
	g_optAlarmCarGlowRange = 2000;
	g_optAlarmCarGlowColor = 4;
	AlarmCarGlowClear(false);
}

static void InteractScanCatSave(SkeetoSettingsSnapshot& out) {
	out.Print("interact_scan_cat=%u\n", g_interactScanCat & kInteractScanCatAll);
}

static void SupplyScanMaskSave(SkeetoSettingsSnapshot& out) {
	out.Print("supply_scan_kinds=%llx\nsupply_scan_cat=%u\n", g_supplyScanFilter, g_supplyScanCatGate & 0x1Fu);
}

static void SupplyScanColorSave(SkeetoSettingsSnapshot& out) {
	out.Print("supply_scan_color=%d,%d,%d,%d\n",
		g_supplyScanColor[0], g_supplyScanColor[1], g_supplyScanColor[2], g_supplyScanColor[3]);
}

// Bit masks and the colour list keep their own parsers.
static void ScanOutlineCustomLoad(const char* key, const char* value) {
	if (!_stricmp(key, "interact_scan_cat")) {
		if (sscanf(value, "%u", &g_interactScanCat) == 1) g_interactScanCat &= kInteractScanCatAll;
	} else if (!_stricmp(key, "supply_scan_kinds"))
		g_supplyScanFilter = _strtoui64(value, nullptr, 16) & ((1ull << kSupplyScanKindCount) - 1ull);
	else if (!_stricmp(key, "supply_scan_cat")) {
		if (sscanf(value, "%u", &g_supplyScanCatGate) == 1) g_supplyScanCatGate &= 0x1Fu;
	} else if (!_stricmp(key, "supply_scan_color")
		&& sscanf(value, "%d,%d,%d,%d", &g_supplyScanColor[0], &g_supplyScanColor[1],
			&g_supplyScanColor[2], &g_supplyScanColor[3]) == 4) {
		for (int& color : g_supplyScanColor) color = AcidOutlineNormColor(color);
	}
}

static const SkeetoSettingsField kScanOutlineFields[] = {
	SkeetoField("campaign_tank_prop_outline", g_optCampaignTankPropOutline),
	SkeetoField("campaign_witch_outline", g_optCampaignWitchOutline),
	SkeetoField("campaign_tank_body_outline", g_optCampaignTankBodyOutline),
	SkeetoField("campaign_tank_body_outline_color", g_campaignTankBodyColor).Normalize([](int v) -> int { return AcidOutlineNormColor(v); }),
	SkeetoField("campaign_tank_prop_outline_color", g_campaignTankPropColor).Normalize([](int v) -> int { return AcidOutlineNormColor(v); }),
	SkeetoField("campaign_witch_outline_color", g_campaignWitchColor).Normalize([](int v) -> int { return AcidOutlineNormColor(v); }),
	SkeetoField("campaign_outline_range", g_campaignOutlineRange).Normalize([](int v) -> int { return v == 600 || v == 1000 || v == 2000 ? v : 1500; }),
	SkeetoField("laser_sight_outline", g_optLaserSightOutline),
	SkeetoField("interact_scan", g_optInteractScan),
	SkeetoField("interact_scan_radius", g_interactScanRadius).Clamp(400, 3200),
	SkeetoField("interact_scan_hold", g_interactScanHoldSec).Clamp(1, 15),
	SkeetoField("interact_scan_color", g_interactScanColor).Normalize([](int v) -> int { return AcidOutlineNormColor(v); }),
	SkeetoCustomLines(&InteractScanCatSave),
	SkeetoField("client_alarm_car_glow", g_optAlarmCarGlow),
	SkeetoField("client_alarm_car_glow_range", g_optAlarmCarGlowRange).Normalize([](int v) -> int { return (v == 1000 || v == 1500 || v == 2500 || v == 3000) ? v : 2000; }),
	SkeetoField("client_alarm_car_glow_color", g_optAlarmCarGlowColor).Normalize([](int v) -> int { return AcidOutlineNormColor(v); }),
	SkeetoField("supply_scan", g_optSupplyScan),
	SkeetoField("supply_scan_sound", g_optSupplyScanSound),
	SkeetoField("supply_scan_fx", g_optSupplyScanFx),
	SkeetoField("supply_scan_radius", g_supplyScanRadius).Clamp(400, 3200),
	SkeetoField("supply_scan_seconds", g_supplyScanHoldSec).Clamp(1, 15),
	SkeetoField("supply_scan_limit", g_supplyScanSlotLimit).Clamp(kSupplyScanSlotMin, kSupplyScanSlotMax),
	SkeetoCustomLines(&SupplyScanMaskSave),
	SkeetoField("supply_scan_hud", g_optSupplyScanHud),
	SkeetoField("supply_scan_hud_abs", g_supplyScanHudAbs),
	SkeetoField("supply_scan_hud_align", g_supplyScanHudAlign),
	SkeetoField("supply_scan_hud_offset_x", g_supplyScanHudOffX),
	SkeetoField("supply_scan_hud_offset_y", g_supplyScanHudOffY),
	SkeetoField("supply_scan_hud_font", g_supplyScanHudFont),
	SkeetoField("supply_scan_hud_scale", g_supplyScanHudScale),
	SkeetoCustomLines(&SupplyScanColorSave),
};

static void ScanOutlineClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	static const char* const keys[] = {
		"interact_scan_cat", "supply_scan_kinds", "supply_scan_cat", "supply_scan_color"
	};
	SkeetoSettingsVisitLiteral(ctx, visit, keys, 4);
}

struct ScanOutlineSettingsReg {
	ScanOutlineSettingsReg() {
		SkeetoSettingsRegisterFields("scan_outline", kScanOutlineFields, &ScanOutlineCustomLoad, &ScanOutlineSettingsResetDefaults, false, &ScanOutlineClaims);
	}
};
static ScanOutlineSettingsReg g_scanOutlineSettingsReg;
