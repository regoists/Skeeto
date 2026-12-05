#include "menu/shell/skeeto_menu_paint_engine.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <cstring>

#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/skeeto_ui_text.h"
#include "platform/skeeto_background.h"
#include "platform/skeeto_background_externs.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "shared/skeeto_acid_externs.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
#include "hud/satellite/skeeto_voice_hud_externs.h"
#include "hud/world/skeeto_tank_notice_hud.h"
#include "hud/world/skeeto_director_phase_hud_externs.h"
#include "view/skeeto_freecam.h"

int MenuPageSubCount(int page);
void MenuSubSync();
void MenuUpdateScale();
void MenuPaintCrashMark();
int UiBgA();

#include "menu/shell/skeeto_menu_discovery_host.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/pages/skeeto_xhair_menu.h"
#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "menu/pages/skeeto_fastload_menu.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "settings/skeeto_nativeui_settings.h"
#include "nativeui/skeeto_nativeui_game_menu.h"
#include "ui_main/skeeto_ui_main_menu.h"
#include "ui_esc/skeeto_ui_esc_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/pages/skeeto_background_menu.h"
#include "menu/pages/skeeto_help_debug_menu.h"
#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "menu/pages/skeeto_career_archive_menu.h"
#include "menu/pages/skeeto_cfg_override_menu.h"
#include "menu/pages/skeeto_last_music_menu.h"
#include "menu/pages/skeeto_safe_music_menu.h"
#include "menu/pages/skeeto_client_convenience_menu.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/pages/skeeto_crash_guard_menu.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/pages/skeeto_supply_scan_menu.h"
#include "menu/pages/skeeto_audio_client_menu.h"
#include "menu/pages/skeeto_visual_client_menu.h"
#include "menu/pages/skeeto_stock_hud_menu.h"
#include "menu/pages/skeeto_platform_menu.h"
#include "menu/pages/skeeto_client_feature_menu.h"
#include "menu/pages/skeeto_si_warning_hud_menu.h"
#include "menu/pages/skeeto_world_names_menu.h"
#include "menu/pages/skeeto_survivor_glow_menu.h"
#include "shared/skeeto_survivor_glow_palette.h"
#include "menu/pages/skeeto_tab_board_menu.h"
#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "menu/pages/skeeto_plugins_menu.h"
#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include "menu/pages/skeeto_memory_hud_menu.h"
#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "menu/pages/skeeto_tps_aim_menu.h"
#include "menu/pages/skeeto_viewmodel_menu.h"
#include "menu/pages/skeeto_fpb_menu.h"
#include "menu/pages/skeeto_hit_feedback_menu.h"
#include "menu/pages/skeeto_elim_menu.h"
#include "menu/pages/skeeto_map_hud_menu.h"
#include "menu/pages/skeeto_hud_nest_menu.h"
#include "menu/pages/skeeto_satellite_menu.h"
#include "menu/pages/skeeto_world_notice_menu.h"
#include "menu/pages/skeeto_ammo_menu.h"
#include "menu/pages/skeeto_killfeed_menu.h"
#include "menu/pages/skeeto_mate_menu.h"
#include "menu/pages/skeeto_voice_menu.h"
#include "menu/pages/skeeto_team_hud_menu.h"
#include "menu/pages/skeeto_throw_notice_menu.h"
#include "menu/pages/skeeto_laser_round_menu.h"
#include "menu/pages/skeeto_client_dmg_num_menu.h"
#include "menu/pages/skeeto_damage_kill_hud_menu.h"
#include "menu/pages/skeeto_tongue_cut_menu.h"

static const COLORREF kUiBgRgb[kUiBgCount] = {
	RGB(32, 32, 36), RGB(0, 0, 0), RGB(18, 38, 88),
	RGB(14, 56, 28), RGB(80, 20, 28), RGB(86, 86, 94)
};
static const COLORREF kUiTextRgb[kUiTextCount] = {
	RGB(220, 220, 220), RGB(255, 255, 255), RGB(255, 236, 210),
	RGB(180, 230, 255), RGB(255, 230, 140)
};
static const COLORREF kUiTitleRgb[kUiTitleCount] = {
	RGB(255, 220, 100), RGB(255, 255, 255), RGB(255, 160, 60),
	RGB(80, 220, 255), RGB(220, 220, 220)
};

static COLORREF ScaleRgb(COLORREF c, int pct) {
	if (pct < 0) pct = 0;
	if (pct > 100) pct = 100;
	return RGB(GetRValue(c) * pct / 100, GetGValue(c) * pct / 100, GetBValue(c) * pct / 100);
}
static COLORREF UiBgRgb() {
	int i = (g_uiBg >= 0 && g_uiBg < kUiBgCount) ? g_uiBg : 0;
	return kUiBgRgb[i];
}
static COLORREF UiTextRgb() {
	int i = (g_uiText >= 0 && g_uiText < kUiTextCount) ? g_uiText : 0;
	return kUiTextRgb[i];
}
static COLORREF UiTitleRgb() {
	if (g_uiTitle == 4) return UiTextRgb();
	int i = (g_uiTitle >= 0 && g_uiTitle < kUiTitleCount) ? g_uiTitle : 0;
	return kUiTitleRgb[i];
}
static COLORREF UiHintRgb() { return ScaleRgb(UiTextRgb(), 62); }
static COLORREF UiMutedRgb() { return ScaleRgb(UiTextRgb(), 52); }
static COLORREF UiSectionRgb() { return ScaleRgb(UiTitleRgb(), 82); }
static COLORREF UiAccentRgb() { return UiTitleRgb(); }

static void MenuCommitContentLayout() {
	const int reserve = MenuFooterReserve();
	int h = g_menuContentBottom + reserve;
	// Measure failed / empty > keep full reference height (never shrink to a stub panel).
	if (g_menuContentBottom < 48)
		h = kMenuDesignH;
	constexpr int kMinH = 220;
	if (h < kMinH) h = kMinH;
	int maxH = kMenuDesignH;
	if (g_menuClientCh > 40 && g_menuScale > 0.01f) {
		maxH = (int)((g_menuClientCh - 2 * kMenuMargin) / g_menuScale);
		if (maxH < kMinH) maxH = kMinH;
	}
	// Prefer fitting content; only clamp to screen so we never draw taller than the client.
	if (h > maxH) h = maxH;
	g_menuFrameDesignH = h;
	g_menuH = (int)(h * g_menuScale + 0.5f);
	if (g_menuClientCh > 40 && g_menuH > g_menuClientCh - 2 * kMenuMargin)
		g_menuH = g_menuClientCh - 2 * kMenuMargin;
	if (g_menuH < 120) g_menuH = 120;
	const int w = MenuFrameDesignW();
	g_menuW = (int)(w * g_menuScale + 0.5f);
	if (g_menuClientCw > 40 && g_menuW > g_menuClientCw - 2 * kMenuMargin)
		g_menuW = g_menuClientCw - 2 * kMenuMargin;
	if (g_menuW < 200) g_menuW = 200;
	MenuPlacePanelXY();
}

// Numbered adjustments keep the option/value white and the full localized hint and active < orange.
static void MenuPaintNumberedLine(int x, int y, COLORREF color,
	COLORREF mutedColor, COLORREF adjustColor, const wchar_t* text) {
	if (!text || text[0] != L'[' || text[1] < L'1' || text[1] > L'9' || text[2] != L']' || color == mutedColor) {
		SurfText(x, y, color, text);
		return;
	}
	constexpr COLORREF bodyColor = RGB(255, 255, 255);
	constexpr const wchar_t* shortcuts[] = { L"- / +", L"-/+", L"`-`/`=`" };
	const wchar_t* cursor = text;
	bool split = false;
	for (;;) {
		const wchar_t* key = nullptr;
		size_t length = 0;
		for (const wchar_t* shortcut : shortcuts) {
			const wchar_t* found = wcsstr(cursor, shortcut);
			if (found && (!key || found < key)) {
				key = found;
				length = wcslen(shortcut);
			}
		}
		if (!key) {
			SurfText(x, y, split || color == adjustColor ? bodyColor : color, cursor);
			return;
		}
		const wchar_t* end = key + length;
		constexpr const wchar_t* instructions[] = { L" 调节", L" adjust", L" to adjust" };
		for (const wchar_t* instruction : instructions) {
			const size_t size = wcslen(instruction);
			if (!_wcsnicmp(end, instruction, size)) {
				end += size;
				break;
			}
		}
		if (key > cursor && ((key[-1] == L'（' && *end == L'）') || (key[-1] == L'(' && *end == L')'))) {
			--key;
			++end;
		}
		// MenuChoiceLabel appends this marker only to the active row.
		if (!wcscmp(end, L"  <")) end += 3;

		wchar_t body[192]{};
		const size_t bodyLength = static_cast<size_t>(key - cursor);
		if (bodyLength >= _countof(body)) {
			SurfText(x, y, bodyColor, cursor);
			return;
		}
		wcsncpy_s(body, _countof(body), cursor, bodyLength);
		SurfText(x, y, bodyColor, body);
		x += SurfTextW(body);
		wchar_t hint[32]{};
		wcsncpy_s(hint, _countof(hint), key, static_cast<size_t>(end - key));
		SurfText(x, y, adjustColor, hint);
		x += SurfTextW(hint);
		cursor = end;
		if (!*cursor) return;
		split = true;
	}
}

void MenuPaintEngine() {
	MenuDiscoveryPump();
	if (!g_menuVisible || g_menuParked) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!MenuEnsureSurf()) return;
	MenuSubSync();
	MenuPaintCrashMark();

	MenuUpdateScale();
	SurfEnsureFont((int)(g_uiFont * g_menuScale + 0.5f));

	const COLORREF cTitle = UiTitleRgb();
	const COLORREF cText = UiTextRgb();
	const COLORREF cHint = UiHintRgb();
	const COLORREF cMuted = UiMutedRgb();
	const COLORREF cAccent = UiAccentRgb();
	const COLORREF cSection = UiSectionRgb();
	const COLORREF cHudOff = RGB(255, 152, 48);
	const COLORREF cAdjust = RGB(255, 190, 70);

	auto line = [&](int y, COLORREF color, const wchar_t* text) {
		if (y == 10) {
			text = MenuDiscoveryHeading(text);
			if ((g_menuPage == kMenuPageRoot || MenuDiscoveryPage(g_menuPage)) && g_menuDiscoveryNoticeUntil
				&& static_cast<int>(g_menuDiscoveryNoticeUntil - GetTickCount()) > 0)
				text = g_menuDiscoveryFailed ? UiText(UiId::FindInputFailed,L"输入窗口打开或读取失败，请重试。")
					: UiText(UiId::FindInputBusy,L"文字输入服务正忙，请先完成其他输入窗口。");
		}
		MenuNoteBottom(y + MenuDesignLineH());
		if (text && text[0])
			MenuNoteTextDesign(14, text);
		if (g_menuLayoutDry) return;
		MenuPaintNumberedLine(MenuSx(14), MenuSy(y), color, cMuted, cAdjust, text);
	};
	auto rule = [&]() {
		if (g_menuLayoutDry) return;
		SurfColor(GetRValue(cText), GetGValue(cText), GetBValue(cText), 180);
		SurfLine(MenuSx(10), MenuSy(36), MenuSx(MenuFrameDesignW() - 10), MenuSy(36));
	};
	auto footerNav = [&]() {
		// Measure: footer sits in the reserved band below content (added in Commit).
		if (g_menuLayoutDry) {
			MenuNoteTextDesign(14, UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭"));
			return;
		}
		const int fy = g_menuFrameDesignH - MenuFooterReserve() + 6;
		SurfText(MenuSx(14), MenuSy(fy), cAccent, UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭"));
	};
	// 新增多页功能必须绘制独立的红色描边翻页提示，不能只写进灰色说明。
	// 同时参加测量预留高度；复用 epoch 字体，禁止在逐帧路径反复创建字体。
	auto pageNav = [&](int pages) {
		if (pages <= 1) return;
		MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
		if (g_menuLayoutDry) return;
		const wchar_t* tip = g_menuSub <= 0 ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
			: g_menuSub >= pages - 1 ? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
			: UiText(UiId::Text_bf89c110, L"← 上一页（←键）   → 下一页（→键）");
		static unsigned long tipFont = 0;
		static int tipFontEpoch = 0;
		const unsigned long useFont = MenuOutlineTipFont(&tipFont, &tipFontEpoch);
		const int left = MenuSx(14), right = MenuSx(MenuFrameDesignW() - 14);
		const int width = SurfTextWFont(useFont, tip);
		int x = left;
		if (x + width > right) x = right - width;
		if (x < left) x = left;
		const int y = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		SurfTextAt(useFont, x, y, RGB(255, 56, 56), tip);
	};
	// Menu row colors:
	// - binary on/off > col() green/red
	// - enter-settings / multi-value cycle / one-shot action / non-interactive > cText
	//   (cMuted when locked/unavailable)
	// - rows that must preview a real color (outline, title swatch, etc.) > that color
	auto onoff = [](bool v) { return v ? UiText(UiId::Text_10ffed01, L"【开】") : UiText(UiId::Text_d50b7932, L"【关】"); };
	auto col = [](bool v) { return v ? RGB(50, 255, 50) : RGB(255, 50, 50); };
	wchar_t buf[192]{};

	// Pass 0 = measure content (no draw). Pass 1 = fill panel, draw.
	// Width: two measure passes so wrap height tracks the widened panel.
	// CRITICAL: never Commit after wiping contentBottom — that shrunk every page to a stub.
	for (int pass = 0; pass < 2; ++pass) {
		const int measureIters = (pass == 0) ? 2 : 1;
		for (int mi = 0; mi < measureIters; ++mi) {
		g_menuLayoutDry = (pass == 0);
		if (pass == 0) {
			g_menuContentBottom = 0;
			g_menuContentRight = 0;
			if (mi == 0)
				g_menuFrameDesignW = kMenuDesignW;
		}
		if (pass == 1 && mi > 0)
			break;
		if (pass == 1) {
			const COLORREF bg = UiBgRgb();
			SurfColor(GetRValue(bg), GetGValue(bg), GetBValue(bg), UiBgA());
			SurfFill(g_menuOx, g_menuOy, g_menuOx + g_menuW, g_menuOy + g_menuH);
			static bool s_fillOk = false;
			if (!s_fillOk) {
				s_fillOk = true;
				Log("menu: engine fill ok %dx%d at %d,%d scale=%.2f designH=%d",
					g_menuW, g_menuH, g_menuOx, g_menuOy, g_menuScale, g_menuFrameDesignH);
			}
			SurfColor(GetRValue(cText), GetGValue(cText), GetBValue(cText), 150);
			SurfOutline(g_menuOx, g_menuOy, g_menuOx + g_menuW, g_menuOy + g_menuH);
		}

	// HitFeedback is painted outside the Pages A/B else-if ladders: its body is already
	// deep, and nesting it under Pages B retriggers MSVC C1061.
	auto hitOutlinePageTip = [&](const wchar_t* tip) {
		MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
		if (!g_menuLayoutDry) {
			static unsigned long s_hitPageTipFont = 0;
			static int s_hitPageTipFontEpoch = 0;
			const unsigned long useFont = MenuOutlineTipFont(&s_hitPageTipFont, &s_hitPageTipFontEpoch);
			const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
			const int tipX = MenuSx(14);
			const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
			int drawX = tipX;
			const int tipW = SurfTextWFont(useFont, tip);
			if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
			if (drawX < tipX) drawX = tipX;
			SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
		}
	};
	auto menuPaintHitFeedback = [&]() -> bool {
		return HitFeedbackMenuPaint(line, rule, footerNav, hitOutlinePageTip,
			cTitle, cText, cHint, cMuted, cSection, cAdjust);
	};
	// Pages A: discovery through panel-style pages (short else-if ladder).
	auto menuPaintPagesA = [&]() {
		if (MenuDiscoveryPage(g_menuPage)) {
			MenuDiscoveryPaint(line,rule,footerNav,pageNav,cTitle,cText,cHint,cAccent);
		} else if (g_menuPage == kMenuPageRoot) {
			MenuShellRootPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAccent);
		} else if (g_menuPage == kMenuPageCrashGuard) {
			CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageClearDecals) {
			CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCacheOffload) {
			CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageGameUi) {
			GameUiHubMenuPaint(line, rule, footerNav, cTitle, cText);
	    } else if(g_menuPage==kMenuPagePluginPlatform || g_menuPage==kMenuPagePluginPage){
			PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust);
	    } else if (g_menuPage==kMenuPageChatUiPosition) {
			NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust);
	    } else if (g_menuPage == kMenuPageEscMenuUi) {
			EscUiSetupMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageMainMenuUi) {
			MainUiSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col);
		} else if (RadarMenuPage(g_menuPage)) {
			SupplyRadarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay
			|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies
			|| g_menuPage == kMenuPageNavWeapons) {
			NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageBackgroundEngine) {
			BackgroundEngineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCareerArchive) {
			CareerArchiveMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection);
		} else if (g_menuPage == kMenuPageCfgOverride) {
			CfgOverrideMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageHelpDebug) {
			HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageDisclaimer) {
			DisclaimerMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted);
		} else if (g_menuPage == kMenuPageTpsAim) {
			TpsAimMenuPaint(line, rule, footerNav, cTitle, cHint);
		} else if (g_menuPage == kMenuPageBackItems) {
			BackItemsMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageGunFeel) {
			GunFeelMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageParryFlash) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageSkeetoScript) {
			SkeetoScriptHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCombatVisual) {
			CombatVisualMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col);
		} else if (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) {
			FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageViewModel) {
			ViewModelMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust);
		} else if (g_menuPage == kMenuPageNecolaStartup) {
			NecolaStartupMenuPaint(line, rule, footerNav, cTitle, onoff, col);
		} else if (g_menuPage == kMenuPageThrowLand) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLastMusic) {
			LastMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);
		} else if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList) {
			SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);
		} else if (g_menuPage == kMenuPageClientConvenience) {
			ClientConvenienceMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col, cHint);
		} else if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage)) {
			OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);
		} else if (g_menuPage == kMenuPageSoundVolume) {
			SoundVolumeMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageSilentSi) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageBotNames) {
			ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageForceCvar) {
			ForceCvarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageDspLock) {
			DspLockMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageColorCorrection) {
			ColorCorrectionMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col);
		} else if (g_menuPage == kMenuPageLocalListen) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalBug) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalDirector) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalDebugCvars) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalCharacterHub) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageLocalCharacterPick) {
			LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageCrosshairHub) {
			XhairHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		} else if (g_menuPage == kMenuPageStaticCrosshair) {
			XhairStaticMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageRingCrosshair) {
			XhairRingMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageTextureCrosshair) {
			XhairTextureMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageMenuStyle) {
			MenuShellStylePaint(line, rule, footerNav, cTitle, cText, cHint, cSection, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageElimHud) {
			ElimHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		} else if (g_menuPage == kMenuPageElimLines) {
			ElimHudLinesMenuPaint(line, rule, footerNav, cTitle, cText, cHint);
		} else if (g_menuPage == kMenuPageCustomHudHub) {
			CustomHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, onoff, col);
		} else if (g_menuPage == kMenuPageSiWarningHud) {
			SiWarningHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageTabBoard) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStats) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStatsSize) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStatsDisplay) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageChapStatsScoreHud) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {
			TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		}

	};
	auto menuPaintPagesB = [&]() {
		SupplyScanMenuPaintBundle(line, rule, footerNav, pageNav,
			cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		ClientPerfMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		ClientUxScanMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		FreeCamMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		WorldHudPagesMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		RouteProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		KillStreakHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		SpotlightVisionMenuPaint(line, rule, footerNav, cTitle, cText, cMuted, onoff, col);
		HideVanillaHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);
		EmsHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, onoff, col);
		FpbMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		// Pages B: sibling if-bundles only; per-page guards live in *MenuPaint bodies.
		// Phase E exit = shared shell + module-forward dispatch (ladders need not be one-liners).
		// HitFeedback stays outside both ladders (see paint start).
		SurvivorGlowMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		ClockHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cHudOff, cAdjust);
		SpeedHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		RoundTimerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		MapProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ItemHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ControlHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		RescueProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		InteractHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		FinaleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		AmmoGfxHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		UpgradeAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust);
		KillFeedMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		MateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust);
		TeamHealthMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ExtraAmmoHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		AdrenalineHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		ShoveHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		HazardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DirectorHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DirectorPhaseHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		VoiceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		BwSelfHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		WitchStartleHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TankSpawnNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TankRockNoticeMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		SiPresenceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TankTargetHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DamageSourceHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		FriendlyFireHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		SiAggroHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		WitchRageHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		BossDmgBoardHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		IgniteHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		WitchHpHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		TongueCutHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		FireGateHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		DamageKillHudMenuPaint(line, rule, footerNav, cTitle, RGB(255, 222, 80), cAdjust);
		ClientDmgNumMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);
		NetGraphHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);
		XhairTpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
		HoldSemiMenuPaint(line, rule, footerNav, cTitle, cText, cHint);
		WModelScaleMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);
	};
	// Each paint region is its own callable so MSVC C1061 nesting resets per region.
	// Add new pages to Pages B (sibling ifs) or a new callable — do not lengthen Pages A.
	if (!menuPaintHitFeedback()) {
		menuPaintPagesA();
		menuPaintPagesB();
	}

		if (pass == 0) {
			MenuCommitWidthFromContent();
			if (mi + 1 >= measureIters)
				MenuCommitContentLayout();
		}
		} // measureIters
	} // two-pass: measure then draw
}
