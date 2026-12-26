#pragma once

#include "chapstats/skeeto_chapstats_panel.h"

namespace chapter_ui {
// The freeze pass and the eventual loading-screen Paint share the same fit.
int FitScale(int scale, bool resScale, int designW, int designH, int maxW, int maxH, PanelTheme theme = PanelTheme::Classic);

struct Geometry {
	int width, height, columns, rows;
};

Geometry Measure(int layout, int shown, int more);

// A single Paint's already ranked, formatted data. Only visible rows enter
// this view. Winners still reflect the full ledger, including overflow rows.
struct Metric {
	int value;
	bool best;
	wchar_t text[16];
};
struct Player {
	const ChapStatsRec* rec;
	int score, awards;
	wchar_t points[16];
	Metric cells[9];
};
struct Report {
	const ChapStatsPanelView& panel;
	int shown, more, page, fields;
	bool live, quiet;
	DWORD elapsed;
	const wchar_t* scoreLabel;
	const wchar_t* tabs[7];
	int tabCount;
	wchar_t place[224];
	const wchar_t* labels[9];
	int peaks[9];
	int mostAwards;
	Player rows[16];
};

bool Draw(const Report& report, bool allowFonts, int screenW, int screenH);
}
