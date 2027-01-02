#include "menu/pages/skeeto_tps_aim_menu.h"
#include "view/skeeto_tps_aim.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/ui_ids/camera.generated.h"
#include "skeeto_version.generated.h"

namespace {
enum class TpsAimMenuAction : unsigned char { Toggle, ToggleAac };
struct TpsAimMenuItem { TpsAimMenuAction action; };
constexpr TpsAimMenuItem kTpsAimMenuItems[] = {
	{TpsAimMenuAction::Toggle},
	{TpsAimMenuAction::ToggleAac},
};
} // namespace

int TpsAimMenuPageCount() {
	return MenuRowPages(kTpsAimMenuItems);
}

bool TpsAimMenuKey(int digit) {
	if (g_menuPage != kMenuPageTpsAim) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript);
		return true;
	}
	const auto* item = MenuRowAt(kTpsAimMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TpsAimMenuAction::Toggle: TpsAimToggleEnabled(); break;
	case TpsAimMenuAction::ToggleAac: TpsAimToggleAac(); break;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void TpsAimMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTpsAim) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TpsAimTitle, L"第三人称弹道修正  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	for (int i = MenuRowBegin(kTpsAimMenuItems, g_menuSub); i < MenuRowEnd(kTpsAimMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		switch (kTpsAimMenuItems[i].action) {
		case TpsAimMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::TpsAimToggle, L"[1] 第三人称弹道修正 %s"), MenuOnOff(g_optClientTpsAim));
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, MenuToggleStyle(g_optClientTpsAim), buf);
			y += MenuDesignLineH();
			y = SurfWrapDesign(y, RGB(255, 100, 100), UiText(UiId::TpsAimWarning,
				L"    此功能与“静默自瞄”的核心技术手段高度类似，是修正弹道而不是修正准星，可以实现第三人称居中准星。实验性娱乐功能，虽然可选择开启AAC模块，但仍建议优先使用准星设置模块的准星修正功能而不是此弹道修正功能。"), MenuHintGap());
			swprintf_s(buf, 192, UiText(UiId::TpsAimStatus, L"    当前状态：%s"), TpsAimStateText());
			y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TpsAimHint, L"    在原生第三人称肩后视角中，让瞄准方向指向屏幕中心所指的位置；第一人称保持原样。"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TpsAimScope, L"    所有手持物品统一修正瞄准方向，保留原有散布、后坐力与投射物运动。近处掩体仍会遮挡。"), MenuHintGap());
			break;
		case TpsAimMenuAction::ToggleAac:
			swprintf_s(buf, 192, UiText(UiId::TpsAimAacToggle, L"[2] Anti-Anti-Cheat轻量反作弊对抗 %s"), MenuOnOff(TpsAimAacEnabled()));
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, MenuToggleStyle(TpsAimAacEnabled()), buf);
			y += MenuDesignLineH();
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TpsAimAacHint, L"    AAC默认关闭。开启后视差变化平缓过渡，射线失效后短暂暂停。过渡期间瞄准可能偏离中心；不保证所有服务器放行。"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TpsAimMarkerHint, L"    与「第三人称准星」独立。沿用 HUD 套件、静态或贴图准星，均未启用时使用小十字；同时开启第三人称准星时，标记显示修正后的射线落点。"), MenuHintGap());
			break;
		}
	}
	SurfWrapDesign(y, RGB(255, 220, 80), UiText(UiId::TpsAimCommandHint, L"    控制台：skeeto_tps_aim 0 关闭 / 1 开启 / status 查看状态；不带参数查看状态。"), MenuHintGap());
	ui.Footer();
}