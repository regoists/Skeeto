#include "hud/satellite/skeeto_haz_hud.h"
#include "clientux/system/skeeto_throw_land.h"
#include "bus/helpers/skeeto_memread.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/skeeto_infected_portrait.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

bool g_optHazMolotov = false;
bool g_optHazBileJar = false;
bool g_optHazSpitter = false;
int g_hazHudAlign = 3;
bool g_hazHudAbs = false;
int g_hazHudOffX = 0;
int g_hazHudOffY = 300;
int g_hazHudFont = 16;
int g_hazHudScale = 100;
int g_hazHudLayoutFont = 16;

static unsigned long g_hazHudFontId = 0;
static int g_hazHudFontTall = 0;
static constexpr int kHazZoneMax = 8;
// kHazMolotov / kHazBileGround / kHazSpitGround — see skeeto_throw_land.h
struct HazZoneSlot {
	int type = 0;
	float end = 0.f;
	float start = 0.f;
};
static HazZoneSlot g_hazZones[kHazZoneMax]{};

namespace {
constexpr float kStockAcidLifetime = 7.f; // CInsectSwarm::GetFlameLifetime
constexpr float kStockFireLifetime = 15.f; // inferno_flame_lifetime stock default
constexpr int kGroundSlice = 256;
constexpr DWORD kGroundIntervalMs = 32;
struct GroundHazard {
	int kind;
	unsigned handle;
	float seenAt, duration;
	bool visible;
};
GroundHazard g_groundHazards[kHazZoneMax]{};
int g_groundCursor = 1;
DWORD g_groundScanAt = 0;

float GroundDuration(int kind) {
	if (kind == kHazSpitGround) return kStockAcidLifetime;
	// The server-only variable is valid in our listen process, not on a
	// client joined to a dedicated server. A duration is not an end timestamp.
	int n = 0;
	float f = 0.f;
	if (ListenIsHost() && CvarReadPair(CvarFind("inferno_flame_lifetime"), &n, &f)
		&& std::isfinite(f) && f > 0.f)
		return f;
	return kStockFireLifetime;
}

struct GroundClass {
	const char* name;
	int kind;
	ClientClass* known = nullptr;
	int fireCount = -1;
};
GroundClass* GroundHazardClass(ClientClass* cc) {
	static GroundClass classes[]{
		{"DT_Inferno", kHazMolotov}, {"DT_InsectSwarm", kHazSpitGround}
	};
	if (!cc) return nullptr;
	for (auto& entry : classes) {
		if (entry.known == cc) return &entry;
		if (!entry.known && cc->table && cc->table->name && !strcmp(cc->table->name, entry.name)) {
			entry.known = cc;
			entry.fireCount = FindOffset(cc->table, "m_fireCount");
			return &entry;
		}
	}
	return nullptr;
}

void UpdateGroundHazards(float now) {
	if (!g_entlist || (!g_optHazMolotov && !g_optHazSpitter) || !std::isfinite(now)) return;
	const DWORD tick = GetTickCount();
	if (g_groundScanAt && LONG(tick - g_groundScanAt) < 0) return;
	g_groundScanAt = tick + kGroundIntervalMs;
	for (auto& hazard : g_groundHazards) {
		if (!hazard.handle) continue;
		if (!EntFromHandleStrict(static_cast<int>(hazard.handle))) hazard = {};
		else hazard.visible = !EntNetDormant(hazard.handle & 0xfff);
	}
	const int highest = (std::min)(EntHighestIndex(), 2047);
	if (highest < 1) return;
	const int localIndex = g_optHazMolotov ? EngLocal() : 0;
	void* local = localIndex > 0 ? EntGet(localIndex) : nullptr;
	if (g_groundCursor > highest) g_groundCursor = 1;
	const int scans = (std::min)(highest, kGroundSlice);
	GroundHazard* free = nullptr;
	for (int i = 0; i < scans; ++i) {
		if (!free) {
			for (auto& hazard : g_groundHazards)
				if (!hazard.handle) { free = &hazard; break; }
			if (!free) break;
		}
		const int index = g_groundCursor;
		if (++g_groundCursor > highest) g_groundCursor = 1;
		const GroundClass* cls = GroundHazardClass(EntClientClass(index));
		if (!cls || (cls->kind == kHazMolotov ? !g_optHazMolotov : !g_optHazSpitter)
			|| EntNetDormant(index)) continue;
		void* entity = EntGet(index);
		int fireCount = 0;
		if (!EntRead(entity, cls->fireCount, &fireCount) || fireCount <= 0) continue;
		// Preserve the existing own-throw scope for the Molotov HUD.
		if (cls->kind == kHazMolotov) {
			int owner = 0;
			if (!local || !EntRead(entity, g_offOwnerEntity, &owner)
				|| EntFromHandleStrict(owner) != local) continue;
		}
		const unsigned handle = static_cast<unsigned>(EntGetRefHandle(entity));
		if (!handle || handle == ~0u || (handle & 0xfffu) != unsigned(index)) continue;
		bool tracked = false;
		for (const auto& hazard : g_groundHazards)
			if (hazard.handle == handle) { tracked = true; break; }
		if (!tracked) {
			*free = {cls->kind, handle, now, GroundDuration(cls->kind), true};
			free = nullptr;
		}
	}
}
} // namespace
void HazHudResetPos() {
	g_hazHudAlign = 3;
	g_hazHudOffX = 0;
	g_hazHudOffY = 300;
	g_hazHudAbs = false;
}
void HazHudClearZones() {
	for (auto& hazard : g_groundHazards) hazard = {};
	g_groundCursor = 1;
	g_groundScanAt = 0;
	for (int i = 0; i < kHazZoneMax; ++i)
		g_hazZones[i] = {};
}

void HazHudClearKind(int kind) {
	for (auto& hazard : g_groundHazards)
		if (hazard.kind == kind) hazard = {};
	for (int i = 0; i < kHazZoneMax; ++i) {
		if (g_hazZones[i].type == kind)
			g_hazZones[i] = {};
	}
}

void HazHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_hazHudAbs, &g_hazHudOffX, &g_hazHudOffY, g_hazHudAlign, dx, dy);
}
void ClampHazHud() { ClampHud6(&g_hazHudAlign, &g_hazHudOffX, &g_hazHudOffY, &g_hazHudFont, g_hazHudAbs); }

bool HazHudThrowNotifyWanted() {
	return g_optHazBileJar;
}

static float HazBileJarLifetimeCvar() {
	// Ground lure ≈ 20s; no dedicated replicated cvar — use infected-bot duration as hint.
	int n = CvarGetIntRange("vomitjar_duration_infected_bot", 5, 60, 20);
	if (n < 5) n = 20;
	return (float)n;
}

void HazHudOnThrow(int kind, const float* land, float flightSec) {
	(void)land;
	if (kind != kHazBileGround || !g_optHazBileJar) return;
	if (flightSec < 0.f) flightSec = 0.f;
	if (flightSec > 8.f) flightSec = 8.f;
	const float now = EngClientCurTime();
	const float life = HazBileJarLifetimeCvar();
	if (life < 1.f) return;
	const float start = now + flightSec;
	// Shift FIFO when full.
	for (int i = kHazZoneMax - 1; i > 0; --i)
		g_hazZones[i] = g_hazZones[i - 1];
	g_hazZones[0].type = kind;
	g_hazZones[0].start = start;
	g_hazZones[0].end = start + life;
}

static void HazHudPruneZones(float now) {
	for (int i = 0; i < kHazZoneMax; ++i) {
		if (g_hazZones[i].type && g_hazZones[i].end <= now)
			g_hazZones[i] = {};
	}
}

void HazHudInvalidateFont() {
	g_hazHudFontId = 0;
	g_hazHudFontTall = 0;
}
static void HazHudEnsureFonts() {
	ClampHazHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_hazHudFont);
	if (!g_hazHudFontId || g_hazHudFontTall != want) {
		static SurfOwnedHudFont damageFont;
		unsigned long f = SurfAcquireOwnedHudFont(damageFont, want, 600, flags);
		if (f) { g_hazHudFontId = f; g_hazHudFontTall = want; }
	}
}

void HazHudPaint() {
	const bool hazOn = g_optHazMolotov || g_optHazBileJar || g_optHazSpitter;
	const bool preview = HudMenuPage(30);
	const bool layoutPeer = HudLayoutPeer(hazOn, 30);
	if (!preview && !HudWantsDraw(hazOn, 30)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	HazHudEnsureFonts();
	if (!g_hazHudFontId) return;

	const float now = EngClientCurTime();
	HazHudPruneZones(now);
	UpdateGroundHazards(now);

	struct Row { int kind; float rem; float dur; bool estimated; wchar_t label[16]; };
	Row rows[kHazZoneMax]{};
	int rowN = 0;

	auto addGroundRows = [&](int kind, bool enabled, const wchar_t* label, float previewLife) {
		const int first = rowN;
		if (enabled) {
			for (const auto& hazard : g_groundHazards) {
				if (rowN == kHazZoneMax) break;
				if (hazard.kind != kind || !hazard.visible) continue;
				auto& row = rows[rowN++];
				row.kind = kind;
				row.rem = hazard.duration - (now - hazard.seenAt);
				row.dur = hazard.duration;
				row.estimated = true;
				wcsncpy(row.label, label, 15);
			}
		}
		if ((preview || layoutPeer) && rowN == first && rowN < kHazZoneMax) {
			auto& row = rows[rowN++];
			row.kind = kind;
			row.rem = previewLife * .65f;
			row.dur = previewLife;
			row.estimated = true;
			wcsncpy(row.label, label, 15);
		}
	};
	if (g_optHazMolotov || preview || layoutPeer)
		addGroundRows(kHazMolotov, g_optHazMolotov, UiText(UiId::Text_46733245, L"地面燃烧"), kStockFireLifetime);
	if (g_optHazBileJar || preview || layoutPeer) {
		for (int i = 0; i < kHazZoneMax && rowN < kHazZoneMax; ++i) {
			if (g_hazZones[i].type != kHazBileGround) continue;
			if (now < g_hazZones[i].start) continue;
			float rem = g_hazZones[i].end - now;
			if (rem <= 0.03f) continue;
			float dur = g_hazZones[i].end - g_hazZones[i].start;
			if (dur < 0.5f) dur = HazBileJarLifetimeCvar();
			rows[rowN].kind = kHazBileGround;
			rows[rowN].rem = rem;
			rows[rowN].dur = dur;
			wcsncpy(rows[rowN].label, UiText(UiId::Text_bfc75a75, L"地面胆汁"), 15);
			++rowN;
		}
		if ((preview || layoutPeer) && rowN < kHazZoneMax) {
			bool have = false;
			for (int j = 0; j < rowN; ++j)
				if (rows[j].kind == kHazBileGround) have = true;
			if (!have) {
				rows[rowN].kind = kHazBileGround;
				rows[rowN].rem = 14.f;
				rows[rowN].dur = 20.f;
				wcsncpy(rows[rowN].label, UiText(UiId::Text_bfc75a75, L"地面胆汁"), 15);
				++rowN;
			}
		}
	}
	if (g_optHazSpitter || preview || layoutPeer)
		addGroundRows(kHazSpitGround, g_optHazSpitter, UiText(UiId::Text_95651b7a, L"酸液残留"), kStockAcidLifetime);
	if (!rowN) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_hazHudScale;

	const int pad = HudScalePx(8, sc), gap = HudScalePx(3, sc);
	const int fontH = g_hazHudFontTall;
	const int icon = (std::max)(fontH + pad, HudScalePx(26, sc));
	const int rowH = icon + pad;
	int labelW = HudScalePx(68, sc);
	for (int r = 0; r < rowN; ++r)
		labelW = (std::max)(labelW, SurfTextWFont(g_hazHudFontId, rows[r].label));
	const int prefixW = SurfTextWFont(g_hazHudFontId, L"~");
	const int timeW = prefixW + (std::max)(skfinish::DigitsWidth(fontH, L"888.8"), SurfTextWFont(g_hazHudFontId, L"888.8"));
	const int panelW = pad * 5 + icon + labelW + timeW;
	const int panelH = rowN * rowH + (rowN - 1) * gap;
	int x = 0, y = 0;
	HudFinalizePos(&g_hazHudAbs, &g_hazHudOffX, &g_hazHudOffY, g_hazHudAlign, sw, sh, panelW, panelH, &x, &y);
	const int left = x + 2 * pad + icon, right = x + panelW - pad;
	for (int r = 0; r < rowN; ++r) {
		const Row& row = rows[r];
		const int ry = y + r * (rowH + gap);
		const COLORREF color = row.kind == kHazMolotov ? RGB(255, 170, 80) :
			row.kind == kHazBileGround ? RGB(170, 232, 103) : RGB(91, 239, 191);
		skfinish::Plate(x, ry, panelW, rowH, color, 100);
		const int ix = x + pad, iy = ry + (rowH - icon) / 2;
		if (row.kind == kHazMolotov) {
			if (!skfinish::Icon(skfinish::Mark::Fire, ix, iy, icon, color))
				TeamHudTryDrawWepIconLetterbox(ix, iy, icon, icon, TW_Molly, nullptr);
		} else if (row.kind == kHazSpitGround) {
			const int id = HudBindInfectedPortrait(4);
			if (id >= 0) {
				SurfColor(172, 255, 225, 245);
				SurfDrawTextured(ix, iy, ix + icon, iy + icon, id);
			}
		} else {
			TeamHudTryDrawWepIconLetterbox(ix, iy, icon, icon, TW_Bile, nullptr);
		}
		const int ty = ry + (rowH - fontH - gap) / 2;
		SurfTextAt(g_hazHudFontId, left, ty, RGB(244, 241, 232), row.label);
		// Keep the approximation marker separate so the digit column stays aligned.
		wchar_t sec[16]{};
		const bool overtime = row.estimated && row.rem <= 0.03f;
		if (overtime) wcscpy_s(sec, L"…"); // Still visible past the estimated lifetime.
		else swprintf_s(sec, row.estimated ? L"~%.1f" : L"%.1f", row.rem);
		const wchar_t* digits = sec + (sec[0] == L'~' ? 1 : 0);
		const int dx = right - skfinish::DigitsWidth(fontH, digits);
		if (overtime || !skfinish::Digits(dx, ty, fontH, color, digits))
			SurfTextAt(g_hazHudFontId, right - SurfTextWFont(g_hazHudFontId, sec), ty, color, sec);
		else if (row.estimated) SurfTextAt(g_hazHudFontId, dx - prefixW, ty, color, L"~");
		if (!overtime) skfinish::Meter(left, ry + rowH - 2 * gap, right - left, gap, row.rem / row.dur, color);
	}
}
