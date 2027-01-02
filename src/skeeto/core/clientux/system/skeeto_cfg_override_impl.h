#pragma once

// Shared by the settings loader, menu and console commands. Capacities include the NUL.
constexpr int kCfgOvIdMax = 48;
constexpr int kCfgOvMaxPresets = 16;
constexpr int kCfgOvMaxLines = 64;
constexpr int kCfgOvLineMax = 240;

extern bool g_optCfgOverride;
extern bool g_optCfgOverrideRestore;
extern char g_cfgOverridePreset[kCfgOvIdMax];
extern bool g_cfgOvNeedScan;
extern bool g_cfgOvLoaded;
extern char g_cfgOvPresets[kCfgOvMaxPresets][kCfgOvIdMax];
extern int g_cfgOvPresetCount;
extern int g_cfgOvPresetIdx;
extern char g_cfgOvLines[kCfgOvMaxLines][kCfgOvLineMax];
extern int g_cfgOvLineCount;
extern int g_cfgOvTouchedCount;

void CfgOvScanPresets();
bool CfgOvLoadCurrent();
void CfgOvLoadPreviewIfNeeded();
void CfgOvApply(bool chapterEdge);
bool CfgOvCycle(int delta);
bool CfgOvSetById(const char* id);
void CfgOvToggleRestore();
void CfgOvRestoreTouched();
