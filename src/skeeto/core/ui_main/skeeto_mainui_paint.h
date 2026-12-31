#pragma once

#include <Windows.h>

void MainUiBeforePaint(int mode);
void MainUiPrepareLayer();
void MainUiPaintUnderlay();
void MainUiPaintStartup(int mode);
void MainUiAfterPaint(int mode);

// Paint only. Stage must be a fixed internal label, never command text.
void MainUiTraceAction(const char* stage, int action, int hit = -1, int mouse = -1);
void MainUiGate(const char* reason);
bool MainUiHomeMatches();
bool MainUiEnsureFonts();