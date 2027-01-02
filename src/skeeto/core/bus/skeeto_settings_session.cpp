#include "bus/skeeto_settings_session.h"

#include "bus/skeeto_crash_report.h"
#include "chapstats/skeeto_chapstats_score_config.h"
#include "clientux/combat/skeeto_stagger_hud_externs.h"
#include "clientux/combat/skeeto_style.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "clientux/system/skeeto_bot_names.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "clientux/system/skeeto_laser_round.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_clock_hud_externs.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/satellite/skeeto_stock_hud.h"
#include "hud/satellite/skeeto_supply_scan_hud.h"
#include "hud/satellite/skeeto_voice_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/suites/skeeto_hud_suites.h"
#include "hud/team/skeeto_mate_alert.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "hud/world/skeeto_map_hud.h"
#include "hud/world/skeeto_tank_notice_hud.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "menu/shell/skeeto_menu_binding.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "platform/skeeto_game_paths.h"
#include "settings/skeeto_ammo_map_hud_settings.h"
#include "settings/skeeto_cap_hud_settings.h"
#include "settings/skeeto_chapstats_settings.h"
#include "settings/skeeto_client_visual_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "settings/skeeto_listen_local_settings.h"
#include "settings/skeeto_memory_si_settings.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "settings/skeeto_satellite_hud_settings.h"
#include "settings/skeeto_settings_file_read.h"
#include "settings/skeeto_settings_file_save.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_settings_writer.h"
#include "settings/skeeto_team_world_hud_settings.h"
#include "shared/skeeto_runtime.h"
#include "ui_main/skeeto_mainui_config.h"
#include "view/skeeto_xhair_style.h"

#include <Windows.h>
#include <cstdio>

void SettingsFilePath(char* out, std::size_t n) {
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	snprintf(out, n, "%s\\skeeto_setting.ini", dir[0] ? dir : ".");
}

// Only the settings owner may read live feature state. The worker sees bytes.
// Startup has the same owner as the initial file drain, before input is live.
void SaveSettings() {
	if (HoldSettingsSave() || SettingsSavesBlocked() || SkeetoSettingsFirstRegistrationFailure().reason) return;
	CrashMark(CrashSite::Settings);
	ClampCacheOffloadHud();
	TexXhairRememberCurrent();
	if (!QueueSettingsSave()) return;
	CancelDeferredSettingsSave();
	Log("settings: queued");
}

static void SaveStartupSettings(const char* path) {
	SaveSettings();
	SettingsWriterPump(path);
}

void PumpDeferredSettings() {
	if (ConsumeDeferredSettingsSaveIfDue()) SaveSettings();
}

static void BeginSettingsLoad() {
	HitFeedbackSettingsLoadBegin();
	NoCorpseSettingsLoadBegin();
	g_killFeedIconModeLoaded = false;
	HudHideSettingsLoadBegin();
	ElimHudSettingsLoadBegin();
	TeamWorldHudSettingsLoadBegin();
	SatelliteHudSettingsLoadBegin();
	ClientVisualSettingsLoadBegin();
	ClockSettingsLoadBegin();
	OverlayHudSettingsLoadBegin();
	AmmoMapHudSettingsLoadBegin();
	CapHudSettingsLoadBegin();
	XhairSettingsLoadBegin();
}

// Registration order determines INI bytes. This separate sequence resolves
// dependencies between owners, including after a partial read. Return true
// when feedback migrated a legacy value that needs a rewrite.
static bool FinishSettingsLoad() {
	if (OverlayHudSettingsLoadEnd()) {
		RequestDeferredSettingsSave(GetTickCount());
	}
	if (AmmoMapHudSettingsLoadEnd()) {
		RequestDeferredSettingsSave(GetTickCount());
	}
	HitFeedbackSettingsLoadEnd();
	const bool rewriteLegacyFeedback = HitFeedbackConsumeLegacyPtDispMigration();
	XhairSettingsLoadEnd();
	ClampXhair();
	MenuShellClampStyle();
	ClampListenOpts();
	ClampKillStreakWindow();
	HitFeedbackClampStreakWindow();
	ClampLaserRoundHud();
	ClampSupplyScanHud();
	TeamWorldHudSettingsLoadEnd();
	SatelliteHudSettingsLoadEnd();
	ElimHudSettingsLoadEnd();
	ClampClockHud();
	NetGraphSettingsLoadEnd();
	ClampSiWarningHud();
	ClampTongueCutHud();
	ClampMemoryHud();
	ClampCacheOffloadHud();
	ClampSiPresenceHud();
	ClampVoiceHud();
	ClampMapHud();
	CapHudSettingsLoadEnd();
	TankTargetHudClamp();
	DamageSourceHudClamp();
	FriendlyFireHudClamp();
	SiAggroHudClamp();
	WitchRageHudClamp();
	WitchHpHudClamp();
	BossDmgBoardClamp();
	IgniteHudClamp();
	ClampTankNoticeHud();
	ClampTankRockNoticeHud();
	ClampWitchStartleHud();
	ClampDirectorPhaseHud();
	ClampLocalViewRollAngle();
	ClampLocalViewRollSpeed();
	g_clockScale = HudClampScale(g_clockScale);
	g_memoryHudScale = HudClampScale(g_memoryHudScale);
	g_siPresenceHudScale = HudClampScale(g_siPresenceHudScale);
	g_ammoHudScale = HudClampScale(g_ammoHudScale);
	g_itemHudScale = HudClampScale(g_itemHudScale);
	if (g_itemHudAlign < 0) g_itemHudAlign = 0;
	if (g_itemHudAlign > 5) g_itemHudAlign = 5;
	ClampHudAbsCoord(g_itemHudAbs, &g_itemHudOffX, &g_itemHudOffY, -400, 600);
	g_mapHudScale = HudClampScale(g_mapHudScale);
	g_dirHudScale = HudClampScale(g_dirHudScale);
	HudClampFont(&g_dirHudFont);
	g_memoryHudLayoutFont = g_memoryHudFont;
	g_siPresenceHudLayoutFont = g_siPresenceHudFont;
	TankNoticeSettingsLoadEnd();
	ClockSettingsLoadEnd();
	HudClampFont(&g_memoryHudLayoutFont);
	HudClampFont(&g_siPresenceHudLayoutFont);
	HudClampFont(&g_dirHudLayoutFont);
	g_killStreakHudScale = HudClampScale(g_killStreakHudScale);
	HudClampFont(&g_killStreakHudFontTitle);
	HudClampFont(&g_killStreakHudFontCount);
	if (g_staggerHudStyle < 0 || g_staggerHudStyle > 1) g_staggerHudStyle = 0;
	ClientVisualSettingsClampDmgCrit();
	ClampAmmoHud();
	ClampAmmoGfxHud();
	OverlayHudClampSettings();
	ClampUpgradeAmmoHud();
	ClampBwSelfHud();
	ClampKillFeed();
	ClampMateAlert();
	HudHideFinishSettings();
	for (int i = 0; i < kBotNameCount; ++i)
		BotNameRefreshUtf8(i);
	// Old single toggle (dissolve=1, no ci key) → both SI and CI/Witch on.
	if (!NoCorpseHadDissolveCiKey() && g_optClientCorpseDissolve)
		g_optClientCorpseDissolveCi = true;
	// Pairwise mutex with no-corpse. Keep dissolve; leave file until user edits.
	if (g_optClientCorpseDissolve && g_optClientNoCorpseSi)
		g_optClientNoCorpseSi = false;
	if (g_optClientCorpseDissolveCi && g_optClientNoCorpseCi)
		g_optClientNoCorpseCi = false;
	AudioModesFinishLoad();
	return rewriteLegacyFeedback;
}

static void LogLoadedSettings() {
	Log("settings: loaded ci=%s si=%s ff=%d sound=%d sfxVol=%d icon=%d hitMode=%d siVis=%d siSnd=%d killFx=%d fx=%s xhair=%d ring=%d",
		DlcGetSelected("ci")[0] ? DlcGetSelected("ci") : "off",
		DlcGetSelected("si")[0] ? DlcGetSelected("si") : "off",
		g_optFf ? 1 : 0, g_optSound ? 1 : 0, g_optSfxVol, g_optIcon ? 1 : 0, g_optHitMode,
		g_optSiVisual ? 1 : 0, g_optSiSound ? 1 : 0, g_optKillFx ? 1 : 0,
		DlcGetSelected("fx")[0] ? DlcGetSelected("fx") : "off",
		g_xhairSettings.enabled ? 1 : 0, g_xhairSettings.ringEnabled ? 1 : 0);
}

void LoadSettings() {
	SkeetoSettingsResetAll();
	// Settings defaults belong to each registration. What stays here is live state that
	// is not persisted and the main-menu UI, which has its own file.
	MemoryHudResetRuntime();
	SiPresenceHudResetSample();
	HudSuitesReset();
	MainUiConfigResetDefaults();

	char path[MAX_PATH]{};
	SettingsFilePath(path, sizeof(path));
	SettingsFileRead settings;
	bool migratedLegacySettings = false;
	// Migrate legacy Necola DLC / HSTM settings filename once.
	if (!settings.Open(path) && !settings.Unreadable()) {
		char dir[MAX_PATH]{};
		SkeetoGameRoot(dir, sizeof(dir));
		char legacy[MAX_PATH]{};
		snprintf(legacy, sizeof(legacy), "%s\\hstm_killfeed_settings.ini", dir[0] ? dir : ".");
		if (settings.Open(legacy)) {
			migratedLegacySettings = true;
			Log("settings: migrating from %s", legacy);
		}
	}
	if (settings.Unreadable()) {
		// The user's file exists but cannot be opened: run on defaults, never overwrite it.
		BlockSettingsSaves();
		OutputDebugStringA("skeeto: settings file unreadable; saving disabled for this session");
		Log("settings: unreadable; saving disabled for this session (%s)", path);
		return;
	}
	if (!settings.IsOpen()) {
		Log("settings: no file, styles off -> %s", path);
		g_menuBinding.QueueDefault();
		SaveStartupSettings(path);
		if (g_chapStatsSettings.enabled && g_chapStatsSettings.score)
			ChapStatsScoreLoad();
		return;
	}
	BeginSettingsLoad();
	while (char* line = settings.Next()) {
		SkeetoSettingsLoadLine(line);
		settings.IsDuplicate(); // Track legacy duplicates for rewrite; dispatch still sees every line.
	}
	settings.Close();
	if (settings.ReadFailed()) {
		// A key may already have been applied. Finish the usual finalizers, but
		// never rewrite or migrate from this incomplete read.
		BlockSettingsSaves();
		OutputDebugStringA("skeeto: settings read failed; saving disabled for this session");
		Log("settings: read failed; saving disabled for this session (%s)", path);
	}
	if (FinishSettingsLoad()) migratedLegacySettings = true;
	if (!settings.ReadFailed()
		&& (migratedLegacySettings || ElimHudSettingsNeedsSaveRewrite() || settings.SkippedDuplicates()))
		SaveStartupSettings(path);
	if (g_chapStatsSettings.enabled && g_chapStatsSettings.score)
		ChapStatsScoreLoad();
	LogLoadedSettings();
}
