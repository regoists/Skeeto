"""Rewrite MenuShellRootKey/StyleKey with correct bool returns and indentation."""
from __future__ import annotations

import subprocess
import textwrap
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"


def head_impl() -> str:
    text = subprocess.check_output(
        ["git", "show", "HEAD:src/skeeto/core/skeeto_client_runtime.cpp"],
        cwd=ROOT,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    return text[impl_a:impl_b]


def key_inner(impl: str, page: str, nxt: str) -> str:
    a = impl.index(f"\tif (g_menuPage == {page}) {{")
    b = impl.index(f"\tif (g_menuPage == {nxt}) {{", a)
    chunk = impl[a:b]
    inner = chunk.split("{", 1)[1].rsplit("}", 1)[0]
    return textwrap.dedent(inner).strip("\n")


def to_bool_body(body: str, *, inv_font: bool = False) -> str:
    lines: list[str] = []
    for line in body.splitlines():
        if inv_font:
            line = line.replace("MenuInvalidateFont()", "MenuShellInvalidateFont()")
        stripped = line.strip()
        if stripped == "return;":
            line = line.replace("return;", "return true;")
        elif stripped == "if (!item) return;":
            line = line.replace("return;", "return false;")
        elif "MenuDiscoveryRequest(true)" in line and stripped.endswith("return;"):
            line = line.replace("return;", "return true;")
        lines.append(line)
    return "\n".join(f"\t{ln}" if ln else "" for ln in lines)


def main() -> None:
    impl = head_impl()
    root = to_bool_body(key_inner(impl, "kMenuPageRoot", "kMenuPageCrashGuard"))
    style = to_bool_body(key_inner(impl, "kMenuPageMenuStyle", "kMenuPageCustomHudHub"), inv_font=True)
    style = style.replace("UiLanguagePublish()", "MenuShellLanguagePublish()")
    path = CORE / "skeeto_menu_shell_pages.cpp"
    text = path.read_text(encoding="utf-8")
    a = text.index("bool MenuShellRootKey(int digit) {")
    b = text.index("bool MenuShellStyleKey(int digit) {")
    c = text.index("void MenuShellStyleAdjustAlpha(int delta) {")
    mid = f"""bool MenuShellRootKey(int digit) {{
\tif (g_menuPage != kMenuPageRoot) return false;
{root}
\treturn true;
}}

bool MenuShellStyleKey(int digit) {{
\tif (g_menuPage != kMenuPageMenuStyle) return false;
{style}
\treturn true;
}}

"""
    text = text[:a] + mid + text[c:]
    path.write_text(text, encoding="utf-8")
    print("rewrote shell keys")


if __name__ == "__main__":
    main()