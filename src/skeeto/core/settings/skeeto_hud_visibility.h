#pragma once

// The two visibility switches leave child settings and the vanilla HUD intact.
// Diagnostic pause also suppresses gameplay sampling. Paint owns edge cleanup.
extern bool g_optHideAllCustomHud;
extern bool g_optHideAllWorldHud;
extern bool g_optPauseSampling;
