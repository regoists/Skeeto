"""Regenerate paint templates in shell/xhair headers from git HEAD runtime."""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"


def head_runtime() -> str:
    return subprocess.check_output(
        ["git", "show", "HEAD:src/skeeto/core/skeeto_client_runtime.cpp"],
        cwd=ROOT,
        text=True,
        encoding="utf-8",
        errors="replace",
    )


def regen() -> None:
    head = head_runtime()
    snap = CORE / "_wave6_head_runtime_snap.cpp"
    snap.write_text(head, encoding="utf-8")
    sys.path.insert(0, str(ROOT / "tools"))
    import wave6_gen_sources as gen

    old = gen.RUNTIME
    gen.RUNTIME = snap
    try:
        gen.main()
    finally:
        gen.RUNTIME = old
        snap.unlink(missing_ok=True)
    # shell: kMenuRootItemsPerPage + no fastload
    sh = CORE / "skeeto_menu_shell_pages.h"
    t = sh.read_text(encoding="utf-8")
    if "kMenuRootItemsPerPage" not in t.split("kMenuRootItems[]")[0]:
        t = t.replace(
            "static constexpr MenuRootItem kMenuRootItems[] = {",
            "static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;\n"
            "static constexpr MenuRootItem kMenuRootItems[] = {",
            1,
        )
    start = t.index("static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;")
    mid = t.index("static constexpr MenuRootItem kMenuRootItems[] = {", start)
    if "FastLoadMenuAction" in t[start:mid]:
        t = t[:start] + "static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;\n" + t[mid:]
    dup = "int MenuShellRootSubForTargetPage(int targetPage);\n\nenum class MenuStyleAction"
    if dup in t:
        t = t.replace(
            "int MenuShellRootSubForTargetPage(int targetPage);\n\nenum class MenuStyleAction",
            "enum class MenuStyleAction",
            1,
        )
    sh.write_text(t, encoding="utf-8")
    print("regen headers from HEAD snap")


if __name__ == "__main__":
    regen()