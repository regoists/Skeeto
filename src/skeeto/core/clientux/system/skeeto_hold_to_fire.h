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

void HoldSemiEnableFromCommand(bool enabled);
void ClientUxHoldSemiPump();
void HoldSemiRequestStop();
void HoldSemiReleaseOwnedInput();
DWORD HoldSemiCycleBaseMs();
DWORD HoldSemiReleaseMs();
DWORD HoldSemiCycleSpanMs();

const wchar_t* HoldSemiStatusText();
unsigned HoldSemiClickCount();
unsigned HoldSemiClickFailCount();
