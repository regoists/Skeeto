"""Phase E wave 13: append extracted menu paints/keys into domain TUs."""
from __future__ import annotations

import subprocess
import textwrap
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
CORE = ROOT / "src/skeeto/core"


def slice_between(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[a:b]


def sibling_if_body(text: str, branch: str, next_branch: str) -> str:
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
    return textwrap.dedent(adj[a:b])


def append_if_missing(path: Path, marker: str, chunk: str) -> None:
    text = path.read_text(encoding="utf-8")
    if marker in text:
        return
    path.write_text(text.rstrip() + "\n" + chunk + "\n", encoding="utf-8")


def world_hud_key_from_git() -> str:
    text = subprocess.check_output(
        ["git", "show", "a1d70cdb:src/skeeto/core/skeeto_client_runtime.cpp"],
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    impl_a = text.index("static void MenuProcessKeyImpl(int digit)")
    impl_b = text.index("static void MenuProcessKey(int digit)", impl_a)
    impl = text[impl_a:impl_b]
    k = impl.index("if (g_menuPage == kMenuPageWorldHud)")
    end = impl.index("if (g_menuPage == kMenuPageStaggerHud)", k)
    inner = impl[k:end].split("{", 1)[1].rsplit("}", 1)[0]
    return textwrap.dedent(inner)


def paint_tpl(fn: str, guard: str, body: str) -> str:
    return f"""
template <class Line, class Rule, class Footer, class OnOff, class Col>
void {fn}(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
	if (!({guard})) return;
	wchar_t buf[192]{{}};
{body}}}
"""


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")

    # ---- interact_scan / clientux scan pages ----
    scan_h = CORE / "skeeto_interact_scan_menu.h"
    if "enum class CampaignOutlineMenuAction" not in scan_h.read_text(encoding="utf-8"):
        campaign = slice_between(text, "enum class CampaignOutlineMenuAction", "enum class WorldHudMenuAction")
        campaign = campaign.replace("static ", "inline ", 99)
        scan_h.write_text(
            scan_h.read_text(encoding="utf-8").replace(
                '#include "skeeto_clientux_scan.h"',
                '#include "skeeto_clientux_scan.h"\n' + campaign,
                1,
            ),
            encoding="utf-8",
        )

    scan_paints = {
        "AlarmCarGlowMenuPaint": ("g_menuPage == kMenuPageAlarmCarGlow", "\t\tif (g_menuPage == kMenuPageAlarmCarGlow) {", "\t\t} else if (g_menuPage == kMenuPageFreeCam) {"),
        "ViewRollSetupMenuPaint": ("g_menuPage == kMenuPageViewRollSetup", "\t\tif (g_menuPage == kMenuPageViewRollSetup) {", "\t\tif (g_menuPage == kMenuPageInfectedHp) {"),
        "DissolveSetupMenuPaint": ("g_menuPage == kMenuPageDissolveSetup", "\t\tif (g_menuPage == kMenuPageDissolveSetup) {", "\t\tif (g_menuPage == kMenuPageCampaignOutline) {"),
        "CampaignOutlineMenuPaint": ("g_menuPage == kMenuPageCampaignOutline", "\t\tif (g_menuPage == kMenuPageCampaignOutline) {", "\t\tif (g_menuPage == kMenuPageWModelScale) {"),
        "AcidOutlineSetupMenuPaint": ("g_menuPage == kMenuPageAcidOutlineSetup", "\t\t} else if (g_menuPage == kMenuPageAcidOutlineSetup) {", "\t\t};"),
        "ShotgunReloadMenuPaint": ("g_menuPage == kMenuPageShotgunReload", "\t\tif (g_menuPage == kMenuPageShotgunReload) {", "\t\tif (g_menuPage == kMenuPageXhairThirdPerson) {"),
    }
    bundle_calls = ""
    for fn, (guard, lo, hi) in scan_paints.items():
        append_if_missing(scan_h, f"void {fn}(", paint_tpl(fn, guard, sibling_if_body(text, lo, hi)))
        bundle_calls += f"\t{fn}(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"

    append_if_missing(
        scan_h,
        "ClientUxScanMenuPaintBundle",
        f"""
template <class Line, class Rule, class Footer, class OnOff, class Col>
void ClientUxScanMenuPaintBundle(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
{bundle_calls}}}

bool ClientUxScanMenuKey(int digit);
bool ClientUxScanMenuAdjust(int direction);
""",
    )

  # combat visual: FreeCam
    cv_h = CORE / "skeeto_combat_visual_menu.h"
    append_if_missing(
        cv_h,
        "FreeCamMenuPaint",
        paint_tpl(
            "FreeCamMenuPaint",
            "g_menuPage == kMenuPageFreeCam",
            sibling_if_body(text, "\t\t} else if (g_menuPage == kMenuPageFreeCam) {", "\t\t} else if (g_menuPage == kMenuPageFpb || g_menuPage == kMenuPageFpbDynamic"),
        )
        + "\nbool FreeCamMenuKey(int digit);\nbool FreeCamMenuAdjust(int direction);\n",
    )

    # world HUD hub + subpages -> client_feature_menu
    feat_h = CORE / "skeeto_client_feature_menu.h"
    if "enum class WorldHudMenuAction" not in feat_h.read_text(encoding="utf-8"):
        world_meta = slice_between(text, "enum class WorldHudMenuAction", "static constexpr int ThrowLandParentSubpage()")
        world_meta = world_meta.replace("static ", "inline ", 99).replace(
            "static const WorldHudMenuItem* WorldHudMenuItemAt",
            "inline const WorldHudMenuItem* WorldHudMenuItemAt",
            1,
        ).replace("static bool WorldHudMenuItemEnabled", "inline bool WorldHudMenuItemEnabled", 1)
        world_tail = slice_between(text, "static constexpr int ThrowLandParentSubpage()", "static const wchar_t* ThrowLandStyleName()")
        world_tail = world_tail.replace("static constexpr", "inline constexpr").replace("static_assert", "inline static_assert")
        feat_h.write_text(
            feat_h.read_text(encoding="utf-8").replace(
                "enum class StaggerHudMenuAction",
                world_meta + world_tail + "enum class StaggerHudMenuAction",
                1,
            ),
            encoding="utf-8",
        )

    world_paints = {
        "WorldHudHubMenuPaint": ("g_menuPage == kMenuPageWorldHud", "\t\tif (g_menuPage == kMenuPageWorldHud) {", "\t\tif (g_menuPage == kMenuPageSurvivorGlow) {"),
        "InfectedHpMenuPaint": ("g_menuPage == kMenuPageInfectedHp", "\t\tif (g_menuPage == kMenuPageInfectedHp) {", "\t\tif (g_menuPage == kMenuPageStaggerHud) {"),
        "StaggerHudMenuPaint": ("g_menuPage == kMenuPageStaggerHud", "\t\tif (g_menuPage == kMenuPageStaggerHud) {", "\t\tif (g_menuPage == kMenuPageWorldTankPredict) {"),
        "WorldTankPredictMenuPaint": ("g_menuPage == kMenuPageWorldTankPredict", "\t\tif (g_menuPage == kMenuPageWorldTankPredict) {", "\t\tif (g_menuPage == kMenuPageWorldHud) {"),
    }
    world_bundle = ""
    for fn, (guard, lo, hi) in world_paints.items():
        append_if_missing(feat_h, f"void {fn}(", paint_tpl(fn, guard, sibling_if_body(text, lo, hi)))
        world_bundle += f"\t{fn}(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
    append_if_missing(
        feat_h,
        "WorldHudPagesMenuPaintBundle",
        f"""
template <class Line, class Rule, class Footer, class OnOff, class Col>
void WorldHudPagesMenuPaintBundle(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {{
{world_bundle}}}
bool WorldHudPagesMenuKey(int digit);
""",
    )

    # navigation route progress
    nav_h = CORE / "skeeto_navigation_menu.h"
    append_if_missing(
        nav_h,
        "RouteProgressHudMenuPaint",
        paint_tpl(
            "RouteProgressHudMenuPaint",
            "g_menuPage == kMenuPageRouteProgressHud",
            sibling_if_body(text, "\t\tif (g_menuPage == kMenuPageRouteProgressHud) {", "\t\tif (g_menuPage == kMenuPageKillStreakHud) {"),
        )
        + "\nbool RouteProgressHudMenuKey(int digit);\n",
    )

    # stock hud kill streak
    stock_h = CORE / "skeeto_stock_hud_menu.h"
    append_if_missing(
        stock_h,
        "KillStreakHudMenuPaint",
        paint_tpl(
            "KillStreakHudMenuPaint",
            "g_menuPage == kMenuPageKillStreakHud",
            sibling_if_body(text, "\t\tif (g_menuPage == kMenuPageKillStreakHud) {", "\t\tif (g_menuPage == kMenuPageNetGraphHud) {"),
        )
        + "\nbool KillStreakHudMenuKey(int digit);\nbool KillStreakHudMenuAdjust(int dir);\n",
    )

    # ---- cpp keys/adjust ----
    scan_keys = (
        key_block(text, "if (g_menuPage == kMenuPageAlarmCarGlow)", "if (g_menuPage == kMenuPageInfectedHp)")
        + key_block(text, "if (g_menuPage == kMenuPageViewRollSetup)", "if (g_menuPage == kMenuPageCampaignOutline)")
        + key_block(text, "if (g_menuPage == kMenuPageCampaignOutline)", "if (g_menuPage == kMenuPageAcidOutlineSetup)")
        + key_block(text, "if (g_menuPage == kMenuPageAcidOutlineSetup)", "if (g_menuPage == kMenuPageDissolveSetup)")
        + key_block(text, "if (g_menuPage == kMenuPageDissolveSetup)", "if (g_menuPage == kMenuPageShotgunReload)")
        + key_block(text, "if (g_menuPage == kMenuPageShotgunReload)", "if (g_menuPage == kMenuPageRouteProgressHud)")
    )
    scan_adj = adjust_block(text, "\tif (g_menuPage == kMenuPageViewRollSetup)", "\tif (LocalListenHubMenuAdjust(dir)) return;")
    scan_adj = scan_adj.replace("MenuAdjustViewRoll", "MenuAdjustViewRoll")  # keep name from listen_local settings
    append_if_missing(
        CORE / "skeeto_interact_scan_menu.cpp",
        "ClientUxScanMenuKey",
        f"""
bool ClientUxScanMenuAdjust(int direction) {{
{scan_adj}\treturn false;
}}

bool ClientUxScanMenuKey(int digit) {{
{scan_keys}\treturn false;
}}
""",
    )

    append_if_missing(
        CORE / "skeeto_combat_visual_menu.cpp",
        "FreeCamMenuKey",
        f"""
bool FreeCamMenuAdjust(int direction) {{
\tif (g_menuPage != kMenuPageFreeCam) return false;
\tg_freeCamSpeed = skeeto_freecam::ClampSpeed(g_freeCamSpeed + direction * 50);
\tSaveSettings();
\treturn true;
}}

bool FreeCamMenuKey(int digit) {{
{key_block(text, "if (g_menuPage == kMenuPageFreeCam)", "if (g_menuPage == kMenuPageAlarmCarGlow)")}\treturn false;
}}
""",
    )

    world_key = world_hud_key_from_git()
    sub_keys = (
        key_block(text, "if (g_menuPage == kMenuPageInfectedHp)", "if (g_menuPage == kMenuPageViewRollSetup)")
    )
    append_if_missing(
        CORE / "skeeto_client_feature_menu.cpp",
        "WorldHudPagesMenuKey",
        f"""
bool WorldHudPagesMenuKey(int digit) {{
\tif (g_menuPage == kMenuPageWorldHud) {{
{textwrap.indent(world_key, '\t\t')}\t\treturn true;
\t}}
{sub_keys}\treturn false;
}}
""",
    )

    append_if_missing(
        CORE / "skeeto_navigation_menu.cpp",
        "RouteProgressHudMenuKey",
        "\nbool RouteProgressHudMenuKey(int digit) {\n"
        + key_block(text, "if (g_menuPage == kMenuPageRouteProgressHud)", "if (g_menuPage == kMenuPageKillStreakHud)")
        + "\treturn false;\n}\n",
    )

    ks_adj = adjust_block(text, "\tif (g_menuPage == kMenuPageKillStreakHud)", "\t\t\n\tif (SiWarningHudMenuAdjust(dir)) return;")
    append_if_missing(
        CORE / "skeeto_stock_hud_menu.cpp",
        "KillStreakHudMenuKey",
        f"""
bool KillStreakHudMenuAdjust(int dir) {{
{ks_adj.replace('\tif (g_menuPage == kMenuPageKillStreakHud) {', '\tif (g_menuPage != kMenuPageKillStreakHud) return false;', 1)}\treturn true;
}}

bool KillStreakHudMenuKey(int digit) {{
{key_block(text, "if (g_menuPage == kMenuPageKillStreakHud)", '\n}\nstatic void MenuProcessKey(int digit)').replace('if (g_menuPage == kMenuPageKillStreakHud) {', 'if (g_menuPage != kMenuPageKillStreakHud) return false;', 1)}\treturn false;
}}
""",
    )

    print("wave13_gen_sources: done")


if __name__ == "__main__":
    main()