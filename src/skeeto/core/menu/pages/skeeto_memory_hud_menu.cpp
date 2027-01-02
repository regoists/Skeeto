#include "menu/pages/skeeto_memory_hud_menu.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "settings/skeeto_memory_si_settings.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/system.generated.h"
#include "skeeto_version.generated.h"

namespace {
struct MemoryHudMenuItem { MemoryHudEdit action; };
constexpr MemoryHudMenuItem kMemoryHudMenuItems[] = {
	{MemoryHudEdit::Toggle},
	{MemoryHudEdit::CycleInfo},
	{MemoryHudEdit::CycleStyle},
	{MemoryHudEdit::ToggleTexture},
	{MemoryHudEdit::AdjustScale},
	{MemoryHudEdit::ResetPosition},
};

bool IsChoice(MemoryHudEdit action) {
	return action != MemoryHudEdit::Toggle && action != MemoryHudEdit::ResetPosition;
}
} // namespace

int MemoryHudMenuPageCount() {
	return MenuRowPages(kMemoryHudMenuItems);
}

bool MemoryHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageMemoryHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kMemoryHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (IsChoice(item->action)) return MenuSelectChoice(digit);

	MemoryHudApplyEdit(item->action, 0);
	SaveSettings();
	Log("menu: memoryHud=%d style=%d ox=%d oy=%d font=%d scale=%d bridge=%d",
		g_optMemoryHud ? 1 : 0, g_memoryHudStyle, g_memoryHudOffX, g_memoryHudOffY,
		g_memoryHudFont, g_memoryHudScale, MemoryHudBridgeState());
	EngClientCmd("play buttons/button14");
	return true;
}

bool MemoryHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageMemoryHud) return false;
	const auto* selected = MenuRowAt(kMemoryHudMenuItems, g_menuSub, MenuChoiceDigit());
	// With no selected choice, +/- still edits the layout.
	auto edit = selected && IsChoice(selected->action) ? selected->action : MemoryHudEdit::AdjustScale;
	if (edit == MemoryHudEdit::AdjustScale && MenuFontAdjustHeld()) edit = MemoryHudEdit::AdjustFont;
	MemoryHudApplyEdit(edit, dir);
	SaveSettings();
	return true;
}

void MemoryHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageMemoryHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_d31d1047, L"内存显示 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_9c4a19c1, L"每秒读取游戏缓存、Windows 可用虚拟内存和客户端实体数"), MenuHintGap());
	for (int i = MenuRowBegin(kMemoryHudMenuItems, g_menuSub); i < MenuRowEnd(kMemoryHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kMemoryHudMenuItems[i].action) {
		case MemoryHudEdit::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_25df8613, L"[1] 内存显示 HUD %s"), MenuOnOff(g_optMemoryHud));
			rowColor = MenuToggleStyle(g_optMemoryHud);
			break;
		case MemoryHudEdit::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_21a3e2e2, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`"),
				g_memoryHudScale, g_memoryHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case MemoryHudEdit::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_7fee52ab, L"[3] 复位位置（左上）"), _TRUNCATE);
			break;
		case MemoryHudEdit::ToggleTexture:
			swprintf_s(buf, 192, UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
				g_memoryHudTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
					: UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case MemoryHudEdit::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::Text_9cc21175, L"[4] 样式 【%s】"),
				g_memoryHudStyle ? UiText(UiId::Text_f7b079c5, L"简洁") : UiText(UiId::Text_3e616b8c, L"完整"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case MemoryHudEdit::CycleInfo:
			swprintf_s(buf, 192, UiText(UiId::MemoryInfoMode, L"[5] 信息 【%s】"),
				g_memoryHudInfo ? UiText(UiId::Text_3e616b8c, L"完整") : UiText(UiId::Text_f7b079c5, L"简洁"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + (digit <= 2 ? 6 : 10);
		switch (kMemoryHudMenuItems[i].action) {
		case MemoryHudEdit::Toggle:
			y = SurfWrapDesign(y - 6, ui.cMuted, UiText(UiId::Text_ea5d7dd8, L"    直接读取游戏与 Windows 数据，沿用当前字号、位置和样式"), MenuHintGap());
			break;
		case MemoryHudEdit::AdjustScale:
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 8;
			break;
		default:
			break;
		}
	}
	const int bridge = MemoryHudBridgeState();
	int statusY = y + 8;
	if (!g_engine || !EngInGame())
		statusY = SurfWrapDesign(statusY, RGB(248, 194, 88), UiText(UiId::Text_a6da95fb, L"    状态：进入地图后读取游戏缓存和实体；菜单预览使用示例数据"), MenuHintGap());
	else if (bridge == 2)
		statusY = SurfWrapDesign(statusY, RGB(255, 86, 72), UiText(UiId::Text_01433a34, L"    状态：游戏缓存接口不可用；AV 和实体数据仍可独立显示"), MenuHintGap());
	else if (bridge == 1)
		statusY = SurfWrapDesign(statusY, RGB(80, 230, 145), UiText(UiId::Text_96d1fdb9, L"    状态：游戏缓存接口已就绪"), MenuHintGap());
	else
		statusY = SurfWrapDesign(statusY, ui.cMuted, UiText(UiId::Text_3e5b1316, L"    状态：开启 HUD 或自动清理后读取游戏接口"), MenuHintGap());
	statusY = SurfWrapDesign(statusY, ui.cMuted, UiText(UiId::Text_897126ba, L"    DC=缓存用量/上限  AV=剩余虚拟地址空间  ENTS=当前客户端实体数"), MenuHintGap());
	int memoryHintY = SurfWrapDesign(statusY, RGB(248, 194, 88), UiText(UiId::MemoryCacheExplain,
		L"    锁定：受保护、不可回收的游戏缓存；未锁定：可回收缓存，清理只处理这部分。"), MenuHintGap());
	memoryHintY = SurfWrapDesign(memoryHintY, RGB(248, 194, 88), UiText(UiId::MemoryProcessExplain,
		L"    实际占用：进程当前驻留的物理内存；私有提交：进程独占的已提交内存，可位于物理内存或分页文件。"), MenuHintGap());
	SurfWrapDesign(memoryHintY, RGB(248, 194, 88), UiText(UiId::MemoryLargestExplain,
		L"    最大连续内存：最大的连续空闲虚拟地址块；过小可能使大块内存分配失败，不等于剩余总量。"), MenuHintGap());
	ui.Footer();
}
