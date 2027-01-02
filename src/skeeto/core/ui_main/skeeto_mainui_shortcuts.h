#pragma once

struct MainUiShortcutState {
	bool fixed = true;
	bool seedHotkeys = true;
	int nativeKey = 0;
	int homeKey = 0;
	int editorKey = 0;
	int capture = -1;
};

extern MainUiShortcutState g_mainUiShortcuts;

void MainUiShortcutRequest(int which);
bool MainUiRefreshBindings();
void MainUiToggleFixedShortcuts();
const wchar_t* MainUiKeyLabel(int key);
void MainUiStartKeyCapture(int which, bool& inputSeed, int& pressed);
bool MainUiCaptureInput(bool& inputSeed, unsigned& textRevision);
