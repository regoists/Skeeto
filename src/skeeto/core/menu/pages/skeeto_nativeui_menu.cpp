#include "menu/pages/skeeto_nativeui_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "nativeui/skeeto_nativeui_runtime.h"
#include "nativeui/skeeto_nativeui_settings.h"
#include "shared/ui_ids/interface.generated.h"

struct GameUiMenuItem { UiToken label; const wchar_t* chinese; int page; };
static constexpr GameUiMenuItem kGameUiMenuItems[] = {
	{UiId::GameUiMainEntry, L"[1] 自定义主菜单UI 【进入设置】", kMenuPageMainMenuUi},
	{UiId::GameUiEscEntry, L"[2] 自定义ESC菜单UI 【进入设置】", kMenuPageEscMenuUi},
	{UiId::GameUiChatEntry, L"[3] 自定义聊天框 【进入设置】", kMenuPageChatUi},
	{UiId::GameUiConsoleEntry, L"[4] 自定义控制台面板 【进入设置】", kMenuPageConsoleUi},
};

int GameUiHubMenuPageCount() { return MenuRowPages(kGameUiMenuItems); }

bool GameUiHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageGameUi) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		return true;
	}
	if (const auto* item = MenuRowAt(kGameUiMenuItems, g_menuSub, digit)) {
		MenuNavigate(item->page);
		return true;
	}
	return false;
}

void GameUiHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageGameUi) return;
	ui.Line(10, ui.cTitle, UiText(UiId::GameUiTitle, L"自定义游戏UI"));
	ui.Rule();
	for (int i = MenuRowBegin(kGameUiMenuItems, g_menuSub); i < MenuRowEnd(kGameUiMenuItems, g_menuSub); ++i) {
		const auto& item = kGameUiMenuItems[i];
		wchar_t row[192]{};
		wcsncpy_s(row, UiText(item.label, item.chinese), _TRUNCATE);
		MenuRenumberItem(row, _countof(row), MenuRowDigit(i));
		ui.Line(52 + (MenuRowDigit(i) - 1) * 30, ui.cText, row);
	}
	ui.Footer();
}

enum class ChatUiPositionMenuAction : unsigned char { ResetPosition };
struct ChatUiPositionMenuItem { ChatUiPositionMenuAction action; };
static constexpr ChatUiPositionMenuItem kChatUiPositionMenuItems[] = { {ChatUiPositionMenuAction::ResetPosition} };

int ChatUiPositionMenuPageCount() { return MenuRowPages(kChatUiPositionMenuItems); }

struct NativeUiMenuItem { UiToken label; const wchar_t* chinese; sknativeui::Field field; int targets; };
static constexpr NativeUiMenuItem kNativeUiMenuItems[] = {
	{UiId::NativeUiEnabled, L"自定义样式", sknativeui::Enabled, 3},
	{UiId::NativeUiSayTime, L"消息停留秒数", sknativeui::SayTime, 1},
	{UiId::NativeUiFontOverride, L"覆盖原生字体", sknativeui::FontOverride, 3},
	{UiId::NativeUiFontFace, L"字体", sknativeui::FontFace, 3},
	{UiId::NativeUiFontSize, L"字号", sknativeui::FontSize, 3},
	{UiId::NativeUiBold, L"粗体", sknativeui::Bold, 3},
	{UiId::NativeUiShadow, L"文字阴影", sknativeui::Shadow, 3},
	{UiId::NativeUiOutline, L"文字描边", sknativeui::Outline, 3},
	{UiId::NativeUiAutoScale, L"字号跟随分辨率缩放", sknativeui::AutoScale, 3},
	{UiId::NativeUiChatText, L"聊天正文颜色", sknativeui::Text, 1},
	{UiId::NativeUiText, L"命令回显颜色", sknativeui::Text, 2},
	{UiId::NativeUiInput, L"输入文字颜色", sknativeui::Input, 3},
	{UiId::NativeUiChatBackground, L"聊天底色（输入时）", sknativeui::Background, 1},
	{UiId::NativeUiBackground, L"背景颜色", sknativeui::Background, 2},
	{UiId::NativeUiAlphaStep, L"不透明度调节步进", sknativeui::AlphaStep, 3},
	{UiId::NativeUiChatBgAlpha, L"聊天底色不透明度（输入时）", sknativeui::BgAlpha, 1},
	{UiId::NativeUiBgAlpha, L"背景不透明度", sknativeui::BgAlpha, 2},
	{UiId::NativeUiInputBackground, L"输入框背景颜色", sknativeui::InputBackground, 3},
	{UiId::NativeUiInputBgAlpha, L"输入框背景不透明度", sknativeui::InputBgAlpha, 3},
	{UiId::NativeUiBorder, L"原生主题边框", sknativeui::Border, 3},
	{UiId::NativeUiGeometry, L"覆盖原生位置与大小", sknativeui::Geometry, 1},
	{UiId::NativeUiPositionEntry, L"调整聊天框位置 【进入设置】", sknativeui::X, 1},
	{UiId::NativeUiWidth, L"宽度（屏幕百分比）", sknativeui::Width, 1},
	{UiId::NativeUiHeight, L"高度（屏幕百分比）", sknativeui::Height, 1},
	{UiId::NativeUiSurvivor, L"生还者名称颜色", sknativeui::Survivor, 1},
	{UiId::NativeUiInfected, L"感染者名称颜色", sknativeui::Infected, 1},
	{UiId::NativeUiDeveloper, L"开发输出颜色", sknativeui::Developer, 2},
	{UiId::NativeUiTitleText, L"标题栏文字颜色", sknativeui::TitleText, 2},
	{UiId::NativeUiTitleBackground, L"标题栏背景颜色", sknativeui::TitleBackground, 2},
	{UiId::NativeUiReset, L"恢复本页默认样式", sknativeui::Count, 3},
};

// The chat and console menus share a source order but expose different fields.
// Filter once at compile time so input, pagination and paint use the same indices.
struct NativeUiRows {
	int target;
	int count = 0;
	int order[_countof(kNativeUiMenuItems)]{};

	constexpr explicit NativeUiRows(int id) : target(id) {
		for (int i = 0; i < (int)_countof(kNativeUiMenuItems); ++i)
			if (kNativeUiMenuItems[i].targets & (1 << id))
				order[count++] = i;
	}

	constexpr const NativeUiMenuItem* At(int index) const {
		return index >= 0 && index < count ? &kNativeUiMenuItems[order[index]] : nullptr;
	}
};

static constexpr NativeUiRows kChatRows{0}, kConsoleRows{1};

static const NativeUiRows* NativeUiRowsForPage(int page) {
	if (page == kMenuPageChatUi) return &kChatRows;
	if (page == kMenuPageConsoleUi) return &kConsoleRows;
	return nullptr;
}

int NativeUiMenuPageCount(int page) {
	const auto* rows = NativeUiRowsForPage(page);
	return rows ? MenuPageCountForItems(rows->count) : 1;
}

// A search result can open the position editor without a navigation stack.
static constexpr int ChatPositionParentSubpage() {
	for (int i = 0; i < kChatRows.count; ++i)
		if (kChatRows.At(i)->field == sknativeui::X)
			return i / kMenuItemsPerPage;
	return -1;
}
static_assert(ChatPositionParentSubpage() >= 0);

static void NativeUiMenuStep(const NativeUiRows& rows, int index, int delta, bool clicked) {
	using namespace sknativeui;
	const auto* item = rows.At(index);
	if (!item) return;
	const Field f = item->field;
	if (f == X) {
		if (clicked) MenuNavigate(kMenuPageChatUiPosition);
		return;
	}
	if (f == Count) {
		if (!clicked) return;
		auto defaults = Defaults(rows.target);
		defaults.v[Enabled] = NativeUiConfig(rows.target).v[Enabled];
		NativeUiApplyEdit(rows.target, defaults);
		return;
	}
	const bool toggle = Toggle(f);
	if (clicked && !toggle) {
		MenuSelectChoice(MenuRowDigit(index));
		return;
	}

	auto c = NativeUiConfig(rows.target);
	if (toggle) {
		c.v[f] = !c.v[f];
	} else if (Color(f)) {
		static constexpr int palette[] = {0xe0eaf4, 0x99ccff, 0x9bd6b0, 0xffca80, 0xe9a8bf, 0xcab9ef, 0x101820, 0x000000};
		int at = delta > 0 ? -1 : 0;
		for (int i = 0; i < (int)_countof(palette); ++i)
			if (c.v[f] == palette[i]) at = i;
		c.v[f] = palette[(at + delta + (int)_countof(palette)) % _countof(palette)];
	} else if (f == FontFace) {
		c.v[f] = (c.v[f] + delta + 4) % 4;
	} else {
		const int step = f == BgAlpha || f == InputBgAlpha ? c.v[AlphaStep] : 1;
		c.v[f] = Clamp(f, c.v[f] + delta * step);
	}
	NativeUiApplyEdit(rows.target, c);
}

void NativeUiMenuAdjust(int delta) {
	const int digit = MenuChoiceDigit();
	if (!digit) return;
	const auto* rows = NativeUiRowsForPage(g_menuPage);
	if (rows) NativeUiMenuStep(*rows, g_menuSub * kMenuItemsPerPage + digit - 1, delta, false);
}

void NativeUiMenuNudge(int dx, int dy, bool fast) {
	auto c = NativeUiConfig(0);
	if (sknativeui::Nudge(c, dx, dy, fast)) NativeUiApplyEdit(0, c);
}

static void NativeUiMenuResetPosition() {
	using namespace sknativeui;
	auto c = NativeUiConfig(0);
	const auto defaults = Defaults(0);
	c.v[X] = defaults.v[X];
	c.v[Y] = defaults.v[Y];
	c.v[Geometry] = 1;
	NativeUiApplyEdit(0, c);
}

bool NativeUiPagesMenuKey(int digit) {
	if (g_menuPage == kMenuPageChatUiPosition) {
		if (digit == 0) {
			MenuNavigate(kMenuPageChatUi, ChatPositionParentSubpage());
			return true;
		}
		const auto* item = MenuRowAt(kChatUiPositionMenuItems, 0, digit);
		if (!item) return false;
		switch (item->action) {
		case ChatUiPositionMenuAction::ResetPosition:
			NativeUiMenuResetPosition();
			break;
		}
		return true;
	}
	const auto* rows = NativeUiRowsForPage(g_menuPage);
	if (!rows) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageGameUi);
		return true;
	}
	if (digit >= 1 && digit <= kMenuItemsPerPage) {
		NativeUiMenuStep(*rows, g_menuSub * kMenuItemsPerPage + digit - 1, 1, true);
		return true;
	}
	return false;
}

static void NativeUiMenuValue(const sknativeui::Config& c, sknativeui::Field f, wchar_t (&out)[96]) {
	using namespace sknativeui;
	if (f == Count) {
		out[0] = 0;
		return;
	}
	const int value = c.v[f];
	if (f == X) {
		swprintf_s(out, L"X %d%%  Y %d%%", value, c.v[Y]);
	} else if (Toggle(f)) {
		wcscpy_s(out, MenuOnOff(value != 0));
	} else if (f == SayTime && value == 0) {
		wcscpy_s(out, UiText(UiId::NativeUiSayTimeHidden, L"0（隐藏消息，输入时可查看）"));
	} else if (Color(f)) {
		swprintf_s(out, L"RGB %d %d %d", value >> 16, (value >> 8) & 255, value & 255);
	} else if (f == FontFace) {
		static constexpr const wchar_t* faces[] = {L"Microsoft YaHei", L"SimHei", L"Consolas", L"Tahoma"};
		wcscpy_s(out, faces[value]);
	} else {
		const bool percent = f == BgAlpha || f == InputBgAlpha || f == AlphaStep || (f >= X && f <= Height);
		swprintf_s(out, L"%d%s", value, percent ? L"%" : L"");
	}
}

static const wchar_t* NativeUiStatusText(int target) {
	switch (g_nativeUiReport[target].load(std::memory_order_relaxed).status) {
	case NativeUiStatus::Waiting: return UiText(UiId::NativeUiWaiting, L"等待原生控件出现（打开聊天 / 控制台）");
	case NativeUiStatus::Active: return UiText(UiId::NativeUiActive, L"正在应用原生控件样式");
	case NativeUiStatus::Unsupported: return UiText(UiId::NativeUiUnsupported, L"部分接口与当前游戏不匹配，相关属性未应用");
	case NativeUiStatus::Fault: return UiText(UiId::NativeUiFault, L"控件重建或字体应用失败；请重新打开后检查");
	default: return UiText(UiId::NativeUiOff, L"关闭时使用接管前的原生样式");
	}
}

void NativeUiPagesMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageChatUiPosition) {
		const auto c = NativeUiConfig(0);
		ui.Line(10, ui.cTitle, UiText(UiId::NativeUiPositionTitle, L"聊天框位置"));
		ui.Rule();
		swprintf_s(buf, L"X %d%%   Y %d%%", c.v[sknativeui::X], c.v[sknativeui::Y]);
		ui.Line(52, ui.cText, buf);
		ui.Line(92, ui.cHint, UiText(UiId::NativeUiPositionHint, L"方向键移动，Shift 大步；移动后启用布局覆盖。蓝框为目标位置。"));
		for (int i = 0; i < (int)_countof(kChatUiPositionMenuItems); ++i) {
			switch (kChatUiPositionMenuItems[i].action) {
			case ChatUiPositionMenuAction::ResetPosition:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::NativeUiPositionReset, L"[1] 复位聊天框位置"), _TRUNCATE);
				break;
			default:
				continue;
			}
			MenuRenumberItem(buf, _countof(buf), i + 1);
			ui.Line(142, ui.cText, buf);
		}
		int screenW = 0, screenH = 0;
		if (SurfGetScreenSize(&screenW, &screenH)) {
			const auto r = sknativeui::Bounds(c, screenW, screenH);
			SurfColor(153, 204, 255, 220);
			SurfOutline(r.x, r.y, r.x + r.w, r.y + r.h);
		}
		ui.Footer();
		return;
	}
	const auto* rows = NativeUiRowsForPage(g_menuPage);
	if (!rows) return;
	const int target = rows->target;
	const auto c = NativeUiConfig(target);
	ui.Line(10, ui.cTitle, target ? UiText(UiId::NativeUiConsoleTitle, L"自定义控制台面板")
		: UiText(UiId::NativeUiChatTitle, L"自定义聊天框"));
	ui.Rule();
	for (int row = 0; row < kMenuItemsPerPage; ++row) {
		const int index = g_menuSub * kMenuItemsPerPage + row;
		const auto* item = rows->At(index);
		if (!item) break;
		wchar_t value[96]{}, text[240]{};
		NativeUiMenuValue(c, item->field, value);
		const bool toggle = item->field != sknativeui::Count && sknativeui::Toggle(item->field);
		swprintf_s(text, L"[%d] %s  %s", row + 1, UiText(item->label, item->chinese), value);
		MenuRowStyle color = ui.cText;
		if (toggle) color = MenuToggleStyle(c.v[item->field] != 0);
		else if (item->field != sknativeui::Count && item->field != sknativeui::X)
			color = MenuChoiceLabel(text, _countof(text), row + 1, ui.cAdjust);
		ui.Line(52 + row * 30, color, text);
	}
	ui.Line(338, ui.cHint, UiText(UiId::NativeUiMenuHint, L"数字键选中数值、颜色或字体，- / + 调节。开关按数字键直接切换。"));
	ui.Line(371, ui.cHint, target ? UiText(UiId::NativeUiConsoleRgbHint, L"精确 RGB：skeeto_console_ui color text 153 204 255（详见教程）")
		: UiText(UiId::NativeUiChatRgbHint, L"精确 RGB：skeeto_chat_ui color text 153 204 255（详见教程）"));
	ui.Line(404, ui.cHint, NativeUiStatusText(target));
	ui.PageNav(MenuPageCountForItems(rows->count));
	ui.Footer();
}
