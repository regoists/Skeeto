"""Wave 13: Finale rescue HUD only (SkCmd deferred)."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"


def line_of_def(lines: list[str], name: str) -> int:
    pat = re.compile(rf"^(?:static\s+)?(?:inline\s+)?[\w:<>\s]+\s+{re.escape(name)}\s*\([^;]*\{{\s*$")
    for i in range(len(lines) - 1, -1, -1):
        s = lines[i].rstrip()
        if s.lstrip().startswith("//"):
            continue
        if pat.match(s):
            return i + 1
    raise ValueError(name)


def line_of(lines: list[str], needle: str) -> int:
    for i, ln in enumerate(lines):
        if needle in ln:
            return i + 1
    raise ValueError(needle)


def find_block_end(lines: list[str], start_line: int) -> int:
    depth = 0
    started = False
    for i in range(start_line - 1, len(lines)):
        for ch in lines[i]:
            if ch == "{":
                depth += 1
                started = True
            elif ch == "}":
                depth -= 1
        if started and depth == 0:
            return i + 1
    raise ValueError(start_line)


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def patch_runtime(text: str) -> str:
    text = text.replace(
        '#include "skeeto_adren_shove_hud.h"\n',
        '#include "skeeto_adren_shove_hud.h"\n#include "skeeto_finale_rescue_hud.h"\n',
        1,
    )
    text = text.replace("static void FinaleRescueHudPaint();\n", "")
    text = text.replace(
        "\tif (g_optFinaleRescueHud && g_finaleRescueActive) return true;\n",
        "\tif (g_optFinaleRescueHud && FinaleRescueHudIsLive()) return true;\n",
    )
    text = text.replace(
        "\t\tif (customHudVisible && (HudWantsDraw(g_optFinaleRescueHud, 32) || g_finaleRescueActive)) FinaleRescueHudPaint();\n",
        "\t\tif (customHudVisible && (HudWantsDraw(g_optFinaleRescueHud, 32) || FinaleRescueHudIsLive())) FinaleRescueHudPaint();\n",
    )
    for old in [
        "static bool g_finaleRescueActive = false;\n"
        "static DWORD g_finaleRescueT0 = 0;\n"
        "static bool g_finaleRescueVehicleReady = false;\n"
        "static DWORD g_finaleRescueVehicleAt = 0;\n"
        "static constexpr int kFinaleTankNodeMax = 8;\n"
        "static int g_finaleTankNodeCount = 0;\n",
        "int g_finaleHudAlign = 4;             // legacy anchor; ignored after first draw\n"
        "bool g_finaleHudAbs = false;\n"
        "int g_finaleHudOffX = 0;\n"
        "int g_finaleHudOffY = 34;\n"
        "int g_finaleHudFont = 15;\n"
        "int g_finaleHudScale = 100;\n"
        "int g_finaleHudLayoutFont = 15;\n"
        "static unsigned long g_finaleHudFontId = 0;\n"
        "static int g_finaleHudFontTall = 0;\n"
        "static unsigned long g_finaleHudFontSmId = 0;\n"
        "static int g_finaleHudFontSmTall = 0;\n",
    ]:
        text = text.replace(old, "")
    text = text.replace("void ClampFinaleHud() { ClampHud6(&g_finaleHudAlign, &g_finaleHudOffX, &g_finaleHudOffY, &g_finaleHudFont, g_finaleHudAbs); }\n", "")
    text = text.replace(
        "void FinaleHudInvalidateFont() {\n"
        "\tg_finaleHudFontId = 0;\n"
        "\tg_finaleHudFontTall = 0;\n"
        "\tg_finaleHudFontSmId = 0;\n"
        "\tg_finaleHudFontSmTall = 0;\n"
        "}\n\n",
        "",
    )
    text = text.replace(
        "void FinaleHudResetPos() {\n"
        "\tg_finaleHudAlign = 4;\n"
        "\tg_finaleHudOffX = 0;\n"
        "\tg_finaleHudOffY = 34;\n"
        "\tg_finaleHudAbs = false;\n"
        "}\n\n",
        "",
    )
    text = text.replace(
        "static void FinaleHudNudgeScreen(int dx, int dy) {\n"
        "\tHudNudgeAbs(&g_finaleHudAbs, &g_finaleHudOffX, &g_finaleHudOffY, g_finaleHudAlign, dx, dy);\n"
        "}\n",
        "",
    )
    text = text.replace(
        "\tg_finaleHudFont = 15;\n"
        "\tg_finaleRescueActive = false;\n"
        "\tg_finaleRescueT0 = 0;\n"
        "\tg_finaleRescueVehicleReady = false;\n"
        "\tg_finaleRescueVehicleAt = 0;\n"
        "\tg_finaleTankNodeCount = 0;\n",
        "\tg_finaleHudFont = 15;\n\tFinaleRescueHudClear();\n",
    )
    text = text.replace("void FinaleRescueHudClear();\n", "")
    text = text.replace("void FinaleRescueHudStart(const char* eventName);\n", "")
    return text


def main() -> None:
    lines = RUNTIME.read_text(encoding="utf-8").splitlines(keepends=True)
    ranges = []
    for name in ("FinaleHudEnsureFonts",):
        lo = line_of_def(lines, name)
        ranges.append((lo, find_block_end(lines, lo)))
    lo = line_of(lines, "// Finale HUD is deliberately event-driven:")
    ranges.append((lo, find_block_end(lines, line_of_def(lines, "FinaleRescueHudClear"))))
    lo = line_of_def(lines, "FinaleRescueHudStart")
    ranges.append((lo, find_block_end(lines, line_of_def(lines, "FinaleRescueHudOnVehicleReady"))))
    lo = line_of_def(lines, "FinaleRescueHudPaint")
    ranges.append((lo, find_block_end(lines, lo)))
    body = ""
    for lo, hi in ranges:
        body += "".join(lines[lo - 1 : hi])
    body = body.replace("static void FinaleRescueHudPaint()", "void FinaleRescueHudPaint()")
    new_runtime = patch_runtime("".join(remove_ranges(lines, ranges)))
    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    if not (CORE / "skeeto_finale_rescue_hud.h").exists():
        raise SystemExit("missing finale header")
    preamble = (CORE / "skeeto_finale_rescue_hud.cpp").read_text(encoding="utf-8").split("void FinaleRescueHudClear()")[0]
    (CORE / "skeeto_finale_rescue_hud.cpp").write_text(preamble + body, encoding="utf-8", newline="\n")
    print("finale-only OK")


if __name__ == "__main__":
    main()