#include "board_fixture.inc"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <string>
#include <vector>

static TabBoardDisplaySettings settings{100, true, true, 32, {0, 85, 0, 0, 1, true, 12, 15, 21}};
static int raw = 100, width = 1920, height = 1080;
static int uploads, materials, weapons, banners, crests, animates;
static int primaryIcons, secondaryIcons, itemIcons;
static bool showing = true;
static RECT frame, banner;
struct Label {
	int x, y, w, h;
	std::wstring text;
};
static std::vector<Label> labels;
static const wchar_t* map = L"Dark Carnival";

std::atomic_bool g_run{true};
void* g_engine = &settings;
char g_lastChapterMap[64] = "c2m4_barns";
TabBoardDisplaySettings& TabBoardDisplay() { return settings; }
bool TabBoardShowing() { return showing; }
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int* w, int* h) { *w = width; *h = height; return true; }
static MatchMode mode{"coop"};
static MatchDifficulty difficulty = MatchDifficulty::Expert;
MatchMode ReadMatchMode() { return mode; }
MatchDifficulty ReadMatchDifficulty() { return difficulty; }
void MapHudStem(const char* name, char* out, int n) { strcpy_s(out, n, name); }
void MapHudParse(const char*, int* camp, int* chapter) { *camp = 2; *chapter = 4; }
bool MapHudChapterCounts(const char*, int*, int* total) { *total = 5; return true; }
const wchar_t* MapHudCampaignName(int) { return map; }
const wchar_t* MapHudMissionName(const char*, bool) { return nullptr; }
void TabAvatarUploadTick(int n) { uploads += n; }
int TabAvatarTex(uint32_t acct) { return int(acct); }
int TeamHudBindFace(int ch, bool) { ++materials; return 100 + ch; }
int SurfHudMat(const char*) { ++materials; return 200; }
void TeamHudSetIconAlpha(int a) { assert(a == 255); }
void TeamHudDrawWepIconLetterbox(int, int, int, int, int kind, const char* melee) {
	++weapons;
	if (kind == TW_Ak) ++primaryIcons;
	if (kind == TW_Melee) {
		assert(melee && !strcmp(melee, "katana"));
		++secondaryIcons;
	}
}
void TeamHudDrawIcon(int, int, int, int, int, const char*) { ++materials; ++itemIcons; }
COLORREF TeamHudCharColor(int ch) {
	const COLORREF colors[] = {RGB(53, 166, 177), RGB(210, 95, 135), RGB(122, 96, 197), RGB(204, 148, 61)};
	return colors[ch % 4];
}
COLORREF TeamHudCapColor(int) { return RGB(218, 70, 99); }

int HudClampScale(int n) { return (std::clamp)((n+2)/5*5, 50, 200); }
int HudScalePxPanel(int n, int scale, bool res) {
	return (std::max)(1, (n * HudClampScale(scale) * (res ? raw : 100) + 5000) / 10000);
}
int SurfUiFontEpoch() { return 1; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int tall, int, int, const char*) {
	return (std::max)(tall, kSurfOwnedFontMinPx);
}
int SurfTextWFont(unsigned long font, const wchar_t* text) {
	int units = 0;
	for (; *text; ++text) units += *text > 127 ? 100 : (*text == ' ' ? 32 : 61);
	return (units * font + 50) / 100;
}
void SurfTextAt(unsigned long font, int x, int y, COLORREF, const wchar_t* text) {
	labels.push_back({x, y, SurfTextWFont(font, text), int(font), text});
}
void SurfDrawTextured(int, int, int, int, int) {}
void SurfColor(int, int, int, int) {}
void SurfLine(int, int, int, int) {}
void SurfFill(int, int, int, int) {}

void PanelStyleDrawFrame(const PanelStyleColors&, int x, int y, int r, int b, int, int) {
	frame = {x, y, r, b};
}
namespace panel_ui {
void Animate(PanelStyleColors& ps, bool chapter, int) {
	assert(!chapter);
	if (ps.motion) { ps.enter = .5f; ps.phase = .4f; }
	++animates;
}
void Banner(const PanelStyleColors&, int x, int y, int r, int b, int) { ++banners; banner = {x,y,r,b}; }
void Crest(const PanelStyleColors&, int, int, int, int) { ++crests; }
void Fleck(const PanelStyleColors&, int, int, int, int) {}
void Slab(const PanelStyleColors&, int x, int y, int r, int b, COLORREF, int) { assert(x < r && y < b); }
void Fade(const PanelStyleColors&, int x, int y, int r, int b, COLORREF, int) { assert(x < r && y < b); }
}

static void Sample(int survivors, int infected) {
	g_tbRowN = survivors + infected;
	g_tbSurvN = survivors; g_tbInfN = infected;
	g_tbSurvMore = g_tbInfMore = 0;
	g_tbLocalTeam = 2;
	g_tbSpecN = 1;
	wcscpy_s(g_tbSpec, L"Watcher");
	++g_tbGatherGen;
	for (int i = 0; i < g_tbRowN; ++i) {
		TabBoardRow& row = g_tbRows[i];
		row = {};
		row.team = i < survivors ? 2 : 3;
		row.local = !i;
		row.bot = i == 2;
		row.ch = i % 4;
		row.zc = i % 6 + 1;
		row.ci = 128 + i;
		row.si = 32 - i;
		row.sk = i;
		row.hp = 75 - i;
		row.maxHp = 100;
		row.tempHp = i < survivors ? 25 : 0;
		row.ping = 33 + i * 7;
		row.clip = 38; row.ammo = 207;
		row.wep = TW_Ak; row.side = TW_Melee;
		strcpy_s(row.melee, "katana");
		row.kit = TW_Kit; row.nade = TW_Pipe; row.pills = TW_Adren;
		row.incap = i == 1;
		row.third = i == 1;
		row.cap = i == 3 ? kTeamCapSmoker : 0;
		row.ghost = i == survivors;
		swprintf_s(row.name, L"Player %02d", i);
		if (i == 0 || i == 2) wcscpy_s(row.name, L"阿尔法长名字测试0123456789LongLongName");
	}
	TabBoardUniqueNames(g_tbRows, g_tbRowN);
}

static int Find(const wchar_t* match) {
	for (const auto& t : labels) if (t.text == match) return t.x;
	return -1;
}

static void Paint(bool preview, bool quiet) {
	labels.clear();
	uploads = materials = weapons = banners = crests = animates = 0;
	primaryIcons = secondaryIcons = itemIcons = 0;
	TabBoardDraw(preview, quiet);
	if (!showing && !preview) { assert(labels.empty() && !uploads && !animates); return; }
	const bool themed = settings.style.theme != PanelTheme::Classic;
	assert(banners == int(themed) && crests == int(themed) && animates == int(themed));
	if (!themed) return;
	assert(frame.top >= 0 && frame.bottom <= height && frame.left >= 0 && frame.right <= width);
	assert(banner.right <= frame.right && banner.top >= frame.top);
	assert(uploads == !quiet);
	if (quiet) assert(materials == 0 && weapons == 0);
	for (const auto& a : labels) {
		assert(a.x >= frame.left && a.x + a.w <= frame.right && a.y >= frame.top && a.y + a.h <= frame.bottom);
		if (a.y < banner.bottom) assert(a.x + a.w <= banner.left + 5);
		for (const auto& b : labels) {
			if (&a == &b || a.y + a.h <= b.y || b.y + b.h <= a.y) continue;
			if (a.x + a.w <= b.x || b.x + b.w <= a.x) continue;
			fprintf(stderr, "OVERLAP theme=%d raw=%d rows=%d en=%d x/y/w/h=(%d,%d,%d,%d) vs (%d,%d,%d,%d)\n",
				int(settings.style.theme), raw, g_tbRowN, int(g_uiEnglish.load()),
				a.x,a.y,a.w,a.h,b.x,b.y,b.w,b.h);
			exit(5);
		}
	}
}

static void CheckWeaponColumns(PanelTheme theme, bool english) {
	const auto& base = tab_ui::For(theme);
	const int infected = Find(english ? L"Ghost" : L"灵魂");
	const int score = Find(L"128");
	for (int mask = 0; mask < 4; ++mask) {
		settings.showPrimary = (mask & 1) != 0;
		settings.showSecondary = (mask & 2) != 0;
		const auto d = base.WithWeapons(settings.showPrimary, settings.showSecondary);
		const int freed = (settings.showPrimary ? 0 : base.secondary - base.primary)
			+ (settings.showSecondary ? 0 : base.items - base.secondary);
		assert(d.survivors.barWidth == base.survivors.barWidth + freed);
		assert(d.items - d.primary == base.items - base.primary - freed);
		Paint(true, false);
		assert(Find(english ? L"Ghost" : L"灵魂") == infected);
		assert(Find(L"128") == score);
		assert(itemIcons == 12 && secondaryIcons == (settings.showSecondary ? 4 : 0));
		assert((Find(L"38/207") >= 0) == settings.showPrimary);
		assert(primaryIcons == (settings.showPrimary ? 4 : 0));
		if (raw == 100) {
			assert((Find(english ? L"PRIMARY" : L"主武器") >= 0) == settings.showPrimary);
			assert((Find(english ? L"SECONDARY" : L"副武器") >= 0) == settings.showSecondary);
		}
	}
}

static void CheckMatchLabels() {
	for (bool english : {false, true}) {
		g_uiEnglish = english;
		mode = {"mutation12"};
		assert(std::wstring(TabModeLabel()) == (english ? L"Mutation" : L"突变"));
		mode = {"teamplay_alt"};
		assert(std::wstring(TabModeLabel()) == L"teamplay_alt");
		mode = {};
		assert(!TabModeLabel());
		mode = {"coop"};
		assert(std::wstring(TabModeLabel()) == (english ? L"Campaign" : L"战役"));
		difficulty = MatchDifficulty::Unavailable;
		assert(!TabDifficultyLabel());
		difficulty = MatchDifficulty::Easy;
		assert(std::wstring(TabDifficultyLabel()) == (english ? L"Easy" : L"简单"));
		difficulty = MatchDifficulty::Normal;
		assert(std::wstring(TabDifficultyLabel()) == (english ? L"Normal" : L"普通"));
		difficulty = MatchDifficulty::Hard;
		assert(std::wstring(TabDifficultyLabel()) == (english ? L"Advanced" : L"高级"));
		difficulty = MatchDifficulty::Expert;
		assert(std::wstring(TabDifficultyLabel()) == (english ? L"Expert" : L"专家"));
	}
}

int main() {
	CheckMatchLabels();
	showing = false;
	Paint(false, false);
	for (const auto theme : {PanelTheme::Classic, PanelTheme::Tide, PanelTheme::Beat, PanelTheme::Tsuki}) {
		settings.style.theme = theme;
		for (int scale : {100, 65, 135}) {
			raw = scale;
			width = 1920 * scale / 100; height = 1080 * scale / 100;
			map = L"TestMapWithAnExtremelyLongCampaignName_ABCDEFGHIJKLMNOPQ_0123456789_ABCDEFGHIJ_0123456789";
			for (bool english : {false, true}) {
				g_uiEnglish = english;
				settings.scale = 100;
				settings.style.motion = true;
				Sample(4, 2);
				Paint(true, false);
				assert(weapons > 0 && Find(L"38/207") >= 0 && Find(L"BOT") >= 0);
				assert(wcsstr(g_tbRows[2].fit, L" (1)"));
				const int ci = Find(L"128"), hp = Find(L"100"), ammo = Find(L"38/207");
				assert(ci > 0 && hp > 0);
				if (theme == PanelTheme::Beat) assert(ci < hp && hp < ammo);
				else if (theme == PanelTheme::Tsuki) assert(ammo < hp && hp < ci);
				else assert(hp < ammo && ammo < ci);
				assert(Find(english ? L"Ghost" : L"灵魂") > 0);
				CheckWeaponColumns(theme, english);
				settings.showSpecialStatus = false;
				Paint(true, true);
				assert(Find(english ? L"Ghost" : L"灵魂") < 0);
				settings.showSpecialStatus = true;
				for (int n : {0, 8, 9, 16, 17, 32}) {
					Sample(n / 2, n - n / 2);
					for (int mask = 0; mask < 4; ++mask) {
						settings.showPrimary = (mask & 1) != 0;
						settings.showSecondary = (mask & 2) != 0;
						Paint(true, false);
						assert(itemIcons == 3 * (n / 2));
						assert(!primaryIcons || settings.showPrimary);
						assert(!secondaryIcons || settings.showSecondary);
					}
				}
				if (theme == PanelTheme::Classic) continue;
				for (int manual : {50, 125, 200}) {
					settings.scale = manual;
					Sample(4, 2);
					g_tbRows[3].ping = 1999;
					g_tbRows[3].ci = 1582;
					g_tbRows[3].si = 384;
					g_tbRows[5].maxHp = g_tbRows[5].hp = 100000;
					Paint(true, false);
					assert(Find(L"100000") >= 0 && Find(L"1999") >= 0 && Find(L"1582") >= 0 && Find(L"384") >= 0);
					const auto animated = labels;
					settings.style.motion = false;
					Paint(true, false);
					assert(animated.size() == labels.size());
					for (size_t i = 0; i < labels.size(); ++i) {
						assert(animated[i].text == labels[i].text && animated[i].x == labels[i].x && animated[i].y == labels[i].y);
					}
					settings.style.motion = true;
					Sample(8, 0);
					g_tbSurvMore = 3; g_tbInfMore = 5;
					Paint(true, false);
					assert(Find(english ? L"Infected 5" : L"感染者 5") > 0);
					Sample(0, 8);
					Paint(true, false);
					Sample(16, 16);
					Paint(true, false);
				}
			}
		}
	}
}
