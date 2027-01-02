#include "hud/satellite/skeeto_si_presence_hud.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"

#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/skeeto_paint_boundary.h"
#include "bus/engine/skeeto_netvars.h"
#include "clientux/listen/skeeto_listen_director.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "bus/helpers/skeeto_memread.h"
#include <algorithm>
#include <cstring>
#include "settings/skeeto_memory_si_settings.h"
#include "platform/skeeto_player_resource.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "hud/shared/skeeto_hud_finish.h"

static SurfOwnedHudFont siPresenceHudFontSlot;
static SurfOwnedHudFont siPresenceHudBigFontSlot;

#include <cstdio>
#include <cwchar>

// Paint owns the sample and font caches. Event/level paths publish only a reset.
static DWORD g_siPresenceHudSampleAt = 0;
static int g_siPresenceTanks = 0;
static int g_siPresenceTotal = 0;
static int g_siPresenceSmokers = 0;
static bool g_siPresenceHaveSample = false;
static std::atomic<bool> g_siPresenceResetPending{false};

namespace {
constexpr int kCommonSlots = 2048;
struct CommonPresence {
	bool host = false, authoritative = false, initialized = false;
	bool commons = false, witches = false;
	int witchValue = -1, witchCount = 0, ragdoll = -2;
	int value = -1, cursor = 1, last = 0, count = 0;
	DWORD nextSlice = 0, nextNative = 0;
	unsigned seenDeaths = 0;
	unsigned present[kCommonSlots]{};
};
CommonPresence commonPresence;
std::atomic<unsigned> commonDeaths[kCommonSlots]{};
std::atomic<unsigned> commonDeathRevision{0};

bool IsCommonNetClass(const ClientClass* cc) {
	return cc && cc->table && cc->table->name && std::strcmp(cc->table->name, "DT_Infected") == 0;
}
}
static void SiPresenceCommonReset() {
	if (commonPresence.initialized) commonPresence = {};
}

static void SiPresenceCommonClearDeaths() {
	if (commonDeathRevision.exchange(0, std::memory_order_acq_rel))
		for (auto& handle : commonDeaths) handle.store(0, std::memory_order_relaxed);
}

void SiPresenceHudOnCommonDeath(int victim) {
	if (!g_optSiPresenceCommon || !g_entlist || victim <= 0 || victim >= kCommonSlots || g_hudPostMissionQuiet)
		return;
	if (!IsCommonNetClass(EntClientClass(victim))) return;
	const unsigned handle = static_cast<unsigned>(EntGetRefHandle(EntGet(victim)));
	if (!handle || handle == ~0u || (handle & 0xfffu) != unsigned(victim)) return;
	// Remember the full identity, never just the slot: a newly spawned common
	// may reuse the slot before the next Paint. A duplicate death is idempotent.
	if (commonDeaths[victim].exchange(handle, std::memory_order_relaxed) != handle)
		commonDeathRevision.fetch_add(1, std::memory_order_release);
}

static void SiPresenceCommonSample(bool enabled, bool host, DWORD now, bool witches = false) {
	auto& s = commonPresence;
	if ((!enabled && !witches) || g_hudPostMissionQuiet || !g_entlist || EngDrawingLoading()) {
		SiPresenceCommonReset();
		return;
	}
	if (!s.initialized || s.host != host || s.commons != enabled) {
		const int previousWitches = witches && s.witches ? s.witchValue : -1;
		SiPresenceCommonReset();
		s.initialized = true;
		s.host = host;
		s.commons = enabled;
		s.witches = witches;
		s.witchValue = previousWitches;
	} else if (s.witches != witches) {
		// Start a complete Witch pass without dropping the live common count.
		s.witches = witches;
		s.witchValue = -1;
		s.witchCount = 0;
		if (witches) s.cursor = 1;
	}
	if (enabled && host && (!s.nextNative || LONG(now - s.nextNative) >= 0)) {
		s.nextNative = now + 100u;
		int count = 0;
		if (ListenLiveCommonCount(count)) {
			s.value = count;
			s.authoritative = true;
		} else if (s.authoritative) {
			const bool wasHost = s.host;
			s = {};
			s.initialized = true;
			s.host = wasHost;
			s.commons = enabled;
			s.witches = witches;
			s.nextNative = now + 100u;
		}
	}
	const bool scanCommons = enabled && !s.authoritative;
	if (!scanCommons && !witches) return;

	const auto revision = commonDeathRevision.load(std::memory_order_acquire);
	if (scanCommons && s.seenDeaths != revision) {
		s.seenDeaths = revision;
		for (int i = 1; i <= s.last; ++i) {
			if (s.present[i] && s.present[i] == commonDeaths[i].load(std::memory_order_relaxed)) {
				s.present[i] = 0;
				--s.count;
			}
		}
		if (s.value >= 0) s.value = s.count;
	}
	if (s.nextSlice && LONG(now - s.nextSlice) < 0) return;
	const int highest = (std::min)(EntHighestIndex(), kCommonSlots - 1);
	if (highest < 1) { SiPresenceCommonReset(); return; }
	for (int i = highest + 1; i <= s.last; ++i) {
		if (s.present[i]) { s.present[i] = 0; --s.count; }
	}
	s.last = highest;
	if (s.cursor > highest) { s.cursor = 1; s.witchCount = 0; }
	const int end = (std::min)(s.cursor + 255, highest);
	for (; s.cursor <= end; ++s.cursor) {
		auto* cc = EntClientClass(s.cursor);
		if (witches && cc && cc->table && cc->table->name
			&& !strcmp(cc->table->name, "DT_Witch") && !EntNetDormant(s.cursor)) {
			if (s.ragdoll == -2) s.ragdoll = FindOffset(cc->table, "m_bClientSideRagdoll");
			uint8_t dead = 0;
			if (s.ragdoll >= 0 && EntRead(EntGet(s.cursor), s.ragdoll, &dead) && !dead)
				++s.witchCount;
		}
		if (!scanCommons) continue;
		unsigned handle = 0;
		if (IsCommonNetClass(cc) && !EntNetDormant(s.cursor)) {
			handle = static_cast<unsigned>(EntGetRefHandle(EntGet(s.cursor)));
			if (handle == ~0u || (handle & 0xfffu) != unsigned(s.cursor)
				|| handle == commonDeaths[s.cursor].load(std::memory_order_relaxed)) handle = 0;
		}
		auto& previous = s.present[s.cursor];
		s.count += int(handle != 0) - int(previous != 0);
		previous = handle;
	}
	if (s.cursor > highest) {
		s.cursor = 1;
		if (witches) {
			s.witchValue = s.ragdoll == -1 ? -1 : s.witchCount;
			s.witchCount = 0;
		}
		if (scanCommons) s.value = s.count;
	} else if (scanCommons && s.value >= 0) {
		s.value = s.count;
	}
	s.nextSlice = now + 25u;
}

void SiPresenceHudResetSample() {
	SiPresenceCommonReset();
    g_siPresenceHudSampleAt = 0;
    g_siPresenceHaveSample = false;
    g_siPresenceTanks = g_siPresenceTotal = g_siPresenceSmokers = 0;
}
static void SiPresenceHudSampleImpl() {
	// Boundary invalidation precedes the 500ms throttle and any resource reads.
	// Round-end PlayerResource can still report last-round live infected.
	if (g_hudPostMissionQuiet || !g_engine || !g_entlist || !EngInGame() || EngDrawingLoading()) {
		SiPresenceHudResetSample();
		return;
	}
	const DWORD now = GetTickCount();
	if (g_siPresenceHudSampleAt && now - g_siPresenceHudSampleAt < 500u) return;
	g_siPresenceHudSampleAt = now;
	g_siPresenceHaveSample = false;
	void* pr = TabPrFindInfectedResource();
	int total = 0, smokers = 0, tanks = 0;
	auto count = [&](int zc) {
		if (zc == 8) ++tanks;
		if (zc >= 1 && zc <= 6) ++total;
		if (zc == 1) ++smokers;
	};
	if (pr) {
		for (int i = 1; i <= 32; ++i) {
			TabPrInfectedRow row{};
			if (!TabPrReadInfected(pr, i, row)) continue;
			if (row.team != 3 || row.alive == 0 || row.ghost != 0) continue;
			count(row.zombieClass);
		}
		g_siPresenceTanks = tanks;
		g_siPresenceTotal = total;
		g_siPresenceSmokers = smokers;
		g_siPresenceHaveSample = true;
		return;
	}

	// Fallback: entity slots (PVS-sensitive).
	if (g_offTeam < 0 || g_offTeam > 0x4000
		|| g_offZombieClass < 0 || g_offZombieClass > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offIsGhost < 0 || g_offIsGhost > 0x4000) return;
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!EntReadable(e) || !EntNetworkable(i)) continue;
		const int* team = (const int*)((const uint8_t*)e + g_offTeam);
		const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
		const uint8_t* life = (const uint8_t*)e + g_offLifeState;
		const uint8_t* ghost = (const uint8_t*)e + g_offIsGhost;
		if (!PtrCommitted(team) || !PtrCommitted(zc)
			|| !PtrCommitted(life) || !PtrCommitted(ghost)) continue;
		if (*team != 3 || *life != 0 || *ghost != 0) continue;
		count(*zc);
	}
	g_siPresenceTanks = tanks;
	g_siPresenceTotal = total;
	g_siPresenceSmokers = smokers;
	g_siPresenceHaveSample = true;
}

void SiPresenceHudRequestReset() {
	g_siPresenceResetPending.store(true, std::memory_order_release);
}

void SiPresenceHudPumpReset() {
	if (g_siPresenceResetPending.exchange(false, std::memory_order_acq_rel)) {
		SiPresenceCommonClearDeaths();
		SiPresenceHudResetSample();
	}
}

void SiPresenceHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY,
		g_siPresenceHudAlign, dx, dy);
}

static COLORREF SiPresenceCommonColor(int count) {
	if (count <= 0) return RGB(196, 204, 208);
	if (count < 10) return RGB(76, 222, 126);
	if (count < 20) return RGB(190, 224, 74);
	if (count <= 30) return RGB(248, 154, 58);
	if (count <= 60) return RGB(72, 148, 255);
	return RGB(190, 112, 238);
}

static COLORREF SiPresenceTotalColor(int count) {
	if (count <= 0) return RGB(196, 204, 208);
	if (count <= 3) return RGB(76, 222, 126);
	// The requested ranges overlap at six; the higher-alert orange tier wins.
	if (count < 6) return RGB(190, 224, 74);
	if (count <= 8) return RGB(248, 154, 58);
	return RGB(190, 112, 238);
}

static COLORREF SiPresenceSmokerColor(int count) {
	return count > 0 ? RGB(238, 78, 82) : RGB(196, 204, 208);
}

void BossPresenceHudNudgeScreen(int dx, int dy) {
	auto& b = g_bossPresence;
	HudNudgeAbs(&b.absolute, &b.x, &b.y, 4, dx, dy);
}

static void BossPresenceHudPaint(int sw, int sh, bool preview) {
	static SurfOwnedHudFont labelSlot, valueSlot;
	auto& b = g_bossPresence;
	const bool demo = preview && !b.tank && !b.witch;
	const bool tank = b.tank || demo, witch = b.witch || demo;
	const int sc = HudClampScale(b.scale);
	const int smallPx = HudScalePx(b.font, sc), valuePx = HudScalePx(b.font + 10, sc);
	const auto label = HudAcquireLayoutFont(smallPx, labelSlot, 700);
	const auto number = HudAcquireLayoutFont(valuePx, valueSlot, 800);
	if (!label || !number) return;
	const int largePx = (std::max)(valueSlot.linePx, labelSlot.linePx);
	const int pad = HudScalePx(8, sc), gap = HudScalePx(4, sc);
	const int width = (std::max)(SurfTextWFont(label, L"TANK"), SurfTextWFont(label, L"WITCH"))
		+ (std::max)(SurfTextWFont(number, L"888"), skfinish::DigitsWidth(largePx, L"888")) + pad * 3;
	const int height = largePx + pad;
	int x = 0, y = 0;
	// Leave room for the scaled SI panel above the initial anchor.
	if (!b.absolute) b.y = (std::max)(b.y, HudScalePx(b.y, 100));
	HudFinalizePos(&b.absolute, &b.x, &b.y, 4, sw, sh,
		tank && witch ? 2 * width + gap : width, height, &x, &y);
	auto draw = [&](const wchar_t* name, int value, COLORREF single, COLORREF multiple) {
		const COLORREF color = value <= 0 ? RGB(180, 191, 201) : value == 1 ? single : multiple;
		wchar_t text[12] = L"--";
		if (value >= 0) swprintf_s(text, L"%d", value);
		skfinish::Plate(x, y, width, height, color);
		SurfTextAt(label, x + pad, y + (height - labelSlot.linePx) / 2, color, name);
		const int right = x + width - pad;
		if (!skfinish::Digits(right - skfinish::DigitsWidth(largePx, text), y + pad / 2, largePx, color, text))
			SurfTextAt(number, right - SurfTextWFont(number, text), y + pad / 2, color, text);
		// One or two marks indicate the threat tier even without hue.
		const int rail = (width - 2 * pad - gap) / 2, bottom = y + height;
		SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), value > 0 ? 235 : 80);
		SurfFill(x + pad, bottom - HudScalePx(2, sc), x + pad + rail, bottom);
		if (value > 1) SurfFill(right - rail, bottom - HudScalePx(2, sc), right, bottom);
		x += width + gap;
	};
	if (tank) draw(L"TANK", demo ? 1 : g_siPresenceHaveSample ? g_siPresenceTanks : -1,
		RGB(255, 188, 86), RGB(255, 86, 72));
	if (witch) draw(L"WITCH", demo ? 2 : commonPresence.witchValue,
		RGB(212, 170, 255), RGB(255, 94, 179));
}

HudInfectedCounts SiPresenceHudCounts() {
	return {g_siPresenceHaveSample ? g_siPresenceTotal : -1,
		g_siPresenceHaveSample ? g_siPresenceTanks : -1, commonPresence.witchValue};
}

void SiPresenceHudPaint(int page, int bossPage, bool suiteCounts) {
	const bool preview = HudMenuPage(page);
	const bool si = HudWantsDraw(g_optSiPresenceTotal || g_optSiPresenceSmoker || g_optSiPresenceCommon, page);
	const bool boss = HudWantsDraw(g_bossPresence.tank || g_bossPresence.witch, bossPage);
	if (!suiteCounts && !si && !boss) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || !MenuEnsureSurf()) return;
	if (suiteCounts || (si && (g_optSiPresenceTotal || g_optSiPresenceSmoker)) || (boss && g_bossPresence.tank))
		SiPresenceHudSampleImpl();
	const bool commons = si && g_optSiPresenceCommon;
	SiPresenceCommonSample(commons, commons && ListenIsHost(), GetTickCount(), suiteCounts || (boss && g_bossPresence.witch));
	if (!si && !boss) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	if (boss) BossPresenceHudPaint(sw, sh, HudMenuPage(bossPage));
	if (!si) return;
	const bool showTotal = g_optSiPresenceTotal || preview;
	const bool showSmoker = g_optSiPresenceSmoker || preview;
	const bool showCommon = g_optSiPresenceCommon;
	const int cells = int(showTotal) + int(showSmoker) + int(showCommon);
	if (cells <= 0) return;
	const int sc = HudClampScale(g_siPresenceHudScale);
	const int titleSize = HudScalePx(g_siPresenceHudLayoutFont, sc);
	const int numberSize = HudScalePx(g_siPresenceHudLayoutFont + 12, sc);
	const unsigned long labelFont = HudAcquireLayoutFont(titleSize, siPresenceHudFontSlot, 700);
	const unsigned long bigFont = HudAcquireLayoutFont(numberSize, siPresenceHudBigFontSlot, 800);
	if (!labelFont || !bigFont) return;
	const int labelPx = siPresenceHudFontSlot.linePx, bigPx = siPresenceHudBigFontSlot.linePx;
	const int pad = HudScalePx(7, sc), gap = HudScalePx(3, sc);
	const int panelH = labelPx + bigPx + 3 * pad;
	const int digitW = (std::max)(SurfTextWFont(bigFont, L"888"), skfinish::DigitsWidth(bigPx, L"888"));
	struct Cell { const wchar_t* label; int value, width; COLORREF color; } strip[3]{};
	int n = 0, panelW = (cells - 1) * gap;
	auto cell = [&](const wchar_t* label, int sampled, int demo, COLORREF (*tint)(int)) {
		const int value = sampled >= 0 ? sampled : preview ? demo : -1;
		const int width = 2 * pad + (std::max)(digitW, SurfTextWFont(labelFont, label));
		strip[n++] = {label, value, width, tint(value)};
		panelW += width;
	};
	if (showTotal) cell(UiText(UiId::Text_b1024cf3, L"特感"), g_siPresenceHaveSample ? g_siPresenceTotal : -1, 4, SiPresenceTotalColor);
	if (showCommon) cell(UiText(UiId::SiPresenceCommon, L"普感"), commonPresence.value, 18, SiPresenceCommonColor);
	if (showSmoker) cell(UiText(UiId::SiPresenceSmoker, L"舌头"), g_siPresenceHaveSample ? g_siPresenceSmokers : -1, 1, SiPresenceSmokerColor);
	int x = 0, y = 0;
	HudFinalizePos(&g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY,
		g_siPresenceHudAlign, sw, sh, panelW, panelH, &x, &y);
	for (int i = 0; i < n; ++i) {
		const Cell& c = strip[i];
		skfinish::Plate(x, y, c.width, panelH, c.color, 142);
		wchar_t text[16] = L"--";
		if (c.value >= 0) swprintf_s(text, L"%d", c.value);
		const int top = y + 2 * pad + labelPx;
		SurfTextAt(labelFont, x + (c.width - SurfTextWFont(labelFont, c.label)) / 2, y + pad, RGB(228, 239, 243), c.label);
		if (!skfinish::Digits(x + (c.width - skfinish::DigitsWidth(bigPx, text)) / 2, top, bigPx, c.color, text))
			SurfTextAt(bigFont, x + (c.width - SurfTextWFont(bigFont, text)) / 2, top, c.color, text);
		x += c.width + gap;
	}
}
