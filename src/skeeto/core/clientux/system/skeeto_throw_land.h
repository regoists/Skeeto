#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>

enum : int {
	kThrowStyleClassic = 0,
	kThrowStyleBeam = 1,
	kThrowStyleHelix = 2,
	kThrowStyleTunnel = 3,
	kThrowStyleCount = 4
};

struct ThrowLandSettings {
	bool enabled = false;
	bool onAttack = true;
	int style = kThrowStyleBeam;
	int hz = 0; // Adaptive refresh for moving and stationary throws.
};
extern const ThrowLandSettings& g_throwLand;
void ThrowLandToggleEnabled();
void ThrowLandToggleShowMode();
void ThrowLandCycleStyle(int dir);
void ThrowLandCycleRefreshHz(int dir);

struct ThrowPredictDiag {
	std::atomic_uint simulations{0}, lastTraces{0}, maxTraces{0}, lastCandidates{0};
	std::atomic_uint limited{0}, probeMaxUs{0};
};
extern const ThrowPredictDiag& g_throwLandDiagnostics;
void ThrowLandBeginProbe();

void ThrowLandOnWorldEnter(DWORD now);
void ClientUxPaintThrowLand(bool worldHudVisible);
// Paint-only weapon classification shared with throw notifications.
int ClientUxLocalThrowableKind(void** localPawn, int* weaponHandle);
