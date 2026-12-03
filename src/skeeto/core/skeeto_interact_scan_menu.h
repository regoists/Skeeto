#pragma once
#include "skeeto_menu_page.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

#include "skeeto_scan_outline_settings.h"
#include "skeeto_acid_outline.h"
#include "skeeto_clientux_scan.h"
#include "skeeto_client_perf_types.h"
enum class InteractScanMenuAction : unsigned char { Toggle, AdjustRadius, AdjustHold, CycleColor };
struct InteractScanMenuItem { UiId id; const wchar_t* text; InteractScanMenuAction action; };
static constexpr InteractScanMenuItem kInteractScanMenuItems[] = {
	{UiId::InteractScanToggle, L"[1] 可交互物品扫描 %s", InteractScanMenuAction::Toggle},
	{UiId::InteractScanRadius, L"[2] 扫描半径 【%d】  - / + 调节", InteractScanMenuAction::AdjustRadius},
	{UiId::InteractScanHold, L"[3] 描边持续 【%d 秒】  - / + 调节", InteractScanMenuAction::AdjustHold},
	{UiId::InteractScanColor, L"[4] 描边颜色 【%s】", InteractScanMenuAction::CycleColor},
};
static constexpr int InteractScanMenuCount() { return (int)_countof(kInteractScanMenuItems); }
static_assert(InteractScanMenuCount() <= kMenuItemsPerPage, "interact scan menu exceeds page");
static constexpr bool InteractScanAdjustable(InteractScanMenuAction action) {
	return action == InteractScanMenuAction::AdjustRadius || action == InteractScanMenuAction::AdjustHold;
}
static const InteractScanMenuItem* InteractScanMenuItemAt(int digit) {
	return digit >= 1 && digit <= InteractScanMenuCount() ? &kInteractScanMenuItems[digit - 1] : nullptr;
}



enum class ViewRollMenuAction : unsigned char { Toggle, SelectAngle, SelectSpeed };
struct ViewRollMenuItem { UiId id; const wchar_t* text; ViewRollMenuAction action; };
static constexpr ViewRollMenuItem kViewRollMenuItems[] = {
	{UiId::ViewRollSetupToggle, L"[1] 视角倾斜 %s", ViewRollMenuAction::Toggle},
	{UiId::ViewRollSetupAngle, L"[2] %s倾斜角度 【%d 度】", ViewRollMenuAction::SelectAngle},
	{UiId::ViewRollSetupSpeed, L"[3] %s侧移阈值 【%d】", ViewRollMenuAction::SelectSpeed},
};
static constexpr int ViewRollMenuCount() { return (int)_countof(kViewRollMenuItems); }
static_assert(ViewRollMenuCount() == 3 && ViewRollMenuCount() <= kMenuItemsPerPage,
	"view roll setup must stay one page");
static const ViewRollMenuItem* ViewRollMenuItemAt(int digit) {
	return digit >= 1 && digit <= ViewRollMenuCount() ? &kViewRollMenuItems[digit - 1] : nullptr;
}

enum class ShotgunReloadMenuAction : unsigned char { TogglePump, ToggleAuto };
struct ShotgunReloadMenuItem { UiId id; const wchar_t* text; UiId hintId; const wchar_t* hint; ShotgunReloadMenuAction action; };
static constexpr ShotgunReloadMenuItem kShotgunReloadMenuItems[] = {
	{UiId::TextShotgunReloadPump, L"[1] 单喷自动换弹 %s", UiId::TextShotgunReloadPumpHint, L"    pumpshotgun / shotgun_chrome", ShotgunReloadMenuAction::TogglePump},
	{UiId::TextShotgunReloadAuto, L"[2] 连喷自动换弹 %s", UiId::TextShotgunReloadAutoHint, L"    autoshotgun / shotgun_spas", ShotgunReloadMenuAction::ToggleAuto},
};
static constexpr int ShotgunReloadMenuCount() { return (int)_countof(kShotgunReloadMenuItems); }
static_assert(ShotgunReloadMenuCount() == 2 && ShotgunReloadMenuCount() <= kMenuItemsPerPage,
	"shotgun reload setup must stay one page");
static const ShotgunReloadMenuItem* ShotgunReloadMenuItemAt(int digit) {
	return digit >= 1 && digit <= ShotgunReloadMenuCount() ? &kShotgunReloadMenuItems[digit - 1] : nullptr;
}

enum class DissolveMenuAction : unsigned char { ToggleSi, ToggleCi, CycleType, AdjustMs, ToggleRagClean };
struct DissolveMenuItem { UiId id; const wchar_t* text; DissolveMenuAction action; };
static constexpr DissolveMenuItem kDissolveMenuItems[] = {
	{UiId::DissolveSetupToggleSi, L"[1] 特感 / Tank 粒子消散 %s", DissolveMenuAction::ToggleSi},
	{UiId::DissolveSetupToggleCi, L"[2] 普感 / Witch 粒子消散 %s", DissolveMenuAction::ToggleCi},
	{UiId::DissolveSetupType, L"[3] 消散类型 【%s】", DissolveMenuAction::CycleType},
	{UiId::DissolveSetupMs, L"[4] 消散时长 【%d ms】", DissolveMenuAction::AdjustMs},
	{UiId::DissolveSetupRagClean, L"[5] 粒子消散兼容型清理布偶 %s", DissolveMenuAction::ToggleRagClean},
};
static constexpr int DissolveMenuCount() { return (int)_countof(kDissolveMenuItems); }
static_assert(DissolveMenuCount() == 5 && DissolveMenuCount() <= kMenuItemsPerPage,
	"dissolve setup must stay one page");
static const DissolveMenuItem* DissolveMenuItemAt(int digit) {
	return digit >= 1 && digit <= DissolveMenuCount() ? &kDissolveMenuItems[digit - 1] : nullptr;
}

enum class AcidOutlineMenuAction : unsigned char { Toggle, CycleRadius, CycleWidth, CycleColor };
struct AcidOutlineMenuItem { UiId id; const wchar_t* text; AcidOutlineMenuAction action; };
static constexpr AcidOutlineMenuItem kAcidOutlineMenuItems[] = {
	{UiId::AcidOutlineSetupToggle, L"[1] 口水酸液范围估算轮廓 %s", AcidOutlineMenuAction::Toggle},
	{UiId::AcidOutlineSetupRadius, L"[2] 轮廓半径 【%d】", AcidOutlineMenuAction::CycleRadius},
	{UiId::AcidOutlineSetupWidth, L"[3] 轮廓线宽 【%d px】", AcidOutlineMenuAction::CycleWidth},
	{UiId::AcidOutlineColorOption, L"[4] 轮廓颜色 【%s】", AcidOutlineMenuAction::CycleColor},
};
static constexpr int AcidOutlineMenuCount() { return (int)_countof(kAcidOutlineMenuItems); }
static_assert(AcidOutlineMenuCount() == 4 && AcidOutlineMenuCount() <= kMenuItemsPerPage,
	"acid outline setup must stay one page");
static const AcidOutlineMenuItem* AcidOutlineMenuItemAt(int digit) {
	return digit >= 1 && digit <= AcidOutlineMenuCount() ? &kAcidOutlineMenuItems[digit - 1] : nullptr;
}

enum class AlarmCarGlowMenuAction : unsigned char { Toggle, CycleRange, CycleColor };
struct AlarmCarGlowMenuItem { UiId id; const wchar_t* text; AlarmCarGlowMenuAction action; };
static constexpr AlarmCarGlowMenuItem kAlarmCarGlowMenuItems[] = {
	{UiId::AlarmCarGlowToggle, L"[1] 警报车武装描边 %s", AlarmCarGlowMenuAction::Toggle},
	{UiId::AlarmCarGlowRange, L"[2] 描边距离 【%d 游戏单位】", AlarmCarGlowMenuAction::CycleRange},
	{UiId::AlarmCarGlowColor, L"[3] 描边颜色 【%s】", AlarmCarGlowMenuAction::CycleColor},
};
static constexpr int AlarmCarGlowMenuCount() { return (int)_countof(kAlarmCarGlowMenuItems); }
static_assert(AlarmCarGlowMenuCount() == 3 && AlarmCarGlowMenuCount() <= kMenuItemsPerPage,
	"alarm car glow setup must stay one page");
static const AlarmCarGlowMenuItem* AlarmCarGlowMenuItemAt(int digit) {
	return digit >= 1 && digit <= AlarmCarGlowMenuCount() ? &kAlarmCarGlowMenuItems[digit - 1] : nullptr;
}
static int AlarmCarGlowNormRange(int range) {
	static constexpr int kRanges[] = { 1000, 1500, 2000, 2500, 3000 };
	int best = 2000, bestD = 1 << 30;
	for (int r : kRanges) {
		const int d = range - r;
		const int ad = d < 0 ? -d : d;
		if (ad < bestD) { bestD = ad; best = r; }
	}
	return best;
}
static void MenuCycleAlarmCarGlowRange(int dir) {
	static constexpr int kRanges[] = { 1000, 1500, 2000, 2500, 3000 };
	const int n = (int)_countof(kRanges);
	int idx = 0;
	const int cur = AlarmCarGlowNormRange(g_optAlarmCarGlowRange);
	for (int i = 0; i < n; ++i) if (kRanges[i] == cur) { idx = i; break; }
	idx = (idx + (dir >= 0 ? 1 : n - 1)) % n;
	g_optAlarmCarGlowRange = kRanges[idx];
}
static void MenuCycleAlarmCarGlowColor() {
	g_optAlarmCarGlowColor = (AcidOutlineNormColor(g_optAlarmCarGlowColor) + 1) % kAcidOutlineColorCount;
}

enum class ClientPerfMenuAction : unsigned char {
	ToggleParticles, ToggleBones, ToggleRender, ToggleSound, ToggleListenNet
};
struct ClientPerfMenuItem { UiId id; const wchar_t* text; ClientPerfMenuAction action; };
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
static const ClientPerfMenuItem* ClientPerfMenuItemAt(int digit) {
	return digit >= 1 && digit <= ClientPerfMenuCount() ? &kClientPerfMenuItems[digit - 1] : nullptr;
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
struct FreeCamMenuItem { UiId id; const wchar_t* text; FreeCamMenuAction action; };
static constexpr FreeCamMenuItem kFreeCamMenuItems[] = {
	{UiId::FreeCamToggle, L"[1] 自由镜头 %s", FreeCamMenuAction::Toggle},
	{UiId::FreeCamHideVm, L"[2] 隐藏第一人称武器 %s", FreeCamMenuAction::HideVm},
	{UiId::FreeCamSpeed, L"[3] 飞行速度 【%d】  - / + 调节", FreeCamMenuAction::Speed},
	{UiId::FreeCamFlip, L"[4] 立即切换自由镜头", FreeCamMenuAction::Flip},
};
static_assert(_countof(kFreeCamMenuItems) <= kMenuItemsPerPage, "free cam settings stay on one page");
static const FreeCamMenuItem* FreeCamMenuItemAt(int digit) {
	return digit >= 1 && digit <= (int)_countof(kFreeCamMenuItems) ? &kFreeCamMenuItems[digit - 1] : nullptr;
}


enum class SupplyScanHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct SupplyScanHudMenuItem { SupplyScanHudMenuAction action; };
static constexpr SupplyScanHudMenuItem kSupplyScanHudMenuItems[] = {
	{SupplyScanHudMenuAction::Toggle}, {SupplyScanHudMenuAction::AdjustScale},
	{SupplyScanHudMenuAction::ResetPosition},
};
static_assert(_countof(kSupplyScanHudMenuItems) == 3 && _countof(kSupplyScanHudMenuItems) <= kMenuItemsPerPage,
	"supply scan result HUD settings must stay within one numbered page");


enum class RouteProgressHudMenuAction : unsigned char { Toggle, ResetPosition, Diagnostic, CycleMode };
struct RouteProgressHudMenuItem { RouteProgressHudMenuAction action; };
static constexpr RouteProgressHudMenuItem kRouteProgressHudMenuItems[] = {
	{RouteProgressHudMenuAction::Toggle}, {RouteProgressHudMenuAction::ResetPosition},
	{RouteProgressHudMenuAction::Diagnostic}, {RouteProgressHudMenuAction::CycleMode},
};
static_assert(_countof(kRouteProgressHudMenuItems) == 4 && _countof(kRouteProgressHudMenuItems) <= kMenuItemsPerPage,
	"route progress HUD settings must stay within one numbered page");


enum class KillStreakHudMenuAction : unsigned char {
	Toggle, CycleWindow, ToggleSound, CycleSoundFile, AdjustScale, ResetPosition,
};
struct KillStreakHudMenuItem { KillStreakHudMenuAction action; };
static constexpr KillStreakHudMenuItem kKillStreakHudMenuItems[] = {
	{KillStreakHudMenuAction::Toggle}, {KillStreakHudMenuAction::CycleWindow},
	{KillStreakHudMenuAction::ToggleSound}, {KillStreakHudMenuAction::CycleSoundFile},
	{KillStreakHudMenuAction::ResetPosition}, {KillStreakHudMenuAction::AdjustScale},
};
static_assert(_countof(kKillStreakHudMenuItems) == 6 && _countof(kKillStreakHudMenuItems) <= kMenuItemsPerPage,
	"kill streak HUD settings must stay within one numbered page");



enum class HideVanillaHudMenuAction : unsigned char {
	ToggleTeam, ToggleWep, TogglePickup, ToggleProgress, ToggleTips, ToggleAllCore,
};
struct HideVanillaHudMenuItem { HideVanillaHudMenuAction action; };
static constexpr HideVanillaHudMenuItem kHideVanillaHudMenuItems[] = {
	{HideVanillaHudMenuAction::ToggleTeam}, {HideVanillaHudMenuAction::ToggleWep},
	{HideVanillaHudMenuAction::TogglePickup}, {HideVanillaHudMenuAction::ToggleProgress},
	{HideVanillaHudMenuAction::ToggleTips}, {HideVanillaHudMenuAction::ToggleAllCore},
};
static_assert(_countof(kHideVanillaHudMenuItems) == 6 && _countof(kHideVanillaHudMenuItems) <= kMenuItemsPerPage,
	"hide vanilla HUD settings must stay within one numbered page");



enum class EmsHudMenuAction : unsigned char { ToggleHideScript };
struct EmsHudMenuItem { EmsHudMenuAction action; };
static constexpr EmsHudMenuItem kEmsHudMenuItems[] = { {EmsHudMenuAction::ToggleHideScript} };
static_assert(_countof(kEmsHudMenuItems) == 1 && _countof(kEmsHudMenuItems) <= kMenuItemsPerPage,
	"EMS HUD hide settings must stay within one numbered page");



bool InteractScanMenuKey(int digit);
bool InteractScanMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void InteractScanMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageInteractScan) return;
	wchar_t buf[192]{};

line(10, cTitle, UiText(UiId::InteractScanTitle, L"可交互物品扫描"));
rule();
int y = 48;
const int lh = MenuDesignLineH();
for (int digit = 1; digit <= InteractScanMenuCount(); ++digit) {
	const InteractScanMenuItem* item = InteractScanMenuItemAt(digit);
	if (!item) break;
	COLORREF color = cText;
	buf[0] = 0;
	switch (item->action) {
	case InteractScanMenuAction::Toggle:
		swprintf_s(buf, 192, UiText(item->id, item->text), onoff(g_optInteractScan));
		color = col(g_optInteractScan);
		break;
	case InteractScanMenuAction::AdjustRadius:
		swprintf_s(buf, 192, UiText(item->id, item->text), g_interactScanRadius);
		color = g_interactScanSel == digit - 1 ? cAdjust : RGB(180, 220, 255);
		break;
	case InteractScanMenuAction::AdjustHold:
		swprintf_s(buf, 192, UiText(item->id, item->text), g_interactScanHoldSec);
		color = g_interactScanSel == digit - 1 ? cAdjust : RGB(180, 220, 255);
		break;
	case InteractScanMenuAction::CycleColor:
		swprintf_s(buf, 192, UiText(item->id, item->text), AcidOutlineColorName(g_interactScanColor));
		color = AcidOutlineColorRgb(g_interactScanColor);
		break;
	default:
		buf[0] = 0;
		color = cMuted;
		break;
	}
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, color, buf);
	y += lh;
	if (item->action == InteractScanMenuAction::Toggle)
		y = SurfWrapDesign(y, cHint, UiText(UiId::InteractScanToggleHint,
			L"    开启后按绑定键扫描。控制台：bind <按键> skeeto_interact_scan。描边按钮/门/动态模型/物理与可破坏道具，可误报。不含地上武器物资。音效与特效跟物资扫描开关一致。"), MenuHintGap());
	else if (item->action == InteractScanMenuAction::AdjustRadius)
		y = SurfWrapDesign(y, cHint, UiText(UiId::InteractScanRadiusHint,
			L"    扫描最远距离。默认 2000，可调 400-3200。"), MenuHintGap());
	else if (item->action == InteractScanMenuAction::AdjustHold)
		y = SurfWrapDesign(y, cHint, UiText(UiId::InteractScanHoldHint,
			L"    描边保留多久。默认 6 秒，可调 1-15 秒。隔墙也可见。"), MenuHintGap());
}
if (g_campaignOutlineRejected)
	SurfWrapDesign(y, RGB(255, 56, 56), UiText(UiId::CampaignOutlineUnavailable,
		L"    当前客户端描边接口核验失败，功能未生效。"), MenuHintGap());
footerNav();

}
