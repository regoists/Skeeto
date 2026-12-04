"""Apply wave 13 runtime dispatch patch."""
from pathlib import Path

RUNTIME = Path(__file__).resolve().parents[1] / "src/skeeto/core/skeeto_client_runtime.cpp"


def drop_block(text: str, lo: str, hi: str) -> str:
    if lo not in text:
        return text
    a = text.index(lo)
    try:
        b = text.index(hi, a + len(lo))
    except ValueError:
        print(f"wave13: skip drop, missing end marker after {lo[:48]!r}")
        return text
    return text[:a] + text[b:]


def remove_key(impl: str, start: str, end: str) -> str:
    if start not in impl:
        return impl
    a = impl.index(start)
    try:
        b = impl.index(end, a)
    except ValueError:
        print(f"wave13: skip key removal for {start[:40]!r}")
        return impl
    return impl[:a] + impl[b:]


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")

    start = "enum class CampaignOutlineMenuAction"
    end = "static const wchar_t* ThrowLandStyleName()"
    if start in text:
        text = text[: text.index(start)] + text[text.index(end) :]

    paint_a = text.index("static void MenuPaintEngine() {")
    paint_b = text.index("static void MenuProcessKeyImpl(int digit) {", paint_a)
    paint = text[paint_a:paint_b]

    ins_after = "\t\tClientPerfMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);\n"
    bundle = (
        "\t\tClientUxScanMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
        "\t\tFreeCamMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
        "\t\tWorldHudPagesMenuPaintBundle(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
        "\t\tRouteProgressHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
        "\t\tKillStreakHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
    )
    if "ClientUxScanMenuPaintBundle" not in paint:
        paint = paint.replace(ins_after, ins_after + bundle, 1)

    for lo, hi in [
        ("\t\tif (g_menuPage == kMenuPageAlarmCarGlow) {", "\t\t} else if (g_menuPage == kMenuPageFreeCam) {"),
        ("\t\t} else if (g_menuPage == kMenuPageFreeCam) {", "\t\t} else if (g_menuPage == kMenuPageFpb || g_menuPage == kMenuPageFpbDynamic"),
        ("\t\tif (g_menuPage == kMenuPageViewRollSetup) {", "\t\tif (g_menuPage == kMenuPageInfectedHp) {"),
        ("\t\tif (g_menuPage == kMenuPageInfectedHp) {", "\t\tif (g_menuPage == kMenuPageStaggerHud) {"),
        ("\t\tif (g_menuPage == kMenuPageStaggerHud) {", "\t\tif (g_menuPage == kMenuPageWorldTankPredict) {"),
        ("\t\tif (g_menuPage == kMenuPageWorldTankPredict) {", "\t\tif (g_menuPage == kMenuPageWorldHud) {"),
        ("\t\tif (g_menuPage == kMenuPageWorldHud) {", "\t\tif (g_menuPage == kMenuPageSurvivorGlow) {"),
        ("\t\tif (g_menuPage == kMenuPageRouteProgressHud) {", "\t\tif (g_menuPage == kMenuPageKillStreakHud) {"),
        ("\t\tif (g_menuPage == kMenuPageKillStreakHud) {", "\t\tif (g_menuPage == kMenuPageNetGraphHud) {"),
        ("\t\tif (g_menuPage == kMenuPageShotgunReload) {", "\t\tif (g_menuPage == kMenuPageXhairThirdPerson) {"),
        ("\t\tif (g_menuPage == kMenuPageDissolveSetup) {", "\t\tif (g_menuPage == kMenuPageCampaignOutline) {"),
        ("\t\tif (g_menuPage == kMenuPageCampaignOutline) {", "\t\tif (g_menuPage == kMenuPageWModelScale) {"),
        ("\t\t} else if (g_menuPage == kMenuPageAcidOutlineSetup) {", "\t\t};\n\t// Each paint region"),
    ]:
        paint = drop_block(paint, lo, hi)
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
    if "KillStreakHudMenuKey(digit)" not in impl:
        impl = impl.replace("\tif (StockHudMenuKey(digit)) return;\n", "\tif (StockHudMenuKey(digit)) return;\n" + inject, 1)

    for s, e in [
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
    ]:
        impl = remove_key(impl, s, e)
    text = text[:impl_a] + impl + text[impl_b:]

    adj_a = text.index("static void MenuAdjustCurrentPage(int dir) {")
    adj_b = text.index("static void MenuOnVk(DWORD vk) {", adj_a)
    adj = text[adj_a:adj_b]
    for old, new in [
        ("\tif (g_menuPage == kMenuPageViewRollSetup) { MenuAdjustViewRoll(dir); return; }\n", "\tif (ClientUxScanMenuAdjust(dir)) return;\n"),
        ("\tif (g_menuPage == kMenuPageAcidOutlineSetup) { MenuCycleAcidOutlineRadius(dir); return; }\n", ""),
        ("\tif (g_menuPage == kMenuPageDissolveSetup) { MenuAdjustDissolveMs(dir * kDissMsStep); return; }\n", ""),
        ("\tif (g_menuPage == kMenuPageFreeCam) {\n", "\tif (FreeCamMenuAdjust(dir)) return;\n"),
    ]:
        if old in adj:
            adj = adj.replace(old, new, 1)
    if "\tif (g_menuPage == kMenuPageAlarmCarGlow)" in adj:
        a = adj.index("\tif (g_menuPage == kMenuPageAlarmCarGlow)")
        b = adj.index("\treturn;", a) + len("\treturn;\n")
        adj = adj[:a] + adj[b:]
    if "\tif (FreeCamMenuAdjust(dir)) return;\n\t\tg_freeCamSpeed" in adj:
        lo = adj.index("\tif (FreeCamMenuAdjust(dir)) return;\n") + len("\tif (FreeCamMenuAdjust(dir)) return;\n")
        hi = adj.index("\treturn;", lo) + len("\treturn;\n")
        adj = adj[:lo] + adj[hi:]
    if "\tif (g_menuPage == kMenuPageKillStreakHud)" in adj:
        a = adj.index("\tif (g_menuPage == kMenuPageKillStreakHud)")
        b = adj.index("\treturn;", a) + len("\treturn;\n")
        adj = adj[:a] + "\tif (KillStreakHudMenuAdjust(dir)) return;\n" + adj[b:]
    text = text[:adj_a] + adj + text[adj_b:]

    anchor = '#include "skeeto_combat_visual_menu.h"'
    if "skeeto_navigation_menu.h" not in text:
        text = text.replace(anchor, anchor + '\n#include "skeeto_navigation_menu.h"', 1)

    RUNTIME.write_text(text, encoding="utf-8")
    print("wave13_patch_runtime: ok")


if __name__ == "__main__":
    main()