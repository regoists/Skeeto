#include "menu/pages/skeeto_viewmodel_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "view/skeeto_viewmodel_runtime.h"
#include "settings/skeeto_viewmodel_settings.h"
#include "shared/ui_ids/camera.generated.h"

enum class ViewModelMenuAction {
	Enabled, Mirror, MirrorModel, Axis, MoveStep, AngleStep, Slot, ResetPosition, ResetRotation, ResetAll, Reload
};

struct ViewModelMenuItem {
	UiToken label;
	const wchar_t* fallback;
	ViewModelMenuAction action;
	ViewModelAxis axis;
};

static bool g_vmEditSlot = false;

static constexpr ViewModelMenuItem kViewModelMenuItems[] = {
	{UiId::ViewModelEnabled, L"持枪视角调整", ViewModelMenuAction::Enabled},
	{UiId::ViewModelMirror, L"全局镜像反转", ViewModelMenuAction::Mirror},
	{UiId::ViewModelMirrorModel, L"当前模型镜像反转", ViewModelMenuAction::MirrorModel},
	{UiId::ViewModelPosX, L"左右位置 X", ViewModelMenuAction::Axis, ViewModelAxis::PosX},
	{UiId::ViewModelPosY, L"前后位置 Y", ViewModelMenuAction::Axis, ViewModelAxis::PosY},
	{UiId::ViewModelPosZ, L"上下位置 Z", ViewModelMenuAction::Axis, ViewModelAxis::PosZ},
	{UiId::ViewModelPitch, L"上下俯仰 Pitch", ViewModelMenuAction::Axis, ViewModelAxis::Pitch},
	{UiId::ViewModelYaw, L"左右偏转 Yaw", ViewModelMenuAction::Axis, ViewModelAxis::Yaw},
	{UiId::ViewModelRoll, L"侧向倾斜 Roll", ViewModelMenuAction::Axis, ViewModelAxis::Roll},
	{UiId::ViewModelMoveStep, L"移动步长", ViewModelMenuAction::MoveStep},
	{UiId::ViewModelAngleStep, L"旋转步长", ViewModelMenuAction::AngleStep},
	{UiId::ViewModelPivotX, L"旋转原点左右 X", ViewModelMenuAction::Axis, ViewModelAxis::PivotX},
	{UiId::ViewModelPivotY, L"旋转原点前后 Y", ViewModelMenuAction::Axis, ViewModelAxis::PivotY},
	{UiId::ViewModelPivotZ, L"旋转原点上下 Z", ViewModelMenuAction::Axis, ViewModelAxis::PivotZ},
	{UiId::ViewModelScale, L"模型缩放", ViewModelMenuAction::Axis, ViewModelAxis::Scale},
	{UiId::ViewModelSlot, L"编辑模型", ViewModelMenuAction::Slot},
	{UiId::ViewModelResetPosition, L"归零当前位置", ViewModelMenuAction::ResetPosition},
	{UiId::ViewModelResetRotation, L"归零当前旋转", ViewModelMenuAction::ResetRotation},
	{UiId::ViewModelResetAll, L"归零当前模型全部调整", ViewModelMenuAction::ResetAll},
	{UiId::ViewModelReload, L"重新读取已保存配置", ViewModelMenuAction::Reload},
};

int ViewModelMenuPageCount() { return MenuRowPages(kViewModelMenuItems); }

static const ViewModelMenuItem* ViewModelMenuItemAt(int sub, int digit) {
	if (sub >= ViewModelMenuPageCount()) return nullptr;
	return MenuRowAt(kViewModelMenuItems, sub, digit);
}

static const wchar_t* ViewModelStatusText(ViewModelStatus status) {
	switch (status) {
	case ViewModelStatus::MirrorError: return UiText(UiId::ViewModelMirrorError, L"镜像接口不匹配，已停止镜像。位置与角度调整仍可使用。");
	case ViewModelStatus::MirrorConflict: return UiText(UiId::ViewModelMirrorConflict, L"逐模型镜像状态不一致，且共用或无法确认武器脚本句柄；为保持剔除与骨骼方向一致，已暂停这对模型的镜像。");
	case ViewModelStatus::Initial: return UiText(UiId::VmStatusInitial, L"打开菜单或启用功能时读取模型配置。");
	case ViewModelStatus::Loading: return UiText(UiId::VmStatusLoading, L"正在读取模型配置...");
	case ViewModelStatus::Ready: return UiText(UiId::VmStatusReady, L"按模型自动保存；与 L4N 的位置调整叠加。");
	case ViewModelStatus::Saving: return UiText(UiId::VmStatusSaving, L"正在保存模型配置...");
	case ViewModelStatus::Saved: return UiText(UiId::VmStatusSaved, L"模型配置已保存。");
	case ViewModelStatus::Edited: return UiText(UiId::VmStatusEdited, L"已调整，稍后自动保存。");
	case ViewModelStatus::LoadError: return UiText(UiId::VmStatusLoadError, L"配置读取失败，保留原文件。修正后在最后一页重新读取。");
	case ViewModelStatus::SaveError: return UiText(UiId::VmStatusSaveError, L"自动保存失败，原文件保留。排除占用后再次调整重试。");
	case ViewModelStatus::HookError: return UiText(UiId::VmStatusHookError, L"当前游戏接口不匹配，调整未启用。");
	case ViewModelStatus::Capacity: return UiText(UiId::VmStatusCapacity, L"已达到 256 个模型配置上限。");
	case ViewModelStatus::Busy: return UiText(UiId::VmStatusBusy, L"正在自动保存当前调整，请稍后重新读取。");
	default: return L"";
	}
}

void ViewModelMenuAdjust(int direction) {
	const auto* selected = ViewModelMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!selected) return;
	const auto action = selected->action;
	const bool fine = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
	if (action == ViewModelMenuAction::MoveStep || action == ViewModelMenuAction::AngleStep)
		ViewModelAdjustStep(action == ViewModelMenuAction::AngleStep, direction, fine);
	else if (action == ViewModelMenuAction::Axis)
		ViewModelAdjustPose(g_vmEditSlot, selected->axis, direction, fine);
}

void ViewModelMenuKey(int digit) {
	if (digit == 0) { ViewModelRequestSave(); MenuNavigate(kMenuPageRoot); return; }
	const auto* item = ViewModelMenuItemAt(g_menuSub, digit);
	if (!item) return;
	switch (item->action) {
	case ViewModelMenuAction::Enabled:
		ViewModelToggleEnabled(); break;
	case ViewModelMenuAction::Mirror:
		ViewModelMirrorSetGlobal(2); break;
	case ViewModelMenuAction::MirrorModel:
		ViewModelToggleModelMirror(g_vmEditSlot); break;
	case ViewModelMenuAction::Slot:
		g_vmEditSlot = !g_vmEditSlot; break;
	case ViewModelMenuAction::ResetPosition:
		ViewModelResetPose(g_vmEditSlot, ViewModelReset::Position); break;
	case ViewModelMenuAction::ResetRotation:
		ViewModelResetPose(g_vmEditSlot, ViewModelReset::Rotation); break;
	case ViewModelMenuAction::ResetAll:
		ViewModelResetPose(g_vmEditSlot, ViewModelReset::All); break;
	case ViewModelMenuAction::Reload:
		ViewModelRequestReload(); break;
	default:
		MenuSelectChoice(digit);
		return;
	}
	EngClientCmd("play buttons/button14");
}

// Held edits use time, not a wait loop tied to FPS. At most one adjustment per
// Paint, 12.5 repeats/s; leaving this page or releasing keys clears the repeat.
void ViewModelHeldEditPump() {
	static int previous = 0; static DWORD at = 0;
	if (g_menuPage != kMenuPageViewModel) { previous = 0; return; }
	const bool minus = (GetAsyncKeyState(VK_OEM_MINUS) & 0x8000) || (GetAsyncKeyState(VK_SUBTRACT) & 0x8000);
	const bool plus = (GetAsyncKeyState(VK_OEM_PLUS) & 0x8000) || (GetAsyncKeyState(VK_ADD) & 0x8000);
	const int direction = int(plus) - int(minus); const DWORD now = GetTickCount();
	if (direction && (direction != previous || now - at >= 80u)) {
		ViewModelMenuAdjust(direction); at = now;
	}
	previous = direction;
}

void ViewModelMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageViewModel) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::ViewModelTitle, L"更强大的持枪视角调节 (%d/%d)"),
		g_menuSub + 1, ViewModelMenuPageCount());
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = SurfWrapDesign(48, RGB(255, 220, 80), UiText(UiId::ViewModelCompatibility,
		L"与L4N的位置调节不冲突，二者同时使用时，会叠加效果，配置会自动保存在 left4dead2/skeeto/viewmodel/profiles.ini。"), MenuHintGap());
	const int lh = MenuDesignLineH();
	ui.Line(y, ui.cMuted, UiText(UiId::ViewModelCurrentModel, L"当前编辑模型："));
	y += lh;
	const auto preview = ViewModelInspect(g_vmEditSlot);
	y = SurfWrapDesign(y, ui.cMuted, preview.label[0] ? preview.label : UiText(UiId::VmNoModel, L"进入游戏并拿起需要调整的武器或物品。"), MenuHintGap());
	swprintf_s(buf, 192, UiText(UiId::ViewModelMirrorModeFormat, L"镜像控制方式：%s"),
		UiText(g_viewModelSettings.mirrorPerModel ? UiId::ViewModelMirrorModePerModel : UiId::ViewModelMirrorModeGlobal,
			g_viewModelSettings.mirrorPerModel ? L"逐模型" : L"全局"));
	y = SurfWrapDesign(y, ui.cMuted, buf, MenuHintGap());
	const auto* pose = preview.pose;
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const ViewModelMenuItem* item = ViewModelMenuItemAt(g_menuSub, digit);
		if (!item) break;
		const wchar_t* label = UiText(item->label, item->fallback);
		MenuRowStyle rowColor = ui.cText;
		bool numeric = true;
		float value = 0;
		switch (item->action) {
		case ViewModelMenuAction::Enabled:
			swprintf_s(buf, 192, UiText(UiId::ViewModelToggleFormat, L"[%d] %s %s"), digit, label, MenuOnOff(g_viewModelSettings.enabled));
			rowColor = MenuToggleStyle(g_viewModelSettings.enabled);
			numeric = false;
			break;
		case ViewModelMenuAction::Axis: value = preview.Value(item->axis); break;
		case ViewModelMenuAction::MoveStep: value = g_viewModelSettings.moveStep; break;
		case ViewModelMenuAction::AngleStep: value = g_viewModelSettings.angleStep; break;
		case ViewModelMenuAction::Mirror: {
			const bool enabled = g_viewModelSettings.GlobalMirrorActive();
			swprintf_s(buf, 192, UiText(UiId::ViewModelToggleFormat, L"[%d] %s %s"), digit, label, MenuOnOff(enabled));
			rowColor = MenuToggleStyle(enabled);
			numeric = false;
			break;
		}
		case ViewModelMenuAction::MirrorModel:
			swprintf_s(buf, 192, UiText(UiId::ViewModelToggleFormat, L"[%d] %s %s"), digit, label,
				pose ? MenuOnOff(pose->mirror) : L"--");
			rowColor = pose ? MenuToggleStyle(pose->mirror) : ui.cMuted;
			numeric = false;
			break;
		case ViewModelMenuAction::Slot:
			swprintf_s(buf, 192, UiText(UiId::ViewModelSlotFormat, L"[%d] %s %s"), digit, label,
				!g_vmEditSlot ? UiText(UiId::ViewModelMainHand, L"手持模型") : UiText(UiId::ViewModelHelpingHand, L"辅助模型"));
			numeric = false;
			break;
		default:
			swprintf_s(buf, 192, UiText(UiId::ViewModelActionFormat, L"[%d] %s"), digit, label);
			numeric = false;
			break;
		}
		if (numeric) {
			swprintf_s(buf, 192, UiText(UiId::ViewModelAxisFormat, L"[%d] %s %.4f"), digit, label, value);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			const bool step = item->action == ViewModelMenuAction::MoveStep || item->action == ViewModelMenuAction::AngleStep;
			if (!pose && !step) rowColor = ui.cMuted;
		}
		ui.Line(y, rowColor, buf);
		y += lh;
	}
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::ViewModelEditHint,
		L"按数字选中或取消，-/+ 调整，按住连续调整；Shift 精细调整。X 左右，Y 前后，Z 上下。模型缩放为整个第一人称手和枪，1.0 为原大小。"), MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::ViewModelSaveHint,
		L"调整实时预览并自动保存，无需手动保存。各模型分别设置，关闭恢复原版或 L4N 的持枪位置。步长用 - / + 双向切换档位，Shift 微调。缩放不改变第三人称或别人看到的样子。"), MenuHintGap());
	const wchar_t* status = ViewModelStatusText(preview.status);
	if (status && status[0]) y = SurfWrapDesign(y, ui.cMuted, status, MenuHintGap());
	ui.Footer();
	ui.PageNav(ViewModelMenuPageCount());
}
