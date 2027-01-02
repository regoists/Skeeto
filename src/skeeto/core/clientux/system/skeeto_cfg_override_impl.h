#pragma once

// Shared by the settings loader, menu and console commands. Capacities include the NUL.
constexpr int kCfgOvIdMax = 48;
constexpr int kCfgOvMaxPresets = 16;
constexpr int kCfgOvMaxLines = 64;
constexpr int kCfgOvLineMax = 240;

struct CfgOverrideStatus {
	bool enabled = false;
	bool restore = false;
	char preset[kCfgOvIdMax]{};
	int presetIndex = -1; // resolved on scan, never persisted
};

struct CfgOverridePresets {
	char ids[kCfgOvMaxPresets][kCfgOvIdMax]{};
	int count = 0;
	char lines[kCfgOvMaxLines][kCfgOvLineMax]{};
	int lineCount = 0;
};

// Borrowed on the game thread. Neither reading status nor painting another
// page scans the directory or opens a file.
extern const CfgOverrideStatus& g_cfgOverride;
extern const CfgOverridePresets& g_cfgPresets;

enum class CfgOvRescan { PreviewOnly, ApplyIfEnabled };

void CfgOvScanIfNeeded();
void CfgOvLoadPreviewIfNeeded();
void CfgOvRescanPresets(CfgOvRescan mode);
void CfgOvSetEnabled(bool enabled);
void CfgOvToggleRestore();
void CfgOvOnChapterStart();
// False means no matching selection. A selected file may still be missing
// on disk or execution may be suppressed by the feature gate.
bool CfgOvApplyNow();
bool CfgOvCycle(int delta);
bool CfgOvSetById(const char* id);
