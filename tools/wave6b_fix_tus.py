"""Fix generated shell/xhair TUs: adjust bodies from git HEAD, key handler returns."""
from __future__ import annotations

import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
RUNTIME = CORE / "skeeto_client_runtime.cpp"


def head_runtime() -> str:
    return subprocess.check_output(
        ["git", "show", "HEAD:src/skeeto/core/skeeto_client_runtime.cpp"],
        cwd=ROOT,
        text=True,
        encoding="utf-8",
        errors="replace",
    )


def extract_adjust_block(src: str) -> str:
    start = "static void MenuAdjustStaticCrosshair(int dir) {"
    end = "\nstatic void MenuAdjustUiBgAlpha(int delta) {"
    a = src.index(start)
    b = src.index(end, a)
    return src[a:b].rstrip() + "\n\n"


def fix_key_returns(body: str) -> str:
    lines = body.splitlines(keepends=True)
    out: list[str] = []
    depth = 0
    for line in lines:
        if "{" in line:
            depth += line.count("{")
        if "}" in line:
            depth -= line.count("}")
        stripped = line.strip()
        if depth > 0 and stripped == "return;":
            out.append(line.replace("return;", "return true;", 1))
            continue
        if stripped == "if (!item) return;":
            out.append(line.replace("return;", "return false;", 1))
            continue
        if stripped == "default:":
            out.append(line)
            continue
        if depth > 0 and stripped == "return;" and "default:" in "".join(out[-3:]):
            out.append(line.replace("return;", "return false;", 1))
            continue
        out.append(line)
    text = "".join(out)
    text = re.sub(r"case MenuRootAction::OpenSearch:\n\t\tif \(MenuDiscoveryRequest\(true\)\) EngClientCmd\(\"play buttons/button14\"\); return;",
                  'case MenuRootAction::OpenSearch:\n\t\tif (MenuDiscoveryRequest(true)) EngClientCmd("play buttons/button14");\n\t\treturn true;', text)
    text = text.replace(
        "case MenuRootAction::OpenSearch:\n\tif (MenuDiscoveryRequest(true)) EngClientCmd(\"play buttons/button14\"); return;",
        'case MenuRootAction::OpenSearch:\n\tif (MenuDiscoveryRequest(true)) EngClientCmd("play buttons/button14");\n\treturn true;',
    )
    return text


def patch_shell_cpp() -> None:
    path = CORE / "skeeto_menu_shell_pages.cpp"
    text = path.read_text(encoding="utf-8")
    text = text.replace("UiLanguagePublish();", "MenuShellLanguagePublish();")
    for fn in ["MenuShellRootKey", "MenuShellStyleKey"]:
        m = re.search(rf"(bool {fn}\(int digit\) \{{)([\s\S]*?)(\n\}}\n)", text)
        if not m:
            raise RuntimeError(f"missing {fn}")
        fixed = fix_key_returns(m.group(2))
        text = text[: m.start(2)] + fixed + text[m.end(2) :]
    path.write_text(text, encoding="utf-8")


def patch_xhair_cpp(head: str) -> None:
    path = CORE / "skeeto_xhair_menu.cpp"
    adjust = extract_adjust_block(head)
    text = path.read_text(encoding="utf-8")
    # drop broken stub block through XhairMenuAdjust
    start = text.index("static void MenuAppendAdjust")
    end = text.index("bool XhairMenuKey(int digit) {")
    prefix = text[:start]
    suffix = text[end:]
    helpers = text[start:end]
    # keep only MenuAppendAdjust + CycleWrapDir
    helpers = helpers.split("bool XhairMenuAdjust")[0]
    if "static void MenuAdjustStaticCrosshair(int dir);" in helpers:
        helpers = helpers[: helpers.index("static void MenuAdjustStaticCrosshair")]
    adjust_mid = """
bool XhairMenuAdjust(int dir) {
\tif (g_menuPage == kMenuPageStaticCrosshair) { MenuAdjustStaticCrosshair(dir); return true; }
\tif (g_menuPage == kMenuPageRingCrosshair) { MenuAdjustRingCrosshair(dir); return true; }
\tif (g_menuPage == kMenuPageTextureCrosshair) { MenuAdjustTextureCrosshair(dir); return true; }
\tif (g_menuPage == kMenuPageXhairThirdPerson) { MenuAdjustThirdPersonCrosshair(dir); return true; }
\treturn false;
}

"""
    suffix = fix_key_returns(suffix)
    # hub: duplicate hide-on-reach body after XhairToggleHideOnReachFromMenu
    suffix = re.sub(
        r"case CrosshairHubMenuAction::ToggleHideOnReach:\n\tXhairToggleHideOnReachFromMenu\(\);\n\tif \(!g_xhairSettings\.hideOnReach\) \{[\s\S]*?EngClientCmd\(\"play buttons/button14\"\);\n\treturn true;",
        "case CrosshairHubMenuAction::ToggleHideOnReach:\n\t\tXhairToggleHideOnReachFromMenu();\n\t\tEngClientCmd(\"play buttons/button14\");\n\t\treturn true;",
        suffix,
        count=1,
    )
    path.write_text(prefix + helpers + adjust + adjust_mid + suffix, encoding="utf-8")


def patch_runtime() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    text = text.replace("static void UiLanguagePublish()", "void MenuShellLanguagePublish()", 1)
    text = text.replace("UiLanguagePublish();", "MenuShellLanguagePublish();")
    text = text.replace("MenuApplyLayeredAlpha();", "MenuShellApplyLayeredAlpha();")
    adjust = extract_adjust_block(text)
    if "static void MenuAdjustStaticCrosshair(int dir) {" in text:
        text = text.replace(adjust, "", 1)
    # remove forward declarations in adjust menu block if present
    for decl in [
        "static void MenuAdjustStaticCrosshair(int dir);\n",
        "static void MenuAdjustRingCrosshair(int dir);\n",
        "static void MenuAdjustTextureCrosshair(int dir);\n",
        "static void MenuAdjustThirdPersonCrosshair(int dir);\n",
    ]:
        text = text.replace(decl, "")
    RUNTIME.write_text(text, encoding="utf-8")


def main() -> None:
    head = head_runtime()
    patch_shell_cpp()
    patch_xhair_cpp(head)
    patch_runtime()
    print("wave6b_fix_tus: ok")


if __name__ == "__main__":
    main()