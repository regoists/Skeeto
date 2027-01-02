#include "menu/pages/skeeto_voice_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/interface.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_page.h"
#include "shared/skeeto_runtime.h"
#include "hud/satellite/skeeto_voice_hud.h"
#include "hud/satellite/skeeto_voice_hud_externs.h"

static bool VoiceHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageVoiceHud) return false;
		if (digit == 0) { MenuNavigate(kMenuPageCustomHudHub); EngClientCmd("play buttons/button11"); return true; }
		const VoiceHudMenuItem* item = MenuRowAt(kVoiceHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case VoiceHudMenuAction::Toggle:
			g_optVoiceHud = !g_optVoiceHud;
			if (!g_optVoiceHud) VoiceHudClear();
			break;
		case VoiceHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case VoiceHudMenuAction::ResetPosition:
			g_voiceHudAbs = false;
			g_voiceHudAlign = 4;
			g_voiceHudOffX = 0;
			g_voiceHudOffY = 0;
			break;
		default:
			return true;
		}
		ClampVoiceHud();
		SaveSettings();
		Log("menu: voiceHud=%d ox=%d oy=%d font=%d scale=%d",
			g_optVoiceHud ? 1 : 0, g_voiceHudOffX, g_voiceHudOffY,
			g_voiceHudFont, g_voiceHudScale);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

static bool BwSelfHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageBwSelfHud) return false;
		if (digit == 0) { MenuNavigate(kMenuPageCustomHudHub); EngClientCmd("play buttons/button11"); return true; }
		const BwSelfHudMenuItem* item = MenuRowAt(kBwSelfHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case BwSelfHudMenuAction::Toggle:
			g_optBwSelfHud = !g_optBwSelfHud;
			break;
		case BwSelfHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case BwSelfHudMenuAction::ToggleStyle:
			return MenuSelectChoice(digit);
		case BwSelfHudMenuAction::ResetPosition:
			BwSelfHudResetPos();
			break;
		default:
			return true;
		}
		ClampBwSelfHud();
		SaveSettings();
		Log("menu: bwSelfHud=%d ox=%d oy=%d scale=%d",
			g_optBwSelfHud ? 1 : 0, g_bwSelfHudOffX, g_bwSelfHudOffY,
			g_bwSelfHudScale);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

bool VoiceHudMenuKey(int digit) {
	if (VoiceHudMenuKeyImpl(digit)) return true;
	if (BwSelfHudMenuKeyImpl(digit)) return true;
	return false;
}

static bool VoiceHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageVoiceHud) return false;

		if (MenuFontAdjustHeld()) {
			g_voiceHudFont = ClampAdd(g_voiceHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			g_voiceHudLayoutFont = g_voiceHudFont;
			VoiceHudInvalidateFont();
			ClampVoiceHud();
			SaveSettings();
		} else MenuBumpHudScale(g_voiceHudScale, dir * kHudScaleStep);
		return true;
}

static bool BwSelfHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageBwSelfHud) return false;
	const auto* selected = MenuRowAt(kBwSelfHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == BwSelfHudMenuAction::ToggleStyle) {
		g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::SelfBlackWhite);
		SaveSettings();
		return true;
	}
	MenuBumpHudScale(g_bwSelfHudScale, dir * kHudScaleStep);
	return true;
}

bool VoiceHudMenuAdjust(int dir) {
	if (VoiceHudMenuAdjustImpl(dir)) return true;
	if (BwSelfHudMenuAdjustImpl(dir)) return true;
	return false;
}

void VoiceHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageVoiceHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_cafe7614, L"开麦提示 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_3b5bcc7a, L"自己按麦、队友按麦都会显示。原版同一套开麦状态，喇叭 + 玩家 ID，没有底框。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kVoiceHudMenuItems, g_menuSub); i < MenuRowEnd(kVoiceHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kVoiceHudMenuItems[i].action) {
		case VoiceHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_580cf7b3, L"[1] 显示开麦提示 HUD %s"), MenuOnOff(g_optVoiceHud));
			rowColor = MenuToggleStyle(g_optVoiceHud);
			break;
		case VoiceHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_21a3e2e2, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`"),
			    g_voiceHudScale, g_voiceHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case VoiceHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_3b22a7a9, L"[3] 复位位置（准星下方）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kVoiceHudMenuItems[i].action == VoiceHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}

void BwSelfHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageBwSelfHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::BwSelfHudPage, L"自己二倒黑白提示  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::BwSelfHudHint, L"    自己处于二倒黑白时显示裂心，恢复后消失；图标样式不影响队友提示。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kBwSelfHudMenuItems, g_menuSub); i < MenuRowEnd(kBwSelfHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kBwSelfHudMenuItems[i].action) {
		case BwSelfHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::BwSelfHudToggle, L"[1] 显示自己二倒黑白提示 HUD %s"),
			    MenuOnOff(g_optBwSelfHud));
			rowColor = MenuToggleStyle(g_optBwSelfHud);
			break;
		case BwSelfHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::BwSelfHudScale, L"[2] 整体 【%d%%】  `-`/`=`"), g_bwSelfHudScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case BwSelfHudMenuAction::ToggleStyle: {
			const bool texture =
			    (g_worldNoticeTextureStyles & WorldNoticeBadgeBit(WorldNoticeBadge::SelfBlackWhite)) != 0;
			const wchar_t* style = texture ? UiText(UiId::WorldNoticeStyleTexture, L"贴图")
			                               : UiText(UiId::WorldNoticeStyleClassic, L"原版绘制");
			swprintf_s(buf, 192, UiText(UiId::BwSelfHudIconStyle, L"[4] 图标样式 【%s】"), style);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		}
		case BwSelfHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::BwSelfHudResetPos, L"[3] 复位位置（准星下方）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kBwSelfHudMenuItems[i].action == BwSelfHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}
