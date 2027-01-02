#pragma once
#include "shared/ui_ids/camera.generated.h"

enum class FpbMenuAction : unsigned char {
	Toggle, HideHead, HideArms, TpCompat, HideLadder, OpenDynamic, OpenPos, OpenDiag,
	DynamicToggle, FollowYaw, FallbackEye, YawTrim, BindModel, EraseModel,
	Forward, Right, Up, Step, ResetPos
};
struct FpbMenuItem { UiToken id; const wchar_t* text; FpbMenuAction action; };

extern wchar_t g_fpbMenuNote[160];

inline constexpr FpbMenuItem kFpbMenuItems[] = {
	{UiId::FpbToggle, L"[1] 更好的第一人称身体 %s", FpbMenuAction::Toggle},
	{UiId::FpbHideHead, L"[2] 隐藏头部骨骼 %s", FpbMenuAction::HideHead},
	{UiId::FpbHideArms, L"[3] 隐藏手臂骨骼 %s", FpbMenuAction::HideArms},
	{UiId::FpbTpCompat, L"[4] 第三人称视角兼容 %s", FpbMenuAction::TpCompat},
	{UiId::FpbHideLadder, L"[5] 爬梯时隐藏第一人称身体 %s", FpbMenuAction::HideLadder},
	{UiId::FpbOpenDynamic, L"[6] 动态身体定位 / 校准 【进入设置】", FpbMenuAction::OpenDynamic},
	{UiId::FpbOpenPos, L"[7] 模型位置 / 前后/左右/高度 【进入设置】", FpbMenuAction::OpenPos},
	{UiId::FpbOpenDiag, L"[8] 运行状态与诊断 【进入设置】", FpbMenuAction::OpenDiag},
};
inline constexpr FpbMenuItem kFpbDynamicMenuItems[] = {
	{UiId::FpbDynamic, L"[1] 动态身体定位 %s", FpbMenuAction::DynamicToggle},
	{UiId::FpbFollowYaw, L"[2] 胸肩朝向跟随视角 %s", FpbMenuAction::FollowYaw},
	{UiId::FpbFallbackEye, L"[3] 眼位失效回退高度 【%.1f】", FpbMenuAction::FallbackEye},
	{UiId::FpbYawTrim, L"[4] 手动朝向补偿 【%.1f】度", FpbMenuAction::YawTrim},
	{UiId::FpbBindModel, L"[5] 绑定当前 XYZ/朝向到本 MOD", FpbMenuAction::BindModel},
	{UiId::FpbEraseModel, L"[6] 重置当前 MOD 独立校准", FpbMenuAction::EraseModel},
};
inline constexpr FpbMenuItem kFpbPosMenuItems[] = {
	{UiId::FpbForward, L"[1] 前后偏移 【%.1f】", FpbMenuAction::Forward},
	{UiId::FpbRight, L"[2] 左右偏移 【%.1f】", FpbMenuAction::Right},
	{UiId::FpbUp, L"[3] 高度偏移 【%.1f】", FpbMenuAction::Up},
	{UiId::FpbStep, L"[4] 调节步长 【%.1f】", FpbMenuAction::Step},
	{UiId::FpbResetPos, L"[5] 重置模型位置", FpbMenuAction::ResetPos},
};

const FpbMenuItem* FpbMenuItemAt(int page, int subpage, int digit);

int FpbMenuPageCount(int page);
bool FpbMenuKey(int digit);
bool FpbMenuAdjust(int dir);

struct MenuPagePaint;
void FpbMenuPaint(MenuPagePaint& ui);