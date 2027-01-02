"""Exercise style selection and complete-plate rendering for the special-infected streak HUD."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture

owner = (CORE / "hud/satellite/skeeto_killstreak_hud.cpp").read_text(encoding="utf-8-sig")
paint = block(owner, "void KillStreakHudPaint")
assert paint.index("killstreak_hud::Resolve") < paint.index("killstreak_hud::Draw") < paint.index("skfinish::Plate")

with TemporaryDirectory(prefix="skeeto-killstreak-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "streak.exe"
    compile_cpp([Path(__file__).with_name("killstreak_hud_skin.cpp"),
                 CORE / "hud/shared/skeeto_hud_layout.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "shared/skeeto_ui_text.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp"],
                exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
    check_fixture(exe)
