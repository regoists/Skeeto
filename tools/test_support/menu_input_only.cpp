// Link page owners into input-only fixtures. A key or adjustment must never draw.
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/skeeto_ui_text.h"

#include <cstdlib>

const wchar_t* const g_uiEnglishText[kUiTextCapacity]{};
int MenuDesignLineH() { std::abort(); }
int MenuHintGap() { std::abort(); }
int SurfWrapDesign(int, COLORREF, const wchar_t*, int) { std::abort(); }
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t*, COLORREF) const { std::abort(); }
void MenuPagePaint::Rule() const { std::abort(); }
void MenuPagePaint::Footer() { std::abort(); }
void MenuPagePaint::PageNav(int) { std::abort(); }
