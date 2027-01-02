#include "chapstats/skeeto_chapstats_layout.h"
#include "shared/ui_ids/statistics.generated.h"
#include "panels/skeeto_panel_text_fit.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_surf_helpers.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

namespace chapter_ui {
namespace {
constexpr int kHeader = 112, kInset = 14, kGap = 10, kColumns = 32, kOverflow = 22;
constexpr float kTau = 6.283185307f;

struct Box {
	int x, y, r, b;
	int width() const { return r - x; }
	int height() const { return b - y; }
	int cx() const { return (x + r) / 2; }
	int cy() const { return (y + b) / 2; }
};

struct Canvas {
	const Report& report;
	const PanelStyleColors& ps;
	const ChapStatsPanelFonts& font;
	int scale;
	COLORREF accent, high;
	int u(int n) const { return HudScalePxPanel(n, scale, report.panel.resScale); }
	bool local(const ChapStatsRec& p) const { return report.panel.localUserId > 0 && p.userid == report.panel.localUserId; }
	void slab(Box b, COLORREF color, int alpha) const {
		panel_ui::Slab(ps, b.x, b.y, b.r, b.b, color, alpha);
	}
	void fade(Box b, COLORREF color, int alpha) const {
		panel_ui::Fade(ps, b.x, b.y, b.r, b.b, color, alpha);
	}
};

// Motifs define the title lockup, selection treatment, leader highlight and
// comparative score graphic. All five layouts use those same four gestures.
struct Motif {
	COLORREF muted, dim, ink;
	void (*mast)(const Canvas&, Box, const wchar_t*);
	COLORREF (*seal)(const Canvas&, Box, COLORREF, bool large);
	void (*focus)(const Canvas&, Box, COLORREF);
	void (*gauge)(const Canvas&, Box, COLORREF, int filled);
};

void Fill(Box b, COLORREF color, int alpha) {
	if (b.r > b.x && b.b > b.y)
		TbFill(b.x, b.y, b.r, b.b, GetRValue(color), GetGValue(color), GetBValue(color), alpha);
}

void Label(const Canvas& c, Box box, const wchar_t* label, COLORREF color, bool center = false) {
	wchar_t text[224];
	wcsncpy_s(text, label, _TRUNCATE);
	panel_text::Fit(text, box.width(), c.font.smallId);
	if (center) TbTextCenter(c.font.smallId, box.cx(), box.cy(), c.font.smallPx, color, text);
	else TbText(c.font.smallId, box.x, box.cy(), c.font.smallPx, color, text);
}

void Title(const Canvas& c, Box box, const wchar_t* title, COLORREF color) {
	const auto font = c.font.title ? c.font.title : c.font.name;
	wchar_t label[64];
	wcsncpy_s(label, title, _TRUNCATE);
	panel_text::Fit(label, box.width(), font);
	TbTextCenter(font, box.cx(), box.cy(), c.font.titlePx, color, label);
}

int TitleWidth(const Canvas& c, Box b, const wchar_t* title) {
	const int w = SurfTextWFont(c.font.title ? c.font.title : c.font.name, title);
	return w < b.width() ? w : b.width();
}

namespace tide {
void Mast(const Canvas& c, Box b, const wchar_t* title) {
	panel_ui::Crest(c.ps, b.x + c.u(24), b.cy(), c.u(48));
	const int x = b.x + c.u(60), y = b.y + c.u(25);
	Box cap{x, y - c.u(14), b.r, y + c.u(14)};
	cap.r = x + TitleWidth(c, cap, title);
	Title(c, cap, title, c.ps.text);
	Label(c, {x, y + c.u(14), b.r, y + c.u(36)}, c.report.place, RGB(174, 219, 229));
	// A moving bearing along a calibrated horizon, with no text motion.
	const int start = cap.r + c.u(22);
	if (start + c.u(70) < b.r) {
		const int w = b.r - start;
		Fill({start, y, b.r, y + 1}, c.accent, 75);
		for (int i = 0; i <= 20; ++i) {
			const int tx = start + w * i / 20;
			Fill({tx, y - c.u(i % 5 == 0 ? 6 : 3), tx + 1, y}, c.accent, i % 5 == 0 ? 178 : 95);
		}
		const int pin = start + int(w * (.5f - .43f * std::cos(kTau * c.ps.phase)));
		panel_ui::Fleck(c.ps, pin, y, c.u(15));
	}
}

COLORREF Seal(const Canvas& c, Box b, COLORREF color, bool large) {
	c.slab(b, color, large ? 48 : 33);
	const int k = c.u(large ? 6 : 4);
	Fill({b.x, b.y, b.x + k, b.y + 1}, color, 225);
	Fill({b.x, b.y, b.x + 1, b.y + k}, color, 225);
	Fill({b.r - k, b.b - 1, b.r, b.b}, color, 225);
	Fill({b.r - 1, b.b - k, b.r, b.b}, color, 225);
	return color;
}

void Focus(const Canvas& c, Box b, COLORREF color) {
	c.fade(b, color, 54);
	Fill({b.x, b.y, b.x + c.u(3), b.b}, color, 235);
	Fill({b.x, b.y, b.x + c.u(21), b.y + 1}, color, 190);
}

void Gauge(const Canvas& c, Box b, COLORREF color, int filled) {
	const int cy = b.cy(), h = c.u(2);
	Fill({b.x, cy - h, b.r, cy + h}, color, 42);
	Fill({b.x, cy - h, b.x + filled, cy + h}, color, 212);
	for (int i = 0; i <= 10; ++i) {
		const int x = b.x + (b.width() - 1) * i / 10;
		Fill({x, (i % 5 == 0 ? b.y : cy - h), x + 1, b.b}, color, 100);
	}
	if (filled > 0) {
		const int x = b.x + filled;
		Fill({x - 1, b.y, x + 1, b.b}, c.ps.text, 240);
	}
}
}

namespace beat {
void Mast(const Canvas& c, Box b, const wchar_t* title) {
	const int y = b.y + c.u(25), d = c.u(4);
	panel_ui::Crest(c.ps, b.x + c.u(24), b.cy(), c.u(49));
	Box tag{b.x + c.u(55), y - c.u(16), b.r - c.u(30), y + c.u(16)};
	tag.r = tag.x + TitleWidth(c, tag, title) + c.u(30);
	c.slab({tag.x + d, tag.y + d, tag.r + d, tag.b + d}, c.high, 226);
	c.slab(tag, c.accent, 252);
	Title(c, {tag.x + c.u(15), tag.y, tag.r - c.u(15), tag.b}, title, RGB(15, 12, 23));
	Label(c, {tag.x, y + c.u(19), b.r, y + c.u(39)}, c.report.place, RGB(225, 218, 245));
	const int x = tag.r + c.u(18);
	const int bars = (b.r - x) / c.u(8);
	for (int i = 0; i < bars && i < 18; ++i) {
		const float envelope = .5f + .5f * std::sin(kTau * 4.f * c.ps.phase + i * 1.7f);
		const int h = c.u(3) + int(c.u(8) * envelope);
		const int px = x + i * c.u(8);
		Fill({px, y - h, px + c.u(4), y + h}, i % 4 == 0 ? c.high : c.accent, 198 - 7 * i);
	}
}

COLORREF Seal(const Canvas& c, Box b, COLORREF color, bool large) {
	if (large) {
		const int d = c.u(2);
		c.slab({b.x + d, b.y + d, b.r + d, b.b + d}, c.high, 218);
	}
	c.slab(b, color, large ? 248 : 218);
	return RGB(16, 11, 27);
}

void Focus(const Canvas& c, Box b, COLORREF color) {
	const int d = c.u(3);
	c.slab({b.x, b.y + d, b.r, b.b}, RGB(131, 74, 246), 95);
	c.slab({b.x, b.y, b.r, b.b - d}, color, 38);
	Fill({b.x, b.y, b.x + c.u(5), b.b - d}, color, 238);
}

void Gauge(const Canvas& c, Box b, COLORREF color, int filled) {
	const int n = b.width() < c.u(130) ? 8 : 12;
	const int gap = c.u(2);
	for (int i = 0; i < n; ++i) {
		const int x = b.x + i * b.width() / n;
		const int r = b.x + (i + 1) * b.width() / n - gap;
		const int end = b.x + filled;
		if (x >= end || end < r) c.slab({x, b.y, r, b.b}, color, 36);
		if (end > x)
			c.slab({x, b.y, end < r ? end : r, b.b}, color, 218 + (i % 3) * 15);
	}
}
}

namespace tsuki {
void Mast(const Canvas& c, Box b, const wchar_t* title) {
	const int y = b.y + c.u(25);
	const int w = TitleWidth(c, b, title);
	const int left = b.cx() - w / 2, right = left + w;
	Title(c, {left, y - c.u(14), right, y + c.u(14)}, title, c.accent);
	if (left - b.x >= c.u(40)) {
		Fill({b.x, y, left - c.u(30), y + 1}, c.accent, 90);
		Fill({right + c.u(30), y, b.r, y + 1}, c.accent, 90);
		panel_ui::Crest(c.ps, left - c.u(17), y, c.u(24));
		panel_ui::Fleck(c.ps, right + c.u(16), y, c.u(15));
	}
	Label(c, {b.x, y + c.u(14), b.r, y + c.u(36)}, c.report.place, RGB(219, 204, 226), true);
}

COLORREF Seal(const Canvas& c, Box b, COLORREF color, bool large) {
	c.slab(b, color, large ? 45 : 26);
	const int span = b.width() / 4;
	Fill({b.cx() - span, b.b - 1, b.cx() + span, b.b}, color, 174);
	if (large) {
		panel_ui::Fleck(c.ps, b.x + c.u(6), b.cy(), c.u(10));
		panel_ui::Fleck(c.ps, b.r - c.u(6), b.cy(), c.u(10));
	}
	return color;
}

void Focus(const Canvas& c, Box b, COLORREF color) {
	c.fade(b, color, 34);
	Fill({b.x + c.u(4), b.y + 1, b.x + b.width() / 2, b.y + 2}, color, 95);
	panel_ui::Fleck(c.ps, b.x + c.u(5), b.cy(), c.u(10));
}

void Gauge(const Canvas& c, Box b, COLORREF color, int filled) {
	const int y = b.cy();
	Fill({b.x, y, b.r, y + 1}, color, 85);
	if (filled <= 0) return;
	const int x = b.x + filled;
	c.slab({b.x, y - c.u(2), x, y + c.u(2)}, color, 205);
	panel_ui::Fleck(c.ps, x, y, c.u(13));
}
}

const Motif& Select(PanelTheme theme) {
	static constexpr Motif art[] = {
		{ RGB(166, 206, 217), RGB(121, 157, 178), RGB(7, 27, 43), tide::Mast, tide::Seal, tide::Focus, tide::Gauge },
		{ RGB(210, 202, 229), RGB(153, 147, 176), RGB(15, 12, 27), beat::Mast, beat::Seal, beat::Focus, beat::Gauge },
		{ RGB(218, 202, 221), RGB(162, 144, 176), RGB(37, 24, 53), tsuki::Mast, tsuki::Seal, tsuki::Focus, tsuki::Gauge }
	};
	static_assert(sizeof(art) / sizeof(*art) == int(PanelTheme::Count) - 1);
	return art[int(theme) - 1];
}

void Header(const Canvas& c, const Motif& art, Box b) {
	const auto& data = c.report;
	const auto& f = c.font;
	const int x = b.x + c.u(18), right = b.r - c.u(18);
	const int bannerW = b.width() >= c.u(680) ? c.u(300) : c.u(230);
	const int bannerH = bannerW * 9 / 40;
	const int bx = b.r - c.u(6) - bannerW, by = b.y + (c.u(72) - bannerH) / 2;
	panel_ui::Banner(c.ps, bx, by, bx + bannerW, by + bannerH, 201 + int(54 * c.ps.enter));
	const wchar_t* title = data.live ? UiText(UiId::ChapStatsTitleLive, L"本章累计（实时）")
		: UiText(UiId::ChapStatsTitle, L"章节结算");
	art.mast(c, {x, b.y, bx + bannerW / 5, b.y + c.u(72)}, title);

	const int cy = b.y + c.u(89), pad = c.u(12), gap = c.u(6);
	const wchar_t* hint = UiText(UiId::ChapStatsPageHint, L"← → 翻页");
	wchar_t count[20]{};
	swprintf_s(count, L"%02d / %02d", data.page + 1, data.tabCount);
	const int countW = SurfTextWFont(f.number, count);
	const int hintW = data.tabCount > 1 ? SurfTextWFont(f.smallId, hint) + c.u(14) : 0;
	if (hintW) TbTextRight(f.smallId, right, cy, f.smallPx, art.muted, hint);
	TbTextRight(f.number, right - hintW, cy, f.namePx, c.accent, count);
	const int end = right - hintW - countW - c.u(22);
	int widths[7]{}, need = 0;
	for (int i = 0; i < data.tabCount; ++i) {
		widths[i] = SurfTextWFont(f.smallId, data.tabs[i]) + 2 * pad;
		need += widths[i] + (i ? gap : 0);
	}
	// Preserve the whole active page and flip hint on a compact / translated
	// report. The page counter and index marks still identify all other pages.
	const bool compact = need > end - x;
	int tx = x;
	for (int i = 0; i < data.tabCount; ++i) {
		if (compact && i != data.page) continue;
		const int w = compact && widths[i] > end - x ? end - x : widths[i];
		Box tab{tx, cy - c.u(12), tx + w, cy + c.u(12)};
		COLORREF color = art.muted;
		if (i == data.page) {
			color = art.seal(c, tab, c.accent, true);
			const int trackY = b.b - c.u(4);
			const int timer = data.panel.manualPage ? w :
				int((long long)w * (data.elapsed % data.panel.pageDuration) / data.panel.pageDuration);
			Fill({tx, trackY, tx + w, trackY + c.u(2)}, c.accent, 48);
			Fill({tx, trackY, tx + timer, trackY + c.u(2)}, data.panel.manualPage ? c.high : c.accent, 225);
		}
		Label(c, {tab.x + pad, tab.y, tab.r - pad, tab.b}, data.tabs[i], color, true);
		tx += w + gap;
	}
	if (compact && end - tx > c.u(20) * data.tabCount) {
		for (int i = 0; i < data.tabCount; ++i) {
			const int xx = tx + i * c.u(20) + gap;
			c.slab({xx, cy - c.u(2), xx + c.u(14), cy + c.u(2)}, c.accent, i == data.page ? 255 : 74);
		}
	}
}

void Avatar(const Canvas& c, const ChapStatsRec& p, int x, int y, int size) {
	const COLORREF edge = c.local(p) ? c.high : TeamHudCharColor(p.ch);
	Fill({x - 1, y - 1, x + size + 1, y + size + 1}, edge, 148);
	Fill({x, y, x + size, y + size}, RGB(24, 26, 34), 255);
	const int tex = c.report.panel.avatarOrFace(p.acct, p.ch, c.report.quiet);
	if (tex >= 0) {
		SurfColor(255, 255, 255, 255);
		SurfDrawTextured(x, y, x + size, y + size, tex);
	}
}

void Name(const Canvas& c, const Motif& art, const ChapStatsRec& p, Box b, bool center = false) {
	const int tag = p.bot ? SurfTextWFont(c.font.smallId, L"BOT") + c.u(7) : 0;
	wchar_t text[48];
	panel_text::Player(text, p.name, p.display, b.width() - tag, c.font.name);
	const int w = center || p.bot ? SurfTextWFont(c.font.name, text) : 0;
	const int x = center ? b.cx() - (w + tag) / 2 : b.x;
	const COLORREF color = !p.present ? art.dim : c.local(p) ? c.high : p.bot ? art.muted : c.ps.text;
	TbText(c.font.name, x, b.cy(), c.font.namePx, color, text);
	if (p.bot) TbText(c.font.smallId, x + w + c.u(7), b.cy(), c.font.smallPx, art.dim, L"BOT");
}

void Rank(const Canvas& c, const Motif& art, Box b, int ordinal) {
	wchar_t number[12]{};
	swprintf_s(number, L"%02d", ordinal);
	const COLORREF color = ordinal == 1 ? art.seal(c, b, c.high, false) : ordinal <= 3 ? c.accent : art.muted;
	TbTextCenter(c.font.number, b.cx(), b.cy(), c.font.namePx, color, number);
}

void Meter(const Canvas& c, const Motif& art, Box b, int i) {
	const int points = c.report.rows[i].score;
	const int peak = c.report.rows[0].score;
	// Never turn a zero or negative result into a full bar. Numbers stay
	// immediate, only the comparative graphic draws in on entry / flip.
	const int fill = points > 0 ? int(b.width() * (double(points) / peak) * c.ps.enter) : 0;
	art.gauge(c, b, i == 0 ? c.high : c.accent, fill);
}

void Number(const Canvas& c, const Motif& art, Box b, const Metric& metric, bool center = false) {
	const auto& f = c.font;
	const int inset = c.u(5);
	int width = SurfTextWFont(f.number, metric.text);
	const bool compact = width > b.width() - inset * 2;
	if (compact) width = SurfTextWFont(f.smallId, metric.text);
	const int x = center ? b.cx() - width / 2 : b.r - width - inset;
	COLORREF color = metric.value != 0 ? c.ps.text : art.dim;
	if (metric.best) color = art.seal(c, {x - inset, b.y, x + width + inset, b.b}, c.high, false);
	TbText(compact ? f.smallId : f.number, x, b.cy(), compact ? f.smallPx : f.namePx, color, metric.text);
}

void Table(const Canvas& c, const Motif& art, Box b) {
	const auto& data = c.report;
	const auto& f = c.font;
	const bool ranked = data.panel.layout == 4;
	const int labelY = b.y + c.u(13), y = b.y + c.u(kColumns);
	const int rankX = b.x + c.u(6), faceX = rankX + c.u(41), nameX = faceX + c.u(42);
	const int fieldsX = nameX + c.u(215);
	const int end = b.r - c.u(10), scoreX = end - c.u(175);
	const int fieldsR = ranked ? scoreX - c.u(108) : end;
	const COLORREF stripe = RGB(c.ps.rowR, c.ps.rowG, c.ps.rowB);
	const wchar_t* group = ranked ? L"#" : UiText(UiId::TabBoardGroupSurv, L"生还者");
	TbText(f.smallId, rankX, labelY, f.smallPx, c.accent, group);
	const int nameLabelX = (std::max)(nameX, rankX + SurfTextWFont(f.smallId, group) + c.u(10));
	TbText(f.smallId, nameLabelX, labelY, f.smallPx, art.muted, UiText(UiId::TabBoardColName, L"名字"));
	if (ranked) TbTextRight(f.smallId, scoreX, labelY, f.smallPx, c.accent, data.scoreLabel);
	// Share leftover width after reserving each translated heading. This
	// avoids truncating a long metric beside an almost-empty one.
	int edges[10]{fieldsX}, widths[9]{}, need = 0;
	for (int j = 0; j < data.fields; ++j) {
		const int w = SurfTextWFont(f.smallId, data.labels[j]) + c.u(16);
		widths[j] = w > c.u(62) ? w : c.u(62);
		need += widths[j];
	}
	const int freeSpace = fieldsR - fieldsX - need;
	for (int j = 0; j < data.fields; ++j) {
		const int w = widths[j] + freeSpace / data.fields;
		edges[j + 1] = j + 1 == data.fields ? fieldsR : edges[j] + w;
		wchar_t label[64];
		wcsncpy_s(label, data.labels[j], _TRUNCATE);
		panel_text::Fit(label, w - c.u(10), f.smallId);
		TbTextRight(f.smallId, edges[j + 1] - c.u(5), labelY, f.smallPx, art.muted, label);
	}
	Fill({b.x, y - c.u(3), b.r, y - c.u(3) + 1}, c.accent, 78);
	for (int i = 0; i < data.shown; ++i) {
		const auto& row = data.rows[i];
		const auto& p = *row.rec;
		const int top = y + (b.b - y) * i / data.shown;
		const int bot = y + (b.b - y) * (i + 1) / data.shown;
		const int cy = (top + bot) / 2;
		const Box line{b.x, top + 1, b.r, bot - 1};
		if (c.ps.zebra && (i & 1)) Fill(line, stripe, c.ps.bgA);
		if (!i || c.local(p)) art.focus(c, {b.x, top + 1, fieldsX, bot - 1}, c.local(p) ? c.high : c.accent);
		const int h = c.u(11);
		if (ranked) {
			Rank(c, art, {rankX, cy - h, rankX + c.u(33), cy + h}, i + 1);
			TbTextRight(f.number, scoreX, cy, f.namePx, i == 0 ? c.high : c.accent, row.points);
			Meter(c, art, {scoreX + c.u(15), cy - c.u(6), end, cy + c.u(6)}, i);
		} else {
			const COLORREF role = TeamHudCharColor(p.ch);
			c.slab({rankX, cy - h, rankX + c.u(33), cy + h}, role, 85);
			TbTextCenter(f.smallId, rankX + c.u(16), cy, f.smallPx, c.ps.text, TabCharTag(p.ch));
		}
		const int side = c.u(data.shown > 8 ? 24 : 32);
		Avatar(c, p, faceX, cy - side / 2, side);
		Name(c, art, p, {nameX, top, fieldsX - c.u(10), bot});
		for (int j = 0; j < data.fields; ++j)
			Number(c, art, {edges[j], cy - h, edges[j + 1], cy + h}, row.cells[j]);
	}
}

void Portrait(const Canvas& c, const Motif& art, Box b, int i, bool dense) {
	const auto& row = c.report.rows[i];
	const auto& p = *row.rec;
	const auto& f = c.font;
	const int side = c.u(dense ? 46 : 62);
	const int faceY = b.y + c.u(13);
	const int l = b.x + c.u(12), r = b.r - c.u(12);
	Rank(c, art, {b.x + c.u(7), faceY, b.x + c.u(39), faceY + c.u(22)}, i + 1);
	if (i == 0) panel_ui::Crest(c.ps, b.r - c.u(23), faceY + c.u(12), c.u(23));
	Avatar(c, p, b.cx() - side / 2, faceY, side);
	const int ny = faceY + side + c.u(6);
	Name(c, art, p, {l, ny, r, ny + c.u(21)}, true);
	const int py = ny + c.u(38);
	Title(c, {l, py - c.u(13), r, py + c.u(13)}, row.points, i == 0 ? c.high : c.accent);
	const int caption = py + (std::max)((c.u(10) + c.u(27)) / 2, (f.titlePx + 1) / 2 + f.smallPx / 2 + 1);
	Label(c, {l, caption - f.smallPx / 2, r, caption + f.smallPx / 2}, c.report.scoreLabel, art.muted, true);
	const int meter = (std::max)(py + c.u(30), caption + (f.smallPx + 1) / 2 + 1);
	const int barEnd = (std::max)(py + c.u(40), meter + c.u(6));
	Meter(c, art, {l + c.u(4), meter, r - c.u(4), barEnd}, i);

	const int start = (std::max)(py + c.u(45), barEnd + c.u(2)), end = b.b - c.u(33);
	const int step = (end - start) / c.report.fields;
	const int half = step < c.u(24) ? (step - 1) / 2 : c.u(11);
	for (int j = 0; j < c.report.fields; ++j) {
		const int y = start + step * j + step / 2;
		const auto& cell = row.cells[j];
		const int numW = SurfTextWFont(f.number, cell.text);
		const int available = r - l - c.u(16);
		const int budget = numW > available / 2 ? available / 2 : numW;
		const int numX = r - budget - c.u(10);
		Label(c, {l, y - half, numX - c.u(4), y + half}, c.report.labels[j], cell.best ? c.high : art.muted);
		Number(c, art, {numX, y - half, r, y + half}, cell);
		if (j && step >= c.u(30)) Fill({l, y - step / 2, r, y - step / 2 + 1}, c.accent, 36);
	}
	if (row.awards && row.awards == c.report.mostAwards) {
		Box seal{l, b.b - c.u(28), r, b.b - c.u(7)};
		const COLORREF color = art.seal(c, seal, c.high, true);
		Label(c, {l + c.u(10), seal.y, r - c.u(10), seal.b},
			UiText(UiId::ChapStatsCardBest, L"本页最佳"), color, true);
	}
}

void Brief(const Canvas& c, const Motif& art, Box b, int i, bool grid) {
	const auto& row = c.report.rows[i];
	const auto& p = *row.rec;
	const auto& f = c.font;
	const int l = b.x + c.u(10), r = b.r - c.u(10);
	const int side = c.u(grid ? 34 : 24), midY = b.y + c.u(grid ? 26 : 19);
	Rank(c, art, {l, midY - c.u(10), l + c.u(32), midY + c.u(10)}, i + 1);
	const int ax = l + c.u(39), nameX = ax + side + c.u(8);
	Avatar(c, p, ax, midY - side / 2, side);
	const int w = SurfTextWFont(f.number, row.points);
	const int labelW = SurfTextWFont(f.smallId, c.report.scoreLabel);
	const int scoreLeft = r - w;
	const int labelX = scoreLeft - c.u(8) - labelW;
	const int offset = grid ? (std::max)(c.u(9), kSurfOwnedFontMinPx / 2) : 0;
	const int scoreY = midY + offset, labelY = midY - offset;
	const int nameR = grid ? (w > labelW ? scoreLeft : r - labelW) : labelX;
	Name(c, art, p, {nameX, midY - c.u(10), nameR - c.u(7), midY + c.u(10)});
	TbTextRight(f.smallId, grid ? r : scoreLeft - c.u(8), labelY, f.smallPx, art.muted, c.report.scoreLabel);
	TbTextRight(f.number, r, scoreY, f.namePx, i == 0 ? c.high : c.accent, row.points);

	// The grid keeps every category, including the ninth team metric. The
	// tactical brief uses horizontal label/value pairs for dense rosters.
	const int n = c.report.fields;
	const int columns = n <= 3 ? n : n == 4 ? (grid ? 2 : 4) : n == 7 || n == 8 ? 4 : 3;
	const int rows = (n + columns - 1) / columns;
	const bool compact = grid && c.u(18) < kSurfOwnedFontMinPx + 1;
	const int top = b.y + c.u(compact ? 49 : grid ? 59 : 39);
	const int bottom = b.b - (compact ? 1 : c.u(5));
	const int band = top - c.u(4);
	Fill({l, band, r, band + 1}, c.accent, 56);
	for (int j = 0; j < n; ++j) {
		const int x = l + (r - l) * (j % columns) / columns;
		const int right = l + (r - l) * (j % columns + 1) / columns;
		const int y = top + (bottom - top) * (j / columns) / rows;
		const int end = top + (bottom - top) * (j / columns + 1) / rows;
		const int center = (y + end) / 2;
		const auto& cell = row.cells[j];
		const COLORREF label = cell.best ? c.high : art.muted;
		if (j % columns) Fill({x, y + c.u(4), x + 1, end - c.u(4)}, c.accent, 35);
		if (compact) {
			const int pad = kSurfOwnedFontMinPx;
			Label(c, {x + c.u(3), center - pad, right - c.u(3), center}, c.report.labels[j], label, true);
			Number(c, art, {x, center, right, center + pad}, cell, true);
		} else if (grid) {
			Label(c, {x + c.u(3), center - c.u(18), right - c.u(3), center - c.u(2)}, c.report.labels[j], label, true);
			Number(c, art, {x, center - c.u(2), right, center + c.u(18)}, cell, true);
		} else {
			const int h = end - y < c.u(24) ? (end - y - 1) / 2 : c.u(10);
			const int valX = right - c.u(17) - SurfTextWFont(f.number, cell.text);
			Label(c, {x + c.u(6), center - h, valX, center + h}, c.report.labels[j], label);
			Number(c, art, {valX, center - h, right - c.u(4), center + h}, cell);
			const int peak = c.report.peaks[j];
			if (end - y >= c.u(30) && peak > 0 && cell.value > 0) {
				const int start = x + c.u(6), width = right - c.u(6) - start;
				const int span = cell.value >= peak ? width : int((long long)width * cell.value / peak);
				Fill({start, end - c.u(3), start + int(span * c.ps.enter), end - c.u(1)}, cell.best ? c.high : c.accent, 179);
			}
		}
	}
}

void Cards(const Canvas& c, const Motif& art, Box body, Geometry geometry) {
	const auto& data = c.report;
	const int gx = c.u(kGap), gy = c.u(kGap);
	const int width = (body.width() - gx * (geometry.columns - 1)) / geometry.columns;
	const int height = (body.height() - gy * (geometry.rows - 1)) / geometry.rows;
	for (int i = 0; i < data.shown; ++i) {
		const auto& p = *data.rows[i].rec;
		const int x = body.x + i % geometry.columns * (width + gx);
		const int y = body.y + i / geometry.columns * (height + gy);
		const Box b{x, y, x + width, y + height};
		const COLORREF role = c.local(p) ? c.high : i == 0 ? c.accent : TeamHudCharColor(p.ch);
		Fill(b, art.ink, c.ps.zebra && (i & 1) ? 195 : 150);
		c.fade({x, y, b.r, y + c.u(data.panel.layout == 1 ? 97 : 35)}, role, 27);
		if (!i || c.local(p)) art.focus(c, {x, y, b.r, y + c.u(data.panel.layout == 1 ? 76 : 34)}, role);
		Fill({x, y, b.r, y + c.u(2)}, role, c.local(p) ? 252 : 157);
		if (data.panel.layout == 1) Portrait(c, art, b, i, geometry.rows > 1);
		else Brief(c, art, b, i, data.panel.layout == 3);
	}
}
}

Geometry Measure(int layout, int shown, int more) {
	const int n = shown > 0 ? shown : 1;
	const int margins = kHeader + kInset + (more ? kOverflow : 0);
	if (layout == 0 || layout == 4) {
		const int h = n > 8 ? 34 : n >= 4 ? 46 : 54;
		return {layout == 4 ? 1312 : 1040, margins + kColumns + n * h, 1, n};
	}
	const int cols = layout == 1 ? (n <= 8 ? n : (n + 1) / 2) :
		layout == 2 ? (n == 1 ? 1 : n > 12 ? 3 : 2) : (n < 4 ? n : 4);
	const int rows = (n + cols - 1) / cols;
	const int w = layout == 1 ? (cols < 4 ? 230 : cols <= 6 ? 204 : 175) : layout == 2 ? (cols == 3 ? 540 : 604) : 328;
	const int h = layout == 1 ? (rows == 1 ? 437 : 373) :
		layout == 2 ? (n > 8 ? 116 : n > 4 ? 141 : 171) : (n > 8 ? 190 : 213);
	const int width = cols * w + (cols - 1) * kGap + 2 * kInset;
	return {width < 548 ? 548 : width, margins + rows * h + (rows - 1) * kGap, cols, rows};
}

bool Draw(const Report& report, bool allowFonts, int screenW, int screenH) {
	const auto& panel = report.panel;
	const Geometry geometry = Measure(panel.layout, report.shown, report.more);
	const int top = report.quiet ? screenH * 60 / 480 + screenH / 60 : 0;
	const int bottom = report.quiet ? screenH * 415 / 480 - screenH / 60 : screenH;
	const int sc = FitScale(panel.scale, panel.resScale, geometry.width, geometry.height,
		screenW * 94 / 100, report.quiet ? bottom - top : screenH * 90 / 100, panel.style.theme);
	if (!panel.ensureFonts(sc, allowFonts)) return false;
	PanelStyleColors ps{};
	PanelStyleResolve(panel.style, &ps);
	ps.quiet = report.quiet || !allowFonts;
	panel_ui::Animate(ps, true, report.page);
	const Canvas c{report, ps, panel.fonts, sc, RGB(ps.accR, ps.accG, ps.accB), RGB(ps.hiR, ps.hiG, ps.hiB)};
	const Motif& art = Select(ps.theme);
	const int w = c.u(geometry.width), h = c.u(geometry.height);
	const int x = (screenW - w) / 2;
	const int margin = bottom - top - h;
	const int y = top + (margin > 0 ? (report.quiet ? margin / 2 : margin * 2 / 5) : 0);
	const int head = y + c.u(kHeader);
	PanelStyleDrawFrame(ps, x, y, x + w, y + h, c.u(10), head);
	Header(c, art, {x, y, x + w, head});
	const Box body{x + c.u(kInset), head, x + w - c.u(kInset), y + h - c.u(kInset + (report.more ? kOverflow : 0))};
	if (!report.shown) {
		TbTextCenter(c.font.name, body.cx(), body.cy(), c.font.namePx, art.muted,
			UiText(UiId::ChapStatsNoData, L"本章暂无统计数据"));
	} else if (panel.layout == 0 || panel.layout == 4) {
		Table(c, art, body);
	} else {
		Cards(c, art, body, geometry);
	}
	if (report.more) {
		wchar_t note[64];
		swprintf_s(note, UiText(UiId::TabBoardMore, L"还有 %d 人"), report.more);
		TbTextCenter(c.font.smallId, body.cx(), body.b + c.u(14), c.font.smallPx, art.muted, note);
	}
	return true;
}
}
