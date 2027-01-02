#include "hud/world/skeeto_tank_rock_notice.h"
#include "shared/skeeto_animation_clock.h"
#include "bus/engine/skeeto_sequence_activity.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/ui_ids/world.generated.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>

static constexpr int kTankRockNoticeMax = 4;
struct TankRockNoticeSlot {
	int userId = 0;
	DWORD t0 = 0;
	DWORD duration = 0;
	int kind = 0;

	// A zero deadline is valid across a 32-bit clock wrap. Only duration zero is idle.
	DWORD Remaining(DWORD now) const {
		const DWORD elapsed = now - t0;
		return elapsed < duration ? duration - elapsed : 0;
	}
	DWORD UpdateRemaining(DWORD now) {
		const DWORD left = Remaining(now);
		if (!left && duration) *this = {};
		return left;
	}
};
static TankRockNoticeSlot g_tankRockNotice[kTankRockNoticeMax]{};
static unsigned long g_tankRockNoticeFontId = 0;
static int g_tankRockNoticeFontTall = 0;
static int g_tankRockActByKind[4]{};
static int g_tankRockKindLogLeft = 8;

void TankRockNoticeClear() {
	for (auto& slot : g_tankRockNotice) slot = {};
}

void TankRockNoticeClearUser(int userId) {
	if (userId <= 0) return;
	for (auto& slot : g_tankRockNotice)
		if (slot.userId == userId) slot = {};
}

static int TankRockNoticeLiveCount() {
	const DWORD now = SkeetoAnimationMs();
	int count = 0;
	for (auto& slot : g_tankRockNotice)
		if (slot.UpdateRemaining(now)) ++count;
	return count;
}

bool TankRockNoticeAnyLive() {
	return TankRockNoticeLiveCount() != 0;
}

// L4D2 SelectTankAttack throw sequences (left4dhooks / competitive plugins):
// 49 one-hand overhand = 右键砖, 50 underhand = E砖, 51 two-hand overhand = R砖.
static const wchar_t* TankRockKindLabel(int kind) {
	switch (kind) {
	case 1: return UiText(UiId::Text_1f610c18, L"右键砖");
	case 2: return UiText(UiId::Text_a41bfbee, L"E砖");
	case 3: return UiText(UiId::Text_76dbb07c, L"R砖");
	default: return L"Rock!";
	}
}

static int TankRockKindFromSeq(int seq) {
	if (seq == 49) return 1;
	if (seq == 50) return 2;
	if (seq == 51) return 3;
	return 0;
}

static int TankRockNoticeKindFromAnim(void* ent, int seq) {
	const int fromSeq = TankRockKindFromSeq(seq);
	if (fromSeq) {
		const int act = sequence_activity::Read(ent, seq).PositiveId();
		if (act)
			g_tankRockActByKind[fromSeq] = act;
		return fromSeq;
	}
	if (!g_tankRockActByKind[1] && !g_tankRockActByKind[2] && !g_tankRockActByKind[3])
		return 0;
	const int act = sequence_activity::Read(ent, seq).PositiveId();
	if (!act) return 0;
	for (int k = 1; k <= 3; ++k) {
		if (g_tankRockActByKind[k] && g_tankRockActByKind[k] == act)
			return k;
	}
	return 0;
}

static void TankRockNoticeSampleKind(TankRockNoticeSlot& s) {
	const int ent = EngPlayerForUserID(s.userId);
	void* e = ent > 0 ? EntGet(ent) : nullptr;
	if (!EntReadable(e)) return;
	if (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
		const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
		if (!PtrCommitted(zc) || *zc != 8) return;
	}
	const int* seqP = (const int*)((const uint8_t*)e + g_offAnimSequence);
	if (!PtrCommitted(seqP)) return;
	const int seq = *seqP;
	const int kind = TankRockNoticeKindFromAnim(e, seq);
	if (!kind) return;
	s.kind = kind;
	if (g_tankRockKindLogLeft > 0) {
		--g_tankRockKindLogLeft;
		Log("tank-rock: userid=%d seq=%d kind=%d", s.userId, seq, kind);
	}
}

static void TankRockNoticeArmUser(int userId) {
	if (!g_tankRockNoticeHud.enabled || !SkeetoFeaturesOn() || userId <= 0) return;
	const DWORD now = SkeetoAnimationMs();
	TankRockNoticeSlot* freeSlot = nullptr;
	auto* oldest = &g_tankRockNotice[0];
	for (auto& slot : g_tankRockNotice) {
		if (slot.userId == userId) {
			freeSlot = &slot;
			break;
		}
		if (!freeSlot && !slot.Remaining(now)) freeSlot = &slot;
		if (now - slot.t0 > now - oldest->t0) oldest = &slot;
	}
	auto& target = freeSlot ? *freeSlot : *oldest;
	target = {userId, now, static_cast<DWORD>(g_tankRockNoticeHud.durationMs)};
}

void TankRockNoticeOnAbilityUse(void* ev) {
	if (!g_tankRockNoticeHud.enabled || !ev) return;
	const char* ability = EvStr(ev, "ability");
	if (!ability || strcmp(ability, "ability_throw") != 0) return;
	TankRockNoticeArmUser(EvInt(ev, "userid"));
}

void TankRockNoticeOnRockKilled() {
	if (!g_tankRockNoticeHud.enabled) return;
	if (TankRockNoticeLiveCount() == 1)
		TankRockNoticeClear();
}

static void TankRockNoticeHudEnsureFonts() {
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_tankRockNoticeHud.font);
	if (!g_tankRockNoticeFontId || g_tankRockNoticeFontTall != want) {
		static SurfOwnedHudFont noticeFont;
		unsigned long f = SurfAcquireOwnedHudFont(noticeFont, want, 700, flags);
		if (f) { g_tankRockNoticeFontId = f; g_tankRockNoticeFontTall = want; }
	}
}

void TankRockNoticePaint() {
	const bool preview = HudMenuPage(kMenuPageTankRockNotice);
	if (!preview && !g_tankRockNoticeHud.enabled) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;

	struct Row {
		float rem;
		float dur;
		int kind;
	};
	Row rows[kTankRockNoticeMax]{};
	int rowN = 0;
	if (!preview) {
		const DWORD now = SkeetoAnimationMs();
		const bool canSample = g_offAnimSequence >= 0 && g_offAnimSequence <= 0x3FF0;
		bool prepared = false;
		for (auto& slot : g_tankRockNotice) {
			const DWORD left = slot.UpdateRemaining(now);
			if (!left) continue;
			if (!slot.kind && canSample) {
				if (!prepared) {
					sequence_activity::ResolveOnce();
					prepared = true;
				}
				TankRockNoticeSampleKind(slot);
			}
			rows[rowN++] = {left / 1000.f, slot.duration / 1000.f, slot.kind};
		}
	}
	if (preview || (!rowN && HudLayoutPeer(g_tankRockNoticeHud.enabled, kMenuPageTankRockNotice))) {
		const float dur = static_cast<float>(g_tankRockNoticeHud.durationMs) / 1000.f;
		rows[0] = { 1.6f, dur, 2 };
		rows[1] = { 1.1f, dur, 1 };
		rows[2] = { 0.7f, dur, 3 };
		rowN = 3;
	}
	if (!rowN) return;
	if (!MenuEnsureSurf()) return;
	TankRockNoticeHudEnsureFonts();
	if (!g_tankRockNoticeFontId) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = g_tankRockNoticeHud.scale;
	const int pad = HudScalePx(10, sc), gap = HudScalePx(4, sc);
	const int fontH = g_tankRockNoticeFontTall;
	const int rowH = fontH + 3 * gap;
	const int barW = HudScalePx(75, sc);
	const int digitW = skfinish::DigitsWidth(fontH, L"88.8");
	const int fallbackW = SurfTextWFont(g_tankRockNoticeFontId, L"88.8");
	int labelW = 0;
	for (int r = 0; r < rowN; ++r) {
		const int w = SurfTextWFont(g_tankRockNoticeFontId, TankRockKindLabel(rows[r].kind));
		if (w > labelW) labelW = w;
	}
	const int panelW = 4 * pad + labelW + barW + (digitW > fallbackW ? digitW : fallbackW);
	const int panelH = rowN * rowH + (rowN - 1) * gap;
	int x = 0, y = 0;
	TankRockNoticeHudPlace(sw, sh, panelW, panelH, &x, &y);
	for (int r = 0; r < rowN; ++r) {
		const Row& row = rows[r];
		const int ry = y + r * (rowH + gap);
		const int textY = ry + (rowH - fontH) / 2;
		const COLORREF accent = row.kind == 2 ? RGB(255, 190, 81) : row.kind == 3 ? RGB(255, 127, 161) : RGB(255, 103, 87);
		skfinish::Plate(x, ry, panelW, rowH, accent);
		SurfTextAt(g_tankRockNoticeFontId, x + pad, textY, RGB(255, 239, 224), TankRockKindLabel(row.kind));
		const int bx = x + 2 * pad + labelW;
		skfinish::Meter(bx, ry + (rowH - gap) / 2, barW, gap, row.rem / row.dur, accent);
		wchar_t sec[12]{};
		swprintf_s(sec, L"%.1f", row.rem);
		const int right = x + panelW - pad;
		if (!skfinish::Digits(right - skfinish::DigitsWidth(fontH, sec), textY, fontH, accent, sec))
			SurfTextAt(g_tankRockNoticeFontId, right - SurfTextWFont(g_tankRockNoticeFontId, sec), textY, accent, sec);
	}
}

void TankRockNoticeHudInvalidateFont() {
	g_tankRockNoticeFontId = 0;
	g_tankRockNoticeFontTall = 0;
}
