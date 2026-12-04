"""Phase E wave 4: extract custom HUD menu pages from skeeto_client_runtime.cpp."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"
RUNTIME = CORE / "skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"

WAVE4_PAGES = [
    ("kMenuPageTeamHealth", "TeamHealth", "team_hud_menu"),
    ("kMenuPageExtraAmmoHud", "ExtraAmmoHud", "ammo_menu"),
    ("kMenuPageAdrenalineHud", "AdrenalineHud", "satellite_menu"),
    ("kMenuPageShoveHud", "ShoveHud", "satellite_menu"),
    ("kMenuPageHazardHud", "HazardHud", "satellite_menu"),
    ("kMenuPageDirectorHud", "DirectorHud", "world_notice_menu"),
    ("kMenuPageDirectorPhaseHud", "DirectorPhaseHud", "world_notice_menu"),
    ("kMenuPageVoiceHud", "VoiceHud", "voice_menu"),
    ("kMenuPageBwSelfHud", "BwSelfHud", "voice_menu"),
    ("kMenuPageWitchStartleHud", "WitchStartleHud", "world_notice_menu"),
    ("kMenuPageTankSpawnNotice", "TankSpawnNotice", "world_notice_menu"),
    ("kMenuPageTankRockNotice", "TankRockNotice", "world_notice_menu"),
    ("kMenuPageSiPresenceHud", "SiPresenceHud", "world_notice_menu"),
    ("kMenuPageTankTargetHud", "TankTargetHud", "world_notice_menu"),
    ("kMenuPageDamageSourceHud", "DamageSourceHud", "world_notice_menu"),
    ("kMenuPageFriendlyFireHud", "FriendlyFireHud", "world_notice_menu"),
    ("kMenuPageSiAggroHud", "SiAggroHud", "world_notice_menu"),
    ("kMenuPageWitchRageHud", "WitchRageHud", "world_notice_menu"),
    ("kMenuPageBossDmgBoardHud", "BossDmgBoardHud", "world_notice_menu"),
    ("kMenuPageIgniteHud", "IgniteHud", "world_notice_menu"),
    ("kMenuPageWitchHpHud", "WitchHpHud", "world_notice_menu"),
]

SATELLITE_PUBLIC_KEYS = ("AdrenalineHud", "ShoveHud", "HazardHud")

HEADER_PREAMBLE = """#pragma once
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

WORLD_NOTICE_EXTRA = '#include "skeeto_notice_hud_externs.h"\n#include "skeeto_satellite_hud_externs.h"\n'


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
            # Final handler exit after EngClientCmd is usually last substantive return.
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

    if stem == "world_notice_menu":
        preamble = HEADER_PREAMBLE + WORLD_NOTICE_EXTRA
        if hpath.exists():
            old = hpath.read_text(encoding="utf-8")
            marker = "// WAVE4\n"
            if marker in old:
                base = old.split(marker)[0].rstrip() + "\n\n"
            else:
                base = old.rstrip() + "\n\n"
            hpath.write_text(base + marker + enums + decls + paints, encoding="utf-8")
        else:
            hpath.write_text(preamble + enums + decls + paints, encoding="utf-8")
    elif stem in ("ammo_menu", "satellite_menu"):
        old = hpath.read_text(encoding="utf-8")
        marker = "// WAVE4\n"
        if marker not in old:
            hpath.write_text(old.rstrip() + f"\n\n{marker}" + enums + decls + paints, encoding="utf-8")
    else:
        hpath.write_text(HEADER_PREAMBLE + enums + decls + paints, encoding="utf-8")

    if stem in ("ammo_menu", "satellite_menu", "world_notice_menu") and cpath.exists():
        old = cpath.read_text(encoding="utf-8")
        if "// WAVE4_CPP" in old:
            base = old.split("// WAVE4_CPP")[0].rstrip() + "\n\n"
        else:
            base = old.rstrip() + "\n\n"
        if stem == "ammo_menu":
            base = re.sub(
                r"bool AmmoHudMenuKey\(int digit\) \{[\s\S]*?\n\}\n\nbool AmmoHudMenuAdjust\(int dir\) \{[\s\S]*?\n\}\n",
                "",
                base,
                count=1,
            )
        if stem == "satellite_menu":
            base = re.sub(
                r"bool SatelliteHudMenuAdjust\(int dir\) \{[\s\S]*?\n\}\n",
                "",
                base,
                count=1,
            )
        if stem == "world_notice_menu":
            base = re.sub(
                r"bool FinaleHudMenuAdjust\(int dir\) \{[\s\S]*?\n\}\n",
                "",
                base,
                count=1,
            )
        cpath.write_text(base + "// WAVE4_CPP\n" + cpp_body, encoding="utf-8")
    else:
        includes = f'#include "skeeto_{stem}.h"\n#include "skeeto_engine_helpers.h"\n#include "skeeto_host.h"\n#include "skeeto_runtime.h"\n\n'
        cpath.write_text(includes + cpp_body, encoding="utf-8")


def main() -> None:
    original = RUNTIME.read_text(encoding="utf-8")
    text = original

    paint_lo = text.index("static void MenuPaintEngine() {")
    paint_hi = text.index("static void MenuAdjustCurrentPage(int dir)")
    key_lo = text.index("static void MenuProcessKeyImpl(int digit) {")
    key_hi = text.index("static void MenuProcessKey(int digit) {", key_lo)
    adj_lo = text.index("static void MenuAdjustCurrentPage(int dir)")
    adj_hi = text.index("static void MenuOnVk(DWORD vk)")

    modules: dict[str, dict[str, list[str]]] = {}
    paint_calls: list[str] = []

    # Process in reverse order of paint appearance to keep indices stable when removing
    for page, prefix, stem in reversed(WAVE4_PAGES):
        modules.setdefault(stem, {"enums": [], "paints": [], "keys": [], "adjusts": [], "counts": []})

        enum_mark = f"enum class {prefix}MenuAction"
        e0 = text.find(enum_mark)
        if e0 < 0:
            raise SystemExit(f"missing enum {prefix}")
        e1 = text.find("\nenum class ", e0 + 10)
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

    anchor = "\t\tMateAlertHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cAdjust);"
    if anchor not in text:
        raise SystemExit("paint insert anchor missing")
    text = text.replace(anchor, anchor + "\n" + "\n".join(paint_calls))

    key_anchor = "\tif (MateAlertHudMenuKey(digit)) return;\n"
    if key_anchor not in text:
        raise SystemExit("key anchor missing")
    key_forwards = [
        "\tif (TeamHudMenuKey(digit)) return;",
        "\tif (AdrenalineHudMenuKey(digit)) return;",
        "\tif (ShoveHudMenuKey(digit)) return;",
        "\tif (HazardHudMenuKey(digit)) return;",
        "\tif (WorldNoticeHudMenuKey(digit)) return;",
        "\tif (VoiceHudMenuKey(digit)) return;",
    ]
    text = text.replace(key_anchor, key_anchor + "\n".join(key_forwards) + "\n")

    adj_anchor = "\tif (MateAlertHudMenuAdjust(dir)) return;\n"
    adj_forwards = [
        "\tif (TeamHudMenuAdjust(dir)) return;",
        "\tif (SatelliteHudMenuAdjust(dir)) return;",
        "\tif (WorldNoticeHudMenuAdjust(dir)) return;",
        "\tif (VoiceHudMenuAdjust(dir)) return;",
    ]
    text = text.replace(adj_anchor, adj_anchor + "\n".join(adj_forwards) + "\n")

    # Patch AmmoHudMenuKey to try extra ammo first - handled in module cpp re-export
    RUNTIME.write_text(text, encoding="utf-8")

    for stem, parts in modules.items():
        enums = "".join(reversed(parts["enums"]))
        paints = "".join(reversed(parts["paints"]))
        decl_lines = []
        for page, prefix, mod in WAVE4_PAGES:
            if mod != stem:
                continue
            decl_lines.append(f"int {prefix}MenuPageCount();")
        if stem == "team_hud_menu":
            decl_lines.append("bool TeamHudMenuKey(int digit);")
            decl_lines.append("bool TeamHudMenuAdjust(int dir);")
        elif stem == "satellite_menu":
            for p in SATELLITE_PUBLIC_KEYS:
                decl_lines.append(f"bool {p}MenuKey(int digit);")
            decl_lines.append("bool SatelliteHudMenuAdjust(int dir);")
        elif stem == "world_notice_menu":
            decl_lines.append("bool WorldNoticeHudMenuKey(int digit);")
            decl_lines.append("bool WorldNoticeHudMenuAdjust(int dir);")
        elif stem == "voice_menu":
            decl_lines.append("bool VoiceHudMenuKey(int digit);")
            decl_lines.append("bool VoiceHudMenuAdjust(int dir);")
        decls = "\n".join(decl_lines) + "\n\n"

        cpp = "".join(reversed(parts["counts"]))
        impls = [f"{p}MenuKeyImpl" for page, p, m in WAVE4_PAGES if m == stem]
        adj_impls = [f"{p}MenuAdjustImpl" for page, p, m in WAVE4_PAGES if m == stem]

        if stem == "ammo_menu":
            cpp += "".join(reversed(parts["keys"]))
            cpp += "".join(reversed(parts["adjusts"]))
            cpp += (
                "bool AmmoHudMenuKey(int digit) {\n"
                "\tif (ExtraAmmoHudMenuKeyImpl(digit)) return true;\n"
                "\tif (AmmoGfxHudMenuKeyImpl(digit)) return true;\n"
                "\treturn UpgradeAmmoHudMenuKeyImpl(digit);\n"
                "}\n\n"
                "bool AmmoHudMenuAdjust(int dir) {\n"
                "\tif (ExtraAmmoHudMenuAdjustImpl(dir)) return true;\n"
                "\tif (g_menuPage == kMenuPageAmmoGfxHud) {\n"
                "\t\tg_ammoGfxScale = ClampAdd(g_ammoGfxScale, dir * 10, 50, 200);\n"
                "\t\tClampAmmoGfxHud();\n"
                "\t\tSaveSettings();\n"
                "\t\treturn true;\n"
                "\t}\n"
                "\tif (g_menuPage == kMenuPageUpgradeAmmoHud) {\n"
                "\t\tg_upgradeAmmoHudScale = ClampAdd(g_upgradeAmmoHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);\n"
                "\t\tg_upgradeAmmoHudScale = HudClampScale(g_upgradeAmmoHudScale);\n"
                "\t\tSaveSettings();\n"
                "\t\treturn true;\n"
                "\t}\n"
                "\treturn false;\n"
                "}\n"
            )
        elif stem == "satellite_menu":
            cpp += "".join(reversed(parts["keys"]))
            for p in SATELLITE_PUBLIC_KEYS:
                cpp += f"bool {p}MenuKey(int digit) {{ return {p}MenuKeyImpl(digit); }}\n\n"
            cpp += "".join(reversed(parts["adjusts"]))
            cpp += (
                "bool SatelliteHudMenuAdjust(int dir) {\n"
                + "".join(f"\tif ({fn}(dir)) return true;\n" for fn in adj_impls)
                + "\tif (g_menuPage == kMenuPageControlHud) {\n"
                "\t\tif (MenuFontAdjustHeld()) {\n"
                "\t\t\tg_capHudSettings.font = ClampAdd(g_capHudSettings.font, dir * kHudFontStep, kHudFontMin, kHudFontMax);\n"
                "\t\t\tCapHudInvalidateFont();\n"
                "\t\t\tClampCapHud();\n"
                "\t\t\tSaveSettings();\n"
                "\t\t} else {\n"
                "\t\t\tg_capHudSettings.scale = ClampAdd(g_capHudSettings.scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);\n"
                "\t\t\tg_capHudSettings.scale = HudClampScale(g_capHudSettings.scale);\n"
                "\t\t\tSaveSettings();\n"
                "\t\t}\n"
                "\t\treturn true;\n"
                "\t}\n"
                "\tif (g_menuPage == kMenuPageRescueProgressHud) {\n"
                "\t\tif (MenuFontAdjustHeld()) {\n"
                "\t\t\tg_revHudFont = ClampAdd(g_revHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);\n"
                "\t\t\tReviveHudInvalidateFont();\n"
                "\t\t\tClampReviveHud();\n"
                "\t\t\tSaveSettings();\n"
                "\t\t} else {\n"
                "\t\t\tg_revHudScale = ClampAdd(g_revHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);\n"
                "\t\t\tg_revHudScale = HudClampScale(g_revHudScale);\n"
                "\t\t\tSaveSettings();\n"
                "\t\t}\n"
                "\t\treturn true;\n"
                "\t}\n"
                "\tif (g_menuPage == kMenuPageInteractHud) {\n"
                "\t\tif (MenuFontAdjustHeld()) {\n"
                "\t\t\tg_interactHudFont = ClampAdd(g_interactHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);\n"
                "\t\t\tInteractHudInvalidateFont();\n"
                "\t\t\tClampInteractHud();\n"
                "\t\t\tSaveSettings();\n"
                "\t\t} else {\n"
                "\t\t\tg_interactHudScale = ClampAdd(g_interactHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);\n"
                "\t\t\tg_interactHudScale = HudClampScale(g_interactHudScale);\n"
                "\t\t\tSaveSettings();\n"
                "\t\t}\n"
                "\t\treturn true;\n"
                "\t}\n"
                "\treturn false;\n"
                "}\n"
            )
        elif stem == "world_notice_menu":
            cpp += "".join(reversed(parts["keys"]))
            cpp += (
                "bool WorldNoticeHudMenuKey(int digit) {\n"
                + "".join(f"\tif ({fn}(digit)) return true;\n" for fn in impls)
                + "\treturn false;\n}\n\n"
            )
            cpp += "".join(reversed(parts["adjusts"]))
            cpp += (
                "bool WorldNoticeHudMenuAdjust(int dir) {\n"
                + "".join(f"\tif ({fn}(dir)) return true;\n" for fn in adj_impls)
                + "\tif (g_menuPage == kMenuPageFinaleHud) {\n"
                "\t\tif (MenuFontAdjustHeld()) {\n"
                "\t\t\tg_finaleHudFont = ClampAdd(g_finaleHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);\n"
                "\t\t\tFinaleHudInvalidateFont();\n"
                "\t\t\tClampFinaleHud();\n"
                "\t\t\tSaveSettings();\n"
                "\t\t} else {\n"
                "\t\t\tg_finaleHudScale = ClampAdd(g_finaleHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);\n"
                "\t\t\tg_finaleHudScale = HudClampScale(g_finaleHudScale);\n"
                "\t\t\tSaveSettings();\n"
                "\t\t}\n"
                "\t\treturn true;\n"
                "\t}\n"
                "\treturn false;\n"
                "}\n"
            )
        elif stem == "team_hud_menu":
            cpp += "".join(reversed(parts["keys"]))
            cpp += (
                "bool TeamHudMenuKey(int digit) {\n"
                + "".join(f"\tif ({fn}(digit)) return true;\n" for fn in impls)
                + "\treturn false;\n}\n\n"
            )
            cpp += "".join(reversed(parts["adjusts"]))
            cpp += (
                "bool TeamHudMenuAdjust(int dir) {\n"
                + "".join(f"\tif ({fn}(dir)) return true;\n" for fn in adj_impls)
                + "\treturn false;\n}\n"
            )
        elif stem == "voice_menu":
            cpp += "".join(reversed(parts["keys"]))
            cpp += (
                "bool VoiceHudMenuKey(int digit) {\n"
                + "".join(f"\tif ({fn}(digit)) return true;\n" for fn in impls)
                + "\treturn false;\n}\n\n"
            )
            cpp += "".join(reversed(parts["adjusts"]))
            cpp += (
                "bool VoiceHudMenuAdjust(int dir) {\n"
                + "".join(f"\tif ({fn}(dir)) return true;\n" for fn in adj_impls)
                + "\treturn false;\n}\n"
            )
        else:
            raise SystemExit(f"unknown module {stem}")

        write_module(stem, enums, paints, decls, cpp)

    vcx = VCXPROJ.read_text(encoding="utf-8")
    for stem in ("team_hud_menu", "voice_menu"):
        line = f'    <ClCompile Include="core\\skeeto_{stem}.cpp" />'
        if line not in vcx:
            vcx = vcx.replace(
                '    <ClCompile Include="core\\skeeto_mate_menu.cpp" />',
                '    <ClCompile Include="core\\skeeto_mate_menu.cpp" />\n' + line,
            )
    VCXPROJ.write_text(vcx, encoding="utf-8")

    rt = RUNTIME.read_text(encoding="utf-8")
    for inc in ('#include "skeeto_team_hud_menu.h"', '#include "skeeto_voice_menu.h"'):
        if inc not in rt:
            rt = rt.replace('#include "skeeto_mate_menu.h"', '#include "skeeto_mate_menu.h"\n' + inc)
    RUNTIME.write_text(rt, encoding="utf-8")
    print("wave4 ok")


if __name__ == "__main__":
    main()