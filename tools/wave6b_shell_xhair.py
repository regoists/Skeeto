"""Phase E wave 6b: extract root/menu-style shell + xhair menu hubs (combat visual already done)."""
from __future__ import annotations

import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
CORE = ROOT / "src/skeeto/core"


def load_gen():
    spec = importlib.util.spec_from_file_location("wave6_gen", ROOT / "tools/wave6_gen_sources.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def remove_between(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[:a] + text[b:]


def patch_runtime(text: str) -> str:
    # --- descriptors ---
    if "enum class MenuStyleAction" in text:
        text = remove_between(
            text,
            "enum class MenuStyleAction : unsigned char {",
            "enum class LocalDebugMenuAction : unsigned char {",
        )
    for start, end in [
        (
            "enum class CrosshairHubMenuAction : unsigned char {",
            "enum class HelpDebugMenuAction : unsigned char {",
        ),
        (
            "enum class StaticCrosshairMenuAction : unsigned char {",
            "enum class RingCrosshairMenuAction : unsigned char {",
        ),
        (
            "enum class RingCrosshairMenuAction : unsigned char {",
            "enum class TextureCrosshairMenuAction : unsigned char {",
        ),
        (
            "enum class TextureCrosshairMenuAction : unsigned char {",
            "enum class BackgroundEngineMenuAction : unsigned char {",
        ),
        (
            "enum class XhairTpMenuAction : unsigned char {",
            "enum class DissolveMenuAction : unsigned char {",
        ),
    ]:
        if start.split()[2] in text:
            text = remove_between(text, start, end)

    root_start = "enum class MenuRootAction : unsigned char {"
    root_mid = "static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;"
    root_items = "static constexpr MenuRootItem kMenuRootItems[] = {"
    root_end = 'static_assert(MenuRootItemsValid(), "root menu item has an invalid navigation target");'
    if root_start in text:
        a = text.index(root_start)
        b = text.index(root_mid, a)
        c = text.index(root_items, b)
        d = text.index(root_end, c)
        d = text.index(";", d) + 1
        text = text[:a] + text[b:c] + text[d:]
        text = text.replace(
            "static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;\n", "", 1
        )

    for sel in [
        "static int g_staticXhairSel = 1;",
        "static int g_ringXhairSel = 1;",
        "static int g_texXhairSel = 1;",
        "static int g_tpXhairSel = 1;",
    ]:
        text = text.replace(sel + "\n", "")

    text = text.replace(
        "static_assert(MainUiSetupItemCount() <= kMenuRootItemsPerPage,",
        "static_assert(MainUiSetupItemCount() <= kMenuItemsPerPage,",
        1,
    )

    # --- paint forwards ---
    text = text.replace(
        "\t\t} else if (g_menuPage == kMenuPageRoot) {",
        "\t\t} else if (g_menuPage == kMenuPageRoot) {\n"
        "\t\t\tMenuShellRootPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAccent);",
        1,
    )
    root_paint_end = "\t\t} else if (g_menuPage == kMenuPageCrashGuard) {"
    if "MenuShellRootPaint" in text:
        a = text.index("\t\t} else if (g_menuPage == kMenuPageRoot) {")
        b = text.index(root_paint_end, a)
        line = "\t\t\tMenuShellRootPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, cAccent);\n"
        idx = text.index(line, a) + len(line)
        text = text[:idx] + text[b:]

    text = text.replace(
        "\t\t} else if (g_menuPage == kMenuPageMenuStyle) {",
        "\t\t} else if (g_menuPage == kMenuPageMenuStyle) {\n"
        "\t\t\tMenuShellStylePaint(line, rule, footerNav, cTitle, cText, cHint, cSection, cAdjust, onoff, col);",
        1,
    )
    if "MenuShellStylePaint" in text:
        a = text.index("\t\t} else if (g_menuPage == kMenuPageMenuStyle) {")
        b = text.index("\t\t} else if (g_menuPage == kMenuPageElimHud) {", a)
        line = "\t\t\tMenuShellStylePaint(line, rule, footerNav, cTitle, cText, cHint, cSection, cAdjust, onoff, col);\n"
        idx = text.index(line, a) + len(line)
        text = text[:idx] + text[b:]

    for page, call in [
        ("kMenuPageCrosshairHub", "XhairHubMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, onoff, col);"),
        ("kMenuPageStaticCrosshair", "XhairStaticMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, linePicked);"),
        ("kMenuPageRingCrosshair", "XhairRingMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, linePicked);"),
        ("kMenuPageTextureCrosshair", "XhairTextureMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col);"),
    ]:
        tag = "\t\t} else if (g_menuPage == " + page + ") {"
        repl = tag + "\n\t\t\t" + call
        text = text.replace(tag, repl, 1)
        a = text.index(tag)
        call_line = f"\t\t\t{call}\n"
        idx = text.index(call_line, a) + len(call_line)
        nxt = None
        for marker in ["\t\t} else if (g_menuPage ==", "\t\tif (g_menuPage =="]:
            try:
                nxt = text.index(marker, idx)
                break
            except ValueError:
                continue
        if nxt and nxt > idx:
            text = text[:idx] + text[nxt:]

    tag = "\t\tif (g_menuPage == kMenuPageXhairThirdPerson) {"
    if tag in text:
        call = "\t\t\tXhairTpMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust, onoff, col, linePicked);\n"
        text = text.replace(tag, tag + "\n" + call.strip("\n"), 1)
        a = text.index(tag)
        idx = text.index(call, a) + len(call)
        nxt = text.index("\t\tif (g_menuPage == kMenuPageHoldSemiSetup)", idx)
        text = text[:idx] + "\t\t}\n" + text[nxt:]

    # --- keys ---
    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]
    inserts = [
        ("\tif (CombatVisualMenuKey(digit)) return;\n", "\tif (MenuShellRootKey(digit)) return;\n"),
        ("\tif (MenuShellRootKey(digit)) return;\n", "\tif (XhairMenuKey(digit)) return;\n"),
        ("\tif (XhairMenuKey(digit)) return;\n", "\tif (MenuShellStyleKey(digit)) return;\n"),
    ]
    for after, ins in inserts:
        if ins.strip() not in impl and after in impl:
            impl = impl.replace(after, after + ins, 1)
    for block_start, block_end in [
        ("\tif (g_menuPage == kMenuPageRoot) {", "\tif (g_menuPage == kMenuPageCrashGuard) {"),
        ("\tif (g_menuPage == kMenuPageCrosshairHub) {", "\tif (g_menuPage == kMenuPageStaticCrosshair) {"),
        ("\tif (g_menuPage == kMenuPageStaticCrosshair) {", "\tif (g_menuPage == kMenuPageRingCrosshair) {"),
        ("\tif (g_menuPage == kMenuPageRingCrosshair) {", "\tif (g_menuPage == kMenuPageTextureCrosshair) {"),
        ("\tif (g_menuPage == kMenuPageTextureCrosshair) {", "\tif (g_menuPage == kMenuPageMenuStyle) {"),
        ("\tif (g_menuPage == kMenuPageMenuStyle) {", "\tif (g_menuPage == kMenuPageCustomHudHub) {"),
        ("\tif (g_menuPage == kMenuPageXhairThirdPerson) {", "\tif (g_menuPage == kMenuPageShotgunReload) {"),
    ]:
        if block_start in impl:
            a = impl.index(block_start)
            b = impl.index(block_end, a)
            impl = impl[:a] + impl[b:]
    text = text[:impl_a] + impl + text[impl_b:]

  # adjust
    text = text.replace(
        "if (g_menuPage == kMenuPageStaticCrosshair) { MenuAdjustStaticCrosshair(dir); return; }",
        "if (XhairMenuAdjust(dir)) return;",
        1,
    )
    for old in [
        "if (g_menuPage == kMenuPageRingCrosshair) { MenuAdjustRingCrosshair(dir); return; }\n\t",
        "if (g_menuPage == kMenuPageTextureCrosshair) { MenuAdjustTextureCrosshair(dir); return; }\n\t",
        "if (g_menuPage == kMenuPageXhairThirdPerson) { MenuAdjustThirdPersonCrosshair(dir); return; }\n\t",
    ]:
        text = text.replace(old, "")

    text = text.replace(
        "case kMenuPageMenuStyle: return MenuStylePageCount(); // 样式与快捷键行数推导 9+3",
        "case kMenuPageMenuStyle: return MenuShellStylePageCount();",
        1,
    )
    text = text.replace(
        "case kMenuPageRoot: return MenuRootPageCount(); // 根菜单项数与分页、数字键共用 kMenuRootItems",
        "case kMenuPageRoot: return MenuShellRootPageCount();",
        1,
    )

    for fn in [
        "static void MenuAdjustStaticCrosshair(int dir)",
        "static void MenuAdjustRingCrosshair(int dir)",
        "static void MenuAdjustTextureCrosshair(int dir)",
        "static void MenuAdjustThirdPersonCrosshair(int dir)",
    ]:
        if fn in text:
            a = text.index(fn)
            b = text.index("\nstatic void MenuAdjustUiBgAlpha", a)
            text = text[:a] + text[b + 1 :]

    inc = '#include "skeeto_combat_visual_menu.h"'
    extra = '\n#include "skeeto_menu_shell_pages.h"\n#include "skeeto_xhair_menu.h"'
    if "skeeto_menu_shell_pages.h" not in text:
        text = text.replace(inc, inc + extra, 1)

    text = text.replace("static void MenuInvalidateFont()", "void MenuShellInvalidateFont()", 1)
    text = text.replace("static void MenuApplyLayeredAlpha()", "void MenuShellApplyLayeredAlpha()", 1)
    text = text.replace("static void UiLanguagePublish()", "void MenuShellLanguagePublish()", 1)
    text = text.replace("static bool g_needDefaultMenuBind", "bool g_needDefaultMenuBind", 1)
    text = text.replace("static int g_soundVolumeMenuSel", "int g_soundVolumeMenuSel", 1)
    text = text.replace("static int g_soundVolumeAuxSel", "int g_soundVolumeAuxSel", 1)
    text = text.replace("static int g_menuFontTall", "int g_menuFontTall", 1)
    text = text.replace("static float g_menuScale", "float g_menuScale", 1)

    text = text.replace("static void XhairNotifyChanged()", "void XhairNotifyChanged()", 1)
    text = text.replace("static void XhairTick()", "void XhairTick()", 1)

    for sym, kind in [("TexXhairRefreshList", "void"), ("TexXhairIndexOf", "int")]:
        text = text.replace(f"static {kind} {sym}", f"{kind} {sym}", 1)
    text = text.replace("static char g_texXhairList", "char g_texXhairList", 1)
    text = text.replace("static int g_texXhairCount", "int g_texXhairCount", 1)
    text = text.replace("static bool g_reachAnimSuppress", "bool g_reachAnimSuppress", 1)
    text = text.replace("static DWORD g_reachAnimHoldUntil", "DWORD g_reachAnimHoldUntil", 1)
    text = text.replace("static int g_reachLogLeft", "int g_reachLogLeft", 1)

    text = text.replace(
        "if (g_menuPage == kMenuPageMenuStyle) { MenuAdjustUiBgAlpha(dir * kSfxVolStep); return; }",
        "if (g_menuPage == kMenuPageMenuStyle) { MenuShellStyleAdjustAlpha(dir * kSfxVolStep); return; }",
        1,
    )

    old_return = (
        "\t\tif (g_menuReturnDepth == 0 && childPage == kMenuPageRoot) {\n"
        "\t\t\tfor (int i=0;i<MenuRootItemCount();++i) if (kMenuRootItems[i].targetPage==parentPage) {\n"
        "\t\t\t\tg_menuSub=i/kMenuRootItemsPerPage;g_menuPagePrev=kMenuPageRoot;break;\n"
        "\t\t\t}\n"
        "\t\t}"
    )
    new_return = (
        "\t\tif (g_menuReturnDepth == 0 && childPage == kMenuPageRoot) {\n"
        "\t\t\tconst int sub = MenuShellRootSubForTargetPage(parentPage);\n"
        "\t\t\tif (sub >= 0) { g_menuSub = sub; g_menuPagePrev = kMenuPageRoot; }\n"
        "\t\t}"
    )
    text = text.replace(old_return, new_return, 1)

    # rename internal calls after MenuInvalidateFont export
    text = text.replace("MenuInvalidateFont();", "MenuShellInvalidateFont();")

    return text


def fix_shell_header() -> None:
    path = CORE / "skeeto_menu_shell_pages.h"
    text = path.read_text(encoding="utf-8")
    dup = "int MenuShellRootSubForTargetPage(int targetPage);\n\nenum class MenuStyleAction"
    if dup in text:
        text = text.replace(
            "int MenuShellRootSubForTargetPage(int targetPage);\n\nenum class MenuStyleAction",
            "enum class MenuStyleAction",
            1,
        )
    path.write_text(text, encoding="utf-8")


def main() -> None:
    load_gen().main()
    fix_shell_header()
    text = RUNTIME.read_text(encoding="utf-8")
    patched = patch_runtime(text)
    if patched != text:
        RUNTIME.write_text(patched, encoding="utf-8")
        print("wave6b: patched runtime")
    else:
        print("wave6b: runtime unchanged")


if __name__ == "__main__":
    main()