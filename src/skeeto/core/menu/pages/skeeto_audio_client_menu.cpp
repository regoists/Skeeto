#include "menu/pages/skeeto_audio_client_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/audio.generated.h"
#include "clientux/system/skeeto_gun_feel.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "clientux/system/skeeto_dsp_lock.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_clientux_settings.h"

static bool AudioClientMenuKeyImpl(int digit, int dir);

bool AudioClientMenuAdjust(int direction) {
	if (g_menuPage == kMenuPageGunFeel) {
		if (MenuChoiceDigit()) AudioClientMenuKeyImpl(MenuChoiceDigit(), direction);
		return true;
	}
	return false;
}

bool AudioClientMenuKey(int digit) { return AudioClientMenuKeyImpl(digit, 0); }

static bool AudioClientMenuKeyImpl(int digit, int dir) {
	if (g_menuPage == kMenuPageGunFeel) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCombatVisual);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const GunFeelMenuItem* item = MenuRowAt(kGunFeelMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case GunFeelMenuAction::ToggleEnabled:
			AudioToggleGunFeel();
			break;
		case GunFeelMenuAction::CyclePreset:
			if (!dir) return MenuSelectChoice(digit);
			g_gunFeel.preset = MenuCycleWrap(g_gunFeel.preset, 0, GunFeelSettings::kLastPreset, dir);
			break;
		case GunFeelMenuAction::AdjustGain:
			if (!dir) return MenuSelectChoice(digit);
			g_gunFeel.gain = ClampAdd(g_gunFeel.gain, dir * 5, 0, 100);
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageDspLock) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSoundVolume);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const DspLockMenuItem* item = MenuRowAt(kDspLockMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case DspLockMenuAction::ToggleLock:
			AudioToggleDspLock();
			Log("menu: clientDspLock=%d", g_optClientDspLock ? 1 : 0);
			break;
		case DspLockMenuAction::ToggleOff:
			DspLockToggleOff();
			Log("menu: clientDspOff=%d", g_optClientDspOff ? 1 : 0);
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

void DspLockMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageDspLock) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_f4ca14f3, L"优化听声辨位  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_30e4c247, L"关闭空间混响与回声等环境音效果；关闭选项后恢复启用前的值。"), MenuHintGap());
	y += 4;
	for (int i = MenuRowBegin(kDspLockMenuItems, g_menuSub); i < MenuRowEnd(kDspLockMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kDspLockMenuItems[i].action) {
		case DspLockMenuAction::ToggleLock:
			swprintf_s(buf, 192, UiText(UiId::Text_3c038245, L"[1] 关闭空间混响与回声环境音 %s"),
			    MenuOnOff(g_optClientDspLock));
			rowColor = MenuToggleStyle(g_optClientDspLock);
			break;
		case DspLockMenuAction::ToggleOff:
			swprintf_s(buf, 192, UiText(UiId::Text_b93f7f8f, L"[2] 一并关闭整体音效处理 %s"),
			    MenuOnOff(g_optClientDspOff));
			rowColor = g_optClientDspLock ? MenuToggleStyle(g_optClientDspOff) : ui.cMuted;
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		if (kDspLockMenuItems[i].action == DspLockMenuAction::ToggleLock) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_807e1111,
			        L"    对应原版 dsp_volume 0。原版在切换环境（例如从室内走到室外）时会把它改回去，本选项会立即改回并保持关闭。"),
			    MenuHintGap());
			float dbgVal = 0.f;
			if (g_optClientDspLock && DspLockShowVolume(&dbgVal)) {
				swprintf_s(buf, 192, UiText(UiId::Text_fbf07a08, L"    当前 dsp_volume=%.3f%s"), (double)dbgVal,
				    dbgVal < 0.0005f ? L"" : UiText(UiId::Text_b6f11fd9, L"（未生效）"));
				ui.Line(y, dbgVal < 0.0005f ? MenuToggleStyle(true) : RGB(255, 80, 80), buf);
				y += lh;
			}
		} else if (kDspLockMenuItems[i].action == DspLockMenuAction::ToggleOff) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_12a07633,
			        L"    对应原版 dsp_off 1：在上一项的基础上把整体音效处理也一起关掉，效果更彻底；需先开启 [1]。"),
			    MenuHintGap());
			float dbgVal = 0.f;
			if (g_optClientDspLock && g_optClientDspOff && DspLockShowOff(&dbgVal)) {
				swprintf_s(buf, 192, UiText(UiId::Text_7571b721, L"    当前 dsp_off=%.3f%s"), (double)dbgVal,
				    dbgVal > 0.5f ? L"" : UiText(UiId::Text_b6f11fd9, L"（未生效）"));
				ui.Line(y, dbgVal > 0.5f ? MenuToggleStyle(true) : RGB(255, 80, 80), buf);
				y += lh;
			}
		}
	}
	ui.Footer();
}

void GunFeelMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageGunFeel) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::ScriptGunFeelTitle, L"枪声听感增强  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	static const UiTextEntry kPresets[] = {
	    {UiId::ScriptGunFeelPunch, L"冲击"},
	    {UiId::ScriptGunFeelLow, L"低频"},
	    {UiId::ScriptGunFeelTail, L"短尾"},
	    {UiId::ScriptGunFeelBright, L"亮瞬态"},
	};
	const int preset = GunFeelSettings::NormalizePreset(g_gunFeel.preset);
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::ScriptGunFeelHint,
	        L"    保留原版开火声，再叠一层明显变调的额外枪声。冲击更高，低频更沉，短尾会再跟一声，亮瞬态更尖。四种处理对所有枪相同。与「优化听声辨位」互斥，可与枪声房间混响同时开。默认关闭。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kGunFeelMenuItems, g_menuSub); i < MenuRowEnd(kGunFeelMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kGunFeelMenuItems[i].action) {
		case GunFeelMenuAction::ToggleEnabled:
			swprintf_s(buf, 192, UiText(UiId::ScriptGunFeelMaster, L"[1] 枪声听感增强 %s"),
			    MenuOnOff(g_optGunFeel));
			rowColor = MenuToggleStyle(g_optGunFeel);
			break;
		case GunFeelMenuAction::CyclePreset:
			swprintf_s(buf, 192, UiText(UiId::ScriptGunFeelPreset, L"[2] 处理方法 【%s】"),
			    UiText(kPresets[preset].id, kPresets[preset].chinese));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case GunFeelMenuAction::AdjustGain:
			swprintf_s(buf, 192, UiText(UiId::ScriptGunFeelGain, L"[3] 叠层强度 【%d%%】"), g_gunFeel.gain);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
	}
	ui.Footer();
}
