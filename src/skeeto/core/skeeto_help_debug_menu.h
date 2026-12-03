#pragma once
#include "skeeto_menu_page.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

enum class HelpDebugMenuAction : unsigned char { ToggleDebugLog, OpenDisclaimer, OpenDeveloperUrl, OpenOpenSourceUrl };
struct HelpDebugMenuItem { HelpDebugMenuAction action; };
static constexpr HelpDebugMenuItem kHelpDebugMenuItems[] = {
	{HelpDebugMenuAction::ToggleDebugLog}, {HelpDebugMenuAction::OpenDisclaimer},
	{HelpDebugMenuAction::OpenDeveloperUrl}, {HelpDebugMenuAction::OpenOpenSourceUrl},
};
static_assert(_countof(kHelpDebugMenuItems) == 4 && _countof(kHelpDebugMenuItems) <= kMenuItemsPerPage,
	"help/debug settings must stay within one numbered page");



bool HelpDebugMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void HelpDebugMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageHelpDebug) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_69680df0, L"帮助与调试  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
for (int i = 0; i < SinglePageMenuItemCount(kHelpDebugMenuItems); ++i) {
	const int digit = i + 1;
	COLORREF rowColor = cText;
	switch (kHelpDebugMenuItems[i].action) {
	case HelpDebugMenuAction::ToggleDebugLog:
		swprintf_s(buf, 192, UiText(UiId::Text_305b68ab, L"[1] 输出 debug 日志 skeeto.log %s"), onoff(DebugLogWanted()));
		rowColor = g_debugLogLaunch ? cMuted : col(g_optDebugLog);
		break;
	case HelpDebugMenuAction::OpenDisclaimer:
		wcsncpy_s(buf, _countof(buf), UiText(UiId::DisclaimerEntry, L"[2] 免责说明 【进入说明】"), _TRUNCATE);
		break;
	case HelpDebugMenuAction::OpenDeveloperUrl:
		wcsncpy_s(buf, _countof(buf), UiText(UiId::SkeetoDeveloperEntry, L"[3] Skeeto开发者"), _TRUNCATE);
		break;
	case HelpDebugMenuAction::OpenOpenSourceUrl:
		wcsncpy_s(buf, _countof(buf), UiText(UiId::SkeetoOpenSourceEntry, L"[4] skeeto开源仓库"), _TRUNCATE);
		break;
	default:
		buf[0] = L'\0';
		rowColor = cMuted;
		break;
	}
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, rowColor, buf);
	y += lh;
	if (kHelpDebugMenuItems[i].action == HelpDebugMenuAction::ToggleDebugLog) {
		y = SurfWrapDesign(y, cMuted, g_debugLogLaunch
			? UiText(UiId::DebugLogLaunchHint, L"    -skeeto_debug 已在本次启动强制开启日志；移除启动项并重启后可在此切换。")
			: UiText(UiId::Text_da823711, L"    默认关闭。关闭时不创建、不写入该文件，对游戏无影响"), MenuHintGap());
	}
}
footerNav();

}
