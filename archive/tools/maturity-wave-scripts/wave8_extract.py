"""Phase E wave 8: patch client_runtime to forward hub menus."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"


def remove_between(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[:a] + text[b:]


def scoped_replace_body(section: str, branch_open: str, forward_call: str, next_branch: str) -> str:
    a = section.index(branch_open)
    b = section.index(next_branch, a + len(branch_open))
    chunk = section[a:b]
    if forward_call in chunk:
        return section
    call_line = f"\t\t\t{forward_call}\n"
    return section[:a] + branch_open + "\n" + call_line + section[b:]


def scoped_remove_key_block(impl: str, start: str, end: str) -> str:
    if start not in impl:
        return impl
    a = impl.index(start)
    b = impl.index(end, a)
    return impl[:a] + impl[b:]


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    orig = text

    if "enum class MainUiSetupAction" in text:
        text = remove_between(
            text,
            "enum class MainUiSetupAction : unsigned char {",
            "enum class CampaignOutlineMenuAction {",
        )

    if "static const UiTextEntry kRadarUiLabels[]" in text:
        text = remove_between(text, "static const UiTextEntry kRadarUiLabels[] = {", "struct SoundVolumeMenuItem {")

    if "struct SoundVolumeMenuItem {" in text:
        text = remove_between(text, "struct SoundVolumeMenuItem {", "enum class CareerArchiveSection")

    if "enum class HelpDebugMenuAction" in text:
        text = remove_between(
            text,
            "enum class HelpDebugMenuAction : unsigned char {",
            "enum class LocalCharacterHubMenuAction : unsigned char {",
        )

    if "enum class SkeetoScriptMenuAction" in text:
        text = remove_between(
            text,
            "enum class SkeetoScriptMenuAction : unsigned char {",
            "enum class SupplyScanMenuAction",
        )

    anchor = '#include "skeeto_nativeui_game_menu.h"'
    extra = (
        '\n#include "skeeto_ui_main_menu.h"'
        '\n#include "skeeto_ui_esc_menu.h"'
        '\n#include "skeeto_supply_radar_menu.h"'
        '\n#include "skeeto_background_menu.h"'
        '\n#include "skeeto_help_debug_menu.h"'
        '\n#include "skeeto_skeeto_script_menu.h"'
        '\n#include "skeeto_sound_volume_menu.h"'
    )
    if "skeeto_ui_main_menu.h" not in text:
        text = text.replace(anchor, anchor + extra, 1)

    paint_a = text.index("static void MenuPaintEngine() {")
    paint_b = text.index("static void MenuProcessKeyImpl(int digit) {", paint_a)
    paint = text[paint_a:paint_b]

    paint = scoped_replace_body(
        paint,
        "\t    } else if (g_menuPage == kMenuPageEscMenuUi) {",
        "EscUiSetupMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageMainMenuUi)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageMainMenuUi) {",
        "MainUiSetupMenuPaint(line, rule, footerNav, cTitle, cText, cHint, onoff, col);",
        "\t\t} else if (RadarMenuPage(g_menuPage))",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (RadarMenuPage(g_menuPage)) {",
        "SupplyRadarMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageBackgroundEngine) {",
        "BackgroundEngineMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageCareerArchive)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageHelpDebug) {",
        "HelpDebugMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageDisclaimer)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageSkeetoScript) {",
        "SkeetoScriptHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageCombatVisual)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageSoundVolume) {",
        "SoundVolumeMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageSilentSi)",
    )
    text = text[:paint_a] + paint + text[paint_b:]

    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]

    if "EscUiSetupMenuKey(digit)" not in impl:
        impl = impl.replace(
            "\tif (GameUiHubMenuKey(digit)) return;\n",
            "\tif (GameUiHubMenuKey(digit)) return;\n"
            "\tif (EscUiSetupMenuKey(digit)) return;\n"
            "\tif (MainUiSetupMenuKey(digit)) return;\n"
            "\tif (SupplyRadarMenuKey(digit)) return;\n"
            "\tif (BackgroundEngineMenuKey(digit)) return;\n"
            "\tif (SkeetoScriptHubMenuKey(digit)) return;\n"
            "\tif (SoundVolumeMenuKey(digit)) return;\n"
            "\tif (HelpDebugMenuKey(digit)) return;\n",
            1,
        )

    impl = scoped_remove_key_block(impl, "if(g_menuPage==kMenuPageEscMenuUi){", "if (g_menuPage == kMenuPageMainMenuUi)")
    impl = scoped_remove_key_block(impl, "if (g_menuPage == kMenuPageMainMenuUi) {", "if (RadarMenuPage(g_menuPage))")
    impl = scoped_remove_key_block(impl, "if (RadarMenuPage(g_menuPage)) {", "if (g_menuPage == kMenuPageBackgroundEngine)")
    impl = scoped_remove_key_block(impl, "if (g_menuPage == kMenuPageBackgroundEngine) {", "if (g_menuPage == kMenuPageLastMusic)")
    impl = scoped_remove_key_block(impl, "if (g_menuPage == kMenuPageSkeetoScript) {", "if (g_menuPage == kMenuPageClientPerf)")
    impl = scoped_remove_key_block(impl, "if (g_menuPage == kMenuPageSoundVolume) {", "if (g_menuPage == kMenuPageSilentSi)")
    impl = scoped_remove_key_block(impl, "if (g_menuPage == kMenuPageHelpDebug) {", "if (g_menuPage == kMenuPageDisclaimer)")
    text = text[:impl_a] + impl + text[impl_b:]

    adj_a = text.index("static void MenuAdjustCurrentPage(int dir) {")
    adj_b = text.index("static void MenuOnVk(DWORD vk) {", adj_a)
    adj = text[adj_a:adj_b]
    old_radar = "\tif (RadarMenuPage(g_menuPage)) { RadarMenuAdjust(dir); return; }\n"
    new_radar = "\tif (RadarMenuAdjust(dir)) return;\n"
    if old_radar in adj:
        adj = adj.replace(old_radar, new_radar, 1)
    old_snd = (
        "\tif (g_menuPage == kMenuPageSoundVolume) {\n"
        "\t\tif (SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel))\n"
        "\t\t\tMenuAdjustSoundVolume(dir * g_optClientSoundVolStep);\n"
        "\t\telse if (SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel))\n"
        "\t\t\tMenuAdjustAudioMixerAux(dir * SoundVolumeAuxSelectedStep(g_soundVolumeAuxSel));\n"
        "\t\treturn;\n"
        "\t}\n"
    )
    if old_snd in adj:
        adj = adj.replace(old_snd, "\tif (SoundVolumeMenuAdjust(dir)) return;\n", 1)
    text = text[:adj_a] + adj + text[adj_b:]

    if text == orig:
        print("wave8_extract: no changes")
        return
    RUNTIME.write_text(text, encoding="utf-8")
    print("wave8_extract: patched", RUNTIME.relative_to(ROOT))


if __name__ == "__main__":
    main()