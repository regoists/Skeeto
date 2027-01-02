#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_netgraph_hud_externs.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/navigation.generated.h"
#include "shared/ui_ids/system.generated.h"
#include "skeeto_version.generated.h"

namespace {
struct NetGraphHudMenuItem {
	UiToken labelId;
	const wchar_t* label;
	UiToken hintId;
	const wchar_t* hint;
	NetGraphHudEdit action;
};

constexpr NetGraphHudMenuItem kNetGraphHudMenuItems[] = {
	{UiId::Text_8fe6b4be, L"[1] 显示网络参数 HUD %s", UiId::Text_333620ea,
		L"    开启时隐藏原版 net_graph；关闭后恢复开启前的档位", NetGraphHudEdit::Toggle},
	{UiId::NetGraphHudDetailToggle, L"[2] 信息显示 【%s】", UiId::NetGraphHudDetailHint,
		L"    简洁：FPS / Ping / Lerp、SV Tick / CL Tick、Loss / Choke。完整：再加 IN/OUT 流量；SV 为服务器帧率，VAR 为帧时间抖动（msec）。", NetGraphHudEdit::CycleDetail},
	{UiId::MateAlertStyle, L"[2] 显示样式 【%s】", UiId::NetGraphHudTextureHint,
		L"    未安装新素材包时使用游戏内绘制", NetGraphHudEdit::ToggleTexture},
	{UiId::Text_21a3e2e2, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`", UiId::Text_5e126387,
		L"    方向键全屏挪位置（按住连移，Shift 大步）", NetGraphHudEdit::AdjustScale},
	{UiId::Text_7fee52ab, L"[4] 复位位置（左上）", UiId::NavItem0, L"", NetGraphHudEdit::ResetPosition},
};

const wchar_t* NetGraphHudDetailLabel() {
	return g_netGraphHudDetail
		? UiText(UiId::NetGraphHudDetailFull, L"完整")
		: UiText(UiId::NetGraphHudDetailCompact, L"简洁");
}

bool IsChoice(NetGraphHudEdit action) {
	return action != NetGraphHudEdit::Toggle && action != NetGraphHudEdit::ResetPosition;
}
} // namespace

int NetGraphHudMenuPageCount() {
	return MenuRowPages(kNetGraphHudMenuItems);
}

bool NetGraphHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageNetGraphHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kNetGraphHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (IsChoice(item->action)) return MenuSelectChoice(digit);

	NetGraphHudApplyEdit(item->action, 0);
	SaveSettings();
	Log("menu: netgraphhud=%d detail=%d ox=%d oy=%d font=%d scale=%d",
		g_optNetGraphHud ? 1 : 0, g_netGraphHudDetail, g_netGraphHudOffX, g_netGraphHudOffY,
		g_netGraphHudFont, g_netGraphHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool NetGraphHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageNetGraphHud) return false;
	const auto* selected = MenuRowAt(kNetGraphHudMenuItems, g_menuSub, MenuChoiceDigit());
	// With no selected choice, +/- still edits the layout.
	auto edit = selected && IsChoice(selected->action) ? selected->action : NetGraphHudEdit::AdjustScale;
	if (edit == NetGraphHudEdit::AdjustScale && MenuFontAdjustHeld()) edit = NetGraphHudEdit::AdjustFont;
	NetGraphHudApplyEdit(edit, dir);
	SaveSettings();
	return true;
}

void NetGraphHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageNetGraphHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_9085cf99, L"网络参数 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::NetGraphHudHint,
		L"显示 FPS、Ping、Loss、Choke、Lerp、SV Tick / CL Tick；完整模式另含 IN/OUT、SV（服务器帧率）、VAR（抖动 msec）。"), MenuHintGap());
	for (int i = MenuRowBegin(kNetGraphHudMenuItems, g_menuSub); i < MenuRowEnd(kNetGraphHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		const auto& item = kNetGraphHudMenuItems[i];
		const wchar_t* label = UiText(item.labelId, item.label);
		switch (item.action) {
		case NetGraphHudEdit::Toggle:
			swprintf_s(buf, 192, label, MenuOnOff(g_optNetGraphHud));
			rowColor = MenuToggleStyle(g_optNetGraphHud);
			break;
		case NetGraphHudEdit::ToggleTexture:
			swprintf_s(buf, 192, label,
				g_netGraphHudTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
					: UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case NetGraphHudEdit::CycleDetail:
			swprintf_s(buf, 192, label, NetGraphHudDetailLabel());
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case NetGraphHudEdit::AdjustScale:
			swprintf_s(buf, 192, label,
				g_netGraphHudScale, g_netGraphHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case NetGraphHudEdit::ResetPosition:
			wcsncpy_s(buf, _countof(buf), label, _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + (digit == 1 ? 4 : 8);
		const wchar_t* hint = UiText(item.hintId, item.hint);
		if (item.action == NetGraphHudEdit::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), hint);
			y += lh + 10;
		} else if (*hint) {
			y = SurfWrapDesign(y - 4, ui.cMuted, hint, MenuHintGap());
			if (item.action == NetGraphHudEdit::CycleDetail)
				y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_1f1a80bd, L"    SERVER / CLIENT 对应原版 net_graph 的实际收包与发包频率"), MenuHintGap());
		}
	}
	ui.Footer();
}
