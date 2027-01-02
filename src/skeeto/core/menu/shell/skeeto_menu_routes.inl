// Import page owners once in skeeto_menu_route_dispatch.cpp. Route-only
// expansions (including the offline page enumerator) need no page headers.
#if defined(SKEETO_MENU_IMPORT_PAGES)
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "ui_main/skeeto_ui_main_menu.h"
#include "ui_esc/skeeto_ui_esc_menu.h"
#include "menu/pages/skeeto_ammo_menu.h"
#include "menu/pages/skeeto_audio_client_menu.h"
#include "menu/pages/skeeto_background_menu.h"
#include "menu/pages/skeeto_boss_alert_menu.h"
#include "menu/pages/skeeto_career_archive_menu.h"
#include "menu/pages/skeeto_cf_feedback_menu.h"
#include "menu/pages/skeeto_cf_xhair_menu.h"
#include "menu/pages/skeeto_cfg_override_menu.h"
#include "menu/pages/skeeto_client_convenience_menu.h"
#include "menu/pages/skeeto_client_dmg_num_menu.h"
#include "menu/pages/skeeto_client_feature_menu.h"
#include "menu/pages/skeeto_client_perf_menu.h"
#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/pages/skeeto_crash_guard_menu.h"
#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "menu/pages/skeeto_damage_kill_hud_menu.h"
#include "menu/pages/skeeto_damage_notice_menu.h"
#include "menu/pages/skeeto_elim_menu.h"
#include "menu/pages/skeeto_fastload_menu.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/pages/skeeto_fpb_menu.h"
#include "menu/pages/skeeto_help_debug_menu.h"
#include "menu/pages/skeeto_hit_feedback_menu.h"
#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "menu/pages/skeeto_hud_nest_menu.h"
#include "menu/pages/skeeto_infected_hud_menu.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/pages/skeeto_killfeed_menu.h"
#include "menu/pages/skeeto_laser_round_menu.h"
#include "menu/pages/skeeto_last_music_menu.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/pages/skeeto_macro_menu.h"
#include "menu/pages/skeeto_map_hud_menu.h"
#include "menu/pages/skeeto_mate_menu.h"
#include "menu/pages/skeeto_memory_hud_menu.h"
#include "menu/pages/skeeto_nativeui_menu.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "menu/pages/skeeto_philosophy_menu.h"
#include "menu/pages/skeeto_platform_menu.h"
#include "menu/pages/skeeto_plugins_menu.h"
#include "menu/pages/skeeto_presence_hud_menu.h"
#include "menu/pages/skeeto_safe_music_menu.h"
#include "menu/pages/skeeto_satellite_menu.h"
#include "menu/pages/skeeto_si_warning_hud_menu.h"
#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "menu/pages/skeeto_stock_hud_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/pages/skeeto_supply_scan_menu.h"
#include "menu/pages/skeeto_survivor_glow_menu.h"
#include "menu/pages/skeeto_tab_board_menu.h"
#include "menu/pages/skeeto_team_hud_menu.h"
#include "menu/pages/skeeto_throw_notice_menu.h"
#include "menu/pages/skeeto_tongue_cut_menu.h"
#include "menu/pages/skeeto_tps_aim_menu.h"
#include "menu/pages/skeeto_viewmodel_menu.h"
#include "menu/pages/skeeto_visual_client_menu.h"
#include "menu/pages/skeeto_voice_menu.h"
#include "menu/pages/skeeto_world_hud_menu.h"
#include "menu/pages/skeeto_world_names_menu.h"
#include "menu/pages/skeeto_world_notice_menu.h"
#include "menu/pages/skeeto_xhair_menu.h"

#elif defined(SKEETO_MENU_ROUTE)
// One route per numbered-menu page. Expanded by the flat paint, key, adjust, page-count,
// movement, preview and menu-paint switches, and read by tools/generate_menu_discovery.py.
// Fields: page, (row tables for search), key, adjust, page count, movement, layout preview, menu paint, painter name.
// File order is the search catalog order, so keep related pages together.
SKEETO_MENU_ROUTE(kMenuPageRoot, (kMenuRootItems), MenuShellRootKey, MenuShellRootAdjust, MenuShellRootPageCount(), nullptr, false, false,
	MenuShellRootPaint)
SKEETO_MENU_ROUTE(kMenuPageNavigation, (kNavCategoryItems), NavigationMenuKey, NavMenuAdjust, MenuPageCountForItems(NavCategoryItemCount()), nullptr, false, false,
	NavigationMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBackItems, (kClientBackItemMenuItems), PlatformMenuKey, MenuIgnoreInput, MenuRowPages(kClientBackItemMenuItems), nullptr, false, false,
	BackItemsMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSupplyRadar, (kRadarMainMenuItems), SupplyRadarMenuKey, RadarMenuAdjust, RadarMainMenuPageCount(), nullptr, false, false,
	SupplyRadarMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSoundVolume, (kSoundVolumeControlMenuItems, kSoundVolumeMenuItems, kSoundVolumeAuxMenuItems), SoundVolumeMenuKey, SoundVolumeMenuAdjust, SoundVolumeMenuPageCount(), nullptr, false, false,
	SoundVolumeMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHudSuites, (kHudSuites), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuites), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSignal, (kSignalMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kSignalMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDeadPrint, (kDeadPrintMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kDeadPrintMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageOrbit, (kOrbitMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kOrbitMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageKoi, (kKoiMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kKoiMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageVesper, (kVesperMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kVesperMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSoda, (kSodaMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kSodaMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRelay, (kRelayMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kRelayMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRegalia, (kRegaliaMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kRegaliaMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRush, (kRushMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kRushMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBloom, (kBloomMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kBloomMenu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMw4, (kMw4Menu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kMw4Menu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBf6, (kBf6Menu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kBf6Menu), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSignalParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCustomHudHub, (kCustomHudMenu), CustomHudHubMenuKey, CustomHudHubMenuAdjust, CustomHudMenuPageCount(), nullptr, false, false,
	CustomHudHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHudSteamAvatars, (kHudSteamAvatarMenuItems), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSteamAvatarMenuItems), nullptr, false, false,
	HudSteamAvatarMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageViewModel, (kViewModelMenuItems), ViewModelMenuKey, ViewModelMenuAdjust, ViewModelMenuPageCount(), nullptr, false, false,
	ViewModelMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFastLoad, (kFastLoadMenuItems), FastLoadMenuKey, MenuIgnoreInput, FastLoadMenuPageCount(page), nullptr, false, false,
	FastLoadMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFastLoadExperiments, (kFastLoadExperimentItems), FastLoadMenuKey, MenuIgnoreInput, FastLoadMenuPageCount(page), nullptr, false, false,
	FastLoadMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageGameUi, (kGameUiMenuItems), GameUiHubMenuKey, MenuIgnoreInput, GameUiHubMenuPageCount(), nullptr, false, false,
	GameUiHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMainMenuUi, (kMainUiSetupItems), MainUiSetupMenuKey, MainUiSetupMenuAdjust, MenuRowPages(kMainUiSetupItems), nullptr, false, false,
	MainUiSetupMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageEscMenuUi, (kEscUiSetupItems), EscUiSetupMenuKey, EscUiSetupMenuAdjust, MenuRowPages(kEscUiSetupItems), nullptr, false, false,
	EscUiSetupMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCombatVisual, (kCombatVisualMenuItems), CombatVisualMenuKey, MenuIgnoreInput, CombatVisualMenuPageCount(), nullptr, false, false,
	CombatVisualMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCampaignOutline, (kCampaignOutlineMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kCampaignOutlineMenuItems), nullptr, false, false,
	CampaignOutlineMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageInteractScan, (kInteractScanMenuItems), InteractScanMenuKey, InteractScanMenuAdjust, MenuRowPages(kInteractScanMenuItems), nullptr, false, false,
	InteractScanMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageInteractScanFilter, (kInteractScanFilterMenuItems), InteractScanMenuKey, MenuIgnoreInput, MenuRowPages(kInteractScanFilterMenuItems), nullptr, false, false,
	InteractScanMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageViewRollSetup, (kViewRollMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kViewRollMenuItems), nullptr, false, false,
	ViewRollSetupMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageShotgunReload, (kShotgunReloadMenuItems), ShotgunReloadMenuKey, MenuIgnoreInput, ShotgunReloadMenuPageCount(), nullptr, false, false,
	ShotgunReloadMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageXhairThirdPerson, (kXhairTpMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kXhairTpMenuItems), nullptr, false, false,
	XhairTpMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHoldSemiSetup, (kHoldSemiMenuItems), HoldSemiMenuKey, HoldSemiMenuAdjust, HoldSemiMenuPageCount(), nullptr, false, false,
	HoldSemiMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDissolveSetup, (kDissolveMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kDissolveMenuItems), nullptr, false, false,
	DissolveSetupMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageAcidOutlineSetup, (kAcidOutlineMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kAcidOutlineMenuItems), nullptr, false, false,
	AcidOutlineSetupMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldHud, (kWorldHudMenu), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kWorldHudMenu), nullptr, false, true,
	WorldHudHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageThrowLand, (kThrowLandMenuItems), ClientFeatureHubMenuKey, ClientFeatureHubMenuAdjust, MenuRowPages(kThrowLandMenuItems), nullptr, false, false,
	ClientFeatureHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldTankPredict, (kWorldTankPredictMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kWorldTankPredictMenuItems), nullptr, false, true,
	WorldTankPredictMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSiHeadMark, (kSiHeadMarkMenuItems), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, MenuRowPages(kSiHeadMarkMenuItems), nullptr, false, false,
	SiHeadMarkMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageNecolaStartup, (kNecolaStartupMenuItems), PlatformMenuKey, MenuIgnoreInput, MenuRowPages(kNecolaStartupMenuItems), nullptr, false, false,
	NecolaStartupMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHitFeedback, (kHitFeedbackMenuItems), HitFeedbackMenuKey, HitFeedbackMenuAdjust, kHitFeedbackMenuPageCount, nullptr, false, false,
	HitFeedbackMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSkeetoScript, (kSkeetoScriptMenuItems), SkeetoScriptHubMenuKey, MenuIgnoreInput, SkeetoScriptMenuPageCount(), nullptr, false, false,
	SkeetoScriptHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageAlarmCarGlow, (kAlarmCarGlowMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuPageCountForItems(AlarmCarGlowMenuCount()), nullptr, false, false,
	AlarmCarGlowMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageClientPerf, (kClientPerfMenuItems), ClientPerfMenuKey, MenuIgnoreInput, MenuRowPages(kClientPerfMenuItems), nullptr, false, false,
	ClientPerfMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFreeCam, (kFreeCamMenuItems), FreeCamMenuKey, FreeCamMenuAdjust, MenuRowPages(kFreeCamMenuItems), nullptr, false, false,
	FreeCamMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFpb, (kFpbMenuItems), FpbMenuKey, MenuIgnoreInput, FpbMenuPageCount(kMenuPageFpb), nullptr, false, false,
	FpbMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFpbDynamic, (kFpbDynamicMenuItems), FpbMenuKey, FpbMenuAdjust, FpbMenuPageCount(kMenuPageFpbDynamic), nullptr, false, false,
	FpbMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFpbPos, (kFpbPosMenuItems), FpbMenuKey, FpbMenuAdjust, FpbMenuPageCount(kMenuPageFpbPos), nullptr, false, false,
	FpbMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageParryFlash, (kParryFlashMenuItems), ClientFeatureHubMenuKey, ClientFeatureHubMenuAdjust, MenuRowPages(kParryFlashMenuItems), nullptr, false, false,
	ClientFeatureHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSupplyScan, (kSupplyScanMenuItems), SupplyScanMenuKey, SupplyScanMenuAdjust, SupplyScanMenuPageCount(), nullptr, false, false,
	SupplyScanMenuPaintBundle)
SKEETO_MENU_ROUTE(kMenuPageSupplyScanHud, (kSupplyScanHudMenuItems), SupplyScanMenuKey, SupplyScanMenuAdjust, MenuRowPages(kSupplyScanHudMenuItems), &MenuMovePx<SupplyScanHudNudgeScreen>, true, true,
	SupplyScanMenuPaintBundle)
SKEETO_MENU_ROUTE(kMenuPageSupplyScanFilter, (kSupplyScanFilterCatItems), SupplyScanMenuKey, MenuIgnoreInput, SupplyScanFilterPageCount(), nullptr, false, false,
	SupplyScanMenuPaintBundle)
SKEETO_MENU_ROUTE(kMenuPageMenuStyle, (kMenuStyleItems), MenuShellStyleKey, MenuShellStyleAdjust, MenuShellStylePageCount(), MenuNudgePanel, false, false,
	MenuShellStylePaint)
SKEETO_MENU_ROUTE(kMenuPageLocalDebugCvars, (kLocalDebugMenuItems), LocalListenHubMenuKey, LocalListenHubMenuAdjust, LocalDebugMenuPageCount(), nullptr, false, false,
	LocalDebugCvarsMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSurvivorGlow, (kSurvivorGlowMenuItems), SurvivorGlowMenuKey, SurvivorGlowMenuAdjust, SurvivorGlowMenuPageCount(), nullptr, false, false,
	SurvivorGlowMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageClientConvenience, (kClientConvenienceMenuItems), ClientConvenienceMenuKey, MenuIgnoreInput, MenuRowPages(kClientConvenienceMenuItems), nullptr, false, false,
	ClientConvenienceMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageForceCvar, (kForceCvarMenuItems), ForceCvarMenuKey, ForceCvarMenuAdjust, MenuRowPages(kForceCvarMenuItems), nullptr, false, true,
	ForceCvarMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCrashGuard, (kCrashGuardMenuItems), CrashGuardHubMenuKey, CrashGuardHubMenuAdjust, MenuRowPages(kCrashGuardMenuItems), nullptr, false, false,
	CrashGuardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageClearDecals, (kClearDecalsMenuItems), CrashGuardHubMenuKey, CrashGuardHubMenuAdjust, MenuRowPages(kClearDecalsMenuItems), nullptr, false, false,
	CrashGuardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWModelScale, (kWModelScaleMenuItems), WModelScaleMenuKey, WModelScaleMenuAdjust, MenuRowPages(kWModelScaleMenuItems), nullptr, false, false,
	WModelScaleMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageOverlayHud, (kOverlayHudRootMenuItems), OverlayHudHubMenuKey, MenuIgnoreInput, MenuPageCountForItems(OverlayHudRootMenuItemCount()), nullptr, false, true,
	OverlayHudHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageOverlayAmmo, (kOverlayAmmoEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false, true,
	OverlayHudHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageOverlayReload, (kOverlayReloadEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false, true,
	OverlayHudHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageOverlayFireGate, (kOverlayFireEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false, true,
	OverlayHudHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLocalListen, (kLocalListenMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalListenMenuItems), nullptr, false, false,
	LocalListenMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLocalBug, (kLocalBugMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalBugMenuItems), nullptr, false, false,
	LocalBugMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLocalDirector, (kLocalDirectorMenuItems), LocalListenHubMenuKey, LocalListenHubMenuAdjust, MenuRowPages(kLocalDirectorMenuItems), &MenuMovePx<LocalDirectorNudgeScreen>, true, true,
	LocalDirectorMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLocalSlots, (kLocalSlotsMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalSlotsMenuItems), nullptr, false, false,
	LocalSlotsMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLastMusic, (kLastMusicMenuItems), LastMusicMenuKey, LastMusicMenuAdjust, MenuRowPages(kLastMusicMenuItems), LastMusicMenuOptions().adjustSelection == 2 ? &MenuMovePx<LastMusicNudgeNotice> : nullptr, false, false,
	LastMusicMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSafeMusic, (kSafeMusicMenuItems), SafeMusicMenuKey, SafeMusicMenuAdjust, MenuRowPages(kSafeMusicMenuItems), nullptr, false, false,
	SafeMusicMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSiWarningHud, (kSiWarningMenuItems), SiWarningHudMenuKey, SiWarningHudMenuAdjust, MenuRowPages(kSiWarningMenuItems), &MenuMovePx<SiWarningHudNudge>, true, true,
	SiWarningHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNamesColor, (kWorldNamesMenuItems), WorldNamesMenuKey, WorldNamesMenuAdjust, MenuRowPages(kWorldNamesMenuItems), nullptr, false, false,
	WorldNamesMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChapStats, (kChapStatsMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChapStatsSize, (kChapStatsSizeMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsSizeMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChapStatsDisplay, (kChapStatsDisplayMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsDisplayMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChapStatsScoreHud, (kChapStatsScoreHudMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsScoreHudMenuItems), &MenuMovePx<MenuNudgeScoreHud>, true, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageElimHud, (kElimHudMenuItems), ElimHudMenuKey, ElimHudMenuAdjust, MenuRowPages(kElimHudMenuItems), &MenuMovePx<ElimNudgeScreen>, true, true,
	ElimHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTeamHealth, (kTeamHealthMenuItems), TeamHudMenuKey, TeamHudMenuAdjust, MenuRowPages(kTeamHealthMenuItems), &MenuMovePx<TeamHudNudgeScreen>, true, true,
	TeamHealthMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageKillFeed, (kKillFeedMenuItems), KillFeedHudMenuKey, KillFeedHudMenuAdjust, MenuRowPages(kKillFeedMenuItems), &MenuMovePx<KillFeedNudgeScreen>, true, true,
	KillFeedMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageNetGraphHud, (kNetGraphHudMenuItems), NetGraphHudMenuKey, NetGraphHudMenuAdjust, NetGraphHudMenuPageCount(), &MenuMovePx<NetGraphHudNudgeScreen>, true, true,
	NetGraphHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMemoryHud, (kMemoryHudMenuItems), MemoryHudMenuKey, MemoryHudMenuAdjust, MemoryHudMenuPageCount(), &MenuMovePx<MemoryHudNudgeScreen>, true, true,
	MemoryHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageAdrenalineHud, (kAdrenalineHudMenuItems), AdrenalineHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kAdrenalineHudMenuItems), &MenuMovePx<AdrenHudNudgeScreen>, true, true,
	AdrenalineHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTongueCutHud, (kTongueCutHudMenuItems), TongueCutHudMenuKey, TongueCutHudMenuAdjust, MenuRowPages(kTongueCutHudMenuItems), &MenuMovePx<MenuNudgeTongueCut>, true, true,
	TongueCutHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTabBoard, (kTabBoardMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kTabBoardMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageVoiceHud, (kVoiceHudMenuItems), VoiceHudMenuKey, VoiceHudMenuAdjust, MenuRowPages(kVoiceHudMenuItems), &MenuMovePx<VoiceHudNudgeScreen>, true, true,
	VoiceHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageUpgradeAmmoHud, (kUpgradeAmmoHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kUpgradeAmmoHudMenuItems), &MenuMovePx<UpgradeAmmoHudNudgeScreen>, true, true,
	UpgradeAmmoHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBwSelfHud, (kBwSelfHudMenuItems), VoiceHudMenuKey, VoiceHudMenuAdjust, MenuRowPages(kBwSelfHudMenuItems), &MenuMovePx<BwSelfHudNudgeScreen>, true, true,
	BwSelfHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMateLast, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<0>>, true, true,
	MateAlertHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWitchStartleHud, (kWitchStartleHudMenuItems), WitchStartleHudMenuKey, WitchStartleHudMenuAdjust, MenuRowPages(kWitchStartleHudMenuItems), &MenuMovePx<WitchStartleHudNudgeScreen>, true, true,
	WitchStartleHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLaserRoundNotice, (kLaserRoundNoticeMenuItems), LaserRoundNoticeMenuKey, LaserRoundNoticeMenuAdjust, MenuRowPages(kLaserRoundNoticeMenuItems), &MenuMovePx<LaserRoundHudNudgeScreen>, true, true,
	LaserRoundNoticeMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTankSpawnNotice, (kTankSpawnNoticeMenuItems), TankSpawnNoticeMenuKey, TankSpawnNoticeMenuAdjust, MenuRowPages(kTankSpawnNoticeMenuItems), &MenuMovePx<TankNoticeHudNudgeScreen>, true, true,
	TankSpawnNoticeMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTankRockNotice, (kTankRockNoticeMenuItems), TankRockNoticeMenuKey, TankRockNoticeMenuAdjust, MenuRowPages(kTankRockNoticeMenuItems), &MenuMovePx<TankRockNoticeHudNudgeScreen>, true, true,
	TankRockNoticeMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRouteProgressHud, (kRouteProgressHudMenuItems), RouteProgressHudMenuKey, RouteProgressHudMenuAdjust, MenuRowPages(kRouteProgressHudMenuItems), &MenuMovePx<MenuNudgeRouteProgress>, true, true,
	RouteProgressHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDirectorPhaseHud, (kDirectorPhaseHudMenuItems), DirectorPhaseHudMenuKey, DirectorPhaseHudMenuAdjust, MenuRowPages(kDirectorPhaseHudMenuItems), &MenuMovePx<DirectorPhaseHudNudgeScreen>, true, true,
	DirectorPhaseHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageKillStreakHud, (kKillStreakHudMenuItems), KillStreakHudMenuKey, KillStreakHudMenuAdjust, MenuRowPages(kKillStreakHudMenuItems), &MenuMovePx<KillStreakHudNudgeScreen>, true, true,
	KillStreakHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBossPresenceHud, (kBossPresenceMenuItems), BossPresenceHudMenuKey, BossPresenceHudMenuAdjust, MenuRowPages(kBossPresenceMenuItems), &MenuMovePx<BossPresenceHudNudgeScreen>, true, true,
	BossPresenceHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSiPresenceHud, (kSiPresenceHudMenuItems), SiPresenceHudMenuKey, SiPresenceHudMenuAdjust, MenuRowPages(kSiPresenceHudMenuItems), &MenuMovePx<SiPresenceHudNudgeScreen>, true, true,
	SiPresenceHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTankTargetHud, (kTankTargetHudMenuItems), TankTargetHudMenuKey, TankTargetHudMenuAdjust, MenuRowPages(kTankTargetHudMenuItems), &MenuMovePx<TankTargetHudNudgeScreen>, true, true,
	TankTargetHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDamageSourceHud, (kDamageSourceHudMenuItems), DamageSourceHudMenuKey, DamageSourceHudMenuAdjust, MenuRowPages(kDamageSourceHudMenuItems), &MenuMovePx<DamageSourceHudNudgeScreen>, true, true,
	DamageSourceHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFriendlyFireHud, (kFriendlyFireHudMenuItems), FriendlyFireHudMenuKey, FriendlyFireHudMenuAdjust, MenuRowPages(kFriendlyFireHudMenuItems), &MenuMovePx<FriendlyFireHudNudgeScreen>, true, true,
	FriendlyFireHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSiAggroHud, (kSiAggroHudMenuItems), SiAggroHudMenuKey, SiAggroHudMenuAdjust, MenuRowPages(kSiAggroHudMenuItems), &MenuMovePx<SiAggroHudNudgeScreen>, true, true,
	SiAggroHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWitchRageHud, (kWitchRageHudMenuItems), WitchRageHudMenuKey, WitchRageHudMenuAdjust, MenuRowPages(kWitchRageHudMenuItems), &MenuMovePx<WitchRageHudNudgeScreen>, true, true,
	WitchRageHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBossDmgBoardHud, (kBossDmgBoardHudMenuItems), BossDmgBoardHudMenuKey, BossDmgBoardHudMenuAdjust, MenuRowPages(kBossDmgBoardHudMenuItems), &MenuMovePx<BossDmgBoardNudgeScreen>, true, true,
	BossDmgBoardHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageIgniteHud, (kIgniteHudMenuItems), IgniteHudMenuKey, IgniteHudMenuAdjust, MenuRowPages(kIgniteHudMenuItems), &MenuMovePx<IgniteHudNudgeScreen>, true, true,
	IgniteHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWitchHpHud, (kWitchHpHudMenuItems), WitchHpHudMenuKey, WitchHpHudMenuAdjust, MenuRowPages(kWitchHpHudMenuItems), &MenuMovePx<WitchHpHudNudgeScreen>, true, true,
	WitchHpHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageInteractHud, (kInteractHudMenuItems), InteractHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kInteractHudMenuItems), &MenuMovePx<InteractHudNudgeScreen>, true, true,
	InteractHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageShoveHud, (kShoveHudMenuItems), ShoveHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kShoveHudMenuItems), &MenuMovePx<ShoveHudNudgeScreen>, true, true,
	ShoveHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldClock, (kClockHudMenuItems), ClockHudMenuKey, ClockHudMenuAdjust, MenuRowPages(kClockHudMenuItems), &MenuMovePx<ClockNudgeScreen>, true, true,
	ClockHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSpeed, (kSpeedMenuItems), SpeedHudMenuKey, SpeedHudMenuAdjust, MenuRowPages(kSpeedMenuItems), &MenuMovePx<SpeedNudgeScreen>, true, true,
	SpeedHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRoundTimer, (kRoundTimerMenuItems), RoundTimerHudMenuKey, RoundTimerHudMenuAdjust, MenuRowPages(kRoundTimerMenuItems), &MenuMovePx<TimerNudgeScreen>, true, true,
	RoundTimerHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMapProgressHud, (kMapProgressHudMenuItems), MapProgressHudMenuKey, MapProgressHudMenuAdjust, MenuRowPages(kMapProgressHudMenuItems), &MenuMovePx<MapHudNudgeScreen>, true, true,
	MapProgressHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRescueProgressHud, (kRescueProgressHudMenuItems), RescueProgressHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kRescueProgressHudMenuItems), &MenuMovePx<ReviveHudNudgeScreen>, true, true,
	RescueProgressHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFinaleHud, (kFinaleHudMenuItems), FinaleHudMenuKey, FinaleHudMenuAdjust, MenuRowPages(kFinaleHudMenuItems), &MenuMovePx<FinaleHudNudgeScreen>, true, true,
	FinaleHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageItemHud, (kItemHudMenuItems), ItemHudMenuKey, ItemHudMenuAdjust, MenuRowPages(kItemHudMenuItems), &MenuMovePx<ItemHudNudgeScreen>, true, true,
	ItemHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDirectorHud, (kDirectorHudMenuItems), DirectorHudMenuKey, DirectorHudMenuAdjust, MenuRowPages(kDirectorHudMenuItems), &MenuMovePx<DirHudNudgeScreen>, true, true,
	DirectorHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHideVanillaHud, (kHideVanillaHudMenuItems), StockHudMenuKey, MenuIgnoreInput, MenuRowPages(kHideVanillaHudMenuItems), nullptr, false, false,
	HideVanillaHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageExtraAmmoHud, (kExtraAmmoHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kExtraAmmoHudMenuItems), &MenuMovePx<AmmoHudNudgeScreen>, true, true,
	ExtraAmmoHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageControlHud, (kControlHudMenuItems), ControlHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kControlHudMenuItems), &MenuMovePx<CapHudNudgeScreen>, true, true,
	ControlHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFireGateHud, (kFireGateHudMenuItems), FireGateHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kFireGateHudMenuItems), &MenuMovePx<FireGateHudNudgeScreen>, true, true,
	FireGateHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHazardHud, (kHazardHudMenuItems), HazardHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kHazardHudMenuItems), &MenuMovePx<HazHudNudgeScreen>, true, true,
	HazardHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageEmsHud, (kEmsHudMenuItems), StockHudMenuKey, MenuIgnoreInput, MenuRowPages(kEmsHudMenuItems), nullptr, false, false,
	EmsHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCrosshairHub, (kCrosshairHubMenuItems), XhairMenuKey, MenuIgnoreInput, MenuRowPages(kCrosshairHubMenuItems), nullptr, false, false,
	XhairHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageHelpDebug, (kHelpDebugMenuItems), HelpDebugMenuKey, MenuIgnoreInput, MenuRowPages(kHelpDebugMenuItems), nullptr, false, false,
	HelpDebugMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLocalCharacterHub, (kLocalCharacterHubMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalCharacterHubMenuItems), nullptr, false, false,
	LocalCharacterHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageStaticCrosshair, (kStaticCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kStaticCrosshairMenuItems), nullptr, false, false,
	XhairStaticMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRingCrosshair, (kRingCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kRingCrosshairMenuItems), nullptr, false, false,
	XhairRingMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCfCrosshair, (kCfXhairMenuItems), CfXhairMenuKey, CfXhairMenuAdjust, MenuRowPages(kCfXhairMenuItems), nullptr, false, false,
	CfXhairMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCfFeedback, (kCfFeedbackMenuItems), CfFeedbackMenuKey, CfFeedbackMenuAdjust, MenuRowPages(kCfFeedbackMenuItems), nullptr, false, false,
	CfFeedbackMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTextureCrosshair, (kTextureCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kTextureCrosshairMenuItems), nullptr, false, false,
	XhairTextureMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBackgroundEngine, (kBackgroundEngineMenuItems), BackgroundEngineMenuKey, BackgroundEngineMenuAdjust, MenuRowPages(kBackgroundEngineMenuItems), nullptr, false, false,
	BackgroundEngineMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCfgOverride, (kCfgOverrideMenuItems), CfgOverrideMenuKey, CfgOverrideMenuAdjust, MenuRowPages(kCfgOverrideMenuItems), nullptr, false, false,
	CfgOverrideMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageClientDmgNum, (kClientDmgNumMenuItems), ClientDmgNumMenuKey, ClientDmgNumMenuAdjust, MenuRowPages(kClientDmgNumMenuItems), nullptr, true, true,
	ClientDmgNumMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDamageKillHud, (kDamageKillHudMenuItems), DamageKillHudMenuKey, DamageKillHudMenuAdjust, MenuRowPages(kDamageKillHudMenuItems), &MenuMovePx<DamageKillHudNudgeCounter>, true, true,
	DamageKillHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageColorCorrection, (kColorCorrectionMenuItems), VisualClientMenuKey, MenuIgnoreInput, MenuRowPages(kColorCorrectionMenuItems), nullptr, false, true,
	ColorCorrectionMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDspLock, (kDspLockMenuItems), AudioClientMenuKey, MenuIgnoreInput, MenuRowPages(kDspLockMenuItems), nullptr, false, false,
	DspLockMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageExplosionFlash, (kExplosionFlashMenuItems), ExplosionFlashKey, ExplosionFlashAdjust, MenuRowPages(kExplosionFlashMenuItems), nullptr, false, false,
	ExplosionFlashPaint)
SKEETO_MENU_ROUTE(kMenuPageGunFeel, (kGunFeelMenuItems), AudioClientMenuKey, AudioClientMenuAdjust, MenuRowPages(kGunFeelMenuItems), nullptr, false, false,
	GunFeelMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageInfectedHp, (kInfectedHpMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kInfectedHpMenuItems), nullptr, false, true,
	InfectedHpMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSilentSi, (kSilentSiMenuItems), ClientFeatureHubMenuKey, ClientFeatureHubMenuAdjust, MenuRowPages(kSilentSiMenuItems), nullptr, false, true,
	ClientFeatureHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageStaggerHud, (kStaggerHudMenuItems), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, MenuRowPages(kStaggerHudMenuItems), nullptr, false, false,
	StaggerHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageAmmoGfxHud, (kAmmoGfxHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kAmmoGfxHudMenuItems), g_ammoGauge.style == 1 ? &MenuMovePx<AmmoSegHudNudgeScreen> : nullptr, true, true,
	AmmoGfxHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageThrowNoticeHud, (kThrowNoticeHudMenuItems), ThrowNoticeHudMenuKey, MenuIgnoreInput, MenuRowPages(kThrowNoticeHudMenuItems), &MenuMovePx<ThrowNoticeHudNudgeScreen>, false, true,
	ThrowNoticeHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBotNames, (kBotNamesMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kBotNamesMenuItems), nullptr, false, true,
	ClientFeatureHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSpotlightVision, (kSpotlightVisionMenuItems), VisualClientMenuKey, SpotlightVisionAdjustSelected, MenuRowPages(kSpotlightVisionMenuItems), nullptr, false, false,
	SpotlightVisionMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLegacyRedirect, (), MenuIgnoreInput, MenuIgnoreInput, 1, nullptr, false, false,
	MenuNoPaint)
SKEETO_MENU_ROUTE(kMenuPageElimLines, (kElimLinesMenuItems), ElimHudLinesMenuKey, MenuIgnoreInput, MenuRowPages(kElimLinesMenuItems), nullptr, false, false,
	ElimHudLinesMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBotNameEdit, (kBotNameEditMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kBotNameEditMenuItems), nullptr, false, true,
	ClientFeatureHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCareerArchive, (kCareerArchiveMenuItems), CareerArchiveMenuKey, MenuIgnoreInput, CareerArchiveSectionCount(), nullptr, false, false,
	CareerArchiveMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMateLow, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<1>>, true, true,
	MateAlertHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMateSave, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<2>>, true, true,
	MateAlertHudMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageAmmoSegHud, (), MenuIgnoreInput, MenuIgnoreInput, 1, nullptr, true, true,
	MenuNoPaint)
SKEETO_MENU_ROUTE(kMenuPageTabBoardStyle, (kPanelStyleMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kPanelStyleMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChapStatsStyle, (kPanelStyleMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kPanelStyleMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageNavDisplay, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false, false,
	NavigationMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageNavRoute, (), NavigationMenuKey, NavMenuAdjust, MenuPageCountForItems(NavMenuPageRows(page, 0)), nullptr, false, false,
	NavigationMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageNavSupplies, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false, false,
	NavigationMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageNavWeapons, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false, false,
	NavigationMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageDisclaimer, (), DisclaimerMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	DisclaimerMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageLocalCharacterPick, (), LocalListenHubMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	LocalCharacterPickMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSafeMusicList, (), SafeMusicMenuKey, MenuIgnoreInput, MenuPageCountForItems(SafeMusicCatalogEntryCount()), nullptr, false, false,
	SafeMusicMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageCacheOffload, (kCacheOffloadMenuItems), CrashGuardHubMenuKey, CacheHudMenuAdjust, MenuRowPages(kCacheOffloadMenuItems), g_cacheOffload.enabled ? &MenuMovePx<CacheOffloadHudNudge> : nullptr, g_cacheOffload.enabled, g_cacheOffload.enabled,
	CrashGuardHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageTpsAim, (kTpsAimMenuItems), TpsAimMenuKey, MenuIgnoreInput, TpsAimMenuPageCount(), nullptr, false, false,
	TpsAimMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSupplyRadarItems, (), SupplyRadarMenuKey, RadarMenuAdjust, MenuPageCountForItems(RadarMenuItemCount(false)), nullptr, false, false,
	SupplyRadarMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSupplyRadarLayout, (), SupplyRadarMenuKey, RadarMenuAdjust, MenuPageCountForItems(RadarMenuItemCount(true)), nullptr, false, false,
	SupplyRadarMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChatUiPosition, (kChatUiPositionMenuItems), NativeUiPagesMenuKey, MenuIgnoreInput, ChatUiPositionMenuPageCount(), &NativeUiMenuNudge, false, false,
	NativeUiPagesMenuPaint)
SKEETO_MENU_ROUTE(kMenuPagePluginPlatform, (), PluginHubMenuKey, MenuIgnoreInput, PluginMenuPageCount(page), nullptr, false, false,
	PluginHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPagePluginPage, (), PluginHubMenuKey, PluginHubMenuAdjust, PluginMenuPageCount(page), nullptr, false, false,
	PluginHubMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSearch, (), MenuDiscoveryKey, MenuIgnoreInput, MenuDiscoveryPageCount(), nullptr, false, false,
	MenuDiscoveryPaint)
SKEETO_MENU_ROUTE(kMenuPageFpbDiag, (), FpbMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	FpbMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageFeedbackPicker, (), FeedbackPickerDigit, MenuIgnoreInput, FeedbackPickerPageCount(), nullptr, false, false,
	FeedbackPickerPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeMeleeSkeet, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeLevel, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeSkeet, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeTongueCut, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeMeleeCrown, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeCrown, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeRockSkeet, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeTankSlayer, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeBlackWhite, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageWorldInteraction, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint)
SKEETO_MENU_ROUTE(kMenuPageDeadPrintParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageOrbitParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageKoiParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageVesperParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageSodaParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRelayParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRegaliaParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageRushParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBloomParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMw4Parts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageBf6Parts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint)
SKEETO_MENU_ROUTE(kMenuPagePhilosophy, (), PhilosophyMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	PhilosophyPaint)
SKEETO_MENU_ROUTE(kMenuPageSponsor, (), SponsorMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	SponsorMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageMacros, (kMacroMenuItems), MacroMenuKey, MenuIgnoreInput, MacroMenuPageCount(), nullptr, false, false,
	MacroMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageChatUi, (kNativeUiMenuItems), NativeUiPagesMenuKey, NativeUiMenuAdjust, NativeUiMenuPageCount(page), nullptr, false, false,
	NativeUiPagesMenuPaint)
SKEETO_MENU_ROUTE(kMenuPageConsoleUi, (kNativeUiMenuItems), NativeUiPagesMenuKey, NativeUiMenuAdjust, NativeUiMenuPageCount(page), nullptr, false, false,
	NativeUiPagesMenuPaint)
#else
#error Define SKEETO_MENU_IMPORT_PAGES or SKEETO_MENU_ROUTE before including this file.
#endif
