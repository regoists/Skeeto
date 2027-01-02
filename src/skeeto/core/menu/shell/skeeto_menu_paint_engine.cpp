#include "menu/shell/skeeto_menu_paint_engine.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <cstring>

#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/art/skeeto_menu_art.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/menu.generated.h"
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

#include "menu/shell/skeeto_menu_route_dispatch.h"
void MenuPaintCrashMark();

#include "menu/shell/skeeto_menu_discovery_host.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/pages/skeeto_xhair_menu.h"
#include "menu/pages/skeeto_cf_xhair_menu.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/pages/skeeto_cf_feedback_menu.h"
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
#include "menu/pages/skeeto_philosophy_menu.h"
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
#include "menu/pages/skeeto_tab_board_menu.h"
#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "menu/pages/skeeto_plugins_menu.h"
#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include "menu/pages/skeeto_memory_hud_menu.h"
#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "menu/pages/skeeto_macro_menu.h"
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
static void MenuPaintNumberedLine(int x, int y, MenuRowStyle row,
	COLORREF bodyColor, COLORREF adjustColor, const wchar_t* text) {
	const auto drawTail = [&](const wchar_t* remaining) {
		const size_t cut = wcslen(remaining) - row.suffix;
		wchar_t body[192]{};
		if (cut >= _countof(body)) {
			SurfText(x, y, bodyColor, remaining);
			return;
		}
		wcsncpy_s(body, _countof(body), remaining, cut);
		SurfText(x, y, bodyColor, body);
		SurfText(x + SurfTextW(body), y, adjustColor, remaining + cut);
	};
	if (row.kind == MenuRowStyle::Adjust || row.kind == MenuRowStyle::Preview) {
		drawTail(text);
		return;
	}
	if (row.kind != MenuRowStyle::Shortcut) {
		SurfText(x, y, row.ink, text);
		return;
	}
	// Compound shortcuts contain independent key chords in the localized text.
	// Highlight only the chords; selection comes from the page, never the text.
	constexpr const wchar_t* shortcuts[] = { L"- / +", L"-/+", L"`-`/`=`", L"`-`/`+`" };
	const wchar_t* hintText = UiText(UiId::TextXhairAdjustMark, L"  - / + 调节");
	const wchar_t* chord = wcsstr(hintText, L"- / +");
	const wchar_t* instructions[] = { L" adjust", L" to adjust", chord ? chord + wcslen(L"- / +") : L"" };
	const wchar_t* cursor = text;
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
			if (row.suffix) drawTail(cursor);
			else SurfText(x, y, bodyColor, cursor);
			return;
		}
		const wchar_t* end = key + length;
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
		if (row.suffix && wcslen(end) == row.suffix) end += row.suffix;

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
	}
}

// True for routes whose page count comes straight from a row table (MenuRowPages).
static constexpr bool MenuRouteUsesRowPages(const char* pages) {
	for (const char* prefix = "MenuRowPages("; *prefix; ++prefix, ++pages)
		if (*pages != *prefix) return false;
	return true;
}

void MenuPagePaint::Line(int y, MenuRowStyle row, const wchar_t* text, COLORREF inlineSwatch) const {
	const auto* original=text;
	if (y == 10) {
		text = MenuDiscoveryHeading(text);
		if ((g_menuPage == kMenuPageRoot || MenuDiscoveryPage(g_menuPage)) && g_menuDiscoveryNoticeUntil
			&& static_cast<int>(g_menuDiscoveryNoticeUntil - GetTickCount()) > 0)
			text = g_menuDiscoveryFailed ? UiText(UiId::FindInputFailed,L"文字输入暂时不可用，请重试。")
				: UiText(UiId::FindInputBusy,L"文字输入正忙，请稍后重试。");
	}
	MenuNoteBottom(y + MenuDesignLineH());
	if (!text || !*text) return;
	if (row.kind == MenuRowStyle::Preview) inlineSwatch = row.ink;
	const bool home=g_menuPage==kMenuPageRoot;
	const bool keyed=themed && text[0]==L'[' && text[1]>=L'1' && text[1]<=L'9' && text[2]==L']';
	const wchar_t* caption=keyed?text+3+(text[3]==L' '):text;
	if (g_menuLayoutDry) {
		const int extra = inlineSwatch == CLR_INVALID ? 0 : MenuDesignLineH() - 5 + 8;
		// Illustrated buttons reserve a fixed trailing ornament. Measure
		// the same caption that will sit between it and the command icon.
		if (keyed && home && chrome.style->illustrated)
			MenuNoteTextDesign(chrome.style->labelStart+120+extra,caption);
		else MenuNoteTextDesign((keyed?(home?136:24):14) + extra,text);
		return;
	}
	if (themed && y==10) {
		chrome.Heading(text,home && text==original,row.ink);
		return;
	}
	int x=MenuSx(14);
	if (keyed) {
		const int key=text[1]-L'0';
		text=caption;
		if (home) {
			if (const auto* item=MenuRootItemAt(g_menuSub,key)) {
				chrome.Home(MenuSy(y),key,item->targetPage,text,row.ink,MenuSy(MenuHomeStep())-MenuSy(0));
				return;
			}
		}
		COLORREF swatch=CLR_INVALID;
		if (g_menuPage==kMenuPageMenuStyle) {
			if (const auto* setting=MenuStyleItemAt(g_menuSub,key)) {
				switch (setting->action) {
				case MenuStyleAction::CycleBackground: swatch=background; break;
				case MenuStyleAction::CycleTextColor: swatch=cText; break;
				case MenuStyleAction::CycleTitleColor: swatch=cTitle; break;
				default: break;
				}
			}
		}
		if (chrome.Row(x,MenuSy(y),key,text,row,inlineSwatch!=CLR_INVALID,swatch)) return;
	}
	MenuPaintNumberedLine(x, MenuSy(y), row, cText, cAdjust, text);
	if (inlineSwatch != CLR_INVALID) {
		// Themed rows replace the text prefix with a keycap. Measure from
		// the same origin and remaining label as the actual text draw.
		const int size = MenuSy(y + MenuDesignLineH() - 5) - MenuSy(y);
		SurfColorSwatch(x + SurfTextW(text) + MenuSx(8) - MenuSx(0), MenuSy(y) + 2, size, size, inlineSwatch);
	}
}

void MenuPagePaint::Rule() const {
	if (g_menuLayoutDry || themed) return;
	SurfColor(GetRValue(cText), GetGValue(cText), GetBValue(cText), 180);
	SurfLine(MenuSx(10), MenuSy(36), MenuSx(MenuFrameDesignW() - 10), MenuSy(36));
}

void MenuPagePaint::Footer() {
	const wchar_t* nav = g_menuPage==kMenuPageRoot && g_menuSub==0 ?
		UiText(UiId::Text_0485820e,L"[0] 关闭    [/Esc 关闭") : UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭");
	if (g_menuLayoutDry) {
		MenuNoteTextDesign(14, nav);
		return;
	}
	if (themed) { hasFooter=true; return; }
	const int fy = g_menuFrameDesignH - MenuFooterReserve() + 6;
	SurfText(MenuSx(14), MenuSy(fy), cAccent, nav);
	if (g_menuPage == kMenuPageRoot && g_menuSub != MenuShellRootSubForTargetPage(kMenuPageSponsor)) {
		wchar_t shortcut[64]{};
		swprintf_s(shortcut, L"[+] %s", UiText(UiId::SupportAuthor, L"支持作者"));
		const int sx = MenuSx(MenuFrameDesignW() - 14) - SurfTextW(shortcut);
		if (sx >= MenuSx(26) + SurfTextW(nav))
			SurfText(sx, MenuSy(fy), RGB(255, 180, 152), shortcut);
	}
}

// 新增多页功能必须绘制独立的红色描边翻页提示，不能只写进灰色说明。
// 同时参加测量预留高度；复用 epoch 字体，禁止在逐帧路径反复创建字体。
void MenuPagePaint::PageNav(int pages) {
	if (pages <= 1) return;
	pageNavDrawn = true;
	if (themed) {
		footerPages=pages;
		if (g_menuLayoutDry) MenuNoteBottom(g_menuContentBottom+12);
		return;
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (g_menuLayoutDry || MenuPositionEditing()) return;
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
}

void MenuPaintEngine() {
	MenuDiscoveryPump();
	if (!g_menuVisible || g_menuParked) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!MenuEnsureSurf()) return;
	MenuPaintCrashMark();

	MenuUpdateScale();
	SurfEnsureFont((int)(g_uiFont * g_menuScale + 0.5f));

	MenuChrome chrome{};
	const bool postcard = g_menuPage == kMenuPageSponsor;
	if (g_uiMenuTheme && g_menuPage!=kMenuPagePhilosophy && !postcard)
		chrome.style=skmenuart::Acquire(g_uiMenuTheme,g_menuScale,chrome.id,g_menuFontTall);
	bool themed=chrome.style!=nullptr;
	const COLORREF background = themed && !g_uiBg ? chrome.style->body : UiBgRgb();
	// Neutral numbered rows share one white, including the gray and warm-white themes.
	const COLORREF cText = themed ? (g_uiText?UiTextRgb():chrome.style->ink)
		: g_uiText < 3 ? RGB(255, 255, 255) : UiTextRgb();
	const COLORREF cHint = themed ? chrome.style->soft : UiHintRgb();
	const COLORREF cMuted = UiMutedRgb();
	const COLORREF cTitle = themed && !g_uiTitle ? chrome.style->secondary :
		themed && g_uiTitle==4 ? cText : UiTitleRgb();
	const COLORREF cAccent = cTitle;
	const COLORREF cSection = ScaleRgb(cTitle, themed ? 94 : 82);
	const COLORREF cHudOff = RGB(255, 152, 48);
	const COLORREF cAdjust = RGB(255, 190, 70);

	chrome.text=cText;
	chrome.title=cTitle;
	chrome.muted=cMuted;
	chrome.adjust=cAdjust;
	MenuPagePaint painter{chrome, themed, background, cText, cHint, cMuted, cTitle,
		cAccent, cSection, cHudOff, cAdjust};
	// Page templates still taking individual operations share the same renderer.
	auto line = [&](int y, MenuRowStyle row, const wchar_t* text, COLORREF swatch = CLR_INVALID) {
		painter.Line(y, row, text, swatch);
	};
	auto rule = [&]() { painter.Rule(); };
	auto footerNav = [&]() { painter.Footer(); };
	auto pageNav = [&](int pages) { painter.PageNav(pages); };
	// Menu row colors:
	// - binary on/off > col() green/red
	// - enter-settings / multi-value cycle / one-shot action / non-interactive > cText
	//   (cMuted when locked/unavailable)
	// - rows that must preview a real color (outline, title swatch, etc.) > that color
	auto onoff = MenuOnOff;
	auto col = MenuToggleStyle;
	wchar_t buf[192]{};

	// Pass 0 = measure content (no draw). Pass 1 = fill panel, draw.
	// Width: two measure passes so wrap height tracks the widened panel.
	// CRITICAL: never Commit after wiping contentBottom — that shrunk every page to a stub.
	for (int pass = postcard ? 1 : 0; pass < 2; ++pass) {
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
		if (pass==1 && themed) {
			if (!chrome.Frame(background,UiBgA(),g_menuPage,g_menuSub)) {
				// A missing textured draw needs the classic page height and pager.
				themed=false;
				pass=-1;
				break;
			}
			// Translate the page origin together with all absolute wrap metrics.
			g_menuOy+=chrome.inset;
		}
		if (pass == 1 && !themed && !postcard) {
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


	// Each numbered page selects one painter before the shared layout tail.
	auto paintPage = [&]() {
		const int page = g_menuPage;
		int rowPages = 1;
		painter.pageNavDrawn = false;
		switch (page) {
#define SKEETO_MENU_ROUTE(id, rows, key, adjust, pages, move, preview, menuPaint, ...) \
		case id: __VA_ARGS__; if constexpr (MenuRouteUsesRowPages(#pages)) rowPages = pages; break;
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
		}
		// Row tables page by size; painters without their own tip still get one.
		if (!painter.pageNavDrawn && !MenuPositionEditing()) pageNav(rowPages);
	};
	paintPage();
		if (pass==1) {
			if (painter.hasFooter) chrome.Footer(g_menuPage,g_menuSub,
				MenuPositionEditing()?1:painter.footerPages);
			if (themed) g_menuOy-=chrome.inset;
		}

		if (pass == 0) {
			MenuCommitWidthFromContent();
			if (mi + 1 >= measureIters)
				MenuCommitContentLayout();
		}
		} // measureIters
	} // two-pass: measure then draw
}
