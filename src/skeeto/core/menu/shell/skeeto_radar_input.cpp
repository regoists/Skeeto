#include "menu/shell/skeeto_radar_input.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_paint_snapshot.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "navigation/skeeto_navigation.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/ui_ids/radar.generated.h"
#include "ui_main/skeeto_mainui_background.h"

#include <atomic>
#include <cwchar>

static std::atomic_int g_radarEditRequest{-1};

void RadarCancelEditRequest() {
	g_radarEditRequest.store(-1, std::memory_order_release);
}

void RadarUserChanged() {
	if (!skeeto_nav::RadarEnabled()) RadarCancelEditRequest();
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}

bool RadarRequestEdit(unsigned label) {
	if (!skeeto_nav::RadarEnabled() || !skeeto_nav::RadarItemEnabled(label)) return false;
	g_radarEditRequest.store((int)label, std::memory_order_release);
	return true;
}

void RadarPumpEditRequest() {
	const int label = g_radarEditRequest.load(std::memory_order_acquire);
	if (label < 0) return;
	if (!skeeto_nav::RadarEnabled() || !g_paintInGame.load(std::memory_order_relaxed)
		|| g_menuVisible || HudCustomHidden() || !skeeto_nav::RadarItemEnabled((unsigned)label)) {
		RadarCancelEditRequest();
	} else if (!g_paintGameUiVisible.load(std::memory_order_relaxed) && !BackgroundConsoleOpen()) {
		RadarCancelEditRequest();
		skeeto_nav::RadarBeginEdit((unsigned)label);
	}
}

void RadarConsoleStatus() {
	wchar_t text[320]{};
	swprintf_s(text, 320, UiText(UiId::RadarConsoleStatus, L"[Skeeto] 物资雷达: %s; 范围=%d米; 状态=%s"),
		skeeto_nav::RadarEnabled() ? UiText(UiId::RadarConsoleOn, L"开启") : UiText(UiId::RadarConsoleOff, L"关闭"),
		skeeto_nav::RadarGet(1), skeeto_nav::RadarStatus());
	char utf8[1280]{};
	if (WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8, sizeof(utf8), nullptr, nullptr)) ConEcho(utf8);
	if (skeeto_nav::RadarEnabled()) {
		char stats[400]{};
		if (skeeto_nav::RadarStats(stats, sizeof(stats))) ConEcho(stats);
	}
}
