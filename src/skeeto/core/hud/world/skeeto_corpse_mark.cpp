#include "hud/shared/skeeto_world_hud_scale.h"
#include "hud/world/skeeto_corpse_mark.h"
#include "hud/world/skeeto_survivor_mark_art.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/skeeto_ui_text.h"

#include <Windows.h>
#include <atomic>
#include <cstring>
#include <cwchar>

namespace {
constexpr int kMaxMarks = 8;
constexpr int kDiscoverBudget = 128;
constexpr DWORD kDiscoverMs = 200;
constexpr DWORD kNameRefreshMs = 1000;
constexpr int kGlowRange = 32767;
constexpr COLORREF kGlowColor = RGB(255, 196, 168);
constexpr float kAnchorLift = 28.f;

struct Glow {
	int handle = 0;
	int before[4]{};
	int written[4]{};
};
struct Mark {
	int handle = 0;
	int character = -1;
	float origin[3]{};
	wchar_t name[24]{};
	wchar_t text[48]{};
	unsigned long font = 0;
	int fontEpoch = 0;
	int textW = 0;
	const wchar_t* format = nullptr; // current language's template
	int textCharacter = -1;
	DWORD textAt = 0;
	Glow glow;
};
struct State {
	bool active = false;
	unsigned map = 0;
	DWORD nextDiscover = 0;
	int cursor = 33;
	int coverLeft = 0;
	int characterOff = -1;
	int originOff = -1;
	ClientClass* deathClass = nullptr;
	Mark marks[kMaxMarks]{};
	int count = 0;
} state;

std::atomic_bool deathPulse{false};

bool Finite3(const float* v) {
	return v[0] == v[0] && v[1] == v[1] && v[2] == v[2];
}

void ClearGlow(Glow& glow, bool restore) {
	if (!glow.handle) return;
	if (restore) {
		void* entity = EntFromHandleStrict(glow.handle);
		const int typeOff = CampaignOutlineGlowTypeOffset();
		int current[4]{};
		if (entity && typeOff >= 0 && EntReadBlock(entity, typeOff, current, sizeof(current))) {
			for (int i = 1; i < 3; ++i)
				if (current[i] == glow.written[i]) EntWrite(entity, typeOff + i * 4, glow.before[i]);
			if (current[3] == glow.written[3]) CampaignOutlineWriteColor(entity, glow.before[3]);
			if (current[0] == glow.written[0])
				CampaignOutlineInvokeSetGlowType((uint8_t*)entity + CampaignOutlineGlowOffset(), glow.before[0]);
		}
	}
	glow = {};
}

void ClearMarks(bool restore) {
	for (int i = 0; i < state.count; ++i) ClearGlow(state.marks[i].glow, restore);
	state.count = 0;
	state.cursor = 33;
	state.coverLeft = 0;
	state.nextDiscover = 0;
}

bool ResolveDeathClass(ClientClass* cc) {
	if (state.deathClass) return cc == state.deathClass && state.characterOff >= 0 && state.originOff >= 0;
	if (!cc || !cc->name || !cc->table || std::strcmp(cc->name, "CSurvivorDeathModel") != 0) return false;
	state.deathClass = cc;
	state.characterOff = FindOffset(cc->table, "m_nCharacterType");
	state.originOff = FindOffset(cc->table, "m_vecOrigin");
	return state.characterOff >= 0 && state.originOff >= 0;
}

bool ReadDeath(int index, int* handle, int* character, float* origin) {
	ClientClass* cc = EntClientClass(index);
	if (!ResolveDeathClass(cc)) return false;
	void* entity = EntGet(index);
	if (!entity || EntNetDormant(index)) return false;
	const int h = CampaignOutlineHandle(entity);
	int type = -1;
	float pos[3]{};
	if (!h || !EntRead(entity, state.characterOff, &type) || type < 0 || type > 7) return false;
	if (!EntReadBlock(entity, state.originOff, pos, sizeof(pos)) || !Finite3(pos)) return false;
	*handle = h;
	*character = type;
	origin[0] = pos[0]; origin[1] = pos[1]; origin[2] = pos[2];
	return true;
}

int FindMark(int handle) {
	for (int i = 0; i < state.count; ++i)
		if (state.marks[i].handle == handle) return i;
	return -1;
}

void FillName(int character, wchar_t* name, int nameN) {
	name[0] = 0;
	for (int i = 1; i <= 32; ++i) {
		void* player = EntGet(i);
		int ch = -1, team = 0;
		if (!player || g_offSurvivorCharacter < 0 || !EntRead(player, g_offSurvivorCharacter, &ch) || ch != character)
			continue;
		if (g_offTeam >= 0 && EntRead(player, g_offTeam, &team) && team != 2) continue;
		PlayerInfo pi{};
		if (EngPlayerInfo(i, &pi) && pi.name[0]) {
			MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, name, nameN);
			name[nameN - 1] = 0;
			if (name[0]) return;
		}
		break;
	}
	static const wchar_t* kFallback[] = {
		L"Nick", L"Rochelle", L"Coach", L"Ellis", L"Bill", L"Zoey", L"Francis", L"Louis"
	};
	wcsncpy_s(name, nameN, kFallback[character], _TRUNCATE);
}

void RefreshText(Mark& mark) {
	const wchar_t* format = UiText(UiId::CorpseMarkText, L"%s睡着了");
	const DWORD now = GetTickCount();
	// The name lookup scans the player slots: redo it on change or once per interval.
	if (mark.format == format && mark.textCharacter == mark.character
		&& now - mark.textAt < kNameRefreshMs) return;
	mark.format = format;
	mark.textCharacter = mark.character;
	mark.textAt = now;
	wchar_t name[24]{};
	wchar_t text[48]{};
	FillName(mark.character, name, 24);
	swprintf_s(text, format, name);
	if (wcscmp(mark.name, name) == 0 && wcscmp(mark.text, text) == 0) return;
	wcsncpy_s(mark.name, name, _TRUNCATE);
	wcsncpy_s(mark.text, text, _TRUNCATE);
	mark.font = 0;
	mark.textW = 0;
}

bool LocalCanSee() {
	const int local = EngLocal();
	void* player = local > 0 ? EntGet(local) : nullptr;
	int team = 0;
	return player && g_offTeam >= 0 && EntRead(player, g_offTeam, &team) && team != 3;
}

bool AnyDeadSurvivor() {
	if (g_offTeam < 0 || g_offLifeState < 0) return false;
	for (int i = 1; i <= 32; ++i) {
		void* player = EntGet(i);
		int team = 0;
		uint8_t life = 0;
		if (!player || !EntRead(player, g_offTeam, &team) || team != 2) continue;
		if (EntRead(player, g_offLifeState, &life) && life != 0) return true;
	}
	return false;
}

void KeepGlow(Mark& mark, void* entity) {
	if (!CampaignOutlineResolve()) return;
	const int typeOff = CampaignOutlineGlowTypeOffset();
	const int glowOff = CampaignOutlineGlowOffset();
	if (!entity || typeOff < 0 || glowOff < 0) return;
	int current[4]{};
	if (!EntReadBlock(entity, typeOff, current, sizeof(current))) return;
	if (!mark.glow.handle) {
		if (current[0] != 0) return;
		mark.glow.handle = mark.handle;
		memcpy(mark.glow.before, current, sizeof(current));
		mark.glow.written[0] = 3;
		mark.glow.written[1] = kGlowRange;
		mark.glow.written[2] = 0;
		mark.glow.written[3] = (int)kGlowColor;
		for (int i = 1; i < 3; ++i)
			if (!EntWrite(entity, typeOff + i * 4, mark.glow.written[i])) { ClearGlow(mark.glow, true); return; }
		CampaignOutlineWriteColor(entity, mark.glow.written[3]);
		CampaignOutlineInvokeSetGlowType((uint8_t*)entity + glowOff, 3);
		return;
	}
	const bool ours = current[0] == mark.glow.written[0] || current[3] == mark.glow.written[3];
	if (!ours) { mark.glow = {}; return; }
	if (current[1] != kGlowRange) EntWrite(entity, typeOff + 4, kGlowRange);
	if (current[2] != 0) EntWrite(entity, typeOff + 8, 0);
	if (current[3] != (int)kGlowColor) CampaignOutlineWriteColor(entity, (int)kGlowColor);
	if (current[0] != 3) CampaignOutlineInvokeSetGlowType((uint8_t*)entity + glowOff, 3);
}

void RefreshMarks(bool glow) {
	int kept = 0;
	for (int i = 0; i < state.count; ++i) {
		Mark mark = state.marks[i];
		void* entity = EntFromHandleStrict(mark.handle);
		int handle = 0, character = -1;
		float origin[3]{};
		const int index = mark.handle & 0xFFF;
		if (!entity || !ReadDeath(index, &handle, &character, origin) || handle != mark.handle) {
			ClearGlow(mark.glow, true);
			continue;
		}
		if (character != mark.character) mark.character = character;
		RefreshText(mark);
		mark.origin[0] = origin[0]; mark.origin[1] = origin[1]; mark.origin[2] = origin[2];
		if (glow) KeepGlow(mark, entity);
		else ClearGlow(mark.glow, true);
		state.marks[kept++] = mark;
	}
	state.count = kept;
}

void Discover() {
	if (!HandleLookupUsable()) return;
	const int highest = EntHighestIndex();
	const int hi = highest < 2047 ? highest : 2047;
	if (state.coverLeft <= 0) {
		state.cursor = 33;
		state.coverLeft = hi >= 33 ? hi - 32 : 0;
	}
	for (int n = 0; n < kDiscoverBudget && state.coverLeft > 0; ++n) {
		if (state.cursor > hi) state.cursor = 33;
		const int index = state.cursor++;
		--state.coverLeft;
		int handle = 0, character = -1;
		float origin[3]{};
		if (!ReadDeath(index, &handle, &character, origin) || FindMark(handle) >= 0) continue;
		if (state.count >= kMaxMarks) break;
		Mark& mark = state.marks[state.count++];
		mark = {};
		mark.handle = handle;
		mark.character = character;
		mark.origin[0] = origin[0]; mark.origin[1] = origin[1]; mark.origin[2] = origin[2];
		RefreshText(mark);
	}
}

}

void CorpseMarkNoteDeath() { deathPulse.store(true, std::memory_order_relaxed); }

void CorpseMarkPump(bool worldVisible, unsigned mapEpoch) {
	const bool wanted = CorpseMarkEnabled() && worldVisible && LocalCanSee();
	if (!wanted) {
		if (state.active || state.count)
			ClearMarks(EngInGame() && !EngDrawingLoading());
		state.active = false;
		return;
	}
	if (!state.active || state.map != mapEpoch) {
		ClearMarks(false);
		state.active = true;
		state.map = mapEpoch;
	}
	const bool glow = worldVisible;
	RefreshMarks(glow);
	const DWORD now = GetTickCount();
	const bool pulse = deathPulse.exchange(false, std::memory_order_relaxed);
	if (pulse) { state.coverLeft = 0; state.nextDiscover = 0; }
	if (state.coverLeft <= 0) {
		if (state.nextDiscover && (LONG)(now - state.nextDiscover) < 0) return;
		state.nextDiscover = now + kDiscoverMs;
		if (!pulse && state.count == 0 && !AnyDeadSurvivor()) return;
	}
	Discover();
	RefreshMarks(glow);
}

void CorpseMarkPaint() {
	if (!CorpseMarkEnabled() || !state.active || state.count <= 0) return;
	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 32 || sh < 32) return;
	int baseLine = 16;
	const auto baseFont = SurfAcquireWorldNamesFont(16, &baseLine);
	if (!baseFont) return;
	const int fontEpoch = SurfUiFontEpoch();
	int markH = sh / 34;
	if (markH < 28) markH = 28;
	if (markH > 40) markH = 40;
	const survivor_mark_art::Atlas* art = survivor_mark_art::Acquire(markH);
	const int baseW = art ? art->marks[survivor_mark_art::Corpse].w : 0;
	const int baseH = art ? art->marks[survivor_mark_art::Corpse].h : 0;
	struct Placed { int l, t, r, b; };
	Placed placed[kMaxMarks]{};
	int placedN = 0;
	for (int i = 0; i < state.count; ++i) {
		Mark& mark = state.marks[i];
		float world[3] = { mark.origin[0], mark.origin[1], mark.origin[2] + kAnchorLift };
		float sx = 0.f, sy = 0.f;
		WorldHudScale scale;
		if (!WorldHudProject(world, &sx, &sy, sw, sh, scale)) continue;
		int linePx = baseLine;
		unsigned long font = baseFont;
		const int tall = scale.NamePx(16);
		if (tall != 16) {
			int line = 0;
			if (auto scaled = SurfAcquireWorldNamesFont(tall, &line)) {
				font = scaled;
				linePx = line;
			}
		}
		const int iconW = scale.Px(baseW);
		const int iconH = scale.Px(baseH);
		if (sx < 0.f || sy < 0.f || sx >= sw || sy >= sh) continue;
		if (mark.font != font || mark.fontEpoch != fontEpoch || mark.textW <= 0) {
			mark.font = font;
			mark.fontEpoch = fontEpoch;
			mark.textW = SurfTextWFont(font, mark.text);
		}
		const int gap = scale.Px(5);
		const int boxW = (art ? iconW + gap : 0) + mark.textW;
		const int boxH = (art ? iconH : linePx) > linePx ? (art ? iconH : linePx) : linePx;
		int x = (int)sx - boxW / 2;
		int y = (int)sy - boxH - scale.Px(10);
		if (x < 2) x = 2;
		if (x + boxW > sw - 2) x = sw - 2 - boxW;
		if (y < 2) y = 2;
		for (int attempt = 0; attempt < kMaxMarks; ++attempt) {
			bool overlap = false;
			for (int p = 0; p < placedN; ++p) {
				if (x < placed[p].r + 3 && x + boxW + 3 > placed[p].l
					&& y < placed[p].b + 2 && y + boxH + 2 > placed[p].t) {
					y = placed[p].t - boxH - 3;
					overlap = true;
					break;
				}
			}
			if (!overlap) break;
		}
		if (y < 2) y = 2;
		if (art) {
			const int ix = x, iy = y + (boxH - iconH) / 2;
			survivor_mark_art::Blit(*art, art->marks[survivor_mark_art::Corpse], ix, iy, iconW, iconH, RGB(255, 255, 255), 245);
		}
		const int tx = x + (art ? iconW + gap : 0);
		const int ty = y + (boxH - linePx) / 2;
		SurfTextAt(font, tx + 1, ty + 1, RGB(0, 0, 0), mark.text);
		SurfTextAt(font, tx, ty, RGB(255, 226, 214), mark.text);
		if (placedN < kMaxMarks) placed[placedN++] = { x, y, x + boxW, y + boxH };
	}
}
