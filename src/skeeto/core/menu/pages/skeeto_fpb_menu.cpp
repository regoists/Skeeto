#include "menu/pages/skeeto_fpb_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "view/skeeto_fpb.h"
#include "view/skeeto_freecam_fpb.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/camera.generated.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

wchar_t g_fpbMenuNote[160]{};

const FpbMenuItem* FpbMenuItemAt(int page, int subpage, int digit) {
	const FpbMenuItem* table = nullptr;
	int n = 0;
	if (page == kMenuPageFpb) { table = kFpbMenuItems; n = (int)_countof(kFpbMenuItems); }
	else if (page == kMenuPageFpbDynamic) { table = kFpbDynamicMenuItems; n = (int)_countof(kFpbDynamicMenuItems); }
	else if (page == kMenuPageFpbPos) { table = kFpbPosMenuItems; n = (int)_countof(kFpbPosMenuItems); }
	else return nullptr;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return subpage >= 0 && digit >= 1 && digit <= kMenuItemsPerPage && index < n ? &table[index] : nullptr;
}

int FpbMenuPageCount(int page) {
	if (page == kMenuPageFpb) return MenuPageCountForItems((int)_countof(kFpbMenuItems));
	if (page == kMenuPageFpbDynamic) return MenuPageCountForItems((int)_countof(kFpbDynamicMenuItems));
	if (page == kMenuPageFpbPos) return MenuPageCountForItems((int)_countof(kFpbPosMenuItems));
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
	switch (item->action) {
	case FpbMenuAction::Toggle:
		g_fpb.enabled = !g_fpb.enabled;
		if (!g_fpb.enabled) FpbEndSession();
		break;
	case FpbMenuAction::HideHead:
		g_fpb.hideHead = !g_fpb.hideHead;
		break;
	case FpbMenuAction::HideArms:
		g_fpb.hideArms = !g_fpb.hideArms;
		break;
	case FpbMenuAction::TpCompat:
		g_fpb.thirdPersonCompat = !g_fpb.thirdPersonCompat;
		g_fpbViewLatch.Reset();
		break;
	case FpbMenuAction::HideLadder:
		g_fpb.hideOnLadder = !g_fpb.hideOnLadder;
		break;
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
	case FpbMenuAction::DynamicToggle:
		g_fpb.dynamicAnchor = !g_fpb.dynamicAnchor;
		FpbResetTrack();
		break;
	case FpbMenuAction::FollowYaw:
		g_fpb.followCameraYaw = !g_fpb.followCameraYaw;
		FpbResetTrack();
		break;
	case FpbMenuAction::FallbackEye:
	case FpbMenuAction::YawTrim:
		return MenuSelectChoice(digit);
	case FpbMenuAction::BindModel:
	case FpbMenuAction::EraseModel: {
		const bool bind = item->action == FpbMenuAction::BindModel;
		const wchar_t* note = nullptr;
		if (g_fpbStudio.modelName[0] && !FpbEnsureProfilesLoaded()) {
			note = UiText(UiId::FpbLoadBlocked, L"无法读取 skeeto/fpb/profiles.ini（被占用或内容有误），原文件未改动");
		} else {
			// Kept so a failed write leaves both the calibration and the live offsets as they were.
			const skeeto_fpb::ProfileStore oldProfiles = g_fpbProfiles;
			const skeeto_fpb::Settings oldSettings = g_fpb;
			const bool changed = g_fpbStudio.modelName[0] && (bind
				? skeeto_fpb::StoreForModel(g_fpbProfiles, g_fpb, g_fpbStudio.modelName, g_fpbStudio.checksum)
				: skeeto_fpb::EraseForModel(g_fpbProfiles, g_fpbStudio.modelName, g_fpbStudio.checksum));
			if (!changed) {
				note = bind ? UiText(UiId::FpbBindFail, L"未识别到本机 MOD，或校准槽已满")
					: UiText(UiId::FpbEraseFail, L"本 MOD 没有独立校准");
			} else if (!FpbSaveProfiles()) {
				g_fpbProfiles = oldProfiles;
				g_fpb = oldSettings;
				note = UiText(UiId::FpbSaveFail, L"写入 skeeto/fpb/profiles.ini 失败，本次改动未保存");
			} else {
				note = bind ? UiText(UiId::FpbBindOk, L"已绑定到本 MOD，并写入 skeeto/fpb/profiles.ini")
					: UiText(UiId::FpbEraseOk, L"已从 skeeto/fpb/profiles.ini 清除本 MOD 校准");
				FpbResetTrack();
			}
		}
		wcsncpy_s(g_fpbMenuNote, _countof(g_fpbMenuNote), note, _TRUNCATE);
		break;
	}
	case FpbMenuAction::Forward:
	case FpbMenuAction::Right:
	case FpbMenuAction::Up:
	case FpbMenuAction::Step:
		return MenuSelectChoice(digit);
	case FpbMenuAction::ResetPos:
		g_fpb.forward = g_fpb.right = g_fpb.up = 0.f;
		skeeto_fpb::Normalize(g_fpb);
		FpbResetTrack();
		break;
	default:
		return false;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool FpbMenuAdjust(int dir) {
	const auto* item = FpbMenuItemAt(g_menuPage, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	if (g_menuPage == kMenuPageFpbPos) {
		if (item->action == FpbMenuAction::Step) {
			static constexpr float steps[] = {0.5f, 1.f, 5.f};
			const int index = g_fpb.step == 0.5f ? 0 : g_fpb.step == 1.f ? 1 : 2;
			g_fpb.step = steps[MenuCycleWrap(index, 0, 2, dir)];
			SaveSettings();
			return true;
		}
		float* slot = item->action == FpbMenuAction::Right ? &g_fpb.right : (item->action == FpbMenuAction::Up ? &g_fpb.up : &g_fpb.forward);
		*slot = skeeto_fpb::ClampAxis(*slot + dir * g_fpb.step);
		skeeto_fpb::Normalize(g_fpb);
		FpbResetTrack();
		SaveSettings();
		return true;
	}
	if (g_menuPage == kMenuPageFpbDynamic) {
		if (item->action == FpbMenuAction::YawTrim)
			g_fpb.yawTrim = skeeto_fpb::ClampRange(g_fpb.yawTrim + dir * 5.f, -40.f, 40.f, 0.f);
		else
			g_fpb.fallbackEyeHeight = skeeto_fpb::ClampRange(g_fpb.fallbackEyeHeight + dir * 1.f, -8.f, 24.f, 5.f);
		skeeto_fpb::Normalize(g_fpb);
		FpbResetTrack();
		SaveSettings();
		return true;
	}
	return false;
}

void FpbMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFpb && g_menuPage != kMenuPageFpbDynamic && g_menuPage != kMenuPageFpbPos &&
	    g_menuPage != kMenuPageFpbDiag)
		return;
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
		wchar_t wstatus[160]{};
		MultiByteToWideChar(CP_UTF8, 0, g_fpbStatus, -1, wstatus, 160);
		swprintf_s(buf, 192, L"    %s", wstatus[0] ? wstatus : L"-");
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::FpbDiagView, L"    视角：%hs  shoulder=%d  xy=%.0f  eyeZ=%.0f"),
		    skeeto_fpb::viewcompat::Label(g_fpbViewMode), g_fpbShoulderCached, g_fpbViewHoriz, g_fpbViewEyeZ);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::FpbDiagBody, L"    门控=%s  世界锚定=%s  动态=%s  跟随偏航=%s"),
		    MenuOnOff(g_fpbGateOpen), MenuOnOff(g_fpbWorldBody), MenuOnOff(g_fpb.dynamicAnchor),
		    MenuOnOff(g_fpb.followCameraYaw));
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		wchar_t wmodel[96]{};
		if (g_fpbStudio.modelName[0]) {
			const size_t n = std::strlen(g_fpbStudio.modelName);
			const char* src = g_fpbStudio.modelName;
			if (n > 54) src += n - 54;
			MultiByteToWideChar(CP_UTF8, 0, src, -1, wmodel, 96);
		} else {
			wcsncpy_s(wmodel, _countof(wmodel), UiText(UiId::FpbDiagNoModel, L"尚未识别本机MOD"), _TRUNCATE);
		}
		const bool hasProf = g_fpbStudio.modelName[0] &&
		                     skeeto_fpb::FindProfile(g_fpbProfiles, g_fpbStudio.modelName, g_fpbStudio.checksum);
		swprintf_s(buf, 192, UiText(UiId::FpbDiagModel, L"    本机 MOD：%s"), wmodel);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    hasProf ? UiText(UiId::FpbDiagProfYes, L"    本 MOD 校准已保存")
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
		buf[0] = 0;
		switch (item->action) {
		case FpbMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.enabled));
			color = MenuToggleStyle(g_fpb.enabled);
			break;
		case FpbMenuAction::HideHead:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.hideHead));
			color = MenuToggleStyle(g_fpb.hideHead);
			break;
		case FpbMenuAction::HideArms:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.hideArms));
			color = MenuToggleStyle(g_fpb.hideArms);
			break;
		case FpbMenuAction::TpCompat:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.thirdPersonCompat));
			color = MenuToggleStyle(g_fpb.thirdPersonCompat);
			break;
		case FpbMenuAction::HideLadder:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.hideOnLadder));
			color = MenuToggleStyle(g_fpb.hideOnLadder);
			break;
		case FpbMenuAction::OpenDynamic:
		case FpbMenuAction::OpenPos:
		case FpbMenuAction::OpenDiag:
			wcsncpy_s(buf, _countof(buf), UiText(item->id, item->text), _TRUNCATE);
			break;
		case FpbMenuAction::DynamicToggle:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.dynamicAnchor));
			color = MenuToggleStyle(g_fpb.dynamicAnchor);
			break;
		case FpbMenuAction::FollowYaw:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_fpb.followCameraYaw));
			color = MenuToggleStyle(g_fpb.followCameraYaw);
			break;
		case FpbMenuAction::FallbackEye:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_fpb.fallbackEyeHeight);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FpbMenuAction::YawTrim:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_fpb.yawTrim);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FpbMenuAction::BindModel:
		case FpbMenuAction::EraseModel:
			wcsncpy_s(buf, _countof(buf), UiText(item->id, item->text), _TRUNCATE);
			break;
		case FpbMenuAction::Forward:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_fpb.forward);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FpbMenuAction::Right:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_fpb.right);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FpbMenuAction::Up:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_fpb.up);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FpbMenuAction::Step:
			swprintf_s(buf, 192, UiText(item->id, item->text), g_fpb.step);
			color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FpbMenuAction::ResetPos:
			wcsncpy_s(buf, _countof(buf), UiText(item->id, item->text), _TRUNCATE);
			break;
		default:
			color = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += lh;
	}
	if (g_menuPage == kMenuPageFpbDynamic && g_fpbMenuNote[0])
		y = SurfWrapDesign(y + 4, RGB(255, 220, 80), g_fpbMenuNote, MenuHintGap());
	ui.Footer();
}
