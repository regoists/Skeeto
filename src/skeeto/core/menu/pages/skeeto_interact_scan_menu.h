#pragma once

#include <cstdlib>
#include "menu/shell/skeeto_menu_page.h"
#include "shared/skeeto_client_perf_types.h"
#include "shared/ui_ids/scan.generated.h"

#include "settings/skeeto_scan_outline_settings.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "clientux/scan/skeeto_alarm_car_glow.h"
enum class CampaignOutlineMenuAction { Car, Witch, TankBody, CarColor, WitchColor, TankBodyColor, Range };
struct CampaignOutlineMenuItem { UiToken id; const wchar_t* text; CampaignOutlineMenuAction action; };
inline constexpr CampaignOutlineMenuItem kCampaignOutlineMenuItems[] = {
	{UiId::CampaignOutlineCar, L"[1] Tank 可交互铁描边 %s", CampaignOutlineMenuAction::Car},
	{UiId::CampaignOutlineWitch, L"[2] Witch 常驻描边 %s", CampaignOutlineMenuAction::Witch},
	{UiId::CampaignOutlineTankBody, L"[3] Tank 本体常驻描边 %s", CampaignOutlineMenuAction::TankBody},
	{UiId::CampaignOutlineCarColor, L"[4] 可交互铁颜色 【%s】", CampaignOutlineMenuAction::CarColor},
	{UiId::CampaignOutlineWitchColor, L"[5] Witch 颜色 【%s】", CampaignOutlineMenuAction::WitchColor},
	{UiId::CampaignOutlineTankBodyColor, L"[6] Tank 本体颜色 【%s】", CampaignOutlineMenuAction::TankBodyColor},
	{UiId::CampaignOutlineRange, L"[7] 显示距离 【%d 游戏单位】", CampaignOutlineMenuAction::Range},
};

enum class InteractScanMenuAction : unsigned char { Toggle, AdjustRadius, AdjustHold, CycleColor, OpenFilter };
struct InteractScanMenuItem { UiToken id; const wchar_t* text; InteractScanMenuAction action; };
static constexpr InteractScanMenuItem kInteractScanMenuItems[] = {
	{UiId::InteractScanToggle, L"[1] 可交互物品扫描 %s", InteractScanMenuAction::Toggle},
	{UiId::InteractScanRadius, L"[2] 扫描半径 【%d】", InteractScanMenuAction::AdjustRadius},
	{UiId::InteractScanHold, L"[3] 描边持续 【%d 秒】", InteractScanMenuAction::AdjustHold},
	{UiId::InteractScanColor, L"[4] 描边颜色 【%s】", InteractScanMenuAction::CycleColor},
	{UiId::InteractScanFilterEntry, L"[5] 类别筛选 【进入设置】", InteractScanMenuAction::OpenFilter},
};
static constexpr bool InteractScanAdjustable(InteractScanMenuAction action) {
	return action == InteractScanMenuAction::AdjustRadius || action == InteractScanMenuAction::AdjustHold;
}
static const InteractScanMenuItem* InteractScanMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kInteractScanMenuItems, subpage, digit);
}
enum class InteractScanFilterMenuAction : unsigned char { Toggle };
struct InteractScanFilterMenuItem { UiToken id; const wchar_t* text; InteractScanFilterMenuAction action; unsigned bit; };
static constexpr InteractScanFilterMenuItem kInteractScanFilterMenuItems[] = {
	{UiId::InteractScanFilterButton, L"[1] 按钮 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatButton},
	{UiId::InteractScanFilterDoor, L"[2] 门 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatDoor},
	{UiId::InteractScanFilterScript, L"[3] 脚本机关 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatScript},
	{UiId::InteractScanFilterCabinet, L"[4] 医疗柜 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatCabinet},
	{UiId::InteractScanFilterFinale, L"[5] 终点装置 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatFinale},
	{UiId::InteractScanFilterMounted, L"[6] 机枪 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatMounted},
	{UiId::InteractScanFilterCarry, L"[7] 关卡搬运物 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatCarry},
	{UiId::InteractScanFilterUsePoint, L"[8] 道具使用点 %s", InteractScanFilterMenuAction::Toggle, kInteractScanCatUsePoint},
};
static constexpr int InteractScanFilterMenuCount() { return (int)_countof(kInteractScanFilterMenuItems); }
static_assert(InteractScanFilterMenuCount() == kInteractScanCatCount, "interact scan filter covers every category");
static const InteractScanFilterMenuItem* InteractScanFilterMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kInteractScanFilterMenuItems, subpage, digit);
}

enum class ViewRollMenuAction : unsigned char { Toggle, SelectAngle, SelectSpeed };
struct ViewRollMenuItem { UiToken id; const wchar_t* text; ViewRollMenuAction action; };
static constexpr ViewRollMenuItem kViewRollMenuItems[] = {
	{UiId::ViewRollSetupToggle, L"[1] 视角倾斜 %s", ViewRollMenuAction::Toggle},
	{UiId::ViewRollSetupAngle, L"[2] %s倾斜角度 【%d 度】", ViewRollMenuAction::SelectAngle},
	{UiId::ViewRollSetupSpeed, L"[3] %s侧移阈值 【%d】", ViewRollMenuAction::SelectSpeed},
};
static const ViewRollMenuItem* ViewRollMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kViewRollMenuItems, subpage, digit);
}

enum class DissolveMenuAction : unsigned char { ToggleSi, ToggleCi, CycleType, AdjustMs, ToggleRagClean };
struct DissolveMenuItem { UiToken id; const wchar_t* text; DissolveMenuAction action; };
static constexpr DissolveMenuItem kDissolveMenuItems[] = {
	{UiId::DissolveSetupToggleSi, L"[1] 特感 / Tank 粒子消散 %s", DissolveMenuAction::ToggleSi},
	{UiId::DissolveSetupToggleCi, L"[2] 普感 / Witch 粒子消散 %s", DissolveMenuAction::ToggleCi},
	{UiId::DissolveSetupType, L"[3] 消散类型 【%s】", DissolveMenuAction::CycleType},
	{UiId::DissolveSetupMs, L"[4] 消散时长 【%d ms】", DissolveMenuAction::AdjustMs},
	{UiId::DissolveSetupRagClean, L"[5] 粒子消散兼容型清理布偶 %s", DissolveMenuAction::ToggleRagClean},
};
static const DissolveMenuItem* DissolveMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kDissolveMenuItems, subpage, digit);
}

enum class AcidOutlineMenuAction : unsigned char { Toggle, CycleRadius, CycleWidth, CycleColor };
struct AcidOutlineMenuItem { UiToken id; const wchar_t* text; AcidOutlineMenuAction action; };
static constexpr AcidOutlineMenuItem kAcidOutlineMenuItems[] = {
	{UiId::AcidOutlineSetupToggle, L"[1] 口水酸液范围估算轮廓 %s", AcidOutlineMenuAction::Toggle},
	{UiId::AcidOutlineSetupRadius, L"[2] 轮廓半径 【%d】", AcidOutlineMenuAction::CycleRadius},
	{UiId::AcidOutlineSetupWidth, L"[3] 轮廓线宽 【%d px】", AcidOutlineMenuAction::CycleWidth},
	{UiId::AcidOutlineColorOption, L"[4] 轮廓颜色 【%s】", AcidOutlineMenuAction::CycleColor},
};
static const AcidOutlineMenuItem* AcidOutlineMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kAcidOutlineMenuItems, subpage, digit);
}

enum class AlarmCarGlowMenuAction : unsigned char { Toggle, CycleRange, CycleColor };
struct AlarmCarGlowMenuItem { UiToken id; const wchar_t* text; AlarmCarGlowMenuAction action; };
static constexpr AlarmCarGlowMenuItem kAlarmCarGlowMenuItems[] = {
	{UiId::AlarmCarGlowToggle, L"[1] 警报车武装描边 %s", AlarmCarGlowMenuAction::Toggle},
	{UiId::AlarmCarGlowRange, L"[2] 描边距离 【%d 游戏单位】", AlarmCarGlowMenuAction::CycleRange},
	{UiId::AlarmCarGlowColor, L"[3] 描边颜色 【%s】", AlarmCarGlowMenuAction::CycleColor},
};
static constexpr int AlarmCarGlowMenuCount() { return (int)_countof(kAlarmCarGlowMenuItems); }
static const AlarmCarGlowMenuItem* AlarmCarGlowMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kAlarmCarGlowMenuItems, subpage, digit);
}
static void MenuCycleAlarmCarGlowRange(int dir) {
	const int n = (int)_countof(kAlarmCarGlowRanges);
	int idx = 0;
	const int cur = AlarmCarGlowNormRange(g_optAlarmCarGlowRange);
	for (int i = 0; i < n; ++i) if (kAlarmCarGlowRanges[i] == cur) { idx = i; break; }
	idx = (idx + (dir >= 0 ? 1 : n - 1)) % n;
	g_optAlarmCarGlowRange = kAlarmCarGlowRanges[idx];
}
static void MenuCycleAlarmCarGlowColor(int dir) {
	g_optAlarmCarGlowColor = (AcidOutlineNormColor(g_optAlarmCarGlowColor) + dir + kAcidOutlineColorCount) % kAcidOutlineColorCount;
}

enum class ClientPerfMenuAction : unsigned char {
	ToggleParticles, ToggleBones, ToggleRender, ToggleSound, ToggleListenNet
};
struct ClientPerfMenuItem { UiToken id; const wchar_t* text; ClientPerfMenuAction action; };
static constexpr ClientPerfMenuItem kClientPerfMenuItems[] = {
	{UiId::ClientPerfParticles, L"[1] 粒子 / 特效降负载 %s", ClientPerfMenuAction::ToggleParticles},
	{UiId::ClientPerfBones, L"[2] 骨骼 / 物理 / 动画降负载 %s", ClientPerfMenuAction::ToggleBones},
	{UiId::ClientPerfRender, L"[3] 渲染降负载 %s", ClientPerfMenuAction::ToggleRender},
	{UiId::ClientPerfSound, L"[4] 声音优化 %s", ClientPerfMenuAction::ToggleSound},
	{UiId::ClientPerfListenNet, L"[5] 本地服网络插值与服端优化 %s", ClientPerfMenuAction::ToggleListenNet},
};
static constexpr int ClientPerfMenuCount() { return (int)_countof(kClientPerfMenuItems); }
static_assert(ClientPerfMenuCount() == kClientPerfGroupCount && ClientPerfMenuCount() <= kMenuItemsPerPage,
	"client perf menu must match group count");
static const ClientPerfMenuItem* ClientPerfMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kClientPerfMenuItems, subpage, digit);
}
static int ClientPerfGroupFromAction(ClientPerfMenuAction action) {
	switch (action) {
	case ClientPerfMenuAction::ToggleParticles: return 0;
	case ClientPerfMenuAction::ToggleBones: return 1;
	case ClientPerfMenuAction::ToggleRender: return 2;
	case ClientPerfMenuAction::ToggleSound: return 3;
	case ClientPerfMenuAction::ToggleListenNet: return 4;
	}
	return 0;
}

enum class FreeCamMenuAction : unsigned char {
	Toggle, HideVm, Speed, Flip,
};
struct FreeCamMenuItem { UiToken id; const wchar_t* text; FreeCamMenuAction action; };
static constexpr FreeCamMenuItem kFreeCamMenuItems[] = {
	{UiId::FreeCamToggle, L"[1] 自由镜头 %s", FreeCamMenuAction::Toggle},
	{UiId::FreeCamHideVm, L"[2] 隐藏第一人称武器 %s", FreeCamMenuAction::HideVm},
	{UiId::FreeCamSpeed, L"[3] 飞行速度 【%d】  - / + 调节", FreeCamMenuAction::Speed},
	{UiId::FreeCamFlip, L"[4] 立即切换自由镜头", FreeCamMenuAction::Flip},
};
static const FreeCamMenuItem* FreeCamMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kFreeCamMenuItems, subpage, digit);
}

enum class SupplyScanHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct SupplyScanHudMenuItem { SupplyScanHudMenuAction action; };
static constexpr SupplyScanHudMenuItem kSupplyScanHudMenuItems[] = {
	{SupplyScanHudMenuAction::Toggle}, {SupplyScanHudMenuAction::AdjustScale},
	{SupplyScanHudMenuAction::ResetPosition},
};

enum class RouteProgressHudMenuAction : unsigned char { Toggle, ResetPosition, Diagnostic, CycleMode, ToggleSound };
struct RouteProgressHudMenuItem { RouteProgressHudMenuAction action; };
static constexpr RouteProgressHudMenuItem kRouteProgressHudMenuItems[] = {
	{RouteProgressHudMenuAction::Toggle},
	{RouteProgressHudMenuAction::CycleMode},
	{RouteProgressHudMenuAction::ToggleSound},
	{RouteProgressHudMenuAction::ResetPosition},
	{RouteProgressHudMenuAction::Diagnostic},
};

enum class KillStreakHudMenuAction : unsigned char {
	Toggle, CycleWindow, ToggleSound, CycleSoundFile, AdjustScale, ResetPosition, CycleStyle
};
struct KillStreakHudMenuItem { KillStreakHudMenuAction action; };
static constexpr KillStreakHudMenuItem kKillStreakHudMenuItems[] = {
	{KillStreakHudMenuAction::Toggle},
	{KillStreakHudMenuAction::CycleWindow},
	{KillStreakHudMenuAction::ToggleSound},
	{KillStreakHudMenuAction::CycleSoundFile},
	{KillStreakHudMenuAction::CycleStyle},
	{KillStreakHudMenuAction::AdjustScale},
	{KillStreakHudMenuAction::ResetPosition},
};

enum class HideVanillaHudMenuAction : unsigned char {
	ToggleTeam, ToggleWep, TogglePickup, ToggleProgress, ToggleTips, ToggleAllCore,
};
struct HideVanillaHudMenuItem { HideVanillaHudMenuAction action; };
static constexpr HideVanillaHudMenuItem kHideVanillaHudMenuItems[] = {
	{HideVanillaHudMenuAction::ToggleTeam}, {HideVanillaHudMenuAction::ToggleWep},
	{HideVanillaHudMenuAction::TogglePickup}, {HideVanillaHudMenuAction::ToggleProgress},
	{HideVanillaHudMenuAction::ToggleTips}, {HideVanillaHudMenuAction::ToggleAllCore},
};

enum class EmsHudMenuAction : unsigned char { ToggleHideScript };
struct EmsHudMenuItem { EmsHudMenuAction action; };
static constexpr EmsHudMenuItem kEmsHudMenuItems[] = { {EmsHudMenuAction::ToggleHideScript} };

bool InteractScanMenuKey(int digit);
bool InteractScanMenuAdjust(int direction);

struct MenuPagePaint;
void InteractScanMenuPaint(MenuPagePaint& ui);
void AlarmCarGlowMenuPaint(MenuPagePaint& ui);
void ViewRollSetupMenuPaint(MenuPagePaint& ui);
void DissolveSetupMenuPaint(MenuPagePaint& ui);
void CampaignOutlineMenuPaint(MenuPagePaint& ui);
void AcidOutlineSetupMenuPaint(MenuPagePaint& ui);

bool ClientUxScanMenuKey(int digit);
bool ClientUxScanMenuAdjust(int direction);
