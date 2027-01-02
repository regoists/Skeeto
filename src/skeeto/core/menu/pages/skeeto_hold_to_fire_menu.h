#pragma once
#include "clientux/system/skeeto_hold_to_fire.h"
#include "menu/shell/skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/combat.generated.h"
#include "shared/ui_ids/scan.generated.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

bool HoldSemiMenuKey(int digit);
bool HoldSemiMenuAdjust(int dir);
bool ShotgunReloadMenuKey(int digit);

enum class HoldSemiMenuAction : unsigned char { Toggle, CycleRate, ToggleAac };
struct HoldSemiMenuItem { UiToken id; const wchar_t* text; HoldSemiMenuAction action; };
inline constexpr HoldSemiMenuItem kHoldSemiMenuItems[] = {
	{UiId::TextHoldSemiSetupToggle, L"[1] 半自动武器按住连发 %s", HoldSemiMenuAction::Toggle},
	{UiId::TextHoldSemiRateSub, L"[2] 合成频率档位 【%d-%d ms】", HoldSemiMenuAction::CycleRate},
	{UiId::TextHoldSemiAacToggle, L"[3] Anti-Anti-Cheat轻量反作弊对抗 %s", HoldSemiMenuAction::ToggleAac},
};
inline constexpr int HoldSemiMenuCount() { return (int)(sizeof(kHoldSemiMenuItems) / sizeof(kHoldSemiMenuItems[0])); }

template <class Line, class Rule, class Footer>
void HoldSemiMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageHoldSemiSetup) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TextHoldSemiSetupPage, L"按住连发设置  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 60;
	for (int i = MenuRowBegin(kHoldSemiMenuItems, g_menuSub); i < MenuRowEnd(kHoldSemiMenuItems, g_menuSub); ++i) {
		const HoldSemiMenuItem& item = kHoldSemiMenuItems[i];
		MenuRowStyle color = cHint;
		buf[0] = 0;
		switch (item.action) {
		case HoldSemiMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_holdToFire.enabled));
			color = MenuToggleStyle(g_holdToFire.enabled);
			break;
		case HoldSemiMenuAction::CycleRate:
			swprintf_s(buf, 192, UiText(item.id, item.text),
				(unsigned)HoldSemiCycleBaseMs(),
				(unsigned)(HoldSemiCycleBaseMs() + HoldSemiCycleSpanMs()));
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), cAdjust);
			break;
		case HoldSemiMenuAction::ToggleAac:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_holdToFire.aac));
			color = MenuToggleStyle(g_holdToFire.aac);
			break;
		default:
			break;
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		line(y, color, buf);
		y += MenuDesignLineH();
		if (item.action == HoldSemiMenuAction::Toggle)
			y = SurfWrapDesign(y, cHint, UiText(UiId::TextHoldSemiSetupHint, L"    只对「按一次打一发」的枪生效；打包、灌油等长按操作与全自动武器完全不受影响。"), MenuHintGap());
		else if (item.action == HoldSemiMenuAction::CycleRate)
			y = SurfWrapDesign(y, cHint, UiText(UiId::TextHoldSemiRateHint, L"    选中后用 - / + 切换档位。"), MenuHintGap());
		else if (item.action == HoldSemiMenuAction::ToggleAac)
			y = SurfWrapDesign(y, cHint, UiText(UiId::TextHoldSemiAacHint, L"    AAC默认关闭。开启后按下至少保持150ms，松开至少48ms，过快档位受限；上方档位显示实际按下周期，完整点击还需加上松开时间。"), MenuHintGap());
	}
	int wy = y + 8;
	wy = SurfWrapDesign(wy, RGB(255, 100, 100),
		UiText(UiId::TextHoldSemiWarn1, L"    注意：有的服务器使用自行修改过的 LAC 插件，或更严格的检测方式（例如 xlk、58 等）。"), MenuHintGap());
	wy = SurfWrapDesign(wy, RGB(255, 100, 100),
		UiText(UiId::TextHoldSemiWarn2, L"    在上述服务器上不建议使用本功能；确需使用时请选择更安全的触发周期（档位越靠后越保守）。"), MenuHintGap());
	wy = SurfWrapDesign(wy, RGB(255, 100, 100),
		UiText(UiId::TextHoldSemiWarn3, L"    所有档位保留随机抖动。AAC仅降低合成点击的频率与短脉冲风险，不保证免检测或免封禁；开启AAC后仍须遵守服务器规则。"), MenuHintGap());
	wy = SurfWrapDesign(wy, RGB(255, 220, 80), UiText(UiId::HoldSemiCommandHint, L"    控制台：skeeto_hold_semiauto 0 关闭 / 1 开启 / status 查看状态；不带参数查看状态。"), MenuHintGap());
	footer();
}

enum class ShotgunReloadMenuAction : unsigned char { TogglePump, ToggleAuto };
struct ShotgunReloadMenuItem { UiToken id; const wchar_t* text; UiToken hintId; const wchar_t* hint; ShotgunReloadMenuAction action; };
static constexpr ShotgunReloadMenuItem kShotgunReloadMenuItems[] = {
	{UiId::TextShotgunReloadPump, L"[1] 单喷自动换弹 %s", UiId::TextShotgunReloadPumpHint, L"    pumpshotgun / shotgun_chrome", ShotgunReloadMenuAction::TogglePump},
	{UiId::TextShotgunReloadAuto, L"[2] 连喷自动换弹 %s", UiId::TextShotgunReloadAutoHint, L"    autoshotgun / shotgun_spas", ShotgunReloadMenuAction::ToggleAuto},
};
static const ShotgunReloadMenuItem* ShotgunReloadMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kShotgunReloadMenuItems, subpage, digit);
}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void ShotgunReloadMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageShotgunReload) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::TextShotgunReloadPage, L"霰弹枪自动换弹  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	y = SurfWrapDesign(y, cHint, UiText(UiId::TextShotgunReloadHint, L"    手持霰弹枪时按 200-300ms 随机间隔合成换弹键边沿；弹匣满时按键被忽略，无副作用"), MenuHintGap());
	for (int i = MenuRowBegin(kShotgunReloadMenuItems, g_menuSub); i < MenuRowEnd(kShotgunReloadMenuItems, g_menuSub); ++i) {
		const ShotgunReloadMenuItem& item = kShotgunReloadMenuItems[i];
		const bool on = item.action == ShotgunReloadMenuAction::TogglePump
			? g_holdToFire.reloadPump : g_holdToFire.reloadAuto;
		swprintf_s(buf, 192, UiText(item.id, item.text), onoff(on));
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		line(y, col(on), buf); y += MenuDesignLineH();
		line(y, cHint, UiText(item.hintId, item.hint)); y += MenuDesignLineH();
	}
	footerNav();
}
