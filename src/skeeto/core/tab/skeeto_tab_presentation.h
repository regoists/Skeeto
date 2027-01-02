#pragma once

#include "panels/skeeto_panel_draw.h"
#include "hud/shared/skeeto_hud_layout.h"

// A design moves whole data groups. The sampled row, team order, score
// ownership and icon lookup stay in the TAB board.
namespace tab_ui {
struct Header {
	wchar_t title[180], detail[192], chapter[48];
	int survivors, infected, spectators;
	bool localInfected;
};

struct StateMark {
	const wchar_t* label;
	COLORREF fill;
	int alpha = 235;
	COLORREF text = RGB(255, 255, 255);
	bool thirdStrike = false;
};

struct Stage;
struct Vitals {
	int hp, barWidth, status;
};
struct Design {
	int width, head, titlePx, rows[3];
	int tag, avatar, name, primary, secondary, items, ci, si, ping;
	Vitals survivors, infected;
	int nameWidth, statusWidth, primaryWidth, barHeight[3];
	COLORREF muted, dim, healthy;
	void (*header)(const Stage&, Header&);
	void (*team)(const Stage&, int cy, int height, bool infected);
	void (*row)(const Stage&, int y0, int y1, bool local, bool infected);
	void (*gauge)(const Stage&, int x, int y, int w, int h, int solid, int temp, COLORREF color);

	Design WithWeapons(bool showPrimary, bool showSecondary) const;
	bool HasPrimary() const { return primary < secondary; }
	bool HasSecondary() const { return secondary < items; }
};

const Design& For(PanelTheme theme);

// One Paint frame. Text positions stay fixed while the artwork moves.
struct Stage {
	const PanelStyleColors& ps;
	const Design& d;
	int x0, y0, x1, headH, scale;
	bool resScale;
	unsigned long title, smallFont;
	int titlePx, smallPx;

	int U(int n) const { return HudScalePxPanel(n, scale, resScale); }
	int X(int n) const { return x0 + U(n); }
	COLORREF accent() const { return RGB(ps.accR, ps.accG, ps.accB); }
	COLORREF highlight() const { return RGB(ps.hiR, ps.hiG, ps.hiB); }
	int Badge(int x, int cy, int height, int pad, const wchar_t* label, COLORREF fill,
		int alpha, COLORREF text) const;
	void States(const Vitals&, int cy, int height, int pad, const StateMark* marks, int count) const;
	void Columns(int y, int height, bool infected, bool detail) const;
};
}
