#include "killfeed/skeeto_killfeed_mod.h"

// Kill feed settings state. Parsing and persistence stay in the settings modules.
bool g_optKillFeed = false; // kill list HUD; event ingest only
int g_optKillFeedStyle = 0; // 0 classic glass / 1 CS2 comic
bool g_killFeedAbs = false;
int g_killFeedAlign = 2;
int g_killFeedOffX = 0;
int g_killFeedOffY = 0;
int g_killFeedScale = 100;
int g_killFeedSiLang = 2; // 0=English, 1=Chinese, 2=follow UI.
int g_killFeedSide = 0; // 0 right, 1 left. Default matches the current right edge.
int g_killFeedIconStyle = 2; // 0=clear silhouette, 1=game/mod HUD icons, 2=game/mod mirrored (default; matches pre-3-way look)
bool g_killFeedIconModeLoaded = false; // INI had killfeed_icon_mode: ignore legacy killfeed_icon_style
