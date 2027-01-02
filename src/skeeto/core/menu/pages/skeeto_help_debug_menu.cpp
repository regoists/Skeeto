#include "menu/pages/skeeto_help_debug_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/menu.generated.h"
#include "menu/pages/skeeto_support.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/skeeto_runtime_log.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_services.h"
#include <algorithm>

bool HelpDebugMenuKey(int digit) {
	if (g_menuPage != kMenuPageHelpDebug) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kHelpDebugMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case HelpDebugMenuAction::ToggleDebugLog:
		if (!RuntimeLogCycleMode()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::OpenDisclaimer:
		MenuNavigate(kMenuPageDisclaimer);
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::OpenDeveloperUrl:
		MainUiServicesOpen(0, kSkeetoDeveloperUrl);
		return true;
	case HelpDebugMenuAction::OpenOpenSourceUrl:
		MainUiServicesOpen(0, kSkeetoOpenSourceUrl);
		return true;
	case HelpDebugMenuAction::OpenLogFolder:
		if (!MainUiServicesOpenLogFolder()) EngClientCmd("play buttons/button10");
		return true;
	case HelpDebugMenuAction::OpenSponsor:
		MenuNavigate(item->targetPage);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
}

bool DisclaimerMenuKey(int digit) {
	if (g_menuPage != kMenuPageDisclaimer) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageHelpDebug);
		EngClientCmd("play buttons/button11");
	}
	return true;
}

bool SponsorMenuKey(int digit) {
	if (g_menuPage != kMenuPageSponsor) return false;
	if (!digit) {
		MenuNavigate(kMenuPageHelpDebug);
		EngClientCmd("play buttons/button11");
	}
	return true;
}

void SponsorMenuPaint(MenuPagePaint&) {
	// The postcard and its controls are centred independently of the user's menu position.
	const int cw = g_menuClientCw, ch = g_menuClientCh;
	const auto [x, y, w, h] = sksupport::Layout(cw, ch);
	if (w <= 0) return;
	sksupport::Paint(x, y, w, h);

	const auto nav = UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭");
	const int tw = SurfTextW(nav), tx = (cw - tw) / 2;
	const int pad = (std::max)(3, g_surfDefaultText.tall / 3);
	const int ty = y + h + 2 * pad;
	SurfColor(13, 19, 30, 211);
	SurfFill(tx - 2 * pad, ty - pad, tx + tw + 2 * pad, ty + g_surfDefaultText.tall + pad);
	SurfText(tx, ty, RGB(255, 241, 223), nav);
}

void HelpDebugMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageHelpDebug) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_69680df0, L"关于 Skeeto  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kHelpDebugMenuItems, g_menuSub); i < MenuRowEnd(kHelpDebugMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kHelpDebugMenuItems[i].action) {
		case HelpDebugMenuAction::ToggleDebugLog: {
			const int mode = RuntimeLogSelectedMode();
			swprintf_s(buf, 192, UiText(UiId::Text_305b68ab, L"[1] 平台运行日志 %s"),
			    mode == 2   ? (UiText(UiId::DebugLogLight, L"轻量"))
			    : mode == 1 ? (UiText(UiId::DebugLogFull, L"完整"))
			                : MenuOnOff(false));
			const auto state = RuntimeLogState();
			if (mode && state != LogState::Active) {
				const wchar_t* suffix = state == LogState::Limit ? (UiText(UiId::DebugLogLimit, L"（已达上限）"))
				                        : state == LogState::Pending
				                            ? (UiText(UiId::DebugLogStarting, L"（启动中）"))
				                            : (UiText(UiId::DebugLogFailed, L"（写入失败）"));
				wcscat_s(buf, 192, suffix);
			} else {
				const auto last = LastLogEnd();
				if (last == LogState::Failed)
					wcscat_s(buf, 192, UiText(UiId::DebugLogLastFailed, L"（上次收尾写入失败）"));
				else if (last == LogState::Limit)
					wcscat_s(buf, 192, UiText(UiId::DebugLogLastLimit, L"（上次收尾达上限）"));
			}
			rowColor = g_debugLogLaunch ? ui.cMuted : MenuToggleStyle(mode != 0);
		} break;
		case HelpDebugMenuAction::OpenDisclaimer:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::DisclaimerEntry, L"[2] 免责说明 【进入说明】"), _TRUNCATE);
			break;
		case HelpDebugMenuAction::OpenDeveloperUrl:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::SkeetoDeveloperEntry, L"[3] Skeeto开发者"), _TRUNCATE);
			break;
		case HelpDebugMenuAction::OpenOpenSourceUrl:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::SkeetoOpenSourceEntry, L"[4] skeeto开源仓库"), _TRUNCATE);
			break;
		case HelpDebugMenuAction::OpenLogFolder:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::OpenLogFolder, L"[6] 打开日志文件夹"), _TRUNCATE);
			break;
		case HelpDebugMenuAction::OpenSponsor:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::SkeetoSponsorEntry, L"[5] 赞助 Skeeto 【进入说明】"),
			    _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		if (kHelpDebugMenuItems[i].action == HelpDebugMenuAction::ToggleDebugLog) {
			y = SurfWrapDesign(y, ui.cMuted,
			    g_debugLogLaunch ? UiText(UiId::DebugLogLaunchHint, L"    启动项已指定日志模式，移除后重启可切换。")
			                     : UiText(UiId::Text_da823711,
			                           L"    默认关闭。轻量记录关键事件，完整增加调试信息。仅保存在本地。"),
			    MenuHintGap());
		}
	}
	ui.Footer();
}

void DisclaimerMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageDisclaimer) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::DisclaimerTitle, L"免责说明  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, ui.cText,
	    UiText(UiId::DisclaimerBody1,
	        L"    Skeeto 会读取、修改游戏进程内存；部分功能使用内存补丁和 Hook。这些技术与注入式外挂有相似之处。服务器或反作弊如何看待它，我无法保证。"),
	    MenuHintGap());
	y = SurfWrapDesign(y + 8, ui.cText,
	    UiText(UiId::DisclaimerBody2,
	        L"    我的原则是确保Skeeto只在不禁止mod的服务器内可用（若一个服务器本身不对mod做限制，那我默认它对Skeeto这种东西也是包容的）。我也只开发我认为不过分的功能。这个尺度带有主观性，你可能有不同判断。"),
	    MenuHintGap());
	y = SurfWrapDesign(y + 8, ui.cHint,
	    UiText(UiId::DisclaimerBody3,
	        L"    请遵守所在服务器的规则。允许 Mod 不代表接受所有功能；拿不准时，先关闭相关功能。默认开启的按键列表只显示可绑定指令，不会开启实际游戏功能。"),
	    MenuHintGap());
	y = SurfWrapDesign(y + 8, RGB(255, 100, 100),
	    UiText(UiId::DisclaimerBody4,
	        L"    Skeeto所有功能默认保持关闭，没有按着你的头强制你去使用任何一个功能。比较危险和敏感的功能菜单提示里都会用醒目的红字告诉你。"),
	    MenuHintGap());
	y = SurfWrapDesign(y + 8, ui.cMuted,
	    UiText(UiId::DisclaimerBody5,
	        L"    请酌情使用。违反服务器规则、被反作弊拦截，或游戏更新后出现问题，后果由你自行承担。"),
	    MenuHintGap());
	ui.Footer();
}
