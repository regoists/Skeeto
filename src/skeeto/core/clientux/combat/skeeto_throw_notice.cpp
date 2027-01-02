#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/system/skeeto_bot_names.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "shared/skeeto_animation_clock.h"

#include "clientux/combat/skeeto_throw_notice_externs.h"
#include "clientux/combat/skeeto_throw_voice.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "shared/skeeto_recv_proxy.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_engine_sound.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_snapshot.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "settings/skeeto_hud_visibility.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/skeeto_paint_boundary.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/world.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "clientux/combat/skeeto_style.h"
#include "platform/skeeto_game_files.h"
#include "clientux/system/skeeto_catalog_precache.h"
#include "clientux/system/skeeto_catalog_precache_externs.h"
#include "clientux/system/skeeto_throw_land.h"
#include "clientux/system/skeeto_sound_volume_runtime.h"

#include <cstdio>
#include <cstring>
#include <intrin.h>

// =============================================================================
// Teammate throwable notice HUD — RecvProp queue + custom HUD paint.
// Settings/INI → notice_hud_settings; menu stays on the bus.
// =============================================================================

bool g_optThrowNoticeHud = false;     // actual networked projectiles; bounded recv queue
bool g_throwNoticeHudAbs = false;
int g_throwNoticeHudAlign = 4;
int g_throwNoticeHudOffX = 0;
int g_throwNoticeHudOffY = 108;
struct ThrowNoticeProp { uint8_t* prop = nullptr; RecvVarProxyFn original = nullptr; unsigned kinds = 0; };
static ThrowNoticeProp g_throwNoticeProps[3]{};
static unsigned g_throwNoticePropCount = 0;
static unsigned g_throwNoticeLiveKinds = 0;
static void* g_throwNoticeClasses[3]{};

static int g_throwNoticeUserId = 0;
static int g_throwNoticeKind = 0;
static DWORD g_throwNoticeUntil = 0;
static wchar_t g_throwNoticeName[24]{};

struct ThrowNoticeJob { void* entity; int index, thrower; DWORD at; unsigned voiceSession; };
static std::atomic<unsigned> g_throwVoiceSession{0};
static ThrowNoticeJob g_throwNoticeQueue[32]{};
static unsigned g_throwNoticeQueued = 0;
static SRWLOCK g_throwNoticeLock = SRWLOCK_INIT;
static std::atomic<bool> g_throwNoticeWanted{false};
static std::atomic<bool> g_throwNoticeHooksOn{false};
static unsigned long g_throwNoticeSeen[2048]{};

// =============================================================================
// CF throw voice — replace the local player's own grenade/boomerjar callouts
// with the chosen kill-voice pack. Reuses the recv queue above; no new hook.
// =============================================================================
bool g_optCfThrowVoice = false;
std::atomic<bool> g_cfThrowVoiceReady{false};
static std::atomic<bool> g_cfThrowHookWanted{false};
static DlcFx g_cfThrowFx[3]{};

// Only Paint selects assets or emits sounds. A received projectile belongs
// to the voice selection and player that were active when it was queued.
static std::atomic<skthrowvoice::Gate> g_cfThrowGate{};
static skthrowvoice::Window g_cfThrowWindow;
static int g_cfThrowLocal = 0;

void CfThrowVoiceInvalidate() {
	g_cfThrowGate.store({}, std::memory_order_release);
	g_cfThrowVoiceReady.store(false, std::memory_order_release);
	g_cfThrowWindow = {};
	g_throwVoiceSession.fetch_add(1, std::memory_order_relaxed);
}

static bool CfThrowAssetExists(const char* path) {
	path = NormSoundSample(path);
	if (!path[0] || skthrowvoice::Classify(path)) return false;
	char resource[104]{};
	snprintf(resource, sizeof(resource), "sound/%s", path);
	return DlcGameFileExists(resource);
}

static unsigned CfThrowVoiceRefresh() {
	static unsigned generation = ~0u, epoch = ~0u;
	static char selected[48]{};
	static unsigned available = 0;
	const bool wanted = g_optCfThrowVoice && g_optSound && g_optSfxVol > 0
		&& g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn() && !g_optPauseSampling
		&& g_paintInGame.load(std::memory_order_relaxed) && !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_hudPostMissionQuiet && FeedbackLocalSurvivorActive();
	if (!wanted) return 0;
	const char* id = DlcGetSoundSelected("ci");
	if (!_stricmp(id, "follow")) id = DlcGetSelected("ci");
	const unsigned world = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	const unsigned catalog = DlcCatalogGeneration();
	if (generation == catalog && epoch == world && !_stricmp(selected, id)) return available;
	if (!DlcEngineCatalogReady()) return 0;
	CfThrowVoiceInvalidate();
	generation = catalog; epoch = world;
	strncpy_s(selected, id, _TRUNCATE);
	available = 0;
	static const char* keys[] = {"throw_molotov", "throw_pipe", "throw_vomitjar"};
	for (int i = 0; i < 3; ++i) {
		DlcFx& fx = g_cfThrowFx[i];
		if (!DlcResolveKillVoiceNamed("ci", keys[i], &fx)) continue;
		if (!CfThrowAssetExists(fx.sound)) fx.sound[0] = 0;
		int kept = 0;
		for (int n = 0; n < fx.soundExtraCount; ++n) {
			if (!CfThrowAssetExists(fx.soundExtra[n])) continue;
			if (kept != n) memcpy(fx.soundExtra[kept], fx.soundExtra[n], sizeof(fx.soundExtra[n]));
			++kept;
		}
		fx.soundExtraCount = kept;
		if (fx.sound[0] || kept) available |= 1u << i;
	}
	return available;
}

bool CfThrowVoiceHooksWanted() {
	return g_cfThrowHookWanted.load(std::memory_order_acquire)
		&& g_run.load(std::memory_order_relaxed);
}

bool CfThrowVoiceMuteVanilla(int emitter, int speaker, const char* sample, int flags) {
	const auto gate = g_cfThrowGate.load(std::memory_order_acquire);
	return gate.matches(emitter, speaker, sample, flags)
		&& gate.epoch == g_feedbackQueueEpoch.load(std::memory_order_relaxed)
		&& emitter == g_dbgLocalEnt.load(std::memory_order_relaxed)
		&& g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn() && FeedbackLocalSurvivorActive();
}

static void CfThrowVoicePublish(int local, int kind, unsigned available, DWORD now) {
	g_cfThrowWindow.observe(kind, available, now);
	g_cfThrowGate.store({g_feedbackQueueEpoch.load(std::memory_order_relaxed),
		static_cast<unsigned short>(local), static_cast<unsigned short>(g_cfThrowWindow.mask)},
		std::memory_order_release);
}

static void CfThrowVoiceOnProjectile(const ThrowNoticeJob& job, int kind, unsigned available, DWORD now) {
	if (!(available & skthrowvoice::Mask(kind))
		|| job.voiceSession != g_throwVoiceSession.load(std::memory_order_relaxed)) return;
	char sample[96]{};
	if (DlcPickSound(&g_cfThrowFx[kind - 1], sample, sizeof(sample))
		&& EngEmitLocalSfx(NormSoundSample(sample), static_cast<float>(g_optSfxVol) / 100.f))
		CfThrowVoicePublish(g_cfThrowLocal, kind, available, now);
	else
		CfThrowVoiceInvalidate(); // allow any still-pending stock line on dispatch failure
}

void ThrowNoticeHudClear() {
	g_throwNoticeUserId = 0;
	g_throwNoticeKind = 0;
	g_throwNoticeUntil = 0;
	g_throwNoticeName[0] = 0;
}

bool ThrowNoticeHudFlashActive(DWORD now) {
	return g_optThrowNoticeHud && g_throwNoticeUntil != 0 && now < g_throwNoticeUntil;
}

static void ThrowNoticeRecv(const void* data, void* entity, void* out) {
	const auto* value = static_cast<const RecvProxyDataPod*>(data);
	unsigned i = 0;
	for (; i < g_throwNoticePropCount; ++i)
		if (g_throwNoticeProps[i].prop == value->recvProp)
			break;
	if (i == g_throwNoticePropCount) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return;
	}
	g_throwNoticeProps[i].original(data, entity, out);
	if (!g_throwNoticeWanted.load(std::memory_order_acquire))
		return;
	int thrower = 0;
	memcpy(&thrower, out, sizeof(thrower));
	const int player = thrower & 0xfff;
	if (player < 1 || player > 32 || value->objectId <= 0 || value->objectId >= 2048)
		return;
	if (!TryAcquireSRWLockExclusive(&g_throwNoticeLock))
		return;
	if (!g_throwNoticeWanted.load(std::memory_order_acquire)) {
		ReleaseSRWLockExclusive(&g_throwNoticeLock);
		return;
	}
	if (g_throwNoticeQueued < _countof(g_throwNoticeQueue))
		g_throwNoticeQueue[g_throwNoticeQueued++] = {entity, value->objectId, thrower, GetTickCount(),
			g_throwVoiceSession.load(std::memory_order_relaxed)};
	ReleaseSRWLockExclusive(&g_throwNoticeLock);
}

static void ThrowNoticePatch(bool wanted) {
	if (g_throwNoticeHooksOn.load(std::memory_order_relaxed) == wanted)
		return;
	g_throwNoticeWanted.store(false, std::memory_order_release);
	g_throwNoticeLiveKinds = 0;
	for (unsigned i = 0; i < g_throwNoticePropCount; ++i) {
		auto& prop = g_throwNoticeProps[i];
		auto* slot = reinterpret_cast<PVOID volatile*>(prop.prop + 0x20);
		void* expected = wanted ? reinterpret_cast<void*>(prop.original) : reinterpret_cast<void*>(&ThrowNoticeRecv);
		void* replacement = wanted ? reinterpret_cast<void*>(&ThrowNoticeRecv) : reinterpret_cast<void*>(prop.original);
		if (InterlockedCompareExchangePointer(slot, replacement, expected) != expected)
			skmem::NoteFault((uintptr_t)_ReturnAddress());
		else if (wanted)
			g_throwNoticeLiveKinds |= prop.kinds;
	}
	g_throwNoticeHooksOn = wanted;
}

static void ThrowNoticeConfigure(bool wanted) {
	if (wanted == g_throwNoticeHooksOn.load(std::memory_order_relaxed))
		return;
	ThrowNoticePatch(wanted);
	AcquireSRWLockExclusive(&g_throwNoticeLock);
	g_throwNoticeQueued = 0;
	ReleaseSRWLockExclusive(&g_throwNoticeLock);
	memset(g_throwNoticeSeen, 0, sizeof(g_throwNoticeSeen));
	ThrowNoticeHudClear();
	g_throwNoticeWanted.store(wanted, std::memory_order_release);
}

void ThrowNoticeHudResetProjectiles() {
	// Toggling only the teammate HUD must not discard or re-arm a local throw.
	if (g_optCfThrowVoice && CfThrowVoiceHooksWanted()) return;
	AcquireSRWLockExclusive(&g_throwNoticeLock);
	g_throwNoticeQueued = 0;
	ReleaseSRWLockExclusive(&g_throwNoticeLock);
	memset(g_throwNoticeSeen, 0, sizeof(g_throwNoticeSeen));
}

void ThrowNoticeRestoreProxy() {
	g_cfThrowGate.store({}, std::memory_order_release);
	ThrowNoticePatch(false);
}

void ThrowNoticeOnClientClass(ClientClass* cc) {
	if (!cc || !cc->name || !cc->table)
		return;
	static const char* const projectileNames[] = {"CMolotovProjectile", "CPipeBombProjectile", "CVomitJarProjectile"};
	for (int k = 0; k < 3; ++k) {
		if (strcmp(cc->name, projectileNames[k]) != 0)
			continue;
		g_throwNoticeClasses[k] = cc;
		uint8_t* prop = FindRecvProp(cc->table, "m_hThrower");
		if (!prop)
			continue;
		unsigned n = 0;
		for (; n < g_throwNoticePropCount; ++n)
			if (g_throwNoticeProps[n].prop == prop)
				break;
		if (n == g_throwNoticePropCount && n < 3) {
			auto original = *reinterpret_cast<RecvVarProxyFn*>(prop + 0x20);
			if (IsExec(reinterpret_cast<void*>(original)))
				g_throwNoticeProps[g_throwNoticePropCount++] = {prop, original};
		}
		// The three classes can share one inherited m_hThrower property.
		if (n < g_throwNoticePropCount) g_throwNoticeProps[n].kinds |= 1u << k;
		break;
	}
}

void ThrowNoticeHudPump() {
	// A stock-sound hook can be live even without the separate local SFX interface.
	unsigned resources = CfThrowVoiceRefresh();
	if (resources && !EngLocalSfxAvailable()) resources = 0;
	const bool baseLive = SkeetoFeaturesOn() && g_run.load(std::memory_order_relaxed)
		&& g_paintInGame.load(std::memory_order_relaxed) && !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_hudPostMissionQuiet;
	const bool wanted = ((g_optThrowNoticeHud && baseLive) || resources);
	ThrowNoticeConfigure(wanted);
	const unsigned available = resources & g_throwNoticeLiveKinds;
	g_cfThrowHookWanted.store(available != 0, std::memory_order_release);
	const bool voiceReady = available && SoundVolumeHooksLive();
	const int local = voiceReady ? g_dbgLocalEnt.load(std::memory_order_relaxed) : 0;
	if (local != g_cfThrowLocal) {
		CfThrowVoiceInvalidate();
		g_cfThrowLocal = local;
	}
	g_cfThrowVoiceReady.store(voiceReady, std::memory_order_release);
	g_throwNoticeWanted.store(wanted, std::memory_order_release);
	if (local > 0) {
		void* pawn = nullptr;
		int handle = 0;
		const int kind = ClientUxLocalThrowableKind(&pawn, &handle);
		CfThrowVoicePublish(local, kind, available, GetTickCount());
	}
	if (!wanted) return;
	ThrowNoticeJob jobs[32];
	unsigned count = 0;
	if (!TryAcquireSRWLockExclusive(&g_throwNoticeLock))
		return;
	count = g_throwNoticeQueued;
	memcpy(jobs, g_throwNoticeQueue, count * sizeof(jobs[0]));
	g_throwNoticeQueued = 0;
	ReleaseSRWLockExclusive(&g_throwNoticeLock);
	const DWORD now = GetTickCount();
	for (unsigned i = 0; i < count; ++i) {
		const auto& job = jobs[i];
		if (now - job.at > 1000u)
			continue;
		void* current = EntGet(job.index);
		if (current != job.entity)
			continue;
		void* clientClass = EntClientClass(job.index);
		int kind = 0;
		if (!clientClass)
			continue;
		for (int k = 0; k < 3; ++k)
			if (clientClass == g_throwNoticeClasses[k]) {
				kind = k + 1;
				break;
			}
		if (!kind)
			continue;
		const unsigned handle = static_cast<unsigned>(EntGetRefHandle(current));
		if ((handle & 0xfff) != unsigned(job.index))
			continue;
		if (g_throwNoticeSeen[job.index] == handle)
			continue;
		void* player = EntFromHandleStrict(job.thrower);
		const int playerIndex = job.thrower & 0xfff;
		int team = 0;
		if (!player || !EntRead(player, g_offTeam, &team) || team != 2)
			continue;
		g_throwNoticeSeen[job.index] = handle;
		if (playerIndex == EngLocal()) {
			if (playerIndex == local)
				CfThrowVoiceOnProjectile(job, kind, available, now);
			continue;
		}
		PlayerInfo info{};
		if (!g_optThrowNoticeHud || g_hudPostMissionQuiet
			|| !EngPlayerInfo(playerIndex, &info) || info.userid <= 0)
			continue;
		g_throwNoticeUserId = info.userid;
		g_throwNoticeKind = kind;
		g_throwNoticeUntil = SkeetoAnimationMs() + 5000u;
		if (BotNameCopyDisplay(playerIndex, info, g_throwNoticeName, _countof(g_throwNoticeName))) continue;
		int chars = MultiByteToWideChar(CP_UTF8, 0, info.name, -1, g_throwNoticeName, _countof(g_throwNoticeName));
		if (!chars) {
			MultiByteToWideChar(CP_UTF8, 0, info.name, 23, g_throwNoticeName, 23);
			g_throwNoticeName[23] = 0;
		}
	}
}

void ThrowNoticeHudPaint() {
	const bool own = g_menuVisible && !g_menuParked && g_menuPage == kMenuPageThrowNoticeHud;
	const bool peer = HudLayoutPeer(g_optThrowNoticeHud, kMenuPageThrowNoticeHud);
	if (!g_optThrowNoticeHud && !own)
		return;
	const DWORD now = SkeetoAnimationMs();
	const bool live = g_optThrowNoticeHud && now < g_throwNoticeUntil;
	if (!own && !live) {
		ThrowNoticeHudClear();
		if (!peer)
			return;
	}
	const bool preview = own || !live;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf())
		return;
	static SurfOwnedHudFont noticeFont;
	const int want = HudFontPx(20);
	const unsigned long font = SurfAcquireOwnedHudFont(noticeFont, want, 700,
		kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline);
	if (!font)
		return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120)
		return;
	const int drawKind = preview ? 1 : g_throwNoticeKind;
	const wchar_t* item = drawKind == 1 ? UiText(UiId::Text_d5d47924, L"燃烧瓶")
		: (drawKind == 2 ? UiText(UiId::Text_d4044787, L"土质炸弹") : UiText(UiId::Text_90970a77, L"胆汁瓶"));
	wchar_t text[96]{};
	if (preview || g_throwNoticeName[0])
		swprintf_s(text, 96, UiText(UiId::Text_d5993eeb, L"%s 投掷了 %s"),
			preview ? UiText(UiId::Text_5778ab6e, L"队友") : g_throwNoticeName, item);
	else
		swprintf_s(text, 96, UiText(UiId::Text_88a4f288, L"玩家 #%d 投掷了 %s"), g_throwNoticeUserId, item);
	const int padX = HudScalePx(18, 100), padY = HudScalePx(10, 100);
	const int tw = SurfTextWFont(font, text);
	const int icon = noticeFont.linePx;
	const int panelW = tw + padX * 2 + icon + HudScalePx(8, 100);
	const int panelH = noticeFont.linePx + padY * 2;
	int x = 0, y = 0;
	HudFinalizePos(&g_throwNoticeHudAbs, &g_throwNoticeHudOffX, &g_throwNoticeHudOffY,
		g_throwNoticeHudAlign, sw, sh, panelW, panelH, &x, &y);
	const int alpha = preview ? 255
		: ((now + 450u >= g_throwNoticeUntil) ? (int)((g_throwNoticeUntil - now) * 255u / 450u) : 255);
	const int a = alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha);
	const COLORREF accent = drawKind == 1 ? RGB(255, 163, 79)
		: (drawKind == 2 ? RGB(112, 210, 255) : RGB(204, 159, 255));
	const int tx = x + panelW - padX - tw;
	skfinish::Plate(x, y, panelW, panelH, accent, a * 144 / 255);
	skfinish::Icon(skfinish::Mark::Toss, x + padX, y + padY, icon, accent, a);
	SurfTextAt(font, tx, y + padY, RGB(235, 245, 255), text);
}

void ThrowNoticeHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_throwNoticeHudAbs, &g_throwNoticeHudOffX, &g_throwNoticeHudOffY, g_throwNoticeHudAlign, dx, dy);
}