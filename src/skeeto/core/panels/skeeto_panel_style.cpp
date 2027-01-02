#include "settings/skeeto_settings_snapshot.h"
#include "panels/skeeto_panel_draw.h"
#include "shared/ui_ids/interface.generated.h"

#include <cstdio>
#include <cstring>

// Presets: body + header band + alternate row, then accent/highlight/text.
// Keep the panels dark but give each background and stripe a visible hue difference.
static const unsigned char kPsBgRgb[kPsBgCustom][9] = {
	{ 12, 16, 24, 25, 33, 47, 36, 48, 66 }, // 石板蓝灰
	{ 2, 3, 5, 23, 25, 32, 38, 42, 52 },    // 纯黑
	{ 4, 15, 44, 15, 35, 81, 22, 48, 104 }, // 深蓝
	{ 23, 7, 45, 47, 18, 76, 58, 26, 94 },  // 深紫
	{ 4, 26, 19, 14, 48, 37, 19, 63, 46 },  // 墨绿
};
static const unsigned char kPsAccentRgb[kPsAccentN][6] = {
	{ 64, 208, 164, 255, 190, 70 },   // 青绿 + 琥珀
	{ 80, 168, 255, 255, 210, 90 },   // 天蓝 + 金
	{ 170, 136, 255, 255, 138, 196 }, // 紫罗兰 + 粉
	{ 255, 128, 72, 255, 224, 96 },   // 橙红 + 明黄
	{ 214, 222, 236, 96, 216, 255 },  // 银白 + 青
};
static const unsigned char kPsTextRgb[kPsTextN][3] = {
	{ 236, 240, 246 }, { 255, 255, 255 }, { 248, 236, 214 }, { 196, 202, 214 },
};
static int PsClamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Themes art-direct the three colours together. Changing a theme never writes
// over the player's Classic presets or console RGB.
struct PanelPalette {
	unsigned char bg[9], accent[6], text[3];
};
static constexpr PanelPalette kArtPalettes[] = {
	{{  5, 20, 34,  9, 44, 64, 15, 49, 65 }, { 97,237,223, 255,170,114 }, { 227,248,250 }}, // TIDE
	{{ 17, 12, 30, 45, 25, 79, 43, 31, 68 }, {228,255, 81, 255,132,199 }, { 249,247,255 }}, // BEAT
	{{ 27, 18, 39, 59, 36, 74, 55, 37, 66 }, {248,215,142, 255,166,205 }, { 255,244,228 }}, // TSUKI
};
static_assert(_countof(kArtPalettes) + 1 == int(PanelTheme::Count));
static PanelTheme ValidTheme(int index) {
	return index > 0 && index < int(PanelTheme::Count) ? PanelTheme(index) : PanelTheme::Classic;
}

void PanelStyleResolve(const PanelStyle& st, PanelStyleColors* o) {
	o->theme = ValidTheme(int(st.theme));
	o->motion = st.motion;
	const PanelPalette* art = o->theme == PanelTheme::Classic ? nullptr : &kArtPalettes[int(o->theme)-1];
	const int bg = PsClamp(st.bg, 0, kPsBgCustom);
	if (!art && bg == kPsBgCustom) {
		o->bodyR = PsClamp(st.cr, 0, 255);
		o->bodyG = PsClamp(st.cg, 0, 255);
		o->bodyB = PsClamp(st.cb, 0, 255);
		o->headR = PsClamp(o->bodyR + 10, 0, 255);
		o->headG = PsClamp(o->bodyG + 12, 0, 255);
		o->headB = PsClamp(o->bodyB + 15, 0, 255);
		const int shade = (o->bodyR + o->bodyG + o->bodyB) / 3 < 128 ? 30 : -30;
		o->rowR = PsClamp(o->bodyR + shade, 0, 255);
		o->rowG = PsClamp(o->bodyG + shade, 0, 255);
		o->rowB = PsClamp(o->bodyB + shade, 0, 255);
	} else {
		const unsigned char* c = art ? art->bg : kPsBgRgb[bg];
		o->bodyR = c[0]; o->bodyG = c[1]; o->bodyB = c[2];
		o->headR = c[3]; o->headG = c[4]; o->headB = c[5];
		o->rowR = c[6]; o->rowG = c[7]; o->rowB = c[8];
	}
	o->bgA = PsClamp(st.alpha, 60, 100) * 255 / 100;
	const unsigned char* a = art ? art->accent : kPsAccentRgb[PsClamp(st.accent, 0, kPsAccentN - 1)];
	o->accR = a[0]; o->accG = a[1]; o->accB = a[2];
	o->hiR = a[3]; o->hiG = a[4]; o->hiB = a[5];
	const unsigned char* t = art ? art->text : kPsTextRgb[PsClamp(st.text, 0, kPsTextN - 1)];
	o->text = RGB(t[0], t[1], t[2]);
	o->edge = PsClamp(st.border, 0, kPsBorderN - 1);
	o->edgeA = o->edge == 2 ? o->bgA / 5 : o->bgA / 10;
	o->zebra = st.zebra;
}


void PanelStyleVisitKeys(const char* prefix, void* ctx, void (*visit)(void*, const char*)) {
	static const char* const suffixes[] = { "bg", "bg_rgb", "accent", "text", "border", "zebra", "theme", "motion" };
	char key[64]{};
	for (const char* suffix : suffixes) {
		snprintf(key, sizeof(key), "%s%s", prefix, suffix);
		visit(ctx, key);
	}
}

void PanelStyleSave(SkeetoSettingsSnapshot& out, const char* pre, const PanelStyle& st) {
	out.Print("%sbg=%d\n%sbg_rgb=%d,%d,%d\n%saccent=%d\n%stext=%d\n%sborder=%d\n%szebra=%d\n%stheme=%d\n%smotion=%d\n",
		pre, st.bg, pre, st.cr, st.cg, st.cb, pre, st.accent, pre, st.text, pre, st.border, pre, st.zebra ? 1 : 0,
		pre, int(st.theme), pre, st.motion ? 1 : 0);
}

// true = the line belongs to this panel's style prefix (consumed even if unknown).
bool PanelStyleLoadLine(const char* line, const char* pre, PanelStyle* st) {
	const size_t n = strlen(pre);
	if (strncmp(line, pre, n) != 0) return false;
	const char* k = line + n;
	int v = 0, r = 0, g = 0, b = 0;
	if (sscanf(k, "bg_rgb=%d,%d,%d", &r, &g, &b) == 3) {
		st->cr = PsClamp(r, 0, 255);
		st->cg = PsClamp(g, 0, 255);
		st->cb = PsClamp(b, 0, 255);
	} else if (sscanf(k, "bg=%d", &v) == 1) st->bg = PsClamp(v, 0, kPsBgCustom);
	else if (sscanf(k, "accent=%d", &v) == 1) st->accent = PsClamp(v, 0, kPsAccentN - 1);
	else if (sscanf(k, "text=%d", &v) == 1) st->text = PsClamp(v, 0, kPsTextN - 1);
	else if (sscanf(k, "border=%d", &v) == 1) st->border = PsClamp(v, 0, kPsBorderN - 1);
	else if (sscanf(k, "zebra=%d", &v) == 1) st->zebra = v != 0;
	else if (sscanf(k, "theme=%d", &v) == 1) st->theme = ValidTheme(v);
	else if (sscanf(k, "motion=%d", &v) == 1) st->motion = v != 0;
	return true;
}

const wchar_t* PanelThemeName(PanelTheme theme) {
	switch (theme) {
	case PanelTheme::Tide: return UiText(UiId::PsThemeTide, L"TIDE 潮汐");
	case PanelTheme::Beat: return UiText(UiId::PsThemeBeat, L"BEAT 节拍");
	case PanelTheme::Tsuki: return UiText(UiId::PsThemeTsuki, L"TSUKI 月见");
	default: return UiText(UiId::PsThemeClassic, L"经典");
	}
}

// The TAB board and chapter stats each own a style. Reset retains custom RGB.
void PanelStyleMenuApply(PanelStyle* st, const PanelStyle& def, PanelStyleMenuAction action, int dir) {
	switch (action) {
	case PanelStyleMenuAction::Theme:
		st->theme = PanelTheme((int(st->theme) + dir + int(PanelTheme::Count)) % int(PanelTheme::Count));
		break;
	case PanelStyleMenuAction::Motion: st->motion = !st->motion; break;
	case PanelStyleMenuAction::Background: st->bg = (PsClamp(st->bg, 0, kPsBgCustom) + dir + kPsBgN) % kPsBgN; break;
	case PanelStyleMenuAction::Alpha: st->alpha = PsClamp(st->alpha + dir * 10, 60, 100); break;
	case PanelStyleMenuAction::Accent: st->accent = (PsClamp(st->accent, 0, kPsAccentN - 1) + dir + kPsAccentN) % kPsAccentN; break;
	case PanelStyleMenuAction::Text: st->text = (PsClamp(st->text, 0, kPsTextN - 1) + dir + kPsTextN) % kPsTextN; break;
	case PanelStyleMenuAction::Border: st->border = (PsClamp(st->border, 0, kPsBorderN - 1) + dir + kPsBorderN) % kPsBorderN; break;
	case PanelStyleMenuAction::Zebra: st->zebra = !st->zebra; break;
	case PanelStyleMenuAction::Reset: {
		const int cr = st->cr, cg = st->cg, cb = st->cb;
		*st = def;
		st->cr = cr; st->cg = cg; st->cb = cb;
		break;
	}
	}
}

const wchar_t* PanelStyleBgName(int i) {
	switch (i) {
	case 1: return UiText(UiId::PsBgBlack, L"纯黑");
	case 2: return UiText(UiId::PsBgBlue, L"深蓝");
	case 3: return UiText(UiId::PsBgPurple, L"深紫");
	case 4: return UiText(UiId::PsBgGreen, L"墨绿");
	case kPsBgCustom: return UiText(UiId::PsBgCustom, L"自定义");
	default: return UiText(UiId::PsBgDefault, L"深灰蓝（默认）");
	}
}

const wchar_t* PanelStyleAccentName(int i) {
	switch (i) {
	case 1: return UiText(UiId::PsAccBlue, L"天蓝 + 金");
	case 2: return UiText(UiId::PsAccViolet, L"紫罗兰 + 粉");
	case 3: return UiText(UiId::PsAccOrange, L"橙红 + 明黄");
	case 4: return UiText(UiId::PsAccSilver, L"银白 + 青");
	default: return UiText(UiId::PsAccTeal, L"青绿 + 琥珀（默认）");
	}
}

const wchar_t* PanelStyleTextName(int i) {
	switch (i) {
	case 1: return UiText(UiId::PsTextWhite, L"纯白");
	case 2: return UiText(UiId::PsTextWarm, L"暖白");
	case 3: return UiText(UiId::PsTextGray, L"浅灰");
	default: return UiText(UiId::PsTextCool, L"冷白（默认）");
	}
}

const wchar_t* PanelStyleBorderName(int i) {
	switch (i) {
	case 0: return UiText(UiId::PsBorderNone, L"无");
	case 2: return UiText(UiId::PsBorderThick, L"粗");
	default: return UiText(UiId::PsBorderThin, L"细（默认）");
	}
}
