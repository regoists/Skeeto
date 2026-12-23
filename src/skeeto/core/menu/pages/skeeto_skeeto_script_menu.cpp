#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "clientux/music/skeeto_last_music.h"
#include "clientux/system/skeeto_screenfade.h"
#include "clientux/system/skeeto_screenfade_externs.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_script_extras_externs.h"
#include "clientux/system/skeeto_script_extras.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"

bool SkeetoScriptHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageSkeetoScript) return false;

if (digit == 0) {
	MenuNavigate(kMenuPageRoot);
	EngClientCmd("play buttons/button11");
	return true;
}
const SkeetoScriptMenuItem* item = SkeetoScriptMenuItemAt(g_menuSub, digit);
if (!item) return true;
if (item->action == SkeetoScriptMenuAction::OpenDissolve
	|| item->action == SkeetoScriptMenuAction::OpenAcidOutline
	|| item->action == SkeetoScriptMenuAction::OpenTongueCut) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenLastMusic) {
	MenuNavigate(item->targetPage);
	LastMusicBeginMenu();
	MenuMarkDirty();
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenTpsAim) {
	MenuNavigate(item->targetPage);
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenCampaignCompletion) {
	MenuNavigate(item->targetPage);
	MenuMarkDirty(); EngClientCmd("play buttons/button14"); return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleLowHealthCue) {
	g_optClientLowHealthCue = !g_optClientLowHealthCue;
	if (!g_optClientLowHealthCue) {
		ClientUxClearScreenFadeKind(1);
		ClientUxResetHealthCueArms();
	}
	Log("menu: clientLowHealthCue=%d", g_optClientLowHealthCue ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleHealFade) {
	g_optClientHealFade = !g_optClientHealFade;
	if (!g_optClientHealFade)
		ClientUxClearScreenFadeKind(2);
	Log("menu: clientHealFade=%d", g_optClientHealFade ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleEmptyMagSound) {
	g_optClientEmptyMagSound = !g_optClientEmptyMagSound;
	Log("menu: clientEmptyMagSound=%d", g_optClientEmptyMagSound ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleLowAmmoSound) {
	g_optClientLowAmmoSound = !g_optClientLowAmmoSound;
	Log("menu: clientLowAmmoSound=%d", g_optClientLowAmmoSound ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleShellImpact) {
	g_optClientShellImpact = !g_optClientShellImpact;
	if (!g_optClientShellImpact) ClientUxClearDelayedSfxKind(1);
	Log("menu: clientShellImpact=%d", g_optClientShellImpact ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleClankReload) {
	g_optClientClankReload = !g_optClientClankReload;
	if (!g_optClientClankReload) ClientUxClearDelayedSfxKind(2);
	Log("menu: clientClankReload=%d", g_optClientClankReload ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenHoldSemi) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenShotgunReload) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenViewRoll) {
	MenuNavigate(item->targetPage);
	g_viewRollAdjSel = 0;
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenBackItems) {
	MenuNavigate(item->targetPage);
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleIncapRoll) {
	g_optIncapRoll = !g_optIncapRoll;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleLadderStep) {
	g_optLadderStep = !g_optLadderStep;
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleJockeyLeap) {
	g_optJockeyLeap = !g_optJockeyLeap;
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleScorch) {
	g_optScorch = !g_optScorch;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleGunReverb) {
	g_optGunReverb = !g_optGunReverb;
	if (g_optGunReverb) g_optClientDspLock = false;
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenParry) {
	ParrySoundRefreshList();
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenSupplyScan) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenAlarmCarGlow) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenClientPerf) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenFpb) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
return true;
}
