#pragma once

// Private to the CFG runtime and its settings registration. Disk loading
// changes the selection without executing a preset or saving settings.
struct CfgOverrideStatus;
extern CfgOverrideStatus g_cfgOvStatus;
void CfgOvLoadPresetSetting(const char* value);
void CfgOvResetForSettings();
