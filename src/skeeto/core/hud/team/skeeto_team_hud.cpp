#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_model_lookup.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "view/skeeto_xhair_palette.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/team.generated.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_roster.h"
#include "hud/team/skeeto_survivor_readout.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "settings/skeeto_cap_hud_settings.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "tab/skeeto_tab_avatar.h"
#include "hud/team/skeeto_survivor_gear.h"
#include <cstring>
#include <cstdio>
#include <cmath>
#include <cwchar>
#include <algorithm>

int g_selfHudX = 16;
int g_selfHudY = 520;

static int TeamHudPx(int v) {
	int s = g_teamHudPxOverride > 0 ? g_teamHudPxOverride : g_teamHudScale;
	if (s < kTeamHudScaleMin) s = kTeamHudScaleMin;
	if (s > kTeamHudScaleMax) s = kTeamHudScaleMax;
	const int autoPct = g_hudResolutionScalePct;
	int n = (v * s * autoPct + 5000) / 10000;
	return n < 1 ? 1 : n;
}

static int TeamHudFontPx() {
	int f = g_teamHudFont;
	if (f < kTeamHudFontMin) f = kTeamHudFontMin;
	if (f > kTeamHudFontMax) f = kTeamHudFontMax;
	const int autoPct = g_hudResolutionScalePct;
	f = (f * autoPct + 50) / 100;
	return f < 1 ? 1 : f;
}

bool g_optTeamHud = false;
bool g_optTeamWorldHud = false; // compact always-on HP tag above remote survivors
int g_teamHudFont = 22;
int g_teamHudSel = kTeamHudSelSelf; // 默认先挪自己的固定血条
int g_teamHudStyle = 0; // 0经典 1竞技条 2极简 3战术格 4大数字 5角色色 6切角框
int g_teamHudScale = 100;
int g_teamHudShow = kTeamHudShowAll; // 0全队 1仅自己
int g_teamHudMaxOthers = kTeamHudCardMax; // 1..kTeamHudCardMax teammate cards when not self-only
int g_teamHudPxOverride = 0; // paint-only scale (self card); avoids mutating g_teamHudScale mid-frame
int g_teamHudX[kTeamHudCardMax] = { 16, 16, 16, 16, 392, 392, 392, 392 };
int g_teamHudY[kTeamHudCardMax] = { 16, 124, 232, 340, 16, 124, 232, 340 };

static void TeamHudClampSelection() {
	g_teamHudSel = g_teamHudShow == kTeamHudShowSelf
		? kTeamHudSelSelf : std::clamp(g_teamHudSel, 0, kTeamHudSelSelf);
}

void TeamHudNormalizeLayout() {
	TeamHudClampSelection();
	if (g_teamHudStyle < 0) g_teamHudStyle = 0;
	if (g_teamHudStyle >= kTeamHudStyleCount) g_teamHudStyle = kTeamHudStyleCount - 1;
	if (g_teamHudScale < kTeamHudScaleMin) g_teamHudScale = kTeamHudScaleMin;
	if (g_teamHudScale > kTeamHudScaleMax) g_teamHudScale = kTeamHudScaleMax;
	g_teamHudScale = (g_teamHudScale / kTeamHudScaleStep) * kTeamHudScaleStep;
	if (g_teamHudScale < kTeamHudScaleMin) g_teamHudScale = kTeamHudScaleMin;
}

static void TeamHudCardWHAtScale(int* w, int* h, int scalePct) {
	int bw = 360, bh = 108;
	switch (g_teamHudStyle) {
	case 1: bw = 400; bh = 56; break;
	case 2: bw = 320; bh = 48; break;
	case 3: bw = 340; bh = 104; break;
	case 4: bw = 380; bh = 120; break;
	case 5: bw = 360; bh = 104; break;
	case 6: bw = 360; bh = 90; break;
	default: bw = 360; bh = 108; break;
	}
	int s = scalePct;
	if (s < kTeamHudScaleMin) s = kTeamHudScaleMin;
	if (s > kTeamHudScaleMax) s = kTeamHudScaleMax;
	const int autoPct = g_hudResolutionScalePct;
	if (w) *w = (bw * s * autoPct + 5000) / 10000;
	if (h) *h = (bh * s * autoPct + 5000) / 10000;
}

static void TeamHudCardWH(int* w, int* h) {
	TeamHudCardWHAtScale(w, h, g_teamHudScale);
}

const wchar_t* TeamHudStyleName(int s) {
	switch (s) {
	case 1: return UiText(UiId::Text_13974bf8, L"竞技条");
	case 2: return UiText(UiId::Text_d8cb2cee, L"极简");
	case 3: return UiText(UiId::Text_c487d4ab, L"战术格");
	case 4: return UiText(UiId::Text_be3acf81, L"大数字");
	case 5: return UiText(UiId::Text_c4522936, L"角色色");
	case 6: return UiText(UiId::Text_c9730865, L"切角框");
	default: return UiText(UiId::Text_045dc8f8, L"经典卡片");
	}
}

void TeamHudResetPos() {
	int cw = 368, ch = 96;
	TeamHudCardWH(&cw, &ch);
	const int gap = TeamHudPx(12);
	const int left = 16;
	const int right = 16 + cw + TeamHudPx(8);
	for (int i = 0; i < kTeamHudCardMax; ++i) {
		g_teamHudX[i] = (i < 4) ? left : right;
		g_teamHudY[i] = 16 + (i % 4) * (ch + gap);
	}
	// 自己的卡略大一档，默认摆在左栏下方，不跟角色栏位走
	const int selfScale = g_teamHudScale + 20;
	int sw = 368, sh = 96;
	TeamHudCardWHAtScale(&sw, &sh, (selfScale > kTeamHudScaleMax) ? kTeamHudScaleMax : selfScale);
	g_selfHudX = left;
	g_selfHudY = 16 + 4 * (ch + gap) + TeamHudPx(20);
}

void TeamHudNudgeScreen(int dx, int dy) {
	TeamHudClampSelection();
	if (g_teamHudSel == kTeamHudSelSelf)
		HudNudgeAbs(nullptr, &g_selfHudX, &g_selfHudY, 0, dx, dy);
	else
		HudNudgeAbs(nullptr, &g_teamHudX[g_teamHudSel], &g_teamHudY[g_teamHudSel], 0, dx, dy);
}
static const char* TeamHudFaceMat(int ch, bool incap) {
	static const char* k[] = {
		"vgui/s_panel_gambler", "vgui/s_panel_producer", "vgui/s_panel_coach", "vgui/s_panel_mechanic",
		"vgui/s_panel_namvet", "vgui/s_panel_teenangst", "vgui/s_panel_biker", "vgui/s_panel_manager"
	};
	static const char* ki[] = {
		"vgui/s_panel_gambler_incap", "vgui/s_panel_producer_incap", "vgui/s_panel_coach_incap", "vgui/s_panel_mechanic_incap",
		"vgui/s_panel_namvet_incap", "vgui/s_panel_teenangst_incap", "vgui/s_panel_biker_incap", "vgui/s_panel_manager_incap"
	};
	if (ch < 0 || ch >= 8) ch = 0;
	return incap ? ki[ch] : k[ch];
}

const wchar_t* TeamHudPlayerSlotLabel(int slot) {
	switch (slot) {
	case 0: return UiText(UiId::Text_10676922, L"玩家2");
	case 1: return UiText(UiId::Text_097c5863, L"玩家3");
	case 2: return UiText(UiId::Text_463dcea4, L"玩家4");
	case 3: return UiText(UiId::Text_5f26ffe5, L"玩家5");
	case 4: return UiText(UiId::Text_740bac26, L"玩家6");
	case 5: return UiText(UiId::Text_6d109d67, L"玩家7");
	case 6: return UiText(UiId::Text_ea8881a8, L"玩家8");
	case 7: return UiText(UiId::Text_f393b0e9, L"玩家9");
	default: return UiText(UiId::Text_a5c9176f, L"玩家?");
	}
}

COLORREF TeamHudCharColor(int ch) {
	switch (ch) {
	case 0: return RGB(232, 148, 72);  // Nick
	case 1: return RGB(204, 92, 148);  // Rochelle
	case 2: return RGB(92, 176, 84);   // Coach
	case 3: return RGB(232, 212, 72);  // Ellis
	case 4: return RGB(148, 156, 96);  // Bill
	case 5: return RGB(232, 132, 72);  // Zoey
	case 6: return RGB(88, 144, 204);  // Francis
	case 7: return RGB(200, 184, 140); // Louis
	default: return RGB(80, 210, 230);
	}
}

void TeamHudMatFlush() {
	// Map change frees materialsystem objects behind live vgui texture IDs.
	// Drop the whole cache; Paint recreates under the per-map create budget.
	HudMatOnLevelInit();
}

static void TeamHudDrawPrimaryIcon(int x, int y, int w, int h, int kind) {
	TeamHudDrawWepIconLetterbox(x, y, w, h, kind, nullptr);
}

int TeamHudBindPlayerFace(uint32_t steamAccount, int ch, bool incap) {
	if (g_optHudSteamAvatars && steamAccount) {
		const int tex = TabAvatarTex(steamAccount);
		if (tex >= 0) return tex;
	}
	return TeamHudBindFace(ch, incap);
}

int TeamHudBindFace(int ch, bool incap) {
	int id = SurfHudMat(TeamHudFaceMat(ch, incap));
	if (id >= 0) return id;
	if (incap) return SurfHudMat(TeamHudFaceMat(ch, false));
	return -1;
}

static int TeamHudBindSi(int cap) {
	const char* a = nullptr;
	const char* b = nullptr;
	const char* c = nullptr;
	switch (cap) {
	case kTeamCapSmoker:
		a = "vgui/hud/icon_smoker";
		b = "vgui/s_panel_smoking";
		c = "vgui/hud/l4d_icons/icon_smoker";
		break;
	case kTeamCapHunter:
		a = "vgui/hud/icon_hunter";
		b = "vgui/s_panel_pounced";
		c = "vgui/hud/l4d_icons/icon_hunter";
		break;
	case kTeamCapJockey:
		a = "vgui/hud/icon_jockey";
		b = "vgui/s_panel_ridden";
		c = "vgui/hud/l4d_icons/icon_jockey";
		break;
	case kTeamCapCharger:
	case kTeamCapChargerPummel:
		a = "vgui/hud/icon_charger";
		b = "vgui/s_panel_carried";
		c = "vgui/hud/l4d_icons/icon_charger";
		break;
	default:
		return -1;
	}
	const char* mats[3] = { a, b, c };
	for (int i = 0; i < 3; ++i) {
		if (!mats[i] || !mats[i][0]) continue;
		const int id = SurfHudMat(mats[i]);
		if (id >= 0) return id;
	}
	return -1;
}

COLORREF TeamHudCapColor(int cap) {
	switch (cap) {
	case kTeamCapSmoker: return RGB(160, 110, 62);
	case kTeamCapHunter: return RGB(72, 148, 255);
	case kTeamCapJockey: return RGB(255, 176, 64);
	case kTeamCapCharger:
	case kTeamCapChargerPummel: return RGB(72, 200, 96);
	default: return RGB(255, 90, 90);
	}
}

static int CapHudColorSlot(int cap) {
	switch (cap) {
	case kTeamCapHunter: return 0;
	case kTeamCapJockey: return 1;
	case kTeamCapSmoker: return 2;
	case kTeamCapCharger:
	case kTeamCapChargerPummel: return 3;
	default: return -1;
	}
}

COLORREF CapHudColor(int cap) {
	const int slot = CapHudColorSlot(cap);
	if (slot < 0) return TeamHudCapColor(cap);
	const int choice = g_capHudSettings.colors[slot];
	if (choice <= 0 || choice > kXhairColorCount) return TeamHudCapColor(cap);
	return kXhairColorRgb[choice - 1];
}

const wchar_t* CapHudColorName(int slot) {
	if (slot < 0 || slot >= 4) return UiText(UiId::Text_bd99cc81, L"默认");
	const int choice = g_capHudSettings.colors[slot];
	if (choice <= 0 || choice > kXhairColorCount) return UiText(UiId::Text_51154652, L"特感默认");
	return kXhairColorNames[choice - 1];
}

static const wchar_t* TeamHudCapLetter(int cap) {
	switch (cap) {
	case kTeamCapSmoker: return L"S";
	case kTeamCapHunter: return L"H";
	case kTeamCapJockey: return L"J";
	case kTeamCapCharger:
	case kTeamCapChargerPummel: return L"C";
	default: return L"!";
	}
}

static void TeamHudDrawSiMark(int x, int y, int sz, int cap) {
	if (sz < 12 || cap <= 0) return;
	// Keep the compact SI badge (box + H/J/S/C fallback letter) in sync with
	// the corresponding captured-HUD color selected by the user.
	const COLORREF c = CapHudColor(cap);
	SurfColor(8, 6, 10, 170);
	SurfFill(x, y, x + sz, y + sz);
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), 235);
	SurfOutline(x, y, x + sz, y + sz);
	const int id = TeamHudBindSi(cap);
	if (id >= 0) {
		SurfColor(255, 255, 255, 255);
		SurfDrawTextured(x + 2, y + 2, x + sz - 2, y + sz - 2, id);
		return;
	}
	if (g_teamFontSm)
		SurfTextAt(g_teamFontSm, x + 5, y + sz / 2 - 8, c, TeamHudCapLetter(cap));
}

static void TeamHudDrawCornerTicks(int x, int y, int w, int h, COLORREF rgb, int a) {
	int len = TeamHudPx(10);
	if (len < 6) len = 6;
	int t = TeamHudPx(2);
	if (t < 1) t = 1;
	SurfColor(GetRValue(rgb), GetGValue(rgb), GetBValue(rgb), a);
	SurfFill(x, y, x + len, y + t);
	SurfFill(x, y, x + t, y + len);
	SurfFill(x + w - len, y, x + w, y + t);
	SurfFill(x + w - t, y, x + w, y + len);
	SurfFill(x, y + h - t, x + len, y + h);
	SurfFill(x, y + h - len, x + t, y + h);
	SurfFill(x + w - len, y + h - t, x + w, y + h);
	SurfFill(x + w - t, y + h - len, x + w, y + h);
}

static unsigned long g_teamFont = 0;
static int g_teamFontPx = 0;
unsigned long g_teamFontSm = 0;
static int g_teamFontSmPx = 0;
static unsigned long g_teamFontLg = 0;
static int g_teamFontLgPx = 0;
unsigned long g_dirFont = 0;
int g_dirFontPx = 0;

void TeamHudInvalidateFonts() {
	g_teamFont = 0;
	g_teamFontSm = 0;
	g_teamFontLg = 0;
	g_dirFont = 0;
}

void TeamHudEnsureFonts() {
	if (g_teamHudFont < kTeamHudFontMin) g_teamHudFont = kTeamHudFontMin;
	if (g_teamHudFont > kTeamHudFontMax) g_teamHudFont = kTeamHudFontMax;
	const int want = TeamHudFontPx();
	int smWant = want * 5 / 6;
	if (smWant < 14) smWant = 14;
	int lgWant = want + 12;
	if (lgWant < 28) lgWant = 28;
	if (lgWant > 36) lgWant = 36;
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow;
	if (!g_teamFont || g_teamFontPx != want) {
		static SurfOwnedHudFont teamFont;
		g_teamFont = SurfAcquireOwnedHudFont(teamFont, want, 700, flags);
		g_teamFontPx = want;
	}
	if (!g_teamFontSm || g_teamFontSmPx != smWant) {
		static SurfOwnedHudFont teamSmallFont;
		g_teamFontSm = SurfAcquireOwnedHudFont(teamSmallFont, smWant, 600, flags);
		g_teamFontSmPx = smWant;
	}
	if (!g_teamFontLg || g_teamFontLgPx != lgWant) {
		static SurfOwnedHudFont teamLargeFont;
		g_teamFontLg = SurfAcquireOwnedHudFont(teamLargeFont, lgWant, 800, flags);
		g_teamFontLgPx = lgWant;
	}
	const int dirWant = HudFontPx(g_dirHudFont);
	if (!g_dirFont || g_dirFontPx != dirWant) {
		HudClampFont(&g_dirHudFont);
		static SurfOwnedHudFont directorFont;
		g_dirFont = SurfAcquireOwnedHudFont(directorFont, dirWant, 700, flags);
		g_dirFontPx = dirWant;
	}
}

const wchar_t* TeamHudMeleeLabel(const char* stem) {
	if (!stem || !stem[0]) return UiText(UiId::Text_2283d3cc, L"近战");
	if (!_stricmp(stem, "katana")) return UiText(UiId::Text_fafa9a64, L"武士刀");
	if (!_stricmp(stem, "fireaxe")) return UiText(UiId::Text_66adca8d, L"斧头");
	if (!_stricmp(stem, "machete")) return UiText(UiId::Text_13f55e5f, L"砍刀");
	if (!_stricmp(stem, "crowbar")) return UiText(UiId::Text_93928d5b, L"撬棍");
	if (!_stricmp(stem, "cricket_bat")) return UiText(UiId::Text_f6e691af, L"球棒");
	if (!_stricmp(stem, "baseball_bat")) return UiText(UiId::Text_f6e691af, L"球棒");
	if (!_stricmp(stem, "electric_guitar")) return UiText(UiId::Text_f7996760, L"吉他");
	if (!_stricmp(stem, "frying_pan")) return UiText(UiId::Text_ccef4908, L"平底锅");
	if (!_stricmp(stem, "golfclub") || !_stricmp(stem, "golf_club")) return UiText(UiId::Text_f6bd8e60, L"球杆");
	if (!_stricmp(stem, "pitchfork")) return UiText(UiId::Text_f354c80f, L"叉子");
	if (!_stricmp(stem, "shovel")) return UiText(UiId::Text_9611e90c, L"铲子");
	if (!_stricmp(stem, "tonfa")) return UiText(UiId::Text_7c315bdf, L"警棍");
	if (!_stricmp(stem, "knife") || !_stricmp(stem, "knife_t")) return UiText(UiId::Text_fd7c1e8d, L"小刀");
	if (!_stricmp(stem, "riotshield") || !_stricmp(stem, "riot_shield")) return UiText(UiId::Text_9cb786d7, L"盾牌");
	return UiText(UiId::Text_2283d3cc, L"近战");
}

void TeamHudFillChamfer(int x, int y, int w, int h, int cut) {
	if (w < 12 || h < 12) {
		SurfFill(x, y, x + w, y + h);
		return;
	}
	if (cut < 6) cut = 6;
	if (cut > 18) cut = 18;
	if (cut > w / 4) cut = w / 4;
	if (cut > h / 3) cut = h / 3;
	if (cut < 2) {
		SurfFill(x, y, x + w, y + h);
		return;
	}
	SurfFill(x, y + cut, x + w, y + h - cut);
	for (int i = 0; i < cut; ++i) {
		const int topR = x + w - cut + i;
		if (topR > x)
			SurfFill(x, y + i, topR, y + i + 1);
		const int botL = x + cut - i;
		if (botL < x + w)
			SurfFill(botL, y + h - cut + i, x + w, y + h - cut + i + 1);
	}
}

COLORREF TeamHudHpCol(const TeamHudSlot& s) {
	if (s.dead) return RGB(152, 163, 178);
	if (s.incap) return RGB(255, 146, 85);
	if (s.hp <= 24) return RGB(255, 96, 102);
	if (s.hp <= 39) return RGB(255, 193, 85);
	return RGB(94, 235, 183);
}

void TeamHudPaintFaceAt(const TeamHudSlot& s, int layoutSlot, int fx, int fy, int face, bool empty) {
	(void)layoutSlot;
	const int faceCh = empty ? 0 : ((s.character >= 0 && s.character < 8) ? s.character : 0);
	const int idFace = TeamHudBindPlayerFace(empty ? 0 : s.steamAccount, faceCh, s.incap && !empty);
	if (idFace >= 0) {
		if (empty)
			SurfColor(255, 255, 255, 70);
		else if (s.dead)
			SurfColor(110, 110, 118, 255);
		else if (s.third)
			SurfColor(168, 170, 178, 255);
		else if (s.cap)
			SurfColor(255, 186, 186, 255);
		else
			SurfColor(255, 255, 255, 255);
		SurfDrawTextured(fx, fy, fx + face, fy + face, idFace);
	} else {
		SurfColor(30, 36, 46, 200);
		SurfFill(fx, fy, fx + face, fy + face);
		if (g_teamFontSm && g_teamFontSmPx <= face && SurfTextWFont(g_teamFontSm, TeamHudCharName(faceCh)) <= face - 3)
			SurfTextAt(g_teamFontSm, fx + 2, fy + (face - g_teamFontSmPx) / 2, RGB(200, 200, 200), TeamHudCharName(faceCh));
	}
	if (!empty && s.third && !s.dead) {
		SurfColor(12, 14, 18, 70);
		SurfFill(fx, fy, fx + face, fy + face);
		TeamHudDrawCornerTicks(fx, fy, face, face, RGB(236, 238, 246), 230);
		if (g_teamFontSm && face >= g_teamFontSmPx + 8) {
			const wchar_t* alert = UiText(UiId::Text_52abf014, L"危");
			const int bw = SurfTextWFont(g_teamFontSm, alert) + 6;
			const int bh = g_teamFontSmPx > 0 ? g_teamFontSmPx + 2 : 16;
			SurfColor(18, 18, 22, 210);
			SurfFill(fx + 2, fy + 2, fx + 2 + bw, fy + 2 + bh);
			SurfColor(236, 238, 246, 230);
			SurfOutline(fx + 2, fy + 2, fx + 2 + bw, fy + 2 + bh);
			SurfTextAt(g_teamFontSm, fx + 5, fy + 3, RGB(236, 238, 246), alert);
		}
	}
	if (!empty && s.cap && !s.dead) {
		const COLORREF cc = TeamHudCapColor(s.cap);
		SurfColor(GetRValue(cc), GetGValue(cc), GetBValue(cc), 42);
		SurfFill(fx, fy, fx + face, fy + TeamHudPx(4));
		SurfFill(fx, fy + face - TeamHudPx(4), fx + face, fy + face);
		const int mark = (std::min)(face, TeamHudPx(26));
		TeamHudDrawSiMark(fx + face - mark + 2, fy + face - mark + 2, mark, s.cap);
	}
}

static void TeamHudPaintPipsVert(int x, int y, int pw, int ph, int n, int hp, int tempHp, int capHp, COLORREF hc) {
	if (n > 10) n = 10;
	if (n < 4) n = 4;
	if (pw < 2 || ph < n * 2 - 1) return;
	if (hp < 0) hp = 0;
	if (tempHp < 0) tempHp = 0;
	if (capHp < 1) capHp = 1;
	const int gap = ph >= n * 3 ? TeamHudPx(2) : 1;
	int solidN = (hp * n + capHp / 2) / capHp;
	if (solidN > n) solidN = n;
	int totalN = ((hp + tempHp) * n + capHp / 2) / capHp;
	if (totalN > n) totalN = n;
	if (totalN < solidN) totalN = solidN;
	for (int i = 0; i < n; ++i) {
		const int cy = y + i * (ph + gap) / n;
		const int bottom = y + (i + 1) * (ph + gap) / n - gap;
		const int rank = n - 1 - i; // bottom = 0
		const COLORREF tint = rank < solidN ? hc : RGB(255, 195, 86);
		if (rank >= totalN) SurfColor(182, 212, 232, 58);
		else SurfColor(GetRValue(tint), GetGValue(tint), GetBValue(tint), 240);
		SurfFill(x, cy, x + pw, bottom);
	}
}

static void TeamHudPaintGear(const SurvivorGear& s, int wx, int wy,
	int wepW, int wepH, int item, int rightEdge) {
	// Pack left→right (pri / ammo / sec / items). Wide weapon cells keep native icon AR.
	int priKind = WeaponIsPrimary(s.wep) ? s.wep : TW_None;
	int secKind = WeaponIsSidearm(s.side) ? s.side : TW_None;
	if (!priKind && secKind) {
		priKind = secKind;
		secKind = TW_None;
	}
	if (WeaponIsThrowable(priKind) || WeaponIsKit(priKind) || WeaponIsPills(priKind))
		priKind = TW_None;
	if (WeaponIsThrowable(secKind) || WeaponIsKit(secKind) || WeaponIsPills(secKind))
		secKind = TW_None;

	const int gap = TeamHudPx(5);
	const int carried = int(s.pills != 0) + int(s.kit != 0) + int(s.nade != 0);
	const int occupied = carried * (item + gap) - (carried ? gap : 0);
	int x = wx;

	if (priKind && x + wepW <= rightEdge) {
		if (priKind == TW_Melee)
			TeamHudDrawWepIconLetterbox(x, wy, wepW, wepH, priKind, s.melee);
		else if (WeaponIsPrimary(priKind))
			TeamHudDrawPrimaryIcon(x, wy, wepW, wepH, priKind);
		else {
			const bool dual = priKind == TW_Pistol && WeaponEntHasDualPistols(s.sideWepIdx);
			TeamHudDrawIconEx(x, wy, wepW, wepH, priKind, nullptr, dual, false);
		}
		x += wepW + gap;
		wchar_t ammoBuf[24]{};
		if (WeaponUsesPrimaryOrSideSlot(priKind) && s.clip >= 0) {
			if (s.ammo >= 0)
				swprintf_s(ammoBuf, 24, L"%d/%d", s.clip, s.ammo);
			else
				swprintf_s(ammoBuf, 24, L"%d", s.clip);
		}
		if (ammoBuf[0]) {
			// Equipment has priority. Drop the reserve before dropping the
			// clip, and never sample capacity for an invisible readout.
			const int room = rightEdge - x - occupied - (carried ? gap : 0)
				- (secKind ? wepW * 3 / 4 + gap : 0);
			// Use the row's pixels before shrinking any digits. Only tighten
			// the full clip/reserve pair if it would displace an item.
			int h = (std::min)({wepH, g_teamFontSmPx, (std::max)(kSurfOwnedFontMinPx, TeamHudPx(16))});
			const bool canText = g_teamFontSm && g_teamFontSmPx <= wepH;
			const int fullWidth = SurfTextWFont(g_teamFontSm ? g_teamFontSm : g_teamFont, ammoBuf);
			int textWidth = canText ? fullWidth : 0;
			int digitWidth = h >= 8 ? skfinish::DigitsWidth(h, ammoBuf) : 0;
			auto fits = [room](int width) { return width > 0 && width <= room; };
			if (s.ammo >= 0 && !fits(digitWidth) && !fits(textWidth) && h > kSurfOwnedFontMinPx) {
				const int compact = (std::max)(kSurfOwnedFontMinPx, (std::min)(TeamHudPx(15), g_teamFontSmPx * 3 / 4));
				const int narrow = skfinish::DigitsWidth(compact, ammoBuf);
				if (fits(narrow)) { h = compact; digitWidth = narrow; }
			}
			if (s.ammo >= 0 && !fits(digitWidth) && !fits(textWidth)) {
				swprintf_s(ammoBuf, L"%d", s.clip);
				if (canText) textWidth = SurfTextWFont(g_teamFontSm, ammoBuf);
				if (h >= 8) digitWidth = skfinish::DigitsWidth(h, ammoBuf);
			}
			if (fits(digitWidth) || fits(textWidth)) {
				const int index = WeaponIsSidearm(priKind) ? s.sideWepIdx : s.priWepIdx;
				const int capacity = x + fullWidth <= rightEdge ? WepClipCapResolve(index, priKind) : 0;
				const auto color = AmmoHudClipColor(s.clip, capacity, RGB(216, 234, 242));
				if (fits(digitWidth) && skfinish::Digits(x, wy + (wepH - h) / 2, h, color, ammoBuf))
					x += digitWidth + gap;
				else if (fits(textWidth)) {
					SurfTextAt(g_teamFontSm, x, wy + (wepH - g_teamFontSmPx) / 2, color, ammoBuf);
					x += textWidth + gap;
				}
			}
		}
	}
	if (secKind) {
		const int sw = wepW * 3 / 4;
		const int sh = wepH;
		if (x + sw <= rightEdge) {
			if (secKind == TW_Melee)
				TeamHudDrawWepIconLetterbox(x, wy + (wepH - sh) / 2, sw, sh, secKind, s.melee);
			else {
				const bool dual = secKind == TW_Pistol && WeaponEntHasDualPistols(s.sideWepIdx);
				TeamHudDrawIconEx(x, wy + (wepH - sh) / 2, sw, sh, secKind, nullptr, dual, false);
			}
			x += sw + gap;
		}
	}
	// Pin the supplies to the outer edge, so cycling ammo digits never
	// shifts the team's medkit / throwable column.
	x = (std::max)(x, rightEdge - occupied);
	if (s.pills && x + item <= rightEdge) {
		TeamHudDrawIcon(x, wy + (wepH - item) / 2, item, item, s.pills, nullptr);
		x += item + gap;
	}
	if (s.kit && x + item <= rightEdge) {
		TeamHudDrawIcon(x, wy + (wepH - item) / 2, item, item, s.kit, nullptr);
		x += item + gap;
	}
	if (s.nade && x + item <= rightEdge)
		TeamHudDrawIcon(x, wy + (wepH - item) / 2, item, item, s.nade, nullptr);
}

static void TeamHudPaintCard(const TeamHudSlot& s, int layoutSlot, int x, int y, int w, int h, bool preview, bool selfPanel) {
	const bool empty = !s.present;
	int st = g_teamHudStyle;
	if (st < 0 || st >= kTeamHudStyleCount) st = 0;

	COLORREF accent = (selfPanel || s.isLocal) ? RGB(255, 196, 92) : RGB(80, 210, 230);
	if (st == 5 && !selfPanel)
		accent = TeamHudCharColor(empty ? 0 : s.character);
	if (selfPanel && !s.dead && !s.cap && !s.incap && !s.hanging && !s.third)
		accent = RGB(255, 214, 96);
	if (s.dead) accent = RGB(140, 140, 148);
	else if (s.cap) accent = TeamHudCapColor(s.cap);
	else if (s.incap || s.hanging) accent = RGB(255, 140, 64);
	else if (s.third) accent = RGB(226, 228, 236);

	int stripeA = empty ? 90 : 220;
	if (s.cap && !empty) {
		const DWORD t = SkeetoAnimationMs() % 900;
		const DWORD ph = (t > 450) ? (900 - t) : t;
		stripeA = 150 + (int)(ph * 105 / 450);
	}

	const int ar = GetRValue(accent), ag = GetGValue(accent), ab = GetBValue(accent);
	int face = TeamHudPx(64);
	int item = TeamHudPx(26); // near-square for med/throwable
	int wepW = TeamHudPx(56), wepH = TeamHudPx(28); // wide like vanilla weapon icons
	int barH = TeamHudPx(8);
	int pad = TeamHudPx(8);
	int colW = 0;
	int cut = 0;
	int pipN = 0, pipW = 0, pipX = 0;
	int headerH = 0;
	int stripY = y;
	switch (st) {
	case 1:
		face = TeamHudPx(38);
		item = TeamHudPx(20);
		wepW = TeamHudPx(44); wepH = TeamHudPx(20);
		barH = TeamHudPx(3);
		pad = TeamHudPx(4);
		stripY = y + TeamHudPx(3);
		break;
	case 2:
		face = TeamHudPx(28);
		item = TeamHudPx(18);
		wepW = TeamHudPx(40); wepH = TeamHudPx(18);
		barH = TeamHudPx(2);
		pad = TeamHudPx(2);
		break;
	case 3:
		face = TeamHudPx(56);
		item = TeamHudPx(24);
		wepW = TeamHudPx(52); wepH = TeamHudPx(26);
		barH = 0;
		pipN = 8;
		pipW = TeamHudPx(10);
		pad = TeamHudPx(8);
		break;
	case 4:
		face = TeamHudPx(44);
		item = TeamHudPx(24);
		wepW = TeamHudPx(52); wepH = TeamHudPx(26);
		barH = TeamHudPx(6);
		pad = TeamHudPx(10);
		break;
	case 5:
		face = TeamHudPx(56);
		item = TeamHudPx(24);
		wepW = TeamHudPx(52); wepH = TeamHudPx(26);
		barH = TeamHudPx(7);
		pad = TeamHudPx(8);
		colW = face + TeamHudPx(16);
		break;
	case 6:
		face = TeamHudPx(48);
		item = TeamHudPx(22);
		wepW = TeamHudPx(48); wepH = TeamHudPx(24);
		barH = TeamHudPx(6);
		pad = TeamHudPx(10);
		cut = (std::clamp)(TeamHudPx(14), 6, 18);
		break;
	default:
		headerH = TeamHudPx(34);
		break;
	}
	if (face > h - TeamHudPx(6)) face = h - TeamHudPx(6);
	if (face < 10) face = 10;

	// Keep the minimalist card open. The other silhouettes share the same
	// blue-black stock, with distinct color fields and framing per style.
	if (st == 6) {
		SurfColor(6, 16, 26, empty ? 55 : 108);
		TeamHudFillChamfer(x, y, w, h, cut);
		SurfColor(ar, ag, ab, preview ? 255 : stripeA);
		SurfLine(x, y, x + w - cut, y);
		SurfLine(x + w - cut, y, x + w - 1, y + cut);
		SurfLine(x + w - 1, y + cut, x + w - 1, y + h - 1);
		SurfLine(x + w - 1, y + h - 1, x + cut, y + h - 1);
		SurfLine(x + cut, y + h - 1, x, y + h - 1 - cut);
		SurfLine(x, y + h - 1 - cut, x, y);
	} else if (st != 2) {
		skfinish::Plate(x, stripY, w, y + h - stripY, accent, empty ? 52 : 108);
		if (st == 5) {
			SurfColor(ar, ag, ab, stripeA / 3);
			SurfFill(x, y, x + colW, y + h);
			SurfColor(ar, ag, ab, stripeA);
			SurfFill(x, y + h - TeamHudPx(3), x + colW, y + h);
		} else if (st == 0) {
			SurfColor(ar, ag, ab, stripeA / 9);
			SurfFill(x + pad, y + 1, x + w - pad, y + headerH);
		} else if (st == 4) {
			SurfColor(ar, ag, ab, stripeA);
			SurfFill(x + pad, y, x + pad + face, y + TeamHudPx(3));
		}
	}
	if (st != 6 && (preview || (empty && g_menuVisible && !g_menuParked && HudMenuPage(15)))) {
		SurfColor(ar, ag, ab, preview ? 200 : 110);
		SurfOutline(x, y, x + w, y + h);
	}

	int fx = x + pad;
	if (st == 5) fx = x + (colW - face) / 2;
	else if (st == 1) fx = x + TeamHudPx(8);
	else if (st == 0) fx = x + pad + TeamHudPx(5);
	else if (st == 3 || st == 4) fx = x + pad + TeamHudPx(5);
	int fy = y + (h - face) / 2;
	if (st == 1) fy = y + TeamHudPx(5);
	if (!empty && st != 2) {
		SurfColor(2, 8, 16, 164);
		SurfFill(fx - 1, fy - 1, fx + face + 1, fy + face + 1);
		SurfColor(ar, ag, ab, stripeA);
		SurfFill(fx, fy + face + 1, fx + (s.cap ? face : face / 2), fy + face + TeamHudPx(3));
	}
	TeamHudPaintFaceAt(s, layoutSlot, fx, fy, face, empty);

	if (st == 3) {
		pipX = fx + face + TeamHudPx(6);
	}

	if (!g_teamFont) return;
	int tx = fx + face + TeamHudPx(10);
	if (st == 3) tx = pipX + pipW + TeamHudPx(8);
	if (st == 5) tx = x + colW + TeamHudPx(10);

	const int rightEdge = x + w - TeamHudPx(10) - cut / 2;
	const int gap = TeamHudPx(6);
	const bool split = (st == 3 || st == 4) && h >= 44;
	const bool compact = st == 1 || st == 2;
	// The stored rectangle is also used by the two-column position editor.
	// Constrain only this card's typography, never its anchors or settings.
	static SurfOwnedHudFont fittedName[2], fittedStatus[2], fittedNumber[2];
	auto fit = [selfPanel](unsigned long font, int& height, int limit, SurfOwnedHudFont* slots, int weight) {
		const int px = (std::max)(limit, kSurfOwnedFontMinPx);
		height = (std::max)(height, kSurfOwnedFontMinPx);
		if (font && height <= px) return font;
		auto& slot = slots[selfPanel ? 1 : 0];
		auto handle = HudAcquireLayoutFont(px, slot, weight);
		height = slot.linePx;
		return handle;
	};
	int fontH = g_teamFontPx;
	const auto font = fit(g_teamFont, fontH, TeamHudPx(compact ? 22 : split ? 24 : 28), fittedName, 700);
	if (!font) return;
	int smallH = g_teamFontSmPx;
	const auto smallFont = fit(g_teamFontSm, smallH, (std::min)(fontH, TeamHudPx(20)), fittedStatus, 600);
	const int nameY = st == 0 ? y + (std::max)(0, (headerH - fontH) / 2)
		: compact ? y + (std::max)(0, (h - wepH - barH - fontH) / 3) : y + TeamHudPx(8);
	const int hpY = split ? nameY + fontH + gap : nameY;
	const int gearBottom = y + h - (st == 1 ? barH + 1 : st == 2 ? 1 : TeamHudPx(9));
	if (compact) {
		wepH = (std::min)(wepH, gearBottom - nameY - fontH - (st == 2 ? barH : 0));
		item = (std::min)(item, wepH);
	}
	const int wepY = gearBottom - wepH;
	const int barY = st == 1 ? gearBottom + 1 : st == 2 ? wepY - barH : (nameY + fontH + wepY - barH) / 2;
	if (empty) {
		const wchar_t* slotLab = selfPanel ? UiText(UiId::Text_659f4d33, L"自己") : TeamHudPlayerSlotLabel(layoutSlot);
		SurfTextAt(font, tx, nameY, RGB(140, 148, 160), slotLab);
		if (smallFont && h >= fontH + smallH + TeamHudPx(2)) {
			int subY = hpY;
			if (hpY <= nameY + 1)
				subY = nameY + fontH + TeamHudPx(2);
			SurfTextAt(smallFont, tx, subY, RGB(110, 118, 128), UiText(UiId::Text_f6c72650, L"暂无数据"));
		}
		if (st == 3 && pipN > 0)
			TeamHudPaintPipsVert(pipX, fy, pipW, face, pipN, 0, 0, 100, RGB(70, 70, 74));
		return;
	}

	COLORREF nameCol = s.dead ? RGB(163, 179, 192) : RGB(255, 248, 234);
	if (selfPanel && !s.dead)
		nameCol = RGB(255, 236, 160);
	else if (st == 5 && !s.dead)
		nameCol = TeamHudCharColor(s.character);

	const wchar_t* stLab = nullptr;
	COLORREF stc = RGB(200, 200, 200);
	if (s.dead) { stLab = UiText(UiId::Text_34b1486b, L"死亡"); stc = RGB(180, 180, 186); }
	else if (s.cap) { stLab = UiText(UiId::Text_2a093420, L"被控"); stc = TeamHudCapColor(s.cap); }
	else if (s.hanging) { stLab = UiText(UiId::Text_9bb4cb32, L"挂边"); stc = RGB(255, 170, 80); }
	else if (s.incap) { stLab = UiText(UiId::Text_a51f774c, L"倒地"); stc = RGB(255, 140, 64); }
	else if (s.third) { stLab = UiText(UiId::Text_52abf014, L"危"); stc = RGB(226, 228, 236); }
	const bool rescuing = !s.dead && s.revive >= 0.f;
	if (rescuing && !s.hanging && !s.cap) {
		stLab = UiText(UiId::Text_e8f5f3ea, L"救援");
		stc = RGB(255, 213, 107);
	}
	int capHp = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
	if (capHp < 1) capHp = 1;
	int hp = s.hp;
	if (hp < 0) hp = 0;
	if (hp > capHp) hp = capHp;
	COLORREF hc = TeamHudHpCol(s);
	if (st == 5 && !s.dead && !s.incap && hp > 39)
		hc = accent;

	int shownHp = s.hp;
	if (!s.incap && !s.dead && s.tempHp > 0)
		shownHp += s.tempHp;
	if (shownHp < 0) shownHp = 0;
	if (shownHp > 999) shownHp = 999;
	wchar_t hpBuf[16]{};
	swprintf_s(hpBuf, 16, L"%d", shownHp);
	unsigned long hpFont = font;
	int hpFontH = fontH;
	if (st == 4 && split && g_teamFontLg) {
		int largeH = g_teamFontLgPx;
		const auto big = fit(g_teamFontLg, largeH, wepY - hpY, fittedNumber, 800);
		if (big) { hpFont = big; hpFontH = largeH; }
	}
	// Keep small readouts at native line height. At larger sizes
	// inset the digits slightly to align them with the name's cap height.
	const int numH = st == 4 ? hpFontH : (std::max)(kSurfOwnedFontMinPx, (hpFontH * 9 + 5) / 10);
	int numW = skfinish::DigitsWidth(numH, hpBuf);
	int hpX = split ? tx : rightEdge - numW;
	if (!skfinish::Digits(hpX, hpY + (hpFontH - numH) / 2, numH, hc, hpBuf)) {
		numW = SurfTextWFont(hpFont, hpBuf);
		hpX = split ? tx : rightEdge - numW;
		SurfTextAt(hpFont, hpX, hpY, hc, hpBuf);
	}

	// Reserve status and HP first. Long Steam names lose only their tail,
	// never the digits or the critical status.
	int nameEnd = split ? rightEdge : hpX - gap;
	if (stLab && smallFont) {
		wchar_t status[24]{};
		wcscpy_s(status, stLab);
		hud_text::FitText(status, nameEnd - tx - 3 * gap - fontH,
			[smallFont](const wchar_t* t) { return SurfTextWFont(smallFont, t); });
		const int tw = SurfTextWFont(smallFont, status);
		const int labelX = nameEnd - tw - gap;
		const int labelY = nameY + (fontH - smallH) / 2;
		SurfColor(4, 10, 18, 150);
		SurfFill(labelX - gap, labelY, nameEnd, labelY + smallH);
		SurfColor(GetRValue(stc), GetGValue(stc), GetBValue(stc), stripeA);
		SurfFill(labelX - gap, labelY, labelX - gap + TeamHudPx(2), labelY + smallH);
		SurfTextAt(smallFont, labelX, labelY, stc, status);
		nameEnd = labelX - gap * 2;
	}
	wchar_t fitted[24]{};
	wcscpy_s(fitted, s.name);
	hud_text::FitText(fitted, nameEnd - tx, [font](const wchar_t* t) { return SurfTextWFont(font, t); });
	SurfTextAt(font, tx, nameY, nameCol, fitted);

	const int barX = split ? tx + (std::max)(TeamHudPx(84), numW + gap * 2) : tx;
	const int barW = rightEdge - barX;
	const int trackY = split ? hpY + (hpFontH - barH) / 2 : barY;
	if (st == 3)
		TeamHudPaintPipsVert(pipX, fy, pipW, face, pipN, hp, s.incap ? 0 : s.tempHp, capHp, hc);
	else if (barW > 0) {
		const int total = !s.incap && s.tempHp > 0 ? hp + s.tempHp : hp;
		survivor::Health(barX, trackY, barW, barH, hp, total < capHp ? total : capHp, capHp, hc);
		if (barH >= 5) {
			SurfColor(5, 18, 26, 120);
			for (int i = 1; i < 4; ++i)
				SurfFill(barX + barW * i / 4, trackY, barX + barW * i / 4 + 1, trackY + barH / 2);
		}
	}
	if (rescuing && barW > 0) {
		const float progress = s.revive > 1.f ? (SkeetoAnimationMs() % 1100u) / 1100.f : s.revive;
		const int height = TeamHudPx(st == 3 ? 5 : 3);
		const int top = compact ? fy + face : trackY - height - 1;
		const int start = compact ? fx : barX;
		skfinish::Meter(start, top, compact ? face : barW, height, progress, RGB(255, 213, 107));
	}
	if (wepH >= 6 && !s.dead && !LocalIsSpectating())
		TeamHudPaintGear(s.gear, tx, wepY, wepW, wepH, item, rightEdge);
}

void TeamHudPaintHud() {
	const bool preview = HudMenuPage(15);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optTeamHud, 15)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	TeamHudEnsureFonts();
	if (!g_teamFont) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	int cardW = 368, cardH = 96;
	TeamHudCardWH(&cardW, &cardH);

	// 菜单调位：自己 + 玩家2~9 共 9 个锚点全部显示；仅当前选中项高亮
	const bool layoutEdit = preview;
	const bool selfOnly = (g_teamHudShow == kTeamHudShowSelf);
	const bool moveSelf = (g_teamHudSel == kTeamHudSelSelf);
	const TeamHudSlot* idle = g_dbgLocalTeam.load(std::memory_order_relaxed) == 1
		? TeamHudIdleBody(g_localUserId) : nullptr;
	const TeamHudSlot& self = idle ? *idle : g_teamHudLocal;
	if (self.present || layoutEdit) {
		int selfScale = g_teamHudScale + 20;
		if (selfScale > kTeamHudScaleMax) selfScale = kTeamHudScaleMax;
		int selfW = 368, selfH = 96;
		TeamHudCardWHAtScale(&selfW, &selfH, selfScale);
		int x = 0, y = 0;
		HudPlaceAbs(sw, sh, selfW, selfH, g_selfHudX, g_selfHudY, &x, &y);
		g_teamHudPxOverride = selfScale;
		TeamHudPaintCard(self, kTeamHudSelSelf, x, y, selfW, selfH, layoutEdit && moveSelf, true);
		g_teamHudPxOverride = 0;
	}

	if (selfOnly)
		return;
	const int cap = layoutEdit ? kTeamHudCardMax : std::clamp(g_teamHudMaxOthers, 1, kTeamHudCardMax);
	int shownOthers = 0, anchor = 0;
	for (const auto& slot : g_teamHudSlots) {
		if (anchor == kTeamHudCardMax || shownOthers == cap) break;
		if (&slot == idle) continue;
		const int i = anchor++;
		if (!layoutEdit && !slot.present)
			continue;
		int x = 0, y = 0;
		HudPlaceAbs(sw, sh, cardW, cardH, g_teamHudX[i], g_teamHudY[i], &x, &y);
		TeamHudPaintCard(slot, i, x, y, cardW, cardH, layoutEdit && g_teamHudSel == i, false);
		++shownOthers;
	}
}

const wchar_t* TeamHudCapVerb(int cap, bool hanging) {
	switch (cap) {
	case kTeamCapSmoker: return hanging ? UiText(UiId::Text_1ebd0525, L"被 Smoker 吊在舌头上") : UiText(UiId::Text_5e74f3c0, L"被 Smoker 拉走");
	case kTeamCapHunter: return UiText(UiId::Text_5571395a, L"被 Hunter 扑倒");
	case kTeamCapJockey: return UiText(UiId::Text_052ac4b4, L"被 Jockey 骑乘");
	case kTeamCapCharger: return UiText(UiId::Text_c50ace51, L"被 Charger 带走");
	case kTeamCapChargerPummel: return UiText(UiId::Text_484aed0e, L"被 Charger 殴打");
	default: return UiText(UiId::Text_50a638e0, L"被特感控制");
	}
}
