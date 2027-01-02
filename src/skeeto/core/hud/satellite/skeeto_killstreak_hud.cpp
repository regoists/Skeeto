#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/satellite/skeeto_killstreak_skin.h"
#include "shared/skeeto_bounded_step.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "platform/skeeto_game_paths.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "platform/skeeto_game_files.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <optional>

static KillStreakHudSettings streakHud{};
const KillStreakHudSettings& g_killStreakHud = streakHud;

static constexpr DWORD kNoticeDurationMs = 2000;
static constexpr DWORD kSoundDelayMs = 1000;

struct KillStreakState {
	int count = 0;
	DWORD lastKillAt = 0;
	// Both clocks wrap through zero. Keep their starts separate and use unsigned elapsed time.
	std::optional<DWORD> born;
	std::optional<DWORD> soundQueuedAt;
	char pendingSound[128]{};
};
static KillStreakState streak;

struct KillStreakFonts {
	unsigned long title = 0, count = 0;
	int titlePx = 0, countPx = 0;
};
static KillStreakFonts streakFonts;

static constexpr int kKillStreakWindows[] = { 3, 5, 8, 10, 20, 30, 60, 0 };

static int NormalizeWindow(int seconds) {
	for (int value : kKillStreakWindows)
		if (value == seconds) return seconds;
	return KillStreakHudSettings{}.windowSec;
}

void KillStreakHudAdjust(KillStreakAdjustment adjustment, int direction) {
	switch (adjustment) {
	case KillStreakAdjustment::Window: {
		constexpr int count = _countof(kKillStreakWindows);
		for (int i = 0; i < count; ++i) {
			if (streakHud.windowSec != kKillStreakWindows[i]) continue;
			streakHud.windowSec = kKillStreakWindows[(i + direction + count) % count];
			break;
		}
		KillStreakHudClear();
		break;
	}
	case KillStreakAdjustment::Style:
		streakHud.style = killstreak_hud::NextStyle(streakHud.style, direction);
		break;
	case KillStreakAdjustment::Scale:
		streakHud.scale = HudClampScale(ClampAdd(streakHud.scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax));
		break;
	case KillStreakAdjustment::TitleFont:
		streakHud.titleFont = ClampAdd(streakHud.titleFont, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		break;
	case KillStreakAdjustment::CountFont:
		streakHud.countFont = ClampAdd(streakHud.countFont, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		break;
	}
}

void KillStreakHudResetPos() {
	constexpr KillStreakHudSettings defaults;
	streakHud.align = defaults.align;
	streakHud.x = defaults.x;
	streakHud.y = defaults.y;
	streakHud.absolute = defaults.absolute;
}

void KillStreakHudClear() {
	streak = {};
}

void KillStreakHudToggle() {
	streakHud.enabled = !streakHud.enabled;
	if (!streakHud.enabled) KillStreakHudClear();
}

bool KillStreakHudActiveAt(std::uint32_t now) {
	return streakHud.enabled && streak.born && now - *streak.born < kNoticeDurationMs;
}

bool KillStreakHudWanted() {
	return streakHud.enabled || streak.born || HudMenuPage(kMenuPageKillStreakHud);
}

void KillStreakHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&streakHud.absolute, &streakHud.x, &streakHud.y,
		streakHud.align, dx, dy);
}

static void KillStreakHudEnsureFonts() {
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int titleWant = HudFontPx(streakHud.titleFont);
	const int countWant = HudFontPx(streakHud.countFont);
	if (!streakFonts.title || streakFonts.titlePx != titleWant) {
		static SurfOwnedHudFont titleFont;
		streakFonts.title = SurfAcquireOwnedHudFont(titleFont, titleWant, 800, flags);
		streakFonts.titlePx = titleWant;
	}
	if (!streakFonts.count || streakFonts.countPx != countWant) {
		static SurfOwnedHudFont countFont;
		streakFonts.count = SurfAcquireOwnedHudFont(countFont, countWant, 900, flags);
		streakFonts.countPx = countWant;
	}
}

static void PaintStreakPlateText(int x, int y, int w, int h, killstreak_hud::Area area,
	unsigned long font, int tall, int weight, SurfOwnedHudFont& fittedFont, COLORREF color, const wchar_t* text) {
	const int left = w * area.left / 100, right = w * area.right / 100;
	const int top = h * area.top / 100, bottom = h * area.bottom / 100;
	const int maxWidth = right - left, maxHeight = bottom - top;
	int textWidth = SurfTextWFont(font, text);
	if (tall > maxHeight || textWidth > maxWidth) {
		int fit = (std::min)(maxHeight, maxWidth * tall / (std::max)(1, textWidth));
		const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
		fit = (std::max)(fit, kSurfOwnedFontMinPx);
		font = SurfAcquireOwnedHudFont(fittedFont, fit, weight, flags);
		if (!font) return;
		textWidth = SurfTextWFont(font, text);
		tall = fit;
	}
	SurfTextAt(font, x + (left + right - textWidth) / 2, y + (top + bottom - tall) / 2, color, text);
}

void KillStreakHudPaint() {
	bool preview = HudMenuPage(kMenuPageKillStreakHud);
	const bool peer = HudLayoutPeer(streakHud.enabled, kMenuPageKillStreakHud);
	if (!preview && !peer && (!streakHud.enabled || !streak.born)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;

	const DWORD elapsed = streak.born ? SkeetoAnimationMs() - *streak.born : kNoticeDurationMs;
	if (!preview && elapsed >= kNoticeDurationMs) {
		// A hidden HUD may skip the entire notice. Retire its sound before
		// checking the delayed playback time, keeping the kill window intact.
		streak.born.reset();
		streak.soundQueuedAt.reset();
		if (!peer) return;
		preview = true;
	}
	if (!preview && streak.soundQueuedAt && GetTickCount() - *streak.soundQueuedAt >= kSoundDelayMs) {
		streak.soundQueuedAt.reset();
		if (streakHud.sound)
			PlayHitSound(streak.pendingSound);
		streak.pendingSound[0] = 0;
	}
	if (!MenuEnsureSurf()) return;
	KillStreakHudEnsureFonts();
	if (!streakFonts.title || !streakFonts.count) return;

	int alpha = 255;
	if (!preview) {
		const DWORD remain = kNoticeDurationMs - elapsed;
		if (elapsed < 120) alpha = (int)(elapsed * 255 / 120);
		else if (remain < 420) alpha = (int)(remain * 255 / 420);
		if (alpha < 12) return;
		if (alpha > 255) alpha = 255;
	}

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = streakHud.scale;
	const int panelW = HudScalePx(360, sc);
	const int panelH = HudScalePx(76, sc);
	wchar_t countText[24]{};
	swprintf_s(countText, UiText(UiId::Text_3d63bccd, L"%d连杀"), preview ? 5 : streak.count);
	int x = 0, y = 0;
	const auto skin = killstreak_hud::Resolve(streakHud.style);
	if (skin) {
		const int plateH = killstreak_hud::Height(skin, panelW);
		HudFinalizePos(&streakHud.absolute, &streakHud.x, &streakHud.y,
			streakHud.align, sw, sh, panelW, plateH, &x, &y);
		if (killstreak_hud::Draw(skin, x, y, panelW, plateH, alpha)) {
			const bool red = streakHud.style == 1;
			const auto& plate = *skin.plate;
			static SurfOwnedHudFont titleFit, subtitleFit, countFit;
			PaintStreakPlateText(x, y, panelW, plateH, plate.title, streakFonts.title,
				streakFonts.titlePx, 800, titleFit, red ? RGB(255, 238, 226) : RGB(224, 196, 255),
				red ? L"KILL STREAK" : L"SPECIAL INFECTED");
			if (red) {
				PaintStreakPlateText(x, y, panelW, plateH, plate.subtitle, streakFonts.title,
					streakFonts.titlePx, 800, subtitleFit, RGB(232, 165, 153), L"SPECIAL INFECTED");
			}
			PaintStreakPlateText(x, y, panelW, plateH, plate.count, streakFonts.count,
				streakFonts.countPx, 900, countFit, red ? RGB(255, 189, 165) : RGB(241, 214, 255), countText);
			return;
		}
	}
	HudFinalizePos(&streakHud.absolute, &streakHud.x, &streakHud.y,
		streakHud.align, sw, sh, panelW, panelH, &x, &y);

	// The count owns a dedicated lane. Long translations and large custom
	// fonts fit independently of the numerals and of the two material skins.
	const COLORREF ember = RGB(255, 115, 86), gold = RGB(255, 205, 119);
	skfinish::Plate(x, y, panelW, panelH, ember, alpha * 145 / 255);
	const int mark = panelH * 2 / 3;
	skfinish::Icon(skfinish::Mark::Streak, x + panelW / 24, y + (panelH - mark) / 2, mark, ember, alpha);
	const int count = preview ? 5 : streak.count;
	wchar_t digits[16]{};
	swprintf_s(digits, L"%d", count);
	const wchar_t* title = countText;
	while (*title >= L'0' && *title <= L'9') ++title;
	while (*title == L' ') ++title;
	static SurfOwnedHudFont titleFit, subtitleFit, countFit;
	PaintStreakPlateText(x, y, panelW, panelH, {21, 9, 66, 49}, streakFonts.title,
		streakFonts.titlePx, 800, titleFit, RGB(255, 243, 223), title);
	PaintStreakPlateText(x, y, panelW, panelH, {21, 53, 66, 82}, streakFonts.title,
		streakFonts.titlePx, 800, subtitleFit, RGB(236, 170, 153), L"SPECIAL INFECTED");
	const int avail = panelW * 27 / 100;
	const int wanted = std::min(streakFonts.countPx, panelH * 2 / 3);
	const int digitH = std::min(wanted, wanted * avail / std::max(1, skfinish::DigitsWidth(wanted, digits)));
	const int center = x + panelW * 81 / 100;
	if (!skfinish::Digits(center - skfinish::DigitsWidth(digitH, digits) / 2,
		y + (panelH - digitH) / 2, digitH, gold, digits, alpha)) {
		PaintStreakPlateText(x, y, panelW, panelH, {68, 10, 95, 84}, streakFonts.count,
			streakFonts.countPx, 900, countFit, gold, digits);
	}
}

static bool KillStreakIsSpecialName(const char* name) {
	if (!name || !name[0]) return false;
	static const char* const kNames[] = {
		"Smoker", "Boomer", "Hunter", "Spitter", "Jockey", "Charger", "Tank", "Witch", nullptr
	};
	for (int i = 0; kNames[i]; ++i) {
		if (!_stricmp(name, kNames[i])) return true;
	}
	return false;
}

void KillStreakHudOnSpecialDeath(const char* victimName) {
	if (!streakHud.enabled || !KillStreakIsSpecialName(victimName)) return;
	const DWORD now = GetTickCount();
	const bool inWindow = streakHud.windowSec == 0
		|| now - streak.lastKillAt < static_cast<DWORD>(streakHud.windowSec) * 1000u;
	if (streak.count && inWindow)
		++streak.count;
	else
		streak.count = 1;
	streak.lastKillAt = now;
	if (streak.count >= 3) {
		streak.born = SkeetoAnimationMs();
		if (streakHud.sound && streakHud.soundFile[0]) {
			strncpy(streak.pendingSound, streakHud.soundFile, sizeof(streak.pendingSound) - 1);
			streak.pendingSound[sizeof(streak.pendingSound) - 1] = 0;
			streak.soundQueuedAt = now;
		}
	}
}

void KillStreakHudInvalidateFont() {
	streakFonts.title = 0;
	streakFonts.count = 0;
}

static constexpr int kKillStreakSoundMax = 64;
static char g_killStreakSoundList[kKillStreakSoundMax][128]{};
static int g_killStreakSoundCount = 0;

static void KillStreakSoundAddFile(const char* filename, void*) {
	if (!filename || !filename[0] || g_killStreakSoundCount >= kKillStreakSoundMax) return;
	const char* base = filename;
	for (const char* p = filename; *p; ++p)
		if (*p == '/' || *p == '\\') base = p + 1;
	const size_t n = strlen(base);
	if (n < 5 || n > 100 || _stricmp(base + n - 4, ".mp3") != 0) return;
	if (strpbrk(base, "\";\r\n")) return;
	char path[128]{};
	snprintf(path, sizeof(path), "skeeto/streak/%s", base);
	for (int i = 0; i < g_killStreakSoundCount; ++i)
		if (!_stricmp(g_killStreakSoundList[i], path)) return;
	strncpy(g_killStreakSoundList[g_killStreakSoundCount], path, 127);
	g_killStreakSoundList[g_killStreakSoundCount][127] = 0;
	++g_killStreakSoundCount;
}

static void KillStreakSoundRefreshList() {
	g_killStreakSoundCount = 0;
	char root[MAX_PATH]{};
	SkeetoGameRoot(root, sizeof(root));
	if (root[0]) {
		char pat[MAX_PATH]{};
		snprintf(pat, sizeof(pat), "%s\\left4dead2\\sound\\skeeto\\streak\\*.mp3", root);
		WIN32_FIND_DATAA fd{};
		HANDLE h = FindFirstFileA(pat, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
					KillStreakSoundAddFile(fd.cFileName, nullptr);
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
	}
	DlcForEachGameGlob("sound/skeeto/streak/*.mp3", &KillStreakSoundAddFile, nullptr);
	Log("killstreak sound list n=%d", g_killStreakSoundCount);
}

static int KillStreakSoundIndexOf(const char* path) {
	if (!path || !path[0]) return -1;
	for (int i = 0; i < g_killStreakSoundCount; ++i)
		if (!_stricmp(g_killStreakSoundList[i], path)) return i;
	return -1;
}

static bool KillStreakSoundPick(bool advance) {
	KillStreakSoundRefreshList();
	if (g_killStreakSoundCount <= 0) {
		streakHud.soundFile[0] = 0;
		return false;
	}
	int idx = KillStreakSoundIndexOf(streakHud.soundFile);
	if (idx < 0) idx = 0;
	else if (advance) idx = (idx + 1) % g_killStreakSoundCount;
	strncpy(streakHud.soundFile, g_killStreakSoundList[idx], sizeof(streakHud.soundFile) - 1);
	streakHud.soundFile[sizeof(streakHud.soundFile) - 1] = 0;
	return true;
}

bool KillStreakToggleSound() {
	if (!streakHud.sound && !KillStreakSoundPick(false)) return false;
	streakHud.sound = !streakHud.sound;
	return true;
}

bool KillStreakCycleSound() {
	if (!KillStreakSoundPick(true)) return false;
	if (streakHud.sound) PlayHitSound(streakHud.soundFile);
	return true;
}

static void KillStreakSettingsReset() {
	// The field table has already restored all scalar defaults.
	streakHud.soundFile[0] = 0;
	KillStreakHudClear();
}

static void KillStreakSoundFileSave(SkeetoSettingsSnapshot& out) {
	out.Print("killstreakhud_sound_file=%s\n", streakHud.soundFile);
}

static void KillStreakSoundFileLoad(const char* key, const char* value) {
	if (!_stricmp(key, "killstreakhud_sound_file")) sscanf(value, "%127[^\r\n]", streakHud.soundFile);
}

static const SkeetoSettingsField kKillStreakFields[] = {
	SkeetoField("killstreakhud", streakHud.enabled),
	SkeetoField("killstreakhud_window", streakHud.windowSec).Normalize(&NormalizeWindow),
	SkeetoField("killstreakhud_style", streakHud.style).Normalize(&killstreak_hud::NormalizeStyle),
	SkeetoField("killstreakhud_sound", streakHud.sound),
	SkeetoCustomLines(&KillStreakSoundFileSave),
	SkeetoField("killstreakhud_abs", streakHud.absolute),
	SkeetoField("killstreakhud_align", streakHud.align),
	SkeetoField("killstreakhud_offset_x", streakHud.x),
	SkeetoField("killstreakhud_offset_y", streakHud.y),
	SkeetoField("killstreakhud_scale", streakHud.scale).Normalize(&HudClampScale),
	SkeetoField("killstreakhud_font_title", streakHud.titleFont).Clamp(kHudFontMin, kHudFontMax),
	SkeetoField("killstreakhud_font_count", streakHud.countFont).Clamp(kHudFontMin, kHudFontMax),
};

static void KillStreakClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "killstreakhud_sound_file"); }

struct KillStreakSettingsReg {
	KillStreakSettingsReg() {
		SkeetoSettingsRegisterFields("killstreak_hud", kKillStreakFields, &KillStreakSoundFileLoad, &KillStreakSettingsReset, false, &KillStreakClaims);
	}
};
static KillStreakSettingsReg g_killStreakSettingsReg;
