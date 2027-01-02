#include "settings/skeeto_notice_hud_settings.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "hud/world/skeeto_finale_rescue_hud.h"

#include <cstdio>
#include <cstring>

void NoticeHudSettingsResetDefaults() {
	g_optThrowNoticeHud = false;
	g_optCfThrowVoice = false;
	ThrowNoticeHudClear();
	ThrowNoticeHudResetProjectiles();
	g_optClientSiSpawnHud = false;
	g_optClientSiProximityHud = false;
	g_siWarnStyle = 0;
	g_siWarnAbs = false;
	g_siWarnAlign = 4;
	g_siWarnOffX = 0;
	g_siWarnOffY = 72;
	g_siWarnScale = 100;
	g_optFinaleRescueHud = false;
	g_optTankRockNotice = false;
	g_tankRockNoticeMs = 2200;
	FinaleHudResetPos();
	TankRockNoticeHudResetPos();
	g_tankRockNoticeHudFont = 18;
	g_tankRockNoticeHudScale = 100;
	TankRockNoticeClear();
	TankRockNoticeHudInvalidateFont();
	FinaleRescueHudClear();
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
	SkeetoField("client_si_spawn_hud", g_optClientSiSpawnHud),
	SkeetoField("client_si_proximity_hud", g_optClientSiProximityHud),
	SkeetoField("si_warning_hud_style", g_siWarnStyle),
	SkeetoField("si_warning_hud_abs", g_siWarnAbs),
	SkeetoField("si_warning_hud_align", g_siWarnAlign),
	SkeetoField("si_warning_hud_off_x", g_siWarnOffX),
	SkeetoField("si_warning_hud_off_y", g_siWarnOffY),
	SkeetoField("si_warning_hud_scale", g_siWarnScale),
};

struct NoticeHudSettingsReg {
	NoticeHudSettingsReg() {
		SkeetoSettingsRegisterFields("notice_hud", kNoticeHudFields, nullptr, &NoticeHudSettingsResetDefaults, true);
	}
};
static NoticeHudSettingsReg g_noticeHudSettingsReg;
