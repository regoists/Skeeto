#pragma once

// Both callbacks borrow engine events only until the listener returns.
// A paired tank_killed notification shares the elimination credit window.
void DispatchPlayerDeath(void* ev);
void DispatchTankKill(void* ev);
