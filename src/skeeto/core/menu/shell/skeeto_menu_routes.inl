// One route per numbered-menu page. Expanded by the flat paint, key, adjust, page-count,
// movement and preview switches, and read by tools/generate_menu_discovery.py.
// Fields: page, (row tables for search), key, adjust, page count, movement, layout preview, paint.
// File order is the search catalog order, so keep related pages together.
SKEETO_MENU_ROUTE(kMenuPageRoot, (kMenuRootItems), MenuShellRootKey, MenuIgnoreInput, MenuShellRootPageCount(), nullptr, false,
	MenuShellRootPaint(line, cTitle, cText, cAccent))
SKEETO_MENU_ROUTE(kMenuPageNavigation, (kNavCategoryItems), NavigationMenuKey, NavMenuAdjust, MenuPageCountForItems(NavCategoryItemCount()), nullptr, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBackItems, (kClientBackItemMenuItems), PlatformMenuKey, MenuIgnoreInput, MenuRowPages(kClientBackItemMenuItems), nullptr, false,
	BackItemsMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyRadar, (kRadarMainMenuItems), SupplyRadarMenuKey, RadarMenuAdjust, RadarMainMenuPageCount(), nullptr, false,
	SupplyRadarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSoundVolume, (kSoundVolumeControlMenuItems, kSoundVolumeMenuItems, kSoundVolumeAuxMenuItems), SoundVolumeMenuKey, SoundVolumeMenuAdjust, SoundVolumeMenuPageCount(), nullptr, false,
	SoundVolumeMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHudSuites, (kHudSuites), CustomHudHubMenuKey, MenuIgnoreInput, 1, nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSignal, (kSignalMenu), CustomHudHubMenuKey, MenuIgnoreInput, 1, nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDeadPrint, (kDeadPrintMenu), CustomHudHubMenuKey, MenuIgnoreInput, 1, nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageOrbit, (kOrbitMenu), CustomHudHubMenuKey, MenuIgnoreInput, 1, nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageKoi, (kKoiMenu), CustomHudHubMenuKey, MenuIgnoreInput, 1, nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSignalParts, (kHudSuiteParts), CustomHudHubMenuKey, MenuIgnoreInput, HudSuiteMenuPageCount(page), nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCustomHudHub, (kCustomHudMenu), CustomHudHubMenuKey, CustomHudHubMenuAdjust, CustomHudMenuPageCount(), nullptr, false,
	CustomHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHudSteamAvatars, (kHudSteamAvatarMenuItems), CustomHudHubMenuKey, MenuIgnoreInput, MenuRowPages(kHudSteamAvatarMenuItems), nullptr, false,
	HudSteamAvatarMenuPaint(line, rule, footerNav, cTitle, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageViewModel, (kViewModelMenuItems), ViewModelMenuKey, ViewModelMenuAdjust, ViewModelMenuPageCount(), nullptr, false,
	ViewModelMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFastLoad, (kFastLoadMenuItems), FastLoadMenuKey, MenuIgnoreInput, FastLoadMenuPageCount(page), nullptr, false,
	FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageFastLoadExperiments, (kFastLoadExperimentItems), FastLoadMenuKey, MenuIgnoreInput, FastLoadMenuPageCount(page), nullptr, false,
	FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageGameUi, (kGameUiMenuItems), GameUiHubMenuKey, MenuIgnoreInput, MenuRowPages(kGameUiMenuItems), nullptr, false,
	GameUiHubMenuPaint(line, rule, footerNav, cTitle, cText))
SKEETO_MENU_ROUTE(kMenuPageMainMenuUi, (kMainUiSetupItems), MainUiSetupMenuKey, MenuIgnoreInput, MenuRowPages(kMainUiSetupItems), nullptr, false,
	MainUiSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageEscMenuUi, (kEscUiSetupItems), EscUiSetupMenuKey, MenuIgnoreInput, MenuRowPages(kEscUiSetupItems), nullptr, false,
	EscUiSetupMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCombatVisual, (kCombatVisualMenuItems), CombatVisualMenuKey, MenuIgnoreInput, CombatVisualMenuPageCount(), nullptr, false,
	CombatVisualMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCampaignOutline, (kCampaignOutlineMenuItems), ClientUxScanMenuKey, MenuIgnoreInput, MenuRowPages(kCampaignOutlineMenuItems), nullptr, false,
	CampaignOutlineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageInteractScan, (kInteractScanMenuItems), InteractScanMenuKey, InteractScanMenuAdjust, MenuRowPages(kInteractScanMenuItems), nullptr, false,
	InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageInteractScanFilter, (kInteractScanFilterMenuItems), InteractScanMenuKey, MenuIgnoreInput, MenuRowPages(kInteractScanFilterMenuItems), nullptr, false,
	InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageViewRollSetup, (kViewRollMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kViewRollMenuItems), nullptr, false,
	ViewRollSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageShotgunReload, (kShotgunReloadMenuItems), ClientUxScanMenuKey, MenuIgnoreInput, MenuRowPages(kShotgunReloadMenuItems), nullptr, false,
	ShotgunReloadMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageXhairThirdPerson, (kXhairTpMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kXhairTpMenuItems), nullptr, false,
	XhairTpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHoldSemiSetup, (kHoldSemiMenuItems), HoldSemiMenuKey, MenuIgnoreInput, MenuRowPages(kHoldSemiMenuItems), nullptr, false,
	HoldSemiMenuPaint(line, rule, footerNav, cTitle, cText, cHint))
SKEETO_MENU_ROUTE(kMenuPageDissolveSetup, (kDissolveMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kDissolveMenuItems), nullptr, false,
	DissolveSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageAcidOutlineSetup, (kAcidOutlineMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuRowPages(kAcidOutlineMenuItems), nullptr, false,
	AcidOutlineSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWorldHud, (kWorldHudMenu), WorldHudPagesMenuKey, MenuIgnoreInput, WorldHudMenuPageCount(), nullptr, false,
	WorldHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageThrowLand, (kThrowLandMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kThrowLandMenuItems), nullptr, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWorldTankPredict, (kWorldTankPredictMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kWorldTankPredictMenuItems), nullptr, false,
	WorldTankPredictMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSiHeadMark, (kSiHeadMarkMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kSiHeadMarkMenuItems), nullptr, false,
	SiHeadMarkMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNecolaStartup, (kNecolaStartupMenuItems), PlatformMenuKey, MenuIgnoreInput, MenuRowPages(kNecolaStartupMenuItems), nullptr, false,
	NecolaStartupMenuPaint(line, rule, footerNav, cTitle, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHitFeedback, (kHitFeedbackMenuItems), HitFeedbackMenuKey, HitFeedbackMenuAdjust, kHitFeedbackMenuPageCount, nullptr, false,
	HitFeedbackMenuPaint(line, rule, footerNav, pageNav, cTitle, cSection, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSkeetoScript, (kSkeetoScriptMenuItems), SkeetoScriptHubMenuKey, MenuIgnoreInput, SkeetoScriptMenuPageCount(), nullptr, false,
	SkeetoScriptHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageAlarmCarGlow, (kAlarmCarGlowMenuItems), ClientUxScanMenuKey, ClientUxScanMenuAdjust, MenuPageCountForItems(AlarmCarGlowMenuCount()), nullptr, false,
	AlarmCarGlowMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClientPerf, (kClientPerfMenuItems), SupplyScanMenuKey, MenuIgnoreInput, MenuPageCountForItems(ClientPerfMenuCount()), nullptr, false,
	ClientPerfMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageFreeCam, (kFreeCamMenuItems), FreeCamMenuKey, FreeCamMenuAdjust, MenuRowPages(kFreeCamMenuItems), nullptr, false,
	FreeCamMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageFpb, (kFpbMenuItems), FpbMenuKey, MenuIgnoreInput, FpbMenuPageCount(kMenuPageFpb), nullptr, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFpbDynamic, (kFpbDynamicMenuItems), FpbMenuKey, FpbMenuAdjust, FpbMenuPageCount(kMenuPageFpbDynamic), nullptr, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFpbPos, (kFpbPosMenuItems), FpbMenuKey, FpbMenuAdjust, FpbMenuPageCount(kMenuPageFpbPos), nullptr, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageParryFlash, (kParryFlashMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, ParryFlashMenuPageCount(), nullptr, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyScan, (kSupplyScanMenuItems), SupplyScanMenuKey, SupplyScanMenuAdjust, SupplyScanMenuPageCount(), nullptr, false,
	SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyScanHud, (kSupplyScanHudMenuItems), SupplyScanMenuKey, SupplyScanMenuAdjust, MenuRowPages(kSupplyScanHudMenuItems), &MenuMovePx<SupplyScanHudNudgeScreen>, true,
	SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyScanFilter, (kSupplyScanFilterCatItems), SupplyScanMenuKey, MenuIgnoreInput, SupplyScanFilterPageCount(), nullptr, false,
	SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageMenuStyle, (kMenuStyleItems), MenuShellStyleKey, MenuShellStyleAdjust, MenuShellStylePageCount(), nullptr, false,
	MenuShellStylePaint(line, rule, footerNav, cTitle, cText, cHint, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLocalDebugCvars, (kLocalDebugMenuItems), LocalListenHubMenuKey, LocalListenHubMenuAdjust, LocalDebugMenuPageCount(), nullptr, false,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSurvivorGlow, (kSurvivorGlowMenuItems), SurvivorGlowMenuKey, SurvivorGlowMenuAdjust, SurvivorGlowMenuPageCount(), nullptr, false,
	SurvivorGlowMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClientConvenience, (kClientConvenienceMenuItems), ClientConvenienceMenuKey, MenuIgnoreInput, MenuRowPages(kClientConvenienceMenuItems), nullptr, false,
	ClientConvenienceMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col, cHint))
SKEETO_MENU_ROUTE(kMenuPageForceCvar, (kForceCvarMenuItems), ForceCvarMenuKey, ForceCvarMenuAdjust, MenuRowPages(kForceCvarMenuItems), nullptr, false,
	ForceCvarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCrashGuard, (kCrashGuardMenuItems), CrashGuardHubMenuKey, MenuIgnoreInput, MenuRowPages(kCrashGuardMenuItems), nullptr, false,
	CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClearDecals, (kClearDecalsMenuItems), CrashGuardHubMenuKey, MenuIgnoreInput, MenuRowPages(kClearDecalsMenuItems), nullptr, false,
	CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWModelScale, (kWModelScaleMenuItems), WModelScaleMenuKey, WModelScaleMenuAdjust, MenuRowPages(kWModelScaleMenuItems), nullptr, false,
	WModelScaleMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageOverlayHud, (kOverlayHudRootMenuItems), OverlayHudHubMenuKey, MenuIgnoreInput, MenuPageCountForItems(OverlayHudRootMenuItemCount()), nullptr, false,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageOverlayAmmo, (kOverlayAmmoEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageOverlayReload, (kOverlayReloadEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageOverlayFireGate, (kOverlayFireEditItems), OverlayHudHubMenuKey, OverlayHudHubMenuAdjust, MenuPageCountForItems(OverlayHudEditMenuItemCountForPage(page)), &MenuMovePx<MenuNudgeOverlayHud>, false,
	OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageLocalListen, (kLocalListenMenuItems, kLocalListenExtraMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuPageCountForItems(LocalListenMenuItemCount()), nullptr, false,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLocalBug, (kLocalBugMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalBugMenuItems), nullptr, false,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLocalDirector, (kLocalDirectorMenuItems), LocalListenHubMenuKey, LocalListenHubMenuAdjust, MenuRowPages(kLocalDirectorMenuItems), &MenuMovePx<LocalDirectorNudgeScreen>, true,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLocalSlots, (kLocalSlotsMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalSlotsMenuItems), nullptr, false,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLastMusic, (kLastMusicMenuItems), LastMusicMenuKey, LastMusicMenuAdjust, MenuRowPages(kLastMusicMenuItems), LastMusicMenuOptions().adjustSelection == 2 ? &MenuMovePx<LastMusicNudgeNotice> : nullptr, false,
	LastMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSafeMusic, (kSafeMusicMenuItems), SafeMusicMenuKey, SafeMusicMenuAdjust, MenuRowPages(kSafeMusicMenuItems), nullptr, false,
	SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSiWarningHud, (kSiWarningMenuItems), SiWarningHudMenuKey, SiWarningHudMenuAdjust, MenuRowPages(kSiWarningMenuItems), &MenuMovePx<MenuNudgeSiWarning>, true,
	SiWarningHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageWorldNamesColor, (kWorldNamesMenuItems), WorldNamesMenuKey, WorldNamesMenuAdjust, MenuRowPages(kWorldNamesMenuItems), nullptr, false,
	WorldNamesMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStats, (kChapStatsMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsMenuItems), nullptr, false,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsSize, (kChapStatsSizeMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsSizeMenuItems), nullptr, false,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsDisplay, (kChapStatsDisplayMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsDisplayMenuItems), nullptr, false,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsScoreHud, (kChapStatsScoreHudMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kChapStatsScoreHudMenuItems), &MenuMovePx<MenuNudgeScoreHud>, true,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageElimHud, (kElimHudMenuItems), ElimHudMenuKey, ElimHudMenuAdjust, MenuRowPages(kElimHudMenuItems), &MenuMovePx<ElimNudgeScreen>, true,
	ElimHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTeamHealth, (kTeamHealthMenuItems), TeamHudMenuKey, TeamHudMenuAdjust, MenuRowPages(kTeamHealthMenuItems), &MenuMovePx<TeamHudNudgeScreen>, true,
	TeamHealthMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageKillFeed, (kKillFeedMenuItems), KillFeedHudMenuKey, KillFeedHudMenuAdjust, MenuRowPages(kKillFeedMenuItems), &MenuMovePx<KillFeedNudgeScreen>, true,
	KillFeedMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageNetGraphHud, (kNetGraphHudMenuItems), NetGraphHudMenuKey, NetGraphHudMenuAdjust, MenuRowPages(kNetGraphHudMenuItems), &MenuMovePx<NetGraphHudNudgeScreen>, true,
	NetGraphHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMemoryHud, (kMemoryHudMenuItems), MemoryHudMenuKey, MemoryHudMenuAdjust, MenuRowPages(kMemoryHudMenuItems), &MenuMovePx<MemoryHudNudgeScreen>, true,
	MemoryHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageAdrenalineHud, (kAdrenalineHudMenuItems), AdrenalineHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kAdrenalineHudMenuItems), &MenuMovePx<AdrenHudNudgeScreen>, true,
	AdrenalineHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTongueCutHud, (kTongueCutHudMenuItems), TongueCutHudMenuKey, TongueCutHudMenuAdjust, MenuRowPages(kTongueCutHudMenuItems), &MenuMovePx<MenuNudgeTongueCut>, true,
	TongueCutHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTabBoard, (kTabBoardMenuItems), TabBoardHubMenuKey, TabBoardHubMenuAdjust, MenuRowPages(kTabBoardMenuItems), nullptr, false,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageVoiceHud, (kVoiceHudMenuItems), VoiceHudMenuKey, VoiceHudMenuAdjust, MenuRowPages(kVoiceHudMenuItems), &MenuMovePx<VoiceHudNudgeScreen>, true,
	VoiceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageUpgradeAmmoHud, (kUpgradeAmmoHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kUpgradeAmmoHudMenuItems), &MenuMovePx<UpgradeAmmoHudNudgeScreen>, true,
	UpgradeAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageBwSelfHud, (kBwSelfHudMenuItems), VoiceHudMenuKey, VoiceHudMenuAdjust, MenuRowPages(kBwSelfHudMenuItems), &MenuMovePx<BwSelfHudNudgeScreen>, true,
	BwSelfHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMateLast, (kMateAlertMenuItems), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<0>>, true,
	MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWitchStartleHud, (kWitchStartleHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kWitchStartleHudMenuItems), &MenuMovePx<WitchStartleHudNudgeScreen>, true,
	WitchStartleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageLaserRoundNotice, (kLaserRoundNoticeMenuItems), LaserRoundNoticeMenuKey, LaserRoundNoticeMenuAdjust, MenuRowPages(kLaserRoundNoticeMenuItems), &MenuMovePx<LaserRoundHudNudgeScreen>, true,
	LaserRoundNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTankSpawnNotice, (kTankSpawnNoticeMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kTankSpawnNoticeMenuItems), &MenuMovePx<TankNoticeHudNudgeScreen>, true,
	TankSpawnNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTankRockNotice, (kTankRockNoticeMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kTankRockNoticeMenuItems), &MenuMovePx<TankRockNoticeHudNudgeScreen>, true,
	TankRockNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageRouteProgressHud, (kRouteProgressHudMenuItems), RouteProgressHudMenuKey, MenuIgnoreInput, MenuRowPages(kRouteProgressHudMenuItems), &MenuMovePx<MenuNudgeRouteProgress>, true,
	RouteProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDirectorPhaseHud, (kDirectorPhaseHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kDirectorPhaseHudMenuItems), &MenuMovePx<DirectorPhaseHudNudgeScreen>, true,
	DirectorPhaseHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageKillStreakHud, (kKillStreakHudMenuItems), KillStreakHudMenuKey, KillStreakHudMenuAdjust, MenuRowPages(kKillStreakHudMenuItems), &MenuMovePx<KillStreakHudNudgeScreen>, true,
	KillStreakHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBossPresenceHud, (kBossPresenceMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kBossPresenceMenuItems), &MenuMovePx<BossPresenceHudNudgeScreen>, true,
	BossPresenceHudMenuPaint(line, rule, footerNav, cTitle, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSiPresenceHud, (kSiPresenceHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kSiPresenceHudMenuItems), &MenuMovePx<SiPresenceHudNudgeScreen>, true,
	SiPresenceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageTankTargetHud, (kTankTargetHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kTankTargetHudMenuItems), &MenuMovePx<TankTargetHudNudgeScreen>, true,
	TankTargetHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDamageSourceHud, (kDamageSourceHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kDamageSourceHudMenuItems), &MenuMovePx<DamageSourceHudNudgeScreen>, true,
	DamageSourceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFriendlyFireHud, (kFriendlyFireHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kFriendlyFireHudMenuItems), &MenuMovePx<FriendlyFireHudNudgeScreen>, true,
	FriendlyFireHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSiAggroHud, (kSiAggroHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kSiAggroHudMenuItems), &MenuMovePx<SiAggroHudNudgeScreen>, true,
	SiAggroHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWitchRageHud, (kWitchRageHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kWitchRageHudMenuItems), &MenuMovePx<WitchRageHudNudgeScreen>, true,
	WitchRageHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageBossDmgBoardHud, (kBossDmgBoardHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kBossDmgBoardHudMenuItems), &MenuMovePx<BossDmgBoardNudgeScreen>, true,
	BossDmgBoardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageIgniteHud, (kIgniteHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kIgniteHudMenuItems), &MenuMovePx<IgniteHudNudgeScreen>, true,
	IgniteHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWitchHpHud, (kWitchHpHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kWitchHpHudMenuItems), &MenuMovePx<WitchHpHudNudgeScreen>, true,
	WitchHpHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageInteractHud, (kInteractHudMenuItems), InteractHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kInteractHudMenuItems), &MenuMovePx<InteractHudNudgeScreen>, true,
	InteractHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageShoveHud, (kShoveHudMenuItems), ShoveHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kShoveHudMenuItems), &MenuMovePx<ShoveHudNudgeScreen>, true,
	ShoveHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWorldClock, (kClockHudMenuItems), ClockHudMenuKey, ClockHudMenuAdjust, MenuRowPages(kClockHudMenuItems), &MenuMovePx<ClockNudgeScreen>, true,
	ClockHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSpeed, (kSpeedMenuItems), SpeedHudMenuKey, SpeedHudMenuAdjust, MenuRowPages(kSpeedMenuItems), &MenuMovePx<SpeedNudgeScreen>, true,
	SpeedHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageRoundTimer, (kRoundTimerMenuItems), RoundTimerHudMenuKey, RoundTimerHudMenuAdjust, MenuRowPages(kRoundTimerMenuItems), &MenuMovePx<TimerNudgeScreen>, true,
	RoundTimerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMapProgressHud, (kMapProgressHudMenuItems), MapProgressHudMenuKey, MapProgressHudMenuAdjust, MenuRowPages(kMapProgressHudMenuItems), &MenuMovePx<MapHudNudgeScreen>, true,
	MapProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageRescueProgressHud, (kRescueProgressHudMenuItems), RescueProgressHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kRescueProgressHudMenuItems), &MenuMovePx<ReviveHudNudgeScreen>, true,
	RescueProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFinaleHud, (kFinaleHudMenuItems), FinaleHudMenuKey, FinaleHudMenuAdjust, MenuRowPages(kFinaleHudMenuItems), &MenuMovePx<FinaleHudNudgeScreen>, true,
	FinaleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageItemHud, (kItemHudMenuItems), ItemHudMenuKey, ItemHudMenuAdjust, MenuRowPages(kItemHudMenuItems), &MenuMovePx<ItemHudNudgeScreen>, true,
	ItemHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDirectorHud, (kDirectorHudMenuItems), WorldNoticeHudMenuKey, WorldNoticeHudMenuAdjust, MenuRowPages(kDirectorHudMenuItems), &MenuMovePx<DirHudNudgeScreen>, true,
	DirectorHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageHideVanillaHud, (kHideVanillaHudMenuItems), StockHudMenuKey, MenuIgnoreInput, MenuRowPages(kHideVanillaHudMenuItems), nullptr, false,
	HideVanillaHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageExtraAmmoHud, (kExtraAmmoHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kExtraAmmoHudMenuItems), &MenuMovePx<AmmoHudNudgeScreen>, true,
	ExtraAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageControlHud, (kControlHudMenuItems), ControlHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kControlHudMenuItems), &MenuMovePx<CapHudNudgeScreen>, true,
	ControlHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFireGateHud, (kFireGateHudMenuItems), FireGateHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kFireGateHudMenuItems), &MenuMovePx<FireGateHudNudgeScreen>, true,
	FireGateHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageHazardHud, (kHazardHudMenuItems), HazardHudMenuKey, SatelliteHudMenuAdjust, MenuRowPages(kHazardHudMenuItems), &MenuMovePx<HazHudNudgeScreen>, true,
	HazardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageEmsHud, (kEmsHudMenuItems), StockHudMenuKey, MenuIgnoreInput, MenuRowPages(kEmsHudMenuItems), nullptr, false,
	EmsHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCrosshairHub, (kCrosshairHubMenuItems), XhairMenuKey, MenuIgnoreInput, MenuRowPages(kCrosshairHubMenuItems), nullptr, false,
	XhairHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageHelpDebug, (kHelpDebugMenuItems), HelpDebugMenuKey, MenuIgnoreInput, MenuRowPages(kHelpDebugMenuItems), nullptr, false,
	HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLocalCharacterHub, (kLocalCharacterHubMenuItems), LocalListenHubMenuKey, MenuIgnoreInput, MenuRowPages(kLocalCharacterHubMenuItems), nullptr, false,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageStaticCrosshair, (kStaticCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kStaticCrosshairMenuItems), nullptr, false,
	XhairStaticMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageRingCrosshair, (kRingCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kRingCrosshairMenuItems), nullptr, false,
	XhairRingMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCfCrosshair, (kCfXhairMenuItems), CfXhairMenuKey, CfXhairMenuAdjust, MenuRowPages(kCfXhairMenuItems), nullptr, false,
	CfXhairMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCfFeedback, (kCfFeedbackMenuItems), CfFeedbackMenuKey, CfFeedbackMenuAdjust, MenuRowPages(kCfFeedbackMenuItems), nullptr, false,
	CfFeedbackMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageTextureCrosshair, (kTextureCrosshairMenuItems), XhairMenuKey, XhairMenuAdjust, MenuRowPages(kTextureCrosshairMenuItems), nullptr, false,
	XhairTextureMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageBackgroundEngine, (kBackgroundEngineMenuItems), BackgroundEngineMenuKey, BackgroundEngineMenuAdjust, MenuRowPages(kBackgroundEngineMenuItems), nullptr, false,
	BackgroundEngineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCfgOverride, (kCfgOverrideMenuItems), CfgOverrideMenuKey, CfgOverrideMenuAdjust, MenuRowPages(kCfgOverrideMenuItems), nullptr, false,
	CfgOverrideMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageClientDmgNum, (kClientDmgNumMenuItems), ClientDmgNumMenuKey, ClientDmgNumMenuAdjust, MenuRowPages(kClientDmgNumMenuItems), nullptr, true,
	ClientDmgNumMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageDamageKillHud, (kDamageKillHudMenuItems), DamageKillHudMenuKey, DamageKillHudMenuAdjust, MenuRowPages(kDamageKillHudMenuItems), &MenuMovePx<DamageKillHudNudgeCounter>, true,
	DamageKillHudMenuPaint(line, rule, footerNav, cTitle, cText, RGB(255, 222, 80), cAdjust))
SKEETO_MENU_ROUTE(kMenuPageColorCorrection, (kColorCorrectionMenuItems), VisualClientMenuKey, MenuIgnoreInput, MenuRowPages(kColorCorrectionMenuItems), nullptr, false,
	ColorCorrectionMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDspLock, (kDspLockMenuItems), AudioClientMenuKey, MenuIgnoreInput, MenuRowPages(kDspLockMenuItems), nullptr, false,
	DspLockMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageGunFeel, (kGunFeelMenuItems), AudioClientMenuKey, AudioClientMenuAdjust, MenuRowPages(kGunFeelMenuItems), nullptr, false,
	GunFeelMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageInfectedHp, (kInfectedHpMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kInfectedHpMenuItems), nullptr, false,
	InfectedHpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSilentSi, (kSilentSiMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kSilentSiMenuItems), nullptr, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageStaggerHud, (kStaggerHudMenuItems), WorldHudPagesMenuKey, MenuIgnoreInput, MenuRowPages(kStaggerHudMenuItems), nullptr, false,
	StaggerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageAmmoGfxHud, (kAmmoGfxHudMenuItems), AmmoHudMenuKey, AmmoHudMenuAdjust, MenuRowPages(kAmmoGfxHudMenuItems), g_ammoGfxStyle == 1 ? &MenuMovePx<MenuNudgeAmmoSeg> : nullptr, true,
	AmmoGfxHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageThrowNoticeHud, (kThrowNoticeHudMenuItems), ThrowNoticeHudMenuKey, MenuIgnoreInput, MenuRowPages(kThrowNoticeHudMenuItems), &MenuMovePx<ThrowNoticeHudNudgeScreen>, false,
	ThrowNoticeHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageBotNames, (kBotNamesMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kBotNamesMenuItems), nullptr, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSpotlightVision, (kSpotlightVisionMenuItems), VisualClientMenuKey, SpotlightVisionAdjustSelected, MenuRowPages(kSpotlightVisionMenuItems), nullptr, false,
	SpotlightVisionMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageLegacyRedirect, (), MenuIgnoreInput, MenuIgnoreInput, 1, nullptr, false,
	(void)0)
SKEETO_MENU_ROUTE(kMenuPageElimLines, (kElimLinesMenuItems), ElimHudLinesMenuKey, MenuIgnoreInput, MenuRowPages(kElimLinesMenuItems), nullptr, false,
	ElimHudLinesMenuPaint(line, rule, footerNav, cTitle, cHint))
SKEETO_MENU_ROUTE(kMenuPageBotNameEdit, (kBotNameEditMenuItems), ClientFeatureHubMenuKey, MenuIgnoreInput, MenuRowPages(kBotNameEditMenuItems), nullptr, false,
	ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageCareerArchive, (kCareerArchiveMenuItems), CareerArchiveMenuKey, MenuIgnoreInput, CareerArchiveSectionCount(), nullptr, false,
	CareerArchiveMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection))
SKEETO_MENU_ROUTE(kMenuPageMateLow, (), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<1>>, true,
	MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageMateSave, (), MateAlertHudMenuKey, MateAlertHudMenuAdjust, MenuRowPages(kMateAlertMenuItems), &MenuMovePx<MenuNudgeMateAlert<2>>, true,
	MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageAmmoSegHud, (), MenuIgnoreInput, MenuIgnoreInput, 1, nullptr, true,
	(void)0)
SKEETO_MENU_ROUTE(kMenuPageTabBoardStyle, (kPanelStyleMenuItems), TabBoardHubMenuKey, MenuIgnoreInput, MenuRowPages(kPanelStyleMenuItems), nullptr, false,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChapStatsStyle, (kPanelStyleMenuItems), TabBoardHubMenuKey, MenuIgnoreInput, MenuRowPages(kPanelStyleMenuItems), nullptr, false,
	TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavDisplay, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavRoute, (), NavigationMenuKey, NavMenuAdjust, MenuPageCountForItems(NavMenuPageRows(page, 0)), nullptr, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavSupplies, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageNavWeapons, (), NavigationMenuKey, NavMenuAdjust, NavMenuPageCount(page), nullptr, false,
	NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageDisclaimer, (), DisclaimerMenuKey, MenuIgnoreInput, 1, nullptr, false,
	DisclaimerMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted))
SKEETO_MENU_ROUTE(kMenuPageLocalCharacterPick, (), LocalListenHubMenuKey, MenuIgnoreInput, 1, nullptr, false,
	LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSafeMusicList, (), SafeMusicMenuKey, MenuIgnoreInput, MenuPageCountForItems(SafeMusicCatalog().count), nullptr, false,
	SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageCacheOffload, (kCacheOffloadMenuItems), CrashGuardHubMenuKey, MenuIgnoreInput, MenuRowPages(kCacheOffloadMenuItems), g_optCacheOffload ? &MenuMovePx<MenuNudgeCacheHud> : nullptr, g_optCacheOffload,
	CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageTpsAim, (kTpsAimMenuItems), TpsAimMenuKey, MenuIgnoreInput, MenuRowPages(kTpsAimMenuItems), nullptr, false,
	TpsAimMenuPaint(line, rule, footerNav, cTitle, cHint))
SKEETO_MENU_ROUTE(kMenuPageSupplyRadarItems, (), SupplyRadarMenuKey, RadarMenuAdjust, MenuPageCountForItems(RadarMenuItemCount(false)), nullptr, false,
	SupplyRadarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageSupplyRadarLayout, (), SupplyRadarMenuKey, RadarMenuAdjust, MenuPageCountForItems(RadarMenuItemCount(true)), nullptr, false,
	SupplyRadarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageChatUi, (), NativeUiPagesMenuKey, NativeUiRouteAdjust, MenuPageCountForItems(NativeUiMenuCount(NativeUiMenuTarget(page))), nullptr, false,
	NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageConsoleUi, (), NativeUiPagesMenuKey, NativeUiRouteAdjust, MenuPageCountForItems(NativeUiMenuCount(NativeUiMenuTarget(page))), nullptr, false,
	NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageChatUiPosition, (kChatUiPositionMenuItems), NativeUiPagesMenuKey, MenuIgnoreInput, MenuRowPages(kChatUiPositionMenuItems), &MenuMoveChatPosition, false,
	NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust))
SKEETO_MENU_ROUTE(kMenuPagePluginPlatform, (), PluginHubMenuKey, MenuIgnoreInput, PluginMenuPageCount(page), nullptr, false,
	PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPagePluginPage, (), PluginHubMenuKey, PluginHubMenuAdjust, PluginMenuPageCount(page), nullptr, false,
	PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageSearch, (), MenuDiscoveryKey, MenuIgnoreInput, MenuDiscoveryPageCount(page), nullptr, false,
	MenuDiscoveryPaint(line,rule,footerNav,pageNav,cTitle,cText,cHint,cAccent))
SKEETO_MENU_ROUTE(kMenuPageFpbDiag, (), FpbMenuKey, MenuIgnoreInput, 1, nullptr, false,
	FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageFeedbackPicker, (), FeedbackPickerDigit, MenuIgnoreInput, FeedbackPickerPageCount(), nullptr, false,
	FeedbackPickerPaint(line, rule, footerNav, pageNav, cTitle, cText, cAccent, cAdjust))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeMeleeSkeet, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeLevel, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeSkeet, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeTongueCut, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeMeleeCrown, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeCrown, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeRockSkeet, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeTankSlayer, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldNoticeBlackWhite, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageWorldInteraction, (), WorldHudPagesMenuKey, MenuIgnoreInput, 1, nullptr, false,
	WorldNoticeSettingsPaint(line, rule, footerNav, cTitle, cText, cMuted, cAdjust, onoff))
SKEETO_MENU_ROUTE(kMenuPageDeadPrintParts, (), CustomHudHubMenuKey, MenuIgnoreInput, HudSuiteMenuPageCount(page), nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageOrbitParts, (), CustomHudHubMenuKey, MenuIgnoreInput, HudSuiteMenuPageCount(page), nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPageKoiParts, (), CustomHudHubMenuKey, MenuIgnoreInput, HudSuiteMenuPageCount(page), nullptr, false,
	HudSuiteMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col))
SKEETO_MENU_ROUTE(kMenuPagePhilosophy, (), PhilosophyMenuKey, MenuIgnoreInput, 1, nullptr, false,
	PhilosophyPaint(cText); footerNav())
