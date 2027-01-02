#pragma once

// The page being edited previews even when disabled. An enabled peer on
// another layout page uses demo content when its live buffer is empty.
bool HudMenuPage(int page);
bool HudWantsDraw(bool enabled, int page);
bool HudLayoutPeer(bool enabled, int page);
bool HudLayoutSubPage();
bool HudMenuCustomPaintPage();
