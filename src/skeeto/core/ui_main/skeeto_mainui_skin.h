#pragma once
#include <Windows.h>

struct MainUiLayoutSlot;
namespace skmain {
struct Box { int x,y,w,h; };
struct Label { int x,width; COLORREF ink; };
bool BeginPreview(int theme,float scale);
bool Begin(int theme,float scale,int screenW,int screenH,bool motion,int focus,int panel,int flyout);
bool Active();
COLORREF Accent();
bool Masthead(Box box,int alpha);
void Banner(Box box);
void Panel(Box box);
void Cursor(int x,int y);
void Swatch(Box box,COLORREF color);
void Slider(int x,int y,int w,int filled,bool active);
Label Button(const MainUiLayoutSlot& slot,Box box,COLORREF color,bool hot,bool pressed,bool enabled,bool arrow,
             bool plain=false);
}
