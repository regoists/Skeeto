#include "menu/pages/skeeto_satellite_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_cap_hud_settings.h"
#include "menu/pages/skeeto_interaction_style_menu.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_haz_hud.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_interact_hud.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "shared/skeeto_runtime.h"
#include "view/skeeto_xhair_palette.h"

bool ControlHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageControlHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ControlHudMenuItem* item = MenuRowAt(kControlHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ControlHudMenuAction::Toggle:
		g_capHudSettings.enabled = !g_capHudSettings.enabled;
		break;
	case ControlHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case ControlHudMenuAction::ResetPosition:
		CapHudResetPos();
		break;
	case ControlHudMenuAction::CycleCapHunter:
	case ControlHudMenuAction::CycleCapJockey:
	case ControlHudMenuAction::CycleCapSmoker:
	case ControlHudMenuAction::CycleCapCharger:
		return MenuSelectChoice(digit);
	default:
		return false;
		break;
	}
	ClampCapHud();
	SaveSettings();
	Log("menu: caphud=%d ox=%d oy=%d font=%d",
		g_capHudSettings.enabled ? 1 : 0, g_capHudSettings.offsetX, g_capHudSettings.offsetY, g_capHudSettings.font);
	EngClientCmd("play buttons/button14");
	return true;
}

bool RescueProgressHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageRescueProgressHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = MenuRowAt(kRescueProgressHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		g_optReviveHud = !g_optReviveHud;
		break;
	case PosScaleHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case PosScaleHudMenuAction::ResetPosition:
		ReviveHudResetPos();
		break;
	default:
		return false;
		break;
	}
	ClampReviveHud();
	SaveSettings();
	Log("menu: revivehud=%d ox=%d oy=%d font=%d",
		g_optReviveHud ? 1 : 0, g_revHudOffX, g_revHudOffY, g_revHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool InteractHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageInteractHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InteractHudMenuItem* item = MenuRowAt(kInteractHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InteractHudMenuAction::Toggle:
		g_optInteractHud = !g_optInteractHud;
		break;
	case InteractHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InteractHudMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case InteractHudMenuAction::ResetPosition:
		InteractHudResetPos();
		break;
	default:
		return false;
		break;
	}
	ClampInteractHud();
	SaveSettings();
	Log("menu: interacthud=%d ox=%d oy=%d font=%d scale=%d",
		g_optInteractHud ? 1 : 0, g_interactHudOffX, g_interactHudOffY,
		g_interactHudFont, g_interactHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

// WAVE4_CPP
static bool AdrenalineHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageAdrenalineHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const AdrenalineHudMenuItem* item = MenuRowAt(kAdrenalineHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case AdrenalineHudMenuAction::Toggle:
			g_optAdrenHud = !g_optAdrenHud;
			break;
		case AdrenalineHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case AdrenalineHudMenuAction::ResetPosition:
			AdrenHudResetPos();
			Log("menu: adrenhud pos reset");
			break;
		default:
			return true;
		}
		ClampAdrenHud();
		SaveSettings();
		Log("menu: adrenhud=%d ox=%d oy=%d font=%d",
			g_optAdrenHud ? 1 : 0, g_adrenHudOffX, g_adrenHudOffY, g_adrenHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

static bool ShoveHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageShoveHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ShoveHudMenuItem* item = MenuRowAt(kShoveHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case ShoveHudMenuAction::Toggle:
			g_optShoveHud = !g_optShoveHud;
			break;
		case ShoveHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case ShoveHudMenuAction::ToggleTexture:
			return MenuSelectChoice(digit);
		case ShoveHudMenuAction::ResetPosition:
			ShoveHudResetPos();
			Log("menu: shovehud pos reset");
			break;
		default:
			return true;
		}
		ClampShoveHud();
		SaveSettings();
		Log("menu: shovehud=%d ox=%d oy=%d font=%d",
			g_optShoveHud ? 1 : 0, g_shoveHudOffX, g_shoveHudOffY, g_shoveHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

static bool HazardHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageHazardHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const HazardHudMenuItem* item = MenuRowAt(kHazardHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case HazardHudMenuAction::ToggleMolotov:
			g_optHazMolotov = !g_optHazMolotov;
			if (!g_optHazMolotov) HazHudClearKind(kHazMolotov);
			break;
		case HazardHudMenuAction::ToggleBile:
			g_optHazBileJar = !g_optHazBileJar;
			if (!g_optHazBileJar) HazHudClearKind(kHazBileGround);
			break;
		case HazardHudMenuAction::ToggleSpitter:
			g_optHazSpitter = !g_optHazSpitter;
			if (!g_optHazSpitter) HazHudClearKind(kHazSpitGround);
			break;
		case HazardHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case HazardHudMenuAction::ResetPosition:
			HazHudResetPos();
			break;
		default:
			return true;
		}
		ClampHazHud();
		SaveSettings();
		Log("menu: haz mol=%d bile=%d spit=%d ox=%d oy=%d font=%d",
			g_optHazMolotov ? 1 : 0, g_optHazBileJar ? 1 : 0, g_optHazSpitter ? 1 : 0,
			g_hazHudOffX, g_hazHudOffY, g_hazHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

bool AdrenalineHudMenuKey(int digit) { return AdrenalineHudMenuKeyImpl(digit); }

bool ShoveHudMenuKey(int digit) { return ShoveHudMenuKeyImpl(digit); }

bool HazardHudMenuKey(int digit) { return HazardHudMenuKeyImpl(digit); }

static bool AdrenalineHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageAdrenalineHud) return false;

		if (MenuFontAdjustHeld()) {
			g_adrenHudFont = ClampAdd(g_adrenHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			AdrenHudInvalidateFont();
			ClampAdrenHud();
			SaveSettings();
		} else MenuBumpHudScale(g_adrenHudScale, dir * kHudScaleStep);
		return true;
}

static bool ShoveHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageShoveHud) return false;
	const auto* selected = MenuRowAt(kShoveHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == ShoveHudMenuAction::ToggleTexture) {
		g_shoveHudTexture = !g_shoveHudTexture;
		SaveSettings();
		return true;
	}

		if (MenuFontAdjustHeld()) {
			g_shoveHudFont = ClampAdd(g_shoveHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			ShoveHudInvalidateFont();
			ClampShoveHud();
			SaveSettings();
		} else MenuBumpHudScale(g_shoveHudScale, dir * kHudScaleStep);
		return true;
}

static bool HazardHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageHazardHud) return false;

		if (MenuFontAdjustHeld()) {
			g_hazHudFont = ClampAdd(g_hazHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			HazHudInvalidateFont();
			ClampHazHud();
			SaveSettings();
		} else MenuBumpHudScale(g_hazHudScale, dir * kHudScaleStep);
		return true;
}

// WAVE5_CPP
static bool FireGateHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageFireGateHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const FireGateHudMenuItem* item = MenuRowAt(kFireGateHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case FireGateHudMenuAction::Toggle:
		g_optFireGateHud = !g_optFireGateHud;
		break;
	case FireGateHudMenuAction::CycleSize:
		return MenuSelectChoice(digit);
	case FireGateHudMenuAction::ResetPosition:
		FireGateHudResetPos();
		break;
	case FireGateHudMenuAction::CycleSide:
		return MenuSelectChoice(digit);
	case FireGateHudMenuAction::ToggleReload:
		g_fireGateHudReload = !g_fireGateHudReload;
		break;
	case FireGateHudMenuAction::ToggleFire:
		g_fireGateHudFire = !g_fireGateHudFire;
		break;
	default:
		return false;
	}
	ClampFireGateHud();
	SaveSettings();
	Log("menu: firegatehud=%d ox=%d oy=%d size=%d side=%d",
		g_optFireGateHud ? 1 : 0, g_fireGateHudOffX, g_fireGateHudOffY, g_fireGateHudSize,
		g_fireGateHudSide);
	EngClientCmd("play buttons/button14");
	return true;
}

static bool FireGateHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageFireGateHud) return false;
	const auto* selected = MenuRowAt(kFireGateHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == FireGateHudMenuAction::CycleSide)
		g_fireGateHudSide = MenuCycleWrap(g_fireGateHudSide, 0, 3, dir);
	else
		g_fireGateHudSize = ClampAdd(g_fireGateHudSize, dir * 4, 36, 180);
	ClampFireGateHud();
	SaveSettings();
	return true;
}

bool FireGateHudMenuKey(int digit) { return FireGateHudMenuKeyImpl(digit); }

bool SatelliteHudMenuAdjust(int dir) {
	if (AdrenalineHudMenuAdjustImpl(dir)) return true;
	if (ShoveHudMenuAdjustImpl(dir)) return true;
	if (HazardHudMenuAdjustImpl(dir)) return true;
	if (FireGateHudMenuAdjustImpl(dir)) return true;
	if (g_menuPage == kMenuPageControlHud) {
		const auto* selected = MenuRowAt(kControlHudMenuItems, g_menuSub, MenuChoiceDigit());
		if (selected && selected->action >= ControlHudMenuAction::CycleCapHunter
			&& selected->action <= ControlHudMenuAction::CycleCapCharger) {
			const int slot = static_cast<int>(selected->action) - static_cast<int>(ControlHudMenuAction::CycleCapHunter);
			auto& color = g_capHudSettings.colors[slot];
			color = MenuCycleWrap(color, 0, kXhairColorCount - 1, dir);
			ClampCapHud();
			SaveSettings();
		} else if (MenuFontAdjustHeld()) {
			g_capHudSettings.font = ClampAdd(g_capHudSettings.font, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			CapHudInvalidateFont();
			ClampCapHud();
			SaveSettings();
		} else {
			g_capHudSettings.scale = ClampAdd(g_capHudSettings.scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			g_capHudSettings.scale = HudClampScale(g_capHudSettings.scale);
			SaveSettings();
		}
		return true;
	}
	if (g_menuPage == kMenuPageRescueProgressHud) {
		if (MenuFontAdjustHeld()) {
			g_revHudFont = ClampAdd(g_revHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			ReviveHudInvalidateFont();
			ClampReviveHud();
			SaveSettings();
		} else {
			g_revHudScale = ClampAdd(g_revHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			g_revHudScale = HudClampScale(g_revHudScale);
			SaveSettings();
		}
		return true;
	}
	if (g_menuPage == kMenuPageInteractHud) {
		const auto* selected = MenuRowAt(kInteractHudMenuItems, g_menuSub, MenuChoiceDigit());
		if (selected && selected->action == InteractHudMenuAction::CycleStyle)
			g_selfInteractionStyle = interaction_hud::NextStyle(g_selfInteractionStyle, dir);
		else
			g_interactHudScale = ClampAdd(g_interactHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		SaveSettings();
		return true;
	}
	return false;
}

void AdrenalineHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageAdrenalineHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_23f114dd, L"肾上腺素持续  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_f8a671d1, L"效果生效时才显示。安瓿液面跟剩余时间走"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kAdrenalineHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kAdrenalineHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kAdrenalineHudMenuItems[i].action) {
		case AdrenalineHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_60820404, L"[1] 显示肾上腺素 HUD %s"), MenuOnOff(g_optAdrenHud));
			rowColor = MenuToggleStyle(g_optAdrenHud);
			break;
		case AdrenalineHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_adrenHudScale, g_adrenHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case AdrenalineHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kAdrenalineHudMenuItems[i].action) {
		case AdrenalineHudMenuAction::Toggle:
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void InteractHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageInteractHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TextInteractHudPage, L"互动进度  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::TextInteractHudHint,
	        L"    自己正在救人、治疗、灌油等互动时显示进度条与剩余秒数；未在互动时不显示"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kInteractHudMenuItems, g_menuSub); i < MenuRowEnd(kInteractHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kInteractHudMenuItems[i].action) {
		case InteractHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::TextInteractHud, L"[1] 显示互动进度 HUD %s"),
			    MenuOnOff(g_optInteractHud));
			rowColor = MenuToggleStyle(g_optInteractHud);
			break;
		case InteractHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::TextInteractHudScale, L"[2] 整体大小 【%d%%】  `-`/`=`"),
			    g_interactHudScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case InteractHudMenuAction::CycleStyle:
			swprintf_s(buf, 192, L"[%d] %s [%s]", digit, UiText(UiId::InteractionBarStyle, L"进度条样式"),
			    InteractionStyleName(g_selfInteractionStyle));
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case InteractHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kInteractHudMenuItems[i].action) {
		case InteractHudMenuAction::Toggle:
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void ShoveHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageShoveHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_234be0da, L"推击冷却 / 疲劳  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_3729920e,
	        L"有惩罚或冷却时才显示。仍在自定义 HUD 原位置。左边是剩余次数，右边刻度是疲劳，底线是冷却。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kShoveHudMenuItems, g_menuSub); i < MenuRowEnd(kShoveHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kShoveHudMenuItems[i].action) {
		case ShoveHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_156ccf36, L"[1] 显示推击 HUD %s"), MenuOnOff(g_optShoveHud));
			rowColor = MenuToggleStyle(g_optShoveHud);
			break;
		case ShoveHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_shoveHudScale, g_shoveHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ShoveHudMenuAction::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::ShoveHudStyle, L"[4] 显示样式 %s"),
			    g_shoveHudTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
			                      : UiText(UiId::ShoveHudStyleDrawn, L"绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case ShoveHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kShoveHudMenuItems[i].action) {
		case ShoveHudMenuAction::Toggle:
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void RescueProgressHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageRescueProgressHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_97dfa3cf, L"倒地救援  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_b9874f05, L"有人倒地正在被救才显示，和队友血条里那条互不影响"), MenuHintGap());
	for (int i = MenuRowBegin(kRescueProgressHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kRescueProgressHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kRescueProgressHudMenuItems[i].action) {
		case PosScaleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_9aae33fe, L"[1] 显示救援 HUD %s"), MenuOnOff(g_optReviveHud));
			rowColor = MenuToggleStyle(g_optReviveHud);
			break;
		case PosScaleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_revHudScale, g_revHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case PosScaleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kRescueProgressHudMenuItems[i].action == PosScaleHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

void ControlHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageControlHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_7df5a6ec, L"被控信息  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_64ef1a27, L"有人被特感控住才显示。例：Ellis（2）被 Hunter 扑倒"), MenuHintGap());
	static const wchar_t* kCapMenuNames[4] = {L"Hunter", L"Jockey", L"Smoker", L"Charger"};
	for (int i = MenuRowBegin(kControlHudMenuItems, g_menuSub); i < MenuRowEnd(kControlHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kControlHudMenuItems[i].action) {
		case ControlHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_afae46e6, L"[1] 显示被控 HUD %s"),
			    MenuOnOff(g_capHudSettings.enabled));
			rowColor = MenuToggleStyle(g_capHudSettings.enabled);
			break;
		case ControlHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_capHudSettings.scale, g_capHudSettings.font);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ControlHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		case ControlHudMenuAction::CycleCapHunter:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[0],
			    CapHudColorName(0));
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ControlHudMenuAction::CycleCapJockey:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[1],
			    CapHudColorName(1));
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ControlHudMenuAction::CycleCapSmoker:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[2],
			    CapHudColorName(2));
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ControlHudMenuAction::CycleCapCharger:
			swprintf_s(buf, 192, UiText(UiId::Text_8429ffc1, L"[%d] %s 背景 【%s】"), digit, kCapMenuNames[3],
			    CapHudColorName(3));
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kControlHudMenuItems[i].action == ControlHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
		} else if (kControlHudMenuItems[i].action == ControlHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

void FireGateHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFireGateHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_015d6812, L"换弹 / 开火后摇环  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_8983866a, L"换弹或较长开火间隔时出现在准星旁。紫环=换弹，青环=下次开火"), MenuHintGap());
	for (int i = MenuRowBegin(kFireGateHudMenuItems, g_menuSub); i < MenuRowEnd(kFireGateHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kFireGateHudMenuItems[i].action) {
		case FireGateHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_e740f374, L"[1] 显示后摇环 %s"), MenuOnOff(g_optFireGateHud));
			rowColor = MenuToggleStyle(g_optFireGateHud);
			break;
		case FireGateHudMenuAction::CycleSize:
			swprintf_s(buf, 192, UiText(UiId::Text_aad393ab, L"[2] 半径 【%d】"), g_fireGateHudSize);
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case FireGateHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		case FireGateHudMenuAction::CycleSide:
			swprintf_s(buf, 192, UiText(UiId::Text_2283d23c, L"[4] 环位置 【%s】  下→上→左→右"),
			    FireGateHudSideLabel());
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case FireGateHudMenuAction::ToggleReload:
			swprintf_s(buf, 192, UiText(UiId::FireGateReloadToggle, L"[5] 换弹进度 %s"),
			    MenuOnOff(g_fireGateHudReload));
			rowColor = MenuToggleStyle(g_fireGateHudReload);
			break;
		case FireGateHudMenuAction::ToggleFire:
			swprintf_s(buf, 192, UiText(UiId::FireGateFireToggle, L"[6] 开火后摇 %s"),
			    MenuOnOff(g_fireGateHudFire));
			rowColor = MenuToggleStyle(g_fireGateHudFire);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kFireGateHudMenuItems[i].action == FireGateHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_16ad7ace, L"    方向键挪环心相对准星的偏移（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

void HazardHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageHazardHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_c1b19094, L"地面危险持续时间  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_0ce9617f, L"现场凭证条：地面危险生成后开始倒计时"),
	    MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 220, 80),
	    UiText(UiId::Text_567ea77b, L"    燃烧瓶和胆汁瓶须同时开启「投掷物落点预览」；酸液直接监听落地事件"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kHazardHudMenuItems, g_menuSub); i < MenuRowEnd(kHazardHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kHazardHudMenuItems[i].action) {
		case HazardHudMenuAction::ToggleMolotov:
			swprintf_s(buf, 192, UiText(UiId::Text_f84ea730, L"[1] 燃烧瓶地面倒计时 %s"),
			    MenuOnOff(g_optHazMolotov));
			rowColor = MenuToggleStyle(g_optHazMolotov);
			break;
		case HazardHudMenuAction::ToggleBile:
			swprintf_s(buf, 192, UiText(UiId::Text_5c2a7d50, L"[2] 胆汁瓶地面倒计时 %s"),
			    MenuOnOff(g_optHazBileJar));
			rowColor = MenuToggleStyle(g_optHazBileJar);
			break;
		case HazardHudMenuAction::ToggleSpitter:
			swprintf_s(buf, 192, UiText(UiId::Text_fada26cd, L"[3] Spitter 酸液倒计时 %s"),
			    MenuOnOff(g_optHazSpitter));
			rowColor = MenuToggleStyle(g_optHazSpitter);
			break;
		case HazardHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_026b97c8, L"[4] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_hazHudScale, g_hazHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case HazardHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_a45cebb1, L"[5] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kHazardHudMenuItems[i].action == HazardHudMenuAction::ToggleSpitter) {
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::Text_43628aae, L"    喷吐落地与 Spitter 死亡时生成的酸液都会计时"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}
