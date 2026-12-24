#include "hud/shared/skeeto_world_hud_scale.h"
#include "hud/world/skeeto_downed_mark.h"
#include "hud/world/skeeto_survivor_mark_art.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"

#include <Windows.h>
#include <cstring>
#include <cwchar>

namespace {
constexpr int kMaxMarks = 8;

struct Mark {
	int ent = 0;
	float world[3]{};
	wchar_t text[64]{};
};

// Per entity slot. The formatted text already covers name, character and language.
struct TextWidth {
	wchar_t text[64];
	unsigned long font;
	int fontEpoch;
	int width;
};
TextWidth widths[33]{};

bool Finite3(const float* v) {
	return v[0] == v[0] && v[1] == v[1] && v[2] == v[2];
}

bool LocalCanSee() {
	const int local = EngLocal();
	void* player = local > 0 ? EntGet(local) : nullptr;
	int team = 0;
	return player && g_offTeam >= 0 && EntRead(player, g_offTeam, &team) && team != 3;
}

void FillName(int ent, int character, wchar_t* name, int nameN) {
	name[0] = 0;
	PlayerInfo pi{};
	if (EngPlayerInfo(ent, &pi) && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, name, nameN);
		name[nameN - 1] = 0;
	}
	if (name[0]) return;
	static const wchar_t* kFallback[] = {
		L"Nick", L"Rochelle", L"Coach", L"Ellis", L"Bill", L"Zoey", L"Francis", L"Louis"
	};
	if (character < 0 || character > 7) character = 0;
	wcsncpy_s(name, nameN, kFallback[character], _TRUNCATE);
}

bool ReadDowned(int ent, int local, Mark& mark) {
	if (ent == local || EntNetDormant(ent)) return false;
	void* player = EntGet(ent);
	if (!player || g_offTeam < 0 || g_offOrigin < 0 || g_offIsIncapacitated < 0 || g_offLifeState < 0)
		return false;
	int team = 0;
	uint8_t life = 1, incap = 0;
	float origin[3]{};
	if (!EntRead(player, g_offTeam, &team) || team != 2) return false;
	if (!EntRead(player, g_offLifeState, &life) || life != 0) return false;
	if (!EntRead(player, g_offIsIncapacitated, &incap) || !incap) return false;
	if (g_offHanging >= 0) {
		uint8_t hanging = 0;
		if (EntRead(player, g_offHanging, &hanging) && hanging) return false;
	}
	if (!EntReadBlock(player, g_offOrigin, origin, sizeof(origin)) || !Finite3(origin)) return false;
	int character = 0;
	if (g_offSurvivorCharacter >= 0) EntRead(player, g_offSurvivorCharacter, &character);
	float lift = 42.f;
	if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
		float view[3]{};
		if (EntReadBlock(player, g_offViewOffset, view, sizeof(view)) && view[2] > 16.f && view[2] < 120.f)
			lift = view[2] + 9.f;
	}
	mark = {};
	mark.ent = ent;
	mark.world[0] = origin[0];
	mark.world[1] = origin[1];
	mark.world[2] = origin[2] + lift;
	wchar_t name[24]{};
	FillName(ent, character, name, 24);
	swprintf_s(mark.text, UiText(UiId::DownedMarkText, L"%s：哥哥我摔倒了"), name);
	return true;
}
}

void DownedMarkPaint() {
	if (!DownedMarkEnabled() || !LocalCanSee()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 32 || sh < 32) return;
	int baseLine = 16;
	const auto baseFont = SurfAcquireWorldNamesFont(16, &baseLine);
	if (!baseFont) return;
	int markH = sh / 34;
	if (markH < 28) markH = 28;
	if (markH > 40) markH = 40;
	const survivor_mark_art::Atlas* art = survivor_mark_art::Acquire(markH);
	const int baseW = art ? art->marks[survivor_mark_art::Downed].w : 0;
	const int baseH = art ? art->marks[survivor_mark_art::Downed].h : 0;

	const int local = EngLocal();
	Mark marks[kMaxMarks]{};
	int count = 0;
	for (int ent = 1; ent <= 32 && count < kMaxMarks; ++ent) {
		if (ReadDowned(ent, local, marks[count])) ++count;
	}
	if (count <= 0) return;

	const int clear = survivor_mark_art::StackClearance();
	const int fontEpoch = SurfUiFontEpoch();
	struct Placed { int l, t, r, b; };
	Placed placed[kMaxMarks]{};
	int placedN = 0;
	for (int i = 0; i < count; ++i) {
		Mark& mark = marks[i];
		float sx = 0.f, sy = 0.f;
		WorldHudScale scale;
		if (!WorldHudProject(mark.world, &sx, &sy, sw, sh, scale)) continue;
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
		TextWidth& cached = widths[mark.ent];
		if (cached.font != font || cached.fontEpoch != fontEpoch || cached.width <= 0
			|| wcscmp(cached.text, mark.text) != 0) {
			wcscpy_s(cached.text, mark.text);
			cached.font = font;
			cached.fontEpoch = fontEpoch;
			cached.width = SurfTextWFont(font, mark.text);
		}
		const int gap = scale.Px(5);
		const int boxW = (art ? iconW + gap : 0) + cached.width;
		const int boxH = (art ? iconH : linePx) > linePx ? (art ? iconH : linePx) : linePx;
		int x = (int)sx - boxW / 2;
		int y = (int)sy - scale.Px(clear) - boxH;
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
			survivor_mark_art::Blit(*art, art->marks[survivor_mark_art::Downed], ix, iy, iconW, iconH, RGB(255, 255, 255), 245);
		}
		const int tx = x + (art ? iconW + gap : 0);
		const int ty = y + (boxH - linePx) / 2;
		SurfTextAt(font, tx + 1, ty + 1, RGB(0, 0, 0), mark.text);
		SurfTextAt(font, tx, ty, RGB(255, 214, 150), mark.text);
		if (placedN < kMaxMarks) placed[placedN++] = { x, y, x + boxW, y + boxH };
	}
}
