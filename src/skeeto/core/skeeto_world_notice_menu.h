#pragma once
#include "skeeto_notice_hud_externs.h"
#include "skeeto_satellite_hud_externs.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

#ifndef SKEETO_POS_SCALE_HUD_MENU_ITEM_DEFINED
#define SKEETO_POS_SCALE_HUD_MENU_ITEM_DEFINED
enum class PosScaleHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct PosScaleHudMenuItem { PosScaleHudMenuAction action; };
#endif

inline constexpr PosScaleHudMenuItem kFinaleHudMenuItems[] = {
	{PosScaleHudMenuAction::Toggle}, {PosScaleHudMenuAction::AdjustScale}, {PosScaleHudMenuAction::ResetPosition},
};
static_assert(_countof(kFinaleHudMenuItems) == 3 && _countof(kFinaleHudMenuItems) <= kMenuItemsPerPage,
	"finale rescue HUD settings must stay within one numbered page");

void FinaleHudResetPos();
void ClampFinaleHud();
void FinaleHudInvalidateFont();
void FinaleRescueHudClear();

int FinaleHudMenuPageCount();

template <class Line, class Rule, class Footer>
void FinaleHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cHudOff, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageFinaleHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_ad2a7118, L"终局救援阶段 HUD  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::Text_f66a5bc2, L"终局阶段计时与已发生的坦克事件，平时不显示；不预测下一波"), MenuHintGap());
	for (int i = 0; i < SinglePageMenuItemCount(kFinaleHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kFinaleHudMenuItems[i].action) {
		case PosScaleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_9a5fc7f1, L"[1] 显示终局救援阶段 HUD %s"), MenuOnOff(g_optFinaleRescueHud));
			rowColor = MenuToggleRgb(g_optFinaleRescueHud);
			break;
		case PosScaleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_finaleHudScale, g_finaleHudFont);
			rowColor = cAdjust;
			break;
		case PosScaleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_92ad7249, L"[3] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (kFinaleHudMenuItems[i].action == PosScaleHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, cHudOff, UiText(UiId::Text_071c202e, L"    关闭后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	footer();
}

bool FinaleHudMenuKey(int digit);
bool FinaleHudMenuAdjust(int dir);