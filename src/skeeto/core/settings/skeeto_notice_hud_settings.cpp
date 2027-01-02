#include "settings/skeeto_notice_hud_settings.h"
#include "hud/world/skeeto_tank_rock_notice.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "shared/skeeto_bounded_step.h"

#include <algorithm>

static SiWarningHudSettings s_siWarning;
const SiWarningHudSettings& g_siWarningHud = s_siWarning;

void ClampSiWarningHud() {
	auto& pos = s_siWarning.position;
	ClampHud6(&pos.align, &pos.x, &pos.y, nullptr, pos.absolute);
	s_siWarning.style = std::clamp(s_siWarning.style, 0, 1);
	s_siWarning.scale = HudClampScale(s_siWarning.scale);
}

void SiWarningHudApplyEdit(SiWarningHudEdit edit, int direction) {
	switch (edit) {
	case SiWarningHudEdit::ToggleSpawn:
		s_siWarning.spawn = !s_siWarning.spawn;
		break;
	case SiWarningHudEdit::ToggleProximity:
		s_siWarning.proximity = !s_siWarning.proximity;
		break;
	case SiWarningHudEdit::CycleStyle:
		s_siWarning.style = s_siWarning.style ? 0 : 1;
		break;
	case SiWarningHudEdit::AdjustSize:
		s_siWarning.scale = HudClampScale(s_siWarning.scale + direction * kHudScaleStep);
		break;
	case SiWarningHudEdit::ResetPosition:
		s_siWarning.position = {};
		break;
	}
	SaveSettings();
}

void SiWarningHudNudge(int dx, int dy) {
	auto& pos = s_siWarning.position;
	HudNudgeAbs(&pos.absolute, &pos.x, &pos.y, pos.align, dx, dy);
	ClampSiWarningHud();
}

void SiWarningHudPlace(int sw, int sh, int w, int h, int* x, int* y) {
	auto& pos = s_siWarning.position;
	ClampSiWarningHud();
	HudFinalizePos(&pos.absolute, &pos.x, &pos.y, pos.align, sw, sh, w, h, x, y);
}

static TankRockNoticeHudSettings s_tankRockNoticeHud;
const TankRockNoticeHudSettings& g_tankRockNoticeHud = s_tankRockNoticeHud;

static void ClearDisabledTankRockNotice() {
	if (!s_tankRockNoticeHud.enabled) TankRockNoticeClear();
}

void ClampTankRockNoticeHud() {
	auto& hud = s_tankRockNoticeHud;
	auto& pos = hud.position;
	ClampHud6(&pos.align, &pos.x, &pos.y, &hud.font, pos.absolute);
	hud.scale = HudClampScale(hud.scale);
	hud.durationMs = std::clamp(hud.durationMs, 400, 10000);
}

void TankRockNoticeApplyEdit(TankRockNoticeEdit edit, int direction) {
	auto& hud = s_tankRockNoticeHud;
	switch (edit) {
	case TankRockNoticeEdit::Toggle:
		hud.enabled = !hud.enabled;
		ClearDisabledTankRockNotice();
		ClampTankRockNoticeHud();
		break;
	case TankRockNoticeEdit::CycleDuration: {
		constexpr int durations[] = {1200, 1800, 2200, 2800, 3500};
		constexpr int last = static_cast<int>(_countof(durations)) - 1;
		int index = 2;
		for (int i = 0; i <= last; ++i)
			if (durations[i] == hud.durationMs) index = i;
		index += direction;
		hud.durationMs = durations[index > last ? 0 : index < 0 ? last : index];
		break;
	}
	case TankRockNoticeEdit::AdjustScale:
		hud.scale = HudClampScale(ClampAdd(hud.scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax));
		break;
	case TankRockNoticeEdit::CycleFont:
		hud.font = ClampAdd(hud.font, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		TankRockNoticeHudInvalidateFont();
		ClampTankRockNoticeHud();
		break;
	case TankRockNoticeEdit::ResetPosition:
		hud.position = {};
		ClampTankRockNoticeHud();
		break;
	}
	SaveSettings();
}

void TankRockNoticeHudNudgeScreen(int dx, int dy) {
	auto& pos = s_tankRockNoticeHud.position;
	HudNudgeAbs(&pos.absolute, &pos.x, &pos.y, pos.align, dx, dy);
}

void TankRockNoticeHudPlace(int sw, int sh, int w, int h, int* x, int* y) {
	auto& pos = s_tankRockNoticeHud.position;
	ClampHud6(&pos.align, &pos.x, &pos.y, nullptr, pos.absolute);
	HudFinalizePos(&pos.absolute, &pos.x, &pos.y, pos.align, sw, sh, w, h, x, y);
}

static void NoticeHudSettingsResetDefaults() {
	g_optThrowNoticeHud = false;
	g_optCfThrowVoice = false;
	ThrowNoticeHudClear();
	ThrowNoticeHudResetProjectiles();
	s_siWarning = {};
	FinaleRescueHudReset();
	TankRockNoticeClear();
	TankRockNoticeHudInvalidateFont();
	g_optCustomDirectorHud = false;
}

static const SkeetoSettingsField kNoticeHudFields[] = {
	SkeetoField("finale_rescue_hud", g_optFinaleRescueHud),
	SkeetoField("client_finale_rescue_hud", g_optFinaleRescueHud).Alias(),
	SkeetoField("tank_rock_notice", s_tankRockNoticeHud.enabled).OnSet(&ClearDisabledTankRockNotice),
	SkeetoField("tank_rock_notice_ms", s_tankRockNoticeHud.durationMs).OnSet(&ClampTankRockNoticeHud),
	SkeetoField("tankrocknoticehud_abs", s_tankRockNoticeHud.position.absolute),
	SkeetoField("tankrocknoticehud_align", s_tankRockNoticeHud.position.align),
	SkeetoField("tankrocknoticehud_offset_x", s_tankRockNoticeHud.position.x),
	SkeetoField("tankrocknoticehud_offset_y", s_tankRockNoticeHud.position.y),
	SkeetoField("tankrocknoticehud_font", s_tankRockNoticeHud.font),
	SkeetoField("tankrocknoticehud_scale", s_tankRockNoticeHud.scale),
	SkeetoField("throw_notice_hud", g_optThrowNoticeHud),
	SkeetoField("throw_notice_hud_abs", g_throwNoticeHudAbs),
	SkeetoField("throw_notice_hud_align", g_throwNoticeHudAlign),
	SkeetoField("throw_notice_hud_offset_x", g_throwNoticeHudOffX),
	SkeetoField("throw_notice_hud_offset_y", g_throwNoticeHudOffY),
	SkeetoField("custom_director_hud", g_optCustomDirectorHud),
	SkeetoField("feedback_throw_voice", g_optCfThrowVoice),
	SkeetoField("client_si_spawn_hud", s_siWarning.spawn),
	SkeetoField("client_si_proximity_hud", s_siWarning.proximity),
	SkeetoField("si_warning_hud_style", s_siWarning.style),
	SkeetoField("si_warning_hud_abs", s_siWarning.position.absolute),
	SkeetoField("si_warning_hud_align", s_siWarning.position.align),
	SkeetoField("si_warning_hud_off_x", s_siWarning.position.x),
	SkeetoField("si_warning_hud_off_y", s_siWarning.position.y),
	SkeetoField("si_warning_hud_scale", s_siWarning.scale),
};

struct NoticeHudSettingsReg {
	NoticeHudSettingsReg() {
		SkeetoSettingsRegisterFields("notice_hud", kNoticeHudFields, nullptr, &NoticeHudSettingsResetDefaults, true);
	}
};
static NoticeHudSettingsReg g_noticeHudSettingsReg;
