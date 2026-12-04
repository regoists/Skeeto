"""Move remaining wave4 MenuAdjust blocks from runtime into menu modules."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src/skeeto/core"

PAGES = [
    ("kMenuPageTeamHealth", "TeamHealth", "skeeto_team_hud_menu.cpp"),
    ("kMenuPageExtraAmmoHud", "ExtraAmmoHud", "skeeto_ammo_menu.cpp"),
    ("kMenuPageAdrenalineHud", "AdrenalineHud", "skeeto_satellite_menu.cpp"),
    ("kMenuPageShoveHud", "ShoveHud", "skeeto_satellite_menu.cpp"),
    ("kMenuPageHazardHud", "HazardHud", "skeeto_satellite_menu.cpp"),
    ("kMenuPageDirectorHud", "DirectorHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageDirectorPhaseHud", "DirectorPhaseHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageVoiceHud", "VoiceHud", "skeeto_voice_menu.cpp"),
    ("kMenuPageBwSelfHud", "BwSelfHud", "skeeto_voice_menu.cpp"),
    ("kMenuPageWitchStartleHud", "WitchStartleHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageTankSpawnNotice", "TankSpawnNotice", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageTankRockNotice", "TankRockNotice", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageSiPresenceHud", "SiPresenceHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageTankTargetHud", "TankTargetHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageDamageSourceHud", "DamageSourceHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageFriendlyFireHud", "FriendlyFireHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageSiAggroHud", "SiAggroHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageWitchRageHud", "WitchRageHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageBossDmgBoardHud", "BossDmgBoardHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageIgniteHud", "IgniteHud", "skeeto_world_notice_menu.cpp"),
    ("kMenuPageWitchHpHud", "WitchHpHud", "skeeto_world_notice_menu.cpp"),
]

RUNTIME = CORE / "skeeto_client_runtime.cpp"


def brace_block(text: str, open_idx: int) -> int:
    depth = 0
    for i in range(open_idx, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i + 1
    raise ValueError("unclosed")


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")
    extracted: dict[str, list[str]] = {}

    head = subprocess.check_output(
        ["git", "-C", str(ROOT), "show", "HEAD:src/skeeto/core/skeeto_client_runtime.cpp"],
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    adj_start = head.find("static void MenuAdjustCurrentPage")
    adj_end = head.find("static void MenuOnVk", adj_start)
    adj_text = head[adj_start:adj_end]
    for page, prefix, cpp in PAGES:
        mark = f"if (g_menuPage == {page})"
        idx = adj_text.find(mark)
        while idx >= 0:
            abs_idx = adj_start + idx
            brace = head.find("{", abs_idx)
            end = brace_block(head, brace)
            block = head[abs_idx:end]
            body = block[block.index("{") + 1 : -1]
            body = body.replace("MenuShiftHeld()", "MenuFontAdjustHeld()")
            body = body.replace("MenuBumpHudScale(", "MenuBumpHudScaleLocal(")
            impl = (
                f"static void MenuBumpHudScaleLocal(int* scale, int delta) {{\n"
                f"\tif (!scale) return;\n"
                f"\t*scale = ClampAdd(*scale, delta, kHudScaleMin, kHudScaleMax);\n"
                f"\t*scale = HudClampScale(*scale);\n"
                f"\tSaveSettings();\n"
                f"}}\n\n"
                f"static bool {prefix}MenuAdjustImpl(int dir) {{\n"
                f"\tif (g_menuPage != {page}) return false;\n"
                f"{body}\n"
                f"\treturn true;\n"
                f"}}\n\n"
            )
            extracted.setdefault(cpp, []).append(impl)
            # remove from current runtime if still present
            cur_idx = text.find(mark)
            if cur_idx >= 0 and cur_idx > text.find("static void MenuAdjustCurrentPage"):
                cbrace = text.find("{", cur_idx)
                cend = brace_block(text, cbrace)
                text = text[:cur_idx] + text[cend:]
            idx = adj_text.find(mark, idx + 1)

    text = text.replace("\tif (SatelliteHudMenuAdjust(dir)) return;\n\tif (FinaleHudMenuAdjust(dir)) return;\n", "\tif (FinaleHudMenuAdjust(dir)) return;\n")

    RUNTIME.write_text(text, encoding="utf-8")

    for cpp, impls in extracted.items():
        path = CORE / cpp
        content = path.read_text(encoding="utf-8")
        marker = "// WAVE4_ADJUST\n"
        if marker in content:
            base = content.split(marker)[0].rstrip() + "\n\n"
        else:
            base = content.rstrip() + "\n\n"
        path.write_text(base + marker + "".join(impls), encoding="utf-8")
    print("adjust moved", sum(len(v) for v in extracted.values()))


if __name__ == "__main__":
    main()