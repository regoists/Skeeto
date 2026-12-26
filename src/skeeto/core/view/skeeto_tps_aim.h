#pragma once
// Third-person shoulder aim correction — true TU API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>
#include <cstdint>

extern bool g_optClientTpsAim;

// Paint publishes the active primary input table only after CreateMove is bound.
enum class ClientModeState { Waiting, Ready, Unsupported, Conflict };
struct ClientModeInput {
	ClientModeState state = ClientModeState::Waiting;
	void** table = nullptr;
	bool viewSupported = false;
	bool vmSupported = false;
};
ClientModeInput CurrentClientModeInput();
bool TpsAimIsPrimaryMode(void* self);
void TpsAimPaintPump();
void SurfDrawTpsAimCenter();
void SurfDrawThirdPersonAimMarker();
const wchar_t* TpsAimStateText();
bool XhairThirdPersonActive();
bool TpsAimCenterOverlayActive();

bool TpsAimAacEnabled();
void TpsAimSetEnabled(bool on);
void TpsAimSetAac(bool on);
bool TpsAimToggleEnabled();
bool TpsAimToggleAac();

bool TpsAimMenuKey(int digit);
void TpsAimRequestReset();
void TpsAimOnPlayerLifecycle(int userid);
void SkCmd_TpsAim(int* cmd);
