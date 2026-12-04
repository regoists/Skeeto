"""Phase E wave 9: patch client_runtime to forward hub menus."""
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


def scoped_replace_body(section: str, branch_open: str, forward_call: str, next_branch: str) -> str:
    if branch_open not in section:
        return section
    a = section.index(branch_open)
    b = section.index(next_branch, a + len(branch_open))
    chunk = section[a:b]
    if forward_call.split("(")[0] in chunk:
        return section
    call_line = f"\t\t\t{forward_call}\n"
    return section[:a] + branch_open + "\n" + call_line + section[b:]


def scoped_remove_key_block(impl: str, start: str, end: str) -> str:
    if start not in impl:
        return impl
    a = impl.index(start)
    b = impl.index(end, a)
    return impl[:a] + impl[b:]


def insert_cfg_menu_bridges(text: str) -> str:
    anchor = "static void SkCmd_CfgStatus() {"
    if anchor not in text or "void CfgOvMenuScanPresets()" in text:
        return text
    insert_at = text.index(anchor)
    bridge = """
void CfgOvMenuScanPresets() { CfgOvScanPresets(); }
bool CfgOvMenuLoadCurrent() { return CfgOvLoadCurrent(); }
void CfgOvMenuApply(bool chapterEdge) { CfgOvApply(chapterEdge); }
bool CfgOvMenuCycle(int delta, bool applyNow) { return CfgOvCycle(delta, applyNow); }
void CfgOvMenuRestoreTouched() { CfgOvRestoreTouched(); }
"""
    return text[:insert_at] + bridge + text[insert_at:]


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    orig = text

    text = remove_between(text, "enum class CareerArchiveSection : unsigned char {", "static int SafeMusicTrackIndexAt")
    text = remove_between(text, "enum class CfgOverrideMenuAction", "enum class ColorCorrectionMenuAction")
    text = remove_between(text, "enum class ClientConvenienceMenuAction", "enum class OverlayHudEditAction")
    text = remove_between(text, "enum class OverlayHudEditAction", "enum class LocalListenMenuAction")
    text = remove_between(text, "struct LastMusicMenuItem", "enum class SiWarningMenuAction")

    anchor = '#include "skeeto_sound_volume_menu.h"'
    extra = (
        '\n#include "skeeto_career_archive_menu.h"'
        '\n#include "skeeto_cfg_override_menu.h"'
        '\n#include "skeeto_last_music_menu.h"'
        '\n#include "skeeto_safe_music_menu.h"'
        '\n#include "skeeto_client_convenience_menu.h"'
        '\n#include "skeeto_overlay_hud_menu.h"'
    )
    if "skeeto_career_archive_menu.h" not in text:
        text = text.replace(anchor, anchor + extra, 1)

    paint_a = text.index("static void MenuPaintEngine() {")
    paint_b = text.index("static void MenuProcessKeyImpl(int digit) {", paint_a)
    paint = text[paint_a:paint_b]

    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageCareerArchive) {",
        "CareerArchiveMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cSection);",
        "\t\t} else if (g_menuPage == kMenuPageCfgOverride)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageCfgOverride) {",
        "CfgOverrideMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageHelpDebug)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageLastMusic) {",
        "LastMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);",
        "\t\t} else if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList) {",
        "SafeMusicMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);",
        "\t\t} else if (g_menuPage == kMenuPageClientConvenience)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageClientConvenience) {",
        "ClientConvenienceMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col, cHint);",
        "\t\t} else if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage))",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage)) {",
        "OverlayHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col, cAdjust);",
        "\t\t} else if (g_menuPage == kMenuPageSoundVolume)",
    )
    paint = scoped_replace_body(
        paint,
        "    } else if(g_menuPage==kMenuPagePluginPlatform || g_menuPage==kMenuPagePluginPage){",
        "PluginHubMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust);",
        "\t    } else if (g_menuPage==kMenuPageChatUiPosition)",
    )
    text = text[:paint_a] + paint + text[paint_b:]

    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]

    inject = (
        "\tif (CareerArchiveMenuKey(digit)) return;\n"
        "\tif (CfgOverrideMenuKey(digit)) return;\n"
        "\tif (LastMusicMenuKey(digit)) return;\n"
        "\tif (SafeMusicMenuKey(digit)) return;\n"
        "\tif (ClientConvenienceMenuKey(digit)) return;\n"
        "\tif (OverlayHudHubMenuKey(digit)) return;\n"
        "\tif (PluginHubMenuKey(digit)) return;\n"
    )
    if "CareerArchiveMenuKey(digit)" not in impl:
        impl = impl.replace("\tif (HelpDebugMenuKey(digit)) return;\n", "\tif (HelpDebugMenuKey(digit)) return;\n" + inject, 1)

    impl = scoped_remove_key_block(impl, "if (g_menuPage == kMenuPageLastMusic)", "if (g_menuPage == kMenuPageGunFeel)")
    impl = scoped_remove_key_block(
        impl,
        "if (g_menuPage == kMenuPageSafeMusic || g_menuPage == kMenuPageSafeMusicList)",
        "if (g_menuPage == kMenuPageClientConvenience)",
    )
    impl = scoped_remove_key_block(
        impl,
        "if (g_menuPage == kMenuPageClientConvenience)",
        "if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage))",
    )
    impl = scoped_remove_key_block(
        impl,
        "if (g_menuPage == kMenuPageOverlayHud || OverlayHudEditPage(g_menuPage))",
        "if (g_menuPage == kMenuPageSilentSi)",
    )
    impl = impl.replace(
        "    if(g_menuPage==kMenuPagePluginPlatform || g_menuPage==kMenuPagePluginPage){PluginMenuStep(digit);return;}",
        "",
    )
    text = text[:impl_a] + impl + text[impl_b:]

    adj_a = text.index("static void MenuAdjustCurrentPage(int dir) {")
    adj_b = text.index("static void MenuOnVk(DWORD vk) {", adj_a)
    adj = text[adj_a:adj_b]
    old_last = "\tif (g_menuPage == kMenuPageLastMusic) { LastMusicAdjustSelected(dir); return; }\n"
    if old_last in adj:
        adj = adj.replace(
            old_last,
            "\tif (g_menuPage == kMenuPageLastMusic) { LastMusicMenuAdjust(dir); return; }\n",
            1,
        )
    old_safe = "\tif (g_menuPage == kMenuPageSafeMusic) { SafeMusicAdjustVolume(dir * SafeMusicOptions().volumeStep); return; }\n"
    if old_safe in adj:
        adj = adj.replace(old_safe, "\tif (SafeMusicMenuAdjust(dir)) return;\n", 1)
    old_ov = (
        "\tif (const auto* page = OverlayHudRootMenuItemForPage(g_menuPage)) {\n"
        "\t\tconst auto& placement = page->placement;\n"
        "\t\tconst auto& range = placement.range;\n"
        "\t\tplacement.size = ClampAdd(placement.size, dir * range.step, range.minimum, range.maximum);\n"
        "\t\tSaveSettings();\n"
        "\t\treturn;\n"
        "\t}\n"
    )
    if old_ov in adj:
        adj = adj.replace(old_ov, "\tif (OverlayHudHubMenuAdjust(dir)) return;\n", 1)
    old_plugin = "\tif (g_menuPage==kMenuPagePluginPage) {PluginMenuAdjust(dir);return;}\n"
    if old_plugin in adj:
        adj = adj.replace(old_plugin, "\tif (PluginHubMenuAdjust(dir)) return;\n", 1)
    text = text[:adj_a] + adj + text[adj_b:]
    text = text.replace("static void PluginMenuPaintPump(int mode);", "")

    text = insert_cfg_menu_bridges(text)
    text = text.replace("static char g_cfgOvLines", "char g_cfgOvLines", 1)
    text = text.replace("static int g_cfgOvLineCount", "int g_cfgOvLineCount", 1)
    text = text.replace("static int g_cfgOvPresetCount", "int g_cfgOvPresetCount", 1)

    if text == orig:
        print("wave9_extract: no changes")
        return
    RUNTIME.write_text(text, encoding="utf-8")
    print("wave9_extract: patched", RUNTIME.relative_to(ROOT))


if __name__ == "__main__":
    main()