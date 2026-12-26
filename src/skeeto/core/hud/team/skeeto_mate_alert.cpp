#include "clientux/system/skeeto_bot_names.h"
#include "hud/team/skeeto_mate_alert.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/team/skeeto_mate_alert_card.h"
#include "hud/team/skeeto_survivor_readout.h"
#include "hud/team/skeeto_mate_alert_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "hud/satellite/skeeto_hud.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdint>

// =============================================================================
// Mate alert HUD (last life / low HP / rescue). Menu stays on the bus.
// =============================================================================

bool g_optMateLastLife = false;
bool g_optMateSave = false;
bool g_optMateLowHp = false;
bool g_mateAlertTexture[3] = {true, true, true};
const int kMateDefY[3] = { 40, 180, 320 };
MatePlace g_matePlace[3] = {
	{ false, 0, 18, 40, 100 },
	{ false, 0, 18, 180, 100 },
	{ false, 0, 18, 320, 100 },
};

static constexpr int kMateAlertMax = 6;
static constexpr DWORD kMateAlertLifeMs = 5000;
static constexpr int kMateLast = 0, kMateLow = 1, kMateSave = 2;
struct MateAlertRow {
	int kind;
	int pendingBotUid;
	wchar_t name[24];
	DWORD born;
};
static MateAlertRow g_mateAlert[kMateAlertMax]{};
static int g_mateAlertN = 0;
// Follows the teammate, not the card slot: the roster compacts when anyone leaves.
struct MateTrack {
	int ent; // 0 = free
	int userid;
	bool third;
	bool lowTold;
	DWORD lowSince;
};
static MateTrack g_mateTrack[kTeamHudMax]{};
static SurfOwnedHudFont g_mateFontMain[3]{}, g_mateFontTag[3]{};

void ClampMateAlert() {
	for (int i = 0; i < 3; ++i) {
		MatePlace& p = g_matePlace[i];
		if (p.align < 0) p.align = 0;
		if (p.align > 5) p.align = 5;
		ClampHudAbsCoord(p.abs, &p.ox, &p.oy, -400, 600);
		p.scale = HudClampScale(p.scale);
	}
}

void MateAlertResetKind(int kind) {
	if (kind < 0 || kind > 2) return;
	MatePlace& p = g_matePlace[kind];
	p.abs = false;
	p.align = 0;
	p.ox = 18;
	p.oy = kMateDefY[kind];
}

void MateAlertInvalidateFont() {
	for (int i = 0; i < 3; ++i) {
		g_mateFontMain[i] = {};
		g_mateFontTag[i] = {};
	}
}

void MateAlertClear() {
	memset(g_mateAlert, 0, sizeof(g_mateAlert));
	g_mateAlertN = 0;
	memset(g_mateTrack, 0, sizeof(g_mateTrack));
}

void MateAlertResetPos() {
	for (int i = 0; i < 3; ++i) {
		MateAlertResetKind(i);
		g_matePlace[i].scale = 100;
	}
}

void MateAlertDropKind(int kind) {
	if (kind < 0 || kind > 2) return;
	int w = 0;
	for (int i = 0; i < g_mateAlertN; ++i) {
		if (g_mateAlert[i].kind == kind) continue;
		if (w != i) g_mateAlert[w] = g_mateAlert[i];
		++w;
	}
	for (int i = w; i < g_mateAlertN; ++i)
		g_mateAlert[i] = MateAlertRow{};
	g_mateAlertN = w;
}

void MateAlertNudgeScreen(int kind, int dx, int dy) {
	if (kind < 0 || kind > 2) return;
	MatePlace& p = g_matePlace[kind];
	HudNudgeAbs(&p.abs, &p.ox, &p.oy, p.align, dx, dy);
}

static void MateAlertPush(int kind, const wchar_t* name, int pendingBotUid = 0) {
	if (!name || !name[0]) name = UiText(UiId::Text_5778ab6e, L"队友");
	MateAlertRow row{};
	row.kind = kind;
	row.pendingBotUid = pendingBotUid;
	row.born = SkeetoAnimationMs();
	wcsncpy(row.name, name, 23);
	row.name[23] = 0;
	if (g_mateAlertN < kMateAlertMax)
		++g_mateAlertN;
	for (int i = g_mateAlertN - 1; i > 0; --i)
		g_mateAlert[i] = g_mateAlert[i - 1];
	g_mateAlert[0] = row;
}

void MateAlertOnRescue(int helper) {
	if (!g_optMateSave || helper <= 0) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	PlayerInfo pi{};
	const bool havePlayer = EngPlayerInfo(helper, &pi) && pi.userid > 0;
	static int s_helperUid = 0;
	static DWORD s_at = 0;
	const DWORD now = GetTickCount();
	if (havePlayer && pi.userid == s_helperUid && now - s_at < 1200u) return;
	s_helperUid = havePlayer ? pi.userid : 0;
	s_at = now;
	// Idle or takeover can recycle the entity between roster gathers.
	if (havePlayer) {
		for (const auto& slot : g_teamHudSlots) {
			if (slot.ent == helper && slot.userid == pi.userid && slot.name[0]) {
				MateAlertPush(kMateSave, slot.name);
				return;
			}
		}
	}
	// Preserve the event fallback and defer character resolution to Paint.
	wchar_t name[24]{};
	if (havePlayer) KillFeedCopyUtf8(name, _countof(name), pi.name);
	const int pendingBotUid = havePlayer && g_optClientBotNames && PlayerInfoIsBot(pi) ? pi.userid : 0;
	MateAlertPush(kMateSave, name, pendingBotUid);
}

static void MateAlertSample() {
	if (!g_optMateLastLife && !g_optMateLowHp) {
		memset(g_mateTrack, 0, sizeof(g_mateTrack));
		return;
	}
	const DWORD now = GetTickCount();
	MateTrack next[kTeamHudMax]{};
	bool claimed[kTeamHudMax]{};
	for (int i = 0; i < kTeamHudMax; ++i) {
		const TeamHudSlot& s = g_teamHudSlots[i];
		if (!s.present || s.isLocal || s.dead || s.ent <= 0) continue;
		const bool low = g_optMateLowHp && !s.incap && s.hp > 0 && s.hp <= 39;
		int found = -1;
		for (int j = 0; s.userid > 0 && j < kTeamHudMax; ++j)
			if (!claimed[j] && g_mateTrack[j].ent && g_mateTrack[j].userid == s.userid) { found = j; break; }
		// Entity index only bridges samples where either side has no userid.
		for (int j = 0; found < 0 && j < kTeamHudMax; ++j)
			if (!claimed[j] && g_mateTrack[j].ent == s.ent
				&& (s.userid <= 0 || g_mateTrack[j].userid <= 0)) found = j;
		MateTrack& t = next[i];
		if (found < 0) {
			t = { s.ent, s.userid, s.third, false, low ? now : 0 };
			continue;
		}
		claimed[found] = true;
		t = g_mateTrack[found];
		t.ent = s.ent;
		if (s.userid > 0) t.userid = s.userid;
		if (g_optMateLastLife && s.third && !t.third && s.name[0])
			MateAlertPush(kMateLast, s.name);
		if (!low) {
			t.lowSince = 0;
			t.lowTold = false;
		} else if (!t.lowTold) {
			if (!t.lowSince)
				t.lowSince = now;
			else if (s.name[0] && (LONG)(now - t.lowSince) >= 10000) {
				MateAlertPush(kMateLow, s.name);
				t.lowTold = true;
			}
		}
		t.third = s.third;
	}
	memcpy(g_mateTrack, next, sizeof(g_mateTrack));
}

static void MateAlertTone(int kind, int* r, int* g, int* b) {
	if (kind == kMateLow) { *r = 255; *g = 196; *b = 64; return; }
	if (kind == kMateSave) { *r = 90; *g = 220; *b = 255; return; }
	*r = 255; *g = 72; *b = 84;
}

static const wchar_t* MateAlertTag(int kind) {
	// These short alert tags intentionally remain English in Chinese mode too:
	// they are the compact semantic labels for the three alert designs.
	if (kind == kMateLow) return UiText(UiId::Text_5b7e4c19, L"Movement Slowed");
	if (kind == kMateSave) return UiText(UiId::Text_8e4fa2c6, L"Saved You");
	return UiText(UiId::Text_c7d91a53, L"Last Life");
}

static void MateAlertMain(wchar_t* dst, int cap, int kind, const wchar_t* name) {
	if (!name || !name[0]) name = UiText(UiId::Text_5778ab6e, L"队友");
	if (kind == kMateLow)
		swprintf_s(dst, (size_t)cap, UiText(UiId::Text_6f2c8b47, L"%s：Pills Here?"), name);
	else if (kind == kMateSave)
		swprintf_s(dst, (size_t)cap, UiText(UiId::Text_dc090d42, L"%s暂时取消了你的观战资格"), name);
	else
		swprintf_s(dst, (size_t)cap, UiText(UiId::Text_4a2f9073, L"%s即将抵达观战席"), name);
}

static bool MateAlertKindOn(int kind) {
	if (kind == kMateLow) return g_optMateLowHp;
	if (kind == kMateSave) return g_optMateSave;
	return kind == kMateLast && g_optMateLastLife;
}

static int MateAlertKindPage(int kind) {
	if (kind == kMateLow) return kMenuPageMateLow;
	if (kind == kMateSave) return kMenuPageMateSave;
	return kMenuPageMateLast;
}

// The untextured marks are rectilinear so their strokes stay sharp at
// small sizes without scanline fills. Negative space carries the state.
static void MateAlertIcon(int kind, int cx, int cy, int a, int sc, COLORREF tint) {
	const int side = HudScalePx(13, sc);
	const int u = HudScalePx(3, sc);
	SurfColor(GetRValue(tint), GetGValue(tint), GetBValue(tint), a);
	if (kind == kMateLow) {
		// One remaining health cell beside a medical cross.
		const int left = cx - side;
		const int top = cy - side / 2;
		const int cell = HudScalePx(6, sc);
		for (int i = 0; i < 3; ++i) {
			const int px = left + i * (cell + u);
			SurfColor(255, 195, 87, i ? a / 4 : a);
			SurfFill(px, top, px + cell, top + side);
		}
		survivor::Cross(cx + side + u, top + u / 2, side - u, tint, a);
	} else if (kind == kMateLast) {
		SurfFill(cx - u, cy - side, cx + u, cy + u);
		SurfFill(cx - u, cy + side - 2 * u, cx + u, cy + side);
		for (int sign = -1; sign <= 1; sign += 2) {
			const int edge = cx + sign * side;
			SurfFill(edge - u / 2, cy - side / 2, edge + (u + 1) / 2, cy + side / 2);
		}
	} else {
		survivor::Cross(cx - side, cy - side, 2 * side, tint, a);
		SurfColor(249, 252, 246, a);
		SurfFill(cx - u, cy - u, cx + u, cy + u);
	}
}

static int MateAlertCardTexture(int kind) {
	if (!g_mateAlertTexture[kind]) return -1;
	static constexpr const char* materials[] = {
		"skeeto/mate_alert/last_life", "skeeto/mate_alert/low_health",
		"skeeto/mate_alert/key_protection"
	};
	const int id = SurfHudMat(materials[kind]);
	int w = 0, h = 0;
	return SurfHudMatSize(id, &w, &h) && w == mate_card::TextureWidth
		&& h == mate_card::TextureHeight ? id : -1;
}

static bool MateAlertDrawCard(int texture, int x, int y, int height, mate_card::Layout card, int alpha) {
	constexpr float u0 = float(mate_card::LeftPixels) / mate_card::TextureWidth;
	constexpr float u1 = 1.f - float(mate_card::RightPixels) / mate_card::TextureWidth;
	constexpr float v1 = float(mate_card::ArtHeight) / mate_card::TextureHeight;
	SurfColor(255, 255, 255, alpha);
	const int x1 = x + card.left;
	const int x2 = x + card.width - card.right;
	const int y2 = y + height;
	return SurfDrawTexturedUv(x, y, x1, y2, texture, 0.f, 0.f, u0, v1)
		&& SurfDrawTexturedUv(x1, y, x2, y2, texture, u0, 0.f, u1, v1)
		&& SurfDrawTexturedUv(x2, y, x + card.width, y2, texture, u1, 0.f, 1.f, v1);
}

void MateAlertPaint() {
	const int previewKind = HudMenuPage(kMenuPageMateLast) ? kMateLast
		: HudMenuPage(kMenuPageMateLow) ? kMateLow
		: HudMenuPage(kMenuPageMateSave) ? kMateSave : -1;
	const bool live = g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn()
		&& g_engine && EngInGame() && !EngDrawingLoading();
	if (g_optMateSave && live)
		WorldNoticeRescuePump();
	if (live && (g_optMateLastLife || g_optMateLowHp))
		MateAlertSample();
	bool any = false;
	for (int kind = 0; kind < 3; ++kind) {
		if (HudWantsDraw(MateAlertKindOn(kind), MateAlertKindPage(kind)))
			any = true;
	}
	if (!any) {
		if (g_mateAlertN) MateAlertClear();
		return;
	}
	if (previewKind < 0 && !live) return;

	const DWORD now = SkeetoAnimationMs();
	int w = 0;
	for (int i = 0; i < g_mateAlertN; ++i) {
		MateAlertRow& r = g_mateAlert[i];
		if ((LONG)(now - r.born) >= (LONG)kMateAlertLifeMs) continue;
		if (!MateAlertKindOn(r.kind)) continue;
		if (r.pendingBotUid) {
			BotNameCopyDisplayForUser(r.pendingBotUid, r.name, _countof(r.name));
			r.pendingBotUid = 0;
		}
		if (w != i) g_mateAlert[w] = r;
		++w;
	}
	for (int i = w; i < g_mateAlertN; ++i)
		g_mateAlert[i] = MateAlertRow{};
	g_mateAlertN = w;

	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	ClampMateAlert();

	for (int kind = 0; kind < 3; ++kind) {
		const bool preview = previewKind == kind;
		if (!HudWantsDraw(MateAlertKindOn(kind), MateAlertKindPage(kind)))
			continue;
		MateAlertRow show[kMateAlertMax]{};
		int n = 0;
		if (preview) {
			const wchar_t* names[3] = { L"Nick", L"Zoey", L"Ellis" };
			wcsncpy(show[0].name, names[kind], 23);
			show[0].name[23] = 0;
			show[0].kind = kind;
			show[0].born = now;
			n = 1;
		} else {
			for (int i = 0; i < g_mateAlertN && n < kMateAlertMax; ++i) {
				if (g_mateAlert[i].kind != kind) continue;
				show[n++] = g_mateAlert[i];
			}
		}
		if (n <= 0 && HudLayoutPeer(MateAlertKindOn(kind), MateAlertKindPage(kind))) {
			const wchar_t* names[3] = { L"Nick", L"Zoey", L"Ellis" };
			wcsncpy(show[0].name, names[kind], 23);
			show[0].name[23] = 0;
			show[0].kind = kind;
			show[0].born = now;
			n = 1;
		}
		if (n <= 0) continue;

		const int sc = HudClampScale(g_matePlace[kind].scale);
		// Surface clamps small fonts to its minimum size. Place both lines
		// by the actual raster heights, even at the smallest HUD scale.
		const auto mainFont = HudAcquireLayoutFont(HudScalePx(16, sc), g_mateFontMain[kind], 700);
		const auto tagFont = HudAcquireLayoutFont(HudScalePx(11, sc), g_mateFontTag[kind], 700);
		if (!mainFont || !tagFont) continue;
		const int mainPx = g_mateFontMain[kind].linePx;
		const int tagPx = g_mateFontTag[kind].linePx;
		const int padT = HudScalePx(16, sc);
		const int lineGap = HudScalePx(14, sc);
		const int padB = HudScalePx(16, sc);
		const int rowH = padT + tagPx + lineGap + mainPx + padB;
		const int gap = HudScalePx(10, sc);
		const int iconW = HudScalePx(64, sc);
		const int cardPad = HudScalePx(10, sc);
		const int cardLimit = sw - HudScalePx(12, sc);
		int texture = MateAlertCardTexture(kind);
		if (!mate_card::Measure(rowH, 0, cardPad, cardLimit).width) texture = -1;
		wchar_t mains[kMateAlertMax][72]{};
		int rowW[kMateAlertMax]{};
		mate_card::Layout cards[kMateAlertMax]{};
		const wchar_t* tag = MateAlertTag(kind);
		const auto mainWidth = [mainFont](const wchar_t* s) { return SurfTextWFont(mainFont, s); };
		const auto tagWidth = [tagFont](const wchar_t* s) { return SurfTextWFont(tagFont, s); };
		const int tagW = tagWidth(tag);
		int maxW = 0;
		for (int i = 0; i < n; ++i) {
			MateAlertMain(mains[i], 72, show[i].kind, show[i].name);
			const int tw = mainWidth(mains[i]);
			const int textW = tw > tagW ? tw : tagW;
			if (texture >= 0) {
				cards[i] = mate_card::Measure(rowH, textW, cardPad, cardLimit);
				rowW[i] = cards[i].width;
				if (tw > cards[i].textWidth) hud_text::FitText(mains[i], cards[i].textWidth, mainWidth);
			} else {
				const int fixed = iconW + cardPad * 2;
				const int room = cardLimit - fixed;
				if (room <= 0) continue;
				if (tw > room) hud_text::FitText(mains[i], room, mainWidth);
				rowW[i] = fixed + (textW > room ? room : textW);
			}
			if (rowW[i] > maxW) maxW = rowW[i];
		}
		if (maxW <= 0) continue;
		MatePlace& place = g_matePlace[kind];
		if (!place.abs) {
			place.ox = HudScalePx(18, sc);
			place.oy = HudScalePx(kMateDefY[kind], sc);
			place.align = 0;
			place.abs = true;
		}
		int ax = 0, ay = 0;
		HudPlaceAbs(sw, sh, maxW, n * rowH + (n - 1) * gap, place.ox, place.oy, &ax, &ay);
		for (int i = 0; i < n; ++i) {
			int alpha = 235;
			if (!preview) {
				const DWORD age = now - show[i].born;
				if (age > kMateAlertLifeMs - 400)
					alpha = (int)(235 * (kMateAlertLifeMs - age) / 400);
			}
			if (alpha < 8) continue;
			int cr = 255, cg = 80, cb = 90;
			MateAlertTone(show[i].kind, &cr, &cg, &cb);
			const int x = ax;
			const int y = ay + i * (rowH + gap);
			const int rw = rowW[i];
			const int tagY = y + padT;
			const int mainY = tagY + tagPx + lineGap;
			const COLORREF ink = RGB(cr, cg, cb);
			const bool artwork = texture >= 0 && MateAlertDrawCard(texture, x, y, rowH, cards[i], alpha);
			const int tx = x + (artwork ? cards[i].left : iconW) + cardPad;
			const int room = artwork ? cards[i].textWidth : rw - iconW - 2 * cardPad;
			if (!artwork) {
				skfinish::Plate(x, y, rw, rowH, ink, alpha * 110 / 235);
				MateAlertIcon(kind, x + iconW / 2, y + rowH / 2, alpha, sc, ink);
				// The shrinking rule indicates time remaining on a notification,
				// never an estimate of the survivor's current health.
				const DWORD age = now - show[i].born;
				const int remaining = room * (kMateAlertLifeMs - age) / kMateAlertLifeMs;
				const int bottom = y + rowH - HudScalePx(7, sc);
				SurfColor(cr, cg, cb, alpha / 2);
				SurfFill(tx, bottom - 1, tx + remaining, bottom);
			}
			wchar_t fittedTag[40]{};
			wcscpy_s(fittedTag, tag);
			if (tagW > room) hud_text::FitText(fittedTag, room, tagWidth);
			SurfTextAt(tagFont, tx, tagY, ink, fittedTag);
			SurfTextAt(mainFont, tx, mainY, RGB(255, 248, 234), mains[i]);
		}
	}
}

void MateAlertSettingsResetDefaults() {
	g_optMateLastLife = false;
	g_optMateSave = false;
	g_optMateLowHp = false;
	for (bool& texture : g_mateAlertTexture) texture = true;
	MateAlertClear();
	MateAlertResetPos();
}

static const SkeetoSettingsField kMateAlertFields[] = {
	SkeetoField("mate_alert_last", g_optMateLastLife),
	SkeetoField("mate_alert_save", g_optMateSave),
	SkeetoField("mate_alert_lowhp", g_optMateLowHp),
	SkeetoField("mate_last_texture", g_mateAlertTexture[0]),
	SkeetoField("mate_low_texture", g_mateAlertTexture[1]),
	SkeetoField("mate_save_texture", g_mateAlertTexture[2]),
	SkeetoField("mate_last_abs", g_matePlace[0].abs).Flag(),
	SkeetoField("mate_last_align", g_matePlace[0].align),
	SkeetoField("mate_last_offset_x", g_matePlace[0].ox),
	SkeetoField("mate_last_offset_y", g_matePlace[0].oy),
	SkeetoField("mate_last_scale", g_matePlace[0].scale),
	SkeetoField("mate_low_abs", g_matePlace[1].abs).Flag(),
	SkeetoField("mate_low_align", g_matePlace[1].align),
	SkeetoField("mate_low_offset_x", g_matePlace[1].ox),
	SkeetoField("mate_low_offset_y", g_matePlace[1].oy),
	SkeetoField("mate_low_scale", g_matePlace[1].scale),
	SkeetoField("mate_save_abs", g_matePlace[2].abs).Flag(),
	SkeetoField("mate_save_align", g_matePlace[2].align),
	SkeetoField("mate_save_offset_x", g_matePlace[2].ox),
	SkeetoField("mate_save_offset_y", g_matePlace[2].oy),
	SkeetoField("mate_save_scale", g_matePlace[2].scale),
};

struct MateAlertSettingsReg {
	MateAlertSettingsReg() {
		SkeetoSettingsRegisterFields("mate_alert", kMateAlertFields, nullptr, &MateAlertSettingsResetDefaults);
	}
};
static MateAlertSettingsReg g_mateAlertSettingsReg;
