#include "menu/pages/skeeto_help_debug_menu.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_services.h"

bool HelpDebugMenuKey(int digit) {
	const bool reading = g_menuPage == kMenuPagePhilosophy;
	if (!reading && g_menuPage != kMenuPageHelpDebug) return false;

	if (digit == 0) {
		g_menuPage = reading ? kMenuPageHelpDebug : kMenuPageRoot;
		g_menuSub = reading ? 0 : 2;
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (reading) return true;
	const auto* item = SinglePageMenuItemAt(kHelpDebugMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case HelpDebugMenuAction::OpenPhilosophy:
		g_menuPage = item->targetPage;
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::ToggleDebugLog:
		if (g_debugLogLaunch) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		g_optDebugLog = !g_optDebugLog;
		if (g_optDebugLog) {
			LogOpenIfEnabled();
			Log("menu: debugLog=1");
		} else {
			Log("menu: debugLog=0");
			LogClose();
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::OpenDisclaimer:
		g_menuPage = kMenuPageDisclaimer;
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::OpenDeveloperUrl:
		MainUiServicesOpen(0, kSkeetoDeveloperUrl);
		return true;
	case HelpDebugMenuAction::OpenOpenSourceUrl:
		MainUiServicesOpen(0, kSkeetoOpenSourceUrl);
		return true;
	case HelpDebugMenuAction::OpenSponsorUrl:
		MainUiServicesOpen(0, "https://github.com/regoists/Skeeto#%E8%B5%9E%E5%8A%A9--sponsor");
		return true;
	default:
		return true;
	}
}

bool DisclaimerMenuKey(int digit) {
	if (g_menuPage != kMenuPageDisclaimer) return false;

	if (digit == 0) {
		g_menuPage = kMenuPageHelpDebug;
		EngClientCmd("play buttons/button11");
	}
	return true;
}
namespace {
constexpr COLORREF kAboutMint = RGB(121, 246, 207);
constexpr COLORREF kAboutGold = RGB(255, 208, 122);

void AboutRect(int x, int y, int w, int h, COLORREF color, int alpha = 255) {
	SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), alpha);
	SurfFill(MenuSx(x), MenuSy(y), MenuSx(x + w), MenuSy(y + h));
}

// A seven-row wordmark, drawn in design units independently of the user's typeface.
void AboutWordmark(int cx, int y) {
	static constexpr unsigned char glyphs[][7] = {
		{15, 16, 16, 14, 1, 1, 30}, {17, 18, 20, 24, 20, 18, 17},
		{31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 31},
		{31, 4, 4, 4, 4, 4, 4}, {14, 17, 17, 17, 17, 17, 14},
	};
	constexpr int unit = 7;
	for (int row = 0; row < 7; ++row) {
		const COLORREF ink = RGB(227 - row * 18, 255 - row * 3, 249 - row * 6);
		int x = cx - 140 + (6 - row) * 2;
		for (const auto& glyph : glyphs) {
			int start = -1;
			for (int col = 0; col <= 5; ++col) {
				if (col < 5 && (glyph[row] & (16 >> col))) {
					if (start < 0) start = col;
				} else if (start >= 0) {
					AboutRect(x + start * unit, y + row * unit, (col - start) * unit, unit, ink);
					start = -1;
				}
			}
			x += 47;
		}
	}
	// Mirrored signal traces with a slow travelling highlight.
	const int phase = (GetTickCount() / 115) % 20;
	for (int side = -1; side <= 1; side += 2) {
		for (int i = 0; i < 13; ++i) {
			const int h = i == 3 ? 17 : i == 2 || i == 4 ? 10 : i % 3 == 0 ? 5 : 2;
			const int alpha = i == phase ? 255 : 175 - i * 12;
			AboutRect(cx + side * (164 + i * 9) - 2, y + 24 - h, 4, 2 * h, kAboutGold, alpha);
		}
	}
}

int AboutCoverPaint(int y) {
	const int lh = MenuDesignLineH();
	const int w = MenuFrameDesignW();
	const int h = 120 + 3 * lh;
	if (!g_menuLayoutDry) {
		AboutRect(12, y, w - 24, h, RGB(7, 19, 33), 234);
		for (int i = 0; i < 24; ++i) {
			const int a = h * i / 24, b = h * (i + 1) / 24;
			AboutRect(12, y + a, w - 24, b - a, RGB(17, 162, 155), 90 - i * 3);
		}
		AboutRect(12, y, w - 24, 2, kAboutMint, 155);
		AboutRect(w / 2 - 24, y, 48, 3, kAboutGold);
		AboutWordmark(w / 2, y + 24);
	}
	auto center = [&](int top, COLORREF color, const wchar_t* label) {
		MenuNoteTextDesign(14, label);
		if (!g_menuLayoutDry)
			SurfText(MenuSx(w / 2) - SurfTextW(label) / 2, MenuSy(top), color, label);
	};
	center(y + 87, RGB(247, 253, 255), UiText(UiId::AboutMotto, L"把选择权交给玩家自己"));
	center(y + 93 + lh, kAboutMint, UiText(UiId::AboutStrip, L"开源   ·   免费   ·   普惠   ·   开放"));
	center(y + 99 + lh * 2, RGB(186, 205, 222), UiText(UiId::AboutCommunity, L"源于玩家，归于社区。"));
	return y + h + 14;
}

} // namespace

void PhilosophyPaint(COLORREF text) {
	// Keep the same column widths across measurement and paint, capped by the shell.
	if (g_menuLayoutDry) {
		const int width = g_uiEnglish.load(std::memory_order_relaxed) ? 1560 : 1380;
		// At small menu scales the font stops shrinking at 12 px. Keep the columns readable.
		const float minWidth = width * (12.f / 20.f);
		g_menuContentRight = width * g_menuScale < minWidth ? int(minWidth / g_menuScale) : width;
	} else {
		AboutRect(12, 10, MenuFrameDesignW() - 24, g_menuFrameDesignH - 20, RGB(7, 19, 33), 180);
	}
	int y = AboutCoverPaint(10);
	int left = 20, right = 0;
	auto paragraph = [&](const wchar_t* body, COLORREF color) {
		y = SurfWrapDesignColumn(y, color, body, 4, left, right);
	};
	auto section = [&](const wchar_t* heading) {
		y = SurfWrapDesignColumn(y, kAboutGold, heading, 4, left, right);
	};
	auto principle = [&](const wchar_t* heading, const wchar_t* body) {
		y = SurfWrapDesignColumn(y, kAboutMint, heading, 1, left, right);
		paragraph(body, text);
		y += 4;
	};
	paragraph(UiText(UiId::AboutBelief, L"我们相信，每一位玩家都有权决定自己的游戏体验。"), kAboutMint);
	paragraph(UiText(UiId::AboutMission, L"Skeeto 致力于打破工具使用的门槛，让更多玩家能够自由地探索、定制和改善自己的游戏体验。我们提供可能性，而最终的选择始终属于玩家。"), text);
	const int columnsY = y + 7;
	const int split = MenuFrameDesignW() / 2;
	right = split - 16;
	section(UiText(UiId::AboutDesign, L"设计哲学"));
	principle(UiText(UiId::AboutChoice, L"尊重玩家的选择。"),
		UiText(UiId::AboutChoiceBody, L"不替玩家定义什么是最好的游戏体验，尽可能赋予玩家自主选择的权利。"));
	principle(UiText(UiId::AboutSimple, L"让复杂的技术变得简单。"),
		UiText(UiId::AboutSimpleBody, L"将复杂的底层技术转化为直观、易用的功能，让普通玩家也能享受技术进步带来的便利。"));
	principle(UiText(UiId::AboutRestraint, L"保持克制。"),
		UiText(UiId::AboutRestraintBody, L"尊重游戏原本的体验，尽量减少不必要的干预，让功能在需要时发挥作用，在关闭时安静地退出。"));
	principle(UiText(UiId::AboutQuality, L"追求极致。"),
		UiText(UiId::AboutQualityBody, L"在功能、性能、稳定性与美学之间持续探索，让免费开源的产品同样拥有出色的品质。"));
	const int designEnd = y;
	y = columnsY;
	left = split + 16;
	right = 0;
	section(UiText(UiId::AboutValues, L"核心价值观"));
	principle(UiText(UiId::AboutSource, L"开源 · Open Source"),
		UiText(UiId::AboutSourceBody, L"让技术透明，让知识共享，让每一个人都有学习、修改与创造的机会。"));
	principle(UiText(UiId::AboutFree, L"免费 · Free"),
		UiText(UiId::AboutFreeBody, L"不设置付费门槛，不以付费区分玩家享有的功能。"));
	principle(UiText(UiId::AboutAccessible, L"普惠 · Accessible"),
		UiText(UiId::AboutAccessibleBody, L"降低技术与使用门槛，让不同水平、不同设备条件的玩家都能受益。"));
	principle(UiText(UiId::AboutOpen, L"开放 · Open"),
		UiText(UiId::AboutOpenBody, L"欢迎不同的声音、创意与贡献，鼓励自由探索和二次创作。"));
	left = 20;
	y = (designEnd > y ? designEnd : y) + 7;
	section(UiText(UiId::AboutVision, L"我们的愿景"));
	paragraph(UiText(UiId::AboutFuture, L"让 Skeeto 成为一个由玩家创造、由社区共同开发与维护、持续演进的开放项目。"), kAboutMint);
	paragraph(UiText(UiId::AboutTogether, L"我们希望每一位玩家都能够参与其中。无论是提交一行代码、提出一个想法、制作一份素材，还是反馈一个问题，都能成为推动 Skeeto 前进的力量。"), text);
	paragraph(UiText(UiId::AboutLegacy, L"我们也希望 Skeeto 的生命力能够超越任何一位开发者，让它所积累的技术、经验与创造力，长久地留在社区之中。"), text);
}
