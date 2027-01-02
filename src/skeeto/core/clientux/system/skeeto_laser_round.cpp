#include "hud/shared/skeeto_hud_finish.h"
#include "shared/ui_ids/combat.generated.h"
#include "hud/shared/skeeto_hud_text_fit.h"
#include <algorithm>
#include "clientux/system/skeeto_laser_round.h"

#include "settings/skeeto_settings_registry.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "settings/skeeto_hud_visibility.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_recv_proxy.h"
#include "shared/skeeto_render_effects.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_paint_snapshot.h"

#include <cstring>
#include <intrin.h>

static std::atomic<int> g_laserRoundOp{0};
static std::atomic<unsigned> g_laserRoundGen{0};
static unsigned g_laserRoundSeen = 0;
static int g_laserRoundPhase = 0;
static int g_laserRoundCursor = 1;
static DWORD g_laserRoundArmAt = 0;
static bool g_laserRoundInGame = false;
static uint8_t* g_laserModelProp = nullptr;
static ClientClass* g_laserUpgradeClass = nullptr; // Immutable netvar metadata, like throwable classes.
static RecvVarProxyFn g_laserModelOriginal = nullptr;
static std::atomic<bool> g_laserModelHooked{false}, g_laserModelWanted{false}, g_laserPendingAny{false};
static std::atomic<int> g_laserModelKey{-1};
static std::atomic<unsigned> g_laserPending[64]{}; // 2048 entity bits, no pointers or growing queue.

static DWORD g_laserRoundShowUntil = 0;
static bool g_optLaserRoundNotice = false;
static bool g_laserRoundHudAbs = false;
static int g_laserRoundHudAlign = 4;
static int g_laserRoundHudOffX = 0;
static int g_laserRoundHudOffY = 68;
static int g_laserRoundHudFont = 22;
static int g_laserRoundHudScale = 100;

void LaserRoundSetUpgradeClass(ClientClass* clientClass) {
	g_laserUpgradeClass = clientClass;
}

bool LaserRoundIsUpgradeClass(const ClientClass* clientClass) {
	return g_laserUpgradeClass && clientClass == g_laserUpgradeClass;
}

void LaserRoundResolveModelProxy(RecvTable* table) {
	g_laserModelProp = FindRecvProp(table, "m_nModelIndex");
	if (g_laserModelProp) {
		auto original = *reinterpret_cast<RecvVarProxyFn*>(g_laserModelProp + 0x20);
		if (IsExec(reinterpret_cast<void*>(original))) g_laserModelOriginal = original;
		else g_laserModelProp = nullptr;
	}
}

bool LaserRoundNoticeEnabled() { return g_optLaserRoundNotice; }
bool LaserRoundNoticePending() { return g_optLaserRoundNotice && g_laserRoundShowUntil; }

void LaserRoundSetEnabled(bool enabled) {
	g_optLaserRoundNotice = enabled;
	if (enabled) LaserRoundRequestArm();
	else LaserRoundRequestClear();
}

LaserRoundHudMenuState LaserRoundMenuState() {
	return {g_laserRoundHudFont, g_laserRoundHudScale, g_laserRoundHudOffX, g_laserRoundHudOffY};
}

void LaserRoundSetHudFont(int font) { g_laserRoundHudFont = font; }
void LaserRoundSetHudScale(int scale) { g_laserRoundHudScale = scale; }

static const SkeetoSettingsField kLaserRoundFields[] = {
	SkeetoField("laser_round_notice", g_optLaserRoundNotice),
	SkeetoField("laser_round_hud_abs", g_laserRoundHudAbs),
	SkeetoField("laser_round_hud_align", g_laserRoundHudAlign),
	SkeetoField("laser_round_hud_offset_x", g_laserRoundHudOffX),
	SkeetoField("laser_round_hud_offset_y", g_laserRoundHudOffY),
	SkeetoField("laser_round_hud_font", g_laserRoundHudFont),
	SkeetoField("laser_round_hud_scale", g_laserRoundHudScale),
};

static void LaserRoundSettingsReset() {
	LaserRoundHudResetPos();
}

struct LaserRoundSettingsReg {
	LaserRoundSettingsReg() {
		SkeetoSettingsRegisterFields("laser_round", kLaserRoundFields, nullptr, &LaserRoundSettingsReset, true);
	}
};
static LaserRoundSettingsReg g_laserRoundSettingsReg;
// Model Recv calls the native proxy first and publishes only a candidate index.
// Paint owns the chapter scan, title cache, and hook installation/restoration.
int LaserRoundModelKey() {
    // Supported engine VModelInfoClient004 slot2 -> modelprecache FindStringIndex;
    // x86 engine 8a6d4680...ba86, 101b0440 -> 100906c0, thiscall int(const char*).
    void* info = GetIface("engine.dll","VModelInfoClient004");
    if (!info) return -1;
    using Fn = int(__thiscall*)(void*,const char*);
    auto fn = reinterpret_cast<Fn>(VGet(info,2));
    return fn && IsExec(reinterpret_cast<void*>(fn)) ? fn(info,"models/w_models/weapons/w_laser_sights.mdl") : -1;
}

static bool LaserRoundLiveSight(int index) {
	ClientClass* cc = EntClientClass(index);
	if (!cc || cc != g_laserUpgradeClass) return false;
	void* entity = EntGet(index);
	if (!entity) return false;
	short model = 0;
	int effects = 0;
	unsigned owner = 0;
	if (!EntRead(entity, g_offModelIndex, &model)
		|| !EntRead(entity, g_offEffects, &effects)
		|| !EntRead(entity, g_offOwnerEntity, &owner))
		return false;
	const bool laser = (model & 0xffff) == g_laserModelKey.load(std::memory_order_relaxed);
	if ((effects & kEfNoDraw) || (owner != 0 && owner != ~0u)) return false;
	return laser;
}

static void LaserRoundPost(int op) {
	g_laserRoundOp.store(op, std::memory_order_relaxed);
	g_laserRoundGen.fetch_add(1, std::memory_order_release);
}

void LaserRoundRequestArm() { LaserRoundPost(1); }
void LaserRoundRequestClear() { LaserRoundPost(2); }

void LaserRoundHudResetPos() {
	g_laserRoundHudAbs = false;
	g_laserRoundHudAlign = 4;
	g_laserRoundHudOffX = 0;
	g_laserRoundHudOffY = 68;
}

void ClampLaserRoundHud() {
	ClampHud6(&g_laserRoundHudAlign, &g_laserRoundHudOffX, &g_laserRoundHudOffY,
		&g_laserRoundHudFont, g_laserRoundHudAbs);
	g_laserRoundHudScale = HudClampScale(g_laserRoundHudScale);
}

void LaserRoundHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_laserRoundHudAbs, &g_laserRoundHudOffX, &g_laserRoundHudOffY,
		g_laserRoundHudAlign, dx, dy);
}

static void LaserRoundModelRecv(const void* data, void* entity, void* out) {
    g_laserModelOriginal(data,entity,out);
    if (!g_laserModelWanted.load(std::memory_order_acquire)) return;
    const auto* value = static_cast<const RecvProxyDataPod*>(data);
    if ((value->valueInt & 0xffff) != g_laserModelKey.load(std::memory_order_relaxed)) return;
    const int index = value->objectId;
    if (index <= 0 || index >= 2048) return;
    g_laserPending[index >> 5].fetch_or(1u << (index & 31),std::memory_order_relaxed);
    g_laserPendingAny.store(true,std::memory_order_release);
}

static void LaserRoundPatch(bool wanted) {
    if (wanted == g_laserModelHooked.load(std::memory_order_relaxed)) return;
    g_laserModelWanted.store(false,std::memory_order_release);
    if (!g_laserModelProp || !g_laserModelOriginal) return;
    auto* slot = reinterpret_cast<PVOID volatile*>(g_laserModelProp + 0x20);
    void* expected = wanted ? reinterpret_cast<void*>(g_laserModelOriginal) : reinterpret_cast<void*>(&LaserRoundModelRecv);
    void* replacement = wanted ? reinterpret_cast<void*>(&LaserRoundModelRecv) : reinterpret_cast<void*>(g_laserModelOriginal);
    if (InterlockedCompareExchangePointer(slot,replacement,expected) == expected) g_laserModelHooked.store(wanted);
    else {
        skmem::NoteFault((uintptr_t)_ReturnAddress());
        g_laserModelHooked.store(false); // A foreign slot is no longer ours to restore.
    }
    if (wanted && g_laserModelHooked.load()) g_laserModelWanted.store(true,std::memory_order_release);
}

void LaserRoundRestoreProxy() { LaserRoundPatch(false); }

void LaserRoundNoticePaint(int page) {
	const bool preview = HudMenuPage(page)
		|| HudLayoutPeer(g_optLaserRoundNotice, page);
	const DWORD now = GetTickCount();
	const bool live = g_optLaserRoundNotice && g_laserRoundShowUntil
		&& (LONG)(now - g_laserRoundShowUntil) < 0;
	if (!preview && !live) return;
	if (!preview && g_hudVisibility.pauseSampling) return;
	if (!MenuEnsureSurf()) return;
	ClampLaserRoundHud();
	const int sc = g_laserRoundHudScale;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 8 || sh < 8) return;
	const int tall = HudScalePx(g_laserRoundHudFont, sc);
	static SurfOwnedHudFont laserRoundFont;
	const unsigned long font = SurfAcquireOwnedHudFont(laserRoundFont, tall, 700, kFontFlagAntiAlias | kFontFlagOutline);
	if (!font) return;
	const int mark = (std::max)(24, HudScalePx(38, sc));
	const int pad = HudScalePx(8, sc), gap = HudScalePx(5, sc);
	static wchar_t text[64]{};
	static int textWidth = 0, previousLimit = 0, previousEpoch = 0;
	static unsigned long previousFont = 0;
	static bool previousEnglish = false;
	const bool english = g_uiEnglish.load(std::memory_order_relaxed);
	const int limit = sw - mark - 2 * pad - gap;
	if (font != previousFont || limit != previousLimit
		|| english != previousEnglish || previousEpoch != laserRoundFont.epoch) {
		previousEpoch = laserRoundFont.epoch;
		previousFont = font;
		previousLimit = limit;
		previousEnglish = english;
		swprintf_s(text, L"%s", UiText(UiId::LaserRoundNoticeText, L"此为红点局，请把握机会"));
		hud_text::FitText(text, limit, [&](auto t){ return SurfTextWFont(font, t); });
		textWidth = SurfTextWFont(font, text);
	}
	const int width = textWidth + pad * 2 + mark + gap;
	const int height = (std::max)(mark, laserRoundFont.linePx + gap * 3);
	int x = 0, y = 0;
	HudFinalizePos(&g_laserRoundHudAbs, &g_laserRoundHudOffX, &g_laserRoundHudOffY,
		g_laserRoundHudAlign, sw, sh, width, height, &x, &y);
	const int tx = x + pad + mark + gap;
	const int line = y + (height + laserRoundFont.linePx) / 2;
	skfinish::Wash(x, y, width, height, RGB(44, 6, 14), 106);
	skfinish::LaserSight(x + pad, y + (height - mark) / 2, mark);
	SurfTextAt(font, tx, line - laserRoundFont.linePx - gap / 2, RGB(255, 244, 242), text);
	// The beam is the sight's signature, not a duplicate crosshair.
	skfinish::Wash(tx, line + 1, textWidth, HudScalePx(2, sc), RGB(255, 68, 82), 240);
}

static void LaserRoundApplyCommand() {
	const unsigned gen = g_laserRoundGen.load(std::memory_order_acquire);
	if (gen == g_laserRoundSeen) return;
	const int op = g_laserRoundOp.load(std::memory_order_relaxed);
	g_laserRoundSeen = gen;
	LaserRoundPatch(false);
	for (auto& word : g_laserPending) word.store(0,std::memory_order_relaxed);
	g_laserPendingAny.store(false,std::memory_order_relaxed);
	g_laserModelKey.store(-1,std::memory_order_relaxed);
	g_laserRoundPhase = 0;
	g_laserRoundCursor = 1;
	g_laserRoundArmAt = 0;
	g_laserRoundShowUntil = 0;
	if (op == 1) {
        g_laserModelKey.store(LaserRoundModelKey(),std::memory_order_relaxed);
        if (g_laserModelKey.load() <= 0) return;
        LaserRoundPatch(true);
        if (g_laserModelHooked.load()) g_laserRoundPhase = 1; // one baseline sweep, then recv only
    }
}

void LaserRoundNoticeTick() {
    if (!g_optLaserRoundNotice || !g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) {
        LaserRoundPatch(false);
        g_laserRoundInGame = false; g_laserRoundPhase = 0; g_laserRoundShowUntil = 0; return;
    }
    if (!g_engine || !g_entlist || !g_paintInGame.load(std::memory_order_relaxed)
        || g_paintLoading.load(std::memory_order_relaxed)) {
        LaserRoundPatch(false);
        g_laserRoundInGame = false; g_laserRoundPhase = 0; g_laserRoundShowUntil = 0; return;
    }
    // round_start may precede listener readiness or a late join. First usable
    // Paint arms the chapter independently; normal round boundaries still reset.
    if (!g_laserRoundInGame) { g_laserRoundInGame = true; LaserRoundPost(1); }
	LaserRoundApplyCommand();
	const DWORD now = GetTickCount();
	if (g_laserRoundShowUntil) {
		if ((LONG)(now - g_laserRoundShowUntil) >= 0)
			g_laserRoundShowUntil = 0;
		else
			return;
	}
	if (g_hudVisibility.pauseSampling || g_laserRoundPhase == 0) return;
	if (!g_laserRoundArmAt) g_laserRoundArmAt = now;
	if ((LONG)(now - g_laserRoundArmAt) < 300) return;
    // After one complete baseline sweep there is no repeated entity-table walk.
    // Only network-notified candidate indices are checked, <=32 per Paint.
    if (g_laserPendingAny.exchange(false,std::memory_order_acq_rel)) {
        unsigned checked = 0;
        for (unsigned w = 0; w < 64; ++w) {
            unsigned bits = g_laserPending[w].exchange(0,std::memory_order_acq_rel);
            while (bits) {
                unsigned bit = 0; _BitScanForward(reinterpret_cast<unsigned long*>(&bit),bits);
                bits &= bits - 1;
                if (LaserRoundLiveSight(int(w * 32 + bit))) {
                    g_laserRoundPhase = 0; g_laserRoundShowUntil = now + 10000;
                    LaserRoundPatch(false); return;
                }
                if (++checked == 32) {
                    if (bits) g_laserPending[w].fetch_or(bits,std::memory_order_relaxed);
                    g_laserPendingAny.store(true,std::memory_order_release);return;
                }
            }
        }
    }
	if (g_laserRoundPhase != 1) return;
	if (g_offModelIndex < 0 || g_offEffects < 0 || g_offOwnerEntity < 0) return;
	static LARGE_INTEGER freq{};
	if (freq.QuadPart <= 0 && !QueryPerformanceFrequency(&freq)) return;
	if (freq.QuadPart <= 0) return;
	LARGE_INTEGER begin{};
	if (!QueryPerformanceCounter(&begin)) return;
	const LONGLONG budget = freq.QuadPart / 5000;
	int highest = EntHighestIndex();
	if (highest > 2047) highest = 2047;
	int steps = 0;
	while (g_laserRoundCursor <= highest) {
		const int index = g_laserRoundCursor++;
		if (LaserRoundLiveSight(index)) {
			g_laserRoundPhase = 0;
			g_laserRoundShowUntil = now + 10000;
			LaserRoundPatch(false);
			return;
		}
		if (++steps >= 128) return;
		if ((steps & 7) == 0) {
			LARGE_INTEGER cur{};
			if (!QueryPerformanceCounter(&cur) || cur.QuadPart - begin.QuadPart >= budget)
				return;
		}
	}
	g_laserRoundPhase = 2; // passive network wait; no timer or repeat sweep
}
