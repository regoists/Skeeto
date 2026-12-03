"""Phase E wave 5: extract leftover HUD menu pages from skeeto_client_runtime.cpp."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
RUNTIME = CORE / "skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"

WAVE5_PAGES = [
    ("kMenuPageTongueCutHud", "TongueCutHud", "tongue_cut_menu"),
    ("kMenuPageFireGateHud", "FireGateHud", "satellite_menu"),
    ("kMenuPageClientDmgNum", "ClientDmgNum", "client_dmg_num_menu"),
    ("kMenuPageLaserRoundNotice", "LaserRoundNotice", "laser_round_menu"),
    ("kMenuPageThrowNoticeHud", "ThrowNoticeHud", "throw_notice_menu"),
]

SATELLITE_PUBLIC_KEYS = ("AdrenalineHud", "ShoveHud", "HazardHud", "FireGateHud")

HEADER_PREAMBLE = {
    "tongue_cut_menu": """#pragma once
#include "skeeto_tongue_cut.h"
#include "skeeto_tongue_cut_externs.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

""",
    "client_dmg_num_menu": """#pragma once
#include "skeeto_client_dmg_num.h"
#include "skeeto_client_dmg_num_externs.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

""",
    "laser_round_menu": """#pragma once
#include "skeeto_laser_round.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

""",
    "throw_notice_menu": """#pragma once
#include "skeeto_throw_notice.h"
#include "skeeto_throw_notice_externs.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

""",
}

DEFAULT_PREAMBLE = """#pragma once
#include "skeeto_hud.h"
#include "skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

"""

SATELLITE_FIREGATE_HELPER = """
inline const wchar_t* FireGateHudSideLabel() {
\tswitch (g_fireGateHudSide) {
\tcase 1: return UiText(UiId::Text_f4055f32, L"上");
\tcase 2: return UiText(UiId::Text_7ed414c4, L"左");
\tcase 3: return UiText(UiId::Text_631946f8, L"右");
\tdefault: return UiText(UiId::Text_ed1e6e73, L"下");
\t}
}

"""


def brace_block(text: str, open_idx: int) -> tuple[int, int]:
    depth = 0
    for i in range(open_idx, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return open_idx, i + 1
    raise ValueError("Unclosed brace")


def find_page_if(text: str, page: str, start: int = 0) -> int | None:
    best = None
    for pat in (f"if (g_menuPage == {page})", f"}} else if (g_menuPage == {page})"):
        idx = text.find(pat, start)
        if idx >= 0 and (best is None or idx < best):
            best = idx
    return best


def extract_if_block(text: str, page: str, start: int, end: int) -> tuple[str, int, int] | None:
    idx = find_page_if(text, page, start)
    if idx is None or idx >= end:
        return None
    brace = text.find("{", idx)
    _, b = brace_block(text, brace)
    return text[idx:b], idx, b


def normalize_enum(block: str) -> str:
    block = re.sub(r"\bstatic\s+constexpr\b", "inline constexpr", block)
    return block.strip() + "\n\n"


def inner_body(block: str) -> str:
    brace = block.find("{")
    _, b = brace_block(block, brace)
    return block[brace + 1 : b - 1]


def transform_paint_body(body: str) -> str:
    body = body.replace("\tfooterNav();", "\tfooter();")
    body = re.sub(r"\bonoff\(", "MenuOnOff(", body)
    body = re.sub(r"\bcol\(", "MenuToggleRgb(", body)
    lines = [ln[1:] if ln.startswith("\t") else ln for ln in body.splitlines()]
    return "\n".join(lines).strip("\n")


def make_paint_fn(prefix: str, page: str, body: str) -> str:
    return (
        f"template <class Line, class Rule, class Footer>\n"
        f"void {prefix}MenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,\n"
        f"\tCOLORREF cHint, COLORREF cMuted, COLORREF cHudOff, COLORREF cAdjust) {{\n"
        f"\tif (g_menuPage != {page}) return;\n"
        f"\twchar_t buf[192]{{}};\n"
        f"{transform_paint_body(body)}\n"
        f"}}\n\n"
    )


def make_key_impl(prefix: str, page: str, body: str) -> str:
    body = body.strip("\n")
    lines = body.splitlines()
    out = []
    for i, ln in enumerate(lines):
        if ln.rstrip() == "\treturn;" or ln.rstrip() == "return;":
            rest = [l for l in lines[i + 1 :] if l.strip()]
            if not rest:
                out.append(ln.replace("return;", "return true;"))
            else:
                out.append(ln.replace("return;", "return false;"))
        else:
            out.append(ln)
    body = "\n".join(out)
    return (
        f"static bool {prefix}MenuKeyImpl(int digit) {{\n"
        f"\tif (g_menuPage != {page}) return false;\n"
        f"{body}\n"
        f"\treturn false;\n"
        f"}}\n\n"
    )


def make_adjust_impl(prefix: str, page: str, body: str) -> str:
    body = body.strip("\n")
    return (
        f"static bool {prefix}MenuAdjustImpl(int dir) {{\n"
        f"\tif (g_menuPage != {page}) return false;\n"
        f"{body}\n"
        f"\treturn true;\n"
        f"}}\n\n"
    )


def page_count_fn(prefix: str) -> str:
    table = f"k{prefix}MenuItems"
    return (
        f"int {prefix}MenuPageCount() {{\n"
        f"\treturn MenuPageCountForItems(SinglePageMenuItemCount({table}));\n"
        f"}}\n\n"
    )


def write_module(stem: str, enums: str, paints: str, decls: str, cpp_body: str) -> None:
    hpath = CORE / f"skeeto_{stem}.h"
    cpath = CORE / f"skeeto_{stem}.cpp"
    marker = "// WAVE5\n"

    if stem == "satellite_menu":
        old = hpath.read_text(encoding="utf-8")
        extra = SATELLITE_FIREGATE_HELPER if "FireGateHudSideLabel" not in old else ""
        if marker not in old:
            hpath.write_text(old.rstrip() + f"\n\n{marker}" + extra + enums + decls + paints, encoding="utf-8")
        else:
            base = old.split(marker)[0].rstrip() + f"\n\n{marker}"
            if "FireGateHudSideLabel" not in old:
                base += extra
            hpath.write_text(base + enums + decls + paints, encoding="utf-8")
        old_c = cpath.read_text(encoding="utf-8")
        if "// WAVE5_CPP" in old_c:
            base = old_c.split("// WAVE5_CPP")[0].rstrip() + "\n\n"
        else:
            base = old_c.rstrip() + "\n\n"
        base = re.sub(
            r"bool SatelliteHudMenuAdjust\(int dir\) \{[\s\S]*?\n\}\n",
            "",
            base,
            count=1,
        )
        cpath.write_text(base + "// WAVE5_CPP\n" + cpp_body, encoding="utf-8")
        return

    preamble = HEADER_PREAMBLE.get(stem, DEFAULT_PREAMBLE)
    hpath.write_text(preamble + enums + decls + paints, encoding="utf-8")
    extra_inc = ""
    if stem == "client_dmg_num_menu":
        extra_inc = '#include "skeeto_host.h"\n'
    includes = f'#include "skeeto_{stem}.h"\n#include "skeeto_engine_helpers.h"\n{extra_inc}#include "skeeto_runtime.h"\n\n'
    cpath.write_text(includes + cpp_body, encoding="utf-8")


def extract_tongue_adjust(text: str) -> tuple[str, str]:
    pat = "static void MenuAdjustTongueCut(int dir) {"
    i0 = text.find(pat)
    if i0 < 0:
        raise SystemExit("MenuAdjustTongueCut missing")
    _, i1 = brace_block(text, i0 + len(pat) - 1)
    body = text[i0 + len(pat) : i1 - 1]
    fn = (
        "bool TongueCutHudMenuAdjust(int dir) {\n"
        "\tif (!g_menuVisible || g_menuPage != kMenuPageTongueCutHud) return false;\n"
        f"{body.strip()}\n"
        "\treturn true;\n"
        "}\n"
    )
    text = text[:i0] + text[i1:]
    text = text.replace(
        "if (g_menuPage == kMenuPageTongueCutHud) { MenuAdjustTongueCut(dir); return; }",
        "if (TongueCutHudMenuAdjust(dir)) return;",
    )
    return text, fn


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    text, tongue_adjust = extract_tongue_adjust(text)

    paint_lo = text.index("static void MenuPaintEngine() {")
    paint_hi = text.index("static void MenuAdjustCurrentPage(int dir)")
    key_lo = text.index("static void MenuProcessKeyImpl(int digit) {")
    key_hi = text.index("static void MenuProcessKey(int digit) {", key_lo)
    adj_lo = text.index("static void MenuAdjustCurrentPage(int dir)")
    adj_hi = text.index("static void MenuOnVk(DWORD vk)")

    modules: dict[str, dict[str, list[str]]] = {}
    paint_calls: list[str] = []

    for page, prefix, stem in reversed(WAVE5_PAGES):
        modules.setdefault(stem, {"enums": [], "paints": [], "keys": [], "adjusts": [], "counts": []})

        enum_mark = f"enum class {prefix}MenuAction"
        e0 = text.find(enum_mark)
        if e0 < 0:
            raise SystemExit(f"missing enum {prefix}")
        e1 = text.find("\nenum class ", e0 + 10)
        if e1 < 0:
            e1 = text.find("\nstatic ", e0 + 10)
        enum_block = text[e0:e1]
        modules[stem]["enums"].append(normalize_enum(enum_block))
        text = text[:e0] + text[e1:]

        table = f"k{prefix}MenuItems"
        sub_old = f"case {page}: return MenuPageCountForItems(SinglePageMenuItemCount({table}));"
        sub_new = f"case {page}: return {prefix}MenuPageCount();"
        text = text.replace(sub_old, sub_new)

        paint = extract_if_block(text, page, paint_lo, paint_hi)
        if not paint:
            raise SystemExit(f"missing paint {page}")
        pblock, p0, p1 = paint
        modules[stem]["paints"].append(make_paint_fn(prefix, page, inner_body(pblock)))
        paint_calls.append(
            f"\t\t{prefix}MenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);"
        )
        text = text[:p0] + text[p1:]
        paint_hi -= p1 - p0

        key = extract_if_block(text, page, key_lo, key_hi)
        if not key:
            raise SystemExit(f"missing key {page}")
        kblock, k0, k1 = key
        modules[stem]["keys"].append(make_key_impl(prefix, page, inner_body(kblock)))
        text = text[:k0] + text[k1:]
        key_hi -= k1 - k0

        adj = extract_if_block(text, page, adj_lo, adj_hi)
        if adj:
            ablock, a0, a1 = adj
            modules[stem]["adjusts"].append(make_adjust_impl(prefix, page, inner_body(ablock)))
            text = text[:a0] + text[a1:]
            adj_hi -= a1 - a0

        modules[stem]["counts"].append(page_count_fn(prefix))

    paint_calls.reverse()
    anchor = "\t\tWitchHpHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);"
    if anchor not in text:
        raise SystemExit("paint anchor missing")
    text = text.replace(anchor, anchor + "\n" + "\n".join(paint_calls))

    key_anchor = "\tif (VoiceHudMenuKey(digit)) return;\n"
    key_forwards = [
        "\tif (TongueCutHudMenuKey(digit)) return;",
        "\tif (FireGateHudMenuKey(digit)) return;",
        "\tif (ClientDmgNumMenuKey(digit)) return;",
        "\tif (LaserRoundNoticeMenuKey(digit)) return;",
        "\tif (ThrowNoticeHudMenuKey(digit)) return;",
    ]
    text = text.replace(key_anchor, key_anchor + "\n".join(key_forwards) + "\n")

    adj_anchor = "\tif (VoiceHudMenuAdjust(dir)) return;\n"
    adj_forwards = [
        "\tif (TongueCutHudMenuAdjust(dir)) return;",
        "\tif (ClientDmgNumMenuAdjust(dir)) return;",
        "\tif (LaserRoundNoticeMenuAdjust(dir)) return;",
    ]
    text = text.replace(adj_anchor, adj_anchor + "\n".join(adj_forwards) + "\n")

    mem_key = "\t\tif (g_menuPage == kMenuPageMemoryHud) {"
    if mem_key in text:
        m0 = text.find(mem_key)
        m1 = text.find("\n\t\t}", m0) + len("\n\t\t}")
        text = text[:m0] + text[m1:]
    paint_calls.append(
        "\t\tMemoryHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cAdjust);"
    )

    # Remove duplicate static FireGateHudSideLabel from runtime
    fg_pat = "static const wchar_t* FireGateHudSideLabel() {"
    fg0 = text.find(fg_pat)
    if fg0 >= 0:
        _, fg1 = brace_block(text, text.find("{", fg0))
        text = text[:fg0] + text[fg1:]

    RUNTIME.write_text(text, encoding="utf-8")

    for stem, parts in modules.items():
        enums = "".join(reversed(parts["enums"]))
        paints = "".join(reversed(parts["paints"]))
        decl_lines = []
        for page, prefix, mod in WAVE5_PAGES:
            if mod != stem:
                continue
            decl_lines.append(f"int {prefix}MenuPageCount();")
            decl_lines.append(f"bool {prefix}MenuKey(int digit);")
            if prefix != "ThrowNoticeHud":
                decl_lines.append(f"bool {prefix}MenuAdjust(int dir);")
        if stem == "tongue_cut_menu":
            decl_lines.append("bool TongueCutHudMenuAdjust(int dir);")
        decls = "\n".join(dict.fromkeys(decl_lines)) + "\n\n"

        cpp = "".join(reversed(parts["counts"]))
        impls = [f"{p}MenuKeyImpl" for page, p, m in WAVE5_PAGES if m == stem]
        adj_impls = [f"{p}MenuAdjustImpl" for page, p, m in WAVE5_PAGES if m == stem]

        if stem == "satellite_menu":
            cpp += "".join(reversed(parts["keys"]))
            for p in SATELLITE_PUBLIC_KEYS:
                cpp += f"bool {p}MenuKey(int digit) {{ return {p}MenuKeyImpl(digit); }}\n\n"
            cpp += "".join(reversed(parts["adjusts"]))
            old = (CORE / "skeeto_satellite_menu.cpp").read_text(encoding="utf-8")
            sat_adj_start = old.find("bool SatelliteHudMenuAdjust(int dir)")
            sat_adj_body = ""
            if sat_adj_start >= 0:
                brace = old.find("{", sat_adj_start)
                _, end = brace_block(old, brace)
                inner = old[brace + 1 : end - 1]
                sat_adj_body = "\n".join(
                    ln for ln in inner.splitlines()
                    if "MenuAdjustImpl" not in ln and "FireGateHudMenuAdjustImpl" not in ln
                )
                sat_adj_body = sat_adj_body.strip("\n") + "\n"
            cpp += (
                "bool SatelliteHudMenuAdjust(int dir) {\n"
                + "".join(f"\tif ({fn}(dir)) return true;\n" for fn in adj_impls)
                + ("\t" + sat_adj_body.replace("\n", "\n\t") if sat_adj_body else "")
                + "\treturn false;\n}\n"
            )
        elif stem == "tongue_cut_menu":
            cpp += "".join(reversed(parts["keys"]))
            cpp += (
                "bool TongueCutHudMenuKey(int digit) {\n"
                f"\tif (TongueCutHudMenuKeyImpl(digit)) return true;\n"
                "\treturn false;\n}\n\n"
            )
            cpp += tongue_adjust
        else:
            cpp += "".join(reversed(parts["keys"]))
            prefix = next(p for page, p, m in WAVE5_PAGES if m == stem)
            cpp += (
                f"bool {prefix}MenuKey(int digit) {{\n"
                f"\tif ({prefix}MenuKeyImpl(digit)) return true;\n"
                "\treturn false;\n}\n\n"
            )
            cpp += "".join(reversed(parts["adjusts"]))
            cpp += (
                f"bool {prefix}MenuAdjust(int dir) {{\n"
                + "".join(f"\tif ({fn}(dir)) return true;\n" for fn in adj_impls)
                + "\treturn false;\n}\n"
            )

        write_module(stem, enums, paints, decls, cpp)

    vcx = VCXPROJ.read_text(encoding="utf-8")
    for stem in ("tongue_cut_menu", "client_dmg_num_menu", "laser_round_menu", "throw_notice_menu"):
        line = f'    <ClCompile Include="core\\skeeto_{stem}.cpp" />'
        if line not in vcx:
            vcx = vcx.replace(
                '    <ClCompile Include="core\\skeeto_throw_notice.cpp" />',
                '    <ClCompile Include="core\\skeeto_throw_notice.cpp" />\n' + line,
            )
    VCXPROJ.write_text(vcx, encoding="utf-8")

    rt = RUNTIME.read_text(encoding="utf-8")
    for inc in (
        '#include "skeeto_tongue_cut_menu.h"',
        '#include "skeeto_client_dmg_num_menu.h"',
        '#include "skeeto_laser_round_menu.h"',
        '#include "skeeto_throw_notice_menu.h"',
    ):
        if inc not in rt:
            rt = rt.replace('#include "skeeto_team_hud_menu.h"', '#include "skeeto_team_hud_menu.h"\n' + inc)
    RUNTIME.write_text(rt, encoding="utf-8")
    print("wave5 hud ok")


if __name__ == "__main__":
    main()