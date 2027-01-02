#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/satellite/skeeto_killstreak_skin.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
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

bool g_optKillStreakHud = false;
static int g_killStreakHudStyle = killstreak_hud::kDefaultStyle;
int g_killStreakWindowSec = 8;
bool g_optKillStreakSound = false;
char g_killStreakSound[128]{};
int g_killStreakHudAlign = 4;
bool g_killStreakHudAbs = false;
int g_killStreakHudOffX = 0;
int g_killStreakHudOffY = 210;
int g_killStreakCount = 0;
DWORD g_killStreakLastKillAt = 0;
DWORD g_killStreakShowBorn = 0;
DWORD g_killStreakShowUntil = 0;
DWORD g_killStreakSoundPlayAt = 0;
char g_killStreakPendingSound[128]{};
unsigned long g_killStreakTitleFont = 0;
unsigned long g_killStreakCountFont = 0;
int g_killStreakHudScale = 100;
int g_killStreakHudFontTitle = 16;
int g_killStreakHudFontCount = 34;
int g_killStreakHudFontTitleTall = 0;
int g_killStreakHudFontCountTall = 0;

static const int kKillStreakWindows[] = { 3, 5, 8, 10, 20, 30, 60, 0 };
static constexpr int kKillStreakWindowCount = sizeof(kKillStreakWindows) / sizeof(kKillStreakWindows[0]);

void ClampKillStreakWindow() {
	for (int i = 0; i < kKillStreakWindowCount; ++i)
		if (g_killStreakWindowSec == kKillStreakWindows[i]) return;
	g_killStreakWindowSec = 8;
}

void CycleKillStreakWindow(int dir) {
	ClampKillStreakWindow();
	for (int i = 0; i < kKillStreakWindowCount; ++i) {
		if (g_killStreakWindowSec != kKillStreakWindows[i]) continue;
		g_killStreakWindowSec = kKillStreakWindows[(i + dir + kKillStreakWindowCount) % kKillStreakWindowCount];
		return;
	}
}

int KillStreakHudStyle() { return g_killStreakHudStyle; }

void CycleKillStreakHudStyle(int dir) {
	g_killStreakHudStyle = killstreak_hud::NextStyle(g_killStreakHudStyle, dir);
}

void KillStreakHudResetPos() {
	g_killStreakHudAlign = 4;
	g_killStreakHudOffX = 0;
	g_killStreakHudOffY = 210;
	g_killStreakHudAbs = false;
}

void KillStreakHudClear() {
	g_killStreakCount = 0;
	g_killStreakLastKillAt = 0;
	g_killStreakShowBorn = 0;
	g_killStreakShowUntil = 0;
	g_killStreakSoundPlayAt = 0;
	g_killStreakPendingSound[0] = 0;
}

void KillStreakHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_killStreakHudAbs, &g_killStreakHudOffX, &g_killStreakHudOffY,
		g_killStreakHudAlign, dx, dy);
}

void KillStreakHudEnsureFonts() {
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	HudClampFont(&g_killStreakHudFontTitle);
	HudClampFont(&g_killStreakHudFontCount);
	const int titleWant = HudFontPx(g_killStreakHudFontTitle);
	const int countWant = HudFontPx(g_killStreakHudFontCount);
	if (!g_killStreakTitleFont || g_killStreakHudFontTitleTall != titleWant) {
		static SurfOwnedHudFont titleFont;
		g_killStreakTitleFont = SurfAcquireOwnedHudFont(titleFont, titleWant, 800, flags);
		g_killStreakHudFontTitleTall = titleWant;
	}
	if (!g_killStreakCountFont || g_killStreakHudFontCountTall != countWant) {
		static SurfOwnedHudFont countFont;
		g_killStreakCountFont = SurfAcquireOwnedHudFont(countFont, countWant, 900, flags);
		g_killStreakHudFontCountTall = countWant;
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
	const bool peer = HudLayoutPeer(g_optKillStreakHud, kMenuPageKillStreakHud);
	if (!preview && !peer && (!g_optKillStreakHud || !g_killStreakShowUntil)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;

	const DWORD now = SkeetoAnimationMs();
	if (!preview && g_killStreakSoundPlayAt && GetTickCount() >= g_killStreakSoundPlayAt) {
		g_killStreakSoundPlayAt = 0;
		if (g_optKillStreakSound && g_killStreakPendingSound[0])
			PlayHitSound(g_killStreakPendingSound);
		g_killStreakPendingSound[0] = 0;
	}
	if (!MenuEnsureSurf()) return;
	if (!preview && now >= g_killStreakShowUntil) {
		g_killStreakShowBorn = 0;
		g_killStreakShowUntil = 0;
		if (!peer) return;
		preview = true;
	}
	KillStreakHudEnsureFonts();
	if (!g_killStreakTitleFont || !g_killStreakCountFont) return;

	int alpha = 255;
	if (!preview) {
		const DWORD elapsed = now - g_killStreakShowBorn;
		const DWORD remain = g_killStreakShowUntil - now;
		if (elapsed < 120) alpha = (int)(elapsed * 255 / 120);
		else if (remain < 420) alpha = (int)(remain * 255 / 420);
		if (alpha < 12) return;
		if (alpha > 255) alpha = 255;
	}

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = g_killStreakHudScale;
	const int panelW = HudScalePx(360, sc);
	const int panelH = HudScalePx(76, sc);
	wchar_t countText[24]{};
	swprintf_s(countText, UiText(UiId::Text_3d63bccd, L"%d连杀"), preview ? 5 : g_killStreakCount);
	int x = 0, y = 0;
	const auto skin = killstreak_hud::Resolve(g_killStreakHudStyle);
	if (skin) {
		const int plateH = killstreak_hud::Height(skin, panelW);
		HudFinalizePos(&g_killStreakHudAbs, &g_killStreakHudOffX, &g_killStreakHudOffY,
			g_killStreakHudAlign, sw, sh, panelW, plateH, &x, &y);
		if (killstreak_hud::Draw(skin, x, y, panelW, plateH, alpha)) {
			const bool red = g_killStreakHudStyle == 1;
			const auto& plate = *skin.plate;
			static SurfOwnedHudFont titleFit, subtitleFit, countFit;
			PaintStreakPlateText(x, y, panelW, plateH, plate.title, g_killStreakTitleFont,
				g_killStreakHudFontTitleTall, 800, titleFit, red ? RGB(255, 238, 226) : RGB(224, 196, 255),
				red ? L"KILL STREAK" : L"SPECIAL INFECTED");
			if (red) {
				PaintStreakPlateText(x, y, panelW, plateH, plate.subtitle, g_killStreakTitleFont,
					g_killStreakHudFontTitleTall, 800, subtitleFit, RGB(232, 165, 153), L"SPECIAL INFECTED");
			}
			PaintStreakPlateText(x, y, panelW, plateH, plate.count, g_killStreakCountFont,
				g_killStreakHudFontCountTall, 900, countFit, red ? RGB(255, 189, 165) : RGB(241, 214, 255), countText);
			return;
		}
	}
	HudFinalizePos(&g_killStreakHudAbs, &g_killStreakHudOffX, &g_killStreakHudOffY,
		g_killStreakHudAlign, sw, sh, panelW, panelH, &x, &y);

	// The count owns a dedicated lane. Long translations and large custom
	// fonts fit independently of the numerals and of the two material skins.
	const COLORREF ember = RGB(255, 115, 86), gold = RGB(255, 205, 119);
	skfinish::Plate(x, y, panelW, panelH, ember, alpha * 145 / 255);
	const int mark = panelH * 2 / 3;
	skfinish::Icon(skfinish::Mark::Streak, x + panelW / 24, y + (panelH - mark) / 2, mark, ember, alpha);
	const int count = preview ? 5 : g_killStreakCount;
	wchar_t digits[16]{};
	swprintf_s(digits, L"%d", count);
	const wchar_t* title = countText;
	while (*title >= L'0' && *title <= L'9') ++title;
	while (*title == L' ') ++title;
	static SurfOwnedHudFont titleFit, subtitleFit, countFit;
	PaintStreakPlateText(x, y, panelW, panelH, {21, 9, 66, 49}, g_killStreakTitleFont,
		g_killStreakHudFontTitleTall, 800, titleFit, RGB(255, 243, 223), title);
	PaintStreakPlateText(x, y, panelW, panelH, {21, 53, 66, 82}, g_killStreakTitleFont,
		g_killStreakHudFontTitleTall, 800, subtitleFit, RGB(236, 170, 153), L"SPECIAL INFECTED");
	const int avail = panelW * 27 / 100;
	const int wanted = std::min(g_killStreakHudFontCountTall, panelH * 2 / 3);
	const int digitH = std::min(wanted, wanted * avail / std::max(1, skfinish::DigitsWidth(wanted, digits)));
	const int center = x + panelW * 81 / 100;
	if (!skfinish::Digits(center - skfinish::DigitsWidth(digitH, digits) / 2,
		y + (panelH - digitH) / 2, digitH, gold, digits, alpha)) {
		PaintStreakPlateText(x, y, panelW, panelH, {68, 10, 95, 84}, g_killStreakCountFont,
			g_killStreakHudFontCountTall, 900, countFit, gold, digits);
	}
}

bool KillStreakIsSpecialName(const char* name) {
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
	if (!g_optKillStreakHud || !KillStreakIsSpecialName(victimName)) return;
	const DWORD now = GetTickCount();
	const DWORD gap = g_killStreakLastKillAt ? (now - g_killStreakLastKillAt) : 0xFFFFFFFFu;
	const bool inWindow = g_killStreakWindowSec == 0
		|| (g_killStreakLastKillAt && gap < (DWORD)g_killStreakWindowSec * 1000u);
	if (g_killStreakLastKillAt && inWindow)
		++g_killStreakCount;
	else
		g_killStreakCount = 1;
	g_killStreakLastKillAt = now;
	if (g_killStreakCount >= 3) {
		g_killStreakShowBorn = SkeetoAnimationMs();
		g_killStreakShowUntil = g_killStreakShowBorn + 2000u;
		if (g_optKillStreakSound && g_killStreakSound[0]) {
			strncpy(g_killStreakPendingSound, g_killStreakSound, sizeof(g_killStreakPendingSound) - 1);
			g_killStreakPendingSound[sizeof(g_killStreakPendingSound) - 1] = 0;
			g_killStreakSoundPlayAt = now + 1000u;
		}
	}
}

void KillStreakHudInvalidateFont() {
	g_killStreakTitleFont = 0;
	g_killStreakCountFont = 0;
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

bool KillStreakSoundPick(bool advance) {
	KillStreakSoundRefreshList();
	if (g_killStreakSoundCount <= 0) {
		g_killStreakSound[0] = 0;
		return false;
	}
	int idx = KillStreakSoundIndexOf(g_killStreakSound);
	if (idx < 0) idx = 0;
	else if (advance) idx = (idx + 1) % g_killStreakSoundCount;
	strncpy(g_killStreakSound, g_killStreakSoundList[idx], sizeof(g_killStreakSound) - 1);
	g_killStreakSound[sizeof(g_killStreakSound) - 1] = 0;
	return true;
}

const char* KillStreakSoundDisplayName() {
	const char* p = strrchr(g_killStreakSound, '/');
	return (p && p[1]) ? p + 1 : g_killStreakSound;
}

void KillStreakSettingsResetDefaults() {
	g_optKillStreakHud = false;
	g_killStreakWindowSec = 8;
	g_killStreakHudStyle = killstreak_hud::kDefaultStyle;
	g_optKillStreakSound = false;
	g_killStreakSound[0] = 0;
	KillStreakHudResetPos();
	KillStreakHudClear();
}

static void KillStreakSoundFileSave(SkeetoSettingsSnapshot& out) {
	out.Print("killstreakhud_sound_file=%s\n", g_killStreakSound);
}

static void KillStreakSoundFileLoad(const char* key, const char* value) {
	if (!_stricmp(key, "killstreakhud_sound_file")) sscanf(value, "%127[^\r\n]", g_killStreakSound);
}

static const SkeetoSettingsField kKillStreakFields[] = {
	SkeetoField("killstreakhud", g_optKillStreakHud),
	SkeetoField("killstreakhud_window", g_killStreakWindowSec),
	SkeetoField("killstreakhud_style", g_killStreakHudStyle).Normalize([](int v) -> int { return killstreak_hud::NormalizeStyle(v); }),
	SkeetoField("killstreakhud_sound", g_optKillStreakSound),
	SkeetoCustomLines(&KillStreakSoundFileSave),
	SkeetoField("killstreakhud_abs", g_killStreakHudAbs),
	SkeetoField("killstreakhud_align", g_killStreakHudAlign),
	SkeetoField("killstreakhud_offset_x", g_killStreakHudOffX),
	SkeetoField("killstreakhud_offset_y", g_killStreakHudOffY),
	SkeetoField("killstreakhud_scale", g_killStreakHudScale),
	SkeetoField("killstreakhud_font_title", g_killStreakHudFontTitle),
	SkeetoField("killstreakhud_font_count", g_killStreakHudFontCount),
};

static void KillStreakClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "killstreakhud_sound_file"); }

struct KillStreakSettingsReg {
	KillStreakSettingsReg() {
		SkeetoSettingsRegisterFields("killstreak_hud", kKillStreakFields, &KillStreakSoundFileLoad, &KillStreakSettingsResetDefaults, false, &KillStreakClaims);
	}
};
static KillStreakSettingsReg g_killStreakSettingsReg;
