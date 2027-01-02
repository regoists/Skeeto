"""Exercise the production idle owner and menu against delayed, overlapping swap events."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp

with TemporaryDirectory(prefix="skeeto-idle-") as folder:
    root = Path(folder)
    (root / "skeeto_version.generated.h").write_text('#define SKEETO_VERSION_W L"0"\n')
    exe = root / "idle.exe"
    compile_cpp([Path(__file__).with_suffix(".cpp"),
                 CORE / "menu/pages/skeeto_client_convenience_menu.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp"],
                exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"), includes=[root, CORE])
    check_fixture(exe)
print("PASS idle camera rearm, passive views, ownership, lamp, brightness, weapon and menu resets")
