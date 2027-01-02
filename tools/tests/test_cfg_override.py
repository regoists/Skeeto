"""Link the production CFG command, menu, settings and file handling in separate x86 TUs."""
import _fixture_paths
import tempfile
from pathlib import Path
from test_support.harness import CPP17, CORE, check_fixture, compile_cpp


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-cfg-") as tmp:
        folder = Path(tmp)
        # The menu's title is irrelevant to key handling. Allow a clean checkout before build.bat.
        (folder / "skeeto_version.generated.h").write_text('#define SKEETO_VERSION_W L"0"\n')
        sources = [Path(__file__).with_suffix(".cpp"),
                   CORE / "clientux/system/skeeto_cfg_override_impl.cpp",
                   CORE / "settings/skeeto_cfg_override_settings.cpp",
                   Path(__file__).parents[1] / "test_support/menu_input_only.cpp",
                   CORE / "settings/skeeto_settings_registry.cpp",
                   CORE / "settings/skeeto_settings_fields.cpp",
                   CORE / "menu/pages/skeeto_cfg_override_menu.cpp",
                   CORE / "bus/commands/skeeto_skcmd_cfg.cpp"]
        exe = folder / "cfg.exe"
        compile_cpp(sources, exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"),
                    includes=[folder, CORE])
        check_fixture(exe)
