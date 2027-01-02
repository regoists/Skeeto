#pragma once

#include "ui_main/skeeto_mainui_layout_types.h"

struct MainUiAppliedLayout {
	MainUiLayoutSlot slots[kMainUiLayoutMax]{};
	int count = 0;
	bool hideDecor = false;
	unsigned revision = 0; // Slot replacement only. Never serialized.
};

// Initialized before Paint starts, then modified only on the Paint thread.
extern MainUiAppliedLayout g_mainUiAppliedLayout;

inline constexpr int kMainUiThemeCount = 7;
inline constexpr int kMainUiDefaultTheme = 4; // REGALIA
struct MainUiConfigValues {
	int enabled,accent,backdrop,mode,difficulty,recent,query,battles;
	int backdropFollow=0,backdropRgb=0,limit=256;
	int hints=1,version=1,gameName=1,textAutoScale=1,logo=1,accentLine=1,fixedShortcuts=1;
	int theme=kMainUiDefaultTheme,motion=1;
};

// Geometry in layout units, shared by the live home and editor canvas.
struct MainUiWelcome {
	int x=0,y=0,w=0,h=0;
	bool stock=false;
	const MainUiLayoutSlot* signature=nullptr;
	bool InsetTitle(const MainUiLayoutSlot& b) const {
		return stock&&(b.id==700||(b.id==701&&b.action==931&&b.x==312&&b.y==169));
	}
	int TextWidth(const MainUiLayoutSlot& b) const;
};
MainUiWelcome MainUiWelcomeArea(const MainUiLayoutSlot* slots,int count);

bool MainUiActionKnown(int action);
bool MainUiLayoutHasNavigationHint();
void MainUiLayoutReset();
void MainUiLayoutCommit(const MainUiLayoutSlot (&draft)[kMainUiLayoutMax], int count, bool decor);
void MainUiLayoutToggleDecor();
bool MainUiConfigWriteProfile(char* body, const MainUiConfigValues& values);
bool MainUiConfigReadProfile(const char* body, MainUiConfigValues& values);
