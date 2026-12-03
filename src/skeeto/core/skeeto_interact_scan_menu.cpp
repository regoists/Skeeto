#include "skeeto_interact_scan_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_clientux_scan.h"

bool InteractScanMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageInteractScan) return false;
	const InteractScanMenuItem* item = InteractScanMenuItemAt(g_interactScanSel + 1);
	if (!item || !InteractScanAdjustable(item->action)) return true;
	if (item->action == InteractScanMenuAction::AdjustRadius) {
		const int next = ClampAdd(g_interactScanRadius, direction * 200, 400, 3200);
		if (next == g_interactScanRadius) return true;
		g_interactScanRadius = next;
	} else {
		const int next = ClampAdd(g_interactScanHoldSec, direction, 1, 15);
		if (next == g_interactScanHoldSec) return true;
		g_interactScanHoldSec = next;
	}
	SaveSettings();
	return true;
}

bool InteractScanMenuKey(int digit) {
	if (g_menuPage != kMenuPageInteractScan) return false;

	if (digit == 0) {
		g_menuPage = kMenuPageCombatVisual;
		g_menuSub = 1;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InteractScanMenuItem* item = InteractScanMenuItemAt(digit);
	if (!item) return true;
	if (InteractScanAdjustable(item->action)) {
		g_interactScanSel = digit - 1;
		EngClientCmd("play buttons/button14");
		return true;
	}
	switch (item->action) {
	case InteractScanMenuAction::Toggle:
		g_optInteractScan = !g_optInteractScan;
		if (!g_optInteractScan) g_interactScanRelease = true;
		break;
	case InteractScanMenuAction::CycleColor:
		g_interactScanColor = (AcidOutlineNormColor(g_interactScanColor) + 1) % kAcidOutlineColorCount;
		break;
	default:
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}