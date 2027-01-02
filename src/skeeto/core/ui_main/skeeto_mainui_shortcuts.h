#pragma once

struct MainUiShortcutState {
	bool fixed = true;
	int nativeKey = 0;
	int homeKey = 0;
	int editorKey = 0;
	int capture = -1;
};

// Read only during Paint and command processing. Key history stays private.
extern const MainUiShortcutState& g_mainUiShortcuts;

struct MainUiShortcutKeys {
	bool native, home, editor;
};
enum class MainUiCaptureResult { Inactive, Listening, Cancelled, Changed };

void MainUiShortcutRequest(int which);
void MainUiApplyShortcutProfile(bool startup, bool fixed);
bool MainUiRefreshBindings();
MainUiShortcutKeys MainUiShortcutPresses(MainUiShortcutKeys down, bool paused);
void MainUiToggleFixedShortcuts();
const wchar_t* MainUiKeyLabel(int key);
bool MainUiStartKeyCapture(int which);
void MainUiCancelKeyCapture(bool reseed = false);
MainUiCaptureResult MainUiCaptureInput(bool reseed);
