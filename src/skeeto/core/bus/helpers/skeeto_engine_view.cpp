#include "bus/helpers/skeeto_engine_view.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/engine/skeeto_netvars.h"
#include <cmath>

static constexpr int kEngWorldToScreenMatrix = 37;

void EngGetViewAngles(float* pitchYawRoll) {
	if (!g_engine || !pitchYawRoll) return;
	using Fn = void(__thiscall*)(void*, float*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		s_fn = (Fn)VGet(g_engine, 19);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return;
		}
	}
	s_fn(g_engine, pitchYawRoll);
}
void EngSetViewAngles(const float* pitchYawRoll) {
	if (!g_engine || !pitchYawRoll) return;
	using Fn = void(__thiscall*)(void*, const float*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		s_fn = (Fn)VGet(g_engine, 20);
		if (!s_fn || !IsExec((void*)s_fn)) { s_fn = nullptr; return; }
	}
	s_fn(g_engine, pitchYawRoll);
}

bool LocalEyePos(float* outEye, void** outViewer) {
	if (!outEye || !g_entlist) return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	float origin[3], view[3]{0.f, 0.f, 62.f};
	if (!EntReadBlock(me, g_offOrigin, origin, sizeof(origin))) return false;
	if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000
		&& !EntReadBlock(me, g_offViewOffset, view, sizeof(view))) return false;
	// Publish only a complete sample. A failed field read already records its fault.
	for (int i = 0; i < 3; ++i) outEye[i] = origin[i] + view[i];
	if (outViewer) *outViewer = me;
	return true;
}

void AngleVectors(float pitch, float yaw, float* forward) {
	const float deg = 0.01745329251f;
	float p = pitch * deg, y = yaw * deg;
	float cp = cosf(p), sp = sinf(p), cy = cosf(y), sy = sinf(y);
	forward[0] = cp * cy;
	forward[1] = cp * sy;
	forward[2] = -sp;
}

bool EngWorldToScreen(const float* world, float* outSx, float* outSy, int sw, int sh, float* depth) {
	if (!g_engine || !world || !outSx || !outSy || sw < 8 || sh < 8) return false;
	using MatFn = const float*(__thiscall*)(void*);
	static MatFn s_getM = nullptr;
	if (!s_getM) {
		s_getM = (MatFn)VGet(g_engine, kEngWorldToScreenMatrix);
		if (!s_getM || !IsExec((void*)s_getM)) {
			s_getM = nullptr;
			return false;
		}
	}
	// Borrow the current matrix only for this projection.
	const float* m = s_getM(g_engine);
	if (!m) return false;
	const float x = world[0], y = world[1], z = world[2];
	const float w = m[12] * x + m[13] * y + m[14] * z + m[15];
	if (w < 0.001f) return false;
	if (depth) *depth = w;
	const float inv = 1.f / w;
	const float nx = (m[0] * x + m[1] * y + m[2] * z + m[3]) * inv;
	const float ny = (m[4] * x + m[5] * y + m[6] * z + m[7]) * inv;
	*outSx = (sw * 0.5f) + (0.5f * nx * sw) + 0.5f;
	*outSy = (sh * 0.5f) - (0.5f * ny * sh) + 0.5f;
	return *outSx > -80.f && *outSx < sw + 80.f && *outSy > -80.f && *outSy < sh + 80.f;
}
