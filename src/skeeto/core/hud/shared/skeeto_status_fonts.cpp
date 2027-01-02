#include "hud/shared/skeeto_status_fonts.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "shared/skeeto_ui_text.h"

unsigned long g_hudFont = 0;
int g_hudFontTall = 0;
static int g_hudFontLang = -1;

void HudStatusInvalidateFont() {
	g_hudFont = 0;
	g_hudFontTall = 0;
	g_hudFontLang = -1;
}

void HudStatusEnsureFont() {
	ClampElimHudPosition();
	const int want = HudFontPx(g_elimHud.font);
	if (g_hudFont && g_hudFontTall == want && g_hudFontLang == UiHudLanguage(g_elimHud.language)) return;
	if (!g_surf) return;
	static SurfOwnedHudFont hudFont;
	const unsigned long f = HudAcquireLayoutFont(want, hudFont, 700);
	if (!f) return;
	g_hudFont = f;
	g_hudFontTall = want;
	g_hudFontLang = UiHudLanguage(g_elimHud.language);
}
