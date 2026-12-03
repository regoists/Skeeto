#include "skeeto_overlay_frame.h"
#include "skeeto_xhair_palette.h"
#include "skeeto_ui_text.h"
#include "skeeto_hud.h"
#include "skeeto_cap_hud_settings.h"
#include "skeeto_settings_registry.h"
#include "skeeto_memread.h"
#include "skeeto_elim_persist.h"
#include "skeeto_style.h"
#include "skeeto_mission.h"
#include <cstring>
#include <cstdio>
#include <cmath>
#include <cwchar>

// =============================================================================
// TeamHudSlot nest. Teammate / world-notice / revive / cap / map / ammo / item /
// WitchStartle / DirectorHudPaint. Paint + nest events only.
// Menu stays on the bus. witch_startle / upgradeammo / bwself settings register here.
// No Listen / Spotlight / Xhair / HandleEvent.
// Closed module: Wanted() then O(1) return. Gather on the game thread.
// =============================================================================

struct TeamHudIdleLink {
	int playerUserId = 0;
	int botUserId = 0;
	int playerEnt = 0;
	int botEnt = 0;
	DWORD born = 0;
	wchar_t playerName[24]{};
};
TeamHudIdleLink g_teamHudIdleLinks[kTeamHudMax]{};
int g_selfHudX = 16;
int g_selfHudY = 520;
// Teammate layout slots 0..6 → 玩家2..玩家8 (自己单独 g_selfHudX/Y).

/* nest-local only. Do not copy these into skeeto_hud.h. */
int TeamHudPx(int v);
int TeamHudFontPx();
void TeamHudCardWHAtScale(int* w, int* h, int scalePct);
void TeamHudCardWH(int* w, int* h);
void MapHudEnsureFonts();
void MapHudStem(const char* map, char* out, int outN);
const wchar_t* MapHudCampaignName(int camp);
int MapHudCampaignChapters(int camp);
void MapHudParse(const char* stem, int* camp, int* chap);
void TeamHudPlayerInfoCacheClear();
const PlayerInfo* TeamHudPlayerInfoCached(int entIdx);
void TeamHudNameCacheClear();
const wchar_t* TeamHudNameCacheFind(int ent, int userid);
void TeamHudNameCachePut(int ent, int userid, const wchar_t* name, bool fromPlayer);
const wchar_t* TeamHudIdleNameForBot(int ent, int userid);
int TeamHudIdleBodyForEnt(int ent);
void TeamHudApplyName(TeamHudSlot& s, int entIdx);
int TeamHudReadHandleIdx(void* e, int off);
bool TeamHudHandleLive(void* e, int off);
bool TeamHudReadBool(void* e, int off);
float TeamHudReadProgressFrac(void* e, float* remainOut);
void TeamHudFillTag(int ent, int* uid, wchar_t* name, int nameN);
bool TeamHudHas(const char* cn, const char* s);
bool TeamHudIsSide(int k);
bool TeamHudIsPrimary(int k);
bool TeamHudIsNade(int k);
bool TeamHudIsKit(int k);
bool TeamHudIsPills(int k);
bool TeamHudIsItemKind(int kind);
const wchar_t* TeamHudWepLabel(int k);
int TeamHudWepMatList(int k, const char** out, int maxOut);
bool TeamHudMeleeSprite(const char* stem, TeamHudSprite* out);
bool TeamHudSpriteFor(int kind, const char* meleeStem, int pistolClipHint, TeamHudSprite* out);
bool TeamHudLooksLikeSheet(int tw, int th);
bool TeamHudBlitIconFill(int x, int y, int w, int h, int id, float s0, float t0, float s1, float t1);
bool TeamHudBlitIconContain(int x, int y, int w, int h, int id, float s0, float t0, float s1, float t1, float tileAr);
bool TeamHudBlitSpriteVanilla(int x, int y, int w, int h, const TeamHudSprite& sp);
bool TeamHudBlitSpriteFill(int x, int y, int w, int h, const TeamHudSprite& sp, int sheetIdOpt);
const char* TeamHudFaceMat(int ch, bool incap);
COLORREF TeamHudCharColor(int ch);
float TeamHudSafeUvWidth(int kind, int tw, int th);
void TeamHudDrawPrimaryIcon(int x, int y, int w, int h, int kind);
void TeamHudDrawIconEx(int x, int y, int w, int h, int kind, const char* meleeStem, int pistolClipHint, bool vanillaOnly);
void TeamHudDrawIcon(int x, int y, int w, int h, int kind, const char* meleeStem);
bool TeamHudStrHasI(const char* hay, const char* needle);
int TeamHudOfficialSet(const char* map);
int TeamHudQuerySurvivorSet();
int TeamHudNameSetHint(const char* n);
int TeamHudFaceFromProp(int prop, bool l4d1Slots);
int TeamHudBindFace(int ch, bool incap);
int TeamHudBindSi(int cap);
COLORREF TeamHudCapColor(int cap);
int CapHudColorSlot(int cap);
const wchar_t* TeamHudCapLetter(int cap);
void TeamHudDrawSiMark(int x, int y, int sz, int cap);
void TeamHudDrawCornerTicks(int x, int y, int w, int h, COLORREF rgb, int a);
void TeamHudEnsureFonts();
const wchar_t* TeamHudMeleeLabel(const char* stem);
const char* TeamHudModelName(int modelIndex);
bool TeamHudMeleeStemFromModel(const char* model, char* out, int outN);
void TeamHudFillMeleeStem(int wepIdx, char* out, int outN, bool forDeathEvent);
void TeamHudReadWeps(void* e, TeamHudSlot* s);
bool TeamHudFullReady(bool menuPreview = false);
void TeamHudCopyGear(TeamHudSlot* dst, const TeamHudSlot& src);
void TeamHudReadWepsCached(void* e, int entIdx, TeamHudSlot* s, DWORD maxAgeMs = 250u);
int TeamHudPropFromName(const char* n);
int TeamHudPropFromModel(void* e);
int TeamHudResolveProp(int entIdx, void* e, int rawProp);
bool TeamHudEntGhostObs(void* e);
int TeamHudEntPriority(void* e, int entIdx);
int TeamHudDedupRecs(int nRec, int* idx, int* prop, void** ents, int* userids);
bool TeamHudEntQualifies(int entIdx, void* e, int* outProp);
void TeamHudFillSlot(TeamHudSlot& s, void* e, int entIdx, int faceCh, bool isLocal, bool refreshName);
void TeamHudFillChamfer(int x, int y, int w, int h, int cut);
void TeamHudStrokeChamfer(int x, int y, int w, int h, int cut);
COLORREF TeamHudHpCol(const TeamHudSlot& s);
void TeamHudPaintFaceAt(const TeamHudSlot& s, int layoutSlot, int fx, int fy, int face, bool empty);
void TeamHudPaintSolidBar(int barX, int barY, int barW, int barH, int hp, int capHp, int tempHp, bool incap, COLORREF hc, int look);
void TeamHudPaintPipsVert(int x, int y, int pw, int ph, int n, int hp, int tempHp, int capHp, COLORREF hc);
void TeamHudPaintRevive(int barX, int hpY, int barW, float revive);
void TeamHudPaintGear(const TeamHudSlot& s, int wx, int wy, int wepW, int wepH, int item, int rightEdge);
void TeamHudPaintCard(const TeamHudSlot& s, int layoutSlot, int x, int y, int w, int h, bool preview, bool selfPanel);
const wchar_t* TeamHudCapVerb(int cap, bool hanging);
void ItemHudSample();
void WitchStartleFillName(int entIdx, void* e, wchar_t* out, int cap);
void WitchStartleHudEnsureFonts();


bool TeamHudEntityPaintWanted() {
	if (IdleSwapHudQuietActive()) return false;
	return NativeWorldNamesWanted() || TeamWorldNamesWanted() || HudWantsDraw(g_optTeamHud, 15)
		|| (!g_worldHudRealism && HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud))
		|| (!g_worldHudRealism && HudWantsDraw(g_optWorldBlackWhite, kMenuPageWorldHud))
		|| (!g_worldHudRealism && SurvivorGlowWanted())
		|| g_optMateLastLife || g_optMateLowHp
		|| HudWantsDraw(g_optWorldActionProgress, kMenuPageWorldHud)
		|| HudWantsDraw(g_capHudSettings.enabled, 23)
		|| HudWantsDraw(g_optReviveHud, 24) || HudWantsDraw(g_optCustomDirectorHud, 17);
}

void MapHudResetPos() {
	g_mapHudAlign = 4;
	g_mapHudOffX = 0;
	g_mapHudOffY = 8;
	g_mapHudAbs = false;
}

void ReviveHudResetPos() {
	g_revHudAlign = 4;
	g_revHudOffX = 0;
	g_revHudOffY = 168;
	g_revHudAbs = false;
}


void WitchStartleHudResetPos() {
	g_witchStartleHudAlign = 4;
	g_witchStartleHudOffX = 0;
	g_witchStartleHudOffY = 90;
	g_witchStartleHudAbs = false;
}

int TeamHudPx(int v) {
	int s = g_teamHudPxOverride > 0 ? g_teamHudPxOverride : g_teamHudScale;
	if (s < kTeamHudScaleMin) s = kTeamHudScaleMin;
	if (s > kTeamHudScaleMax) s = kTeamHudScaleMax;
	const int autoPct = g_hudResolutionScalePct;
	int n = (v * s * autoPct + 5000) / 10000;
	return n < 1 ? 1 : n;
}

int TeamHudFontPx() {
	int f = g_teamHudFont;
	if (f < kTeamHudFontMin) f = kTeamHudFontMin;
	if (f > kTeamHudFontMax) f = kTeamHudFontMax;
	const int autoPct = g_hudResolutionScalePct;
	f = (f * autoPct + 50) / 100;
	return f < 1 ? 1 : f;
}

void TeamHudClampStyleScale() {
	if (g_teamHudStyle < 0) g_teamHudStyle = 0;
	if (g_teamHudStyle >= kTeamHudStyleCount) g_teamHudStyle = kTeamHudStyleCount - 1;
	if (g_teamHudScale < kTeamHudScaleMin) g_teamHudScale = kTeamHudScaleMin;
	if (g_teamHudScale > kTeamHudScaleMax) g_teamHudScale = kTeamHudScaleMax;
	g_teamHudScale = (g_teamHudScale / kTeamHudScaleStep) * kTeamHudScaleStep;
	if (g_teamHudScale < kTeamHudScaleMin) g_teamHudScale = kTeamHudScaleMin;
}

void TeamHudCardWHAtScale(int* w, int* h, int scalePct) {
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
	if (w) {
		const int autoPct = g_hudResolutionScalePct;
		int n = (bw * s * autoPct + 5000) / 10000;
		*w = n < 1 ? 1 : n;
	}
	if (h) {
		const int autoPct = g_hudResolutionScalePct;
		int n = (bh * s * autoPct + 5000) / 10000;
		*h = n < 1 ? 1 : n;
	}
}

void TeamHudCardWH(int* w, int* h) {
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
	for (int i = 0; i < kTeamHudMax; ++i) {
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

void AmmoHudResetPos() {
	g_ammoHudAbs = false;
	g_ammoHudOffX = 0;
	g_ammoHudOffY = 0;
}

void UpgradeAmmoHudResetPos() {
	g_upgradeAmmoHudAbs = false;
	g_upgradeAmmoHudAlign = 4;
	g_upgradeAmmoHudOffX = 0;
	g_upgradeAmmoHudOffY = 0;
}

void BwSelfHudResetPos() {
	g_bwSelfHudAbs = false;
	g_bwSelfHudAlign = 4;
	g_bwSelfHudOffX = 0;
	g_bwSelfHudOffY = 0;
}

void ItemHudResetPos() {
	g_itemHudAlign = 4;
	g_itemHudAbs = false;
	g_itemHudOffX = 150;
	g_itemHudOffY = 90;
}

void AmmoHudInvalidateFont() {
	g_ammoFontId = 0;
	g_ammoFontTall = 0;
	g_ammoFontSmId = 0;
	g_ammoFontSmTall = 0;
}

void WitchStartleHudInvalidateFont() { g_witchStartleFontId = 0; g_witchStartleFontTall = 0; }

void MapHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_mapHudAbs, &g_mapHudOffX, &g_mapHudOffY, g_mapHudAlign, dx, dy);
}

void CapHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_capHudSettings.absolute, &g_capHudSettings.offsetX, &g_capHudSettings.offsetY, g_capHudSettings.align, dx, dy);
}

void ReviveHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_revHudAbs, &g_revHudOffX, &g_revHudOffY, g_revHudAlign, dx, dy);
}

void TankTargetHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_tankTargetHudAbs, &g_tankTargetHudOffX, &g_tankTargetHudOffY,
		g_tankTargetHudAlign, dx, dy);
}


void InteractHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
		g_optInteractHudAlign, dx, dy);
}

void WitchStartleHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_witchStartleHudAbs, &g_witchStartleHudOffX, &g_witchStartleHudOffY,
		g_witchStartleHudAlign, dx, dy);
}

void TeamHudNudgeScreen(int dx, int dy) {
	if (g_teamHudShow == kTeamHudShowSelf)
		g_teamHudSel = kTeamHudSelSelf;
	if (g_teamHudSel < 0) g_teamHudSel = 0;
	if (g_teamHudSel > kTeamHudSelSelf) g_teamHudSel = kTeamHudSelSelf;
	if (g_teamHudSel == kTeamHudSelSelf)
		HudNudgeAbs(nullptr, &g_selfHudX, &g_selfHudY, 0, dx, dy);
	else
		HudNudgeAbs(nullptr, &g_teamHudX[g_teamHudSel], &g_teamHudY[g_teamHudSel], 0, dx, dy);
}

void AmmoHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_ammoHudAbs, &g_ammoHudOffX, &g_ammoHudOffY, 0, dx, dy);
}

void UpgradeAmmoHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_upgradeAmmoHudAbs, &g_upgradeAmmoHudOffX, &g_upgradeAmmoHudOffY,
		g_upgradeAmmoHudAlign, dx, dy);
}

void BwSelfHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_bwSelfHudAbs, &g_bwSelfHudOffX, &g_bwSelfHudOffY,
		g_bwSelfHudAlign, dx, dy);
}

void ItemHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_itemHudAbs, &g_itemHudOffX, &g_itemHudOffY, g_itemHudAlign, dx, dy);
}

void MapHudInvalidateFont() {
	g_mapHudFontId = 0;
	g_mapHudFontTall = 0;
	g_mapHudFontSmId = 0;
	g_mapHudFontSmTall = 0;
	g_mapHudLayoutStem[0] = 0;
	g_mapHudLayoutScale = -1;
	g_mapHudLayoutFontBase = -1;
}

void MapHudEnsureFonts() {
	ClampMapHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	int sm = g_mapHudFont * 3 / 4;
	if (sm < 16) sm = 16;
	const int mainWant = HudFontPx(g_mapHudFont), smWant = HudFontPx(sm);
	if (!g_mapHudFontId || g_mapHudFontTall != mainWant) {
		unsigned long f = SurfMakeYahei(mainWant, 800, flags);
		if (f) { g_mapHudFontId = f; g_mapHudFontTall = mainWant; }
	}
	if (!g_mapHudFontSmId || g_mapHudFontSmTall != smWant) {
		unsigned long f = SurfMakeYahei(smWant, 650, kFontFlagAntiAlias | kFontFlagDropShadow);
		if (f) { g_mapHudFontSmId = f; g_mapHudFontSmTall = smWant; }
	}
}

void MapHudStem(const char* map, char* out, int outN) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	if (!map || !map[0]) return;
	const char* p = map;
	if (!_strnicmp(p, "maps/", 5) || !_strnicmp(p, "maps\\", 5)) p += 5;
	const char* slash = strrchr(p, '/');
	if (!slash) slash = strrchr(p, '\\');
	if (slash) p = slash + 1;
	strncpy(out, p, outN - 1);
	out[outN - 1] = 0;
	const size_t n = strlen(out);
	if (n > 4 && !_stricmp(out + n - 4, ".bsp"))
		out[n - 4] = 0;
}

const wchar_t* MapHudCampaignName(int camp) {
	switch (camp) {
	case 1: return UiText(UiId::Text_0650cbc4, L"死亡中心");
	case 2: return UiText(UiId::Text_aeebb913, L"黑色狂欢节");
	case 3: return UiText(UiId::Text_fbc9b38d, L"沼泽激战");
	case 4: return UiText(UiId::Text_01e9e325, L"暴风骤雨");
	case 5: return UiText(UiId::Text_56f58412, L"教区");
	case 6: return UiText(UiId::Text_d484ccce, L"短暂时刻");
	case 7: return UiText(UiId::Text_66ec98fa, L"牺牲");
	case 8: return UiText(UiId::Text_7357c8a0, L"毫不留情");
	case 9: return UiText(UiId::Text_ce6e5cf8, L"坠机险途");
	case 10: return UiText(UiId::Text_d0d4e433, L"死亡丧钟");
	case 11: return UiText(UiId::Text_6bc66717, L"寂静时分");
	case 12: return UiText(UiId::Text_012171a0, L"血腥收获");
	case 13: return UiText(UiId::Text_771ae2e6, L"刺骨寒溪");
	case 14: return UiText(UiId::Text_f420c849, L"临死一搏");
	default: return nullptr;
	}
}

int MapHudCampaignChapters(int camp) {
	static const int k[] = {
		0,
		4, // c1 Dead Center
		5, // c2 Dark Carnival
		4, // c3 Swamp Fever
		5, // c4 Hard Rain
		5, // c5 The Parish
		3, // c6 The Passing
		3, // c7 The Sacrifice
		5, // c8 No Mercy
		2, // c9 Crash Course
		5, // c10 Death Toll
		5, // c11 Dead Air
		5, // c12 Blood Harvest
		4, // c13 Cold Stream
		2, // c14 The Last Stand
	};
	if (camp < 1 || camp > 14) return 0;
	return k[camp];
}

void MapHudParse(const char* stem, int* camp, int* chap) {
	if (camp) *camp = 0;
	if (chap) *chap = 0;
	if (!stem || !stem[0]) return;
	if ((stem[0] == 'c' || stem[0] == 'C') && stem[1] >= '1' && stem[1] <= '9') {
		int i = 1, c = 0;
		while (stem[i] >= '0' && stem[i] <= '9') {
			c = c * 10 + (stem[i] - '0');
			++i;
		}
		if ((stem[i] == 'm' || stem[i] == 'M') && stem[i + 1] >= '1' && stem[i + 1] <= '9') {
			int j = i + 1, m = 0;
			while (stem[j] >= '0' && stem[j] <= '9') {
				m = m * 10 + (stem[j] - '0');
				++j;
			}
			if (c >= 1 && c <= 99 && m >= 1 && m <= 20 && (stem[j] == '_' || stem[j] == 0)) {
				if (camp) *camp = c;
				if (chap) *chap = m;
				return;
			}
		}
	}
	int found = 0;
	for (int i = 0; stem[i]; ++i) {
		if ((stem[i] != 'm' && stem[i] != 'M') || stem[i + 1] < '1' || stem[i + 1] > '9')
			continue;
		if (i > 0 && stem[i - 1] != '_')
			continue;
		int j = i + 1, m = 0;
		while (stem[j] >= '0' && stem[j] <= '9') {
			m = m * 10 + (stem[j] - '0');
			++j;
		}
		if (m >= 1 && m <= 20 && (stem[j] == '_' || stem[j] == 0 || stem[j] == '.'))
			found = m;
	}
	if (chap) *chap = found;
}

// Paint-owned, one mission (<=64 KiB) per 100 ms, <=256 enumeration entries.
// No recurring IO after completion on the same map. A new map must check its
// own potentially conflicting definitions. Disable/disconnect cancels on Paint.
static DlcGameGlobScan* g_mapMissionScan = nullptr;
static char g_mapMissionStem[80]{}, g_mapMissionMode[64]{};
static skmission::Chapters g_mapMissionChapters{};
static wchar_t g_mapMissionTitle[64]{}, g_mapMissionChapterName[64]{};
static int g_mapMissionChap = 0, g_mapMissionEntries = 0;
static bool g_mapMissionDone = false, g_mapMissionConflict = false;
static DWORD g_mapMissionNext = 0;

// Resolve at scan completion on Paint, never in either HUD's draw loop.
// Mission text is UTF-8; older locally encoded mission files use the ANSI fallback.
static void MapHudResolveMissionText(const char* text, wchar_t (&out)[64]) {
	out[0] = 0;
	if (!text[0]) return;
	if (text[0] == '#') {
		void* localize = GetIface("vgui2.dll", "VGUI_Localize005");
		if (!localize || !IfaceAlive(localize)) return;
		using FindFn = wchar_t*(__thiscall*)(void*, const char*);
		// Same verified interface/slot as the existing BOT-name localization path.
		const wchar_t* found = ((FindFn)(*(void***)localize)[2])(localize, text);
		if (!found || found[0] == '#') return;
		wcsncpy_s(out, found, _TRUNCATE);
	} else {
		wchar_t wide[260]{};
		if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, 260)
			&& !MultiByteToWideChar(CP_ACP, 0, text, -1, wide, 260)) return;
		wcsncpy_s(out, wide, _TRUNCATE);
	}
	// Names occupy one line even when author metadata contains tabs/newlines.
	for (wchar_t* p = out; *p; ++p) if (*p < L' ') *p = L' ';
	size_t len = wcslen(out);
	while (len && out[len - 1] == L' ') out[--len] = 0;
	size_t first = 0; while (out[first] == L' ') ++first;
	if (first) memmove(out, out + first, (len - first + 1) * sizeof(wchar_t));
}

static void MapHudMissionFile(const char* filename, void*) {
	if (!filename || strchr(filename, '/') || strchr(filename, '\\') || strstr(filename, "..")) return;
	char path[300]{}; snprintf(path, sizeof(path), "missions/%s", filename);
	void* data = nullptr; int size = 0;
	if (!DlcReadGameBinaryLimited(nullptr, path, &data, &size, 65536)) return;
	skmission::Chapters chapters{};
	const bool valid = skmission::Parse((const char*)data, (size_t)size, g_mapMissionMode, chapters);
	free(data);
	if (!valid) return;
	const int chapter = skmission::Index(chapters, g_mapMissionStem);
	if (!chapter) return;
	if (!g_mapMissionChap) { g_mapMissionChapters = chapters; g_mapMissionChap = chapter; }
	else if (g_mapMissionChapters.count != chapters.count
		|| memcmp(g_mapMissionChapters.maps, chapters.maps, sizeof(chapters.maps))) g_mapMissionConflict = true;
	else {
		// Agreeing chapter lists can still have ambiguous display names. Preserve
		// the known count and suppress only the conflicting labels.
		if (strcmp(g_mapMissionChapters.title, chapters.title)) g_mapMissionChapters.title[0] = 0;
		if (strcmp(g_mapMissionChapters.names[chapter - 1], chapters.names[chapter - 1]))
			g_mapMissionChapters.names[chapter - 1][0] = 0;
	}
}

void MapHudMissionPump(const char* mode) {
	if (!mode || !mode[0] || !g_elimLastMap[0]) {
		if (g_mapMissionScan) { DlcGameGlobScanCancel(g_mapMissionScan); g_mapMissionScan = nullptr; }
		// Keep a finished name cache across the loading paint. Chapter stats
		// freezes the display names, and a null mode must not wipe them first.
		if (!g_mapMissionDone && g_mapMissionStem[0]) {
			g_mapMissionStem[0] = g_mapMissionMode[0] = 0;
			g_mapMissionChapters = {};
			g_mapMissionChap = 0;
			g_mapHudLayoutStem[0] = 0;
			g_mapMissionTitle[0] = g_mapMissionChapterName[0] = 0;
		}
		return;
	}
	char stem[80]{}; MapHudStem(g_elimLastMap, stem, 80);
	if (_stricmp(g_mapMissionStem, stem) || _stricmp(g_mapMissionMode, mode)) {
		if (g_mapMissionScan) { DlcGameGlobScanCancel(g_mapMissionScan); g_mapMissionScan = nullptr; }
		strncpy_s(g_mapMissionStem, stem, _TRUNCATE); strncpy_s(g_mapMissionMode, mode, _TRUNCATE);
		g_mapMissionChap = 0; g_mapMissionEntries = 0; g_mapMissionNext = 0; g_mapMissionConflict = false; g_mapMissionDone = false;
		g_mapMissionChapters = {};
		g_mapMissionTitle[0] = g_mapMissionChapterName[0] = 0;
		int camp = 0, chapter = 0; MapHudParse(stem, &camp, &chapter);
		if (camp >= 1 && camp <= 14) {
			g_mapMissionDone = true; // official fast path: no mission enumeration/IO
			if (chapter > 0) {
				char token[80]{};
				snprintf(token, sizeof(token), "#L4D360UI_LevelName_COOP_C%dM%d", camp, chapter);
				MapHudResolveMissionText(token, g_mapMissionChapterName);
			}
		}
		g_mapHudLayoutStem[0] = 0;
	}
	if (g_mapMissionDone) return;
	const DWORD now = GetTickCount(); if (g_mapMissionNext && (LONG)(now - g_mapMissionNext) < 0) return;
	g_mapMissionNext = now + 100;
	if (!g_mapMissionScan) g_mapMissionScan = DlcGameGlobScanBegin("missions/*.txt");
	if (!g_mapMissionScan) { g_mapMissionDone = true; return; }
	const int result = DlcGameGlobScanPump(g_mapMissionScan, 1, &MapHudMissionFile, nullptr);
	if (result || ++g_mapMissionEntries >= 256) {
		DlcGameGlobScanCancel(g_mapMissionScan); g_mapMissionScan = nullptr; g_mapMissionDone = true;
		// An incomplete inventory or conflicting definitions cannot establish a denominator.
		if (g_mapMissionConflict || result != 1) { g_mapMissionChap = 0; g_mapMissionChapters = {}; }
		if (g_mapMissionChap > 0) {
			MapHudResolveMissionText(g_mapMissionChapters.title, g_mapMissionTitle);
			MapHudResolveMissionText(g_mapMissionChapters.names[g_mapMissionChap - 1], g_mapMissionChapterName);
		}
		g_mapHudLayoutStem[0] = 0;
	}
}

bool MapHudChapterCounts(const char* stem, int* chapter, int* total) {
	int camp = 0; MapHudParse(stem, &camp, chapter);
	*total = MapHudCampaignChapters(camp);
	if (!*total && g_mapMissionDone && !g_mapMissionConflict
		&& !_stricmp(g_mapMissionStem, stem) && g_mapMissionChap > 0) {
		*chapter = g_mapMissionChap; *total = g_mapMissionChapters.count;
	}
	return *chapter > 0 && *total > 0;
}

const wchar_t* MapHudMissionName(const char* stem, bool chapterName) {
	if (!g_mapMissionDone || g_mapMissionConflict || _stricmp(g_mapMissionStem, stem)) return nullptr;
	const wchar_t* name = chapterName ? g_mapMissionChapterName : g_mapMissionTitle;
	return name[0] ? name : nullptr;
}

void MapHudCopyDisplayNames(const char* map, wchar_t* campaign, int campaignCap, wchar_t* chapter, int chapterCap) {
	if (campaign && campaignCap > 0) campaign[0] = 0;
	if (chapter && chapterCap > 0) chapter[0] = 0;
	if (!campaign || campaignCap <= 1 || !chapter || chapterCap <= 1) return;
	char stem[80]{}; MapHudStem(map, stem, 80);
	if (!stem[0]) return;
	int camp = 0, chap = 0; MapHudParse(stem, &camp, &chap);
	const wchar_t* campName = (camp >= 1 && camp <= 14) ? MapHudCampaignName(camp) : nullptr;
	if (!campName) campName = MapHudMissionName(stem, false);
	if (campName) wcsncpy_s(campaign, campaignCap, campName, _TRUNCATE);
	const wchar_t* level = MapHudMissionName(stem, true);
	if (level) wcsncpy_s(chapter, chapterCap, level, _TRUNCATE);
	else if (camp >= 1 && camp <= 14 && chap > 0) {
		char token[80]{};
		snprintf(token, sizeof(token), "#L4D360UI_LevelName_COOP_C%dM%d", camp, chap);
		wchar_t resolved[64]{};
		MapHudResolveMissionText(token, resolved);
		if (resolved[0]) wcsncpy_s(chapter, chapterCap, resolved, _TRUNCATE);
	}
}

void MapHudPaintHud() {
	const bool preview = HudMenuPage(22);
	if (!HudWantsDraw(g_optMapHud, 22)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	MapHudEnsureFonts();
	if (!g_mapHudFontId) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_mapHudScale;

	char stem[80]{};
	MapHudStem(g_elimLastMap[0] ? g_elimLastMap : nullptr, stem, 80);
	if (!stem[0] && (preview || HudLayoutPeer(g_optMapHud, 22)))
		strncpy(stem, "c1m2_streets", 79);
	if (!stem[0]) return;

	const int layoutMainPx = HudScalePx(g_mapHudLayoutFont, sc);
	int layoutSmBase = HudSmLayoutBase(g_mapHudLayoutFont);
	const int layoutSmPx = HudScalePx(layoutSmBase, sc);
	unsigned long layoutMainFont = HudAcquireLayoutFont(layoutMainPx, &g_mapLayoutFontId, &g_mapLayoutFontPx, 800);
	unsigned long layoutSmFont = HudAcquireLayoutFont(layoutSmPx, &g_mapLayoutFontSmId, &g_mapLayoutFontSmPx, 650);
	if (!layoutMainFont) return;

	const bool layoutStale = _stricmp(g_mapHudLayoutStem, stem) != 0
		|| g_mapHudLayoutScale != sc
		|| g_mapHudLayoutFontBase != g_mapHudLayoutFont;
	if (layoutStale) {
		strncpy(g_mapHudLayoutStem, stem, 79);
		g_mapHudLayoutStem[79] = 0;
		g_mapHudLayoutScale = sc;
		g_mapHudLayoutFontBase = g_mapHudLayoutFont;
		int camp = 0, chap = 0;
		MapHudParse(stem, &camp, &chap);
		int total = 0; MapHudChapterCounts(stem, &chap, &total);
		const wchar_t* campName = (camp >= 1 && camp <= 14) ? MapHudCampaignName(camp) : nullptr;
		if (!campName) campName = MapHudMissionName(stem, false);
		if (campName && chap > 0 && total > 0)
			swprintf_s(g_mapHudLayoutLine1, 80, UiText(UiId::Text_c995d810, L"%s  第%d/%d关"), campName, chap, total);
		else if (campName)
			swprintf_s(g_mapHudLayoutLine1, 80, L"%s", campName);
		else if (chap > 0 && total > 0)
			swprintf_s(g_mapHudLayoutLine1, 80, UiText(UiId::Text_3a60e4ed, L"三方图  第%d/%d关"), chap, total);
		else if (chap > 0)
			swprintf_s(g_mapHudLayoutLine1, 80, UiText(UiId::Text_55c6fb10, L"三方图  第%d关"), chap);
		else
			swprintf_s(g_mapHudLayoutLine1, 80, UiText(UiId::Text_18d473a8, L"三方图"));
		const wchar_t* chapterName = MapHudMissionName(stem, true);
		if (chapterName)
			swprintf_s(g_mapHudLayoutLine2, 80, L"%s", chapterName);
		else if (camp > 0 && chap > 0)
			swprintf_s(g_mapHudLayoutLine2, 80, L"c%dm%d  %S", camp, chap, stem);
		else
			swprintf_s(g_mapHudLayoutLine2, 80, L"%S", stem);
		g_mapHudLayoutW1 = SurfTextWFont(layoutMainFont, g_mapHudLayoutLine1);
		g_mapHudLayoutW2 = layoutSmFont ? SurfTextWFont(layoutSmFont, g_mapHudLayoutLine2) : g_mapHudLayoutW1;
		g_mapHudLayoutH1 = layoutMainPx + 2;
		g_mapHudLayoutH2 = layoutSmPx + 2;
		g_mapHudLayoutInner = g_mapHudLayoutW1;
		if (g_mapHudLayoutW2 > g_mapHudLayoutInner) g_mapHudLayoutInner = g_mapHudLayoutW2;
		if (g_mapHudLayoutInner < 128) g_mapHudLayoutInner = 128;
		const int padX = 14;
		const int padY = 10;
		const int barH = 4;
		g_mapHudLayoutPanelW = padX * 2 + g_mapHudLayoutInner;
		g_mapHudLayoutPanelH = padY * 2 + barH + 6 + g_mapHudLayoutH1 + 4 + g_mapHudLayoutH2 + 2;
		g_mapHudLayoutChapPct = (chap > 0 && total > 0) ? chap * 100 / total : 0;
		g_mapHudLayoutGaugeSegs = (total > 0 && total <= 12) ? total : 8;
	}
	const wchar_t* line1 = g_mapHudLayoutLine1;
	const wchar_t* line2 = g_mapHudLayoutLine2;
	const int w1 = g_mapHudLayoutW1;
	const int w2 = g_mapHudLayoutW2;
	const int h1 = g_mapHudLayoutH1;
	const int h2 = g_mapHudLayoutH2;
	const int inner = g_mapHudLayoutInner;
	const int panelW = HudScalePx(g_mapHudLayoutPanelW, sc);
	const int panelH = HudScalePx(g_mapHudLayoutPanelH, sc);
	const int chapPct = g_mapHudLayoutChapPct;
	const int gaugeSegs = g_mapHudLayoutGaugeSegs;
	const int padX = HudScalePx(14, sc);
	const int padY = HudScalePx(10, sc);
	const int barH = 4;
	int x = 0, y = 0;
	HudFinalizePos(&g_mapHudAbs, &g_mapHudOffX, &g_mapHudOffY, g_mapHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(148, 112, 255);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	HudCornerBrackets(x, y, panelW, panelH, 10, accent, preview ? 200 : 120);

	const int tx = x + padX;
	int ty = y + padY;
	int tagW = 0;
	if (g_mapHudFontSmId)
		tagW = SurfTextWFont(g_mapHudFontSmId, L"MAP") + 10;
	const int gaugeW = (tagW > 0 && inner > tagW + 48) ? (inner - tagW - 4) : inner;
	HudSegGauge(tx, ty, gaugeW, barH, chapPct, accent, gaugeSegs);
	if (g_mapHudFontSmId && tagW > 0) {
		HudTagPill(tx + inner - tagW + 4, ty - 1, g_mapHudFontSmId, L"MAP",
			RGB(220, 210, 255), RGB(100, 72, 180));
	}
	ty += barH + 6;
	SurfTextAt(g_mapHudFontId, tx, ty, RGB(236, 228, 255), line1);
	ty += h1 + 2;
	if (g_mapHudFontSmId)
		SurfTextAt(g_mapHudFontSmId, tx, ty, RGB(170, 158, 200), line2);
	if (preview) {
		SurfColor(148, 112, 255, 170);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}

void TeamHudPlayerInfoCacheClear() {
	memset(g_teamHudPlayerInfoCache, 0, sizeof(g_teamHudPlayerInfoCache));
	memset(g_teamHudPlayerInfoValid, 0, sizeof(g_teamHudPlayerInfoValid));
}

const PlayerInfo* TeamHudPlayerInfoCached(int entIdx) {
	if (entIdx <= 0 || entIdx >= (int)(sizeof(g_teamHudPlayerInfoCache) / sizeof(g_teamHudPlayerInfoCache[0])))
		return nullptr;
	return g_teamHudPlayerInfoValid[entIdx] ? &g_teamHudPlayerInfoCache[entIdx] : nullptr;
}

void TeamHudNameCacheClear() {
	g_teamHudNameCacheN = 0;
}

const wchar_t* TeamHudNameCacheFind(int ent, int userid) {
	for (int i = 0; i < g_teamHudNameCacheN; ++i) {
		if (userid > 0 && g_teamHudNameCache[i].userid == userid && g_teamHudNameCache[i].fromPlayer)
			return g_teamHudNameCache[i].name;
		if (ent > 0 && g_teamHudNameCache[i].ent == ent && g_teamHudNameCache[i].fromPlayer) {
			// Same pawn index can be reused by another userid after idle/takeover.
			if (userid > 0 && g_teamHudNameCache[i].userid > 0
				&& g_teamHudNameCache[i].userid != userid)
				continue;
			return g_teamHudNameCache[i].name;
		}
	}
	return nullptr;
}

void TeamHudNameCachePut(int ent, int userid, const wchar_t* name, bool fromPlayer) {
	if (!name || !name[0]) return;
	for (int i = 0; i < g_teamHudNameCacheN; ++i) {
		const bool sameUid = (userid > 0 && g_teamHudNameCache[i].userid == userid);
		const bool sameEnt = (ent > 0 && g_teamHudNameCache[i].ent == ent);
		if (!sameUid && !sameEnt) continue;
		g_teamHudNameCache[i].ent = ent;
		if (userid > 0) g_teamHudNameCache[i].userid = userid;
		wcsncpy(g_teamHudNameCache[i].name, name, 23);
		g_teamHudNameCache[i].name[23] = 0;
		if (fromPlayer) g_teamHudNameCache[i].fromPlayer = true;
		return;
	}
	if (g_teamHudNameCacheN >= 16) return;
	auto& e = g_teamHudNameCache[g_teamHudNameCacheN++];
	e.ent = ent;
	e.userid = userid;
	wcsncpy(e.name, name, 23);
	e.name[23] = 0;
	e.fromPlayer = fromPlayer;
}

const wchar_t* TeamHudIdleNameForBot(int ent, int userid) {
	// Match by bot userid only. Entity-slot-only hits caused「闲置：我的名字」when
	// a recycled pawn index still pointed at a stale local-player link.
	if (userid <= 0) return nullptr;
	const int liveHu = ent > 0 ? SkeetoIdleHumanUserIdForBot(ent) : 0;
	for (int i = 0; i < kTeamHudMax; ++i) {
		TeamHudIdleLink& link = g_teamHudIdleLinks[i];
		if (link.botUserId != userid) continue;
		// Netvar human disagrees with the stored idle owner — drop, let seed rebuild.
		if (liveHu > 0 && link.playerUserId > 0 && liveHu != link.playerUserId) {
			link = {};
			continue;
		}
		if (ent > 0) link.botEnt = ent;
		if (liveHu > 0 && link.playerUserId != liveHu) {
			link.playerUserId = liveHu;
			link.playerName[0] = 0; // never keep the previous human's display name
		}
		if (link.playerUserId <= 0) {
			link = {};
			continue;
		}
		int humanEnt = EngPlayerForUserID(link.playerUserId);
		PlayerInfo pi{};
		if (humanEnt > 0 && EngPlayerInfo(humanEnt, &pi)
			&& pi.userid == link.playerUserId && !PlayerInfoIsBot(pi) && pi.name[0]) {
			link.playerEnt = humanEnt;
			MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, link.playerName, 24);
			link.playerName[23] = 0;
			return link.playerName;
		}
		// Cached name only while it still belongs to the same human userid.
		if (link.playerName[0]) return link.playerName;
		if (!link.born || GetTickCount() - link.born > 1500u)
			link = {};
		return nullptr;
	}
	return nullptr;
}

int TeamHudIdleBodyForEnt(int ent) {
	if (ent <= 0) return 0;
	for (int i = 0; i < kTeamHudMax; ++i) {
		const TeamHudIdleLink& link = g_teamHudIdleLinks[i];
		if (link.playerEnt == ent && link.botEnt > 0)
			return link.botEnt;
	}
	return 0;
}

static void TeamHudSeedIdleLink(int playerUserId, int botUserId) {
	if (playerUserId <= 0 || botUserId <= 0) return;
	// Never attribute a bot to the wrong human via a recycled pawn index.
	if (playerUserId == botUserId) return;
	const int playerEnt = EngPlayerForUserID(playerUserId);
	const int botEnt = EngPlayerForUserID(botUserId);
	int slot = -1;
	for (int i = 0; i < kTeamHudMax; ++i) {
		if (g_teamHudIdleLinks[i].playerUserId == playerUserId
			|| g_teamHudIdleLinks[i].botUserId == botUserId) {
			slot = i;
			break;
		}
		if (slot < 0 && !g_teamHudIdleLinks[i].playerUserId)
			slot = i;
	}
	if (slot < 0) slot = 0;
	TeamHudIdleLink& link = g_teamHudIdleLinks[slot];
	link = {};
	link.playerUserId = playerUserId;
	link.botUserId = botUserId;
	link.playerEnt = playerEnt;
	link.botEnt = botEnt;
	link.born = GetTickCount();
	PlayerInfo pi{};
	// Require the resolved pawn to still be that human — never copy a BOT body name.
	if (playerEnt > 0 && EngPlayerInfo(playerEnt, &pi)
		&& pi.userid == playerUserId && !PlayerInfoIsBot(pi) && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, link.playerName, 24);
		link.playerName[23] = 0;
	}
	if (!link.playerName[0]) {
		const wchar_t* cached = TeamHudNameCacheFind(0, playerUserId);
		if (cached) wcscpy_s(link.playerName, 24, cached);
	}
}

void TeamHudOnBotSwap(const char* eventName, int playerUserId, int botUserId) {
	// Name HUDs share ApplyName; keep links when any name consumer is wanted.
	if (!g_optTeamHud && !TeamWorldNamesWanted() && !NativeWorldNamesWanted()) return;
	if (!eventName || playerUserId <= 0 || botUserId <= 0) return;
	const bool takeover = eventName[0] == 'b';
	if (takeover) {
		for (int i = 0; i < kTeamHudMax; ++i) {
			if (g_teamHudIdleLinks[i].playerUserId == playerUserId
				|| g_teamHudIdleLinks[i].botUserId == botUserId) {
				g_teamHudIdleLinks[i] = {};
				break;
			}
		}
		return;
	}
	TeamHudSeedIdleLink(playerUserId, botUserId);
}

void TeamHudApplyName(TeamHudSlot& s, int entIdx) {
	wchar_t playerName[24]{};
	bool gotPlayer = false;
	PlayerInfo pi{};
	const PlayerInfo* cachedPi = TeamHudPlayerInfoCached(entIdx);
	const bool havePi = cachedPi ? (pi = *cachedPi, true) : EngPlayerInfo(entIdx, &pi);
	if (havePi && pi.userid > 0)
		s.userid = pi.userid;
	if (havePi && PlayerInfoIsBot(pi)) {
		const wchar_t* idleName = TeamHudIdleNameForBot(entIdx, pi.userid);
		if ((!idleName || !idleName[0])) {
			const int humanUid = SkeetoIdleHumanUserIdForBot(entIdx);
			if (humanUid > 0) {
				TeamHudSeedIdleLink(humanUid, pi.userid);
				idleName = TeamHudIdleNameForBot(entIdx, pi.userid);
			}
		}
		if (idleName && idleName[0]) {
			swprintf_s(s.name, 24, UiText(UiId::Text_07846cc7, L"闲置：%.19s"), idleName);
			return;
		}
	}
	// The stock HUD uses survivor localization tokens for BOTs. Skeeto's own HUD
	// keeps this explicit wide-string path because it renders its cached snapshot.
	if (havePi && PlayerInfoIsBot(pi) && g_optClientBotNames
		&& s.character >= 0 && s.character < kBotNameCount
		&& g_clientBotNames[s.character][0]) {
		wcscpy_s(s.name, 24, g_clientBotNames[s.character]);
		return;
	}
	if (havePi && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, playerName, 24);
		playerName[23] = 0;
		gotPlayer = true;
	}
	if (gotPlayer) {
		wcsncpy(s.name, playerName, 23);
		s.name[23] = 0;
		TeamHudNameCachePut(entIdx, s.userid, s.name, true);
		return;
	}
	const wchar_t* cached = TeamHudNameCacheFind(entIdx, s.userid);
	if (cached && cached[0]) {
		wcsncpy(s.name, cached, 23);
		s.name[23] = 0;
		return;
	}
	wcsncpy(s.name, TeamHudCharName(s.character), 23);
	s.name[23] = 0;
	TeamHudNameCachePut(entIdx, s.userid, s.name, false);
}

int TeamHudReadHandleIdx(void* e, int off) {
	if (!e || off < 0 || off > 0x4000) return 0;
	int* p = (int*)((uint8_t*)e + off);
	if (!PtrCommitted(p)) return 0;
	return EntIndexFromHandle(*p);
}

bool TeamHudHandleLive(void* e, int off) {
	const int idx = TeamHudReadHandleIdx(e, off);
	if (idx <= 0) return false;
	return EntReadable(EntGet(idx));
}

bool TeamHudReadBool(void* e, int off) {
	if (!e || off < 0 || off > 0x4000) return false;
	unsigned char* p = (unsigned char*)e + off;
	if (!PtrCommitted(p)) return false;
	return *p != 0;
}

float TeamHudReadProgressFrac(void* e, float* remainOut) {
	if (remainOut) *remainOut = -1.f;
	if (!e || g_offProgStart < 0 || g_offProgDur < 0) return -1.f;
	if (g_offProgStart > 0x4000 || g_offProgDur > 0x4000) return -1.f;
	float* ps = (float*)((uint8_t*)e + g_offProgStart);
	float* pd = (float*)((uint8_t*)e + g_offProgDur);
	if (!PtrCommitted(ps) || !PtrCommitted(pd)) return -1.f;
	const float dur = *pd;
	if (!(dur >= 0.2f && dur <= 30.f)) return -1.f;
	const float elapsed = EngLastTimeStamp() - *ps;
	float t = elapsed / dur;
	if (t < 0.f) t = 0.f;
	if (t > 1.f) t = 1.f;
	if (remainOut) {
		float remain = dur - elapsed;
		*remainOut = (remain > 0.f) ? remain : 0.f;
	}
	return t;
}

void TeamHudFillTag(int ent, int* uid, wchar_t* name, int nameN) {
	if (uid) *uid = 0;
	if (name && nameN > 0) name[0] = 0;
	if (ent <= 0) return;
	PlayerInfo pi{};
	if (!EngPlayerInfo(ent, &pi)) return;
	if (uid && pi.userid > 0) *uid = pi.userid;
	if (name && nameN > 0 && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, name, nameN);
		name[nameN - 1] = 0;
	}
}

bool TeamHudHas(const char* cn, const char* s) {
	return cn && s && strstr(cn, s) != nullptr;
}

bool TeamHudCnIHas(const char* cn, const char* needle) {
	if (!cn || !needle || !needle[0]) return false;
	for (const char* p = cn; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b) {
			char ca = (char)tolower((unsigned char)*a);
			char cb = (char)tolower((unsigned char)*b);
			if (ca != cb) break;
			++a;
			++b;
		}
		if (!*b) return true;
	}
	return false;
}

bool TeamHudIsHuntRifle(const char* cn) {
	if (!cn || !cn[0]) return false;
	// EntNetClassName is often mixed case; "rifle" alone must not beat hunt.
	if (TeamHudCnIHas(cn, "hunting")) return true;
	return TeamHudCnIHas(cn, "sniper_hunting")
		|| TeamHudCnIHas(cn, "hunting_rifle")
		|| TeamHudCnIHas(cn, "huntingrifle")
		|| TeamHudCnIHas(cn, "sniperhunting");
}

int TeamHudWepKind(const char* cn) {
	if (!cn || !cn[0]) return TW_None;
	if (TeamHudIsHuntRifle(cn)) return TW_Hunt;
	if (TeamHudHas(cn, "Molotov") || TeamHudHas(cn, "molotov")) return TW_Molly;
	if (TeamHudHas(cn, "PipeBomb") || TeamHudHas(cn, "Pipebomb") || TeamHudHas(cn, "pipe_bomb")
		|| TeamHudHas(cn, "pipebomb") || TeamHudHas(cn, "Pipe_bomb"))
		return TW_Pipe;
	if (TeamHudHas(cn, "Vomit") || TeamHudHas(cn, "vomitjar") || TeamHudHas(cn, "VomitJar")
		|| TeamHudHas(cn, "Bile") || TeamHudHas(cn, "bile_flask"))
		return TW_Bile;
	if (TeamHudHas(cn, "Defib") || TeamHudHas(cn, "defibrillator")) return TW_Defib;
	if (TeamHudHas(cn, "FirstAid") || TeamHudHas(cn, "first_aid") || TeamHudHas(cn, "Medkit")
		|| TeamHudHas(cn, "MedKit"))
		return TW_Kit;
	if (TeamHudHas(cn, "Incendiary") || TeamHudHas(cn, "upgradepack_incendiary")) return TW_Inc;
	if (TeamHudHas(cn, "Explosive") || TeamHudHas(cn, "upgradepack_explosive")) return TW_Exp;
	if (TeamHudHas(cn, "Adrenaline") || TeamHudHas(cn, "adrenaline")) return TW_Adren;
	if (TeamHudHas(cn, "PainPills") || TeamHudHas(cn, "pain_pills") || TeamHudHas(cn, "Pain_pills")
		|| TeamHudHas(cn, "Pills"))
		return TW_Pills;
	if (TeamHudHas(cn, "AK47") || TeamHudHas(cn, "Ak47")) return TW_Ak;
	if (TeamHudHas(cn, "SG552") || TeamHudHas(cn, "Sg552")) return TW_Sg;
	if (TeamHudHas(cn, "Desert") || TeamHudHas(cn, "SCAR") || TeamHudHas(cn, "Scar")) return TW_Scar;
	if (TeamHudHas(cn, "M60") || TeamHudHas(cn, "m60")) return TW_M60;
	if (TeamHudHas(cn, "GrenadeLauncher") || TeamHudHas(cn, "grenade_launcher")) return TW_GL;
	if (TeamHudHas(cn, "Sniper_AWP") || TeamHudHas(cn, "AWP") || TeamHudHas(cn, "awp")) return TW_Awp;
	if (TeamHudHas(cn, "Scout") || TeamHudHas(cn, "scout")) return TW_Scout;
	if (TeamHudHas(cn, "Military") || TeamHudHas(cn, "sniper_military")) return TW_Mil;
	if (TeamHudHas(cn, "MP5") || TeamHudHas(cn, "Mp5") || TeamHudHas(cn, "mp5")) return TW_Mp5;
	if (TeamHudHas(cn, "Silenced") || TeamHudHas(cn, "smg_silenced")) return TW_SmgS;
	if (TeamHudHas(cn, "Spas") || TeamHudHas(cn, "SPAS") || TeamHudHas(cn, "shotgun_spas")) return TW_Spas;
	if (TeamHudHas(cn, "Chrome") || TeamHudHas(cn, "shotgun_chrome")) return TW_Chrome;
	if (TeamHudHas(cn, "AutoShotgun") || TeamHudHas(cn, "autoshotgun") || TeamHudHas(cn, "Autoshotgun")) return TW_Auto;
	if (TeamHudHas(cn, "Pump") || TeamHudHas(cn, "pumpshotgun")) return TW_Pump;
	if (TeamHudHas(cn, "Magnum") || TeamHudHas(cn, "Pistol_Magnum") || TeamHudHas(cn, "pistol_magnum")) return TW_Magnum;
	if (TeamHudHas(cn, "Chainsaw") || TeamHudHas(cn, "chainsaw")) return TW_Saw;
	if (TeamHudHas(cn, "Melee") || TeamHudHas(cn, "melee")) return TW_Melee;
	if (TeamHudHas(cn, "SubMachine") || TeamHudHas(cn, "SMG") || TeamHudHas(cn, "Smg") || TeamHudHas(cn, "smg")) return TW_Smg;
	if ((TeamHudHas(cn, "Rifle") || TeamHudHas(cn, "rifle") || TeamHudHas(cn, "M16") || TeamHudHas(cn, "m16"))
		&& !TeamHudIsHuntRifle(cn))
		return TW_M16;
	if (TeamHudHas(cn, "Pistol") || TeamHudHas(cn, "pistol")) return TW_Pistol;
	if (TeamHudHas(cn, "GasCan") || TeamHudHas(cn, "Gnome") || TeamHudHas(cn, "Cola")
		|| TeamHudHas(cn, "Firework") || TeamHudHas(cn, "Oxygen") || TeamHudHas(cn, "Propane"))
		return TW_Carry;
	return TW_None;
}

int TeamHudWepKindFromDeathWeapon(const char* weapon) {
	if (!weapon || !weapon[0]) return TW_None;
	char buf[64];
	int n = 0;
	for (; weapon[n] && n < (int)sizeof(buf) - 1; ++n)
		buf[n] = (char)tolower((unsigned char)weapon[n]);
	buf[n] = 0;
	// Same priority as TeamHudWepKind; death strings are usually lowercase.
	if (strstr(buf, "hunting_rifle") || strstr(buf, "sniper_hunting") || strstr(buf, "huntingrifle"))
		return TW_Hunt;
	if (strstr(buf, "molotov")) return TW_Molly;
	if (strstr(buf, "pipe_bomb") || strstr(buf, "pipebomb")) return TW_Pipe;
	if (strstr(buf, "vomitjar") || strstr(buf, "bile")) return TW_Bile;
	if (strstr(buf, "defib")) return TW_Defib;
	if (strstr(buf, "first_aid") || strstr(buf, "medkit")) return TW_Kit;
	if (strstr(buf, "upgradepack_incendiary") || strstr(buf, "incendiary")) return TW_Inc;
	if (strstr(buf, "upgradepack_explosive") || (strstr(buf, "explosive") && strstr(buf, "upgrade")))
		return TW_Exp;
	if (strstr(buf, "adrenaline")) return TW_Adren;
	if (strstr(buf, "pain_pills") || strstr(buf, "painpills")) return TW_Pills;
	if (strstr(buf, "ak47")) return TW_Ak;
	if (strstr(buf, "sg552")) return TW_Sg;
	if (strstr(buf, "rifle_desert") || strstr(buf, "desert_rifle") || strstr(buf, "scar")) return TW_Scar;
	if (strstr(buf, "m60")) return TW_M60;
	if (strstr(buf, "grenade_launcher")) return TW_GL;
	if (strstr(buf, "awp")) return TW_Awp;
	if (strstr(buf, "scout")) return TW_Scout;
	if (strstr(buf, "sniper_military") || strstr(buf, "military")) return TW_Mil;
	if (strstr(buf, "mp5")) return TW_Mp5;
	if (strstr(buf, "smg_silenced") || strstr(buf, "silenced")) return TW_SmgS;
	if (strstr(buf, "shotgun_spas") || strstr(buf, "spas")) return TW_Spas;
	if (strstr(buf, "shotgun_chrome") || strstr(buf, "chrome")) return TW_Chrome;
	if (strstr(buf, "autoshotgun")) return TW_Auto;
	if (strstr(buf, "pumpshotgun") || strstr(buf, "pump")) return TW_Pump;
	if (strstr(buf, "magnum")) return TW_Magnum;
	if (strstr(buf, "chainsaw")) return TW_Saw;
	if (strstr(buf, "melee") || strstr(buf, "fireaxe") || strstr(buf, "katana")
		|| strstr(buf, "machete") || strstr(buf, "crowbar") || strstr(buf, "guitar")
		|| strstr(buf, "baseball_bat") || strstr(buf, "cricket_bat") || strstr(buf, "tonfa")
		|| strstr(buf, "frying_pan") || strstr(buf, "knife") || strstr(buf, "golfclub")
		|| strstr(buf, "pitchfork") || strstr(buf, "shovel"))
		return TW_Melee;
	if (strstr(buf, "smg")) return TW_Smg;
	if (strstr(buf, "rifle") || strstr(buf, "m16")) return TW_M16;
	if (strstr(buf, "pistol") || strstr(buf, "dual_pistols")) return TW_Pistol;
	return TW_None;
}

bool TeamHudIsGun(int k) {
	return k >= TW_Pistol && k <= TW_GL;
}

int TeamHudGunMaxClipKind(int kind) {
	switch (kind) {
	case TW_Pistol: return 15;
	case TW_Magnum: return 8;
	case TW_Smg:
	case TW_SmgS:
	case TW_Mp5:
	case TW_M16:
	case TW_Sg:
		return 50;
	case TW_Ak:
		return 40;
	case TW_Scar:
		return 60;
	case TW_Pump:
	case TW_Chrome:
		return 8;
	case TW_Auto:
	case TW_Spas:
		return 10;
	case TW_M60:
		return 150;
	case TW_GL:
		return 1;
	case TW_Hunt:
	case TW_Scout:
		return 15;
	case TW_Mil:
		return 30;
	case TW_Awp:
		return 20;
	default:
		return 0;
	}
}

bool TeamHudIsSide(int k) {
	return k == TW_Pistol || k == TW_Magnum || k == TW_Melee || k == TW_Saw;
}

bool TeamHudIsPrimary(int k) {
	return k >= TW_Smg && k <= TW_GL;
}

bool TeamHudIsNade(int k) { return k == TW_Molly || k == TW_Pipe || k == TW_Bile; }

bool TeamHudIsKit(int k) { return k == TW_Kit || k == TW_Defib || k == TW_Exp || k == TW_Inc; }

bool TeamHudIsPills(int k) { return k == TW_Pills || k == TW_Adren; }

bool TeamHudIsItemKind(int kind) {
	return TeamHudIsNade(kind) || TeamHudIsKit(kind) || TeamHudIsPills(kind);
}

const wchar_t* TeamHudWepLabel(int k) {
	switch (k) {
	case TW_Pistol: return UiText(UiId::Text_7f1448b1, L"手枪");
	case TW_Magnum: return UiText(UiId::Text_a129e9f1, L"马格南");
	case TW_Melee: return UiText(UiId::Text_2283d3cc, L"近战");
	case TW_Saw: return UiText(UiId::Text_50b93562, L"电锯");
	case TW_Smg: return UiText(UiId::Text_93f3cca9, L"冲锋枪");
	case TW_SmgS: return UiText(UiId::Text_05f424aa, L"消音冲锋");
	case TW_Mp5: return L"MP5";
	case TW_Pump: return UiText(UiId::Text_49a41c07, L"木喷");
	case TW_Chrome: return UiText(UiId::Text_826b934e, L"铁喷");
	case TW_Auto: return UiText(UiId::Text_b6c25de4, L"连喷");
	case TW_Spas: return L"SPAS";
	case TW_M16: return L"M16";
	case TW_Ak: return L"AK47";
	case TW_Scar: return L"SCAR";
	case TW_Sg: return L"SG552";
	case TW_M60: return L"M60";
	case TW_Hunt: return UiText(UiId::Text_414e5dc6, L"猎枪");
	case TW_Mil: return UiText(UiId::Text_30aed739, L"军用狙击");
	case TW_Scout: return L"Scout";
	case TW_Awp: return L"AWP";
	case TW_GL: return UiText(UiId::Text_e20cacf7, L"榴弹");
	case TW_Molly: return UiText(UiId::Text_d5d47924, L"燃烧瓶");
	case TW_Pipe: return UiText(UiId::Text_64eedd37, L"土制");
	case TW_Bile: return UiText(UiId::Text_3341288f, L"胆汁");
	case TW_Kit: return UiText(UiId::Text_be7e1d54, L"医疗包");
	case TW_Defib: return UiText(UiId::Text_d9fa0654, L"电击器");
	case TW_Exp: return UiText(UiId::Text_5177aadc, L"高爆包");
	case TW_Inc: return UiText(UiId::Text_9ccc30d2, L"燃烧包");
	case TW_Pills: return UiText(UiId::Text_31585ad1, L"止痛药");
	case TW_Adren: return UiText(UiId::Text_d8df1ca7, L"肾上腺素");
	case TW_Carry: return UiText(UiId::Text_709c923b, L"携带物");
	default: return L"";
	}
}

int TeamHudWepMatList(int k, const char** out, int maxOut) {
	if (!out || maxOut <= 0) return 0;
	const char* a = nullptr;
	const char* b = nullptr;
	const char* c = nullptr;
	const char* d = nullptr;
	switch (k) {
	case TW_Pistol: a = "vgui/hud/icon_pistol"; break;
	case TW_Magnum: a = "vgui/hud/icon_pistol_magnum"; b = "vgui/hud/icon_pistol"; break;
	case TW_Melee: a = "vgui/hud/icon_melee"; break;
	case TW_Saw: a = "vgui/hud/icon_chainsaw"; break;
	case TW_Smg: a = "vgui/hud/icon_smg"; break;
	case TW_SmgS: a = "vgui/hud/icon_smg_silenced"; break;
	case TW_Mp5: a = "vgui/hud/icon_smg_mp5"; break;
	case TW_Pump: a = "vgui/hud/icon_pumpshotgun"; break;
	case TW_Chrome: a = "vgui/hud/icon_shotgun_chrome"; break;
	case TW_Auto: a = "vgui/hud/icon_autoshotgun"; break;
	case TW_Spas: a = "vgui/hud/icon_shotgun_spas"; break;
	case TW_M16: a = "vgui/hud/icon_rifle"; break;
	case TW_Ak: a = "vgui/hud/icon_rifle_ak47"; b = "vgui/hud/icon_ak47"; break;
	case TW_Scar: a = "vgui/hud/icon_rifle_desert"; b = "vgui/hud/icon_desert_rifle"; break;
	case TW_Sg: a = "vgui/hud/icon_rifle_sg552"; b = "vgui/hud/icon_sg552"; break;
	case TW_M60: a = "vgui/hud/icon_rifle_m60"; b = "vgui/hud/icon_m60"; break;
	case TW_Hunt: a = "vgui/hud/icon_hunting_rifle"; b = "vgui/hud/icon_sniper_hunting"; break;
	case TW_Mil: a = "vgui/hud/icon_sniper_military"; break;
	case TW_Scout: a = "vgui/hud/icon_sniper_scout"; b = "vgui/hud/icon_scout"; break;
	case TW_Awp: a = "vgui/hud/icon_sniper_awp"; b = "vgui/hud/icon_awp"; break;
	case TW_GL: a = "vgui/hud/icon_grenade_launcher"; break;
	case TW_Molly: a = "vgui/hud/icon_molotov"; b = "vgui/hud/icon_molotov_small"; break;
	case TW_Pipe: a = "vgui/hud/icon_pipebomb"; b = "vgui/hud/icon_pipe_bomb"; break;
	case TW_Bile: a = "vgui/hud/icon_vomitjar"; b = "vgui/hud/icon_bile"; break;
	case TW_Kit: a = "vgui/hud/icon_first_aid_kit"; b = "vgui/hud/icon_first_aid"; c = "vgui/hud/icon_medkit"; break;
	case TW_Defib: a = "vgui/hud/icon_defibrillator"; b = "vgui/hud/icon_defib"; break;
	case TW_Exp: a = "vgui/hud/icon_upgradepack_explosive"; break;
	case TW_Inc: a = "vgui/hud/icon_upgradepack_incendiary"; break;
	case TW_Pills: a = "vgui/hud/icon_pills"; b = "vgui/hud/icon_pain_pills"; c = "vgui/hud/icon_painpills"; break;
	case TW_Adren: a = "vgui/hud/icon_adrenaline"; b = "vgui/hud/icon_adren"; break;
	default: return 0;
	}
	int n = 0;
	if (a && n < maxOut) out[n++] = a;
	if (b && n < maxOut) out[n++] = b;
	if (c && n < maxOut) out[n++] = c;
	if (d && n < maxOut) out[n++] = d;
	return n;
}

bool TeamHudMeleeSprite(const char* stem, TeamHudSprite* out) {
	if (!stem || !stem[0] || !out) return false;
	struct MeleeMap { const char* stem; TeamHudSprite sp; };
	static const MeleeMap kMap[] = {
		{ "fireaxe", { "vgui/hud/iconsheet2", 0, 320, 128, 64 } },
		{ "baseball_bat", { "vgui/hud/iconsheet2", 128, 320, 128, 64 } },
		{ "frying_pan", { "vgui/hud/iconsheet2", 256, 320, 128, 64 } },
		{ "machete", { "vgui/hud/iconsheet2", 384, 320, 128, 64 } },
		{ "cricket_bat", { "vgui/hud/iconsheet2", 0, 384, 128, 64 } },
		{ "tonfa", { "vgui/hud/iconsheet2", 0, 448, 128, 64 } },
		{ "katana", { "vgui/hud/iconsheet2", 128, 448, 128, 64 } },
		{ "crowbar", { "vgui/hud/iconsheet2", 256, 448, 128, 64 } },
		{ "electric_guitar", { "vgui/hud/iconsheet2", 256, 256, 128, 64 } },
		{ "guitar", { "vgui/hud/iconsheet2", 256, 256, 128, 64 } },
		{ "knife", { "vgui/hud/iconsheet3", 392, 0, 128, 64 } },
		{ "golfclub", { "vgui/hud/iconsheet2", 128, 320, 128, 64 } },
		{ "pitchfork", { "vgui/hud/iconsheet2", 0, 320, 128, 64 } },
		{ "shovel", { "vgui/hud/iconsheet2", 0, 320, 128, 64 } },
	};
	for (int i = 0; i < (int)(sizeof(kMap) / sizeof(kMap[0])); ++i) {
		if (!_stricmp(stem, kMap[i].stem)) { *out = kMap[i].sp; return true; }
	}
	return false;
}

bool TeamHudSpriteFor(int kind, const char* meleeStem, int pistolClipHint, TeamHudSprite* out) {
	if (!out) return false;
	if (kind == TW_Melee) {
		// No stem → no sheet tile. Callers must use icon_melee / icon_<stem> mats.
		// Old default was katana UV, which made every unknown melee look like a katana.
		return TeamHudMeleeSprite(meleeStem, out);
	}
	switch (kind) {
	case TW_Pistol:
		if (pistolClipHint >= 16)
			*out = { "vgui/hud/iconsheet", 192, 320, 64, 64 };
		else
			*out = { "vgui/hud/iconsheet", 256, 320, 64, 64 };
		return true;
	case TW_Magnum: *out = { "vgui/hud/iconsheet", 320, 256, 64, 64 }; return true;
	case TW_Saw: *out = { "vgui/hud/iconsheet2", 384, 384, 128, 64 }; return true;
	case TW_Smg: *out = { "vgui/hud/iconsheet", 0, 384, 128, 64 }; return true;
	case TW_SmgS: *out = { "vgui/hud/iconsheet2", 256, 0, 128, 64 }; return true;
	case TW_Mp5: return false; // no distinct sheet tile (don't fake as uzi)
	case TW_Pump: *out = { "vgui/hud/iconsheet", 320, 320, 192, 64 }; return true;
	case TW_Chrome: *out = { "vgui/hud/iconsheet2", 192, 192, 192, 64 }; return true;
	case TW_Auto: *out = { "vgui/hud/iconsheet", 0, 448, 192, 64 }; return true;
	case TW_Spas: *out = { "vgui/hud/iconsheet2", 256, 64, 128, 64 }; return true;
	// L4D1 sheet names: equip_machinegun = M16, equip_rifle = hunting rifle.
	case TW_M16: *out = { "vgui/hud/iconsheet", 128, 384, 192, 64 }; return true;
	case TW_Ak: return false;
	case TW_Scar: *out = { "vgui/hud/iconsheet2", 128, 128, 128, 64 }; return true;
	case TW_Sg: return false;
	case TW_M60: return false;
	case TW_Hunt: *out = { "vgui/hud/iconsheet", 320, 384, 192, 64 }; return true;
	case TW_Mil: *out = { "vgui/hud/iconsheet2", 0, 192, 192, 64 }; return true;
	case TW_Scout: return false;
	case TW_Awp: return false;
	case TW_GL: *out = { "vgui/hud/iconsheet2", 0, 256, 191, 64 }; return true;
	case TW_Molly: *out = { "vgui/hud/iconsheet", 192, 256, 64, 64 }; return true;
	case TW_Pipe: *out = { "vgui/hud/iconsheet", 128, 256, 64, 64 }; return true;
	case TW_Bile: return false;
	// Current weapon script uses vgui/hud/icon_first_aid_kit (64x64). The older
	// base script used iconsheet 128,320; icon_medkit is a different UI texture.
	case TW_Kit: *out = { "vgui/hud/iconsheet", 128, 320, 64, 64 }; return true;
	case TW_Defib: *out = { "vgui/hud/iconsheet2", 192, 256, 64, 64 }; return true;
	case TW_Exp: *out = { "vgui/hud/iconsheet2", 448, 128, 64, 64 }; return true;
	case TW_Inc: *out = { "vgui/hud/iconsheet", 256, 448, 64, 64 }; return true;
	case TW_Pills: *out = { "vgui/hud/iconsheet", 0, 256, 64, 64 }; return true;
	case TW_Adren: *out = { "vgui/hud/iconsheet2", 384, 0, 64, 64 }; return true;
	default: return false;
	}
}

bool TeamHudLooksLikeSheet(int tw, int th) {
	// iconsheet / iconsheet2 = 512²; iconsheet3 = 512×128.
	if (tw >= 480 && th >= 480) return true;
	if (tw >= 480 && th >= 96 && tw >= th * 2) return true;
	return false;
}

static int g_teamHudIconAlpha = 255;

void TeamHudSetIconAlpha(int a) {
	if (a < 0) a = 0;
	if (a > 255) a = 255;
	g_teamHudIconAlpha = a;
}

static bool g_teamHudIconMirror = false;

void TeamHudSetIconMirror(bool on) {
	g_teamHudIconMirror = on;
}

// All icon blits end here. Mirror = swap s0/s1; DrawTexturedSubRect and its clip remap texcoords
// linearly, so a reversed range flips the image without changing the rect.
static bool TeamHudBlitUv(int x0, int y0, int x1, int y1, int id, float s0, float t0, float s1, float t1) {
	if (g_teamHudIconMirror)
		return SurfDrawTexturedUv(x0, y0, x1, y1, id, s1, t0, s0, t1);
	return SurfDrawTexturedUv(x0, y0, x1, y1, id, s0, t0, s1, t1);
}

bool TeamHudBlitIconFill(int x, int y, int w, int h, int id, float s0, float t0, float s1, float t1) {
	if (id < 0 || w < 1 || h < 1) return false;
	SurfColor(255, 255, 255, g_teamHudIconAlpha);
	return TeamHudBlitUv(x, y, x + w, y + h, id, s0, t0, s1, t1);
}

bool TeamHudBlitIconContain(int x, int y, int w, int h, int id, float s0, float t0, float s1, float t1, float tileAr) {
	if (id < 0 || w < 1 || h < 1) return false;
	float ar = tileAr > 0.05f ? tileAr : 2.5f;
	int dw = w, dh = h;
	const float boxAr = (float)w / (float)h;
	if (ar > boxAr) {
		dh = (int)(w / ar + 0.5f);
		if (dh < 1) dh = 1;
		if (dh > h) dh = h;
	} else {
		dw = (int)(h * ar + 0.5f);
		if (dw < 1) dw = 1;
		if (dw > w) dw = w;
	}
	const int dx = x + (w - dw) / 2;
	const int dy = y + (h - dh) / 2;
	SurfColor(255, 255, 255, g_teamHudIconAlpha);
	return TeamHudBlitUv(dx, dy, dx + dw, dy + dh, id, s0, t0, s1, t1);
}

bool TeamHudBlitSpriteVanilla(int x, int y, int w, int h, const TeamHudSprite& sp) {
	if (!sp.sheet || w < 1 || h < 1) return false;
	const int id = SurfHudMat(sp.sheet);
	if (id < 0) return false;
	int sheetW = 512, sheetH = 512;
	if (strstr(sp.sheet, "iconsheet3"))
		sheetH = 128;
	const float s0 = (float)sp.x / (float)sheetW;
	const float t0 = (float)sp.y / (float)sheetH;
	const float s1 = (float)(sp.x + sp.w) / (float)sheetW;
	const float t1 = (float)(sp.y + sp.h) / (float)sheetH;
	const float ar = (sp.h > 0) ? ((float)sp.w / (float)sp.h) : 2.f;
	int dw = w, dh = h;
	const float boxAr = (float)w / (float)h;
	if (ar > boxAr) {
		dh = (int)(w / ar + 0.5f);
		if (dh < 1) dh = 1;
		if (dh > h) dh = h;
	} else {
		dw = (int)(h * ar + 0.5f);
		if (dw < 1) dw = 1;
		if (dw > w) dw = w;
	}
	const int dx = x + (w - dw) / 2;
	const int dy = y + (h - dh) / 2;
	SurfColor(255, 255, 255, g_teamHudIconAlpha);
	return TeamHudBlitUv(dx, dy, dx + dw, dy + dh, id, s0, t0, s1, t1);
}

bool TeamHudBlitSpriteFill(int x, int y, int w, int h, const TeamHudSprite& sp, int sheetIdOpt) {
	// Prefer vanilla path (hardcoded sheet UV). sheetIdOpt kept for mod-aliased sheets in non-primary slots.
	if (sheetIdOpt < 0)
		return TeamHudBlitSpriteVanilla(x, y, w, h, sp);
	int tw = 0, th = 0;
	if (!SurfHudMatSize(sheetIdOpt, &tw, &th) || tw < 1 || th < 1)
		return TeamHudBlitSpriteVanilla(x, y, w, h, sp);
	// If size isn't a real sheet, UV math would sliver — fall back to vanilla sheet.
	if (!TeamHudLooksLikeSheet(tw, th))
		return TeamHudBlitSpriteVanilla(x, y, w, h, sp);
	const float s0 = (float)sp.x / (float)tw;
	const float t0 = (float)sp.y / (float)th;
	const float s1 = (float)(sp.x + sp.w) / (float)tw;
	const float t1 = (float)(sp.y + sp.h) / (float)th;
	return TeamHudBlitIconFill(x, y, w, h, sheetIdOpt, s0, t0, s1, t1);
}

const char* TeamHudFaceMat(int ch, bool incap) {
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

const wchar_t* TeamHudCharName(int ch) {
	static const wchar_t* k[] = {
		L"Nick", L"Rochelle", L"Coach", L"Ellis",
		L"Bill", L"Zoey", L"Francis", L"Louis"
	};
	if (ch < 0 || ch >= 8) return L"?";
	return k[ch];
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

float TeamHudSafeUvWidth(int kind, int tw, int th) {
	if (tw < 1 || th < 1) return 1.f;
	if (TeamHudLooksLikeSheet(tw, th))
		return 1.f; // caller uses sprite UV instead
	if (TeamHudIsItemKind(kind) || kind == TW_Pistol || kind == TW_Magnum) {
		if (tw > th + (th / 5))
			return (float)th / (float)tw; // left square only
		return 1.f;
	}
	// Guns / melee: only crop extreme dual-packs (left ≈2:1).
	if (tw >= th * 3 + th / 2)
		return (float)(th * 2) / (float)tw;
	return 1.f;
}

void TeamHudDrawPrimaryIcon(int x, int y, int w, int h, int kind) {
	TeamHudDrawWepIconLetterbox(x, y, w, h, kind, nullptr);
}

// Same path as teammate primary weapon icons: letterbox Contain + full/standalone mats.
// Do not use TeamHudDrawIconEx Fill here — small HUD slots + failed GetTextureSize
// used to crop to a barrel sliver or skip the mat entirely.
void TeamHudDrawWepIconLetterbox(int x, int y, int w, int h, int kind, const char* meleeStem) {
	TeamHudSprite sp{};
	const bool haveSp = TeamHudSpriteFor(kind, meleeStem, -1, &sp);

	const char* mats[8]{};
	char meleeMat[80]{};
	int nMat = 0;
	if (kind == TW_Melee && meleeStem && meleeStem[0]) {
		snprintf(meleeMat, sizeof(meleeMat), "vgui/hud/icon_%s", meleeStem);
		mats[nMat++] = meleeMat;
	}
	nMat += TeamHudWepMatList(kind, mats + nMat, 8 - nMat);

	for (int i = 0; i < nMat; ++i) {
		const int id = SurfHudMat(mats[i]);
		if (id < 0) continue;
		int tw = 0, th = 0;
		if (!SurfHudMatSize(id, &tw, &th) || tw <= 0 || th <= 0) continue;
		if (TeamHudLooksLikeSheet(tw, th)) {
			if (haveSp && TeamHudBlitSpriteFill(x, y, w, h, sp, id))
				return;
			continue;
		}
		float s1 = 1.f;
		float ar = (float)tw / (float)th;
		if (TeamHudIsItemKind(kind)) {
			s1 = TeamHudSafeUvWidth(kind, tw, th);
			if (s1 > 0.05f) ar = (s1 * (float)tw) / (float)th;
		}
		if (TeamHudBlitIconContain(x, y, w, h, id, 0.f, 0.f, s1, 1.f, ar))
			return;
	}

	if (haveSp && TeamHudBlitSpriteVanilla(x, y, w, h, sp))
		return;
	if (kind == TW_Melee) return;

	const wchar_t* lab = TeamHudWepLabel(kind);
	if (!lab || !lab[0] || !g_teamFontSm) return;
	SurfColor(20, 24, 32, (g_teamHudIconAlpha * 180) / 255);
	SurfFill(x, y, x + w, y + h);
	SurfTextAt(g_teamFontSm, x + 2, y + (h > 16 ? 4 : 1), RGB(230, 230, 220), lab);
}

void TeamHudDrawIconEx(int x, int y, int w, int h, int kind, const char* meleeStem, int pistolClipHint, bool vanillaOnly) {
	TeamHudSprite sp{};
	const bool haveSp = TeamHudSpriteFor(kind, meleeStem, pistolClipHint, &sp);

	if (vanillaOnly) {
		if (haveSp && TeamHudBlitSpriteVanilla(x, y, w, h, sp))
			return;
		if (kind == TW_Melee) {
			const int id = SurfHudMat("vgui/hud/icon_melee");
			int tw = 0, th = 0;
			if (id >= 0 && SurfHudMatSize(id, &tw, &th) && tw > 0 && th > 0)
				TeamHudBlitIconContain(x, y, w, h, id, 0.f, 0.f, 1.f, 1.f, (float)tw / (float)th);
			return;
		}
		const wchar_t* lab = TeamHudWepLabel(kind);
		if (!lab || !lab[0] || !g_teamFontSm) return;
		SurfColor(20, 24, 32, 180);
		SurfFill(x, y, x + w, y + h);
		SurfTextAt(g_teamFontSm, x + 2, y + (h > 16 ? 4 : 1), RGB(230, 230, 220), lab);
		return;
	}

	const char* mats[8]{};
	char meleeMat[80]{};
	int nMat = 0;
	if (kind == TW_Melee && meleeStem && meleeStem[0]) {
		snprintf(meleeMat, sizeof(meleeMat), "vgui/hud/icon_%s", meleeStem);
		mats[nMat++] = meleeMat;
	}
	nMat += TeamHudWepMatList(kind, mats + nMat, 8 - nMat);

	for (int i = 0; i < nMat; ++i) {
		const int id = SurfHudMat(mats[i]);
		if (id < 0) continue;
		int tw = 0, th = 0;
		if (!SurfHudMatSize(id, &tw, &th) || tw < 1 || th < 1)
			continue;

		if (TeamHudLooksLikeSheet(tw, th)) {
			if (haveSp && TeamHudBlitSpriteFill(x, y, w, h, sp, id))
				return;
			continue;
		}

		const float s1 = TeamHudSafeUvWidth(kind, tw, th);
		if (TeamHudBlitIconFill(x, y, w, h, id, 0.f, 0.f, s1, 1.f))
			return;
	}

	if (haveSp && TeamHudBlitSpriteVanilla(x, y, w, h, sp))
		return;
	if (kind == TW_Melee) return;

	const wchar_t* lab = TeamHudWepLabel(kind);
	if (!lab || !lab[0] || !g_teamFontSm) return;
	SurfColor(20, 24, 32, 180);
	SurfFill(x, y, x + w, y + h);
	SurfTextAt(g_teamFontSm, x + 2, y + (h > 16 ? 4 : 1), RGB(230, 230, 220), lab);
}

void TeamHudDrawIcon(int x, int y, int w, int h, int kind, const char* meleeStem) {
	TeamHudDrawIconEx(x, y, w, h, kind, meleeStem, -1, false);
}

void TeamHudResetSurvivorSetCache() {
	g_teamHudSetCached = 0;
	g_teamHudSetMap[0] = 0;
	g_teamHudSetLogged = false;
	g_teamHudNameVoted = false;
	g_modelNameCacheN = 0;
	TeamHudNameCacheClear();
}

bool TeamHudStrHasI(const char* hay, const char* needle) {
	if (!hay || !needle || !needle[0]) return false;
	for (const char* p = hay; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b) {
			char ca = *a, cb = *b;
			if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
			if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
			if (ca != cb) break;
			++a;
			++b;
		}
		if (!*b) return true;
	}
	return false;
}

int TeamHudOfficialSet(const char* map) {
	if (!map || !map[0]) return 0;
	const char* slash = strrchr(map, '/');
	if (!slash) slash = strrchr(map, '\\');
	const char* base = slash ? slash + 1 : map;
	if (TeamHudStrHasI(base, "l4d1")) return 1;
	if ((base[0] == 'c' || base[0] == 'C') && base[1] >= '1' && base[1] <= '9') {
		int camp = 0;
		int i = 1;
		while (base[i] >= '0' && base[i] <= '9') {
			camp = camp * 10 + (base[i] - '0');
			++i;
		}
		if (base[i] == 'm' || base[i] == 'M') {
			if (camp == 7 || camp == 8 || camp == 9 || camp == 10
				|| camp == 11 || camp == 12 || camp == 14)
				return 1;
			if (camp >= 1 && camp <= 13)
				return 2;
		}
	}
	if (TeamHudStrHasI(base, "l4d2")) return 2;
	return 0;
}

int TeamHudQuerySurvivorSet() {
	if (!g_elimLastMap[0])
		return g_teamHudSetCached;
	if (g_teamHudSetMap[0] && _stricmp(g_teamHudSetMap, g_elimLastMap) == 0)
		return g_teamHudSetCached;
	strncpy(g_teamHudSetMap, g_elimLastMap, 63);
	g_teamHudSetMap[63] = 0;
	g_teamHudSetCached = TeamHudOfficialSet(g_elimLastMap);
	return g_teamHudSetCached;
}

int TeamHudNameSetHint(const char* n) {
	if (!n || !n[0]) return 0;
	if (!_stricmp(n, "Bill") || !_stricmp(n, "Zoey")
		|| !_stricmp(n, "Francis") || !_stricmp(n, "Louis"))
		return 1;
	if (!_stricmp(n, "Nick") || !_stricmp(n, "Rochelle")
		|| !_stricmp(n, "Coach") || !_stricmp(n, "Ellis"))
		return 2;
	return 0;
}

int TeamHudFaceFromProp(int prop, bool l4d1Slots) {
	if (prop >= 4 && prop <= 7) return prop;
	if (prop < 0 || prop > 3) return -1;
	if (!l4d1Slots) return prop;
	// L4D1 set 0–3 is Bill/Zoey/Louis/Francis. L4D2 slots 4–7 are Bill/Zoey/Francis/Louis.
	static const int kL4d1ToSlot[4] = { 4, 5, 7, 6 };
	return kL4d1ToSlot[prop];
}


int TeamHudBindFace(int ch, bool incap) {
	int id = SurfHudMat(TeamHudFaceMat(ch, incap));
	if (id >= 0) return id;
	if (incap) return SurfHudMat(TeamHudFaceMat(ch, false));
	return -1;
}

int TeamHudBindSi(int cap) {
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

int CapHudColorSlot(int cap) {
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

const wchar_t* TeamHudCapLetter(int cap) {
	switch (cap) {
	case kTeamCapSmoker: return L"S";
	case kTeamCapHunter: return L"H";
	case kTeamCapJockey: return L"J";
	case kTeamCapCharger:
	case kTeamCapChargerPummel: return L"C";
	default: return L"!";
	}
}

void TeamHudDrawSiMark(int x, int y, int sz, int cap) {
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

void TeamHudDrawCornerTicks(int x, int y, int w, int h, COLORREF rgb, int a) {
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
		g_teamFont = SurfAcquireVguiFont(want, 700, flags);
		g_teamFontPx = want;
	}
	if (!g_teamFontSm || g_teamFontSmPx != smWant) {
		g_teamFontSm = SurfAcquireVguiFont(smWant, 600, flags);
		g_teamFontSmPx = smWant;
	}
	if (!g_teamFontLg || g_teamFontLgPx != lgWant) {
		g_teamFontLg = SurfAcquireVguiFont(lgWant, 800, flags);
		g_teamFontLgPx = lgWant;
	}
	const int dirWant = HudFontPx(g_dirHudFont);
	if (!g_dirFont || g_dirFontPx != dirWant) {
		HudClampFont(&g_dirHudFont);
		g_dirFont = SurfAcquireVguiFont(dirWant, 700, flags);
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

bool TeamHudLocalIsSpectating() {
	return g_dbgObsMode.load(std::memory_order_relaxed) > 0
		|| g_dbgLifeState.load(std::memory_order_relaxed) > 0
		|| g_dbgLocalTeam.load(std::memory_order_relaxed) == 1;
}

const char* TeamHudModelNameInner(int modelIndex, bool skipLoadGate, bool allowWhileSpectating) {
	// Out-of-range model indices (stale weapon / wrong ent) can fault inside engine GetModel.
	if (modelIndex <= 0 || modelIndex > 8192) return nullptr;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return nullptr;
	// Default path stays quiet while spectating; Tab/kill-feed inventory may opt in.
	if (!allowWhileSpectating && TeamHudLocalIsSpectating()) return nullptr;
	if (!skipLoadGate && !TeamHudFullReady(false)) return nullptr;
	for (int i = 0; i < g_modelNameCacheN; ++i) {
		if (g_modelNameCache[i].idx != modelIndex) continue;
		if (g_modelNameCache[i].name[0]) return g_modelNameCache[i].name;
		g_modelNameCache[i] = g_modelNameCache[--g_modelNameCacheN];
		break;
	}
	static void* s_mi = nullptr;
	static bool s_tried = false;
	if (!s_tried) {
		s_tried = true;
		s_mi = GetIface("engine.dll", "VModelInfoClient004");
		if (!s_mi) s_mi = GetIface("engine.dll", "VModelInfoClient003");
		Log("teamhud modelinfo=%p", s_mi);
	}
	if (!s_mi || !IfaceAlive(s_mi)) return nullptr;
	using GetModelFn = void*(__thiscall*)(void*, int);
	using GetNameFn = const char*(__thiscall*)(void*, const void*);
	const char* n = nullptr;
	for (int pass = 0; pass < 2 && !n; ++pass) {
		const int gm = (pass == 0) ? 1 : 0;
		const int gn = (pass == 0) ? 3 : 2;
		auto getModel = (GetModelFn)VGet(s_mi, gm);
		auto getName = (GetNameFn)VGet(s_mi, gn);
		if (!getModel || !getName || !IsExec((void*)getModel) || !IsExec((void*)getName))
			continue;
		__try {
			void* mdl = getModel(s_mi, modelIndex);
			if (!mdl || !PtrCommitted(mdl)) continue;
			const char* t = getName(s_mi, mdl);
			if (!t || !PtrCommitted(t) || !t[0]) continue;
			if (!strstr(t, ".mdl") && !strstr(t, ".MDL")) continue;
			n = t;
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			n = nullptr;
		}
	}
	if (n && g_modelNameCacheN < 32) {
		g_modelNameCache[g_modelNameCacheN].idx = modelIndex;
		strncpy(g_modelNameCache[g_modelNameCacheN].name, n, 79);
		g_modelNameCache[g_modelNameCacheN].name[79] = 0;
		++g_modelNameCacheN;
	}
	return n;
}

const char* TeamHudModelName(int modelIndex) {
	return TeamHudModelNameInner(modelIndex, false);
}

int TeamHudWepKindCorrected(int wepIdx, const char* cn) {
	int k = TeamHudWepKind(cn);
	if (k == TW_None && TeamHudIsHuntRifle(cn)) k = TW_Hunt;
	if ((k == TW_M16 || k == TW_None) && WeaponEntIsHuntRifle(wepIdx)) k = TW_Hunt;
	return k;
}

bool TeamHudMeleeStemFromModel(const char* model, char* out, int outN) {
	if (!model || !out || outN < 4) return false;
	const char* slash = strrchr(model, '/');
	if (!slash) slash = strrchr(model, '\\');
	const char* base = slash ? slash + 1 : model;
	if ((base[0] == 'w' || base[0] == 'W' || base[0] == 'v' || base[0] == 'V') && base[1] == '_')
		base += 2;
	int n = 0;
	for (; base[n] && n < outN - 1; ++n) {
		if (base[n] == '.') break;
		char c = base[n];
		if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
		out[n] = c;
	}
	out[n] = 0;
	if (n <= 0) return false;
	if (!_stricmp(out, "knife_t")) strncpy(out, "knife", outN - 1);
	else if (!_stricmp(out, "bat")) strncpy(out, "baseball_bat", outN - 1);
	else if (!_stricmp(out, "golf_club")) strncpy(out, "golfclub", outN - 1);
	else if (!_stricmp(out, "riot_shield")) strncpy(out, "riotshield", outN - 1);
	out[outN - 1] = 0;
	return true;
}

void TeamHudFillMeleeStem(int wepIdx, char* out, int outN, bool forDeathEvent) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	if (wepIdx <= 0 || wepIdx >= 2048 || g_offModelIndex < 0 || g_offModelIndex > 0x4000) return;
	void* wep = EntGet(wepIdx);
	if (!EntReadable(wep)) return;
	// Spectators often lack full weapon networkability; death events still need the model stem.
	if (!forDeathEvent && !EntNetworkable(wepIdx)) return;
	int* pm = (int*)((uint8_t*)wep + g_offModelIndex);
	if (!PtrCommitted(pm) || *pm <= 0 || *pm > 8192) return;
	// Inventory consumers (Tab board while spectating) need the stem; paint gates stay elsewhere.
	const char* model = forDeathEvent
		? TeamHudModelNameInner(*pm, true, true)
		: TeamHudModelNameInner(*pm, false, true);
	if (!model) return;
	TeamHudMeleeStemFromModel(model, out, outN);
}

void TeamHudReadGunAmmo(void* owner, int wepIdx, int kind, int* clip, int* ammo) {
	if (!owner || wepIdx <= 0 || wepIdx >= 2048 || !TeamHudIsGun(kind) || !clip) return;
	void* wep = EntGet(wepIdx);
	if (!EntReadable(wep) || !EntNetworkable(wepIdx)) return;
	if (g_offClip1 >= 0 && g_offClip1 <= 0x4000) {
		int* pc = (int*)((uint8_t*)wep + g_offClip1);
		if (PtrCommitted(pc) && *pc >= 0 && *pc <= 255)
			*clip = *pc;
	}
	if (!ammo) return;
	if (g_offAmmoType >= 0 && g_offAmmoType <= 0x4000 && g_offAmmo >= 0 && g_offAmmo <= 0x4000) {
		int* pt = (int*)((uint8_t*)wep + g_offAmmoType);
		if (PtrCommitted(pt)) {
			const int t = *pt;
			if (t >= 0 && t < 32) {
				int* pa = (int*)((uint8_t*)owner + g_offAmmo + t * 4);
				if (PtrCommitted(pa) && *pa >= 0 && *pa <= 999)
					*ammo = *pa;
			}
		}
	}
}

void TeamHudReadWeps(void* e, TeamHudSlot* s) {
	s->wep = TW_None;
	s->side = TW_None;
	s->clip = -1;
	s->ammo = -1;
	s->sideClip = -1;
	s->priWepIdx = 0;
	s->sideWepIdx = 0;
	s->nade = TW_None;
	s->nadeValid = false;
	s->kit = TW_None;
	s->pills = TW_None;
	s->melee[0] = 0;
	// Spectating still needs other players' loadouts for Tab; Team/Item HUD paint stays gated.
	if (!e || !EntReadable(e)) return;
	int pri = TW_None, side = TW_None;
	int priIdx = 0, sideIdx = 0;
	if (g_offMyWeapons >= 0 && g_offMyWeapons <= 0x4000) {
		bool inventoryValid = true;
		for (int i = 0; i < 16; ++i) {
			int* ph = (int*)((uint8_t*)e + g_offMyWeapons + i * 4);
			if (!PtrCommitted(ph)) {
				inventoryValid = false;
				break;
			}
			const int idx = EntIndexFromHandle(*ph);
			if (idx <= 0) continue;
			void* wep = EntGet(idx);
			if (!EntNetworkable(idx) || !EntReadable(wep)) {
				// A just-thrown weapon can retain a stale handle for one snapshot.
				// It is not evidence that the whole owner inventory is unreadable.
				continue;
			}
			const char* wcn = EntNetClassName(idx);
			if (!wcn || !wcn[0]) {
				// Other slots may be transiently non-networked while inventory state
				// remains usable. Do not suppress a confirmed throwable disappearance.
				continue;
			}
			int k = TeamHudWepKindCorrected(idx, wcn);
			if (k == TW_None) continue;
			if (TeamHudIsNade(k)) { s->nade = k; continue; }
			if (TeamHudIsKit(k)) { s->kit = k; continue; }
			if (TeamHudIsPills(k)) { s->pills = k; continue; }
			if (TeamHudIsSide(k)) {
				side = k;
				sideIdx = idx;
				if (k == TW_Melee)
					TeamHudFillMeleeStem(idx, s->melee, 24);
				continue;
			}
			if (TeamHudIsPrimary(k)) { pri = k; priIdx = idx; }
		}
		s->nadeValid = inventoryValid;
	}
	if (pri != TW_None)
		TeamHudReadGunAmmo(e, priIdx, pri, &s->clip, &s->ammo);
	else if (side != TW_None)
		TeamHudReadGunAmmo(e, sideIdx, side, &s->clip, &s->ammo);
	if (side != TW_None && TeamHudIsGun(side))
		TeamHudReadGunAmmo(e, sideIdx, side, &s->sideClip, nullptr);
	s->priWepIdx = priIdx;
	s->sideWepIdx = sideIdx;
	s->wep = pri;
	s->side = side;
}

bool TeamHudFullReady(bool menuPreview) {
	if (menuPreview) return true;
	return g_engine && EngInGame() && !EngDrawingLoading();
}

void TeamHudCopyGear(TeamHudSlot* dst, const TeamHudSlot& src) {
	if (!dst) return;
	dst->wep = src.wep;
	dst->side = src.side;
	dst->clip = src.clip;
	dst->ammo = src.ammo;
	dst->sideClip = src.sideClip;
	dst->priWepIdx = src.priWepIdx;
	dst->sideWepIdx = src.sideWepIdx;
	dst->nade = src.nade;
	dst->nadeValid = src.nadeValid;
	dst->kit = src.kit;
	dst->pills = src.pills;
	memcpy(dst->melee, src.melee, sizeof(dst->melee));
}

void TeamHudReadWepsCached(void* e, int entIdx, TeamHudSlot* s,
	DWORD maxAgeMs) {
	if (!s || !e || entIdx <= 0 || entIdx > 32) return;
	if (maxAgeMs < 16u) maxAgeMs = 16u;
	if (maxAgeMs > 1000u) maxAgeMs = 1000u;
	TeamHudGearCache& c = g_teamHudGearCache[entIdx];
	const DWORD now = GetTickCount();
	const DWORD remain = c.nextReadAt ? (c.nextReadAt - now) : 0u;
	if (c.pawn != e || !c.nextReadAt || (LONG)(now - c.nextReadAt) >= 0
		|| (LONG)remain > (LONG)maxAgeMs) {
		TeamHudSlot fresh{};
		TeamHudReadWeps(e, &fresh);
		const bool retryStem = (fresh.side == TW_Melee || fresh.wep == TW_Melee) && !fresh.melee[0];
		c.pawn = e;
		c.nextReadAt = now + (retryStem ? 50u : maxAgeMs);
		c.gear = fresh;
	}
	TeamHudCopyGear(s, c.gear);
}

void TeamHudResetRuntimeState() {
	g_teamHudGatherPaintAt = 0;
	TeamHudPlayerInfoCacheClear();
	memset(g_teamHudGearCache, 0, sizeof(g_teamHudGearCache));
	memset(g_teamHudIdleLinks, 0, sizeof(g_teamHudIdleLinks));
	memset(g_teamHudSlots, 0, sizeof(g_teamHudSlots));
	g_teamHudLocal = {};
}

int TeamHudPropFromName(const char* n) {
	if (!n || !n[0]) return -1;
	char buf[48]{};
	strncpy(buf, n, 47);
	for (char* p = buf; *p; ++p) {
		if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');
	}
	for (char* p = buf; *p; ++p) {
		if (*p == '(' || *p == '[') {
			*p = 0;
			break;
		}
	}
	struct Tok { const char* s; int prop; };
	static const Tok kMap[] = {
		{ "nick", 0 }, { "gambler", 0 },
		{ "rochelle", 1 }, { "producer", 1 },
		{ "coach", 2 },
		{ "ellis", 3 }, { "mechanic", 3 },
		{ "bill", 4 }, { "namvet", 4 },
		{ "zoey", 5 }, { "teengirl", 5 },
		{ "francis", 6 }, { "biker", 6 },
		{ "louis", 7 }, { "manager", 7 },
	};
	for (const Tok& t : kMap) {
		if (strstr(buf, t.s)) return t.prop;
	}
	if (strstr(n, "佐伊")) return 5;
	if (strstr(n, "路易斯")) return 7;
	if (strstr(n, "弗朗西斯")) return 6;
	if (strstr(n, "尼克")) return 0;
	if (strstr(n, "教练")) return 2;
	if (strstr(n, "埃利斯")) return 3;
	if (strstr(n, "比尔")) return 4;
	return -1;
}

int TeamHudPropFromModel(void* e) {
	if (!e || g_offModelIndex < 0 || g_offModelIndex > 0x4000) return -1;
	int* pm = (int*)((uint8_t*)e + g_offModelIndex);
	if (!PtrCommitted(pm)) return -1;
	const char* model = TeamHudModelName(*pm);
	if (!model || !model[0]) return -1;
	char buf[80]{};
	strncpy(buf, model, 79);
	for (char* p = buf; *p; ++p) {
		if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');
	}
	struct Tok { const char* s; int prop; };
	static const Tok kMap[] = {
		{ "survivor_gambler", 0 },
		{ "survivor_producer", 1 },
		{ "survivor_coach", 2 },
		{ "survivor_mechanic", 3 },
		{ "survivor_namvet", 4 },
		{ "survivor_teenangst", 5 },
		{ "survivor_biker", 6 },
		{ "survivor_manager", 7 },
	};
	for (const Tok& t : kMap) {
		if (strstr(buf, t.s)) return t.prop;
	}
	return -1;
}

int TeamHudResolveProp(int entIdx, void* e, int rawProp) {
	// Model first: both survivor generations may reuse raw values 0..3.
	const int fromModel = TeamHudPropFromModel(e);
	if (fromModel >= 0) return fromModel;
	if (rawProp >= 4 && rawProp <= 7) return rawProp;
	PlayerInfo pi{};
	const bool hasPi = EngPlayerInfo(entIdx, &pi) && pi.name[0];
	if (hasPi) {
		const int fromName = TeamHudPropFromName(pi.name);
		if (fromName >= 0) return fromName;
	}
	// 0..3 is generation-ambiguous; briefly keep the original name rather than
	// applying an L4D2 name to an L4D1 survivor while its model is unavailable.
	return -1;
}

int TeamHudResolveAvatarProp(void* e, int rawProp, const PlayerInfo* playerInfo) {
	// Return canonical portrait indices (Nick..Ellis=0..3, Bill/Zoey/Francis/Louis=4..7).
	// Explicit 4..7 character IDs take precedence over replacement models.
	if (rawProp >= 4 && rawProp <= 7) return rawProp;
	// A model-resolved index must NEVER be remapped using the campaign's cast.
	const int fromModel = TeamHudPropFromModel(e);
	if (fromModel >= 0) return fromModel;

	// Only exact default BOT names are identity evidence. Human nicknames and
	// customized BOT names must not select a portrait by substring matching.
	if (playerInfo && PlayerInfoIsBot(*playerInfo)
		&& TeamHudNameSetHint(playerInfo->name) != 0)
		return TeamHudPropFromName(playerInfo->name);

	// Only the unresolved raw 0..3 fallback is generation-dependent. Known
	// L4D1 BOT portraits in the same team must not disable this local fallback.
	return TeamHudFaceFromProp(rawProp, TeamHudQuerySurvivorSet() == 1);
}

bool TeamHudEntGhostObs(void* e) {
	if (!EntReadable(e)) return true;
	if (g_offObserverMode < 0 || g_offObserverMode > 0x4000) return false;
	int* po = (int*)((uint8_t*)e + g_offObserverMode);
	if (!PtrCommitted(po) || *po == 0) return false;
	if (g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000) {
		unsigned char* pi = (unsigned char*)e + g_offIsIncapacitated;
		if (PtrCommitted(pi) && *pi) return false;
	}
	if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
		unsigned char* pl = (unsigned char*)e + g_offLifeState;
		if (PtrCommitted(pl) && *pl == 0) return false;
	}
	if (g_offHealth >= 0 && g_offHealth <= 0x4000) {
		int* ph = (int*)((uint8_t*)e + g_offHealth);
		if (PtrCommitted(ph) && *ph > 0) return false;
	}
	return true;
}

int TeamHudEntPriority(void* e, int entIdx) {
	if (!EntReadable(e)) return -100000;
	int score = 0;
	if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
		unsigned char* pl = (unsigned char*)e + g_offLifeState;
		if (PtrCommitted(pl) && *pl == 0) score += 200;
	}
	if (g_offHealth >= 0 && g_offHealth <= 0x4000) {
		int* ph = (int*)((uint8_t*)e + g_offHealth);
		if (PtrCommitted(ph) && *ph > 0) score += 100;
	}
	if (g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000) {
		unsigned char* pi = (unsigned char*)e + g_offIsIncapacitated;
		if (PtrCommitted(pi) && *pi) score += 80;
	}
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000) {
		int* po = (int*)((uint8_t*)e + g_offObserverMode);
		if (PtrCommitted(po) && *po != 0) score -= 120;
	}
	score -= entIdx;
	return score;
}

int TeamHudDedupRecs(int nRec, int* idx, int* prop, void** ents, int* userids) {
	int out = 0;
	for (int i = 0; i < nRec; ++i) {
		int found = -1;
		for (int j = 0; j < out; ++j) {
			if (userids[i] > 0 && userids[i] == userids[j]) {
				found = j;
				break;
			}
		}
		if (found >= 0) {
			if (TeamHudEntPriority(ents[i], idx[i]) > TeamHudEntPriority(ents[found], idx[found])) {
				idx[found] = idx[i];
				prop[found] = prop[i];
				ents[found] = ents[i];
				userids[found] = userids[i];
			}
			continue;
		}
		if (out != i) {
			idx[out] = idx[i];
			prop[out] = prop[i];
			ents[out] = ents[i];
			userids[out] = userids[i];
		}
		++out;
	}
	return out;
}

bool TeamHudEntQualifies(int entIdx, void* e, int* outProp) {
	if (!e || !EntReadable(e) || entIdx <= 0 || entIdx > 32) return false;
	if (TeamHudEntGhostObs(e)) return false;
	PlayerInfo pi{};
	const bool havePi = EngPlayerInfo(entIdx, &pi);
	if (havePi) {
		g_teamHudPlayerInfoCache[entIdx] = pi;
		g_teamHudPlayerInfoValid[entIdx] = true;
	}
	const bool hasPi = havePi && pi.name[0];
	const char* cn = EntNetClassName(entIdx);
	const bool pawn = ClientUxIsPlayerPawnClass(cn);
	if (!hasPi && !pawn) return false;
	if (g_offTeam >= 0 && g_offTeam <= 0x4000) {
		int* pt = (int*)((uint8_t*)e + g_offTeam);
		if (!PtrCommitted(pt) || *pt != 2) return false;
	} else return false;
	if (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
		int* pz = (int*)((uint8_t*)e + g_offZombieClass);
		if (PtrCommitted(pz) && *pz >= 1 && *pz <= 8) return false;
	}
	int rawProp = -1;
	if (g_offSurvivorCharacter >= 0 && g_offSurvivorCharacter <= 0x4000) {
		int* pc = (int*)((uint8_t*)e + g_offSurvivorCharacter);
		if (PtrCommitted(pc)) rawProp = *pc;
	}
	const int prop = TeamHudResolveAvatarProp(e, rawProp, havePi ? &pi : nullptr);
	if (outProp) *outProp = prop;
	return true;
}

void TeamHudFillSlot(TeamHudSlot& s, void* e, int entIdx, int faceCh, bool isLocal, bool refreshName) {
	memset(&s, 0, sizeof(s));
	if (!e || !EntReadable(e) || entIdx <= 0 || entIdx >= 2048) return;
	s.present = true;
	s.ent = entIdx;
	s.sampledPawn = e;
	s.isLocal = isLocal;
	s.character = (faceCh >= 0 && faceCh < kTeamHudCharMax) ? faceCh : 0;
	s.hp = 0;
	s.maxHp = 100;
	s.tempHp = 0;
	s.dead = false;
	s.incap = false;
	s.hanging = false;
	s.third = false;
	s.cap = kTeamCapNone;
	s.revive = -1.f;
	s.actionProgress = -1.f;
	s.actionRemain = 0.f;
	s.userid = 0;
	s.capAtk = 0;
	s.capAtkUserId = 0;
	s.capAtkName[0] = 0;
	s.reviveBy = 0;
	s.reviveByUserId = 0;
	s.reviveByName[0] = 0;
	s.intensity = 0;
	// Health is required: without it (netvar not resolved yet, or the read failed) this is not a
	// valid sample. The default 0 must never be interpreted below as "dead".
	if (g_offHealth < 0 || g_offHealth > 0x4000 || !PtrCommitted((uint8_t*)e + g_offHealth)) {
		memset(&s, 0, sizeof(s));
		return;
	}
	s.hp = *(int*)((uint8_t*)e + g_offHealth);
	if (g_offMaxHealth >= 0 && g_offMaxHealth <= 0x4000) {
		int* pm = (int*)((uint8_t*)e + g_offMaxHealth);
		if (PtrCommitted(pm) && *pm > 0 && *pm <= 1000) s.maxHp = *pm;
	}
	if (g_offHealthBuffer >= 0 && g_offHealthBuffer <= 0x4000) {
		float* pb = (float*)((uint8_t*)e + g_offHealthBuffer);
		if (PtrCommitted(pb) && *pb > 0.f && *pb < 200.f) {
			float buf = *pb;
			float t0 = 0.f;
			if (g_offHealthBufferTime >= 0 && g_offHealthBufferTime <= 0x4000) {
				float* pt = (float*)((uint8_t*)e + g_offHealthBufferTime);
				if (PtrCommitted(pt)) t0 = *pt;
			}
			float rate = 0.27f;
			{
				static void* s_decayCv = nullptr;
				static DWORD s_decayAt = 0;
				const DWORD nowCv = GetTickCount();
				if (!s_decayCv || !s_decayAt || (nowCv - s_decayAt) > 5000u) {
					s_decayCv = CvarFind("pain_pills_decay_rate");
					s_decayAt = nowCv;
				}
				float f = rate;
				int n = 0;
				if (s_decayCv && CvarReadPair(s_decayCv, &n, &f) && f == f && f > 0.f && f < 10.f)
					rate = f;
			}
			const float now = EngClientCurTime();
			float live = buf;
			if (t0 > 0.f && now > t0)
				live = buf - (now - t0) * rate;
			if (live < 0.f) live = 0.f;
			s.tempHp = (int)(live + 0.5f);
		}
	}
	if (g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000) {
		unsigned char* pi = (unsigned char*)e + g_offIsIncapacitated;
		if (PtrCommitted(pi)) s.incap = (*pi != 0);
	}
	if (g_offHanging >= 0 && g_offHanging <= 0x4000) {
		unsigned char* phg = (unsigned char*)e + g_offHanging;
		if (PtrCommitted(phg)) s.hanging = (*phg != 0);
	}
	if (g_offThirdStrike >= 0 && g_offThirdStrike <= 0x4000) {
		unsigned char* pt = (unsigned char*)e + g_offThirdStrike;
		if (PtrCommitted(pt)) s.third = (*pt != 0);
	}
	{
		auto atkLive = [](int idx) -> bool {
			return idx > 0 && idx < 2048 && EntNetworkable(idx) && EntReadable(EntGet(idx));
		};
		int atk = TeamHudReadHandleIdx(e, g_offPummelAttacker);
		if (atkLive(atk))
			s.cap = kTeamCapChargerPummel;
		else {
			atk = TeamHudReadHandleIdx(e, g_offCarryAttacker);
			if (atkLive(atk))
				s.cap = kTeamCapCharger;
			else {
				atk = TeamHudReadHandleIdx(e, g_offPounceAttacker);
				if (atkLive(atk))
					s.cap = kTeamCapHunter;
				else {
					atk = TeamHudReadHandleIdx(e, g_offJockeyAttacker);
					if (atkLive(atk))
						s.cap = kTeamCapJockey;
					else {
						atk = TeamHudReadHandleIdx(e, g_offTongueOwner);
						if (atkLive(atk) || TeamHudReadBool(e, g_offHangingTongue))
							s.cap = kTeamCapSmoker;
						else
							atk = 0;
					}
				}
			}
		}
		s.capAtk = atkLive(atk) ? atk : 0;
	}
	{
		const float action = TeamHudReadProgressFrac(e);
		if (action >= 0.f) {
			float* ps = (float*)((uint8_t*)e + g_offProgStart);
			float* pd = (float*)((uint8_t*)e + g_offProgDur);
			if (PtrCommitted(ps) && PtrCommitted(pd) && *pd >= 0.2f && *pd <= 30.f
				&& EngLastTimeStamp() <= *ps + *pd + 0.12f) {
				s.actionProgress = action;
				s.actionRemain = *pd * (1.f - action);
			}
		}
	}
	{
		const int ownerIdx = TeamHudReadHandleIdx(e, g_offReviveOwner);
		if (ownerIdx > 0 && ownerIdx < 2048 && EntNetworkable(ownerIdx)) {
			s.reviveBy = ownerIdx;
			float rv = TeamHudReadProgressFrac(e);
			if (rv < 0.f) {
				void* ow = EntGet(ownerIdx);
				if (EntReadable(ow))
					rv = TeamHudReadProgressFrac(ow);
			}
			s.revive = (rv >= 0.f) ? rv : 2.f;
		}
	}
	if (g_offClientIntensity >= 0 && g_offClientIntensity <= 0x4000) {
		int* pi = (int*)((uint8_t*)e + g_offClientIntensity);
		if (PtrCommitted(pi)) {
			int v = *pi;
			if (v < 0) v = 0;
			if (v > 100) v = 100;
			s.intensity = v;
		}
	}
	if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
		unsigned char* pl = (unsigned char*)e + g_offLifeState;
		if (PtrCommitted(pl)) s.dead = (*pl != 0) && !s.incap;
	}
	if (s.hp <= 0 && !s.incap) s.dead = true;
	if (s.dead) {
		// m_healthBuffer can retain its last networked value after lifeState flips.
		// A dead card must never carry that stale temporary health into bar paint.
		s.hp = 0;
		s.tempHp = 0;
		s.cap = kTeamCapNone;
		s.capAtk = 0;
		s.capAtkUserId = 0;
		s.capAtkName[0] = 0;
		s.revive = -1.f;
		s.actionProgress = -1.f;
		s.actionRemain = 0.f;
		s.reviveBy = 0;
		s.reviveByUserId = 0;
		s.reviveByName[0] = 0;
		s.hanging = false;
		s.intensity = 0;
	}
	// During death/observer transitions weapon handles and model indices are the
	// least stable part of the pawn. Keep names/HP/status, but omit gear reads.
	// Weapon/model/ammo traversal is exclusive to the full left-side TeamHud.
	// Captured/revive/world HUDs share survivor snapshots but never display gear.
	if (!s.dead && !TeamHudLocalIsSpectating()
		&& HudWantsDraw(g_optTeamHud, 15)
		&& TeamHudFullReady(HudMenuPage(15)))
		TeamHudReadWepsCached(e, entIdx, &s);
	const PlayerInfo* cachedPi = TeamHudPlayerInfoCached(entIdx);
	TeamHudApplyName(s, entIdx);
	if (s.userid <= 0 && !cachedPi) {
		PlayerInfo pi{};
		if (EngPlayerInfo(entIdx, &pi) && pi.userid > 0)
			s.userid = pi.userid;
	}
	if (s.cap && s.capAtk > 0)
		TeamHudFillTag(s.capAtk, &s.capAtkUserId, s.capAtkName, 24);
	if (s.revive >= 0.f && s.reviveBy > 0)
		TeamHudFillTag(s.reviveBy, &s.reviveByUserId, s.reviveByName, 24);
}

void TeamHudGather() {
	if (IdleSwapHudQuietActive())
		return;
	if (g_hudPostMissionQuiet)
		return;
	if (!g_engine || !EngInGame() || EngDrawingLoading())
		return;
	const DWORD nowTick = GetTickCount();
	const bool entityHud = NativeWorldNamesWanted() || TeamWorldNamesWanted() || HudWantsDraw(g_optTeamHud, 15)
		|| (!g_worldHudRealism && HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud))
		|| (!g_worldHudRealism && HudWantsDraw(g_optWorldBlackWhite, kMenuPageWorldHud))
		|| g_optMateLastLife || g_optMateLowHp
		|| HudWantsDraw(g_optWorldActionProgress, kMenuPageWorldHud)
		|| HudWantsDraw(g_capHudSettings.enabled, 23) || HudWantsDraw(g_optReviveHud, 24)
		|| HudWantsDraw(g_optCustomDirectorHud, 17);
	const bool fastHud = entityHud;
	const bool preciseProgress = HudWantsDraw(g_optWorldActionProgress, kMenuPageWorldHud)
		|| HudWantsDraw(g_optReviveHud, 24);
	// HP/status does not need 20 Hz entity/weapon traversal. 10 Hz remains visually
	// responsive while halving the fixed player-slot and inventory read cost. Keep
	// interaction/revive progress at the old 20 Hz so its timing remains precise.
	const DWORD gatherGap = TeamHudLocalIsSpectating() ? 200u
		: (preciseProgress ? 50u : (fastHud ? 100u : 250u));
	if (g_teamHudGatherPaintAt && (nowTick - g_teamHudGatherPaintAt) < gatherGap)
		return;
	g_teamHudGatherPaintAt = nowTick;
	TeamHudPlayerInfoCacheClear();
	for (int i = 0; i < kTeamHudMax; ++i)
		g_teamHudSlots[i].present = false;
	g_teamHudLocal = {};
	if (!g_entlist) return;
	const int local = EngLocal();

	int recIdx[16]{};
	int recProp[16]{};
	void* recEnt[16]{};
	int recUid[16]{};
	int nRec = 0;
	for (int i = 1; i <= 32 && nRec < 16; ++i) {
		void* e = EntGet(i);
		int prop = -1;
		if (!TeamHudEntQualifies(i, e, &prop)) continue;
		recIdx[nRec] = i;
		recProp[nRec] = prop;
		recEnt[nRec] = e;
		recUid[nRec] = 0;
		const PlayerInfo* pi = TeamHudPlayerInfoCached(i);
		if (pi && pi->userid > 0)
			recUid[nRec] = pi->userid;
		++nRec;
	}
	for (int i = 1; i < nRec; ++i) {
		const int ti = recIdx[i];
		const int tp = recProp[i];
		void* te = recEnt[i];
		const int tu = recUid[i];
		int j = i;
		while (j > 0 && recIdx[j - 1] > ti) {
			recIdx[j] = recIdx[j - 1];
			recProp[j] = recProp[j - 1];
			recEnt[j] = recEnt[j - 1];
			recUid[j] = recUid[j - 1];
			--j;
		}
		recIdx[j] = ti;
		recProp[j] = tp;
		recEnt[j] = te;
		recUid[j] = tu;
	}
	nRec = TeamHudDedupRecs(nRec, recIdx, recProp, recEnt, recUid);

	const int set = TeamHudQuerySurvivorSet();
	// Retain the custom-map fallback using this gather's cached BOT information.
	// It applies only to unresolved raw indices, never to confirmed portraits.
	if (set == 0 && !g_teamHudNameVoted) {
		int n1 = 0, n2 = 0;
		for (int i = 0; i < nRec; ++i) {
			const PlayerInfo* pi = TeamHudPlayerInfoCached(recIdx[i]);
			if (!pi || !PlayerInfoIsBot(*pi)) continue;
			const int h = TeamHudNameSetHint(pi->name);
			if (h == 1) ++n1;
			else if (h == 2) ++n2;
		}
		if (n1 >= 2 && n2 == 0) {
			g_teamHudSetCached = 1;
			g_teamHudNameVoted = true;
		} else if (n2 >= 2 && n1 == 0) {
			g_teamHudSetCached = 2;
			g_teamHudNameVoted = true;
		}
	}
	if (!g_teamHudSetLogged) {
		g_teamHudSetLogged = true;
		Log("teamhud set=%d portraits=canonical n=%d map=%s", g_teamHudSetCached, nRec,
			g_teamHudSetMap[0] ? g_teamHudSetMap : "?");
	}

	int teammateSlot = 0;
	for (int r = 0; r < nRec; ++r) {
		const int i = recIdx[r];
		void* e = recEnt[r];
		int faceCh = recProp[r];
		if (set == 0 && g_teamHudSetCached == 1) {
			// Re-evaluate on the gather that learned an unknown map's cast, so
			// the local portrait does not spend a refresh interval on the wrong set.
			int rawProp = -1;
			if (g_offSurvivorCharacter >= 0 && g_offSurvivorCharacter <= 0x4000) {
				const int* pc = (const int*)((uint8_t*)e + g_offSurvivorCharacter);
				if (PtrCommitted(pc)) rawProp = *pc;
			}
			faceCh = TeamHudResolveAvatarProp(e, rawProp, TeamHudPlayerInfoCached(i));
		}
		if (faceCh < 0) faceCh = 0;
		const bool isLocal = (i == local);
		if (isLocal) {
			TeamHudFillSlot(g_teamHudLocal, e, i, faceCh, true, false);
			continue;
		}
		if (teammateSlot >= kTeamHudMax)
			continue;
		TeamHudFillSlot(g_teamHudSlots[teammateSlot], e, i, faceCh, false, false);
		++teammateSlot;
	}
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

void TeamHudStrokeChamfer(int x, int y, int w, int h, int cut) {
	if (cut < 2) {
		SurfOutline(x, y, x + w, y + h);
		return;
	}
	SurfLine(x, y, x + w - cut, y);
	SurfLine(x + w - cut, y, x + w - 1, y + cut);
	SurfLine(x + w - 1, y + cut, x + w - 1, y + h - 1);
	SurfLine(x + w - 1, y + h - 1, x + cut, y + h - 1);
	SurfLine(x + cut, y + h - 1, x, y + h - 1 - cut);
	SurfLine(x, y + h - 1 - cut, x, y);
}

COLORREF TeamHudHpCol(const TeamHudSlot& s) {
	if (s.dead) return RGB(90, 90, 96);
	if (s.incap) return RGB(255, 150, 70);
	if (s.hp <= 24) return RGB(255, 72, 72);
	if (s.hp <= 39) return RGB(255, 186, 64);
	return RGB(80, 220, 120);
}

void TeamWorldHudPaint() {
	const bool preview = HudMenuPage(kMenuPageWorldHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	const bool names = TeamWorldNamesWanted();
	const bool health = HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud);
	if ((!names && !health) || g_worldHudRealism) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || g_hudPostMissionQuiet) return;
	if (!MenuEnsureSurf()) return;
	if (g_offOrigin < 0 || g_offOrigin > 0x4000 || g_offTeam < 0 || g_offTeam > 0x4000) return;
	if (health && !g_teamWorldFont)
		g_teamWorldFont = SurfAcquireVguiFont(14, 700, kFontFlagAntiAlias | kFontFlagDropShadow);
	if (health && !g_teamWorldFont) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 80 || sh < 80) return;
	const int local = EngLocal();
	struct NameLayout { wchar_t source[24]; wchar_t text[24]; unsigned long font; int limit, width; };
	static NameLayout nameCache[kTeamHudMax]{};
	struct NameRect { int left, top, right, bottom; };
	NameRect placed[kTeamHudMax]{};
	int placedCount = 0;
	unsigned long nameFont=0;
	if (names) {
		nameFont = SurfAcquireWorldNamesFont(g_teamWorldNamesSize);
		g_teamWorldNamesFont = nameFont;
		g_teamWorldNamesFontPx = nameFont ? g_teamWorldNamesSize : 0;
	}
	const int nameHeight=nameFont?SurfCachedFontTall(nameFont)+2:16;
	const int nameLimit = sw / 4 < 180 ? sw / 4 : 180;
	// An old sample must not reappear after disabling/re-enabling or a stalled gather.
	const bool freshNames = names && nameFont && g_teamHudGatherPaintAt
		&& GetTickCount() - g_teamHudGatherPaintAt <= 300u;

	// Reuse TeamHudGather's bounded survivor cache (up to kTeamHudMax remote slots)
	// and never searches the entity table.
	for (int i = 0; i < kTeamHudMax; ++i) {
		const TeamHudSlot& s = g_teamHudSlots[i];
		if (!s.present || s.isLocal || s.dead || s.ent <= 0 || s.ent > 64 || s.ent == local) continue;
		if (!EntNetworkable(s.ent)) continue;
		void* e = EntGet(s.ent);
		if (!e) continue;
		size_t need = (size_t)g_offOrigin + sizeof(float) * 3;
		const size_t teamNeed = (size_t)g_offTeam + sizeof(int);
		if (teamNeed > need) need = teamNeed;
		if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
			const size_t viewNeed = (size_t)g_offViewOffset + sizeof(float) * 3;
			if (viewNeed > need) need = viewNeed;
		}
		if (!skmem::SpanProbe(e, need)) continue;
		int teamValue = 0;
		if (!EntRead(e, g_offTeam, &teamValue) || teamValue != 2) continue;

		const float* o = (const float*)((const uint8_t*)e + g_offOrigin);
		float world[3] = { o[0], o[1], o[2] };
		if (!(world[0] == world[0]) || !(world[1] == world[1]) || !(world[2] == world[2])) continue;
		float lift = s.incap ? 42.f : 70.f;
		if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
			const float* vo = (const float*)((const uint8_t*)e + g_offViewOffset);
			if (vo[2] > 16.f && vo[2] < 120.f)
				lift = vo[2] + 9.f;
		}
		world[2] += lift;

		float sx = 0.f, sy = 0.f;
		if (!LocalPlayWorldToScreen(world, &sx, &sy, sw, sh)) continue;

		// Screen-space labels deliberately do not Trace or apply view-cone/distance fades.
		if (freshNames && e == s.sampledPawn && s.name[0]
			&& sx >= 0.f && sy >= 0.f && sx < sw && sy < sh) {
			NameLayout& c = nameCache[i];
			if (c.font != nameFont || c.limit != nameLimit || wcscmp(c.source, s.name)) {
				wcscpy_s(c.source, s.name);
				wcscpy_s(c.text, s.name);
				for (int n = 0; c.text[n]; ++n)
					if (c.text[n] < 32) c.text[n] = L' ';
				c.font = nameFont;
				c.limit = nameLimit;
				c.width = SurfTextWFont(c.font, c.text);
				int n = (int)wcslen(c.text);
				while (c.width > nameLimit && n > 1) {
					--n;
					// Do not leave half of a UTF-16 surrogate pair before the ellipsis.
					if (n > 0 && c.text[n - 1] >= 0xD800 && c.text[n - 1] <= 0xDBFF) --n;
					c.text[n] = L'…'; c.text[n + 1] = 0;
					c.width = SurfTextWFont(c.font, c.text);
				}
			}
			int x = (int)sx - c.width / 2;
			if (x < 2) x = 2;
			if (x + c.width > sw - 2) x = sw - 2 - c.width;
			int y = (int)sy - (health ? 38 + nameHeight : 12 + nameHeight);
			if (y < 2) y = 2;
			const int anchorY = y;
			// At most eight deterministic upward moves; no unbounded layout search.
			for (int attempt = 0; attempt < kTeamHudMax; ++attempt) {
				bool overlap = false;
				for (int r = 0; r < placedCount; ++r) {
					const NameRect& p = placed[r];
					if (x < p.right + 3 && x + c.width + 3 > p.left
						&& y < p.bottom + 2 && y + nameHeight + 2 > p.top) {
						y = p.top - nameHeight - 3;
						overlap = true; break;
					}
				}
				if (!overlap) break;
			}
			// At the top edge, retain the label rather than discard a teammate.
			if (y < 2) y = anchorY;
			if (y + nameHeight < sh) {
				placed[placedCount++] = {x, y, x + c.width, y + nameHeight};
				SurfTextAt(c.font, x - 1, y, RGB(12, 18, 24), c.text);
				SurfTextAt(c.font, x + 1, y, RGB(12, 18, 24), c.text);
				SurfTextAt(c.font, x, y, (COLORREF)g_teamWorldNamesColor, c.text);
			}
		}
		if (!health) continue;

		const int capHp = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
		int solidHp = s.hp;
		if (solidHp < 0) solidHp = 0;
		if (solidHp > capHp) solidHp = capHp;
		int shownHp = solidHp + (s.incap ? 0 : s.tempHp);
		if (shownHp < 0) shownHp = 0;
		if (shownHp > capHp) shownHp = capHp;

		const int barW = 42;
		const int barH = 5;
		const int x0 = (int)(sx + 0.5f) - 39;
		const int y0 = (int)(sy + 0.5f) - 34;
		if (x0 < -50 || y0 < -30 || x0 > sw + 20 || y0 > sh + 20) continue;
		const int markX = x0 + 3;
		const int barX = x0 + 11;
		const int barY = y0 + 6;
		const COLORREF hc = (s.hanging && !s.incap) ? RGB(255, 176, 66) : TeamHudHpCol(s);
		const int solidW = capHp > 0 ? (barW * solidHp + capHp / 2) / capHp : 0;
		const int totalW = capHp > 0 ? (barW * shownHp + capHp / 2) / capHp : 0;

		// Small asymmetric survivor marker: no enclosing panel, so clustered teammates
		// occupy only a thin strip above their heads.
		SurfColor(0, 0, 0, 145);
		SurfFill(markX - 3, y0 + 4, markX + 4, y0 + 9);
		SurfFill(markX - 1, y0 + 2, markX + 2, y0 + 11);
		SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 240);
		SurfFill(markX - 2, y0 + 5, markX + 3, y0 + 8);
		SurfFill(markX, y0 + 3, markX + 2, y0 + 10);

		SurfColor(0, 0, 0, 155);
		SurfFill(barX - 1, barY - 1, barX + barW + 1, barY + barH + 1);
		SurfColor(24, 31, 28, 205);
		SurfFill(barX, barY, barX + barW, barY + barH);
		if (totalW > solidW) {
			SurfColor(238, 190, 74, 225);
			SurfFill(barX + solidW, barY, barX + totalW, barY + barH);
		}
		if (solidW > 0) {
			SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 238);
			SurfFill(barX, barY, barX + solidW, barY + barH);
		}
		SurfColor(255, 255, 255, 55);
		SurfFill(barX, barY, barX + barW - 3, barY + 1);
		SurfColor(0, 0, 0, 205);
		SurfFill(barX + barW - 3, barY + barH - 1, barX + barW, barY + barH);

		wchar_t hpText[12]{};
		swprintf_s(hpText, 12, L"%d", shownHp);
		const COLORREF tc = s.incap ? RGB(255, 198, 118) : RGB(228, 244, 232);
		SurfTextAt(g_teamWorldFont, barX + barW + 5, y0 - 1, tc, hpText);
	}
}


void TeamHudPaintFaceAt(const TeamHudSlot& s, int layoutSlot, int fx, int fy, int face, bool empty) {
	(void)layoutSlot;
	const int faceCh = empty ? 0 : ((s.character >= 0 && s.character < 8) ? s.character : 0);
	const int idFace = TeamHudBindFace(faceCh, s.incap && !empty);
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
		if (g_teamFontSm)
			SurfTextAt(g_teamFontSm, fx + 4, fy + face / 2 - 8, RGB(200, 200, 200), TeamHudCharName(faceCh));
	}
	if (!empty && s.third && !s.dead) {
		SurfColor(12, 14, 18, 70);
		SurfFill(fx, fy, fx + face, fy + face);
		TeamHudDrawCornerTicks(fx, fy, face, face, RGB(236, 238, 246), 230);
		if (g_teamFontSm) {
			const int bw = TeamHudPx(22);
			const int bh = g_teamFontSmPx > 0 ? g_teamFontSmPx + 2 : 16;
			SurfColor(18, 18, 22, 210);
			SurfFill(fx + 2, fy + 2, fx + 2 + bw, fy + 2 + bh);
			SurfColor(236, 238, 246, 230);
			SurfOutline(fx + 2, fy + 2, fx + 2 + bw, fy + 2 + bh);
			SurfTextAt(g_teamFontSm, fx + 5, fy + 3, RGB(236, 238, 246), UiText(UiId::Text_52abf014, L"危"));
		}
	}
	if (!empty && s.cap && !s.dead) {
		const COLORREF cc = TeamHudCapColor(s.cap);
		SurfColor(GetRValue(cc), GetGValue(cc), GetBValue(cc), 42);
		SurfFill(fx, fy, fx + face, fy + TeamHudPx(4));
		SurfFill(fx, fy + face - TeamHudPx(4), fx + face, fy + face);
		const int mark = TeamHudPx(26);
		TeamHudDrawSiMark(fx + face - mark + 2, fy + face - mark + 2, mark, s.cap);
	}
}

void TeamHudPaintSolidBar(int barX, int barY, int barW, int barH, int hp, int capHp, int tempHp, bool incap, COLORREF hc, int look) {
	if (barW < 4 || barH < 1) return;
	int fill = hp * barW / capHp;
	if (fill > barW) fill = barW;
	if (look == 2)
		SurfColor(255, 255, 255, 16);
	else
		SurfColor(255, 255, 255, 28);
	SurfFill(barX, barY, barX + barW, barY + barH);
	if (look == 1) {
		SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 50);
		SurfOutline(barX, barY, barX + barW, barY + barH);
	}
	SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 230);
	if (fill > 0)
		SurfFill(barX, barY, barX + fill, barY + barH);
	if (look == 1 && fill > 0) {
		SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 80);
		SurfFill(barX, barY - 1, barX + fill, barY);
	}
	if (!incap && tempHp > 0) {
		int tw = tempHp * barW / capHp;
		if (tw > barW - fill) tw = barW - fill;
		if (tw > 0) {
			SurfColor(255, 220, 90, 180);
			SurfFill(barX + fill, barY, barX + fill + tw, barY + barH);
		}
	}
}

void TeamHudPaintPipsVert(int x, int y, int pw, int ph, int n, int hp, int tempHp, int capHp, COLORREF hc) {
	if (n > 10) n = 10;
	if (n < 4) n = 4;
	if (pw < 4 || ph < 8) return;
	if (hp < 0) hp = 0;
	if (tempHp < 0) tempHp = 0;
	if (capHp < 1) capHp = 1;
	const int gap = TeamHudPx(2);
	int cell = (ph - (n - 1) * gap) / n;
	if (cell < 3) cell = 3;
	int solidN = (hp * n + capHp / 2) / capHp;
	if (solidN > n) solidN = n;
	int totalN = ((hp + tempHp) * n + capHp / 2) / capHp;
	if (totalN > n) totalN = n;
	if (totalN < solidN) totalN = solidN;
	for (int i = 0; i < n; ++i) {
		const int cy = y + i * (cell + gap);
		int ch = cell;
		if (cy + ch > y + ph) ch = y + ph - cy;
		if (ch < 1) break;
		SurfColor(255, 255, 255, 22);
		SurfFill(x, cy, x + pw, cy + ch);
		const int rank = n - 1 - i; // bottom = 0
		if (rank < solidN) {
			SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 235);
			SurfFill(x, cy, x + pw, cy + ch);
		} else if (rank < totalN) {
			SurfColor(255, 220, 90, 200);
			SurfFill(x, cy, x + pw, cy + ch);
		}
	}
}

void TeamHudPaintRevive(int barX, int hpY, int barW, float revive) {
	if (revive < 0.f) return;
	float frac = revive;
	if (frac > 1.f) {
		const DWORD t = GetTickCount() % 1100;
		frac = t / 1100.f;
	}
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	const int rvH = TeamHudPx(3);
	const int rvY = hpY - rvH - 1;
	if (barW < 8) return;
	SurfColor(255, 232, 140, 36);
	SurfFill(barX, rvY, barX + barW, rvY + rvH);
	const int rw = (int)(barW * frac + 0.5f);
	if (rw > 0) {
		SurfColor(255, 214, 72, 240);
		SurfFill(barX, rvY, barX + rw, rvY + rvH);
		SurfColor(255, 250, 210, 200);
		SurfFill(barX + rw - 2, rvY, barX + rw, rvY + rvH);
	}
	if (g_teamFontSm) {
		const wchar_t* lab = UiText(UiId::Text_e8f5f3ea, L"救援");
		const int lw = SurfTextWFont(g_teamFontSm, lab);
		SurfTextAt(g_teamFontSm, barX + barW - lw, hpY, RGB(255, 220, 120), lab);
	}
}

void TeamHudPaintGear(const TeamHudSlot& s, int wx, int wy,
	int wepW, int wepH, int item, int rightEdge) {
	if (s.dead || TeamHudLocalIsSpectating()) return;
	// Pack left→right (pri / ammo / sec / items). Wide weapon cells keep native icon AR.
	int priKind = TeamHudIsPrimary(s.wep) ? s.wep : TW_None;
	int secKind = TeamHudIsSide(s.side) ? s.side : TW_None;
	if (!priKind && secKind) {
		priKind = secKind;
		secKind = TW_None;
	}
	if (TeamHudIsNade(priKind) || TeamHudIsKit(priKind) || TeamHudIsPills(priKind))
		priKind = TW_None;
	if (TeamHudIsNade(secKind) || TeamHudIsKit(secKind) || TeamHudIsPills(secKind))
		secKind = TW_None;

	const int gap = TeamHudPx(5);
	int x = wx;

	if (priKind && x + wepW <= rightEdge) {
		if (priKind == TW_Melee)
			TeamHudDrawWepIconLetterbox(x, wy, wepW, wepH, priKind, s.melee);
		else if (TeamHudIsPrimary(priKind))
			TeamHudDrawPrimaryIcon(x, wy, wepW, wepH, priKind);
		else {
			const int clipHint = priKind == TW_Pistol ? (WeaponEntHasDualPistols(s.priWepIdx) ? 30 : 15) : -1;
			TeamHudDrawIconEx(x, wy, wepW, wepH, priKind, nullptr, clipHint, false);
		}
		x += wepW + gap;
		wchar_t ammoBuf[24]{};
		if (TeamHudIsGun(priKind) && s.clip >= 0) {
			if (s.ammo >= 0)
				swprintf_s(ammoBuf, 24, L"%d/%d", s.clip, s.ammo);
			else
				swprintf_s(ammoBuf, 24, L"%d", s.clip);
		}
		if (ammoBuf[0]) {
			unsigned long ammoFont = g_teamFontSm ? g_teamFontSm : g_teamFont;
			const int ammoH = g_teamFontSmPx > 0 ? g_teamFontSmPx : 14;
			const int aw = SurfTextWFont(ammoFont, ammoBuf);
			if (x + aw <= rightEdge) {
				SurfTextAt(ammoFont, x, wy + (wepH - ammoH) / 2, RGB(220, 226, 232), ammoBuf);
				x += aw + gap;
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
				const int clipHint = secKind == TW_Pistol ? (WeaponEntHasDualPistols(s.sideWepIdx) ? 30 : 15) : -1;
				TeamHudDrawIconEx(x, wy + (wepH - sh) / 2, sw, sh, secKind, nullptr, clipHint, false);
			}
			x += sw + gap;
		}
	}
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

void TeamHudPaintCard(const TeamHudSlot& s, int layoutSlot, int x, int y, int w, int h, bool preview, bool selfPanel) {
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
		const DWORD t = GetTickCount() % 900;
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
		stripY = y + TeamHudPx(8);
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
		cut = TeamHudPx(14);
		break;
	default:
		headerH = TeamHudPx(28);
		break;
	}
	if (face > h - TeamHudPx(6)) face = h - TeamHudPx(6);
	if (face < 16) face = 16;

	if (st == 2) {
		if (preview) {
			SurfColor(ar, ag, ab, 90);
			SurfOutline(x, y, x + w, y + h);
		}
	} else if (st == 6) {
		SurfColor(6, 14, 20, empty ? 50 : 120);
		TeamHudFillChamfer(x, y, w, h, cut);
		SurfColor(ar, ag, ab, empty ? 70 : 210);
		TeamHudStrokeChamfer(x, y, w, h, cut);
		TeamHudDrawCornerTicks(x, y, w, h, accent, empty ? 80 : 200);
	} else if (st == 5) {
		SurfColor(10, 8, 6, empty ? 40 : 86);
		SurfFill(x + colW, y, x + w, y + h);
		SurfColor(ar, ag, ab, empty ? 70 : stripeA);
		SurfFill(x, y, x + colW, y + h);
		SurfColor(0, 0, 0, 50);
		SurfFill(x, y, x + colW, y + TeamHudPx(3));
		SurfFill(x, y + h - TeamHudPx(3), x + colW, y + h);
	} else if (st == 1) {
		SurfColor(36, 32, 40, empty ? 40 : 150);
		SurfFill(x, stripY, x + w, y + h);
		SurfColor(ar, ag, ab, empty ? 80 : 220);
		SurfFill(x, stripY, x + TeamHudPx(4), y + h);
		SurfColor(255, 255, 255, 28);
		SurfFill(x + TeamHudPx(4), stripY, x + w, stripY + 1);
	} else if (st == 3) {
		SurfColor(8, 12, 10, empty ? 55 : 115);
		SurfFill(x, y, x + w, y + h);
		SurfColor(ar, ag, ab, empty ? 80 : stripeA);
		SurfFill(x, y, x + TeamHudPx(6), y + h);
		SurfColor(ar, ag, ab, 40);
		SurfOutline(x, y, x + w, y + h);
	} else if (st == 4) {
		SurfColor(8, 14, 28, empty ? 50 : 108);
		SurfFill(x, y, x + w, y + h);
		SurfColor(ar, ag, ab, empty ? 90 : 230);
		SurfFill(x, y, x + w, y + TeamHudPx(4));
		SurfColor(ar, ag, ab, stripeA);
		SurfFill(x, y, x + TeamHudPx(5), y + h);
	} else {
		SurfColor(0, 0, 0, empty ? 48 : 78);
		SurfFill(x, y, x + w, y + h);
		SurfColor(12, 16, 22, empty ? 70 : 98);
		SurfFill(x + 1, y + 1, x + w - 1, y + h - 1);
		SurfColor(ar, ag, ab, stripeA);
		SurfFill(x, y, x + TeamHudPx(5), y + h);
		if (headerH > 0) {
			SurfColor(ar, ag, ab, empty ? 18 : 36);
			SurfFill(x + TeamHudPx(5), y, x + w, y + headerH);
			SurfColor(255, 255, 255, 28);
			SurfFill(x + TeamHudPx(5), y, x + w, y + 1);
			SurfColor(ar, ag, ab, 50);
			SurfFill(x + TeamHudPx(5), y + headerH, x + w, y + headerH + 1);
		}
	}
	if (preview && st != 2 && st != 6) {
		SurfColor(ar, ag, ab, 200);
		SurfOutline(x, y, x + w, y + h);
	} else if (empty && !preview && g_menuVisible && !g_menuParked && HudMenuPage(15)) {
		SurfColor(ar, ag, ab, 110);
		SurfOutline(x, y, x + w, y + h);
	}

	int fx = x + pad;
	if (st == 5) fx = x + (colW - face) / 2;
	else if (st == 1) fx = x + TeamHudPx(8);
	else if (st == 0) fx = x + pad + TeamHudPx(5);
	else if (st == 3 || st == 4) fx = x + pad + TeamHudPx(5);
	int fy = y + (h - face) / 2;
	if (st == 1) fy = y;
	if (st == 5) fy = y + (h - face) / 2;
	TeamHudPaintFaceAt(s, layoutSlot, fx, fy, face, empty);

	if (st == 3) {
		pipX = fx + face + TeamHudPx(6);
	}

	if (!g_teamFont) return;
	const int fontH = g_teamFontPx > 0 ? g_teamFontPx : TeamHudFontPx();
	int tx = fx + face + TeamHudPx(10);
	if (st == 3) tx = pipX + pipW + TeamHudPx(8);
	if (st == 5) tx = x + colW + TeamHudPx(10);

	int nameY = y + TeamHudPx(6);
	int hpY = nameY + fontH + TeamHudPx(2);
	int barX = tx;
	int barY = y + h - TeamHudPx(14);
	int wepY = y + h - wepH - TeamHudPx(8);
	int itemY = wepY;
	if (st == 0) {
		nameY = y + (headerH > fontH ? (headerH - fontH) / 2 : TeamHudPx(4));
		hpY = nameY;
		barY = y + headerH + TeamHudPx(8);
		wepY = y + h - wepH - TeamHudPx(8);
		itemY = wepY;
	} else if (st == 1) {
		nameY = stripY + TeamHudPx(2);
		hpY = nameY;
		barY = y + h - barH - TeamHudPx(4);
		wepY = barY - wepH - TeamHudPx(1);
		if (wepY < nameY + fontH) wepY = nameY + fontH;
		itemY = nameY;
	} else if (st == 2) {
		nameY = y + TeamHudPx(2);
		hpY = nameY;
		barY = y + fontH + TeamHudPx(4);
		wepY = barY + barH + TeamHudPx(3);
		itemY = wepY;
	} else if (st == 3) {
		nameY = y + TeamHudPx(8);
		hpY = nameY + fontH + TeamHudPx(2);
		barX = tx;
		barY = hpY;
		wepY = y + h - wepH - TeamHudPx(8);
		itemY = wepY;
	} else if (st == 4) {
		nameY = y + TeamHudPx(8);
		hpY = fy + (face - (g_teamFontLgPx > 0 ? g_teamFontLgPx : fontH)) / 2;
		if (hpY < nameY + fontH) hpY = nameY + fontH + TeamHudPx(2);
		barY = y + h - barH - TeamHudPx(10);
		wepY = barY - wepH - TeamHudPx(4);
		itemY = wepY;
	} else if (st == 5) {
		nameY = y + TeamHudPx(8);
		hpY = nameY;
		barY = nameY + fontH + TeamHudPx(6);
		wepY = y + h - wepH - TeamHudPx(8);
		itemY = wepY;
	} else if (st == 6) {
		nameY = y + TeamHudPx(8);
		hpY = nameY;
		barY = nameY + fontH + TeamHudPx(4);
		wepY = y + h - wepH - TeamHudPx(10);
		itemY = wepY;
	}

	int barW = (x + w) - barX - TeamHudPx(10);
	if (st == 4) barW = w / 2;
	if (barW < 8) barW = 8;

	const int faceCh = empty ? 0 : ((s.character >= 0 && s.character < 8) ? s.character : 0);
	if (empty) {
		const wchar_t* slotLab = selfPanel ? UiText(UiId::Text_659f4d33, L"自己") : TeamHudPlayerSlotLabel(layoutSlot);
		SurfTextAt(g_teamFont, tx, nameY, RGB(140, 148, 160), slotLab);
		if (g_teamFontSm) {
			int subY = hpY;
			if (hpY <= nameY + 1)
				subY = nameY + fontH + TeamHudPx(2);
			SurfTextAt(g_teamFontSm, tx, subY, RGB(110, 118, 128), UiText(UiId::Text_f6c72650, L"不在局内"));
		}
		if (st == 3 && pipN > 0)
			TeamHudPaintPipsVert(pipX, fy, pipW, face, pipN, 0, 0, 100, RGB(70, 70, 74));
		return;
	}

	COLORREF nameCol = RGB(236, 240, 244);
	if (selfPanel && !s.dead)
		nameCol = RGB(255, 236, 160);
	else if (st == 5 && !s.dead)
		nameCol = TeamHudCharColor(s.character);
	SurfTextAt(g_teamFont, tx, nameY, nameCol, s.name);

	const wchar_t* stLab = nullptr;
	COLORREF stc = RGB(200, 200, 200);
	if (s.dead) { stLab = UiText(UiId::Text_34b1486b, L"死亡"); stc = RGB(180, 180, 186); }
	else if (s.cap) { stLab = UiText(UiId::Text_2a093420, L"被控"); stc = TeamHudCapColor(s.cap); }
	else if (s.hanging) { stLab = UiText(UiId::Text_9bb4cb32, L"挂边"); stc = RGB(255, 170, 80); }
	else if (s.incap) { stLab = UiText(UiId::Text_a51f774c, L"倒地"); stc = RGB(255, 140, 64); }
	else if (s.third) { stLab = UiText(UiId::Text_52abf014, L"危"); stc = RGB(226, 228, 236); }
	if (stLab && g_teamFontSm) {
		const int tw = SurfTextWFont(g_teamFontSm, stLab);
		SurfTextAt(g_teamFontSm, x + w - TeamHudPx(10) - tw, nameY, stc, stLab);
	}

	int capHp = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
	if (capHp < 1) capHp = 1;
	int hp = s.hp;
	if (hp < 0) hp = 0;
	if (hp > capHp) hp = capHp;
	COLORREF hc = TeamHudHpCol(s);
	if (st == 5 && !s.dead && !s.incap && hp > 39)
		hc = accent;

	if (st == 3 && pipN > 0)
		TeamHudPaintPipsVert(pipX, fy, pipW, face, pipN, hp, s.incap ? 0 : s.tempHp, capHp, hc);
	else if (barH > 0)
		TeamHudPaintSolidBar(barX, barY, barW, barH, hp, capHp, s.tempHp, s.incap, hc, st == 1 ? 1 : (st == 2 ? 2 : 0));

	if (!s.dead && s.revive >= 0.f)
		TeamHudPaintRevive(barX, (st == 3) ? hpY : barY, barW, s.revive);

	int shownHp = s.hp;
	if (!s.incap && !s.dead && s.tempHp > 0)
		shownHp += s.tempHp;
	if (shownHp < 0) shownHp = 0;
	if (shownHp > 999) shownHp = 999;
	wchar_t hpBuf[16]{};
	swprintf_s(hpBuf, 16, L"%d", shownHp);
	unsigned long hpFont = g_teamFont;
	int hpFontH = fontH;
	if (st == 4 && g_teamFontLg) {
		hpFont = g_teamFontLg;
		hpFontH = g_teamFontLgPx > 0 ? g_teamFontLgPx : fontH;
	}
	int hpX = tx;
	if (st == 0 || st == 1 || st == 2 || st == 5 || st == 6) {
		hpX = tx + SurfTextWFont(g_teamFont, s.name) + TeamHudPx(10);
		if (hpX + TeamHudPx(28) > x + w - TeamHudPx(56))
			hpX = tx;
	}
	if (st == 4) {
		const int nw = SurfTextWFont(hpFont, hpBuf);
		const int padN = TeamHudPx(6);
		SurfColor(0, 0, 0, 140);
		SurfFill(hpX - padN, hpY - 2, hpX + nw + padN + 2, hpY + hpFontH + 2);
		SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 100);
		SurfOutline(hpX - padN, hpY - 2, hpX + nw + padN + 2, hpY + hpFontH + 2);
	}
	SurfTextAt(hpFont, hpX, hpY, hc, hpBuf);

	int itemLeft = tx;
	if (st == 6) itemLeft = tx;
	int wepX = tx;
	if (st == 4)
		wepX = hpX + SurfTextWFont(hpFont, hpBuf) + TeamHudPx(16);
	const int rightEdge = x + w - TeamHudPx(10) - ((st == 6) ? (cut / 2) : 0);
	(void)itemLeft;
	TeamHudPaintGear(s, wepX, wepY, wepW, wepH, item, rightEdge);
}

void TeamHudPaintHud() {
	const bool preview = HudMenuPage(15);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optTeamHud, 15)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!TeamHudFullReady(preview)) return;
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
	const bool showSelf = g_teamHudLocal.present || layoutEdit;
	if (showSelf) {
		int selfScale = g_teamHudScale + 20;
		if (selfScale > kTeamHudScaleMax) selfScale = kTeamHudScaleMax;
		int selfW = 368, selfH = 96;
		TeamHudCardWHAtScale(&selfW, &selfH, selfScale);
		int x = 0, y = 0;
		HudPlaceAbs(sw, sh, selfW, selfH, g_selfHudX, g_selfHudY, &x, &y);
		g_teamHudPxOverride = selfScale;
		TeamHudPaintCard(g_teamHudLocal, kTeamHudSelSelf, x, y, selfW, selfH, layoutEdit && moveSelf, true);
		g_teamHudPxOverride = 0;
	}

	if (selfOnly)
		return;
	int shownOthers = 0;
	for (int i = 0; i < kTeamHudCardMax; ++i) {
		const bool selHere = layoutEdit && g_teamHudSel == i;
		if (!layoutEdit && !g_teamHudSlots[i].present)
			continue;
		if (!layoutEdit) {
			int cap = g_teamHudMaxOthers;
			if (cap < 1) cap = 1;
			if (cap > kTeamHudCardMax) cap = kTeamHudCardMax;
			if (shownOthers >= cap)
				continue;
		}
		int x = 0, y = 0;
		HudPlaceAbs(sw, sh, cardW, cardH, g_teamHudX[i], g_teamHudY[i], &x, &y);
		TeamHudPaintCard(g_teamHudSlots[i], i, x, y, cardW, cardH, selHere, false);
		if (!layoutEdit && g_teamHudSlots[i].present)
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

// Local black-and-white (third-strike) screen badge — same cracked-heart ECG as world HUD.
void BwSelfHudPaint() {
	const bool preview = HudMenuPage(kMenuPageBwSelfHud);
	if (!HudWantsDraw(g_optBwSelfHud, kMenuPageBwSelfHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	if (!preview && IdleSwapHudQuietActive()) return;

	bool show = preview;
	if (!preview) {
		if (TeamHudLocalIsSpectating()) return;
		const int local = EngLocal();
		if (local <= 0) return;
		void* me = EntGet(local);
		if (!EntReadable(me)) return;
		if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
			const unsigned char* pl = (const unsigned char*)me + g_offLifeState;
			if (PtrCommitted(pl) && *pl != 0) return;
		}
		if (g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000) {
			const unsigned char* pi = (const unsigned char*)me + g_offIsIncapacitated;
			if (PtrCommitted(pi) && *pi != 0) return;
		}
		if (g_offThirdStrike >= 0 && g_offThirdStrike <= 0x4000) {
			const unsigned char* pt = (const unsigned char*)me + g_offThirdStrike;
			if (PtrCommitted(pt)) show = (*pt != 0);
		}
	}
	if (!show && HudLayoutPeer(g_optBwSelfHud, kMenuPageBwSelfHud))
		show = true;
	if (!show) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	const int sc = HudClampScale(g_bwSelfHudScale);
	// Base geometry is 2× menu scale so 100% matches the previous barely-readable 200%.
	const int drawSc = sc * 2;
	const int halfW = HudScalePx(14, sc) * 2;
	const int halfH = HudScalePx(12, sc) * 2;
	const int panelW = halfW * 2 + HudScalePx(4, sc) * 2;
	const int panelH = halfH * 2 + HudScalePx(4, sc) * 2;
	if (!g_bwSelfHudAbs) {
		g_bwSelfHudOffX = sw / 2 - panelW / 2;
		g_bwSelfHudOffY = sh / 2 + HudScalePx(72, sc);
		if (g_bwSelfHudOffX < 0) g_bwSelfHudOffX = 0;
		if (g_bwSelfHudOffY < 0) g_bwSelfHudOffY = 0;
		g_bwSelfHudAbs = true;
	}
	int x = 0, y = 0;
	HudPlaceAbs(sw, sh, panelW, panelH, g_bwSelfHudOffX, g_bwSelfHudOffY, &x, &y);
	const int cx = x + panelW / 2;
	const int cy = y + panelH / 2;
	const int pulse = 220 + (int)(((GetTickCount() / 110u) % 2u) * 28);
	WorldNoticeDrawBlackWhite(cx, cy, pulse, drawSc);
}

void ItemHudSample() {
	const DWORD now = GetTickCount();
	if (g_itemHudSampleAt && now - g_itemHudSampleAt < 100u) return;
	g_itemHudSampleAt = now;
	g_itemHudNade = g_itemHudKit = g_itemHudPills = TW_None;
	const int local = EngLocal();
	if (local <= 0) return;
	void* me = EntGet(local);
	if (!EntReadable(me) || TeamHudLocalIsSpectating()) return;
	TeamHudSlot tmp{};
	// Same 100 ms cadence as before, but share the local inventory snapshot with
	// Team/Ammo HUD consumers instead of doing a second 16-handle walk.
	if (local <= 32)
		TeamHudReadWepsCached(me, local, &tmp, 100u);
	else
		TeamHudReadWeps(me, &tmp);
	g_itemHudNade = tmp.nade;
	g_itemHudKit = tmp.kit;
	g_itemHudPills = tmp.pills;
}

void ItemHudPaint() {
	const bool preview = HudMenuPage(kMenuPageItemHud);
	if (!preview && IdleSwapHudQuietActive()) return;
	if (!HudWantsDraw(g_optItemHud, kMenuPageItemHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || !MenuEnsureSurf()) return;
	ItemHudSample();
	int items[3] = { g_itemHudNade, g_itemHudKit, g_itemHudPills };
	if (preview) {
		if (!items[0]) items[0] = TW_Molly;
		if (!items[1]) items[1] = TW_Kit;
		if (!items[2]) items[2] = TW_Pills;
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = HudClampScale(g_itemHudScale);
	const int pad = HudScalePx(6, sc);
	const int cell = HudScalePx(42, sc);
	const int gap = HudScalePx(4, sc);
	const int icon = HudScalePx(30, sc);
	const int panelW = pad * 2 + cell;
	const int panelH = pad * 2 + cell * 3 + gap * 2;
	int x = 0, y = 0;
	HudFinalizePos(&g_itemHudAbs, &g_itemHudOffX, &g_itemHudOffY, g_itemHudAlign,
		sw, sh, panelW, panelH, &x, &y);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	const COLORREF accents[3] = { RGB(255, 166, 62), RGB(86, 220, 178), RGB(115, 190, 255) };
	for (int i = 0; i < 3; ++i) {
		const int cy = y + pad + i * (cell + gap);
		const COLORREF c = accents[i];
		SurfColor(255, 255, 255, items[i] ? 18 : 8);
		SurfFill(x + pad, cy, x + pad + cell, cy + cell);
		SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), items[i] ? 210 : 65);
		SurfFill(x + pad, cy, x + pad + HudScalePx(2, sc), cy + cell);
		SurfOutline(x + pad, cy, x + pad + cell, cy + cell);
		if (items[i]) {
			const int ix = x + pad + (cell - icon) / 2;
			const int iy = cy + (cell - icon) / 2;
			TeamHudDrawIconEx(ix, iy, icon, icon, items[i], nullptr, -1, false);
		} else {
			const int mid = cy + cell / 2;
			SurfColor(150, 160, 170, 80);
			SurfFill(x + pad + cell / 3, mid, x + pad + cell * 2 / 3, mid + 1);
		}
	}
	HudCornerBrackets(x, y, panelW, panelH, HudScalePx(8, sc), RGB(110, 220, 205), preview ? 200 : 105);
}

void DirectorHudPaint() {
	const bool preview = HudMenuPage(17);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optCustomDirectorHud, 17)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	TeamHudEnsureFonts();
	SurfEnsureSpeedTimerFonts();
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const TeamHudSlot* cols[kTeamHudMax + 1]{};
	int nCols = 0;
	auto pushCol = [&](const TeamHudSlot& sl) {
		if (!sl.present || nCols >= kTeamHudMax + 1) return;
		cols[nCols++] = &sl;
	};
	pushCol(g_teamHudLocal);
	for (int i = 0; i < kTeamHudMax; ++i)
		pushCol(g_teamHudSlots[i]);
	for (int a = 1; a < nCols; ++a) {
		const TeamHudSlot* t = cols[a];
		int j = a;
		while (j > 0 && cols[j - 1]->ent > t->ent) {
			cols[j] = cols[j - 1];
			--j;
		}
		cols[j] = t;
	}
	int n = nCols;
	if (n <= 0) {
		if (!preview && !HudLayoutPeer(g_optCustomDirectorHud, 17)) return;
		n = 4;
		for (int i = 0; i < n; ++i) cols[i] = nullptr;
	}
	const int sc = g_dirHudScale;
	const int colW = HudScalePx(54, sc);
	const int barH = HudScalePx(92, sc);
	const int face = HudScalePx(36, sc);
	const int pad = HudScalePx(12, sc);
	const int headerH = HudScalePx(22, sc);
	const int panelW = n * colW + pad * 2;
	const int panelH = pad + headerH + HudScalePx(6, sc) + barH + HudScalePx(8, sc) + face + HudScalePx(28, sc);
	int x = 0, y = 0;
	HudFinalizePos(&g_dirHudAbs, &g_dirHudX, &g_dirHudY, 4, sw, sh, panelW, panelH, &x, &y);

	const COLORREF accent = RGB(80, 210, 230);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	HudTopAccent(x, y, panelW, accent, 2);
	HudCornerBrackets(x, y, panelW, panelH, HudScalePx(10, sc), accent, preview ? 200 : 110);

	if (g_hudSubFont) {
		int tempo = 0;
		bool haveTempo = DirectorTempoRead(&tempo);
		if (preview && !haveTempo) {
			haveTempo = true;
			tempo = 0;
		}
		const wchar_t* mood = haveTempo ? DirectorTempoName(tempo) : nullptr;
		if (mood && mood[0])
			HudTagPill(x + pad, y + pad + 2, g_hudSubFont, mood, RGB(255, 244, 236), DirectorTempoColor(tempo));
	}

	const int barTop = y + pad + headerH + HudScalePx(6, sc);
	for (int c = 0; c < n; ++c) {
		const TeamHudSlot* sp = cols[c];
		const TeamHudSlot& s = sp ? *sp : g_teamHudSlots[c];
		const int cx = x + pad + c * colW;
		const int barX = cx + HudScalePx(12, sc);
		const int barW = HudScalePx(26, sc);
		const int barY = barTop;
		SurfColor(6, 8, 12, 220);
		SurfFill(barX, barY, barX + barW, barY + barH);
		SurfColor(255, 255, 255, 30);
		SurfOutline(barX, barY, barX + barW, barY + barH);
		const int y50 = barY + barH - barH * 50 / 100;
		const int y85 = barY + barH - barH * 85 / 100;
		SurfColor(255, 255, 255, 40);
		SurfFill(barX, y50, barX + barW, y50 + 1);
		SurfFill(barX, y85, barX + barW, y85 + 1);
		int h = (sp && sp->present) ? (sp->intensity * barH / 100) : (preview ? (40 + c * 12) * barH / 100 : 0);
		if (h < 0) h = 0;
		if (h > barH) h = barH;
		int iv = (sp && sp->present) ? sp->intensity : (preview ? (40 + c * 12) : 0);
		int cr = 80, cg = 220, cb = 120;
		HudIntensityColor(iv, &cr, &cg, &cb);
		if (h > 0) {
			SurfColor(cr, cg, cb, 240);
			SurfFill(barX + 1, barY + barH - h, barX + barW - 1, barY + barH - 1);
			SurfColor(255, 255, 255, 50);
			SurfFill(barX + 2, barY + barH - h, barX + barW - 2, barY + barH - h + 1);
		}
		wchar_t ivBuf[8]{};
		swprintf_s(ivBuf, 8, L"%d", iv);
		if (g_hudSubFont) {
			const int iw = SurfTextWFont(g_hudSubFont, ivBuf);
			SurfTextAt(g_hudSubFont, barX + (barW - iw) / 2, barY - HudScalePx(14, sc), RGB(cr, cg, cb), ivBuf);
		}
		const int fx = cx + (colW - face) / 2;
		const int fy = barY + barH + HudScalePx(8, sc);
		const int idFace = TeamHudBindFace(sp && sp->present ? sp->character : c, sp && sp->present && sp->incap);
		if (idFace >= 0) {
			SurfColor(255, 255, 255, sp && sp->present ? 255 : 90);
			SurfDrawTextured(fx, fy, fx + face, fy + face, idFace);
		} else {
			SurfColor(30, 36, 46, 200);
			SurfFill(fx, fy, fx + face, fy + face);
		}
	}
	if (preview) {
		SurfColor(80, 210, 230, 170);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}

void WitchStartleHudClear() {
	g_witchStartleUntil = 0;
	g_witchStartleT0 = 0;
	g_witchStartleName[0] = 0;
}

void WitchStartleFillName(int entIdx, void* e, wchar_t* out, int cap) {
	if (!out || cap <= 0) return;
	out[0] = 0;
	int character = -1;
	if (e && g_offSurvivorCharacter >= 0 && g_offSurvivorCharacter <= 0x4000) {
		const int* pc = (const int*)((const uint8_t*)e + g_offSurvivorCharacter);
		if (PtrCommitted(pc) && *pc >= 0 && *pc <= 7)
			character = *pc;
	}
	// L4D1 survivors reuse the raw 0..3 values used by the L4D2 cast. Resolve
	// the generation from this survivor's model/name before selecting a custom
	// BOT name; this is one event entity lookup and does not add a scan.
	character = TeamHudResolveProp(entIdx, e, character);
	PlayerInfo pi{};
	const bool havePi = entIdx > 0 && EngPlayerInfo(entIdx, &pi);
	if (havePi && PlayerInfoIsBot(pi) && g_optClientBotNames
		&& character >= 0 && character < kBotNameCount
		&& g_clientBotNames[character][0]) {
		wcsncpy(out, g_clientBotNames[character], cap - 1);
		out[cap - 1] = 0;
		return;
	}
	if (havePi && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, out, cap);
		out[cap - 1] = 0;
		if (out[0]) return;
	}
	wcsncpy(out, TeamHudCharName(character), cap - 1);
	out[cap - 1] = 0;
	if (!out[0] || (out[0] == L'?' && !out[1]))
		wcsncpy(out, UiText(UiId::Text_d455cf05, L"幸存者"), cap - 1);
	out[cap - 1] = 0;
}

void WitchStartleHudEnsureFonts() {
	ClampWitchStartleHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_witchStartleHudFont);
	if (!g_witchStartleFontId || g_witchStartleFontTall != want) {
		unsigned long f = SurfMakeYahei(want, 800, flags);
		if (f) { g_witchStartleFontId = f; g_witchStartleFontTall = want; }
	}
}

void WitchStartleHudPaint() {
	bool preview = HudMenuPage(kMenuPageWitchStartleHud);
	const bool peer = HudLayoutPeer(g_optWitchStartleHud, kMenuPageWitchStartleHud);
	if (!HudWantsDraw(g_optWitchStartleHud, kMenuPageWitchStartleHud)
		&& !(g_optWitchStartleHud && g_witchStartleUntil))
		return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	const DWORD now = GetTickCount();
	const bool live = g_optWitchStartleHud && g_witchStartleUntil && now < g_witchStartleUntil;
	if (!preview && !live) {
		if (g_witchStartleUntil)
			WitchStartleHudClear();
		if (!peer) return;
		preview = true;
	}
	if (!MenuEnsureSurf()) return;
	WitchStartleHudEnsureFonts();
	if (!g_witchStartleFontId) return;

	DWORD t0 = preview ? now : g_witchStartleT0;
	DWORD until = preview ? now + 4500u : g_witchStartleUntil;
	if (!t0) t0 = now;
	DWORD dur = until > t0 ? until - t0 : 4500u;
	if (dur < 400) dur = 400;
	int alpha = 255;
	if (!preview) {
		const DWORD elapsed = now - t0;
		if (elapsed < 100)
			alpha = (int)(elapsed * 255 / 100);
		else if (dur > 450 && elapsed > dur - 450)
			alpha = (int)((dur - elapsed) * 255 / 450);
		if (alpha < 12) return;
		if (alpha > 255) alpha = 255;
	}

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	const int sc = g_witchStartleHudScale;
	wchar_t text[96]{};
	if (preview)
		wcsncpy(text, UiText(UiId::Text_3eb17d28, L"Ellis 惊扰了 Witch"), 95);
	else if (g_witchStartleName[0])
		swprintf_s(text, 96, UiText(UiId::Text_391e1347, L"%s 惊扰了 Witch"), g_witchStartleName);
	else
		wcsncpy(text, UiText(UiId::Text_265aa3d6, L"幸存者 惊扰了 Witch"), 95);
	text[95] = 0;
	const int textW = SurfTextWFont(g_witchStartleFontId, text);
	const int textH = g_witchStartleFontTall > 0 ? g_witchStartleFontTall + 2 : 20;
	const int stripe = HudScalePx(4, sc);
	const int icon = HudScalePx(22, sc);
	const int padX = HudScalePx(12, sc);
	const int padY = HudScalePx(8, sc);
	const int panelW = stripe + padX + icon + padX + textW + padX;
	const int panelH = padY * 2 + (textH > icon ? textH : icon);
	int x = 0, y = 0;
	HudFinalizePos(&g_witchStartleHudAbs, &g_witchStartleHudOffX, &g_witchStartleHudOffY,
		g_witchStartleHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 72, 58);
	HudPanelShadow(x, y, panelW, panelH);
	SurfColor(12, 8, 10, alpha * 118 / 255);
	SurfFill(x, y, x + panelW, y + panelH);
	SurfColor(255, 255, 255, alpha * 16 / 255);
	SurfFill(x + stripe + 1, y + 1, x + panelW - 1, y + 2);
	SurfColor(255, 72, 58, alpha * 235 / 255);
	SurfFill(x, y, x + stripe, y + panelH);
	HudCornerBrackets(x, y, panelW, panelH, 8, accent, preview ? alpha * 190 / 255 : alpha * 150 / 255);

	const int icx = x + stripe + padX + icon / 2;
	const int icy = y + panelH / 2;
	const int ih = icon, iHalf = icon / 2;
	for (int iy = 0; iy < ih; ++iy) {
		const int span = (iHalf * iy + ih / 2) / ih;
		SurfColor(255, 56, 48, alpha);
		SurfFill(icx - span, icy - ih / 2 + iy, icx + span + 1, icy - ih / 2 + iy + 1);
	}
	SurfColor(18, 6, 6, alpha);
	for (int iy = 3; iy < ih - 3; ++iy) {
		int span = (iHalf * iy + ih / 2) / ih - 2;
		if (span < 1) continue;
		SurfFill(icx - span, icy - ih / 2 + iy, icx + span + 1, icy - ih / 2 + iy + 1);
	}
	WorldNoticeThickLine(icx - 5, icy - 1, icx + 6, icy + 5, 2, 236, 228, 214, alpha);
	WorldNoticeThickLine(icx - 6, icy + 2, icx + 5, icy + 8, 2, 236, 228, 214, alpha);
	SurfColor(255, 236, 220, alpha);
	SurfFill(icx - 1, icy - ih / 2 + 4, icx + 2, icy - ih / 2 + 10);
	SurfFill(icx - 1, icy - ih / 2 + 12, icx + 2, icy - ih / 2 + 14);

	const int tx = x + stripe + padX + icon + padX;
	const int ty = y + (panelH - textH) / 2;
	SurfTextAt(g_witchStartleFontId, tx, ty, RGB(255, 232, 224), text);
	if (preview) {
		SurfColor(255, 72, 58, alpha * 130 / 255);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}

void WitchStartleOnEvent(void* ev) {
	if (!g_optWitchStartleHud && !g_optWorldWitchStartle) return;
	if (!ev || !SkeetoFeaturesOn()) return;
	if (!EvBool(ev, "first", true)) return;
	const int ent = WorldNoticeEventPlayer(ev, "userid");
	if (ent <= 0) return;
	void* e = EntGet(ent);
	if (!EntReadable(e) || g_offTeam < 0 || g_offTeam > 0x4000) return;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	if (!PtrCommitted(team) || *team != 2) return;

	wchar_t name[24]{};
	WitchStartleFillName(ent, e, name, 24);
	const DWORD now = GetTickCount();
	if (g_optWitchStartleHud) {
		g_witchStartleT0 = now;
		g_witchStartleUntil = now + 4500u;
		wcsncpy(g_witchStartleName, name[0] ? name : UiText(UiId::Text_d455cf05, L"幸存者"), 23);
		g_witchStartleName[23] = 0;
	}
	if (g_optWorldWitchStartle && WorldNoticeSurvivorEnt(ent)) {
		int slot = -1;
		for (int i = 0; i < kTeamHudMax; ++i) {
			if (g_worldWitchStartleNotice[i].ent == ent) { slot = i; break; }
			if (slot < 0 && !g_worldWitchStartleNotice[i].until) slot = i;
		}
		if (slot < 0) slot = 0;
		g_worldWitchStartleNotice[slot].ent = ent;
		g_worldWitchStartleNotice[slot].born = now;
		g_worldWitchStartleNotice[slot].until = now + 5000u;
		g_worldWitchStartleAny = true;
	}
	Log("witch_harasser_set first=1 ent=%d", ent);
}


// Settings for HUD features whose Paint already lives in this TU.
static void WitchStartleSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f,
		"witch_startle_hud=%d\n"
		"witch_startle_hud_abs=%d\n"
		"witch_startle_hud_align=%d\n"
		"witch_startle_hud_offset_x=%d\n"
		"witch_startle_hud_offset_y=%d\n"
		"witch_startle_hud_font=%d\n"
		"witch_startle_hud_scale=%d\n",
		g_optWitchStartleHud ? 1 : 0,
		g_witchStartleHudAbs ? 1 : 0,
		g_witchStartleHudAlign,
		g_witchStartleHudOffX,
		g_witchStartleHudOffY,
		g_witchStartleHudFont,
		g_witchStartleHudScale);
}
static void WitchStartleSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "witch_startle_hud") && sscanf(value, "%d", &v) == 1)
		g_optWitchStartleHud = v != 0;
	else if (!_stricmp(key, "witch_startle_hud_abs") && sscanf(value, "%d", &v) == 1)
		g_witchStartleHudAbs = v != 0;
	else if (!_stricmp(key, "witch_startle_hud_align") && sscanf(value, "%d", &v) == 1)
		g_witchStartleHudAlign = v;
	else if (!_stricmp(key, "witch_startle_hud_offset_x") && sscanf(value, "%d", &v) == 1)
		g_witchStartleHudOffX = v;
	else if (!_stricmp(key, "witch_startle_hud_offset_y") && sscanf(value, "%d", &v) == 1)
		g_witchStartleHudOffY = v;
	else if (!_stricmp(key, "witch_startle_hud_font") && sscanf(value, "%d", &v) == 1)
		g_witchStartleHudFont = v;
	else if (!_stricmp(key, "witch_startle_hud_scale") && sscanf(value, "%d", &v) == 1)
		g_witchStartleHudScale = v;
}
static void UpgradeAmmoSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f,
		"upgradeammo_hud=%d\n"
		"upgradeammo_hud_abs=%d\n"
		"upgradeammo_hud_align=%d\n"
		"upgradeammo_hud_offset_x=%d\n"
		"upgradeammo_hud_offset_y=%d\n"
		"upgradeammo_hud_scale=%d\n",
		g_optUpgradeAmmoHud ? 1 : 0,
		g_upgradeAmmoHudAbs ? 1 : 0,
		g_upgradeAmmoHudAlign,
		g_upgradeAmmoHudOffX,
		g_upgradeAmmoHudOffY,
		g_upgradeAmmoHudScale);
}
static void UpgradeAmmoSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "upgradeammo_hud") && sscanf(value, "%d", &v) == 1)
		g_optUpgradeAmmoHud = v != 0;
	else if (!_stricmp(key, "upgradeammo_hud_abs") && sscanf(value, "%d", &v) == 1)
		g_upgradeAmmoHudAbs = v != 0;
	else if (!_stricmp(key, "upgradeammo_hud_align") && sscanf(value, "%d", &v) == 1)
		g_upgradeAmmoHudAlign = v;
	else if (!_stricmp(key, "upgradeammo_hud_offset_x") && sscanf(value, "%d", &v) == 1)
		g_upgradeAmmoHudOffX = v;
	else if (!_stricmp(key, "upgradeammo_hud_offset_y") && sscanf(value, "%d", &v) == 1)
		g_upgradeAmmoHudOffY = v;
	else if (!_stricmp(key, "upgradeammo_hud_scale") && sscanf(value, "%d", &v) == 1)
		g_upgradeAmmoHudScale = v;
}
static void BwSelfSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f,
		"bwself_hud=%d\n"
		"bwself_hud_abs=%d\n"
		"bwself_hud_align=%d\n"
		"bwself_hud_offset_x=%d\n"
		"bwself_hud_offset_y=%d\n"
		"bwself_hud_scale=%d\n",
		g_optBwSelfHud ? 1 : 0,
		g_bwSelfHudAbs ? 1 : 0,
		g_bwSelfHudAlign,
		g_bwSelfHudOffX,
		g_bwSelfHudOffY,
		g_bwSelfHudScale);
}
static void BwSelfSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "bwself_hud") && sscanf(value, "%d", &v) == 1)
		g_optBwSelfHud = v != 0;
	else if (!_stricmp(key, "bwself_hud_abs") && sscanf(value, "%d", &v) == 1)
		g_bwSelfHudAbs = v != 0;
	else if (!_stricmp(key, "bwself_hud_align") && sscanf(value, "%d", &v) == 1)
		g_bwSelfHudAlign = v;
	else if (!_stricmp(key, "bwself_hud_offset_x") && sscanf(value, "%d", &v) == 1)
		g_bwSelfHudOffX = v;
	else if (!_stricmp(key, "bwself_hud_offset_y") && sscanf(value, "%d", &v) == 1)
		g_bwSelfHudOffY = v;
	else if (!_stricmp(key, "bwself_hud_scale") && sscanf(value, "%d", &v) == 1)
		g_bwSelfHudScale = v;
}
struct HudOwnedSettingsReg {
	HudOwnedSettingsReg() {
		SkeetoSettingsRegister({ "witch_startle_hud", &WitchStartleSettingsSave, &WitchStartleSettingsLoad });
		SkeetoSettingsRegister({ "upgradeammo_hud", &UpgradeAmmoSettingsSave, &UpgradeAmmoSettingsLoad });
		SkeetoSettingsRegister({ "bwself_hud", &BwSelfSettingsSave, &BwSelfSettingsLoad });
	}
};
static HudOwnedSettingsReg g_hudOwnedSettingsReg;
