#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_netgraph_hud_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/satellite/skeeto_instrument_skin.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/pages/skeeto_netgraph_hud_menu.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cmath>

static SurfOwnedHudFont netGraphHudFontSlot;
static SurfOwnedHudFont netGraphHudFontSmSlot;

bool g_optNetGraphHud = false;
bool g_netGraphHudTexture = false;
int g_netGraphHudDetail = 0; // 0 compact, 1 full (sv/var/in/out)
int g_netGraphHudAlign = 0;
bool g_netGraphHudAbs = false;
int g_netGraphHudOffX = 24;
int g_netGraphHudOffY = 72;
int g_netGraphHudFont = 18;
int g_netGraphHudScale = 100;
int g_netGraphHudLayoutFont = 18;

DWORD g_netGraphHudSampleAt = 0;
static float g_netGraphHudFps = 0.f;
float g_netGraphHudPingMs = 0.f;
float g_netGraphHudLerpMs = 0.f;
static float g_netGraphHudInPps = 0.f;
static float g_netGraphHudOutPps = 0.f;
static float g_netGraphHudInKBps = 0.f;
static float g_netGraphHudOutKBps = 0.f;
static float g_netGraphHudSvFps = 0.f;
static float g_netGraphHudVarMs = 0.f;
static bool g_netGraphHudHaveRemote = false;
static float g_netGraphHudLossPct = 0.f;
static float g_netGraphHudChokePct = 0.f;
bool g_netGraphHudHaveNet = false;

void ClampNetGraphHud() {
	if (g_netGraphHudDetail < 0) g_netGraphHudDetail = 0;
	if (g_netGraphHudDetail > 1) g_netGraphHudDetail = 1;
	if (g_netGraphHudAlign < 0) g_netGraphHudAlign = 0;
	if (g_netGraphHudAlign > 3) g_netGraphHudAlign = 3;
	ClampHudAbsCoord(g_netGraphHudAbs, &g_netGraphHudOffX, &g_netGraphHudOffY, 0, 600);
	HudClampFont(&g_netGraphHudFont);
	g_netGraphHudScale = HudClampScale(g_netGraphHudScale);
}

// After ini keys are applied: derive layout font from the loaded face size.
// Host only calls this; do not re-clamp NetGraph fields in bus.
void NetGraphSettingsLoadEnd() {
	ClampNetGraphHud();
	g_netGraphHudLayoutFont = g_netGraphHudFont;
	HudClampFont(&g_netGraphHudLayoutFont);
}

void NetGraphHudClearSample() {
	g_netGraphHudHaveNet = false;
	g_netGraphHudHaveRemote = false;
	g_netGraphHudSampleAt = 0;
}

// Owns vanilla net_graph pin/restore. Callers only pass enable; no shared bus fields.
static bool g_netGraphHudVanillaPinned = false;
static bool g_netGraphHudVanillaHaveSnap = false;
static int g_netGraphHudVanillaSnap = 0;

void NetGraphHudApplyVanilla(bool enable) {
	if (!g_cvar) return;
	void* var = CvarFind("net_graph");
	if (!var) return;
	if (enable) {
		if (!g_netGraphHudVanillaPinned) {
			int n = 0;
			if (CvarReadPair(var, &n, nullptr)) {
				g_netGraphHudVanillaSnap = n;
				g_netGraphHudVanillaHaveSnap = true;
			}
		}
		int n = 0;
		float f = 0.f;
		if (!CvarReadPair(var, &n, &f) || n != 0)
			CvarSetInt("net_graph", 0);
		g_netGraphHudVanillaPinned = true;
		return;
	}
	if (!g_netGraphHudVanillaPinned) return;
	CvarSetInt("net_graph",
		g_netGraphHudVanillaHaveSnap ? g_netGraphHudVanillaSnap : 0);
	g_netGraphHudVanillaPinned = false;
	g_netGraphHudVanillaHaveSnap = false;
}

void NetGraphHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_netGraphHudAbs, &g_netGraphHudOffX, &g_netGraphHudOffY,
		g_netGraphHudAlign, dx, dy);
}

bool NetGraphHudRemoteFramerate(void* nc, float* outSvFps, float* outVarMs) {
	if (!nc || !outSvFps || !outVarMs || !ListenPtrLooksObject(nc)) return false;
	using Fn = void(__thiscall*)(void*, float*, float*);
	auto fn = (Fn)VGet(nc, 25);
	if (!fn || !IsExec((void*)fn)) return false;
	float frame = 0.f, stdev = 0.f;
	__try { fn(nc, &frame, &stdev); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	if (!(frame == frame) || frame <= 0.f || frame > 1.f) return false;
	if (!(stdev == stdev) || stdev < 0.f || stdev > 1.f) stdev = 0.f;
	*outSvFps = 1.f / frame;
	*outVarMs = stdev * 1000.f;
	return true;
}

float NetGraphHudLerpMsFrom(void* interpVar, void* ratioVar, void* rateVar) {
	int ni = 0, nr = 0, nu = 0;
	float interp = 0.f, ratio = 0.f, ur = 0.f;
	if (!CvarReadPair(interpVar, &ni, &interp)) interp = 0.f;
	if (!CvarReadPair(ratioVar, &nr, &ratio)) ratio = 0.f;
	if (!CvarReadPair(rateVar, &nu, &ur)) ur = 0.f;
	if (!(interp == interp) || interp < 0.f) interp = 0.f;
	if (!(ratio == ratio)) ratio = (nr > 0) ? (float)nr : 0.f;
	if (ratio <= 0.f && nr > 0) ratio = (float)nr;
	if (!(ur == ur) || ur < 1.f) ur = (nu >= 1) ? (float)nu : 20.f;
	float lerp = interp;
	if (ratio > 0.f && ur >= 1.f) {
		const float minLerp = ratio / ur;
		if (lerp < minLerp) lerp = minLerp;
	}
	if (lerp < 0.f) lerp = 0.f;
	if (lerp > 2.f) lerp = 2.f;
	return lerp * 1000.f;
}

float NetGraphHudClientLerpMs() {
	return NetGraphHudLerpMsFrom(CvarFind("cl_interp"), CvarFind("cl_interp_ratio"), CvarFind("cl_updaterate"));
}

void NetGraphHudSample() {
	static DWORD s_fpsAt = 0;
	static unsigned s_frames = 0;
	const DWORD now = GetTickCount();
	++s_frames;
	if (!s_fpsAt) s_fpsAt = now;
	const DWORD fpsDt = now - s_fpsAt;
	if (fpsDt >= 250) {
		const float instant = (float)s_frames * 1000.f / (float)fpsDt;
		g_netGraphHudFps = g_netGraphHudFps > 0.f
			? g_netGraphHudFps * 0.55f + instant * 0.45f : instant;
		s_frames = 0;
		s_fpsAt = now;
	}
	if (g_netGraphHudSampleAt && now - g_netGraphHudSampleAt < 250) return;
	g_netGraphHudSampleAt = now;
	void* nc = EngNetChanFromClient();
	if (!nc) {
		g_netGraphHudHaveNet = false;
		return;
	}
	// Source INetChannelInfo slots: AvgLatency 10, loss 11, choke 12,
	// AvgData 13, AvgPackets 14, GetRemoteFramerate 25. Flow 0=out, 1=in.
	const float ping = NetGraphHudChanFloat(nc, 10, 0, 0.f, 10.f);
	const float loss = NetGraphHudChanFloat(nc, 11, 1, 0.f, 1.f);
	const float choke = NetGraphHudChanFloat(nc, 12, 1, 0.f, 1.f);
	const float outData = NetGraphHudChanFloat(nc, 13, 0, 0.f, 10e6f);
	const float inData = NetGraphHudChanFloat(nc, 13, 1, 0.f, 10e6f);
	const float outPackets = NetGraphHudChanFloat(nc, 14, 0, 0.f, 100000.f);
	const float inPackets = NetGraphHudChanFloat(nc, 14, 1, 0.f, 100000.f);
	if (ping < 0.f || outPackets < 0.f || inPackets < 0.f) {
		g_netGraphHudHaveNet = false;
		g_netGraphHudHaveRemote = false;
		return;
	}
	g_netGraphHudPingMs = ping * 1000.f;
	g_netGraphHudLerpMs = NetGraphHudClientLerpMs();
	g_netGraphHudOutPps = outPackets;
	g_netGraphHudInPps = inPackets;
	g_netGraphHudOutKBps = outData >= 0.f ? outData / 1024.f : 0.f;
	g_netGraphHudInKBps = inData >= 0.f ? inData / 1024.f : 0.f;
	g_netGraphHudLossPct = loss >= 0.f ? loss * 100.f : 0.f;
	g_netGraphHudChokePct = choke >= 0.f ? choke * 100.f : 0.f;
	float svFps = 0.f, varMs = 0.f;
	g_netGraphHudHaveRemote = NetGraphHudRemoteFramerate(nc, &svFps, &varMs);
	if (g_netGraphHudHaveRemote) {
		g_netGraphHudSvFps = svFps;
		g_netGraphHudVarMs = varMs;
	}
	g_netGraphHudHaveNet = true;
}

void NetGraphHudCompact(wchar_t (&out)[96]) {
	if (g_netGraphHudHaveNet)
		swprintf_s(out,L"FPS  %.0f    PING  %.0f ms    LERP  %.1f",g_netGraphHudFps,g_netGraphHudPingMs,g_netGraphHudLerpMs);
	else swprintf_s(out,L"FPS  %.0f    PING  --    LERP  --",g_netGraphHudFps);
}

void NetGraphHudPaint() {
	const bool preview = HudMenuPage(kMenuPageNetGraphHud);
	if (!HudWantsDraw(g_optNetGraphHud, kMenuPageNetGraphHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || !MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = HudClampScale(g_netGraphHudScale);
	const int mainPx = (std::max)(kSurfOwnedFontMinPx, HudScalePx(g_netGraphHudLayoutFont, sc));
	const int smPx = (std::max)(kSurfOwnedFontMinPx, HudScalePx(HudSmLayoutBase(g_netGraphHudLayoutFont), sc));
	const unsigned long mainFont = HudAcquireLayoutFont(mainPx, netGraphHudFontSlot, 700);
	const unsigned long smFont = HudAcquireLayoutFont(smPx, netGraphHudFontSmSlot, 600);
	if (!mainFont || !smFont) return;
	const bool full = g_netGraphHudDetail != 0;
	const float fps = g_netGraphHudFps > 0.f ? g_netGraphHudFps : 0.f;
	const bool have = g_netGraphHudHaveNet || preview;
	const bool haveRemote = g_netGraphHudHaveRemote || preview;
	const float ping = g_netGraphHudHaveNet ? g_netGraphHudPingMs : (preview ? 28.f : 0.f);
	const float lerp = g_netGraphHudHaveNet ? g_netGraphHudLerpMs : (preview ? 16.7f : 0.f);
	const float inP = g_netGraphHudHaveNet ? g_netGraphHudInPps : (preview ? 91.1f : 0.f);
	const float outP = g_netGraphHudHaveNet ? g_netGraphHudOutPps : (preview ? 100.8f : 0.f);
	const float inK = g_netGraphHudHaveNet ? g_netGraphHudInKBps : (preview ? 12.4f : 0.f);
	const float outK = g_netGraphHudHaveNet ? g_netGraphHudOutKBps : (preview ? 4.8f : 0.f);
	const float svFps = haveRemote ? (g_netGraphHudHaveRemote ? g_netGraphHudSvFps : 194.2f) : 0.f;
	const float varMs = haveRemote ? (g_netGraphHudHaveRemote ? g_netGraphHudVarMs : 0.25f) : 0.f;
	const float loss = g_netGraphHudHaveNet ? g_netGraphHudLossPct : 0.f;
	const float choke = g_netGraphHudHaveNet ? g_netGraphHudChokePct : 0.f;
	auto pingColor = [](float ms) -> COLORREF {
		if (ms < 40.f) return RGB(80, 230, 145);
		if (ms < 60.f) return RGB(248, 222, 112);
		if (ms <= 80.f) return RGB(235, 142, 48);
		return RGB(255, 86, 72);
	};
	auto qualityColor = [](float pct) -> COLORREF {
		if (pct > 3.f) return RGB(255, 112, 92);
		if (pct > 1.f) return RGB(255, 210, 92);
		return RGB(150, 225, 178);
	};
	const COLORREF pingCol = have ? pingColor(ping) : RGB(210, 220, 224);
	if (g_netGraphHudTexture) {
		using namespace instrument;
		struct Cell { wchar_t text[64]; COLORREF color; };
		constexpr COLORREF white = RGB(242, 248, 246), muted = RGB(195, 207, 218);
		Cell header[3]{{L"", white}, {L"", have && ping >= 40.f ? pingCol : white}, {L"",white}};
		Cell in[3]{{L"",white},{L"",muted},{L"",loss > 1.f ? qualityColor(loss) : white}};
		Cell out[3]{{L"",white},{L"",muted},{L"",choke > 1.f ? qualityColor(choke) : white}};
		swprintf_s(header[0].text, L"FPS %.0f", fps);
		if (have) {
			swprintf_s(header[1].text, L"PING %.0f ms", ping);
			swprintf_s(header[2].text, L"LERP %.1f", lerp);
		} else {
			wcscpy_s(header[1].text, L"PING --");
			wcscpy_s(header[2].text, L"LERP --");
		}
		swprintf_s(in[0].text, L"SV Tick %.1f", inP);
		swprintf_s(out[0].text, L"CL Tick %.1f", outP);
		if (full) {
			if (haveRemote) {
				swprintf_s(in[1].text, L"SV %.1f", svFps);
				swprintf_s(out[1].text, L"VAR %.2f ms", varMs);
			} else {
				wcscpy_s(in[1].text, L"SV --"); wcscpy_s(out[1].text, L"VAR --");
			}
		}
		swprintf_s(in[2].text, L"LOSS %.1f%%", loss);
		swprintf_s(out[2].text, L"CHOKE %.1f%%", choke);
		wchar_t inRate[64]{}, outRate[64]{};
		if (full) {
			swprintf_s(inRate, L"IN %.1f k/s", inK);
			swprintf_s(outRate, L"OUT %.1f k/s", outK);
		}
		Size size{HudScalePx(306, sc), HudScalePx(full ? 148 : 98, sc)};
		const int readH = mainPx + (full ? smPx + HudScalePx(2, sc) : 0);
		for (int i = 0; i < 3; ++i)
			size = Fit(size, NetworkHeader[i], SurfTextWFont(mainFont, header[i].text), mainPx);
		for (int row = 0; row < (full ? 3 : 2); ++row) {
			const int i = !full && row == 1 ? 2 : row;
			size = Fit(size, NetworkLane(false, full, row), SurfTextWFont(mainFont, in[i].text), row ? mainPx : readH);
			size = Fit(size, NetworkLane(true, full, row), SurfTextWFont(mainFont, out[i].text), row ? mainPx : readH);
		}
		const Area rxTop = NetworkLane(false, full, 0), txTop = NetworkLane(true, full, 0);
		if (full) {
			size = Fit(size, rxTop, SurfTextWFont(smFont, inRate), readH);
			size = Fit(size, txTop, SurfTextWFont(smFont, outRate), readH);
		}
		const int material = ResolvePlate(Network, size, sw, sh);
		if (material >= 0) {
			int px = 0, py = 0;
			HudFinalizePos(&g_netGraphHudAbs, &g_netGraphHudOffX, &g_netGraphHudOffY,
				g_netGraphHudAlign, sw, sh, size.w, size.h, &px, &py);
			// The top of the original plate is one continuous rail with one connector per side.
			if (DrawPlatePart(Network, material, px, py, size, {0,0,100,34}, {0,0,512,84})) {
				FillPlateArea(px, py, size, {5,34,95,97}, 15, 18, 28, 108);
				FillPlateArea(px, py, size, {49,35,51,96}, 110, 108, 130, 100);
				FillPlateArea(px, py, size, {9,34,44,36}, 84, 177, 205, 150);
				FillPlateArea(px, py, size, {56,34,92,36}, 208, 172, 125, 150);
				DrawPlatePart(Network, material, px, py, size, {47,53,53,71}, {236,175,276,218});
				auto draw = [&](Area a, const Cell& cell, int height) {
					SurfTextAt(mainFont, px + Px(size.w, a.left), CenterY(py, size, a, height), cell.color, cell.text);
				};
				for (int i = 0; i < 3; ++i) draw(NetworkHeader[i], header[i], mainPx);
				for (int row = 0; row < (full ? 3 : 2); ++row) {
					const int i = !full && row == 1 ? 2 : row;
					draw(NetworkLane(false, full, row), in[i], row ? mainPx : readH);
					draw(NetworkLane(true, full, row), out[i], row ? mainPx : readH);
				}
				if (full) {
					const int y2 = CenterY(py, size, rxTop, readH) + readH - smPx;
					SurfTextAt(smFont, px + Px(size.w, rxTop.left), y2, muted, inRate);
					SurfTextAt(smFont, px + Px(size.w, txTop.left), y2, muted, outRate);
				}
				return;
			}
		}
	}
	// Reserve the normal range, then grow for a long live sample. Ping
	// and interpolation no longer collide in large fonts or high latency.
	const int pad = HudScalePx(10, sc), gap = HudScalePx(full ? 6 : 4, sc);
	const int padY = HudScalePx(full ? 10 : 6, sc);
	const int digitH = mainPx + HudScalePx(1, sc);
	const int smallH = netGraphHudFontSmSlot.linePx;
	const int rowH = smallH + HudScalePx(full ? 3 : 1, sc);
	const int headlineH = (std::max)({digitH, smallH, netGraphHudFontSlot.linePx});
	const wchar_t* labels[] = {L"FPS", L"PING", L"LERP"};
	const COLORREF ink[] = {RGB(255, 249, 231), pingCol, RGB(162, 219, 249)};
	wchar_t values[3][24] = {L"", L"--", L"--"};
	swprintf_s(values[0], L"%.0f", fps);
	if (have) {
		swprintf_s(values[1], L"%.0f", ping);
		swprintf_s(values[2], L"%.1f", lerp);
	}
	int widths[3]{}, numbers[3]{}, fallbackWidths[3]{};
	const int unitW = SurfTextWFont(smFont, L"ms");
	int headerW = 0;
	for (int i = 0; i < 3; ++i) {
		fallbackWidths[i] = SurfTextWFont(mainFont, values[i]);
		numbers[i] = skfinish::DigitsWidth(digitH, values[i]);
		widths[i] = SurfTextWFont(smFont, labels[i]) + gap + (i ? unitW + gap / 2 : 0)
			+ (std::max)({numbers[i], fallbackWidths[i],
				skfinish::DigitsWidth(digitH, i == 2 ? L"00.0" : L"000")});
		headerW += widths[i];
	}
	const wchar_t* names[4][2] = {{L"SV Tick", L"CL Tick"}, {L"IN", L"OUT"}, {L"SV", L"VAR"}, {L"LOSS", L"CHOKE"}};
	wchar_t samples[4][2][32]{};
	swprintf_s(samples[0][0], L"%.1f", inP);
	swprintf_s(samples[0][1], L"%.1f", outP);
	if (full) {
		swprintf_s(samples[1][0], L"%.1f k/s", inK);
		swprintf_s(samples[1][1], L"%.1f k/s", outK);
		if (haveRemote) {
			swprintf_s(samples[2][0], L"%.1f", svFps);
			swprintf_s(samples[2][1], L"%.2f ms", varMs);
		} else {
			wcscpy_s(samples[2][0], L"--");
			wcscpy_s(samples[2][1], L"--");
		}
	}
	swprintf_s(samples[3][0], L"%.1f%%", loss);
	swprintf_s(samples[3][1], L"%.1f%%", choke);
	int laneW = 0, sampleW[4][2]{};
	for (int i = 0; i < 4; ++i) {
		if (!full && i != 0 && i != 3) continue;
		for (int c = 0; c < 2; ++c) {
			sampleW[i][c] = SurfTextWFont(smFont, samples[i][c]);
			laneW = (std::max)(laneW, SurfTextWFont(smFont, names[i][c]) + gap + sampleW[i][c]);
		}
	}
	const int inner = (std::max)(laneW * 2, headerW) + pad * 2;
	const int panelW = inner + pad * 2;
	const int panelH = padY * 2 + headlineH + gap * 2 + (full ? 4 : 2) * rowH;
	int x = 0, y = 0;
	HudFinalizePos(&g_netGraphHudAbs, &g_netGraphHudOffX, &g_netGraphHudOffY,
		g_netGraphHudAlign, sw, sh, panelW, panelH, &x, &y);
	skfinish::Plate(x, y, panelW, panelH, pingCol, preview ? 160 : 115);
	const int tx = x + pad, cy = y + padY + headlineH / 2;
	const COLORREF muted = RGB(177, 201, 218);
	int hx = tx;
	for (int i = 0; i < 3; ++i) {
		SurfTextAt(smFont, hx, cy - smallH / 2, muted, labels[i]);
		const int end = hx + widths[i] - (i ? unitW + gap / 2 : 0);
		if (!skfinish::Digits(end - numbers[i], cy - digitH / 2, digitH, ink[i], values[i]))
			SurfTextAt(mainFont, end - fallbackWidths[i], cy - netGraphHudFontSlot.linePx / 2, ink[i], values[i]);
		if (i) SurfTextAt(smFont, hx + widths[i] - unitW, cy - smallH / 2, muted, L"ms");
		hx += widths[i] + (inner - headerW) / 2;
	}
	const COLORREF channels[2] = {RGB(128, 213, 247), RGB(252, 195, 117)};
	for (int c = 0; c < 2; ++c) {
		const int lx = tx + c * (inner / 2 + pad), end = lx + inner / 2 - pad;
		int ty = y + padY + headlineH + gap;
		const COLORREF tone = channels[c];
		SurfColor(GetRValue(tone), GetGValue(tone), GetBValue(tone), 112);
		SurfFill(lx, ty, end, ty + 1);
		ty += gap;
		for (int i = 0; i < 4; ++i) {
			if (!full && i != 0 && i != 3) continue;
			SurfTextAt(smFont, lx, ty, tone, names[i][c]);
			SurfTextAt(smFont, end - sampleW[i][c], ty, i == 3 ? qualityColor(c ? choke : loss) :
				RGB(224, 234, 243), samples[i][c]);
			ty += rowH;
		}
	}
}

static const SkeetoSettingsField kNetgraphHudFields[] = {
	SkeetoField("netgraphhud", g_optNetGraphHud),
	SkeetoField("netgraphhud_detail", g_netGraphHudDetail),
	SkeetoField("netgraphhud_abs", g_netGraphHudAbs),
	SkeetoField("netgraphhud_align", g_netGraphHudAlign),
	SkeetoField("netgraphhud_offset_x", g_netGraphHudOffX),
	SkeetoField("netgraphhud_offset_y", g_netGraphHudOffY),
	SkeetoField("netgraphhud_font", g_netGraphHudFont),
	SkeetoField("netgraphhud_scale", g_netGraphHudScale),
	SkeetoField("netgraphhud_texture", g_netGraphHudTexture),
};

static void NetgraphHudSettingsReset() {
	g_netGraphHudLayoutFont = 18;
	NetGraphHudClearSample();
}

struct NetgraphHudSettingsReg {
	NetgraphHudSettingsReg() {
		SkeetoSettingsRegisterFields("netgraph_hud", kNetgraphHudFields, nullptr, &NetgraphHudSettingsReset);
	}
};
static NetgraphHudSettingsReg g_netgraphHudSettingsReg;

bool NetGraphHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageNetGraphHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const NetGraphHudMenuItem* item = MenuRowAt(kNetGraphHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case NetGraphHudMenuAction::Toggle:
		g_optNetGraphHud = !g_optNetGraphHud;
		NetGraphHudApplyVanilla(g_optNetGraphHud);
		if (!g_optNetGraphHud) NetGraphHudClearSample();
		break;
	case NetGraphHudMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case NetGraphHudMenuAction::CycleDetail:
		return MenuSelectChoice(digit);
	case NetGraphHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case NetGraphHudMenuAction::ResetPosition:
		g_netGraphHudAlign = 0;
		g_netGraphHudAbs = false;
		g_netGraphHudOffX = 24;
		g_netGraphHudOffY = 72;
		break;
	default:
		return false;
	}
	ClampNetGraphHud();
	SaveSettings();
	Log("menu: netgraphhud=%d detail=%d ox=%d oy=%d font=%d scale=%d",
		g_optNetGraphHud ? 1 : 0, g_netGraphHudDetail, g_netGraphHudOffX, g_netGraphHudOffY,
		g_netGraphHudFont, g_netGraphHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool NetGraphHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageNetGraphHud) return false;
	const auto* selected = MenuRowAt(kNetGraphHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == NetGraphHudMenuAction::CycleDetail) {
		g_netGraphHudDetail = g_netGraphHudDetail ? 0 : 1;
		SaveSettings();
		return true;
	}
	if (selected && selected->action == NetGraphHudMenuAction::ToggleTexture) {
		g_netGraphHudTexture = !g_netGraphHudTexture;
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) {
		g_netGraphHudFont = ClampAdd(g_netGraphHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_netGraphHudLayoutFont = g_netGraphHudFont;
		SaveSettings();
	} else {
		g_netGraphHudScale = ClampAdd(g_netGraphHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_netGraphHudScale = HudClampScale(g_netGraphHudScale);
		SaveSettings();
	}
	return true;
}
