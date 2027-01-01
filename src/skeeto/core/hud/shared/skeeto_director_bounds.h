#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// Screen pixels for one Paint only. Keep separate rows separate: a suite
// can place its threat counts and director on opposite sides of the screen.
struct DirectorHudBounds {
	RECT threats{}, director{}, pressure{}, phase{}, local{};
	// Adjacent headers should not become the landing spot for a displaced HUD.
	RECT mission{}, kills{};
};
