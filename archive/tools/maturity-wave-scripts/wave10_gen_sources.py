"""Phase E wave 10: generate remaining hub menu TUs from skeeto_client_runtime.cpp."""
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


def adjust_block(text: str, start: str, end: str) -> str:
    adj_a = text.index("static void MenuAdjustCurrentPage(int dir) {")
    adj_b = text.index("static void MenuOnVk(DWORD vk) {", adj_a)
    adj = text[adj_a:adj_b]
    a = adj.index(start)
    b = adj.index(end, a)
    chunk = adj[a:b]
    return textwrap.dedent(chunk)


def write_hub(header_path: Path, cpp_path: Path, header: str, cpp: str) -> None:
    header_path.write_text(header, encoding="utf-8")
    cpp_path.write_text(cpp, encoding="utf-8")


def multi_paint(text: str, branches: list[tuple[str, str]]) -> str:
    parts: list[str] = []
    for i, (branch, nxt) in enumerate(branches):
        body = branch_body(text, branch, nxt)
        if i == 0:
            parts.append(f"\tif (g_menuPage == kMenuPageLocalListen) {{\n{body}\n\t}}")
        else:
            page = branch.split("kMenuPage")[1].split()[0].rstrip(")")
            parts.append(f"\telse if (g_menuPage == kMenuPage{page}) {{\n{body}\n\t}}")
    return "\n".join(parts)


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    paint_buf = "\twchar_t buf[192]{};\n"

    # --- local listen hub ---
    local_meta = (
        slice_between(text, "enum class LocalCharacterHubMenuAction", "enum class SilentSiMenuAction")
        + slice_between(text, "enum class LocalDebugMenuAction", "enum class SurvivorGlowMenuAction")
        + slice_between(text, "enum class LocalListenMenuAction", "enum class SiWarningMenuAction")
    )
    local_meta = local_meta.replace("static ", "inline ", 99)
    local_branches = [
        ("} else if (g_menuPage == kMenuPageLocalListen) {", "} else if (g_menuPage == kMenuPageLocalBug) {"),
        ("} else if (g_menuPage == kMenuPageLocalBug) {", "} else if (g_menuPage == kMenuPageLocalDirector) {"),
        ("} else if (g_menuPage == kMenuPageLocalDirector) {", "} else if (g_menuPage == kMenuPageLocalDebugCvars) {"),
        ("} else if (g_menuPage == kMenuPageLocalDebugCvars) {", "} else if (g_menuPage == kMenuPageLocalCharacterHub) {"),
        ("} else if (g_menuPage == kMenuPageLocalCharacterHub) {", "} else if (g_menuPage == kMenuPageLocalCharacterPick) {"),
        ("} else if (g_menuPage == kMenuPageLocalCharacterPick) {", "} else if (g_menuPage == kMenuPageCrosshairHub) {"),
    ]
    local_paint = multi_paint(text, local_branches)
    local_key = (
        key_block(text, "if (g_menuPage == kMenuPageLocalDebugCvars)", "if (g_menuPage == kMenuPageLocalListen)")
        + key_block(
            text,
            "if (g_menuPage == kMenuPageLocalListen)",
            "if (g_menuPage == kMenuPageLocalBug)",
        )
        + key_block(text, "if (g_menuPage == kMenuPageLocalBug)", "if (g_menuPage == kMenuPageLocalDirector)")
        + key_block(
            text,
            "if (g_menuPage == kMenuPageLocalDirector)",
            "if (g_menuPage == kMenuPageLocalCharacterHub)",
        )
        + key_block(
            text,
            "if (g_menuPage == kMenuPageLocalCharacterHub)",
            "if (g_menuPage == kMenuPageLocalCharacterPick)",
        )
        + key_block(text, "if (g_menuPage == kMenuPageLocalCharacterPick)", "if (g_menuPage == kMenuPageLegacyRedirect)")
    )
    local_key = local_key.replace("LocalPlaySetCharChangeEnabled", "LocalListenMenuSetCharChange")
    local_key = local_key.replace("LocalBugTeleport()", "LocalListenMenuTeleportBug()")
    local_key = local_key.replace(
        """if (digit >= 1 && digit <= 8) {
\t\t\tconst LocalPlayCharPick& c = kLocalPlayChars[digit - 1];
\t\t\tLocalPlayChangeSurvivor(c.prop, c.model, c.name);
\t\t\tEngClientCmd("play buttons/button14");
\t\t}""",
        "\t\tLocalListenMenuPickCharacter(digit);",
    )
    local_director_adj = adjust_block(
        text,
        "\tif (g_menuPage == kMenuPageLocalDirector)",
        "\tif (g_menuPage == kMenuPageKillStreakHud)",
    )
    local_foot_adj = adjust_block(
        text,
        "\tif (g_menuPage == kMenuPageLocalDebugCvars && g_menuSub == 0)",
        "\tMenuAdjustSfxVol(dir * kSfxVolStep);",
    ).replace("MenuAdjustLocalDebugFootsteps", "LocalListenMenuAdjustFootsteps")
    write_hub(
        CORE / "skeeto_local_listen_menu.h",
        CORE / "skeeto_local_listen_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_listen_local_settings.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_clientux_settings.h"
#include "skeeto_local_listen_menu_externs.h"
#include "skeeto_hub_menu_externs.h"
{local_meta}

bool LocalListenHubMenuKey(int digit);
bool LocalListenHubMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col, class PageNav>
void LocalListenHubMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageLocalListen && g_menuPage != kMenuPageLocalBug
		&& g_menuPage != kMenuPageLocalDirector && g_menuPage != kMenuPageLocalDebugCvars
		&& g_menuPage != kMenuPageLocalCharacterHub && g_menuPage != kMenuPageLocalCharacterPick)
		return;
{paint_buf}{local_paint}
}}
""",
        f"""#include "skeeto_local_listen_menu.h"
#include "skeeto_listen_local.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

static void LocalListenMenuAdjustFootsteps(int delta);
{local_foot_adj}

bool LocalListenHubMenuAdjust(int direction) {{
{local_director_adj}
\tif (g_menuPage == kMenuPageLocalDebugCvars && g_menuSub == 0) {{
\t\tLocalListenMenuAdjustFootsteps(direction);
\t\treturn true;
\t}}
\treturn false;
}}

bool LocalListenHubMenuKey(int digit) {{
	if (g_menuPage == kMenuPageLocalListen || g_menuPage == kMenuPageLocalBug
		|| g_menuPage == kMenuPageLocalDirector || g_menuPage == kMenuPageLocalDebugCvars
		|| g_menuPage == kMenuPageLocalCharacterHub || g_menuPage == kMenuPageLocalCharacterPick) {{
{local_key}
	}}
	return false;
}}
""",
    )

    # --- crash guard hub (tables live in client_convenience_menu.h) ---
    cg_branches = [
        ("} else if (g_menuPage == kMenuPageCrashGuard) {", "} else if (g_menuPage == kMenuPageClearDecals) {"),
        ("} else if (g_menuPage == kMenuPageClearDecals) {", "} else if (g_menuPage == kMenuPageCacheOffload) {"),
        ("} else if (g_menuPage == kMenuPageCacheOffload) {", "} else if (g_menuPage == kMenuPageGameUi) {"),
    ]
    cg_paint = multi_paint(text, [(b, n) for b, n in cg_branches]).replace(
        "g_menuPage == kMenuPageLocalListen", "false"
    )
    cg_paint = cg_paint.replace(
        "\tif (g_menuPage == kMenuPageLocalListen)",
        "\tif (g_menuPage == kMenuPageCrashGuard)",
        1,
    )
    cg_paint = "\tif (g_menuPage == kMenuPageCrashGuard) {\n" + branch_body(
        text, cg_branches[0][0], cg_branches[0][1]
    ) + "\n\t} else if (g_menuPage == kMenuPageClearDecals) {\n" + branch_body(
        text, cg_branches[1][0], cg_branches[1][1]
    ) + "\n\t} else if (g_menuPage == kMenuPageCacheOffload) {\n" + branch_body(
        text, cg_branches[2][0], cg_branches[2][1]
    ) + "\n\t}"
    cg_paint = cg_paint.replace("CrashGuardFormatState", "CrashGuardMenuFormatState")
    cg_key = (
        key_block(text, "if (g_menuPage == kMenuPageCrashGuard)", "if (g_menuPage == kMenuPageClearDecals)")
        + key_block(text, "if (g_menuPage == kMenuPageClearDecals)", "if (g_menuPage == kMenuPageWModelScale)")
        + key_block(text, "if (g_menuPage == kMenuPageCacheOffload)", "if (g_menuPage == kMenuPageGunFeel)")
    )
    write_hub(
        CORE / "skeeto_crash_guard_menu.h",
        CORE / "skeeto_crash_guard_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_client_convenience_menu.h"
#include "skeeto_crash_guard_menu_externs.h"
#include "skeeto_cache_offload.h"
#include "skeeto_hub_menu_externs.h"
#include <atomic>

extern std::atomic_bool g_cacheOffloadReportRequested;
extern bool g_cacheHudDirty;
extern bool g_settingsDirty;
extern unsigned int g_settingsSaveAt;

bool CrashGuardHubMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void CrashGuardHubMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageCrashGuard && g_menuPage != kMenuPageClearDecals && g_menuPage != kMenuPageCacheOffload)
		return;
{paint_buf}{cg_paint}
}}
""",
        f"""#include "skeeto_crash_guard_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_cache_offload.h"
#include "skeeto_clientux_settings.h"

bool CrashGuardHubMenuKey(int digit) {{
	if (g_menuPage == kMenuPageCrashGuard || g_menuPage == kMenuPageClearDecals || g_menuPage == kMenuPageCacheOffload) {{
{cg_key}
		return true;
	}}
	return false;
}}
""",
    )

    # --- interact scan ---
    is_meta = slice_between(text, "enum class InteractScanMenuAction", "enum class LocalCharacterHubMenuAction")
    is_paint = branch_body(
        text, "} else if (g_menuPage == kMenuPageInteractScan) {", "\t\tif (g_menuPage == kMenuPageSupplyScan)"
    )
    is_key = key_block(text, "if (g_menuPage == kMenuPageInteractScan)", "if (g_menuPage == kMenuPageSupplyScan)")
    is_adj = adjust_block(
        text,
        "\tif (g_menuPage == kMenuPageInteractScan)",
        "\tif (g_menuPage == kMenuPageSupplyScan)",
    )
    write_hub(
        CORE / "skeeto_interact_scan_menu.h",
        CORE / "skeeto_interact_scan_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_clientux_scan_externs.h"
{is_meta}

bool InteractScanMenuKey(int digit);
bool InteractScanMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void InteractScanMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageInteractScan) return;
{paint_buf}{is_paint}
}}
""",
        f"""#include "skeeto_interact_scan_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool InteractScanMenuAdjust(int direction) {{
{is_adj}
	return g_menuPage == kMenuPageInteractScan;
}}

bool InteractScanMenuKey(int digit) {{
	if (g_menuPage != kMenuPageInteractScan) return false;
{is_key}
	return true;
}}
""",
    )

    # --- force cvar + wmodel scale → extend convenience header via fragment file ---
    fc_paint = branch_body(text, "} else if (g_menuPage == kMenuPageForceCvar) {", "} else if (g_menuPage == kMenuPageDspLock)")
    wms_paint = branch_body(text, "\t\tif (g_menuPage == kMenuPageWModelScale) {", "\t\tif (g_menuPage == kMenuPageAcidOutlineSetup)")
    fc_key = key_block(text, "if (g_menuPage == kMenuPageForceCvar)", "if (g_menuPage == kMenuPageColorCorrection)")
    wms_key = key_block(text, "if (g_menuPage == kMenuPageWModelScale)", "if (g_menuPage == kMenuPageCacheOffload)")
    fc_adj = adjust_block(
        text,
        "\tif (g_menuPage == kMenuPageForceCvar && g_menuSub == 0)",
        "\tif (SoundVolumeMenuAdjust(dir)) return;",
    )
    wms_adj = adjust_block(
        text,
        "\tif (g_menuPage == kMenuPageWModelScale)",
        "\tif (g_menuPage == kMenuPageMenuStyle)",
    )
    conv_h = (CORE / "skeeto_client_convenience_menu.h").read_text(encoding="utf-8")
    if "ForceCvarMenuPaint" not in conv_h:
        conv_h = conv_h.rstrip() + f"""

bool ForceCvarMenuKey(int digit);
bool ForceCvarMenuAdjust(int direction);
bool WModelScaleMenuKey(int digit);
bool WModelScaleMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void ForceCvarMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageForceCvar) return;
{paint_buf}{fc_paint}
}}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void WModelScaleMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageWModelScale) return;
{paint_buf}{wms_paint}
}}
"""
        (CORE / "skeeto_client_convenience_menu.h").write_text(conv_h, encoding="utf-8")
    conv_cpp = (CORE / "skeeto_client_convenience_menu.cpp").read_text(encoding="utf-8")
    if "ForceCvarMenuKey" not in conv_cpp:
        conv_cpp = conv_cpp.rstrip() + f"""

bool ForceCvarMenuAdjust(int direction) {{
{fc_adj}
	return g_menuPage == kMenuPageForceCvar;
}}

bool ForceCvarMenuKey(int digit) {{
	if (g_menuPage != kMenuPageForceCvar) return false;
{fc_key}
	return true;
}}

bool WModelScaleMenuAdjust(int direction) {{
{wms_adj}
	return g_menuPage == kMenuPageWModelScale;
}}

bool WModelScaleMenuKey(int digit) {{
	if (g_menuPage != kMenuPageWModelScale) return false;
{wms_key}
	return true;
}}
"""
        (CORE / "skeeto_client_convenience_menu.cpp").write_text(conv_cpp, encoding="utf-8")

    # --- client feature hub: silent si, bot names, throw land, parry flash ---
    feat_meta = (
        slice_between(text, "enum class SilentSiMenuAction", "enum class BotNamesMenuAction")
        + slice_between(text, "enum class BotNamesMenuAction", "enum class TabBoardMenuAction")
        + slice_between(text, "enum class ThrowLandMenuAction", "enum class NecolaStartupMenuAction")
        + slice_between(text, "enum class ParryFlashMenuAction", "enum class ChapStatsMenuAction")
        + slice_between(text, "static bool* ParryFlashMenuValue", "int ElimHudMenuPageCount")
    )
    feat_meta = feat_meta.replace(
        "static const wchar_t* SilentSiSourceName()",
        "inline const wchar_t* SilentSiSourceName()",
        1,
    ).replace(
        "static const wchar_t* SilentSiSourceHint()",
        "inline const wchar_t* SilentSiSourceHint()",
        1,
    ).replace(
        "static const wchar_t* ThrowLandStyleName()",
        "inline const wchar_t* ThrowLandStyleName()",
        1,
    ).replace(
        "static const wchar_t* ThrowLandStyleHint()",
        "inline const wchar_t* ThrowLandStyleHint()",
        1,
    )
    feat_meta = feat_meta.replace("static ", "inline ", 99)
    feat_pairs = [
        ("} else if (g_menuPage == kMenuPageSilentSi) {", "} else if (g_menuPage == kMenuPageBotNames) {", "SilentSi"),
        ("} else if (g_menuPage == kMenuPageBotNames) {", "} else if (g_menuPage == kMenuPageForceCvar) {", "BotNames"),
        ("} else if (g_menuPage == kMenuPageParryFlash) {", "} else if (g_menuPage == kMenuPageSkeetoScript) {", "ParryFlash"),
        ("} else if (g_menuPage == kMenuPageThrowLand) {", "} else if (g_menuPage == kMenuPageLastMusic) {", "ThrowLand"),
    ]
    feat_paint = ""
    for i, (branch, nxt, page) in enumerate(feat_pairs):
        kw = "if" if i == 0 else "else if"
        feat_paint += f"\t{kw} (g_menuPage == kMenuPage{page}) {{\n" + branch_body(text, branch, nxt) + "\n\t}\n"
    feat_paint = feat_paint.replace("ParrySoundDisplayName()", "ParrySoundMenuDisplayName()")
    bot_edit_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageBotNameEdit) {",
        "} else if (g_menuPage == kMenuPageForceCvar) {",
    )
    feat_keys = (
        key_block(text, "if (g_menuPage == kMenuPageSilentSi)", "if (g_menuPage == kMenuPageBotNames)")
        + key_block(text, "if (g_menuPage == kMenuPageBotNames)", "if (g_menuPage == kMenuPageBotNameEdit)")
        + key_block(text, "if (g_menuPage == kMenuPageBotNameEdit)", "if (g_menuPage == kMenuPageForceCvar)")
        + key_block(text, "if (g_menuPage == kMenuPageParryFlash)", "if (g_menuPage == kMenuPageInteractScan)")
        + key_block(text, "if (g_menuPage == kMenuPageThrowLand)", "if (g_menuPage == kMenuPageWorldHud)")
    )
    write_hub(
        CORE / "skeeto_client_feature_menu.h",
        CORE / "skeeto_client_feature_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_client_visual_settings.h"
#include "skeeto_hub_menu_externs.h"
#include "skeeto_client_feature_menu_externs.h"
{feat_meta}

bool ClientFeatureHubMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void ClientFeatureHubMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cSection, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageSilentSi && g_menuPage != kMenuPageBotNames && g_menuPage != kMenuPageBotNameEdit
		&& g_menuPage != kMenuPageParryFlash && g_menuPage != kMenuPageThrowLand)
		return;
{paint_buf}{feat_paint}
	if (g_menuPage == kMenuPageBotNameEdit) {{
{bot_edit_paint}
	}}
}}
""",
        f"""#include "skeeto_client_feature_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_hub_menu_externs.h"

bool ClientFeatureHubMenuKey(int digit) {{
	if (g_menuPage == kMenuPageSilentSi || g_menuPage == kMenuPageBotNames || g_menuPage == kMenuPageBotNameEdit
		|| g_menuPage == kMenuPageParryFlash || g_menuPage == kMenuPageThrowLand) {{
{feat_keys}
		return true;
	}}
	return false;
}}
""",
    )

    # --- tab / chapter stats hub ---
    tab_meta = (
        slice_between(text, "enum class TabBoardMenuAction", "enum class WorldHudMenuAction")
        + slice_between(text, "enum class ChapStatsMenuAction", "int ElimHudMenuPageCount")
    )
    tab_meta = tab_meta.replace("static ", "inline ", 99)
    tab_paint = (
        "\tif (g_menuPage == kMenuPageTabBoard) {\n"
        + branch_body(text, "} else if (g_menuPage == kMenuPageTabBoard) {", "} else if (g_menuPage == kMenuPageChapStats) {")
        + "\n\t} else if (g_menuPage == kMenuPageChapStats) {\n"
        + branch_body(text, "} else if (g_menuPage == kMenuPageChapStats) {", "} else if (g_menuPage == kMenuPageChapStatsSize) {")
        + "\n\t} else if (g_menuPage == kMenuPageChapStatsSize) {\n"
        + branch_body(text, "} else if (g_menuPage == kMenuPageChapStatsSize) {", "} else if (g_menuPage == kMenuPageChapStatsDisplay) {")
        + "\n\t} else if (g_menuPage == kMenuPageChapStatsDisplay) {\n"
        + branch_body(text, "} else if (g_menuPage == kMenuPageChapStatsDisplay) {", "} else if (g_menuPage == kMenuPageChapStatsScoreHud) {")
        + "\n\t} else if (g_menuPage == kMenuPageChapStatsScoreHud) {\n"
        + branch_body(
            text,
            "} else if (g_menuPage == kMenuPageChapStatsScoreHud) {",
            "} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {",
        )
        + "\n\t} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {\n"
        + branch_body(
            text,
            "} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {",
            "\t};\n\tauto menuPaintPagesB = [&]() {",
        )
        + "\n\t}\n"
    )
    tab_key = (
        key_block(text, "if (g_menuPage == kMenuPageTabBoard)", "if (g_menuPage == kMenuPageChapStats)")
        + key_block(text, "if (g_menuPage == kMenuPageChapStats)", "if (g_menuPage == kMenuPageChapStatsSize || g_menuPage == kMenuPageChapStatsDisplay)")
        + key_block(
            text,
            "if (g_menuPage == kMenuPageChapStatsSize || g_menuPage == kMenuPageChapStatsDisplay)",
            "if (g_menuPage == kMenuPageChapStatsScoreHud)",
        )
        + key_block(text, "if (g_menuPage == kMenuPageChapStatsScoreHud)", "if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle)")
        + key_block(text, "if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle)", "if (g_menuPage == kMenuPageDissolveSetup)")
    )
    tab_adj = (
        adjust_block(text, "\tif (g_menuPage == kMenuPageTabBoard)", "\tif (g_menuPage == kMenuPageChapStatsSize)")
        + adjust_block(text, "\tif (g_menuPage == kMenuPageChapStatsSize)", "\tif (g_menuPage == kMenuPageChapStatsScoreHud)")
        + adjust_block(text, "\tif (g_menuPage == kMenuPageChapStatsScoreHud)", "\tif (g_menuPage == kMenuPageViewRollSetup)")
    )
    write_hub(
        CORE / "skeeto_tab_board_menu.h",
        CORE / "skeeto_tab_board_menu.cpp",
        f"""{COMMON_PREAMBLE}
#include "skeeto_tab_board.h"
#include "skeeto_chapstats_settings.h"
#include "skeeto_chapstats_lifecycle.h"
#include "skeeto_chapstats_event_state.h"
{tab_meta}

inline bool TabBoardHubMenuPage(int page) {{
	return page == kMenuPageTabBoard || page == kMenuPageTabBoardStyle
		|| page == kMenuPageChapStats || page == kMenuPageChapStatsStyle
		|| page == kMenuPageChapStatsSize || page == kMenuPageChapStatsDisplay
		|| page == kMenuPageChapStatsScoreHud;
}}

bool TabBoardHubMenuKey(int digit);
bool TabBoardHubMenuAdjust(int direction);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void TabBoardHubMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (!TabBoardHubMenuPage(g_menuPage)) return;
{paint_buf}{tab_paint}
}}
""",
        f"""#include "skeeto_tab_board_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool TabBoardHubMenuAdjust(int direction) {{
{tab_adj}
	return TabBoardHubMenuPage(g_menuPage);
}}

bool TabBoardHubMenuKey(int digit) {{
	if (!TabBoardHubMenuPage(g_menuPage)) return false;
{tab_key}
	return true;
}}
""",
    )

    # --- disclaimer → help_debug ---
    disc_paint = branch_body(
        text, "} else if (g_menuPage == kMenuPageDisclaimer) {", "} else if (g_menuPage == kMenuPageTpsAim) {"
    )
    disc_key = key_block(text, "if (g_menuPage == kMenuPageDisclaimer)", "if (g_menuPage == kMenuPageLocalDebugCvars)")
    help_h = (CORE / "skeeto_help_debug_menu.h").read_text(encoding="utf-8")
    if "DisclaimerMenuPaint" not in help_h:
        help_h = help_h.replace(
            "HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);\n\n}",
            f"""HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);

}}

template <class Line, class Rule, class Footer>
void DisclaimerMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted) {{
	if (g_menuPage != kMenuPageDisclaimer) return;
	wchar_t buf[192]{{}};
{disc_paint}
}}
""",
        )
        help_h = help_h.replace(
            "bool HelpDebugMenuKey(int digit);",
            "bool HelpDebugMenuKey(int digit);\nbool DisclaimerMenuKey(int digit);",
        )
        (CORE / "skeeto_help_debug_menu.h").write_text(help_h, encoding="utf-8")
    help_cpp = (CORE / "skeeto_help_debug_menu.cpp").read_text(encoding="utf-8")
    if "DisclaimerMenuKey" not in help_cpp:
        help_cpp = help_cpp.rstrip() + f"""

bool DisclaimerMenuKey(int digit) {{
	if (g_menuPage != kMenuPageDisclaimer) return false;
{disc_key}
	return true;
}}
"""
        (CORE / "skeeto_help_debug_menu.cpp").write_text(help_cpp, encoding="utf-8")

    print("wave10_gen_sources: wrote menu TU headers/cpp")


if __name__ == "__main__":
    main()