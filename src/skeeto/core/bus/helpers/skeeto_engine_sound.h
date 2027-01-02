#pragma once

extern void* g_engineSound; // IEngineSoundClient003

enum class SfxEmitBus : unsigned { KillFeedback = 0, ClientUx = 1, InterruptFeedback };

bool EngLocalSfxAvailable();
bool EngEmitLocalSfxBus(const char* sample, float vol, SfxEmitBus bus, int pitch = 100);
bool EngEmitLocalSfx(const char* sample, float vol);
int EngEmitLocalSpatialVoice(int entIndex, const char* sample, const float origin[3]);
