#pragma once
#include "menu/shell/skeeto_menu_return.h"
#include <cstddef>

constexpr int kMenuDiscoveryPerPage = 5;

void MenuDiscoveryCopyQuery(wchar_t* out, size_t cap);
int MenuDiscoveryPageCount();
bool MenuDiscoveryRequest(bool newSearch);
void MenuDiscoveryRestore(const MenuReturnFrame& frame);
void MenuDiscoveryCancelInput();
void MenuDiscoveryPump();
void MenuDiscoveryKey(int digit);
const wchar_t* MenuDiscoveryHeading(const wchar_t* original);

struct MenuPagePaint;
void MenuDiscoveryPaint(MenuPagePaint& ui);
