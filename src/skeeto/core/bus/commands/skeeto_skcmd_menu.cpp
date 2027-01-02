#include "bus/commands/skeeto_skcmd_menu.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_page_ids.h"

void SkCmd_SkeetoMenu(int*) {
	MenuToggleFromCommand();
}

void SkCmd_FeedbackPicker(int*) {
	MenuOpenPage(kMenuPageFeedbackPicker);
}

void SkCmd_CfHudPage(int*) {
	MenuOpenPage(kMenuPageCfFeedback);
}

void SkCmd_CfXhairPage(int*) {
	MenuOpenPage(kMenuPageCfCrosshair);
}
