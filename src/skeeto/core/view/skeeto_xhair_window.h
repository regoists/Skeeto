#pragma once

#include <Windows.h>

struct XhairDrawing;

// Paint observes the HWND and owns the focus-parking decision.
HWND XhairWindowHandle();
bool XhairWindowParked();
void XhairWindowSetParked(bool parked);
void XhairLogFocus(const char* why);

// All native window operations run on the shared overlay UI thread.
void XhairEnsureWindow(int win);
bool XhairWindowPresent(int win, POINT screenPosition, const XhairDrawing& drawing, bool force);
void XhairWindowShow();
void XhairUiHide();
void XhairUiDestroyWindow(const char* why);
void XhairWindowFinish();
void XhairWindowResetAfterJoin();
