#include "view/skeeto_xhair_style.h"
#include "shared/skeeto_bounded_step.h"
#include "shared/ui_ids/crosshair.generated.h"
#include "bus/skeeto_game_window.h"
#include "view/skeeto_xhair_palette.h"
#include "settings/skeeto_settings_registry.h"
#include "shared/skeeto_tex_xhair.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <gdiplus.h>

bool g_optGunDebugSpread = false; // z_gun_debug_spread targets local player index

static XhairSettings s_xhairSettings;
const XhairSettings& g_xhairSettings = s_xhairSettings;
static int g_xhairDrawH = 0;

namespace {
enum class XhairShape {
	Cross, Dot, Ring, RingCross, Tee, Square, Diamond, Chevron, Corners,
	DoubleRing, Horizontal, Triangle, X, XRing
};

struct XhairStyle {
	XhairShape shape;
	UiTextEntry name;
	XhairTune factory;
};

constexpr XhairStyle kXhairStyles[] = {
#define SKEETO_XHAIR_STYLE(shape, id, zh, color, size, length, gap, thick, dot, outline, alpha) \
	{XhairShape::shape, {id, zh}, {color, size, length, gap, thick, dot, outline, alpha}},
#include "view/skeeto_xhair_styles.inl"
#undef SKEETO_XHAIR_STYLE
};
}

static XhairTune g_xhairTune[kXhairStyleCount]{};
static TexXhairTune g_texXhairTune[kTexXhairMax]{};
static int g_texXhairTuneCount = 0;

bool TexXhairIsVanillaTest(const char* mat) {
	return mat && _stricmp(mat, "vgui/gfx/vgui/crosshair") == 0;
}
static int TexXhairTuneFind(const char* mat) {
	if (!mat || !mat[0]) return -1;
	for (int i = 0; i < g_texXhairTuneCount; ++i) {
		if (_stricmp(g_texXhairTune[i].mat, mat) == 0)
			return i;
	}
	return -1;
}
void TexXhairRememberCurrent() {
	if (!s_xhairSettings.textureMaterial[0] || TexXhairIsVanillaTest(s_xhairSettings.textureMaterial)) return;
	int i = TexXhairTuneFind(s_xhairSettings.textureMaterial);
	if (i < 0) {
		if (g_texXhairTuneCount >= kTexXhairMax) return;
		i = g_texXhairTuneCount++;
		strncpy(g_texXhairTune[i].mat, s_xhairSettings.textureMaterial, 79);
		g_texXhairTune[i].mat[79] = 0;
	}
	g_texXhairTune[i].size = s_xhairSettings.textureSize;
	g_texXhairTune[i].full = s_xhairSettings.textureFullscreen ? 1 : 0;
}
void TexXhairApplyCurrent() {
	const int i = TexXhairTuneFind(s_xhairSettings.textureMaterial);
	if (i < 0) return;
	s_xhairSettings.textureSize = g_texXhairTune[i].size;
	s_xhairSettings.textureFullscreen = g_texXhairTune[i].full != 0;
}
void TexXhairSelectMaterial(const char* material, int defaultSize) {
	TexXhairRememberCurrent();
	strcpy_s(s_xhairSettings.textureMaterial, material);
	s_xhairSettings.textureSize = defaultSize;
	s_xhairSettings.textureFullscreen = false;
	TexXhairApplyCurrent();
}

const wchar_t* XhairRingModeName() {
	if (s_xhairSettings.ringMode == 0) return UiText(UiId::Text_76bd9035, L"瞄准误差 + 弹丸散布");
	return UiText(UiId::Text_109694c3, L"紧凑（约 40%）");
}

int XhairRingAlphaEngine() {
	int p = s_xhairSettings.ringAlpha;
	if (p < 10) p = 10;
	if (p > 100) p = 100;
	return (p * 255 + 50) / 100;
}
// Third-person aim marker: its own style, colour and size, deliberately independent of the dynamic
// crosshair (it used to reuse the ring's colour and to require the ring switch to be on). Styles and
// their proportions follow the static crosshair's vocabulary, and none of them is a circle.
static constexpr UiTextList<kXhairTpStyleCount> kXhairTpStyleNames = {{
	{UiId::Text_c1adb402, L"十字"},
	{UiId::Text_fabef1d2, L"十字+点"},
	{UiId::Text_3b27f5aa, L"点"},
	{UiId::Text_bcf873e9, L"四角"}
}};
// length, gap, thick, centre dot — same units and the same factory values as the static crosshair,
// where "dot" is the side length of a small centred square (not a radius).
static constexpr XhairTpTune kXhairTpFactory[kXhairTpStyleCount] = {
	{ 8, 4, 2, 0 }, // 十字
	{ 8, 4, 2, 3 }, // 十字+点
	{ 0, 0, 2, 4 }, // 点
	{ 5, 6, 2, 0 }, // 四角
};
const wchar_t* XhairTpStyleName() {
	const int i = (s_xhairSettings.thirdPersonStyle >= 0 && s_xhairSettings.thirdPersonStyle < kXhairTpStyleCount) ? s_xhairSettings.thirdPersonStyle : 0;
	return kXhairTpStyleNames[i];
}
const XhairTpTune& XhairTpT() {
	const int i = (s_xhairSettings.thirdPersonStyle >= 0 && s_xhairSettings.thirdPersonStyle < kXhairTpStyleCount) ? s_xhairSettings.thirdPersonStyle : 0;
	return kXhairTpFactory[i];
}
const XhairTune& XhairT() {
	return g_xhairTune[s_xhairSettings.style];
}

void XhairToggle(bool XhairSettings::* option) {
	bool& value = s_xhairSettings.*option;
	value = !value;
}

static bool CycleXhairValue(int& value, int direction, int count) {
	const int next = direction < 0 ? (value > 0 ? value - 1 : count - 1)
		: (value + 1 < count ? value + 1 : 0);
	if (next == value) return false;
	value = next;
	return true;
}

static bool AdjustXhairValue(int& value, int amount, int low, int high) {
	const int next = ClampAdd(value, amount, low, high);
	if (next == value) return false;
	value = next;
	return true;
}

bool XhairCycle(int XhairSettings::* option, int direction, int count) {
	return CycleXhairValue(s_xhairSettings.*option, direction, count);
}

bool XhairCycle(int XhairTune::* option, int direction, int count) {
	return CycleXhairValue(g_xhairTune[s_xhairSettings.style].*option, direction, count);
}

bool XhairAdjust(int XhairSettings::* option, int amount, int low, int high) {
	return AdjustXhairValue(s_xhairSettings.*option, amount, low, high);
}

bool XhairAdjust(int XhairTune::* option, int amount, int low, int high) {
	return AdjustXhairValue(g_xhairTune[s_xhairSettings.style].*option, amount, low, high);
}

static void XhairLoadFactoryAll() {
	for (int i = 0; i < kXhairStyleCount; ++i)
		g_xhairTune[i] = kXhairStyles[i].factory;
}

void XhairResetCurrentStyle() {
	if (s_xhairSettings.style < 0 || s_xhairSettings.style >= kXhairStyleCount) s_xhairSettings.style = 0;
	g_xhairTune[s_xhairSettings.style] = kXhairStyles[s_xhairSettings.style].factory;
}

static void ClampXhairTune(XhairTune& t) {
	if (t.color < 0) t.color = 0;
	if (t.color >= kXhairColorCount) t.color = kXhairColorCount - 1;
	if (t.size < 50) t.size = 50;
	if (t.size > 200) t.size = 200;
	if (t.length < 2) t.length = 2;
	if (t.length > 24) t.length = 24;
	if (t.gap < 0) t.gap = 0;
	if (t.gap > 16) t.gap = 16;
	if (t.thick < 1) t.thick = 1;
	if (t.thick > 8) t.thick = 8;
	if (t.dot < 0) t.dot = 0;
	if (t.dot > 12) t.dot = 12;
	if (t.outline < 0) t.outline = 0;
	if (t.outline > 4) t.outline = 4;
	if (t.alpha < 10) t.alpha = 10;
	if (t.alpha > 100) t.alpha = 100;
}

void ClampXhair() {
	if (s_xhairSettings.style < 0) s_xhairSettings.style = 0;
	if (s_xhairSettings.style >= kXhairStyleCount) s_xhairSettings.style = kXhairStyleCount - 1;
	if (s_xhairSettings.ringColor < 0) s_xhairSettings.ringColor = 0;
	if (s_xhairSettings.ringColor >= kXhairColorCount) s_xhairSettings.ringColor = kXhairColorCount - 1;
	if (s_xhairSettings.ringMode != 0 && s_xhairSettings.ringMode != 2)
		s_xhairSettings.ringMode = 2;
	if (s_xhairSettings.ringAlpha < 10) s_xhairSettings.ringAlpha = 10;
	if (s_xhairSettings.ringAlpha > 100) s_xhairSettings.ringAlpha = 100;
	if (s_xhairSettings.textureSize < kTexXhairSizeMin) s_xhairSettings.textureSize = kTexXhairSizeMin;
	if (s_xhairSettings.textureSize > kTexXhairSizeMax) s_xhairSettings.textureSize = kTexXhairSizeMax;
	if (s_xhairSettings.thirdPersonStyle < 0) s_xhairSettings.thirdPersonStyle = 0;
	if (s_xhairSettings.thirdPersonStyle >= kXhairTpStyleCount) s_xhairSettings.thirdPersonStyle = kXhairTpStyleCount - 1;
	if (s_xhairSettings.thirdPersonColor < 0) s_xhairSettings.thirdPersonColor = 0;
	if (s_xhairSettings.thirdPersonColor >= kXhairColorCount) s_xhairSettings.thirdPersonColor = kXhairColorCount - 1;
	if (s_xhairSettings.thirdPersonSize < 60) s_xhairSettings.thirdPersonSize = 60;
	if (s_xhairSettings.thirdPersonSize > 320) s_xhairSettings.thirdPersonSize = 320;
	for (int i = 0; i < g_texXhairTuneCount; ++i) {
		if (g_texXhairTune[i].size < kTexXhairSizeMin) g_texXhairTune[i].size = kTexXhairSizeMin;
		if (g_texXhairTune[i].size > kTexXhairSizeMax) g_texXhairTune[i].size = kTexXhairSizeMax;
	}
	for (int i = 0; i < kXhairStyleCount; ++i)
		ClampXhairTune(g_xhairTune[i]);
}

static void LoadXhairPerTune(const char* line, XhairLoadContext& ctx) {
	int idx = -1;
	XhairTune pt{};
	if (sscanf(line, "xhair_p%d=%d,%d,%d,%d,%d,%d,%d,%d",
		&idx, &pt.color, &pt.size, &pt.length, &pt.gap,
		&pt.thick, &pt.dot, &pt.outline, &pt.alpha) == 9
		&& idx >= 0 && idx < kXhairStyleCount) {
		g_xhairTune[idx] = pt;
		ctx.hadXhairPer = true;
	}
}

static void LoadSharedXhairTune(const char* line, XhairLoadContext& ctx) {
	int v = 0;
	if (sscanf(line, "xhair_color=%d", &v) == 1) { ctx.xhairOldShare.color = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_size=%d", &v) == 1) { ctx.xhairOldShare.size = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_length=%d", &v) == 1) { ctx.xhairOldShare.length = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_gap=%d", &v) == 1) { ctx.xhairOldShare.gap = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_thick=%d", &v) == 1) { ctx.xhairOldShare.thick = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_dot=%d", &v) == 1) { ctx.xhairOldShare.dot = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_outline=%d", &v) == 1) { ctx.xhairOldShare.outline = v; ctx.hadXhairOldShare = true; return; }
	if (sscanf(line, "xhair_alpha=%d", &v) == 1) { ctx.xhairOldShare.alpha = v; ctx.hadXhairOldShare = true; return; }
}

static void LoadSettingsTexTuneLine(const char* line) {
	int v = 0, tSize = 0, tFull = 0;
	char tMat[80]{};
	if (sscanf(line, "xhair_tex_t%d=%79[^,],%d,%d", &v, tMat, &tSize, &tFull) == 4) {
		if (tMat[0] && !TexXhairIsVanillaTest(tMat) && g_texXhairTuneCount < kTexXhairMax
			&& TexXhairTuneFind(tMat) < 0) {
			TexXhairTune& t = g_texXhairTune[g_texXhairTuneCount++];
			strncpy(t.mat, tMat, 79);
			t.mat[79] = 0;
			t.size = tSize;
			t.full = tFull ? 1 : 0;
		}
	}
}

// Strings, tune tuples and the retired shared-tune keys.
static void XhairLoadCustomLine(const char* line, XhairLoadContext& ctx) {
	if (sscanf(line, "xhair_tex_mat=%79s", s_xhairSettings.textureMaterial) == 1) return;
	if (strncmp(line, "xhair_tex_t", 11) == 0) { LoadSettingsTexTuneLine(line); return; }
	if (strncmp(line, "xhair_p", 7) == 0) { LoadXhairPerTune(line, ctx); return; }
	if (strncmp(line, "xhair_", 6) == 0) LoadSharedXhairTune(line, ctx);
}

XhairLoadContext::XhairLoadContext() : xhairOldShare(kXhairStyles[1].factory) {}

// Strings and tune tables; the plain settings reset from the table.
static void XhairSettingsReset() {
	s_xhairSettings.textureMaterial[0] = 0;
	g_texXhairTuneCount = 0;
	memset(g_texXhairTune, 0, sizeof(g_texXhairTune));
	XhairLoadFactoryAll();
}

static void XhairFinishLoading(const XhairLoadContext& ctx) {
	if (!ctx.hadXhairPer && ctx.hadXhairOldShare) {
		for (int i = 0; i < kXhairStyleCount; ++i) {
			g_xhairTune[i] = ctx.xhairOldShare;
			g_xhairTune[i].dot = kXhairStyles[i].factory.dot;
		}
	}
	if (TexXhairIsVanillaTest(s_xhairSettings.textureMaterial)) {
		s_xhairSettings.textureMaterial[0] = 0;
		s_xhairSettings.textureSize = 80;
		s_xhairSettings.textureFullscreen = false;
	} else {
		TexXhairApplyCurrent();
	}
}

static void XhairSaveTextureMaterial(SkeetoSettingsSnapshot& out) {
	out.Print("xhair_tex_mat=%s\n", s_xhairSettings.textureMaterial);
}

static void XhairSaveStyleSettings(SkeetoSettingsSnapshot& out) {
	for (int i = 0; i < kXhairStyleCount; ++i) {
		const XhairTune& t = g_xhairTune[i];
		out.Print("xhair_p%d=%d,%d,%d,%d,%d,%d,%d,%d\n",
			i, t.color, t.size, t.length, t.gap, t.thick, t.dot, t.outline, t.alpha);
	}
	for (int i = 0; i < g_texXhairTuneCount; ++i) {
		const TexXhairTune& t = g_texXhairTune[i];
		if (!t.mat[0] || TexXhairIsVanillaTest(t.mat)) continue;
		out.Print("xhair_tex_t%d=%s,%d,%d\n", i, t.mat, t.size, t.full ? 1 : 0);
	}
}

const wchar_t* XhairStyleName() {
	const auto& name = kXhairStyles[s_xhairSettings.style].name;
	return UiText(name.id, name.chinese);
}

void XhairSetDrawHeight(int height) { g_xhairDrawH = height; }
int XhairDrawHeight() { return g_xhairDrawH; }

static float XhairHudMul() {
	int ch = g_xhairDrawH;
	if (ch < 80) {
		RECT crc{};
		ch = 1080;
		const HWND game = ResolveGameWindow(GameWindowLookup::Published);
		if (game && GetClientRect(game, &crc)) {
			const int h = crc.bottom - crc.top;
			if (h >= 80) ch = h;
		}
	}
	return ((float)ch / 1080.f) * ((float)XhairT().size / 100.f);
}

float XhairScaleF(int logical, float minv) {
	float x = (float)logical * XhairHudMul();
	if (x < minv) x = minv;
	return x;
}

int XhairWantWin() {
	const XhairTune& t = XhairT();
	const float length = XhairScaleF(t.length, 1.f);
	const float gap = (t.gap <= 0) ? 0.f : XhairScaleF(t.gap, 0.f);
	const float thick = XhairScaleF(t.thick, 1.f);
	const float outline = (t.outline <= 0) ? 0.f : XhairScaleF(t.outline, 1.f);
	const float dot = (t.dot <= 0) ? 0.f : XhairScaleF(t.dot, 1.f);
	// Circle/diamond radius is length+gap+thick; keep padding for AA + outline.
	float reach = length + gap + thick * 2.f + outline * 2.f + dot + 16.f;
	if (reach < 28.f) reach = 28.f;
	int win = (int)ceilf(reach * 2.f + 8.f);
	if (win > 512) win = 512;
	if (win < 32) win = 32;
	return win;
}

static Gdiplus::Color XhairArgb(COLORREF c, BYTE a) {
	return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

static void XhairStrokeLine(Gdiplus::Graphics& g, float x1, float y1, float x2, float y2,
	float thick, const Gdiplus::Color& col) {
	if (thick <= 0.f) return;
	Gdiplus::Pen pen(col, thick);
	pen.SetLineCap(Gdiplus::LineCapFlat, Gdiplus::LineCapFlat, Gdiplus::DashCapFlat);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	g.DrawLine(&pen, x1, y1, x2, y2);
}

static void XhairArmAA(Gdiplus::Graphics& g, float cx, float cy, float dirX, float dirY,
	float length, float thick, float gap, const Gdiplus::Color& col, float outline,
	const Gdiplus::Color& oc) {
	if (length <= 0.f || thick <= 0.f) return;
	float x1, y1, x2, y2;
	if (dirY == 0.f) {
		y1 = y2 = cy;
		if (dirX > 0.f) { x1 = cx + gap; x2 = cx + gap + length; }
		else { x1 = cx - gap; x2 = cx - gap - length; }
	} else {
		x1 = x2 = cx;
		if (dirY > 0.f) { y1 = cy + gap; y2 = cy + gap + length; }
		else { y1 = cy - gap; y2 = cy - gap - length; }
	}
	if (outline > 0.f)
		XhairStrokeLine(g, x1, y1, x2, y2, thick + outline * 2.f, oc);
	XhairStrokeLine(g, x1, y1, x2, y2, thick, col);
}

static void XhairDotAA(Gdiplus::Graphics& g, float cx, float cy, float sz,
	const Gdiplus::Color& col, float outline, const Gdiplus::Color& oc) {
	if (sz <= 0.f) return;
	const float x = cx - sz * 0.5f;
	const float y = cy - sz * 0.5f;
	if (outline > 0.f) {
		Gdiplus::SolidBrush ob(oc);
		g.FillEllipse(&ob, x - outline, y - outline, sz + outline * 2.f, sz + outline * 2.f);
	}
	Gdiplus::SolidBrush br(col);
	g.FillEllipse(&br, x, y, sz, sz);
}

static void XhairCircleAA(Gdiplus::Graphics& g, float cx, float cy, float radius, float thick,
	const Gdiplus::Color& col, float outline, const Gdiplus::Color& oc) {
	if (radius <= 0.f || thick <= 0.f) return;
	const float x = cx - radius;
	const float y = cy - radius;
	const float d = radius * 2.f;
	if (outline > 0.f) {
		Gdiplus::Pen op(oc, thick + outline * 2.f);
		g.DrawEllipse(&op, x, y, d, d);
	}
	Gdiplus::Pen pen(col, thick);
	g.DrawEllipse(&pen, x, y, d, d);
}

static void XhairRectAA(Gdiplus::Graphics& g, float l, float t, float w, float h, float thick,
	const Gdiplus::Color& col, float outline, const Gdiplus::Color& oc) {
	if (thick <= 0.f) return;
	if (outline > 0.f) {
		Gdiplus::Pen op(oc, thick + outline * 2.f);
		g.DrawRectangle(&op, l, t, w, h);
	}
	Gdiplus::Pen pen(col, thick);
	g.DrawRectangle(&pen, l, t, w, h);
}

void XhairDrawAll(Gdiplus::Graphics& g, float cx, float cy) {
	const XhairTune& t = XhairT();
	int a = (t.alpha * 255) / 100;
	if (a < 16) a = 16;
	if (a > 255) a = 255;
	const COLORREF cr = kXhairColorRgb[(t.color >= 0 && t.color < kXhairColorCount) ? t.color : 2];
	const Gdiplus::Color col = XhairArgb(cr, (BYTE)a);
	const Gdiplus::Color oc = XhairArgb(RGB(0, 0, 0), (BYTE)a);
	const float length = XhairScaleF(t.length, 1.f);
	const float gap = (t.gap <= 0) ? 0.f : XhairScaleF(t.gap, 0.f);
	const float thick = XhairScaleF(t.thick, 1.f);
	const float outline = (t.outline <= 0) ? 0.f : XhairScaleF(t.outline, 1.f);
	float dot = (t.dot <= 0) ? 0.f : XhairScaleF(t.dot, 1.f);

	auto cross = [&]() {
		XhairArmAA(g, cx, cy, 1.f, 0.f, length, thick, gap, col, outline, oc);
		XhairArmAA(g, cx, cy, -1.f, 0.f, length, thick, gap, col, outline, oc);
		XhairArmAA(g, cx, cy, 0.f, 1.f, length, thick, gap, col, outline, oc);
		XhairArmAA(g, cx, cy, 0.f, -1.f, length, thick, gap, col, outline, oc);
	};
	auto tee = [&]() {
		XhairArmAA(g, cx, cy, 1.f, 0.f, length, thick, gap, col, outline, oc);
		XhairArmAA(g, cx, cy, -1.f, 0.f, length, thick, gap, col, outline, oc);
		XhairArmAA(g, cx, cy, 0.f, 1.f, length, thick, gap, col, outline, oc);
	};
	auto xCross = [&]() {
		const float diag = 0.70710678f;
		auto arm = [&](float dx, float dy) {
			const float x1 = cx + dx * gap * diag;
			const float y1 = cy + dy * gap * diag;
			const float x2 = cx + dx * (gap + length) * diag;
			const float y2 = cy + dy * (gap + length) * diag;
			if (outline > 0.f)
				XhairStrokeLine(g, x1, y1, x2, y2, thick + outline * 2.f, oc);
			XhairStrokeLine(g, x1, y1, x2, y2, thick, col);
		};
		arm(-1.f, -1.f);
		arm(1.f, -1.f);
		arm(-1.f, 1.f);
		arm(1.f, 1.f);
	};

	switch (kXhairStyles[s_xhairSettings.style].shape) {
	case XhairShape::Cross:
		cross();
		break;
	case XhairShape::Dot:
		if (dot <= 0.f) dot = XhairScaleF(4, 1.f);
		break;
	case XhairShape::Ring:
		XhairCircleAA(g, cx, cy, length + gap, thick, col, outline, oc);
		break;
	case XhairShape::RingCross:
		XhairCircleAA(g, cx, cy, length + gap + thick, thick, col, outline, oc);
		cross();
		break;
	case XhairShape::Tee:
		tee();
		break;
	case XhairShape::Square: {
		const float r = length + gap;
		XhairRectAA(g, cx - r, cy - r, r * 2.f, r * 2.f, thick, col, outline, oc);
		break;
	}
	case XhairShape::Diamond: {
		const float r = length + gap;
		if (outline > 0.f) {
			XhairStrokeLine(g, cx, cy - r, cx + r, cy, thick + outline * 2.f, oc);
			XhairStrokeLine(g, cx + r, cy, cx, cy + r, thick + outline * 2.f, oc);
			XhairStrokeLine(g, cx, cy + r, cx - r, cy, thick + outline * 2.f, oc);
			XhairStrokeLine(g, cx - r, cy, cx, cy - r, thick + outline * 2.f, oc);
		}
		XhairStrokeLine(g, cx, cy - r, cx + r, cy, thick, col);
		XhairStrokeLine(g, cx + r, cy, cx, cy + r, thick, col);
		XhairStrokeLine(g, cx, cy + r, cx - r, cy, thick, col);
		XhairStrokeLine(g, cx - r, cy, cx, cy - r, thick, col);
		break;
	}
	case XhairShape::Chevron: {
		const float r = length + gap;
		if (outline > 0.f) {
			XhairStrokeLine(g, cx, cy - r, cx - r, cy + r * 0.5f, thick + outline * 2.f, oc);
			XhairStrokeLine(g, cx, cy - r, cx + r, cy + r * 0.5f, thick + outline * 2.f, oc);
		}
		XhairStrokeLine(g, cx, cy - r, cx - r, cy + r * 0.5f, thick, col);
		XhairStrokeLine(g, cx, cy - r, cx + r, cy + r * 0.5f, thick, col);
		break;
	}
	case XhairShape::Corners: {
		const float inn = gap;
		const float arm = length;
		auto corner = [&](float ix, float iy, float hx, float vy) {
			XhairArmAA(g, ix, iy, hx, 0.f, arm, thick, 0.f, col, outline, oc);
			XhairArmAA(g, ix, iy, 0.f, vy, arm, thick, 0.f, col, outline, oc);
		};
		corner(cx - inn, cy - inn, -1.f, -1.f);
		corner(cx + inn, cy - inn, 1.f, -1.f);
		corner(cx - inn, cy + inn, -1.f, 1.f);
		corner(cx + inn, cy + inn, 1.f, 1.f);
		break;
	}
	case XhairShape::DoubleRing: {
		const float outer = length + gap;
		float inner = outer - thick * 3.f - 2.f;
		if (inner < thick + 1.f) inner = outer * 0.55f;
		XhairCircleAA(g, cx, cy, outer, thick, col, outline, oc);
		XhairCircleAA(g, cx, cy, inner, thick, col, outline, oc);
		break;
	}
	case XhairShape::Horizontal:
		XhairArmAA(g, cx, cy, 1.f, 0.f, length, thick, gap, col, outline, oc);
		XhairArmAA(g, cx, cy, -1.f, 0.f, length, thick, gap, col, outline, oc);
		break;
	case XhairShape::Triangle: {
		const float r = length + gap;
		const float x1 = cx, y1 = cy - r;
		const float x2 = cx - r * 0.86f, y2 = cy + r * 0.5f;
		const float x3 = cx + r * 0.86f, y3 = cy + r * 0.5f;
		if (outline > 0.f) {
			const float ot = thick + outline * 2.f;
			XhairStrokeLine(g, x1, y1, x2, y2, ot, oc);
			XhairStrokeLine(g, x2, y2, x3, y3, ot, oc);
			XhairStrokeLine(g, x3, y3, x1, y1, ot, oc);
		}
		XhairStrokeLine(g, x1, y1, x2, y2, thick, col);
		XhairStrokeLine(g, x2, y2, x3, y3, thick, col);
		XhairStrokeLine(g, x3, y3, x1, y1, thick, col);
		break;
	}
	case XhairShape::X:
		xCross();
		break;
	case XhairShape::XRing:
		xCross();
		XhairCircleAA(g, cx, cy, length + gap, thick, col, outline, oc);
		break;
	}
	if (dot > 0.f)
		XhairDotAA(g, cx, cy, dot, col, outline, oc);
}

int XhairStyleSig() {
	const XhairTune& t = XhairT();
	int s = s_xhairSettings.style + 1;
	s = s * 131 + t.color;
	s = s * 131 + t.size;
	s = s * 131 + t.length;
	s = s * 131 + t.gap;
	s = s * 131 + t.thick;
	s = s * 131 + t.dot;
	s = s * 131 + t.outline;
	s = s * 131 + t.alpha;
	return s;
}

static XhairLoadContext g_xhairSettingsLoadCtx;

void XhairSettingsLoadBegin() {
	g_xhairSettingsLoadCtx = XhairLoadContext();
}

void XhairSettingsLoadEnd() {
	XhairFinishLoading(g_xhairSettingsLoadCtx);
}

static const SkeetoSettingsField kXhairFields[] = {
	SkeetoField("xhair", s_xhairSettings.enabled),
	SkeetoField("xhair_ring", s_xhairSettings.ringEnabled),
	SkeetoField("xhair_ring_color", s_xhairSettings.ringColor),
	SkeetoField("xhair_ring_mode", s_xhairSettings.ringMode),
	SkeetoField("xhair_ring_alpha", s_xhairSettings.ringAlpha),
	SkeetoField("xhair_ring_style", s_xhairSettings.ringStyle).Reject(0, kXhairRingStyleCount - 1),
	SkeetoField("xhair_ring_scale", s_xhairSettings.ringScale).Clamp(kXhairRingScaleMin, kXhairRingScaleMax),
	SkeetoField("xhair_ring_motion", s_xhairSettings.ringMotion).Reject(0, kXhairRingMotionCount - 1),
	SkeetoField("xhair_thirdperson_fix", s_xhairSettings.thirdPersonEnabled),
	SkeetoField("xhair_tp_style", s_xhairSettings.thirdPersonStyle),
	SkeetoField("xhair_tp_color", s_xhairSettings.thirdPersonColor),
	SkeetoField("xhair_tp_size", s_xhairSettings.thirdPersonSize),
	SkeetoField("xhair_style", s_xhairSettings.style),
	SkeetoField("xhair_tex", s_xhairSettings.textureEnabled),
	SkeetoField("xhair_tex_full", s_xhairSettings.textureFullscreen),
	SkeetoField("xhair_tex_size", s_xhairSettings.textureSize),
	SkeetoCustomLines(&XhairSaveTextureMaterial),
	SkeetoField("xhair_gun_debug_spread", g_optGunDebugSpread),
	SkeetoField("xhair_hide_all", s_xhairSettings.hideAll),
	SkeetoField("xhair_hide_on_reach", s_xhairSettings.hideOnReach),
	SkeetoCustomLines(&XhairSaveStyleSettings),
};

static void XhairSettingsLoad(const char* key, const char* value) {
	if (strncmp(key, "xhair", 5) != 0) return;
	char line[512];
	const int n = snprintf(line, sizeof(line), "%s=%s", key, value);
	if (n <= 0 || n >= (int)sizeof(line)) return;
	XhairLoadCustomLine(line, g_xhairSettingsLoadCtx);
}

static void XhairClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	static const char* const keys[] = {
		"xhair_tex_mat", "xhair_color", "xhair_size", "xhair_length", "xhair_gap",
		"xhair_thick", "xhair_dot", "xhair_outline", "xhair_alpha"
	};
	SkeetoSettingsVisitLiteral(ctx, visit, keys, 9);
	char key[32]{};
	for (int i = 0; i < kXhairStyleCount; ++i) {
		snprintf(key, sizeof(key), "xhair_p%d", i);
		visit(ctx, key);
	}
	for (int i = 0; i < kTexXhairMax; ++i) {
		snprintf(key, sizeof(key), "xhair_tex_t%d", i);
		visit(ctx, key);
	}
}

struct XhairSettingsReg {
	XhairSettingsReg() {
		SkeetoSettingsRegisterFields("xhair", kXhairFields, &XhairSettingsLoad, &XhairSettingsReset, true, &XhairClaims);
	}
};
static XhairSettingsReg g_xhairSettingsReg;
