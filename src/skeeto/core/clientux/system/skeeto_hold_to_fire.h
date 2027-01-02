#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>

struct HoldToFireSettings {
	bool enabled = false;
	bool aac = false;
	int rate = 2;
	bool reloadPump = false;
	bool reloadAuto = false;
	bool ReloadEnabled() const { return reloadPump || reloadAuto; }
};
extern const HoldToFireSettings& g_holdToFire;
extern const std::atomic_bool& g_holdSemiThreadAlive;

// Command saves are deferred. Interactive edits publish with the current menu action.
void HoldSemiEnableFromCommand(bool enabled);
void HoldToFireToggle(bool HoldToFireSettings::*option);
void HoldSemiCycleRate(int direction);

void ClientUxHoldSemiPump();
void HoldSemiRequestStop();
void HoldSemiReleaseOwnedInput();
DWORD HoldSemiCycleBaseMs();
DWORD HoldSemiReleaseMs();
DWORD HoldSemiCycleSpanMs();

const wchar_t* HoldSemiStatusText();
unsigned HoldSemiClickCount();
unsigned HoldSemiClickFailCount();
