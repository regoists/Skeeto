#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "menu/shell/skeeto_menu_row.h"

// Scoped to one numbered-menu Paint. Page owners still supply the complete
// localized row, the command number and the actual enabled/selected state.
namespace skmenuart { struct Theme; }
struct MenuChrome {
    const skmenuart::Theme* style=nullptr;
    int id=-1;
    int inset=0;
    unsigned elapsed=0;
    unsigned selectionElapsed=0;
    int panelAlpha=255;
    COLORREF text,title,muted,adjust;
    unsigned long smallFont=0;
    int smallPx=0;
    bool Frame(COLORREF bg,int alpha,int page,int sub);
    void Heading(const wchar_t* label,bool brand,COLORREF ink) const;
    void SearchField(unsigned ticket, int y, int lineHeight, int length) const;
    void Home(int y,int key,int target,const wchar_t* label,COLORREF ink,int height) const;
    bool Row(int& x,int y,int key,const wchar_t* label,MenuRowStyle row,bool inlineValue,COLORREF swatch) const;
    void Footer(int page,int sub,int pages) const;
};
