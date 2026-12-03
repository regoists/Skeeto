#pragma once
#include "skeeto_cap_hud_settings.h"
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

#ifndef SKEETO_POS_SCALE_HUD_MENU_ITEM_DEFINED
#define SKEETO_POS_SCALE_HUD_MENU_ITEM_DEFINED
enum class PosScaleHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct PosScaleHudMenuItem { PosScaleHudMenuAction action; };
#endif

inline constexpr PosScaleHudMenuItem kRescueProgressHudMenuItems[] = {
	{PosScaleHudMenuAction::Toggle}, {PosScaleHudMenuAction::AdjustScale}, {PosScaleHudMenuAction::ResetPosition},
};

enum class ControlHudMenuAction : unsigned char {
	Toggle, AdjustScale, ResetPosition, CycleCapHunter, CycleCapJockey, CycleCapSmoker, CycleCapCharger,
};
struct ControlHudMenuItem { ControlHudMenuAction action; };
inline constexpr ControlHudMenuItem kControlHudMenuItems[] = {
	{ControlHudMenuAction::Toggle}, {ControlHudMenuAction::AdjustScale}, {ControlHudMenuAction::ResetPosition},
	{ControlHudMenuAction::CycleCapHunter}, {ControlHudMenuAction::CycleCapJockey},
	{ControlHudMenuAction::CycleCapSmoker}, {ControlHudMenuAction::CycleCapCharger},
};
static_assert(_countof(kControlHudMenuItems) == 7 && _countof(kControlHudMenuItems) <= kMenuItemsPerPage,
	"control HUD settings must stay within one numbered page");

enum class InteractHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct InteractHudMenuItem { InteractHudMenuAction action; };
inline constexpr InteractHudMenuItem kInteractHudMenuItems[] = {
	{InteractHudMenuAction::Toggle}, {InteractHudMenuAction::AdjustScale}, {InteractHudMenuAction::ResetPosition},
};
static_assert(_countof(kInteractHudMenuItems) == 3 && _countof(kInteractHudMenuItems) <= kMenuItemsPerPage,
	"interact HUD settings must stay within one numbered page");

int ControlHudMenuPageCount();
int RescueProgressHudMenuPageCount();
int InteractHudMenuPageCount();

template <class Line, class Rule, class Footer>
void ControlHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cHudOff, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageControlHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_7df5a6ec, L"被控信息  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::Text_64ef1a27, L"有人被特感控住才显示。例：Ellis（2）被 Hunter 扑倒"), MenuHintGap());
	static const wchar_t* kCapMenuNames[4] = { L"Hunter", L"Jockey", L"Smoker", L"Charger" };
	for (int i = 0; i < SinglePageMenuItemCount(kControlHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kControlHudMenuItems[i].action) {
		case ControlHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_afae46e6, L"[1] 显示被控 HUD %s"), MenuOnOff(g_capHudSettings.enabled));
			rowColor = MenuToggleRgb(g_capHudSettings.enabled);
			break;
		case ControlHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_capHudSettings.scale, g_capHudSettings.font);
			rowColor = cAdjust;
			break;
		case ControlHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		case ControlHudMenuAction::CycleCapHunter:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[0], CapHudColorName(0));
			rowColor = CapHudColor(kTeamCapHunter);
			break;
		case ControlHudMenuAction::CycleCapJockey:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[1], CapHudColorName(1));
			rowColor = CapHudColor(kTeamCapJockey);
			break;
		case ControlHudMenuAction::CycleCapSmoker:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[2], CapHudColorName(2));
			rowColor = CapHudColor(kTeamCapSmoker);
			break;
		case ControlHudMenuAction::CycleCapCharger:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[3], CapHudColorName(3));
			rowColor = CapHudColor(kTeamCapCharger);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (kControlHudMenuItems[i].action == ControlHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	footer();
}

template <class Line, class Rule, class Footer>
void RescueProgressHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cHudOff, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageRescueProgressHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_97dfa3cf, L"倒地救援  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::Text_b9874f05, L"有人倒地正在被救才显示，和队友血条里那条互不影响"), MenuHintGap());
	for (int i = 0; i < SinglePageMenuItemCount(kRescueProgressHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kRescueProgressHudMenuItems[i].action) {
		case PosScaleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_9aae33fe, L"[1] 显示救援 HUD %s"), MenuOnOff(g_optReviveHud));
			rowColor = MenuToggleRgb(g_optReviveHud);
			break;
		case PosScaleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_revHudScale, g_revHudFont);
			rowColor = cAdjust;
			break;
		case PosScaleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (kRescueProgressHudMenuItems[i].action == PosScaleHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	footer();
}

template <class Line, class Rule, class Footer>
void InteractHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cHudOff, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageInteractHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TextInteractHudPage, L"互动进度  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::TextInteractHudHint, L"    自己正在救人、治疗、灌油等互动时显示进度条与剩余秒数；未在互动时不显示"), MenuHintGap());
	for (int i = 0; i < SinglePageMenuItemCount(kInteractHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kInteractHudMenuItems[i].action) {
		case InteractHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::TextInteractHud, L"[1] 显示互动进度 HUD %s"), MenuOnOff(g_optInteractHud));
			rowColor = MenuToggleRgb(g_optInteractHud);
			break;
		case InteractHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::TextInteractHudScale, L"[2] 整体大小 【%d%%】  `-`/`=`"), g_interactHudScale);
			rowColor = cAdjust;
			break;
		case InteractHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		switch (kInteractHudMenuItems[i].action) {
		case InteractHudMenuAction::Toggle:
			y = SurfWrapDesign(y - 4, cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
			break;
		default:
			break;
		}
	}
	footer();
}

bool ControlHudMenuKey(int digit);
bool RescueProgressHudMenuKey(int digit);
bool InteractHudMenuKey(int digit);
bool SatelliteHudMenuAdjust(int dir);