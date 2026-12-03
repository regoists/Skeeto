"""Phase E wave 8: generate hub menu TUs from skeeto_client_runtime.cpp."""
from __future__ import annotations

from pathlib import Path
import textwrap

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
CORE = ROOT / "src/skeeto/core"

COMMON_PREAMBLE = """#pragma once
#include "skeeto_menu_page.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>
"""


def slice_between(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[a:b]


def branch_body(text: str, branch: str, next_branch: str) -> str:
    a = text.index(branch)
    b = text.index(next_branch, a + len(branch))
    chunk = text[a:b]
    inner = chunk.split("{", 1)[1]
    depth = 1
    i = 0
    while i < len(inner) and depth > 0:
        if inner[i] == "{":
            depth += 1
        elif inner[i] == "}":
            depth -= 1
        i += 1
    return textwrap.dedent(inner[: i - 1] if depth == 0 else inner)


def key_block(text: str, start: str, end: str) -> str:
    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]
    a = impl.index(start)
    b = impl.index(end, a)
    chunk = impl[a:b]
    if "{" not in chunk:
        return textwrap.dedent(chunk)
    inner = chunk.split("{", 1)[1].rsplit("}", 1)[0]
    return textwrap.dedent(inner)


def write_header(name: str, extra_includes: str, desc: str, paint_sig: str, paint_body: str) -> None:
    h = f"""{COMMON_PREAMBLE}
{extra_includes}
{desc}

{paint_sig};

bool {name}MenuKey(int digit);
bool {name}MenuAdjust(int direction);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col, class AdjustColor>
void {name}MenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {{
{paint_body}
}}
"""
    (CORE / f"skeeto_{name}_menu.h").write_text(h, encoding="utf-8")


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")

    main_esc_desc = slice_between(
        text,
        "enum class MainUiSetupAction : unsigned char {",
        "enum class CampaignOutlineMenuAction {",
    )

    radar_desc = slice_between(
        text,
        "static const UiTextEntry kRadarUiLabels[] = {",
        "struct SoundVolumeMenuItem {",
    ).replace("static int g_radarMenuSel = 0;", "extern int g_radarMenuSel;")
    radar_desc = radar_desc.replace(
        "static std::atomic_int g_radarEditRequest{-1};",
        "extern std::atomic_int g_radarEditRequest;",
    )
    radar_desc = radar_desc.replace("static bool RadarMenuPage", "inline bool RadarMenuPage", 1)
    radar_desc = radar_desc.replace("static bool RadarMenuItemEnabled", "inline bool RadarMenuItemEnabled", 1)
    radar_desc = radar_desc.replace("static int RadarMenuItemCount", "inline int RadarMenuItemCount", 1)
    radar_desc = radar_desc.replace("static int RadarMenuItemLabel", "inline int RadarMenuItemLabel", 1)
    radar_desc = radar_desc.replace("static const RadarMainMenuItem* RadarMainMenuItemAt", "inline const RadarMainMenuItem* RadarMainMenuItemAt", 1)
    radar_desc = radar_desc.replace("static int RadarMainMenuPageRows", "inline int RadarMainMenuPageRows", 1)
    radar_desc = radar_desc.replace("static int RadarMenuSettingIndex", "inline int RadarMenuSettingIndex", 1)
    cut = radar_desc.index("static void RadarMenuChanged()")
    radar_desc = radar_desc[:cut] + (
        "void RadarMenuChanged();\nbool RadarMenuAdjust(int direction);\n"
        "void RadarConsoleStatus();\nvoid RadarMenuBeginEdit(unsigned label);\n"
    )

    sound_desc = slice_between(text, "struct SoundVolumeMenuItem {", "enum class CareerArchiveSection")

    _help_bg = slice_between(
        text,
        "enum class HelpDebugMenuAction : unsigned char {",
        "enum class LocalCharacterHubMenuAction : unsigned char {",
    )
    help_desc, bg_desc = _help_bg.split("enum class BackgroundEngineMenuAction", 1)
    bg_desc = "enum class BackgroundEngineMenuAction" + bg_desc

    script_desc = slice_between(text, "enum class SkeetoScriptMenuAction : unsigned char {", "enum class SupplyScanMenuAction")

    esc_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageEscMenuUi) {",
        "} else if (g_menuPage == kMenuPageMainMenuUi) {",
    )
    main_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageMainMenuUi) {",
        "} else if (RadarMenuPage(g_menuPage)) {",
    )
    radar_paint = branch_body(
        text,
        "} else if (RadarMenuPage(g_menuPage)) {",
        "\t\t} else if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay",
    )
    bg_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageBackgroundEngine) {",
        "} else if (g_menuPage == kMenuPageCareerArchive) {",
    )
    help_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageHelpDebug) {",
        "} else if (g_menuPage == kMenuPageDisclaimer) {",
    )
    script_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageSkeetoScript) {",
        "} else if (g_menuPage == kMenuPageCombatVisual) {",
    )
    sound_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageSoundVolume) {",
        "} else if (g_menuPage == kMenuPageSilentSi) {",
    )

    esc_key = key_block(text, "if(g_menuPage==kMenuPageEscMenuUi){", "if (g_menuPage == kMenuPageMainMenuUi)")
    main_key = key_block(text, "if (g_menuPage == kMenuPageMainMenuUi) {", "if (RadarMenuPage(g_menuPage))")
    radar_key = key_block(text, "if (RadarMenuPage(g_menuPage)) {", "if (g_menuPage == kMenuPageBackgroundEngine)")
    bg_key = key_block(text, "if (g_menuPage == kMenuPageBackgroundEngine) {", "if (g_menuPage == kMenuPageLastMusic)")
    script_key = key_block(text, "if (g_menuPage == kMenuPageSkeetoScript) {", "if (g_menuPage == kMenuPageClientPerf)")
    sound_key = key_block(text, "if (g_menuPage == kMenuPageSoundVolume) {", "if (g_menuPage == kMenuPageSilentSi)")
    help_key = key_block(text, "if (g_menuPage == kMenuPageHelpDebug) {", "if (g_menuPage == kMenuPageDisclaimer)")

    radar_helpers = slice_between(
        text,
        "static void RadarMenuChanged() {",
        "struct SoundVolumeMenuItem {",
    )
    radar_helpers = radar_helpers.replace("static void RadarMenuChanged", "void RadarMenuChanged", 1)
    radar_helpers = radar_helpers.replace("static void RadarMenuChanged", "void RadarMenuChanged", 1)
    radar_helpers = radar_helpers.replace(
        "static void RadarMenuAdjust(int direction) {",
        "bool RadarMenuAdjust(int direction) {\n\tif (!RadarMenuPage(g_menuPage)) return false;\n",
        1,
    )
    radar_helpers = radar_helpers.replace("static void RadarConsoleStatus", "void RadarConsoleStatus", 1)
    radar_helpers = radar_helpers.replace("static void RadarMenuBeginEdit", "void RadarMenuBeginEdit", 1)
    radar_helpers = radar_helpers.replace(
        "\tif (!selected || g_radarMenuSel < 0) return;",
        "\tif (!selected || g_radarMenuSel < 0) return false;",
        1,
    )
    radar_helpers = radar_helpers.replace(
        "\tRadarMenuChanged();\n}",
        "\tRadarMenuChanged();\n\treturn true;\n}",
        1,
    )

    sound_adjust = """bool SoundVolumeMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageSoundVolume) return false;
	if (SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel))
		MenuAdjustSoundVolume(direction * g_optClientSoundVolStep);
	else if (SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel))
		MenuAdjustAudioMixerAux(direction * SoundVolumeAuxSelectedStep(g_soundVolumeAuxSel));
	else return false;
	return true;
}
"""

    (CORE / "skeeto_ui_main_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
#include "skeeto_mainui_hub.h"
{main_esc_desc.split("struct EscUiSetupItem", 1)[0].rstrip()}

bool MainUiSetupMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void MainUiSetupMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageMainMenuUi) return;
{paint_buf}{main_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_ui_main_menu.cpp").write_text(
        f"""#include "skeeto_ui_main_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool MainUiSetupMenuKey(int digit) {{
	if (g_menuPage != kMenuPageMainMenuUi) return false;
{main_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    esc_only = "struct EscUiSetupItem" + main_esc_desc.split("struct EscUiSetupItem", 1)[1]
    (CORE / "skeeto_ui_esc_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
#include "skeeto_escmenu_settings.h"
{esc_only}

bool EscUiSetupMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void EscUiSetupMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageEscMenuUi) return;
{paint_buf}{esc_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_ui_esc_menu.cpp").write_text(
        f"""#include "skeeto_ui_esc_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool EscUiSetupMenuKey(int digit) {{
	if (g_menuPage != kMenuPageEscMenuUi) return false;
{esc_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    (CORE / "skeeto_supply_radar_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
#include "skeeto_navigation.h"
#include <atomic>
{radar_desc}

bool SupplyRadarMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void SupplyRadarMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {{
	if (!RadarMenuPage(g_menuPage)) return;
{paint_buf}{radar_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_supply_radar_menu.cpp").write_text(
        f"""#include "skeeto_supply_radar_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

int g_radarMenuSel = 0;
std::atomic_int g_radarEditRequest{{-1}};

{radar_helpers}

bool SupplyRadarMenuKey(int digit) {{
	if (!RadarMenuPage(g_menuPage)) return false;
{radar_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    paint_buf = "\twchar_t buf[192]{};\n"

    (CORE / "skeeto_background_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
#include "skeeto_background_settings.h"
{bg_desc.rstrip()}

bool BackgroundEngineMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void BackgroundEngineMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageBackgroundEngine) return;
{paint_buf}{bg_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_background_menu.cpp").write_text(
        f"""#include "skeeto_background_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool BackgroundEngineMenuKey(int digit) {{
	if (g_menuPage != kMenuPageBackgroundEngine) return false;
{bg_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    (CORE / "skeeto_help_debug_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
{help_desc}

bool HelpDebugMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void HelpDebugMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageHelpDebug) return;
{paint_buf}{help_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_help_debug_menu.cpp").write_text(
        f"""#include "skeeto_help_debug_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_mainui_services.h"

bool HelpDebugMenuKey(int digit) {{
	if (g_menuPage != kMenuPageHelpDebug) return false;
{help_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    (CORE / "skeeto_skeeto_script_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
#include "skeeto_no_corpse.h"
#include "skeeto_hold_to_fire.h"
{script_desc}

bool SkeetoScriptHubMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void SkeetoScriptHubMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageSkeetoScript) return;
{paint_buf}{script_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_skeeto_script_menu.cpp").write_text(
        f"""#include "skeeto_skeeto_script_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool SkeetoScriptHubMenuKey(int digit) {{
	if (g_menuPage != kMenuPageSkeetoScript) return false;
{script_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    (CORE / "skeeto_sound_volume_menu.h").write_text(
        f"""{COMMON_PREAMBLE}
{sound_desc}

int* SoundVolumePercentPtr(int menuSelection);
void MenuAdjustSoundVolume(int delta);
void MenuAdjustAudioMixerAux(int delta);
void CycleSoundVolStep(int dir);
void AudioMixerPushConVars();
void ClientUxSettingsClampVolumes();

extern int g_soundVolumeMenuSel;
extern int g_soundVolumeAuxSel;

bool SoundVolumeMenuKey(int digit);
bool SoundVolumeMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col, class AdjustColor>
void SoundVolumeMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageSoundVolume) return;
{paint_buf}{sound_paint}
}}
""",
        encoding="utf-8",
    )
    (CORE / "skeeto_sound_volume_menu.cpp").write_text(
        f"""#include "skeeto_sound_volume_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

{sound_adjust}

bool SoundVolumeMenuKey(int digit) {{
	if (g_menuPage != kMenuPageSoundVolume) return false;
{sound_key}
	return true;
}}
""",
        encoding="utf-8",
    )

    print("wave8_gen_sources: wrote menu TU headers/cpp")


if __name__ == "__main__":
    main()