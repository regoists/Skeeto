#include "menu/pages/skeeto_sound_volume_menu.h"
#include "clientux/system/skeeto_sound_volume_runtime.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "platform/skeeto_background.h"
#include "platform/skeeto_background_externs.h"
#include "settings/skeeto_clientux_settings.h"
#include "clientux/system/skeeto_screenfade_externs.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"

bool SoundVolumeMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageSoundVolume) return false;
	if (SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel))
		MenuAdjustSoundVolume(direction * g_optClientSoundVolStep);
	else if (SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel))
		MenuAdjustAudioMixerAux(direction * SoundVolumeAuxSelectedStep(g_soundVolumeAuxSel));
	else return false;
	return true;
}


bool SoundVolumeMenuKey(int digit) {
	if (g_menuPage != kMenuPageSoundVolume) return false;

if (digit == 0) {
	g_menuPage = 0;
	g_menuSub = 1;
	EngClientCmd("play buttons/button11");
	return true;
}
if (g_menuSub == 0 && digit == 1) {
	g_optClientSoundVolume = !g_optClientSoundVolume;
	AudioMixerPushConVars();
	Log("menu: clientSoundVolume=%d", g_optClientSoundVolume ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (g_menuSub == 0 && digit == 2) {
	CycleSoundVolStep(+1);
	SaveSettings();
	Log("menu: clientSoundVolStep=%d", g_optClientSoundVolStep);
	EngClientCmd("play buttons/button14");
	return true;
}
if (digit >= 1 && digit <= kMenuItemsPerPage) {
	const SoundVolumeMenuItem* slider = SoundVolumeMenuItemAt(g_menuSub, digit - 1);
	if (slider) {
		const int selected = slider->settingIndex;
		if (selected == g_soundVolumeMenuSel) {
			int* value = SoundVolumePercentPtr(selected);
			if (value) *value = 100;
			ClientUxSettingsClampVolumes();
			AudioMixerPushConVars();
			SaveSettings();
		} else {
			g_soundVolumeMenuSel = selected;
			g_soundVolumeAuxSel = -1;
		}
		EngClientCmd("play buttons/button14");
		return true;
	}
}
const SoundVolumeAuxMenuItem* item = SoundVolumeAuxMenuItemAt(g_menuSub, digit - 1);
if (!item) return true;
switch (item->action) {
case SoundVolumeAuxAction::OpenDspLock:
	g_menuPage = kMenuPageDspLock;
	g_menuSub = 0;
	EngClientCmd("play buttons/button14");
	return true;
case SoundVolumeAuxAction::AdjustHitFeedback:
	if (g_soundVolumeAuxSel == item->selectionIndex) {
		g_optSfxVol = 100;
		AudioMixerPushConVars();
		SaveSettings();
	} else { g_soundVolumeAuxSel = item->selectionIndex; g_soundVolumeMenuSel = -1; }
	EngClientCmd("play buttons/button14");
	return true;
case SoundVolumeAuxAction::AdjustBackground:
	if (g_soundVolumeAuxSel == item->selectionIndex) {
		g_backgroundVolume = 100;
		SkeetoBackgroundSetVolume(g_backgroundVolume);
		BackgroundPushVolumeConVar(g_backgroundVolume);
		SaveSettings();
	} else { g_soundVolumeAuxSel = item->selectionIndex; g_soundVolumeMenuSel = -1; }
	EngClientCmd("play buttons/button14");
	return true;
case SoundVolumeAuxAction::AdjustSafeMusic:
	if (g_soundVolumeAuxSel == item->selectionIndex) {
		*SafeMusicVolumePtr() = 100;
		AudioMixerPushConVars(); SaveSettings();
	} else { g_soundVolumeAuxSel = item->selectionIndex; g_soundVolumeMenuSel = -1; }
	EngClientCmd("play buttons/button14");
	return true;
case SoundVolumeAuxAction::AdjustLastMusic:
	if (g_soundVolumeAuxSel == item->selectionIndex) {
		LastMusicResetVolume();
	} else { g_soundVolumeAuxSel = item->selectionIndex; g_soundVolumeMenuSel = -1; }
	SaveSettings();
	MenuMarkDirty();
	return true;
}
return true;
}
