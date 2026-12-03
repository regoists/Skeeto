#pragma once
#include "skeeto_hud.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

enum class AmmoGfxHudMenuAction : unsigned char { CycleStyle, AdjustScale, PosOrReset };
struct AmmoGfxHudMenuItem { AmmoGfxHudMenuAction action; };
inline constexpr AmmoGfxHudMenuItem kAmmoGfxHudMenuItems[] = {
	{AmmoGfxHudMenuAction::CycleStyle}, {AmmoGfxHudMenuAction::AdjustScale}, {AmmoGfxHudMenuAction::PosOrReset},
};
static_assert(_countof(kAmmoGfxHudMenuItems) == 3 && _countof(kAmmoGfxHudMenuItems) <= kMenuItemsPerPage,
	"ammo gfx HUD settings must stay within one numbered page");

enum class UpgradeAmmoHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct UpgradeAmmoHudMenuItem { UpgradeAmmoHudMenuAction action; };
inline constexpr UpgradeAmmoHudMenuItem kUpgradeAmmoHudMenuItems[] = {
	{UpgradeAmmoHudMenuAction::Toggle}, {UpgradeAmmoHudMenuAction::AdjustScale},
	{UpgradeAmmoHudMenuAction::ResetPosition},
};
static_assert(_countof(kUpgradeAmmoHudMenuItems) == 3 && _countof(kUpgradeAmmoHudMenuItems) <= kMenuItemsPerPage,
	"upgrade ammo HUD settings must stay within one numbered page");

void ClampUpgradeAmmoHud();

int AmmoGfxHudMenuPageCount();
int UpgradeAmmoHudMenuPageCount();

template <class Line, class Rule, class Footer>
void AmmoGfxHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageAmmoGfxHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", UiText(UiId::AmmoGfxHudName, L"图形化弹药显示 HUD"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::AmmoGfxHudHint, L"分段格 / 直线条；与额外弹药数字 HUD 互不影响"), MenuHintGap());
	for (int i = 0; i < SinglePageMenuItemCount(kAmmoGfxHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kAmmoGfxHudMenuItems[i].action) {
		case AmmoGfxHudMenuAction::CycleStyle: {
			const wchar_t* styleName = UiText(UiId::AmmoGfxModeOff, L"关");
			if (g_ammoGfxStyle == 1) styleName = UiText(UiId::AmmoGfxModeSeg, L"分段格");
			else if (g_ammoGfxStyle == 3) styleName = UiText(UiId::AmmoGfxModeBar, L"直线条");
			swprintf_s(buf, 192, UiText(UiId::AmmoGfxModeRow, L"[1] 样式 [%s]"), styleName);
			rowColor = MenuToggleRgb(g_ammoGfxStyle != 0);
			break;
		}
		case AmmoGfxHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::AmmoGfxScaleRow, L"[2] 大小 [%d%%]  `-`/`=`"), g_ammoGfxScale);
			rowColor = cAdjust;
			break;
		case AmmoGfxHudMenuAction::PosOrReset:
			if (g_ammoGfxStyle == 1) {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::AmmoGfxSegResetPos, L"[3] 复位位置"), _TRUNCATE);
			} else if (g_ammoGfxStyle == 3) {
				const wchar_t* posName = UiText(UiId::AmmoGfxPosRight, L"右");
				if (g_ammoGfxPos == 0) posName = UiText(UiId::AmmoGfxPosUp, L"上");
				else if (g_ammoGfxPos == 1) posName = UiText(UiId::AmmoGfxPosDown, L"下");
				else if (g_ammoGfxPos == 2) posName = UiText(UiId::AmmoGfxPosLeft, L"左");
				swprintf_s(buf, 192, UiText(UiId::AmmoGfxPosRow, L"[3] 方位 [%s]"), posName);
			} else {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::AmmoGfxNeedStyle, L"[3] 先选择分段格或直线条"), _TRUNCATE);
				rowColor = cMuted;
			}
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		switch (kAmmoGfxHudMenuItems[i].action) {
		case AmmoGfxHudMenuAction::CycleStyle:
			y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::AmmoGfxModeHint, L"    直线条：实心槽+填充+光标；分段格：白/黄/红阶跃"), MenuHintGap());
			break;
		case AmmoGfxHudMenuAction::PosOrReset:
			if (g_ammoGfxStyle == 1) {
				line(y, RGB(180, 220, 255), UiText(UiId::AmmoGfxSegMoveHint, L"    方向键自由挪位置（按住 Shift 大步）"));
				y += lh + 12;
			} else if (g_ammoGfxStyle == 3) {
				y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::AmmoGfxPosHint, L"    默认准星右侧；右侧从上到下减少"), MenuHintGap());
			} else {
				y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::AmmoGfxNeedStyle, L"    先选择分段格或直线条；关闭时不绘制"), MenuHintGap());
			}
			break;
		default:
			break;
		}
	}
	footer();
}

template <class Line, class Rule, class Footer>
void UpgradeAmmoHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageUpgradeAmmoHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_4cf125a1, L"高爆弹 / 燃烧弹 / 激光 HUD  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint,
		UiText(UiId::Text_c4a7ca12, L"主武器带高爆弹、燃烧弹或激光瞄准器时显示图标。特殊弹药打完消失，激光会一直留着。无底框、无文字。"), MenuHintGap());
	for (int i = 0; i < SinglePageMenuItemCount(kUpgradeAmmoHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kUpgradeAmmoHudMenuItems[i].action) {
		case UpgradeAmmoHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_65bd37b1, L"[1] 显示高爆弹 / 燃烧弹 / 激光 HUD %s"), MenuOnOff(g_optUpgradeAmmoHud));
			rowColor = MenuToggleRgb(g_optUpgradeAmmoHud);
			break;
		case UpgradeAmmoHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_be32b066, L"[2] 整体 【%d%%】  `-`/`=`"), g_upgradeAmmoHudScale);
			rowColor = cAdjust;
			break;
		case UpgradeAmmoHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_93260568, L"[3] 复位位置（准星左下方）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cHint;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (kUpgradeAmmoHudMenuItems[i].action == UpgradeAmmoHudMenuAction::AdjustScale) {
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
		}
	}
	footer();
}

bool AmmoHudMenuKey(int digit);
bool AmmoHudMenuAdjust(int dir);