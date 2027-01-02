#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/skeeto_client_perf_types.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_listen_local_settings.h"
#include "settings/skeeto_scan_outline_settings.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "shared/skeeto_render_effects.h"
#include "clientux/scan/skeeto_acid_outline.h"

bool InteractScanMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageInteractScan) return false;
	const InteractScanMenuItem* item = InteractScanMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	if (item->action == InteractScanMenuAction::CycleColor) {
		g_interactScanColor = MenuCycleWrap(g_interactScanColor, 0, kAcidOutlineColorCount - 1, direction);
		SaveSettings();
		return true;
	}
	if (!InteractScanAdjustable(item->action)) return true;
	if (item->action == InteractScanMenuAction::AdjustRadius) {
		const int next = ClampAdd(g_interactScanRadius, direction * 200, 400, 3200);
		if (next == g_interactScanRadius) return true;
		g_interactScanRadius = next;
	} else {
		const int next = ClampAdd(g_interactScanHoldSec, direction, 1, 15);
		if (next == g_interactScanHoldSec) return true;
		g_interactScanHoldSec = next;
	}
	SaveSettings();
	return true;
}

bool InteractScanMenuKey(int digit) {
	if (g_menuPage == kMenuPageInteractScanFilter) {
		if (digit == 0) {
			MenuNavigate(kMenuPageInteractScan);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const InteractScanFilterMenuItem* item = InteractScanFilterMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		g_interactScanCat ^= item->bit;
		g_interactScanCat &= kInteractScanCatAll;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage != kMenuPageInteractScan) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageCombatVisual);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InteractScanMenuItem* item = InteractScanMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	if (InteractScanAdjustable(item->action)) return MenuSelectChoice(digit);
	switch (item->action) {
	case InteractScanMenuAction::Toggle:
		InteractScanToggle();
		break;
	case InteractScanMenuAction::CycleColor:
		return MenuSelectChoice(digit);
	case InteractScanMenuAction::OpenFilter:
		MenuNavigate(kMenuPageInteractScanFilter);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

static void MenuAdjustViewRoll(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageViewRollSetup) return;
	const auto* selected = ViewRollMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!selected) return;
	if (selected->action == ViewRollMenuAction::SelectSpeed) {
		g_optLocalViewRollSpeed += delta * 10;
		ClampLocalViewRollSpeed();
		Log("menu: localViewRollSpeed=%d on=%d", g_optLocalViewRollSpeed, g_optLocalViewRoll ? 1 : 0);
	} else {
		g_optLocalViewRollAngle += delta;
		ClampLocalViewRollAngle();
		Log("menu: localViewRollAngle=%d on=%d", g_optLocalViewRollAngle, g_optLocalViewRoll ? 1 : 0);
	}
	ClientUxApplyViewRoll(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustDissolveMs(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageDissolveSetup) return;
	int v = g_optClientDissolveMs + delta;
	if (v < kDissMsMin) v = kDissMsMin;
	if (v > kDissMsMax) v = kDissMsMax;
	if (v == g_optClientDissolveMs) return;
	g_optClientDissolveMs = v;
	SaveSettings();
	Log("menu: clientDissolveMs=%d", g_optClientDissolveMs);
	EngClientCmd("play buttons/button14");
}

bool ClientUxScanMenuAdjust(int direction) {
	const int digit = MenuChoiceDigit();
	if (!digit) return false;
	if (g_menuPage == kMenuPageViewRollSetup) {
		MenuAdjustViewRoll(direction);
		return true;
	}
	if (g_menuPage == kMenuPageAcidOutlineSetup) {
		const auto* item = AcidOutlineMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case AcidOutlineMenuAction::CycleRadius: MenuCycleAcidOutlineRadius(direction); break;
		case AcidOutlineMenuAction::CycleWidth: MenuCycleAcidOutlineWidth(direction); break;
		case AcidOutlineMenuAction::CycleColor: MenuCycleAcidOutlineColor(direction); break;
		default: return false;
		}
		return true;
	}
	if (g_menuPage == kMenuPageAlarmCarGlow) {
		const auto* item = AlarmCarGlowMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		if (item->action == AlarmCarGlowMenuAction::CycleColor) MenuCycleAlarmCarGlowColor(direction);
		else if (item->action == AlarmCarGlowMenuAction::CycleRange) MenuCycleAlarmCarGlowRange(direction);
		else return false;
	} else if (g_menuPage == kMenuPageCampaignOutline) {
		const auto* item = MenuRowAt(kCampaignOutlineMenuItems, g_menuSub, digit);
		if (!item) return false;
		static constexpr int ranges[] = {600, 1000, 1500, 2000};
		switch (item->action) {
		case CampaignOutlineMenuAction::TankBodyColor:
			g_campaignTankBodyColor = MenuCycleWrap(g_campaignTankBodyColor, 0, kAcidOutlineColorCount - 1, direction);
			break;
		case CampaignOutlineMenuAction::CarColor:
			g_campaignTankPropColor = MenuCycleWrap(g_campaignTankPropColor, 0, kAcidOutlineColorCount - 1, direction);
			break;
		case CampaignOutlineMenuAction::WitchColor:
			g_campaignWitchColor = MenuCycleWrap(g_campaignWitchColor, 0, kAcidOutlineColorCount - 1, direction);
			break;
		case CampaignOutlineMenuAction::Range:
			g_campaignOutlineRange = MenuCycleValue(ranges, g_campaignOutlineRange, direction);
			break;
		default: return false;
		}
	} else if (g_menuPage == kMenuPageDissolveSetup) {
		const auto* item = DissolveMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		if (item->action == DissolveMenuAction::AdjustMs) {
			constexpr int kDissMsStep = 50;
			MenuAdjustDissolveMs(direction * kDissMsStep);
			return true;
		}
		if (item->action != DissolveMenuAction::CycleType) return false;
		g_optClientDissolveType = MenuCycleWrap(g_optClientDissolveType, 0, 3, direction);
	} else return false;
	SaveSettings();
	return true;
}

bool ClientUxScanMenuKey(int digit) {
	if (g_menuPage == kMenuPageAlarmCarGlow) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 2);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const AlarmCarGlowMenuItem* item = AlarmCarGlowMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case AlarmCarGlowMenuAction::Toggle:
			g_optAlarmCarGlow = !g_optAlarmCarGlow;
			if (!g_optAlarmCarGlow) AlarmCarGlowClear(true);
			break;
		case AlarmCarGlowMenuAction::CycleRange:
		case AlarmCarGlowMenuAction::CycleColor:
			return MenuSelectChoice(digit);
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageViewRollSetup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ViewRollMenuItem* item = ViewRollMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ViewRollMenuAction::Toggle:
			g_optLocalViewRoll = !g_optLocalViewRoll;
			ClientUxApplyViewRoll(true);
			SaveSettings();
			Log("menu: clientViewRoll=%d angle=%d speed=%d",
				g_optLocalViewRoll ? 1 : 0, g_optLocalViewRollAngle, g_optLocalViewRollSpeed);
			break;
		case ViewRollMenuAction::SelectAngle:
		case ViewRollMenuAction::SelectSpeed:
			return MenuSelectChoice(digit);
		}
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageCampaignOutline) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCombatVisual);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const auto* item = MenuRowAt(kCampaignOutlineMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case CampaignOutlineMenuAction::Car: g_optCampaignTankPropOutline = !g_optCampaignTankPropOutline; break;
		case CampaignOutlineMenuAction::Witch: g_optCampaignWitchOutline = !g_optCampaignWitchOutline; break;
		case CampaignOutlineMenuAction::TankBody: g_optCampaignTankBodyOutline = !g_optCampaignTankBodyOutline; break;
		case CampaignOutlineMenuAction::TankBodyColor:
		case CampaignOutlineMenuAction::CarColor:
		case CampaignOutlineMenuAction::WitchColor:
		case CampaignOutlineMenuAction::Range:
			return MenuSelectChoice(digit);
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageAcidOutlineSetup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 1);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const AcidOutlineMenuItem* item = AcidOutlineMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case AcidOutlineMenuAction::Toggle:
			AcidOutlineSetEnabled(!g_optClientAcidOutline);
			Log("menu: clientAcidOutline=%d", g_optClientAcidOutline ? 1 : 0);
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		case AcidOutlineMenuAction::CycleRadius:
		case AcidOutlineMenuAction::CycleWidth:
		case AcidOutlineMenuAction::CycleColor:
			return MenuSelectChoice(digit);
		}
		return true;
	}
	if (g_menuPage == kMenuPageDissolveSetup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 1);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const DissolveMenuItem* item = DissolveMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case DissolveMenuAction::ToggleSi:
		case DissolveMenuAction::ToggleCi:
			ClientUxToggleCorpseDissolve(item->action == DissolveMenuAction::ToggleSi
				? CorpseGroup::Special : CorpseGroup::Common);
			break;
		case DissolveMenuAction::CycleType:
		case DissolveMenuAction::AdjustMs:
			return MenuSelectChoice(digit);
		case DissolveMenuAction::ToggleRagClean:
			ClientUxToggleDissolveRagClean();
			break;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

void CampaignOutlineMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageCampaignOutline)) return;
	wchar_t buf[192]{};

	ui.Line(10, ui.cTitle, UiText(UiId::CampaignOutlineTitle, L"战役危险描边"));
	ui.Rule();
	int y = 52;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kCampaignOutlineMenuItems, g_menuSub);
	    i < MenuRowEnd(kCampaignOutlineMenuItems, g_menuSub); ++i) {
		const auto& item = kCampaignOutlineMenuItems[i];
		const wchar_t* value = L"";
		MenuRowStyle color = ui.cText;
		switch (item.action) {
		case CampaignOutlineMenuAction::Car:
			value = MenuOnOff(g_optCampaignTankPropOutline);
			color = MenuToggleStyle(g_optCampaignTankPropOutline);
			break;
		case CampaignOutlineMenuAction::Witch:
			value = MenuOnOff(g_optCampaignWitchOutline);
			color = MenuToggleStyle(g_optCampaignWitchOutline);
			break;
		case CampaignOutlineMenuAction::TankBody:
			value = MenuOnOff(g_optCampaignTankBodyOutline);
			color = MenuToggleStyle(g_optCampaignTankBodyOutline);
			break;
		case CampaignOutlineMenuAction::TankBodyColor:
			value = AcidOutlineColorName(g_campaignTankBodyColor);
			break;
		case CampaignOutlineMenuAction::CarColor:
			value = AcidOutlineColorName(g_campaignTankPropColor);
			break;
		case CampaignOutlineMenuAction::WitchColor:
			value = AcidOutlineColorName(g_campaignWitchColor);
			break;
		case CampaignOutlineMenuAction::Range:
			break;
		}
		if (item.action == CampaignOutlineMenuAction::Range)
			swprintf_s(buf, 192, UiText(item.id, item.text), g_campaignOutlineRange);
		else
			swprintf_s(buf, 192, UiText(item.id, item.text), value);
		if (item.action == CampaignOutlineMenuAction::Range || item.action == CampaignOutlineMenuAction::CarColor ||
		    item.action == CampaignOutlineMenuAction::WitchColor ||
		    item.action == CampaignOutlineMenuAction::TankBodyColor)
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, color, buf);
		y += lh;
	}
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::CampaignOutlineHint,
	        L"    合作战役与写实模式中存活的本地生还者可用。场上有存活 Tank 时，描边 Tank 可以打的铁，包括警报车、普通车和其他非车模型；没有 Tank 则不显示。Tank 与 Witch 存活时持续描边，惊扰不影响 Witch。Tank 与 Witch 描边不受距离限制；显示距离只作用于可交互铁。预警不受建筑遮挡影响。已有服务器描边保持原样。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::CampaignOutlineBindHint,
	        L"    可绑定切换：skeeto_tank_prop_outline / skeeto_witch_outline / skeeto_tank_outline；带 0 或 1 参数可直接关闭或开启。"),
	    MenuHintGap());
	if (g_campaignOutlineRejected)
		SurfWrapDesign(y, RGB(255, 90, 90),
		    UiText(UiId::CampaignOutlineUnavailable, L"    当前客户端描边接口核验失败，功能未生效。"),
		    MenuHintGap());
	ui.Footer();
}

void InteractScanMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageInteractScan && g_menuPage != kMenuPageInteractScanFilter) return;
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageInteractScanFilter) {
		ui.Line(10, ui.cTitle, UiText(UiId::InteractScanFilterTitle, L"可交互类别筛选"));
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::InteractScanFilterHint,
		        L"    默认开启按钮、脚本机关、终点装置和道具使用点。关掉某一类后，扫描不再描边这类物体。脚本机关只包括本身没有专用类别、但挂了脚本交互的模型。"),
		    MenuHintGap());
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const InteractScanFilterMenuItem* item = InteractScanFilterMenuItemAt(g_menuSub, digit);
			if (!item) break;
			const bool on = (g_interactScanCat & item->bit) != 0;
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(on));
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, MenuToggleStyle(on), buf);
			y += lh;
		}
		ui.Footer();
		return;
	}

	ui.Line(10, ui.cTitle, UiText(UiId::InteractScanTitle, L"可交互物品扫描"));
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const InteractScanMenuItem* item = InteractScanMenuItemAt(g_menuSub, digit);
		if (!item) break;
		MenuRowStyle color = ui.cText;
		buf[0] = 0;
		switch (item->action) {
		case InteractScanMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optInteractScan));
			color = MenuToggleStyle(g_optInteractScan);
			break;
		case InteractScanMenuAction::AdjustRadius:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_interactScanRadius);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case InteractScanMenuAction::AdjustHold:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_interactScanHoldSec);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case InteractScanMenuAction::CycleColor:
			swprintf_s(buf, 192, UiText(item->id, item->text), AcidOutlineColorName(g_interactScanColor));
			color = MenuPreviewLabel(buf, _countof(buf), digit, AcidOutlineColorRgb(g_interactScanColor));
			break;
		case InteractScanMenuAction::OpenFilter:
			wcsncpy_s(buf, _countof(buf), UiText(item->id, item->text), _TRUNCATE);
			color = ui.cText;
			break;
		default:
			buf[0] = 0;
			color = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += lh;
		if (item->action == InteractScanMenuAction::Toggle)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::InteractScanToggleHint,
			        L"    开启后按绑定键扫描。控制台：bind <按键> skeeto_interact_scan。按可交互字段筛选按钮、门、脚本机关、医疗柜、终点装置、机枪和油桶等搬运物，不再把普通动态/物理模型一律描边。不含地上枪械和常规物资。音效与特效跟物资扫描开关一致。"),
			    MenuHintGap());
		else if (item->action == InteractScanMenuAction::AdjustRadius)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::InteractScanRadiusHint, L"    扫描最远距离。默认 2000，可调 400-3200。"),
			    MenuHintGap());
		else if (item->action == InteractScanMenuAction::AdjustHold)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::InteractScanHoldHint, L"    描边保留多久。默认 6 秒，可调 1-15 秒。隔墙也可见。"),
			    MenuHintGap());
		else if (item->action == InteractScanMenuAction::OpenFilter)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::InteractScanFilterEntryHint,
			        L"    分别开关按钮、门、脚本机关、医疗柜、终点装置、机枪、关卡搬运物和道具使用点。默认开启按钮、脚本机关、终点装置和道具使用点。"),
			    MenuHintGap());
	}
	if (g_campaignOutlineRejected)
		SurfWrapDesign(y, RGB(255, 56, 56),
		    UiText(UiId::CampaignOutlineUnavailable, L"    当前客户端描边接口核验失败，功能未生效。"),
		    MenuHintGap());
	ui.Footer();
}

void ViewRollSetupMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageViewRollSetup)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::ViewRollSetupTitle, L"视角倾斜设置  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 52;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_9d21937e,
	        L"    左右移动时视角轻微倾斜（sv_rollangle / sv_rollspeed；对应工坊 Black Mesa View Tilt）"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kViewRollMenuItems, g_menuSub); i < MenuRowEnd(kViewRollMenuItems, g_menuSub); ++i) {
		const ViewRollMenuItem& item = kViewRollMenuItems[i];
		MenuRowStyle color = ui.cMuted;
		buf[0] = 0;
		switch (item.action) {
		case ViewRollMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_optLocalViewRoll));
			color = MenuToggleStyle(g_optLocalViewRoll);
			break;
		case ViewRollMenuAction::SelectAngle:
			swprintf_s(buf, 192, UiText(item.id, item.text), L"", g_optLocalViewRollAngle);
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ViewRollMenuAction::SelectSpeed:
			swprintf_s(buf, 192, UiText(item.id, item.text), L"", g_optLocalViewRollSpeed);
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		default:
			break;
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, color, buf);
		y += lh;
		if (item.action == ViewRollMenuAction::SelectAngle)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ViewRollAngleHint,
			        L"    侧移时视角最大倾斜角度。默认 4 度，可调 0–12。选中后按 - / + 调节。"),
			    MenuHintGap());
		else if (item.action == ViewRollMenuAction::SelectSpeed)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ViewRollSpeedHint,
			        L"    引擎用侧向移动速度决定何时满倾斜：数值越小越容易歪满，越大普通走位越稳。不是动画快慢。默认 200。选中后按 - / + 调节。"),
			    MenuHintGap());
	}
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::ViewRollSetupFocusHint, L"    按 2 / 3 选中调节项，再用 - / +。"),
	    MenuHintGap());
	ui.Footer();
}

void DissolveSetupMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageDissolveSetup)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::DissolveSetupTitle, L"尸体粒子消散设置  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 52;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kDissolveMenuItems, g_menuSub); i < MenuRowEnd(kDissolveMenuItems, g_menuSub); ++i) {
		const DissolveMenuItem& item = kDissolveMenuItems[i];
		MenuRowStyle color = ui.cMuted;
		buf[0] = 0;
		switch (item.action) {
		case DissolveMenuAction::ToggleSi:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_optClientCorpseDissolve));
			color = MenuToggleStyle(g_optClientCorpseDissolve);
			break;
		case DissolveMenuAction::ToggleCi:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_optClientCorpseDissolveCi));
			color = MenuToggleStyle(g_optClientCorpseDissolveCi);
			break;
		case DissolveMenuAction::CycleType: {
			const wchar_t* typeName = UiText(UiId::DissolveTypeElectricalLight, L"电气(轻)");
			switch (g_optClientDissolveType) {
			case 0:
				typeName = UiText(UiId::DissolveTypeNormal, L"普通");
				break;
			case 1:
				typeName = UiText(UiId::DissolveTypeElectrical, L"电气");
				break;
			case 3:
				typeName = UiText(UiId::DissolveTypeCore, L"核心");
				break;
			default:
				break;
			}
			swprintf_s(buf, 192, UiText(item.id, item.text), typeName);
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		}
		case DissolveMenuAction::AdjustMs:
			swprintf_s(buf, 192, UiText(item.id, item.text), g_optClientDissolveMs);
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case DissolveMenuAction::ToggleRagClean:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_optClientDissolveRagClean));
			color = MenuToggleStyle(g_optClientDissolveRagClean);
			break;
		default:
			break;
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, color, buf);
		y += lh;
		if (item.action == DissolveMenuAction::CycleType) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::DissolveSetupHintType,
			        L"    引擎内置类型。电气 / 电气(轻) 会刷火花粒子；普通偏淡出；核心较少见。选中后用 - / + 切换。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::DissolveSetupHintTracer,
			        L"    消散火花与曳光弹共用 effects/spark：换曳光弹 Mod 就会换消散粒子样式。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, RGB(255, 205, 55),
			    UiText(UiId::DissolveHintMats, L"    出现紫白/紫黑格子说明缺消散材质，请更新 Skeeto 预设素材包。"),
			    MenuHintGap());
		} else if (item.action == DissolveMenuAction::AdjustMs) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::DissolveSetupHintMs, L"    同时缩放淡出与火花寿命。默认 550 ms。按 - / + 调节。"),
			    MenuHintGap());
		} else if (item.action == DissolveMenuAction::ToggleRagClean) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::DissolveSetupHintRagClean,
			        L"    定期执行 cl_destroy_ragdolls，去掉原版布偶渐隐。可单独开启，不要求先开粒子消散；与消散同时开也不冲突。"),
			    MenuHintGap());
		}
	}
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::DissolveSetupHintCi, L"    普感与特感仅对本人击杀生效。Witch 与普感共用开关，不限击杀者。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 205, 55),
	    UiText(UiId::DissolveHintMutex, L"    同类感染者的布偶清理和粒子消散互斥。普感与特感可分别选择。"),
	    MenuHintGap());
	if (DissAnyWanted()) {
		const DissolveStats stats = ClientUxDissolveStats();
		swprintf_s(buf, _countof(buf), UiText(UiId::DissolveStatus, L"    本轮已入队 %u　已挂载 %u"), stats.queued,
		    stats.attached);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		if (CvarGetIntRange("r_drawparticles", 0, 1, -1) == 0)
			y = SurfWrapDesign(y, RGB(255, 120, 85),
			    UiText(UiId::DissolveParticlesOff,
			        L"    游戏已关闭粒子绘制（r_drawparticles 0），消散火花可能不可见。"),
			    MenuHintGap());
	}
	if (ClientUxDissolveBackendFailed())
		y = SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::DissolveHintBackend,
		        L"    当前游戏版本没能打开客户端溶解接口。开关会保留，但不会生成效果。"),
		    MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 205, 55),
	    UiText(UiId::DissolveHintServerClear,
	        L"    想使用此功能请勿开启服务器内常见的“死亡清除尸体”功能，二者互斥。"),
	    MenuHintGap());
	ui.Footer();
}

void AcidOutlineSetupMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageAcidOutlineSetup)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::AcidOutlineSetupTitle, L"口水酸液范围估算轮廓设置  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 52;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kAcidOutlineMenuItems, g_menuSub); i < MenuRowEnd(kAcidOutlineMenuItems, g_menuSub);
	    ++i) {
		const AcidOutlineMenuItem& item = kAcidOutlineMenuItems[i];
		MenuRowStyle color = ui.cMuted;
		buf[0] = 0;
		switch (item.action) {
		case AcidOutlineMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_optClientAcidOutline));
			color = MenuToggleStyle(g_optClientAcidOutline);
			break;
		case AcidOutlineMenuAction::CycleRadius:
			swprintf_s(buf, 192, UiText(item.id, item.text), AcidOutlineNormRadius(g_optClientAcidOutlineRadius));
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case AcidOutlineMenuAction::CycleWidth:
			swprintf_s(buf, 192, UiText(item.id, item.text), g_optClientAcidOutlineWidth);
			color = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case AcidOutlineMenuAction::CycleColor:
			swprintf_s(buf, 192, UiText(item.id, item.text), AcidOutlineColorName(g_optClientAcidOutlineColor));
			color = MenuPreviewLabel(buf, _countof(buf), MenuRowDigit(i),
			    AcidOutlineColorRgb(g_optClientAcidOutlineColor));
			break;
		default:
			break;
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, color, buf);
		y += lh;
		if (item.action == AcidOutlineMenuAction::Toggle) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::AcidOutlineHint,
			        L"    纯客户端：按 insect_swarm 火焰节点估算地面范围（不改伤害）。与「酸液残留」倒计时独立。"),
			    MenuHintGap());
		} else if (item.action == AcidOutlineMenuAction::CycleRadius) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::AcidOutlineRadiusHint, L"    选中后用 - / + 切换（60/75/90/105，默认 75；待校准）。"),
			    MenuHintGap());
		} else if (item.action == AcidOutlineMenuAction::CycleWidth) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::AcidOutlineWidthHint, L"    选中后用 - / + 切换（1/2/3/4，默认 3）。"), MenuHintGap());
		} else if (item.action == AcidOutlineMenuAction::CycleColor) {
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::AcidOutlineColorHint, L"    选中后用 - / + 切换颜色。"),
			    MenuHintGap());
		}
	}
	y = SurfWrapDesign(y, RGB(255, 205, 55),
	    UiText(UiId::AcidOutlinePluginWarning,
	        L"    注意：服务器若安装了“修复口水范围与伤害”的插件，Skeeto 显示范围通常会偏大。此类插件通常只缩小服务器的伤害判定，不修改同步的酸液节点；客户端无法获知缩小比例，因此不建议在这类服务器开启。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::AcidOutlineBindHint,
	        L"    可绑定切换：bind <按键> skeeto_acid_outline_toggle。命令支持 0|1 参数；不带参数时切换开关。"),
	    MenuHintGap());
	ui.Footer();
}

void AlarmCarGlowMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageAlarmCarGlow)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::AlarmCarGlowTitle, L"警报车武装描边  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::AlarmCarGlowHint, L"    只提示仍可触发的警报车；不改触发距离。默认关。"), MenuHintGap());
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const AlarmCarGlowMenuItem* item = AlarmCarGlowMenuItemAt(g_menuSub, digit);
		if (!item) break;
		MenuRowStyle color = ui.cText;
		buf[0] = 0;
		switch (item->action) {
		case AlarmCarGlowMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optAlarmCarGlow));
			color = MenuToggleStyle(g_optAlarmCarGlow);
			break;
		case AlarmCarGlowMenuAction::CycleRange:
			swprintf_s(buf, 192, UiText(item->id, item->text), AlarmCarGlowNormRange(g_optAlarmCarGlowRange));
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case AlarmCarGlowMenuAction::CycleColor:
			swprintf_s(buf, 192, UiText(item->id, item->text), AcidOutlineColorName(g_optAlarmCarGlowColor));
			color = MenuPreviewLabel(buf, _countof(buf), digit, AcidOutlineColorRgb(g_optAlarmCarGlowColor));
			break;
		default:
			color = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += lh;
		if (item->action == AlarmCarGlowMenuAction::Toggle)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::AlarmCarGlowToggleHint,
			        L"    开启后描边仍可报警的 prop_car_alarm；失效或关功能后清掉。"),
			    MenuHintGap());
		else if (item->action == AlarmCarGlowMenuAction::CycleRange)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::AlarmCarGlowRangeHint,
			        L"    选中后用 - / + 切换 Glow 距离（1000/1500/2000/2500/3000，默认 2000）。"),
			    MenuHintGap());
		else if (item->action == AlarmCarGlowMenuAction::CycleColor)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::AlarmCarGlowColorHint, L"    选中后用 - / + 切换调色板；默认橙色。"), MenuHintGap());
	}
	if (g_alarmCarGlowRejected)
		y = SurfWrapDesign(y, RGB(255, 56, 56),
		    UiText(UiId::AlarmCarGlowUnavailable, L"    当前客户端描边接口核验失败，功能未生效。"), MenuHintGap());
	else if (g_alarmCarGlowApproxArmed)
		y = SurfWrapDesign(y, RGB(255, 205, 55),
		    UiText(UiId::AlarmCarGlowApproxHint,
		        L"    客户端无 m_bDisabled；只认 glass_alarm 车窗，触发后原版会 Disable 它并 Enable 普通玻璃，描边随之清除。"),
		    MenuHintGap());
	ui.Footer();
}
