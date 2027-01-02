#pragma once
// Numbered-menu viewport, panel bounds, font metrics and content measurement.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

constexpr int kMenuDesignW = 600;
constexpr int kMenuDesignH = 720; // scale reference only (not always the drawn height)
constexpr int kMenuMargin = 12;

extern float g_menuScale;
extern int g_menuOx;
extern int g_menuOy; // Outer panel. MenuSy(0) includes the optional header inset.
extern int g_menuFrameDesignH;
extern int g_menuClientCw;
extern int g_menuClientCh;
extern int g_menuContentBottom;
extern int g_menuW;
extern int g_menuH;
extern bool g_menuLayoutDry;

void MenuUpdateScale();
void MenuShellInvalidateFont();
void MenuShellEnsureFont(int tall);
unsigned long MenuOutlineTipFont();
int SurfWrapDesign(int designY, COLORREF rgb, const wchar_t* text, int afterPad = 6);
int UiBgA();
int MenuSx(int x);
int MenuSy(int y);
int MenuDesignLineH();
int MenuHintGap();
int MenuFooterReserve();
int MenuFrameDesignW();
void MenuNoteBottom(int designY);
void MenuNoteTextDesign(int designX, const wchar_t* text);
int MenuTextDesignW(const wchar_t* text);
void MenuNotePanelSize(int designW, int designH);
void MenuBeginMeasurement();
void MenuReflowContent();
void MenuCommitContentLayout();
int MenuReserveHeader(int maxPixels);
void MenuPlacePanelXY();
bool MenuMovePanelBy(int dx, int dy);