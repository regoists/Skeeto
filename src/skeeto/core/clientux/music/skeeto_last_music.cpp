#include "clientux/music/skeeto_last_music.h"
#include "shared/ui_ids/audio.generated.h"
#include "shared/skeeto_animation_clock.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_snapshot.h"
#include "hud/shared/skeeto_hud_finish.h"

#include "platform/skeeto_music_playback.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "shared/skeeto_bounded_step.h"
#include "clientux/system/skeeto_sound_volume_runtime.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "platform/skeeto_player_resource.h"
#include "settings/skeeto_settings_registry.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

static bool g_optLastMusic = false;
static bool g_lastMusicAutoStop = true;
static bool g_lastMusicNotice = true, g_lastMusicHudAbs = false;
static int g_lastMusicHudScale = 100, g_lastMusicHudX = 0, g_lastMusicHudY = 120;
static int g_lastMusicAdjustSel = 0; // 0 volume, 1 notice size, 2 notice position
static DWORD g_lastMusicNoticeBorn = 0, g_lastMusicNoticeUntil = 0;
static unsigned long g_lastMusicHudFont = 0;
static int g_lastMusicHudFontTall = 0;
static int g_lastMusicMode = 2, g_lastMusicVolume = 100, g_lastMusicVolumeStep = 5;
static std::atomic_bool g_lastMusicSwap{false};
static std::atomic_bool g_lastMusicEventWanted{false}, g_lastMusicRoundFailed{false}, g_lastMusicReset{false};

LastMusicMenuState LastMusicMenuOptions() {
	return {g_optLastMusic,      g_lastMusicMode,   g_lastMusicVolumeStep, g_lastMusicVolume,
	        g_lastMusicAutoStop, g_lastMusicNotice, g_lastMusicHudScale,   g_lastMusicAdjustSel};
}

void LastMusicBeginMenu() {
	g_lastMusicAdjustSel = 0;
}
int* LastMusicVolumePtr() {
	return &g_lastMusicVolume;
}
void LastMusicResetVolume() {
	g_lastMusicVolume = 100;
	LastMusicAdjustVolume(0);
}

void LastMusicNudgeNotice(int dx, int dy) {
	HudNudgeAbs(&g_lastMusicHudAbs, &g_lastMusicHudX, &g_lastMusicHudY, 4, dx, dy);
}

void LastMusicInvalidateFont() {
	g_lastMusicHudFont = 0;
	g_lastMusicHudFontTall = 0;
}

static const SkeetoSettingsField kLastMusicFields[] = {
	SkeetoField("last_music_enabled", g_optLastMusic),
	SkeetoField("last_music_mode", g_lastMusicMode).Normalize([](int v) -> int { return v >= 0 && v < 5 ? v : 2; }),
	SkeetoField("last_music_volume", g_lastMusicVolume).Clamp(0, 100),
	SkeetoField("last_music_volume_step", g_lastMusicVolumeStep).Normalize([](int v) -> int { return v == 1 || v == 5 || v == 10 || v == 20 ? v : 5; }),
	SkeetoField("last_music_auto_stop", g_lastMusicAutoStop),
	SkeetoField("last_music_notice", g_lastMusicNotice),
	SkeetoField("last_music_hud_scale", g_lastMusicHudScale).Normalize(&HudClampScale),
	SkeetoField("last_music_hud_x", g_lastMusicHudX).Normalize([](int v) -> int { return ClampAdd(v, 0, -4096, 7680); }),
	SkeetoField("last_music_hud_y", g_lastMusicHudY).Normalize([](int v) -> int { return ClampAdd(v, 0, -4096, 4320); }),
	SkeetoField("last_music_hud_abs", g_lastMusicHudAbs).Flag(),
};

static void LastMusicSettingsReset() {
	g_lastMusicAdjustSel = 0;
	g_lastMusicNoticeUntil = 0;
}

struct LastMusicSettingsReg {
	LastMusicSettingsReg() {
		SkeetoSettingsRegisterFields("last_music", kLastMusicFields, nullptr, &LastMusicSettingsReset, true);
	}
};
static LastMusicSettingsReg g_lastMusicSettingsReg;
bool LastMusicApplyMenuAction(LastMusicMenuAction action, int direction) {
	bool persist = true;
	switch (action) {
	case LastMusicMenuAction::ToggleEnabled:
		g_optLastMusic = !g_optLastMusic;
		break;
	case LastMusicMenuAction::CycleMode:
		g_lastMusicMode = (g_lastMusicMode + direction + 5) % 5;
		break;
	case LastMusicMenuAction::AdjustVolume:
		g_lastMusicAdjustSel = 0;
		AudioMixerPushConVars();
		persist = false;
		break;
	case LastMusicMenuAction::CycleVolumeStep: {
		const int steps[] = {1, 5, 10, 20};
		int index = 0;
		for (int i = 0; i < 4; ++i)
			if (steps[i] == g_lastMusicVolumeStep) index = i;
		g_lastMusicVolumeStep = steps[(index + direction + 4) % 4];
		break;
	}
	case LastMusicMenuAction::RescanTrack:
		SkeetoLastMusicReload();
		persist = false;
		break;
	case LastMusicMenuAction::ToggleAutoStop:
		g_lastMusicAutoStop = !g_lastMusicAutoStop;
		break;
	case LastMusicMenuAction::ToggleNotice:
		g_lastMusicNotice = !g_lastMusicNotice;
		if (!g_lastMusicNotice) g_lastMusicNoticeUntil = 0;
		break;
	case LastMusicMenuAction::SelectNoticeSize:
		g_lastMusicAdjustSel = 1;
		persist = false;
		break;
	case LastMusicMenuAction::SelectNoticePosition:
		persist = g_lastMusicAdjustSel == 2;  // the second press resets the position
		if (persist) {
			g_lastMusicHudAbs = false;
			g_lastMusicHudX = 0;
			g_lastMusicHudY = 120;
		}
		g_lastMusicAdjustSel = 2;
		break;
	}
	return persist;
}

// Event and connection edges only publish state. Paint owns the sample and the trigger edge.
void LastMusicRequestReset() {
	g_lastMusicReset.store(true, std::memory_order_release);
	g_lastMusicRoundFailed.store(false, std::memory_order_release);
}

void LastMusicOnLevelInit() {
	g_lastMusicRoundFailed.store(false, std::memory_order_release);
	g_lastMusicReset.store(true, std::memory_order_release);
}

void LastMusicOnEvent(const char* n) {
	if (n && (!strcmp(n, "round_start") || !strcmp(n, "game_newmap") || !strcmp(n, "map_transition")))
		LastMusicRequestReset();
	else if (n && g_lastMusicEventWanted.load(std::memory_order_acquire) &&
	         (!strcmp(n, "player_bot_replace") || !strcmp(n, "bot_player_replace")))
		g_lastMusicSwap.store(true, std::memory_order_release);
	else if (n && !strcmp(n, "mission_lost") && g_lastMusicEventWanted.load(std::memory_order_acquire))
		g_lastMusicRoundFailed.store(true, std::memory_order_release);
}

static bool LastMusicShouldPlay(int mode, int total, int alive, int standing, bool selfAlive, bool selfStanding,
                                bool failed) {
	if (total < 2 || alive < 0 || standing < 0 || standing > alive || alive > total) return false;
	switch (mode) {
	case 0:
		return failed || alive == 0;
	case 1:
		return alive == 1;
	case 2:
		return standing == 1;
	case 3:
		return alive == 1 && selfAlive;
	case 4:
		return standing == 1 && selfStanding;
	default:
		return false;
	}
}
const wchar_t* LastMusicModeName(int mode) {
	static const UiTextEntry names[] = {{UiId::LastMusicWipe, L"团灭后"},
	                                    {UiId::LastMusicOneAlive, L"仅一人存活"},
	                                    {UiId::LastMusicOneStanding, L"仅一人未倒地"},
	                                    {UiId::LastMusicSelfAlive, L"仅自己存活"},
	                                    {UiId::LastMusicSelfStanding, L"仅自己未倒地"}};
	const auto& name = names[mode >= 0 && mode < 5 ? mode : 2];
	return UiText(name.id, name.chinese);
}
void LastMusicAdjustVolume(int delta) {
	g_lastMusicVolume = ClampAdd(g_lastMusicVolume, delta, 0, 100);
	AudioMixerPushConVars();
	RequestDeferredSettingsSave(GetTickCount() + 400);
}
void LastMusicAdjustSelected(int direction) {
	if (g_lastMusicAdjustSel == 1) {
		g_lastMusicHudScale = HudClampScale(g_lastMusicHudScale + direction * kHudScaleStep);
		SaveSettings();
	} else if (g_lastMusicAdjustSel == 0)
		LastMusicAdjustVolume(direction * g_lastMusicVolumeStep);
}
bool LastMusicNoticeWanted() {
	if (!g_optLastMusic || !g_lastMusicNotice || !SkeetoFeaturesOn()) return false;
	const bool preview = HudMenuPage(kMenuPageLastMusic) && g_lastMusicAdjustSel != 0;
	return preview || (g_lastMusicNoticeUntil && (LONG)(GetTickCount() - g_lastMusicNoticeUntil) < 0);
}
void LastMusicNoticePaint() {
	if (!LastMusicNoticeWanted()) return;
	if (!g_run.load(std::memory_order_relaxed) || !g_engine || !g_paintInGame.load(std::memory_order_relaxed) ||
	    g_paintLoading.load(std::memory_order_relaxed))
		return;
	const bool preview = HudMenuPage(kMenuPageLastMusic) && g_lastMusicAdjustSel != 0;
	int alpha = 255;
	if (!preview) {
		alpha = SkeetoNoticeAlpha(SkeetoAnimationMs() - g_lastMusicNoticeBorn, 5000u);
		if (alpha < 12) return;
	}
	if (!MenuEnsureSurf()) return;
	static unsigned long measuredFont = 0;
	static const wchar_t* measuredText = nullptr;
	static int textW = 0;
	const int sc = HudClampScale(g_lastMusicHudScale);
	const int want = (std::max)(kSurfOwnedFontMinPx, HudScalePx(22, sc));
	if (!g_lastMusicHudFont || g_lastMusicHudFontTall != want) {
		static SurfOwnedHudFont musicFont;
		unsigned long font = SurfAcquireOwnedHudFont(musicFont, want, 900, kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline);
		if (font) {
			g_lastMusicHudFont = font;
			g_lastMusicHudFontTall = want;
			measuredFont = 0;
		}
	}
	if (!g_lastMusicHudFont) return;
	const wchar_t* text = UiText(UiId::LastMusicNoticeText, L"会赢吗？");
	// Cache measured static text until font or language changes.
	if (measuredFont != g_lastMusicHudFont || measuredText != text) {
		textW = SurfTextWFont(g_lastMusicHudFont, text);
		measuredFont = g_lastMusicHudFont;
		measuredText = text;
	}
	const int pitch = HudScalePx(4, sc), padX = HudScalePx(12, sc), padY = HudScalePx(8, sc);
	const int inner = textW < HudScalePx(72, sc) ? HudScalePx(72, sc) : textW;
	const int panelW = 7 * pitch + padX * 3 + inner, panelH = padY * 2 + g_lastMusicHudFontTall + 2;
	int sw = 0, sh = 0, x = 0, y = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	HudFinalizePos(&g_lastMusicHudAbs, &g_lastMusicHudX, &g_lastMusicHudY, 4, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(64, 144, 255);
	skfinish::Plate(x, y, panelW, panelH, accent, alpha * 105 / 255);
	// A travelling equalizer motif animated solely from the notice clock.
	constexpr int peaks[8] = { 3, 6, 10, 5, 7, 4, 8, 5 };
	const int phase = int((SkeetoAnimationMs() / 110u) % 8u);
	const int center = y + panelH / 2;
	SurfColor(104, 196, 255, alpha);
	for (int i = 0; i < 7; ++i) {
		const int h = (peaks[(i + phase) % 8] * g_lastMusicHudFontTall + 10) / 20;
		const int left = x + padX + pitch * i;
		SurfFill(left, center - h, left + (pitch + 1) / 2, center + h);
	}
	SurfTextAt(g_lastMusicHudFont, x + 7 * pitch + padX * 2 + (inner - textW) / 2, y + padY,
		RGB(223, 242, 255), text);
}

// Only read the actual NetVar bytes. Heap objects may span several readable
// VirtualQuery regions; a region boundary is not an entity allocation boundary.
// Paint-owned, at most two regions for a field of at most four bytes.
static bool LastMusicReadField(const void* entity, int offset, void* value, size_t bytes) {
	if (!entity || !value || offset < 0 || offset > 0x4000 || !bytes || bytes > sizeof(int)) return false;
	const uintptr_t base = (uintptr_t)entity;
	if (base > UINTPTR_MAX - (uintptr_t)offset) return false;
	const uintptr_t address = base + (uintptr_t)offset;
	if (address > UINTPTR_MAX - bytes) return false;
	return skmem::Copy(value, (const void*)address, bytes);
}
static bool LastMusicRoster(int* total, int* alive, int* standing, bool* selfAlive, bool* selfStanding) {
	*total = *alive = *standing = 0;
	*selfAlive = *selfStanding = false;
	if (g_offHanging < 0 || g_offHanging > 0x4000) return false;
	const int local = EngLocal();
	void* pr = TabPrFindResource();
	const bool usePr = pr && TabPrHasField(TabPrField::Team) && TabPrHasField(TabPrField::Alive) &&
	                   TabPrHasField(TabPrField::Incapacitated);
	if (usePr) {
		for (int i = 1; i <= 32; ++i) {
			PlayerInfo info{};
			if (!EngPlayerInfo(i, &info) || !info.name[0]) continue;
			int team = 0, aliveV = 0, incapV = 0;
			if (!TabPrRead(pr, TabPrField::Team, i, &team)) return false;
			if (team != 2) continue;
			if (!TabPrRead(pr, TabPrField::Alive, i, &aliveV)) return false;
			if (!TabPrRead(pr, TabPrField::Incapacitated, i, &incapV)) return false;
			uint8_t hanging = 0;
			void* e = EntGet(i);
			if (e && EntReadable(e)) {
				if (!LastMusicReadField(e, g_offHanging, &hanging, sizeof(hanging))) hanging = 0;
			}
			++*total;
			const bool living = aliveV != 0;
			const bool up = living && incapV == 0 && hanging == 0;
			if (living) ++*alive;
			if (up) ++*standing;
			if (i == local) {
				*selfAlive = living;
				*selfStanding = up;
			}
		}
		return true;
	}
	if (g_offTeam < 0 || g_offTeam > 0x4000 || g_offLifeState < 0 || g_offLifeState > 0x4000 ||
	    g_offIsIncapacitated < 0 || g_offIsIncapacitated > 0x4000)
		return false;
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!e) continue;
		PlayerInfo info{};
		if (!EngPlayerInfo(i, &info) || !info.name[0]) continue;
		int team = 0;
		if (!LastMusicReadField(e, g_offTeam, &team, sizeof(team))) return false;
		if (team != 2) continue;
		uint8_t life = 0, incap = 0, hanging = 0;
		if (!LastMusicReadField(e, g_offLifeState, &life, sizeof(life)) ||
		    !LastMusicReadField(e, g_offIsIncapacitated, &incap, sizeof(incap)) ||
		    !LastMusicReadField(e, g_offHanging, &hanging, sizeof(hanging)))
			return false;
		++*total;
		const bool living = life == 0;
		const bool up = living && !incap && !hanging;
		if (living) ++*alive;
		if (up) ++*standing;
		if (i == local) {
			*selfAlive = living;
			*selfStanding = up;
		}
	}
	return true;
}
void LastMusicPaintPump() {
	const bool feature = g_optLastMusic && SkeetoFeaturesOn();
	const bool menu = HudMenuPage(kMenuPageLastMusic);
	static bool wantedBefore = false, conditionBefore = false;
	static bool swapDeferred = false;
	static DWORD sampleAt = 0, settleUntil = 0;
	static int stateBefore = -2, pendingMode = -1;
	static unsigned seenStart = 0;
	const bool wanted = feature || menu;
	if (!wanted && !wantedBefore) {
		g_lastMusicNoticeUntil = 0;
		return;
	}
	const DWORD now = GetTickCount();
	SkeetoLastMusicConfigure(wanted, g_lastMusicVolume);
	if (wanted != wantedBefore) {
		sampleAt = 0;
		settleUntil = now + 500;
		conditionBefore = false;
		pendingMode = -1;
		g_lastMusicRoundFailed = false;
		wantedBefore = wanted;
	}
	g_lastMusicEventWanted.store(feature, std::memory_order_release);
	const bool reset = g_lastMusicReset.exchange(false, std::memory_order_acq_rel);
	const bool inGame = feature && g_ready.load(std::memory_order_acquire) &&
	                    g_paintInGame.load(std::memory_order_relaxed) &&
	                    !g_paintLoading.load(std::memory_order_relaxed);
	if (reset || !inGame) {
		swapDeferred = false;
		SkeetoLastMusicSetActive(false);
		g_lastMusicNoticeUntil = 0;
		conditionBefore = false;
		pendingMode = -1;
		sampleAt = 0;
		settleUntil = now + 1000;
		if (!inGame) g_lastMusicRoundFailed = false;
	}
	const unsigned started = SkeetoLastMusicStartedGeneration();
	if (started != seenStart) {
		seenStart = started;
		if (started && inGame && !reset && g_lastMusicNotice) {
			g_lastMusicNoticeBorn = SkeetoAnimationMs();
			g_lastMusicNoticeUntil = now + 5000;
		}
	}
	if (!g_lastMusicNotice || (g_lastMusicNoticeUntil && (LONG)(now - g_lastMusicNoticeUntil) >= 0))
		g_lastMusicNoticeUntil = 0;
	SkeetoLastMusicResourcePump(!g_paintLoading.load(std::memory_order_relaxed));
	const int state = SkeetoLastMusicState();
	if (menu && state != stateBefore) {
		stateBefore = state;
	}
	// A handoff can arrive before or after the first partial roster.
	// Infected bots also emit these events. Defer at most once per decision,
	// including its confirmation sample, so repeated swaps cannot starve it.
	if (g_lastMusicSwap.exchange(false, std::memory_order_acq_rel) && inGame && !reset && !swapDeferred) {
		swapDeferred = true;
		pendingMode = -1;
		sampleAt = now + 1000;
	}
	if (!inGame || (LONG)(now - settleUntil) < 0 || (sampleAt && (LONG)(now - sampleAt) < 0)) return;
	sampleAt = now + 1000;
	int total = 0, alive = 0, standing = 0;
	bool selfAlive = false, selfStanding = false;
	const bool valid = LastMusicRoster(&total, &alive, &standing, &selfAlive, &selfStanding);
	if (!valid) {
		swapDeferred = false;
		pendingMode = -1;
		return;
	}
	const bool failed = g_lastMusicRoundFailed.load(std::memory_order_acquire);
	const bool condition = LastMusicShouldPlay(g_lastMusicMode, total, alive, standing, selfAlive, selfStanding, failed);
	// Confirm both edges, including when the replacement event is late or missing.
	if (condition != conditionBefore && pendingMode != g_lastMusicMode &&
	    !(g_lastMusicMode == 0 && failed && condition)) {
		pendingMode = g_lastMusicMode;
		sampleAt = now + 350;
		return;
	}
	swapDeferred = false;
	pendingMode = -1;
	if (condition && !conditionBefore)
		SkeetoLastMusicSetActive(true);
	else if (!condition && g_lastMusicAutoStop)
		SkeetoLastMusicSetActive(false);
	conditionBefore = condition;
}
