#include "bus/commands/skeeto_skcmd_mainmenu.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "ui_main/skeeto_mainui_background.h"
#include "settings/skeeto_background_settings.h"
#include <Windows.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>

void SkCmd_MainMenuUi(int* cmd) {
	const char* arg = CmdArg(cmd,1);
	if (arg && !_stricmp(arg,"status")) {
		char line[384]{};
		snprintf(line,sizeof(line),"mainmenu: enabled=%d context=%d homepage=%u owned=%d native=%d modal=%d fault=%d popup=%s",
			g_optMainMenuUi ? 1 : 0,g_mainUiMenuContext.load() ? 1 : 0,g_mainUiHome,g_mainUiOwned ? 1 : 0,
			g_mainUiNative ? 1 : 0,g_mainUiModal ? 1 : 0,g_mainUiFault ? 1 : 0,g_mainUiModalName);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: gate=%s last=%s paints=%u mode=%d connected=%d ingame=%d loading=%d root=%u visited=%d hits=%d popups=%d checked=%d",
			g_mainUiGate,g_mainUiLastGate,g_mainUiPaintCount,g_mainUiPaintMode,g_mainUiConnected?1:0,g_mainUiInGame?1:0,g_mainUiLoading?1:0,
			g_mainUiSearchRoot,g_mainUiSearchVisited,g_mainUiSearchHits,g_mainUiPopupTotal,g_mainUiPopupChecked);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: popupclass=%s keyboard=%d mouse=%d children=%d bg-enabled=%d bg-active=%d hides=%u draws=%u",
			g_mainUiModalClass,g_mainUiModalKeyboard?1:0,g_mainUiModalMouse?1:0,g_mainUiModalChildren,
			g_optBackgroundEngine?1:0,g_backgroundWasMenuActive?1:0,g_mainUiHideCount,g_mainUiDrawCount);
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: panel=%d flyout=%d native-command=%s notice=%d underlay=%d layer-hook=%d backdrop=%d",g_mainUiPanel,g_mainUiFlyout,g_mainUiLastCommand,g_mainUiNotice,g_mainUiUnderlay.load(std::memory_order_relaxed)?1:0,g_backgroundGameUiHooked?1:0,g_mainUiBackdrop);
		ConEcho(line);
		MainUiFailureStatus(line, sizeof(line));
		ConEcho(line);
		snprintf(line,sizeof(line),"mainmenu: addon-load=%s (native GameUI completion state; sampled only beside a visible Addons button)",g_mainUiAddonsState<0?"unknown":g_mainUiAddonsState?"loading":"complete");
		ConEcho(line); return;
	}
	if(arg && !_stricmp(arg,"edit")){RuntimeEvent("MainUI","console=editor");MainUiRequestEditor();ConEcho("Close console to edit the homepage.");return;}
	if (arg && !_stricmp(arg,"native")) { RuntimeEvent("MainUI","console=native"); MainUiUseNative(); return; }
	if (arg && (!_stricmp(arg,"1") || !_stricmp(arg,"home"))) MainUiSetEnabled(true);
	else if (arg && !_stricmp(arg,"0")) MainUiSetEnabled(false);
	else if (CmdArgC(cmd)<=1) MainUiSetEnabled(!g_optMainMenuUi);
	else { ConEcho("Usage: skeeto_mainmenu [0|1|home|native|edit|status]"); return; }
	RuntimeEvent("MainUI",g_optMainMenuUi ? "console=home" : "console=disabled");
	ConEcho(g_optMainMenuUi ? "Skeeto homepage enabled. Close console to show it. Shortcuts: Homepage settings." : "Skeeto homepage disabled; stock UI restored on next Paint.");
}

void SkCmd_MainMenuNative(int*){MainUiShortcutRequest(0);}
void SkCmd_MainMenuHome(int*){MainUiShortcutRequest(1);}
void SkCmd_MainMenuEdit(int*){MainUiShortcutRequest(2);}
void SkCmd_MainMenuBgRgb(int* cmd) {
	const int count = CmdArgC(cmd);
	if (count == 2 && !_stricmp(CmdArg(cmd, 1), "reset")) {
		MainUiSelectBackdropColor(0);
		return;
	}
	int rgb[3]{};
	bool ok = count == 4;
	for (int i = 0; i < 3 && ok; ++i) {
		const char* arg = CmdArg(cmd, i + 1);
		char* end = nullptr;
		const long value = strtol(arg, &end, 10);
		if (end == arg || *end || value < 0 || value > 255) ok = false;
		else rgb[i] = static_cast<int>(value);
	}
	if (!ok) {
		ConEcho("Usage: skeeto_mainmenu_bg_rgb R G B (0-255) | reset");
		return;
	}
	MainUiSelectBackdropColor(static_cast<int>(RGB(rgb[0], rgb[1], rgb[2])));
}
void SkCmd_MainMenuBackground(int* cmd){
 const char* arg=CmdArg(cmd,1);if(CmdArgC(cmd)>1&&strcmp(arg,"0")&&strcmp(arg,"1")){ConEcho("Usage: skeeto_mainmenu_background [0|1]; Esc restores menus");return;}
 if(CmdArgC(cmd)>1&&!strcmp(arg,"0")){MainUiShowHome();return;}
 MainUiShowBackground();
 ConEcho("Background view requested. Close console; Esc restores menus.");
}