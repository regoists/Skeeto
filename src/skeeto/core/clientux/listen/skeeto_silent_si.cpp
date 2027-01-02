#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/engine/skeeto_netvars.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/skeeto_infected_portrait.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "bus/helpers/skeeto_memread.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_status_fonts.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/helpers/skeeto_engine_sound.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

SilentSiSettings g_silentSiSettings{};

bool g_optClientSiSpawnHud = false;
bool g_optClientSiProximityHud = false;
int g_siWarnStyle = 0; // 0=text, 1=transparent SI icon
bool g_siWarnAbs = false;
int g_siWarnAlign = 4; // 上中，与其它 HUD 的标准布局语义一致
int g_siWarnOffX = 0;
int g_siWarnOffY = 72;
int g_siWarnScale = 100;

static SurfOwnedHudFont hudLayoutFontSlot;
static SurfOwnedHudFont siWarnIconFontSlot;

// Local-only fallback for the long-standing silent-SI edge case. Event callbacks
// only enqueue userids; this bounded player-slot sampler and engine sound call run
// on the established Paint/game thread.
static constexpr DWORD kSilentSiScanMs = 100u;
static constexpr DWORD kSilentSiCooldownMs = 4000u;
static constexpr DWORD kSilentSiPendingMs = 1500u;
static constexpr float kSilentSiTriggerDistSq = 300.f * 300.f;
static constexpr float kSilentSiRearmDistSq = 400.f * 400.f;
static constexpr int kSilentSiPendingCap = 8;

struct SilentSiSlot {
	void* entity = nullptr; // identity tag only; never dereferenced after sampling
	int zombieClass = 0;
	bool wasEligible = false;
	bool spawnPending = false;
	bool spawnDone = false;
	bool proximityArmed = true;
	DWORD lastEmitAt = 0;
	DWORD hudUntil = 0;
	bool hudProximity = false;
};

struct SilentSiPendingSpawn {
	int userId = 0;
	DWORD queuedAt = 0;
};

static SilentSiSlot g_silentSiSlots[33]{};
static SilentSiPendingSpawn g_silentSiPending[kSilentSiPendingCap]{};
static int g_silentSiPendingCount = 0;
static DWORD g_silentSiScanAt = 0;
static DWORD g_silentSiPrepareRetryAt = 0;
static DWORD g_silentSiTestAt = 0;
static bool g_silentSiSuppressExistingOnce = false;
static bool g_silentSiSoundsPrepared = false;
static int g_silentSiSoundsPreparedMode = -1; // which source the precache above belongs to

static const char* const kSilentSiClassSound[7] = {
	nullptr,
	"player/smoker/voice/alert/smoker_alert_01.wav",
	"player/boomer/voice/alert/male_boomer_alert_04.wav",
	"player/hunter/voice/alert/hunter_alert_01.wav",
	"player/spitter/voice/alert/spitter_alert_01.wav",
	"player/jockey/voice/alert/jockey_02.wav",
	"player/charger/voice/alert/charger_alert_01.wav",
};
static const char* const kSilentSiFemaleBoomerSound =
	"player/boomer/voice/alert/female_boomer_alert_04.wav";
// Source option 1: vanilla spawn music. The "s" variants are the alternate stingers; the
// first file of each pair is the one used here (mono 44.1 kHz, same format as the alerts).
static const char* const kSilentSiMusicSound[7] = {
	nullptr,
	"music/bacteria/smokerbacteria.wav",
	"music/bacteria/boomerbacteria.wav",
	"music/bacteria/hunterbacteria.wav",
	"music/bacteria/spitterbacteria.wav",
	"music/bacteria/jockeybacteria.wav",
	"music/bacteria/chargerbacteria.wav",
};

static const char* SilentSiClassName(int zombieClass) {
	switch (zombieClass) {
	case 1: return "smoker";
	case 2: return "boomer";
	case 3: return "hunter";
	case 4: return "spitter";
	case 5: return "jockey";
	case 6: return "charger";
	default: return "unknown";
	}
}

static const char* SilentSiPickSound(int zombieClass, void* entity) {
	if (zombieClass < 1 || zombieClass > 6) return nullptr;
	if (g_silentSiSettings.source == 1)
		return kSilentSiMusicSound[zombieClass];
	if (zombieClass == 2 && entity && g_offModelIndex >= 0 && g_offModelIndex <= 0x4000) {
		const int modelIndex = *(const int*)((const uint8_t*)entity + g_offModelIndex);
		const char* model = ClientModelName(modelIndex);
		if (model && (strstr(model, "boomette") || strstr(model, "female_boomer")))
			return kSilentSiFemaleBoomerSound;
	}
	return kSilentSiClassSound[zombieClass];
}

static bool SilentSiPrepareSounds() {
	if (g_silentSiSoundsPrepared && g_silentSiSoundsPreparedMode == g_silentSiSettings.source)
		return true;
	if (!g_engineSound || !IfaceAlive(g_engineSound)) return false;
	using IsPrecachedFn = bool(__thiscall*)(void*, const char*);
	using PrecacheFn = bool(__thiscall*)(void*, const char*, bool, bool);
	auto isPrecached = (IsPrecachedFn)VGet(g_engineSound, 1);
	auto precache = (PrecacheFn)VGet(g_engineSound, 0);
	if (!isPrecached || !precache || !IsExec((void*)isPrecached) || !IsExec((void*)precache)) return false;
	bool ok = true;
	auto want = [&](const char* sample) {
		if (!sample || !sample[0]) return false;
		if (isPrecached(g_engineSound, sample)) return true;
		if (precache(g_engineSound, sample, false, false)) return true;
		ok = false;
		return false;
	};
	if (g_silentSiSettings.source == 1) {
		for (int i = 1; i <= 6; ++i) {
			if (!want(kSilentSiMusicSound[i])) want(kSilentSiClassSound[i]);
		}
	} else {
		for (int i = 1; i <= 6; ++i) want(kSilentSiClassSound[i]);
		want(kSilentSiFemaleBoomerSound);
	}
	if (!ok) return false;
	g_silentSiSoundsPreparedMode = g_silentSiSettings.source;
	g_silentSiSoundsPrepared = true;
	return true;
}

static int SilentSiEmit(int index, const char* sample, const float origin[3]) {
	if (!g_silentSiSoundsPrepared) return -1;
	return EngEmitLocalSpatialVoice(index, sample, origin);
}

void SilentSiClear(bool suppressExisting) {
	memset(g_silentSiSlots, 0, sizeof(g_silentSiSlots));
	memset(g_silentSiPending, 0, sizeof(g_silentSiPending));
	g_silentSiPendingCount = 0;
	g_silentSiScanAt = 0;
	g_silentSiTestAt = 0;
	g_silentSiSuppressExistingOnce = suppressExisting;
}

void SilentSiOnLevelInit() {
	g_silentSiSoundsPrepared = false;
	SilentSiClear();
	if (g_silentSiSettings.enabled) SilentSiPrepareSounds();
}

void SilentSiToggle() {
	g_silentSiSettings.enabled = !g_silentSiSettings.enabled;
	SilentSiClear(g_silentSiSettings.enabled && EngInGame());
	g_silentSiSoundsPreparedMode = -1;
	if (g_silentSiSettings.enabled && SilentSiPrepareSounds() && EngInGame())
		g_silentSiTestAt = GetTickCount() + 450u;
}

void SilentSiToggleProximity() {
	g_silentSiSettings.proximity = !g_silentSiSettings.proximity;
	for (int i = 1; i <= 32; ++i) {
		g_silentSiSlots[i].proximityArmed = true;
		g_silentSiSlots[i].lastEmitAt = 0;
	}
}

void SilentSiCycleSource() {
	g_silentSiSettings.source = (g_silentSiSettings.source + 1) % 2;
	g_silentSiSoundsPreparedMode = -1;
	SilentSiPrepareSounds();
	if (g_silentSiSettings.enabled && EngInGame())
		g_silentSiTestAt = GetTickCount() + 450u;
}

void SilentSiOnPlayerSpawn(void* ev) {
	if (!ev || !g_silentSiSettings.enabled || !SkeetoFeaturesOn()) return;
	const int userId = EvInt(ev, "userid", 0);
	if (userId <= 0) return;
	const DWORD now = GetTickCount();
	for (int i = 0; i < g_silentSiPendingCount; ++i) {
		if (g_silentSiPending[i].userId == userId) {
			g_silentSiPending[i].queuedAt = now;
			return;
		}
	}
	if (g_silentSiPendingCount >= kSilentSiPendingCap) {
		memmove(&g_silentSiPending[0], &g_silentSiPending[1],
			sizeof(g_silentSiPending[0]) * (kSilentSiPendingCap - 1));
		g_silentSiPendingCount = kSilentSiPendingCap - 1;
	}
	g_silentSiPending[g_silentSiPendingCount++] = { userId, now };
}

static void SilentSiRemovePending(int index) {
	if (index < 0 || index >= g_silentSiPendingCount) return;
	if (index + 1 < g_silentSiPendingCount) {
		memmove(&g_silentSiPending[index], &g_silentSiPending[index + 1],
			sizeof(g_silentSiPending[0]) * (g_silentSiPendingCount - index - 1));
	}
	--g_silentSiPendingCount;
}

static void SilentSiResolvePending(DWORD now) {
	int attempts = 0;
	for (int i = 0; i < g_silentSiPendingCount && attempts < 2;) {
		++attempts;
		const int entIndex = EngPlayerForUserID(g_silentSiPending[i].userId);
		if (entIndex > 0 && entIndex <= 32) {
			g_silentSiSlots[entIndex] = {};
			g_silentSiSlots[entIndex].spawnPending = true;
			g_silentSiSlots[entIndex].proximityArmed = true;
			SilentSiRemovePending(i);
			continue;
		}
		if ((DWORD)(now - g_silentSiPending[i].queuedAt) >= kSilentSiPendingMs) {
			SilentSiRemovePending(i);
			continue;
		}
		++i;
	}
}

bool SilentSiPlayerSpanReadable(void* entity) {
	if (!entity) return false;
	size_t need = (size_t)g_offOrigin + sizeof(float) * 3;
	auto include = [&](int offset, size_t bytes) {
		if (offset < 0) return;
		const size_t end = (size_t)offset + bytes;
		if (end > need) need = end;
	};
	include(g_offTeam, sizeof(int));
	include(g_offLifeState, sizeof(uint8_t));
	include(g_offZombieClass, sizeof(int));
	include(g_offIsGhost, sizeof(uint8_t));
	if (g_offModelIndex >= 0 && g_offModelIndex <= 0x4000)
		include(g_offModelIndex, sizeof(int));
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000)
		include(g_offObserverMode, sizeof(int));
	return skmem::SpanProbeAt(entity, need, (uintptr_t)_ReturnAddress());
}

static bool SilentSiLocalOrigin(float out[3]) {
	if (!out || !g_engine || !g_entlist || !EngInGame()) return false;
	if (g_offTeam < 0 || g_offTeam > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offOrigin < 0 || g_offOrigin > 0x4000) return false;
	const int local = EngLocal();
	if (local <= 0 || local > 32) return false;
	void* me = EntGet(local);
	if (!SilentSiPlayerSpanReadable(me)) return false;
	const int* team = (const int*)((const uint8_t*)me + g_offTeam);
	const uint8_t* life = (const uint8_t*)me + g_offLifeState;
	const float* origin = (const float*)((const uint8_t*)me + g_offOrigin);
	if (*team != 2 || *life != 0) return false;
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000) {
		const int* observer = (const int*)((const uint8_t*)me + g_offObserverMode);
		if (*observer != 0) return false;
	}
	out[0] = origin[0]; out[1] = origin[1]; out[2] = origin[2];
	return true;
}

void SilentSiTick() {
	if (!g_silentSiSettings.enabled || !SkeetoFeaturesOn()) return;
	const DWORD now = GetTickCount();
	// LevelInit can run before IEngineSound is ready. Retry preparation from the
	// game-thread tick so an enabled source does not remain permanently
	// silent after that one early failure.
	if (!g_silentSiSoundsPrepared && (!g_silentSiPrepareRetryAt
		|| (LONG)(now - g_silentSiPrepareRetryAt) >= 0)) {
		g_silentSiPrepareRetryAt = now + 1000u;
		(void)SilentSiPrepareSounds();
	}
	if (g_silentSiScanAt && (DWORD)(now - g_silentSiScanAt) < kSilentSiScanMs) return;
	g_silentSiScanAt = now;
	if (!g_engineSound || !g_entlist || !g_engine) return;
	if (g_offTeam < 0 || g_offTeam > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offZombieClass < 0 || g_offZombieClass > 0x4000
		|| g_offIsGhost < 0 || g_offIsGhost > 0x4000
		|| g_offOrigin < 0 || g_offOrigin > 0x4000) return;
	float localOrigin[3]{};
	if (!SilentSiLocalOrigin(localOrigin)) return;
	if (g_silentSiTestAt && (LONG)(now - g_silentSiTestAt) >= 0) {
		g_silentSiTestAt = 0;
		// Check tone for the smoker class, using whichever source is selected.
		const char* probe = SilentSiPickSound(1, nullptr);
		const int guid = SilentSiEmit(EngLocal(), probe, localOrigin);
		Log("silent-si: toggle test smoker=%s guid=%d ok=%d",
			probe ? probe : "?", guid, guid >= 0 ? 1 : 0);
	}
	SilentSiResolvePending(now);

	const bool suppressExisting = g_silentSiSuppressExistingOnce;
	bool attemptedThisScan = false;
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!SilentSiPlayerSpanReadable(e)) {
			g_silentSiSlots[i] = {};
			continue;
		}
		const int* team = (const int*)((const uint8_t*)e + g_offTeam);
		const uint8_t* life = (const uint8_t*)e + g_offLifeState;
		const int* zombieClass = (const int*)((const uint8_t*)e + g_offZombieClass);
		const uint8_t* ghost = (const uint8_t*)e + g_offIsGhost;
		const float* origin = (const float*)((const uint8_t*)e + g_offOrigin);
		const int zc = *zombieClass;
		const bool eligible = *team == 3 && *life == 0 && *ghost == 0 && zc >= 1 && zc <= 6;
		SilentSiSlot& slot = g_silentSiSlots[i];
		if (slot.entity != e || slot.zombieClass != zc) {
			slot = {};
			slot.entity = e;
			slot.zombieClass = zc;
			slot.proximityArmed = true;
			if (eligible) slot.spawnPending = true;
		} else if (eligible && !slot.wasEligible) {
			slot.spawnPending = true;
			slot.spawnDone = false;
			slot.proximityArmed = true;
		}
		slot.wasEligible = eligible;
		if (!eligible) continue;

		float distSq = -1.f;
		if (g_silentSiSettings.proximity || g_optClientSiProximityHud) {
			const float dx = origin[0] - localOrigin[0];
			const float dy = origin[1] - localOrigin[1];
			const float dz = origin[2] - localOrigin[2];
			 distSq = dx * dx + dy * dy + dz * dz;
		}
		if (g_optClientSiProximityHud && distSq >= 0.f) {
			if (distSq <= kSilentSiTriggerDistSq) {
				slot.hudUntil = now + 220u;
				slot.hudProximity = true;
			} else if (slot.hudProximity && distSq >= kSilentSiRearmDistSq) {
				slot.hudUntil = 0;
				slot.hudProximity = false;
			}
		}
		if (suppressExisting) {
			slot.spawnPending = false;
			slot.spawnDone = true;
			slot.proximityArmed = !g_silentSiSettings.proximity
				|| distSq > kSilentSiTriggerDistSq;
			continue;
		}

		if (g_silentSiSettings.proximity && !slot.proximityArmed
			&& distSq >= kSilentSiRearmDistSq)
			slot.proximityArmed = true;
		if (attemptedThisScan) continue;

		bool shouldEmit = false;
		const char* reason = nullptr;
		if (slot.spawnPending && !slot.spawnDone) {
			shouldEmit = true;
			reason = "spawn";
			slot.spawnPending = false;
			slot.spawnDone = true;
		} else if (g_silentSiSettings.proximity && slot.proximityArmed
			&& distSq <= kSilentSiTriggerDistSq
			&& (!slot.lastEmitAt || (DWORD)(now - slot.lastEmitAt) >= kSilentSiCooldownMs)) {
			shouldEmit = true;
			reason = "proximity";
		}
		if (!shouldEmit) continue;

		attemptedThisScan = true;
		const char* sample = SilentSiPickSound(zc, e);
		const int guid = SilentSiEmit(i, sample, origin);
		const bool emitted = guid >= 0;
		if ((strcmp(reason, "spawn") == 0 && g_optClientSiSpawnHud)
			|| (strcmp(reason, "proximity") == 0 && g_optClientSiProximityHud)) {
			slot.hudUntil = now + (strcmp(reason, "spawn") == 0 ? 2600u : 1800u);
			slot.hudProximity = strcmp(reason, "proximity") == 0;
		}
		if (!strcmp(reason, "proximity")
			|| (g_silentSiSettings.proximity && distSq <= kSilentSiTriggerDistSq))
			slot.lastEmitAt = now;
		if (g_silentSiSettings.proximity && distSq <= kSilentSiTriggerDistSq)
			slot.proximityArmed = false;
		Log("silent-si: %s %s ent=%d distance2=%.0f sample=%s guid=%d ok=%d",
			reason, SilentSiClassName(zc), i, distSq, sample ? sample : "-", guid, emitted ? 1 : 0);
	}
	g_silentSiSuppressExistingOnce = false;
}

void SilentSiDrawWarningIcon(int zc, bool /*proximity*/, int cx, int cy, int scale, int alpha,
	COLORREF colorOverride) {
	const int tex = HudBindInfectedPortrait(zc);
	if (tex < 0) return; // Both callers keep their text label.
	const int size = HudScalePx(44, scale);
	const int x = cx - size / 2, y = cy - size / 2;
	const COLORREF tint = colorOverride == CLR_INVALID ? RGB(255, 255, 255) : colorOverride;
	SurfColor(GetRValue(tint), GetGValue(tint), GetBValue(tint), alpha);
	SurfDrawTextured(x, y, x + size, y + size, tex);
}

static constexpr const wchar_t* kWarnNames[] = {
	L"", L"SMOKER", L"BOOMER", L"HUNTER", L"SPITTER", L"JOCKEY", L"CHARGER"
};

static void SilentSiDrawWarningBadge(int zc, bool proximity, int x, int y, int w, int h,
	int sc, unsigned long font, int nameW, int mark, int alpha) {
	static constexpr COLORREF colors[] = {
		0, RGB(207, 219, 133), RGB(255, 206, 76), RGB(113, 190, 255),
		RGB(148, 239, 95), RGB(255, 111, 175), RGB(255, 99, 84)
	};
	const COLORREF ink = colors[zc];
	const COLORREF accent = proximity ? RGB(255, 94, 78) : ink;
	const int pad = HudScalePx(6, sc);
	skfinish::Plate(x, y, w, h, accent, alpha * (proximity ? 165 : 115) / 255);
	if (g_siWarnStyle) {
		SilentSiDrawWarningIcon(zc, proximity, x + w/2, y + HudScalePx(24, sc), sc, alpha);
		SurfTextAt(font, x + (w - nameW)/2, y + HudScalePx(47, sc), ink, kWarnNames[zc]);
	} else {
		skfinish::Icon(proximity ? skfinish::Mark::Alert : skfinish::Mark::Focus, x + pad, y + (h-mark)/2, mark, accent, alpha);
		SurfTextAt(font, x + pad*2 + mark, y + HudScalePx(4, sc), ink, kWarnNames[zc]);
	}
	// The paired closing marks distinguish nearby SI even without color.
	if (proximity) {
		const int r = x + w - pad, tick = HudScalePx(3, sc);
		SurfColor(255, 94, 78, alpha);
		SurfFill(r-tick, y+pad, r, y+h-pad);
		SurfFill(r-tick*3, y+pad*2, r-tick*2, y+h-pad*2);
	}
}
void ClampSiWarningHud() {
	if (g_siWarnStyle < 0) g_siWarnStyle = 0;
	if (g_siWarnStyle > 1) g_siWarnStyle = 1;
	if (g_siWarnAlign < 0) g_siWarnAlign = 0;
	if (g_siWarnAlign > 5) g_siWarnAlign = 5;
	ClampHudAbsCoord(g_siWarnAbs, &g_siWarnOffX, &g_siWarnOffY,
		(g_siWarnAlign == 4 || g_siWarnAlign == 5) ? -400 : 0,
		(g_siWarnAlign == 4 || g_siWarnAlign == 5) ? 400 : 600);
	g_siWarnScale = HudClampScale(g_siWarnScale);
}

void SilentSiWarningHudPaint() {
	const bool preview = HudMenuPage(kMenuPageSiWarningHud);
	if ((!g_silentSiSettings.enabled && !preview) || (!g_optClientSiSpawnHud && !g_optClientSiProximityHud && !preview)) return;
	const DWORD now = GetTickCount();
	int kind = 0;
	bool nearSi = false;
	for (int i = 1; i <= 32; ++i) {
		auto& slot = g_silentSiSlots[i];
		if (!slot.hudUntil) continue;
		if ((LONG)(now - slot.hudUntil) >= 0) { slot.hudUntil = 0; continue; }
		if (slot.hudProximity ? !g_optClientSiProximityHud : !g_optClientSiSpawnHud) continue;
		if (slot.zombieClass < 1 || slot.zombieClass > 6) continue;
		kind = slot.zombieClass;
		nearSi = slot.hudProximity;
		break;
	}
	const bool sample = !kind;
	if (sample) {
		if (!preview && !HudLayoutPeer(g_silentSiSettings.enabled && (g_optClientSiSpawnHud || g_optClientSiProximityHud), kMenuPageSiWarningHud))
			return;
		kind = 1;
		nearSi = g_optClientSiProximityHud && !g_optClientSiSpawnHud;
	}
	if (!MenuEnsureSurf()) return;
	HudStatusEnsureFont();
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = HudClampScale(g_siWarnScale);
	unsigned long font = 0;
	if (!g_siWarnStyle) {
		if (!g_hudFont) return;
		font = HudAcquireLayoutFont(HudScalePx(22, sc), hudLayoutFontSlot, 800);
		if (!font) font = g_hudFont;
	} else {
		font = HudAcquireLayoutFont(HudScalePx(14, sc), siWarnIconFontSlot, 800);
		if (!font) return;
	}
	// Labels are fixed. A reused Surface font ID can change metrics on a new epoch.
	static int widths[7]{}, widest = 0, measuredEpoch = -1;
	static unsigned long measuredFont = 0;
	const int epoch = SurfUiFontEpoch();
	if (measuredFont != font || measuredEpoch != epoch) {
		measuredFont = font;
		measuredEpoch = epoch;
		widest = 0;
		for (int zc = 1; zc <= 6; ++zc) {
			widths[zc] = SurfTextWFont(font, kWarnNames[zc]);
			if (widths[zc] > widest) widest = widths[zc];
		}
	}
	// Small-scale layouts must leave room for the actual raster, including
	// the 12 px minimum and both proximity ticks beside the longest label.
	const int mark = (std::max)(kSurfOwnedFontMinPx, HudScalePx(20, sc));
	const int pad = HudScalePx(6, sc), ticks = 3 * HudScalePx(3, sc);
	const int inset = g_siWarnStyle ? 2 * (pad + ticks + 1) : 3 * pad + mark + ticks + 1;
	const int panelW = widest + (std::max)(HudScalePx(g_siWarnStyle ? 36 : 51, sc), inset);
	const int line = g_siWarnStyle ? siWarnIconFontSlot.linePx : hudLayoutFontSlot.linePx;
	const int minHeight = HudScalePx(g_siWarnStyle ? 50 : 8, sc) + line;
	const int panelH = (std::max)(HudScalePx(g_siWarnStyle ? 66 : 30, sc), minHeight);
	int x = 0, y = 0;
	ClampSiWarningHud();
	HudFinalizePos(&g_siWarnAbs, &g_siWarnOffX, &g_siWarnOffY, g_siWarnAlign, sw, sh, panelW, panelH, &x, &y);
	SilentSiDrawWarningBadge(kind, nearSi, x, y, panelW, panelH, sc, font, widths[kind], mark, sample ? 190 : 255);
}
