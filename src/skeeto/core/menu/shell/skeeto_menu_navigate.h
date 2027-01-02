#pragma once

extern int g_menuPage;
extern int g_menuSub;
// The single menu transition: page, subpage, choice focus, radar selection and search anchor.
// Every navigation goes through it; nothing else assigns g_menuPage or g_menuSub.
inline constexpr int kMenuAnchorKeep = -2;
// An anchor of -1 clears the search highlight.
void MenuNavigate(int page, int sub = 0, int anchor = kMenuAnchorKeep);
void MenuClearChoice();
