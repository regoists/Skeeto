"""Phase E wave 13: patch client_runtime to forward extracted menu pages."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"


def remove_between(text: str, start: str, end: str) -> str:
    if start not in text:
        return text
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[:a] + text[b:]


def replace_if_body(text: str, branch: str, next_branch: str, call_line: str) -> str:
    if branch not in text:
        return text
    a = text.index(branch)
    b = text.index(next_branch, a + len(branch))
    return text[:a] + branch + "\n" + call_line + text[b:]


def scoped_remove_key_block(impl: str, start: str, end: str) -> str:
    if start not in impl:
        return impl
    a = impl.index(start)
    try:
        b = impl.index(end, a)
    except ValueError:
        return impl
    return impl[:a] + impl[b:]


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    orig = text

    text = remove_between(text, "enum class CampaignOutlineMenuAction", "static const wchar_t* ThrowLandStyleName()")

    paint_a = text.index("static void MenuPaintEngine() {")
    paint_b = text.index("static void MenuProcessKeyImpl(int digit) {", paint_a)
    paint = text[paint_a:paint_b]

    replacements = [
        ("\t\tif (g_menuPage == kMenuPageAlarmCarGlow) {", "\t\tClientUxScanMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n", "\t\t} else if (g_menuPage == kMenuPageFreeCam) {"),
        ("\t\t} else if (g_menuPage == kMenuPageFreeCam) {", "\t\tFreeCamMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n", "\t\t} else if (g_menuPage == kMenuPageFpb || g_menuPage == kMenuPageFpbDynamic"),
        ("\t\tif (g_menuPage == kMenuPageViewRollSetup) {", "", "\t\tif (g_menuPage == kMenuPageInfectedHp) {"),
        ("\t\tif (g_menuPage == kMenuPageInfectedHp) {", "", "\t\tif (g_menuPage == kMenuPageStaggerHud) {"),
        ("\t\tif (g_menuPage == kMenuPageStaggerHud) {", "", "\t\tif (g_menuPage == kMenuPageWorldTankPredict) {"),
        ("\t\tif (g_menuPage == kMenuPageWorldTankPredict) {", "", "\t\tif (g_menuPage == kMenuPageWorldHud) {"),
        ("\t\tif (g_menuPage == kMenuPageWorldHud) {", "\t\tWorldHudPagesMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n", "\t\tif (g_menuPage == kMenuPageSurvivorGlow) {"),
        ("\t\tif (g_menuPage == kMenuPageRouteProgressHud) {", "", "\t\tif (g_menuPage == kMenuPageKillStreakHud) {"),
        ("\t\tif (g_menuPage == kMenuPageKillStreakHud) {", "", "\t\tif (g_menuPage == kMenuPageNetGraphHud) {"),
        ("\t\tif (g_menuPage == kMenuPageShotgunReload) {", "", "\t\tif (g_menuPage == kMenuPageXhairThirdPerson) {"),
        ("\t\tif (g_menuPage == kMenuPageDissolveSetup) {", "", "\t\tif (g_menuPage == kMenuPageCampaignOutline) {"),
        ("\t\tif (g_menuPage == kMenuPageCampaignOutline) {", "", "\t\tif (g_menuPage == kMenuPageWModelScale) {"),
        ("\t\t} else if (g_menuPage == kMenuPageAcidOutlineSetup) {", "", "\t\t};"),
    ]
    for branch, forward, nxt in replacements:
        paint = replace_if_body(paint, branch, nxt, forward)

    # Remove entire alarm car inline block replaced by bundle (bundle includes all clientux paints)
    if "ClientUxScanMenuPaintBundle" in paint and "kMenuPageAlarmCarGlow" in paint:
        paint = replace_if_body(
            paint,
            "\t\tif (g_menuPage == kMenuPageAlarmCarGlow) {",
            "\t\t} else if (g_menuPage == kMenuPageFreeCam) {",
            "\t\tClientUxScanMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n",
        )

    text = text[:paint_a] + paint + text[paint_b:]

    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]
    inject = (
        "\tif (ClientUxScanMenuKey(digit)) return;\n"
        "\tif (FreeCamMenuKey(digit)) return;\n"
        "\tif (WorldHudPagesMenuKey(digit)) return;\n"
        "\tif (RouteProgressHudMenuKey(digit)) return;\n"
        "\tif (KillStreakHudMenuKey(digit)) return;\n"
    )
    if "WorldHudPagesMenuKey(digit)" not in impl:
        impl = impl.replace("\tif (StockHudMenuKey(digit)) return;\n", "\tif (StockHudMenuKey(digit)) return;\n" + inject, 1)

    keys_remove = [
        ("if (g_menuPage == kMenuPageFreeCam)", "if (g_menuPage == kMenuPageAlarmCarGlow)"),
        ("if (g_menuPage == kMenuPageAlarmCarGlow)", "if (g_menuPage == kMenuPageInfectedHp)"),
        ("if (g_menuPage == kMenuPageInfectedHp)", "if (g_menuPage == kMenuPageStaggerHud)"),
        ("if (g_menuPage == kMenuPageStaggerHud)", "if (g_menuPage == kMenuPageWorldTankPredict)"),
        ("if (g_menuPage == kMenuPageWorldTankPredict)", "if (g_menuPage == kMenuPageViewRollSetup)"),
        ("if (g_menuPage == kMenuPageViewRollSetup)", "if (g_menuPage == kMenuPageCampaignOutline)"),
        ("if (g_menuPage == kMenuPageCampaignOutline)", "if (g_menuPage == kMenuPageAcidOutlineSetup)"),
        ("if (g_menuPage == kMenuPageAcidOutlineSetup)", "if (g_menuPage == kMenuPageDissolveSetup)"),
        ("if (g_menuPage == kMenuPageDissolveSetup)", "if (g_menuPage == kMenuPageShotgunReload)"),
        ("if (g_menuPage == kMenuPageShotgunReload)", "if (g_menuPage == kMenuPageRouteProgressHud)"),
        ("if (g_menuPage == kMenuPageRouteProgressHud)", "if (g_menuPage == kMenuPageKillStreakHud)"),
        ("if (g_menuPage == kMenuPageKillStreakHud)", "}\nstatic void MenuProcessKey(int digit)"),
    ]
    for start, end in keys_remove:
        impl = scoped_remove_key_block(impl, start, end)
    text = text[:impl_a] + impl + text[impl_b:]

    adj_a = text.index("static void MenuAdjustCurrentPage(int dir) {")
    adj_b = text.index("static void MenuOnVk(DWORD vk) {", adj_a)
    adj = text[adj_a:adj_b]
    for old, new in [
        ("\tif (g_menuPage == kMenuPageViewRollSetup) { MenuAdjustViewRoll(dir); return; }\n", "\tif (ClientUxScanMenuAdjust(dir)) return;\n"),
        ("\tif (g_menuPage == kMenuPageAcidOutlineSetup) { MenuCycleAcidOutlineRadius(dir); return; }\n", ""),
        ("\tif (g_menuPage == kMenuPageAlarmCarGlow) {\n", ""),
        ("\tif (g_menuPage == kMenuPageFreeCam) {\n", "\tif (FreeCamMenuAdjust(dir)) return;\n"),
        ("\tif (g_menuPage == kMenuPageDissolveSetup) { MenuAdjustDissolveMs(dir * kDissMsStep); return; }\n", ""),
    ]:
        if old in adj:
            adj = adj.replace(old, new, 1)
    # drop orphaned alarm car glow adjust block lines
    if "MenuCycleAlarmCarGlowRange(dir);" in adj and "kMenuPageAlarmCarGlow" in adj:
        lo = adj.index("\tif (g_menuPage == kMenuPageAlarmCarGlow)")
        hi = adj.index("\treturn;", lo) + len("\treturn;\n")
        adj = adj[:lo] + adj[hi:]
    if "g_freeCamSpeed = skeeto_freecam::ClampSpeed" in adj:
        lo = adj.index("\tif (FreeCamMenuAdjust(dir)) return;\n") + len("\tif (FreeCamMenuAdjust(dir)) return;\n")
        # remove duplicate freecam body if present
        if adj[lo:].startswith("\t\tg_freeCamSpeed"):
            hi = adj.index("\treturn;", lo) + len("\treturn;\n")
            adj = adj[:lo] + adj[hi:]
    if "g_menuPage == kMenuPageKillStreakHud" in adj:
        lo = adj.index("\tif (g_menuPage == kMenuPageKillStreakHud)")
        hi = adj.index("\treturn;", lo) + len("\treturn;\n")
        adj = adj[:lo] + "\tif (KillStreakHudMenuAdjust(dir)) return;\n" + adj[hi:]
    text = text[:adj_a] + adj + text[adj_b:]

    includes_anchor = '#include "skeeto_combat_visual_menu.h"'
    extra = '\n#include "skeeto_navigation_menu.h"'
    if extra.strip() not in text and "RouteProgressHudMenuKey" in inject:
        text = text.replace(includes_anchor, includes_anchor + extra, 1)

    if text == orig:
        print("wave13_extract: no changes")
        return
    RUNTIME.write_text(text, encoding="utf-8")
    print("wave13_extract: patched runtime")


if __name__ == "__main__":
    main()