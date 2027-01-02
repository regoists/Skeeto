// Import each owner once at file scope in the two dispatchers. Route-only
// expansions (including the offline page enumerator) need no page headers.
#if defined(SKEETO_MENU_IMPORT_PAGES)
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "nativeui/skeeto_nativeui_game_menu.h"
#include "ui_main/skeeto_ui_main_menu.h"
#include "ui_esc/skeeto_ui_esc_menu.h"
#include "menu/pages/skeeto_ammo_menu.h"
#include "menu/pages/skeeto_audio_client_menu.h"
#include "menu/pages/skeeto_background_menu.h"
#include "menu/pages/skeeto_career_archive_menu.h"
#include "menu/pages/skeeto_cf_feedback_menu.h"
#include "menu/pages/skeeto_cf_xhair_menu.h"
#include "menu/pages/skeeto_cfg_override_menu.h"
#include "menu/pages/skeeto_client_convenience_menu.h"
#include "menu/pages/skeeto_client_dmg_num_menu.h"
#include "menu/pages/skeeto_client_feature_menu.h"
#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/pages/skeeto_crash_guard_menu.h"
#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "menu/pages/skeeto_damage_kill_hud_menu.h"
#include "menu/pages/skeeto_elim_menu.h"
#include "menu/pages/skeeto_fastload_menu.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/pages/skeeto_fpb_menu.h"
#include "menu/pages/skeeto_help_debug_menu.h"
#include "menu/pages/skeeto_hit_feedback_menu.h"
#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "menu/pages/skeeto_hud_nest_menu.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/pages/skeeto_killfeed_menu.h"
#include "menu/pages/skeeto_laser_round_menu.h"
#include "menu/pages/skeeto_last_music_menu.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/pages/skeeto_macro_menu.h"
#include "menu/pages/skeeto_map_hud_menu.h"
#include "menu/pages/skeeto_mate_menu.h"
#include "menu/pages/skeeto_memory_hud_menu.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "menu/pages/skeeto_philosophy_menu.h"
#include "menu/pages/skeeto_platform_menu.h"
#include "menu/pages/skeeto_plugins_menu.h"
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
#include "menu/pages/skeeto_world_names_menu.h"
#include "menu/pages/skeeto_world_notice_menu.h"
#include "menu/pages/skeeto_xhair_menu.h"

#elif defined(SKEETO_MENU_ROUTE)
// One route per numbered-menu page. Expanded by the flat paint, key, adjust, page-count,
// movement, preview and menu-paint switches, and read by tools/generate_menu_discovery.py.
// Fields: page, (row tables for search), key, adjust, page count, movement, layout preview, menu paint, paint.
// File order is the search catalog order, so keep related pages together.
SKEETO_MENU_ROUTE(kMenuPageRoot, (kMenuRootItems), MenuShellRootKey, MenuShellRootAdjust, MenuShellRootPageCount(), nullptr, false, false,
	MenuShellRootPaint(line, footerNav, pageNav, cTitle, cText, themed))
SKEETO_MENU_ROUTE(kMenuPageNavigation, (kNavCategoryItems), NavigationMenuKey, NavMenuAdjust, MenuPageCountForItems(NavCategoryItemCount()), nullptr, false, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBackItems, (kClientBackItemMenuItems), PlatformMenuKey, MenuIgnoreInput, MenuRowPages(kClientBackItemMenuItems), nullptr, false, false,
	BackItemsMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyRadar, (kRadarMainMenuItems), SupplyRadarMenuKey, RadarMenuAdjust, RadarMainMenuPageCount(), nullptr, false, false,
	SupplyRadarMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageSoundVolume, (kSoundVolumeControlMenuItems, kSoundVolumeMenuItems, kSoundVolumeAuxMenuItems), SoundVolumeMenuKey, SoundVolumeMenuAdjust, SoundVolumeMenuPageCount(), nullptr, false, false,
	SoundVolumeMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHudSuites, (kHudSuites), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuites), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSignal, (kSignalMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kSignalMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDeadPrint, (kDeadPrintMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kDeadPrintMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageOrbit, (kOrbitMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kOrbitMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageKoi, (kKoiMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kKoiMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageVesper, (kVesperMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kVesperMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSoda, (kSodaMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kSodaMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRelay, (kRelayMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kRelayMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRegalia, (kRegaliaMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kRegaliaMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRush, (kRushMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kRushMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBloom, (kBloomMenu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kBloomMenu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageMw4, (kMw4Menu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kMw4Menu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBf6, (kBf6Menu), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kBf6Menu), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSignalParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCustomHudHub, (kCustomHudMenu), CustomHudHubMenuKey, CustomHudHubMenuAdjust, CustomHudMenuPageCount(), nullptr, false, false,
	CustomHudHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHudSteamAvatars, (kHudSteamAvatarMenuItems), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSteamAvatarMenuItems), nullptr, false, false,
	HudSteamAvatarMenuPaint(line, rule, footerNav, cTitle, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageViewModel, (kViewModelMenuItems), ViewModelMenuKey, ViewModelMenuAdjust, ViewModelMenuPageCount(), nullptr, false, false,
	ViewModelMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFastLoad, (kFastLoadMenuItems), FastLoadMenuKey, MenuIgnoreInput, FastLoadMenuPageCount(page), nullptr, false, false,
	FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageFastLoadExperiments, (kFastLoadExperimentItems), FastLoadMenuKey, MenuIgnoreInput, FastLoadMenuPageCount(page), nullptr, false, false,
	FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageGameUi, (kGameUiMenuItems), GameUiHubMenuKey, MenuIgnoreInput, MenuRowPages(kGameUiMenuItems), nullptr, false, false,
	GameUiHubMenuPaint(line, rule, footerNav, cTitle, cText))
SKEETO_MENU_ROUTE(kMenuPageMainMenuUi, (kMainUiSetupItems), MainUiSetupMenuKey, MainUiSetupMenuAdjust, MenuRowPages(kMainUiSetupItems), nullptr, false, false,
	MainUiSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageEscMenuUi, (kEscUiSetupItems), EscUiSetupMenuKey, EscUiSetupMenuAdjust, MenuRowPages(kEscUiSetupItems), nullptr, false, false,
	EscUiSetupMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCombatVisual, (kCombatVisualMenuItems), CombatVisualMenuKey, MenuIgnoreInput, CombatVisualMenuPageCount(), nullptr, false, false,
	CombatVisualMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCampaignOutline, (kCampaignOutlineMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kCampaignOutlineMenuItems), nullptr, false, false,
	CampaignOutlineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageInteractScan, (kInteractScanMenuItems), InteractScanMenuKey, InteractScanMenuAdjust, MenuRowPages(kInteractScanMenuItems), nullptr, false, false,
	InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageInteractScanFilter, (kInteractScanFilterMenuItems), InteractScanMenuKey, MenuIgnoreInput, MenuRowPages(kInteractScanFilterMenuItems), nullptr, false, false,
	InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageViewRollSetup, (kViewRollMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kViewRollMenuItems), nullptr, false, false,
	ViewRollSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageShotgunReload, (kShotgunReloadMenuItems), ShotgunReloadMenuKey, MenuIgnoreInput, MenuRowPages(kShotgunReloadMenuItems), nullptr, false, false,
	ShotgunReloadMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageXhairThirdPerson, (kXhairTpMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kXhairTpMenuItems), nullptr, false, false,
	XhairTpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHoldSemiSetup, (kHoldSemiMenuItems), HoldSemiMenuKey, HoldSemiMenuAdjust, MenuRowPages(kHoldSemiMenuItems), nullptr, false, false,
	HoldSemiMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDissolveSetup, (kDissolveMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kDissolveMenuItems), nullptr, false, false,
	DissolveSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageAcidOutlineSetup, (kAcidOutlineMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kAcidOutlineMenuItems), nullptr, false, false,
	AcidOutlineSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWorldHud, (kWorldHudMenu), WorldHudPagesMenuKey, MenuIgnoreInput, WorldHudMenuPageCount(), nullptr, false, true,
	WorldHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageThrowLand, (kThrowLandMenuItems), ClientFeatureHubMenuKey, ClientFeatureHubMenuAdjust, MenuRowPages(kThrowLandMenuItems), nullptr, false, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWorldTankPredict, (kWorldTankPredictMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kWorldTankPredictMenuItems), nullptr, false, true,
	WorldTankPredictMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSiHeadMark, (kSiHeadMarkMenuItems), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, MenuRowPages(kSiHeadMarkMenuItems), nullptr, false, false,
	SiHeadMarkMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, pageNav))
SKEETO_MENU_ROUTE(kMenuPageNecolaStartup, (kNecolaStartupMenuItems), PlatformMenuKey, MenuIgnoreInput, MenuRowPages(kNecolaStartupMenuItems), nullptr, false, false,
	NecolaStartupMenuPaint(line, rule, footerNav, cTitle, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHitFeedback, (kHitFeedbackMenuItems), HitFeedbackMenuKey, HitFeedbackMenuAdjust, kHitFeedbackMenuPageCount, nullptr, false, false,
	HitFeedbackMenuPaint(line, rule, footerNav, pageNav, cTitle, cSection, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSkeetoScript, (kSkeetoScriptMenuItems), SkeetoScriptHubMenuKey, MenuIgnoreInput, SkeetoScriptMenuPageCount(), nullptr, false, false,
	SkeetoScriptHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageAlarmCarGlow, (kAlarmCarGlowMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuPageCountForItems(AlarmCarGlowMenuCount()), nullptr, false, false,
	AlarmCarGlowMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClientPerf, (kClientPerfMenuItems), SupplyScanMenuKey, MenuIgnoreInput, MenuPageCountForItems(ClientPerfMenuCount()), nullptr, false, false,
	ClientPerfMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageFreeCam, (kFreeCamMenuItems), FreeCamMenuKey, FreeCamMenuAdjust, MenuRowPages(kFreeCamMenuItems), nullptr, false, false,
	FreeCamMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageFpb, (kFpbMenuItems), FpbMenuKey, MenuIgnoreInput, FpbMenuPageCount(kMenuPageFpb), nullptr, false, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFpbDynamic, (kFpbDynamicMenuItems), FpbMenuKey, FpbMenuAdjust, FpbMenuPageCount(kMenuPageFpbDynamic), nullptr, false, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFpbPos, (kFpbPosMenuItems), FpbMenuKey, FpbMenuAdjust, FpbMenuPageCount(kMenuPageFpbPos), nullptr, false, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageParryFlash, (kParryFlashMenuItems), ClientFeatureHubMenuKey, ClientFeatureHubMenuAdjust, ParryFlashMenuPageCount(), nullptr, false, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyScan, (kSupplyScanMenuItems), SupplyScanMenuKey, SupplyScanMenuAdjust, SupplyScanMenuPageCount(), nullptr, false, false,
	SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyScanHud, (kSupplyScanHudMenuItems), SupplyScanMenuKey, SupplyScanMenuAdjust, MenuRowPages(kSupplyScanHudMenuItems), &MenuMovePx<SupplyScanHudNudgeScreen>, true, true,
	SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyScanFilter, (kSupplyScanFilterCatItems), SupplyScanMenuKey, MenuIgnoreInput, SupplyScanFilterPageCount(), nullptr, false, false,
	SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageMenuStyle, (kMenuStyleItems), MenuShellStyleKey, MenuShellStyleAdjust, MenuShellStylePageCount(), MenuNudgePanel, false, false,
	MenuShellStylePaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cSection, cAdjust, onoff, col, themed, background))
SKEETO_MENU_ROUTE(kMenuPageLocalDebugCvars, (kLocalDebugMenuItems), LocalListenHubMenuKey, LocalListenHubMenuAdjust, LocalDebugMenuPageCount(), nullptr, false, false,
	LocalDebugCvarsMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageSurvivorGlow, (kSurvivorGlowMenuItems), SurvivorGlowMenuKey, SurvivorGlowMenuAdjust, SurvivorGlowMenuPageCount(), nullptr, false, false,
	SurvivorGlowMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClientConvenience, (kClientConvenienceMenuItems), ClientConvenienceMenuKey, MenuIgnoreInput, MenuRowPages(kClientConvenienceMenuItems), nullptr, false, false,
	ClientConvenienceMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col, cHint))
SKEETO_MENU_ROUTE(kMenuPageForceCvar, (kForceCvarMenuItems), ForceCvarMenuKey, ForceCvarMenuAdjust, MenuRowPages(kForceCvarMenuItems), nullptr, false, true,
	ForceCvarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCrashGuard, (kCrashGuardMenuItems), CrashGuardHubMenuKey, CrashGuardHubMenuAdjust, MenuRowPages(kCrashGuardMenuItems), nullptr, false, false,
	CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClearDecals, (kClearDecalsMenuItems), CrashGuardHubMenuKey, CrashGuardHubMenuAdjust, MenuRowPages(kClearDecalsMenuItems), nullptr, false, false,
	CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWModelScale, (kWModelScaleMenuItems), WModelScaleMenuKey, WModelScaleMenuAdjust, MenuRowPages(kWModelScaleMenuItems), nullptr, false, false,
	WModelScaleMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageOverlayHud, (kOverlayHudRootMenuItems), OverlayHudHubMenuKey, MenuIgnoreInput, MenuPageCountForItems(OverlayHudRootMenuItemCount()), nullptr, false, true,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageOverlayAmmo, (kOverlayAmmoEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false, true,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageOverlayReload, (kOverlayReloadEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false, true,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageOverlayFireGate, (kOverlayFireEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false, true,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageLocalListen, (kLocalListenMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalListenMenuItems), nullptr, false, false,
	LocalListenMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageLocalBug, (kLocalBugMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalBugMenuItems), nullptr, false, false,
	LocalBugMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageLocalDirector, (kLocalDirectorMenuItems), LocalListenHubMenuKey, LocalListenHubMenuAdjust, MenuRowPages(kLocalDirectorMenuItems), &MenuMovePx<LocalDirectorNudgeScreen>, true, true,
	LocalDirectorMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageLocalSlots, (kLocalSlotsMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalSlotsMenuItems), nullptr, false, false,
	LocalSlotsMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageLastMusic, (kLastMusicMenuItems), LastMusicMenuKey, LastMusicMenuAdjust, MenuRowPages(kLastMusicMenuItems), LastMusicMenuOptions().adjustSelection == 2 ? &MenuMovePx<LastMusicNudgeNotice> : nullptr, false, false,
	LastMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSafeMusic, (kSafeMusicMenuItems), SafeMusicMenuKey, SafeMusicMenuAdjust, MenuRowPages(kSafeMusicMenuItems), nullptr, false, false,
	SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSiWarningHud, (kSiWarningMenuItems), SiWarningHudMenuKey, SiWarningHudMenuAdjust, MenuRowPages(kSiWarningMenuItems), &MenuMovePx<MenuNudgeSiWarning>, true, true,
	SiWarningHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWorldNamesColor, (kWorldNamesMenuItems), WorldNamesMenuKey, WorldNamesMenuAdjust, MenuRowPages(kWorldNamesMenuItems), nullptr, false, false,
	WorldNamesMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStats, (kChapStatsMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsSize, (kChapStatsSizeMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsSizeMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsDisplay, (kChapStatsDisplayMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsDisplayMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsScoreHud, (kChapStatsScoreHudMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsScoreHudMenuItems), &MenuMovePx<MenuNudgeScoreHud>, true, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageElimHud, (kElimHudMenuItems), ElimHudMenuKey, ElimHudMenuAdjust, MenuRowPages(kElimHudMenuItems), &MenuMovePx<ElimNudgeScreen>, true, true,
	ElimHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTeamHealth, (kTeamHealthMenuItems), TeamHudMenuKey, TeamHudMenuAdjust, MenuRowPages(kTeamHealthMenuItems), &MenuMovePx<TeamHudNudgeScreen>, true, true,
	TeamHealthMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageKillFeed, (kKillFeedMenuItems), KillFeedHudMenuKey, KillFeedHudMenuAdjust, MenuRowPages(kKillFeedMenuItems), &MenuMovePx<KillFeedNudgeScreen>, true, true,
	KillFeedMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageNetGraphHud, (kNetGraphHudMenuItems), NetGraphHudMenuKey, NetGraphHudMenuAdjust, MenuRowPages(kNetGraphHudMenuItems), &MenuMovePx<NetGraphHudNudgeScreen>, true, true,
	NetGraphHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMemoryHud, (kMemoryHudMenuItems), MemoryHudMenuKey, MemoryHudMenuAdjust, MenuRowPages(kMemoryHudMenuItems), &MenuMovePx<MemoryHudNudgeScreen>, true, true,
	MemoryHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageAdrenalineHud, (kAdrenalineHudMenuItems), AdrenalineHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kAdrenalineHudMenuItems), &MenuMovePx<AdrenHudNudgeScreen>, true, true,
	AdrenalineHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTongueCutHud, (kTongueCutHudMenuItems), TongueCutHudMenuKey, TongueCutHudMenuAdjust, MenuRowPages(kTongueCutHudMenuItems), &MenuMovePx<MenuNudgeTongueCut>, true, true,
	TongueCutHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTabBoard, (kTabBoardMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kTabBoardMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageVoiceHud, (kVoiceHudMenuItems), VoiceHudMenuKey, VoiceHudMenuAdjust, MenuRowPages(kVoiceHudMenuItems), &MenuMovePx<VoiceHudNudgeScreen>, true, true,
	VoiceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageUpgradeAmmoHud, (kUpgradeAmmoHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kUpgradeAmmoHudMenuItems), &MenuMovePx<UpgradeAmmoHudNudgeScreen>, true, true,
	UpgradeAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageBwSelfHud, (kBwSelfHudMenuItems), VoiceHudMenuKey, VoiceHudMenuAdjust, MenuRowPages(kBwSelfHudMenuItems), &MenuMovePx<BwSelfHudNudgeScreen>, true, true,
	BwSelfHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMateLast, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<0>>, true, true,
	MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWitchStartleHud, (kWitchStartleHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kWitchStartleHudMenuItems), &MenuMovePx<WitchStartleHudNudgeScreen>, true, true,
	WitchStartleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageLaserRoundNotice, (kLaserRoundNoticeMenuItems), LaserRoundNoticeMenuKey, LaserRoundNoticeMenuAdjust, MenuRowPages(kLaserRoundNoticeMenuItems), &MenuMovePx<LaserRoundHudNudgeScreen>, true, true,
	LaserRoundNoticeMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageTankSpawnNotice, (kTankSpawnNoticeMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kTankSpawnNoticeMenuItems), &MenuMovePx<TankNoticeHudNudgeScreen>, true, true,
	TankSpawnNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTankRockNotice, (kTankRockNoticeMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kTankRockNoticeMenuItems), &MenuMovePx<TankRockNoticeHudNudgeScreen>, true, true,
	TankRockNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageRouteProgressHud, (kRouteProgressHudMenuItems), RouteProgressHudMenuKey, RouteProgressHudMenuAdjust, MenuRowPages(kRouteProgressHudMenuItems), &MenuMovePx<MenuNudgeRouteProgress>, true, true,
	RouteProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDirectorPhaseHud, (kDirectorPhaseHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kDirectorPhaseHudMenuItems), &MenuMovePx<DirectorPhaseHudNudgeScreen>, true, true,
	DirectorPhaseHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageKillStreakHud, (kKillStreakHudMenuItems), KillStreakHudMenuKey, KillStreakHudMenuAdjust, MenuRowPages(kKillStreakHudMenuItems), &MenuMovePx<KillStreakHudNudgeScreen>, true, true,
	KillStreakHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBossPresenceHud, (kBossPresenceMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kBossPresenceMenuItems), &MenuMovePx<BossPresenceHudNudgeScreen>, true, true,
	BossPresenceHudMenuPaint(line, rule, footerNav, cTitle, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSiPresenceHud, (kSiPresenceHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kSiPresenceHudMenuItems), &MenuMovePx<SiPresenceHudNudgeScreen>, true, true,
	SiPresenceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTankTargetHud, (kTankTargetHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kTankTargetHudMenuItems), &MenuMovePx<TankTargetHudNudgeScreen>, true, true,
	TankTargetHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDamageSourceHud, (kDamageSourceHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kDamageSourceHudMenuItems), &MenuMovePx<DamageSourceHudNudgeScreen>, true, true,
	DamageSourceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFriendlyFireHud, (kFriendlyFireHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kFriendlyFireHudMenuItems), &MenuMovePx<FriendlyFireHudNudgeScreen>, true, true,
	FriendlyFireHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSiAggroHud, (kSiAggroHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kSiAggroHudMenuItems), &MenuMovePx<SiAggroHudNudgeScreen>, true, true,
	SiAggroHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWitchRageHud, (kWitchRageHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kWitchRageHudMenuItems), &MenuMovePx<WitchRageHudNudgeScreen>, true, true,
	WitchRageHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageBossDmgBoardHud, (kBossDmgBoardHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kBossDmgBoardHudMenuItems), &MenuMovePx<BossDmgBoardNudgeScreen>, true, true,
	BossDmgBoardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageIgniteHud, (kIgniteHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kIgniteHudMenuItems), &MenuMovePx<IgniteHudNudgeScreen>, true, true,
	IgniteHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWitchHpHud, (kWitchHpHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kWitchHpHudMenuItems), &MenuMovePx<WitchHpHudNudgeScreen>, true, true,
	WitchHpHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageInteractHud, (kInteractHudMenuItems), InteractHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kInteractHudMenuItems), &MenuMovePx<InteractHudNudgeScreen>, true, true,
	InteractHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageShoveHud, (kShoveHudMenuItems), ShoveHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kShoveHudMenuItems), &MenuMovePx<ShoveHudNudgeScreen>, true, true,
	ShoveHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWorldClock, (kClockHudMenuItems), ClockHudMenuKey, ClockHudMenuAdjust, MenuRowPages(kClockHudMenuItems), &MenuMovePx<ClockNudgeScreen>, true, true,
	ClockHudMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageSpeed, (kSpeedMenuItems), SpeedHudMenuKey, SpeedHudMenuAdjust, MenuRowPages(kSpeedMenuItems), &MenuMovePx<SpeedNudgeScreen>, true, true,
	SpeedHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageRoundTimer, (kRoundTimerMenuItems), RoundTimerHudMenuKey, RoundTimerHudMenuAdjust, MenuRowPages(kRoundTimerMenuItems), &MenuMovePx<TimerNudgeScreen>, true, true,
	RoundTimerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMapProgressHud, (kMapProgressHudMenuItems), MapProgressHudMenuKey, MapProgressHudMenuAdjust, MenuRowPages(kMapProgressHudMenuItems), &MenuMovePx<MapHudNudgeScreen>, true, true,
	MapProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageRescueProgressHud, (kRescueProgressHudMenuItems), RescueProgressHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kRescueProgressHudMenuItems), &MenuMovePx<ReviveHudNudgeScreen>, true, true,
	RescueProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFinaleHud, (kFinaleHudMenuItems), FinaleHudMenuKey, FinaleHudMenuAdjust, MenuRowPages(kFinaleHudMenuItems), &MenuMovePx<FinaleHudNudgeScreen>, true, true,
	FinaleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageItemHud, (kItemHudMenuItems), ItemHudMenuKey, ItemHudMenuAdjust, MenuRowPages(kItemHudMenuItems), &MenuMovePx<ItemHudNudgeScreen>, true, true,
	ItemHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDirectorHud, (kDirectorHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kDirectorHudMenuItems), &MenuMovePx<DirHudNudgeScreen>, true, true,
	DirectorHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageHideVanillaHud, (kHideVanillaHudMenuItems), StockHudMenuKey, MenuIgnoreInput, MenuRowPages(kHideVanillaHudMenuItems), nullptr, false, false,
	HideVanillaHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageExtraAmmoHud, (kExtraAmmoHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kExtraAmmoHudMenuItems), &MenuMovePx<AmmoHudNudgeScreen>, true, true,
	ExtraAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageControlHud, (kControlHudMenuItems), ControlHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kControlHudMenuItems), &MenuMovePx<CapHudNudgeScreen>, true, true,
	ControlHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFireGateHud, (kFireGateHudMenuItems), FireGateHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kFireGateHudMenuItems), &MenuMovePx<FireGateHudNudgeScreen>, true, true,
	FireGateHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageHazardHud, (kHazardHudMenuItems), HazardHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kHazardHudMenuItems), &MenuMovePx<HazHudNudgeScreen>, true, true,
	HazardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageEmsHud, (kEmsHudMenuItems), StockHudMenuKey, MenuIgnoreInput, MenuRowPages(kEmsHudMenuItems), nullptr, false, false,
	EmsHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCrosshairHub, (kCrosshairHubMenuItems), XhairMenuKey, MenuIgnoreInput, MenuRowPages(kCrosshairHubMenuItems), nullptr, false, false,
	XhairHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHelpDebug, (kHelpDebugMenuItems), HelpDebugMenuKey, MenuIgnoreInput, MenuRowPages(kHelpDebugMenuItems), nullptr, false, false,
	HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLocalCharacterHub, (kLocalCharacterHubMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalCharacterHubMenuItems), nullptr, false, false,
	LocalCharacterHubMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageStaticCrosshair, (kStaticCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kStaticCrosshairMenuItems), nullptr, false, false,
	XhairStaticMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRingCrosshair, (kRingCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kRingCrosshairMenuItems), nullptr, false, false,
	XhairRingMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCfCrosshair, (kCfXhairMenuItems), CfXhairMenuKey, CfXhairMenuAdjust, MenuRowPages(kCfXhairMenuItems), nullptr, false, false,
	CfXhairMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageCfFeedback, (kCfFeedbackMenuItems), CfFeedbackMenuKey, CfFeedbackMenuAdjust, MenuRowPages(kCfFeedbackMenuItems), nullptr, false, false,
	CfFeedbackMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageTextureCrosshair, (kTextureCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kTextureCrosshairMenuItems), nullptr, false, false,
	XhairTextureMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBackgroundEngine, (kBackgroundEngineMenuItems), BackgroundEngineMenuKey, BackgroundEngineMenuAdjust, MenuRowPages(kBackgroundEngineMenuItems), nullptr, false, false,
	BackgroundEngineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCfgOverride, (kCfgOverrideMenuItems), CfgOverrideMenuKey, CfgOverrideMenuAdjust, MenuRowPages(kCfgOverrideMenuItems), nullptr, false, false,
	CfgOverrideMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClientDmgNum, (kClientDmgNumMenuItems), ClientDmgNumMenuKey, ClientDmgNumMenuAdjust, MenuRowPages(kClientDmgNumMenuItems), nullptr, true, true,
	ClientDmgNumMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDamageKillHud, (kDamageKillHudMenuItems), DamageKillHudMenuKey, DamageKillHudMenuAdjust, MenuRowPages(kDamageKillHudMenuItems), &MenuMovePx<DamageKillHudNudgeCounter>, true, true,
	DamageKillHudMenuPaint(line, rule, footerNav, cTitle, cText, RGB(255, 222, 80), cAdjust))
SKEETO_MENU_ROUTE(kMenuPageColorCorrection, (kColorCorrectionMenuItems), VisualClientMenuKey, MenuIgnoreInput, MenuRowPages(kColorCorrectionMenuItems), nullptr, false, true,
	ColorCorrectionMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDspLock, (kDspLockMenuItems), AudioClientMenuKey, MenuIgnoreInput, MenuRowPages(kDspLockMenuItems), nullptr, false, false,
	DspLockMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageExplosionFlash, (kExplosionFlashMenuItems), ExplosionFlashKey, ExplosionFlashAdjust, MenuRowPages(kExplosionFlashMenuItems), nullptr, false, false,
	ExplosionFlashPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageGunFeel, (kGunFeelMenuItems), AudioClientMenuKey, AudioClientMenuAdjust, MenuRowPages(kGunFeelMenuItems), nullptr, false, false,
	GunFeelMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageInfectedHp, (kInfectedHpMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kInfectedHpMenuItems), nullptr, false, true,
	InfectedHpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSilentSi, (kSilentSiMenuItems), ClientFeatureHubMenuKey, ClientFeatureHubMenuAdjust, MenuRowPages(kSilentSiMenuItems), nullptr, false, true,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageStaggerHud, (kStaggerHudMenuItems), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, MenuRowPages(kStaggerHudMenuItems), nullptr, false, false,
	StaggerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageAmmoGfxHud, (kAmmoGfxHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kAmmoGfxHudMenuItems), g_ammoGfxStyle == 1 ? &MenuMovePx<MenuNudgeAmmoSeg> : nullptr, true, true,
	AmmoGfxHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageThrowNoticeHud, (kThrowNoticeHudMenuItems), ThrowNoticeHudMenuKey, MenuIgnoreInput, MenuRowPages(kThrowNoticeHudMenuItems), &MenuMovePx<ThrowNoticeHudNudgeScreen>, false, true,
	ThrowNoticeHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageBotNames, (kBotNamesMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kBotNamesMenuItems), nullptr, false, true,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSpotlightVision, (kSpotlightVisionMenuItems), VisualClientMenuKey, SpotlightVisionAdjustSelected, MenuRowPages(kSpotlightVisionMenuItems), nullptr, false, false,
	SpotlightVisionMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLegacyRedirect, (), MenuIgnoreInput, MenuIgnoreInput, 1, nullptr, false, false,
	(void)0)
SKEETO_MENU_ROUTE(kMenuPageElimLines, (kElimLinesMenuItems), ElimHudLinesMenuKey, MenuIgnoreInput, MenuRowPages(kElimLinesMenuItems), nullptr, false, false,
	ElimHudLinesMenuPaint(line, rule, footerNav, cTitle, cHint))
SKEETO_MENU_ROUTE(kMenuPageBotNameEdit, (kBotNameEditMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kBotNameEditMenuItems), nullptr, false, true,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCareerArchive, (kCareerArchiveMenuItems), CareerArchiveMenuKey, MenuIgnoreInput, CareerArchiveSectionCount(), nullptr, false, false,
	CareerArchiveMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection))
SKEETO_MENU_ROUTE(kMenuPageMateLow, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<1>>, true, true,
	MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMateSave, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<2>>, true, true,
	MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageAmmoSegHud, (), MenuIgnoreInput, MenuIgnoreInput, 1, nullptr, true, true,
	(void)0)
SKEETO_MENU_ROUTE(kMenuPageTabBoardStyle, (kPanelStyleMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kPanelStyleMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsStyle, (kPanelStyleMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kPanelStyleMenuItems), nullptr, false, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavDisplay, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavRoute, (), NavigationMenuKey, NavMenuAdjust, MenuPageCountForItems(NavMenuPageRows(page, 0)), nullptr, false, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavSupplies, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavWeapons, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDisclaimer, (), DisclaimerMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	DisclaimerMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted))
SKEETO_MENU_ROUTE(kMenuPageLocalCharacterPick, (), LocalListenHubMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	LocalCharacterPickMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageSafeMusicList, (), SafeMusicMenuKey, MenuIgnoreInput, MenuPageCountForItems(SafeMusicCatalog().count), nullptr, false, false,
	SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageCacheOffload, (kCacheOffloadMenuItems), CrashGuardHubMenuKey, CacheHudMenuAdjust, MenuRowPages(kCacheOffloadMenuItems), g_optCacheOffload ? &MenuMovePx<MenuNudgeCacheHud> : nullptr, g_optCacheOffload, g_optCacheOffload,
	CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageTpsAim, (kTpsAimMenuItems), TpsAimMenuKey, MenuIgnoreInput, MenuRowPages(kTpsAimMenuItems), nullptr, false, false,
	TpsAimMenuPaint(line, rule, footerNav, cTitle, cHint))
SKEETO_MENU_ROUTE(kMenuPageSupplyRadarItems, (), SupplyRadarMenuKey, RadarMenuAdjust, MenuPageCountForItems(RadarMenuItemCount(false)), nullptr, false, false,
	SupplyRadarMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageSupplyRadarLayout, (), SupplyRadarMenuKey, RadarMenuAdjust, MenuPageCountForItems(RadarMenuItemCount(true)), nullptr, false, false,
	SupplyRadarMenuPaint(painter))
SKEETO_MENU_ROUTE(kMenuPageChatUi, (), NativeUiPagesMenuKey, NativeUiRouteAdjust, MenuPageCountForItems(NativeUiMenuCount(NativeUiMenuTarget(page))), nullptr, false, false,
	NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageConsoleUi, (), NativeUiPagesMenuKey, NativeUiRouteAdjust, MenuPageCountForItems(NativeUiMenuCount(NativeUiMenuTarget(page))), nullptr, false, false,
	NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageChatUiPosition, (kChatUiPositionMenuItems), NativeUiPagesMenuKey, MenuIgnoreInput, MenuRowPages(kChatUiPositionMenuItems), &MenuMoveChatPosition, false, false,
	NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPagePluginPlatform, (), PluginHubMenuKey, MenuIgnoreInput, PluginMenuPageCount(page), nullptr, false, false,
	PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPagePluginPage, (), PluginHubMenuKey, PluginHubMenuAdjust, PluginMenuPageCount(page), nullptr, false, false,
	PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSearch, (), MenuDiscoveryKey, MenuIgnoreInput, MenuDiscoveryPageCount(page), nullptr, false, false,
	MenuDiscoveryPaint(line,rule,footerNav,pageNav,cTitle,cText,cHint,cAccent,chrome))
SKEETO_MENU_ROUTE(kMenuPageFpbDiag, (), FpbMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFeedbackPicker, (), FeedbackPickerDigit, MenuIgnoreInput, FeedbackPickerPageCount(), nullptr, false, false,
	FeedbackPickerPaint(line, rule, footerNav, pageNav, cTitle, cText, cAccent, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeMeleeSkeet, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeLevel, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeSkeet, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeTongueCut, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeMeleeCrown, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeCrown, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeRockSkeet, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeTankSlayer, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeBlackWhite, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldInteraction, (), WorldHudPagesMenuKey, WorldHudPagesMenuAdjust, 1, nullptr, false, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageDeadPrintParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageOrbitParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageKoiParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageVesperParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSodaParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRelayParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRegaliaParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRushParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBloomParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageMw4Parts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBf6Parts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSuiteParts), nullptr, false, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPagePhilosophy, (), PhilosophyMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	PhilosophyPaint(cText); footerNav())
SKEETO_MENU_ROUTE(kMenuPageSponsor, (), SponsorMenuKey, MenuIgnoreInput, 1, nullptr, false, false,
	SponsorMenuPaint())
SKEETO_MENU_ROUTE(kMenuPageMacros, (kMacroMenuItems), MacroMenuKey, MenuIgnoreInput, MenuRowPages(kMacroMenuItems), nullptr, false, false,
	MacroMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted))
#else
#error Define SKEETO_MENU_IMPORT_PAGES or SKEETO_MENU_ROUTE before including this file.
#endif
