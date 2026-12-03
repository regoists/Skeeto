#pragma once

constexpr int kCfgOverridePresetMax = 48;

extern bool g_optCfgOverride;
extern bool g_optCfgOverrideRestore;
extern char g_cfgOverridePreset[kCfgOverridePresetMax];
extern bool g_cfgOvNeedScan;
extern bool g_cfgOvLoaded;