#include "menu/pages/skeeto_hit_feedback_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "hud/satellite/skeeto_hud.h"
#include "platform/skeeto_style.h"
#include "shared/skeeto_runtime.h"

int HitFeedbackMenuPageCount() {
	return (HitFeedbackMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}

bool HitFeedbackMenuKey(int digit) {
	if (g_menuPage != kMenuPageHitFeedback) return false;
	if (digit == 0) {
		g_menuPage = 0;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const HitFeedbackMenuItem* item = HitFeedbackMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case HitFeedbackMenuAction::ToggleSpecialKill:
		g_optKillFx = !g_optKillFx;
		WorldNoticeClearUnusedTrackers();
		Log("menu: killFx=%d", g_optKillFx ? 1 : 0);
		if (g_optKillFx) HitFeedbackMenuOnKillFxEnabled();
		break;
	case HitFeedbackMenuAction::ToggleFriendlyFire:
		g_optFf = !g_optFf;
		Log("menu: ff=%d", g_optFf ? 1 : 0);
		break;
	case HitFeedbackMenuAction::CycleJsonLimit: {
		const int limit = DlcStyleLimit();
		DlcSetStyleLimit(limit == 64 ? 96 : limit == 96 ? 128 : 64);
		break;
	}
	case HitFeedbackMenuAction::CycleParticleManifestLimit:
		g_skeetoParticleManifestLimit = g_skeetoParticleManifestLimit == 16 ? 32
			: g_skeetoParticleManifestLimit == 32 ? 48 : 16;
		break;
	case HitFeedbackMenuAction::CycleBossHitTrigger:
		g_optBossHitActiveOnly = !g_optBossHitActiveOnly;
		break;
	case HitFeedbackMenuAction::ToggleBloodSplat:
		g_optBloodSplat = !g_optBloodSplat;
		if (!g_optBloodSplat) HitFeedbackMenuOnBloodSplatDisabled();
		break;
	case HitFeedbackMenuAction::ToggleWorkshopRecovery:
		g_optFeedbackWorkshopRecovery = !g_optFeedbackWorkshopRecovery;
		break;
	case HitFeedbackMenuAction::ToggleParticlePlatform:
		g_optSkeetoParticlePlatform = !g_optSkeetoParticlePlatform;
		Log("menu: skeetoParticlePlatform saved=%d effective=%d cmdOverride=%d (restart required)",
			g_optSkeetoParticlePlatform ? 1 : 0,
			HitFeedbackMenuParticlePlatformEffective() ? 1 : 0,
			HitFeedbackMenuParticlePlatformCmdOverride());
		break;
	case HitFeedbackMenuAction::ToggleSound:
		g_optSound = !g_optSound;
		Log("menu: sound=%d", g_optSound ? 1 : 0);
		break;
	case HitFeedbackMenuAction::ToggleIcon:
		g_optIcon = !g_optIcon;
		if (!g_optIcon) HitFeedbackMenuOnIconDisabled();
		Log("menu: icon=%d", g_optIcon ? 1 : 0);
		break;
	case HitFeedbackMenuAction::CycleHitMode:
		if (g_optHitMode == 1) g_optHitMode = 2;
		else if (g_optHitMode == 2) g_optHitMode = 0;
		else g_optHitMode = 1;
		Log("menu: hitMode=%d", g_optHitMode);
		break;
	case HitFeedbackMenuAction::CycleStreakWindow:
		HitFeedbackMenuCycleStreakWindow();
		Log("menu: feedbackStreakWindow=%d", g_feedbackStreakWindowSec);
		break;
	case HitFeedbackMenuAction::CycleCommonStyle: {
		const char* id = DlcCycleChannel("ci");
		HitFeedbackMenuResetStyleStreaks();
		Log("menu: ciStyle=%s", id);
		break;
	}
	case HitFeedbackMenuAction::CycleSpecialStyle: {
		const char* id = DlcCycleChannel("si");
		HitFeedbackMenuResetStyleStreaks();
		Log("menu: siStyle=%s", id);
		break;
	}
	case HitFeedbackMenuAction::ToggleSpecialVisual:
		g_optSiVisual = !g_optSiVisual;
		Log("menu: siVisual=%d", g_optSiVisual ? 1 : 0);
		break;
	case HitFeedbackMenuAction::ToggleSpecialSound:
		g_optSiSound = !g_optSiSound;
		Log("menu: siSound=%d", g_optSiSound ? 1 : 0);
		break;
	default:
		return false;
	}
	if ((item->action == HitFeedbackMenuAction::CycleCommonStyle
		|| item->action == HitFeedbackMenuAction::CycleSpecialStyle)
		&& g_engine && EngInGame() && !EngDrawingLoading())
		HitFeedbackMenuPrecache("menu-selection");
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void HitFeedbackMenuAdjustSfxVol(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageHitFeedback) return;
	g_optSfxVol += delta;
	MenuShellClampSfxVol();
	AudioMixerPushConVars();
	SaveSettings();
	Log("menu: sfxVol=%d", g_optSfxVol);
	EngClientCmd("play buttons/button14");
}