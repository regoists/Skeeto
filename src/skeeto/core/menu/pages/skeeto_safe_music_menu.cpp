#include "menu/pages/skeeto_safe_music_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/audio.generated.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "platform/skeeto_music_playback.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool SafeMusicMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageSafeMusic) return false;
	const auto* item = MenuRowAt(kSafeMusicMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	switch (item->action) {
	case SafeMusicMenuAction::CycleVolumeStep:
	case SafeMusicMenuAction::ToggleRandom:
		if (SafeMusicApplyMenuAction(item->action, direction)) SaveSettings();
		break;
	case SafeMusicMenuAction::AdjustVolume:
		SafeMusicAdjustVolume(direction * SafeMusicOptions().volumeStep);
		break;
	default: return false;
	}
	return true;
}

bool SafeMusicMenuKey(int digit) {
	if (g_menuPage != kMenuPageSafeMusic && g_menuPage != kMenuPageSafeMusicList) return false;

	if (digit == 0) {
		MenuNavigate(g_menuPage == kMenuPageSafeMusicList ? kMenuPageSafeMusic : kMenuPageCombatVisual);
		SafeMusicLeaveMenu();
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (g_menuPage == kMenuPageSafeMusicList) {
		const int index = SafeMusicTrackIndexAt(g_menuSub, digit);
		if (index >= 0) {
			SafeMusicSelectTrack(index);
			MenuNavigate(kMenuPageSafeMusic);
			SaveSettings();
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	const SafeMusicMenuItem* item = MenuRowAt(kSafeMusicMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case SafeMusicMenuAction::OpenTrackList:
		MenuNavigate(kMenuPageSafeMusicList);
		break;
	default:
		break;
	}
	switch (item->action) {
	case SafeMusicMenuAction::CycleVolumeStep:
	case SafeMusicMenuAction::ToggleRandom:
	case SafeMusicMenuAction::AdjustVolume:
		return MenuSelectChoice(digit);
	default: break;
	}
	if (SafeMusicApplyMenuAction(item->action)) SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void SafeMusicMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSafeMusic && g_menuPage != kMenuPageSafeMusicList) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::SafeMusicTitle, L"安全屋结算音乐  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	wchar_t selected[256]{};
	const char* selectedName = SafeMusicSelectedTrack()[0] ? SafeMusicSelectedTrack()
	                           : SafeMusicCatalog().count  ? SafeMusicCatalog().names[0]
	                                                       : "";
	MultiByteToWideChar(CP_UTF8, 0, selectedName, -1, selected, 256);
	swprintf_s(buf, 192, UiText(UiId::SafeMusicCurrent, L"当前选中：%.120s"),
	    selected[0] ? selected : UiText(UiId::SafeMusicFirstTrack, L"列表第一首"));
	ui.Line(y, ui.cHint, buf);
	y += lh;
	if (g_menuPage == kMenuPageSafeMusic) {
		for (int i = MenuRowBegin(kSafeMusicMenuItems, g_menuSub); i < MenuRowEnd(kSafeMusicMenuItems, g_menuSub);
		    ++i) {
			const int digit = MenuRowDigit(i);
			MenuRowStyle rowColor = ui.cText;
			switch (kSafeMusicMenuItems[i].action) {
			case SafeMusicMenuAction::ToggleEnabled:
				swprintf_s(buf, 192, UiText(UiId::SafeMusicEnabled, L"[1] 自定义结算音乐 %s"),
				    MenuOnOff(SafeMusicOptions().enabled));
				rowColor = MenuToggleStyle(SafeMusicOptions().enabled);
				break;
			case SafeMusicMenuAction::ToggleRandom:
				swprintf_s(buf, 192, UiText(UiId::SafeMusicMode, L"[2] 播放模式 【%s】"),
				    SafeMusicOptions().random ? UiText(UiId::SafeMusicRandom, L"随机")
				                              : UiText(UiId::SafeMusicFixed, L"固定"));
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case SafeMusicMenuAction::OpenTrackList:
				swprintf_s(buf, 192, UiText(UiId::SafeMusicListEntry, L"[3] 音乐列表（%d 首）【进入设置】"),
				    SafeMusicCatalog().count);
				break;
			case SafeMusicMenuAction::AdjustVolume:
				swprintf_s(buf, 192, UiText(UiId::SafeMusicVolume, L"[4] 独立音量 【%d%%】 - / + 调节"),
				    SafeMusicOptions().volume);
				rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case SafeMusicMenuAction::CycleVolumeStep:
				swprintf_s(buf, 192, UiText(UiId::SafeMusicStep, L"[5] 音量步进 【%d%%】（1 / 5 / 10 / 20）"),
				    SafeMusicOptions().volumeStep);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case SafeMusicMenuAction::RescanTracks:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::SafeMusicReload, L"[6] 重新扫描音乐目录"), _TRUNCATE);
				break;
			case SafeMusicMenuAction::Preview:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::SafeMusicPreview, L"[7] 试听当前模式"), _TRUNCATE);
				break;
			case SafeMusicMenuAction::Stop:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::SafeMusicStop, L"[8] 停止播放"), _TRUNCATE);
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
		    UiText(UiId::SafeMusicFolderHint,
		        L"读取 sound/skeeto/safe/ 内 WAV、MP3，支持松散文件及已挂载 VPK。支持固定或随机播放；随机模式使用全部列表。关闭功能仍可在本页试听。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::SafeMusicBehaviorHint,
		        L"独立调节音量，不受游戏音乐音量和分类音量总开关影响。只替换安全屋过关音乐；未准备好时保留原声。"),
		    MenuHintGap());
		if (SafeMusicCatalog().failed)
			ui.Line(y, ui.cMuted, UiText(UiId::SafeMusicScanFailed, L"目录不可用；请放入文件后重新扫描。"));
		else if (!SafeMusicCatalog().count)
			ui.Line(y, ui.cMuted, UiText(UiId::SafeMusicEmpty, L"没有可播放的音乐。"));
		else if (SafeMusicCatalog().truncated)
			ui.Line(y, ui.cHint, UiText(UiId::SafeMusicTruncated, L"列表最多显示 128 首。"));
	} else {
		const int pages = MenuPageSubCount(kMenuPageSafeMusicList);
		if (g_menuSub >= pages) MenuNavigate(g_menuPage, pages - 1);
		for (int row = 0; row < kMenuItemsPerPage; ++row) {
			const int index = SafeMusicTrackIndexAt(g_menuSub, row + 1);
			if (index < 0) break;
			wchar_t name[256]{};
			MultiByteToWideChar(CP_UTF8, 0, SafeMusicCatalog().names[index], -1, name, 256);
			swprintf_s(buf, 192, UiText(UiId::SafeMusicTrackRow, L"[%d] %.130s %s"), row + 1, name,
			    !strcmp(SafeMusicCatalog().names[index], selectedName)
			        ? UiText(UiId::SafeMusicSelectedMark, L"【选中】")
			        : L"");
			ui.Line(y, ui.cText, buf);
			y += lh;
		}
		swprintf_s(buf, 192, UiText(UiId::SafeMusicPager, L"第 %d / %d 页；← / → 翻页，数字选中"), g_menuSub + 1,
		    pages);
		ui.Line(y, ui.cHint, buf);
	}
	ui.Footer();
}
