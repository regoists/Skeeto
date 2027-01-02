#include "menu/pages/skeeto_cfg_override_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/system.generated.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

static bool CfgOverrideMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageCfgOverride) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageClientConvenience);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CfgOverrideMenuItem* item = MenuRowAt(kCfgOverrideMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case CfgOverrideMenuAction::ToggleEnabled:
		CfgOvSetEnabled(!g_cfgOverride.enabled);
		break;
	case CfgOverrideMenuAction::CyclePreset:
		if (!dir) return MenuSelectChoice(digit);
		if (!CfgOvCycle(dir)) { EngClientCmd("play buttons/button10"); return true; }
		break;
	case CfgOverrideMenuAction::RescanPresets:
		CfgOvRescanPresets(CfgOvRescan::PreviewOnly);
		break;
	case CfgOverrideMenuAction::ApplyNow:
		if (!CfgOvApplyNow()) { EngClientCmd("play buttons/button10"); return true; }
		break;
	case CfgOverrideMenuAction::ToggleRestore:
		CfgOvToggleRestore();
		break;
	default:
		return false;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool CfgOverrideMenuKey(int digit) { return CfgOverrideMenuKeyImpl(digit, 0); }

bool CfgOverrideMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageCfgOverride) return false;
	if (MenuChoiceDigit()) CfgOverrideMenuKeyImpl(MenuChoiceDigit(), dir);
	return true;
}

void CfgOverrideMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCfgOverride) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::Text_78a4000b, L"Config Override 过关之后自动执行CFG文件  v%s"),
	    SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	CfgOvLoadPreviewIfNeeded();
	const int lh = MenuDesignLineH() + 4;
	int y = 52;
	for (int i = MenuRowBegin(kCfgOverrideMenuItems, g_menuSub); i < MenuRowEnd(kCfgOverrideMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kCfgOverrideMenuItems[i].action) {
		case CfgOverrideMenuAction::ToggleEnabled:
			swprintf_s(buf, 192, UiText(UiId::Text_10b4b817, L"[1] 启用过关自动执行 %s"),
			    MenuOnOff(g_cfgOverride.enabled));
			rowColor = MenuToggleStyle(g_cfgOverride.enabled);
			break;
		case CfgOverrideMenuAction::CyclePreset: {
			wchar_t presetW[80]{};
			if (g_cfgOverride.preset[0]) {
				MultiByteToWideChar(CP_UTF8, 0, g_cfgOverride.preset, -1, presetW, 80);
				presetW[79] = 0;
			} else {
				wcsncpy_s(presetW, UiText(UiId::Text_b22bcb72, L"(未发现)"), _TRUNCATE);
			}
			swprintf_s(buf, 192, UiText(UiId::Text_c7bd84a8, L"[2] 当前预设：%s"), presetW);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		}
		case CfgOverrideMenuAction::RescanPresets:
			swprintf_s(buf, 192, UiText(UiId::Text_74286f2a, L"[3] 重新扫描配置（发现 %d 套）"),
			    g_cfgPresets.count);
			break;
		case CfgOverrideMenuAction::ApplyNow:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_7e83357a, L"[4] 立即执行当前预设"), _TRUNCATE);
			break;
		case CfgOverrideMenuAction::ToggleRestore:
			swprintf_s(buf, 192, UiText(UiId::Text_e7f0cc90, L"[5] 过关前撤销旧预设写入 %s"),
			    MenuOnOff(g_cfgOverride.restore));
			rowColor = MenuToggleStyle(g_cfgOverride.restore);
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
	y += 2;
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_da2ac72c,
	        L"用法：把原版格式 cfg 放到 left4dead2/cfg/，文件名必须以 skeeto_ 开头，例如 skeeto_preset1.cfg、skeeto_fog.cfg。只认松散文件。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_eec98e86,
	        L"相对 autoexec.cfg：启动只跑一次；这里每个新章节都会再 exec 当前选中的那一套，局内可切换，也可 bind skt_cfg_next / skt_cfg_prev / skt_cfg_apply。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::Text_f302976d,
	        L"[5] 默认关：能跨章节留下的 cvar 会继续留下。开启后，过关执行前会先把本功能写过的旧预设项恢复。"),
	    MenuHintGap());
	if (g_cfgPresets.count <= 0) {
		y = SurfWrapDesign(y, RGB(255, 190, 80),
		    UiText(UiId::Text_80095b9a,
		        L"未找到 cfg/skeeto_*.cfg。请放入例如 cfg/skeeto_preset1.cfg 后按 [3] 重扫。"),
		    MenuHintGap());
	} else {
		if (!g_cfgOverride.enabled)
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_8ee82761, L"关闭时过关不会自动 exec；按 [2] 切换仍会立刻执行当前套。"),
			    MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::Text_04e2a1bf, L"当前文件预览（原样，最多 %d 行）："), kCfgOvMaxLines);
		ui.Line(y, ui.cSection, buf);
		y += lh;
		if (g_cfgPresets.lineCount <= 0) {
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_022dd99e, L"文件为空或读取失败。"), MenuHintGap());
		} else {
			const int maxShow = 8;
			for (int i = 0; i < g_cfgPresets.lineCount && i < maxShow; ++i) {
				wchar_t row[192]{};
				MultiByteToWideChar(CP_UTF8, 0, g_cfgPresets.lines[i], -1, row, 192);
				row[191] = 0;
				ui.Line(y, ui.cHint, row);
				y += MenuDesignLineH() + 2;
			}
			if (g_cfgPresets.lineCount > maxShow) {
				swprintf_s(buf, 192, UiText(UiId::Text_da83dde3, L"  ... 另有 %d 行未列出"),
				    g_cfgPresets.lineCount - maxShow);
				ui.Line(y, ui.cMuted, buf);
				y += lh;
			}
		}
	}
	ui.Footer();
}
