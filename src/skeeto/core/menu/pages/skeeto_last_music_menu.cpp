#include "menu/pages/skeeto_last_music_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/audio.generated.h"
#include "platform/skeeto_music_playback.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool LastMusicMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageLastMusic) return false;
	const auto* item = MenuRowAt(kLastMusicMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	switch (item->action) {
	case LastMusicMenuAction::CycleVolumeStep:
	case LastMusicMenuAction::CycleMode:
		if (LastMusicApplyMenuAction(item->action, direction)) SaveSettings();
		break;
	case LastMusicMenuAction::AdjustVolume:
	case LastMusicMenuAction::SelectNoticeSize:
		LastMusicAdjustSelected(direction);
		break;
	default: return false;
	}
	return true;
}

bool LastMusicMenuKey(int digit) {
	if (g_menuPage != kMenuPageLastMusic) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript);
		return true;
	}
	const LastMusicMenuItem* item = MenuRowAt(kLastMusicMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case LastMusicMenuAction::CycleVolumeStep:
	case LastMusicMenuAction::CycleMode:
	case LastMusicMenuAction::AdjustVolume:
	case LastMusicMenuAction::SelectNoticeSize:
		LastMusicApplyMenuAction(item->action);
		return MenuSelectChoice(digit);
	default: break;
	}
	if (LastMusicApplyMenuAction(item->action)) SaveSettings();
	return true;
}

void LastMusicMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageLastMusic) return;
	wchar_t buf[192]{};

	const auto music = LastMusicMenuOptions();
	swprintf_s(buf, 192, UiText(UiId::LastMusicTitle, L"检测到场上只剩一人自动播放雨爱  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48, lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kLastMusicMenuItems, g_menuSub); i < MenuRowEnd(kLastMusicMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kLastMusicMenuItems[i].action) {
		case LastMusicMenuAction::ToggleEnabled:
			swprintf_s(buf, 192, UiText(UiId::LastMusicEnabled, L"[1] 自动播放雨爱 %s"), MenuOnOff(music.enabled));
			rowColor = MenuToggleStyle(music.enabled);
			break;
		case LastMusicMenuAction::CycleMode:
			swprintf_s(buf, 192, UiText(UiId::LastMusicMode, L"[2] 触发模式 【%s】"),
			    LastMusicModeName(music.mode));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case LastMusicMenuAction::AdjustVolume:
			swprintf_s(buf, 192, UiText(UiId::LastMusicVolume, L"[3] 独立音量 【%d%%】 - / + 调节"), music.volume);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case LastMusicMenuAction::CycleVolumeStep:
			swprintf_s(buf, 192, UiText(UiId::LastMusicStep, L"[4] 音量步进 【%d%%】（1 / 5 / 10 / 20）"),
			    music.volumeStep);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case LastMusicMenuAction::RescanTrack:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::LastMusicReload, L"[5] 重新扫描指定音轨"), _TRUNCATE);
			break;
		case LastMusicMenuAction::ToggleAutoStop:
			swprintf_s(buf, 192, UiText(UiId::LastMusicAutoStop, L"[6] 条件不满足时自动停止 %s"),
			    MenuOnOff(music.autoStop));
			rowColor = MenuToggleStyle(music.autoStop);
			break;
		case LastMusicMenuAction::ToggleNotice:
			swprintf_s(buf, 192, UiText(UiId::LastMusicNoticeRow, L"[7] 会赢吗？ %s（5 秒）"),
			    MenuOnOff(music.notice));
			rowColor = MenuToggleStyle(music.notice);
			break;
		case LastMusicMenuAction::SelectNoticeSize:
			swprintf_s(buf, 192, UiText(UiId::LastMusicNoticeSize, L"[8] 提示大小 【%d%%】 - / + 调节"),
			    music.noticeScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case LastMusicMenuAction::SelectNoticePosition:
			wcsncpy_s(buf, _countof(buf),
			    UiText(UiId::LastMusicNoticePos, L"[9] 提示位置：方向键移动，Shift 加速；再按 9 重置"), _TRUNCATE);
			rowColor = !MenuChoiceDigit() && music.adjustSelection == 2 ? ui.cAdjust : ui.cText;
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
	}
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::LastMusicPathHint, L"音轨：sound\\skeeto\\the last man\\Rainie_Love.mp3，支持 GAME / VPK。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::LastMusicBehaviorHint,
	        L"存活包含倒地和挂边；未倒地排除这两种状态。自己模式只在剩下的是本机生还者时触发；排除本来只有一名生还者的情况。每秒检查一次，新触发只播放一遍；关闭自动停止则完整播放。独立音量不受分类音量总开关影响。"),
	    MenuHintGap());
	const int state = SkeetoLastMusicState();
	ui.Line(y, state < 0 ? ui.cMuted : ui.cHint,
	    UiText(state < 0    ? UiId::LastMusicMissing
	           : state == 1 ? UiId::LastMusicReady
	                        : UiId::LastMusicPreparing,
	        state < 0    ? L"音轨不可用，请安装文件后重新扫描。"
	        : state == 1 ? L"音轨已准备好。"
	                     : L"正在准备音轨。"));
	ui.Line(y + lh, ui.cHint, UiText(UiId::LastMusicFooter, L"数字选择，0 返回"));
}
