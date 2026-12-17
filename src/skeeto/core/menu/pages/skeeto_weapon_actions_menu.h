#pragma once
#include "view/skeeto_weapon_actions.h"
#include "menu/shell/skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

template <class Line, class Rule, class Footer>
void WeaponActionsMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageWeaponActions) return;
	const WeaponActionsSettings& s = g_weaponActions;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::WeaponActionsTitle, L"开镜与检视  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	swprintf_s(buf, 192, UiText(UiId::WeaponActionsInspect, L"[1] 武器检视，即Weapon Inspect %s"), MenuOnOff(s.inspect));
	line(y, MenuToggleRgb(s.inspect), buf);
	y += lh;
	y = SurfWrapDesign(y, cHint, UiText(UiId::WeaponActionsInspectHint,
		L"    绑定 skeeto_inspect 到一个按键，按下播放原版自带的检视/伸手动作；换弹、射击冷却中或手持不支持的物品时不触发。"), MenuHintGap());
	swprintf_s(buf, 192, UiText(UiId::WeaponActionsAds, L"[2] 开镜，即ADS (Aim Down Sights) %s"), MenuOnOff(s.ads));
	line(y, MenuToggleRgb(s.ads), buf);
	y += lh;
	y = SurfWrapDesign(y, cHint, UiText(UiId::WeaponActionsAdsHint,
		L"    绑定 +skeeto_ads 到一个按键。枪械平滑移到下方偏移位置，不依赖自制动画，原版模型可用；叠加在「持枪视角调整」之上。仅换弹时不触发。"), MenuHintGap());
	swprintf_s(buf, 192, UiText(UiId::WeaponActionsMode, L"[3] 开镜方式：%s"),
		s.adsToggle ? UiText(UiId::WeaponActionsModeToggle, L"按一下切换") : UiText(UiId::WeaponActionsModeHold, L"按住开镜"));
	line(y, cText, buf);
	y += lh;
	swprintf_s(buf, 192, UiText(UiId::WeaponActionsHide, L"[4] 开镜时隐藏 Skeeto 准星 %s"), MenuOnOff(s.adsHideXhair));
	line(y, MenuToggleRgb(s.adsHideXhair), buf);
	y += lh;
	swprintf_s(buf, 192, UiText(UiId::WeaponActionsBlend, L"[5] 过渡时间 %d ms（再按切换）"), s.adsBlendMs);
	line(y, cText, buf);
	y += lh;
	struct Row { UiId id; const wchar_t* zh; float value; WeaponActionsAxis axis; };
	const Row rows[] = {
		{ UiId::WeaponActionsOffX, L"[6] 开镜偏移 左右 X", s.adsX, WeaponActionsAxis::X },
		{ UiId::WeaponActionsOffY, L"[7] 开镜偏移 前后 Y", s.adsY, WeaponActionsAxis::Y },
		{ UiId::WeaponActionsOffZ, L"[8] 开镜偏移 上下 Z", s.adsZ, WeaponActionsAxis::Z },
		{ UiId::WeaponActionsPitch, L"[9] 开镜俯仰 Pitch", s.adsPitch, WeaponActionsAxis::Pitch },
	};
	for (const Row& row : rows) {
		const bool selected = g_weaponActionsAxis == row.axis;
		swprintf_s(buf, 192, UiText(UiId::WeaponActionsAxisFormat, L"%s%s %.2f  -/+ 调节"),
			selected ? L"> " : L"", UiText(row.id, row.zh), row.value);
		line(y, s.ads ? cAdjust : cMuted, buf);
		y += lh;
	}
	y = SurfWrapDesign(y, cHint, UiText(UiId::WeaponActionsAdjustHint,
		L"    开启开镜后，本页会实时预览开镜姿势：按数字选择偏移，-/+ 调节，Shift 精细。偏移对所有武器通用；X 正为右，Y 正为前，Z 正为上。"), MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 220, 80), UiText(UiId::WeaponActionsCommandHint,
		L"    控制台：bind <按键> \"+skeeto_ads\" / bind <按键> skeeto_inspect。也可在「选项 > 键盘/鼠标」的 Skeeto 分区里设置。"), MenuHintGap());
	const wchar_t* status = WeaponActionsStatusText();
	if (status[0]) y = SurfWrapDesign(y, cMuted, status, MenuHintGap());
	footer();
}
