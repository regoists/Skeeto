"""Phase E wave 7: patch client_runtime to forward hub menus (scoped, safe)."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"


def remove_between(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[:a] + text[b:]


def scoped_remove_body(section: str, branch_open: str, next_branch: str) -> str:
    if branch_open not in section:
        return section
    a = section.index(branch_open)
    b = section.index(next_branch, a + len(branch_open))
    return section[:a] + section[b:]


def scoped_replace_body(section: str, branch_open: str, forward_call: str, next_branch: str) -> str:
    a = section.index(branch_open)
    b = section.index(next_branch, a + len(branch_open))
    chunk = section[a:b]
    if forward_call in chunk:
        return section
    call_line = f"\t\t\t{forward_call}\n"
    inner = call_line
    return section[:a] + branch_open + "\n" + inner + section[b:]


def scoped_remove_key_block(impl: str, start: str, end: str) -> str:
    if start not in impl:
        return impl
    a = impl.index(start)
    b = impl.index(end, a)
    return impl[:a] + impl[b:]


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    orig = text

    if "enum class CustomHudMenuAction" in text:
        text = remove_between(
            text,
            "enum class CustomHudMenuAction : unsigned char {",
            "struct GameUiMenuItem{UiId label;const wchar_t* chinese;int page;};",
        )
    if "struct GameUiMenuItem" in text:
        text = remove_between(
            text,
            "struct GameUiMenuItem{UiId label;const wchar_t* chinese;int page;};",
            'static_assert(_countof(kGameUiMenuItems)<=kMenuItemsPerPage,"game UI hub exceeds one page");',
        )
        text = text.replace(
            'static_assert(_countof(kGameUiMenuItems)<=kMenuItemsPerPage,"game UI hub exceeds one page");\n',
            "",
            1,
        )

    if "static const UiTextEntry kNavUiLabels[]" in text:
        text = remove_between(
            text,
            "static const UiTextEntry kNavUiLabels[] = {",
            "static const UiTextEntry kRadarUiLabels[] = {",
        )

    for fn in ["static bool FastLoadAttachFailed() {", "static const wchar_t* FastLoadStatusText() {"]:
        if fn in text:
            a = text.index(fn)
            b = text.index("static bool FastLoadAsyncRead", a)
            text = text[:a] + text[b:]

    exports = [
        ("static bool g_sktUiReloadRequest", "bool g_sktUiReloadRequest"),
        ("static bool g_sktUiVideoRequest", "bool g_sktUiVideoRequest"),
        ("static DWORD g_sktUiReloadNoticeUntil", "DWORD g_sktUiReloadNoticeUntil"),
        ("static void MenuNoteBottom(int designY)", "void MenuNoteBottom(int designY)"),
        ("static unsigned long MenuOutlineTipFont(unsigned long* slot, int* epoch)",
         "unsigned long MenuOutlineTipFont(unsigned long* slot, int* epoch)"),
        ("static void HudRefreshResolutionScale()", "void HudRefreshResolutionScale()"),
        ("static std::atomic_bool g_fastLoadReport{false}, g_fastLoadReset{false};",
         "std::atomic_bool g_fastLoadReport{false}, g_fastLoadReset{false};"),
    ]
    for old, new in exports:
        text = text.replace(old, new, 1)

    anchor = '#include "skeeto_tongue_cut_menu.h"'
    extra = (
        '\n#include "skeeto_custom_hud_hub_menu.h"'
        '\n#include "skeeto_fastload_menu.h"'
        '\n#include "skeeto_navigation_menu.h"'
        '\n#include "skeeto_nativeui_game_menu.h"'
    )
    if "skeeto_custom_hud_hub_menu.h" not in text:
        text = text.replace(anchor, anchor + extra, 1)

    paint_a = text.index("static void MenuPaintEngine() {")
    paint_b = text.index("static void MenuProcessKeyImpl(int digit) {", paint_a)
    paint = text[paint_a:paint_b]

    nav_open = (
        "\t\t} else if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay\n"
        "\t\t\t|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies\n"
        "\t\t\t|| g_menuPage == kMenuPageNavWeapons) {"
    )
    paint = scoped_replace_body(
        paint,
        nav_open,
        "NavigationMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageBackgroundEngine)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) {",
        "FastLoadMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageViewModel)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageCustomHudHub) {",
        "CustomHudHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, onoff, col);",
        "\t\t} else if (g_menuPage == kMenuPageSiWarningHud)",
    )
    paint = scoped_replace_body(
        paint,
        "\t\t} else if (g_menuPage == kMenuPageGameUi) {",
        "GameUiHubMenuPaint(line, rule, footerNav, cTitle, cText);",
        "\t    } else if(g_menuPage==kMenuPagePluginPlatform || g_menuPage==kMenuPagePluginPage)",
    )
    if "NativeUiPagesMenuPaint" not in paint:
        chat_open = "\t    } else if (g_menuPage==kMenuPageChatUiPosition) {"
        paint = scoped_replace_body(
            paint,
            chat_open,
            "NativeUiPagesMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, col, cAdjust);",
            "\t    } else if (g_menuPage == kMenuPageEscMenuUi)",
        )
        paint = scoped_remove_body(
            paint,
            "\t    } else if (NativeUiMenuTarget(g_menuPage)>=0) {",
            "\t    } else if (g_menuPage == kMenuPageEscMenuUi)",
        )
    text = text[:paint_a] + paint + text[paint_b:]

    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]

    if "FastLoadMenuKey(digit)" not in impl:
        impl = impl.replace(
            "\tif (MenuDiscoveryPage(g_menuPage)) { MenuDiscoveryKey(digit); return; }\n",
            "\tif (MenuDiscoveryPage(g_menuPage)) { MenuDiscoveryKey(digit); return; }\n"
            "\tif (FastLoadMenuKey(digit)) return;\n"
            "\tif (CustomHudHubMenuKey(digit)) return;\n",
            1,
        )
    if "NavigationMenuKey(digit)" not in impl:
        impl = impl.replace(
            "\tif (CombatVisualMenuKey(digit)) return;\n",
            "\tif (CombatVisualMenuKey(digit)) return;\n"
            "\tif (NavigationMenuKey(digit)) return;\n"
            "\tif (GameUiHubMenuKey(digit)) return;\n",
            1,
        )

    nav_key_start = (
        "\tif (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay\n"
        "\t\t|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies\n"
        "\t\t|| g_menuPage == kMenuPageNavWeapons) {"
    )
    impl = scoped_remove_key_block(
        impl,
        "\tif (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) {",
        "\tif (g_menuPage == kMenuPageViewModel) { ViewModelMenuKey(digit); return; }",
    )
    impl = scoped_remove_key_block(
        impl, "\tif (g_menuPage == kMenuPageCustomHudHub) {", "\tif (g_menuPage == kMenuPageInfectedHp) {"
    )
    impl = scoped_remove_key_block(impl, nav_key_start, "\tif (g_menuPage == kMenuPageCareerArchive) {")
    impl = scoped_remove_key_block(impl, "    if(g_menuPage==kMenuPageGameUi){", "    if(g_menuPage==kMenuPagePluginPlatform")
    impl = scoped_remove_key_block(
        impl, "    if(g_menuPage==kMenuPageChatUiPosition){", "\tif(g_menuPage==kMenuPageEscMenuUi){"
    )
    impl = scoped_remove_key_block(
        impl, "    if(NativeUiMenuTarget(g_menuPage)>=0){", "\tif(g_menuPage==kMenuPageEscMenuUi){"
    )

    text = text[:impl_a] + impl + text[impl_b:]

    if text == orig:
        print("wave7_extract: no changes")
        return
    RUNTIME.write_text(text, encoding="utf-8")
    print("wave7_extract: patched", RUNTIME.relative_to(ROOT))


if __name__ == "__main__":
    main()