#include "menu/pages/skeeto_hold_to_fire_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/system/skeeto_hold_to_fire.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/combat.generated.h"
#include "shared/ui_ids/scan.generated.h"
#include "skeeto_version.generated.h"

enum class HoldSemiMenuAction : unsigned char { Toggle, CycleRate, ToggleAac };
struct HoldSemiMenuItem { UiToken id; const wchar_t* text; HoldSemiMenuAction action; };
static constexpr HoldSemiMenuItem kHoldSemiMenuItems[] = {
	{UiId::TextHoldSemiSetupToggle, L"[1] 半自动武器按住连发 %s", HoldSemiMenuAction::Toggle},
	{UiId::TextHoldSemiRateSub, L"[2] 合成频率档位 【%d-%d ms】", HoldSemiMenuAction::CycleRate},
	{UiId::TextHoldSemiAacToggle, L"[3] Anti-Anti-Cheat轻量反作弊对抗 %s", HoldSemiMenuAction::ToggleAac},
};

int HoldSemiMenuPageCount() { return MenuRowPages(kHoldSemiMenuItems); }

bool HoldSemiMenuKey(int digit) {
	if (g_menuPage != kMenuPageHoldSemiSetup) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (digit < 1 || digit > (int)_countof(kHoldSemiMenuItems)) return false;
	const HoldSemiMenuItem& item = kHoldSemiMenuItems[digit - 1];
	switch (item.action) {
	case HoldSemiMenuAction::Toggle:
		HoldToFireToggle(&HoldToFireSettings::enabled);
		break;
	case HoldSemiMenuAction::CycleRate:
		return MenuSelectChoice(digit);
	case HoldSemiMenuAction::ToggleAac:
		HoldToFireToggle(&HoldToFireSettings::aac);
		break;
	default:
		return false;
	}
	Log("menu: holdSemi setup on=%d aac=%d rate=%d base=%u",
		g_holdToFire.enabled ? 1 : 0, g_holdToFire.aac ? 1 : 0, g_holdToFire.rate,
		(unsigned)HoldSemiCycleBaseMs());
	EngClientCmd("play buttons/button14");
	return true;
}

bool HoldSemiMenuAdjust(int dir) {
	const auto* item = MenuRowAt(kHoldSemiMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item || item->action != HoldSemiMenuAction::CycleRate) return false;
	HoldSemiCycleRate(dir);
	return true;
}

void HoldSemiMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageHoldSemiSetup) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TextHoldSemiSetupPage, L"按住连发设置  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 60;
	for (int i = MenuRowBegin(kHoldSemiMenuItems, g_menuSub); i < MenuRowEnd(kHoldSemiMenuItems, g_menuSub); ++i) {
		const HoldSemiMenuItem& item = kHoldSemiMenuItems[i];
		MenuRowStyle color = ui.cHint;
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
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case HoldSemiMenuAction::ToggleAac:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_holdToFire.aac));
			color = MenuToggleStyle(g_holdToFire.aac);
			break;
		default:
			break;
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, color, buf);
		y += MenuDesignLineH();
		if (item.action == HoldSemiMenuAction::Toggle)
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TextHoldSemiSetupHint, L"    只对「按一次打一发」的枪生效；打包、灌油等长按操作与全自动武器完全不受影响。"), MenuHintGap());
		else if (item.action == HoldSemiMenuAction::CycleRate)
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TextHoldSemiRateHint, L"    选中后用 - / + 切换档位。"), MenuHintGap());
		else if (item.action == HoldSemiMenuAction::ToggleAac)
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TextHoldSemiAacHint, L"    AAC默认关闭。开启后按下至少保持150ms，松开至少48ms，过快档位受限；上方档位显示实际按下周期，完整点击还需加上松开时间。"), MenuHintGap());
	}
	int wy = y + 8;
	wy = SurfWrapDesign(wy, RGB(255, 100, 100),
		UiText(UiId::TextHoldSemiWarn1, L"    注意：有的服务器使用自行修改过的 LAC 插件，或更严格的检测方式（例如 xlk、58 等）。"), MenuHintGap());
	wy = SurfWrapDesign(wy, RGB(255, 100, 100),
		UiText(UiId::TextHoldSemiWarn2, L"    在上述服务器上不建议使用本功能；确需使用时请选择更安全的触发周期（档位越靠后越保守）。"), MenuHintGap());
	wy = SurfWrapDesign(wy, RGB(255, 100, 100),
		UiText(UiId::TextHoldSemiWarn3, L"    所有档位保留随机抖动。AAC仅降低合成点击的频率与短脉冲风险，不保证免检测或免封禁；开启AAC后仍须遵守服务器规则。"), MenuHintGap());
	wy = SurfWrapDesign(wy, RGB(255, 220, 80), UiText(UiId::HoldSemiCommandHint, L"    控制台：skeeto_hold_semiauto 0 关闭 / 1 开启 / status 查看状态；不带参数查看状态。"), MenuHintGap());
	ui.Footer();
}

enum class ShotgunReloadMenuAction : unsigned char { TogglePump, ToggleAuto };
struct ShotgunReloadMenuItem { UiToken id; const wchar_t* text; UiToken hintId; const wchar_t* hint; ShotgunReloadMenuAction action; };
static constexpr ShotgunReloadMenuItem kShotgunReloadMenuItems[] = {
	{UiId::TextShotgunReloadPump, L"[1] 单喷自动换弹 %s", UiId::TextShotgunReloadPumpHint, L"    pumpshotgun / shotgun_chrome", ShotgunReloadMenuAction::TogglePump},
	{UiId::TextShotgunReloadAuto, L"[2] 连喷自动换弹 %s", UiId::TextShotgunReloadAutoHint, L"    autoshotgun / shotgun_spas", ShotgunReloadMenuAction::ToggleAuto},
};

int ShotgunReloadMenuPageCount() { return MenuRowPages(kShotgunReloadMenuItems); }

bool ShotgunReloadMenuKey(int digit) {
	if (g_menuPage != kMenuPageShotgunReload) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ShotgunReloadMenuItem* item = MenuRowAt(kShotgunReloadMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case ShotgunReloadMenuAction::TogglePump: HoldToFireToggle(&HoldToFireSettings::reloadPump); break;
	case ShotgunReloadMenuAction::ToggleAuto: HoldToFireToggle(&HoldToFireSettings::reloadAuto); break;
	}
	Log("menu: shotgunReload pump=%d auto=%d", g_holdToFire.reloadPump ? 1 : 0, g_holdToFire.reloadAuto ? 1 : 0);
	EngClientCmd("play buttons/button14");
	return true;
}

void ShotgunReloadMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageShotgunReload) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::TextShotgunReloadPage, L"霰弹枪自动换弹  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TextShotgunReloadHint, L"    手持霰弹枪时按 200-300ms 随机间隔合成换弹键边沿；弹匣满时按键被忽略，无副作用"), MenuHintGap());
	for (int i = MenuRowBegin(kShotgunReloadMenuItems, g_menuSub); i < MenuRowEnd(kShotgunReloadMenuItems, g_menuSub); ++i) {
		const ShotgunReloadMenuItem& item = kShotgunReloadMenuItems[i];
		const bool on = item.action == ShotgunReloadMenuAction::TogglePump
			? g_holdToFire.reloadPump : g_holdToFire.reloadAuto;
		swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(on));
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, MenuToggleStyle(on), buf); y += MenuDesignLineH();
		ui.Line(y, ui.cHint, UiText(item.hintId, item.hint)); y += MenuDesignLineH();
	}
	ui.Footer();
}
