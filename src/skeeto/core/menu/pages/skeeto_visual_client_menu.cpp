#include "menu/pages/skeeto_visual_client_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/client.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "clientux/system/skeeto_spotlight.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "settings/skeeto_clientux_settings.h"
#include "menu/shell/skeeto_menu_row.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_client_visual_settings.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_force_cvars.h"

static COLORREF SpotlightSwatch(SpotlightColor color) {
	return RGB(color.r, color.g, color.b);
}

bool VisualClientMenuKey(int digit) {
	if (g_menuPage == kMenuPageColorCorrection) {
		if (digit == 0) {
			MenuNavigate(kMenuPageForceCvar);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ColorCorrectionMenuItem* item = MenuRowAt(kColorCorrectionMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ColorCorrectionMenuAction::ToggleAll:
			g_optClientDisableColorCorrection = !g_optClientDisableColorCorrection;
			break;
		case ColorCorrectionMenuAction::ToggleEntities:
			g_optClientDisableColorCorrectionEntities = !g_optClientDisableColorCorrectionEntities;
			break;
		default:
			return true;
		}
		ClientUxApplyForceCvars(true);
		SaveSettings();
		Log("menu: colorCorrection all=%d entities=%d",
			g_optClientDisableColorCorrection ? 1 : 0,
			g_optClientDisableColorCorrectionEntities ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageSpotlightVision) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCombatVisual);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const SpotlightVisionMenuItem* item = MenuRowAt(kSpotlightVisionMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case SpotlightVisionMenuAction::Toggle:
			SpotlightVisionToggle();
			break;
		case SpotlightVisionMenuAction::SelectBrightness:
			SpotlightVisionSelect(SpotlightControl::Brightness);
			break;
		case SpotlightVisionMenuAction::SelectRadius:
			SpotlightVisionSelect(SpotlightControl::Radius);
			break;
		case SpotlightVisionMenuAction::SelectColorR:
			SpotlightVisionSelect(SpotlightControl::Red);
			break;
		case SpotlightVisionMenuAction::SelectColorG:
			SpotlightVisionSelect(SpotlightControl::Green);
			break;
		case SpotlightVisionMenuAction::SelectColorB:
			SpotlightVisionSelect(SpotlightControl::Blue);
			break;
		case SpotlightVisionMenuAction::PresetNatural:
			SpotlightVisionApplyColor(kSpotlightNatural);
			break;
		case SpotlightVisionMenuAction::PresetWarm:
			SpotlightVisionApplyColor(kSpotlightWarm);
			break;
		case SpotlightVisionMenuAction::PresetCool:
			SpotlightVisionApplyColor(kSpotlightCool);
			break;
		default:
			return true;
		}
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

void ColorCorrectionMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageColorCorrection) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_15768c46, L"强制移除地图狗屎滤镜  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_f1a7ad42, L"以下项目可分别启用，关闭后恢复启用前的设置。过关时会重新应用。"),
	    MenuHintGap());
	y += 4;
	for (int i = MenuRowBegin(kColorCorrectionMenuItems, g_menuSub);
	    i < MenuRowEnd(kColorCorrectionMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kColorCorrectionMenuItems[i].action) {
		case ColorCorrectionMenuAction::ToggleAll:
			swprintf_s(buf, 192, UiText(UiId::Text_4300f822, L"[1] 禁用所有色彩校正 %s"),
			    MenuOnOff(g_optClientDisableColorCorrection));
			rowColor = MenuToggleStyle(g_optClientDisableColorCorrection);
			break;
		case ColorCorrectionMenuAction::ToggleEntities:
			swprintf_s(buf, 192, UiText(UiId::Text_784cf076, L"[2] 仅禁用地图内的色彩校正实体 %s"),
			    MenuOnOff(g_optClientDisableColorCorrectionEntities));
			rowColor = MenuToggleStyle(g_optClientDisableColorCorrectionEntities);
			break;
		default:
			buf[0] = L'\0';
			rowColor = RGB(128, 128, 128);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		if (kColorCorrectionMenuItems[i].action == ColorCorrectionMenuAction::ToggleAll)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_a9b7c73d, L"    同时移除地图偏色滤镜、地图实体色彩校正、二倒黑白等。"),
			    MenuHintGap());
		else if (kColorCorrectionMenuItems[i].action == ColorCorrectionMenuAction::ToggleEntities)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_9582d285,
			        L"    例如：地图内不同区域或者不同剧情阶段的滤镜控制，针对具体的地图内实体。"),
			    MenuHintGap());
	}
	ui.Footer();
}

void SpotlightVisionMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSpotlightVision) return;
	const SpotlightBeam& beam = g_spotlight.beam;
	wchar_t buf[192]{};
	ui.Line(10, ui.cTitle, UiText(UiId::Text_cd705db6, L"聚光灯夜视"));
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, RGB(255, 56, 56),
	    UiText(UiId::Text_37077535, L"现版本采用全向动态光源实现，动态光源的性能不好，只建议高配电脑使用此选项。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 190, 70),
	    UiText(UiId::Text_fa7a650b, L"选择参数后用 - / + 实时调节；所有数值均有安全上下限。"), MenuHintGap());
	y += 4;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kSpotlightVisionMenuItems, g_menuSub);
	    i < MenuRowEnd(kSpotlightVisionMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kSpotlightVisionMenuItems[i].action) {
		case SpotlightVisionMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_9d962b16, L"[1] 聚光灯夜视 %s"),
			    MenuOnOff(g_spotlight.enabled));
			rowColor = MenuToggleStyle(g_spotlight.enabled);
			break;
		case SpotlightVisionMenuAction::SelectBrightness:
			swprintf_s(buf, 192, UiText(UiId::Text_89e8fe9b, L"[2] %s亮度 【%d%%】"),
			    g_spotlight.selected == SpotlightControl::Brightness ? L"▶ " : L"", beam.brightnessPct);
			rowColor = RGB(255, 230, 150);
			break;
		case SpotlightVisionMenuAction::SelectRadius:
			swprintf_s(buf, 192, UiText(UiId::Text_7df2f610, L"[3] %s光圈范围 【%d units】"),
			    g_spotlight.selected == SpotlightControl::Radius ? L"▶ " : L"", beam.radius);
			rowColor = RGB(180, 220, 255);
			break;
		case SpotlightVisionMenuAction::SelectColorR:
			swprintf_s(buf, 192, UiText(UiId::Text_9ffd8f3d, L"[4] %s红色 R 【%d】"),
			    g_spotlight.selected == SpotlightControl::Red ? L"▶ " : L"", beam.color.r);
			rowColor = RGB(255, 100, 100);
			break;
		case SpotlightVisionMenuAction::SelectColorG:
			swprintf_s(buf, 192, UiText(UiId::Text_b3e4bae4, L"[5] %s绿色 G 【%d】"),
			    g_spotlight.selected == SpotlightControl::Green ? L"▶ " : L"", beam.color.g);
			rowColor = RGB(100, 255, 140);
			break;
		case SpotlightVisionMenuAction::SelectColorB:
			swprintf_s(buf, 192, UiText(UiId::Text_1a05a889, L"[6] %s蓝色 B 【%d】"),
			    g_spotlight.selected == SpotlightControl::Blue ? L"▶ " : L"", beam.color.b);
			rowColor = RGB(110, 170, 255);
			break;
		case SpotlightVisionMenuAction::PresetNatural:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_6a7d6f80, L"[7] 自然白预设"), _TRUNCATE);
			rowColor = SpotlightSwatch(kSpotlightNatural);
			break;
		case SpotlightVisionMenuAction::PresetWarm:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_4372f4b3, L"[8] 暖白预设"), _TRUNCATE);
			rowColor = SpotlightSwatch(kSpotlightWarm);
			break;
		case SpotlightVisionMenuAction::PresetCool:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_1ed0f986, L"[9] 冷白预设"), _TRUNCATE);
			rowColor = SpotlightSwatch(kSpotlightCool);
			break;
		default:
			buf[0] = L'\0';
			rowColor = RGB(128, 128, 128);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + MenuHintGap();
	}
	y += 4;
	y = SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::Text_f3f26485, L"指令：skeeto_spotlight_brightness 20~200；skeeto_spotlight_radius 250~1200"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::Text_60bed6fb, L"精确调色：skeeto_spotlight_color R G B（例如 235 240 230）"), MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 205, 55),
	    UiText(UiId::Text_013c78ba, L"控制台 bind xxx skeeto_spotlight 可以把此功能绑定到自定义按键。"),
	    MenuHintGap());
	SurfWrapDesign(y, RGB(255, 205, 55),
	    UiText(UiId::Text_1d0457d9, L"全向光照会增加渲染负担；当前优化为只照亮世界，不再逐个动态照亮角色模型。"),
	    MenuHintGap());
	ui.Footer();
}
