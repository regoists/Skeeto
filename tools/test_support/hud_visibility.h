#pragma once
#include "settings/skeeto_hud_visibility.h"

// Single-program HUD fixtures drive the same read-only views as Paint and events.
inline HudVisibility testHudVisibility;
inline WorldHudDisplay testWorldDisplay;
inline const HudVisibility& g_hudVisibility = testHudVisibility;
inline const WorldHudDisplay& g_worldDisplay = testWorldDisplay;
