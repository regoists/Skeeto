#include "settings/skeeto_notice_hud_settings.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "hud/world/skeeto_finale_rescue_hud.h"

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

void NoticeHudSettingsResetDefaults() {
	g_optThrowNoticeHud = false;
	g_optCfThrowVoice = false;
	ThrowNoticeHudClear();
	ThrowNoticeHudResetProjectiles();
	s_siWarning = {};
	FinaleRescueHudReset();
	g_optTankRockNotice = false;
	g_tankRockNoticeMs = 2200;
	TankRockNoticeHudResetPos();
	g_tankRockNoticeHudFont = 18;
	g_tankRockNoticeHudScale = 100;
	TankRockNoticeClear();
	TankRockNoticeHudInvalidateFont();
	g_optCustomDirectorHud = false;
}

static const SkeetoSettingsField kNoticeHudFields[] = {
	SkeetoField("finale_rescue_hud", g_optFinaleRescueHud),
	SkeetoField("client_finale_rescue_hud", g_optFinaleRescueHud).Alias(),
	SkeetoField("tank_rock_notice", g_optTankRockNotice).OnSet([] { if (!g_optTankRockNotice) NoticeHudOnTankRockDisabled(); }),
	SkeetoField("tank_rock_notice_ms", g_tankRockNoticeMs).OnSet(&NoticeHudClampTankRockNoticeMs),
	SkeetoField("tankrocknoticehud_abs", g_tankRockNoticeHudAbs),
	SkeetoField("tankrocknoticehud_align", g_tankRockNoticeHudAlign),
	SkeetoField("tankrocknoticehud_offset_x", g_tankRockNoticeHudOffX),
	SkeetoField("tankrocknoticehud_offset_y", g_tankRockNoticeHudOffY),
	SkeetoField("tankrocknoticehud_font", g_tankRockNoticeHudFont),
	SkeetoField("tankrocknoticehud_scale", g_tankRockNoticeHudScale),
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
