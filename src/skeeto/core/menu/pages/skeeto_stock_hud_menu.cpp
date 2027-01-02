#include "menu/pages/skeeto_stock_hud_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "shared/ui_ids/hud.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "hud/satellite/skeeto_stock_hud.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/shell/skeeto_menu_row.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"

bool StockHudMenuKey(int digit) {
	if (g_menuPage == kMenuPageHideVanillaHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const HideVanillaHudMenuItem* item = MenuRowAt(kHideVanillaHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case HideVanillaHudMenuAction::ToggleTeam: HudHideToggle(HudHidePart::Team); break;
		case HideVanillaHudMenuAction::ToggleWep: HudHideToggle(HudHidePart::Weapon); break;
		case HideVanillaHudMenuAction::TogglePickup: HudHideToggle(HudHidePart::Pickup); break;
		case HideVanillaHudMenuAction::ToggleProgress: HudHideToggle(HudHidePart::Progress); break;
		case HideVanillaHudMenuAction::ToggleTips: HudHideToggle(HudHidePart::Tips); break;
		case HideVanillaHudMenuAction::ToggleAllCore: HudHideToggle(HudHidePart::Core); break;
		default: return true;
		}
		SaveSettings();
		Log("menu: hudHide team=%d wep=%d pickup=%d progress=%d tips=%d",
			HudHideOptions().team ? 1 : 0, HudHideOptions().weapon ? 1 : 0, HudHideOptions().pickup ? 1 : 0,
			HudHideOptions().progress ? 1 : 0, HudHideOptions().tips ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageEmsHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const EmsHudMenuItem* item = MenuRowAt(kEmsHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (item->action != EmsHudMenuAction::ToggleHideScript) return true;
		HudHideSetScriptHidden(!HudHideOptions().script);
		SaveSettings();
		Log("menu: hudHideScript=%d", HudHideOptions().script ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

bool KillStreakHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageKillStreakHud) return false;
	const auto* selected = MenuRowAt(kKillStreakHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == KillStreakHudMenuAction::CycleWindow) {
		CycleKillStreakWindow(dir);
		KillStreakHudClear();
		SaveSettings();
	} else if (selected && selected->action == KillStreakHudMenuAction::CycleStyle) {
		CycleKillStreakHudStyle(dir);
		SaveSettings();
	} else if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0) {
		g_killStreakHudFontCount = ClampAdd(g_killStreakHudFontCount, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_killStreakCountFont = 0;
		HudClampFont(&g_killStreakHudFontCount);
		SaveSettings();
	} else if (MenuFontAdjustHeld()) {
		g_killStreakHudFontTitle = ClampAdd(g_killStreakHudFontTitle, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_killStreakTitleFont = 0;
		HudClampFont(&g_killStreakHudFontTitle);
		SaveSettings();
	} else {
		MenuBumpHudScale(g_killStreakHudScale, dir * kHudScaleStep);
	}
	return true;
}

bool KillStreakHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageKillStreakHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const KillStreakHudMenuItem* item = MenuRowAt(kKillStreakHudMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case KillStreakHudMenuAction::Toggle:
		g_optKillStreakHud = !g_optKillStreakHud;
		if (!g_optKillStreakHud) KillStreakHudClear();
		break;
	case KillStreakHudMenuAction::CycleWindow:
		return MenuSelectChoice(digit);
	case KillStreakHudMenuAction::ToggleSound:
		if (!g_optKillStreakSound) {
			if (!KillStreakSoundPick(false)) {
				Log("menu: no streak mp3 in sound/skeeto/streak");
				EngClientCmd("play buttons/button10");
				return true;
			}
			g_optKillStreakSound = true;
		} else {
			g_optKillStreakSound = false;
		}
		break;
	case KillStreakHudMenuAction::CycleSoundFile:
		if (!KillStreakSoundPick(true)) {
			Log("menu: no streak mp3 in sound/skeeto/streak");
			EngClientCmd("play buttons/button10");
			return true;
		}
		if (g_optKillStreakSound) PlayHitSound(g_killStreakSound);
		break;
	case KillStreakHudMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case KillStreakHudMenuAction::ResetPosition:
		KillStreakHudResetPos();
		Log("menu: kill streak hud pos reset");
		break;
	case KillStreakHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	default:
		return true;
	}
	SaveSettings();
	Log("menu: killStreakHud=%d window=%d sound=%d file=%s ox=%d oy=%d",
		g_optKillStreakHud ? 1 : 0, g_killStreakWindowSec, g_optKillStreakSound ? 1 : 0,
		g_killStreakSound, g_killStreakHudOffX, g_killStreakHudOffY);
	EngClientCmd("play buttons/button14");
	return true;
}

void KillStreakHudMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageKillStreakHud)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::Text_7f599218, L"特感连杀 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_50dac82e, L"两次特感击杀在设定窗口内视为连杀，第 3 杀起显示约 2 秒"), MenuHintGap());
	for (int i = MenuRowBegin(kKillStreakHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kKillStreakHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kKillStreakHudMenuItems[i].action) {
		case KillStreakHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_7401dcb2, L"[1] 显示特感连杀 HUD %s"),
			    MenuOnOff(g_optKillStreakHud));
			rowColor = MenuToggleStyle(g_optKillStreakHud);
			break;
		case KillStreakHudMenuAction::CycleWindow:
			if (g_killStreakWindowSec > 0)
				swprintf_s(buf, 192, UiText(UiId::Text_daec7718, L"[2] 连杀判定时间 【%d 秒】"),
				    g_killStreakWindowSec);
			else
				wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_2e314c4b, L"[2] 连杀判定时间 【无】"), _TRUNCATE);
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case KillStreakHudMenuAction::ToggleSound:
			swprintf_s(buf, 192, UiText(UiId::Text_f11ffb66, L"[3] 同步播放连杀音效 %s"),
			    MenuOnOff(g_optKillStreakSound));
			rowColor = MenuToggleStyle(g_optKillStreakSound);
			break;
		case KillStreakHudMenuAction::CycleSoundFile: {
			wchar_t soundW[128]{};
			MultiByteToWideChar(CP_UTF8, 0, KillStreakSoundDisplayName(), -1, soundW, 128);
			if (!soundW[0]) wcsncpy_s(soundW, UiText(UiId::NoSelection, L"未选择"), _TRUNCATE);
			swprintf_s(buf, 192, UiText(UiId::Text_19937804, L"[4] 连杀音效 【%s】"),
			    soundW[0] ? soundW : UiText(UiId::Text_3d33b46e, L"未选择"));
			rowColor = g_killStreakSound[0] ? ui.cText : ui.cMuted;
			break;
		}
		case KillStreakHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_0b10195e, L"[5] 整体 【%d%%】  `-`/`=`"), g_killStreakHudScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case KillStreakHudMenuAction::CycleStyle: {
			const int style = KillStreakHudStyle();
			const wchar_t* name = style == 1   ? UiText(UiId::InteractionTexture1, L"贴图样式 1")
			                      : style == 2 ? UiText(UiId::InteractionTexture2, L"贴图样式 2")
			                                   : UiText(UiId::WorldNoticeStyleClassic, L"原版绘制");
			swprintf_s(buf, 192, UiText(UiId::KillStreakHudStyleRow, L"[7] 显示样式 【%s】"), name);
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		}
		case KillStreakHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_95cf7b20, L"[6] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + (digit <= 2 ? 8 : 12);
		if (kKillStreakHudMenuItems[i].action == KillStreakHudMenuAction::AdjustScale) {
			swprintf_s(buf, 192,
			    UiText(UiId::Text_48b5fe2e,
			        L"    标题字号 【%d】 Shift/Ctrl+`-`/`=`  数字字号 【%d】 Ctrl+`-`/`=`"),
			    g_killStreakHudFontTitle, g_killStreakHudFontCount);
			ui.Line(y, ui.cAdjust, buf);
			y += lh + 8;
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"), MenuHintGap());
		} else if (kKillStreakHudMenuItems[i].action == KillStreakHudMenuAction::CycleSoundFile) {
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_f52ce0f2, L"    音效目录 sound\\skeeto\\streak\\*.mp3"), MenuHintGap());
		} else if (kKillStreakHudMenuItems[i].action == KillStreakHudMenuAction::CycleWindow) {
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_66b1aad3, L"    「无」表示不按时间中断连杀；HUD 与音效均默认关闭"),
			    MenuHintGap());
		}
	}
	ui.Footer();
}

void HideVanillaHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageHideVanillaHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_a80afaac, L"隐藏原版 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_bc725cc0, L"按块藏，互不影响。关某一项只把那一块还原"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_cb8bb06b, L"不会藏插件数字菜单（Admin Menu / 投票等）"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::Text_66542e2f, L"    纯原版 HUD 也能藏；若仍看得见，进图后关菜单等几秒再试"), MenuHintGap());
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kHideVanillaHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kHideVanillaHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kHideVanillaHudMenuItems[i].action) {
		case HideVanillaHudMenuAction::ToggleTeam:
			swprintf_s(buf, 192, UiText(UiId::Text_d85bfc98, L"[1] 队友框 / 血条 %s"),
			    MenuOnOff(HudHideOptions().team));
			rowColor = MenuToggleStyle(HudHideOptions().team);
			break;
		case HideVanillaHudMenuAction::ToggleWep:
			swprintf_s(buf, 192, UiText(UiId::Text_a00ff4f2, L"[2] 武器图标和弹药 %s"),
			    MenuOnOff(HudHideOptions().weapon));
			rowColor = MenuToggleStyle(HudHideOptions().weapon);
			break;
		case HideVanillaHudMenuAction::TogglePickup:
			swprintf_s(buf, 192, UiText(UiId::Text_17b4c466, L"[3] 雷达 / 速度表 / 计时器 %s"),
			    MenuOnOff(HudHideOptions().pickup));
			rowColor = MenuToggleStyle(HudHideOptions().pickup);
			break;
		case HideVanillaHudMenuAction::ToggleProgress:
			swprintf_s(buf, 192, UiText(UiId::Text_8941259e, L"[4] 进度条（治疗/救援/使用） %s"),
			    MenuOnOff(HudHideOptions().progress));
			rowColor = MenuToggleStyle(HudHideOptions().progress);
			break;
		case HideVanillaHudMenuAction::ToggleTips:
			swprintf_s(buf, 192, UiText(UiId::Text_c90536b7, L"[5] 提示条 %s"), MenuOnOff(HudHideOptions().tips));
			rowColor = MenuToggleStyle(HudHideOptions().tips);
			break;
		case HideVanillaHudMenuAction::ToggleAllCore: {
			const bool allOn = HudHideOptions().team && HudHideOptions().weapon && HudHideOptions().pickup;
			swprintf_s(buf, 192, UiText(UiId::Text_22ef69e5, L"[6] 全部%s"),
			    allOn ? UiText(UiId::Text_b09cdc0e, L"关闭") : UiText(UiId::Text_08c78382, L"开启"));
			rowColor = MenuToggleStyle(allOn);
			break;
		}
		default:
			buf[0] = L'\0';
			rowColor = RGB(128, 128, 128);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		switch (kHideVanillaHudMenuItems[i].action) {
		case HideVanillaHudMenuAction::ToggleTeam:
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_3d0700bc, L"    原版左下角自己和队友的血条框"),
			    MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleWep:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_2cf9f641, L"    只藏画面，数字键切枪 / 用道具不受影响"), MenuHintGap());
			break;
		case HideVanillaHudMenuAction::TogglePickup:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_4f6358ab, L"    藏 itempickup 里那一套（拾取提示会一起藏）"), MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleProgress:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_9b135a4f, L"    关闭时由套件的自身互动进度自动接管，开启则始终隐藏原版进度条。"),
			    MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleTips:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_ddaf15e1,
			        L"    仅藏操作键位提示/公告/队友危险/离开区域；不含游戏提示（惊扰女巫等），那种请在游戏设置关"),
			    MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleAllCore:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_484284f8, L"    只切换前三项；进度条/提示条请单独开"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void EmsHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageEmsHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_4208449e, L"隐藏 EMS 脚本 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_da71bd51, L"改版服用 EMS 脚本 HUD 强制画的白字（HudScriptedMode）"), MenuHintGap());
	y = SurfWrapDesign(y, RGB(128, 128, 128),
	    UiText(UiId::Text_02a480fa, L"不含：聊天、投票、Admin 菜单、原版血条/武器、SKT 自绘 HUD"), MenuHintGap());
	for (int i = MenuRowBegin(kEmsHudMenuItems, g_menuSub); i < MenuRowEnd(kEmsHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kEmsHudMenuItems[i].action) {
		case EmsHudMenuAction::ToggleHideScript:
			swprintf_s(buf, 192, UiText(UiId::Text_d7673bf6, L"[1] 隐藏 EMS 脚本 HUD %s"),
			    MenuOnOff(HudHideOptions().script));
			rowColor = MenuToggleStyle(HudHideOptions().script);
			break;
		default:
			buf[0] = L'\0';
			rowColor = RGB(128, 128, 128);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kEmsHudMenuItems[i].action == EmsHudMenuAction::ToggleHideScript)
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
	}
	ui.Footer();
}
