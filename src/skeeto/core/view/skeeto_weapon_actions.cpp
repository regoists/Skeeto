#include "view/skeeto_weapon_actions.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "clientux/system/skeeto_netvars.h"
#include "hud/satellite/skeeto_hud.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"

#include <Windows.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

// ADS: the stock viewmodel is moved by a global offset blended in over time (applied on top of the
// per-model profile inside the viewmodel Calc hook), the Skeeto crosshair is hidden, and nothing
// else changes. It works on vanilla models; it does not need custom ADS animations.
// Inspect: engine-native activities through C_BaseCombatWeapon::SendWeaponAnim, the same call the
// Necola reference uses. Both are default off.
//
// Retail client.dll x86 SHA256 4D01ED9FB856D57CE549B8587C386F361083EE581B001295FAC0EFF4C835D52D:
// the SendWeaponAnim pattern below has exactly one match (RVA 0x30B6E0), thiscall(this, activity),
// ret 4. It translates the activity through weapon vtable+0x69c before picking a sequence.

WeaponActionsSettings g_weaponActions;
WeaponActionsAxis g_weaponActionsAxis = WeaponActionsAxis::X;

extern std::atomic_bool g_paintGameUiVisible;

namespace {
constexpr float kPosLimit = 30.f, kPitchLimit = 30.f;
constexpr int kBlendChoices[] = { 60, 100, 140, 200, 300 };

std::atomic<bool> g_adsKey{ false };
std::atomic<int> g_adsPresses{ 0 };
std::atomic<int> g_inspectRequests{ 0 };

bool g_adsLatch = false;
bool g_adsWeaponGun = false;
int g_adsWeaponIdx = 0;
float g_adsRaw = 0.f;
using AdsClock = std::chrono::steady_clock;
AdsClock::time_point g_adsTick{};
bool g_adsPreview = false;

using SendWeaponAnimFn = bool(__thiscall*)(void*, int);
SendWeaponAnimFn g_sendWeaponAnim = nullptr;
bool g_inspectResolveTried = false, g_inspectFailed = false;
DWORD g_inspectNextAt = 0;
bool g_inspectFlip = false;

bool FeatureOn() {
	return g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn();
}

float Clamp(float v, float limit) {
	if (!(v == v)) return 0.f;
	return v < -limit ? -limit : v > limit ? limit : v;
}

// Local survivor alive, in a playable world, no game UI.
bool SceneReady() {
	return g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_paintGameUiVisible.load(std::memory_order_relaxed)
		&& g_dbgLifeState.load(std::memory_order_relaxed) == 0
		&& g_dbgLocalTeam.load(std::memory_order_relaxed) == 2
		&& g_dbgObsMode.load(std::memory_order_relaxed) == 0;
}

struct ActiveWeapon {
	void* ent = nullptr;
	int idx = 0;
};
bool ReadActiveWeapon(ActiveWeapon* out) {
	if (g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000) return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	int handle = 0;
	if (!me || !EntRead(me, g_offActiveWeapon, &handle) || handle == 0 || handle == -1) return false;
	const int idx = EntIndexFromHandle(handle);
	if (idx <= 0 || idx >= 2048) return false;
	void* ent = EntFromHandle(handle);
	if (!ent) return false;
	out->ent = ent; out->idx = idx;
	return true;
}

int WeaponKind(int idx) {
	const char* cn = EntNetClassName(idx);
	return cn && cn[0] ? TeamHudWepKindCorrected(idx, cn) : TW_None;
}

bool WeaponReloading(void* weapon) {
	if (g_offInReload < 0 || g_offInReload > 0x4000) return false;
	unsigned char reloading = 0;
	return EntRead(weapon, g_offInReload, &reloading) && reloading != 0;
}

// Fire cooldown or reload in progress: an inspect would be cut off immediately.
bool WeaponBusy(void* weapon) {
	if (WeaponReloading(weapon)) return true;
	if (g_offNextPrimaryAttack < 0 || g_offNextPrimaryAttack > 0x4000) return false;
	float next = 0.f;
	return EntRead(weapon, g_offNextPrimaryAttack, &next) && next - EngClientCurTime() > .05f;
}

void AdsReset() {
	g_adsKey.store(false, std::memory_order_relaxed);
	g_adsPresses.store(0, std::memory_order_relaxed);
	g_adsLatch = false;
	g_adsRaw = 0.f;
	g_adsTick = {};
	g_adsWeaponIdx = 0;
	g_adsPreview = false;
}

bool MenuPageOpen() {
	return g_menuVisible && !g_menuParked && g_menuPage == kMenuPageWeaponActions;
}

void AdsPump(bool scene) {
	int presses = g_adsPresses.exchange(0, std::memory_order_acq_rel);
	const bool menuOpen = g_menuVisible && !g_menuParked;
	if (menuOpen) g_adsKey.store(false, std::memory_order_relaxed); // release edge may be eaten by the menu
	g_adsPreview = MenuPageOpen() && scene;
	bool want = false;
	if (g_adsPreview) {
		want = true; // the page shows the pose while its offsets are edited
	} else if (scene && !menuOpen) {
		if (g_weaponActions.adsToggle && (presses & 1)) g_adsLatch = !g_adsLatch;
		want = g_weaponActions.adsToggle ? g_adsLatch : g_adsKey.load(std::memory_order_relaxed);
		if (want) {
			ActiveWeapon weapon;
			if (!ReadActiveWeapon(&weapon)) {
				want = false;
			} else {
				// The weapon is tracked only while aiming; a switch mid-aim ends the toggle.
				if (weapon.idx != g_adsWeaponIdx) {
					if (g_adsWeaponIdx) { g_adsLatch = false; want = false; }
					g_adsWeaponIdx = weapon.idx;
					g_adsWeaponGun = TeamHudIsGun(WeaponKind(weapon.idx));
				}
				if (want && (!g_adsWeaponGun || WeaponReloading(weapon.ent))) want = false;
			}
		}
		if (!want && !g_adsLatch && !g_adsKey.load(std::memory_order_relaxed)) g_adsWeaponIdx = 0;
	} else {
		g_adsLatch = false;
	}
	const auto now = AdsClock::now();
	float dt = g_adsTick == AdsClock::time_point{} ? 0.f
		: std::chrono::duration<float, std::milli>(now - g_adsTick).count();
	g_adsTick = now;
	if (dt > 100.f) dt = 100.f;
	const float step = dt / float(g_weaponActions.adsBlendMs > 20 ? g_weaponActions.adsBlendMs : 20);
	g_adsRaw += want ? step : -step;
	g_adsRaw = g_adsRaw < 0.f ? 0.f : g_adsRaw > 1.f ? 1.f : g_adsRaw;
}

bool ResolveSendWeaponAnim() {
	if (g_sendWeaponAnim) return true;
	if (g_inspectResolveTried) return false;
	g_inspectResolveTried = true;
	uintptr_t found[2]{};
	if (CountPat("client.dll", "55 8B EC 8B 45 08 53 56 8B F1 8B 16 57 89 45 08 50 8B 82 9C 06 00 00 FF", found, 2) != 1
		|| !IsExec((void*)found[0])) {
		Log("weapon actions: SendWeaponAnim signature not unique, inspect disabled");
		g_inspectFailed = true;
		return false;
	}
	g_sendWeaponAnim = (SendWeaponAnimFn)found[0];
	return true;
}

// Activity ids follow the Necola const.h enum (ACT_RESET = 0), the same table the reach-animation
// detector uses. The base ids are translated per weapon family by the engine; sniper, grenade and
// pill families need their own ids.
struct ReachFamily { int pickupLoop, pickupExtend, helpLoop, helpExtend; };
constexpr int kActFidget = 184;
constexpr ReachFamily kFamilyBase{ 823, 821, 829, 827 };
constexpr ReachFamily kFamilySniper{ 881, 883, 887, 889 };
constexpr ReachFamily kFamilyPipe{ 893, 895, 899, 901 };
constexpr ReachFamily kFamilyMolotov{ 905, 907, 911, 913 };
constexpr ReachFamily kFamilyPills{ 929, 931, 935, 937 };

ReachFamily FamilyOf(int kind) {
	switch (kind) {
	case TW_Hunt: case TW_Mil: case TW_Scout: case TW_Awp: return kFamilySniper;
	case TW_Pipe: case TW_Bile: return kFamilyPipe;
	case TW_Molly: return kFamilyMolotov;
	case TW_Pills: case TW_Adren: return kFamilyPills;
	default: return kFamilyBase;
	}
}

bool PlayInspect(void* weapon, int kind) {
	if (TeamHudIsGun(kind) && g_sendWeaponAnim(weapon, kActFidget)) return true;
	const ReachFamily f = FamilyOf(kind);
	g_inspectFlip = !g_inspectFlip;
	const int first = g_inspectFlip ? f.pickupLoop : f.helpLoop;
	const int firstExtend = g_inspectFlip ? f.pickupExtend : f.helpExtend;
	const int second = g_inspectFlip ? f.helpLoop : f.pickupLoop;
	const int secondExtend = g_inspectFlip ? f.helpExtend : f.pickupExtend;
	const int chain[] = { first, firstExtend, second, secondExtend };
	for (int act : chain)
		if (g_sendWeaponAnim(weapon, act)) return true;
	return false;
}

void InspectPump(bool scene) {
	if (!g_inspectRequests.exchange(0, std::memory_order_acq_rel)) return;
	if (!scene || (g_menuVisible && !g_menuParked) || g_inspectFailed) return;
	const DWORD now = GetTickCount();
	if ((LONG)(now - g_inspectNextAt) < 0) return;
	ActiveWeapon weapon;
	if (!ReadActiveWeapon(&weapon)) return;
	const int kind = WeaponKind(weapon.idx);
	if (kind == TW_None || kind == TW_Carry || WeaponBusy(weapon.ent) || !ResolveSendWeaponAnim()) return;
	g_inspectNextAt = now + 250u;
	// A fault here means the native call hit state this signature did not anticipate; stop for the session.
	__try {
		PlayInspect(weapon.ent, kind);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_inspectFailed = true;
		Log("weapon actions: SendWeaponAnim faulted, inspect disabled for this session");
	}
}

void HeldEditPump() {
	static int previous = 0;
	static DWORD at = 0;
	if (!MenuPageOpen()) { previous = 0; return; }
	const bool minus = (GetAsyncKeyState(VK_OEM_MINUS) & 0x8000) || (GetAsyncKeyState(VK_SUBTRACT) & 0x8000);
	const bool plus = (GetAsyncKeyState(VK_OEM_PLUS) & 0x8000) || (GetAsyncKeyState(VK_ADD) & 0x8000);
	const int direction = int(plus) - int(minus);
	const DWORD now = GetTickCount();
	if (direction && (direction != previous || now - at >= 80u)) {
		const bool fine = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
		const bool pitch = g_weaponActionsAxis == WeaponActionsAxis::Pitch;
		const float step = (pitch ? .5f : .1f) * (fine ? .1f : 1.f) * direction;
		float* value = g_weaponActionsAxis == WeaponActionsAxis::X ? &g_weaponActions.adsX
			: g_weaponActionsAxis == WeaponActionsAxis::Y ? &g_weaponActions.adsY
			: g_weaponActionsAxis == WeaponActionsAxis::Z ? &g_weaponActions.adsZ : &g_weaponActions.adsPitch;
		*value = Clamp(*value + step, pitch ? kPitchLimit : kPosLimit);
		RequestDeferredSettingsSave(now + 400u);
		MenuMarkDirty();
		at = now;
	}
	previous = direction;
}

void SettingsResetDefaults() {
	g_weaponActions = {};
	g_weaponActionsAxis = WeaponActionsAxis::X;
	AdsReset();
	g_inspectRequests.store(0, std::memory_order_relaxed);
}
void SettingsSave(FILE* f) {
	if (!f) return;
	const WeaponActionsSettings& s = g_weaponActions;
	fprintf(f, "weapon_inspect=%d\nweapon_ads=%d\nweapon_ads_toggle=%d\nweapon_ads_hide_xhair=%d\nweapon_ads_blend_ms=%d\n",
		s.inspect ? 1 : 0, s.ads ? 1 : 0, s.adsToggle ? 1 : 0, s.adsHideXhair ? 1 : 0, s.adsBlendMs);
	fprintf(f, "weapon_ads_x=%.4f\nweapon_ads_y=%.4f\nweapon_ads_z=%.4f\nweapon_ads_pitch=%.4f\n",
		s.adsX, s.adsY, s.adsZ, s.adsPitch);
}
void SettingsLoad(const char* key, const char* value) {
	if (!key || !value || strncmp(key, "weapon_", 7)) return;
	WeaponActionsSettings& s = g_weaponActions;
	int i = 0; float f = 0.f;
	if (sscanf(value, "%d", &i) == 1) {
		if (!_stricmp(key, "weapon_inspect")) s.inspect = i != 0;
		else if (!_stricmp(key, "weapon_ads")) s.ads = i != 0;
		else if (!_stricmp(key, "weapon_ads_toggle")) s.adsToggle = i != 0;
		else if (!_stricmp(key, "weapon_ads_hide_xhair")) s.adsHideXhair = i != 0;
		else if (!_stricmp(key, "weapon_ads_blend_ms")) s.adsBlendMs = i < 20 ? 20 : i > 1000 ? 1000 : i;
	}
	if (sscanf(value, "%f", &f) == 1) {
		if (!_stricmp(key, "weapon_ads_x")) s.adsX = Clamp(f, kPosLimit);
		else if (!_stricmp(key, "weapon_ads_y")) s.adsY = Clamp(f, kPosLimit);
		else if (!_stricmp(key, "weapon_ads_z")) s.adsZ = Clamp(f, kPosLimit);
		else if (!_stricmp(key, "weapon_ads_pitch")) s.adsPitch = Clamp(f, kPitchLimit);
	}
}
struct SettingsReg {
	SettingsReg() {
		SkeetoSettingsRegister({ "weapon_actions", &SettingsSave, &SettingsLoad, &SettingsResetDefaults });
	}
};
SettingsReg g_settingsReg;

void Changed() {
	SaveSettings();
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
}
} // namespace

void WeaponActionsPump() {
	const bool on = FeatureOn();
	const bool adsOn = on && g_weaponActions.ads;
	const bool inspectOn = on && g_weaponActions.inspect;
	if (!inspectOn) g_inspectRequests.store(0, std::memory_order_relaxed);
	if (!adsOn) {
		if (g_adsRaw > 0.f || g_adsLatch || g_adsTick != AdsClock::time_point{}) AdsReset();
	}
	if (!adsOn && !inspectOn) return;
	const bool scene = SceneReady();
	if (adsOn) { HeldEditPump(); AdsPump(scene); }
	if (inspectOn) InspectPump(scene);
}

bool WeaponActionsAdsWanted() {
	return g_weaponActions.ads && FeatureOn();
}

float WeaponActionsAdsBlend() {
	const float t = g_adsRaw;
	return t * t * (3.f - 2.f * t);
}

skviewmodel::Pose WeaponActionsAdsPose(float blend) {
	skviewmodel::Pose pose{};
	pose.position = { g_weaponActions.adsX * blend, g_weaponActions.adsY * blend, g_weaponActions.adsZ * blend };
	pose.rotation = { g_weaponActions.adsPitch * blend, 0.f, 0.f };
	pose.scale = 1.f;
	pose.Rebuild();
	return pose;
}

bool WeaponActionsHidesXhair() {
	return g_weaponActions.adsHideXhair && g_adsRaw > .05f && !g_adsPreview;
}

void SkCmd_AdsDown(int*) {
	if (!g_weaponActions.ads) return;
	g_adsKey.store(true, std::memory_order_relaxed);
	g_adsPresses.fetch_add(1, std::memory_order_relaxed);
}
void SkCmd_AdsUp(int*) {
	g_adsKey.store(false, std::memory_order_relaxed);
}
void SkCmd_Inspect(int*) {
	if (g_weaponActions.inspect) g_inspectRequests.store(1, std::memory_order_relaxed);
}

const wchar_t* WeaponActionsStatusText() {
	if (g_inspectFailed && g_weaponActions.inspect)
		return UiText(UiId::InspectItemFailed, L"    检视接口不匹配，本次游戏已停用检视物品。");
	return L"";
}

bool WeaponActionsMenuKey(int digit) {
	if (g_menuPage != kMenuPageWeaponActions) return false;
	WeaponActionsSettings& s = g_weaponActions;
	switch (digit) {
	case 0:
		g_menuPage = kMenuPageSkeetoScript;
		g_menuSub = 2;
		MenuMarkDirty();
		return true;
	case 1: s.ads = !s.ads; if (!s.ads) AdsReset(); break;
	case 2: s.adsToggle = !s.adsToggle; g_adsLatch = false; break;
	case 3: s.adsHideXhair = !s.adsHideXhair; break;
	case 4: {
		int next = 0;
		for (int i = 0; i < int(sizeof(kBlendChoices) / sizeof(kBlendChoices[0])); ++i)
			if (kBlendChoices[i] > s.adsBlendMs) { next = i; break; }
		s.adsBlendMs = kBlendChoices[next];
		break;
	}
	case 5: g_weaponActionsAxis = WeaponActionsAxis::X; MenuMarkDirty(); return true;
	case 6: g_weaponActionsAxis = WeaponActionsAxis::Y; MenuMarkDirty(); return true;
	case 7: g_weaponActionsAxis = WeaponActionsAxis::Z; MenuMarkDirty(); return true;
	case 8: g_weaponActionsAxis = WeaponActionsAxis::Pitch; MenuMarkDirty(); return true;
	default: return false;
	}
	Changed();
	return true;
}
