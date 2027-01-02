#include "hud/shared/skeeto_hud_text_fit.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/satellite/skeeto_voice_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/satellite/skeeto_voice_hud_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/skeeto_feature_gate.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdint>

unsigned long g_voiceHudFontId = 0;
int g_voiceHudFontTall = 0;

bool g_optVoiceHud = false;     // speaking-player chips; CVoiceStatus bits, no ent scan
bool g_voiceHudAbs = false;
int g_voiceHudAlign = 4;
int g_voiceHudOffX = 0;
int g_voiceHudOffY = 0;
int g_voiceHudFont = 16;
int g_voiceHudScale = 100;
int g_voiceHudLayoutFont = 16;

// =============================================================================
// Voice speaking chips HUD. Menu stays on the bus.
// =============================================================================

// Paint-thread only. Same CVoiceStatus fields the stock HUD reads:
//   +0x10 DWORD  = other players currently speaking (CHudVoiceStatus)
//   +0x25 byte   = local recording flag (PTT or automatic recording)
//   +0x284c float = first local slot VOX deadline, in client time
// Never walks the entity table. Name lookup only for newly set speakers.
static constexpr int kVoiceHudMax = 8;
static constexpr int kVoiceHudHoldMs = 180;
static void** g_voiceHudMgrSlot = nullptr;
static bool g_voiceHudTried = false;
static int g_voiceHudSpeakLogLeft = 8;
struct VoiceHudCache {
	wchar_t name[32];
	DWORD holdUntil;
	bool live;
	bool skip;
};
static VoiceHudCache g_voiceHudCache[32]{};

void VoiceHudClear() {
	memset(g_voiceHudCache, 0, sizeof(g_voiceHudCache));
}

static void* VoiceHudMgr() {
	if (!g_voiceHudTried) {
		if (!GetModuleHandleA("client.dll")) return nullptr;
		g_voiceHudTried = true;
		const uintptr_t hit = FindPat("client.dll", "A1 ?? ?? ?? ?? 85 C0 75 25 68 74 28 00 00");
		if (hit) EntRead(reinterpret_cast<void*>(hit),1,&g_voiceHudMgrSlot);
		Log("voice-hud: mgr-slot=%p", g_voiceHudMgrSlot);
	}
	void* mgr = nullptr;
	return EntRead(g_voiceHudMgrSlot, 0, &mgr) ? mgr : nullptr;
}

VoiceSpeakers VoiceHudSpeakers() {
	VoiceSpeakers speakers{};
	if (const auto mgr = VoiceHudMgr()) {
		EntRead(mgr, 0x10, &speakers.remote);
		uint8_t local = 0;
		EntRead(mgr, 0x25, &local);
		if (local) {
			// VOX leaves capture open between words. Use the game's existing
			// half-second hold, not microphone data or a second local clock.
			const int vox = CvarGetIntRange("voice_vox",0,1,0);
			float until = 0;
			speakers.local = !vox || (EntRead(mgr,0x284C,&until) && EngClientCurTime() < until);
		}
	}
	return speakers;
}

// A stylized transmission pulse driven by the existing talk/hold state.
// It deliberately does not sample voice audio or imply an input level.
static void VoiceHudPulse(int x, int cy, int sc, int phase, COLORREF ink, int alpha) {
	const int tall[] = { 7, 14, 9, 17, 8 };
	for (int i = 0; i < 5; ++i) {
		const int t = (phase + i * 17) % 84;
		const int crest = t <= 42 ? t : 84 - t;
		const int h = HudScalePx(3 + (tall[i] - 3) * crest * alpha / (42 * 255), sc);
		const int left = x + HudScalePx(4 + i * 5, sc);
		SurfColor(GetRValue(ink), GetGValue(ink), GetBValue(ink), alpha);
		SurfFill(left, cy - h / 2, left + HudScalePx(3, sc), cy + (h + 1) / 2);
	}
}

void VoiceHudPaint() {
	const bool preview = HudMenuPage(kMenuPageVoiceHud);
	if (!HudWantsDraw(g_optVoiceHud, kMenuPageVoiceHud)) return;
	if (!g_optVoiceHud && !preview) {
		VoiceHudClear();
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf()) {
		if (!preview) VoiceHudClear();
		return;
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	const DWORD now = SkeetoAnimationMs();
	const auto speakers = preview ? VoiceSpeakers{} : VoiceHudSpeakers();
	uint32_t bits = speakers.remote;
	const bool localTalk = speakers.local;
	const int localEnt = EngLocal();
	if (localTalk && localEnt >= 1 && localEnt <= 32)
		bits |= (1u << (localEnt - 1));
	if (!preview && g_voiceHudSpeakLogLeft > 0 && (bits || localTalk)) {
		--g_voiceHudSpeakLogLeft;
		Log("voice-hud: bits=%08x local=%d ent=%d", bits, localTalk ? 1 : 0, localEnt);
	}
	struct Row { const wchar_t* name; int alpha; bool local; };
	Row rows[kVoiceHudMax]{};
	int n = 0;
	if (preview) {
		rows[n++] = { UiText(UiId::Text_bd40abe0, L"你自己"), 255, true };
		rows[n++] = { L"SteamName_ExampleLongID", 255, false };
	} else {
		for (int i = 0; i < 32 && n < kVoiceHudMax; ++i) {
			VoiceHudCache& c = g_voiceHudCache[i];
			const bool isLocal = (i + 1) == localEnt;
			const bool talking = (bits & (1u << i)) != 0;
			if (talking) {
				if (c.skip && !isLocal) continue;
				if (!c.name[0]) {
					PlayerInfo pi{};
					if (!EngPlayerInfo(i + 1, &pi) || !pi.name[0]
						|| (!isLocal && PlayerInfoIsBot(pi))) {
						c.skip = !isLocal;
						continue;
					}
					MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, c.name, 32);
					c.name[31] = 0;
				}
				c.skip = false;
				c.live = true;
				c.holdUntil = now + (DWORD)kVoiceHudHoldMs;
			} else {
				c.skip = false;
				c.live = false;
				if (!c.name[0] || (LONG)(now - c.holdUntil) >= 0) {
					c.name[0] = 0;
					c.holdUntil = 0;
					continue;
				}
			}
			if (!c.name[0]) continue;
			int a = 255;
			if (!c.live && c.holdUntil) {
				const DWORD left = c.holdUntil - now;
				a = (int)(left * 255u / (DWORD)kVoiceHudHoldMs);
				if (a < 0) a = 0;
				if (a > 255) a = 255;
			}
			rows[n++] = { c.name, a, isLocal };
		}
	}
	if (n <= 0 && HudLayoutPeer(g_optVoiceHud, kMenuPageVoiceHud)) {
		rows[n++] = { UiText(UiId::Text_bd40abe0, L"你自己"), 255, true };
		rows[n++] = { L"SteamName_ExampleLongID", 255, false };
	}
	if (n <= 0) return;
	ClampVoiceHud();
	const int sc = HudClampScale(g_voiceHudScale);
	const int fontPx = (std::max)(kSurfOwnedFontMinPx, HudScalePx(g_voiceHudLayoutFont, sc));
	if (!g_voiceHudFontId || g_voiceHudFontTall != fontPx) {
		static SurfOwnedHudFont voiceFont;
		g_voiceHudFontId = SurfAcquireOwnedHudFont(voiceFont, fontPx, 700,
			kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline);
		g_voiceHudFontTall = fontPx;
	}
	const unsigned long font = g_voiceHudFontId;
	if (!font) return;
	const int iconW = HudScalePx(32, sc);
	const int gapX = HudScalePx(6, sc);
	const int rowH = (fontPx > HudScalePx(16, sc) ? fontPx : HudScalePx(16, sc)) + HudScalePx(8, sc);
	const int gapY = HudScalePx(2, sc);
	const int pad = HudScalePx(10, sc);
	int maxW = 0, widths[kVoiceHudMax]{};
	wchar_t names[kVoiceHudMax][32]{};
	for (int i = 0; i < n; ++i) {
		wcscpy_s(names[i], rows[i].name);
		const int fixed = iconW + gapX + pad;
		int measured = SurfTextWFont(font, names[i]);
		if (measured > sw - fixed) {
			hud_text::FitText(names[i], sw - fixed, [font](const wchar_t* t) { return SurfTextWFont(font, t); });
			measured = SurfTextWFont(font, names[i]);
		}
		widths[i] = fixed + measured;
		if (widths[i] > maxW) maxW = widths[i];
	}
	const int panelW = maxW;
	const int panelH = n * rowH + (n - 1) * gapY;
	int x = 0, y = 0;
	if (!g_voiceHudAbs) {
		g_voiceHudOffX = (sw - panelW) / 2;
		g_voiceHudOffY = sh / 2 + HudScalePx(36, sc);
		if (g_voiceHudOffX < 0) g_voiceHudOffX = 0;
		if (g_voiceHudOffY < 0) g_voiceHudOffY = 0;
		g_voiceHudAbs = true;
		RequestDeferredSettingsSave(GetTickCount() + 800);
	}
	HudPlaceAbs(sw, sh, panelW, panelH, g_voiceHudOffX, g_voiceHudOffY, &x, &y);
	const int pulse = (int)(now % 840u) / 10;
	for (int i = 0; i < n; ++i) {
		const int cy0 = y + i * (rowH + gapY);
		const COLORREF ink = rows[i].local ? RGB(255, 198, 111) : RGB(101, 234, 247);
		const int a = rows[i].alpha;
		skfinish::Plate(x, cy0, widths[i], rowH, ink, 105 * a / 255);
		VoiceHudPulse(x + gapX, cy0 + rowH / 2, sc, pulse + i * 13, ink, a);
		const int fade = (255 - a) / 3;
		SurfTextAt(font, x + iconW + gapX, cy0 + (rowH - fontPx) / 2,
			RGB(251 - fade, 248 - fade, 237 - fade), names[i]);
	}
}

void ClampVoiceHud() {
	if (g_voiceHudAlign < 0) g_voiceHudAlign = 0;
	if (g_voiceHudAlign > 5) g_voiceHudAlign = 5;
	ClampHudAbsCoord(g_voiceHudAbs, &g_voiceHudOffX, &g_voiceHudOffY, -400, 600);
	HudClampFont(&g_voiceHudFont);
	g_voiceHudScale = HudClampScale(g_voiceHudScale);
	g_voiceHudLayoutFont = g_voiceHudFont;
}

void VoiceHudInvalidateFont() {
	g_voiceHudFontId = 0;
	g_voiceHudFontTall = 0;
}

void VoiceHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_voiceHudAbs, &g_voiceHudOffX, &g_voiceHudOffY, g_voiceHudAlign, dx, dy);
}

void VoiceHudResetPos() {
	g_voiceHudAbs = false;
	g_voiceHudAlign = 4;
	g_voiceHudOffX = 0;
	g_voiceHudOffY = 0;
	g_voiceHudFont = 16;
	g_voiceHudScale = 100;
	g_voiceHudLayoutFont = 16;
}

void VoiceHudResetForSettingsLoad() {
	g_optVoiceHud = false;
	VoiceHudClear();
	VoiceHudResetPos();
}

static const SkeetoSettingsField kVoiceHudFields[] = {
	SkeetoField("voice_hud", g_optVoiceHud),
	SkeetoField("voice_hud_abs", g_voiceHudAbs),
	SkeetoField("voice_hud_align", g_voiceHudAlign),
	SkeetoField("voice_hud_offset_x", g_voiceHudOffX),
	SkeetoField("voice_hud_offset_y", g_voiceHudOffY),
	SkeetoField("voice_hud_font", g_voiceHudFont),
	SkeetoField("voice_hud_scale", g_voiceHudScale),
};

struct VoiceHudSettingsReg {
	VoiceHudSettingsReg() {
		SkeetoSettingsRegisterFields("voice_hud", kVoiceHudFields, nullptr, &VoiceHudResetForSettingsLoad, true);
	}
};
static VoiceHudSettingsReg g_voiceHudSettingsReg;
