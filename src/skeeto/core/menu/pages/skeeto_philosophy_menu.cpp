#include "menu/pages/skeeto_philosophy_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/pages/skeeto_philosophy_art.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_style.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/menu.generated.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <memory>
#include <vector>

// The page is typeset once per language, scale and colour into a list of quads.
// Text is rasterized here because a Simplified Chinese game client replaces every Surface
// face with Tahoma, which cannot carry display sizes. A settled frame only stamps quads.

bool PhilosophyMenuKey(int digit) {
	if (g_menuPage != kMenuPagePhilosophy) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
	}
	return true;
}

namespace {
using philosophy_art::Region;

constexpr COLORREF kInk = RGB(7, 18, 27);
constexpr COLORREF kTeal = RGB(24, 150, 138);
constexpr COLORREF kMint = RGB(121, 246, 207);
constexpr COLORREF kGold = RGB(255, 208, 122);
constexpr COLORREF kPaper = RGB(246, 252, 250);
constexpr COLORREF kWhite = RGB(255, 255, 255);

constexpr int kPageW = 1600, kPageH = 1000, kMargin = 60;
constexpr float kContentW = float(kPageW - 2 * kMargin);
// Notes stay near 11 px at the smallest menu size.
constexpr float kMinScale = .6f;

enum Role { Display, Statement, Section, Lead, Heading, Body, Note, RoleCount };
struct Style { float em; int weight; float leading; };
constexpr Style kStyles[RoleCount] = {
	{54.f, 700, 1.24f}, {31.f, 700, 1.4f}, {28.f, 700, 1.3f}, {28.f, 700, 1.46f},
	{22.f, 700, 1.36f}, {20.f, 400, 1.62f}, {18.f, 400, 1.5f},
};

// Type is drawn this many times larger and averaged down: GDI hinting at body sizes
// snaps CJK strokes to uneven widths.
constexpr int kSamples = 4;

// ---- Line breaking ------------------------------------------------------
constexpr int kMaxChars = 320, kMaxLines = 10;
struct Line { int begin, end; };

bool Wide(wchar_t c) { return c >= 0x2E80; }
bool ClosesLine(wchar_t c) { return wcschr(L"，。、；：！？）》」』”’…", c) != nullptr; }
// A break may fall before `next` unless it splits a Latin word or strands closing punctuation.
bool MayBreak(wchar_t prev, wchar_t next) {
	if (next == L' ' || ClosesLine(next)) return false;
	return prev == L' ' || Wide(prev) || Wide(next);
}

int Span(const int* extent, const Line& line) {
	return extent[line.end - 1] - (line.begin ? extent[line.begin - 1] : 0);
}

// Appends the lines of text[begin, end). `extent[i]` is the width of text[0..i].
int Break(const wchar_t* text, const int* extent, int begin, int end, int width, Line (&lines)[kMaxLines], int count) {
	int start = begin, candidate = begin;
	auto close = [&](int stop) {
		while (stop > start + 1 && text[stop - 1] == L' ') --stop;
		lines[count++] = {start, stop};
	};
	for (int i = begin + 1; i < end && count < kMaxLines - 1; ++i) {
		if (MayBreak(text[i - 1], text[i])) candidate = i;
		if (text[i] == L' ' || Span(extent, {start, i + 1}) <= width || candidate <= start) continue;
		close(candidate);
		start = candidate;
	}
	if (count < kMaxLines) close(end);
	return count;
}

enum class Fit { Natural, Balanced };

// Narrow the measure while the line count holds: to even out display lines,
// or only far enough that a paragraph does not end on a stray word.
int BreakFitted(const wchar_t* text, const int* extent, int begin, int end, int width, Fit fit,
	Line (&lines)[kMaxLines], int from) {
	const int count = Break(text, extent, begin, end, width, lines, from);
	if (count - from < 2) return count;
	const int step = (std::max)(1, width / 80);
	const int floor = fit == Fit::Balanced ? width / 3 : width * 4 / 5;
	for (int w = width - step; w >= floor; w -= step) {
		if (fit == Fit::Natural && Span(extent, lines[count - 1]) * 5 >= width) break;
		Line trial[kMaxLines];
		if (Break(text, extent, begin, end, w, trial, from) != count) break;
		std::copy(trial + from, trial + count, lines + from);
	}
	return count;
}

// Display copy turns at its punctuation, so a line never cuts through a phrase that fits.
int BreakBlock(const wchar_t* text, const int* extent, int length, int width, Fit fit, Line (&lines)[kMaxLines]) {
	if (fit == Fit::Natural || extent[length - 1] <= width)
		return BreakFitted(text, extent, 0, length, width, fit, lines, 0);
	int count = 0, begin = 0;
	for (int i = 1; i < length && count < kMaxLines - 1; ++i) {
		const bool latin = text[i] == L' ' && (text[i - 1] == L',' || text[i - 1] == L'.');
		if (!latin && !(ClosesLine(text[i - 1]) && MayBreak(text[i - 1], text[i]))) continue;
		count = BreakFitted(text, extent, begin, i, width, fit, lines, count);
		begin = latin ? i + 1 : i;
	}
	return begin < length ? BreakFitted(text, extent, begin, length, width, fit, lines, count) : count;
}

// ---- Typeset poster -----------------------------------------------------
enum class Source : unsigned char { Fill, Art, Type };
struct Quad {
	Source source;
	Region src;
	int x, y, w, h; // relative to the panel
	COLORREF color;
	float alpha;
	int order; // entrance order; the first settles first
};

struct TypeRun {
	Role role;
	const wchar_t* text;
	int length;
	size_t quad;
};

class Poster {
public:
	std::vector<Quad> quads;
	philosophy_art::Sheet type;

	void Compose(float pageScale, COLORREF textColor, const philosophy_art::Atlas* atlas);
	// Draws copy within one frame's budget and uploads the sheet once all of it is there.
	void Advance();
	bool Ready() const { return state == State::Ready; }

private:
	enum class State : unsigned char { Failed, Drawing, Ready };
	float scale = 1.f;
	const philosophy_art::Atlas* art = nullptr;
	COLORREF text = 0;
	HDC dc = nullptr;
	HFONT fonts[RoleCount]{};
	int cell[RoleCount]{};
	std::vector<TypeRun> runs;

	// Held only while State::Drawing.
	State state = State::Failed;
	HGDIOBJ stockFont = nullptr, stockBitmap = nullptr;
	HBITMAP bitmap = nullptr;
	const DWORD* ink = nullptr;
	int inkW = 0, sheetSize = 0;
	size_t drawn = 0; // finished runs; the next one is drawn up to `runChar`, at `runX`
	int runChar = 0, runX = 0;
	std::unique_ptr<BYTE[]> sheet;

	int Px(float units) const { return int(units * scale + .5f); }
	void Bar(float x, float y, float w, float h, COLORREF color, float alpha, int order);
	void Stamp(const Region& src, float x, float y, float w, float h, COLORREF color, float alpha, int order);
	void Halo(float cx, float cy, float rx, float ry, float alpha);
	float Set(Role role, const wchar_t* copy, float x, float y, float width, COLORREF color, int order,
		Fit fit = Fit::Natural, bool centered = false);
	int Em(Role role) const { return int(kStyles[role].em * scale * kSamples + .5f); }
	void Measure(Role role, const wchar_t* copy, int length, int (&advance)[kMaxChars]);
	bool Prepare();
	void DrawPiece(const TypeRun& run);
	void Settle(const TypeRun& run);
	void Finish(State result);

	float Hero(float y, bool set);
	float Tenets(float y, bool set);
	float Vision(float y, bool set);
};

void Poster::Bar(float x, float y, float w, float h, COLORREF color, float alpha, int order) {
	quads.push_back({Source::Fill, {}, Px(x), Px(y), Px(w), (std::max)(1, Px(h)), color, alpha, order});
}

void Poster::Stamp(const Region& src, float x, float y, float w, float h, COLORREF color, float alpha, int order) {
	quads.push_back({Source::Art, src, Px(x), Px(y), Px(w), Px(h), color, alpha, order});
}

// Light centred on (cx, cy). Past the left, right or top edge it is cut from the source,
// so the centre stays put; the radius snaps to let a whole texel end on that edge.
void Poster::Halo(float cx, float cy, float rx, float ry, float alpha) {
	constexpr float edge = 2.f;
	const float half = art->glow.w * .5f;
	auto keep = [half](float room, float& radius) {
		if (room >= radius) return int(half);
		const int cells = (std::max)(1, int(half * room / radius + .5f));
		radius = half * room / cells;
		return cells;
	};
	const float left = cx - edge, right = kPageW - edge - cx;
	const int cellsX = keep((std::min)(left, right), rx), cellsY = keep(cy - edge, ry), full = int(half);
	const float cellW = rx / half, cellH = ry / half;
	const int fromX = left < right ? full - cellsX : 0, fromY = full - cellsY;
	const Region src{art->glow.x + fromX, art->glow.y + fromY, full + cellsX, full + cellsY};
	Stamp(src, cx - (full - fromX) * cellW, cy - cellsY * cellH, src.w * cellW, src.h * cellH, kTeal, alpha, 0);
}

// CJK glyphs are one em wide by design. Asking GDI would hint every one of them
// up front, which costs tens of milliseconds; only the other runs are measured.
void Poster::Measure(Role role, const wchar_t* copy, int length, int (&advance)[kMaxChars]) {
	SelectObject(dc, fonts[role]);
	for (int i = 0; i < length;) {
		if (Wide(copy[i])) {
			advance[i++] = Em(role);
			continue;
		}
		int end = i + 1;
		while (end < length && !Wide(copy[end])) ++end;
		SIZE size{};
		GetTextExtentExPointW(dc, copy + i, end - i, 0, nullptr, advance + i, &size);
		for (int k = end - 1; k > i; --k) advance[k] -= advance[k - 1];
		i = end;
	}
}

// Sets one block and returns the y below it. order < 0 only measures.
float Poster::Set(Role role, const wchar_t* copy, float x, float y, float width, COLORREF color, int order,
	Fit fit, bool centered) {
	int extent[kMaxChars]{};
	const int length = (std::min)(int(wcslen(copy)), kMaxChars);
	Measure(role, copy, length, extent);
	for (int i = 1; i < length; ++i) extent[i] += extent[i - 1];
	Line lines[kMaxLines];
	const int count = BreakBlock(copy, extent, length, Px(width) * kSamples, fit, lines);
	const float pitch = kStyles[role].em * kStyles[role].leading;
	for (int i = 0; order >= 0 && i < count; ++i) {
		const Line& line = lines[i];
		const int w = (Span(extent, line) + kSamples - 1) / kSamples;
		const int left = Px(x) + (centered ? (Px(width) - w) / 2 : 0);
		const int top = Px(y + i * pitch) + (Px(pitch) - cell[role]) / 2;
		runs.push_back({role, copy + line.begin, line.end - line.begin, quads.size()});
		// Two pixels of side room keep overhanging strokes inside the tile.
		quads.push_back({Source::Type, {}, left - 2, top, w + 4, cell[role], color, 1.f, order});
	}
	return y + count * pitch;
}

// Pack every line on shelves and set up the oversized scratch bitmap.
bool Poster::Prepare() {
	int width = 0;
	for (sheetSize = 0; sheetSize < philosophy_art::Sheet::kSizes; ++sheetSize) {
		width = philosophy_art::Sheet::Width(sheetSize);
		int x = 1, y = 1, shelf = 0;
		bool fits = true;
		for (const TypeRun& run : runs) {
			Quad& quad = quads[run.quad];
			if (x + quad.w + 1 > width) {
				x = 1;
				y += shelf + 1;
				shelf = 0;
			}
			shelf = (std::max)(shelf, quad.h);
			quad.src = {x, y, quad.w, quad.h};
			x += quad.w + 1;
			fits = fits && quad.w + 2 <= width && y + shelf + 1 <= width / 2;
		}
		if (fits) break;
	}
	if (sheetSize == philosophy_art::Sheet::kSizes) return false;

	int inkH = 0;
	inkW = 0;
	for (const TypeRun& run : runs) {
		inkW = (std::max)(inkW, quads[run.quad].w * kSamples);
		inkH = (std::max)(inkH, quads[run.quad].h * kSamples);
	}
	sheet.reset(new (std::nothrow) BYTE[width * width * 2]());
	BITMAPINFO info{};
	info.bmiHeader = {sizeof(BITMAPINFOHEADER), inkW, -inkH, 1, 32};
	void* bits = nullptr;
	bitmap = sheet ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
	if (!bitmap) return false;
	ink = static_cast<const DWORD*>(bits);
	stockBitmap = SelectObject(dc, bitmap);
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, kWhite);
	return true;
}

// A few glyphs at kSamples size. The first use of a CJK glyph at a size is slow in GDI,
// so a whole line would overrun the frame. Pieces never split a Latin run.
void Poster::DrawPiece(const TypeRun& run) {
	if (!runChar) {
		const Region& tile = quads[run.quad].src;
		const RECT area{0, 0, tile.w * kSamples, tile.h * kSamples};
		FillRect(dc, &area, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
		runX = 2 * kSamples;
	}
	constexpr int kPiece = 6;
	int end = (std::min)(runChar + kPiece, run.length);
	while (end < run.length && !Wide(run.text[end - 1]) && !Wide(run.text[end])) ++end;
	int advance[kMaxChars]{};
	const int count = end - runChar;
	Measure(run.role, run.text + runChar, count, advance);
	ExtTextOutW(dc, runX, 0, 0, nullptr, run.text + runChar, count, advance);
	for (int i = 0; i < count; ++i) runX += advance[i];
	runChar = end;
}

// Average the finished line down into its tile; grey level becomes coverage.
void Poster::Settle(const TypeRun& run) {
	const Region& tile = quads[run.quad].src;
	GdiFlush();
	// Averaged light-on-dark strokes read thin; lift the partial coverage slightly.
	static const auto lifted = [] {
		std::array<BYTE, 256> table{};
		for (int i = 0; i < 256; ++i) table[i] = BYTE(powf(i / 255.f, .82f) * 255.f + .5f);
		return table;
	}();
	const int width = philosophy_art::Sheet::Width(sheetSize);
	for (int y = 0; y < tile.h; ++y) {
		BYTE* out = sheet.get() + 4 * ((tile.y + y) * width + tile.x);
		for (int x = 0; x < tile.w; ++x, out += 4) {
			int sum = 0;
			for (int j = 0; j < kSamples; ++j) {
				const DWORD* in = ink + (y * kSamples + j) * inkW + x * kSamples;
				for (int i = 0; i < kSamples; ++i) sum += in[i] & 255;
			}
			out[0] = out[1] = out[2] = 255;
			out[3] = lifted[sum / (kSamples * kSamples)];
		}
	}
}

void Poster::Finish(State result) {
	state = result;
	sheet.reset();
	if (!dc) return;
	SelectObject(dc, stockFont);
	if (bitmap) {
		SelectObject(dc, stockBitmap);
		DeleteObject(bitmap);
	}
	for (HFONT& font : fonts) {
		DeleteObject(font);
		font = nullptr;
	}
	DeleteDC(dc);
	bitmap = nullptr;
	dc = nullptr;
}

void Poster::Advance() {
	if (state != State::Drawing) return;
	constexpr LONGLONG kBudgetMs = 6;
	LARGE_INTEGER rate, start, now;
	QueryPerformanceFrequency(&rate);
	QueryPerformanceCounter(&start);
	while (drawn < runs.size()) {
		DrawPiece(runs[drawn]);
		if (runChar == runs[drawn].length) {
			Settle(runs[drawn++]);
			runChar = 0;
		}
		QueryPerformanceCounter(&now);
		if ((now.QuadPart - start.QuadPart) * 1000 >= kBudgetMs * rate.QuadPart) return;
	}
	Finish(type.Upload(sheetSize, sheet.get()) ? State::Ready : State::Failed);
}

// ---- Bands --------------------------------------------------------------
// Each band returns its height; with `set` false it only measures.
float Poster::Hero(float y, bool set) {
	auto order = [set](int n) { return set ? n : -1; };
	const bool english = g_uiEnglish.load(std::memory_order_relaxed);
	constexpr float x = 548.f, w = kPageW - kMargin - x;
	const float missionW = english ? w : 860.f; // the Chinese copy turns at its full stop
	auto copy = [&](float top, bool draw) {
		auto step = [draw](int n) { return draw ? n : -1; };
		float at = Set(Display, UiText(UiId::AboutMotto, L"把选择权交给玩家自己"), x, top, w, kPaper, step(2), Fit::Balanced) + 12.f;
		if (draw) Bar(x, at, 64.f, 4.f, kGold, 1.f, 3);
		at = Set(Lead, UiText(UiId::AboutBelief, L"我们相信，每一位玩家都有权决定自己的游戏体验。"), x, at + 22.f, w, kMint, step(3), Fit::Balanced);
		at = Set(Body, UiText(UiId::AboutMission, L"Skeeto 致力于打破工具使用的门槛，让更多玩家能够自由地探索、定制和改善自己的游戏体验。我们提供可能性，而最终的选择始终属于玩家。"), x, at + 8.f, missionW, text, step(4));
		return Set(Heading, UiText(UiId::AboutStrip, L"开源   ·   免费   ·   普惠   ·   开放"), x, at + 18.f, w, kGold, step(5)) - top;
	};
	const float words = copy(0.f, false), height = (std::max)(words, float(philosophy_art::kLogoH));
	if (!set) return height;
	if (art) {
		constexpr float logoX = 78.f, halo = 330.f, cx = logoX + philosophy_art::kLogoW * .5f;
		const float cy = y + height * .5f;
		Halo(cx, cy, 580.f, 330.f, .62f);
		Stamp(art->ring, cx - halo * .5f, cy - halo * .5f, halo, halo, kMint, .14f, 0);
		Stamp(art->logo, logoX, cy - philosophy_art::kLogoH * .5f, philosophy_art::kLogoW, philosophy_art::kLogoH, kWhite, 1.f, order(1));
	}
	copy(y + (height - words) * .5f, true);
	return height;
}

struct Tenet {
	philosophy_art::Icon icon;
	UiTextEntry title, body;
};
constexpr Tenet kPrinciples[] = {
	{philosophy_art::Choice, {UiId::AboutChoice, L"尊重玩家的选择。"},
		{UiId::AboutChoiceBody, L"不替玩家定义什么是最好的游戏体验，尽可能赋予玩家自主选择的权利。"}},
	{philosophy_art::Simple, {UiId::AboutSimple, L"让复杂的技术变得简单。"},
		{UiId::AboutSimpleBody, L"将复杂的底层技术转化为直观、易用的功能，让普通玩家也能享受技术进步带来的便利。"}},
	{philosophy_art::Restraint, {UiId::AboutRestraint, L"保持克制。"},
		{UiId::AboutRestraintBody, L"尊重游戏原本的体验，尽量减少不必要的干预，让功能在需要时发挥作用，在关闭时安静地退出。"}},
	{philosophy_art::Quality, {UiId::AboutQuality, L"追求极致。"},
		{UiId::AboutQualityBody, L"在功能、性能、稳定性与美学之间持续探索，让免费开源的产品同样拥有出色的品质。"}},
};
constexpr Tenet kValues[] = {
	{philosophy_art::Source, {UiId::AboutSource, L"开源 · Open Source"},
		{UiId::AboutSourceBody, L"让技术透明，让知识共享，让每一个人都有学习、修改与创造的机会。"}},
	{philosophy_art::Free, {UiId::AboutFree, L"免费 · Free"},
		{UiId::AboutFreeBody, L"不设置付费门槛，不以付费区分玩家享有的功能。"}},
	{philosophy_art::Accessible, {UiId::AboutAccessible, L"普惠 · Accessible"},
		{UiId::AboutAccessibleBody, L"降低技术与使用门槛，让不同水平、不同设备条件的玩家都能受益。"}},
	{philosophy_art::Open, {UiId::AboutOpen, L"开放 · Open"},
		{UiId::AboutOpenBody, L"欢迎不同的声音、创意与贡献，鼓励自由探索和二次创作。"}},
};

// Principles and values side by side, two by two. Rows align across both halves.
float Poster::Tenets(float y, bool set) {
	constexpr float between = 72.f, gutter = 36.f, half = (kContentW - between) / 2, colW = (half - gutter) / 2;
	constexpr float icon = philosophy_art::kIcon, titleX = icon + 14.f;
	const Role copy = g_uiEnglish.load(std::memory_order_relaxed) ? Note : Body;
	const wchar_t* labels[] = {UiText(UiId::AboutDesign, L"设计哲学"), UiText(UiId::AboutValues, L"核心价值观")};
	const COLORREF accents[] = {kMint, kGold};
	const float top = y;
	float below = y;
	for (int side = 0; side < 2; ++side) {
		const float x = kMargin + side * (half + between);
		below = Set(Section, labels[side], x, top, half, accents[side], set ? 5 + side : -1);
		if (!set) continue;
		const float ruleX = x + quads.back().w / scale + 18.f;
		Bar(ruleX, (top + below) * .5f, x + half - ruleX, 1.f, accents[side], .34f, 5 + side);
	}
	y = below + 18.f;
	for (int row = 0; row < 2; ++row) {
		struct Cell { const Tenet* tenet; float x, title; int order; COLORREF accent; } cells[4];
		float head = icon;
		for (int i = 0; i < 4; ++i) {
			const int side = i / 2;
			Cell& c = cells[i];
			c = {&(side ? kValues : kPrinciples)[row * 2 + i % 2], kMargin + side * (half + between) + i % 2 * (colW + gutter),
				0.f, set ? 6 + row + i : -1, accents[side]};
			c.title = Set(Heading, UiText(c.tenet->title.id, c.tenet->title.chinese), 0.f, 0.f, colW - titleX, kPaper, -1, Fit::Balanced);
			head = (std::max)(head, c.title);
		}
		float bottom = y;
		for (const Cell& c : cells) {
			if (set) {
				if (art) Stamp(art->icons[c.tenet->icon], c.x, y + (head - icon) * .5f, icon, icon, c.accent, 1.f, c.order);
				Set(Heading, UiText(c.tenet->title.id, c.tenet->title.chinese), c.x + titleX, y + (head - c.title) * .5f,
					colW - titleX, kPaper, c.order, Fit::Balanced);
			}
			bottom = (std::max)(bottom, Set(copy, UiText(c.tenet->body.id, c.tenet->body.chinese), c.x, y + head + 8.f, colW, text, c.order));
		}
		y = bottom + (row ? 0.f : 26.f);
	}
	return y - top;
}

float Poster::Vision(float y, bool set) {
	auto order = [set](int n) { return set ? n : -1; };
	constexpr float ring = philosophy_art::kRing, ringX = kPageW - kMargin - ring;
	constexpr float leadW = 540.f, bodyX = kMargin + leadW + 56.f, bodyW = ringX - 56.f - bodyX;
	const bool english = g_uiEnglish.load(std::memory_order_relaxed);
	auto lead = [&](float at, bool draw) {
		at = Set(Section, UiText(UiId::AboutVision, L"我们的愿景"), kMargin, at, leadW, kGold, draw ? 10 : -1);
		return Set(english ? Lead : Statement, UiText(UiId::AboutFuture, L"让 Skeeto 成为一个由玩家创造、由社区共同开发与维护、持续演进的开放项目。"), kMargin, at + 8.f, leadW, kPaper, draw ? 10 : -1, english ? Fit::Natural : Fit::Balanced);
	};
	auto body = [&](float at, bool draw) {
		const Role copy = english ? Note : Body;
		at = Set(copy, UiText(UiId::AboutTogether, L"我们希望每一位玩家都能够参与其中。无论是提交一行代码、提出一个想法、制作一份素材，还是反馈一个问题，都能成为推动 Skeeto 前进的力量。"), bodyX, at, bodyW, text, draw ? 11 : -1);
		return Set(copy, UiText(UiId::AboutLegacy, L"我们也希望 Skeeto 的生命力能够超越任何一位开发者，让它所积累的技术、经验与创造力，长久地留在社区之中。"), bodyX, at + 10.f, bodyW, text, draw ? 11 : -1);
	};
	const float leadH = lead(0.f, false), bodyH = body(0.f, false), height = (std::max)({leadH, bodyH, ring});
	if (!set) return height;
	const float mid = y + height * .5f;
	if (art) {
		Halo(ringX + ring * .5f, mid, 300.f, kPageH - mid, .62f);
		// The logo's reticle, with the community at its centre.
		Stamp(art->ring, ringX, mid - ring * .5f, ring, ring, kMint, .95f, order(12));
	}
	lead(mid - leadH * .5f, true);
	body(mid - bodyH * .5f, true);
	const wchar_t* community = UiText(UiId::AboutCommunity, L"源于玩家，归于社区。");
	const Role voice = english ? Note : Lead;
	constexpr float inner = 158.f, innerX = ringX + (ring - inner) * .5f;
	const float voiceH = Set(voice, community, innerX, 0.f, inner, kPaper, -1, Fit::Balanced, true);
	Set(voice, community, innerX, mid - voiceH * .5f, inner, kPaper, 12, Fit::Balanced, true);
	return height;
}

void Poster::Compose(float pageScale, COLORREF textColor, const philosophy_art::Atlas* atlas) {
	Finish(State::Failed); // drops an unfinished poster
	quads.clear();
	runs.clear();
	drawn = 0;
	runChar = 0;
	scale = pageScale;
	text = textColor;
	art = atlas;
	dc = CreateCompatibleDC(nullptr);
	if (!dc) return;
	stockFont = GetCurrentObject(dc, OBJ_FONT);
	const wchar_t* face = g_uiEnglish.load(std::memory_order_relaxed) ? L"Segoe UI" : L"Microsoft YaHei";
	for (int role = 0; role < RoleCount; ++role) {
		fonts[role] = CreateFontW(-Em(Role(role)), 0, 0, 0, kStyles[role].weight, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
		TEXTMETRICW metrics{};
		SelectObject(dc, fonts[role]);
		GetTextMetricsW(dc, &metrics);
		cell[role] = (metrics.tmHeight + kSamples - 1) / kSamples;
	}
	const float hero = Hero(0.f, false), tenets = Tenets(0.f, false), vision = Vision(0.f, false);
	// The footer follows the last band, so it needs only half a gap below it.
	const float gap = (std::max)(0.f, (kPageH - hero - tenets - vision) / 3.5f);
	Hero(gap, true);
	Tenets(gap * 2 + hero, true);
	Vision(gap * 3 + hero + tenets, true);
	if (Prepare()) state = State::Drawing;
	else Finish(State::Failed);
}

// ---- Frame --------------------------------------------------------------
float PageScale() {
	const float scale = (std::max)(g_menuScale, kMinScale);
	if (g_menuClientCw < 80 || g_menuClientCh < 80) return scale;
	const float footer = (MenuFooterReserve() + 10) * g_menuScale;
	return (std::min)({scale, (g_menuClientCw - 2 * kMenuMargin) / float(kPageW),
		(g_menuClientCh - 2 * kMenuMargin - footer) / float(kPageH)});
}

// The poster for the current state; typeset only when one of its inputs changed.
const Poster& CurrentPoster(COLORREF text, float scale, const philosophy_art::Atlas* art) {
	struct Key {
		int epoch;
		bool english;
		float scale;
		COLORREF text;
		void* surface;
		const philosophy_art::Atlas* art;
		bool operator==(const Key& o) const {
			return epoch == o.epoch && english == o.english && scale == o.scale
				&& text == o.text && surface == o.surface && art == o.art;
		}
	};
	static Poster poster;
	static Key shown{-1};
	const Key wanted{SurfUiFontEpoch(), g_uiEnglish.load(std::memory_order_relaxed), scale, text, g_surf, art};
	if (!(shown == wanted)) {
		shown = wanted;
		poster.Compose(scale, text, art);
	}
	poster.Advance();
	return poster;
}

// Milliseconds since the page came into view, and since its copy could be shown.
struct Age { float art, copy; };
Age PosterAge(bool ready) {
	static DWORD opened = 0, typed = 0, last = 0;
	const DWORD now = GetTickCount();
	if (!last || now - last > 250u) opened = typed = now;
	if (!ready) typed = now;
	last = now;
	return {float(now - opened), float(now - typed)};
}

void Tint(COLORREF color, float alpha) {
	SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), int(alpha * 255.f + .5f));
}

void Draw(const philosophy_art::Sheet& sheet, const Region& r, int x, int y, int w, int h) {
	const float tw = float(sheet.width), th = float(sheet.height);
	SurfDrawTexturedUv(x, y, x + w, y + h, sheet.id, r.x / tw, r.y / th, (r.x + r.w) / tw, (r.y + r.h) / th);
}
} // namespace

void PhilosophyPaint(MenuPagePaint& ui) {
	const float scale = PageScale();
	if (g_menuLayoutDry) {
		const float toMenu = scale / g_menuScale;
		g_menuContentRight = int(kPageW * toMenu + .5f) - (g_menuStyle.outline ? 26 : 22);
		MenuNoteBottom(int(kPageH * toMenu + .5f));
		ui.Footer();
		return;
	}
	Tint(kInk, .94f);
	SurfFill(g_menuOx + 1, g_menuOy + 1, g_menuOx + g_menuW - 1, g_menuOy + g_menuH - 1);
	const auto* art = philosophy_art::Acquire(scale);
	const Poster& poster = CurrentPoster(ui.cText, scale, art);
	const Age age = PosterAge(poster.Ready());
	for (const Quad& quad : poster.quads) {
		// The logo opens the page while the copy is still being drawn.
		const bool opening = quad.source == Source::Art && quad.order < 2;
		if (!opening && !poster.Ready()) continue;
		const float t = std::clamp(((opening ? age.art : age.copy) - quad.order * 45.f) / 300.f, 0.f, 1.f);
		const float shown = 1.f - (1.f - t) * (1.f - t) * (1.f - t);
		if (shown <= 0.f) continue;
		const int x = g_menuOx + quad.x, y = g_menuOy + quad.y;
		Tint(quad.color, quad.alpha * shown);
		if (quad.source == Source::Fill) {
			SurfFill(x, y, x + (std::max)(1, int(quad.w * shown)), y + quad.h); // rules draw themselves out
			continue;
		}
		// Copy and icons rise into place; the backdrop only fades.
		const int lift = quad.order > 0 ? int(16.f * scale * (1.f - shown) + .5f) : 0;
		Draw(quad.source == Source::Type ? poster.type : art->sheet, quad.src, x, y + lift, quad.w, quad.h);
	}
	ui.Footer();
}
