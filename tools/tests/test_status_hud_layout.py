import _fixture_paths
from tempfile import TemporaryDirectory
from pathlib import Path
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

elim = (CORE / "hud/satellite/skeeto_elim_hud.cpp").read_text(encoding="utf-8-sig")
settings = (CORE / "settings/skeeto_elim_hud_settings.cpp").read_text(encoding="utf-8-sig")
with TemporaryDirectory(prefix="skeeto-status-hud-") as tmp:
    folder = Path(tmp)
    write_cpp(folder / "elim_position.inc", block(settings, r"^void ElimHudPlace\(") + "\n"
              + block(elim, r"^static void ElimPosition\("))
    exe = folder / "status_hud.exe"
    compile_cpp([Path(__file__).with_suffix(".cpp"), CORE / "hud/shared/skeeto_hud_layout.cpp"],
                exe, flags=(*CPP17, "/FItest_support/hud_layout_clock.h"), includes=[folder, CORE])
    check_fixture(exe)
