"""Phase E wave 9: generate hub menu TUs from skeeto_client_runtime.cpp."""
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
    inner = chunk.split("{", 1)[1].rsplit("}", 1)[0]
    return textwrap.dedent(inner)


def write_hub(header_path: Path, cpp_path: Path, header: str, cpp: str) -> None:
    header_path.write_text(header, encoding="utf-8")
    cpp_path.write_text(cpp, encoding="utf-8")


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    paint_buf = "\twchar_t buf[192]{};\n"

    career_meta = slice_between(
        text,
        "enum class CareerArchiveSection : unsigned char {",
        "static int SafeMusicTrackIndexAt",
    ).replace("static CareerArchiveSection", "inline CareerArchiveSection", 1)
    career_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageCareerArchive) {",
        "} else if (g_menuPage == kMenuPageCfgOverride) {",
    )
    write_hub(
        CORE / "skeeto_career_archive_menu.h",
        CORE / "skeeto_career_archive_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_career.h"
{career_meta}

bool CareerArchiveMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class SectionColor>
void CareerArchiveMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cSection) {{
	if (g_menuPage != kMenuPageCareerArchive) return;
{paint_buf}{career_paint}
}}
""",
        """#include "skeeto_career_archive_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool CareerArchiveMenuKey(int digit) {
	if (g_menuPage != kMenuPageCareerArchive) return false;
	if (digit == 0) { g_menuPage = 0; g_menuSub = 1; EngClientCmd("play buttons/button11"); return true; }
	if (digit == 1) { CareerArchiveRefresh(); MenuMarkDirty(); EngClientCmd("play buttons/button14"); return true; }
	return false;
}
""",
    )

    cfg_meta = slice_between(text, "enum class CfgOverrideMenuAction", "enum class ColorCorrectionMenuAction")
    cfg_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageCfgOverride) {",
        "} else if (g_menuPage == kMenuPageHelpDebug) {",
    ).replace("CfgOvScanPresets", "CfgOvMenuScanPresets").replace("CfgOvLoadCurrent", "CfgOvMenuLoadCurrent")
    write_hub(
        CORE / "skeeto_cfg_override_menu.h",
        CORE / "skeeto_cfg_override_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_cfg_override_externs.h"
{cfg_meta}

bool CfgOverrideMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void CfgOverrideMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageCfgOverride) return;
{paint_buf}{cfg_paint}
}}
""",
        """#include "skeeto_cfg_override_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_hub_menu_externs.h"

bool CfgOverrideMenuKey(int digit) {
	if (g_menuPage != kMenuPageCfgOverride) return false;
	if (digit == 0) {
		g_menuPage = kMenuPageClientConvenience;
		g_menuSub = 0;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CfgOverrideMenuItem* item = SinglePageMenuItemAt(kCfgOverrideMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case CfgOverrideMenuAction::ToggleEnabled:
		g_optCfgOverride = !g_optCfgOverride;
		if (!g_optCfgOverride && g_optCfgOverrideRestore) CfgOvMenuRestoreTouched();
		else if (g_optCfgOverride) { CfgOvMenuLoadCurrent(); CfgOvMenuApply(false); }
		break;
	case CfgOverrideMenuAction::CyclePreset:
		if (!CfgOvMenuCycle(1, true)) { EngClientCmd("play buttons/button10"); return true; }
		break;
	case CfgOverrideMenuAction::RescanPresets:
		g_cfgOvNeedScan = true;
		CfgOvMenuScanPresets();
		CfgOvMenuLoadCurrent();
		break;
	case CfgOverrideMenuAction::ApplyNow:
		if (!g_cfgOverridePreset[0]) { EngClientCmd("play buttons/button10"); return true; }
		g_optCfgOverride = true;
		CfgOvMenuApply(false);
		break;
	case CfgOverrideMenuAction::ToggleRestore:
		g_optCfgOverrideRestore = !g_optCfgOverrideRestore;
		break;
	default:
		return false;
	}
	SaveSettings();
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	return true;
}
""",
    )

    last_meta = slice_between(text, "struct LastMusicMenuItem", "struct SafeMusicMenuItem")
    last_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageLastMusic) {",
        "} else if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList) {",
    )
    last_key = key_block(text, "if (g_menuPage == kMenuPageLastMusic) {", "if (g_menuPage == kMenuPageGunFeel)")
    write_hub(
        CORE / "skeeto_last_music_menu.h",
        CORE / "skeeto_last_music_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_last_music.h"
{last_meta}

bool LastMusicMenuKey(int digit);
bool LastMusicMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col, class AdjustColor>
void LastMusicMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col, COLORREF cAdjust) {{
	if (g_menuPage != kMenuPageLastMusic) return;
{paint_buf}{last_paint}
}}
""",
        f"""#include "skeeto_last_music_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool LastMusicMenuAdjust(int direction) {{
	if (g_menuPage != kMenuPageLastMusic) return false;
	LastMusicAdjustSelected(direction);
	return true;
}}

bool LastMusicMenuKey(int digit) {{
	if (g_menuPage != kMenuPageLastMusic) return false;
{last_key}
	return true;
}}
""",
    )

    safe_track = slice_between(text, "static int SafeMusicTrackIndexAt", "#include \"skeeto_nativeui_menu.h\"")
    safe_track = safe_track.replace("static int SafeMusicTrackIndexAt", "inline int SafeMusicTrackIndexAt", 1)
    safe_meta = safe_track + slice_between(text, "struct SafeMusicMenuItem", "enum class SiWarningMenuAction")
    safe_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList) {",
        "} else if (g_menuPage == kMenuPageClientConvenience) {",
    )
    safe_key = key_block(
        text,
        "if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList) {",
        "if (g_menuPage == kMenuPageClientConvenience)",
    )
    write_hub(
        CORE / "skeeto_safe_music_menu.h",
        CORE / "skeeto_safe_music_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_safe_music.h"
{safe_meta}

bool SafeMusicMenuKey(int digit);
bool SafeMusicMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col, class AdjustColor>
void SafeMusicMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col, COLORREF cAdjust) {{
	if (g_menuPage != kMenuPageSafeMusic && g_menuPage != kMenuPageSafeMusicList) return;
{paint_buf}{safe_paint}
}}
""",
        f"""#include "skeeto_safe_music_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool SafeMusicMenuAdjust(int direction) {{
	if (g_menuPage != kMenuPageSafeMusic) return false;
	SafeMusicAdjustVolume(direction * SafeMusicOptions().volumeStep);
	return true;
}}

bool SafeMusicMenuKey(int digit) {{
	if (g_menuPage != kMenuPageSafeMusic && g_menuPage != kMenuPageSafeMusicList) return false;
{safe_key}
	return true;
}}
""",
    )

    conv_meta = slice_between(text, "enum class ClientConvenienceMenuAction", "enum class OverlayHudEditAction")
    conv_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageClientConvenience) {",
        "} else if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage)) {",
    )
    conv_key = key_block(
        text,
        "if (g_menuPage == kMenuPageClientConvenience) {",
        "if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage))",
    ).replace("CfgOvScanPresets", "CfgOvMenuScanPresets").replace("CfgOvLoadCurrent", "CfgOvMenuLoadCurrent")
    write_hub(
        CORE / "skeeto_client_convenience_menu.h",
        CORE / "skeeto_client_convenience_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_cfg_override_externs.h"
{conv_meta}

bool ClientConvenienceMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col, class HintColor>
void ClientConvenienceMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, OnOff onoff, Col col, HintColor cHintRgb) {{
	if (g_menuPage != kMenuPageClientConvenience) return;
{paint_buf}{conv_paint}
}}
""",
        f"""#include "skeeto_client_convenience_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_hub_menu_externs.h"

bool ClientConvenienceMenuKey(int digit) {{
	if (g_menuPage != kMenuPageClientConvenience) return false;
{conv_key}
	return true;
}}
""",
    )

    overlay_meta = slice_between(text, "enum class OverlayHudEditAction", "enum class LocalListenMenuAction")
    overlay_meta = overlay_meta.replace("static ", "inline ", 99)
    overlay_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage)) {",
        "} else if (g_menuPage == kMenuPageSoundVolume) {",
    )
    overlay_key = key_block(
        text,
        "if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage)) {",
        "if (g_menuPage == kMenuPageSilentSi)",
    )
    write_hub(
        CORE / "skeeto_overlay_hud_menu.h",
        CORE / "skeeto_overlay_hud_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_overlay_hud_settings.h"
#include "skeeto_overlay_render.h"
{overlay_meta}

bool OverlayHudHubMenuKey(int digit);
bool OverlayHudHubMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col, class AdjustColor>
void OverlayHudHubMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col, COLORREF cAdjust) {{
	if (g_menuPage != kMenuPageOverlayHud && !OverlayHudEditPage(g_menuPage)) return;
{paint_buf}{overlay_paint}
}}
""",
        f"""#include "skeeto_overlay_hud_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool OverlayHudHubMenuAdjust(int direction) {{
	const auto* page = OverlayHudRootMenuItemForPage(g_menuPage);
	if (!page) return false;
	auto& placement = page->placement;
	const auto& range = placement.range;
	placement.size = ClampAdd(placement.size, direction * range.step, range.minimum, range.maximum);
	SaveSettings();
	return true;
}}

bool OverlayHudHubMenuKey(int digit) {{
	if (g_menuPage != kMenuPageOverlayHud && !OverlayHudEditPage(g_menuPage)) return false;
{overlay_key}
	return true;
}}
""",
    )

    print("wave9_gen_sources: wrote menu TU headers/cpp")


if __name__ == "__main__":
    main()