#include "bus/skeeto_paint_boundary.h"
#include "hud/team/skeeto_survivor_glow.h"
#include "bus/helpers/skeeto_memread.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "bus/engine/skeeto_netvars.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "settings/skeeto_glow_settings.h"
#include "settings/skeeto_settings_save_schedule.h"
#include <cstring>

// Survivor outline colour: owns the GetGlowColor VMT slot, the sampled
// target cache and their teardown. Settings live in settings/skeeto_glow_settings.*.

constexpr int kSurvivorGetGlowColorVmt = 239;

using SurvivorGetGlowColorFn = void(__thiscall*)(void*, float*, float*, float*, float*);

static SurvivorGetGlowColorFn g_origSurvivorGetGlowColor = nullptr;
static void** g_survivorGlowVtable = nullptr;

bool SurvivorGlowWanted() {
	if (g_optSurvivorGlowAlways) return true;
	for (int i = 0; i < kTeamHudCharMax; ++i)
		if (g_survivorGlowColor[i] >= 0) return true;
	return false;
}

struct SurvivorGlowTarget {
	void* pawn;
	int color;
	int rawCharacter;
	short model;
};
static SurvivorGlowTarget g_survivorGlowTargets[kTeamHudMax]{};
static int g_survivorGlowCount = 0;
static DWORD g_survivorGlowNextAt = 0;

static bool SurvivorGlowIdentity(void* pawn, int& character, short& model) {
	return EntRead(pawn, g_offSurvivorCharacter, &character)
		&& character >= 0 && character < kTeamHudCharMax
		&& EntRead(pawn, g_offModelIndex, &model) && model > 0;
}

static void __fastcall Hooked_SurvivorGetGlowColor(void* ecx, void*,
	float* r, float* g, float* b, float* a) {
	if (g_origSurvivorGetGlowColor)
		g_origSurvivorGetGlowColor(ecx, r, g, b, a);
	if (!ecx || !r || !g || !b || !a || g_worldHudRealism || !SkeetoFeaturesOn()) return;
	for (int i = 0; i < g_survivorGlowCount; ++i) {
		const auto& target = g_survivorGlowTargets[i];
		if (target.pawn != ecx) continue;
		// During idle handoff the outgoing player can use a Hunter model
		// before Paint refreshes its teammate list. Never light that proxy.
		int team = 0, character = -1;
		short model = 0;
		if (!EntRead(ecx, g_offTeam, &team)) return;
		if (team != 2) {
			if (team == 1) *a = 0.f;
			return;
		}
		if (!SurvivorGlowIdentity(ecx, character, model)
			|| character != target.rawCharacter || model != target.model) {
			*a = 0.f;
			return;
		}
		const int color = target.color;
		if (color >= 0) {
			*r = (float)(color & 0xFF) / 255.f;
			*g = (float)((color >> 8) & 0xFF) / 255.f;
			*b = (float)((color >> 16) & 0xFF) / 255.f;
		}
		// The stock function keeps each survivor glow registered and expresses its
		// LOS/distance/state fade through alpha. Reusing this existing callback is
		// constant work and avoids entity writes or rebuilding CGlowProperty.
		if (g_optSurvivorGlowAlways)
			*a = 1.f;
		return;
	}
}

bool SurvivorGlowUnhook() {
	g_survivorGlowCount = 0;
	bool restored = false;
	if (g_survivorGlowVtable && g_origSurvivorGetGlowColor) {
		void** slot = &g_survivorGlowVtable[kSurvivorGetGlowColorVmt];
		if (PtrCommitted(slot) && *slot == (void*)&Hooked_SurvivorGetGlowColor)
			restored = VtProtectWrite(slot, (void*)g_origSurvivorGetGlowColor, nullptr);
	}
	// If another module chained after us, keep the trampoline alive; our empty
	// cache makes the callback a transparent pass-through until that chain leaves.
	if (restored || !g_survivorGlowVtable || !PtrCommitted(g_survivorGlowVtable)) {
		g_survivorGlowVtable = nullptr;
		g_origSurvivorGetGlowColor = nullptr;
		return true;
	}
	return false;
}

static bool SurvivorGlowEnsureHook(void* e) {
	if (!e || !EntReadable(e)) return false;
	void** vt = *(void***)e;
	if (!vt || !PtrCommitted(&vt[kSurvivorGetGlowColorVmt])) return false;
	if (g_survivorGlowVtable == vt && g_origSurvivorGetGlowColor) return true;
	if (!SurvivorGlowUnhook()) return false;
	void* original = vt[kSurvivorGetGlowColorVmt];
	if (!original || !IsExec(original)) return false;
	void* prev = nullptr;
	if (!VtProtectWrite(&vt[kSurvivorGetGlowColorVmt], (void*)&Hooked_SurvivorGetGlowColor, &prev))
		return false;
	if (!prev || !IsExec(prev) || prev == (void*)&Hooked_SurvivorGetGlowColor) {
		VtProtectWrite(&vt[kSurvivorGetGlowColorVmt], original, nullptr);
		return false;
	}
	g_survivorGlowVtable = vt;
	g_origSurvivorGetGlowColor = (SurvivorGetGlowColorFn)prev;
	Log("survivor glow color hook installed vt=%p orig=%p slot=%d", vt, prev, kSurvivorGetGlowColorVmt);
	return true;
}

static void SurvivorGlowConfigChanged() {
	g_survivorGlowNextAt = 0;
	if (!SurvivorGlowWanted()) SurvivorGlowUnhook();
	// Renderer Cvars are owned only while Skeeto is actively providing survivor
	// glow behavior. Dropping the last custom color/always-on option restores the
	// exact values captured before Skeeto touched them.
	ClientUxApplyForceCvars(true);
	SaveSettings();
}

void SurvivorGlowApplyColor(int character, int color) {
	g_survivorGlowColor[character] = color;
	SurvivorGlowConfigChanged();
}

void SurvivorGlowToggleAlways() {
	g_optSurvivorGlowAlways = !g_optSurvivorGlowAlways;
	SurvivorGlowConfigChanged();
}

void SurvivorGlowTick(bool force) {
	static bool hookFailLogged = false;
	// Other custom HUDs can enter the shared Paint block while survivor glow is
	// untouched. With no requested colors and no installed hook, there is no
	// state to clear or restore.
	const bool wanted = SurvivorGlowWanted();
	if (!wanted && !g_survivorGlowVtable && !g_origSurvivorGetGlowColor)
		return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame() || EngDrawingLoading() || g_worldHudRealism
		|| !wanted) {
		SurvivorGlowUnhook();
		return;
	}
	const DWORD now = GetTickCount();
	if (!force && g_survivorGlowNextAt && (LONG)(now - g_survivorGlowNextAt) < 0) return;
	g_survivorGlowNextAt = now + 250;
	SurvivorGlowTarget targets[kTeamHudMax];
	int count = 0;
	for (const TeamHudSlot& s : g_teamHudSlots) {
		if (!s.present || s.isLocal || s.dead || s.ent <= 0 || s.ent > 32
			|| s.character < 0 || s.character >= kTeamHudCharMax) continue;
		const int color = g_survivorGlowColor[s.character];
		if (color < 0 && !g_optSurvivorGlowAlways) continue;
		void* pawn = EntGet(s.ent);
		if (!pawn || pawn != s.sampledPawn) continue;
		int team = 0, character = -1;
		short model = 0;
		if (!EntRead(pawn, g_offTeam, &team) || team != 2
			|| !SurvivorGlowIdentity(pawn, character, model)) continue;
		targets[count++] = {pawn, color, character, model};
	}
	if (!count) {
		SurvivorGlowUnhook();
		hookFailLogged = false;
		return;
	}
	if (!SurvivorGlowEnsureHook(targets[0].pawn)) {
		g_survivorGlowCount = 0;
		if (!hookFailLogged) {
			hookFailLogged = true;
			Log("WARN: survivor glow color hook install failed");
		}
		return;
	}
	hookFailLogged = false;
	memcpy(g_survivorGlowTargets, targets, count * sizeof(targets[0]));
	g_survivorGlowCount = count;
}
