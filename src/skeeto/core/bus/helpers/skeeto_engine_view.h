#pragma once

void EngGetViewAngles(float* pitchYawRoll);
void EngSetViewAngles(const float* pitchYawRoll);
void AngleVectors(float pitch, float yaw, float* forward);
bool LocalEyePos(float* outEye, void** outViewer = nullptr);
bool LocalPlayWorldToScreen(const float* world, float* outSx, float* outSy, int sw, int sh);
