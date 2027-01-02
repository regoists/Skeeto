#include "settings/skeeto_viewmodel_settings.h"

#include "settings/skeeto_settings_registry.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

ViewModelSettings g_viewModelSettings;

static constexpr float kMoveSteps[]{.001f, .002f, .01f, .02f, .1f, .5f, 1.f, 5.f};
static constexpr float kAngleSteps[]{.01f, .04f, .1f, .4f, 1.f, 5.f, 15.f};

static float ClampViewModelStep(float value, bool angle) {
	const float minimum = angle ? kAngleSteps[0] : kMoveSteps[0];
	const float maximum = angle ? kAngleSteps[std::size(kAngleSteps) - 1] : kMoveSteps[std::size(kMoveSteps) - 1];
	return std::fmax(minimum, std::fmin(maximum, value));
}

void ViewModelSettings::AdjustStep(bool angle, int direction, bool fine) {
	float& value = angle ? angleStep : moveStep;
	const float* choices = angle ? kAngleSteps : kMoveSteps;
	const int count = angle ? (int)std::size(kAngleSteps) : (int)std::size(kMoveSteps);
	if (fine) {
		const float unit = choices[0];
		value = ClampViewModelStep(std::round((value + direction * unit) / unit) * unit, angle);
		return;
	}
	int next = direction > 0 ? 0 : count - 1;
	if (direction > 0) {
		while (next < count && choices[next] <= value + .000001f) ++next;
		if (next == count) next = 0;
	} else {
		while (next >= 0 && choices[next] >= value - .000001f) --next;
		if (next < 0) next = count - 1;
	}
	value = choices[next];
}

static void ViewModelStepSave(SkeetoSettingsSnapshot& out) {
	out.Print("viewmodel_move_step=%.6g\nviewmodel_angle_step=%.6g\n", g_viewModelSettings.moveStep, g_viewModelSettings.angleStep);
}

static void ViewModelStepLoad(const char* key, const char* value) {
	auto& s = g_viewModelSettings;
	float step = 0.f;
	if (!strcmp(key, "viewmodel_move_step") && sscanf(value, "%f", &step) == 1) {
		if (std::isfinite(step)) s.moveStep = ClampViewModelStep(step, false);
	} else if (!strcmp(key, "viewmodel_angle_step") && sscanf(value, "%f", &step) == 1) {
		if (std::isfinite(step)) s.angleStep = ClampViewModelStep(step, true);
	}
}

static void ViewModelSettingsReset() {
	g_viewModelSettings = {};
}

static const SkeetoSettingsField kViewModelFields[] = {
	SkeetoField("viewmodel_enabled", g_viewModelSettings.enabled),
	SkeetoCustomLines(&ViewModelStepSave),
	SkeetoField("viewmodel_mirror", g_viewModelSettings.mirrorEnabled),
	SkeetoField("viewmodel_mirror_per_model", g_viewModelSettings.mirrorPerModel),
};

static void ViewModelClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	visit(ctx, "viewmodel_move_step");
	visit(ctx, "viewmodel_angle_step");
}

struct ViewModelSettingsReg {
	ViewModelSettingsReg() {
		SkeetoSettingsRegisterFields("viewmodel", kViewModelFields, &ViewModelStepLoad, &ViewModelSettingsReset, true, &ViewModelClaims);
	}
};
static ViewModelSettingsReg g_viewModelSettingsReg;
