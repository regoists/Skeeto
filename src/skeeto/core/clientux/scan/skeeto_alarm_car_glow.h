#pragma once

inline constexpr int kAlarmCarGlowRanges[] = { 1000, 1500, 2000, 2500, 3000 };

constexpr int AlarmCarGlowNormRange(int range) {
	int best = 2000, bestD = 1 << 30;
	for (int r : kAlarmCarGlowRanges) {
		const int d = range - r;
		const int ad = d < 0 ? -d : d;
		if (ad < bestD) { bestD = ad; best = r; }
	}
	return best;
}

void AlarmCarGlowPump();
void AlarmCarGlowClear(bool restore);

extern bool g_alarmCarGlowRejected;
extern bool g_alarmCarGlowApproxArmed;