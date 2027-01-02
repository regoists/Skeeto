#pragma once

// Inputs queue requests. Plugin menu callbacks run only from the Paint pump.
bool PluginMenuRefresh();
void PluginMenuPaintPump(int mode);
