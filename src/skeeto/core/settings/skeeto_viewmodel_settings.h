#pragma once

struct ViewModelSettings {
	bool enabled = false;
	bool mirrorEnabled = false;
	bool mirrorPerModel = false;
	float moveStep = .1f;
	float angleStep = 1.f;

	bool GlobalMirrorActive() const { return !mirrorPerModel && mirrorEnabled; }
};

extern const ViewModelSettings& g_viewModelSettings;

void ViewModelToggleEnabled();
void ViewModelAdjustStep(bool angle, int direction, bool fine);
void ViewModelMirrorSetGlobal(int command);
void ViewModelMirrorUseProfile(bool mirrored);
