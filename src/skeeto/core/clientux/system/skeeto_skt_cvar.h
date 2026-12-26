#pragma once
#include <Windows.h>
#include <atomic>

constexpr int kSktCvarMax = 64;

void SktCvarEnsureLoaded();
void SktCvarClearPins();
void SktCvarWritePinJob();
int SktCvarMenuWrite(const char* name, float value);
void SkCmd_Cvar(int* cmd);

void SktCvarSuspendLive();
void SktCvarResumeLive();
void SktCvarReapplyOnMapEnter();
void SktCvarToggleRemember();

void MenuShellLanguagePublish();
void UiLanguagePump();
const char* SktCvarReadCString(void* var);
