#pragma once
// FreeCam and first-person body lifecycle and engine entry points.
#include "shared/skeeto_bootstrap_common.h"

extern bool g_optFreeCam;
extern bool g_optFreeCamHideVm;
extern int g_freeCamSpeed;
extern bool g_freeCamFlying;

extern wchar_t g_fpbPath[SKT_PATH_CAP];

// Returns whether the preference changed. Every disable stops the current session.
bool FreeCamChangeEnabled(bool enabled);
void FreeCamEndSession();
void FreeCamToggleFlying();
const wchar_t* FreeCamStateText();
bool FreeCamSceneReady();
void FreeCamApplyCreateMove(void* command);
void FreeCamPaintPump();
bool ClientModeMoveWanted();

bool SamplePlayingCamera(const void* ent, bool& third, bool& shoulder);
void FpbPaintPump();
void FpbEndSession();
bool FpbLoadProfiles();
void SkCmd_FreeCam(int* cmd);
