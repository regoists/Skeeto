#include "menu/pages/skeeto_fpb_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "view/skeeto_fpb_controls.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/camera.generated.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

#include <cstring>
#include <variant>

namespace {

using skeeto_fpb::Flag;
using skeeto_fpb::Value;
using skeeto_fpb::Settings;
using skeeto_fpb::ProfileEdit;
using skeeto_fpb::ProfileResult;

enum class FpbMenuAction { OpenDynamic, OpenPos, OpenDiag, BindModel, EraseModel, ResetPos };
struct FpbMenuItem {
	UiToken id;
	const wchar_t* text;
	std::variant<FpbMenuAction, Flag, Value> action;
};

wchar_t g_fpbMenuNote[160]{};

constexpr FpbMenuItem kFpbMenuItems[] = {
	{UiId::FpbToggle, L"[1] 更好的第一人称身体 %s", &Settings::enabled},
	{UiId::FpbHideHead, L"[2] 隐藏头部骨骼 %s", &Settings::hideHead},
	{UiId::FpbHideArms, L"[3] 隐藏手臂骨骼 %s", &Settings::hideArms},
	{UiId::FpbTpCompat, L"[4] 第三人称视角兼容 %s", &Settings::thirdPersonCompat},
	{UiId::FpbHideLadder, L"[5] 爬梯时隐藏第一人称身体 %s", &Settings::hideOnLadder},
	{UiId::FpbOpenDynamic, L"[6] 动态身体定位 / 校准 【进入设置】", FpbMenuAction::OpenDynamic},
	{UiId::FpbOpenPos, L"[7] 模型位置 / 前后/左右/高度 【进入设置】", FpbMenuAction::OpenPos},
	{UiId::FpbOpenDiag, L"[8] 运行状态与诊断 【进入设置】", FpbMenuAction::OpenDiag},
};
constexpr FpbMenuItem kFpbDynamicMenuItems[] = {
	{UiId::FpbDynamic, L"[1] 动态身体定位 %s", &Settings::dynamicAnchor},
	{UiId::FpbFollowYaw, L"[2] 胸肩朝向跟随视角 %s", &Settings::followCameraYaw},
	{UiId::FpbFallbackEye, L"[3] 眼位失效回退高度 【%.1f】", &Settings::fallbackEyeHeight},
	{UiId::FpbYawTrim, L"[4] 手动朝向补偿 【%.1f】度", &Settings::yawTrim},
	{UiId::FpbBindModel, L"[5] 绑定当前 XYZ/朝向到本 MOD", FpbMenuAction::BindModel},
	{UiId::FpbEraseModel, L"[6] 重置当前 MOD 独立校准", FpbMenuAction::EraseModel},
};
constexpr FpbMenuItem kFpbPosMenuItems[] = {
	{UiId::FpbForward, L"[1] 前后偏移 【%.1f】", &Settings::forward},
	{UiId::FpbRight, L"[2] 左右偏移 【%.1f】", &Settings::right},
	{UiId::FpbUp, L"[3] 高度偏移 【%.1f】", &Settings::up},
	{UiId::FpbStep, L"[4] 调节步长 【%.1f】", &Settings::step},
	{UiId::FpbResetPos, L"[5] 重置模型位置", FpbMenuAction::ResetPos},
};

const FpbMenuItem* FpbMenuItemAt(int page, int subpage, int digit) {
	if (page == kMenuPageFpb) return MenuRowAt(kFpbMenuItems, subpage, digit);
	if (page == kMenuPageFpbDynamic) return MenuRowAt(kFpbDynamicMenuItems, subpage, digit);
	if (page == kMenuPageFpbPos) return MenuRowAt(kFpbPosMenuItems, subpage, digit);
	return nullptr;
}

const wchar_t* ProfileNote(bool bind, ProfileResult result) {
	switch (result) {
	case ProfileResult::LoadBlocked:
		return UiText(UiId::FpbLoadBlocked, L"无法读取 skeeto/fpb/profiles.ini（被占用或内容有误），原文件未改动");
	case ProfileResult::SaveFailed:
		return UiText(UiId::FpbSaveFail, L"写入 skeeto/fpb/profiles.ini 失败，本次改动未保存");
	case ProfileResult::Applied:
		return bind ? UiText(UiId::FpbBindOk, L"已绑定到本 MOD，并写入 skeeto/fpb/profiles.ini")
			: UiText(UiId::FpbEraseOk, L"已从 skeeto/fpb/profiles.ini 清除本 MOD 校准");
	default:
		return bind ? UiText(UiId::FpbBindFail, L"未识别到本机 MOD，或校准槽已满")
			: UiText(UiId::FpbEraseFail, L"本 MOD 没有独立校准");
	}
}

} // namespace

int FpbMenuPageCount(int page) {
	if (page == kMenuPageFpb) return MenuRowPages(kFpbMenuItems);
	if (page == kMenuPageFpbDynamic) return MenuRowPages(kFpbDynamicMenuItems);
	if (page == kMenuPageFpbPos) return MenuRowPages(kFpbPosMenuItems);
	return 1;
}

bool FpbMenuKey(int digit) {
	if (g_menuPage != kMenuPageFpb && g_menuPage != kMenuPageFpbDynamic
		&& g_menuPage != kMenuPageFpbPos && g_menuPage != kMenuPageFpbDiag)
		return false;
	if (digit == 0) {
		if (g_menuPage == kMenuPageFpb) {
			MenuNavigate(kMenuPageSkeetoScript, 2);
		} else {
			MenuNavigate(kMenuPageFpb);
		}
		g_fpbMenuNote[0] = 0;
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (g_menuPage == kMenuPageFpbDiag) return false;
	const FpbMenuItem* item = FpbMenuItemAt(g_menuPage, g_menuSub, digit);
	if (!item) return false;
	if (const auto* flag = std::get_if<Flag>(&item->action)) {
		skeeto_fpb::ToggleOption(*flag);
	} else if (std::holds_alternative<Value>(item->action)) {
		return MenuSelectChoice(digit);
	} else {
		const auto action = std::get<FpbMenuAction>(item->action);
		switch (action) {
		case FpbMenuAction::OpenDynamic:
			MenuNavigate(kMenuPageFpbDynamic);
			g_fpbMenuNote[0] = 0;
			EngClientCmd("play buttons/button14");
			return true;
		case FpbMenuAction::OpenPos:
			MenuNavigate(kMenuPageFpbPos);
			EngClientCmd("play buttons/button14");
			return true;
		case FpbMenuAction::OpenDiag:
			MenuNavigate(kMenuPageFpbDiag);
			EngClientCmd("play buttons/button14");
			return true;
		case FpbMenuAction::BindModel:
		case FpbMenuAction::EraseModel: {
			const bool bind = action == FpbMenuAction::BindModel;
			const auto result = skeeto_fpb::EditCurrentProfile(bind ? ProfileEdit::Bind : ProfileEdit::Erase);
			wcsncpy_s(g_fpbMenuNote, _countof(g_fpbMenuNote), ProfileNote(bind, result), _TRUNCATE);
			break;
		}
		case FpbMenuAction::ResetPos:
			skeeto_fpb::ResetPosition();
			break;
		}
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool FpbMenuAdjust(int dir) {
	const auto* item = FpbMenuItemAt(g_menuPage, g_menuSub, MenuChoiceDigit());
	const auto* field = item ? std::get_if<Value>(&item->action) : nullptr;
	if (!field) return false;
	skeeto_fpb::AdjustOption(*field, dir);
	SaveSettings();
	return true;
}

void FpbMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFpb && g_menuPage != kMenuPageFpbDynamic && g_menuPage != kMenuPageFpbPos &&
	    g_menuPage != kMenuPageFpbDiag)
		return;
	const auto& settings = skeeto_fpb::currentSettings;
	wchar_t buf[192]{};
	const wchar_t* title = UiText(UiId::FpbTitle, L"更好的第一人称身体  v%s");
	if (g_menuPage == kMenuPageFpbDynamic)
		title = UiText(UiId::FpbDynTitle, L"第一人称身体 / 动态锚点  v%s");
	else if (g_menuPage == kMenuPageFpbPos)
		title = UiText(UiId::FpbPosTitle, L"第一人称身体 / 模型位置  v%s");
	else if (g_menuPage == kMenuPageFpbDiag)
		title = UiText(UiId::FpbDiagTitle, L"第一人称身体 / 运行诊断  v%s");
	swprintf_s(buf, 192, title, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, RGB(255, 220, 80),
	    UiText(UiId::FpbSourceCredit,
	        L"    原功能与源码来自 L4D2-Visual-Effects Lux's Survivor Legs Advanced；Skeeto仅负责整合。"),
	    MenuHintGap());
	if (g_menuPage == kMenuPageFpb)
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::FpbEntryHint, L"    本机第一人称身体：藏头/手臂，同帧相机动态锚点与 MOD 校准。默认关。"),
		    MenuHintGap());
	if (g_menuPage == kMenuPageFpbDynamic)
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::FpbProfilePathHint,
		        L"    按 MOD 的校准保存在 left4dead2/skeeto/fpb/profiles.ini，不写入 skeeto_setting.ini。"),
		    MenuHintGap());
	if (g_menuPage == kMenuPageFpbDiag) {
		const auto state = skeeto_fpb::ReadDiagnostics();
		wchar_t wstatus[160]{};
		MultiByteToWideChar(CP_UTF8, 0, state.status, -1, wstatus, 160);
		swprintf_s(buf, 192, L"    %s", wstatus[0] ? wstatus : L"-");
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::FpbDiagView, L"    视角：%hs  shoulder=%d  xy=%.0f  eyeZ=%.0f"),
		    state.mode, state.shoulder, state.horizontal, state.eyeZ);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::FpbDiagBody, L"    门控=%s  世界锚定=%s  动态=%s  跟随偏航=%s"),
		    MenuOnOff(state.gateOpen), MenuOnOff(state.worldBody), MenuOnOff(settings.dynamicAnchor),
		    MenuOnOff(settings.followCameraYaw));
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		wchar_t wmodel[96]{};
		if (state.model[0]) {
			const size_t n = std::strlen(state.model);
			const char* src = state.model;
			if (n > 54) src += n - 54;
			MultiByteToWideChar(CP_UTF8, 0, src, -1, wmodel, 96);
		} else {
			wcsncpy_s(wmodel, _countof(wmodel), UiText(UiId::FpbDiagNoModel, L"尚未识别本机MOD"), _TRUNCATE);
		}
		swprintf_s(buf, 192, UiText(UiId::FpbDiagModel, L"    本机 MOD：%s"), wmodel);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    state.hasProfile ? UiText(UiId::FpbDiagProfYes, L"    本 MOD 校准已保存")
		            : UiText(UiId::FpbDiagProfNo, L"    本 MOD 没有单独校准"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::FpbDiagCompat, L"    模型 MOD 与游戏版本的兼容性取决于实际环境"), MenuHintGap());
		ui.Footer();
		return;
	}
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const FpbMenuItem* item = FpbMenuItemAt(g_menuPage, g_menuSub, digit);
		if (!item) break;
		MenuRowStyle color = ui.cText;
		const auto* text = UiText(item->id, item->text);
		if (const auto* flag = std::get_if<Flag>(&item->action)) {
			const bool enabled = settings.*(*flag);
			swprintf_s(buf, 192, text, MenuOnOff(enabled));
			color = MenuToggleStyle(enabled);
		} else if (const auto* field = std::get_if<Value>(&item->action)) {
			swprintf_s(buf, 192, text, settings.*(*field));
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		} else {
			wcsncpy_s(buf, _countof(buf), text, _TRUNCATE);
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += lh;
	}
	if (g_menuPage == kMenuPageFpbDynamic && g_fpbMenuNote[0])
		y = SurfWrapDesign(y + 4, RGB(255, 220, 80), g_fpbMenuNote, MenuHintGap());
	ui.Footer();
}
