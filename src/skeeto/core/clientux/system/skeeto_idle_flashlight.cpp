#include "clientux/system/skeeto_idle_flashlight.h"
#include "shared/skeeto_idle_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>

constexpr int kFCvarDevOnly = (1 << 1);
constexpr int kFCvarHidden = (1 << 4);
constexpr int kFCvarCheat = (1 << 14);
constexpr int kFCvarClientCmdCanExecute = (1 << 30);

void IdleFlashlightSettingsResetDefaults() {
	g_optClientIdleFlashlight = false;
	g_optClientIdleViewRestore = false;
	g_optClientIdlePersonRestore = false;
	g_optClientIdleWepRestore = false;
}

DWORD g_idleSwapHudQuietUntil = 0; // remote listen=0: brief HUD/vgui defer after server idle-swap
int g_idleFlashWantOn = -1;
bool g_idleFlashArmed = false;
DWORD g_idleFlashAt = 0;        // next check due (read only while armed)
DWORD g_idleFlashGiveUpAt = 0;  // stop waiting for a usable own pawn
bool g_idleFlashSent = false;   // the one legit toggle was already issued
bool g_idleFlashCmdReady = false;
bool g_idleFlashSawIdle = false; // observer/not-ours at least once after baseline
bool g_idleFlashBrightHeld = false;
bool g_idleFlashBrightSavedOk = false;
float g_idleFlashBrightSaved = 0.f;
DWORD g_idleFlashBrightAt = 0;
int g_idleFlashLive = -1;
DWORD g_idleFlashLiveAt = 0;
DWORD g_idleFlashMuteUntil = 0;
float g_idleViewAngles[3]{};
bool g_idleViewHaveSnapshot = false;
bool g_idleViewCapturePending = false;
bool g_idleViewArmed = false;
DWORD g_idleViewAt = 0;
DWORD g_idleViewGiveUpAt = 0;
DWORD g_idleViewUntil = 0;
unsigned char g_idleViewWrites = 0;
float g_idleViewLastDSnap = 0.f;
bool g_idleViewHaveLastDSnap = false;
float g_idleViewLive[3]{};      // last look while we were actually playing
bool g_idleViewHaveLive = false;
float g_idleViewBot[3]{};       // camera while observing the idle bot
bool g_idleViewHaveBot = false;
bool g_idleViewFrozen = false;     // idle started: do not overwrite the pre-idle look
bool g_idleViewWasPlaying = false; // need two consecutive playing paints before sample
int g_idleWepWant = 0;          // 1..5 = slot1..slot5; 0 = none
int g_idleWepLive = 0;
int g_idleWepLiveHandle = 0;
bool g_idleWepArmed = false;
bool g_idleWepSawIdle = false;
bool g_idleWepCmdReady = false;
DWORD g_idleWepAt = 0;
DWORD g_idleWepGiveUpAt = 0;
unsigned char g_idleWepSends = 0;

// =============================================================================
// Idle flashlight — the survivor bot that takes over while you idle (Take a Break
// or AFK timeout) often turns the flashlight on and leaves it on when you return.
// Capture your own flashlight state at the moment the bot takes over, then undo
// the bot's change once after takeover with ONE legit toggle (impulse 100).
// No periodic sampling and no entity scans: the baseline is read in the swap event
// (game thread, O(1)) and the only timed work is one bounded, self-terminating
// check after takeover. The toggle runs on the Paint thread.
//
// There was also a local-server branch pinning server cvar sb_flashlight (-1/0/1).
// Removed 2026-09-15: that ConVar is registered in server.dll but no code reads it
// (no accessor call site, only its ctor and atexit dtor thunk), so it cannot change
// bot behavior. Full evidence: archive/运行日志/游戏根目录/game_root_logs_20260915/sb_flashlight_结论.md
// Do not re-add without a reproducible accessor call site in some server.dll.
// =============================================================================
static constexpr int kEfDimLight = 4;                  // EF_DIMLIGHT on the local pawn
static constexpr DWORD kIdleFlashSettleMs = 150;       // let the taken-back pawn settle
static constexpr DWORD kIdleFlashRetryMs = 100;        // re-check period while armed
static constexpr DWORD kIdleFlashWindowMs = 4000;      // remote latency needs a wider window
static constexpr DWORD kIdleFlashLiveSampleMs = 200u;

static void IdleFlashMuteArm(DWORD ms) {
	const DWORD now = GetTickCount();
	const DWORD until = now + ms;
	if (!g_idleFlashMuteUntil || (LONG)(until - g_idleFlashMuteUntil) > 0)
		g_idleFlashMuteUntil = until;
}

// Anything to undo/clear? Keeps the disabled path down to a few compares.
bool IdleFlashlightStateLive() {
	return g_idleFlashArmed || g_idleFlashWantOn >= 0 || g_idleFlashBrightHeld;
}

void IdleFlashlightResetState(const char* why) {
	const bool had = IdleFlashlightStateLive();
	IdleFlashlightBrightRestore(why ? why : "reset");
	g_idleFlashWantOn = -1;
	g_idleFlashArmed = false;
	g_idleFlashAt = 0;
	g_idleFlashGiveUpAt = 0;
	g_idleFlashSent = false;
	g_idleFlashSawIdle = false;
	g_idleFlashLive = -1;
	g_idleFlashLiveAt = 0;
	if (had)
		Log("idle-flashlight: state reset [%s]", why ? why : "?");
}

// Own pawn only. -1 means "not usable right now" — never guess, because a wrong
// read here would toggle a teammate's or an observed entity's flashlight.
// requirePlaying also rejects the moment we are observing instead of playing; the
// baseline read at idle start skips it, because the engine may already be putting
// us into observing our own pawn by the time the swap event arrives.
//
// Order matters: the observer-mode check is what the post-takeover retry keeps
// hitting, so it runs BEFORE EngPlayerInfo. That keeps the whole retry path down to
// EngLocal + EntGet + one int read — no PlayerInfo fill per attempt.
static int IdleFlashlightReadOwn(bool requirePlaying) {
	if (g_offEffects < 0 || g_offEffects > 0x4000) return -1;
	if (g_localUserId <= 0) return -1;
	const int local = EngLocal();
	if (local < 1) return -1;
	void* e = EntGet(local);
	if (!EntReadable(e)) return -1;
	if (requirePlaying && g_offObserverMode >= 0 && g_offObserverMode <= 0x4000) {
		const int* po = (const int*)((const uint8_t*)e + g_offObserverMode);
		if (PtrCommitted(po) && *po != 0) return -1;
	}
	// Ownership check before acting: a read-only offset probe above is harmless on
	// a wrong entity, but toggling one would not be.
	PlayerInfo pi{};
	if (!EngPlayerInfo(local, &pi) || pi.userid != g_localUserId) return -1;
	const int* pe = (const int*)((const uint8_t*)e + g_offEffects);
	if (!PtrCommitted(pe)) return -1;
	return (*pe & kEfDimLight) ? 1 : 0;
}

// Event side: record only. No cvar write, no ClientCmd, no engine command.
void IdleFlashlightOnSwap(const char* evName, int playerUid, int botUid) {
	if (!g_optClientIdleFlashlight || !SkeetoFeaturesOn()) return;
	if (!evName || (playerUid <= 0 && botUid <= 0)) return;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	if (g_localUserId <= 0 || (playerUid != g_localUserId && botUid != g_localUserId))
		return;
	const bool takeover = (evName[0] == 'b'); // bot_player_replace
	if (!takeover) {
		// Prefer the last playing-frame sample: on remote servers the swap event
		// often lands after the bot has already changed EF_DIMLIGHT.
		if (g_idleFlashLive >= 0)
			g_idleFlashWantOn = g_idleFlashLive;
		else
			g_idleFlashWantOn = IdleFlashlightReadOwn(false);
		g_idleFlashLive = -1;
		g_idleFlashArmed = false;
		g_idleFlashAt = 0;
		g_idleFlashGiveUpAt = 0;
		g_idleFlashSent = false;
		g_idleFlashSawIdle = false;
		if (g_idleFlashWantOn < 0)
			Log("idle-flashlight: baseline unavailable (own pawn not readable)");
		else
			Log("idle-flashlight: baseline want=%d", g_idleFlashWantOn);
		return;
	}
	// Takeover: act once, shortly after the pawn comes back under our control.
	if (g_idleFlashWantOn < 0) return;
	const DWORD now = GetTickCount();
	g_idleFlashArmed = true;
	g_idleFlashAt = now + kIdleFlashSettleMs;
	g_idleFlashGiveUpAt = now + kIdleFlashWindowMs;
	g_idleFlashSent = false;
	// Cover engine sync + our impulse 100 click for the whole restore window.
	IdleFlashMuteArm(kIdleFlashWindowMs + 500u);
}

static void IdleFlashlightClearRestore(const char* why, int have) {
	Log("idle-flashlight: %s want=%d have=%d", why, g_idleFlashWantOn, have);
	IdleFlashlightBrightRestore(why ? why : "clear");
	g_idleFlashWantOn = -1;
	g_idleFlashArmed = false;
	g_idleFlashAt = 0;
	g_idleFlashGiveUpAt = 0;
	g_idleFlashSent = false;
	g_idleFlashSawIdle = false;
	g_idleFlashLive = -1;
	IdleFlashMuteArm(400u);
}

void IdleViewRestoreReset(const char* /*why*/) {
	g_idleViewHaveSnapshot = false;
	g_idleViewCapturePending = false;
	g_idleViewArmed = false;
	g_idleViewAt = g_idleViewGiveUpAt = g_idleViewUntil = 0;
	g_idleViewWrites = 0;
	g_idleViewHaveBot = false;
	g_idleViewHaveLastDSnap = false;
	g_idleViewFrozen = false;
	g_idleViewWasPlaying = false;
}

static bool IdleViewRestoreWanted() {
	return g_optClientIdleViewRestore;
}

static float IdleViewAbsDelta(const float* a, const float* b) {
	float dp = a[0] - b[0];
	float dy = a[1] - b[1];
	while (dy > 180.f) dy -= 360.f;
	while (dy < -180.f) dy += 360.f;
	const float ap = fabsf(dp);
	const float ay = fabsf(dy);
	return ap > ay ? ap : ay;
}

static void IdleViewCopy(float* dst, const float* src) {
	dst[0] = src[0];
	dst[1] = src[1];
	dst[2] = src[2];
}

static bool IdleViewAnglesFinite(const float* a) {
	return a && a[0] == a[0] && a[1] == a[1] && a[2] == a[2]
		&& a[0] > -90.f && a[0] < 90.f;
}

// Engine GetViewAngles during idle/spec is the spectator camera, not the
// pre-idle look. Only sample while the local pawn is actually playing.
static void IdleViewSampleLive() {
	if (!g_engine || EngLocal() <= 0) return;
	float cur[3]{};
	EngGetViewAngles(cur);
	if (!IdleViewAnglesFinite(cur)) return;
	IdleViewCopy(g_idleViewLive, cur);
	g_idleViewHaveLive = true;
}

static void IdleViewCommitLiveSnapshot() {
	if (!g_idleViewHaveLive) return;
	IdleViewCopy(g_idleViewAngles, g_idleViewLive);
	g_idleViewHaveSnapshot = true;
	g_idleViewCapturePending = false;
}

void IdleViewRestoreOnSwap(const char* evName, int playerUid, int botUid) {
	if (!IdleViewRestoreWanted() || !SkeetoFeaturesOn() || !evName) return;
	if (g_localUserId <= 0) RefreshLocalUserId();
	if (g_localUserId <= 0 || (playerUid != g_localUserId && botUid != g_localUserId)) return;
	if (evName[0] != 'b') {
		// Freeze pre-idle look. Never GetViewAngles here: may already be
		// spectator / bot aim by the time the swap event arrives.
		IdleViewCommitLiveSnapshot();
		if (!g_idleViewHaveSnapshot)
			g_idleViewCapturePending = true;
		g_idleViewFrozen = true;
		g_idleViewHaveBot = false;
		g_idleViewArmed = false;
		return;
	}
	if (!g_idleViewHaveSnapshot)
		IdleViewCommitLiveSnapshot();
	g_idleViewFrozen = true;
	const DWORD now = GetTickCount();
	g_idleViewArmed = true;
	g_idleViewAt = now + 100u;
	g_idleViewGiveUpAt = now + 2000u;
	g_idleViewUntil = now + 650u;
	g_idleViewWrites = 0;
	g_idleViewHaveLastDSnap = false;
}

static bool IdleViewRestorePlaying() {
	const int local = EngLocal();
	if (local < 1) return false;
	void* e = EntGet(local);
	if (!EntReadable(e)) return false;
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000) {
		const int* o = (const int*)((const uint8_t*)e + g_offObserverMode);
		if (PtrCommitted(o) && *o != 0) return false;
	}
	PlayerInfo pi{};
	return EngPlayerInfo(local, &pi) && g_localUserId > 0 && pi.userid == g_localUserId;
}

// Idle person restore for client 0x6afcccab.
// CAM transitions take the static CInput at client+0x6E2F04 (shoulder path). That cell is a
// link-time pointer to a .data object — not the CreateMove cell at +0x735E3C.
// Paint owns the snapshot; events publish only a bounded transition request.
static std::atomic_int g_idlePersonRequest{0}; // -1 reset, 1 idle, 2 takeover
static bool g_idlePersonHaveLive = false, g_idlePersonFrozen = false;
static bool g_idlePersonThird = false, g_idlePersonHaveSnapshot = false;
static DWORD g_idlePersonSampleAt = 0, g_idlePersonRestoreAt = 0;
static bool g_idlePersonArmed = false;
static const uint8_t* g_idlePersonClient = nullptr;
void IdlePersonRestoreReset() { g_idlePersonRequest.store(-1, std::memory_order_release); }
void IdlePersonRestoreOnSwap(const char* name, int player, int bot) {
	if (!g_optClientIdlePersonRestore || !SkeetoFeaturesOn() || g_localUserId <= 0
		|| (player != g_localUserId && bot != g_localUserId)) return;
	g_idlePersonRequest.store(name[0] == 'b' ? 2 : 1, std::memory_order_release);
}
static void* IdlePersonInput() {
	static bool resolved = false;
	static bool unsupported = false;
	static void** cell = nullptr;
	if (unsupported) return nullptr;
	if (!resolved) {
		const auto base = (const uint8_t*)GetModuleHandleA("client.dll");
		if (!base) return nullptr;
		const auto dos = (const IMAGE_DOS_HEADER*)base;
		if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 4096) {
			unsupported = true;
			Log("idle-person: unsupported native camera; not restored");
			return nullptr;
		}
		const auto nt = (const IMAGE_NT_HEADERS32*)(base + dos->e_lfanew);
		// Native x86 CInput CAM getter/first/third on 4D01ED9F...: getter takes
		// split-screen slot (-1), transitions take no args.
		static const uint8_t getter[] = {0x55,0x8b,0xec,0x56,0x8b,0xf1,0xe8,0x45,0xe6,0x14,0x00};
		static const uint8_t third[] = {0x55,0x8b,0xec,0x83,0xec,0x0c,0x56,0x6a,0xff};
		static const uint8_t first[] = {0x6a,0xff,0xe8,0x39,0x36,0x00,0x00,0x33,0xc9};
		if (nt->Signature == IMAGE_NT_SIGNATURE
			&& nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386
			&& nt->FileHeader.TimeDateStamp == 0x6afcccab && nt->OptionalHeader.SizeOfImage == 0x963000
			&& !memcmp(base + 0x12e0c0, getter, sizeof(getter))
			&& !memcmp(base + 0x12de30, third, sizeof(third))
			&& !memcmp(base + 0x12dea0, first, sizeof(first))) {
			cell = (void**)(base + 0x6e2f04);
			g_idlePersonClient = base;
			resolved = true;
			Log("idle-person: camera ready");
		} else {
			unsupported = true;
			Log("idle-person: unsupported native camera; not restored");
			return nullptr;
		}
	}
	void* input = nullptr;
	return cell && skmem::Copy(&input, cell, sizeof(input)) ? input : nullptr;
}
void IdlePersonRestorePump() {
	if (!g_optClientIdlePersonRestore || !SkeetoFeaturesOn()
		|| !g_paintInGame.load(std::memory_order_relaxed)) {
		g_idlePersonRequest.store(0, std::memory_order_release);
		g_idlePersonHaveLive = g_idlePersonFrozen = g_idlePersonHaveSnapshot = g_idlePersonArmed = false;
		return;
	}
	if (EngDrawingLoading()
		|| g_mapEnterGameThreadResetPending.load(std::memory_order_acquire)) return;
	const int request = g_idlePersonRequest.exchange(0, std::memory_order_acq_rel);
	if (request == -1) {
		g_idlePersonHaveLive = g_idlePersonFrozen = g_idlePersonHaveSnapshot = g_idlePersonArmed = false;
		return;
	}
	const DWORD now = GetTickCount();
	if (request == 1) {
		g_idlePersonFrozen = true;
		g_idlePersonHaveSnapshot = g_idlePersonHaveLive;
		g_idlePersonArmed = false;
		Log("idle-person: idle snapshot third=%d", g_idlePersonThird ? 1 : 0);
	} else if (request == 2) {
		g_idlePersonFrozen = true;
		if (!g_idlePersonHaveSnapshot) g_idlePersonHaveSnapshot = g_idlePersonHaveLive;
		g_idlePersonArmed = g_idlePersonHaveSnapshot;
		g_idlePersonRestoreAt = now + 50u;
		Log("idle-person: takeover armed=%d third=%d",
			g_idlePersonArmed ? 1 : 0, g_idlePersonThird ? 1 : 0);
	}
	if (g_idlePersonSampleAt && (LONG)(now - g_idlePersonSampleAt) < 0) return;
	g_idlePersonSampleAt = now + 50u;
	if (g_idlePersonFrozen && !g_idlePersonArmed) return;
	void* input = IdlePersonInput();
	if (!input || !g_idlePersonClient) return;
	using GetCamera = bool(__thiscall*)(void*, int);
	using SetCamera = void(__thiscall*)(void*);
	const auto base = g_idlePersonClient;
	const bool third = ((GetCamera)(base + 0x12e0c0))(input, -1);
	if (g_idlePersonArmed) {
		if ((LONG)(now - g_idlePersonRestoreAt) < 0) return;
		if (third != g_idlePersonThird)
			((SetCamera)(base + (g_idlePersonThird ? 0x12de30 : 0x12dea0)))(input);
		g_idlePersonArmed = g_idlePersonFrozen = g_idlePersonHaveSnapshot = false;
		Log("idle-person: restored third=%d", g_idlePersonThird ? 1 : 0);
		return;
	}
	if (!IdleViewRestorePlaying() || g_dbgLocalTeam.load(std::memory_order_relaxed) != 2
		|| g_dbgLifeState.load(std::memory_order_relaxed) != 0) return;
	g_idlePersonThird = third;
	g_idlePersonHaveLive = true;
}

static bool IdleViewLocalObserving() {
	const int local = EngLocal();
	if (local < 1) return false;
	void* e = EntGet(local);
	if (!EntReadable(e)) return false;
	if (g_offObserverMode < 0 || g_offObserverMode > 0x4000) return false;
	const int* o = (const int*)((const uint8_t*)e + g_offObserverMode);
	return PtrCommitted(o) && *o != 0;
}

void IdleViewRestorePump() {
	if (!IdleViewRestoreWanted() || !SkeetoFeaturesOn()) {
		if (g_idleViewHaveSnapshot || g_idleViewArmed) IdleViewRestoreReset("off");
		return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)) {
		if (g_idleViewHaveSnapshot || g_idleViewArmed) IdleViewRestoreReset("left-game");
		g_idleViewHaveLive = false;
		g_idleViewWasPlaying = false;
		g_idleViewFrozen = false;
		return;
	}
	if (!g_idleViewArmed) {
		const bool playing = IdleViewRestorePlaying();
		if (!g_idleViewFrozen) {
			if (playing) {
				if (g_idleViewWasPlaying)
					IdleViewSampleLive();
				g_idleViewWasPlaying = true;
			} else {
				g_idleViewWasPlaying = false;
			}
		}
		if (g_idleViewCapturePending && !g_idleViewFrozen && playing) {
			IdleViewSampleLive();
			IdleViewCommitLiveSnapshot();
		}
		if (g_idleViewHaveSnapshot && g_engine && IdleViewLocalObserving()) {
			EngGetViewAngles(g_idleViewBot);
			g_idleViewHaveBot = true;
		}
		return;
	}
	if (!g_idleViewHaveSnapshot) {
		IdleViewCommitLiveSnapshot();
		if (!g_idleViewHaveSnapshot) {
			const DWORD now = GetTickCount();
			if ((LONG)(now - g_idleViewGiveUpAt) >= 0)
				IdleViewRestoreReset("no snapshot");
			return;
		}
	}
	const DWORD now = GetTickCount();
	if (!IdleViewRestorePlaying()) {
		if ((LONG)(now - g_idleViewAt) < 0) return;
		g_idleViewAt = now + 100u;
		if ((LONG)(now - g_idleViewGiveUpAt) >= 0) IdleViewRestoreReset("timeout");
		return;
	}
	if (g_idleViewWrites == 0) {
		if ((LONG)(now - g_idleViewAt) < 0) return;
		EngSetViewAngles(g_idleViewAngles);
		g_idleViewWrites = 1;
		g_idleViewHaveLastDSnap = false;
		return;
	}
	if ((LONG)(now - g_idleViewUntil) >= 0) {
		IdleViewRestoreReset("restored");
		return;
	}

	float current[3]{};
	EngGetViewAngles(current);
	const float dSnap = IdleViewAbsDelta(current, g_idleViewAngles);
	if (g_idleViewHaveLastDSnap) {
		const float inc = dSnap - g_idleViewLastDSnap;
		// Gradual move away from the snapshot is mouse. Stop on same Paint.
		if (inc > 0.4f && inc < 18.f) {
			IdleViewRestoreReset("mouse");
			return;
		}
	}
	g_idleViewLastDSnap = dSnap;
	g_idleViewHaveLastDSnap = true;

	if (dSnap <= 1.f)
		return;

	const float dBot = g_idleViewHaveBot
		? IdleViewAbsDelta(current, g_idleViewBot) : 999.f;
	if (dBot <= 8.f && dSnap >= 20.f && g_idleViewWrites < 2) {
		EngSetViewAngles(g_idleViewAngles);
		++g_idleViewWrites;
		g_idleViewHaveLastDSnap = false;
		return;
	}
	if (dBot > 8.f) {
		IdleViewRestoreReset("view moved after restore");
		return;
	}
}

// Idle weapon slot: snapshot the local pawn's active slot (1=primary .. 5=pills)
// at idle start, then one/two slotN ClientCmds after takeover. No scan.
static int IdleWepSlotFromNetClass(const char* cn) {
	if (!cn || !cn[0]) return 0;
	if (strstr(cn, "Molotov") || strstr(cn, "PipeBomb") || strstr(cn, "Pipebomb")
		|| strstr(cn, "VomitJar") || strstr(cn, "Vomitjar") || strstr(cn, "Bile"))
		return 3;
	if (strstr(cn, "FirstAid") || strstr(cn, "Defibrillator") || strstr(cn, "Defib")
		|| strstr(cn, "UpgradePack") || strstr(cn, "Incendiary") || strstr(cn, "AmmoPack")
		|| strstr(cn, "Explosive"))
		return 4;
	if (strstr(cn, "PainPills") || strstr(cn, "Adrenaline"))
		return 5;
	if (strstr(cn, "Pistol") || strstr(cn, "Magnum") || strstr(cn, "Melee")
		|| strstr(cn, "melee") || strstr(cn, "Chainsaw"))
		return 2;
	if (strstr(cn, "Rifle") || strstr(cn, "SMG") || strstr(cn, "Smg") || strstr(cn, "smg")
		|| strstr(cn, "Shotgun") || strstr(cn, "Sniper") || strstr(cn, "Hunting")
		|| strstr(cn, "Launcher") || strstr(cn, "M60") || strstr(cn, "AK47")
		|| strstr(cn, "Scout") || strstr(cn, "AWP") || strstr(cn, "MP5")
		|| strstr(cn, "SG552") || strstr(cn, "Military") || strstr(cn, "Chrome")
		|| strstr(cn, "Pump") || strstr(cn, "Spas") || strstr(cn, "AutoShot")
		|| strstr(cn, "TerrorGun") || strstr(cn, "SubMachine"))
		return 1;
	return 0;
}

static bool IdleWepLocalObserving(void* e) {
	if (!e) return false;
	if (g_offObserverMode < 0 || g_offObserverMode > 0x4000) return false;
	const int* o = (const int*)((const uint8_t*)e + g_offObserverMode);
	return PtrCommitted(o) && *o != 0;
}

static bool IdleWepLocalIncap(void* e) {
	if (!e) return false;
	if (g_offIsIncapacitated < 0 || g_offIsIncapacitated > 0x4000) return false;
	const unsigned char* p = (const unsigned char*)e + g_offIsIncapacitated;
	return PtrCommitted(p) && *p != 0;
}

static int IdleWepActiveSlotFromPawn(void* e) {
	if (!EntReadable(e) || g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000)
		return 0;
	const int* ph = (const int*)((const uint8_t*)e + g_offActiveWeapon);
	if (!PtrCommitted(ph)) return 0;
	const int h = *ph;
	if (h == g_idleWepLiveHandle && g_idleWepLive > 0)
		return g_idleWepLive;
	if (h == -1 || h == 0) return 0;
	const int idx = EntIndexFromHandle(h);
	if (idx <= 0) return 0;
	const int slot = IdleWepSlotFromNetClass(EntNetClassName(idx));
	g_idleWepLiveHandle = h;
	if (slot > 0) g_idleWepLive = slot;
	return slot;
}

static int IdleWepReadOwnSlot(bool requirePlaying) {
	if (g_localUserId <= 0) return 0;
	const int local = EngLocal();
	if (local < 1) return 0;
	void* e = EntGet(local);
	if (!EntReadable(e)) return 0;
	if (requirePlaying && IdleWepLocalObserving(e)) return 0;
	PlayerInfo pi{};
	if (!EngPlayerInfo(local, &pi) || pi.userid != g_localUserId) return 0;
	return IdleWepActiveSlotFromPawn(e);
}

void IdleWepRestoreReset(const char* /*why*/) {
	g_idleWepWant = 0;
	g_idleWepArmed = false;
	g_idleWepSawIdle = false;
	g_idleWepAt = 0;
	g_idleWepGiveUpAt = 0;
	g_idleWepSends = 0;
}

void IdleWepRestoreOnSwap(const char* evName, int playerUid, int botUid) {
	if (!g_optClientIdleWepRestore || !SkeetoFeaturesOn() || !evName) return;
	if (g_localUserId <= 0) RefreshLocalUserId();
	if (g_localUserId <= 0 || (playerUid != g_localUserId && botUid != g_localUserId))
		return;
	if (evName[0] != 'b') {
		int slot = g_idleWepLive;
		if (slot <= 0) slot = IdleWepReadOwnSlot(false);
		g_idleWepWant = slot;
		g_idleWepArmed = false;
		g_idleWepSawIdle = false;
		g_idleWepSends = 0;
		g_idleWepAt = 0;
		g_idleWepGiveUpAt = 0;
		return;
	}
	if (g_idleWepWant <= 0) return;
	const DWORD now = GetTickCount();
	g_idleWepArmed = true;
	g_idleWepSends = 0;
	g_idleWepAt = now + 100u;
	g_idleWepGiveUpAt = now + 2000u;
}

static void IdleWepEnsureSlotCmd() {
	if (g_idleWepCmdReady) return;
	g_idleWepCmdReady = true;
	UnlockConCommand("slot1", 0, kFCvarClientCmdCanExecute);
	UnlockConCommand("slot2", 0, kFCvarClientCmdCanExecute);
	UnlockConCommand("slot3", 0, kFCvarClientCmdCanExecute);
	UnlockConCommand("slot4", 0, kFCvarClientCmdCanExecute);
	UnlockConCommand("slot5", 0, kFCvarClientCmdCanExecute);
}

void IdleWepRestorePump() {
	if (!g_optClientIdleWepRestore || !SkeetoFeaturesOn()) {
		if (g_idleWepWant || g_idleWepArmed) IdleWepRestoreReset("off");
		g_idleWepLive = 0;
		g_idleWepLiveHandle = 0;
		return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)) {
		if (g_idleWepWant || g_idleWepArmed) IdleWepRestoreReset("left-game");
		g_idleWepLive = 0;
		g_idleWepLiveHandle = 0;
		return;
	}
	if (!g_idleWepArmed) {
		const int local = EngLocal();
		void* e = local > 0 ? EntGet(local) : nullptr;
		const bool playing = EntReadable(e) && !IdleWepLocalObserving(e);
		if (playing) {
			if (g_idleWepWant <= 0) {
				const int slot = IdleWepActiveSlotFromPawn(e);
				if (slot > 0)
					g_idleWepLive = slot;
			}
			if (g_idleWepWant > 0 && g_idleWepSawIdle) {
				const DWORD now = GetTickCount();
				g_idleWepArmed = true;
				g_idleWepSends = 0;
				g_idleWepAt = now + 100u;
				g_idleWepGiveUpAt = now + 2000u;
			}
		} else {
			g_idleWepSawIdle = true;
		}
		if (!g_idleWepArmed)
			return;
	}
	const DWORD now = GetTickCount();
	if ((LONG)(now - g_idleWepAt) < 0) return;
	const int local = EngLocal();
	if (local < 1) {
		g_idleWepAt = now + 100u;
		if ((LONG)(now - g_idleWepGiveUpAt) >= 0) IdleWepRestoreReset("timeout");
		return;
	}
	void* e = EntGet(local);
	if (!EntReadable(e) || IdleWepLocalObserving(e)) {
		g_idleWepAt = now + 100u;
		if ((LONG)(now - g_idleWepGiveUpAt) >= 0) IdleWepRestoreReset("timeout");
		return;
	}
	if (IdleWepLocalIncap(e) && g_idleWepWant != 2) {
		g_idleWepAt = now + 100u;
		if ((LONG)(now - g_idleWepGiveUpAt) >= 0) IdleWepRestoreReset("incap");
		return;
	}
	const int have = IdleWepReadOwnSlot(true);
	if (have == g_idleWepWant && g_idleWepWant > 0) {
		IdleWepRestoreReset("restored");
		return;
	}
	if (g_idleWepSends >= 2) {
		IdleWepRestoreReset("not converged");
		return;
	}
	if (g_idleWepWant < 1 || g_idleWepWant > 5) {
		IdleWepRestoreReset("bad slot");
		return;
	}
	IdleWepEnsureSlotCmd();
	char cmd[8]{};
	cmd[0] = 's'; cmd[1] = 'l'; cmd[2] = 'o'; cmd[3] = 't';
	cmd[4] = (char)('0' + g_idleWepWant);
	cmd[5] = 0;
	EngClientCmd(cmd);
	++g_idleWepSends;
	g_idleWepAt = now + 100u;
	Log("idle-weapon: slot%d have=%d send=%d", g_idleWepWant, have, (int)g_idleWepSends);
}

// Brightness hold. When the player left the flashlight OFF we force r_flashlightbrightness
// to 0 for the whole idle window AND through the takeover restore below, because the game
// switches its own flashlight on the instant the player takes back control — releasing the
// brightness any earlier makes that flashlight visible until the toggle lands.
// Written through the console command, the same way the 强制 Cvar page writes this cvar;
// the value is read back once per write and poked directly if the command did not take.
// Paint/game thread only.
void IdleFlashlightBrightWrite(float v) {
	void* var = CvarFind("r_flashlightbrightness");
	if (!var) return;
	// The renderer applies this cvar from its command callback. Always use the
	// same unlock/dispatch route as the proven ClientUx force-cvar module;
	// merely poking ConVar storage changes the displayed value but not the light.
	UnlockConCommand("r_flashlightbrightness",
		kFCvarCheat | kFCvarDevOnly | kFCvarHidden, kFCvarClientCmdCanExecute);
	char cmd[96]{};
	snprintf(cmd, sizeof(cmd), "r_flashlightbrightness %.3f", (double)v);
	EngClientCmd(cmd);
	CvarPokeFloatValue(var, v);
}

void IdleFlashlightBrightRestore(const char* why) {
	if (!g_idleFlashBrightHeld) return;
	g_idleFlashBrightHeld = false;
	g_idleFlashBrightAt = 0;
	if (g_idleFlashBrightSavedOk && g_run.load(std::memory_order_relaxed)) {
		IdleFlashlightBrightWrite(g_idleFlashBrightSaved);
		Log("idle-flashlight: brightness given back %.2f [%s]",
			(double)g_idleFlashBrightSaved, why ? why : "?");
	}
	g_idleFlashBrightSavedOk = false;
}

static void IdleFlashlightBrightHold() {
	void* var = CvarFind("r_flashlightbrightness");
	if (!var) return;
	int n = 0;
	float f = 0.f;
	if (!g_idleFlashBrightHeld) {
		if (!CvarReadPair(var, &n, &f) || f != f) return;
		g_idleFlashBrightSaved = f;
		g_idleFlashBrightSavedOk = true;
		g_idleFlashBrightHeld = true;
		IdleFlashlightBrightWrite(0.f);
		if (CvarReadPair(var, &n, &f) && f != 0.f)
			CvarPokeFloatValue(var, 0.f); // command refused: write the value directly
		Log("idle-flashlight: brightness held at 0 (was %.2f)", (double)g_idleFlashBrightSaved);
		return;
	}
	// Re-assert at 2 Hz only: the 强制 Cvar page can re-pin this same cvar while we idle.
	const DWORD now = GetTickCount();
	if (g_idleFlashBrightAt && (LONG)(now - g_idleFlashBrightAt) < 0) return;
	g_idleFlashBrightAt = now + 500;
	if (CvarReadPair(var, &n, &f) && f != 0.f) {
		IdleFlashlightBrightWrite(0.f);
		if (CvarReadPair(var, &n, &f) && f != 0.f)
			CvarPokeFloatValue(var, 0.f);
	}
}

// Paint-thread pump. Module closed => a few bool/atomic reads and out.
void IdleFlashlightPump() {
	if (!g_optClientIdleFlashlight || !SkeetoFeaturesOn()) {
		if (IdleFlashlightStateLive())
			IdleFlashlightResetState("opt-off");
		return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)) {
		if (IdleFlashlightStateLive())
			IdleFlashlightResetState("left-game");
		g_idleFlashLive = -1;
		return;
	}
	if (!g_idleFlashArmed) {
		// Keep a playing-frame baseline so idle events on remote servers do not
		// capture the bot's already-changed EF_DIMLIGHT.
		if (g_idleFlashWantOn < 0) {
			const DWORD now = GetTickCount();
			if (!g_idleFlashLiveAt || (LONG)(now - g_idleFlashLiveAt) >= 0) {
				g_idleFlashLiveAt = now + kIdleFlashLiveSampleMs;
				const int live = IdleFlashlightReadOwn(true);
				if (live >= 0)
					g_idleFlashLive = live;
			}
			if (!g_idleFlashBrightHeld)
				return;
		}
		// Hold as soon as baseline says off — do not wait for observer mode.
		// Remote servers often stay "playing" until takeover; delaying the hold
		// until !playing is what lets the takeover flash show at full brightness.
		if (g_idleFlashWantOn == 0)
			IdleFlashlightBrightHold();

		const int on = IdleFlashlightReadOwn(true);
		const bool playing = on >= 0;
		if (!playing) {
			g_idleFlashSawIdle = true;
			return;
		}
		// Playing again. wantOn==0 must keep brightness at 0 until the off
		// toggle lands — restoring here is the remote-server "flash then off".
		if (g_idleFlashBrightHeld && g_idleFlashWantOn != 0)
			IdleFlashlightBrightRestore("playing");
		if (g_idleFlashWantOn >= 0 && g_idleFlashSawIdle) {
			const DWORD now = GetTickCount();
			g_idleFlashArmed = true;
			g_idleFlashAt = now + kIdleFlashSettleMs;
			g_idleFlashGiveUpAt = now + kIdleFlashWindowMs;
			g_idleFlashSent = false;
			IdleFlashMuteArm(kIdleFlashWindowMs + 500u);
		}
		if (!g_idleFlashArmed)
			return;
	}
	// The game switches its own flashlight on at the moment of takeover, so the brightness
	// is NOT given back here: it has to stay at 0 until the state restore below has landed,
	// otherwise the player sees the flashlight blink on and then off again. Every exit path
	// (IdleFlashlightClearRestore / ResetState) hands it back.
	if (g_idleFlashWantOn == 0)
		IdleFlashlightBrightHold();
	const DWORD now = GetTickCount();
	if ((LONG)(now - g_idleFlashAt) < 0) return;
	const int on = IdleFlashlightReadOwn(true);
	if (on < 0) {
		g_idleFlashAt = now + kIdleFlashRetryMs;
		if ((LONG)(now - g_idleFlashGiveUpAt) >= 0)
			IdleFlashlightClearRestore("gave up (pawn not ours)", on);
		return;
	}
	if (on == g_idleFlashWantOn) {
		if (g_idleFlashSent)
			IdleFlashlightClearRestore("restored", on);
		else {
			IdleFlashlightBrightRestore("state already matched");
			g_idleFlashWantOn = -1;
			g_idleFlashArmed = false;
			g_idleFlashAt = 0;
			g_idleFlashSent = false;
			g_idleFlashSawIdle = false;
			g_idleFlashLive = -1;
			IdleFlashMuteArm(400u);
		}
		return;
	}
	if (g_idleFlashSent) {
		// One toggle already out. On remote servers EF_DIMLIGHT often lags the
		// impulse by more than one retry — keep waiting inside the window.
		// Never send a second toggle: a stale read would double-flip.
		g_idleFlashAt = now + kIdleFlashRetryMs;
		if ((LONG)(now - g_idleFlashGiveUpAt) >= 0)
			IdleFlashlightClearRestore("not converged, left as is", on);
		return;
	}
	if (!g_idleFlashCmdReady) {
		g_idleFlashCmdReady = true;
		UnlockConCommand("impulse", 0, kFCvarClientCmdCanExecute);
	}
	g_idleFlashSent = true;
	g_idleFlashAt = now + kIdleFlashRetryMs;
	IdleFlashMuteArm(800u);
	EngClientCmd("impulse 100");
	Log("idle-flashlight: one toggle want=%d have=%d", g_idleFlashWantOn, on);
}

static void IdleSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f, "client_idle_flashlight=%d\n", g_optClientIdleFlashlight ? 1 : 0);
	fprintf(f, "client_idle_view_restore=%d\n", g_optClientIdleViewRestore ? 1 : 0);
	fprintf(f, "client_idle_person_restore=%d\n", g_optClientIdlePersonRestore ? 1 : 0);
	fprintf(f, "client_idle_weapon_restore=%d\n", g_optClientIdleWepRestore ? 1 : 0);
}
static void IdleSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "client_idle_flashlight") && sscanf(value, "%d", &v) == 1)
		g_optClientIdleFlashlight = v != 0;
	else if (!_stricmp(key, "client_idle_view_restore") && sscanf(value, "%d", &v) == 1)
		g_optClientIdleViewRestore = v != 0;
	else if (!_stricmp(key, "client_idle_person_restore") && sscanf(value, "%d", &v) == 1)
		g_optClientIdlePersonRestore = v != 0;
	else if (!_stricmp(key, "client_idle_weapon_restore") && sscanf(value, "%d", &v) == 1)
		g_optClientIdleWepRestore = v != 0;
}
struct IdleSettingsReg {
	IdleSettingsReg() {
		SkeetoSettingsRegister({ "idle_flashlight", &IdleSettingsSave, &IdleSettingsLoad, &IdleFlashlightSettingsResetDefaults });
	}
};
static IdleSettingsReg g_idleSettingsReg;
