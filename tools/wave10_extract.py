"""Phase E wave 10: patch client_runtime to forward extracted hub menus."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"


def remove_between(text: str, start: str, end: str) -> str:
    if start not in text:
        return text
    a = text.index(start)
    try:
        b = text.index(end, a + len(start))
    except ValueError:
        return text
    return text[:a] + text[b:]


def scoped_replace_body(section: str, branch_open: str, forward_call: str, next_branch: str) -> str:
    if branch_open not in section:
        return section
    a = section.index(branch_open)
    try:
        b = section.index(next_branch, a + len(branch_open))
    except ValueError:
        return section
    chunk = section[a:b]
    if forward_call.split("(")[0] in chunk and "MenuPaint" in forward_call:
        return section
    call_line = f"\t\t\t{forward_call}\n"
    return section[:a] + branch_open + "\n" + call_line + section[b:]


def scoped_remove_key_block(impl: str, start: str, end: str) -> str:
    if start not in impl:
        return impl
    a = impl.index(start)
    try:
        b = impl.index(end, a)
    except ValueError:
        return impl
    return impl[:a] + impl[b:]


def add_vcxproj_entry(text: str, cpp_name: str) -> str:
    tag = f'<ClCompile Include="core\\{cpp_name}" />'
    if tag in text:
        return text
    anchor = '    <ClCompile Include="core\\skeeto_client_convenience_menu.cpp" />'
    return text.replace(anchor, anchor + f"\n    {tag}", 1)


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    orig = text

    text = remove_between(text, "enum class InteractScanMenuAction", "enum class SilentSiMenuAction")
    text = remove_between(text, "enum class LocalCharacterHubMenuAction", "enum class SilentSiMenuAction")
    text = remove_between(text, "enum class LocalDebugMenuAction", "enum class SurvivorGlowMenuAction")
    text = remove_between(text, "enum class LocalListenMenuAction", "enum class SiWarningMenuAction")
    text = remove_between(text, "enum class SilentSiMenuAction", "enum class TabBoardMenuAction")
    text = remove_between(text, "enum class TabBoardMenuAction", "enum class WorldHudMenuAction")
    text = remove_between(text, "enum class ThrowLandMenuAction", "enum class NecolaStartupMenuAction")
    text = remove_between(text, "enum class ParryFlashMenuAction", "enum class ChapStatsMenuAction")
    text = remove_between(text, "enum class ChapStatsMenuAction", "int ElimHudMenuPageCount")
    text = remove_between(text, "static bool* ParryFlashMenuValue", "int ElimHudMenuPageCount")
    text = remove_between(text, "static const wchar_t* ThrowLandStyleName()", "enum class NecolaStartupMenuAction")
    text = remove_between(text, "static const wchar_t* SilentSiSourceName()", "static bool SilentSiPrepareSounds()")

    for fn in ("ListenCycleTick", "ListenCycleLerp", "ListenCycleAa"):
        start = f"static int {fn}(int cur)"
        if start in text:
            end = text.index("static int ", text.index(start) + 10)
            a = text.index(start)
            if fn == "ListenCycleAa":
                end = text.index("static int ListenReadAirAccel", a)
            else:
                nxt = {"ListenCycleTick": "static int ListenCycleLerp", "ListenCycleLerp": "static int ListenCycleAa"}[fn]
                end = text.index(nxt, a)
            text = text[:a] + text[end:]

    anchor = '#include "skeeto_client_convenience_menu.h"'
    extra = (
        '\n#include "skeeto_local_listen_menu.h"'
        '\n#include "skeeto_crash_guard_menu.h"'
        '\n#include "skeeto_interact_scan_menu.h"'
        '\n#include "skeeto_client_feature_menu.h"'
        '\n#include "skeeto_tab_board_menu.h"'
    )
    if "skeeto_local_listen_menu.h" not in text:
        text = text.replace(anchor, anchor + extra, 1)

    paint_a = text.index("static void MenuPaintEngine() {")
    paint_b = text.index("static void MenuProcessKeyImpl(int digit) {", paint_a)
    paint = text[paint_a:paint_b]

    forwards = [
        ("\t\t} else if (g_menuPage == kMenuPageCrashGuard) {", "CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageClearDecals)"),
        ("\t\t} else if (g_menuPage == kMenuPageClearDecals) {", "CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageCacheOffload)"),
        ("\t\t} else if (g_menuPage == kMenuPageCacheOffload) {", "CrashGuardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageGameUi)"),
        ("\t\t} else if (g_menuPage == kMenuPageDisclaimer) {", "DisclaimerMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted);", "\t\t} else if (g_menuPage == kMenuPageTpsAim)"),
        ("\t\t} else if (g_menuPage == kMenuPageParryFlash) {", "ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageSkeetoScript)"),
        ("\t\t} else if (g_menuPage == kMenuPageThrowLand) {", "ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageLastMusic)"),
        ("\t\t} else if (g_menuPage == kMenuPageSilentSi) {", "ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageBotNames)"),
        ("\t\t} else if (g_menuPage == kMenuPageBotNames) {", "ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageForceCvar)"),
        ("\t\t} else if (g_menuPage == kMenuPageBotNameEdit) {", "ClientFeatureHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageForceCvar)"),
        ("\t\t} else if (g_menuPage == kMenuPageForceCvar) {", "ForceCvarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageDspLock)"),
        ("\t\t} else if (g_menuPage == kMenuPageLocalListen) {", "LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageLocalBug)"),
        ("\t\t} else if (g_menuPage == kMenuPageLocalBug) {", "LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageLocalDirector)"),
        ("\t\t} else if (g_menuPage == kMenuPageLocalDirector) {", "LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageLocalDebugCvars)"),
        ("\t\t} else if (g_menuPage == kMenuPageLocalDebugCvars) {", "LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageLocalCharacterHub)"),
        ("\t\t} else if (g_menuPage == kMenuPageLocalCharacterHub) {", "LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageLocalCharacterPick)"),
        ("\t\t} else if (g_menuPage == kMenuPageLocalCharacterPick) {", "LocalListenHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageCrosshairHub)"),
        ("\t\t} else if (g_menuPage == kMenuPageTabBoard) {", "TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageChapStats)"),
        ("\t\t} else if (g_menuPage == kMenuPageChapStats) {", "TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageChapStatsSize)"),
        ("\t\t} else if (g_menuPage == kMenuPageChapStatsSize) {", "TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageChapStatsDisplay)"),
        ("\t\t} else if (g_menuPage == kMenuPageChapStatsDisplay) {", "TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageChapStatsScoreHud)"),
        ("\t\t} else if (g_menuPage == kMenuPageChapStatsScoreHud) {", "TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle)"),
        ("\t\t} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {", "TabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\t} else if (g_menuPage == kMenuPageChapStatsSize"),
        ("\t\t} else if (g_menuPage == kMenuPageInteractScan) {", "InteractScanMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);", "\t\tif (g_menuPage == kMenuPageSupplyScan)"),
        ("\t\tif (g_menuPage == kMenuPageWModelScale) {", "WModelScaleMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust, onoff, col);", "\t\tif (g_menuPage == kMenuPageAcidOutlineSetup)"),
    ]
    for open_b, call, next_b in forwards:
        paint = scoped_replace_body(paint, open_b, call, next_b)
    style_open = "} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {"
    style_end = "\t};\n\tauto menuPaintPagesB = [&]() {"
    if style_open in paint and "TabBoardHubMenuPaint" not in paint[paint.index(style_open) : paint.index(style_end, paint.index(style_open))]:
        so = paint.index(style_open)
        se = paint.index(style_end, so)
        paint = (
            paint[:so]
            + style_open
            + "\n\t\t\tTabBoardHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);\n"
            + paint[se:]
        )
    text = text[:paint_a] + paint + text[paint_b:]

    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]
    inject = (
        "\tif (CrashGuardHubMenuKey(digit)) return;\n"
        "\tif (LocalListenHubMenuKey(digit)) return;\n"
        "\tif (InteractScanMenuKey(digit)) return;\n"
        "\tif (ForceCvarMenuKey(digit)) return;\n"
        "\tif (WModelScaleMenuKey(digit)) return;\n"
        "\tif (ClientFeatureHubMenuKey(digit)) return;\n"
        "\tif (TabBoardHubMenuKey(digit)) return;\n"
        "\tif (DisclaimerMenuKey(digit)) return;\n"
    )
    if "LocalListenHubMenuKey(digit)" not in impl:
        impl = impl.replace("\tif (HelpDebugMenuKey(digit)) return;\n", "\tif (HelpDebugMenuKey(digit)) return;\n" + inject, 1)

    keys_remove = [
        ("if (g_menuPage == kMenuPageCrashGuard)", "if (g_menuPage == kMenuPageGunFeel)"),
        ("if (g_menuPage == kMenuPageSilentSi)", "if (g_menuPage == kMenuPageBotNames)"),
        ("if (g_menuPage == kMenuPageTabBoard)", "if (g_menuPage == kMenuPageCampaignOutline)"),
        ("if (g_menuPage == kMenuPageInteractScan)", "if (g_menuPage == kMenuPageSupplyScan)"),
        ("if (g_menuPage == kMenuPageLocalDebugCvars)", "if (g_menuPage == kMenuPageLegacyRedirect)"),
        ("if (g_menuPage == kMenuPageDisclaimer)", "if (g_menuPage == kMenuPageLocalDebugCvars)"),
        ("if (g_menuPage == kMenuPageForceCvar)", "if (g_menuPage == kMenuPageColorCorrection)"),
        ("if (g_menuPage == kMenuPageWModelScale)", "if (g_menuPage == kMenuPageCacheOffload)"),
    ]
    for start, end in keys_remove:
        impl = scoped_remove_key_block(impl, start, end)
    text = text[:impl_a] + impl + text[impl_b:]

    adj_a = text.index("static void MenuAdjustCurrentPage(int dir) {")
    adj_b = text.index("static void MenuOnVk(DWORD vk) {", adj_a)
    adj = text[adj_a:adj_b]
    for old, new in [
        (
            "\tif (g_menuPage == kMenuPageForceCvar && g_menuSub == 0) { MenuAdjustFlashlightBrightness(dir); return; }\n",
            "\tif (ForceCvarMenuAdjust(dir)) return;\n",
        ),
        (
            "\tif (g_menuPage == kMenuPageWModelScale) {\n",
            "\tif (WModelScaleMenuAdjust(dir)) return;\n\tif (0 && g_menuPage == kMenuPageWModelScale) {\n",
        ),
        (
            "\tif (g_menuPage == kMenuPageInteractScan) {\n",
            "\tif (InteractScanMenuAdjust(dir)) return;\n\tif (0 && g_menuPage == kMenuPageInteractScan) {\n",
        ),
        (
            "\tif (g_menuPage == kMenuPageLocalDirector) {\n",
            "\tif (LocalListenHubMenuAdjust(dir)) return;\n\tif (0 && g_menuPage == kMenuPageLocalDirector) {\n",
        ),
        (
            "\tif (g_menuPage == kMenuPageLocalDebugCvars && g_menuSub == 0) { MenuAdjustLocalDebugFootsteps(dir); return; }\n",
            "\tif (LocalListenHubMenuAdjust(dir)) return;\n",
        ),
        (
            "\tif (g_menuPage == kMenuPageTabBoard) { MenuBumpHudScale(&TabBoardDisplay().scale, dir * kHudScaleStep); return; }\n",
            "\tif (TabBoardHubMenuAdjust(dir)) return;\n",
        ),
        (
            "\tif (g_menuPage == kMenuPageChapStatsSize) { MenuBumpHudScale(&g_chapStatsSettings.scale, dir * kHudScaleStep); return; }\n",
            "",
        ),
        (
            "\tif (g_menuPage == kMenuPageChapStatsScoreHud) { MenuBumpHudScale(&g_chapStatsSettings.scoreHudScale, dir * kHudScaleStep); return; }\n",
            "",
        ),
    ]:
        if old in adj:
            adj = adj.replace(old, new, 1)
    text = text[:adj_a] + adj + text[adj_b:]

    bridge = """
void CrashGuardMenuFormatState(int state, bool protectionWarning, wchar_t* output, size_t capacity) {
	CrashGuardFormatState(state, protectionWarning, output, capacity);
}
bool LocalListenMenuTeleportBug() { return LocalBugTeleport(); }
void LocalListenMenuPickCharacter(int digit) {
	if (digit < 1 || digit > 8) return;
	const LocalPlayCharPick& c = kLocalPlayChars[digit - 1];
	LocalPlayChangeSurvivor(c.prop, c.model, c.name);
}
void LocalListenMenuSetCharChange(bool enabled) { LocalPlaySetCharChangeEnabled(enabled, "char-menu"); }
const char* ParrySoundMenuDisplayName() { return ParrySoundDisplayName(); }
"""
    if "LocalListenMenuTeleportBug" not in text:
        ins = text.index("static void CrashGuardFormatState")
        text = text[:ins] + bridge + text[ins:]

    if text == orig:
        print("wave10_extract: no changes")
        return
    RUNTIME.write_text(text, encoding="utf-8")
    vcx = VCXPROJ.read_text(encoding="utf-8")
    for cpp in (
        "skeeto_local_listen_menu.cpp",
        "skeeto_crash_guard_menu.cpp",
        "skeeto_interact_scan_menu.cpp",
        "skeeto_client_feature_menu.cpp",
        "skeeto_tab_board_menu.cpp",
    ):
        vcx = add_vcxproj_entry(vcx, cpp)
    VCXPROJ.write_text(vcx, encoding="utf-8")
    print("wave10_extract: patched runtime and vcxproj")


if __name__ == "__main__":
    main()