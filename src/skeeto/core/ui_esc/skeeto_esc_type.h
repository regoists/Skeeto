#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include "settings/skeeto_escmenu_settings.h"

namespace skesc {
struct Layout;
const wchar_t* ThemeLabel(int theme);

// The preview canvas and editor chrome use different scale factors.
struct Typography {
    // Editor captions occupy 0..102. Per-item slots follow all theme tabs.
    static constexpr int firstTheme=103, firstItem=firstTheme+kEscUiThemeCount;
    unsigned long fonts[3]{};
    int sizes[3]{};
    bool Ensure(const Layout&,float canvas,float scale,bool& dirty);
    void Mission(int item,int x,int y,int w,int h,COLORREF ink,const wchar_t* title,const wchar_t* code) const;
    void Caption(int slot,int x,int y,int width,COLORREF ink,const wchar_t* text,int index=2) const;
private:
    bool tried[3]{},valid[3]{};
    int epoch=0;
};
}
