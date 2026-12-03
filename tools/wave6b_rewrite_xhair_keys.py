"""Rewrite XhairMenuKey from git HEAD with bool returns."""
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


def to_bool_body(body: str) -> str:
    body = body.replace(
        "g_xhairSettings.hideOnReach = !g_xhairSettings.hideOnReach;",
        "XhairToggleHideOnReachFromMenu();",
        1,
    )
  # drop duplicate reach cleanup after toggle helper
    lines = body.splitlines()
    out: list[str] = []
    skip = False
    for i, line in enumerate(lines):
        if "XhairToggleHideOnReachFromMenu();" in line:
            out.append(line)
            skip = True
            continue
        if skip:
            if "EngClientCmd(\"play buttons/button14\")" in line:
                skip = False
                out.append(line.replace("return;", "return true;").replace("return", "return true"))
            continue
        stripped = line.strip()
        if stripped == "return;":
            line = line.replace("return;", "return true;")
        elif stripped == "if (!item) return;":
            line = line.replace("return;", "return false;")
        out.append(line)
    return "\n".join(f"\t{ln}" if ln else "" for ln in out)


def main() -> None:
    impl = head_impl()
    pages = [
        ("kMenuPageCrosshairHub", "kMenuPageStaticCrosshair"),
        ("kMenuPageStaticCrosshair", "kMenuPageRingCrosshair"),
        ("kMenuPageRingCrosshair", "kMenuPageTextureCrosshair"),
        ("kMenuPageTextureCrosshair", "kMenuPageMenuStyle"),
        ("kMenuPageXhairThirdPerson", "kMenuPageShotgunReload"),
    ]
    blocks = []
    for page, nxt in pages:
        body = to_bool_body(key_inner(impl, page, nxt))
        blocks.append(f"\tif (g_menuPage == {page}) {{\n{body}\n\t\treturn true;\n\t}}")
    fn = "bool XhairMenuKey(int digit) {\n" + "\n".join(blocks) + "\n\treturn false;\n}\n"
    path = CORE / "skeeto_xhair_menu.cpp"
    text = path.read_text(encoding="utf-8")
    a = text.index("bool XhairMenuKey(int digit) {")
    b = text.index("\n", text.rindex("}", 0, len(text)))  # wrong - find end of XhairMenuKey
    # find closing brace of function at file end before last line
    depth = 0
    i = a
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                b = i + 1
                break
        i += 1
    path.write_text(text[:a] + fn + text[b:], encoding="utf-8")
    print("rewrote xhair keys")


if __name__ == "__main__":
    main()