#pragma once
#include "menu/shell/skeeto_menu_page.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include <Windows.h>


#include "settings/skeeto_clientux_settings.h"
#include "clientux/music/skeeto_safe_music.h"
#include "clientux/music/skeeto_last_music.h"
#include "clientux/system/skeeto_sound_volume_defs.h"

int* SoundVolumePercentPtr(int menuSelection);
void MenuAdjustSoundVolume(int delta);
void MenuAdjustAudioMixerAux(int delta);
void CycleSoundVolStep(int dir);
struct SoundVolumeMenuItem {
	int settingIndex;
	UiId labelId;
	const wchar_t* label;
	UiId hintId;
	const wchar_t* hint;
};
enum class SoundVolumeAuxAction : unsigned char {
	OpenDspLock,
	AdjustHitFeedback,
	AdjustBackground,
	AdjustSafeMusic,
	AdjustLastMusic,
};
struct SoundVolumeAuxMenuItem {
	SoundVolumeAuxAction action;
	int selectionIndex;
	UiId labelId;
	const wchar_t* label;
	UiId hintId;
	const wchar_t* hint;
};
static constexpr SoundVolumeAuxMenuItem kSoundVolumeAuxMenuItems[] = {
	{SoundVolumeAuxAction::OpenDspLock, -1, UiId::SoundVolumeDspEntry, L"[1] 优化听声辨位 【进入设置】 %s", UiId::SoundVolumeDspEntryHint, L"    关闭空间混响与回声等环境音效果，让脚步和特感的声音更容易分辨。"},
	{SoundVolumeAuxAction::AdjustHitFeedback, 0, UiId::SoundVolumeHitSfx, L"[2] 命中反馈音量 【%d%%】", UiId::SoundVolumeHitSfxHint, L"    与命中反馈页同一项，用 - / + 调节。只影响命中反馈音效，不走分类音量总开关。"},
	{SoundVolumeAuxAction::AdjustBackground, 1, UiId::SoundVolumeBackground, L"[3] MP4背景音量 【%d%%】", UiId::SoundVolumeBackgroundHint, L"    与背景引擎使用同一设置和 ConVar；这里只调节数值，不会启动解码器或加载背景资源。"},
	{SoundVolumeAuxAction::AdjustSafeMusic, 2, UiId::SafeMusicMixerVolume, L"[4] 安全屋音乐音量 【%d%%】", UiId::SafeMusicMixerHint, L"独立音量与安全屋音乐页一致，使用该页的步进（默认 5%）。仅调节数值，不启用音乐。"},
	{SoundVolumeAuxAction::AdjustLastMusic, 3, UiId::LastMusicMixerVolume, L"[5] 雨爱音乐音量 【%d%%】", UiId::LastMusicMixerHint, L"与雨爱设置页共用音量和步进（默认 5%），调节不会启用播放。"},
};
static constexpr int SoundVolumeAuxMenuItemCount() {
	return static_cast<int>(sizeof(kSoundVolumeAuxMenuItems) / sizeof(kSoundVolumeAuxMenuItems[0]));
}
static constexpr bool SoundVolumeAuxMenuItemsValid() {
	if (SoundVolumeAuxMenuItemCount() != 5
		|| kSoundVolumeAuxMenuItems[0].action != SoundVolumeAuxAction::OpenDspLock
		|| kSoundVolumeAuxMenuItems[1].action != SoundVolumeAuxAction::AdjustHitFeedback
		|| kSoundVolumeAuxMenuItems[2].action != SoundVolumeAuxAction::AdjustBackground
		|| kSoundVolumeAuxMenuItems[3].action != SoundVolumeAuxAction::AdjustSafeMusic
		|| kSoundVolumeAuxMenuItems[4].action != SoundVolumeAuxAction::AdjustLastMusic
		|| kSoundVolumeAuxMenuItems[0].selectionIndex != -1
		|| kSoundVolumeAuxMenuItems[1].selectionIndex != 0
		|| kSoundVolumeAuxMenuItems[2].selectionIndex != 1
		|| kSoundVolumeAuxMenuItems[3].selectionIndex != 2
		|| kSoundVolumeAuxMenuItems[4].selectionIndex != 3) return false;
	return true;
}
static_assert(SoundVolumeAuxMenuItemsValid(), "sound auxiliary row order and selection mapping must stay aligned");
static const SoundVolumeAuxMenuItem* SoundVolumeAuxMenuItemAt(int row) {
	return row >= 0 && row < SoundVolumeAuxMenuItemCount() ? &kSoundVolumeAuxMenuItems[row] : nullptr;
}
static const SoundVolumeAuxMenuItem* SoundVolumeAuxItemForSelection(int selectionIndex) {
	for (int row = 0; row < SoundVolumeAuxMenuItemCount(); ++row) {
		const SoundVolumeAuxMenuItem* item = SoundVolumeAuxMenuItemAt(row);
		if (item && item->selectionIndex == selectionIndex) return item;
	}
	return nullptr;
}
static int SoundVolumeAuxSelectedStep(int selectionIndex) {
	const SoundVolumeAuxMenuItem* item = SoundVolumeAuxItemForSelection(selectionIndex);
	if (item && item->action == SoundVolumeAuxAction::AdjustSafeMusic) return SafeMusicOptions().volumeStep;
	if (item && item->action == SoundVolumeAuxAction::AdjustLastMusic) return LastMusicMenuOptions().volumeStep;
	return g_optClientSoundVolStep;
}
static constexpr int kSoundVolumeMainControlRows = 2;
static constexpr int kSoundVolumeFirstPageCount = kMenuItemsPerPage - kSoundVolumeMainControlRows;
static constexpr SoundVolumeMenuItem kSoundVolumeMenuItems[] = {
	{0, UiId::SoundVolumeGunfire, L"[3] 枪械开火声 【%d%%】", UiId::SoundVolumeGunfireHint, L"    各枪开火、榴弹炮发射、固定机枪。不含爆炸。"},
	{1, UiId::SoundVolumeHandling, L"[4] 武器操作声 【%d%%】", UiId::SoundVolumeHandlingHint, L"    换弹、拉栓、空仓、切枪。不含开火。"},
	{2, UiId::SoundVolumeMelee, L"[5] 近战声 【%d%%】", UiId::SoundVolumeMeleeHint, L"    刀、斧、球棒等挥砍和命中，以及推击命中。不含电锯。"},
	{3, UiId::SoundVolumeChainsaw, L"[6] 电锯 【%d%%】", UiId::SoundVolumeChainsawHint, L"    电锯启动、运转和命中。"},
	{4, UiId::SoundVolumeFootstep, L"[7] 脚步声 【%d%%】", UiId::SoundVolumeFootstepHint, L"    玩家脚步。不含语音和感染者。"},
	{5, UiId::SoundVolumeSurvivor, L"[8] 生还者语音 【%d%%】", UiId::SoundVolumeSurvivorHint, L"    生还者对白。不含挥砍和脚步。"},
	{6, UiId::SoundVolumeSpecial, L"[9] 特感 【%d%%】", UiId::SoundVolumeSpecialHint, L"    Hunter、Smoker、Boomer、Charger、Jockey、Spitter。不含 Tank / Witch。"},
	{7, UiId::SoundVolumeCommon, L"[1] 普通感染者 【%d%%】", UiId::SoundVolumeCommonHint, L"    普通感染者的叫声和动作。不含特感、Tank、Witch。"},
	{8, UiId::SoundVolumeTank, L"[2] Tank 【%d%%】", UiId::SoundVolumeTankHint, L"    Tank 的吼叫和攻击；Tank 脚步由脚步声音量控制。"},
	{9, UiId::SoundVolumeWitch, L"[3] Witch 【%d%%】", UiId::SoundVolumeWitchHint, L"    Witch 的哭声、惊吓和攻击。"},
	{10, UiId::SoundVolumeExplosion, L"[4] 爆炸 【%d%%】", UiId::SoundVolumeExplosionHint, L"    榴弹/土制爆炸、气罐等爆破。不含开火。"},
	{11, UiId::SoundVolumeThrowable, L"[5] 投掷物 【%d%%】", UiId::SoundVolumeThrowableHint, L"    火瓶、土制、胆汁的投掷、引信和燃烧。"},
	{12, UiId::SoundVolumeAmbient, L"[6] 环境与场景 【%d%%】", UiId::SoundVolumeAmbientHint, L"    环境、门、物理碰撞等场景声。不含音乐。"},
	{13, UiId::SoundVolumeUi, L"[7] UI / 菜单 【%d%%】", UiId::SoundVolumeUiHint, L"    菜单和界面按钮音。也会影响 Skeeto 自己的提示音。"},
	{14, UiId::SoundVolumeVehicle, L"[8] 载具 / 救援 【%d%%】", UiId::SoundVolumeVehicleHint, L"    直升机、飞机螺旋桨、船等载具与救援相关声。不含音乐轨。"},
	{15, UiId::SoundVolumeItem, L"[9] 物品拾取与使用 【%d%%】", UiId::SoundVolumeItemHint, L"    药、针、弹药盒等拾取与使用。手电点击仍可由闲置手电单独静音。"},
	{16, UiId::SoundVolumeScriptCue, L"[1] 弹药提示音 【%d%%】", UiId::SoundVolumeScriptCueHint, L"    空仓射击、低弹药点击、换弹弹匣落地共用。不含开火、抛壳和命中反馈。"},
};
static constexpr int SoundVolumeMenuItemCount() {
	return static_cast<int>(sizeof(kSoundVolumeMenuItems) / sizeof(kSoundVolumeMenuItems[0]));
}
static constexpr int SoundVolumeContentCount() {
	return SoundVolumeMenuItemCount() + SoundVolumeAuxMenuItemCount();
}
static constexpr int SoundVolumeMenuPageCount() {
	const int rest = SoundVolumeContentCount() - kSoundVolumeFirstPageCount;
	return 1 + (rest > 0 ? (rest + kMenuItemsPerPage - 1) / kMenuItemsPerPage : 0);
}
static constexpr int SoundVolumeContentIndex(int subpage, int row) {
	if (subpage < 0 || row < 0 || row >= kMenuItemsPerPage || subpage >= SoundVolumeMenuPageCount())
		return -1;
	const int index = subpage == 0
		? (row < kSoundVolumeMainControlRows ? -1 : row - kSoundVolumeMainControlRows)
		: kSoundVolumeFirstPageCount + (subpage - 1) * kMenuItemsPerPage + row;
	return index >= 0 && index < SoundVolumeContentCount() ? index : -1;
}
static constexpr bool SoundVolumeMenuItemsValid() {
	if (SoundVolumeMenuItemCount() != kSoundVolumeSliderCount) return false;
	if (kSoundVolumeMainControlRows + kSoundVolumeFirstPageCount != kMenuItemsPerPage) return false;
	for (int i = 0; i < SoundVolumeMenuItemCount(); ++i)
		if (kSoundVolumeMenuItems[i].settingIndex != i) return false;
	const int pages = SoundVolumeMenuPageCount();
	if (pages < 1) return false;
	for (int page = 0; page < pages - 1; ++page) {
		const int firstRow = page == 0 ? kSoundVolumeMainControlRows : 0;
		for (int row = firstRow; row < kMenuItemsPerPage; ++row)
			if (SoundVolumeContentIndex(page, row) < 0) return false;
	}
	bool lastHasRow = false;
	for (int row = 0; row < kMenuItemsPerPage; ++row)
		if (SoundVolumeContentIndex(pages - 1, row) >= 0) lastHasRow = true;
	return lastHasRow;
}
static_assert(SoundVolumeMenuItemsValid(), "sound volume menu setting order needs review");
static const SoundVolumeMenuItem* SoundVolumeMenuItemAt(int subpage, int row) {
	const int index = SoundVolumeContentIndex(subpage, row);
	return index >= 0 && index < SoundVolumeMenuItemCount() ? &kSoundVolumeMenuItems[index] : nullptr;
}
static const SoundVolumeAuxMenuItem* SoundVolumeAuxMenuItemAt(int subpage, int row) {
	const int index = SoundVolumeContentIndex(subpage, row) - SoundVolumeMenuItemCount();
	return index >= 0 && index < SoundVolumeAuxMenuItemCount() ? &kSoundVolumeAuxMenuItems[index] : nullptr;
}
static bool SoundVolumeSelectionVisible(int subpage, int settingIndex) {
	for (int row = 0; row < kMenuItemsPerPage; ++row) {
		const SoundVolumeMenuItem* item = SoundVolumeMenuItemAt(subpage, row);
		if (item && item->settingIndex == settingIndex) return true;
	}
	return false;
}
static bool SoundVolumeAuxSelectionVisible(int subpage, int selectionIndex) {
	if (selectionIndex < 0) return false;
	for (int row = 0; row < kMenuItemsPerPage; ++row) {
		const SoundVolumeAuxMenuItem* item = SoundVolumeAuxMenuItemAt(subpage, row);
		if (item && item->selectionIndex == selectionIndex) return true;
	}
	return false;
}



extern int g_soundVolumeMenuSel;
extern int g_soundVolumeAuxSel;

bool SoundVolumeMenuKey(int digit);
bool SoundVolumeMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void SoundVolumeMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageSoundVolume) return;
	wchar_t buf[192]{};
	const int subN = MenuPageSubCount(kMenuPageSoundVolume);
swprintf_s(buf, 192, UiText(UiId::SoundVolumeTitle, L"更强大的音量调节系统 (%d/%d)  v%s"),
	g_menuSub + 1, subN, SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
y = SurfWrapDesign(y, RGB(255, 220, 80),
	UiText(UiId::SoundVolumeEngineCapNote, L"由于引擎限制暂无法做到100%以上的调节。但是可以通过拉高游戏音量并降低其他不想要的音量来达到提高某一项音量凸出感的效果。"), MenuHintGap());
if (g_menuSub == 0) {
	swprintf_s(buf, 192, UiText(UiId::SoundVolumeMaster, L"[1] 分类音量调节（总开关） %s"), onoff(g_optClientSoundVolume));
	line(y, col(g_optClientSoundVolume), buf);
	y += lh;
	y = SurfWrapDesign(y, cHint,
		UiText(UiId::SoundVolumeMasterHint, L"    只控制各页的分类音量。关闭后这些声音保持原样。不影响听声辨位、命中反馈、背景和音乐。"), MenuHintGap());
	swprintf_s(buf, 192, UiText(UiId::SoundVolumeStep, L"[2] 音量调节步进 【%d%%】"), g_optClientSoundVolStep);
	line(y, cText, buf);
	y += lh;
	y = SurfWrapDesign(y, cHint,
		UiText(UiId::SoundVolumeStepHint, L"    按数字切换：1% / 5% / 10% / 20%，默认 1%。分类音量、主菜单 UI 音量与本模块内命中反馈音量共用。"), MenuHintGap());
}
bool sawSlider = false;
for (int row = g_menuSub == 0 ? kSoundVolumeMainControlRows : 0; row < kMenuItemsPerPage; ++row) {
	const SoundVolumeMenuItem* item = SoundVolumeMenuItemAt(g_menuSub, row);
	const SoundVolumeAuxMenuItem* aux = SoundVolumeAuxMenuItemAt(g_menuSub, row);
	if (!item && !aux) break;
	if (item) {
		sawSlider = true;
		int* value = SoundVolumePercentPtr(item->settingIndex);
		swprintf_s(buf, 192, UiText(item->labelId, item->label), value ? *value : 100);
		MenuRenumberItem(buf, _countof(buf), row + 1);
		line(y, MenuAdjustLabel(buf, _countof(buf), item->settingIndex == g_soundVolumeMenuSel, cAdjust), buf);
	} else {
		switch (aux->action) {
		case SoundVolumeAuxAction::OpenDspLock:
			swprintf_s(buf, 192, UiText(aux->labelId, aux->label), onoff(g_optClientDspLock));
			break;
		case SoundVolumeAuxAction::AdjustHitFeedback:
			swprintf_s(buf, 192, UiText(aux->labelId, aux->label), g_optSfxVol);
			break;
		case SoundVolumeAuxAction::AdjustBackground:
			swprintf_s(buf, 192, UiText(aux->labelId, aux->label), g_backgroundVolume);
			break;
		case SoundVolumeAuxAction::AdjustSafeMusic:
			swprintf_s(buf, 192, UiText(aux->labelId, aux->label), SafeMusicOptions().volume);
			break;
		case SoundVolumeAuxAction::AdjustLastMusic:
			swprintf_s(buf, 192, UiText(aux->labelId, aux->label), LastMusicMenuOptions().volume);
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		MenuRenumberItem(buf, _countof(buf), row + 1);
		const COLORREF color = aux->selectionIndex >= 0
			? MenuAdjustLabel(buf, _countof(buf), aux->selectionIndex == g_soundVolumeAuxSel, cAdjust)
			: cText;
		line(y, color, buf);
	}
	y += lh;
	y = SurfWrapDesign(y, cHint, UiText(item ? item->hintId : aux->hintId, item ? item->hint : aux->hint), MenuHintGap());
}
if (sawSlider) {
	y = SurfWrapDesign(y, cAdjust,
		UiText(UiId::SoundVolumeHint, L"音量范围 0% 到 100%。再按已选数字回到 100%。需先打开分类音量总开关。"), MenuHintGap());
}
if (g_menuSub == 0) {
	y = SurfWrapDesign(y, cHint,
		UiText(UiId::SoundVolumeHubHint, L"→ 继续后面的音量项。听声辨位、命中反馈、背景和音乐跟在分类音量后面。"), MenuHintGap());
	y = SurfWrapDesign(y, cHint,
		UiText(UiId::SoundVolumeModHint, L"同一路径替换过的工坊音效会一起变；改到别的目录则不会。"), MenuHintGap());
}
MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
if (!g_menuLayoutDry) {
	const wchar_t* tip = (g_menuSub <= 0)
		? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
		: (g_menuSub >= subN - 1
			? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
			: UiText(UiId::Text_240b755c, L"←/→ 翻页（方向键）"));
	static unsigned long s_soundVolTipFont = 0;
	static int s_soundVolTipFontEpoch = 0;
	const unsigned long useFont = MenuOutlineTipFont(&s_soundVolTipFont, &s_soundVolTipFontEpoch);
	const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
	const int tipX = MenuSx(14);
	const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
	int drawX = tipX;
	const int tipW = SurfTextWFont(useFont, tip);
	if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
	if (drawX < tipX) drawX = tipX;
	SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
}
footerNav();

}
