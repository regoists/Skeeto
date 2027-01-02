#pragma once

bool SurvivorGlowWanted();
void SurvivorGlowTick(bool force = false);
bool SurvivorGlowUnhook();

// Interactive edits re-evaluate demand, restore released state and persist once.
void SurvivorGlowApplyColor(int character, int color);
void SurvivorGlowToggleAlways();
