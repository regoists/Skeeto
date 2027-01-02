#include "menu/pages/skeeto_sound_volume_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/audio.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "shared/skeeto_bounded_step.h"
#include "ui_main/skeeto_background_controls.h"
#include "settings/skeeto_background_settings.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "clientux/music/skeeto_safe_music.h"
#include "clientux/music/skeeto_last_music.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_layout.h"

namespace {

struct SoundVolumeMenuItem {
	int settingIndex;
	UiToken labelId;
	const wchar_t* label;
	UiToken hintId;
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
	UiToken labelId;
	const wchar_t* label;
	UiToken hintId;
	const wchar_t* hint;
};
constexpr SoundVolumeAuxMenuItem kSoundVolumeAuxMenuItems[] = {
	{SoundVolumeAuxAction::OpenDspLock, UiId::SoundVolumeDspEntry, L"[1] 优化听声辨位 【进入设置】 %s", UiId::SoundVolumeDspEntryHint, L"    关闭空间混响与回声等环境音效果，让脚步和特感的声音更容易分辨。"},
	{SoundVolumeAuxAction::AdjustHitFeedback, UiId::SoundVolumeHitSfx, L"[2] 命中反馈音量 【%d%%】", UiId::SoundVolumeHitSfxHint, L"    与命中反馈页同一项，用 - / + 调节。只影响命中反馈音效，不走分类音量总开关。"},
	{SoundVolumeAuxAction::AdjustBackground, UiId::SoundVolumeBackground, L"[3] MP4背景音量 【%d%%】", UiId::SoundVolumeBackgroundHint, L"    与背景引擎使用同一设置和 ConVar；这里只调节数值，不会启动解码器或加载背景资源。"},
	{SoundVolumeAuxAction::AdjustSafeMusic, UiId::SafeMusicMixerVolume, L"[4] 安全屋音乐音量 【%d%%】", UiId::SafeMusicMixerHint, L"独立音量与安全屋音乐页一致，使用该页的步进（默认 5%）。仅调节数值，不启用音乐。"},
	{SoundVolumeAuxAction::AdjustLastMusic, UiId::LastMusicMixerVolume, L"[5] 雨爱音乐音量 【%d%%】", UiId::LastMusicMixerHint, L"与雨爱设置页共用音量和步进（默认 5%），调节不会启用播放。"},
};
constexpr bool SoundVolumeAuxMenuItemsValid() {
	bool seen[static_cast<int>(SoundVolumeAuxAction::AdjustLastMusic) + 1]{};
	if (_countof(kSoundVolumeAuxMenuItems) != _countof(seen)) return false;
	for (const auto& row : kSoundVolumeAuxMenuItems) {
		const int id = static_cast<int>(row.action);
		if (id >= (int)_countof(seen) || seen[id]) return false;
		seen[id] = true;
	}
	return true;
}
static_assert(SoundVolumeAuxMenuItemsValid(), "invalid auxiliary sound selection");
// The first page starts with these control rows; sliders and aux entries follow.
enum class SoundVolumeControlAction : unsigned char { ToggleMaster, CycleStep };
struct SoundVolumeControlMenuItem { SoundVolumeControlAction action; };
constexpr SoundVolumeControlMenuItem kSoundVolumeControlMenuItems[] = {
	{SoundVolumeControlAction::ToggleMaster}, {SoundVolumeControlAction::CycleStep},
};
constexpr int kSoundVolumeMainControlRows = (int)_countof(kSoundVolumeControlMenuItems);
constexpr SoundVolumeMenuItem kSoundVolumeMenuItems[] = {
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

constexpr int kCategoryCount = (int)_countof(kSoundVolumeMenuItems);
constexpr int kContentCount = kCategoryCount + (int)_countof(kSoundVolumeAuxMenuItems);
constexpr int kPageCount = MenuRowPagesFor(kSoundVolumeMainControlRows + kContentCount);

constexpr bool SoundVolumeMenuItemsValid() {
	if (kCategoryCount != kSoundVolumeSliderCount || kSoundVolumeMainControlRows > kMenuItemsPerPage)
		return false;
	bool seen[kSoundVolumeSliderCount]{};
	for (const auto& row : kSoundVolumeMenuItems) {
		if (row.settingIndex < 0 || row.settingIndex >= kSoundVolumeSliderCount || seen[row.settingIndex]) return false;
		seen[row.settingIndex] = true;
	}
	return true;
}
static_assert(SoundVolumeMenuItemsValid(), "invalid sound volume settings or paging");

// Content rows follow the first-page controls. A single index selects either a category
// or an auxiliary slider. The step control is handled by the shell's choice mechanism.
constexpr int SoundVolumeContentIndex(int subpage, int row) {
	if (subpage < 0 || subpage >= kPageCount || row < 0 || row >= kMenuItemsPerPage) return -1;
	const int index = subpage * kMenuItemsPerPage + row - kSoundVolumeMainControlRows;
	return index >= 0 && index < kContentCount ? index : -1;
}

constexpr int InitialSelection() {
	for (int i = 0; i < kCategoryCount; ++i)
		if (kSoundVolumeMenuItems[i].settingIndex == SoundVolumeIndex(SoundVolumeGroup::Gunfire)) return i;
	return -1;
}
int selectedContent = InitialSelection();

void AdjustAuxiliary(SoundVolumeAuxAction action, int direction) {
	switch (action) {
	case SoundVolumeAuxAction::AdjustHitFeedback:
		AudioMixerEdit(kAudioMixerHit, g_optSfxVol + direction * g_optClientSoundVolStep, AudioMixerInput::Menu);
		break;
	case SoundVolumeAuxAction::AdjustBackground:
		BackgroundAdjustVolume(ClampAdd(g_backgroundVolume, direction * g_optClientSoundVolStep, 0, 100));
		break;
	case SoundVolumeAuxAction::AdjustSafeMusic:
		SafeMusicAdjustVolume(direction * SafeMusicOptions().volumeStep);
		break;
	case SoundVolumeAuxAction::AdjustLastMusic:
		LastMusicAdjustVolume(direction * LastMusicMenuOptions().volumeStep);
		break;
	case SoundVolumeAuxAction::OpenDspLock:
		break;
	}
}

} // namespace

void SoundVolumeMenuResetSelection() {
	selectedContent = InitialSelection();
}

int SoundVolumeMenuPageCount() {
	return kPageCount;
}

bool SoundVolumeMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageSoundVolume) return false;
	const auto* control = g_menuSub == 0 ? MenuRowAt(kSoundVolumeControlMenuItems, 0, MenuChoiceDigit()) : nullptr;
	if (control && control->action == SoundVolumeControlAction::CycleStep) {
		CycleSoundVolStep(direction);
		SaveSettings();
		return true;
	}
	if (selectedContent < 0 || (selectedContent + kSoundVolumeMainControlRows) / kMenuItemsPerPage != g_menuSub)
		return false;
	if (selectedContent < kCategoryCount) {
		const int selected = kSoundVolumeMenuItems[selectedContent].settingIndex;
		AudioMixerEdit(selected + 1, g_classifiedVolumes[selected] + direction * g_optClientSoundVolStep, AudioMixerInput::Menu);
		SaveSettings();
		Log("menu: classifiedSoundVolume selection=%d value=%d", selected, g_classifiedVolumes[selected]);
	} else {
		AdjustAuxiliary(kSoundVolumeAuxMenuItems[selectedContent - kCategoryCount].action, direction);
		SaveSettings();
	}
	EngClientCmd("play buttons/button14");
	return true;
}

bool SoundVolumeMenuKey(int digit) {
	if (g_menuPage != kMenuPageSoundVolume) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* control = g_menuSub == 0 ? MenuRowAt(kSoundVolumeControlMenuItems, 0, digit) : nullptr;
	if (control) {
		switch (control->action) {
		case SoundVolumeControlAction::ToggleMaster:
			AudioMixerToggleCategories();
			Log("menu: clientSoundVolume=%d", g_optClientSoundVolume ? 1 : 0);
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		case SoundVolumeControlAction::CycleStep:
			selectedContent = -1;
			return MenuSelectChoice(digit);
		}
	}
	const int index = SoundVolumeContentIndex(g_menuSub, digit - 1);
	if (index < 0) return true;
	const bool reset = selectedContent == index;
	bool playClick = true;
	if (index < kCategoryCount) {
		if (reset) AudioMixerEdit(kSoundVolumeMenuItems[index].settingIndex + 1, kSoundVolumeMax, AudioMixerInput::Menu);
	} else {
		switch (kSoundVolumeAuxMenuItems[index - kCategoryCount].action) {
		case SoundVolumeAuxAction::OpenDspLock:
			MenuNavigate(kMenuPageDspLock);
			EngClientCmd("play buttons/button14");
			return true;
		case SoundVolumeAuxAction::AdjustHitFeedback:
			if (reset) AudioMixerEdit(kAudioMixerHit, kSoundVolumeMax, AudioMixerInput::Menu);
			break;
		case SoundVolumeAuxAction::AdjustBackground:
			if (reset) BackgroundAdjustVolume(100);
			break;
		case SoundVolumeAuxAction::AdjustSafeMusic:
			if (reset) AudioMixerEdit(kAudioMixerSafeMusic, kSoundVolumeMax, AudioMixerInput::Menu);
			break;
		case SoundVolumeAuxAction::AdjustLastMusic:
			if (reset) LastMusicResetVolume();
			playClick = false;
			break;
		}
	}
	if (reset) SaveSettings();
	else selectedContent = index;
	if (playClick) EngClientCmd("play buttons/button14");
	return true;
}

void SoundVolumeMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSoundVolume) return;
	wchar_t buf[192]{};
	const int subN = SoundVolumeMenuPageCount();
	swprintf_s(buf, 192, UiText(UiId::SoundVolumeTitle, L"更强大的音量调节系统 (%d/%d)  v%s"), g_menuSub + 1, subN,
	    SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, RGB(255, 220, 80),
	    UiText(UiId::SoundVolumeEngineCapNote,
	        L"由于引擎限制暂无法做到100%以上的调节。但是可以通过拉高游戏音量并降低其他不想要的音量来达到提高某一项音量凸出感的效果。"),
	    MenuHintGap());
	for (int i = 0; g_menuSub == 0 && i < kSoundVolumeMainControlRows; ++i) {
		MenuRowStyle color = ui.cText;
		const wchar_t* note = L"";
		switch (kSoundVolumeControlMenuItems[i].action) {
		case SoundVolumeControlAction::ToggleMaster:
			swprintf_s(buf, 192, UiText(UiId::SoundVolumeMaster, L"[1] 分类音量调节（总开关） %s"),
			    MenuOnOff(g_optClientSoundVolume));
			color = MenuToggleStyle(g_optClientSoundVolume);
			note = UiText(UiId::SoundVolumeMasterHint,
			    L"    只控制各页的分类音量。关闭后这些声音保持原样。不影响听声辨位、命中反馈、背景和音乐。");
			break;
		case SoundVolumeControlAction::CycleStep:
			swprintf_s(buf, 192, UiText(UiId::SoundVolumeStep, L"[2] 音量调节步进 【%d%%】"),
			    g_optClientSoundVolStep);
			color = MenuChoiceLabel(buf, _countof(buf), i + 1, ui.cAdjust);
			note = UiText(UiId::SoundVolumeStepHint,
			    L"    选中后用 - / + 切换：1% / 5% / 10% / 20%，默认 1%。分类音量、主菜单 UI 音量与本模块内命中反馈音量共用。");
			break;
		default:
			continue;
		}
		MenuRenumberItem(buf, _countof(buf), i + 1);
		ui.Line(y, color, buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint, note, MenuHintGap());
	}
	bool sawSlider = false;
	for (int row = g_menuSub == 0 ? kSoundVolumeMainControlRows : 0; row < kMenuItemsPerPage; ++row) {
		const int index = SoundVolumeContentIndex(g_menuSub, row);
		if (index < 0) break;
		const auto* item = index < kCategoryCount ? &kSoundVolumeMenuItems[index] : nullptr;
		const auto* aux = item ? nullptr : &kSoundVolumeAuxMenuItems[index - kCategoryCount];
		if (item) {
			sawSlider = true;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), g_classifiedVolumes[item->settingIndex]);
			MenuRenumberItem(buf, _countof(buf), row + 1);
			ui.Line(y, MenuAdjustLabel(buf, _countof(buf), index == selectedContent, ui.cAdjust),
			    buf);
		} else {
			switch (aux->action) {
			case SoundVolumeAuxAction::OpenDspLock:
				swprintf_s(buf, 192, UiText(aux->labelId, aux->label), MenuOnOff(g_optClientDspLock));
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
			const MenuRowStyle color =
			    aux->action != SoundVolumeAuxAction::OpenDspLock
			        ? MenuAdjustLabel(buf, _countof(buf), index == selectedContent, ui.cAdjust)
			        : ui.cText;
			ui.Line(y, color, buf);
		}
		y += lh;
		y = SurfWrapDesign(y, ui.cHint, UiText(item ? item->hintId : aux->hintId, item ? item->hint : aux->hint),
		    MenuHintGap());
	}
	if (sawSlider) {
		y = SurfWrapDesign(y, ui.cAdjust,
		    UiText(UiId::SoundVolumeHint, L"音量范围 0% 到 100%。再按已选数字回到 100%。需先打开分类音量总开关。"),
		    MenuHintGap());
	}
	if (g_menuSub == 0) {
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::SoundVolumeHubHint,
		        L"→ 继续后面的音量项。听声辨位、命中反馈、背景和音乐跟在分类音量后面。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::SoundVolumeModHint, L"同一路径替换过的工坊音效会一起变；改到别的目录则不会。"),
		    MenuHintGap());
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry) {
		const wchar_t* tip = (g_menuSub <= 0)
		                         ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
		                         : (g_menuSub >= subN - 1 ? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
		                                                  : UiText(UiId::Text_240b755c, L"←/→ 翻页（方向键）"));
		const unsigned long useFont = MenuOutlineTipFont();
		const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		const int tipX = MenuSx(14);
		const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
		int drawX = tipX;
		const int tipW = SurfTextWFont(useFont, tip);
		if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
		if (drawX < tipX) drawX = tipX;
		SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
	}
	ui.Footer();
}
