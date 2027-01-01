#pragma once

struct DirectorHudBounds;
namespace hud_suite {
// Draw one frame with the suite, atlas and local player chosen by HudSuitesBegin.
void PaintFrame(DirectorHudBounds* bounds);
}
