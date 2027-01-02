#pragma once

namespace skeeto_fpb {

struct Settings {
	bool enabled = false;
	bool hideHead = true;
	bool hideArms = true;
	bool thirdPersonCompat = false; // when on, skip decorate/gate outside first person
	bool hideOnLadder = true;       // default on: close FPB gate while m_MoveType == ladder
	bool dynamicAnchor = true;      // VE default: align body to live camera each Studio draw
	bool followCameraYaw = true;
	float forward = -13.f;
	float right = -1.f;
	float up = 3.f;
	float step = 1.f;
	float fallbackEyeHeight = 5.f;
	float yawTrim = 0.f;
};

inline float ClampAxis(float v) {
	if (!(v == v)) return 0.f;
	if (v < -64.f) return -64.f;
	if (v > 64.f) return 64.f;
	return v;
}
inline float ClampRange(float v, float lo, float hi, float fallback) {
	if (!(v == v)) return fallback;
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}
inline void Normalize(Settings& s) {
	s.forward = ClampAxis(s.forward);
	s.right = ClampAxis(s.right);
	s.up = ClampAxis(s.up);
	if (!(s.step == 0.5f || s.step == 1.f || s.step == 5.f)) s.step = 1.f;
	s.fallbackEyeHeight = ClampRange(s.fallbackEyeHeight, -8.f, 24.f, 5.f);
	s.yawTrim = ClampRange(s.yawTrim, -40.f, 40.f, 0.f);
}

} // namespace skeeto_fpb
