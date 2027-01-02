#pragma once
#include "platform/skeeto_plugins.h"
#include <cmath>

extern unsigned g_pluginMenuSlot;
extern int g_pluginMenuSelection;

bool PluginHubMenuAdjust(int direction);
bool PluginHubMenuKey(int digit);

const wchar_t* PluginStateText(skplugins::State state);
const wchar_t* PluginMenuName(const skplugins::Plugin& plugin);
bool PluginMenuSnapshotReady();
int PluginMenuPageCount(int page);
void PluginMenuValue(const skplugins::Item& row, wchar_t (&out)[160]);

struct MenuPagePaint;
void PluginHubMenuPaint(MenuPagePaint& ui);
