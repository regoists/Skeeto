#include "menu/pages/skeeto_platform_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "settings/skeeto_listen_local_settings.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool PlatformMenuKey(int digit) {
	if (g_menuPage == kMenuPageBackItems) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ClientBackItemMenuItem* item = MenuRowAt(kClientBackItemMenuItems, g_menuSub, digit);
		if (!item) return true;
		item->setting = !item->setting;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageNecolaStartup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageRoot, 1);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const NecolaStartupMenuItem* item = MenuRowAt(kNecolaStartupMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case NecolaStartupMenuAction::ToggleAutoload:
			g_optNecolaAutoload = !g_optNecolaAutoload;
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

void BackItemsMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageBackItems) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::HideBackTitle, L"隐藏角色挂载模型  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = SurfWrapDesign(48, ui.cHint,
	    UiText(UiId::HideBackItemsHint,
	        L"总开关关闭时保留原版显示。分类项开启表示隐藏该类挂载模型；手持和地面模型仍保留。"),
	    MenuHintGap());
	y += 4;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kClientBackItemMenuItems, g_menuSub);
	    i < MenuRowEnd(kClientBackItemMenuItems, g_menuSub); ++i) {
		const auto& item = kClientBackItemMenuItems[i];
		const bool enabled = item.setting;
		swprintf_s(buf, 192, UiText(item.labelId, item.label), MenuOnOff(enabled));
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, MenuToggleStyle(enabled), buf);
		y += lh;
	}
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::HideBackTongueHint, L"Smoker拉人之后缠在生还身上的舌头模型"),
	    MenuHintGap());
	if (ClientUxBackItemsStatus().failed)
		y = SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::HideBackItemsUnavailable, L"    挂载模型接口不可用，当前保持原版显示。"), MenuHintGap());
	ui.Footer();
}

void NecolaStartupMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageNecolaStartup) return;
	wchar_t buf[192]{};
	ui.Line(10, ui.cTitle, UiText(UiId::NecolaStartupTitle, L"Necola 启动联动"));
	ui.Rule();
	int y = 48;
	for (int i = MenuRowBegin(kNecolaStartupMenuItems, g_menuSub);
	    i < MenuRowEnd(kNecolaStartupMenuItems, g_menuSub); ++i) {
		switch (kNecolaStartupMenuItems[i].action) {
		case NecolaStartupMenuAction::ToggleAutoload:
			swprintf_s(buf, _countof(buf), UiText(UiId::NecolaStartupToggle, L"[1] 启动时自动加载 Necola %s"),
			    MenuOnOff(g_optNecolaAutoload));
			MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
			ui.Line(y, MenuToggleStyle(g_optNecolaAutoload), buf);
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		y += MenuDesignLineH();
	}
	y += MenuHintGap();
	const COLORREF yellow = RGB(255, 220, 80);
	y = SurfWrapDesign(y, yellow,
	    UiText(UiId::NecolaStartupPurpose,
	        L"默认开启。已安装原生 Necola 时，Skeeto 可在正常启动游戏时带着它一起加载，让 Necola 平台从 Steam 等方式启动时也能正常生效，无需专门在 kpatch.ini 中配置启动项，也无需另用 Necola 启动器。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, yellow,
	    UiText(UiId::NecolaStartupRequirement,
	        L"Skeeto 不自带 Necola。只识别游戏根目录中的原生 Necola 核心；已被其他方式加载时直接复用，不再主动加载另一份。Necola 仍使用自己的配置与菜单。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, yellow,
	    UiText(UiId::NecolaStartupRestart,
	        L"修改在下次启动游戏时生效。关闭只阻止 Skeeto 主动加载，不会卸载已运行的 Necola，也不阻止其他启动器加载它。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, yellow,
	    UiText(UiId::NecolaStartupLaunch, L"启动项 -skeeto_necola 0/1 只覆盖本次启动，不修改这里保存的开关。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, yellow,
	    UiText(UiId::NecolaStartupOrigin,
	        L"考虑到 Skeeto 与 Necola 的渊源，特意保留这项联动，主要是为了给 Necola 用户带来便利。"),
	    MenuHintGap());
	ui.Footer();
}
