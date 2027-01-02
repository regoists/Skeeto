#pragma once

void EngGetViewAngles(float* pitchYawRoll);
void EngSetViewAngles(const float* pitchYawRoll);
void AngleVectors(float pitch, float yaw, float* forward);
bool LocalEyePos(float* outEye, void** outViewer = nullptr);
// Optional clip-space W is published for points in front of the eye, even
// outside the screen margin. Early failure leaves all output arguments alone.
bool EngWorldToScreen(const float* world, float* outSx, float* outSy,
	int sw, int sh, float* depth = nullptr);
