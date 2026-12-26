#pragma once

// Numbered-menu input and Paint/worker tick. Drawing stays on ISurface.
void MenuPollPaintKeys();
void MenuTick();
void MenuCancelHudHold();
void MenuProcessKey(int digit);
void MenuForceClose();
void MenuToggle();
void MenuOpenPage(int target);
