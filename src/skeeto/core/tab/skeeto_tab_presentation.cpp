#include "tab/skeeto_tab_presentation.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "panels/skeeto_panel_text_fit.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/statistics.generated.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

namespace tab_ui {
namespace {
constexpr COLORREF kEnemy = RGB(236, 84, 96);
constexpr COLORREF kInk = RGB(13, 13, 23);

void Rect(int x0, int y0, int x1, int y1, COLORREF c, int a) {
	TbFill(x0, y0, x1, y1, GetRValue(c), GetGValue(c), GetBValue(c), a);
}

void TeamLabels(const Header& h, wchar_t (&text)[3][64]) {
	swprintf_s(text[0], UiText(UiId::TabBoardChipSurv, L"生还者 %d"), h.survivors);
	if (h.infected > 0)
		swprintf_s(text[1], UiText(UiId::TabBoardChipInf, L"感染者 %d"), h.infected);
	if (h.spectators > 0)
		swprintf_s(text[2], UiText(UiId::TabBoardChipSpec, L"旁观 %d"), h.spectators);
}

void Illustration(const Stage& s) {
	// The line-height floor at small scales shouldn't stretch the banner
	// across the title. Preserve the drawing's aspect ratio instead.
	const int h = s.U(s.d.head), top = s.y0 + (s.headH - h) / 2;
	panel_ui::Banner(s.ps, s.x1 - h * 44 / 10, top, s.x1, top + h);
}

void Classic(const Stage& s, Header& h) {
	const int y = s.y0 + s.U(22);
	Rect(s.X(8), s.y0, s.x1 - s.U(8), s.y0 + s.U(3), h.localInfected ? kEnemy : s.accent(), 255);
	panel_text::Fit(h.detail, s.x1 - s.x0 - s.U(40), s.smallFont);
	TbText(s.smallFont, s.X(20), s.y0 + s.U(44), s.smallPx, s.d.muted, h.detail);

	const int pad = s.U(8);
	int xr = s.x1 - s.U(18);
	wchar_t chip[3][64]{};
	TeamLabels(h, chip);
	const COLORREF bg[] = { s.accent(), kEnemy, RGB(70, 76, 90) };
	const COLORREF fg[] = { RGB(10, 24, 20), RGB(255, 255, 255), RGB(210, 216, 226) };
	for (int i = 2; i >= 0; --i) {
		if (!chip[i][0]) continue;
		xr -= SurfTextWFont(s.smallFont, chip[i]) + pad * 2;
		s.Badge(xr, y, s.U(20), pad, chip[i], bg[i], i == 2 ? 230 : 210, fg[i]);
		if (i) xr -= s.U(6);
	}
	wchar_t suffix[52]{};
	if (h.chapter[0]) swprintf_s(suffix, L"  %s", h.chapter);
	panel_text::Fit(h.title, xr - s.U(12) - s.X(20) - SurfTextWFont(s.title, suffix), s.title);
	wcscat_s(h.title, suffix);
	TbText(s.title, s.X(20), y, s.titlePx, s.ps.text, h.title);
}

// Team labels are sized from the localized text. The center variant is
// balanced as one line and never competes with the moon or the title.
void Roster(const Stage& s, const Header& h, int x, int cy, bool centered, bool stamp) {
	wchar_t chip[3][64]{};
	TeamLabels(h, chip);
	const int gap = s.U(stamp ? 6 : 22), pad = s.U(stamp ? 16 : 5);
	const int ht = (std::max)(s.U(21), s.smallPx + 2);
	const COLORREF team[] = { s.accent(), RGB(255, 131, 139), s.d.muted };
	int widths[3]{}, total = 0;
	for (int i = 0; i < 3; ++i) {
		if (!chip[i][0]) continue;
		widths[i] = SurfTextWFont(s.smallFont, chip[i]) + pad * 2;
		total += widths[i] + gap;
	}
	if (centered) x -= (total - gap) / 2;
	for (int i = 0; i < 3; ++i) {
		if (!widths[i]) continue;
		const bool active = i == (h.localInfected ? 1 : 0);
		if (stamp) {
			panel_ui::Slab(s.ps, x, cy - ht / 2, x + widths[i], cy - ht / 2 + ht,
				active ? team[i] : RGB(113, 73, 211), active ? 255 : 165);
		} else if (centered) {
			if (i) panel_ui::Fleck(s.ps, x - gap / 2, cy, s.U(10), 188);
		} else {
			const int tick = s.U(active ? 12 : 5);
			Rect(x - s.U(5), cy - tick / 2, x - s.U(2), cy - tick / 2 + tick, team[i], 255);
		}
		TbText(s.smallFont, x + pad, cy, s.smallPx,
			stamp ? (active ? kInk : s.ps.text) : team[i], chip[i]);
		x += widths[i] + gap;
	}
}

// Route plate: an illuminated mark sweeps along the calibrated waterline
// on entry. The locator returns to the edge, leaving the map name stable.
void Tide(const Stage& s, Header& h) {
	const int x = s.X(118), y = s.y0, H = s.headH, right = s.X(717);
	const int titleY = y + H * 30 / 100;
	Illustration(s);
	panel_ui::Crest(s.ps, s.X(53), y + H * 47 / 100, s.U(66));
	Rect(s.X(97), y + H / 6, s.X(97) + 1, y + H * 4 / 5, s.accent(), 95);

	if (*h.chapter) {
		const int pad = s.U(13), hh = (std::max)(s.U(23), s.smallPx + 3);
		const int chipW = SurfTextWFont(s.smallFont, h.chapter) + 2 * pad;
		panel_text::Fit(h.title, right - x - chipW - s.U(14), s.title);
		const int left = x + SurfTextWFont(s.title, h.title) + s.U(14);
		panel_ui::Slab(s.ps, left, titleY - hh / 2, left + chipW, titleY - hh / 2 + hh, s.accent(), 42);
		TbText(s.smallFont, left + pad, titleY, s.smallPx, s.accent(), h.chapter);
	} else {
		panel_text::Fit(h.title, right - x, s.title);
	}
	TbText(s.title, x, titleY, s.titlePx, s.ps.text, h.title);
	panel_text::Fit(h.detail, right - x, s.smallFont);
	TbText(s.smallFont, x, y + H * 56 / 100, s.smallPx, s.d.muted, h.detail);
	Roster(s, h, x + s.U(4), y + H * 78 / 100, false, false);

	const int rail = y + H - s.U(4);
	const int x0 = s.X(20), w = s.X(735) - x0, x1 = x0 + (int)(w * s.ps.enter);
	Rect(x0, rail, x1, rail + 1, s.accent(), 95);
	for (int i = 0; i <= 24; ++i) {
		const int at = x0 + i * w / 24;
		if (at > x1) break;
		Rect(at, rail - s.U(i % 4 ? 2 : 5), at + 1, rail, s.accent(), i % 4 ? 86 : 170);
	}
	panel_ui::Fleck(s.ps, x1, rail, s.U(12), 228);
}

// A two-ink record sleeve. A pink misregistered print settles under the
// chartreuse title, with a short array of moving level meters at its tail.
void Beat(const Stage& s, Header& h) {
	const int y = s.y0, H = s.headH, cy = y + H * 29 / 100;
	const int left = s.X(103), right = s.X(690);
	const int offset = s.U(4) + (int)(s.U(16) * (1.f - s.ps.enter));
	Illustration(s);
	panel_ui::Slab(s.ps, s.X(18) + offset, y + H / 10 + s.U(4),
		right + offset, y + H * 49 / 100 + s.U(4), s.highlight());
	panel_ui::Slab(s.ps, s.X(18), y + H / 10, right, y + H * 49 / 100, s.accent());
	panel_ui::Crest(s.ps, s.X(57), cy, s.U(64));
	int edge = right - s.U(24);
	if (*h.chapter) {
		const int pad = s.U(14), hh = (std::max)(s.U(24), s.smallPx + 2);
		const int x = edge - SurfTextWFont(s.smallFont, h.chapter) - pad * 2;
		panel_ui::Slab(s.ps, x, cy - hh / 2, edge, cy - hh / 2 + hh, kInk);
		TbText(s.smallFont, x + pad, cy, s.smallPx, s.accent(), h.chapter);
		edge = x - s.U(12);
	}
	panel_text::Fit(h.title, edge - left, s.title);
	TbText(s.title, left, cy, s.titlePx, kInk, h.title);
	panel_text::Fit(h.detail, s.X(590) - s.X(28), s.smallFont);
	TbText(s.smallFont, s.X(28), y + H * 64 / 100, s.smallPx, s.ps.text, h.detail);
	Roster(s, h, s.X(21), y + H * 855 / 1000, false, true);

	const int base = y + H - s.U(10);
	if (s.U(600) < s.smallPx * 26) return; // reserve the entire line for the team chips
	for (int i = 0; i < 11; ++i) {
		const float wave = sinf(s.ps.phase * 25.13274f + (float)(i * i + i) * .7f);
		const int ht = s.U(5) + (int)(s.U(13) * (1.f + wave) * s.ps.enter);
		const int xx = s.X(604 + 7 * i);
		Rect(xx, base - ht, xx + s.U(4), base, i % 3 == 0 ? s.highlight() : s.accent(), 220);
	}
}

// Moon viewing: a balanced three-line inscription, loose petals and a
// pair of gilded rules. Keep the brush seal and the illustration apart.
void Tsuki(const Stage& s, Header& h) {
	const int y = s.y0, H = s.headH, mid = s.X(395), width = s.U(548);
	Illustration(s);
	panel_ui::Crest(s.ps, s.X(60), y + H / 2, s.U(68));
	const int chapterY = y + H * 16 / 100;
	const int delta = SurfTextWFont(s.smallFont, h.chapter) / 2 + s.U(14);
	TbTextCenter(s.smallFont, mid, chapterY, s.smallPx, s.accent(), h.chapter);
	for (int side : {-1, 1}) {
		const int tip = mid + side * (delta + (int)(s.U(64) * s.ps.enter));
		const int stem = mid + side * delta;
		Rect((std::min)(tip, stem), chapterY, (std::max)(tip, stem), chapterY + 1, s.accent(), 110);
		panel_ui::Fleck(s.ps, tip, chapterY, s.U(12), 218);
	}
	panel_text::Fit(h.title, width, s.title);
	TbTextCenter(s.title, mid, y + H * 39 / 100, s.titlePx, s.ps.text, h.title);
	panel_text::Fit(h.detail, width, s.smallFont);
	TbTextCenter(s.smallFont, mid, y + H * 62 / 100, s.smallPx, s.d.muted, h.detail);
	Roster(s, h, mid, y + H * 82 / 100, true, false);
	for (int i = 0; i < 3; ++i) {
		float t = s.ps.phase + i / 3.f;
		if (t >= 1.f) t -= 1.f;
		const float wave = sinf(3.14159f * t);
		panel_ui::Fleck(s.ps, s.X(714) + (int)(s.U(22) * sinf(6.28318f * t + i * 2.f)),
			y + (int)(H * t), s.U(i == 2 ? 15 : 10), (int)(192 * wave));
	}
}

void TideTeam(const Stage& s, int cy, int h, bool inf) {
	const COLORREF c = inf ? kEnemy : s.accent();
	const int y = cy - h / 2, left = s.X(12);
	panel_ui::Fade(s.ps, left, y + 1, s.X(372), y + h - 2, c, 47);
	Rect(left, y + s.U(5), left + s.U(3), y + h - s.U(5), c, 240);
}

void BeatTeam(const Stage& s, int cy, int h, bool inf) {
	const int y = cy - h / 2;
	panel_ui::Slab(s.ps, s.X(10), y + 1, s.X(s.d.name - 6), y + h - 2, inf ? kEnemy : s.accent());
	panel_ui::Fade(s.ps, s.X(s.d.name), y + 1, s.x1 - s.U(12), y + h - 2, RGB(133, 70, 247), 112);
}

void TsukiTeam(const Stage& s, int cy, int, bool) {
	panel_ui::Fleck(s.ps, s.X(15), cy, s.U(13), 224);
	const int x = s.X(186);
	Rect(x, cy, s.X(263), cy + 1, s.accent(), 95);
	panel_ui::Fleck(s.ps, s.X(273), cy, s.U(11), 208);
}

void TideRow(const Stage& s, int y0, int y1, bool local, bool) {
	const COLORREF c = local ? s.highlight() : s.accent();
	const int x = s.X(10), len = s.U(5) + (int)(s.U(11) * s.ps.enter);
	if (local) {
		panel_ui::Fade(s.ps, x, y0, s.X(568), y1, c, 54);
		Rect(x, y0, x + s.U(3), y1, c, 240);
	}
	// Offset brackets put the focus on the score, not the whole row.
	const int edge = s.X(s.d.si + 10), y = y1 - s.U(2);
	Rect(edge - len, y, edge, y + 1, c, local ? 220 : 75);
	Rect(edge - 1, y - s.U(5), edge, y, c, local ? 220 : 75);
	const int start = s.X(s.d.si - 38), top = y0 + s.U(2);
	Rect(start, top, start + len, top + 1, c, local ? 220 : 75);
	Rect(start, top, start + 1, top + s.U(5), c, local ? 220 : 75);
}

void BeatRow(const Stage& s, int y0, int y1, bool local, bool inf) {
	if (local) {
		panel_ui::Slab(s.ps, s.X(9), y0, s.X(324), y1, RGB(119, 49, 237), 178);
		const int x = s.X(11) + (int)(s.U(10) * (1.f - s.ps.enter));
		panel_ui::Slab(s.ps, x, y0 + s.U(3), x + s.U(10), y1 - s.U(3), s.accent());
	}
	// A print block separates kill totals from the loadout.
	const int l = s.X(inf ? s.d.ci + 2 : s.d.ci - 50);
	panel_ui::Slab(s.ps, l, y0 + s.U(3), s.X(s.d.si + 13), y1 - s.U(3),
		local ? s.highlight() : s.accent(), local ? 72 : 25);
}

void TsukiRow(const Stage& s, int y0, int y1, bool local, bool) {
	if (!local) return;
	panel_ui::Fade(s.ps, s.X(8), y0, s.X(562), y1, s.highlight(), 60);
	const int d = (int)(s.U(5) * s.ps.enter);
	panel_ui::Fleck(s.ps, s.X(12), (y0 + y1) / 2, s.U(12) + d, 255);
	const int x = s.X(119);
	Rect(x, y1 - 1, x + (int)(s.U(124) * s.ps.enter), y1, s.highlight(), 100);
}

void TideGauge(const Stage& s, int x, int y, int w, int h, int solid, int temp, COLORREF c) {
	for (int i = 1; i <= 3; ++i) {
		const int p = x + w * i / 4;
		Rect(p, y, p + 1, y + h, RGB(2, 29, 44), 172);
	}
	if (solid + temp > 0) {
		const int p = x + solid + temp;
		Rect(p - 1, y - s.U(2), p + 1, y + h + s.U(2), temp ? RGB(255, 221, 143) : c, 235);
	}
}

void BeatGauge(const Stage& s, int x, int y, int w, int h, int, int, COLORREF) {
	const int gap = s.U(2);
	for (int i = 1; i < 10; ++i) {
		const int p = x + i * w / 10;
		Rect(p, y, p + gap, y + h, kInk, 212);
	}
}

void TsukiGauge(const Stage& s, int x, int y, int, int, int solid, int temp, COLORREF) {
	if (solid + temp > 0)
		panel_ui::Fleck(s.ps, x + solid + temp, y - s.U(3), s.U(10), 232);
}
}

const Design& For(PanelTheme theme) {
	// The width of a name excludes the adjacent meter or score well. Move
	// a whole data group by changing its anchor here, including its header.
	static constexpr Design designs[] = {
		// Infected have no loadout. The wider gauge takes that space in their group.
		{1044, 58, 21, {44, 32, 24}, 16, 54, 96, 624, 716, 784, 914, 966, 1026,
			{298, 104, 484}, {298, 104, 484}, 190, 140, 84, {8, 6, 5},
			RGB(138, 148, 166), RGB(96, 104, 120), RGB(96, 214, 124),
			Classic, nullptr, nullptr, nullptr},
		{1196, 104, 27, {50, 34, 24}, 16, 54, 106, 706, 817, 900, 1032, 1099, 1172,
			{318, 106, 518}, {318, 431, 844}, 202, 181, 104, {8, 6, 5},
			RGB(172, 207, 220), RGB(123, 157, 174), RGB(101, 227, 192),
			Tide, TideTeam, TideRow, TideGauge},
		{1196, 108, 29, {52, 36, 24}, 69, 24, 112, 828, 938, 1020, 371, 427, 1172,
			{444, 104, 640}, {444, 411, 947}, 204, 180, 102, {10, 8, 6},
			RGB(211, 197, 239), RGB(155, 144, 181), RGB(173, 248, 95),
			Beat, BeatTeam, BeatRow, BeatGauge},
		{1196, 118, 26, {48, 34, 24}, 64, 22, 109, 325, 438, 522, 1049, 1100, 1172,
			{610, 106, 811}, {325, 391, 811}, 202, 179, 104, {6, 5, 4},
			RGB(216, 194, 227), RGB(161, 145, 176), RGB(156, 222, 183),
			Tsuki, TsukiTeam, TsukiRow, TsukiGauge}
	};
	static_assert(sizeof(designs) / sizeof(*designs) == static_cast<int>(PanelTheme::Count));
	return designs[static_cast<int>(theme)];
}

Design Design::WithWeapons(bool showPrimary, bool showSecondary) const {
	Design layout = *this;
	const int pri = showPrimary ? secondary - primary : 0;
	const int sec = showSecondary ? items - secondary : 0;
	const int freed = items - primary - pri - sec;
	// Keep scores and infected rows fixed. The survivor gauge grows toward
	// the loadout, which sits to its left in Tsuki and to its right elsewhere.
	if (survivors.hp > items) {
		layout.items -= freed;
		layout.survivors.hp -= freed;
	} else {
		layout.primary += freed;
		layout.survivors.status += freed;
	}
	layout.survivors.barWidth += freed;
	layout.secondary = layout.primary + pri;
	return layout;
}

int Stage::Badge(int x, int cy, int h, int pad, const wchar_t* label, COLORREF fill, int alpha, COLORREF text) const {
	if (!label || !*label) return 0;
	const int w = SurfTextWFont(smallFont, label) + 2 * pad;
	const int y = cy - h / 2;
	if (ps.theme == PanelTheme::Classic)
		TbFillRound(x, y, x + w, y + h, h / 3, GetRValue(fill), GetGValue(fill), GetBValue(fill), alpha);
	else
		panel_ui::Slab(ps, x, y, x + w, y + h, fill, alpha);
	TbText(smallFont, x + pad, cy, smallPx, text, label);
	return w;
}

void Stage::States(const Vitals& v, int cy, int h, int pad, const StateMark* marks, int count) const {
	int x = X(v.status);
	if (!count) {
		TbText(smallFont, x, cy, smallPx, d.dim, L"\x2014");
		return;
	}
	const bool classic = ps.theme == PanelTheme::Classic;
	const int end = X(v.status + d.statusWidth);
	int gap = U(5), textWidth = 0;
	if (!classic && (count > 1 || end - x < smallPx * 7)) {
		for (int i = 0; i < count; ++i) textWidth += SurfTextWFont(smallFont, marks[i].label);
		// Keep the full state sequence when a 12px Surface glyph is already
		// larger than the scaled layout. Give up the padding before the text.
		const int room = end - x - textWidth;
		if (room < 2 * count * pad + (count - 1) * gap) {
			gap = 1;
			pad = (std::max)(1, (room - count + 1) / (2 * count));
		}
	}
	const bool fitText = textWidth + 2 * count * pad + (count - 1) * gap > end - x;
	for (int i = 0; i < count; ++i) {
		const auto& m = marks[i];
		if (classic && m.thirdStrike && x >= X(v.status + d.statusWidth - 40)) break;
		const wchar_t* text = m.label;
		wchar_t fit[48]{};
		const int left = count - i;
		if (!classic && fitText) {
			wcsncpy_s(fit, text, _TRUNCATE);
			panel_text::Fit(fit, (end - x - (left - 1) * gap) / left - 2 * pad, smallFont);
			text = fit;
		}
		x += Badge(x, cy, h, pad, text, m.fill, m.alpha, m.text) + gap;
	}
}

void Stage::Columns(int y, int height, bool inf, bool detail) const {
	const bool classic = ps.theme == PanelTheme::Classic;
	const int cy = y + height / 2 + U(1);
	const COLORREF c = inf ? kEnemy : accent();
	if (d.team) d.team(*this, cy, height, inf);
	else Rect(X(16), cy - U(7), X(19), cy + U(7), c, 255);
	const auto left = [&](int x, int end, const wchar_t* label, COLORREF color) {
		wchar_t fit[48]{};
		if (!classic) {
			wcsncpy_s(fit, label, _TRUNCATE);
			panel_text::Fit(fit, X(end) - X(x) - U(4), smallFont);
			label = fit;
		}
		TbText(smallFont, X(x), cy, smallPx, color, label);
	};
	left(classic ? 26 : 23, d.name, inf ? UiText(UiId::TabBoardGroupInf, L"感染者") :
		UiText(UiId::TabBoardGroupSurv, L"生还者"), ps.theme == PanelTheme::Beat ? kInk : c);
	left(d.name, d.name + d.nameWidth, UiText(UiId::TabBoardColName, L"名字"), d.muted);
	if (detail) {
		const auto& v = inf ? d.infected : d.survivors;
		left(v.hp, v.status, UiText(UiId::TabBoardColHp, L"血量"), d.muted);
		left(v.status, v.status + d.statusWidth, UiText(UiId::TabBoardColStatus, L"状态"), d.muted);
	}
	if (!inf) {
		if (d.HasPrimary()) left(d.primary, d.secondary, UiText(UiId::TabBoardColPri, L"主武器"), d.muted);
		if (d.HasSecondary()) left(d.secondary, d.items, UiText(UiId::TabBoardColSec, L"副武器"), d.muted);
		left(d.items, d.items + 82, UiText(UiId::TabBoardColItems, L"物品"), d.muted);
		TbTextRight(smallFont, X(d.ci), cy, smallPx, d.muted, UiText(UiId::TabBoardColCi, L"普感"));
	}
	TbTextRight(smallFont, X(d.si), cy, smallPx, classic ? d.muted : highlight(),
		inf ? UiText(UiId::TabBoardColSk, L"击杀") : UiText(UiId::TabBoardColSi, L"特感"));
	TbTextRight(smallFont, X(d.ping), cy, smallPx, d.muted, UiText(UiId::TabBoardColPing, L"延迟"));
	Rect(X(12), y + height - 1, x1 - U(12), y + height, classic ? RGB(255, 255, 255) : c, classic ? 26 : 53);
}
}
